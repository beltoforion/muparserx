/** \file
    \brief Implementation of the unit test for muParserX.

    <pre>
                  __________                                 ____  ___
      _____  __  _\______   \_____ _______  ______ __________\   \/  /
     /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
    |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
    |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
          \/                     \/           \/     \/           \_/
    Copyright (C) 2026 Ingo Berg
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

#include "Test.h"
#include "TestCallbacks.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>
#include <stdexcept>

using namespace std;

namespace mup
{

int ParserTester::c_iCount = 0;

ParserTester::ParserTester()
    : m_vTestFun()
    , m_stream(&console())
{
    AddTest(&ParserTester::TestParserValue);
    AddTest(&ParserTester::TestUndefVar);
    AddTest(&ParserTester::TestErrorCodes);
    AddTest(&ParserTester::TestEqn);
    AddTest(&ParserTester::TestIfElse);
    AddTest(&ParserTester::TestStringFun);
    AddTest(&ParserTester::TestMatrix);
    AddTest(&ParserTester::TestComplex);
    AddTest(&ParserTester::TestVector);
    AddTest(&ParserTester::TestBinOp);
    AddTest(&ParserTester::TestPostfix);
    AddTest(&ParserTester::TestInfix);
    AddTest(&ParserTester::TestMultiArg);
    AddTest(&ParserTester::TestMatrixSyntax);
    AddTest(&ParserTester::TestMultiAssign);
    AddTest(&ParserTester::TestRange);
    AddTest(&ParserTester::TestElementwise);
    AddTest(&ParserTester::TestVectorFun);
    AddTest(&ParserTester::TestLogic);
    AddTest(&ParserTester::TestLinAlg);
    AddTest(&ParserTester::TestEmptyMatrix);
    AddTest(&ParserTester::TestMatrixStorage);
    AddTest(&ParserTester::TestIndexStyle);
    AddTest(&ParserTester::TestOptimizer);
    AddTest(&ParserTester::TestRealProgram);
    AddTest(&ParserTester::TestScript);
    AddTest(&ParserTester::TestValReader);
    AddTest(&ParserTester::TestIssueReports);
    AddTest(&ParserTester::TestMuparser);
    AddTest(&ParserTester::TestInterface);
    AddTest(&ParserTester::TestValueOprt);
    AddTest(&ParserTester::TestFunctions);
    AddTest(&ParserTester::TestJit);
    AddTest(&ParserTester::TestProgram);

    ParserTester::c_iCount = 0;
}

//---------------------------------------------------------------------------
/** \brief Check if two expressions yield the same result, both in the complex and the non-complex package. */
int ParserTester::PairTest(const std::string &a_str, const std::string &a_expected)
{
    int iNumErr = 0;
    for (unsigned package : {pckALL_COMPLEX, pckALL_NON_COMPLEX})
    {
        ParserX p(Options(package));
        Value a((float_type)1), b((float_type)2), c((float_type)3), va(3, 0.0), vb(3, 0.0), m2(3, 3, 0.0),
            m3(2, 2, 0.0);
        for (int i = 0; i < 9; ++i)
            m2.At(i / 3, i % 3) = (float_type)(i + 1);
        for (int i = 0; i < 3; ++i)
        {
            va.At(i) = (float_type)(i + 1);
            vb.At(i) = (float_type)(4 - i);
        }
        for (int i = 0; i < 4; ++i)
            m3.At(i / 2, i % 2) = (float_type)(i + 1);

        p.DefineVar("a", Variable(&a));
        p.DefineVar("b", Variable(&b));
        p.DefineVar("c", Variable(&c));
        p.DefineVar("va", Variable(&va));
        p.DefineVar("vb", Variable(&vb));
        p.DefineVar("m2", Variable(&m2));
        p.DefineVar("m3", Variable(&m3));

        ParserTester::c_iCount++;
        try
        {
            // Evaluate twice, the second time from bytecode
            Program f = p.Compile(a_expected);
            Value expected = f.Eval();
            f = p.Compile(a_str);
            Value v1 = f.Eval(), v2 = f.Eval();
            if (v1 != expected || v2 != expected)
            {
                *m_stream << "\n  " << a_str << " : " << v1.ToString() << "  Expected: " << expected.ToString();
                iNumErr++;
            }
        }
        catch (ParserError &e)
        {
            *m_stream << "\n  " << a_str << " : " << e.GetMsg();
            iNumErr++;
        }
    }

    return iNumErr;
}

