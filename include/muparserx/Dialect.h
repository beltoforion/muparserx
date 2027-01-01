#pragma once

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

#include <string>
#include <vector>

#include "FwdDecl.h"
#include "Types.h"

namespace mup
{

class IPackage;

std::vector<IPackage *> builtInPackages(unsigned ePackages);

//------------------------------------------------------------------------------
/** \brief The language of the expressions. Nothing else decides how an expression is written and what it means.

    The functions, operators and constants are defined by the packages, the other members are the rules
    of the syntax. A package can replace a function of the previous ones after calling RemoveFun. For your own dialect start with one of the existing ones:

    \code
      Dialect dialect = dialectMatlab();
      dialect.packages.push_back(&myPackage); // derived from IPackage
      ParserX p({.dialect = dialect});
    \endcode
  */
struct Dialect
{
    /** \brief Functions, operators, constants and the formats of values.

        They must exist as long as new parsers are created. \sa builtInPackages
      */
    std::vector<IPackage *> packages = builtInPackages(pckALL_NON_COMPLEX);

    /** \brief The brackets of the index operator: m[1,2] or m(1,2). The other form is an error. */
    EIndexStyle indexStyle = idxBRACKETS;

    /** \brief Index of the first element, either 0 or 1.

        The keyword "end" and the positions returned by max, min, sort and find depend on it too.
      */
    int indexBase = 0;

    /** \brief Boolean values are the numbers 0 and 1, all numbers except 0 are true.

        Otherwise conditions must be boolean values and it is not possible to calculate with them.
        Boolean matrices remain boolean until they are used in a calculation, they can select elements.
      */
    bool numericBool = false;

    /** \brief Types of values that may occur, all others are an error.

        'f' real number, 'c' complex number, 's' string, 'b' boolean, 'm' matrix. 'f' is mandatory.
        With numericBool the result of a comparison is a number, this does not require 'b'.
      */
    std::string types = "fcsbm";

    /** \brief Characters separating statements. Possible are newline, semicolon and comma.

        Commas in brackets separate arguments, semicolons in square brackets the rows of a matrix.
      */
    std::string separators = "\n;";

    /** \brief Characters without a meaning. */
    std::string whitespace = " ";

    /** \brief Starts a comment, which ends at the end of the line. 0 if there are no comments. */
    char comment = '#';

    /** \brief Returns true if values of a type may occur, integers are real numbers.
          \param type Result of IValue::GetType, 'v' is a variable without a value
      */
    bool IsTypeAllowed(char type) const { return type == 'i' || type == 'v' || types.find(type) != std::string::npos; }
};

Dialect dialectStandard(unsigned ePackages = pckALL_NON_COMPLEX);
Dialect dialectMuparser();
Dialect dialectMatlab();

} // namespace mup
