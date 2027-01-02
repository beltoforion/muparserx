// Copyright and license terms are in LICENSE.

#include "ProgramImpl.h"

#include <map>
#include <sstream>

#include "jit/BindColumns.h"
#include "muparserx/IOprtBinShortcut.h"
#include "muparserx/Variable.h"
#include "operators/IfThenElse.h"
#include "operators/OprtBinAssign.h"
#include "operators/OprtIndex.h"
#include "ScriptTokens.h"

namespace mup
{

//---------------------------------------------------------------------------
/** \brief Get a number from the result of an expression.
      \param bAcceptBool Boolean values are 0 or 1, otherwise they are an error
  */
static float_type ToNumber(const IValue &val, const std::string &sExpr, bool bAcceptBool)
{
    if (bAcceptBool && val.GetType() == 'b')
        return val.GetBool() ? 1 : 0;

    if (!val.IsNonComplexScalar())
    {
        ErrorContext err;
        err.Expr = sExpr;
        err.Errc = ecTYPE_CONFLICT;
        err.Pos = 0;
        err.Ident = val.ToString();
        err.Type1 = val.GetType();
        err.Type2 = 'f';
        throw ParserError(err);
    }

    return val.GetFloat();
}

//---------------------------------------------------------------------------
//
//  class Program::Impl::Pointwise
//
//---------------------------------------------------------------------------

/** \brief Evaluates a batch point by point with a program using its own variables. */
class Program::Impl::Pointwise
{
public:
    explicit Pointwise(const Impl &program)
        : m_point(program.context, program.expr, program.rpn.Clone(), {}, nullptr)
    {
        if (const IJit *pJit = program.GetPointJit())
            m_point.pJit = pJit->Clone();
        FindColumns();

        // Numbers are faster, but they can not store intermediate results of other types
        m_numbers.resize(m_columns.size());
        for (std::size_t i = 0; i < m_columns.size(); ++i)
            for (Variable *pVar : m_columns[i].tokens)
                *pVar = Variable(&m_numbers[i]);
        m_point.Prepare();
        m_bNumbers = m_point.real.IsValid() && (m_outputNames.empty() || !m_point.real.MayFail());
        if (m_bNumbers)
            return;

        m_values.resize(m_columns.size());
        for (std::size_t i = 0; i < m_columns.size(); ++i)
        {
            m_values[i].SetScalar(0, false);
            for (Variable *pVar : m_columns[i].tokens)
                pVar->Bind(&m_values[i]);
        }
        m_point.Prepare();
    }

    bool UsesJit() const { return m_point.real.UsesJit(); }

    void Eval(std::span<const Input> inputs, std::span<float_type> results, std::span<const Output> outputs)
    {
        // Validate all columns before writing anything
        if (inputs.size() != m_inputNames.size())
            throw ParserError(ErrorContext(ecCOLUMN_COUNT));
        std::vector<std::span<const float_type>> columns(inputs.size());
        std::vector<std::span<float_type>> targets(m_outputNames.size());
        BindColumns(m_inputNames, inputs, results.size(), columns);
        BindColumns(m_outputNames, outputs, results.size(), targets);

        for (std::size_t i = 0; i < results.size(); ++i)
        {
            if (!m_bNumbers)
                ResetValues();
            for (std::size_t k = 0; k < columns.size(); ++k)
                Set(m_inputs[k], columns[k][columns[k].size() == 1 ? 0 : i]);

            // All statements are completed before an output overwrites an input
            float_type result;
            if (!m_point.real.IsValid() || !m_point.real.Eval(result))
                result = ToNumber(m_point.EvalGeneral(), m_point.expr, true);

            for (std::size_t k = 0; k < targets.size(); ++k)
            {
                if (!targets[k].empty())
                    targets[k][i] =
                        m_bNumbers ? m_numbers[m_outputs[k]] : ToNumber(m_values[m_outputs[k]], m_point.expr, true);
            }
            results[i] = result;
        }
    }

private:
    /** \brief A variable and all its occurrences. */
    struct Column
    {
        std::vector<Variable *> tokens;
        bool bInput = false;   ///< Read before the first assignment
        bool bWritten = false; ///< Assigned by a previous statement
        bool bOutput = false;
    };

