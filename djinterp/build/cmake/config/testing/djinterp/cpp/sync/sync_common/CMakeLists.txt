# ============================================================================
# djinterp/cpp/sync - test leaf: sync_common.hpp
#   Builds the `sync_common_tests` executable for inc/djinterp/cpp/sync/sync_common.hpp.
# Its runner and sections live in tests/djinterp/cpp/sync. It links the
# platform's thread library, for the sections that start threads, and
# djinterp_c_sync, for the C locks and atomics the sync headers sit on.
# ============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/sync")

file(GLOB _sources CONFIGURE_DEPENDS "${_tests_dir}/sync_common_tests_*.cpp")
list(FILTER _sources EXCLUDE REGEX "_main\\.cpp$")

find_package(Threads REQUIRED)

djinterp_add_test_executable(sync_common_tests
    SOURCES
        ${_sources}
    INCLUDES
        "${DJINTERP_INC_ROOT}/djinterp/cpp/sync"
        "${_tests_dir}"
    LIBRARIES
        djinterp_c_sync
        Threads::Threads)
