/** \example example.cpp
    This is example code showing you how to use muparserx.

<pre>
               __________                                 ____  ___
    _____  __ _\______   \_____ _______  ______ __________\   \/  /
   /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
  |  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
  |__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
        \/                     \/           \/     \/           \_/
  Copyright (C) 2026 Ingo Berg, et al.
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

//---------------------------------------------------------------------------
//
//  muparserx
//
//  example.cpp - Demonstrates how to use muparserx
//
//---------------------------------------------------------------------------

/** \brief This macro will enable mathematical constants like M_PI. */
#include <chrono>
#include <iostream>
#include <iterator>
#include <limits>
#include <string>
#include <typeinfo>

//--- muparserx framework -------------------------------------------------------------------------
#include <muparserx/Parser.h>

using namespace std;
using namespace mup;

const std::string sPrompt = "muparserx> ";

//-------------------------------------------------------------------------------------------------
// The following classes will be used to list muParserX variables, constants
// from this console application
//-------------------------------------------------------------------------------------------------

//-------------------------------------------------------------------------------------------------
class FunPrint : public ICallback
{
public:
    FunPrint()
        : ICallback(cmFUNC, "print", 1)
    {}

    void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/) override
    {
        console() << stack[0].Get()->ToString() << "\n";
        Return(stack, 0, (float_type)0.0);
    }

    const char *GetDesc() const override { return ""; }

    IToken *Clone() const override { return new FunPrint(*this); }
}; // class FunPrint

//-------------------------------------------------------------------------------------------------
class FunTest0 : public ICallback
{
public:
    FunTest0()
        : ICallback(cmFUNC, "test0", 0)
    {}

    void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/) override { Return(stack, 0, (float_type)0.0); }

    const char *GetDesc() const override { return ""; }

    IToken *Clone() const override { return new FunTest0(*this); }
}; // class FunTest0

//-------------------------------------------------------------------------------------------------
class FunListVar : public ICallback
{
public:
    FunListVar()
        : ICallback(cmFUNC, "list_var", 0)
    {}

    void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/) override
    {
        ParserXBase &parser = *GetParent();

        console() << "\nParser variables:\n";
        console() << "-----------------\n";

        // Query the used variables (must be done after calc)
        var_maptype vmap = parser.GetVar();
        if (!vmap.size())
        {
            console() << "Expression does not contain variables\n";
        }
        else
        {
            var_maptype::iterator item = vmap.begin();
            for (; item != vmap.end(); ++item)
            {
                // You can dump the token into a stream via the "<<" operator
                console() << "  " << item->first << " =  " << *(item->second);

                // If you need more specific information cast the token to a variable object
                Variable &v = (Variable &)(*(item->second));
                console() << "  (type=\"" << v.GetType() << "\"; ptr=0x" << hex << v.GetPtr() << ")\n";
            }
        }

        Return(stack, 0, (float_type)vmap.size());
    }

    const char *GetDesc() const override
    {
        return "list_var() - List all variables of the parser bound to this function and returns the number of defined "
               "variables.";
    }

    IToken *Clone() const override { return new FunListVar(*this); }
}; // class FunListVar

//-------------------------------------------------------------------------------------------------
class FunListConst : public ICallback
{
public:
    FunListConst()
        : ICallback(cmFUNC, "list_const", 0)
    {}

    void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/) override
    {
        ParserXBase &parser = *GetParent();

        console() << "\nParser constants:\n";
        console() << "-----------------\n";

        val_maptype cmap = parser.GetConst();
        if (!cmap.size())
        {
            console() << "No constants defined\n";
        }
        else
        {
            val_maptype::iterator item = cmap.begin();
            for (; item != cmap.end(); ++item)
                console() << "  " << item->first << " =  " << (Value &)(*(item->second)) << "\n";
        }

        Return(stack, 0, (float_type)cmap.size());
    }

    const char *GetDesc() const override
    {
        return "list_const() - List all constants of the parser bound to this function and returns the number of "
               "defined constants.";
    }

    IToken *Clone() const override { return new FunListConst(*this); }
}; // class FunListConst

//-------------------------------------------------------------------------------------------------
class FunBenchmark : public ICallback
{
public:
    FunBenchmark()
        : ICallback(cmFUNC, "bench", 0)
    {}

