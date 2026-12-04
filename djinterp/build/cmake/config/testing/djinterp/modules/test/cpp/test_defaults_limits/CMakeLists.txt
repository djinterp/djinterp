# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/cpp/test_defaults_limits/CMakeLists.txt
#
#   Test leaf for the time limits of the C++ face's runs that a build opts
# into: the watchdog (D_CFG_TEST_TIMEOUT_WATCHDOG) and isolation
# (D_CFG_TEST_ISOLATE), which this leaf sets. Isolation needs fork, so the
# leaf is built where there is POSIX. The runner in this directory, the
# section translation units globbed from the tests tree, and the watchdog's
# thread (dmutex.c), which the C face's library does not carry.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.03
# =============================================================================

if(WIN32)
    return()
endif()

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/cpp")

file(GLOB _sources CONFIGURE_DEPENDS
     "${_tests_dir}/test_defaults_limits_tests_*.cpp")

djinterp_add_test_executable(test_defaults_limits_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_defaults_limits_tests_runner.cpp"
        ${_sources}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/sync/dmutex.c"
    DEFINES
        D_CFG_TEST_TIMEOUT_WATCHDOG=1
        D_CFG_TEST_ISOLATE=1
    INCLUDES
        "${DJINTERP_INC_ROOT}/djinterp/modules/test/cpp"
        "${DJINTERP_INC_ROOT}/djinterp/modules/test/cpp/output"
        "${_tests_dir}")

find_package(Threads REQUIRED)
target_link_libraries(test_defaults_limits_tests PRIVATE Threads::Threads)
