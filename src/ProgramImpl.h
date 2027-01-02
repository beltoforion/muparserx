#pragma once

// Copyright and license terms are in LICENSE.

#include <memory>
#include <string>
#include <vector>

#include "muparserx/ParserBase.h"
#include "muparserx/Program.h"
#include "muparserx/RealProgram.h"
#include "muparserx/RPN.h"
#include "muparserx/Value.h"
#include "muparserx/ValueCache.h"

namespace mup
{

struct Program::Impl
{
    /** \brief How a single point is evaluated. */
    enum class Engine : unsigned char
    {
        none,         ///< Not selected yet, the variables may have no value before the first evaluation
        instructions, ///< RealProgram::EvalInstructions
        expression,   ///< RealProgram::EvalExpression
        general
    };

    /** \brief What calculated the last result. */
    enum class Last : unsigned char
    {
        none,
        real,
        general,
        batch,
        pointwise ///< A batch calculated point by point
    };

    class Pointwise;

    Impl(std::shared_ptr<ParserContext> pContext, const std::string &sExpr, RPN &&bytecode, val_vec_type vValues,
         std::shared_ptr<const IJit> pBackend);
    ~Impl();

    const IValue &Eval(bool bTryReal);
    float_type EvalFloat();
    const IValue &EvalGeneral();
    void Prepare();
    void CreateStack();

    /** \brief The just-in-time compiler for single points. */
    const IJit *GetPointJit() const { return bDeclined ? nullptr : pJit.get(); }

    bool UsesJit() const;
    std::string FindUnsupported() const;

    [[noreturn]] void Error(EErrorCodes eErrc, int nPos = -1, const IToken *pTok = nullptr) const;

    /** \brief Call a function, its errors get the messages of the parser. */
    template <class F> decltype(auto) WithMessages(F fun) const
    {
        try
        {
            return fun();
        }
        catch (const std::bad_alloc &)
        {
            Error(ecOUT_OF_MEMORY);
        }
        catch (ParserError &exc)
        {
            exc.SetMessages(context->options.messages);
            throw;
        }
    }

    RealProgram real; ///< Used instead of rpn if all values are real numbers
    Engine engine = Engine::none;
    bool simple = false; ///< EvalFloat only needs RealProgram::EvalSimple
    Last last = Last::none;
    Value result; ///< Result of real

    std::shared_ptr<ParserContext> context;
    std::string expr;
    RPN rpn;
    val_vec_type values; ///< The values of variables created by the parser
    std::shared_ptr<const IJit> pJit;

    std::unique_ptr<IBatchProgram> pBatch; ///< Created by the backend
    std::unique_ptr<Pointwise> pPointwise; ///< Created when it is needed for the first time
    bool bDeclined = false;                ///< The backend can not translate the expression for batches
    std::string declined;                  ///< The unsupported part of the expression, may be empty

    ValueCache cache;               ///< Recycles the values of the stack and must exist longer
    val_vec_type stack;             ///< Created when EvalGeneral is called for the first time
    std::vector<int> indexedValues; ///< Stack positions of the values being indexed, required by "end"
};

} // namespace mup
