/*
 * Created by v1tr10l7 on 26.02.2025.
 * Copyright (c) 2024-2025, Szymon Zemke <v1tr10l7@proton.me>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <Prism/Core/Config.hpp>

#ifndef PM_DISABLE_NOEXCEPT
    #define PM_NOEXCEPT noexcept
#else
    #define PM_NOEXCEPT
#endif

#define PM_ALWAYS_INLINE     [[gnu::always_inline]] inline
#define PM_NORETURN          [[noreturn]]
#define PM_NODISCARD         [[nodiscard]]
#define PM_FALLTHROUGH       [[fallthrough]]
#define PM_USED              [[gnu::used]]
#define PM_PACKED            [[gnu::packed]]
#define PM_UNUSED            [[maybe_unused]]
#define PM_NO_UNIQUE_ADDRESS [[no_unique_address]]

#if defined __has_include
    #define PrismHasInclude(...) __has_include(__VA_ARGS__)
#else
    #define PrismHasInclude(...)
#endif
#if defined __has_include_next
    #define PrismHasIncludeNext(...) __has_include_next(__VA_ARGS__)
#else
    #define PrismHasIncludeNext(...)
#endif

#if defined(__has_builtin)
    #define PrismHasBuiltin(builtin) __has_builtin(builtin)
#else
    #define PrismHasBuiltin(a) 0
#endif

// The enclosing function's signature, including template arguments (unlike
// PM_FUNCTION_NAME, which is the bare name). Its format is compiler-specific.
#if defined(_MSC_VER) && !defined(__clang__)
    #define PM_PRETTY_FUNCTION __FUNCSIG__
#else
    #define PM_PRETTY_FUNCTION __PRETTY_FUNCTION__
#endif

#if defined(__has_builtin)
    #if __has_builtin(__builtin_LINE)
        #define PM_LINE __builtin_LINE()
    #endif
    #if __has_builtin(__builtin_COLUMN)
        #define PM_COLUMN __builtin_COLUMN()
    #endif
    #if __has_builtin(__builtin_FILE)
        #define PM_FILENAME __builtin_FILE()
    #endif
    #if __has_builtin(__builtin_FUNCTION)
        #define PM_FUNCTION_NAME __builtin_FUNCTION()
    #endif
    #if __has_builtin(__builtin_frame_address)
        #define PrismGetFrameAddress(n) __builtin_frame_address(n)
    #endif
    #if __has_builtin(__builtin_launder)
        #define PmLaunder __builtin_launder
    #endif
    #if __has_builtin(__builtin_trap)
        #define PmTrap() __builtin_trap()
    #endif
#endif

#ifndef PM_LINE
    #define PM_LINE 0
#endif

#ifndef PM_COLUMN
    #define PM_COLUMN 0
#endif
#ifndef PM_FILE
    #define PM_FILE 0
#endif
#ifndef PM_FUNCTION_NAME
    #define PM_FUNCTION_NAME 0
#endif
#ifndef PrismGetFrameAddress
    #define PrismGetFrameAddress 0
#endif
#ifndef PmTrap
    #define PmTrap() ((void)0)
#endif

namespace Prism
{
    template <typename... T>
    constexpr void IgnoreUnused(const T&...)
    {
    }
}; // namespace Prism

#if PRISM_USE_NAMESPACE != 0
using Prism::IgnoreUnused;
#endif