    void FindColumns()
    {
        std::map<std::string, Column> columns;
        std::vector<Column *> targets; // of the current statement
        for (const ptr_tok_type &tok : m_point.rpn.GetData())
        {
            // The target precedes its right-hand side in the bytecode. In x=x+1,
            // the old x is an input until the entire statement has completed.
            if (tok->GetCode() == cmNEWLINE)
            {
                for (Column *pColumn : targets)
                    pColumn->bWritten = true;
                targets.clear();
            }
            else if (const auto *pAssign = dynamic_cast<const OprtMultiAssign *>(tok.Get()))
            {
                for (const ptr_tok_type &target : pAssign->GetTargets())
                {
                    Column &column = columns[target->GetIdent()];
                    column.tokens.push_back(static_cast<Variable *>(target.Get()));
                    column.bOutput = true;
                    targets.push_back(&column);
                }
            }
            else if (auto *pVar = dynamic_cast<Variable *>(tok.Get()))
            {
                Column &column = columns[pVar->GetIdent()];
                column.tokens.push_back(pVar);
                if (pVar->IsFlagSet(IToken::flTARGET))
                    targets.push_back(&column);
                else if (!column.bWritten)
                    column.bInput = true;
                if (pVar->IsFlagSet(IToken::flTARGET) || pVar->IsFlagSet(IToken::flCHANGED))
                    column.bOutput = true;
            }
        }

        for (auto &[name, column] : columns)
        {
            if (column.bInput)
            {
                m_inputNames.push_back(name);
                m_inputs.push_back(m_columns.size());
            }
            if (column.bOutput)
            {
                m_outputNames.push_back(name);
                m_outputs.push_back(m_columns.size());
            }
            m_columns.push_back(std::move(column));
        }
    }

    void Set(std::size_t i, float_type val)
    {
        if (m_bNumbers)
            m_numbers[i] = val;
        else
            m_values[i].SetScalar(val, false);
    }

    /** \brief Remove the results of the previous point. */
    void ResetValues()
    {
        for (Value &val : m_values)
        {
            // RealProgram can only read numbers. It does not read a variable before its assignment,
            // the general engine must detect this.
            if (m_point.real.IsValid())
                val.SetScalar(0, false);
            else
                val = Value();
        }
    }

