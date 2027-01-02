/** \file
    \brief Definition of basic types used by muParserX

<pre>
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
</pre>
*/
#pragma once

//--- Standard include ------------------------------------------------------
#include <string>
#include <iostream>
#include <sstream>
#include <vector>
#include <map>
#include <complex>
#include <algorithm>
#include <cassert>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <type_traits>

//--- muParserX framework ---------------------------------------------------
#include "SortPred.h" // We need the string utils sorting predicates
#include "Defines.h"
#include "MatrixError.h"

namespace mup
{

// Forward declarations
class IValueReader;
class IOprtBin;
class IOprtPostfix;
class IOprtInfix;
class IFunction;
class IToken;
class ICallback;
class IValue;
class ParserXBase;
class Value;
class Matrix;
class Variable;
class TokenReader;
class IOprtBinShortcut;

// smart pointer types
template <typename T> class TokenPtr;

/** \brief Type of a managed pointer storing parser tokens. */
using ptr_tok_type = TokenPtr<IToken>;

/** \brief Type of a managed pointer storing callback tokens. */
using ptr_cal_type = TokenPtr<ICallback>;

/** \brief Type of a managed pointer storing value tokens. */
using ptr_val_type = TokenPtr<IValue>;

/** \brief Type of a managed pointer storing binary operator tokens. */
using ptr_binop_type = TokenPtr<IOprtBin>;

/** \brief Type for a vector of tokens. */
using token_vec_type = std::vector<ptr_tok_type>;

/** \brief Type for a vector of value items. */
using val_vec_type = std::vector<ptr_val_type>;

// parser type definitions

/** \brief Parser datatype for floating point value.

      Defined by the CMake option MUPARSERX_LONG_DOUBLE. The library and the program using it must agree on it.
*/
#ifdef MUP_LONG_DOUBLE
using float_type = long double;
#else
using float_type = double;
#endif

/** \brief Parser datatype for integer values. */
using int_type = std::int64_t;

/** \brief Integers that are not an int_type. They are converted explicitly, otherwise "Value v = 1;" is ambiguous. */
template <typename T>
concept other_int_type =
    std::is_integral_v<T> && !std::is_same_v<T, int_type> && !std::is_same_v<T, bool> && !std::is_same_v<T, char>;

/** \brief Read a floating point number, works like strtod. */
inline float_type ParseFloat(const char *szNum, char **szEnd)
{
#ifdef MUP_LONG_DOUBLE
    return std::strtold(szNum, szEnd);
#else
    return std::strtod(szNum, szEnd);
#endif
}

/** \brief Convert a floating point value to an integer.

      The result is the smallest integer if the value is out of range. (A cast would be undefined behavior)
*/
inline int_type ToInteger(float_type v)
{
    const int_type nMin = (std::numeric_limits<int_type>::min)();
    return (v >= (float_type)nMin && v < -(float_type)nMin) ? (int_type)v : nMin;
}

/** \brief Calculate the power of two numbers.

      Small integer powers are products. This is faster than std::pow, the last digits may differ.
*/
inline float_type Power(float_type a, float_type b)
{
    if (!(b >= 1 && b <= 16) || b != (int)b)
        return std::pow(a, b);

    // The same order as in the products created by the class RealProgram
    if (b == 4)
        return a * a * a * a;

    float_type res = 1;
    for (int n = (int)b;; a *= a)
    {
        if (n & 1)
            res *= a;

        n >>= 1;
        if (n == 0)
            return res;
    }
}

/** \brief The basic type used for representing complex numbers. */
using cmplx_type = std::complex<float_type>;

/** \brief The parsers underlying matrix type. */
using matrix_type = Matrix;

/** \brief Type of a vector holding pointers to value reader objects. */
using readervec_type = std::vector<IValueReader *>;

/** \brief type for the parser variable storage. */
using var_maptype = std::map<std::string, ptr_tok_type>;

/** \brief type of a container used to store parser values.  */
using val_maptype = std::map<std::string, ptr_tok_type>;

/** \brief Type of a container that binds Callback object pointer
         to operator identifiers. */
using fun_maptype = std::map<std::string, ptr_tok_type>;

/** \brief Type of a container that short circuit operator object pointer*/
using oprt_bin_shortcut_maptype = std::map<std::string, ptr_tok_type>;

/** \brief Type of a container that binds Callback object pointer
         to operator identifiers.
*/
using oprt_bin_maptype = std::map<std::string, ptr_tok_type, su::pred::SortByLength<std::string>>;

/** \brief Type of a map for storing postfix operators by their name. */
using oprt_pfx_maptype = std::map<std::string, ptr_tok_type>;

/** \brief Type of a map for storing infix operators by their name. */
using oprt_ifx_maptype = std::map<std::string, ptr_tok_type>;

//------------------------------------------------------------------------------
/** \brief Bytecode values.
      \attention The order of the operator entries must match the order in
         ParserXBase::c_DefaultOprt!
  */
enum class ECmdCode
{
    // The following are codes for built in binary operators
    // apart from built in operators the user has the opportunity to
    // add user defined operators.
    cmBO,             ///< Operator item:  opening bracket
    cmBC,             ///< Operator item:  closing bracket
    cmIO,             ///< Operator item:  index operator opening
    cmIC,             ///< Operator item:  index operator closing
    cmSBO,            ///< Operator item:  square bracket (opening a matrix literal)
    cmSBC,            ///< Operator item:  square bracket (closing a matrix literal)
    cmARG_SEP,        ///< Operator item:  comma
    cmIF,             ///< Ternary if then else operator
    cmELSE,           ///< Ternary if then else operator
    cmENDIF,          ///< Ternary if then else operator
    cmVAL,            ///< value item
    cmFUNC,           ///< Code for a function item
    cmOPRT_BIN,       ///< Binary operator
    cmOPRT_INFIX,     ///< Infix operator
    cmOPRT_POSTFIX,   ///< Postfix operator
    cmSHORTCUT_BEGIN, ///< Short circuit operator && / ||
    cmSHORTCUT_END,   ///< Short circuit operator && / ||
    cmEOE,            ///< End of expression