    void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/) override
    {
        const char *sExpr[] = {
            "sin(a)",
            "cos(a)",
            "tan(a)",
            "sqrt(a)",
            "(a+b)*3",
            "a^2+b^2",
            "a^3+b^3",
            "a^4+b^4",
            "a^5+b^5",
            "a*2+b*2",
            "-(b^1.1)",
            "a + b * c",
            "a * b + c",
            "a+b*(a+b)",
            "(1+b)*(-3)",
            "e^log(7*a)",
            "10^log(3+b)",
            "a+b-e*pi/5^6",
            "a^b/e*pi-5+6",
            "sin(a)+sin(b)",
            "(cos(2.41)/b)",
            "-(sin(pi+a)+1)",
            "a-(e^(log(7+b)))",
            "sin(((a-a)+b)+a)",
            "((0.09/a)+2.58)-1.67",
            "abs(sin(sqrt(a^2+b^2))*255)",
            "abs(sin(sqrt(a*a+b*b))*255)",
            "cos(0.90-((cos(b)/2.89)/e)/a)",
            "(1*(2*(3*(4*(5*(6*(a+b)))))))",
            "abs(sin(sqrt(a^2.1+b^2.1))*255)",
            "(1*(2*(3*(4*(5*(6*(7*(a+b))))))))",
            "1/(a*sqrt(2*pi))*e^(-0.5*((b-a)/a)^2)",
            "1+2-3*4/5^6*(2*(1-5+(3*7^9)*(4+6*7-3)))+12",
            "1+b-3*4/5^6*(2*(1-5+(3*7^9)*(4+6*7-3)))+12*a",
            "(b+1)*(b+2)*(b+3)*(b+4)*(b+5)*(b+6)*(b+7)*(b+8)*(b+9)*(b+10)*(b+11)*(b+12)",
            "(a/((((b+(((e*(((((pi*((((3.45*((pi+a)+pi))+b)+b)*a))+0.68)+e)+a)/a))+a)+b))+b)*a)-pi))",
            "(((-9))-e/(((((((pi-(((-7)+(-3)/4/e))))/"
            "(((-5))-2)-((pi+(-0))*(sqrt((e+e))*(-8))*(((-pi)+(-pi)-(-9)*(6*5))/(-e)-e))/2)/((((sqrt(2/"
            "(-e)+6)-(4-2))+((5/(-2))/(1*(-pi)+3))/8)*pi*((pi/((-2)/(-6)*1*(-1))*(-6)+(-e)))))/"
            "((e+(-2)+(-e)*((((-3)*9+(-e)))+(-9)))))))-((((e-7+(((5/pi-(3/1+pi)))))/e)/(-5))/"
            "(sqrt((((((1+(-7))))+((((-e)*(-e)))-8))*(-5)/((-e)))*(-6)-((((((-2)-(-9)-(-e)-1)/3))))/"
            "(sqrt((8+(e-((-6))+(9*(-9))))*(((3+2-8))*(7+6+(-5))+((0/(-e)*(-pi))+7)))+(((((-e)/e/e)+((-6)*5)*e+(3+(-5)/"
            "pi))))+pi))/sqrt((((9))+((((pi))-8+2))+pi))/e*4)*((-5)/(((-pi))*(sqrt(e)))))-(((((((-e)*(e)-pi))/"
            "4+(pi)*(-9)))))))+(-pi)",
        };

        ParserX parser;
        Value a((float_type)1.0);
        Value b((float_type)2.0);
        Value c((float_type)3.0);

        parser.DefineVar("a", Variable(&a));
        parser.DefineVar("b", Variable(&b));
        parser.DefineVar("c", Variable(&c));

        const int count = 400000;
        double sum = 0;
        for (const char *expr : sExpr)
        {
            parser.SetExpr(expr);
            parser.Eval(); // creates the bytecode

            auto start = std::chrono::steady_clock::now();
            for (int n = 0; n < count; ++n)
                parser.Eval();

            std::chrono::duration<double> time = std::chrono::steady_clock::now() - start;
            sum += count / time.count();
            console() << (long)(count / time.count()) << " evaluations per second: " << expr << "\n";
        }

        const double avg_eval_per_sec = sum / std::size(sExpr);
        Return(stack, 0, (float_type)avg_eval_per_sec);
    }

    const char *GetDesc() const override { return "bench() - Perform a benchmark with a set of standard functions."; }

    IToken *Clone() const override { return new FunBenchmark(*this); }
}; // class FunBenchmark

