#include <cmath>
#include <limits>
#include "muparserx/OprtPostfixCommon.h"

namespace mup
{

//-----------------------------------------------------------
//
// class OprtFact
//
//-----------------------------------------------------------

OprtFact::OprtFact()
    : IOprtPostfix("!")
{}

//-----------------------------------------------------------
void OprtFact::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    // Not limited to the range of int_type
    if (!stack[0]->IsNonComplexScalar() || std::floor(stack[0]->GetFloat()) != stack[0]->GetFloat())
        throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), stack[0]->GetType(), 'i', 1));

    const float_type input = stack[0]->GetFloat();
    if (input < 0)
    {
        throw ParserError(ErrorContext(ecDOMAIN_ERROR, GetExprPos(), GetIdent()));
    }

    float_type result = 1;
    for (float_type i = 1.0; i <= input && !std::isinf(result); i += 1.0)
    {
        result *= i;
    }

    Return(stack, 0, result);
}

//-----------------------------------------------------------
const char *OprtFact::GetDesc() const { return "x! - Returns factorial of a non-negative integer."; }

//-----------------------------------------------------------
IToken *OprtFact::Clone() const { return new OprtFact(*this); }

//-----------------------------------------------------------
//
// class OprtPercentage
//
//-----------------------------------------------------------

OprtPercentage::OprtPercentage()
    : IOprtPostfix("%")
{}

//-----------------------------------------------------------
void OprtPercentage::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
{
    switch (stack[0]->GetType())
    {
    case 'i':
    case 'f':
    {
        float_type input = stack[0]->GetFloat();
        Return(stack, 0, input / 100.0);
        break;
    }
    default:
        throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), stack[0]->GetType(), 'f', 1));
        break;
    }
}

//-----------------------------------------------------------
const char *OprtPercentage::GetDesc() const { return "x% - Returns percentage of integer/float."; }

//-----------------------------------------------------------
IToken *OprtPercentage::Clone() const { return new OprtPercentage(*this); }

} // namespace mup
