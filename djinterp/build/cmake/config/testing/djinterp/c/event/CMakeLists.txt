# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/event/CMakeLists.txt
#
#   Test leaf for c/event's core, a CTest test:
#     - c_event_core_tests: t_event_core.c, the conformance harness for the
#       five event_*_common.h headers - the monoid laws, the table's word
#       order, the mask, merge, dispatch and its snapshot rule, run, the
#       fused word and the queue. A standalone program that exits 0 only
#       when every check passes; it links the five common units.
#
#
# path:      /build/cmake/config/testing/djinterp/c/event/CMakeLists.txt
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/event")
set(_c         "${DJINTERP_SRC_ROOT}/djinterp/c")

djinterp_add_test_executable(c_event_core_tests
    SOURCES
        "${_tests_dir}/t_event_core.c"
        "${_c}/event/event_common.c"
        "${_c}/event/event_handler_common.c"
        "${_c}/event/event_table_common.c"
        "${_c}/event/event_registry_common.c"
        "${_c}/event/event_dispatcher_common.c")
