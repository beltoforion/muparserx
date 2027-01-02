#include <muparserx/Parser.h>
#ifdef USE_SLJIT
#include <muparserx/jit/JitSljit.h>
#endif

int main()
{
    mup::ParserX parser;
    mup::float_type x = 16;
    parser.DefineVar("x", &x);
#ifdef USE_SLJIT
    mup::Program f = parser.Compile("x/4+sqrt(x)", mup::JitSljit());
#else
    mup::Program f = parser.Compile("x/4+sqrt(x)");
#endif
    if (f.EvalFloat() != 8 || f.EvalFloat() != 8)
        return 1;
#ifdef USE_SLJIT
    if (f.GetBackend() != "sljit")
        return 1;
#endif

    f = parser.Compile("[1 2;3 4][1,0] + sqrt(16)");
    return f.Eval().GetFloat() == 7 ? 0 : 1;
}