//---------------------------------------------------------------------------
void ParserTester::AddTest(testfun_type a_pFun) { m_vTestFun.push_back(a_pFun); }

//---------------------------------------------------------------------------
int ParserTester::Run()
{
    int iStat = 0;
    try
    {
        for (int i = 0; i < (int)m_vTestFun.size(); ++i)
        {
            m_bMatlabIndex = false;
            iStat += (this->*m_vTestFun[i])();
        }
    }
    catch (ParserError &e)
    {
        *m_stream << e.GetMsg() << endl;
        *m_stream << e.GetToken() << endl;
        Abort();
    }
    catch (std::exception &e)
    {
        *m_stream << e.what() << endl;
        Abort();
    }
    catch (...)
    {
        *m_stream << "Internal error";
        Abort();
    }

    if (iStat == 0)
    {
        *m_stream << "Test passed (" << ParserTester::c_iCount << " expressions)" << endl;
    }
    else
    {
        *m_stream << "Test failed with " << iStat << " errors (" << ParserTester::c_iCount << " expressions)" << endl;
    }
    ParserTester::c_iCount = 0;

    return iStat;
}

//---------------------------------------------------------------------------
/** \brief Options of the parsers used by the tests. */
ParserOptions ParserTester::Options(unsigned packages) const
{
    if (m_bMatlabIndex)
        return {.packages = packages, .indexStyle = idxPARENTHESES, .indexBase = 1};

    return {.packages = packages};
}

//---------------------------------------------------------------------------
int ParserTester::ThrowTest(const std::string &a_sExpr, EErrorCodes a_nErrc, int a_nPos, std::string a_sIdent)
{
    ParserTester::c_iCount++;

    try
    {
        ParserX p(Options(pckALL_COMPLEX));

        // Add variables
        Value vVarVal[] = {1., 2., 3., -2.};
        p.DefineVar("a", Variable(&vVarVal[0]));
        p.DefineVar("b", Variable(&vVarVal[1]));
        p.DefineVar("c", Variable(&vVarVal[2]));
        p.DefineVar("d", Variable(&vVarVal[3]));

        // Add functions
        p.DefineFun(new FunReturnFalse);

        // array variables
        Value aVal1(3, 0);
        aVal1.At(0) = (float_type)1.0;
        aVal1.At(1) = (float_type)2.0;
        aVal1.At(2) = (float_type)3.0;

        Value aVal2(3, 0);
        aVal2.At(0) = (float_type)4.0;
        aVal2.At(1) = (float_type)3.0;
        aVal2.At(2) = (float_type)2.0;

        Value aVal3(4, 0);
        aVal3.At(0) = (float_type)4.0;
        aVal3.At(1) = (float_type)3.0;
        aVal3.At(2) = (float_type)2.0;
        aVal3.At(3) = (float_type)5.0;

        Value aVal4(4, 0);
        aVal4.At(0) = (float_type)4.0;
        aVal4.At(1) = false;
        aVal4.At(2) = "hallo";

        // Matrix variables
        Value m1(3, 3, 0);
        m1.At(0, 0) = 1.;
        m1.At(1, 1) = 1.;
        m1.At(2, 2) = 1.;

        Value m2(3, 3, 0);
        m2.At(0, 0) = 1.;
        m2.At(0, 1) = 2.;
        m2.At(0, 2) = 3.;
        m2.At(1, 0) = 4.;
        m2.At(1, 1) = 5.;
        m2.At(1, 2) = 6.;
        m2.At(2, 0) = 7.;
        m2.At(2, 1) = 8.;
        m2.At(2, 2) = 9.;

        p.DefineVar("m1", Variable(&m1));
        p.DefineVar("m2", Variable(&m2));
        p.DefineVar("va", Variable(&aVal1));
        p.DefineVar("vb", Variable(&aVal2));
        p.DefineVar("vc", Variable(&aVal3));
        p.DefineVar("vd", Variable(&aVal4));

        Program f = p.Compile(a_sExpr);
        Value fRes = f.Eval();
    }
    catch (ParserError &e)
    {
        // output the formula in case of an failed test
        if (a_nErrc != e.GetCode())
        {
            *m_stream << "\n  " << "Expression: \"" << a_sExpr << "\"  Code:" << (int)e.GetCode()
                      << "  Expected:" << (int)a_nErrc;
        }

        // Check whether the error is reported at the correct expression position
        if (a_nPos != -1 && a_nPos != e.GetPos())
        {
            *m_stream << "\n  " << "Invalid error position: \"" << a_sExpr << "\"  Pos:" << e.GetPos()
                      << "  Expected:" << a_nPos;
        }

        if (a_sIdent.length() && a_sIdent != e.GetContext().Ident)
        {
            *m_stream << "\n  " << "Invalid identifier: \"" << a_sExpr << "\"  Ident:" << e.GetContext().Ident
                      << "  Expected:" << a_sIdent;
        }

        return (a_nErrc == e.GetCode() && (a_nPos == -1 || a_nPos == e.GetPos())) ? 0 : 1;
    }

    *m_stream << "\n  " << "Expression failed: \"" << a_sExpr << "\"  (no exception raised).";

    return 1;
}

