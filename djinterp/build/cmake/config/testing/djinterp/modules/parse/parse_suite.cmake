#*******************************************************************************
# djinterp [parse]                                             parse_suite.cmake
#
# djinterp_parse_suite(<test> <target>): what djinterp_add_test_executable
# gives its suites, for parse's leaves, which build theirs in plain CMake so
# that each also stands alone.
#   In the tree's build the test takes the label of each module of its
# folder's chain, outermost first (parse, then parse.expr where parse.expr
# is declared), so that `ctest -L '^parse$'` runs all of parse, and its
# target joins each module's test target, djinterp_tests_<module>. Standing
# alone, there is no chain to read, and it does nothing.
#
#
# path:      /build/cmake/config/testing/djinterp/modules/parse/parse_suite.cmake
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
#                                                            revised: 2026.12.04
#*******************************************************************************

function(djinterp_parse_suite _test _target)
    if(NOT COMMAND djinterp_module_chain)
        return()
    endif()

    djinterp_module_chain(_chain "${CMAKE_CURRENT_SOURCE_DIR}")
    if(NOT _chain)
        return()
    endif()

    set_tests_properties(${_test} PROPERTIES LABELS "${_chain}")
    foreach(_module IN LISTS _chain)
        set_property(GLOBAL APPEND PROPERTY DJINTERP_TEST_MODULES ${_module})
        set_property(GLOBAL APPEND PROPERTY
                     "DJINTERP_TEST_MODULE_${_module}" ${_target})
    endforeach()
endfunction()
