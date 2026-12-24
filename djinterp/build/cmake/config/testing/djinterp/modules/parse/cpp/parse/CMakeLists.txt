# djinterp/parse - parse.hpp's test leaf
#
#   A header-only suite. The runner (main(), here in the config tree) links
# with the section units parse_tests_*.cpp, in tests/, which define the
# djinterp::testing predicates; the suite header is included by both, in its
# two DTEST_SPEC_MODE faces.
#
#   INCLUDES adds two directories to the inc/ root the helper supplies: the
# suite's, for the bare "parse_tests.hpp" the runner and the units include,
# and parse's C++ headers, though the units now reach parse.hpp by a path
# relative to themselves. The suite header's test_defaults.hpp resolves
# through the inc/ root.
#
#   djinterp_add_test_executable links djinterp_c_runtime, defines
# D_TESTING=1, builds C++20 and C17, sets the output directory, and
# registers the executable with CTest; parse's test subtree adds this leaf.
# Run it with
#     ctest -R parse_tests
#
# path: /build/cmake/config/testing/djinterp/modules/parse/cpp/parse/CMakeLists.txt

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/parse/cpp")

# The section TUs, globbed from tests/.  The _main.cpp filter drops any stale
# tests/...\_main.cpp so a scratch main() can never collide with the runner's
# at link.  The glob keys on the parse_tests_ stem, which is disjoint from any
# sibling suite's stem in the same directory.
file(GLOB _sources CONFIGURE_DEPENDS "${_tests_dir}/parse_tests_*.cpp")
list(FILTER _sources EXCLUDE REGEX "_main\\.cpp$")

djinterp_add_test_executable(parse_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/parse_tests_runner.cpp"
        ${_sources}
    INCLUDES
        "${DJINTERP_INC_ROOT}/djinterp/modules/parse/cpp"      # parse's C++ headers
        "${_tests_dir}")                           # bare suite-header include
