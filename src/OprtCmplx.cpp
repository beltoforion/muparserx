/*
                           __________                                 ____  ___
                _____  __ _\______   \_____ _______  ______ __________\   \/  /
               /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
               |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
               |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
                     \/                     \/           \/     \/           \_/
               Copyright (C) 2026 Ingo Berg
               All rights reserved.

               muParserX - A C++ math parser library with array and string support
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
#include "muparserx/OprtCmplx.h"
#include "muparserx/LinAlg.h"
#include "muparserx/ParserBase.h"
#include <iomanip>
#include <limits>

namespace mup
{

//-------------------------------------------------------------------------------------------------
//
//  class  OprtSignCmplx
//
//-------------------------------------------------------------------------------------------------

OprtSignCmplx::OprtSignCmplx()
    : IOprtInfix("-", prINFIX)
{
    SetRealForm(roZERO_MINUS);
}

//-----------------------------------------------------------------------------------------------
void OprtSignCmplx::Eval(ptr_val_type *stack, int a_iArgc, int /*nret*/)
{
    MUP_VERIFY(a_iArgc == 1);

    if (stack[0]->IsScalar())
    {
        float_type re = stack[0]->GetFloat();
        float_type im = stack[0]->GetImag();

        // Do not omit the test for zero! Multiplying 0 with -1
        // will yield -0 on IEEE754 compliant implementations!
        // This would change the result of complex calculations:
        //
        // i.e. sqrt(-1 + (-0)i) !=  sqrt(-1 + 0i)
        //                   -i  !=  i
        cmplx_type v((re == 0) ? 0 : -re, (im == 0) ? 0 : -im);
        Return(stack, 0, v);
    }
    else if (!EvalElementwise(stack, a_iArgc))
    {
        ErrorContext err;
        err.Errc = ecINVALID_TYPE;
        err.Type1 = stack[0]->GetType();
        err.Type2 = 's';
        throw ParserError(err);
    }
}

//-----------------------------------------------------------------------------------------------
const char *OprtSignCmplx::GetDesc() const { return "-x - Returns x with the opposite sign."; }

//-----------------------------------------------------------------------------------------------
IToken *OprtSignCmplx::Clone() const { return new OprtSignCmplx(*this); }

//-----------------------------------------------------------------------------------------------
//
// class OprtSignPosCmplx
//
//-----------------------------------------------------------------------------------------------

OprtSignPosCmplx::OprtSignPosCmplx()
    : IOprtInfix("+", prINFIX)
{
    SetRealForm(roADD);
}

//-----------------------------------------------------------------------------------------------
void OprtSignPosCmplx::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    if (!stack[0]->IsScalar() && !stack[0]->IsMatrix())
    {
        ErrorContext err;
        err.Errc = ecINVALID_TYPE;
        err.Type1 = stack[0]->GetType();
        err.Type2 = 's';
        throw ParserError(err);
    }

    Return(stack, 0, *stack[0]);
}

//-----------------------------------------------------------------------------------------------
const char *OprtSignPosCmplx::GetDesc() const { return "+x - Returns x."; }

//-----------------------------------------------------------------------------------------------
IToken *OprtSignPosCmplx::Clone() const { return new OprtSignPosCmplx(*this); }

//-------------------------------------------------------------------------------------------------
//
// class OprtAddCmplx
//
//-------------------------------------------------------------------------------------------------

OprtAddCmplx::OprtAddCmplx()
    : IOprtBin("+", (int)prADD_SUB, oaLEFT)
{
    SetRealForm(roADD);
}

//-----------------------------------------------------------------------------------------------
void OprtAddCmplx::Eval(ptr_val_type *stack, [[maybe_unused]] int num, int /*nret*/)
{
    assert(num == 2);

    const IValue *arg1 = stack[0].Get();
    const IValue *arg2 = stack[1].Get();

    if (arg1->IsNonComplexScalar() && arg2->IsNonComplexScalar())
    {
        Return(stack, 0, arg1->GetFloat() + arg2->GetFloat());
    }
    else if (arg1->GetType() == 'm' && arg2->GetType() == 'm')
    {
        // Matrix + Matrix
        Return(stack, 0, arg1->GetMatrix() + arg2->GetMatrix());
    }
    else if (!EvalElementwise(stack, num))
    {
        if (!arg1->IsScalar())
            throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), arg1->GetType(), 'c', 1));

        if (!arg2->IsScalar())
            throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), arg2->GetType(), 'c', 2));

        Return(stack, 0, cmplx_type(arg1->GetFloat() + arg2->GetFloat(), arg1->GetImag() + arg2->GetImag()));
    }
}

//-----------------------------------------------------------------------------------------------
const char *OprtAddCmplx::GetDesc() const { return "x+y - Returns the sum of x and y."; }

//-----------------------------------------------------------------------------------------------
IToken *OprtAddCmplx::Clone() const { return new OprtAddCmplx(*this); }

//-------------------------------------------------------------------------------------------------
//
// class OprtSubCmplx
//
//-------------------------------------------------------------------------------------------------

OprtSubCmplx::OprtSubCmplx()
    : IOprtBin("-", (int)prADD_SUB, oaLEFT)
{
    SetRealForm(roSUB);
}

