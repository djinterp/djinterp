#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the knobs of event's C++ face, in DTest's C face: one source,
# built as the knobs stand (event_knobs_tests) and once with each at 0:
# D_CFG_EVENT_HANDLER_ALLOW_VOID (event_knobs_no_void_tests),
# D_CFG_EVENT_USE_CONCEPTS (event_knobs_no_concepts_tests) and
# D_CFG_EVENT_TRAIT_DETECTORS (event_knobs_no_detectors_tests).
#
# path:      /build/cmake/config/testing/djinterp/cpp/event/event_knobs/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
#                                                            revised: 2026.12.28
#*******************************************************************************

set(_event_knobs_tests "event_knobs_tests"
                       "event_knobs_no_void_tests"
                       "event_knobs_no_concepts_tests"
                       "event_knobs_no_detectors_tests")
set(_event_knobs       ""
                       "D_CFG_EVENT_HANDLER_ALLOW_VOID=0"
                       "D_CFG_EVENT_USE_CONCEPTS=0"
                       "D_CFG_EVENT_TRAIT_DETECTORS=0")

foreach(_t _knob IN ZIP_LISTS _event_knobs_tests _event_knobs)
    djinterp_add_test_executable(${_t}
        SOURCES
            "${DJINTERP_TESTS_ROOT}/djinterp/cpp/event/event_knobs_tests.cpp"
        LIBRARIES
            djinterp_c_core
            djinterp_c_test
        DEFINES
            ${_knob})
endforeach()
