#pragma once

// Copyright and license terms are in LICENSE.

#include <algorithm>
#include <span>
#include <string>
#include <type_traits>
#include <vector>

#include "muparserx/Error.h"

namespace mup
{

/** \brief Assign the columns of a batch to the variables of a program.
      \param names Sorted names of the variables
      \param columns Receives the data of each variable, unchanged if there is no column for it. Inputs may consist
                     of a single value for all rows.
  */
template <class Column, class T>
void BindColumns(const std::vector<std::string> &names, std::span<const Column> supplied, std::size_t rows,
                 std::vector<std::span<T>> &columns)
{
    std::vector<bool> provided(names.size());
    for (std::size_t i = 0; i < supplied.size(); ++i)
    {
        const auto &column = supplied[i];
        const auto it = i < names.size() && names[i] == column.name
                            ? names.begin() + i
                            : std::lower_bound(names.begin(), names.end(), column.name);
        if (it == names.end() || *it != column.name)
            throw ParserError(ErrorContext(ecGPU_UNKNOWN_COLUMN, -1, std::string(column.name)));
        const auto index = it - names.begin();
        if (provided[index])
            throw ParserError(ErrorContext(ecGPU_DUPLICATE_COLUMN, -1, *it));
        if (column.values.size() != rows && !(std::is_const_v<T> && column.values.size() == 1))
            throw ParserError(ErrorContext(ecGPU_COLUMN_SIZE, -1, *it));
        provided[index] = true;
        columns[index] = column.values;
    }
}

} // namespace mup
