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
#pragma once

#include <string>
#include <numeric> // for accumulate
#include "muparserx/Parser.h"
#include "../src/operators/OprtBinCommon.h"
#include "muparserx/jit/IJit.h"

namespace mup
{

/** \brief Test cases for unit testing the parser framework.
    */
class ParserTester // final
{
private:
    static int c_iCount;

    int TestParserValue();
    int TestErrorCodes();
    int TestStringFun();
    int TestVector();
    int TestBinOp();
    int TestPostfix();
    int TestInfix();
    int TestEqn();
    int TestMultiArg();
    int TestMatrixSyntax();
    int TestMultiAssign();
    int TestRange();
    int TestFunctions();
    int TestLogic();
    int TestLinAlg();
    int TestEmptyMatrix();
    int TestMatrixStorage();
    int TestIndexStyle();
    int TestOptimizer();
    int TestRealProgram();
    int TestVectorFun();
    int TestElementwise();
    int TestUndefVar();
    int TestIfElse();
    int TestMatrix();
    int TestComplex();
    int TestScript();
    int TestValReader();
    int TestIssueReports();
    int TestMuparser();
    int TestInterface();
    int TestValueOprt();
    int TestJit();
    int TestProgram();
    int TestJitWith(const std::shared_ptr<const IJit> &pJit, int nMinCreated, int nMaxCreated);

    void Assessment(int a_iNumErr) const;
    void Abort() const;

public:
    typedef int (ParserTester::*testfun_type)();

    ParserTester();

    /** \brief Destructor (trivial). */
    ~ParserTester(){};

    /** \brief Copy constructor is deactivated. */
    ParserTester(const ParserTester &a_Obj)
        : m_vTestFun()
        , m_stream(a_Obj.m_stream){};

    /** \brief Run all tests, returns the number of errors. */
    int Run();

private:
    std::vector<testfun_type> m_vTestFun;
    bool m_bMatlabIndex = false; ///< Test expressions use m(1,2) instead of m[0,1]

    std::shared_ptr<const IJit> m_pJit; ///< Used by TestRealProgram
    Program Compile(ParserXBase &p, const std::string &sExpr) const
    {
        return m_pJit ? p.Compile(sExpr, *m_pJit) : p.Compile(sExpr);
    }

    ParserOptions Options(unsigned packages) const;
    std::ostream *m_stream;

    void AddTest(testfun_type a_pFun);

    // Test Double Parser
    int PairTest(const std::string &a_str, const std::string &a_expected);
    int EqnTest(const std::string &a_str, Value a_val, bool a_fPass, int nExprVar = -1, bool evaluateOnce = false);
    int ThrowTest(const std::string &a_str, EErrorCodes a_nErrc, int a_nPos = -1, std::string a_sIdent = std::string());
}; // ParserTester
} // namespace mup
