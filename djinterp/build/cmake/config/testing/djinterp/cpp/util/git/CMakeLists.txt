#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for cpp/util/git.hpp: the runner in this directory and the suite in
# the tests tree, over c/filesys's pipes and files, from djinterp_c_core, and
# DTest's C face, from djinterp_c_test. git_tests_command.cpp includes git.cpp
# whole, so the leaf links no other copy of it.
#
#
# path:      /build/cmake/config/testing/djinterp/cpp/util/git/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
#                                                            revised: 2026.12.28
#*******************************************************************************

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/util/git")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/git_tests_*.cpp")

# at DTest's C face's floor and at C++20: the level asked, not the C++20 every
# target is given
foreach(_level 14 20)
    set(_target git_tests_cxx${_level})

    djinterp_add_test_executable(${_target}
        SOURCES
            "${CMAKE_CURRENT_SOURCE_DIR}/git_tests_runner.cpp"
            ${_sections}
        LIBRARIES
            djinterp_c_core
            djinterp_c_test
        INCLUDES
            "${_tests_dir}")

    set_target_properties(${_target} PROPERTIES
        CXX_STANDARD          ${_level}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS        OFF)
endforeach()