//---------------------------------------------------------------------------
int ParserTester::EqnTest(const std::string &a_str, Value a_val, bool a_fPass, int nExprVar, bool evaluateOnce)
{
    ParserTester::c_iCount++;
    int iRet(1);
    Value fVal[5];

    try
    {
        // p1 is a pointer since I'm going to delete it in order to test if
        // parsers after copy construction still refer to members of the deleted object.
        // !! If this is the case this function will crash !!
        std::unique_ptr<ParserX> p1(new ParserX(Options(pckALL_COMPLEX)));

        // Add variables
        Value vVarVal[] = {1., 2., 3., -2., -1.};

        // m1 is the identity matrix
        Value m1(3, 3, 0);
        m1.At(0, 0) = 1.;
        m1.At(1, 1) = 1.;
        m1.At(2, 2) = 1.;

        // m2 is the identity matrix
        Value m2(3, 3, 0);
        m2.At(0, 0) = 1.;
        m2.At(0, 1) = 2.;
        m2.At(0, 2) = 3.;
        m2.At(1, 0) = 4.;
        m2.At(1, 1) = 5.;
        m2.At(1, 2) = 6.;
        m2.At(2, 0) = 7.;
        m2.At(2, 1) = 8.;
        m2.At(2, 2) = 9.;

        p1->DefineOprt(new DbgSillyAdd);
        p1->DefineFun(new FunTest0);
        p1->DefineFun(new FunReturnFalse);
        p1->DefineFun(new FunTestMultiRet);
        p1->DefineFun(new FunTestFirst);

        p1->DefineVar("a", Variable(&vVarVal[0]));
        p1->DefineVar("b", Variable(&vVarVal[1]));
        p1->DefineVar("c", Variable(&vVarVal[2]));
        p1->DefineVar("d", Variable(&vVarVal[3]));
        p1->DefineVar("f", Variable(&vVarVal[4]));
        p1->DefineVar("m1", Variable(&m1));
        p1->DefineVar("m2", Variable(&m2));

        // Add constants
        p1->DefineConst("const", 1.);
        p1->DefineConst("const1", 2.);
        p1->DefineConst("const2", 3.);
        p1->DefineConst("organisation", "ACME"); // #115

        // some vector variables
        Value aVal1(3, 0);
        aVal1.At(0) = (float_type)1.0;
        aVal1.At(1) = (float_type)2.0;
        aVal1.At(2) = (float_type)3.0;

        Value aVal2(3, 0);
        aVal2.At(0) = (float_type)4.0;
        aVal2.At(1) = (float_type)3.0;
        aVal2.At(2) = (float_type)2.0;
        p1->DefineVar("va", Variable(&aVal1));
        p1->DefineVar("vb", Variable(&aVal2));

        // complex variables
        Value cVal[3];
        cVal[0] = mup::cmplx_type(1, 1);
        cVal[1] = mup::cmplx_type(2, 3);
        cVal[2] = mup::cmplx_type(3, 4);
        p1->DefineVar("ca", Variable(&cVal[0]));
        p1->DefineVar("cb", Variable(&cVal[1]));
        p1->DefineVar("cc", Variable(&cVal[2]));

        Program f = p1->Compile(a_str);

        fVal[0] = f.Eval();

        if (evaluateOnce)
        {
            // Equations with assignments will have differen results each time
            fVal[1] = fVal[0];
            fVal[2] = fVal[0];
            fVal[3] = fVal[0];
            fVal[4] = fVal[0];
        }
        else
        {
            // Test copy and assignement operators
            std::vector<ParserX> vParser;
            vParser.push_back(*p1);  // Push p1 into the vector
            ParserX p2 = vParser[0]; // take parser from vector

            // destroy the originals from p2
            vParser.clear(); // delete the vector
            p1.reset(0);     // delete the original

            // The program does not need the parser
            if (!(f.Eval() == fVal[0]))
            {
                *m_stream << "\n  " << a_str << " : different result without the parser";
                return 1;
            }

            Program f2 = p2.Compile(a_str);
            fVal[1] = f2.Eval(); // If copy constructions does not work
            // we may see a crash here

            // Test assignement operator
            // additionally  disable Optimizer this time
            ParserX p3;
            p3 = p2;
            Program f3 = p3.Compile(a_str);
            fVal[2] = f3.Eval(); // If assignment does not work
            // we may see a crash here

            // Calculating a second time may use another engine. The result must be the same...
            fVal[3] = f3.Eval();

            // Calculate yet another time. There is the possibility of
            // changing variables as a side effect of expression
            // evaluation. So there are really bugs that could make this fail...
            fVal[4] = f3.Eval();

            // Check i number of used variables is correct
            if (nExprVar != -1)
            {
                std::size_t n2 = p2.GetExprVar(a_str).size();
                std::size_t n3 = p3.GetExprVar(a_str).size();

                if (n2 + n3 != 2 * n2 || int(n2) != nExprVar)
                {
                    *m_stream << "  Number of expression variables is incorrect. (expected: " << nExprVar
                              << "; detected: " << n2 << ")";
                }
            }
        }

        // Check the three results
        // 1.) computed results must have identic type
        char cType = fVal[0].GetType();
        bool bStat = cType == fVal[1].GetType() && cType == fVal[2].GetType() && cType == fVal[3].GetType() &&
                     cType == fVal[4].GetType();
        if (!bStat)
        {
            *m_stream << "\n  " << a_str << " :  inconsistent result type (" << fVal[0].GetType() << ", "
                      << fVal[1].GetType() << ", " << fVal[2].GetType() << ", " << fVal[3].GetType() << ", "
                      << fVal[4].GetType() << ")";
            return 1;
        }

        if ((cType == 'c' || a_val.GetType() == 'c') && cType != a_val.GetType())
        {
            *m_stream << "\n  " << a_str << " :  Complex value sliced!";
            return 1;
        }

        // Compare the results
        switch (cType)
        {
        case 'i':
        case 'b':
        case 's':
            bStat = (a_val == fVal[0] && a_val == fVal[1] && a_val == fVal[2] && a_val == fVal[3] && a_val == fVal[4]);
            break;

            // We need more attention for comaring float values due to floating point
            // inaccuracies.
        case 'f':
        {
            bStat = true;
            int num = sizeof(fVal) / sizeof(Value);
            for (int i = 0; i < num; ++i)
                bStat &= a_val.GetFloat() == fVal[i].GetFloat() || // also true for infinity
                         fabs(a_val.GetFloat() - fVal[i].GetFloat()) <= fabs(fVal[i].GetFloat() * 0.0001);
        }
        break;

        case 'c':
        {
            bStat = true;
            int num = sizeof(fVal) / sizeof(Value);
            for (int i = 0; i < num; ++i)
            {
                bStat &= (fabs(a_val.GetFloat() - fVal[i].GetFloat()) <=
                          std::max((float_type)1e-15, fabs(fVal[i].GetFloat() * (float_type)0.0000001)));
                bStat &= (fabs(a_val.GetImag() - fVal[i].GetImag()) <=
                          std::max((float_type)1e-15, fabs(fVal[i].GetImag() * (float_type)0.0000001)));
            }
        }
        break;

        case 'm':
        {
            bStat = true;
            int num = sizeof(fVal) / sizeof(Value);

            for (int i = 0; i < num; ++i)
            {
                struct CheckArray
                {
                    CheckArray() {}

                    bool Check(IValue &v1, IValue &v2)
                    {
                        if (v1.GetType() != v2.GetType())
                            return false;

                        if (v1.GetRows() != v2.GetRows() || v1.GetCols() != v2.GetCols())
                            return false;

                        if (v1.IsMatrix())
                        {
                            for (int i = 0; i < v1.GetRows(); ++i)
                            {
                                for (int j = 0; j < v1.GetCols(); ++j)
                                {
                                    if (!Check(v1.At(i, j), v2.At(i, j)))
                                        return false;
                                }
                            }

                            return true;
                        }
                        else if (!v1.IsScalar())
                        {
                            return v1 == v2;
                        }
                        else
                        {
                            return (fabs(v1.GetImag() - v2.GetImag()) <=
                                    std::max((float_type)1e-15, fabs(v1.GetImag() * (float_type)0.0000001))) &&
                                   (fabs(v1.GetFloat() - v2.GetFloat()) <=
                                    std::max((float_type)1e-15, fabs(v1.GetFloat() * (float_type)0.0000001)));
                        }
                    }
                } checker;

                bStat = checker.Check(a_val, fVal[i]);
                if (!bStat)
                    break;
            }
        }
        break;

        default: throw std::runtime_error("Parser return value has an unexpected typecode.");
        }

        iRet = (bStat == a_fPass) ? 0 : 1;
    }
    catch (ParserError &e)
    {
        *m_stream << "\n  " << a_str << " : " << e.GetMsg();
        return 1;
    }
    catch (std::exception &e)
    {
        *m_stream << "\n  " << a_str << " : " << e.what() << "\n";
        return 1;
    }
    catch (...)
    {
        *m_stream << "\n  \"" << a_str << "\" : " << "Unexpected Eception";
        return 1;
    }

    if (iRet)
    {
        *m_stream << "\n  " << a_str << " : " << "(at least one incorrect result " << fVal[0] << ", " << fVal[1] << ", "
                  << fVal[2] << ", " << fVal[3] << ", " << fVal[4] << "; expected=" << a_val << ")";
    }

    return iRet;
}

//---------------------------------------------------------------------------
/** \brief Internal error in test class Test is going to be aborted. */
void ParserTester::Abort() const
{
    *m_stream << "\nTest failed (internal error in test class)" << endl;
    exit(1);
}

//---------------------------------------------------------------------------
void ParserTester::Assessment(int a_iNumErr) const
{
    if (a_iNumErr == 0)
        *m_stream << "passed" << endl;
    else
        *m_stream << "\n  failed with " << a_iNumErr << " errors" << endl;
}

} // namespace mup
