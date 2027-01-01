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

#include "muparserx/Parser.h"

//--- Standard includes ----------------------------------------------------
#include <cmath>
#include <algorithm>
#include <numeric>

//--- Parser framework -----------------------------------------------------
#include "muparserx/PackageUnit.h"
#include "muparserx/PackageStr.h"
#include "muparserx/PackageCmplx.h"
#include "muparserx/PackageNonCmplx.h"
#include "muparserx/PackageCommon.h"
#include "muparserx/PackageMatrix.h"

using namespace std;

/** \brief Namespace for mathematical applications. */
namespace mup
{

//---------------------------------------------------------------------------
ParserX::ParserX(unsigned ePackages)
    : ParserX(ParserOptions{.packages = ePackages})
{}

//---------------------------------------------------------------------------
/** \brief Constructor.

    Call ParserXBase class constructor and initiate function, operator
    and constant initialization.
  */
ParserX::ParserX(const ParserOptions &options)
    : ParserXBase(options)
{
    const unsigned ePackages = options.packages;

    DefineNameChars("0123456789_abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ");
    DefineOprtChars("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ+-*^/\\.?<>=#!$%&|~'_µ{}");
    DefineInfixOprtChars("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ()/+-*^?<>=#!$%&|~'_");

    if (ePackages & pckUNIT)
        AddPackage(PackageUnit::Instance());

    if (ePackages & pckSTRING)
        AddPackage(PackageStr::Instance());

    if (ePackages & pckCOMPLEX)
        AddPackage(PackageCmplx::Instance());

    if (ePackages & pckNON_COMPLEX)
        AddPackage(PackageNonCmplx::Instance());

    if (ePackages & pckCOMMON)
        AddPackage(PackageCommon::Instance());

    if (ePackages & pckMATRIX)
        AddPackage(PackageMatrix::Instance());

    // The built-in callbacks have no side effects, except for rand
    for (auto *pMap : {&m_FunDef, &m_PostOprtDef, &m_InfixOprtDef})
    {
        for (auto &item : *pMap)
        {
            if (!item.second->IsFlagSet(IToken::flVOLATILE))
                item.second->AddFlags(IToken::flPURE);
        }
    }
    for (auto &item : m_OprtDef)
        item.second->AddFlags(IToken::flPURE);
}

//------------------------------------------------------------------------------
void ParserX::ResetErrorMessageProvider(ParserMessageProviderBase *pProvider) { ParserErrorMsg::Reset(pProvider); }

} // namespace mup
