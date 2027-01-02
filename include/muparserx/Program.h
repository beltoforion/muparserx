#pragma once

// Copyright and license terms are in LICENSE.

#include <initializer_list>
#include <memory>
#include <span>
#include <string>
#include <string_view>

#include "IValue.h"
#include "Types.h"
#include "jit/Batch.h"

namespace mup
{

/** \brief A formula prepared for evaluation, created by ParserX::Compile.

    All backends share this interface. A formula the backend can not translate is calculated from its
    bytecode, GetBackend returns what was used.

    \code
      ParserX p;
      p.DefineVar("x", &x);
      Program f = p.Compile("sin(x)", JitCuda{});
      f.Eval({{"x", xs}}, results);
      if (f.GetBackend() != "CUDA")
          std::cout << f.GetFallbackReason() << "\n";
    \endcode

    Changing or deleting the parser does not affect its programs, but the variables bound to it must exist.
    Different programs can be used in several threads at the same time unless they share variables or the
    random numbers of a parser with ParserOptions::seed. A single program can not.
  */
class Program
{
public:
    using Input = BatchInput;
    using Output = BatchOutput;

    /** \brief An empty program. Everything but assigning another one is an error. */
    Program() noexcept;
    Program(Program &&) noexcept;
    Program &operator=(Program &&) noexcept;
    ~Program();

    /** \brief Evaluate a single point using the variables of the parser.
          \return The result, valid until the next evaluation
      */
    const IValue &Eval();

    /** \brief Evaluate a single point, the result must be a real number. Faster than Eval. */
    float_type EvalFloat();

    /** \brief Evaluate one point per result.
          \param inputs Values of all variables read before their first assignment, either one value per point
                        or a single value for all points
          \param results Receives the results of the last statement, boolean values become 0 or 1
          \param outputs Optionally receive the final values of assigned variables

        The variables of the parser are neither read nor changed. An output may use the memory of an input
        with the same size but must not overlap it partially.
      */
    void Eval(std::span<const Input> inputs, std::span<float_type> results, std::span<const Output> outputs = {});
    void Eval(std::initializer_list<Input> inputs, std::span<float_type> results,
              std::initializer_list<Output> outputs = {})
    {
        Eval(std::span(inputs.begin(), inputs.size()), results, std::span(outputs.begin(), outputs.size()));
    }

    /** \brief Name of the backend used by the last evaluation, "Bytecode" if there was none.

        Before the first evaluation this is the requested backend unless it has already declined the formula.
      */
    std::string_view GetBackend() const;

    /** \brief Why the last evaluation did not use the requested backend, empty if it did. */
    std::string GetFallbackReason() const;

    const std::string &GetExpr() const;
    void DumpRPN() const;

private:
    friend class ParserXBase;
    struct Impl;

    explicit Program(std::unique_ptr<Impl> impl) noexcept;
    Impl &Get() const;

    std::unique_ptr<Impl> m_impl;
};

} // namespace mup