    cmNEWLINE, ///< Newline

    // misc codes
    cmIDX_LAST, ///< The last valid index, "end" in "v(end)"
    cmUNKNOWN,  ///< uninitialized item
    cmCOUNT     ///< Dummy entry for counting the enum values
}; // ECmdCode
using enum ECmdCode;

//------------------------------------------------------------------------------
/** \brief Strings assigned to the enum codes of ECmdCode.

      Used for debugging purposes only.
  */
extern const char *g_sCmdCode[];

//------------------------------------------------------------------------------
/** \brief The brackets used by the index operator.
    \sa ParserOptions::indexStyle
*/
enum class EIndexStyle
{
    idxPARENTHESES, ///< m(1,2), the syntax of MATLAB
    idxBRACKETS     ///< m[1,2], the default. Square brackets are used for matrix literals too
};
using enum EIndexStyle;

//------------------------------------------------------------------------------
/** \brief The built-in functions and operators.
    \sa ParserOptions::packages
*/
enum EPackages
{
    pckCOMMON = 1 << 0,
    pckUNIT = 1 << 1,
    pckCOMPLEX = 1 << 2,
    pckNON_COMPLEX = 1 << 3,
    pckSTRING = 1 << 4,
    pckMATRIX = 1 << 5,
    pckALL_COMPLEX = pckCOMMON | pckCOMPLEX | pckSTRING | pckUNIT | pckMATRIX,
    pckALL_NON_COMPLEX = pckCOMMON | pckNON_COMPLEX | pckSTRING | pckUNIT | pckMATRIX
};

//------------------------------------------------------------------------------
/** \brief Syntax codes.

    The syntax codes control the syntax check done during the first time parsing of
    the expression string. They are flags that indicate which tokens are allowed next
    if certain tokens are identified.
  */
enum ESynCodes
{
    noBO = 1 << 0,    ///< to avoid i.e. "cos(7)("
    noBC = 1 << 1,    ///< to avoid i.e. "sin)" or "()"
    noIO = 1 << 2,    ///< An opening bracket "(" does not start an index
    noSBC = 1 << 3,   ///< No closing square bracket "]"
    noVAL = 1 << 6,   ///< to avoid i.e. "tan 2" or "sin(8)3.14"
    noVAR = 1 << 7,   ///< to avoid i.e. "sin a" or "sin(8)a"
    noCOMMA = 1 << 8, ///< to avoid i.e. ",," or "+," ...
    noFUN = 1 << 9,   ///< to avoid i.e. "sqrt cos" or "(1)sin"
    noOPT = 1 << 10,  ///< to avoid i.e. "(+)"
    noPFX = 1 << 11,  ///< to avoid i.e. "(5!!)" "sin!"
    noIFX = 1 << 12,  ///< to avoid i.e. "++4" "!!4"
    noEND = 1 << 13,  ///< to avoid unexpected end of expression
    noIF = 1 << 14,
    noELSE = 1 << 15,
    noNEWLINE = 1 << 16, ///< to avoid i.e. "a+\nb" or "sin(\na)"

