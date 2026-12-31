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
#include "muparserx/PackageUnit.h"
#include "muparserx/StringConversionHelper.h"
#include "muparserx/ValReader.h"

#include "muparserx/ParserBase.h"


MUP_NAMESPACE_START

//------------------------------------------------------------------------------
bool UnitValReader::IsValue(const char_type *a_szExpr, int &a_iPos, Value &a_Val)
{
  // ParseDouble accepts names like "inf" too
  const char_type *szExpr = a_szExpr + a_iPos;
  if (szExpr[0] != '.' && (szExpr[0] < '0' || szExpr[0] > '9'))
    return false;

  bool stat;
  int len;
  float_type val;
  int pos = a_iPos;
  Value bin;
  if (BinValReader().IsValue(a_szExpr, pos, bin))
  {
    val = bin.GetFloat();
    len = pos - a_iPos;
  }
  else
  {
    val = StringConversionHelper<char_type>::ParseDouble(szExpr, len, stat);
    if (!stat)
      return false;
  }

  switch (szExpr[len])
  {
  case 'n': val *= (float_type)1e-9; break;
  case 'u': val *= (float_type)1e-6; break;
  case 'm': val *= (float_type)1e-3; break;
  case 'k': val *= (float_type)1e3;  break;
  case 'M': val *= (float_type)1e6;  break;
  case 'G': val *= (float_type)1e9;  break;
  default:  return false;
  }

  // "5mm" is not a number with a prefix
  const char_type next = szExpr[len + 1];
  if (next == '_' || (next >= '0' && next <= '9') || (next >= 'a' && next <= 'z') || (next >= 'A' && next <= 'Z'))
    return false;

  a_iPos += len + 1;
  a_Val = val;
  return true;
}

//------------------------------------------------------------------------------
IValueReader* UnitValReader::Clone(TokenReader *pTokenReader) const
{
  IValueReader *pReader = new UnitValReader(*this);
  pReader->SetParent(pTokenReader);
  return pReader;
}

//------------------------------------------------------------------------------
std::unique_ptr<PackageUnit> PackageUnit::s_pInstance;

//------------------------------------------------------------------------------
IPackage* PackageUnit::Instance()
{
  if (s_pInstance.get()==nullptr)
  {
    s_pInstance.reset(new PackageUnit);
  }

  return s_pInstance.get();
}

//------------------------------------------------------------------------------
void PackageUnit::AddToParser(ParserXBase *pParser)
{
  pParser->AddValueReader(new UnitValReader);
}

//------------------------------------------------------------------------------
string_type PackageUnit::GetDesc() const
{
  return _T("Numbers with an SI prefix: 5k, 2.5m");
}

//------------------------------------------------------------------------------
string_type PackageUnit::GetPrefix() const
{
  return _T("");
}

MUP_NAMESPACE_END
