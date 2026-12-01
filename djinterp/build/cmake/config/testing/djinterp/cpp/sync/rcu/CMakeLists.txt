# ============================================================================
# djinterp/cpp/sync - test leaf: rcu.hpp
#
#   Builds the `rcu_tests` executable for inc/djinterp/cpp/sync/rcu.hpp, which
# is header-only. Its runner and sections live in tests/djinterp/cpp/sync.
# The concurrency and per-thread sections start threads, so the executable
# links the platform's thread library.
# ============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/sync")

file(GLOB _sources CONFIGURE_DEPENDS "${_tests_dir}/rcu_tests_*.cpp")
list(FILTER _sources EXCLUDE REGEX "_main\\.cpp$")

find_package(Threads REQUIRED)

djinterp_add_test_executable(rcu_tests
    SOURCES
        ${_sources}
    INCLUDES
        "${DJINTERP_INC_ROOT}/djinterp/cpp/sync"
        "${_tests_dir}"
    LIBRARIES
        Threads::Threads)