//-----------------------------------------------------------------------------------------------
void OprtSubCmplx::Eval(ptr_val_type *stack, [[maybe_unused]] int num, int /*nret*/)
{
    assert(num == 2);

    const IValue *arg1 = stack[0].Get();
    const IValue *arg2 = stack[1].Get();
    if (stack[0]->IsNonComplexScalar() && stack[1]->IsNonComplexScalar())
    {
        Return(stack, 0, arg1->GetFloat() - arg2->GetFloat());
    }
    else if (stack[0]->GetType() == 'm' && stack[1]->GetType() == 'm')
    {
        // Matrix + Matrix
        Return(stack, 0, arg1->GetMatrix() - arg2->GetMatrix());
    }
    else if (!EvalElementwise(stack, num))
    {
        if (!stack[0]->IsScalar())
            throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), stack[0]->GetType(), 'c', 1));

        if (!stack[1]->IsScalar())
            throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), stack[1]->GetType(), 'c', 2));

        Return(stack, 0,
               cmplx_type(stack[0]->GetFloat() - stack[1]->GetFloat(), stack[0]->GetImag() - stack[1]->GetImag()));
    }
}

//-----------------------------------------------------------------------------------------------
const char *OprtSubCmplx::GetDesc() const { return "x-y - Returns the difference of x and y."; }

//-----------------------------------------------------------------------------------------------
IToken *OprtSubCmplx::Clone() const { return new OprtSubCmplx(*this); }

//-------------------------------------------------------------------------------------------------
//
// class OprtMulCmplx
//
//-------------------------------------------------------------------------------------------------

OprtMulCmplx::OprtMulCmplx()
    : IOprtBin("*", (int)prMUL_DIV, oaLEFT)
{
    SetRealForm(roMUL);
}

//-----------------------------------------------------------------------------------------------
void OprtMulCmplx::Eval(ptr_val_type *stack, [[maybe_unused]] int num, int /*nret*/)
{
    assert(num == 2);
    IValue *arg1 = stack[0].Get();
    IValue *arg2 = stack[1].Get();
    if (arg1->IsNonComplexScalar() && arg2->IsNonComplexScalar())
        Return(stack, 0, arg1->GetFloat() * arg2->GetFloat());
    else
        Return(stack, 0, (*arg1) * (*arg2));
}

//-----------------------------------------------------------------------------------------------
const char *OprtMulCmplx::GetDesc() const { return "x*y - Returns the product of x and y."; }

//-----------------------------------------------------------------------------------------------
IToken *OprtMulCmplx::Clone() const { return new OprtMulCmplx(*this); }

//-------------------------------------------------------------------------------------------------
//
// class OprtDivCmplx
//
//-------------------------------------------------------------------------------------------------

OprtDivCmplx::OprtDivCmplx()
    : IOprtBin("/", (int)prMUL_DIV, oaLEFT)
{
    SetRealForm(roDIV);
}

//-----------------------------------------------------------------------------------------------
/** \brief Implements the Division operator.
    \throw ParserError in case one of the arguments if
    nonnumeric or an array.

    */
void OprtDivCmplx::Eval(ptr_val_type *stack, [[maybe_unused]] int num, int /*nret*/)
{
    assert(num == 2);

    if (stack[0]->IsNonComplexScalar() && stack[1]->IsNonComplexScalar())
    {
        Return(stack, 0, stack[0]->GetFloat() / stack[1]->GetFloat());
    }
    else if (stack[1]->IsMatrix() || !EvalElementwise(stack, num)) // dividing by a matrix is not supported
    {
        // multiplication of two imaginary numbers
        float_type a = stack[0]->GetFloat(), b = stack[0]->GetImag(), c = stack[1]->GetFloat(), d = stack[1]->GetImag(),
                   n = c * c + d * d;
        Return(stack, 0, cmplx_type((a * c + b * d) / n, (b * c - a * d) / n));
    }
}

//-----------------------------------------------------------------------------------------------
const char *OprtDivCmplx::GetDesc() const { return "x/y - Returns the quotient of x and y."; }

//-----------------------------------------------------------------------------------------------
IToken *OprtDivCmplx::Clone() const { return new OprtDivCmplx(*this); }

//-------------------------------------------------------------------------------------------------
//
// class OprtPowCmplx
//
//-------------------------------------------------------------------------------------------------

OprtPowCmplx::OprtPowCmplx()
    : IOprtBin("^", (int)prPOW, oaRIGHT)
{
    SetRealForm(roPOWER, [](const float_type *const *pArg) {
        // The result is a complex number if there is no real one
        const float_type a = *pArg[0], b = *pArg[1];
        return (a < 0 && b != ToInteger(b)) ? std::numeric_limits<float_type>::quiet_NaN() : Power(a, b);
    });
}

//-----------------------------------------------------------------------------------------------
void OprtPowCmplx::Eval(ptr_val_type *stack, [[maybe_unused]] int argc, int /*nret*/)
{
    assert(argc == 2);

    if (stack[0]->IsMatrix())
    {
        if (!stack[1]->IsInteger())
            throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), stack[1]->GetType(), 'i', 2));

        const float_type n = stack[1]->GetFloat();
        matrix_type m = (n < 0) ? LinInverse(*GetParent()->GetOptions().linAlg, *stack[0]) : stack[0]->GetMatrix();
        Return(stack, 0, m.Pow(static_cast<unsigned long long>(std::abs(n))));
        return;
    }

    if (stack[0]->IsComplex() || stack[1]->IsComplex() || (stack[0]->GetFloat() < 0 && !stack[1]->IsInteger()))
    {
        Return(stack, 0, std::pow(stack[0]->GetComplex(), stack[1]->GetComplex()));
    }
    else
    {
        Return(stack, 0, Power(stack[0]->GetFloat(), stack[1]->GetFloat()));
    }
}

//-----------------------------------------------------------------------------------------------
const char *OprtPowCmplx::GetDesc() const
{
    return "x^y - Returns x to the power of y. x may be a square matrix if y is an integer.";
}

//-----------------------------------------------------------------------------------------------
IToken *OprtPowCmplx::Clone() const { return new OprtPowCmplx(*this); }

} // namespace mup
