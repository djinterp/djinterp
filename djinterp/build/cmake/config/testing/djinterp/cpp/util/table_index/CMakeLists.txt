#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for cpp/util/table_index.hpp, header-only: the runner in this
# directory and the suite in the tests tree, over DTest's C face, from
# djinterp_c_test.
#
#
# path:      /build/cmake/config/testing/djinterp/cpp/util/table_index/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
#                                                            revised: 2027.01.01
#*******************************************************************************

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/util/table_index")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/table_index_tests_*.cpp")

# at the header's floor and at C++20: the level asked, not the C++20 every
# target is given
foreach(_level 17 20)
    set(_target table_index_tests_cxx${_level})

    djinterp_add_test_executable(${_target}
        SOURCES
            "${CMAKE_CURRENT_SOURCE_DIR}/table_index_tests_runner.cpp"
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
