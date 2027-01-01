/*
               __________                                 ____  ___
    _____  __ _\______   \_____ _______  ______ __________\   \/  /
   /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
  |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
  |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
        \/                     \/           \/     \/           \_/
                                       Copyright (C) 2026, Ingo Berg
                                       All rights reserved.

  Redistribution and use in source and binary forms, with or without
  modification, are permitted provided that the following conditions are met:

   * Redistributions of source code must retain the above copyright notice,
     this list of conditions and the following disclaimer.
   * Redistributions in binary form must reproduce the above copyright notice,
     this list of conditions and the following disclaimer in the documentation
     and/or other materials provided with the distribution.

  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
  ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
  WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
  IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
  INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
  NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
  PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
  WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
  POSSIBILITY OF SUCH DAMAGE.
*/
#include "muparserx/Dialect.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <functional>
#include <limits>

#include "muparserx/FuncCmplx.h"
#include "muparserx/FuncCommon.h"
#include "muparserx/FuncMatrix.h"
#include "muparserx/FuncNonCmplx.h"
#include "muparserx/FuncStr.h"
#include "muparserx/OprtBinAssign.h"
#include "muparserx/OprtBinCommon.h"
#include "muparserx/OprtBinShortcut.h"
#include "muparserx/OprtCmplx.h"
#include "muparserx/OprtMatrix.h"
#include "muparserx/ParserBase.h"
#include "muparserx/ValReader.h"
#include "DialectOprt.h"

namespace mup
{

//------------------------------------------------------------------------------
/** \brief Reads the strings 'text' and "text". The quotation mark is doubled if it is a part of the text. */
class MatlabStrValReader : public IValueReader
{
public:
    bool IsValue(const char *szExpr, int &nPos, Value &val) override
    {
        const char quote = szExpr[nPos];
        if (quote != '\'' && quote != '"')
            return false;

        // Next to a value this is the operator for the transpose: A', A(1,:)' and [1 2]'
        const char prev = (nPos > 0) ? szExpr[nPos - 1] : ' ';
        if (quote == '\'' &&
            (std::isalnum(static_cast<unsigned char>(prev)) || std::strchr("_)]'\".", prev) != nullptr))
            return false;

        std::string text;
        for (int i = nPos + 1; szExpr[i] != 0; ++i)
        {
            if (szExpr[i] == quote && szExpr[++i] != quote)
            {
                nPos = i;
                val = text;
                return true;
            }
            text += szExpr[i];
        }

        throw ParserError(ErrorContext(ecUNTERMINATED_STRING, nPos + 1));
    }

    IValueReader *Clone(TokenReader *pTokenReader) const override
    {
        IValueReader *pReader = new MatlabStrValReader(*this);
        pReader->SetParent(pTokenReader);
        return pReader;
    }
};

//------------------------------------------------------------------------------
/** \brief Get a real number or throw an error. */
static float_type GetReal(const ICallback &fun, ptr_val_type *stack, int arg)
{
    if (!stack[arg]->IsNonComplexScalar())
        throw ParserError(
            ErrorContext(ecTYPE_CONFLICT_FUN, fun.GetExprPos(), fun.GetIdent(), stack[arg]->GetType(), 'f', arg + 1));

    return stack[arg]->GetFloat();
}

//------------------------------------------------------------------------------
/** \brief The operators & and |, they do not calculate with bits. */
template <class TLogic> class OprtMatlabLogic : public IOprtBin
{
public:
    OprtMatlabLogic(const char *szIdent, int nPrec)
        : IOprtBin(szIdent, nPrec, oaLEFT)
    {
        SetRealForm(roCOMPARE,
                    [](const float_type *const *pArg) -> float_type { return TLogic()(*pArg[0] != 0, *pArg[1] != 0); });
    }

    void Eval(ptr_val_type *stack, int argc, int /*nret*/) override
    {
        if (EvalElementwise(stack, argc))
            return;

        const bool a = GetReal(*this, stack, 0) != 0, b = GetReal(*this, stack, 1) != 0;
        Return(stack, 0, TLogic()(a, b));
    }

    const char *GetDesc() const override { return "element-wise logical operator"; }
    IToken *Clone() const override { return new OprtMatlabLogic(*this); }
};

//------------------------------------------------------------------------------
/** \brief ~x, x may be a number. */
class OprtMatlabNot : public OprtNot
{
public:
    void Eval(ptr_val_type *stack, int argc, int /*nret*/) override
    {
        if (!EvalElementwise(stack, argc))
            Return(stack, 0, GetReal(*this, stack, 0) == 0);
    }