    sfSTART_OF_LINE = noOPT | noBC | noPFX | noCOMMA | noIO | noSBC | noIF | noELSE,
    sfALLOW_NONE = ~0 ///< All of he above flags set
};

//------------------------------------------------------------------------------
/** \brief Binary operator associativity values. */
enum class EOprtAsct
{
    oaNONE = 0,
    oaLEFT = 1,
    oaRIGHT = 2
};
using enum EOprtAsct;

//------------------------------------------------------------------------------
/** \brief Parser operator precedence values.

    These are predefined values for the operator precedence.
  */
enum EOprtPrecedence
{
    // assignment operators
    prASSIGN = -1,

    // if-then-else
    prIF_THEN_ELSE = 0,

    // binary operators
    prLOGIC_OR = 1,
    //  prLOGIC_XOR    =  2,
    prLOGIC_AND = 3,
    prBIT_OR = 4,
    prBIT_XOR = 5,
    prBIT_AND = 6,

    prRELATIONAL1 = 7, ///< For "==", "!="
    prRELATIONAL2 = 8, ///< Relational operators "<", "<=", ">", ">="
    prSHIFT = 9,       ///< Shift operators "<<", ">>"

    prCOLON = 10, ///< Colon operator

    prADD_SUB = 11, ///< addition
    prMUL_DIV = 12, ///< multiplication/division
    prPOW = 13,     ///< power operator priority (highest)

    // infix operators
    prINFIX = 12,  ///< Signs have a higher priority than ADD_SUB, but lower than power operator
    prPOSTFIX = 12 ///< Postfix operator priority (currently unused)
};

/** \brief Error codes.

    This is the complete list of all error codes used by muparserx
  */
enum class EErrorCodes
{
    // Expression syntax errors
    ecUNEXPECTED_OPERATOR = 0, ///< Unexpected binary operator found
    ecUNASSIGNABLE_TOKEN = 1,  ///< Token cant be identified.
    ecUNEXPECTED_EOF = 2,      ///< Unexpected end of expression. (Example: "2+sin(")
    ecUNEXPECTED_COMMA = 3,    ///< An unexpected comma has been found. (Example: "1,23")
    ecUNEXPECTED_VAL = 4,      ///< An unexpected value token has been found
    ecUNEXPECTED_VAR = 5,      ///< An unexpected variable token has been found
    ecUNEXPECTED_PARENS = 6,   ///< Unexpected Parenthesis, opening or closing
    ecUNEXPECTED_STR = 7,      ///< A string has been found at an inapropriate position
    ecUNEXPECTED_CONDITIONAL = 8,
    ecUNEXPECTED_NEWLINE = 9,
    ecSTRING_EXPECTED = 10, ///< A string function has been called with a different type of argument
    ecVAL_EXPECTED = 11,    ///< A numerical function has been called with a non value type of argument
    ecMISSING_PARENS = 12,  ///< Missing parens. (Example: "3*sin(3")
    ecMISSING_ELSE_CLAUSE = 13,
    ecMISPLACED_COLON = 14,
    ecUNEXPECTED_FUN = 15,      ///< Unexpected function found. (Example: "sin(8)cos(9)")
    ecUNTERMINATED_STRING = 16, ///< unterminated string constant. (Example: "3*valueof("hello)")
    ecTOO_MANY_PARAMS = 17,     ///< Too many function parameters
    ecTOO_FEW_PARAMS = 18,      ///< Too few function parameters. (Example: "ite(1<2,2)")
    ecTYPE_CONFLICT = 19,       ///< Generic type conflict
    ecTYPE_CONFLICT_FUN = 20,   ///< Function argument type conflict.
    ecTYPE_CONFLICT_IDX = 21,   ///< Function argument type conflict.
    ecINVALID_TYPE = 22,
    ecINVALID_TYPECAST = 23,         ///< Invalid Value token cast.
    ecARRAY_SIZE_MISMATCH = 24,      ///< Array size mismatch during a vector operation
    ecNOT_AN_ARRAY = 25,             ///< Using the index operator on a scalar variable
    ecUNEXPECTED_SQR_BRACKET = 26,   ///< Invalid use of the index operator
    ecUNEXPECTED_CURLY_BRACKET = 27, ///< Invalid use of the index operator

