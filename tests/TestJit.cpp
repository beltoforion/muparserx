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

#include <limits>

#include "JitPlayback.h"
#include "Test.h"

namespace mup
{

//---------------------------------------------------------------------------
int ParserTester::TestJit()
{
    int iNumErr = 0;
    *m_stream << "testing just-in-time compilers...";

    const auto check = [&](bool bOk, const char *szWhat) {
        ParserTester::c_iCount++;
        if (!bOk)
        {
            *m_stream << "\n  jit: " << szWhat;
            iNumErr++;
        }
    };

    // The implementation used for testing: (a+b)*b, Nan is reported as "not valid"
    for (bool bFail : {false, true})
    {
        float_type a = 1, b = 2, result = 0;
        auto pComp = JitPlayback(8, bFail).CreateCompiler();
        pComp->Load(0, &a);
        pComp->Calc(roADD, 0, &b);
        pComp->Load(1, &b);
        pComp->Calc(roMUL, 0, 1);
        const int jump = pComp->Jump(IJitCompiler::jcNAN);
        pComp->Return(true);
        pComp->SetJumpTarget(jump);
        pComp->Return(false);
        auto pFun = pComp->Finish();
        check((pFun == nullptr) == bFail, "Finish must fail if this is requested");
        if (!pFun)
            continue;

        check((*pFun)(&result) != 0 && result == 6, "(a+b)*b");
        a = std::numeric_limits<float_type>::quiet_NaN();
        check((*pFun)(&result) == 0 && result == 6, "Nan is not valid and leaves the result alone");
    }

    Assessment(iNumErr);
    return iNumErr;
}

} // namespace mup