//-------------------------------------------------------------------------------------------------
class FunListFunctions : public ICallback
{
public:
    FunListFunctions()
        : ICallback(cmFUNC, "list_fun", 0)
    {}

    void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/) override
    {
        ParserXBase &parser = *GetParent();

        console() << "\nParser functions:\n";
        console() << "----------------\n";

        fun_maptype fmap = parser.GetFunDef();
        if (!fmap.size())
        {
            console() << "No functions defined\n";
        }
        else
        {
            val_maptype::iterator item = fmap.begin();
            for (; item != fmap.end(); ++item)
            {
                ICallback *pFun = (ICallback *)item->second.Get();
                console() << pFun->GetDesc() << "\n";
            }
        }

        Return(stack, 0, (float_type)fmap.size());
    }

    const char *GetDesc() const override
    {
        return "list_fun() - List all parser functions and returns the total number of defined functions.";
    }

    IToken *Clone() const override { return new FunListFunctions(*this); }
}; // class FunListFunctions

//-------------------------------------------------------------------------------------------------
class FunEnableOptimizer : public ICallback
{
public:
    FunEnableOptimizer()
        : ICallback(cmFUNC, "enable_optimizer", 1)
    {}

    void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/) override
    {
        ParserXBase &parser = *GetParent();
        parser.EnableOptimizer(stack[0]->GetBool());
        Return(stack, 0, stack[0]->GetBool());
    }
    const char *GetDesc() const override
    {
        return "enable_optimizer(bool) - Calculate constant parts of the next expressions only once.";
    }

    IToken *Clone() const override { return new FunEnableOptimizer(*this); }
}; // class FunListFunctions

//-------------------------------------------------------------------------------------------------
class FunEnableDebugDump : public ICallback
{
public:
    FunEnableDebugDump()
        : ICallback(cmFUNC, "debug", 2)
    {}

    void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/) override
    {
        ParserXBase::EnableDebugDump(stack[0]->GetBool(), stack[1]->GetBool());
        if (stack[0]->GetBool())
        {
            console() << "Bytecode output activated.\n";
        }
        else
        {
            console() << "Bytecode output deactivated.\n";
        }

        if (stack[1]->GetBool())
        {
            console() << "Stack output activated.\n";
        }
        else
        {
            console() << "Stack output deactivated.\n";
        }

        Return(stack, 0, (float_type)0.0);
    }

    const char *GetDesc() const override
    {
        return "debug(bDumpRPN, bDumpStack) - Enable dumping of RPN and stack content.";
    }

    IToken *Clone() const override { return new FunEnableDebugDump(*this); }
}; // class FunEnableDebugDump

//-------------------------------------------------------------------------------------------------
class FunLang : public ICallback
{
public:
    FunLang()
        : ICallback(cmFUNC, "lang", 1)
    {}

    void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/) override
    {
        std::string sID = stack[0]->GetString();
        if (sID == "de")
        {
            ParserX::ResetErrorMessageProvider(new mup::ParserMessageProviderGerman);
        }
        else if (sID == "en")
        {
            ParserX::ResetErrorMessageProvider(new mup::ParserMessageProviderEnglish);
        }
        else
        {
            console() << "Invalid language ID\n";
        }

        Return(stack, 0, (float_type)0.0);
    }

    const char *GetDesc() const override
    {
        return "lang(sLang) - Set the language of error messages (i.e. \"de\" or \"en\").";
    }

    IToken *Clone() const override { return new FunLang(*this); }
}; // class FunLang

