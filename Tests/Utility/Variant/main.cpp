/*
 * Created by v1tr10l7 on 09.08.2025.
 * Copyright (c) 2024-2025, Szymon Zemke <v1tr10l7@proton.me>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <Prism/Test/Test.hpp>
import Prism.Test.Test;
import Prism.Utility.Variant;
using namespace Prism;

// Test types
struct A
{
    i32  x = 0;
    bool operator==(const A& o) const { return x == o.x; }
};

struct B
{
    String s;
    bool   operator==(const B& o) const { return s == o.s; }
};

struct NonTrivial
{
    NonTrivial(i32 v)
        : val(v)
    {
    }
    NonTrivial(const NonTrivial& o)
        : val(o.val)
    {
    }
    NonTrivial(NonTrivial&& o) noexcept
        : val(o.val)
    {
        o.val = 0;
    }
    NonTrivial& operator=(const NonTrivial& o)
    {
        val = o.val;
        return *this;
    }
    NonTrivial& operator=(NonTrivial&& o) noexcept
    {
        val   = o.val;
        o.val = 0;
        return *this;
    }
    i32  val;
    bool operator==(const NonTrivial& o) const { return val == o.val; }
};

TEST_CASE(TestConstructionAndHas)
{
    Prism::Variant<i32, f64, A> v1{42};
    EXPECT(v1.Has<i32>());
    EXPECT(!v1.Has<f64>());
    EXPECT(!v1.Has<A>());
    EXPECT(v1.Get<i32>() == 42);

    Prism::Variant<i32, f64, A> v2{A{123}};
    EXPECT(v2.Has<A>());
    EXPECT(v2.Get<A>().x == 123);
}

TEST_CASE(TestSetAndGet)
{
    Prism::Variant<i32, String> v{123};
    EXPECT(v.Has<i32>());
    v.Set(String("hello"));
    EXPECT(v.Has<String>());
    EXPECT(v.Get<String>() == "hello"_sv);

    v.Set(456);
    EXPECT(v.Has<i32>());
    EXPECT(v.Get<i32>() == 456);
}

TEST_CASE(TestCopyAndMove)
{
    Prism::Variant<NonTrivial, i32> v1{NonTrivial{10}};
    Prism::Variant<NonTrivial, i32> v2{v1}; // copy ctor
    EXPECT(v2.Has<NonTrivial>());
    EXPECT(v2.Get<NonTrivial>().val == 10);

    Prism::Variant<NonTrivial, i32> v3{Move(v1)}; // move ctor
    EXPECT(v3.Has<NonTrivial>());
    EXPECT(v3.Get<NonTrivial>().val == 10);
    // v1 still contains valid but moved-from state
    EXPECT(v1.Has<NonTrivial>());

    v2 = v3; // copy assign
    EXPECT(v2.Has<NonTrivial>());
    EXPECT(v2.Get<NonTrivial>().val == 10);

    v3 = Move(v2); // move assign
    EXPECT(v3.Has<NonTrivial>());
    EXPECT(v3.Get<NonTrivial>().val == 10);
}

TEST_CASE(TestEquality)
{
    Prism::Variant<i32, A> v1{42};
    Prism::Variant<i32, A> v2{42};
    Prism::Variant<i32, A> v3{A{1}};
    Prism::Variant<i32, A> v4{A{2}};

    EXPECT_EQ(v1, v2);
    EXPECT(!(v1 == v3));
    EXPECT(!(v3 == v4));
}

TEST_CASE(TestVisit)
{
    Prism::Variant<i32, String> v{123};

    bool                        visitedInt    = false;
    bool                        visitedString = false;

    v.Visit([&](i32 i) { visitedInt = (i == 123); },
            [&](const String&) { visitedString = true; });
    EXPECT(visitedInt);
    EXPECT(!visitedString);

    v.Set(String("test"));
    v.Visit([&](i32) { visitedInt = true; },
            [&](const String& s) { visitedString = (s == "test"); });
    EXPECT(visitedString);
}

// VariantSize / VariantSizeV
using V3 = Prism::Variant<i32, f64, A>;
static_assert(VariantSizeV<Prism::Variant<i32>> == 1);
static_assert(VariantSizeV<V3> == 3);
static_assert(VariantSizeV<V3 const> == 3);
static_assert(VariantSizeV<V3 volatile> == 3);
static_assert(VariantSizeV<V3 const volatile> == 3);
static_assert(VariantSize<V3>{} == 3);

template <typename T>
concept HasVariantSize = requires { VariantSize<T>::Value; };
static_assert(!HasVariantSize<i32>);
static_assert(!HasVariantSize<i32 const>);

// VariantAlternative / VariantAlternativeType
static_assert(IsSameV<VariantAlternativeType<0, V3>, i32>);
static_assert(IsSameV<VariantAlternativeType<1, V3>, f64>);
static_assert(IsSameV<VariantAlternativeType<2, V3>, A>);
static_assert(IsSameV<VariantAlternativeType<1, V3 const>, f64 const>);
static_assert(IsSameV<VariantAlternativeType<1, V3 volatile>, f64 volatile>);
static_assert(
    IsSameV<VariantAlternativeType<1, V3 const volatile>, f64 const volatile>);

// Get return types, one per value category
static_assert(IsSameV<decltype(Get<0>(DeclVal<V3&>())), i32&>);
static_assert(IsSameV<decltype(Get<0>(DeclVal<V3 const&>())), i32 const&>);
static_assert(IsSameV<decltype(Get<0>(DeclVal<V3&&>())), i32&&>);
static_assert(IsSameV<decltype(Get<0>(DeclVal<V3 const&&>())), i32 const&&>);
static_assert(IsSameV<decltype(Get<A>(DeclVal<V3&>())), A&>);
static_assert(IsSameV<decltype(Get<A>(DeclVal<V3 const&>())), A const&>);
static_assert(IsSameV<decltype(Get<A>(DeclVal<V3&&>())), A&&>);
static_assert(IsSameV<decltype(Get<A>(DeclVal<V3 const&&>())), A const&&>);
static_assert(IsSameV<decltype(GetIf<2>(DeclVal<V3*>())), A*>);
static_assert(IsSameV<decltype(GetIf<2>(DeclVal<V3 const*>())), A const*>);
static_assert(IsSameV<decltype(GetIf<A>(DeclVal<V3*>())), A*>);
static_assert(IsSameV<decltype(GetIf<A>(DeclVal<V3 const*>())), A const*>);

// Out-of-range indices and absent types are rejected, not hard errors
template <usize I, typename V>
concept CanGetIndex = requires(V& v) { Get<I>(v); };
template <typename T, typename V>
concept CanGetType = requires(V& v) { Get<T>(v); };
template <usize I, typename V>
concept CanGetIfIndex = requires(V* v) { GetIf<I>(v); };
template <typename T, typename V>
concept CanGetIfType = requires(V* v) { GetIf<T>(v); };
static_assert(CanGetIndex<2, V3>);
static_assert(!CanGetIndex<3, V3>);
static_assert(CanGetType<f64, V3>);
static_assert(!CanGetType<u8, V3>);
static_assert(!CanGetIfIndex<3, V3>);
static_assert(!CanGetIfType<u8, V3>);

// Monostate
static_assert(Monostate{} == Monostate{});
static_assert(!(Monostate{} != Monostate{}));
static_assert((Monostate{} <=> Monostate{}) == 0);
static_assert(!(Monostate{} < Monostate{}));
static_assert(IsTriviallyCopyableV<Monostate>);
static_assert(IsTriviallyDestructibleV<Monostate>);
static_assert(IsDefaultConstructibleV<Prism::Variant<Monostate, NonTrivial>>);
static_assert(!IsDefaultConstructibleV<Prism::Variant<i32, NonTrivial>>);

TEST_CASE(TestGetByIndex)
{
    V3 v{A{7}};
    EXPECT(Get<2>(v).x == 7);

    Get<2>(v).x = 9;
    EXPECT(v.Get<A>().x == 9);

    V3 const& cv = v;
    EXPECT(Get<2>(cv).x == 9);
    EXPECT(&Get<2>(cv) == &v.Get<A>());

    v.Set(3.5);
    EXPECT(Get<1>(v) == 3.5);
}

TEST_CASE(TestGetByType)
{
    Prism::Variant<i32, String> v{String("hello")};
    EXPECT(Get<String>(v) == "hello");
    EXPECT(&Get<String>(v) == &Get<1>(v));

    Get<String>(v) = String("world");
    EXPECT(v.Get<String>() == "world");

    v.Set(42);
    EXPECT(Get<i32>(v) == 42);
    EXPECT(Get<i32>(static_cast<Prism::Variant<i32, String> const&>(v)) == 42);
}

TEST_CASE(TestGetMovesOut)
{
    Prism::Variant<i32, NonTrivial> v{NonTrivial(5)};
    NonTrivial                      moved = Get<NonTrivial>(Prism::Move(v));
    EXPECT(moved.val == 5);
    EXPECT(v.Get<NonTrivial>().val == 0);

    v.Set(NonTrivial(6));
    NonTrivial movedByIndex = Get<1>(Prism::Move(v));
    EXPECT(movedByIndex.val == 6);
    EXPECT(v.Get<NonTrivial>().val == 0);

    // const&& binds to the copy constructor and leaves the source intact.
    v.Set(NonTrivial(7));
    auto const& cv     = v;
    NonTrivial  copied = Get<NonTrivial>(Prism::Move(cv));
    EXPECT(copied.val == 7);
    EXPECT(v.Get<NonTrivial>().val == 7);
}

TEST_CASE(TestGetIf)
{
    V3 v{A{1}};
    EXPECT(GetIf<2>(&v) != nullptr);
    EXPECT(GetIf<2>(&v)->x == 1);
    EXPECT(GetIf<A>(&v) == &Get<A>(v));
    EXPECT(GetIf<0>(&v) == nullptr);
    EXPECT(GetIf<f64>(&v) == nullptr);

    V3 const* cv = &v;
    EXPECT(GetIf<A>(cv)->x == 1);
    EXPECT(GetIf<i32>(cv) == nullptr);

    EXPECT(GetIf<0>(static_cast<V3*>(nullptr)) == nullptr);
    EXPECT(GetIf<A>(static_cast<V3 const*>(nullptr)) == nullptr);

    v.Set(4);
    EXPECT(GetIf<A>(&v) == nullptr);
    EXPECT(*GetIf<i32>(&v) == 4);
}

TEST_CASE(TestMonostate)
{
    Prism::Variant<Monostate, i32, String> v;
    EXPECT(v.Has<Monostate>());
    EXPECT(GetIf<Monostate>(&v) != nullptr);

    v.Set(String("x"));
    EXPECT(GetIf<Monostate>(&v) == nullptr);

    v.Set(Monostate{});
    EXPECT(v.Has<Monostate>());

    Prism::Variant<Monostate, i32> a;
    Prism::Variant<Monostate, i32> b;
    EXPECT(a == b);

    EXPECT(Hash<Monostate>{}(Monostate{}) == Hash<Monostate>{}(Monostate{}));
}
