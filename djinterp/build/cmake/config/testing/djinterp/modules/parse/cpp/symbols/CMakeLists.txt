# djinterp/parse - the parse context's, symbol sink's and cross reference's
# test leaf
#
#   A header-only suite. The runner (main(), here in the config tree) links
# with the section units symbols_tests_*.cpp, in tests/, which define the
# djinterp::testing predicates; the suite header is included by both, in its
# two DTEST_SPEC_MODE faces. Every include in them is a path relative to its
# file, so the leaf adds no include directory.
#
#   djinterp_add_test_executable links djinterp_c_runtime, defines
# D_TESTING=1, builds C++20 and C17, sets the output directory, and
# registers the executable with CTest. Run it with
#     ctest -R parse_symbols_tests
#
# path: /build/cmake/config/testing/djinterp/modules/parse/cpp/symbols/CMakeLists.txt

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/parse/cpp/symbols")

# the section units, a scratch main() left beside them dropped
file(GLOB _sources CONFIGURE_DEPENDS "${_tests_dir}/symbols_tests_*.cpp")
list(FILTER _sources EXCLUDE REGEX "_main\\.cpp$")

djinterp_add_test_executable(parse_symbols_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/symbols_tests_runner.cpp"
        ${_sources})
