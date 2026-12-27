# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/container/graph/CMakeLists.txt
#
#   Test leaf for cpp/container/graph - graph.hpp, graph_traverse.hpp,
# graph_algo.hpp and graph_path.hpp, all header-only, and graph_layout.hpp, a
# face over the C layouts, whose sources are listed with it - in DTest's C
# face, so that it runs below C++17: the runner in this directory and the
# section translation units globbed from the tests tree, built twice, at
# C++98, the graph's floor, and at C++20, as cpp_graph_tests_cxx98 and _cxx20.
# MSVC has no C++98 mode, so there the C++98 program is not made.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.09
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/container/graph")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/graph_tests_*.cpp")

# the C layouts, their graph and their arena
set(_c_dir "${DJINTERP_SRC_ROOT}/djinterp/c")
file(GLOB _layouts CONFIGURE_DEPENDS
    "${_c_dir}/container/graph/graph_layout*.c")
list(APPEND _layouts
    "${_c_dir}/container/graph/graph.c"
    "${_c_dir}/memory/arena.c"
    "${_c_dir}/memory/mem_common.c"
    "${_c_dir}/memory/mem_source.c")

set(_levels 20)
if (NOT MSVC)
    list(INSERT _levels 0 98)
endif()

foreach(_level IN LISTS _levels)
    set(_t cpp_graph_tests_cxx${_level})

    djinterp_add_test_executable(${_t}
        SOURCES
            "${CMAKE_CURRENT_SOURCE_DIR}/graph_tests_runner.cpp"
            ${_sections}
            ${_layouts}
        LIBRARIES
            djinterp_c_test
        INCLUDES
            "${_tests_dir}")

    # the level asked, not the C++20 every target is given: C++98 drops
    # it, and without extensions is the framework's strict ISO mode
    set_target_properties(${_t} PROPERTIES
        CXX_STANDARD          ${_level}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS        OFF)

    if (_level EQUAL 98)
        set_property(TARGET ${_t} PROPERTY COMPILE_FEATURES c_std_17)
        target_compile_definitions(${_t} PRIVATE
            $<$<COMPILE_LANGUAGE:CXX>:D_CFG_ENV_ISO_STRICT=1>)
    endif()
endforeach()
