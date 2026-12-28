# =============================================================================
# djinterp - build/cmake/djinterp/test_sources.cmake
#
#   DTest's C face, the one list of its units and of what they call:
#   DJINTERP_C_TEST_SOURCES: the face, test_suite.c; its event alphabet,
# test_event.c; and the shared test node and its rows, test_object.c and
# test_metadata.c, which test_object.h and test_metadata.h declare: the
# units test.cmake makes djinterp_c_test from.
#   DJINTERP_C_TEST_REACHED_SOURCES: the runtime's units the face calls that
# the runtime's portable forms do not hold: the stream it writes its report
# to (ostream.c, ostream_format.c and the memory sources beneath them, and
# float_text.c, which ostream_format.c asks for the locale's point), the
# timer that times a test, dio.c, which measures a format, and text's UTF-8
# codec, utf.c, with the sinks it writes through, sink_common.c.
#   With the forms' list (runtime_forms_sources.cmake) and filesys's
# (filesys_sources.cmake), that is all the face calls in a build that sets
# none of its knobs. A build that links djinterp_c_test needs none of them.
# A build that compiles the face itself, as the command-line kit's leaf and
# script, the interpreter skeleton's leaf and the djinterp program's
# describer suite do, compiles both lists here, and takes the forms and
# filesys from the tree's libraries where the tree's build has made them,
# or else from their lists. A unit the face begins to call goes in the
# second list, and every such build has it. A knob that asks for more, as
# D_CFG_TEST_MACHINE asks for the option core and the counters, is the
# build's that sets it to add.
#   DJINTERP_SRC_ROOT, the tree's src/, is the tree's build's; standing alone
# the lists are read from the src/ of the tree this file is in. It sets the
# lists and nothing else, each time it is included.
# =============================================================================

if(DJINTERP_SRC_ROOT)
    set(_djinterp_test_src "${DJINTERP_SRC_ROOT}")
else()
    get_filename_component(_djinterp_test_src
                           "${CMAKE_CURRENT_LIST_DIR}/../../../src"
                           ABSOLUTE)
endif()

set(DJINTERP_C_TEST_SOURCES
    "${_djinterp_test_src}/djinterp/modules/test/c/test_suite.c"
    "${_djinterp_test_src}/djinterp/modules/test/c/test_event.c"
    "${_djinterp_test_src}/djinterp/modules/test/c/test_object.c"
    "${_djinterp_test_src}/djinterp/modules/test/c/test_metadata.c")

set(DJINTERP_C_TEST_REACHED_SOURCES
    "${_djinterp_test_src}/djinterp/c/util/ostream/ostream.c"
    "${_djinterp_test_src}/djinterp/c/text/ostream_format.c"
    "${_djinterp_test_src}/djinterp/c/memory/mem_source.c"
    "${_djinterp_test_src}/djinterp/c/memory/mem_common.c"
    "${_djinterp_test_src}/djinterp/c/util/timer/timer.c"
    "${_djinterp_test_src}/djinterp/c/text/float_text.c"
    "${_djinterp_test_src}/djinterp/c/dio.c"
    "${_djinterp_test_src}/djinterp/c/text/unicode/utf.c"
    "${_djinterp_test_src}/djinterp/c/util/sink_common.c")