//---------------------------------------------------------------------------
void Splash()
{
    console() << "-------------------------------------------------------------------------\n";
    console() << "               __________                                 ____  ___\n";
    console() << "    _____  __ _\\______   \\_____ _______  ______ __________\\   \\/  /\n";
    console() << "   /     \\|  |  \\     ___/\\__  \\\\_  __ \\/  ___// __ \\_  __ \\     / \n";
    console() << "  |  Y Y  \\  |  /    |     / __ \\|  | \\/\\___ \\\\  ___/|  | \\/     \\ \n";
    console() << "  |__|_|  /____/|____|    (____  /__|  /____  >\\___  >__| /___/\\  \\\n";
    console() << "        \\/                     \\/           \\/     \\/           \\_/\n";
    console() << "  Version " << ParserXBase::GetVersion() << "\n";
    console() << "  Copyright (C) 2026 Ingo Berg";
    console() << "\n\n";
    console() << "-------------------------------------------------------------------------\n\n";
    console() << "Build configuration:\n\n";

#if defined(_DEBUG)
    console() << "- DEBUG build\n";
#else
    console() << "- RELEASE build\n";
#endif

#if defined(__clang__)
    console() << "- compiled with clang Version " << __clang_version__ << "\n";
#elif defined(__GNUC__)
    console() << "- compiled with GCC Version " << __GNUC__ << "." << __GNUC_MINOR__ << "." << __GNUC_PATCHLEVEL__
              << "\n";
#elif defined(_MSC_VER)
    console() << "- compiled with MSC Version " << _MSC_VER << "\n";
#endif

    console() << "- IEEE 754 (IEC 559) is "
              << ((std::numeric_limits<float_type>::is_iec559) ? "available" : " NOT AVAILABLE") << "\n";
    console() << "- " << sizeof(void *) * 8 << " bit\n";
    console() << "- Floating point type is \"" << typeid(float_type).name() << "\" ("
              << std::numeric_limits<float_type>::digits10 << " Digits)" << "\n";

    console() << "\n";
}

//---------------------------------------------------------------------------
void Help()
{
    console() << "-------------------------------------------------------------------------\n\n";
    console() << "Special parser functions:\n";
    console() << "  list_var()   - list parser variables and return the number of variables.\n";
    console() << "  list_fun()   - list parser functions and return  the number of functions\n";
    console() << "  list_const() - list all numeric parser constants\n";
    console() << "Command line commands:\n";
    console() << "  exprvar      - list all variables found in the last expression\n";
    console() << "  rpn          - Dump reverse polish notation of the current expression\n";
    console() << "  quit         - exits the parser\n";
    console() << "Constants:\n";
    console() << "  \"e\"   2.718281828459045235360287\n";
    console() << "  \"pi\"  3.141592653589793238462643\n";
    console() << "-------------------------------------------------------------------------\n\n";
}

//---------------------------------------------------------------------------
void ListExprVar(ParserXBase &parser)
{
    console() << "\nVariables found in : \"" << parser.GetExpr() << "\"\n";
    console() << "-----------------------------\n";

    // Query the used variables (must be done after calc)
    var_maptype vmap = parser.GetExprVar();
    if (!vmap.size())
    {
        console() << "Expression does not contain variables\n";
    }
    else
    {
        var_maptype::iterator item = vmap.begin();
        for (; item != vmap.end(); ++item)
            console() << "  " << item->first << " =  " << (Variable &)(*(item->second)) << "\n";
    }
}

//---------------------------------------------------------------------------
/** \brief Check for external keywords.
*/
int CheckKeywords(const char *a_szLine, ParserXBase &a_Parser)
{
    std::string sLine(a_szLine);

    if (sLine == "quit")
    {
        return -1;
    }
    else if (sLine == "exprvar")
    {
        ListExprVar(a_Parser);
        return 1;
    }
    else if (sLine == "rpn")
    {
        a_Parser.DumpRPN();
        return 1;
    }

    return 0;
}

