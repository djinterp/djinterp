# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/option/option_record/CMakeLists.txt
#
#   Leaf build for the option_record.hpp suite: the exe option_record_tests,
# from this directory's runner and the suite's sections, which live in the
# shared tests directory tests/djinterp/cpp/option/ and are chosen by the glob
# below. option_tests_all, in the directory above, runs the sections too.
#
#
# path:      /build/cmake/config/testing/djinterp/cpp/option/option_record/CMakeLists.txt
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
#                                                            revised: 2026.12.29
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/option")

file(GLOB _sections CONFIGURE_DEPENDS
    "${_tests_dir}/option_record_tests_*.cpp")

djinterp_add_test_executable(option_record_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/option_record_tests_runner.cpp"
        ${_sections}
    INCLUDES
        "${_tests_dir}")
