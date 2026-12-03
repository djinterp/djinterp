# =============================================================================
# testing/djinterp/cpp/functional/semigroup/
#   LEAF (AGENTS-cmake R1) — GENERATED to match the established option/event
# leaf pattern.  Builds semigroup_tests from the runner in this directory plus the
# section TUs globbed from the shared tests dir below.  If this suite's section
# TUs actually live in a per-suite subdirectory (not the shared djinterp/cpp/functional
# dir), adjust _tests_dir to match; the target/aggregation wiring is unaffected.
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/functional")

file(GLOB _sources CONFIGURE_DEPENDS "${_tests_dir}/semigroup_tests_*.cpp")
list(FILTER _sources EXCLUDE REGEX "_main\\.cpp$")

djinterp_add_test_executable(semigroup_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/semigroup_tests_runner.cpp"
        ${_sources}
        # the C kernel, for the parity section
        "${DJINTERP_SRC_ROOT}/djinterp/c/functional/semigroup.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/functional/monoid.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/functional/reducer.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/functional/producer.c"
    INCLUDES
        "${DJINTERP_INC_ROOT}/djinterp/cpp/functional"
        "${_tests_dir}")
