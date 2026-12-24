#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the class templates made whole: every member of each, in one
# program. The db and net modules' templates call what is over their vendors'
# libraries, which a configuration may not have, so that those are compiled with
# the program and not linked into it.
#
# path:      /build/cmake/config/testing/djinterp/cpp/instantiations/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************

set(_tests "${DJINTERP_TESTS_ROOT}/djinterp/cpp/instantiations")

file(GLOB _sources CONFIGURE_DEPENDS "${_tests}/instantiations_tests*.cpp")
set(_services "${_tests}/instantiations_tests_services.cpp")
list(REMOVE_ITEM _sources "${_services}")

djinterp_add_test_executable(instantiations_tests
    SOURCES
        ${_sources}
    LIBRARIES
        djinterp_c_desc
        djinterp_c_interp
        djinterp_c_test_sync
        djinterp_cpp)

add_library(djinterp_instantiations_services OBJECT "${_services}")
djinterp_library_includes(djinterp_instantiations_services)
target_compile_features(djinterp_instantiations_services PRIVATE cxx_std_20)
target_compile_definitions(djinterp_instantiations_services PRIVATE D_TESTING=1)
set_target_properties(djinterp_instantiations_services PROPERTIES
    FOLDER "djinterp/testing")
add_dependencies(instantiations_tests djinterp_instantiations_services)
