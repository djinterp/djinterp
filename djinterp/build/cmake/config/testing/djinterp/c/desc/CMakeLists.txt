# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/desc/CMakeLists.txt
#
#   Test leaf for c/desc's suite, in DTest's C face
# (modules/test/c/test_suite.h), a CTest test with its runner in this
# directory:
#     - c_desc_tests: desc.h's core, which is header-only; the units
#       engine, its derived facts, its djin and its macro layer; desc's
#       machines; and the describers of memory's, filesys's and DTest's
#       types. They link desc's three units, option_env's, and the
#       stream's template unit (the runtime has the stream itself), beside
#       DTest's C face; and the describers' units. Memory's units, arena
#       and pool among them, are the runtime's, whose layout knobs are the
#       whole build's (ruled 2026.11.26), so the describers and the
#       runtime lay memory's types out alike; the suite checks that they
#       agree (d_desc_of_mem_agrees and its kin).
#     - c_desc_session_tests: the engine (tokens, exact numbers, lexicons,
#       English, the grammar, reading and writing) and its first receiver,
#       container/stack/min_stack_desc, in English, and desc's data as
#       scripts/gen_desc.py makes it. They link desc's units, the
#       English pack and its generated data, the stack's generated data, the
#       djinterp units desc uses (text_intern; memory's arena, mem_source
#       and mem_common; parse/source's source_reader, for its UTF-8 decoder;
#       text/symbol/emoji, for its UTF-8 encoder), min_stack and its node,
#       number_to_string_en (the writer desc's English numbers are checked
#       against), beside DTest's C face. tests/djinterp/c/desc/probe/
#       units.sh lists the same units for the builds outside CMake.
#
#
#
# path:      /build/cmake/config/testing/djinterp/c/desc/CMakeLists.txt
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
#                                                            revised: 2026.12.01
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/desc")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")
set(_desc      "${DJINTERP_SRC_ROOT}/djinterp/c/desc")
set(_option    "${DJINTERP_SRC_ROOT}/djinterp/c/option")

djinterp_add_test_executable(c_desc_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/desc_tests_runner.c"
        "${_tests_dir}/desc_tests.c"
        "${_tests_dir}/desc_units_tests.c"
        "${_tests_dir}/desc_machines_tests.c"
        "${_tests_dir}/desc_of_tests_common.c"
        "${_tests_dir}/desc_of_mem_tests.c"
        "${_tests_dir}/desc_of_filesys_tests.c"
        "${_tests_dir}/desc_of_test_tests.c"
        "${_desc}/desc_units.c"
        "${_desc}/desc_options.c"
        "${_desc}/desc_machines.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/ostream_template.c"
        "${_option}/option_env_desc.c"
        "${_option}/option_env.c"
        "${_option}/option_env_registry.c"
        "${_option}/option_set_common.c"
        "${_option}/option_common.c"
        "${_desc}/of/mem_desc.c"
        "${_desc}/of/filesys_desc.c"
        "${_desc}/of/test_desc.c"
        "${_dtest}"
    INCLUDES  "${_tests_dir}")

# the session's tests
set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/desc")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")
set(_desc      "${DJINTERP_SRC_ROOT}/djinterp/c/desc")
set(_stack     "${DJINTERP_SRC_ROOT}/djinterp/c/container/stack")

djinterp_add_test_executable(c_desc_session_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/desc_session_tests_runner.c"
        "${_tests_dir}/desc_session_tests.c"
        "${_tests_dir}/desc_session_tests_data.c"
        "${_tests_dir}/desc_session_tests_min_stack.c"
        "${_desc}/desc_text.c"
        "${_desc}/desc_term.c"
        "${_desc}/desc_lexicon.c"
        "${_desc}/desc_grammar.c"
        "${_desc}/desc_read.c"
        "${_desc}/desc_say.c"
        "${_desc}/desc_session.c"
        "${_desc}/desc_ties.c"
        "${_desc}/desc_rules.c"
        "${_desc}/desc_en.c"
        "${_desc}/desc_en_data.c"
        "${_stack}/min_stack.c"
        "${_stack}/min_stack_desc.c"
        "${_stack}/min_stack_desc_data.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/container/node/linked_node.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/text_intern.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/arena.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/mem_source.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/mem_common.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/parse/c/source/source_reader.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/symbol/emoji/emoji.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/number_to_string_en.c"
        "${_dtest}"
    INCLUDES  "${_tests_dir}")
