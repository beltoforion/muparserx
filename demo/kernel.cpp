// The part of the demo running in WebAssembly: evaluates a formula for a cloud of points.

#include "JitWasm.h"
#include "muparserx/Parser.h"

#include <cmath>
#include <string>
#include <vector>

using namespace mup;

static double x, y, r, t, s, c, mx, my;
static std::vector<float> g_x, g_y, g_z;
static ParserX g_parser(pckALL_NON_COMPLEX);
static std::string g_error;

extern "C"
{
    /** \brief Create the points number first, first+step, ... of an endless, evenly distributed sequence. */
    EMSCRIPTEN_KEEPALIVE const float *CreatePoints(int num, int first, int step, double radius)
    {
        g_x.resize(num);
        g_y.resize(num);
        g_z.resize(num);
        for (int i = 0; i < num; ++i)
        {
            const double n = first + (double)i * step + 1;
            const double u = std::fmod(n * 0.7548776662466927, 1), v = std::fmod(n * 0.5698402909980532, 1);
            g_x[i] = (float)(radius * std::sqrt(u) * std::cos(2 * M_PI * v));
            g_y[i] = (float)(radius * std::sqrt(u) * std::sin(2 * M_PI * v));
        }

        return g_x.data();
    }

    EMSCRIPTEN_KEEPALIVE const float *GetY() { return g_y.data(); }
    EMSCRIPTEN_KEEPALIVE const float *GetZ() { return g_z.data(); }

    /** \brief Set the formula.
          \param engine 0: general engine, 1: precompiled formulas, 2: machine code
          \return The error message or a null pointer
      */
    EMSCRIPTEN_KEEPALIVE const char *SetFormula(const char *szFormula, int engine)
    {
        try
        {
            ParserX p(pckALL_NON_COMPLEX);
            p.DefineVar("x", &x);
            p.DefineVar("y", &y);
            p.DefineVar("r", &r);
            p.DefineVar("t", &t);
            p.DefineVar("s", &s);
            p.DefineVar("c", &c);
            p.DefineVar("mx", &mx);
            p.DefineVar("my", &my);
            p.EnableOptimizer(engine > 0);
            if (engine == 2)
                p.SetJit(std::make_shared<JitWasm>());

            p.SetExpr(szFormula);
            x = y = r = t = s = c = 0.5;
            p.EvalFloat();
            g_parser = p;
            return nullptr;
        }
        catch (const ParserError &e)
        {
            g_error = e.GetMsg();
            return g_error.c_str();
        }
    }

    /** \brief Evaluate the formula for the first num points.
          \return false if there is no result for one of them
      */
    EMSCRIPTEN_KEEPALIVE bool Evaluate(int num, double time, double pointerX, double pointerY)
    {
        t = time;
        s = std::sin(t);
        c = std::cos(t);
        mx = pointerX;
        my = pointerY;
        try
        {
            for (int i = 0; i < num; ++i)
            {
                x = g_x[i];
                y = g_y[i];
                r = std::sqrt(x * x + y * y);
                g_z[i] = (float)g_parser.EvalFloat();
            }
            return true;
        }
        catch (const ParserError &)
        {
            return false;
        }
    }
}
