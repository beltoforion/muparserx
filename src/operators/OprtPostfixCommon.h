#pragma once

/** \file
    \brief Definitions of classes used as callbacks for standard postfix operators.
*/

/** \defgroup postop Postfix operator callbacks

  This group lists the objects representing the postfix operators of muParserX.
*/

#include "muparserx/IOprt.h"
#include "muparserx/Value.h"
#include "muparserx/Error.h"

namespace mup
{

//------------------------------------------------------------------------------
/** \brief Calculate factorial of a non-negative integer.
      \ingroup postop
  */
class OprtFact : public IOprtPostfix
{
public:
    OprtFact();

    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};

//------------------------------------------------------------------------------
/** \brief Returns percentage of given number.
      \ingroup postop
  */
class OprtPercentage : public IOprtPostfix
{
public:
    OprtPercentage();

    void Eval(ptr_val_type *stack, int argc, int nret) override;
    const char *GetDesc() const override;
    IToken *Clone() const override;
};
} // namespace mup
