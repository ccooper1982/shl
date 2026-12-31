project(
  'shl',
  ['c', 'cpp'],
  version: '0.2.0',
  default_options: [
    'cpp_std=c++23',
    'warning_level=3'
  ],
)

add_project_arguments(
  '-Werror=return-local-addr',
  '-Wimplicit-fallthrough',
  language: 'cpp',
)

portable_release = get_option('portable_release')

tree_sitter = dependency('tree-sitter', static: portable_release)
fmt = dependency('fmt', static: portable_release)
gtest = dependency('gtest')
gtest_main = dependency('gtest_main')

shl_sources = files(
  'src/exec/array.cpp',
  'src/exec/core.cpp',
  'src/exec/proc.cpp',
  'src/exec/executor.cpp',
  'src/exec/file.cpp',
  'src/exec/string.cpp',
  'src/main.cpp',
  'src/parser.cpp',
  'src/semantics.cpp',
  'src/symbol_table.cpp',
  'grammar/src/parser.c',
)

include_dirs = include_directories('grammar/src','include')

shl_link_args = []

if portable_release and host_machine.system() == 'linux'
  shl_link_args += [
    '-static-libstdc++',
    '-static-libgcc',
  ]
endif

shl_exec = executable('shl', shl_sources,
  include_directories: include_dirs,
  dependencies: [tree_sitter, fmt],
  link_args: shl_link_args,
  install: false
)

shl_tests = executable(
  'shl_tests',
  files('tests/ast.cpp',
        'tests/parser.cpp',
        'tests/semantics.cpp',
        'tests/symbol_table.cpp',
        'tests/execute_stack.cpp',
        'src/parser.cpp',
        'src/semantics.cpp',
        'src/symbol_table.cpp',
        'src/exec/array.cpp',
        'src/exec/core.cpp',
        'src/exec/proc.cpp',
        'src/exec/executor.cpp',
        'src/exec/file.cpp',
        'src/exec/string.cpp',
        'grammar/src/parser.c'
  ),
  include_directories: include_dirs,
  dependencies: [tree_sitter, fmt, gtest, gtest_main],
  cpp_args: ['-DCPY_UNIT_TESTS'],
)


# this is for the self test, which runs `shl tests/scripts/self_test.shl`
test('shl tests', shl_tests, workdir: meson.project_source_root())

self_test_env = environment()
self_test_env.set('SHL_TEST_SCRIPTS', meson.project_source_root() / 'tests/scripts')
self_test_env.set('SHL_TEST_EXE', shl_exec.full_path())
self_test_env.set('SHL_TEST_TMP', meson.project_build_root() / 'tmp')

test(
  'shl-self-test',
  shl_exec,
  args: [meson.project_source_root() / 'tests/scripts/self_test.shl'],
  env: self_test_env
)
