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

#include "muparserx/FuncCommon.h"
#include "muparserx/FuncMatrix.h"
#include "muparserx/FuncNonCmplx.h"
#include "muparserx/OprtBinAssign.h"
#include "muparserx/OprtBinCommon.h"
#include "muparserx/OprtBinShortcut.h"
#include "muparserx/OprtNonCmplx.h"
#include "muparserx/ParserBase.h"
#include "muparserx/ValReader.h"
#include "DialectOprt.h"

namespace mup
{

//------------------------------------------------------------------------------
/** \brief Reads decimal numbers only. "inf", "nan" and the "i" in "2i" are names in muparser. */
class MuparserValReader : public IValueReader
{
public:
    bool IsValue(const char *szExpr, int &nPos, Value &val) override
    {
        const char *szNum = szExpr + nPos;
        if (*szNum != '.' && (*szNum < '0' || *szNum > '9'))
            return false;

        char *szEnd;
        const float_type num = ParseFloat(szNum, &szEnd);
        if (szEnd == szNum)
            return false;

        // There are no hexadecimal numbers, the value of "0x1F" is 0 followed by the name "x1F"
        const bool bHex = szNum[0] == '0' && (szNum[1] == 'x' || szNum[1] == 'X');
        nPos += bHex ? 1 : (int)(szEnd - szNum);
        val = bHex ? 0 : num;
        return true;
    }

    IValueReader *Clone(TokenReader *pTokenReader) const override
    {
        IValueReader *pReader = new MuparserValReader(*this);
        pReader->SetParent(pTokenReader);
        return pReader;
    }
};

//------------------------------------------------------------------------------
/** \brief The built-in functions, operators and constants of muparser.

    Do not add anything else, the names of all other functions can be used for variables in muparser.
  */
class PackageMuparser : public IPackage
{
public:
    void AddToParser(ParserXBase *pParser) override
    {
        pParser->AddValueReader(new MuparserValReader);
        pParser->AddValueReader(new StrValReader); // arguments of user-defined functions

        pParser->DefineConst("_pi", (float_type)3.141592653589793238462643L);
        pParser->DefineConst("_e", (float_type)2.718281828459045235360287L);

        pParser->DefineFun(new FunSin);
        pParser->DefineFun(new FunCos);
        pParser->DefineFun(new FunTan);
        pParser->DefineFun(new FunCot);
        pParser->DefineFun(new FunASin);
        pParser->DefineFun(new FunACos);
        pParser->DefineFun(new FunATan);
        pParser->DefineFun(new FunAtan2);
        pParser->DefineFun(new FunSinH);
        pParser->DefineFun(new FunCosH);
        pParser->DefineFun(new FunTanH);
        pParser->DefineFun(new FunCotH);
        pParser->DefineFun(new FunASinH);
        pParser->DefineFun(new FunACosH);
        pParser->DefineFun(new FunATanH);
        pParser->DefineFun(new FunLog2);
        pParser->DefineFun(new FunLog10);
        pParser->DefineFun(new FunLog);
        pParser->DefineFun(new FunLn);
        pParser->DefineFun(new FunExp);
        pParser->DefineFun(new FunSqrt);
        pParser->DefineFun(new FunSign);
        pParser->DefineFun(new FunRint);
        pParser->DefineFun(new FunAbs);
        pParser->DefineFun(new FunSum);
        pParser->DefineFun(new FunMin);
        pParser->DefineFun(new FunMax);
        pParser->DefineFun(Rename(new FunMean, "avg"));
        pParser->DefineFun(Rename(new FunMatrixRand, "rnd"));

        pParser->DefineInfixOprt(new OprtSign);
        pParser->DefineInfixOprt(new OprtSignPos);

        pParser->DefineOprt(new OprtAssign);
        pParser->DefineOprt(new OprtShortcutLogicOrBegin);
        pParser->DefineOprt(new OprtShortcutLogicAndBegin);
        pParser->DefineOprt(new OprtSamePriority<OprtLE>);
        pParser->DefineOprt(new OprtSamePriority<OprtGE>);
        pParser->DefineOprt(new OprtSamePriority<OprtLT>);
        pParser->DefineOprt(new OprtSamePriority<OprtGT>);
        pParser->DefineOprt(new OprtSamePriority<OprtEQ>);
        pParser->DefineOprt(new OprtSamePriority<OprtNEQ>);
        pParser->DefineOprt(new OprtAdd);
        pParser->DefineOprt(new OprtSub);
        pParser->DefineOprt(new OprtMul);
        pParser->DefineOprt(new OprtDiv);
        pParser->DefineOprt(new OprtPow);
    }

    std::string GetDesc() const override { return "Functions and operators of muparser"; }
    std::string GetPrefix() const override { return ""; }
    bool IsPure() const override { return true; }
};

//------------------------------------------------------------------------------
/** \brief Expressions are written like in muparser.

    Comparisons return 0 or 1, "a=1, b=2" are two expressions, a line break has no meaning and there are
    only the functions of muparser. Matrices and boolean values are errors. The result is the one of the last expression.
  */
Dialect dialectMuparser()
{
    static PackageMuparser package;
    return {.packages = {&package},
            .numericBool = true,
            .types = "fs",
            .separators = ",",
            .whitespace = " \t\n\v\f\r",
            .comment = 0};
}

} // namespace mup
