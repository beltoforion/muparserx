#include <muparserx/Parser.h>
#ifdef USE_SLJIT
#include <muparserx/jit/JitSljit.h>
#endif

int main()
{
#ifdef USE_SLJIT
    mup::ParserX parser({.jit = std::make_shared<mup::JitSljit>()});
#else
    mup::ParserX parser;
#endif
    mup::float_type x = 16;
    parser.DefineVar("x", &x);
    parser.SetExpr("x/4+sqrt(x)");
    if (parser.EvalFloat() != 8 || parser.EvalFloat() != 8)
        return 1;

    parser.SetExpr("[1 2;3 4][1,0] + sqrt(16)");
    return parser.Eval().GetFloat() == 7 ? 0 : 1;
}
