# container/map/enum_map.hpp unit test suite - leaf recipe (header-only
# module, no src/).
#
#   One executable for enum_map.hpp: its construction, insertion, lookup and
# erasure.  The section TUs follow the "enum_map_tests_<section>.cpp"
# convention, so a prefix-scoped glob picks them up and never the retired
# djinterp-map-tests.cpp beside them; the runner beside this file owns main().

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/container/map")

file(GLOB _sources CONFIGURE_DEPENDS
    "${_tests_dir}/enum_map_tests_*.cpp")
list(FILTER _sources EXCLUDE REGEX "_main\\.cpp$")

djinterp_add_test_executable(enum_map_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/enum_map_tests_runner.cpp"
        ${_sources}
    INCLUDES
        "${_tests_dir}")            # suite header