    Impl m_point;
    std::vector<Column> m_columns;
    std::vector<std::string> m_inputNames, m_outputNames; ///< Sorted
    std::vector<std::size_t> m_inputs, m_outputs;         ///< The columns belonging to the names
    std::vector<float_type> m_numbers;                    ///< The values of the variables or ...
    std::vector<Value> m_values;                          ///< ... these if a number is not sufficient
    bool m_bNumbers = true;
};

//---------------------------------------------------------------------------
//
//  class Program::Impl
//
//---------------------------------------------------------------------------

Program::Impl::Impl(std::shared_ptr<ParserContext> pContext, const std::string &sExpr, RPN &&bytecode,
                    val_vec_type vValues, std::shared_ptr<const IJit> pBackend)
    : context(std::move(pContext))
    , expr(sExpr)
    , rpn(std::move(bytecode))
    , values(std::move(vValues))
    , pJit(std::move(pBackend))
{
    if (!pJit)
        return;

    try
    {
        pBatch = pJit->CompileBatch(rpn, context->options.optimize, context->options.cse);
    }
    catch (ParserError &exc)
    {
        if (exc.GetCode() != ecBACKEND_UNSUPPORTED)
            throw;
        bDeclined = true;
        declined = exc.GetContext().Ident;
    }
}

//---------------------------------------------------------------------------
Program::Impl::~Impl() = default;

//---------------------------------------------------------------------------
void Program::Impl::Error(EErrorCodes eErrc, int nPos, const IToken *pTok) const
{
    ErrorContext err;
    err.Errc = eErrc;
    err.Pos = nPos;
    err.Expr = expr;
    err.Ident = pTok ? pTok->GetIdent() : "";
    ParserError exc(err);
    exc.SetMessages(context->options.messages);
    throw exc;
}

//---------------------------------------------------------------------------
/** \brief Select the engine for single points. This must wait until the variables have a value. */
void Program::Impl::Prepare()
{
    // The result of an expression consisting of a single variable is the variable itself
    const ParserOptions &options = context->options;
    const bool bReal = options.optimize && real.Compile(rpn, GetPointJit(), options.cse) && rpn.GetSize() > 1;
    if (!bReal)
        engine = Engine::general;
    else
        engine = real.HasInstructions() ? Engine::instructions : Engine::expression;
    simple = real.IsSimple();
}

//---------------------------------------------------------------------------
/** \param bTryReal false if real has already been tried for this evaluation */
const IValue &Program::Impl::Eval(bool bTryReal)
{
    if (engine == Engine::none)
        Prepare();

    float_type val;
    if (bTryReal && engine != Engine::general && real.Eval(val))
    {
        last = Last::real;
        result.SetScalar(val, real.IsBool());
        return result;
    }

    return EvalGeneral();
}

//---------------------------------------------------------------------------
void Program::Impl::CreateStack()
{
    stack.assign(rpn.GetRequiredStackSize(), ptr_val_type());
    for (ptr_val_type &val : stack)
    {
        Value *pValue = new Value;
        pValue->BindToCache(&cache);
        val.Reset(pValue);
    }

    for (const ptr_tok_type &tok : rpn.GetData())
    {
        if (ICallback *pFun = tok->AsICallback())
            pFun->BindToCache(&cache);
    }
}

//---------------------------------------------------------------------------
const IValue &Program::Impl::EvalGeneral()
{
    last = Last::general;
    if (stack.empty())
        CreateStack();
    ptr_val_type *pStack = stack.data();
    const ptr_tok_type *pRPN = &(rpn.GetData()[0]);

    int sidx = -1;
    indexedValues.clear();
    std::size_t lenRPN = rpn.GetSize();
    for (std::size_t i = 0; i < lenRPN; ++i)
    {
        IToken *pTok = pRPN[i].Get();
        ECmdCode eCode = pTok->GetCode();

        switch (eCode)
        {
        case cmNEWLINE: sidx = -1; continue;

        case cmVAL:
        {
            IValue *pVal = static_cast<IValue *>(pTok);

            sidx++;
            MUP_VERIFY(sidx < (int)stack.size());
            if (pVal->IsVariable())
            {
                // Most likely a misspelled name that was created automatically
                if (!static_cast<Variable *>(pVal)->HasValue() && !pVal->IsFlagSet(IToken::flTARGET))
                    Error(ecVARIABLE_WITHOUT_VALUE, pVal->GetExprPos(), pVal);

                pStack[sidx].Reset(pVal);
            }
            else
            {
                ptr_val_type &val = pStack[sidx];
                if (val->IsVariable())
                    val.Reset(cache.CreateFromCache());

                // Neither the slot nor the constant is a variable, both are of type Value
                if (pVal->GetType() != 'v')
                    static_cast<Value &>(*val) = static_cast<const Value &>(*pVal);
                else
                    *val = *pVal;
            }
        }
            continue;

        case cmIO: indexedValues.push_back(sidx); continue;

        case cmIDX_LAST:
        {
            sidx++;
            MUP_VERIFY(sidx < (int)stack.size() && !indexedValues.empty());
            ptr_val_type &val = pStack[sidx];
            if (val->IsVariable())
                val.Reset(cache.CreateFromCache());

            *val = (float_type) static_cast<TokenIndexLast *>(pTok)->GetLast(*pStack[indexedValues.back()],
                                                                             context->options.indexBase);
        }
            continue;

        case cmIC:
        {
            indexedValues.pop_back();
            ICallback *pIdxOprt = static_cast<ICallback *>(pTok);
            int nArgs = pIdxOprt->GetArgsPresent();
            sidx -= nArgs - 1;
            MUP_VERIFY(sidx >= 0);
            pIdxOprt->Eval(&pStack[sidx], nArgs, 1);
        }
            continue;

        case cmSBC:
        case cmOPRT_POSTFIX:
        case cmFUNC:
        case cmOPRT_BIN:
        case cmOPRT_INFIX:
        {
            ICallback *pFun = static_cast<ICallback *>(pTok);
            int nArgs = pFun->GetArgsPresent();
            sidx -= nArgs - 1;

            // most likely cause: Comma in if-then-else sum(false?1,0,0:3)
            if (sidx < 0)
            {
                ErrorContext err;
                err.Expr = expr;
                err.Errc = ecUNEXPECTED_COMMA;
                err.Pos = (int)expr.size();
                throw ParserError(err);
            }

            try
            {
                pFun->Eval(&pStack[sidx], nArgs, pFun->GetRetsPresent());
            }
            catch (ParserError &exc)
            {
                // These error codes are more specific than ecEVAL but lack the position
                if (exc.GetCode() == ecTOO_FEW_PARAMS || exc.GetCode() == ecDOMAIN_ERROR ||
                    exc.GetCode() == ecSINGULAR_MATRIX || exc.GetCode() == ecOVERFLOW ||
                    exc.GetCode() == ecINVALID_NUMBER_OF_PARAMETERS || exc.GetCode() == ecASSIGNMENT_TO_VALUE)
                {
                    exc.GetContext().Pos = pFun->GetExprPos();
                    throw;
                }
                else
                {
                    ErrorContext err;
                    err.Expr = expr;
                    err.Ident = pFun->GetIdent();
                    err.Errc = ecEVAL;
                    err.Pos = pFun->GetExprPos();
                    exc.SetMessages(context->options.messages);
                    err.Hint = exc.GetMsg();
                    throw ParserError(err);
                }
            }
            catch (MatrixError & /*exc*/)
            {
                ErrorContext err;
                err.Expr = expr;
                err.Ident = pFun->GetIdent();
                err.Errc = ecMATRIX_DIMENSION_MISMATCH;
                err.Pos = pFun->GetExprPos();
                throw ParserError(err);
            }
        }
            continue;

        case cmIF:
            MUP_VERIFY(sidx >= 0);
            if (pStack[sidx--]->GetBool() == false)
                i += static_cast<TokenIfThenElse *>(pTok)->GetOffset();
            continue;

        case cmELSE: i += static_cast<TokenIfThenElse *>(pTok)->GetOffset(); continue;

        case cmENDIF: continue;

        case cmSHORTCUT_BEGIN:
            if (pTok->AsIPrecedence()->GetPri() == prLOGIC_OR)
            {
                // occur short circuit feature
                if (pStack[sidx]->GetBool() == true)
                {
                    i += static_cast<IOprtBinShortcut *>(pTok)->GetOffset();
                }
                else
                {
                    // pop stack ,becuase this value had used
                    --sidx;
                }
            }
            else // logic and
            {
                // occur short circuit feature
                if (pStack[sidx]->GetBool() == false)
                {
                    i += static_cast<IOprtBinShortcut *>(pTok)->GetOffset();
                }
                else
                {
                    // pop stack ,becuase this value had used
                    --sidx;
                }
            }
            continue;

        case cmSHORTCUT_END:
            pStack[sidx]->GetBool(); // the second operand must be boolean too
            continue;

        default: Error(ecINTERNAL_ERROR);
        } // switch token
    } // for all RPN tokens

    return *pStack[0];
}

//---------------------------------------------------------------------------
/** \brief Returns true if the last evaluation used the backend. */
bool Program::Impl::UsesJit() const
{
    switch (last)
    {
    case Last::none: return pJit && !bDeclined;
    case Last::real: return real.UsesJit();
    case Last::batch: return true;
    case Last::pointwise: return pPointwise->UsesJit();
    default: return false;
    }
}

//---------------------------------------------------------------------------
/** \brief Find the part of the expression which most likely prevents the translation. */
std::string Program::Impl::FindUnsupported() const
{
    for (const ptr_tok_type &tok : rpn.GetData())
    {
        const ICallback *pFun = tok->AsICallback();
        if (pFun && pFun->GetRealForm().eOp == roNONE)
            return pFun->GetCode() == cmSBC || pFun->GetCode() == cmIC ? "[]" : pFun->GetIdent();
    }

    return {};
}

//---------------------------------------------------------------------------
//
//  class Program
//
//---------------------------------------------------------------------------

Program::Program() noexcept = default;
Program::Program(std::unique_ptr<Impl> impl) noexcept
    : m_impl(std::move(impl))
{}
Program::Program(Program &&) noexcept = default;
Program &Program::operator=(Program &&) noexcept = default;
Program::~Program() = default;

//---------------------------------------------------------------------------
[[noreturn]] static void ThrowEmpty() { throw ParserError(ErrorContext(ecEMPTY_PROGRAM)); }

//---------------------------------------------------------------------------
inline Program::Impl &Program::Get() const
{
    if (!m_impl) [[unlikely]]
        ThrowEmpty();

    return *m_impl;
}

//---------------------------------------------------------------------------
const IValue &Program::Eval()
{
    Impl &impl = Get();
    return impl.WithMessages([&]() -> const IValue & {
        // Call the real evaluator directly on repeated evaluations
        const bool bReal = impl.engine == Impl::Engine::instructions;
        float_type val;
        if (bReal && impl.real.EvalInstructions(val))
        {
            impl.last = Impl::Last::real;
            impl.result.SetScalar(val, impl.real.IsBool());
            return impl.result;
        }

        return impl.Eval(!bReal);
    });
}

//---------------------------------------------------------------------------
float_type Program::EvalFloat()
{
    Impl &impl = Get();

    // The most frequent case ends with a jump to the last function, everything else is much slower anyway
    if (impl.simple) [[likely]]
    {
        impl.last = Impl::Last::real;
        return impl.real.EvalSimple();
    }

    return impl.EvalFloat();
}

//---------------------------------------------------------------------------
float_type Program::Impl::EvalFloat()
{
    return WithMessages([&] {
        const bool bReal = real.HasInstructions() && !real.IsBool();
        float_type val;
        if (bReal && real.EvalInstructions(val))
        {
            last = Last::real;
            return val;
        }

        // If this failed the general engine is used for this call only
        return ToNumber(Eval(!bReal), expr, false);
    });
}

//---------------------------------------------------------------------------
void Program::Eval(std::span<const Input> inputs, std::span<float_type> results, std::span<const Output> outputs)
{
    Impl &impl = Get();
    impl.WithMessages([&] {
        if (impl.pBatch)
        {
            impl.pBatch->Eval(inputs, results, outputs);
            impl.last = Impl::Last::batch;
            return;
        }

        if (!impl.pPointwise)
            impl.pPointwise = std::make_unique<Impl::Pointwise>(impl);
        impl.pPointwise->Eval(inputs, results, outputs);
        impl.last = Impl::Last::pointwise;
    });
}

//---------------------------------------------------------------------------
std::string_view Program::GetBackend() const
{
    const Impl &impl = Get();
    return impl.UsesJit() ? impl.pJit->GetName() : "Bytecode";
}

//---------------------------------------------------------------------------
std::string Program::GetFallbackReason() const
{
    const Impl &impl = Get();
    if (!impl.pJit || impl.UsesJit())
        return {};

    ErrorContext err(ecBACKEND_UNSUPPORTED);
    if (impl.bDeclined)
        err.Hint = impl.declined.empty() ? impl.FindUnsupported() : impl.declined;
    else if (!impl.context->options.optimize)
        err.Errc = ecBACKEND_NO_OPTIMIZER;
    else if (impl.pBatch && impl.real.IsValid())
        err.Errc = ecBACKEND_BATCH_ONLY;
    else
        err.Hint = impl.FindUnsupported();

    // Nothing is wrong with the expression, the reason must be a value
    const bool bPoint = impl.last == Impl::Last::general && impl.rpn.GetSize() > 1;
    if (err.Errc == ecBACKEND_UNSUPPORTED && bPoint && err.Hint.empty() && impl.real.UsesJit())
        err.Errc = ecBACKEND_NO_NUMBER;

    if (!err.Hint.empty())
        err.Hint.insert(0, ": ");
    ParserError exc(err);
    exc.SetMessages(impl.context->options.messages);
    return exc.GetMsg();
}

//---------------------------------------------------------------------------
/** \brief Returns the formula. */
const std::string &Program::GetExpr() const { return Get().expr; }

//---------------------------------------------------------------------------
/** \brief Write the bytecode to the console, for debugging only. */
void Program::DumpRPN() const { Get().rpn.AsciiDump(); }

} // namespace mup
