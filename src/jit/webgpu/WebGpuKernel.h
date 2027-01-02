#pragma once

// Copyright and license terms are in LICENSE.

#include <memory>
#include <string>
#include <vector>

#include "muparserx/RealProgram.h"

namespace mup
{

/** \brief An expression translated for the GPU and for the CPU, which calculates the points the GPU can not handle. */
struct WebGpuKernel
{
    /// Written instead of the result if the CPU must calculate the point, a valid result is always finite
    static constexpr const char *INVALID = "0x7fc00000u";

    /** The buffer "data" contains the number of rows and the position of the results. For each of names follow the
        position of its values and a mask for the row, which is 0 if there is a single value for all rows. Then come
        the values, the result and outputs. */
    std::string source;
    std::vector<std::string> names;
    std::vector<std::string> outputs;

    RealProgram cpu;
    std::vector<std::unique_ptr<Value>> variables;
    std::vector<Value *> inputs;  ///< The variables belonging to names
    std::vector<Value *> targets; ///< The variables belonging to outputs
};

} // namespace mup
