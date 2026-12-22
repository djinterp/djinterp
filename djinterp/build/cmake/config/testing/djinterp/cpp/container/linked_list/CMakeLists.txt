# container/list/linked/linked_list.hpp unit test suite - leaf recipe
# (header-only module, no src/).
#
#   One executable for DLinkedList: its 47 public members over every shape.
# The section TUs follow the "linked_list_tests_<section>.cpp" convention, so
# a prefix-scoped glob picks them up and never djinterp-list-tests.cpp beside
# them; the runner beside this file owns main().

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/container/list")

file(GLOB _sources CONFIGURE_DEPENDS
    "${_tests_dir}/linked_list_tests_*.cpp")
list(FILTER _sources EXCLUDE REGEX "_main\\.cpp$")

djinterp_add_test_executable(linked_list_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/linked_list_tests_runner.cpp"
        ${_sources}
    INCLUDES
        "${_tests_dir}")            # suite header
