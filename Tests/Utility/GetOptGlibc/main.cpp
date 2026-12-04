/*
 * Created by v1tr10l7 on 04.12.2026.
 * Copyright (c) 2024-2026, Szymon Zemke <v1tr10l7@proton.me>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <Prism/Test/Test.hpp>

#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
import Prism.Test.Test;
import Prism.Utility.OptionParser;

// Differential test: random command lines go through the host libc's
// getopt, getopt_long and getopt_long_only and through Prism::GetOpt, and
// every step must agree: the return value, optind, optarg, optopt (on
// errors), the long option index, flag writes and how argv is permuted.
// Only glibc is the reference: musl and the BSDs differ from it in places.

#ifdef __GLIBC__

namespace
{
    // Arguments that hit every path: clusters, attached and detached
    // arguments, abbreviations (ambiguous or not), "=", -W, "--", "-",
    // operands, unknown options and optstring syntax used as options.
    const char* const kTokens[] = {
        "-a",        "-b",       "-bX",     "-c",       "-cY",
        "-ab",       "-ba",      "-acZ",    "-x",       "-ax",
        "-:",        "-;",       "-+",      "--alpha",  "--alpha=1",
        "--al",      "--beta",   "--beta=v", "--bet",   "--bet=w",
        "--be",      "--b",      "--gamma", "--gamma=z", "--gam",
        "--colors",  "--colours", "--col",  "--unknown", "--",
        "-",         "op1",      "op2",     "op3",      "-W",
        "-Walpha",   "-Wbeta=q", "-Wbe",    "-alpha",   "-gam",
        "-beta",     "-col",     "-W;",     "alpha",    "-cb",
    };
    constexpr usize   kTokenCount = sizeof(kTokens) / sizeof(kTokens[0]);

    const char* const kShortOptions[] = {
        "ab:c::",  "ab:c::W;", "+ab:c::", "-ab:c::", ":ab:c::",
        "+:ab:c",  "-:abW;",   "abc",     "",        "W;b:",
    };
    constexpr usize kShortOptionCount
        = sizeof(kShortOptions) / sizeof(kShortOptions[0]);

    enum class Mode
    {
        eShort,
        eLong,
        eLongOnly,
    };

    // A tiny deterministic PRNG, so failures reproduce.
    struct Random
    {
        u64 State;
        u32 Next()
        {
            State = State * 6364136223846793005ull + 1442695040888963407ull;
            return static_cast<u32>(State >> 33);
        }
        usize Below(usize n) { return Next() % n; }
    };

    struct Tables
    {
        int          GlibcFlag = 0;
        i32          PrismFlag = 0;
        struct option Glibc[9];
        LongOption    Prism[9];

        Tables()
        {
            // {name, has_arg, uses flag, value}
            struct Entry
            {
                const char* Name;
                int         HasArg;
                bool        UsesFlag;
                int         Value;
            };
            static const Entry entries[] = {
                {"alpha", no_argument, false, 'A'},
                {"beta", required_argument, false, 'B'},
                {"bet", optional_argument, true, 7},
                {"gamma", optional_argument, false, 'G'},
                // Indistinguishable for getopt_long: not ambiguous.
                {"colors", no_argument, false, 'C'},
                {"colours", no_argument, false, 'C'},
                {"a", no_argument, false, 'S'},
                {"bx", required_argument, false, 'X'},
            };
            usize i = 0;
            for (const Entry& e : entries)
            {
                Glibc[i] = {e.Name, e.HasArg, e.UsesFlag ? &GlibcFlag : nullptr,
                            e.Value};
                Prism[i] = {e.Name, static_cast<OptionArgument>(e.HasArg),
                            e.UsesFlag ? &PrismFlag : nullptr, e.Value};
                ++i;
            }
            Glibc[i] = {};
            Prism[i] = {};
        }
    };

    struct Failure
    {
        char Text[512];
    };

    // Runs one command line through both parsers; returns false and
    // describes the first difference on a mismatch.
    bool Compare(const char* const* tokens, usize count,
                 const char* shortOptions, Mode mode, Failure& failure)
    {
        constexpr usize kMax = 16;
        char*           glibcArgv[kMax + 2];
        char*           prismArgv[kMax + 2];
        glibcArgv[0] = prismArgv[0] = const_cast<char*>("prog");
        for (usize i = 0; i < count; ++i)
            glibcArgv[i + 1] = prismArgv[i + 1] = const_cast<char*>(tokens[i]);
        glibcArgv[count + 1] = prismArgv[count + 1] = nullptr;
        int    argc = static_cast<int>(count + 1);

        Tables tables;
        GetOpt prism;
        prism.PrintErrors = 0;
        optind            = 0;
        opterr            = 0;

        auto describe = [&](usize step, const char* what, long glibc,
                            long ours)
        {
            int n = snprintf(failure.Text, sizeof(failure.Text),
                             "mode %d, optstring \"%s\", step %zu: %s glibc "
                             "%ld, Prism %ld\n  argv:",
                             static_cast<int>(mode), shortOptions, step, what,
                             glibc, ours);
            for (usize i = 0; i < count && n > 0
                              && static_cast<usize>(n) < sizeof(failure.Text);
                 ++i)
                n += snprintf(failure.Text + n, sizeof(failure.Text) - n,
                              " '%s'", tokens[i]);
            return false;
        };

        // Every call consumes at least one character.
        for (usize step = 0; step < 4 * kMax + 8; ++step)
        {
            int glibcIndex = -1, prismIndex = -1;
            int expected, got;
            switch (mode)
            {
                case Mode::eShort:
                    expected = getopt(argc, glibcArgv, shortOptions);
                    got      = prism.Next(argc, prismArgv, shortOptions);
                    break;
                case Mode::eLong:
                    expected = getopt_long(argc, glibcArgv, shortOptions,
                                           tables.Glibc, &glibcIndex);
                    got      = prism.Next(argc, prismArgv, shortOptions,
                                          tables.Prism, &prismIndex, false);
                    break;
                case Mode::eLongOnly:
                    expected = getopt_long_only(argc, glibcArgv, shortOptions,
                                                tables.Glibc, &glibcIndex);
                    got      = prism.Next(argc, prismArgv, shortOptions,
                                          tables.Prism, &prismIndex, true);
                    break;
            }

            if (expected != got)
                return describe(step, "returned", expected, got);
            if (optind != prism.Index)
                return describe(step, "optind", optind, prism.Index);
            // Both point into the same strings, so compare the pointers.
            if (optarg != prism.Argument)
            {
                printf("optarg: glibc '%s', Prism '%s'\n",
                       optarg ? optarg : "(null)",
                       prism.Argument ? prism.Argument : "(null)");
                return describe(step, "optarg differs (above), non-null", optarg != nullptr,
                                prism.Argument != nullptr);
            }
            if ((expected == '?' || expected == ':') && optopt != prism.Option)
                return describe(step, "optopt", optopt, prism.Option);
            if (glibcIndex != prismIndex)
                return describe(step, "longindex", glibcIndex, prismIndex);
            if (tables.GlibcFlag != tables.PrismFlag)
                return describe(step, "flag", tables.GlibcFlag,
                                tables.PrismFlag);
            for (int i = 0; i < argc; ++i)
                if (glibcArgv[i] != prismArgv[i])
                    return describe(step, "argv permutation at", i, i);
            if (expected == -1) return true;
        }
        return describe(0, "did not finish", 0, 0);
    }

    void Run(Mode mode, u64 seed, usize iterations)
    {
        // glibc reads it on (re)initialization; the tests set it explicitly.
        unsetenv("POSIXLY_CORRECT");

        Random random{seed};
        for (usize iteration = 0; iteration < iterations; ++iteration)
        {
            const char* tokens[12];
            usize       count = random.Below(12) + 1;
            for (usize i = 0; i < count; ++i)
                tokens[i] = kTokens[random.Below(kTokenCount)];
            const char* shortOptions
                = kShortOptions[random.Below(kShortOptionCount)];

            Failure failure;
            if (!Compare(tokens, count, shortOptions, mode, failure))
            {
                FAIL(failure.Text);
                return;
            }
        }
    }
} // namespace

TEST_CASE(getopt_matches_glibc) { Run(Mode::eShort, 1, 20000); }
TEST_CASE(getopt_long_matches_glibc) { Run(Mode::eLong, 2, 20000); }
TEST_CASE(getopt_long_only_matches_glibc) { Run(Mode::eLongOnly, 3, 20000); }

TEST_CASE(posixly_correct_matches_glibc)
{
    const char* tokens[] = {"-a", "op1", "-b", "x", "--alpha"};
    setenv("POSIXLY_CORRECT", "1", 1);

    for (const char* shortOptions : {"ab:", "-ab:"})
    {
        char*  glibcArgv[] = {const_cast<char*>("prog"),
                              const_cast<char*>(tokens[0]),
                              const_cast<char*>(tokens[1]),
                              const_cast<char*>(tokens[2]),
                              const_cast<char*>(tokens[3]),
                              const_cast<char*>(tokens[4]), nullptr};
        char*  prismArgv[7];
        memcpy(prismArgv, glibcArgv, sizeof(glibcArgv));

        Tables tables;
        GetOpt prism;
        prism.PrintErrors    = 0;
        prism.PosixlyCorrect = true;
        optind               = 0;
        opterr               = 0;
        prism.Index          = 0;
        for (;;)
        {
            int expected
                = getopt_long(6, glibcArgv, shortOptions, tables.Glibc, nullptr);
            int got = prism.Next(6, prismArgv, shortOptions, tables.Prism,
                                 nullptr);
            EXPECT_EQ(expected, got);
            EXPECT_EQ(optind, prism.Index);
            EXPECT(optarg == prism.Argument);
            if (expected == -1 || expected != got) break;
        }
    }
    unsetenv("POSIXLY_CORRECT");
}

#else

TEST_CASE(not_glibc)
{
    // The reference implementation is glibc's; nothing to compare against.
}

#endif
