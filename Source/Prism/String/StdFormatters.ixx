/*
 * Created by v1tr10l7 on 15.11.2026.
 * Copyright (c) 2024-2026, Szymon Zemke <v1tr10l7@proton.me>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
module;

#include <Prism/Core/Types.hpp>

#if PRISM_HOSTED == 0
    #error "Prism.String.StdFormatters needs a hosted target (PRISM_HOSTED)"
#endif

#include <string>
#include <string_view>

export module Prism.String.StdFormatters;

export import Prism.String.Formatter;
export import Prism.String.StringView;

/**
 * Prism::Formatter specializations for the C++ standard library's string
 * types, so std::string and std::string_view can be passed to Format(),
 * Print() and the Logger. Opt-in, and only built for hosted targets, so the
 * rest of Prism stays independent of libstdc++/libc++:
 *
 *   import Prism.String.StdFormatters;
 *   Format("{:>8}", std::string("abc"));
 *
 * Both reuse the StringView formatter, so they accept the same format specs.
 */
export extern "C++"
{
    namespace Prism
    {
        template <>
        struct Formatter<std::string_view, char> : Formatter<StringView, char>
        {
            inline FormatAppender Format(std::string_view value,
                                         FormatContext&   ctx) const
            {
                return Formatter<StringView, char>::Format(
                    StringView(value.data(), value.size()), ctx);
            }
        };

        template <>
        struct Formatter<std::string, char>
            : Formatter<std::string_view, char>
        {
            inline FormatAppender Format(const std::string& value,
                                         FormatContext&     ctx) const
            {
                return Formatter<std::string_view, char>::Format(value, ctx);
            }
        };
    } // namespace Prism
}
