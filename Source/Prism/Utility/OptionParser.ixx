/*
 * Created by v1tr10l7 on 04.03.2025.
 * Copyright (c) 2024-2026, Szymon Zemke <v1tr10l7@proton.me>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
module;

#include <Prism/Core/Compiler.hpp>
#include <Prism/Core/Config.hpp>
#include <Prism/Core/Types.hpp>

export module Prism.Utility.OptionParser;

export import Prism.Containers.Span;
export import Prism.String.StringView;
export import Prism.Utility.Optional;

/**
 * Command-line parsing with the exact semantics of GNU getopt, getopt_long
 * and getopt_long_only (argv permutation, abbreviated long options, "--",
 * "W;", optional arguments, leading '+', '-' and ':' in the option string,
 * POSIXLY_CORRECT), without global state, allocation or libc.
 *
 *   const LongOption options[] = {
 *       {.Name = "verbose", .Value = 'v'},
 *       {.Name = "output", .Argument = OptionArgument::eRequired,
 *        .Value = 'o'},
 *   };
 *   OptionParser parser(Span(argv, argc), "vo:", options);
 *   for (const ParsedOption& option : parser)
 *   {
 *       if (option.Error != OptionError::eNone) return Usage();
 *       switch (option.Code)
 *       {
 *           case 'v': ++verbosity; break;
 *           case 'o': output = option.ArgumentView(); break;
 *       }
 *   }
 *   for (char* operand : parser.Operands()) ...
 *
 * GetOpt keeps getopt's interface (optind, optarg, optopt, opterr and a
 * null-terminated long option table), so a libc can implement getopt(),
 * getopt_long() and getopt_long_only() on top of one instance.
 */