    IToken *Clone() const override { return new OprtMatlabNot(*this); }
};

//------------------------------------------------------------------------------
/** \brief 2^3^2 is (2^3)^2. */
class OprtMatlabPow : public OprtPowCmplx
{
public:
    EOprtAsct GetAssociativity() const override { return oaLEFT; }
    IToken *Clone() const override { return new OprtMatlabPow(*this); }
};

//------------------------------------------------------------------------------
/** \brief fun(A) and fun(A,dim), the second argument is not a part of the data.
      \tparam TFun Calculates a single number from a vector
      \tparam bLogical TFun requires boolean values
  */
template <class TFun, bool bLogical = false> class FunMatlabReduce : public TFun
{
public:
    FunMatlabReduce()
    {
        this->SetArgc(-1);
        this->SetRealForm(roNONE);
    }

    void Eval(ptr_val_type *stack, int argc, int /*nret*/) override
    {
        if (argc < 1 || argc > 2)
        {
            ErrorContext err(ecINVALID_NUMBER_OF_PARAMETERS, this->GetExprPos(), this->GetIdent());
            err.Arg = argc;
            throw ParserError(err);
        }

        const int rows = stack[0]->GetRows(), cols = stack[0]->GetCols();
        const float_type dim = (argc == 2) ? GetReal(*this, stack, 1) : (rows == 1) ? 2 : 1;
        if (dim != 1 && dim != 2)
            throw ParserError(ErrorContext(ecDOMAIN_ERROR, this->GetExprPos(), this->GetIdent()));

        const bool bColumns = dim == 1;
        const int num = bColumns ? cols : rows, len = bColumns ? rows : cols;
        matrix_type out;
        for (int i = 0; i < num; ++i)
        {
            // The first element determines the type of a matrix
            matrix_type data;
            for (int j = 0; j < len; ++j)
            {
                Value elem = !stack[0]->IsMatrix() ? Value(*stack[0])
                             : bColumns            ? stack[0]->GetArray().At(j, i)
                                                   : stack[0]->GetArray().At(i, j);
                if (bLogical && elem.IsScalar())
                    elem = elem.GetComplex() != cmplx_type(0);

                if (j == 0)
                    data = matrix_type(len, 1, elem);
                else
                    data.Set(j, 0, elem);
            }

            ptr_val_type res(new Value(data));
            TFun::Eval(&res, 1, 1);
            if (i == 0)
                out = matrix_type(bColumns ? 1 : num, bColumns ? num : 1, Value(*res));
            else
                out.Set(bColumns ? 0 : i, bColumns ? i : 0, *res);
        }

        this->Return(stack, 0, out);
    }

    IToken *Clone() const override { return new FunMatlabReduce(*this); }
};

//------------------------------------------------------------------------------
/** \brief size(A), size(A,dim) and [r,c]=size(A) */
class FunMatlabSize : public FunMatrixSize
{
public:
    void Eval(ptr_val_type *stack, int argc, int nret) override
    {
        if (argc != 2)
            return FunMatrixSize::Eval(stack, argc, nret);

        const float_type dim = GetReal(*this, stack, 1);
        if (dim < 1 || dim != ToInteger(dim) || nret != 1)
            throw ParserError(ErrorContext(ecDOMAIN_ERROR, GetExprPos(), GetIdent()));

        Return(stack, 0, dim == 1 ? stack[0]->GetRows() : dim == 2 ? stack[0]->GetCols() : 1);
    }

    IToken *Clone() const override { return new FunMatlabSize(*this); }
};

//------------------------------------------------------------------------------
class FunMatlabLength : public ICallback
{
public:
    FunMatlabLength()
        : ICallback(cmFUNC, "length", 1)
    {}

    void Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/) override
    {
        Return(stack, 0, std::max(stack[0]->GetRows(), stack[0]->GetCols()));
    }

    const char *GetDesc() const override { return "length(A) - Returns the larger dimension of A."; }
    IToken *Clone() const override { return new FunMatlabLength(*this); }
};

