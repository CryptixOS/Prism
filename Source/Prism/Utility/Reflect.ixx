/*
 * Created by v1tr10l7 on 08.12.2026.
 * Copyright (c) 2024-2026, Szymon Zemke <v1tr10l7@proton.me>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
module;

#include <Prism/Core/Compiler.hpp>
#include <Prism/Core/Types.hpp>

export module Prism.Utility.Reflect;

export import Prism.Containers.Array;
export import Prism.Core.Core;
export import Prism.Core.TypeTraits;
export import Prism.String.StringView;
export import Prism.Utility.Enum;

/**
 * Compile-time reflection of simple aggregates: field count, references to
 * the fields and their names. Nothing is allocated and nothing runs at
 * startup, so it works in freestanding builds too.
 *
 *     struct Point { i32 X; i32 Y; };
 *
 *     static_assert(FieldCount<Point> == 2);
 *     static_assert(FieldNames<Point>[1] == "Y"_sv);
 *     ForEachField(point, [](StringView name, auto& field) { ... });
 *
 * How it works:
 *  - FieldCount: T{a0, ..., aN} with arguments that convert to anything,
 *    adding one until the brace initialization fails.
 *  - VisitFields: a structured binding of that size.
 *  - FieldNames: the address of each field of a declared-but-never-defined
 *    object is passed as a template argument; the compiler's pretty function
 *    name then ends with the field's name.
 *
 * Limitations:
 *  - At most PM_REFLECT_MAX_FIELDS (32) fields can be visited or named.
 *  - Members of C array type are counted once per element (brace elision);
 *    use Array<T, N> instead.
 *  - Reference members can be visited, but not named.
 *  - Aggregates with base classes, and unions, are not Reflectable.
 */