export extern "C++"
{
    namespace Prism
    {
        /// has_arg of getopt_long's `struct option`.
        enum class OptionArgument : i32
        {
            eNone     = 0, ///< no_argument
            eRequired = 1, ///< required_argument
            eOptional = 2, ///< optional_argument
        };

        /**
         * A long option. Laid out exactly like getopt_long's `struct option`
         * ({name, has_arg, flag, val}), so a libc can pass its caller's table
         * straight through. Tables given to OptionParser may end with an
         * entry whose Name is nullptr; GetOpt requires that terminator.
         */
        struct LongOption
        {
            const char*    Name     = nullptr;
            OptionArgument Argument = OptionArgument::eNone;
            /// If set, a match stores Value here and the option's Code is 0.
            i32*           Flag     = nullptr;
            i32            Value    = 0;
        };

        enum class OptionError : u8
        {
            eNone,
            /// "invalid option -- 'x'" / "unrecognized option '--x'".
            eUnknownOption,
            /// "option '--x' is ambiguous".
            eAmbiguousOption,
            /// "option requires an argument -- 'x'".
            eMissingArgument,
            /// "option '--x' doesn't allow an argument".
            eUnexpectedArgument,
        };

        /// One step of parsing: everything getopt reports for it.
        struct ParsedOption
        {
            /// What getopt_long would return: the option character, the
            /// long option's Value, 0 if it set a Flag, 1 for an operand
            /// returned in order (leading '-'), or '?' / ':' on errors.
            i32         Code      = -1;
            /// optarg: the option's argument, or the operand for Code 1.
            char*       Argument  = nullptr;
            /// Index into the long option table, or -1.
            i32         LongIndex = -1;
            /// optopt: the offending option on errors (0 for unknown long
            /// options), 0 otherwise.
            i32         Offender  = 0;
            OptionError Error     = OptionError::eNone;

            constexpr bool HasArgument() const { return Argument != nullptr; }
            constexpr StringView ArgumentView() const
            {
                return Argument ? StringView(Argument) : StringView();
            }
            constexpr bool IsLong() const { return LongIndex >= 0; }
            constexpr bool IsOperand() const
            {
                return Code == 1 && Error == OptionError::eNone && !IsLong();
            }
        };

        /// Receives messages such as "invalid option -- 'x'" together with
        /// argv[0]; prefix with "<program>: " to match glibc's output.
        using OptionErrorHandler = void (*)(StringView program,
                                            StringView message);

        namespace Details
        {
            /// The getopt state machine shared by OptionParser and GetOpt.
            struct OptionScanner
            {
                enum class Ordering : u8
                {
                    ePermute,
                    eRequireOrder,
                    eReturnInOrder,
                };

                i32                Index          = 1;
                bool               PosixlyCorrect = false;
                OptionErrorHandler OnError        = nullptr;

                /// hasLong distinguishes getopt (no long options at all)
                /// from getopt_long with an empty table.
                ParsedOption Scan(Span<char* const> argv,
                                  StringView        shortOptions,
                                  Span<const LongOption> longOptions,
                                  bool hasLong, bool longOnly,
                                  bool printErrors);

              private:
                char*    m_NextChar       = nullptr;
                i32      m_FirstNonOption = 1;
                i32      m_LastNonOption  = 1;
                Ordering m_Ordering       = Ordering::ePermute;
                bool     m_Initialized    = false;

                void     Exchange(Span<char* const> argv);
                ParsedOption ScanLong(Span<char* const> argv,
                                      StringView        shortOptions,
                                      Span<const LongOption> longOptions,
                                      bool longOnly, bool printErrors,
                                      StringView prefix);
                void Report(Span<char* const> argv, bool printErrors,
                            StringView a, StringView b = {},
                            StringView c = {}, StringView d = {});
            };
        } // namespace Details

        /**
         * @brief getopt / getopt_long / getopt_long_only over one argv.
         *
         * Like getopt, it permutes the pointers in argv (never the strings)
         * unless the option string starts with '+' or '-' or PosixlyCorrect
         * is set, so that when parsing ends Operands() holds every operand
         * in order.
         */
        class OptionParser
        {
          public:
            enum class Style : u8
            {
                eShort,    ///< getopt(): no long options; "--x" is invalid.
                eLong,     ///< getopt_long(): "--name".
                eLongOnly, ///< getopt_long_only(): "-name" too.
            };

            /// getopt(): short options only. argv[0] is the program name.
            constexpr OptionParser(Span<char*> argv, StringView shortOptions)
                : m_Arguments(argv)
                , m_ShortOptions(shortOptions)
                , m_Style(Style::eShort)
            {
            }
            /// getopt_long(), or getopt_long_only() for eLongOnly.
            constexpr OptionParser(Span<char*> argv, StringView shortOptions,
                                   Span<const LongOption> longOptions,
                                   Style                  style = Style::eLong)
                : m_Arguments(argv)
                , m_ShortOptions(shortOptions)
                , m_LongOptions(longOptions)
                , m_Style(style)
            {
            }

            /// The next option, or NullOpt once there are none left.
            Optional<ParsedOption> Next()
            {
                ParsedOption option = m_Scanner.Scan(
                    m_Arguments, m_ShortOptions, m_LongOptions,
                    m_Style != Style::eShort, m_Style == Style::eLongOnly,
                    m_PrintErrors);
                if (option.Code == -1) return NullOpt;
                return option;
            }

            /// optind: the next argv element to look at. After Next() has
            /// returned NullOpt, the first operand.
            constexpr i32  Index() const { return m_Scanner.Index; }
            /// The operands left once parsing is done (argv[Index()..]).
            constexpr Span<char*> Operands() const
            {
                usize index = static_cast<usize>(m_Scanner.Index);
                if (index > m_Arguments.Size()) return {};
                return m_Arguments.SubSpan(index);
            }
            /// The long option an option came from, if any.
            constexpr const LongOption* LongOptionOf(
                const ParsedOption& option) const
            {
                if (!option.IsLong()) return nullptr;
                return &m_LongOptions[static_cast<usize>(option.LongIndex)];
            }

            /// Restarts parsing at argv[index] (optind = index).
            constexpr void Reset(i32 index = 1)
            {
                Details::OptionScanner scanner;
                scanner.PosixlyCorrect = m_Scanner.PosixlyCorrect;
                scanner.OnError        = m_Scanner.OnError;
                scanner.Index          = index;
                m_Scanner              = scanner;
            }

            /// Errors are reported to handler unless the option string
            /// starts with ':' (after a '+' or '-').
            constexpr void SetErrorHandler(OptionErrorHandler handler)
            {
                m_Scanner.OnError = handler;
            }
            /// opterr = 0.
            constexpr void SetPrintErrors(bool print) { m_PrintErrors = print; }
            /// Stop at the first operand, as with a leading '+' (glibc's
            /// POSIXLY_CORRECT environment variable). Set before parsing.
            constexpr void SetPosixlyCorrect(bool posixlyCorrect)
            {
                m_Scanner.PosixlyCorrect = posixlyCorrect;
            }

            /// Range-for over the options: `for (auto& option : parser)`.
            class Iterator
            {
              public:
                using ValueType = ParsedOption;

                constexpr Iterator() = default;
                explicit Iterator(OptionParser* parser)
                    : m_Parser(parser)
                {
                    ++*this;
                }

                constexpr const ParsedOption& operator*() const
                {
                    return m_Current;
                }
                constexpr const ParsedOption* operator->() const
                {
                    return &m_Current;
                }
                Iterator& operator++()
                {
                    auto next = m_Parser->Next();
                    if (next) m_Current = *next;
                    else m_Parser = nullptr;
                    return *this;
                }
                Iterator operator++(int)
                {
                    Iterator previous = *this;
                    ++*this;
                    return previous;
                }
                constexpr bool operator==(const Iterator& other) const
                {
                    return m_Parser == other.m_Parser;
                }

              private:
                OptionParser* m_Parser = nullptr;
                ParsedOption  m_Current{};
            };

            Iterator           begin() { return Iterator(this); }
            constexpr Iterator end() { return Iterator(); }

          private:
            Span<char*>            m_Arguments;
            StringView             m_ShortOptions;
            Span<const LongOption> m_LongOptions{};
            Style                  m_Style;
            bool                   m_PrintErrors = true;
            Details::OptionScanner m_Scanner{};
        };

        /**
         * @brief getopt's own interface, with its globals as members:
         * Index (optind), Argument (optarg), Option (optopt) and PrintErrors
         * (opterr). Setting Index to 0 restarts parsing, and argc, argv and
         * the option strings may change between calls, as with getopt.
         */
        class GetOpt
        {
          public:
            i32                Index          = 1;
            char*              Argument       = nullptr;
            i32                Option         = '?';
            i32                PrintErrors    = 1;
            bool               PosixlyCorrect = false;
            OptionErrorHandler OnError        = nullptr;

            /// getopt().
            i32 Next(i32 argc, char** argv, const char* shortOptions)
            {
                return Next(argc, argv, shortOptions, nullptr, nullptr, false);
            }
            /// getopt_long(), or getopt_long_only() for longOnly. The table
            /// ends with an entry whose Name is nullptr.
            i32 Next(i32 argc, char** argv, const char* shortOptions,
                     const LongOption* longOptions, i32* longIndex,
                     bool longOnly = false);

          private:
            Details::OptionScanner m_Scanner{};
        };
    } // namespace Prism

#if PRISM_USE_NAMESPACE != 0
    using Prism::GetOpt;
    using Prism::LongOption;
    using Prism::OptionArgument;
    using Prism::OptionError;
    using Prism::OptionParser;
    using Prism::ParsedOption;
#endif
}
