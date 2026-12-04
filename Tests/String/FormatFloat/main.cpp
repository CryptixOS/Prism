/*
 * Created by v1tr10l7 on 15.11.2026.
 * Copyright (c) 2024-2026, Szymon Zemke <v1tr10l7@proton.me>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <Prism/Test/Test.hpp>

#include <limits>
#include <string.h>
#include <string>
#include <string_view>
import Prism.String.Formatter;
import Prism.String.StdFormatters;
import Prism.Test.Test;

using namespace Prism;

// Floating point (hosted targets) and the Prism.String.StdFormatters module.
// Expected values match fmt for the same format strings and arguments.

static void Check(const char* what, StringView got, StringView want)
{
    if (got.Size() == want.Size()
        && memcmp(got.Raw(), want.Raw(), want.Size()) == 0)
        return;
    FAIL(Format("{}\n  got:  [{}]\n  want: [{}]", what, got, want));
}

#define Expect(want, ...) Check(#__VA_ARGS__, Format(__VA_ARGS__), want)

TEST_CASE(shortest_round_trip)
{
    Expect("1.5", "{}", 1.5);
    Expect("0.1", "{}", 0.1);
    Expect("0.1", "{}", 0.1f);
    Expect("2.5", "{}", 2.5L);
    Expect("1e+20", "{}", 1e20);
    Expect("-0", "{}", -0.0);
    Expect("100", "{}", 100.0);
}

TEST_CASE(precision_and_types)
{
    Expect("3.14", "{:.2f}", 3.14159);
    Expect("3.14", "{:.2}", 3.14159); // precision alone is fixed
    Expect("2.000", "{:.3f}", 2.0);
    Expect("1.235e+03", "{:.3e}", 1234.56);
    Expect("1.235E+03", "{:.3E}", 1234.56);
    Expect("0.0001", "{:g}", 0.0001);
    Expect("1E-10", "{:G}", 1e-10);
}

TEST_CASE(non_finite)
{
    Expect("inf", "{}", std::numeric_limits<double>::infinity());
    Expect("-inf", "{}", -std::numeric_limits<double>::infinity());
    Expect("nan", "{}", std::numeric_limits<double>::quiet_NaN());
    Expect("INF", "{:F}", std::numeric_limits<double>::infinity());
}

TEST_CASE(mixed_with_other_arguments)
{
    Expect("GPU 'x' (7.5GB VRAM)", "GPU '{}' ({}GB VRAM)", "x", 7.5);
    Expect("1, 2.5, three", "{}, {}, {}", 1, 2.5f, "three");
}

TEST_CASE(std_strings)
{
    std::string      str  = "hello";
    std::string_view view = "world";
    Expect("hello world", "{} {}", str, view);
    Expect("[   hello]", "[{:>8}]", str);
    Expect("[world   ]", "[{:<8}]", view);
    Expect("", "{}", std::string());
}
