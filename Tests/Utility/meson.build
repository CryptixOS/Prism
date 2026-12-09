#*
#* Created by v1tr10l7 on 08.08.2025.
#* Copyright (c) 2024-2025, Szymon Zemke <v1tr10l7@proton.me>
#*
#* SPDX-License-Identifier: GPL-2.0-or-later
#*/

utility_tests = [
  'Atomic',
  'AtomicBuiltins',
  'Delegate',
  'Enum',
  'Mutex',
  'OptionParser',
  'Path',
  'Reflect',
  'SimdIntrinsics',
  'Variant',
]

foreach name : utility_tests
  test = executable(
    name, files(name / 'main.cpp'),
    cpp_args: cpp_args, link_args: link_args,
    include_directories: incs, dependencies: test_deps
  )
  test(name, test, suite: 'Utility')
endforeach

