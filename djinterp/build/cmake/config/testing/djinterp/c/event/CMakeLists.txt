# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/event/CMakeLists.txt
#
#   Test leaf for c/event's core and its djin, ten CTest tests:
#     - c_event_core_tests: t_event_core.c, the conformance harness for the
#       five event_*_common.h headers - the monoid laws, the table's word
#       order, the mask, merge, dispatch and its snapshot rule, run, the
#       fused word and the queue. A standalone program that exits 0 only
#       when every check passes; it links the five common units.
#     - c_event_core_arena_order_tests: the same harness and units built with
#       D_CFG_EVENT_TABLE_ORDERED_ITERATION at 0, a table walked as its
#       entries lie, and with D_CFG_EVENT_ITERATION_DMACRO at 0, events
#       declared by event's own expander.
#     - c_event_core_own_hash_tests: the same harness and units built with a
#       hash of the harness's own for the keys (D_CFG_EVENT_KEY_HASH), from
#       a basis of its own, and with events named by their handles
#       (D_CFG_EVENT_NAME_FROM_TYPE).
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
#     - c_event_options_tests: event's djin and event.key_check, in DTest's C
#       face, with its runner in this directory; it links event_options.c
#       and option_env's units, and its build compares keys always
#       (D_CFG_EVENT_KEY_CHECK 2).
#     - c_event_options_unbuilt_tests: the same suite and units built with
#       the comparison left out (0), where the setting cannot be true.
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

djinterp_add_test_executable(c_event_core_own_hash_tests
    SOURCES
        "${_tests_dir}/t_event_core.c"
        ${_event_units}
    DEFINES   D_CFG_EVENT_KEY_HASH=d_tests_event_key_hash
              D_CFG_EVENT_KEY_BASIS=5381u
              D_CFG_EVENT_NAME_FROM_TYPE=1)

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

set(_options_units
    "${_c}/event/event_options.c"
    "${_c}/option/option_env.c"
    "${_c}/option/option_env_registry.c"
    "${_c}/option/option_set_common.c"
    "${_c}/option/option_common.c"
    "${_dtest}")

djinterp_add_test_executable(c_event_options_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/event_options_tests_runner.c"
        "${_tests_dir}/event_options_tests.c"
        ${_options_units}
    INCLUDES  "${_tests_dir}"
    DEFINES   D_CFG_EVENT_KEY_CHECK=2)

djinterp_add_test_executable(c_event_options_unbuilt_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/event_options_tests_runner.c"
        "${_tests_dir}/event_options_tests.c"
        ${_options_units}
    INCLUDES  "${_tests_dir}"
    DEFINES   D_CFG_EVENT_KEY_CHECK=0)
