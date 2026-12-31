#pragma once

/** \file
    \brief Definitions of classes used as callbacks for standard postfix operators.
*/

/** \defgroup postop Postfix operator callbacks

  This group lists the objects representing the postfix operators of muParserX.
*/

#include "IOprt.h"
#include "Value.h"
#include "Error.h"


MUP_NAMESPACE_START

  //------------------------------------------------------------------------------
  /** \brief Calculate factorial of a non-negative integer.
      \ingroup postop
  */
  class OprtFact : public IOprtPostfix
  {
  public:

    OprtFact();

    virtual void Eval(ptr_val_type *stack, int argc, int nret) override;
    virtual const char_type* GetDesc() const override;
    virtual IToken* Clone() const override;
  };

  //------------------------------------------------------------------------------
  /** \brief Returns percentage of given number.
      \ingroup postop
  */
  class OprtPercentage : public IOprtPostfix
  {
    public:

      OprtPercentage();

      virtual void Eval(ptr_val_type *stack, int argc, int nret) override;
      virtual const char_type* GetDesc() const override;
      virtual IToken* Clone() const override;
  };
}  // namespace mu
