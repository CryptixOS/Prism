/*
 * Created by v1tr10l7 on 26.02.2025.
 * Copyright (c) 2024-2025, Szymon Zemke <v1tr10l7@proton.me>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
module;

#include <Prism/Core/Compiler.hpp>
#include <Prism/Core/Config.hpp>
#include <Prism/Core/Types.hpp>

export module Prism.Debug.SourceLocation;

export import Prism.String.Formatter;
export import Prism.String.StringView;
export import Prism.Utility.Optional;

export extern "C++"
{
    namespace Prism
    {
        /// Where a call was made, captured through a defaulted argument of
        /// Current().
        ///
        /// FunctionName() comes from __builtin_FUNCTION(): the bare name of
        /// the function ("RawName"), without its signature or template
        /// arguments, so it can't tell instantiations apart. Use
        /// PM_PRETTY_FUNCTION (Prism/Core/Compiler.hpp) for the full,
        /// compiler-specific signature.
        class SourceLocation
        {
          public:
            constexpr SourceLocation() = default;
            constexpr SourceLocation(const SourceLocation& other) PM_NOEXCEPT
            {
                m_Line         = other.m_Line;
                m_Column       = other.m_Column;
                m_FileName     = other.m_FileName;
                m_FunctionName = other.m_FunctionName;
            }
            constexpr SourceLocation(SourceLocation&& other) PM_NOEXCEPT
            {
                m_Line         = other.m_Line;
                m_Column       = other.m_Column;
                m_FileName     = other.m_FileName;
                m_FunctionName = other.m_FunctionName;

                other.m_Line.Reset();
                other.m_Column.Reset();
                other.m_FileName.RemovePrefix(other.m_FileName.Size());
                other.m_FunctionName.RemovePrefix(other.m_FunctionName.Size());
            }

            static constexpr SourceLocation
            Current(i32 line = PM_LINE, i32 column = PM_COLUMN,
                    const char* fileName     = PM_FILENAME,
                    const char* functionName = PM_FUNCTION_NAME) PM_NOEXCEPT
            {
                return SourceLocation(line, column, fileName, functionName);
            }

            constexpr u32 Line() const PM_NOEXCEPT { return m_Line.ValueOr(0); }
            constexpr u32 Column() const PM_NOEXCEPT { return m_Column.ValueOr(0); }
            constexpr StringView FileName() const PM_NOEXCEPT { return m_FileName; }
            constexpr StringView FunctionName() const PM_NOEXCEPT
            {
                return m_FunctionName;
            }

          private:
            Optional<u32> m_Line         = 0;
            Optional<u32> m_Column       = 0;
            StringView    m_FileName     = "";
            StringView    m_FunctionName = "";

            constexpr SourceLocation(u32 line, u32 column, StringView fileName,
                                     StringView functionName)
                : m_Line(line)
                , m_Column(column)
                , m_FileName(fileName)
                , m_FunctionName(functionName)
            {
            }
        };
    }; // namespace Prism

    template <>
    struct Prism::Formatter<Prism::SourceLocation>
        : Prism::Formatter<Prism::StringView>
    {
        Prism::FormatAppender Format(const Prism::SourceLocation& src,
                                     Prism::FormatContext&        ctx) const
        {
            return Prism::Formatter<Prism::StringView>::Format(
                Prism::Format("{}[{}:{}]::{}", src.FileName(), src.Line(),
                              src.Column(), src.FunctionName()),
                ctx);
        }
    };

#if PRISM_USE_NAMESPACE != 0
    using Prism::SourceLocation;
#endif
}