    ecINVALID_NAME = 28,      ///< Invalid function, variable or constant name.
    ecBUILTIN_OVERLOAD = 29,  ///< Trying to overload builtin operator
    ecINVALID_FUN_PTR = 30,   ///< Invalid callback function pointer
    ecINVALID_VAR_PTR = 31,   ///< Invalid variable pointer
    ecINVALID_PARAMETER = 32, ///< Invalid function parameter
    ecINVALID_NUMBER_OF_PARAMETERS = 33,

    ecNAME_CONFLICT = 34,       ///< Name conflict
    ecOPT_PRI = 35,             ///< Invalid operator priority
    ecASSIGNMENT_TO_VALUE = 36, ///< Assignment to operator (3=4 instead of a=4)

    //
    ecDOMAIN_ERROR = 37, ///< Trying to use func/oprtr with out-of-domain input args
    ecDIV_BY_ZERO = 38,  ///< Division by zero (currently unused)
    ecGENERIC = 39,      ///< Generic error

    ecINDEX_OUT_OF_BOUNDS = 40, ///< Array index is out of bounds
    ecINDEX_DIMENSION = 41,
    ecMISSING_SQR_BRACKET = 42, ///< The index operator was not closed properly (i.e. "v[3")
    ecMISSING_CURLY_BRACKET = 43,
    ecEVAL = 44,     ///< Error while evaluating function / operator
    ecOVERFLOW = 45, ///< Overflow (possibly) occurred

    // Matrix errors
    ecMATRIX_DIMENSION_MISMATCH = 46,

    // string related errors
    ecUNKNOWN_ESCAPE_SEQUENCE = 47,

    // already-defined item errors
    ecVARIABLE_DEFINED = 48, ///< Variable is already defined
    ecCONSTANT_DEFINED = 49, ///< Constant is already defined
    ecFUNOPRT_DEFINED = 50,  ///< Function/operator is already defined

    // internal errors
    ecINTERNAL_ERROR = 51, ///< Internal error of any kind.

    ecMULTI_ASSIGN = 52,    ///< Invalid right hand side of a multiple assignment
    ecOUT_OF_MEMORY = 53,   ///< Out of memory
    ecSINGULAR_MATRIX = 54, ///< A matrix is singular or close to singular

    ecSTRING_NO_NUMBER = 55,       ///< A string can not be converted to a number
    ecFORMAT_WIDTH = 56,           ///< format: width or precision are too large
    ecFORMAT_CONVERSION = 57,      ///< format: unknown conversion
    ecFORMAT_TOO_FEW_VALUES = 58,  ///< format: more conversions than values
    ecFORMAT_TOO_MANY_VALUES = 59, ///< format: more values than conversions
    ecBINARY_OVERFLOW = 60,        ///< A binary number has too many digits
    ecMATRIX_TOO_LARGE = 61,       ///< A matrix has too many elements
    ecEXPRESSION_TOO_LONG = 62,    ///< The expression has too many characters
    ecNOT_PRINTABLE = 63,          ///< The expression has no printable characters
    ecINVALID_INDEX_BASE = 64,     ///< ParserOptions::indexBase is neither 0 nor 1
    ecVARIABLE_WITHOUT_VALUE = 65, ///< A variable is read before a value was assigned to it

    ecBACKEND_UNSUPPORTED = 66, ///< Thrown by IJit::CompileBatch, Program::GetFallbackReason returns the message
    ecGPU_DRIVER = 67,
    ecGPU_COMPILER = 68,
    ecGPU_ARCH = 69,
    ecEMPTY_PROGRAM = 70,
    ecCOLUMN_COUNT = 71,
    ecUNKNOWN_COLUMN = 72,
    ecDUPLICATE_COLUMN = 73,
    ecCOLUMN_SIZE = 74,
    ecGPU_TOO_LARGE = 75,
    ecBACKEND_BATCH_ONLY = 76,   ///< Only used by Program::GetFallbackReason
    ecBACKEND_NO_NUMBER = 77,    ///< Only used by Program::GetFallbackReason
    ecBACKEND_NO_OPTIMIZER = 78, ///< Only used by Program::GetFallbackReason

    // The last two are special entries
    ecCOUNT,         ///< This is no error code, It just stores just the total number of error codes
    ecUNDEFINED = -1 ///< Undefined message, placeholder to detect unassigned error messages
};
using enum EErrorCodes;

/** \brief The stream used for messages. */
inline std::ostream &console() { return std::cout; }

/** \brief The stream used for input. */
inline std::istream &console_in() { return std::cin; }

} // namespace mup
