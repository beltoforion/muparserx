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
#include "muparserx/Dialect.h"

#include "muparserx/PackageCmplx.h"
#include "muparserx/PackageCommon.h"
#include "muparserx/PackageMatrix.h"
#include "muparserx/PackageNonCmplx.h"
#include "muparserx/PackageStr.h"
#include "muparserx/PackageUnit.h"

namespace mup
{

//------------------------------------------------------------------------------
/** \brief The packages of the standard dialect.
      \param ePackages A combination of EPackages
  */
std::vector<IPackage *> builtInPackages(unsigned ePackages)
{
    std::vector<IPackage *> packages;
    if (ePackages & pckUNIT)
        packages.push_back(PackageUnit::Instance());

    if (ePackages & pckSTRING)
        packages.push_back(PackageStr::Instance());

    if (ePackages & pckCOMPLEX)
        packages.push_back(PackageCmplx::Instance());

    if (ePackages & pckNON_COMPLEX)
        packages.push_back(PackageNonCmplx::Instance());

    if (ePackages & pckCOMMON)
        packages.push_back(PackageCommon::Instance());

    if (ePackages & pckMATRIX)
        packages.push_back(PackageMatrix::Instance());

    return packages;
}

//------------------------------------------------------------------------------
/** \brief The language of muparserx, used by default.
      \param ePackages A combination of EPackages, pckALL_COMPLEX calculates with complex numbers
  */
Dialect dialectStandard(unsigned ePackages) { return {.packages = builtInPackages(ePackages)}; }

} // namespace mup
