/*
 * Created by v1tr10l7 on 14.09.2025.
 * Copyright (c) 2024-2025, Szymon Zemke <v1tr10l7@proton.me>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <Prism/Test/Test.hpp>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
import Prism.Test.Test;
import Prism.Utility.OptionParser;

// The getopt conformance suite from mlibc, run against Prism::GetOpt:
// these names map getopt's globals and functions onto one parser.
static Prism::GetOpt g_Parser;

// Like getopt, the parser permutes the argv pointers, never the strings.
static char** Mutable(const char** argv) { return const_cast<char**>(argv); }
static int    TestGetopt(int argc, const char** argv, const char* options)
{
    return g_Parser.Next(argc, Mutable(argv), options);
}
static int TestGetoptLong(int argc, const char** argv, const char* options,
                          const Prism::LongOption* longOptions, int* index)
{
    return g_Parser.Next(argc, Mutable(argv), options, longOptions, index,
                         false);
}
static int TestGetoptLongOnly(int argc, const char** argv,
                              const char*              options,
                              const Prism::LongOption* longOptions, int* index)
{
    return g_Parser.Next(argc, Mutable(argv), options, longOptions, index,
                         true);
}

#define optind           g_Parser.Index
#define opterr           g_Parser.PrintErrors
#define optopt           g_Parser.Option
#define optarg           g_Parser.Argument
#define getopt           TestGetopt
#define getopt_long      TestGetoptLong
#define getopt_long_only TestGetoptLongOnly
using option                          = Prism::LongOption;
static constexpr auto no_argument       = Prism::OptionArgument::eNone;
static constexpr auto required_argument = Prism::OptionArgument::eRequired;
static constexpr auto optional_argument = Prism::OptionArgument::eOptional;

#define COUNT_OF(x)                                                            \
    ((sizeof(x) / sizeof(0 [x])) / ((size_t)(!(sizeof(x) % sizeof(0 [x])))))
#define dump(x)                                                                \
    fprintf(stderr,                                                            \
            "getopt c '%c' (%d), optind %d ('%s'), optarg '%s', optopt '%c' "  \
            "(%d)\n",                                                          \
            (x), (x), optind,                                                  \
            (size_t)optind >= COUNT_OF(test_argv) ? "out of range"             \
                                                  : test_argv[optind],         \
            optarg, optopt, optopt);

#define dumpargv(argv)                                                         \
    do {                                                                       \
        fprintf(stderr, "args(%zu) {\n", COUNT_OF(argv));                      \
        for (size_t i = 0; i < COUNT_OF(argv); i++)                            \
        {                                                                      \
            fprintf(stderr, "\targv[%zu] = '%s'\n", i, argv[i]);               \
        }                                                                      \
        fprintf(stderr, "}\n");                                                \
    } while (0)

TEST_CASE(test1){
    const char*         shortopts = "b:cdef";

    const option longopts[]
        = {{"foo", required_argument, NULL, 'f'}, {NULL, no_argument, NULL, 0}};

    int   test_argc   = 7;

    const char* test_argv[] = {"dummy", "--foo", "abc", "-b", "abc", "abc", "abc"};

    optind            = 0;
    int c = getopt_long(test_argc, test_argv, shortopts, longopts, NULL);
    dump(c) EXPECT_EQ(c, 'f');

    c = getopt_long(test_argc, test_argv, shortopts, longopts, NULL);
    dump(c) EXPECT(optarg && !strcmp(optarg, "abc"));
    EXPECT_EQ(c, 'b');

    c = getopt_long(test_argc, test_argv, shortopts, longopts, NULL);
    dump(c);
    EXPECT_EQ(c, -1);
    EXPECT(!optarg);

    // we have 2 non-option arguments
    EXPECT_EQ(((optind + 2)), test_argc);
}

TEST_CASE(test2){
    const option longopts[]
        = {{"foo", required_argument, NULL, 'f'}, {NULL, no_argument, NULL, 0}};

    const char* test_argv[] = {
        "dummy",
        "-c",
    };

    fputs("Situation: we pass a non-existant short option in argv\n", stderr);

    optind = 0;
    opterr = 0;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, "ab:", longopts, NULL);
    // Expected result: return '?', optopt is set to the offender
    EXPECT_EQ(c, ('?'));
    EXPECT_EQ(optopt, 'c');

    fputs(
        "Situation: we pass a non-existant short option in argv, while passing "
        "a leading colon in optstring\n",
        stderr);
    optind = 0;

    c = getopt_long(COUNT_OF(test_argv), test_argv, ":ab:", longopts, NULL);
    // Expected result: return '?', optopt is set to the offender
    EXPECT_EQ(c, ('?'));
    EXPECT_EQ(optopt, 'c');

    fputs("Situation: we omit the required arg to a short option\n", stderr);
    optind = 0;

    c = getopt_long(COUNT_OF(test_argv), test_argv, "ab:c:", longopts, NULL);
    // Expected result: return '?', optopt is set to the offender
    EXPECT_EQ(c, ('?'));
    EXPECT_EQ(optopt, 'c');

    fputs(
        "Situation: we omit the required arg to a short option, while passing "
        "a leading colon in optstring\n",
        stderr);
    optind = 0;

    c = getopt_long(COUNT_OF(test_argv), test_argv, ":ab:c:", longopts, NULL);
    // Expected result: return ':', optopt is set to the offender
    EXPECT_EQ(c, ':');
    EXPECT_EQ(optopt, 'c');
}

TEST_CASE(test3){
    const option longopts[]
        = {{"foo", required_argument, NULL, 'f'}, {NULL, no_argument, NULL, 0}};

    const char* test_argv[] = {
        "dummy",
        "-cmanagarm",
    };

    fputs("Situation: we pass a concatenated argument to a short option\n",
          stderr);

    optind = 0;
    int c
        = getopt_long(COUNT_OF(test_argv), test_argv, "ab:c:", longopts, NULL);
    dump(c);
    // Expected result:
    EXPECT_EQ(c, 'c');
    EXPECT(!strcmp(optarg, "managarm"));
}

TEST_CASE(test4){
    const option longopts[]
        = {{"foo", required_argument, NULL, 'f'}, {NULL, no_argument, NULL, 0}};

    const char* test_argv[] = {
        "dummy",
        "-acmanagarm",
    };

    fputs("Situation: we pass concatenated short options to getopt\n", stderr);

    optind = 0;
    int c
        = getopt_long(COUNT_OF(test_argv), test_argv, "ab:c:", longopts, NULL);
    EXPECT_EQ(c, 'a');

    c = getopt_long(COUNT_OF(test_argv), test_argv, "ab:c:", longopts, NULL);
    // Expected result:
    EXPECT_EQ(c, 'c');
    EXPECT(!strcmp(optarg, "managarm"));
}

TEST_CASE(test5){
    const option longopts[]
        = {{"foo", required_argument, NULL, 'f'}, {NULL, no_argument, NULL, 0}};

    const char* test_argv[] = {"su", "-", "managarm", 0};

    int   test_argc   = 3;

    fputs("Situation: testing `su - managarm`\n", stderr);

    optind = 0;
    int c  = getopt_long(test_argc, test_argv, "ab:", longopts, NULL);
    dump(c);
    EXPECT_EQ(c, -1);

    if (optind < test_argc && !strcmp(test_argv[optind], "-")) { ++optind; }

    EXPECT(optind < test_argc);
    EXPECT(!strcmp(test_argv[optind++], "managarm"));
    EXPECT_EQ(optind, test_argc);
}

TEST_CASE(test6){
    const char* test_argv[] = {"telescope", "gemini://electrode.codes", "-S", 0};

    int   test_argc   = 3;
    optind            = 0;

    const option longopts[] = {
        {"colors", no_argument, NULL, 'C'},
        {"colours", no_argument, NULL, 'C'},
        {"help", no_argument, NULL, 'h'},
        {"safe", no_argument, NULL, 'S'},
        {"version", no_argument, NULL, 'v'},
        {},
    };

    int c = getopt_long(test_argc, test_argv, "Cc:hnST:v", longopts, NULL);
    dump(c);
    dumpargv(test_argv);
    EXPECT_EQ(c, 'S');
    c = getopt_long(test_argc, test_argv, "Cc:hnST:v", longopts, NULL);
    dump(c);
    dumpargv(test_argv);
    EXPECT_EQ(optind, 2);
    EXPECT(!optarg);
}

TEST_CASE(test7){
    int                        c;

    static const option options[] = {{"debug", no_argument, NULL, 'd'},
                                            {"help", no_argument, NULL, 'h'},
                                            {"version", no_argument, NULL, 'V'},
                                            {}};
    const char*                command;

    const char*                      test_argv[] = {"udevadm", "hwdb", "--update", 0};

    int                        test_argc   = 3;
    g_Parser.PosixlyCorrect = true;
    optind = 0;

    while ((c = getopt_long(test_argc, test_argv, "+dhV", options, NULL)) >= 0)
    {
        switch (c)
        {
            case 'd': break;
            case 'h': break;
            case 'V': break;
            default: break;
        }
    }

    dump(c);
    command = test_argv[optind];
    EXPECT(command);
    EXPECT(!strcmp(command, "hwdb"));
    g_Parser.PosixlyCorrect = false;
}

TEST_CASE(test8){
    const char*         shortopts  = "b:cde";

    int                 foo        = false;
    int                 bar        = false;

    const option longopts[] = {{"foo", required_argument, &foo, 'x'},
                                      {"bar", required_argument, &bar, 'y'},
                                      {NULL, no_argument, NULL, 0}};

    int                 test_argc  = 6;

    const char* test_argv[] = {"dummy", "-foo", "abc", "-bar=def", "ghi", "jkl"};

    optind = 0;
    optopt = 0;
    int c  = getopt_long_only(test_argc, test_argv, shortopts, longopts, NULL);
    dump(c);
    EXPECT(foo && !c);
    EXPECT_EQ(optind, 3);

    c = getopt_long_only(test_argc, test_argv, shortopts, longopts, NULL);
    dump(c);
    EXPECT(bar && !c);
    EXPECT_EQ(optind, 4);
}

TEST_CASE(test9){
    const char* test_argv[] = {
        "foo",
    };
    option opts[] = {{}};
    optind               = 0;
    int c                = getopt_long(1, test_argv, "abc", opts, NULL);
    dump(c);
    EXPECT_EQ(c, -1);
}

TEST_CASE(test10){
    const char* test_argv[] = {
        "foo", "nonoption", "-a", "nonoption2", "nonoption3", "-b", "-c",
    };
    option opts[] = {{}};
    optind               = 2;
    dump(0);
    int c = getopt_long(COUNT_OF(test_argv), test_argv, "abc", opts, NULL);
    dump(c);
    dumpargv(test_argv);
    EXPECT_EQ(c, 'a');
    c = getopt_long(COUNT_OF(test_argv), test_argv, "abc", opts, NULL);
    dump(c);
    dumpargv(test_argv);
    EXPECT_EQ(c, 'b');
    c = getopt_long(COUNT_OF(test_argv), test_argv, "abc", opts, NULL);
    dump(c);
    dumpargv(test_argv);
    EXPECT_EQ(c, 'c');
    c = getopt_long(COUNT_OF(test_argv), test_argv, "abc", opts, NULL);
    dump(c);
    dumpargv(test_argv);
    EXPECT_EQ(c, -1);

    EXPECT(!strcmp(test_argv[0], "foo"));
    EXPECT(!strcmp(test_argv[1], "nonoption"));
    EXPECT(!strcmp(test_argv[2], "-a"));
    EXPECT(!strcmp(test_argv[3], "-b"));
    EXPECT(!strcmp(test_argv[4], "-c"));
    EXPECT(!strcmp(test_argv[5], "nonoption2"));
    EXPECT(!strcmp(test_argv[6], "nonoption3"));
}

TEST_CASE(test11){
    const option longopts[]
        = {{"op", optional_argument, NULL, 'o'}, {}};

    const char* test_argv[] = {"dummy", "--op", "--op=arg", "non-option", "--op"};

    fputs("Situation: optional argument to long option\n", stderr);

    optind = 0;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, "", longopts, NULL);
    EXPECT_EQ(c, 'o');
    EXPECT(!optarg);

    c = getopt_long(COUNT_OF(test_argv), test_argv, "", longopts, NULL);
    EXPECT_EQ(c, 'o');
    EXPECT(!strcmp(optarg, "arg"));

    c = getopt_long(COUNT_OF(test_argv), test_argv, "", longopts, NULL);
    EXPECT_EQ(c, 'o');
    EXPECT(!optarg);
}

TEST_CASE(test12){
    const char* test_argv[] = {
        "dummy", "-a", "-b", "arg", "-carg", "arg",
    };

    fputs("Situation: optional argument to short option\n", stderr);

    optind = 0;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, "ab::c::", NULL, NULL);
    EXPECT_EQ(c, 'a');
    EXPECT(!optarg);

    c = getopt_long(COUNT_OF(test_argv), test_argv, "ab::c::", NULL, NULL);
    EXPECT_EQ(c, 'b');
    EXPECT(!optarg);

    c = getopt_long(COUNT_OF(test_argv), test_argv, "ab::c::", NULL, NULL);
    EXPECT_EQ(c, 'c');
    EXPECT(!strcmp(optarg, "arg"));

    c = getopt_long(COUNT_OF(test_argv), test_argv, "ab::c::", NULL, NULL);
    EXPECT_EQ(c, -1);
    EXPECT_EQ(optind, 4);
    EXPECT(!strcmp(test_argv[optind], "arg"));
}

TEST_CASE(test13){
    const option longopts[]
        = {{"ambiguous-opt", no_argument, NULL, 0},
           {"ambiguous-option", no_argument, NULL, 1},
           {}};

    const char* test_argv[] = {"dummy", "--ambiguous-o"};

    fputs("Situation: ambiguous long option\n", stderr);

    optind = 0;
    opterr = 0;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, "", longopts, NULL);
    EXPECT_EQ(c, ('?'));
}

TEST_CASE(test14){
    const option longopts[]
        = {{"foo", required_argument, NULL, 'f'}, {}};

    const char* test_argv[] = {
        "dummy",
        "-Wfoo=bar",
    };

    fputs("Situation: -W for long options\n", stderr);

    optind = 0;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, "W;", longopts, NULL);
    EXPECT_EQ(c, 'f');
    EXPECT(!strcmp(optarg, "bar"));
}

TEST_CASE(test15){
    const char* test_argv[] = {"dummy", "-c", "-a", "--", "-b"};

    fputs("Situation: -- to stop option processing\n", stderr);

    optind = 0;
    int c  = getopt(COUNT_OF(test_argv), test_argv, "+ab");
    EXPECT_EQ(c, ('?'));
    EXPECT_EQ(optind, 2);

    c = getopt(COUNT_OF(test_argv), test_argv, "+ab");
    EXPECT_EQ(c, 'a');
    EXPECT_EQ(optind, 3);

    c = getopt(COUNT_OF(test_argv), test_argv, "+ab");
    EXPECT_EQ(c, -1);
    EXPECT_EQ(optind, 4);
    EXPECT(!strcmp(test_argv[optind], "-b"));
}

TEST_CASE(test16){
    const option longopts[]  = {{"add", required_argument, NULL, 'a'},
                                       {"append", no_argument, NULL, 'p'},
                                       {}};

    const char*               test_argv[] = {"dummy", "--ad=foo", "--appe"};

    fputs("Situation: non-ambiguous long option prefix\n", stderr);

    optind = 0;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, "", longopts, NULL);
    EXPECT_EQ(c, 'a');
    EXPECT(!strcmp(optarg, "foo"));

    c = getopt_long(COUNT_OF(test_argv), test_argv, "", longopts, NULL);
    EXPECT_EQ(c, 'p');
    EXPECT(!optarg);
}

TEST_CASE(test17){
    const option longopts[]
        = {{"foo", no_argument, NULL, 'l'}, {}};

    const char* test_argv[] = {"dummy", "-foo"};

    fputs(
        "Situation: getopt_long_only with what could be short opts or a long "
        "opt\n",
        stderr);

    // Case 1: long option "foo" exists, so "-foo" should be treated as "--foo"
    optind = 0;
    int c  = getopt_long_only(COUNT_OF(test_argv), test_argv, "f:o", longopts,
                              NULL);
    EXPECT_EQ(c, 'l');

    // Case 2: long option "foo" does not exist.
    const option longopts2[]
        = {{"bar", no_argument, NULL, 'b'}, {}};
    optind = 0;
    c      = getopt_long_only(COUNT_OF(test_argv), test_argv, "f:o", longopts2,
                              NULL);
    EXPECT_EQ(c, 'f');
    EXPECT(!strcmp(optarg, "oo"));
}

TEST_CASE(test18){
    const option longopts[]
        = {{"op", optional_argument, NULL, 'o'}, {}};

    const char* test_argv[] = {
        "dummy",
        "-Wop=val",
    };

    fputs(
        "Situation: -W with a long option with an optional argument (with "
        "value)\n",
        stderr);

    optind = 0;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, "W;", longopts, NULL);
    EXPECT_EQ(c, 'o');
    EXPECT(!strcmp(optarg, "val"));

    const char* test_argv2[] = {
        "dummy",
        "-Wop",
    };

    fputs(
        "Situation: -W with a long option with an optional argument (no "
        "value)\n",
        stderr);

    optind = 0;
    c = getopt_long(COUNT_OF(test_argv2), test_argv2, "W;", longopts, NULL);
    EXPECT_EQ(c, 'o');
    EXPECT(!optarg);
}

TEST_CASE(test19){
    const char* test_argv[] = {
        "dummy",
        "-a",
        "non-option",
        "-b",
    };

    fputs("Situation: POSIXLY_CORRECT behavior with '+'\n", stderr);

    optind = 0;
    int c  = getopt(COUNT_OF(test_argv), test_argv, "+ab");
    EXPECT_EQ(c, 'a');

    c = getopt(COUNT_OF(test_argv), test_argv, "+ab");
    EXPECT_EQ(c, -1);
    EXPECT_EQ(optind, 2);
    EXPECT(!strcmp(test_argv[optind], "non-option"));
}

TEST_CASE(test20){
    const option longopts[]
        = {{"option", required_argument, NULL, 'o'}, {}};

    const char* test_argv[] = {
        "dummy",
        "--option",
        "-x",
    };

    fputs("Situation: long option with argument that looks like an option\n",
          stderr);

    optind = 0;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, "x", longopts, NULL);
    EXPECT_EQ(c, 'o');
    EXPECT(!strcmp(optarg, "-x"));
    EXPECT_EQ(optind, 3);
}

TEST_CASE(test21){
    const option longopts[]  = {{"ambig-one", no_argument, NULL, '1'},
                                       {"ambig-two", no_argument, NULL, '2'},
                                       {}};

    const char*               test_argv[] = {
        "dummy",
        "-ambig",
    };

    fputs("Situation: ambiguous long option with getopt_long_only\n", stderr);

    optind = 0;
    opterr = 0;
    int c
        = getopt_long_only(COUNT_OF(test_argv), test_argv, "", longopts, NULL);
    EXPECT_EQ(c, ('?'));
}

TEST_CASE(test22){
    const option longopts[]
        = {{"foo", no_argument, NULL, 'f'}, {}};

    const char* test_argv[] = {
        "dummy",
        "-Wbar",
    };

    fputs("Situation: -W with non-existent long option\n", stderr);

    optind = 0;
    opterr = 0;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, "W;", longopts, NULL);
    EXPECT_EQ(c, ('?'));
    EXPECT_EQ(optind, 2);
}

TEST_CASE(test23){
    const option longopts[]
        = {{"foo", required_argument, NULL, 'f'}, {}};

    const char* test_argv[] = {
        "dummy",
        "-foo",
        "val1",
        "-foo=val2",
    };

    fputs("Situation: getopt_long_only with required argument\n", stderr);

    optind = 0;
    int c
        = getopt_long_only(COUNT_OF(test_argv), test_argv, "", longopts, NULL);
    EXPECT_EQ(c, 'f');
    EXPECT(!strcmp(optarg, "val1"));
    EXPECT_EQ(optind, 3);

    c = getopt_long_only(COUNT_OF(test_argv), test_argv, "", longopts, NULL);
    EXPECT_EQ(c, 'f');
    EXPECT(!strcmp(optarg, "val2"));
    EXPECT_EQ(optind, 4);
}

TEST_CASE(test24){
    const char* test_argv[] = {
        "dummy",
        "-W",
    };

    fputs("Situation: -W as a short option, not for passing long options\n",
          stderr);

    optind = 0;
    int c  = getopt(COUNT_OF(test_argv), test_argv, "W");
    EXPECT_EQ(c, 'W');
    EXPECT_EQ(optind, 2);
}

TEST_CASE(test25){
    const option longopts[]
        = {{"foo", required_argument, NULL, 'f'}, {}};

    const char* test_argv[] = {
        "dummy",
        "-Wfoo",
    };

    fputs(
        "Situation: -W with missing argument for a long option, with ':' in "
        "optstring\n",
        stderr);

    optind = 0;
    opterr = 0;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, ":W;", longopts, NULL);
    EXPECT_EQ(c, ':');
    EXPECT_EQ(optopt, 'f');
    EXPECT_EQ(optind, 2);
}

TEST_CASE(test26){
    const option longopts[]  = {{"foo", no_argument, NULL, 0},
                                       {"ambig-one", no_argument, NULL, 1},
                                       {"ambig-two", no_argument, NULL, 2},
                                       {}};

    const char*               test_argv[] = {
        "dummy",
        "-W",
    };

    fputs("Situation: -W without an argument\n", stderr);

    optind = 0;
    opterr = 1;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, ":W;", longopts, NULL);
    EXPECT_EQ(c, ':');
    EXPECT_EQ(optopt, 'W');
    EXPECT_EQ(optind, 2);
}

TEST_CASE(test27){
    const char* test_argv[] = {
        "dummy",
        "-Wambig",
    };

    const option longopts[] = {{"foo", no_argument, NULL, 0},
                                      {"ambig-one", no_argument, NULL, 1},
                                      {"ambig-two", no_argument, NULL, 2},
                                      {}};

    fputs("Situation: -W with an ambiguous long option\n", stderr);

    optind = 0;
    opterr = 0;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, "W;", longopts, NULL);
    EXPECT_EQ(c, ('?'));
    EXPECT_EQ(optind, 2);
}

TEST_CASE(test28){
    const char* test_argv[] = {
        "dummy",
        "-Wfoo=bar",
        "-Wfoo=",
    };

    const option longopts[] = {{"foo", no_argument, NULL, 0},
                                      {"ambig-one", no_argument, NULL, 1},
                                      {"ambig-two", no_argument, NULL, 2},
                                      {}};

    fputs(
        "Situation: -W with an argument to a long option that does not take "
        "one\n",
        stderr);

    optind = 0;
    opterr = 0;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, "W;", longopts, NULL);
    EXPECT_EQ(c, ('?'));
    EXPECT_EQ(optind, 2);

    c = getopt_long(COUNT_OF(test_argv), test_argv, "W;", longopts, NULL);
    EXPECT_EQ(c, ('?'));
    EXPECT_EQ(optind, 3);

    c = getopt_long(COUNT_OF(test_argv), test_argv, "W;", longopts, NULL);
    EXPECT_EQ(c, -1);
}

TEST_CASE(test29){
    const char* test_argv[] = {
        "dummy",
        "--a",
    };

    const option longopts[] = {
        {"load-credentials", no_argument, NULL, 0x103},
        {},
    };

    optind = 0;
    opterr = 1;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, "el:sSRp:m:t:Vh",
                         longopts, NULL);
    dump(c);
    EXPECT_EQ(c, ('?'));
    EXPECT_EQ(optind, 2);
}

TEST_CASE(test30){
    const option longopts[]
        = {{"long-opt", required_argument, NULL, 'l'}, {}};

    const char* test_argv[]
        = {"getopt_test", "non-arg1", "--long-opt", "val", "non-arg2"};

    fputs("Situation: non-arguments before valid long arguments\n", stderr);

    optind = 0;
    int c  = getopt_long(COUNT_OF(test_argv), test_argv, "+", longopts, NULL);
    EXPECT_EQ(c, -1);
    EXPECT_EQ(optind, 1);
    EXPECT(!strcmp(test_argv[0], "getopt_test"));
    EXPECT(!strcmp(test_argv[1], "non-arg1"));
    EXPECT(!strcmp(test_argv[2], "--long-opt"));
    EXPECT(!strcmp(test_argv[3], "val"));
    EXPECT(!strcmp(test_argv[4], "non-arg2"));

    optind = 2;
    while (
        (c = getopt_long(COUNT_OF(test_argv), test_argv, "+", longopts, NULL))
        != -1)
    {
        switch (c)
        {
            case 'l': EXPECT(!strcmp(optarg, "val")); break;
            default: break;
        }
    }

    EXPECT_EQ(c, -1);
    EXPECT_EQ(optind, 4);

    optind = 0;
    while ((c = getopt_long(COUNT_OF(test_argv), test_argv, "", longopts, NULL))
           != -1)
    {
        switch (c)
        {
            case 'l': EXPECT(!strcmp(optarg, "val")); break;
            default: break;
        }
    }

    EXPECT_EQ(optind, 3);
    EXPECT(!strcmp(test_argv[0], "getopt_test"));
    EXPECT(!strcmp(test_argv[1], "--long-opt"));
    EXPECT(!strcmp(test_argv[2], "val"));
    EXPECT(!strcmp(test_argv[3], "non-arg1"));
    EXPECT(!strcmp(test_argv[4], "non-arg2"));
}



TEST_CASE(test31)
{
    // If some options are duplicate, glibc silently picks the first exact match.
    const option longopts[] = {
        {"size", required_argument, NULL, '1'},
        {"size", required_argument, NULL, '2'},
        {}
    };

    const char* test_argv[] = {
        "dummy",
        "--size=8M",
    };

    fputs("Situation: duplicate long option names, first exact match wins\n", stderr);

    optind = 0;
    int idx = -1;
    int c = getopt_long(COUNT_OF(test_argv), test_argv, "", longopts, &idx);
    EXPECT_EQ(c, '1');
    EXPECT_EQ(idx, 0);
    EXPECT(!strcmp(optarg, "8M"));

    optind = 0;
    idx = -1;
    c = getopt_long_only(COUNT_OF(test_argv), test_argv, "", longopts, &idx);
    EXPECT_EQ(c, '1');
    EXPECT_EQ(idx, 0);
    EXPECT(!strcmp(optarg, "8M"));
}

TEST_CASE(test32)
{
    // Abbreviations that match multiple options are ambiguous, unless (as in glibc)
    // all matching options are indistinguishable. getopt_long_only() always reports ambiguity.
    const option identical[] = {
        {"size", required_argument, NULL, '1'},
        {"size", required_argument, NULL, '1'},
        {}
    };
    const option distinguishable[] = {
        {"size", required_argument, NULL, '1'},
        {"size", required_argument, NULL, '2'},
        {}
    };

    const char* test_argv[] = {
        "dummy",
        "--siz=8M",
    };

    fputs("Situation: ambiguous long option abbreviations\n", stderr);

    optind = 0;
    int idx = -1;
    int c = getopt_long(COUNT_OF(test_argv), test_argv, "", identical, &idx);
    EXPECT_EQ(c, '1');
    EXPECT_EQ(idx, 0);
    EXPECT(!strcmp(optarg, "8M"));

    opterr = 0;

    optind = 0;
    idx = -1;
    c = getopt_long_only(COUNT_OF(test_argv), test_argv, "", identical, &idx);
    EXPECT_EQ(c, '?');

    optind = 0;
    idx = -1;
    c = getopt_long(COUNT_OF(test_argv), test_argv, "", distinguishable, &idx);
    EXPECT_EQ(c, '?');

    optind = 0;
    idx = -1;
    c = getopt_long_only(COUNT_OF(test_argv), test_argv, "", distinguishable, &idx);
    EXPECT_EQ(c, '?');

    opterr = 1;
}

TEST_CASE(test33)
{
    const option longopts[] = {
        {"timeout", required_argument, NULL, 't'},
        {NULL, no_argument, NULL, 0}
    };
    const char* test_argv[] = {
        "dummy",
        "poweroff",
        "--timeout=1s",
    };

    optind = 0;
    int c = getopt_long(COUNT_OF(test_argv), test_argv, "-", longopts, NULL);
    EXPECT_EQ(c, '\001');
    EXPECT(!strcmp(optarg, "poweroff"));
    EXPECT_EQ(optind, 2);

    c = getopt_long(COUNT_OF(test_argv), test_argv, "-", longopts, NULL);
    EXPECT_EQ(c, 't');
    EXPECT(!strcmp(optarg, "1s"));

    c = getopt_long(COUNT_OF(test_argv), test_argv, "-", longopts, NULL);
    EXPECT_EQ(c, -1);
}

TEST_CASE(test34)
{
    const char* test_argv[] = {
        "dummy",
        "-zfk",
        "-Fraw",
    };

    optind = 1;
    int c;
    while ((c = getopt(COUNT_OF(test_argv), test_argv, "cC:defF:hHlkM:qQrS:tT:vVz0123456789")) != -1) {
        switch (c) {
        case 'z':
            EXPECT_EQ(optind, 1);
            break;
        case 'f':
            EXPECT_EQ(optind, 1);
            break;
        case 'k':
            EXPECT_EQ(optind, 2);
            break;
        case 'F':
            EXPECT(!strcmp(optarg, "raw"));
            return;
        default:
            dump(c);
            FAIL("unexpected option");
        }
    }
}

TEST_CASE(test35)
{
    const char* test_argv[] = {
        "dummy",
        "-aXc",
        "-b",
    };

    optind = 0;
    opterr = 0;

    int c = getopt(COUNT_OF(test_argv), test_argv, "abc");
    EXPECT_EQ(c, 'a');
    EXPECT_EQ(optind, 1);

    c = getopt(COUNT_OF(test_argv), test_argv, "abc");
    EXPECT_EQ(c, '?');
    EXPECT_EQ(optopt, 'X');
    EXPECT_EQ(optind, 1);

    c = getopt(COUNT_OF(test_argv), test_argv, "abc");
    EXPECT_EQ(c, 'c');
    EXPECT_EQ(optind, 2);

    c = getopt(COUNT_OF(test_argv), test_argv, "abc");
    EXPECT_EQ(c, 'b');
    EXPECT_EQ(optind, 3);

    c = getopt(COUNT_OF(test_argv), test_argv, "abc");
    EXPECT_EQ(c, -1);
    EXPECT_EQ(optind, 3);
}

TEST_CASE(test36)
{
    const char* test_argv[] = {
        "dummy",
        "-a",
    };

    fputs("Situation: missing argument to short option\n", stderr);

    optind = 0;
    opterr = 0;
    int c = getopt(COUNT_OF(test_argv), test_argv, "a:");
    EXPECT_EQ(c, '?');
    EXPECT_EQ(optopt, 'a');
    EXPECT_EQ(optind, 2);

    c = getopt(COUNT_OF(test_argv), test_argv, "a:");
    EXPECT_EQ(c, -1);
    EXPECT_EQ(optind, 2);

    optind = 0;
    c = getopt(COUNT_OF(test_argv), test_argv, ":a:");
    EXPECT_EQ(c, ':');
    EXPECT_EQ(optopt, 'a');
    EXPECT_EQ(optind, 2);

    c = getopt(COUNT_OF(test_argv), test_argv, ":a:");
    EXPECT_EQ(c, -1);
    EXPECT_EQ(optind, 2);
}

TEST_CASE(test37)
{
    const char* test_argv[] = {
        "dummy",
        "-ba",
    };

    fputs("Situation: missing argument to short option at the end of a cluster\n", stderr);

    optind = 0;
    opterr = 0;
    int c = getopt(COUNT_OF(test_argv), test_argv, "a:b");
    EXPECT_EQ(c, 'b');
    EXPECT_EQ(optind, 1);

    c = getopt(COUNT_OF(test_argv), test_argv, "a:b");
    EXPECT_EQ(c, '?');
    EXPECT_EQ(optopt, 'a');
    EXPECT_EQ(optind, 2);

    c = getopt(COUNT_OF(test_argv), test_argv, "a:b");
    EXPECT_EQ(c, -1);
    EXPECT_EQ(optind, 2);
}

TEST_CASE(test38)
{
    const char* test_argv[] = {
        "dummy",
        "-o",
        "-x",
    };

    fputs("Situation: short option argument starting with a dash\n", stderr);

    optind = 0;
    opterr = 0;
    int c = getopt(COUNT_OF(test_argv), test_argv, "o:x");
    EXPECT_EQ(c, 'o');
    EXPECT(!strcmp(optarg, "-x"));
    EXPECT_EQ(optind, 3);

    c = getopt(COUNT_OF(test_argv), test_argv, "o:x");
    EXPECT_EQ(c, -1);
    EXPECT_EQ(optind, 3);
}

TEST_CASE(test39)
{
    const char* test_argv[] = {
        "dummy",
        "nonoption",
        "-a",
    };

    fputs("Situation: POSIXLY_CORRECT without '+' in optstring\n", stderr);

    g_Parser.PosixlyCorrect = true;
    optind = 0;
    opterr = 0;
    int c = getopt(COUNT_OF(test_argv), test_argv, "ab");
    EXPECT_EQ(c, -1);
    EXPECT_EQ(optind, 1);
    EXPECT(!strcmp(test_argv[1], "nonoption"));
    EXPECT(!strcmp(test_argv[2], "-a"));
    g_Parser.PosixlyCorrect = false;
}

TEST_CASE(test40)
{
    const option longopts[] = {
        {"foo", no_argument, NULL, 'f'},
        {}
    };

    const char* test_argv[] = {
        "dummy",
        "-aWfoo",
        "-bc",
    };

    fputs("Situation: -W for long options in the middle of a cluster\n", stderr);

    optind = 0;
    opterr = 0;
    int c = getopt_long(COUNT_OF(test_argv), test_argv, "aW;bc", longopts, NULL);
    EXPECT_EQ(c, 'a');
    EXPECT_EQ(optind, 1);

    c = getopt_long(COUNT_OF(test_argv), test_argv, "aW;bc", longopts, NULL);
    EXPECT_EQ(c, 'f');
    EXPECT_EQ(optind, 2);

    c = getopt_long(COUNT_OF(test_argv), test_argv, "aW;bc", longopts, NULL);
    EXPECT_EQ(c, 'b');
    EXPECT_EQ(optind, 2);

    c = getopt_long(COUNT_OF(test_argv), test_argv, "aW;bc", longopts, NULL);
    EXPECT_EQ(c, 'c');
    EXPECT_EQ(optind, 3);

    c = getopt_long(COUNT_OF(test_argv), test_argv, "aW;bc", longopts, NULL);
    EXPECT_EQ(c, -1);
}

TEST_CASE(test41)
{
    const option longopts[] = {
        {"foo", no_argument, NULL, 'f'},
        {"bar", required_argument, NULL, 'b'},
        {}
    };

    const char* test_argv[] = {
        "dummy",
        "-W",
        "foo",
        "-W",
        "bar",
        "value",
    };

    fputs("Situation: -W with the long option in a separate argument\n", stderr);

    optind = 0;
    opterr = 0;
    int c = getopt_long(COUNT_OF(test_argv), test_argv, "W;", longopts, NULL);
    EXPECT_EQ(c, 'f');
    EXPECT_EQ(optind, 3);

    c = getopt_long(COUNT_OF(test_argv), test_argv, "W;", longopts, NULL);
    EXPECT_EQ(c, 'b');
    EXPECT(!strcmp(optarg, "value"));
    EXPECT_EQ(optind, 6);

    c = getopt_long(COUNT_OF(test_argv), test_argv, "W;", longopts, NULL);
    EXPECT_EQ(c, -1);
}

TEST_CASE(test42)
{
    const char* test_argv[] = {
        "dummy",
        "-:",
        "-+",
    };

    fputs("Situation: optstring syntax characters used as options\n", stderr);

    optind = 0;
    opterr = 0;
    int c = getopt(COUNT_OF(test_argv), test_argv, "+a:");
    EXPECT_EQ(c, '?');
    EXPECT_EQ(optopt, ':');
    EXPECT_EQ(optind, 2);

    c = getopt(COUNT_OF(test_argv), test_argv, "+a:");
    EXPECT_EQ(c, '?');
    EXPECT_EQ(optopt, '+');
    EXPECT_EQ(optind, 3);

    c = getopt(COUNT_OF(test_argv), test_argv, "+a:");
    EXPECT_EQ(c, -1);
}

TEST_CASE(test43)
{
    const char* test_argv[] = {
        "dummy",
        "-a",
    };

    fputs("Situation: ':' after '+' in optstring\n", stderr);

    optind = 0;
    opterr = 0;
    int c = getopt(COUNT_OF(test_argv), test_argv, "+:a:");
    EXPECT_EQ(c, ':');
    EXPECT_EQ(optopt, 'a');
    EXPECT_EQ(optind, 2);

    optind = 0;
    c = getopt(COUNT_OF(test_argv), test_argv, "-:a:");
    EXPECT_EQ(c, ':');
    EXPECT_EQ(optopt, 'a');
    EXPECT_EQ(optind, 2);
}

TEST_CASE(test44)
{
    const option longopts[] = {
        {"foo", no_argument, NULL, 'f'},
        {}
    };

    const char* test_argv[] = {
        "dummy",
        "--foo=x",
    };

    fputs("Situation: argument passed to a long option that takes none, with ':' in optstring\n", stderr);

    optind = 0;
    opterr = 0;
    int c = getopt_long(COUNT_OF(test_argv), test_argv, ":a", longopts, NULL);
    EXPECT_EQ(c, '?');
    EXPECT_EQ(optopt, 'f');
    EXPECT_EQ(optind, 2);
}

TEST_CASE(test45)
{
    const option longopts[] = {
        {"add", no_argument, NULL, 'A'},
        {}
    };

    const char* test_argv[] = {
        "dummy",
        "-a",
        "-ad",
    };

    fputs("Situation: getopt_long_only with a single-character short option that prefixes a long option\n", stderr);

    optind = 0;
    opterr = 0;
    int c = getopt_long_only(COUNT_OF(test_argv), test_argv, "a", longopts, NULL);
    EXPECT_EQ(c, 'a');
    EXPECT_EQ(optind, 2);

    c = getopt_long_only(COUNT_OF(test_argv), test_argv, "a", longopts, NULL);
    EXPECT_EQ(c, 'A');
    EXPECT_EQ(optind, 3);
}

TEST_CASE(test46)
{
    const option longopts[] = {
        {"foo", no_argument, NULL, 'f'},
        {}
    };

    const char* test_argv[] = {
        "dummy",
        "-xab",
    };

    fputs("Situation: getopt_long_only with an unknown option that is neither long nor short\n", stderr);

    optind = 0;
    opterr = 0;
    int c = getopt_long_only(COUNT_OF(test_argv), test_argv, "ab", longopts, NULL);
    EXPECT_EQ(c, '?');
    EXPECT_EQ(optopt, 0);
    EXPECT_EQ(optind, 2);

    c = getopt_long_only(COUNT_OF(test_argv), test_argv, "ab", longopts, NULL);
    EXPECT_EQ(c, -1);
}

TEST_CASE(test47)
{
    const char* test_argv[] = {
        "dummy",
        "nonoption",
        "-ab",
    };

    fputs("Situation: optind while processing a cluster after a non-option\n", stderr);

    optind = 0;
    opterr = 0;
    int c = getopt(COUNT_OF(test_argv), test_argv, "ab");
    EXPECT_EQ(c, 'a');
    EXPECT_EQ(optind, 2);

    c = getopt(COUNT_OF(test_argv), test_argv, "ab");
    EXPECT_EQ(c, 'b');
    EXPECT_EQ(optind, 3);

    c = getopt(COUNT_OF(test_argv), test_argv, "ab");
    EXPECT_EQ(c, -1);
    EXPECT_EQ(optind, 2);
    EXPECT(!strcmp(test_argv[1], "-ab"));
    EXPECT(!strcmp(test_argv[2], "nonoption"));
}

TEST_CASE(test48)
{
    const option longopts[] = {
        {"foo", no_argument, NULL, 'f'},
        {}
    };

    const char* test_argv[] = {
        "dummy",
        "-z",
        "--bar",
    };

    fputs("Situation: optopt after an unknown long option\n", stderr);

    optind = 0;
    opterr = 0;
    int c = getopt_long(COUNT_OF(test_argv), test_argv, "a", longopts, NULL);
    EXPECT_EQ(c, '?');
    EXPECT_EQ(optopt, 'z');
    EXPECT_EQ(optind, 2);

    c = getopt_long(COUNT_OF(test_argv), test_argv, "a", longopts, NULL);
    EXPECT_EQ(c, '?');
    EXPECT_EQ(optopt, 0);
    EXPECT_EQ(optind, 3);
}

// The modern interface: the same parser over a Span, with typed results.
using Prism::OptionArgument;
using Prism::OptionError;
using Prism::OptionParser;
using Prism::ParsedOption;
using Prism::Span;
using Prism::StringView;

// The next option's code, by value: EXPECT_EQ binds its operands to
// references, which must not point into the temporary Optional.
static i32 NextCode(OptionParser& parser) { return parser.Next()->Code; }

TEST_CASE(modern_range_for_permutes_operands)
{
    const char* argv[] = {"prog", "in1", "-v", "--output=out", "in2",
                          "-vI", "dir", "--", "-x"};
    i32         verbose = 0, color = 0;
    const Prism::LongOption options[] = {
        {.Name = "output", .Argument = OptionArgument::eRequired, .Value = 'o'},
        {.Name = "color", .Flag = &color, .Value = 1},
    };
    OptionParser parser(Span<char*>(Mutable(argv), COUNT_OF(argv)), "vI:",
                        options);

    StringView   output, include;
    for (const ParsedOption& option : parser)
    {
        EXPECT(option.Error == OptionError::eNone);
        switch (option.Code)
        {
            case 'v': ++verbose; break;
            case 'o':
                EXPECT(option.IsLong());
                EXPECT(parser.LongOptionOf(option) == &options[0]);
                output = option.ArgumentView();
                break;
            case 'I': include = option.ArgumentView(); break;
            default: FAIL("unexpected option"); break;
        }
    }
    EXPECT_EQ(verbose, 2);
    EXPECT(output == "out");
    EXPECT(include == "dir");
    EXPECT_EQ(parser.Index(), 6);

    auto operands = parser.Operands();
    EXPECT_EQ(operands.Size(), 3u);
    EXPECT(StringView(operands[0]) == "in1");
    EXPECT(StringView(operands[1]) == "in2");
    EXPECT(StringView(operands[2]) == "-x");
}

TEST_CASE(modern_errors_are_typed)
{
    const char* argv[] = {"prog", "-q", "--outp", "--verbose=1", "-o",
                          "--out", "--o"};
    const Prism::LongOption options[] = {
        {.Name = "output", .Argument = OptionArgument::eRequired, .Value = 'o'},
        {.Name = "outer", .Value = 'O'},
        {.Name = "verbose", .Value = 'v'},
    };
    OptionParser parser(Span<char*>(Mutable(argv), COUNT_OF(argv)), ":o:",
                        options);

    auto         next = [&] { return *parser.Next(); };
    ParsedOption option = next();
    EXPECT(option.Error == OptionError::eUnknownOption);
    EXPECT_EQ(option.Code, '?');
    EXPECT_EQ(option.Offender, 'q');

    option = next(); // unique abbreviation of --output takes "--verbose=1"
    EXPECT(option.Error == OptionError::eNone);
    EXPECT_EQ(option.Code, 'o');
    EXPECT(option.ArgumentView() == "--verbose=1");

    option = next(); // -o takes "--out" as its argument
    EXPECT_EQ(option.Code, 'o');
    EXPECT(option.ArgumentView() == "--out");

    option = next();
    EXPECT(option.Error == OptionError::eAmbiguousOption);

    EXPECT(!parser.Next().HasValue());
}

TEST_CASE(modern_missing_and_unexpected_arguments)
{
    const char* argv[] = {"prog", "--verbose=1", "--output"};
    const Prism::LongOption options[] = {
        {.Name = "output", .Argument = OptionArgument::eRequired, .Value = 'o'},
        {.Name = "verbose", .Value = 'v'},
    };
    OptionParser parser(Span<char*>(Mutable(argv), COUNT_OF(argv)), ":",
                        options);

    ParsedOption option = *parser.Next();
    EXPECT(option.Error == OptionError::eUnexpectedArgument);
    EXPECT_EQ(option.Offender, 'v');
    option = *parser.Next();
    EXPECT(option.Error == OptionError::eMissingArgument);
    EXPECT_EQ(option.Code, ':');
    EXPECT_EQ(option.Offender, 'o');
}

TEST_CASE(modern_short_style_and_return_in_order)
{
    const char* argv[] = {"prog", "a", "-xb", "-yz", "--long"};
    OptionParser parser(Span<char*>(Mutable(argv), COUNT_OF(argv)), "-xby::");

    ParsedOption option = *parser.Next();
    EXPECT(option.IsOperand());
    EXPECT(option.ArgumentView() == "a");
    EXPECT_EQ(NextCode(parser), 'x');
    EXPECT_EQ(NextCode(parser), 'b');
    option = *parser.Next();
    EXPECT_EQ(option.Code, 'y');
    EXPECT(option.ArgumentView() == "z");
    // getopt() without long options sees "--long" as the option '-'.
    option = *parser.Next();
    EXPECT(option.Error == OptionError::eUnknownOption);
    EXPECT_EQ(option.Offender, '-');

    parser.Reset();
    EXPECT(parser.Next()->IsOperand());
}

TEST_CASE(modern_long_only_and_error_messages)
{
    static StringView s_Message;
    const char*       argv[] = {"prog", "-verbose", "-bogus"};
    const Prism::LongOption options[] = {{.Name = "verbose", .Value = 'v'}};
    OptionParser parser(Span<char*>(Mutable(argv), COUNT_OF(argv)), "",
                        options, OptionParser::Style::eLongOnly);
    parser.SetErrorHandler([](StringView program, StringView message)
                           {
                               EXPECT(program == "prog");
                               s_Message = message;
                           });

    EXPECT_EQ(NextCode(parser), 'v');
    EXPECT(parser.Next()->Error == OptionError::eUnknownOption);
    // The message lives in a buffer on the parser's stack: compare its size.
    EXPECT_EQ(s_Message.Size(), StringView("unrecognized option '-bogus'").Size());
    EXPECT(!parser.Next());
}
