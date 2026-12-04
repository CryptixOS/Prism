/*
 * Created by v1tr10l7 on 04.03.2025.
 * Copyright (c) 2024-2026, Szymon Zemke <v1tr10l7@proton.me>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <Prism/Core/Types.hpp>
import Prism.Utility.OptionParser;

namespace Prism
{
    namespace
    {
        constexpr usize kNotFound = static_cast<usize>(-1);

        /// s[i], or '\0' past the end (the option string's terminator).
        constexpr char  At(StringView s, usize i)
        {
            return i < s.Size() ? s[i] : '\0';
        }
        /// strchr() on the short option string: '\0' is never an option.
        constexpr usize FindShort(StringView options, char c)
        {
            if (c == '\0') return kNotFound;
            for (usize i = 0; i < options.Size(); ++i)
                if (options[i] == c) return i;
            return kNotFound;
        }
        constexpr bool IsNonOption(const char* arg)
        {
            return arg[0] != '-' || arg[1] == '\0';
        }
        constexpr bool IsDoubleDash(const char* arg)
        {
            return arg[0] == '-' && arg[1] == '-' && arg[2] == '\0';
        }
        constexpr void Reverse(char** first, char** last)
        {
            while (first < last && first < --last)
            {
                char* tmp = *first;
                *first++  = *last;
                *last     = tmp;
            }
        }
        /// A ParsedOption that reports an error.
        constexpr ParsedOption Failure(i32 code, OptionError error,
                                       i32 offender)
        {
            ParsedOption option;
            option.Code     = code;
            option.Error    = error;
            option.Offender = offender;
            return option;
        }
    } // namespace

    namespace Details
    {
        void OptionScanner::Report(Span<char* const> argv, bool printErrors,
                                   StringView a, StringView b, StringView c,
                                   StringView d)
        {
            if (!printErrors || !OnError) return;

            char       buffer[256];
            usize      size     = 0;
            StringView pieces[] = {a, b, c, d};
            for (StringView piece : pieces)
                for (usize i = 0;
                     i < piece.Size() && size + 1 < sizeof(buffer); ++i)
                    buffer[size++] = piece[i];
            buffer[size] = '\0';
            OnError(argv[0], StringView(buffer, size));
        }

        // Moves the block of non-options [m_FirstNonOption, m_LastNonOption)
        // behind the block of options [m_LastNonOption, Index), keeping the
        // order within each block.
        void OptionScanner::Exchange(Span<char* const> argv)
        {
            char** base = const_cast<char**>(argv.Raw());
            Reverse(base + m_FirstNonOption, base + m_LastNonOption);
            Reverse(base + m_LastNonOption, base + Index);
            Reverse(base + m_FirstNonOption, base + Index);

            m_FirstNonOption += Index - m_LastNonOption;
            m_LastNonOption = Index;
        }

        ParsedOption OptionScanner::ScanLong(Span<char* const> argv,
                                             StringView        shortOptions,
                                             Span<const LongOption> longOptions,
                                             bool longOnly, bool printErrors,
                                             StringView prefix)
        {
            i32   argc    = static_cast<i32>(argv.Size());
            char* nameEnd = m_NextChar;
            while (*nameEnd && *nameEnd != '=') ++nameEnd;
            StringView        name(m_NextChar,
                                   static_cast<usize>(nameEnd - m_NextChar));

            const LongOption* found      = nullptr;
            i32               foundIndex = -1;

            // An exact match wins over abbreviations.
            for (usize i = 0; i < longOptions.Size() && longOptions[i].Name;
                 ++i)
            {
                if (StringView(longOptions[i].Name) == name)
                {
                    found      = &longOptions[i];
                    foundIndex = static_cast<i32>(i);
                    break;
                }
            }
            if (!found)
            {
                bool ambiguous = false;
                for (usize i = 0;
                     i < longOptions.Size() && longOptions[i].Name; ++i)
                {
                    const LongOption& option = longOptions[i];
                    if (!StringView(option.Name).StartsWith(name)) continue;
                    if (!found)
                    {
                        found      = &option;
                        foundIndex = static_cast<i32>(i);
                    }
                    // Two abbreviations of options that behave the same
                    // (like --colors and --colours) are not ambiguous.
                    else if (longOnly || found->Argument != option.Argument
                             || found->Flag != option.Flag
                             || found->Value != option.Value)
                        ambiguous = true;
                }
                if (ambiguous)
                {
                    Report(argv, printErrors, "option '", prefix, name,
                           "' is ambiguous");
                    m_NextChar += StringView(m_NextChar).Size();
                    ++Index;
                    return Failure('?', OptionError::eAmbiguousOption, 0);
                }
            }

            if (!found)
            {
                // getopt_long_only falls back to short options for "-xyz"
                // when x is one.
                if (!longOnly || argv[static_cast<usize>(Index)][1] == '-'
                    || FindShort(shortOptions, *m_NextChar) == kNotFound)
                {
                    Report(argv, printErrors, "unrecognized option '", prefix,
                           m_NextChar, "'");
                    m_NextChar = nullptr;
                    ++Index;
                    return Failure('?', OptionError::eUnknownOption, 0);
                }
                return {}; // Code -1: scan it as short options.
            }

            ++Index;
            m_NextChar = nullptr;
            ParsedOption result;
            if (*nameEnd)
            {
                if (found->Argument == OptionArgument::eNone)
                {
                    Report(argv, printErrors, "option '", prefix, found->Name,
                           "' doesn't allow an argument");
                    return Failure('?', OptionError::eUnexpectedArgument,
                                   found->Value);
                }
                result.Argument = nameEnd + 1;
            }
            else if (found->Argument == OptionArgument::eRequired)
            {
                if (Index >= argc)
                {
                    Report(argv, printErrors, "option '", prefix, found->Name,
                           "' requires an argument");
                    return Failure(At(shortOptions, 0) == ':' ? ':' : '?',
                                   OptionError::eMissingArgument,
                                   found->Value);
                }
                result.Argument = argv[static_cast<usize>(Index++)];
            }

            result.LongIndex = foundIndex;
            if (found->Flag)
            {
                *found->Flag = found->Value;
                result.Code  = 0;
            }
            else result.Code = found->Value;
            return result;
        }

        ParsedOption OptionScanner::Scan(Span<char* const> argv,
                                         StringView        shortOptions,
                                         Span<const LongOption> longOptions,
                                         bool hasLong, bool longOnly,
                                         bool printErrors)
        {
            i32 argc = static_cast<i32>(argv.Size());
            if (argc < 1) return {};

            if (Index == 0 || !m_Initialized)
            {
                if (Index == 0) Index = 1;
                m_FirstNonOption = m_LastNonOption = Index;
                m_NextChar                         = nullptr;
                if (At(shortOptions, 0) == '-')
                    m_Ordering = Ordering::eReturnInOrder;
                else if (At(shortOptions, 0) == '+' || PosixlyCorrect)
                    m_Ordering = Ordering::eRequireOrder;
                else m_Ordering = Ordering::ePermute;
                m_Initialized = true;
            }
            if (At(shortOptions, 0) == '-' || At(shortOptions, 0) == '+')
                shortOptions = shortOptions.Substr(1);
            printErrors      = printErrors && At(shortOptions, 0) != ':';
            char missingCode = At(shortOptions, 0) == ':' ? ':' : '?';

            auto arg = [&](i32 index) { return argv[static_cast<usize>(index)]; };

            if (!m_NextChar || *m_NextChar == '\0')
            {
                // Index may have been moved back by the caller.
                if (m_LastNonOption > Index) m_LastNonOption = Index;
                if (m_FirstNonOption > Index) m_FirstNonOption = Index;

                if (m_Ordering == Ordering::ePermute)
                {
                    if (m_FirstNonOption != m_LastNonOption
                        && m_LastNonOption != Index)
                        Exchange(argv);
                    else if (m_LastNonOption != Index)
                        m_FirstNonOption = Index;

                    while (Index < argc && IsNonOption(arg(Index))) ++Index;
                    m_LastNonOption = Index;
                }

                // "--" ends the options; what follows are non-options.
                if (Index != argc && IsDoubleDash(arg(Index)))
                {
                    ++Index;
                    if (m_FirstNonOption != m_LastNonOption
                        && m_LastNonOption != Index)
                        Exchange(argv);
                    else if (m_FirstNonOption == m_LastNonOption)
                        m_FirstNonOption = Index;
                    m_LastNonOption = argc;
                    Index           = argc;
                }

                if (Index == argc)
                {
                    // Point at the non-options that were moved to the end.
                    if (m_FirstNonOption != m_LastNonOption)
                        Index = m_FirstNonOption;
                    return {};
                }

                if (IsNonOption(arg(Index)))
                {
                    if (m_Ordering == Ordering::eRequireOrder) return {};
                    ParsedOption operand;
                    operand.Code     = 1;
                    operand.Argument = arg(Index++);
                    return operand;
                }

                if (hasLong)
                {
                    char* current = arg(Index);
                    if (current[1] == '-')
                    {
                        m_NextChar = current + 2;
                        return ScanLong(argv, shortOptions, longOptions,
                                        longOnly, printErrors, "--");
                    }
                    if (longOnly
                        && (current[2] != '\0'
                            || FindShort(shortOptions, current[1])
                                   == kNotFound))
                    {
                        m_NextChar          = current + 1;
                        ParsedOption result = ScanLong(argv, shortOptions,
                                                       longOptions, longOnly,
                                                       printErrors, "-");
                        if (result.Code != -1) return result;
                    }
                }
                m_NextChar = arg(Index) + 1;
            }

            // A short option, possibly one of several in one element
            // ("-abc").
            char       c       = *m_NextChar++;
            usize      spec    = FindShort(shortOptions, c);
            char       text[1] = {c};
            StringView name(text, 1);

            if (*m_NextChar == '\0') ++Index;

            if (spec == kNotFound || c == ':' || c == ';')
            {
                Report(argv, printErrors, "invalid option -- '", name, "'");
                return Failure('?', OptionError::eUnknownOption, c);
            }

            // "W;": -W foo is --foo.
            if (c == 'W' && At(shortOptions, spec + 1) == ';' && hasLong)
            {
                // The name is the rest of this element ("-Wfoo") or the
                // next one.
                if (*m_NextChar == '\0' && Index == argc)
                {
                    Report(argv, printErrors,
                           "option requires an argument -- '", name, "'");
                    return Failure(missingCode, OptionError::eMissingArgument,
                                   c);
                }
                if (*m_NextChar == '\0') m_NextChar = arg(Index);
                return ScanLong(argv, shortOptions, longOptions, false,
                                printErrors, "-W ");
            }

            ParsedOption result;
            result.Code = c;
            if (At(shortOptions, spec + 1) == ':')
            {
                if (At(shortOptions, spec + 2) == ':')
                {
                    // Optional: only an argument in the same element counts.
                    if (*m_NextChar != '\0')
                    {
                        result.Argument = m_NextChar;
                        ++Index;
                    }
                }
                else if (*m_NextChar != '\0')
                {
                    result.Argument = m_NextChar;
                    ++Index;
                }
                else if (Index == argc)
                {
                    Report(argv, printErrors,
                           "option requires an argument -- '", name, "'");
                    result = Failure(missingCode,
                                     OptionError::eMissingArgument, c);
                }
                else result.Argument = arg(Index++);
                m_NextChar = nullptr;
            }
            return result;
        }
    } // namespace Details

    i32 GetOpt::Next(i32 argc, char** argv, const char* shortOptions,
                     const LongOption* longOptions, i32* longIndex,
                     bool longOnly)
    {
        if (argc < 1) return -1;

        usize longCount = 0;
        if (longOptions)
            while (longOptions[longCount].Name) ++longCount;

        m_Scanner.Index          = Index;
        m_Scanner.PosixlyCorrect = PosixlyCorrect;
        m_Scanner.OnError        = OnError;
        ParsedOption result      = m_Scanner.Scan(
            Span<char* const>(argv, static_cast<usize>(argc)),
            StringView(shortOptions),
            Span<const LongOption>(longOptions, longCount),
            longOptions != nullptr, longOnly, PrintErrors != 0);
        Index    = m_Scanner.Index;

        Argument = result.Argument;
        if (result.Error != OptionError::eNone) Option = result.Offender;
        if (longIndex && result.LongIndex >= 0) *longIndex = result.LongIndex;
        return result.Code;
    }
} // namespace Prism
