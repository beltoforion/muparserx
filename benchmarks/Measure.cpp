// Standalone driver for comparing warm evaluation times with the same input file.
#include <muparserx/Parser.h>

#include <bit>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>

using Clock = std::chrono::steady_clock;

template <typename Number, typename Eval> void measure(std::istream &input, int n, Eval eval)
{
    Number a(1.1), b(2.2), c(3.3), x(2.123456), y(3.123456), z(4.123456), w(5.123456);
    const auto swapInputs = [&] {
        std::swap(a, b);
        std::swap(x, y);
    };
    mup::ParserX p(mup::pckALL_NON_COMPLEX);
    p.DefineVar("a", &a);
    p.DefineVar("b", &b);
    p.DefineVar("c", &c);
    p.DefineVar("x", &x);
    p.DefineVar("y", &y);
    p.DefineVar("z", &z);
    p.DefineVar("w", &w);

    std::string line;
    while (std::getline(input, line))
    {
        const auto pos = line.find_first_not_of(" \t\r");
        if (pos == std::string::npos || line[pos] == '#')
            continue;

        const auto expression = line.substr(pos, line.find_last_not_of(" \t\r") - pos + 1);
        try
        {
            // Keep compilation outside the loop and check both sets of inputs.
            const auto t0 = Clock::now();
            mup::Program f = p.Compile(expression);
            const auto first = eval(f);
            const auto t1 = Clock::now();
            swapInputs();
            const auto second = eval(f);
            swapInputs();
            for (int i = 0; i < 128; ++i)
                eval(f);

            double sum = 0;
            auto start = Clock::now();
            for (int j = 0; j < n; ++j)
            {
                sum += eval(f);
                swapInputs();
            }
            auto end = Clock::now();
            const auto ns = [](auto d) { return std::chrono::duration_cast<std::chrono::nanoseconds>(d).count(); };
            std::cout << ns(end - start) << " " << ns(t1 - t0) << " " << std::bit_cast<std::uint64_t>(first) << " "
                      << std::bit_cast<std::uint64_t>(second) << " " << std::bit_cast<std::uint64_t>(sum) << '\n';
        }
        catch (mup::ParserError &ex)
        {
            std::cout << "error " << int(ex.GetCode()) << "\n";
            a = 1.1;
            b = 2.2;
            x = 2.123456;
            y = 3.123456;
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 4)
    {
        std::cerr << "Usage: measure FILE EVEN_ITERATIONS float|eval|value\n";
        return 1;
    }

    std::ifstream input(argv[1]);
    const std::string_view count(argv[2]), mode(argv[3]);
    int n = 0;
    const auto [end, error] = std::from_chars(count.data(), count.data() + count.size(), n);
    if (!input || error != std::errc{} || end != count.data() + count.size() || n <= 0 || n % 2 != 0)
        return 1;

    const auto eval = [](mup::Program &f) { return f.Eval().GetFloat(); };
    if (mode == "float")
        measure<double>(input, n, [](mup::Program &f) { return f.EvalFloat(); });
    else if (mode == "eval")
        measure<double>(input, n, eval);
    else if (mode == "value")
        measure<mup::Value>(input, n, eval);
    else
        return 1;
}