export extern "C++"
{
    namespace Prism
    {
        namespace Details
        {
            /// Converts to anything. Only used in unevaluated brace
            /// initializations, so the operator is declared but never
            /// defined. It isn't constexpr: clang warns about an undefined
            /// inline function otherwise (-Wundefined-inline).
            struct ReflectAnyArg
            {
                template <typename T>
                operator T() const;
            };
            template <usize>
            using ReflectAnyArgAt = ReflectAnyArg;

            /// Converts only to a proper base class of T: a brace
            /// initialization that accepts it as the first element means T
            /// has a base.
            template <typename T>
            struct ReflectAnyBaseOf
            {
                template <typename B>
                    requires(IsBaseOfV<B, T> && !IsSameV<RemoveCvType<B>, T>)
                operator B&() const;
            };

            template <typename T, usize... I>
            consteval bool BraceInitializableWith(IndexSequence<I...>)
            {
                return requires { T{ReflectAnyArgAt<I>{}...}; };
            }
            template <typename T, usize... I>
            consteval bool BaseInitializableWith(IndexSequence<I...>)
            {
                return requires {
                    T{ReflectAnyBaseOf<T>{}, ReflectAnyArgAt<I>{}...};
                };
            }

            /// Upper bound for the counting loop. Larger than the visitable
            /// maximum, so oversized structs reach the static_assert in
            /// VisitFields instead of being silently truncated.
            inline constexpr usize ReflectCountLimit = 256;

            template <typename T, usize N = 0>
            consteval usize CountFields()
            {
                if constexpr (N >= ReflectCountLimit) return N;
                else if constexpr (BraceInitializableWith<T>(
                                       MakeIndexSequence<N + 1>{}))
                    return CountFields<T, N + 1>();
                else return N;
            }

            template <typename T>
            consteval bool HasBaseClass()
            {
                return []<usize... K>(IndexSequence<K...>)
                {
                    return (BaseInitializableWith<T>(MakeIndexSequence<K>{})
                            || ...);
                }(MakeIndexSequence<CountFields<T>()>{});
            }

            /// The I-th argument. constexpr, not consteval: GCC 13 rejects a
            /// consteval call on a lambda's parameters ("'fields#0' is not a
            /// constant expression").
            template <usize I, typename First, typename... Rest>
            constexpr auto& NthArg(First& first, Rest&... rest) PM_NOEXCEPT
            {
                if constexpr (I == 0) return first;
                else return NthArg<I - 1>(rest...);
            }
        } // namespace Details

        template <typename T>
        concept Reflectable
            = IsAggregateV<RemoveCvRefType<T>> && !IsArrayV<RemoveCvRefType<T>>
           && !IsUnionV<RemoveCvRefType<T>>
           && !Details::HasBaseClass<RemoveCvRefType<T>>();

        /// Maximum number of fields VisitFields, ForEachField and FieldNames
        /// handle.
        inline constexpr usize ReflectMaxFields = 32;

        /// Number of fields of T.
        template <Reflectable T>
        inline constexpr usize FieldCount
            = Details::CountFields<RemoveCvRefType<T>>();

        /// Calls f(field0, field1, ...) with references to obj's fields (const
        /// references if obj is const) and returns its result.
        template <Reflectable T, typename F>
        constexpr decltype(auto) VisitFields(T& obj, F&& f)
        {
            constexpr usize count = FieldCount<T>;
            static_assert(count <= ReflectMaxFields,
                          "VisitFields: struct has more fields than "
                          "Prism::ReflectMaxFields (32)");

            if constexpr (count == 0) return Forward<F>(f)();
#define PM_REFLECT_VISIT(N, ...)                                               \
    else if constexpr (count == N)                                             \
    {                                                                          \
        auto& [__VA_ARGS__] = obj;                                             \
        return Forward<F>(f)(__VA_ARGS__);                                     \
    }
            PM_REFLECT_VISIT(1, f0)
            PM_REFLECT_VISIT(2, f0, f1)
            PM_REFLECT_VISIT(3, f0, f1, f2)
            PM_REFLECT_VISIT(4, f0, f1, f2, f3)
            PM_REFLECT_VISIT(5, f0, f1, f2, f3, f4)
            PM_REFLECT_VISIT(6, f0, f1, f2, f3, f4, f5)
            PM_REFLECT_VISIT(7, f0, f1, f2, f3, f4, f5, f6)
            PM_REFLECT_VISIT(8, f0, f1, f2, f3, f4, f5, f6, f7)
            PM_REFLECT_VISIT(9, f0, f1, f2, f3, f4, f5, f6, f7, f8)
            PM_REFLECT_VISIT(10, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9)
            PM_REFLECT_VISIT(11, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10)
            PM_REFLECT_VISIT(12, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11)
            PM_REFLECT_VISIT(13, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12)
            PM_REFLECT_VISIT(14, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13)
            PM_REFLECT_VISIT(15, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14)
            PM_REFLECT_VISIT(16, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15)
            PM_REFLECT_VISIT(17, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16)
            PM_REFLECT_VISIT(18, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17)
            PM_REFLECT_VISIT(19, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18)
            PM_REFLECT_VISIT(20, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18, f19)
            PM_REFLECT_VISIT(21, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18, f19, f20)
            PM_REFLECT_VISIT(22, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18, f19, f20,
                             f21)
            PM_REFLECT_VISIT(23, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18, f19, f20,
                             f21, f22)
            PM_REFLECT_VISIT(24, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18, f19, f20,
                             f21, f22, f23)
            PM_REFLECT_VISIT(25, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18, f19, f20,
                             f21, f22, f23, f24)
            PM_REFLECT_VISIT(26, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18, f19, f20,
                             f21, f22, f23, f24, f25)
            PM_REFLECT_VISIT(27, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18, f19, f20,
                             f21, f22, f23, f24, f25, f26)
            PM_REFLECT_VISIT(28, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18, f19, f20,
                             f21, f22, f23, f24, f25, f26, f27)
            PM_REFLECT_VISIT(29, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18, f19, f20,
                             f21, f22, f23, f24, f25, f26, f27, f28)
            PM_REFLECT_VISIT(30, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18, f19, f20,
                             f21, f22, f23, f24, f25, f26, f27, f28, f29)
            PM_REFLECT_VISIT(31, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18, f19, f20,
                             f21, f22, f23, f24, f25, f26, f27, f28, f29, f30)
            PM_REFLECT_VISIT(32, f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10,
                             f11, f12, f13, f14, f15, f16, f17, f18, f19, f20,
                             f21, f22, f23, f24, f25, f26, f27, f28, f29, f30,
                             f31)
#undef PM_REFLECT_VISIT
        }

        namespace Details
        {
            template <typename T>
            struct ReflectWrapper
            {
                const T Value;
            };

            /// Never defined: only the addresses of its fields are used, and
            /// only during constant evaluation.
            template <typename T>
            extern const ReflectWrapper<T> ReflectFakeObject;

            /// "... [with auto Ptr = (& ReflectFakeObject<S>...S::field)]" or
            /// "... [Ptr = &ReflectFakeObject.Value.field]".
            template <auto Ptr>
            consteval StringView ReflectRawName()
            {
                return StringView(PM_PRETTY_FUNCTION,
                                  sizeof(PM_PRETTY_FUNCTION) - 1);
            }

            // clang warns at each *use* of the undefined variable template,
            // so the push/pop has to surround this function, not only the
            // declaration above.
#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wundefined-var-template"
#endif
            /// Address of the I-th field of ReflectFakeObject<T>.
            template <typename T, usize I>
            consteval auto FieldPointer()
            {
                return VisitFields(ReflectFakeObject<T>.Value,
                                   [](const auto&... fields)
                                   { return AddressOf(NthArg<I>(fields...)); });
            }
#if defined(__clang__)
    #pragma clang diagnostic pop
#endif

            template <typename T, usize I>
            consteval StringView FieldRawName()
            {
                return ReflectRawName<FieldPointer<T, I>()>();
            }

            struct ReflectProbe
            {
                int PrismReflectProbeField;
            };

            /// How many characters the compiler prints after a field's name,
            /// learned from a field whose name is known. Avoids parsing each
            /// compiler's format.
            consteval usize ComputeReflectSuffixSize()
            {
                constexpr StringView raw  = FieldRawName<ReflectProbe, 0>();
                constexpr StringView name = "PrismReflectProbeField";

                for (usize end = raw.Size(); end >= name.Size(); --end)
                {
                    usize start = end - name.Size();
                    bool  match = true;
                    for (usize i = 0; i < name.Size() && match; ++i)
                        match = raw[start + i] == name[i];
                    if (match) return raw.Size() - end;
                }
                return 0;
            }
            inline constexpr usize ReflectSuffixSize = ComputeReflectSuffixSize();

            consteval StringView ExtractFieldName(StringView raw)
            {
                usize end   = raw.Size() - ReflectSuffixSize;
                usize start = end;
                while (start > 0 && IsEnumIdentifierChar(raw[start - 1])) --start;
                return StringView(raw.Raw() + start, end - start);
            }

            template <typename T>
            struct FieldNameTable
            {
                static constexpr usize Count = FieldCount<T>;
                static_assert(Count <= ReflectMaxFields,
                              "FieldNames: struct has more fields than "
                              "Prism::ReflectMaxFields (32)");

                /// Each name is its own constant, with its own constexpr step
                /// budget (see EnumTable).
                template <usize I>
                static constexpr StringView NameOf
                    = ExtractFieldName(FieldRawName<T, I>());

                static constexpr usize PoolSize
                    = []<usize... I>(IndexSequence<I...>)
                {
                    return (usize{0} + ... + NameOf<I>.Size());
                }(MakeIndexSequence<Count>{});

                /// The names back to back, so the binary doesn't keep every
                /// pretty function string that was parsed.
                struct NamePool
                {
                    char Chars[PoolSize + 1];
                };
                static constexpr NamePool Pool
                    = []<usize... I>(IndexSequence<I...>)
                {
                    NamePool pool{};
                    usize    at     = 0;
                    auto     append = [&](StringView name)
                    {
                        for (usize c = 0; c < name.Size(); ++c)
                            pool.Chars[at++] = name[c];
                    };
                    (append(NameOf<I>), ...);
                    return pool;
                }(MakeIndexSequence<Count>{});

                static constexpr Array<StringView, Count> Names
                    = []<usize... I>(IndexSequence<I...>)
                {
                    Array<StringView, Count> names{};
                    usize                    at = 0;
                    ((names[I] = StringView(Pool.Chars + at, NameOf<I>.Size()),
                      at += NameOf<I>.Size()),
                     ...);
                    return names;
                }(MakeIndexSequence<Count>{});
            };

            template <typename T>
            T& ReflectDeclRef();

            template <typename T, usize I>
            auto FieldTypeTag()
            {
                return VisitFields(
                    ReflectDeclRef<T>(), [](auto&... fields)
                    {
                        return TypeIdentity<RemoveReferenceType<
                            decltype(NthArg<I>(fields...))>>{};
                    });
            }
        } // namespace Details

        /// Names of T's fields, in declaration order.
        template <Reflectable T>
        inline constexpr Array<StringView, FieldCount<T>> FieldNames
            = Details::FieldNameTable<RemoveCvRefType<T>>::Names;

        /// Calls f(name, field) for each field of obj, in declaration order.
        template <Reflectable T, typename F>
        constexpr void ForEachField(T& obj, F&& f)
        {
            VisitFields(obj,
                        [&](auto&... fields)
                        {
                            [&]<usize... I>(IndexSequence<I...>)
                            {
                                (f(FieldNames<T>[I], fields), ...);
                            }(MakeIndexSequence<sizeof...(fields)>{});
                        });
        }

        /// Type of T's I-th field, without references (a `const int` field
        /// stays const).
        template <Reflectable T, usize I>
        using FieldType = typename decltype(Details::FieldTypeTag<
                                            RemoveCvRefType<T>, I>())::Type;
    }; // namespace Prism

#if PRISM_USE_NAMESPACE != 0
    using Prism::FieldCount;
    using Prism::FieldNames;
    using Prism::FieldType;
    using Prism::ForEachField;
    using Prism::Reflectable;
    using Prism::ReflectMaxFields;
    using Prism::VisitFields;
#endif
}
