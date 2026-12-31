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
#include "muparserx/FuncStr.h"

#include <cmath>
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <algorithm>
#include <string>
#include <vector>

#include "muparserx/Value.h"
#include "muparserx/Error.h"

#ifdef _MSC_VER
#  define SSCANF sscanf_s
#  define SWSCANF swscanf_s
#else
#  define SSCANF sscanf
#  define SWSCANF swscanf
#endif

MUP_NAMESPACE_START

  //------------------------------------------------------------------------------
  //
  // Strlen function
  //
  //------------------------------------------------------------------------------

  FunStrLen::FunStrLen()
    :ICallback(cmFUNC, _T("strlen"), 1)
  {}

  //------------------------------------------------------------------------------
  void FunStrLen::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
  {
    string_type str = stack[0]->GetString();
    Return(stack, 0, (float_type)str.length());
  }

  //------------------------------------------------------------------------------
  const char_type* FunStrLen::GetDesc() const
  {
    return _T("strlen(s) - Returns the length of the string s.");
  }

  //------------------------------------------------------------------------------
  IToken* FunStrLen::Clone() const
  {
    return new FunStrLen(*this);
  }

  //------------------------------------------------------------------------------
  //
  // ToUpper function
  //
  //------------------------------------------------------------------------------

  FunStrToUpper::FunStrToUpper()
    :ICallback(cmFUNC, _T("toupper"), 1)
  {}

  //------------------------------------------------------------------------------
  void FunStrToUpper::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
  {
    using namespace std;

    string_type str = stack[0]->GetString();
    std::transform(str.begin(), str.end(), str.begin(), ::toupper);

    Return(stack, 0, str);
  }

  //------------------------------------------------------------------------------
  const char_type* FunStrToUpper::GetDesc() const
  {
    return _T("toupper(s) - Converts the string s to uppercase characters.");
  }

  //------------------------------------------------------------------------------
  IToken* FunStrToUpper::Clone() const
  {
    return new FunStrToUpper(*this);
  }

  //------------------------------------------------------------------------------
  //
  // ToLower function
  //
  //------------------------------------------------------------------------------

  FunStrToLower::FunStrToLower()
    :ICallback(cmFUNC, _T("tolower"), 1)
  {}

  //------------------------------------------------------------------------------
  void FunStrToLower::Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
  {
    using namespace std;

    string_type str = stack[0]->GetString();
    std::transform(str.begin(), str.end(), str.begin(), ::tolower);

    Return(stack, 0, str);
  }

  //------------------------------------------------------------------------------
  const char_type* FunStrToLower::GetDesc() const
  {
    return _T("tolower(s) - Converts the string s to lowercase characters.");
  }

  //------------------------------------------------------------------------------
  IToken* FunStrToLower::Clone() const
  {
    return new FunStrToLower(*this);
  }

  //------------------------------------------------------------------------------
  //
  // String to double conversion
  //
  //------------------------------------------------------------------------------

  FunStrToDbl::FunStrToDbl()
    :ICallback(cmFUNC, _T("str2dbl"), 1)
  {}

  //------------------------------------------------------------------------------
  void FunStrToDbl::Eval(ptr_val_type *stack, [[maybe_unused]] int a_iArgc, int /*nret*/)
  {
    assert(a_iArgc==1);
    string_type in;
    double out;   // <- double is intended here, even if float_type is long double.
                  // sscanf does not work with long double when using GCC!

    in = stack[0]->GetString();
    
#ifndef MUP_USE_WIDE_STRING    
    const int num = SSCANF(in.c_str(), "%lf", &out);
#else
    const int num = SWSCANF(in.c_str(), _T("%lf"), &out);
#endif

    if (num != 1)
      throw ParserError(_T("The string is not a number."));

    Return(stack, 0, (float_type)out);
  }

  //------------------------------------------------------------------------------
  const char_type* FunStrToDbl::GetDesc() const
  {
    return _T("str2dbl(s) - Converts the string stored in s into a floating foint value.");
  }

  //------------------------------------------------------------------------------
  IToken* FunStrToDbl::Clone() const
  {
    return new FunStrToDbl(*this);
  }

  //------------------------------------------------------------------------------
  //
  // Formatted output
  //
  //------------------------------------------------------------------------------

  /** \brief Read the width or the precision of a conversion. 
      \return 0 if there is no number
  */
  static int ReadNumber(const string_type &fmt, std::size_t &pos)
  {
    int num = 0;
    for (; fmt[pos] >= '0' && fmt[pos] <= '9'; ++pos)
    {
      num = 10 * num + (fmt[pos] - '0');
      if (num > 999)
        throw ParserError(_T("Width and precision are limited to 999."));
    }

    return num;
  }

  //------------------------------------------------------------------------------
  template<typename T>
  static string_type FormatNumber(const std::string &spec, T val)
  {
    std::vector<char> buf(std::snprintf(nullptr, 0, spec.c_str(), val) + 1);
    std::snprintf(buf.data(), buf.size(), spec.c_str(), val);
    return string_type(buf.begin(), buf.end() - 1);
  }

  //------------------------------------------------------------------------------
  FunFormat::FunFormat()
    :ICallback(cmFUNC, _T("format"), -1)
  {}

  //------------------------------------------------------------------------------
  /** \brief Returns the formatted string. 

    The format string is not passed to printf. A conversion that does not match its argument is an 
    error, it must not cause access to invalid memory.
  */
  void FunFormat::Eval(ptr_val_type *stack, int argc, int /*nret*/)
  {
    if (argc < 1)
      throw ParserError(ErrorContext(ecTOO_FEW_PARAMS, GetExprPos(), GetIdent()));

    const string_type fmt = stack[0]->GetString();
    string_type out;
    int arg = 0;
    for (std::size_t i = 0; i < fmt.length(); ++i)
    {
      if (fmt[i] != '%')
      {
        out += fmt[i];
        continue;
      }

      if (fmt[++i] == '%')
      {
        out += fmt[i];
        continue;
      }

      // %[flags][width][.precision]type
      string_type flags;
      for (; fmt[i] == '-' || fmt[i] == '+' || fmt[i] == ' ' || fmt[i] == '0' || fmt[i] == '#'; ++i)
        flags += fmt[i];

      const std::size_t width = ReadNumber(fmt, i);
      const bool bPrecision = fmt[i] == '.';
      const int precision = bPrecision ? ReadNumber(fmt, ++i) : 0;
      const char_type type = fmt[i];
      if (string_type(_T("diuoxXeEfFgGs")).find(type) == string_type::npos)
        throw ParserError(_T("Invalid conversion in the format string."));

      if (++arg >= argc)
        throw ParserError(_T("There are more conversions than values."));

      const IValue &val = *stack[arg];
      if (type == 's')
      {
        string_type s = (val.GetType() == 's') ? val.GetString() : val.ToString();
        if (bPrecision)
          s = s.substr(0, precision);

        if (s.length() < width)
          s.insert((flags.find('-') != string_type::npos) ? s.length() : 0, width - s.length(), ' ');

        out += s;
        continue;
      }

      const bool bInteger = string_type(_T("diuoxX")).find(type) != string_type::npos;
      if (!val.IsNonComplexScalar() || (bInteger && (!val.IsInteger() || std::abs(val.GetFloat()) >= 9.2e18)))
        throw ParserError(ErrorContext(ecTYPE_CONFLICT_FUN, GetExprPos(), GetIdent(), val.GetType(), bInteger ? 'i' : 'f', arg + 1));

      std::string spec("%");
      for (char_type c : flags)
      {
        // "#" is not defined for decimal numbers
        if (c != '#' || (type != 'd' && type != 'i' && type != 'u'))
          spec += static_cast<char>(c);
      }

      if (width > 0)
        spec += std::to_string(width);

      if (bPrecision)
        spec += "." + std::to_string(precision);

      if (bInteger)
        out += FormatNumber(spec + "ll" + static_cast<char>(type), static_cast<long long>(val.GetFloat()));
      else
        out += FormatNumber(spec + static_cast<char>(type), static_cast<double>(val.GetFloat()));
    }

    if (arg != argc - 1)
      throw ParserError(_T("There are more values than conversions."));

    Return(stack, 0, out);
  }

  //------------------------------------------------------------------------------
  const char_type* FunFormat::GetDesc() const
  {
    return _T("format(s,a,b,...) - Inserts values into the string s, uses the syntax of printf: format(\"%d: %.2f\", 1, 2.5)");
  }

  //------------------------------------------------------------------------------
  IToken* FunFormat::Clone() const
  {
    return new FunFormat(*this);
  }
}  // namespace mu
