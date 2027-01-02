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

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <limits>
#include <string>

using namespace std;

namespace mup
{

//---------------------------------------------------------------------------
int ParserTester::TestIssueReports()
{
    int iNumErr = 0;
    *m_stream << "testing github issue reports...";

    // Github: Issue 55
    iNumErr += ThrowTest("[0,[0]]*[0,[0]]*[,[0]]*[0,[0]0,[0]]*[0,[0]]*[,[0]]*[0]*[000]", ecUNEXPECTED_COMMA);

    // Github: Issue 56
    iNumErr += ThrowTest("0M(,1)(0/1M(0M)M)", ecUNEXPECTED_PARENS);

    // Github Issue 57:
    iNumErr += ThrowTest("[?[[[[:44", ecUNEXPECTED_CONDITIONAL);

    // Github Issue 60
    iNumErr += ThrowTest("0<01?1=:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1<:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1>:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1-:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1-:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1-:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1-:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1-:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1+:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1*:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1/:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1&:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1<<:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("0<01?1>>:1", ecMISPLACED_COLON);
    iNumErr += ThrowTest("[ ? 0 : 7m]-[7, -00007m]-[7M]", ecUNEXPECTED_CONDITIONAL);
    iNumErr += ThrowTest("[ [ [ ? 2 ], 7:2 ]*7m ]", ecUNEXPECTED_CONDITIONAL);

    // Not too happy about the undefined code, but better than a crash of an assertion at runtime
    iNumErr += ThrowTest("[0<0?0,0:0<0]", ecUNEXPECTED_COMMA);

    // Github Issue 63
    iNumErr += ThrowTest("0<0-0--eye()", ecINVALID_NUMBER_OF_PARAMETERS);

    // Github Issue 115
    iNumErr += EqnTest("organisation==\"ACME\"", true, true);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestUndefVar()
{
    int iNumErr = 0;
    *m_stream << "testing implicit definition of undefined variables...";

    // Test 1: No variables defined, test detection of undefined variables
    {
        ParserX p;
        const mup::var_maptype expr_var = p.GetExprVar("a+b+c+d");
        const mup::var_maptype &var = p.GetVar();

        // The expression contains 4 undefined variables
        if (expr_var.size() != 4)
            iNumErr++;

        // There are no variables defined
        if (var.size() != 0)
            iNumErr++;
    }

    // Test 2: Variables were defined explicitely, test detection of variables
    {
        ParserX p;

        // Now define the variables and perform the check again
        Value vVarVal[] = {1.0, 2.0, 3.0, 4.0};
        p.DefineVar("a", Variable(&vVarVal[0]));
        p.DefineVar("b", Variable(&vVarVal[1]));
        p.DefineVar("c", Variable(&vVarVal[2]));
        p.DefineVar("d", Variable(&vVarVal[3]));

        const mup::var_maptype expr_var = p.GetExprVar("a+b+c+d");
        const mup::var_maptype &var = p.GetVar();

        // The expression contains 4 undefined variables
        if (expr_var.size() != 4)
            iNumErr++;

        // There are no variables defined
        if (var.size() != 4)
            iNumErr++;
    }

    // Test 3: Variables were defined implicitels, test detection of undefined variables
    {
        ParserX p({.autoCreateVar = true});

        // Now define the variables and perform the check again

        const mup::var_maptype expr_var = p.GetExprVar("a+b+c+d");
        const mup::var_maptype &var = p.GetVar();

        // The expression contains 4 undefined variables
        if (expr_var.size() != 4)
            iNumErr++;

        // There are no variables defined
        if (var.size() != 4)
            iNumErr++;
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestErrorCodes()
{
    int iNumErr = 0;
    *m_stream << "testing error codes...";

    iNumErr += ThrowTest("a,b", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("(a,b)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("((a,b))", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("2*1,2", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sin(1,2)", ecTOO_MANY_PARAMS);

    // Invalid expression
    // Issue 20
    iNumErr += ThrowTest(" ", ecUNEXPECTED_EOF);

    iNumErr += ThrowTest("sin(nonexistent_var)", ecUNASSIGNABLE_TOKEN, 4, "nonexistent_var");

    // Invalid function argument types
    iNumErr += ThrowTest("sin(\"test\")", ecEVAL, 0);
    iNumErr += ThrowTest("max(1, \"test\")", ecEVAL, 0);
    iNumErr += ThrowTest("max(1,sin(8), \"t\")", ecEVAL, 0);
    iNumErr += ThrowTest("str2double(sin(3.14))", ecEVAL, 0);

    // Invalid unary operator argument types
    iNumErr += ThrowTest("\"test\"!", ecEVAL, 6); // (the factorial can only be applied to integers)
    iNumErr += ThrowTest("(1+3i)/(8*9i)+\"hallo\"", ecEVAL);
    iNumErr += ThrowTest("(1+3i)/(8*9i)-\"hallo\"", ecEVAL);
    iNumErr += ThrowTest("(1+3i)/(8*9i)*\"hallo\"", ecEVAL);
    iNumErr += ThrowTest("(1+3i)/(8*9i)/\"hallo\"", ecEVAL);

    // Type conflicts in binary operators
    iNumErr += ThrowTest("\"test\" // 8", ecEVAL, 7);
    iNumErr += ThrowTest("8//\"test\"", ecEVAL, 1);
    iNumErr += ThrowTest("5//8", ecEVAL, 1);
    iNumErr += ThrowTest("\"t\"//sin(8)", ecEVAL, 3);
    iNumErr += ThrowTest("sin(8)//\"t\"", ecEVAL, 6);

    // Unexpected end of expression
    iNumErr += ThrowTest("3+", ecUNEXPECTED_EOF);
    iNumErr += ThrowTest("8*", ecUNEXPECTED_EOF);
    iNumErr += ThrowTest("3+(", ecUNEXPECTED_EOF);
    iNumErr += ThrowTest("3+sin", ecUNEXPECTED_EOF);
    iNumErr += ThrowTest("(2+", ecUNEXPECTED_EOF);

    iNumErr += ThrowTest("3+)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("3)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("(3))", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("()", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("(2+)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("sin(cos)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("sin(())", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("sin()", ecTOO_FEW_PARAMS);
    iNumErr += ThrowTest("sin)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("pi)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("a)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("2(-m)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("2(m)", ecUNEXPECTED_PARENS);

    iNumErr += ThrowTest("(1+2", ecMISSING_PARENS);
    iNumErr += ThrowTest("((3)", ecMISSING_PARENS);
    iNumErr += ThrowTest("(1,2)", ecUNEXPECTED_COMMA, 2);
    iNumErr += ThrowTest("1+(2,3)*max(4,5)", ecUNEXPECTED_COMMA, 4);
    iNumErr += ThrowTest("sin((1,2))", ecUNEXPECTED_COMMA, 6);

    // The second operand of && and || must be boolean too
    iNumErr += ThrowTest("true && 1", ecTYPE_CONFLICT);
    iNumErr += ThrowTest("false || 1", ecTYPE_CONFLICT);
    iNumErr += EqnTest("false && 1", false, true);

    // Strings are not numbers, matrices must not be too large
    for (const char *szExpr :
         {"\"abc\"^2", "2^\"abc\"", "\"abc\"\\2", "sqrt(\"abc\")", "sin(\"abc\")", "exp(\"abc\")", "pow(\"abc\",2)",
          "str2double(\"abc\")", "str2double(\"\")", "ones(1,2e8)", "1:2e9", "(1:20000)'*(1:20000)"})
    {
        for (unsigned package : {pckALL_COMPLEX, pckALL_NON_COMPLEX})
        {
            ParserX p(Options(package));
            Program f = p.Compile(szExpr);
            ParserTester::c_iCount++;
            try
            {
                Value result = f.Eval();
                *m_stream << "\n  " << szExpr << " must be an error but returned " << result;
                iNumErr++;
            }
            catch (ParserError &)
            {}
        }
    }

    // Error messages must name the operator and the argument that caused the error
    const char *szMsg[][2] = {
        {"true*2", "Argument 1 of function/operator \"*\" is of type 'b' whereas type 'f' was expected."},
        {"2*true", "Argument 2 of function/operator \"*\" is of type 'b' whereas type 'f' was expected."},
        {"7>\"a\"", "Argument 2 of function/operator \">\" is of type 's' whereas type 'i' was expected."},
        {"\"a\"<7", "Argument 1 of function/operator \"<\" is of type 's' whereas type 'i' was expected."},
        {"[true]>=1", "Argument 1 of function/operator \">=\" is of type 'b' whereas type 'i' was expected."},
        {"[true false]+[true false]",
         "Argument 1 of function/operator \"+\" is of type 'b' whereas type 'f' was expected."},
    };

    for (const auto &sz : szMsg)
    {
        ParserX p;
        Program f = p.Compile(sz[0]);
        ParserTester::c_iCount++;
        std::string sMsg;
        try
        {
            f.Eval();
        }
        catch (ParserError &e)
        {
            sMsg = e.GetMsg();
        }

        if (sMsg.find(sz[1]) == std::string::npos)
        {
            *m_stream << "\n  " << sz[0] << ": unexpected error message: " << sMsg;
            iNumErr++;
        }
    }

    iNumErr += EqnTest("1:1/0:5", (float_type)1.0, true);
    for (const char *szExpr :
         {"1755! == 1/0", "1e10! == 1/0", "1e18! == 1/0", "1e19! == 1/0", "1e300! == 1/0", "(1/0)! == 1/0"})
        iNumErr += EqnTest(szExpr, true, true);

    iNumErr += ThrowTest("2.5!", ecEVAL);
    iNumErr += ThrowTest("(0/0)!", ecEVAL);
    iNumErr += ThrowTest("(-1e19)!", ecDOMAIN_ERROR);
    iNumErr += EqnTest("170! < 1/0", true, true);
    iNumErr += EqnTest("0b11k+0x10k", (float_type)19000.0, true);
    iNumErr += EqnTest("str2double(\"2.5\")", (float_type)2.5, true);

    // The behaviour in the next function depends on whether
    // implicit variable creation is allowed or not. (momentarily its active)
    iNumErr += ThrowTest("5z)", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("sin(3)xyz", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("5t6", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("5 t 6", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("ksdfj", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("-m", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("m4", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("sin(m)", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("m m", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("m(8)", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("4 + m", ecUNASSIGNABLE_TOKEN);

    // unexpected operator
    iNumErr += ThrowTest("5+*3)", ecUNEXPECTED_OPERATOR);

    // unexpected comma (used without a function)
    iNumErr += ThrowTest(",3", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sin(,sin(8))", ecUNEXPECTED_COMMA);

    // unexpected variable
    iNumErr += ThrowTest("a _xxx_ b", ecUNASSIGNABLE_TOKEN, 2); // if a variable factory is installed ecUNEXPECTED_VAR

    iNumErr += ThrowTest("sin(3)cos(3)", ecUNEXPECTED_FUN);
    iNumErr += ThrowTest("sin(3)3", ecUNEXPECTED_VAL);
    iNumErr += ThrowTest("sin(3)+", ecUNEXPECTED_EOF);

    // value recognition
    iNumErr += ThrowTest("0x", ecUNASSIGNABLE_TOKEN);   // incomplete hex value
    iNumErr += ThrowTest("1+0x", ecUNASSIGNABLE_TOKEN); // incomplete hex value
    iNumErr += ThrowTest("a+0x", ecUNASSIGNABLE_TOKEN); // incomplete hex value
    iNumErr += ThrowTest("5*0x+2", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("0x-1", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("0x 5", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("0x0x5", ecUNASSIGNABLE_TOKEN);

    // index operator
    iNumErr += ThrowTest(
        "3![1]", ecINDEX_OUT_OF_BOUNDS); // Indexing a scalar is ok, but this index is out of bounds (0 would be ok)
    iNumErr += ThrowTest("min(3,]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("sin(]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("va()", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("3+]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("sin[a)", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("1+[8", ecMISSING_SQR_BRACKET);
    iNumErr += ThrowTest("1[8]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("1]", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("]1", ecUNEXPECTED_SQR_BRACKET);
    iNumErr += ThrowTest("va[3]", ecINDEX_OUT_OF_BOUNDS);
    iNumErr += ThrowTest("va(1)", ecUNEXPECTED_PARENS);

    // test for #117
    iNumErr += ThrowTest("returnFalse()==0", ecEVAL);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestEqn()
{
    int iNumErr = 0;
    *m_stream << "testing sample equations...";

    // test case copied from muparser: https://oss-fuzz.com/testcase-detail/5106868061208576
    iNumErr +=
        ThrowTest(R"("","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",8)",
                  ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest(R"("","",9)", ecUNEXPECTED_COMMA);

    // test case copied from muparser: https://bugs.chromium.org/p/oss-fuzz/issues/detail?id=23330#c1
    iNumErr += ThrowTest("6, +, +, +, +, +, +, +, +, +, +, +, +, +, +, 1, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, "
                         "+, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +",
                         ecUNEXPECTED_COMMA);

    ;
    iNumErr += EqnTest("1e5000", std::numeric_limits<float_type>::infinity(), true);
    iNumErr += EqnTest("-1e5000", -std::numeric_limits<float_type>::infinity(), true);

    iNumErr += EqnTest("-2--8", (float_type)6.0, true);
    iNumErr += EqnTest("2*(a=9)*3", 54., true);

    // Functions
    iNumErr += EqnTest("10*strlength(upper(\"12345\"))", 50., true);

    // hex value recognition
    iNumErr += EqnTest("0xff", 255., true);
    iNumErr += EqnTest("10+0xff", 265., true);
    iNumErr += EqnTest("0xff+10", 265., true);
    iNumErr += EqnTest("10*0xff", 2550., true);
    iNumErr += EqnTest("0xff*10", 2550., true);
    iNumErr += EqnTest("10+0xff+1", 266., true);
    iNumErr += EqnTest("1+0xff+10", 266., true);

    // ...
    iNumErr += EqnTest("exp(ln(7))", 7., true);
    iNumErr += EqnTest("e^ln(7)", 7., true);
    iNumErr += EqnTest("e^(ln(7))", 7., true);
    iNumErr += EqnTest("(e^(ln(7)))", 7., true);
    iNumErr += EqnTest("1-(e^(ln(7)))", -6., true);
    iNumErr += EqnTest("2*(e^(ln(7)))", 14., true);
    iNumErr += EqnTest("10^log10(5)", 5., true);
    iNumErr += EqnTest("10^log10(5)", 5., true);
    iNumErr += EqnTest("2^log2(4)", (float_type)4.0, true);
    iNumErr += EqnTest("-(sin(0)+1)", (float_type)-1.0, true);
    iNumErr += EqnTest("-(2^1.1)", (float_type)-2.14354692, true);

    // infix + postfix operator in arguments for binary operators (Reference: Matlab)
    iNumErr += EqnTest("-sin(8)*1m*6", (float_type)-0.00593615, true);
    iNumErr += EqnTest("-sin(8)*1m/6", (float_type)-1.6489e-4, true);
    iNumErr += EqnTest("-sin(8)*1m+6", (float_type)5.99901, true);
    iNumErr += EqnTest("-sin(8)*1m-6", (float_type)-6.000989, true);

    iNumErr += EqnTest("(cos(2.41)/b)", (float_type)-0.372056, true);

    // long formula (Reference: Matlab)
    iNumErr += EqnTest(
        "(((-9))-e/(((((((pi-(((-7)+(-3)/4/e))))/(((-5))-2)-((pi+(-0))*(sqrt((e+e))*(-8))*(((-pi)+(-pi)-(-9)*(6*5))"
        "/(-e)-e))/2)/((((sqrt(2/(-e)+6)-(4-2))+((5/(-2))/(1*(-pi)+3))/8)*pi*((pi/((-2)/(-6)*1*(-1))*(-6)+(-e)))))/"
        "((e+(-2)+(-e)*((((-3)*9+(-e)))+(-9)))))))-((((e-7+(((5/pi-(3/1+pi)))))/e)/(-5))/(sqrt((((((1+(-7))))+((((-"
        "e)*(-e)))-8))*(-5)/((-e)))*(-6)-((((((-2)-(-9)-(-e)-1)/3))))/(sqrt((8+(e-((-6))+(9*(-9))))*(((3+2-8))*(7+6"
        "+(-5))+((0/(-e)*(-pi))+7)))+(((((-e)/e/e)+((-6)*5)*e+(3+(-5)/pi))))+pi))/sqrt((((9))+((((pi))-8+2))+pi))/e"
        "*4)*((-5)/(((-pi))*(sqrt(e)))))-(((((((-e)*(e)-pi))/4+(pi)*(-9)))))))+(-pi)",
        (float_type)-12.23016549, true);

    // long formula (Reference: Matlab)
    iNumErr += EqnTest("1+2-3*4/5^6*(2*(1-5+(3*7^9)*(4+6*7-3)))+12", (float_type)-7995810.09926, true);

    /* <ibg 20100321 atan currently unsupported/>

    // long formula (Reference: Matlab)
    iNumErr += EqnTest(
    "(atan(sin((((((((((((((((pi/cos((a/((((0.53-b)-pi)*e)/b))))+2.51)+a)-0.54)/0.98)+b)*b)+e)/a)+b)+a)+b)+pi)/e"
    ")+a)))*2.77)", -2.16995656, true);
    */

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestScript()
{
    int iNumErr = 0;
    *m_stream << "testing script features...";

    // Test error detection
    iNumErr += ThrowTest("sin(\n", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("1+\n", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("a*\n", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("va[\n", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("(true) ? \n", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("(true) ? 10:\n", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("1+;2", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("sin(;1)", ecUNEXPECTED_NEWLINE);
    iNumErr += ThrowTest("sin(1;2)", ecMISSING_PARENS);
    iNumErr += ThrowTest("true ? 1; 2", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest(";", ecUNEXPECTED_EOF);
    iNumErr += ThrowTest(";\n;", ecUNEXPECTED_EOF);

    // Expressions spanning multiple lines
    iNumErr += EqnTest("a=1\n"
                       "b=2\n"
                       "c=3\n"
                       "a+b+c",
                       6., true);

    // Ending an expression with a newline
    iNumErr += EqnTest("3\n", 3., true);
    iNumErr += EqnTest("1+2\n", 3., true);
    iNumErr += EqnTest("\n1+2\n", 3., true);
    iNumErr += EqnTest("\n1+2\n\na+b", 3., true);

    // Statements separated by a semicolon, the result is the one of the last statement
    iNumErr += EqnTest("a=10;b=20;c=12", 12., true);
    iNumErr += EqnTest("a=10;b=20;c=12;", 12., true);
    iNumErr += EqnTest("a=10; b=20 ;; a+b", 30., true);
    iNumErr += EqnTest("a=10;\nb=20; # a;b\na+b;\n", 30., true);
    iNumErr += EqnTest(";1+2", 3., true);
    iNumErr += EqnTest("1+2;", 3., true);
    iNumErr += EqnTest("[1 2;3 4]; 5", 5., true);
    iNumErr += EqnTest("[a,b]=max([3 9]); a", 9., true);
    iNumErr += EqnTest("\"a;b\"", "a;b", true);

    // Flood model from the documentation of OpenTURNS: several statements, intermediate values and two results
    {
        float_type Q = 1013, Ks = 30, Zv = 50, Zm = 55, Hd = 8, Zb = 55.5, L = 5000, B = 300, H = 0, S = 0;
        ParserX p({.autoCreateVar = true});
        p.DefineVar("Q", &Q);
        p.DefineVar("Ks", &Ks);
        p.DefineVar("Zv", &Zv);
        p.DefineVar("Zm", &Zm);
        p.DefineVar("Hd", &Hd);
        p.DefineVar("Zb", &Zb);
        p.DefineVar("L", &L);
        p.DefineVar("B", &B);
        p.DefineVar("H", &H);
        p.DefineVar("S", &S);
        Program f = p.Compile("alpha = (Zm - Zv)/L;\n"
                              "H = (Q / (Ks * B * sqrt(alpha)))^(3.0 / 5.0);\n"
                              "Zc = H + Zv;\n"
                              "Zd = Zb + Hd;\n"
                              "S = Zc - Zd");

        for (float_type flow : {1013, 2000, 1013})
        {
            ParserTester::c_iCount++;
            try
            {
                Q = flow;
                const float_type last = f.EvalFloat();
                const float_type h = std::pow(Q / (Ks * B * std::sqrt((Zm - Zv) / L)), (float_type)3 / 5);

                // The documentation lists the results of the first flow rate: 2.142 and -11.358
                if ((Q == 1013 && (std::abs(H - 2.142) > 0.0005 || std::abs(S + 11.358) > 0.0005)) ||
                    std::abs(H / h - 1) > 1e-12 || std::abs(S - (h + Zv - Zb - Hd)) > 1e-12 || last != S)
                {
                    *m_stream << "\n  flood model: H = " << H << " and S = " << S << " for Q = " << Q;
                    iNumErr++;
                }
            }
            catch (ParserError &e)
            {
                *m_stream << "\n  flood model: " << e.GetMsg();
                iNumErr++;
            }
        }
    }

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestValReader()
{
    int iNumErr = 0;
    *m_stream << "testing value reader...";

    // Hex value reader
    iNumErr += EqnTest("0x1", 1., true);
    iNumErr += EqnTest("0x1+0x2", 3., true);
    iNumErr += EqnTest("0xff", 255., true);

    // Reading of binary values
    iNumErr += EqnTest("0b1", 1., true);
    iNumErr += EqnTest("0b01", 1., true);
    iNumErr += EqnTest("0b11", 3., true);
    iNumErr += EqnTest("0b011", 3., true);
    iNumErr += EqnTest("0b11111111", 255., true);
    iNumErr += EqnTest("b*0b011", 6.0, true);
    iNumErr += EqnTest("0b0000000000000000000000000000000000000001", 1., true);
    iNumErr += EqnTest("0b0011111111111111111111111111111111", 4294967295., true);
    iNumErr += EqnTest("0b0", 0., true);
    iNumErr += EqnTest("0b1111111111111111111111111111111", 2147483647., true);
    iNumErr += EqnTest("0b10000000000000000000000000000000", 2147483648., true);
    iNumErr += EqnTest("0b11111111111111111111111111111111", 4294967295., true);
    iNumErr += EqnTest("0b11111111111111111111111111111111==0xffffffff", true, true);
    iNumErr += ThrowTest("0b100000000000000000000000000000000", ecBINARY_OVERFLOW);

    // string value reader
    iNumErr += EqnTest("\"hallo\"", "hallo", true);

    // boolean value reader
    iNumErr += EqnTest("true", true, true);
    iNumErr += EqnTest("false", false, true);

    // boolean value reader
    iNumErr += EqnTest("true", true, true);
    iNumErr += EqnTest("false", false, true);

    // mixed
    iNumErr += EqnTest("0b011+0xef", 242., true);

    Assessment(iNumErr);
    return iNumErr;
}

//---------------------------------------------------------------------------
/** \brief Expressions taken from the unit tests of muparser.

    All of them are evaluated with and without complex numbers, with and without the optimizer
    and with variables bound to a Value and to a double.
  */
int ParserTester::TestMuparser()
{
    int iNumErr = 0;
    *m_stream << "testing expressions of muparser...";

    const struct
    {
        const char *szExpr;
        float_type result;
    } expressions[] = {
        // Operators and their precedence
        {"a+b*c", 7},
        {"a*b+c", 5},
        {"-2^2", -4},
        {"-(a+b)^2", -9},
        {"(-3)^2", 9},
        {"-(-2^2)", 4},
        {"3+-3^2", -6},
        {"3--a", 4},
        {"3-+a", 2},
        {"-(+2)*sqrt(4)", -4},
        {"-(-a)*2", 2},
        {"2^2^3", 256},
        {"1/2/3", 1.0 / 6.0},
        {"b^-1", 0.5},
        {"b^0", 1},
        {"3+4*2/(1-5)^2^3", 3.0001220703125},
        {"1+2-3*4/5^6", 2.999232},
        {"1^2/3*4-5+6", 7.0 / 3.0},
        {"a+(a<<b)", 5},
        {"a+b<<c", 24},
        {"123 & 456", 72},
        {"12&255", 12},
        {"2*(a|b)", 6},
        {"8 >> 3", 1},
        {"-9 >> 1", -4},
        // Negative numbers are rounded towards zero, muparser rounds down: (-7) >> 1 is -4 there
        {"(-8) >> 1", -4},
        {"(-7) >> 1", -3},
        {"1 << 30", 1073741824},
        {"0 << 31", 0},
        {"0x7fffffff", 2147483647},
        {"0x97 + 0xff", 406},
        {"0xff-1", 254},
        {"2e3", 2000},
        {"2e-3", 0.002},
        {"1.25e+2-2.5e-1+3.75", 128.5},
        {"1+\t\n\v\f\r2", 3},
        {"1+2 # comment", 3},
        {"# comment\n1+2", 3},
        {"1 # first\n+2 # second", 2},
        {"(a+b)^5+strlength(\"a\")", 244},
        // Brackets
        {"(1+ 2*a)", 3},
        {"sqrt((2)+2)", 2},
        {"sqrt(a+(3))", 2},
        {"(1*(2*(3*(4*(5*(6*(7*(a+b))))))))", 15120},
        // Combined constants and variables
        {"2*b*5 + 4*b", 28},
        {"2*a/3", 2.0 / 3.0},
        {"2+b*3+b", 10},
        {"b+2+b*3", 10},
        {"(2*b+1)*4", 20},
        {"4*(2*b+1)", 20},
        // Functions
        {"exp(ln(7))", 7},
        {"1-(e^(ln(7)))", -6},
        {"10^log(5)", 40.68531},
        {"10^log10(5)", 5},
        {"2^log2(4)", 4},
        {"-(2^1.1)", -2.14354692},
        {"(cos(2.41)/b)", -0.372056},
        {"min(4/0,2)", 2},
        {"max(3*a+1, 1)*2", 8},
        {"2*sum(-1,2,-(-a))+2", 6},
        {"sum(1,-max(1,2),3)*2", 4},
        {"sum(1*3, 2*sum(1,2,2), a+2)", 16},
        {"sum(1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2)", 24},
        {"sum(2000000000,-2000000000,7)", 7},
        // Conditions
        {"a<b ? 128 : 255", 128},
        {"(a>b)&&(a<b) ? 128 : 255", 255},
        {"1>0 ? 1>2 ? 128 : 255 : 1>0 ? 32 : 64", 255},
        {"1>2 ? 1>0 ? 128 : 255 : 1>2 ? 32 : 64", 64},
        {"1>2 ? 1>2 ? 128 : 255 : 1>0 ? 32 : 1>2 ? 64 : 16", 32},
        {"sum(3, (a>b) ? 3 : 10)*10", 130},
        {"(a>b) ? sum(3, (a<b) ? 3 : 10,10,20)*10 : sum(3, (a<b) ? 3 : 10)*10", 60},
        {"((1/0)>1 && (-1/0)<-1 && ~((0/0)==(0/0))) ? 1 : 0", 1},
        // Assignments
        {"a = 1+sin(b)", 1.909297},
        {"2*(a=b+1)", 6},
        {"(a=b+1)*2", 6},
        // Long expressions, reference: MATLAB
        {"1+2-3*4/5^6*(2*(1-5+(3*7^9)*(4+6*7-3)))+12", -7995810.09926},
        {"(a/((((b+(((e*(((((pi*((((3.45*((pi+a)+pi))+b)+b)*a))+0.68)+e)+a)/a))+a)+b))+b)*a)-pi))", 0.00377999},
        {"(((-9))-e/(((((((pi-(((-7)+(-3)/4/e))))/(((-5))-2)-((pi+(-0))*(sqrt((e+e))*(-8))*(((-pi)+(-pi)-(-9)*(6*5))"
         "/(-e)-e))/2)/((((sqrt(2/(-e)+6)-(4-2))+((5/(-2))/(1*(-pi)+3))/8)*pi*((pi/((-2)/(-6)*1*(-1))*(-6)+(-e)))))/"
         "((e+(-2)+(-e)*((((-3)*9+(-e)))+(-9)))))))-((((e-7+(((5/pi-(3/1+pi)))))/e)/(-5))/(sqrt((((((1+(-7))))+((((-"
         "e)*(-e)))-8))*(-5)/((-e)))*(-6)-((((((-2)-(-9)-(-e)-1)/3))))/(sqrt((8+(e-((-6))+(9*(-9))))*(((3+2-8))*(7+6"
         "+(-5))+((0/(-e)*(-pi))+7)))+(((((-e)/e/e)+((-6)*5)*e+(3+(-5)/pi))))+pi))/sqrt((((9))+((((pi))-8+2))+pi))/e"
         "*4)*((-5)/(((-pi))*(sqrt(e)))))-(((((((-e)*(e)-pi))/4+(pi)*(-9)))))))+(-pi)",
         -12.23016549},
    };

    for (const auto &test : expressions)
    {
        for (int mode = 0; mode < 8; ++mode)
        {
            ParserTester::c_iCount++;
            try
            {
                float_type real[] = {1, 2, 3};
                Value value[] = {1., 2., 3.};
                const char *szName[] = {"a", "b", "c"};

                ParserX p({.packages = (unsigned)((mode & 1) ? pckALL_COMPLEX : pckALL_NON_COMPLEX),
                           .optimize = (mode & 2) != 0});
                for (int i = 0; i < 3; ++i)
                    p.DefineVar(szName[i], (mode & 4) ? Variable(&real[i]) : Variable(&value[i]));
                Program f = p.Compile(test.szExpr);

                // The first evaluation creates the bytecode
                for (float_type result : {f.Eval().GetFloat(), f.Eval().GetFloat(), f.EvalFloat()})
                {
                    if (!(std::fabs(result - test.result) <= 1e-5 * std::fabs(test.result)))
                    {
                        *m_stream << "\n  " << test.szExpr << " : " << result << "; expected=" << test.result
                                  << " (mode " << mode << ")";
                        iNumErr++;
                    }
                }
            }
            catch (ParserError &e)
            {
                *m_stream << "\n  " << test.szExpr << " : " << e.GetMsg() << " (mode " << mode << ")";
                iNumErr++;
            }
        }
    }

    // Invalid expressions
    iNumErr += ThrowTest("1,", ecUNEXPECTED_COMMA, 1);
    iNumErr += ThrowTest("sin(8),", ecUNEXPECTED_COMMA, 6);
    iNumErr += ThrowTest("(1*a,2,3)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sum(,)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("sum(1,2,)", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("sum(a<b?(1,0,0):3)", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("6, +, +, 1, +, +", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("\"\",\"\",9", ecUNEXPECTED_COMMA);
    iNumErr += ThrowTest("1+++sin(2)", ecUNEXPECTED_OPERATOR);
    iNumErr += ThrowTest("5+()", ecUNEXPECTED_PARENS);
    iNumErr += ThrowTest("2e", ecUNEXPECTED_VAL);
    iNumErr += ThrowTest("2e*3", ecUNEXPECTED_VAL);
    iNumErr += ThrowTest("1+2e-", ecUNEXPECTED_VAL);
    iNumErr += ThrowTest("2E+", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest("1+\x01 2", ecUNASSIGNABLE_TOKEN);
    iNumErr += ThrowTest(":3", ecMISPLACED_COLON, 0);
    iNumErr += ThrowTest("(a<b) ? 1 : 2 : 3", ecMISPLACED_COLON);
    iNumErr += ThrowTest("(a<b) ? (b<c) ? 1 : 2", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest("a+b+c=10", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("a=b=3", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("3=4", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("sin(8)=4", ecASSIGNMENT_TO_VALUE);
    iNumErr += ThrowTest("\"abcd\"+100", ecEVAL);

    iNumErr += ThrowTest("1:0/0", ecDOMAIN_ERROR);

    // Values and variables following each other
    iNumErr += ThrowTest("2 a", ecUNEXPECTED_VAR, 2);
    iNumErr += ThrowTest("a b", ecUNEXPECTED_VAR, 2);
    iNumErr += ThrowTest("a pi", ecUNEXPECTED_VAL, 2);
    iNumErr += ThrowTest("1 2", ecUNEXPECTED_VAL, 2);
    iNumErr += ThrowTest("sin sin(1)", ecUNEXPECTED_FUN, 4);
    iNumErr += ThrowTest("a(1)", ecUNEXPECTED_PARENS, 1);
    iNumErr += ThrowTest("&& a", ecUNEXPECTED_OPERATOR, 0);
    iNumErr += ThrowTest("true && && false", ecUNEXPECTED_OPERATOR, 8);
    iNumErr += ThrowTest("a?", ecUNEXPECTED_EOF, 2);
    iNumErr += ThrowTest("{1}", ecUNEXPECTED_CURLY_BRACKET, 0);
    iNumErr += ThrowTest("(a<b ? 1)", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest("sin(a<b ? 1)", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest("va[a<b ? 1]", ecMISSING_ELSE_CLAUSE);
    iNumErr += ThrowTest("a<b ? 1\n2", ecMISSING_ELSE_CLAUSE);

    Assessment(iNumErr);
    return iNumErr;
}

} // namespace mup