//---------------------------------------------------------------------------
void Calc()
{
    ParserX parser(pckALL_NON_COMPLEX);

    // Create an array variable
    Value arr1(3, 0);
    arr1.At(0) = (float_type)1.0;
    arr1.At(1) = (float_type)2.0;
    arr1.At(2) = (float_type)3.0;

    Value arr2(3, 0);
    arr2.At(0) = (float_type)4.0;
    arr2.At(1) = (float_type)3.0;
    arr2.At(2) = (float_type)2.0;

    Value arr3(4, 0);
    arr3.At(0) = (float_type)1.0;
    arr3.At(1) = (float_type)2.0;
    arr3.At(2) = (float_type)3.0;
    arr3.At(3) = (float_type)4.0;

    Value arr4(3, 0);
    arr4.At(0) = (float_type)4.0;
    arr4.At(1) = false;
    arr4.At(2) = "hallo";

    // Create a 3x3 matrix with zero elements
    Value m1(3, 3, 0);
    m1.At(0, 0) = 1.0;
    m1.At(1, 1) = 1.0;
    m1.At(2, 2) = 1.0;

    Value m2(3, 3, 0);
    m2.At(0, 0) = 1.0;
    m2.At(0, 1) = 2.0;
    m2.At(0, 2) = 3.0;
    m2.At(1, 0) = 4.0;
    m2.At(1, 1) = 5.0;
    m2.At(1, 2) = 6.0;
    m2.At(2, 0) = 7.0;
    m2.At(2, 1) = 8.0;
    m2.At(2, 2) = 9.0;

    Value val[5];
    val[0] = (float_type)1.1;
    val[1] = 1.0;
    val[2] = false;
    val[3] = "Hello";
    val[4] = "World";

    Value fVal[3];
    fVal[0] = (int_type)1;
    fVal[1] = (float_type)2.22;
    fVal[2] = (float_type)3.33;

    Value sVal[3];
    sVal[0] = "hello";
    sVal[1] = "world";
    sVal[2] = "test";

    Value cVal[3];
    cVal[0] = mup::cmplx_type(1, 1);
    cVal[1] = mup::cmplx_type(2, 2);
    cVal[2] = mup::cmplx_type(3, 3);

    Value ans;
    parser.DefineVar("ans", Variable(&ans));

    // some tests for vectors
    parser.DefineVar("va", Variable(&arr1));
    parser.DefineVar("vb", Variable(&arr2));
    parser.DefineVar("vc", Variable(&arr3));
    parser.DefineVar("vd", Variable(&arr4));
    parser.DefineVar("m1", Variable(&m1));
    parser.DefineVar("m2", Variable(&m2));

    parser.DefineVar("a", Variable(&fVal[0]));
    parser.DefineVar("b", Variable(&fVal[1]));
    parser.DefineVar("c", Variable(&fVal[2]));

    parser.DefineVar("ca", Variable(&cVal[0]));
    parser.DefineVar("cb", Variable(&cVal[1]));
    parser.DefineVar("cc", Variable(&cVal[2]));

    parser.DefineVar("sa", Variable(&sVal[0]));
    parser.DefineVar("sb", Variable(&sVal[1]));

    parser.DefineConst("organisation", "whatever");

    // Add functions for inspecting the parser properties
    parser.DefineFun(new FunListVar);
    parser.DefineFun(new FunListFunctions);
    parser.DefineFun(new FunListConst);
    parser.DefineFun(new FunBenchmark);
    parser.DefineFun(new FunEnableOptimizer);
    parser.DefineFun(new FunEnableDebugDump);
    parser.DefineFun(new FunTest0);
    parser.DefineFun(new FunPrint);

    parser.DefineFun(new FunLang);

    parser.EnableAutoCreateVar(true);

    Value x = 1.0;
    Value y = std::complex<double>(0, 1);
    parser.DefineVar("x", Variable(&x));
    parser.DefineVar("y", Variable(&y));

    for (;;)
    {
        try
        {
            console() << sPrompt;

            std::string sLine;
            std::getline(mup::console_in(), sLine);

            switch (CheckKeywords(sLine.c_str(), parser))
            {
            case 0: break;
            case 1: continue;
            case -1: return;
            }

            parser.SetExpr(sLine);

            // The returned result is of type Value, value is a Variant like
            // type that can be either a boolean an integer or a floating point value
            ans = parser.Eval();
            console() << "Result (type: '" << ans.GetType() << "'):\n";
            console() << "ans = " << ans << "\n";
        }
        catch (ParserError &e)
        {
            if (e.GetPos() != -1)
            {
                std::string sMarker;
                sMarker.insert(0, sPrompt.size() + e.GetPos(), ' ');
                sMarker += "^\n";
                console() << sMarker;
            }

            console() << e.GetMsg() << " (Errc: " << std::dec << (int)e.GetCode() << ")" << "\n\n";
        } // try / catch
    } // for (;;)
}

//---------------------------------------------------------------------------
int main(int /*argc*/, char ** /*argv*/)
{
    Splash();
    Help();

    try
    {
        Calc();
    }
    catch (ParserError &e)
    {
        // Only erros raised during the initialization will end up here
        // expression related errors are treated in Calc()
        console() << "Initialization error:  " << e.GetMsg() << endl;
    }
    catch (std::runtime_error &)
    {
        console() << "aborting..." << endl;
    }

#ifdef MUP_LEAKAGE_REPORT
    IToken::LeakageReport();
#endif

    return 0;
}
