#ifdef USE_OLD_HEADER
#include "mpParser.h"
#else
#include <muparserx/Parser.h>
#endif

int main()
{
    mup::ParserX parser;
    parser.SetExpr("[1 2;3 4][1,0] + sqrt(16)");
    return parser.Eval().GetFloat() == 7 ? 0 : 1;
}
