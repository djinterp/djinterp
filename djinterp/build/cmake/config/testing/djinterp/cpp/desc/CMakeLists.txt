# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/desc/CMakeLists.txt
#
#   Test leaf for desc's C++ face (cpp/desc/*.hpp and
# cpp/container/stack/min_stack_desc.hpp), a CTest test with its runner in
# this directory:
#     - desc_session_tests: the face (sessions, reports, terms, lexicons,
#       styles, English's numbers), a receiver written in C++ and the C
#       boundary it crosses, the stack spoken to through the face, line for
#       line against the same conversations through C, and the C++
#       hierarchy and typed views (DObject, DLanguage's hooks, features<L>,
#       construction handles, sources).
#   The face is header-only (recipe R1): the executable is the runner, the
# sections, and the C units the face forwards to - desc's, the three
# packs', the stack's, and the djinterp units desc uses (text_intern, the
# arena and the memory it draws on, the UTF-8 decoder and encoder, and the
# units of parse and parsegen step 5's parser reads with, parse's
# expression core among them, which sums are read with, and parsegen's ABNF
# units, which read packs) - with
# DTest's C face, which the sections use so that they build at every C++
# level from C++98. The C suite's target is
# c_desc_session_tests; this one keeps the plain name.
#   And four standalone programs from tests/unintegrated, each exiting 0
# only when every check passes, with desc's units, option_env's and the
# template stream:
#     - cpp_desc_units_tests: t_desc_units.cpp, desc_units.hpp's face.
#     - cpp_desc_of_mem_tests: t_mem_desc.cpp, mem_desc.hpp's face.
#     - cpp_desc_of_tests: t_desc_of.cpp, the faces of filesys's, DTest's,
#       db's, db's vendors' and net's describers, net's protocols'
#       options' and the containers', with net's common and URL units, which
#       it parses its URL with.
#     - cpp_desc_registry_tests: t_desc_registry.cpp, desc_registry.hpp's
#       face, with the name registry and desc's machines, and no describer.
#
#
# path:      /build/cmake/config/testing/djinterp/cpp/desc/CMakeLists.txt
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
#                                                            revised: 2026.12.28
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/desc")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")
set(_desc      "${DJINTERP_SRC_ROOT}/djinterp/c/desc")
set(_stack     "${DJINTERP_SRC_ROOT}/djinterp/c/container/stack")

# the units of parse and parsegen step 5's parser, desc's frontend, its
# sums (step 6) and its packs' readers (step 7) use
set(_parse     "${DJINTERP_SRC_ROOT}/djinterp/modules/parse/c")
set(_parsegen  "${DJINTERP_SRC_ROOT}/djinterp/modules/parsegen/c")
set(_glr
    "${_parse}/charset.c"
    "${_parse}/diagnostic.c"
    "${_parse}/pool.c"
    "${_parse}/storage.c"
    "${_parse}/expr/parse.c"
    "${_parse}/expr/signature.c"
    "${_parse}/expr/term.c"
    "${_parsegen}/compose.c"
    "${_parsegen}/grammar.c"
    "${_parsegen}/identity.c"
    "${_parsegen}/lower.c"
    "${_parsegen}/lr_automaton.c"
    "${_parsegen}/lr_example.c"
    "${_parsegen}/lr_grammar.c"
    "${_parsegen}/lr_ielr.c"
    "${_parsegen}/lr_io.c"
    "${_parsegen}/lr_tables.c"
    "${_parsegen}/termset.c"
    "${_parsegen}/glr.c"
    "${_parsegen}/forest.c"
    "${_parsegen}/kbest.c"
    "${_parsegen}/abnf.c"
    "${_parsegen}/abnf_check.c"
    "${_parsegen}/abnf_reader.c"
    "${_parsegen}/abnf_utf8.c"
    "${_parsegen}/analysis.c")

djinterp_add_test_executable(desc_session_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/desc_session_tests_runner.cpp"
        "${_tests_dir}/desc_session_tests.cpp"
        "${_tests_dir}/desc_session_tests_receiver.cpp"
        "${_tests_dir}/desc_session_tests_min_stack.cpp"
        "${_tests_dir}/desc_session_tests_object.cpp"
        "${_desc}/desc_text.c"
        "${_desc}/desc_term.c"
        "${_desc}/desc_lexicon.c"
        "${_desc}/desc_grammar.c"
        "${_desc}/desc_read.c"
        "${_desc}/desc_say.c"
        "${_desc}/desc_session.c"
        "${_desc}/desc_clarify.c"
        "${_desc}/desc_ties.c"
        "${_desc}/desc_frames.c"
        "${_desc}/desc_object.c"
        "${_desc}/desc_glr.c"
        "${_desc}/desc_lr.c"
        "${_desc}/desc_calc.c"
        "${_desc}/desc_rules.c"
        "${_desc}/desc_pack.c"
        "${_desc}/desc_logic.c"
        "${_desc}/desc_logic_form.c"
        "${_desc}/desc_logic_say.c"
        "${_desc}/desc_specs_data.c"
        "${_desc}/desc_en.c"
        "${_desc}/desc_en_data.c"
        "${_desc}/desc_fr.c"
        "${_desc}/desc_fr_data.c"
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
        ${_glr}
        "${_dtest}"
    INCLUDES  "${_tests_dir}")

# desc's data made first by desc_gen, a host tool (DS52 A)
include("${DJINTERP_SRC_ROOT}/../build/cmake/djinterp/desc_gen.cmake")
djinterp_desc_gen_first(desc_session_tests)

set(_unintegrated "${DJINTERP_TESTS_ROOT}/unintegrated/cpp/desc")
set(_option       "${DJINTERP_SRC_ROOT}/djinterp/c/option")
set(_units
    "${_desc}/desc_units.c"
    "${_desc}/desc_options.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/text/ostream_template.c"
    "${_option}/option_env.c"
    "${_option}/option_env_registry.c"
    "${_option}/option_set_common.c"
    "${_option}/option_common.c")

djinterp_add_test_executable(cpp_desc_units_tests
    SOURCES
        "${_unintegrated}/t_desc_units.cpp"
        ${_units})

djinterp_add_test_executable(cpp_desc_of_mem_tests
    SOURCES
        "${_unintegrated}/t_mem_desc.cpp"
        "${_desc}/of/mem_desc.c"
        ${_units})

djinterp_add_test_executable(cpp_desc_of_tests
    SOURCES
        "${_unintegrated}/t_desc_of.cpp"
        "${_desc}/of/filesys_desc.c"
        "${_desc}/of/test_desc.c"
        "${_desc}/of/db_desc.c"
        "${_desc}/of/db_vendor_desc.c"
        "${_desc}/of/net_desc.c"
        "${_desc}/of/net_options_desc.c"
        "${_desc}/of/container_desc.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c/net_common.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c/net_url.c"
        ${_units})

djinterp_add_test_executable(cpp_desc_registry_tests
    SOURCES
        "${_unintegrated}/t_desc_registry.cpp"
        "${_desc}/of/desc_registry.c"
        "${_desc}/desc_machines.c"
        ${_units})
