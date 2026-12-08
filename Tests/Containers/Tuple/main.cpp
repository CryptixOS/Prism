/*
 * Created by v1tr10l7 on 26.04.2025.
 * Copyright (c) 2024-2025, Szymon Zemke <v1tr10l7@proton.me>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <Prism/Test/Test.hpp>
#include <iostream>
import Prism.Test.Test;
import Prism.String.String;
import Prism.Containers.Tuple;

using namespace Prism;
using namespace Prism::Literals;

TEST_CASE(tuple_get)
{
    Tuple tuple{10, 2.50, "Hello"_s};

    EXPECT_EQ(tuple.Get<0>(), 10);
    EXPECT_APPROXIMATE(tuple.Get<1>(), 2.50);
    EXPECT_EQ(tuple.Get<2>(), "Hello"_s);
}

static_assert(IsTupleLikeV<Tuple<int, char>>);
static_assert(IsTupleLikeV<const Tuple<int>&>);
static_assert(TupleLikeType<Tuple<>>);

TEST_CASE(tuple_apply_mutates_lvalue)
{
    Tuple<int, long, char> tuple;
    usize                  i = 0;
    Apply(
        [&](auto&&... args)
        {
            (Invoke([&]<typename T>(T& arg) { arg = T(++i * 10); }, args),
             ...);
        },
        tuple);

    EXPECT_EQ(tuple.Get<0>(), 10);
    EXPECT_EQ(tuple.Get<1>(), 20l);
    EXPECT_EQ(tuple.Get<2>(), char(30));
}

static int Sum3(int a, int b, int c) { return a + b + c; }

TEST_CASE(tuple_apply_function_pointer)
{
    Tuple<int, int, int> tuple(1, 2, 3);
    EXPECT_EQ(Apply(Sum3, tuple), 6);
    EXPECT_EQ(Apply(&Sum3, AsConst(tuple)), 6);
    EXPECT_EQ(Apply([](int a, int b, int c) { return a * b * c; },
                    Tuple<int, int, int>(2, 3, 4)),
              24);
}

TEST_CASE(tuple_apply_rvalue_moves)
{
    Tuple<String> tuple("Hello"_s);
    String        moved = Apply([](String&& s) { return Move(s); }, Move(tuple));
    EXPECT_EQ(moved, "Hello"_s);
}

TEST_CASE(tuple_converting_constructor)
{
    Tuple<int, const char*> source(7, "str");
    Tuple<long, StringView> converted(source);
    EXPECT_EQ(converted.Get<0>(), 7l);
    EXPECT_EQ(converted.Get<1>(), "str"_sv);
}

TEST_CASE(tuple_swap)
{
    Tuple<int, String> a(1, "a"_s);
    Tuple<int, String> b(2, "b"_s);
    Swap(a, b);
    EXPECT_EQ(a.Get<0>(), 2);
    EXPECT_EQ(b.Get<1>(), "a"_s);
}

// Get<I>() of a constexpr Tuple is a constant expression.
constexpr Tuple<int, char, long> kConstantTuple(1, 'x', 3l);
static_assert(kConstantTuple.Get<0>() == 1);
static_assert(kConstantTuple.Get<1>() == 'x');
static_assert(kConstantTuple.Get<2>() == 3l);
static_assert(MakeTuple(4, 5).Get<1>() == 5);

template <int N>
struct NonTypeArgument
{
    static constexpr int Value = N;
};
static_assert(NonTypeArgument<kConstantTuple.Get<0>()>::Value == 1);
static_assert(NonTypeArgument<MakeTuple(7, 8).Get<0>()>::Value == 7);

TEST_CASE(tuple_constexpr_get)
{
    constexpr int value = kConstantTuple.Get<2>();
    EXPECT_EQ(value, 3);
}
