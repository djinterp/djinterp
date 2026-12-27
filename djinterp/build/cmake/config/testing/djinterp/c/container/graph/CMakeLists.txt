# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/container/graph/CMakeLists.txt
#
#   Test leaf for c/container/graph - graph.h, graph_traverse.h, graph_algo.h
# and graph_path.h - in the C spec form: the runner in this directory, the
# section translation units globbed from the tests tree, and the four sources
# under test, which need libc alone. DTest's C face comes from
# djinterp_c_test.
#   graph_layout.h has a suite of its own beside it. Its sources take their
# working memory from the arena, whose sources are listed with them.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.09
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/container/graph")
set(_graph_dir "${DJINTERP_SRC_ROOT}/djinterp/c/container/graph")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/graph_tests_*.c")

djinterp_add_test_executable(c_graph_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/graph_tests_runner.c"
        ${_sections}
        "${_graph_dir}/graph.c"
        "${_graph_dir}/graph_traverse.c"
        "${_graph_dir}/graph_algo.c"
        "${_graph_dir}/graph_path.c"
    LIBRARIES
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")

file(GLOB _layout_sections CONFIGURE_DEPENDS
    "${_tests_dir}/graph_layout_tests_*.c")

set(_memory_dir "${DJINTERP_SRC_ROOT}/djinterp/c/memory")

djinterp_add_test_executable(c_graph_layout_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/graph_layout_tests_runner.c"
        ${_layout_sections}
        "${_graph_dir}/graph.c"
        "${_graph_dir}/graph_layout.c"
        "${_graph_dir}/graph_layout_turn.c"
        "${_graph_dir}/graph_layout_rank.c"
        "${_graph_dir}/graph_layout_order.c"
        "${_graph_dir}/graph_layout_layered.c"
        "${_graph_dir}/graph_layout_tree.c"
        "${_graph_dir}/graph_layout_spring.c"
        "${_memory_dir}/arena.c"
        "${_memory_dir}/mem_common.c"
        "${_memory_dir}/mem_source.c"
    LIBRARIES
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
