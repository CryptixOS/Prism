/*
 * Created by v1tr10l7 on 08.12.2026.
 * Copyright (c) 2024-2026, Szymon Zemke <v1tr10l7@proton.me>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <Prism/Test/Test.hpp>
import Prism.Test.Test;
import Prism.Containers.Vector;
import Prism.String.String;
import Prism.Utility.Optional;
import Prism.Utility.Reflect;

using namespace Prism;
using namespace Prism::Literals;

struct Empty
{
};
static_assert(FieldCount<Empty> == 0);
static_assert(FieldNames<Empty>.Size() == 0);

struct One
{
    int Value;
};
static_assert(FieldCount<One> == 1);
static_assert(FieldNames<One>[0] == "Value"_sv);

struct WithDefaultsAndMethods
{
    int         Count = 3;
    const char* Label = "label";
    double      Scale{1.5};

    constexpr int  Twice() const { return Count * 2; }
    static int     StaticHelper() { return 0; }
    static int     s_Shared;
};
static_assert(FieldCount<WithDefaultsAndMethods> == 3);
static_assert(FieldNames<WithDefaultsAndMethods>[2] == "Scale"_sv);

struct Inner
{
    int A;
    int B;
};
struct Nested
{
    Inner In;
    char  Tag;
    Inner Out;
};
static_assert(FieldCount<Inner> == 2);
static_assert(FieldCount<Nested> == 3);
static_assert(FieldNames<Nested>[0] == "In"_sv);
static_assert(FieldNames<Nested>[2] == "Out"_sv);
static_assert(IsSameV<FieldType<Nested, 0>, Inner>);
static_assert(IsSameV<FieldType<Nested, 1>, char>);

struct PrismMembers
{
    String        Name;
    Vector<int>   Values;
    Optional<int> Maybe;
    StringView    View;
};
static_assert(FieldCount<PrismMembers> == 4);
static_assert(FieldNames<PrismMembers>[1] == "Values"_sv);
static_assert(IsSameV<FieldType<PrismMembers, 2>, Optional<int>>);

enum class Mode : u8
{
    eOff,
    eOn,
};
struct WithEnum
{
    Mode Current;
    u32  Flags;
};
static_assert(FieldCount<WithEnum> == 2);
static_assert(IsSameV<FieldType<WithEnum, 0>, Mode>);
static_assert(IsSameV<FieldType<const WithEnum&, 1>, u32>);

struct Odd_Names
{
    int  m_value_1;
    int  _leading;
    int  x2y3;
    char trailing_;
    int  A;
};
static_assert(FieldCount<Odd_Names> == 5);
static_assert(FieldNames<Odd_Names>[0] == "m_value_1"_sv);
static_assert(FieldNames<Odd_Names>[1] == "_leading"_sv);
static_assert(FieldNames<Odd_Names>[2] == "x2y3"_sv);
static_assert(FieldNames<Odd_Names>[3] == "trailing_"_sv);
static_assert(FieldNames<Odd_Names>[4] == "A"_sv);
static_assert(FieldNames<const Odd_Names&>[4] == "A"_sv);

namespace Some::Where
{
    template <typename T, int N>
    struct Templated
    {
        T   First;
        int Second;
    };
} // namespace Some::Where
static_assert(FieldNames<Some::Where::Templated<long, 3>>[1] == "Second"_sv);

struct MaxFields
{
    int f00, f01, f02, f03, f04, f05, f06, f07, f08, f09, f10, f11, f12, f13,
        f14, f15, f16, f17, f18, f19, f20, f21, f22, f23, f24, f25, f26, f27,
        f28, f29, f30, f31;
};
static_assert(FieldCount<MaxFields> == ReflectMaxFields);
static_assert(FieldNames<MaxFields>[0] == "f00"_sv);
static_assert(FieldNames<MaxFields>[31] == "f31"_sv);

// One more still counts; VisitFields and FieldNames reject it with a
// static_assert (not testable without a compile-fail test).
struct OverMax
{
    MaxFields Fields;
    int  g00, g01, g02, g03, g04, g05, g06, g07, g08, g09, g10, g11, g12, g13,
        g14, g15, g16, g17, g18, g19, g20, g21, g22, g23, g24, g25, g26, g27,
        g28, g29, g30, g31, g32;
};
static_assert(FieldCount<OverMax> == ReflectMaxFields + 2);

// Non-aggregates are rejected.
class WithConstructor
{
  public:
    WithConstructor(int value)
        : Value(value)
    {
    }
    int Value;
};
class WithPrivate
{
  public:
    int Visible;
    int Hidden() const { return m_Hidden; }

  private:
    int m_Hidden = 0;
};
struct Base
{
    int A;
};
struct Derived : Base
{
    int B;
};
struct EmptyBase
{
};
struct DerivedFromEmpty : EmptyBase
{
    int B;
};
union Union
{
    int   I;
    float F;
};
static_assert(!Reflectable<WithConstructor>);
static_assert(!Reflectable<WithPrivate>);
static_assert(!Reflectable<Derived>);
static_assert(!Reflectable<DerivedFromEmpty>);
static_assert(!Reflectable<Union>);
static_assert(!Reflectable<int>);
static_assert(!Reflectable<int[3]>);
static_assert(Reflectable<const One&>);

constexpr int SumInConstantExpression()
{
    Inner inner{3, 4};
    VisitFields(inner, [](int& a, int& b) { a *= 10, b *= 10; });
    return VisitFields(inner, [](int a, int b) { return a + b; });
}
static_assert(SumInConstantExpression() == 70);

TEST_CASE(reflect_visit_fields_writes_through)
{
    Nested nested{{1, 2}, 'x', {3, 4}};
    VisitFields(nested,
                [](Inner& in, char& tag, Inner& out)
                {
                    in.A = 10;
                    tag  = 'y';
                    out  = {30, 40};
                });
    EXPECT_EQ(nested.In.A, 10);
    EXPECT_EQ(nested.Tag, 'y');
    EXPECT_EQ(nested.Out.B, 40);

    usize count = VisitFields(nested, [](auto&... fields)
                              { return sizeof...(fields); });
    EXPECT_EQ(count, usize(3));
}

TEST_CASE(reflect_visit_fields_const)
{
    const Inner inner{5, 6};
    int         sum = VisitFields(inner,
                                  [](auto&... fields)
                                  {
                                      static_assert(
                                          (IsConstV<RemoveReferenceType<
                                               decltype(fields)>> && ...));
                                      return (fields + ...);
                                  });
    EXPECT_EQ(sum, 11);

    Empty empty;
    EXPECT_EQ(VisitFields(empty, [] { return 42; }), 42);
}

TEST_CASE(reflect_for_each_field)
{
    PrismMembers members{"name"_s, {}, {}, "view"_sv};

    usize        index = 0;
    ForEachField(members,
                 [&](StringView name, auto& field)
                 {
                     EXPECT_EQ(name, FieldNames<PrismMembers>[index]);
                     using F = RemoveCvRefType<decltype(field)>;
                     if constexpr (IsSameV<F, String>) field = "renamed"_s;
                     else if constexpr (IsSameV<F, Vector<int>>)
                         field.PushBack(1);
                     else if constexpr (IsSameV<F, Optional<int>>) field = 9;
                     ++index;
                 });
    EXPECT_EQ(index, usize(4));
    EXPECT_EQ(members.Name, "renamed"_s);
    EXPECT_EQ(members.Values.Size(), usize(1));
    EXPECT_EQ(members.Maybe.Value(), 9);

    const Odd_Names odd{1, 2, 3, 'c', 5};
    String          joined;
    int             sum = 0;
    ForEachField(odd,
                 [&](StringView name, const auto& field)
                 {
                     joined += name;
                     joined += ";"_sv;
                     sum += field;
                 });
    EXPECT_EQ(joined, "m_value_1;_leading;x2y3;trailing_;A;"_s);
    EXPECT_EQ(sum, 1 + 2 + 3 + 'c' + 5);
}

TEST_CASE(reflect_field_names_at_runtime)
{
    // Names stay valid views outside constant evaluation.
    auto names = FieldNames<WithEnum>;
    EXPECT_EQ(names[0], "Current"_sv);
    EXPECT_EQ(names[1].Size(), usize(5));
}
