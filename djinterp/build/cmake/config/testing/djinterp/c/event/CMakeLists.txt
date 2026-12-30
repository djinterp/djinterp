# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/event/CMakeLists.txt
#
#   Test leaf for c/event's core, seven CTest tests:
#     - c_event_core_tests: t_event_core.c, the conformance harness for the
#       five event_*_common.h headers - the monoid laws, the table's word
#       order, the mask, merge, dispatch and its snapshot rule, run, the
#       fused word and the queue. A standalone program that exits 0 only
#       when every check passes; it links the five common units.
#     - c_event_core_arena_order_tests: the same harness and units built with
#       D_CFG_EVENT_TABLE_ORDERED_ITERATION at 0, a table walked as its
#       entries lie, and with D_CFG_EVENT_ITERATION_DMACRO at 0, events
#       declared by event's own expander.
#     - c_event_dispatcher_contracts_tests: each function of
#       event_dispatcher_common.h held to its header, the queue's and the
#       facade's, in DTest's C face (modules/test/c/test_suite.h), with its
#       runner in this directory and the same five units.
#     - c_event_dispatcher_drop_oldest_tests: the same suite and units built
#       with D_CFG_EVENT_QUEUE_OVERFLOW at 1, drop-oldest, where enqueue's
#       contract differs.
#     - c_event_table_contracts_tests: each function of
#       event_table_common.h held to its header, in DTest's C face, with
#       its runner in this directory and the same five units.
#     - c_event_table_arena_order_tests: the same suite and units built with
#       D_CFG_EVENT_TABLE_ORDERED_ITERATION at 0.
#     - c_event_registry_contracts_tests: the same for
#       event_registry_common.h.
#
#
# path:      /build/cmake/config/testing/djinterp/c/event/CMakeLists.txt
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.28
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/event")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")
set(_c         "${DJINTERP_SRC_ROOT}/djinterp/c")

set(_event_units
    "${_c}/event/event_common.c"
    "${_c}/event/event_handler_common.c"
    "${_c}/event/event_table_common.c"
    "${_c}/event/event_registry_common.c"
    "${_c}/event/event_dispatcher_common.c")

djinterp_add_test_executable(c_event_core_tests
    SOURCES
        "${_tests_dir}/t_event_core.c"
        ${_event_units})

djinterp_add_test_executable(c_event_core_arena_order_tests
    SOURCES
        "${_tests_dir}/t_event_core.c"
        ${_event_units}
    DEFINES   D_CFG_EVENT_TABLE_ORDERED_ITERATION=0
              D_CFG_EVENT_ITERATION_DMACRO=0)

djinterp_add_test_executable(c_event_dispatcher_contracts_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/event_dispatcher_contracts_tests_runner.c"
        "${_tests_dir}/event_dispatcher_contracts_tests.c"
        ${_event_units}
        "${_dtest}"
    INCLUDES  "${_tests_dir}")

djinterp_add_test_executable(c_event_dispatcher_drop_oldest_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/event_dispatcher_contracts_tests_runner.c"
        "${_tests_dir}/event_dispatcher_contracts_tests.c"
        ${_event_units}
        "${_dtest}"
    INCLUDES  "${_tests_dir}"
    DEFINES   D_CFG_EVENT_QUEUE_OVERFLOW=1)

djinterp_add_test_executable(c_event_table_contracts_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/event_table_contracts_tests_runner.c"
        "${_tests_dir}/event_table_contracts_tests.c"
        ${_event_units}
        "${_dtest}"
    INCLUDES  "${_tests_dir}")

djinterp_add_test_executable(c_event_table_arena_order_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/event_table_contracts_tests_runner.c"
        "${_tests_dir}/event_table_contracts_tests.c"
        ${_event_units}
        "${_dtest}"
    INCLUDES  "${_tests_dir}"
    DEFINES   D_CFG_EVENT_TABLE_ORDERED_ITERATION=0)

djinterp_add_test_executable(c_event_registry_contracts_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/event_registry_contracts_tests_runner.c"
        "${_tests_dir}/event_registry_contracts_tests.c"
        ${_event_units}
        "${_dtest}"
    INCLUDES  "${_tests_dir}")
