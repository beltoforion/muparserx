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
#include "muparserx/PackageCommon.h"

#include "muparserx/ParserBase.h"
#include "muparserx/FuncNonCmplx.h"
#include "muparserx/FuncCommon.h"
#include "muparserx/OprtBinCommon.h"
#include "muparserx/OprtBinShortcut.h"
#include "muparserx/OprtBinAssign.h"
#include "muparserx/OprtPostfixCommon.h"
#include "muparserx/ValReader.h"

/** \brief Pi (what else?). */
#define MUP_CONST_PI 3.141592653589793238462643L

/** \brief The eulerian number. */
#define MUP_CONST_E 2.718281828459045235360287L

namespace mup
{

//------------------------------------------------------------------------------
IPackage *PackageCommon::Instance()
{
    static PackageCommon instance;
    return &instance;
}

//------------------------------------------------------------------------------
void PackageCommon::AddToParser(ParserXBase *pParser)
{
    // Readers that need fancy decorations on their values must
    // be added first (i.e. hex -> "0x...") Otherwise the
    // zero in 0x will be read as a value of zero!
    pParser->AddValueReader(new HexValReader);
    pParser->AddValueReader(new BinValReader);
    pParser->AddValueReader(new DblValReader);
    pParser->AddValueReader(new BoolValReader);

    // Constants
    pParser->DefineConst("pi", (float_type)MUP_CONST_PI);
    pParser->DefineConst("e", (float_type)MUP_CONST_E);

    // Vector
    pParser->DefineFun(new FunNumel());
    pParser->DefineFun(new FunNorm());
    pParser->DefineFun(new FunDot());
    pParser->DefineFun(new FunCross());

    // Generic functions
    pParser->DefineFun(new FunMax());
    pParser->DefineFun(new FunMin());
    pParser->DefineFun(new FunSum());
    pParser->DefineFun(new FunCumsum());
    pParser->DefineFun(new FunProd());
    pParser->DefineFun(new FunMean());
    pParser->DefineFun(new FunMedian());
    pParser->DefineFun(new FunVar());
    pParser->DefineFun(new FunStd());
    pParser->DefineFun(new FunAny());
    pParser->DefineFun(new FunAll());
    pParser->DefineFun(new FunGcd());
    pParser->DefineFun(new FunLcm());
    pParser->DefineFun(new FunNchoosek());
    pParser->DefineFun(new FunBitXor());
    pParser->DefineFun(new FunBitCmp());
    pParser->DefineFun(new FunCart2Pol());
    pParser->DefineFun(new FunPol2Cart());

    // Functions of real numbers
    pParser->DefineFun(new FunRound());
    pParser->DefineFun(new FunFloor());
    pParser->DefineFun(new FunCeil());
    pParser->DefineFun(new FunFix());
    pParser->DefineFun(new FunSign());
    pParser->DefineFun(new FunErf());
    pParser->DefineFun(new FunErfc());
    pParser->DefineFun(new FunGamma());
    pParser->DefineFun(new FunNormPdf());
    pParser->DefineFun(new FunNormCdf());
    pParser->DefineFun(new FunMod());
    pParser->DefineFun(new FunFmod());
    pParser->DefineFun(new FunCbrt());
    pParser->DefineFun(new FunHypot());
    pParser->DefineFun(new FunAtan2());
    pParser->DefineFun(new FunIsNan());
    pParser->DefineFun(new FunIsInf());

    // misc
    pParser->DefineFun(new FunParserID);

    pParser->DefineOprt(new OprtAnd);
    pParser->DefineOprt(new OprtOr);
    pParser->DefineOprt(new OprtShr);
    pParser->DefineOprt(new OprtShl);

    // booloean package
    pParser->DefineOprt(new OprtLE);
    pParser->DefineOprt(new OprtGE);
    pParser->DefineOprt(new OprtLT);
    pParser->DefineOprt(new OprtGT);
    pParser->DefineOprt(new OprtEQ);
    pParser->DefineOprt(new OprtNEQ);
    pParser->DefineOprt(new OprtNEQ("~="));
    //  pParser->DefineOprt(new OprtLogicAnd("and"));  // add logic and with a different identifier
    //  pParser->DefineOprt(new OprtLogicOr("or"));    // add logic and with a different identifier

    // assignement operators
    pParser->DefineOprt(new OprtAssign);
    pParser->DefineOprt(new OprtAssignAdd);
    pParser->DefineOprt(new OprtAssignSub);
    pParser->DefineOprt(new OprtAssignMul);
    pParser->DefineOprt(new OprtAssignDiv);

    // infix operators
    pParser->DefineInfixOprt(new OprtCastToFloat);
    pParser->DefineInfixOprt(new OprtCastToInt);
    pParser->DefineInfixOprt(new OprtNot);
    pParser->DefineInfixOprt(new OprtNot("not"));

    // postfix operators
    pParser->DefinePostfixOprt(new OprtFact);

    // locic short circit operators
    pParser->DefineOprt(new OprtShortcutLogicOrBegin);
    pParser->DefineOprt(new OprtShortcutLogicOrBegin("or"));

    pParser->DefineOprt(new OprtShortcutLogicAndBegin);
    pParser->DefineOprt(new OprtShortcutLogicAndBegin("and"));
}

//------------------------------------------------------------------------------
std::string PackageCommon::GetDesc() const { return ""; }

//------------------------------------------------------------------------------
std::string PackageCommon::GetPrefix() const { return ""; }

} // namespace mup