//------------------------------------------------------------------------------
/** \brief bitand and bitor */
template <class TBitOprt> class FunMatlabBit : public ICallback
{
public:
    explicit FunMatlabBit(const char *szIdent)
        : ICallback(cmFUNC, szIdent, 2)
    {}

    void Eval(ptr_val_type *stack, int argc, int /*nret*/) override
    {
        if (EvalElementwise(stack, argc))
            return;

        int_type val[2];
        for (int i = 0; i < 2; ++i)
        {
            if (!stack[i]->IsInteger())
                throw ParserError(
                    ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), stack[i]->GetType(), 'i', i + 1));

            val[i] = ToInteger(stack[i]->GetFloat());
        }
        Return(stack, 0, (float_type)TBitOprt()(val[0], val[1]));
    }

    const char *GetDesc() const override { return "bitand(a,b), bitor(a,b) - bitwise operation with two integers"; }
    IToken *Clone() const override { return new FunMatlabBit(*this); }
};

//------------------------------------------------------------------------------
/** \brief Functions, operators and constants of MATLAB. The names of all others are not reserved. */
class PackageMatlab : public IPackage
{
public:
    void AddToParser(ParserXBase *pParser) override
    {
        pParser->AddValueReader(new DblValReader);
        pParser->AddValueReader(new BoolValReader);
        pParser->AddValueReader(new MatlabStrValReader);

        pParser->DefineConst("pi", (float_type)3.141592653589793238462643L);
        pParser->DefineConst("eps", std::numeric_limits<float_type>::epsilon());
        pParser->DefineConst("i", cmplx_type(0, 1));
        pParser->DefineConst("j", cmplx_type(0, 1));

        // Complex numbers
        pParser->DefineFun(new FunCmplxReal);
        pParser->DefineFun(new FunCmplxImag);
        pParser->DefineFun(new FunCmplxConj);
        pParser->DefineFun(Rename(new FunCmplxArg, "angle"));
        pParser->DefineFun(new FunCmplxAbs);
        pParser->DefineFun(new FunCmplxSin);
        pParser->DefineFun(new FunCmplxCos);
        pParser->DefineFun(new FunCmplxTan);
        pParser->DefineFun(new FunCmplxASin);
        pParser->DefineFun(new FunCmplxACos);
        pParser->DefineFun(new FunCmplxATan);
        pParser->DefineFun(new FunCmplxSinH);
        pParser->DefineFun(new FunCmplxCosH);
        pParser->DefineFun(new FunCmplxTanH);
        pParser->DefineFun(new FunCmplxASinH);
        pParser->DefineFun(new FunCmplxACosH);
        pParser->DefineFun(new FunCmplxATanH);
        pParser->DefineFun(new FunCmplxSqrt);
        pParser->DefineFun(new FunCmplxExp);
        pParser->DefineFun(new FunCmplxLog);
        pParser->DefineFun(new FunCmplxLog2);
        pParser->DefineFun(new FunCmplxLog10);
        pParser->DefineFun(Rename(new FunCmplxPow, "power"));

        // Real numbers
        pParser->DefineFun(new FunRound);
        pParser->DefineFun(new FunFloor);
        pParser->DefineFun(new FunCeil);
        pParser->DefineFun(new FunFix);
        pParser->DefineFun(new FunSign);
        pParser->DefineFun(new FunMod);
        pParser->DefineFun(Rename(new FunFmod, "rem"));
        pParser->DefineFun(new FunHypot);
        pParser->DefineFun(new FunAtan2);
        pParser->DefineFun(new FunErf);
        pParser->DefineFun(new FunErfc);
        pParser->DefineFun(new FunGamma);
        pParser->DefineFun(new FunNormPdf);
        pParser->DefineFun(new FunNormCdf);
        pParser->DefineFun(new FunIsNan);
        pParser->DefineFun(new FunIsInf);
        pParser->DefineFun(new FunGcd);
        pParser->DefineFun(new FunLcm);
        pParser->DefineFun(new FunNchoosek);
        pParser->DefineFun(new FunCart2Pol);
        pParser->DefineFun(new FunPol2Cart);
        pParser->DefineFun(new FunBitXor);
        pParser->DefineFun(new FunMatlabBit<std::bit_and<int_type>>("bitand"));
        pParser->DefineFun(new FunMatlabBit<std::bit_or<int_type>>("bitor"));

        // Vectors and matrices
        pParser->DefineFun(new FunMatlabReduce<FunSum>);
        pParser->DefineFun(new FunMatlabReduce<FunProd>);
        pParser->DefineFun(new FunMatlabReduce<FunMean>);
        pParser->DefineFun(new FunMatlabReduce<FunMedian>);
        pParser->DefineFun(new FunMatlabReduce<FunAny, true>);
        pParser->DefineFun(new FunMatlabReduce<FunAll, true>);
        pParser->DefineFun(new FunMax);
        pParser->DefineFun(new FunMin);
        pParser->DefineFun(new FunCumsum);
        pParser->DefineFun(new FunVar);
        pParser->DefineFun(new FunStd);
        pParser->DefineFun(new FunNorm);
        pParser->DefineFun(new FunDot);
        pParser->DefineFun(new FunCross);
        pParser->DefineFun(new FunNumel);
        pParser->DefineFun(new FunMatlabLength);
        pParser->DefineFun(new FunMatlabSize);
        pParser->DefineFun(new FunMatrixOnes);
        pParser->DefineFun(new FunMatrixZeros);
        pParser->DefineFun(new FunMatrixEye);
        pParser->DefineFun(new FunMatrixRand);
        pParser->DefineFun(new FunMatrixRandn);
        pParser->DefineFun(new FunMatrixRandi);
        pParser->DefineFun(new FunMatrixSort);
        pParser->DefineFun(new FunMatrixFind);
        pParser->DefineFun(new FunMatrixLinspace);
        pParser->DefineFun(new FunMatrixInv);
        pParser->DefineFun(new FunMatrixDet);

        // Strings
        pParser->DefineFun(Rename(new FunStrLen, "strlength"));
        pParser->DefineFun(Rename(new FunStrToUpper, "upper"));
        pParser->DefineFun(Rename(new FunStrToLower, "lower"));
        pParser->DefineFun(Rename(new FunStrToDbl, "str2double"));

        // Operators
        pParser->DefineInfixOprt(new OprtSignCmplx);
        pParser->DefineInfixOprt(new OprtSignPosCmplx);
        pParser->DefineInfixOprt(new OprtMatlabNot);
        pParser->DefinePostfixOprt(new OprtTranspose);
        pParser->DefinePostfixOprt(new OprtTranspose(".'", false));

        pParser->DefineOprt(new OprtAssign);
        pParser->DefineOprt(new OprtShortcutLogicOrBegin);
        pParser->DefineOprt(new OprtShortcutLogicAndBegin);
        pParser->DefineOprt(new OprtMatlabLogic<std::logical_or<bool>>("|", prBIT_OR));
        pParser->DefineOprt(new OprtMatlabLogic<std::logical_and<bool>>("&", prBIT_AND));
        pParser->DefineOprt(new OprtSamePriority<OprtLE>);
        pParser->DefineOprt(new OprtSamePriority<OprtGE>);
        pParser->DefineOprt(new OprtSamePriority<OprtLT>);
        pParser->DefineOprt(new OprtSamePriority<OprtGT>);
        pParser->DefineOprt(new OprtSamePriority<OprtEQ>);
        pParser->DefineOprt(new OprtSamePriority<OprtNEQ>("~="));
        pParser->DefineOprt(new OprtAddCmplx);
        pParser->DefineOprt(new OprtSubCmplx);
        pParser->DefineOprt(new OprtMulCmplx);
        pParser->DefineOprt(new OprtDivCmplx);
        pParser->DefineOprt(new OprtLeftDiv);
        pParser->DefineOprt(new OprtMatlabPow);
        pParser->DefineOprt(new OprtElementwise<OprtMulCmplx>(".*"));
        pParser->DefineOprt(new OprtElementwise<OprtDivCmplx>("./"));
        pParser->DefineOprt(new OprtElementwise<OprtMatlabPow>(".^"));
    }

    std::string GetDesc() const override { return "Functions and operators of MATLAB"; }
    std::string GetPrefix() const override { return ""; }
    bool IsPure() const override { return true; }
};

//------------------------------------------------------------------------------
/** \brief Expressions are written like in MATLAB.

    Elements are selected with m(1,2), the first one has the index 1. Comparisons return 0 or 1, comments
    start with "%". The parser calculates with complex numbers.

    Unknown variables are an error. ParserOptions::autoCreateVar permits to create them like in MATLAB.
  */
Dialect dialectMatlab()
{
    static PackageMatlab package;
    return {.packages = {&package},
            .indexStyle = idxPARENTHESES,
            .indexBase = 1,
            .numericBool = true,
            .separators = "\n;,",
            .whitespace = " \t\r",
            .comment = '%'};
}

} // namespace mup
