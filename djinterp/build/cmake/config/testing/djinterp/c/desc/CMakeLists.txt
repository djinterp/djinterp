# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/desc/CMakeLists.txt
#
#   Test leaf for c/desc's suite, in DTest's C face
# (modules/test/c/test_suite.h), a CTest test with its runner in this
# directory:
#     - c_desc_tests: desc_facts.h's core, which is header-only; the units
#       engine, its derived facts, its djin and its macro layer; desc's
#       machines; and the describers of memory's, filesys's, DTest's,
#       db's and net's types, of db's vendors', and of net's protocols'
#       options. They link desc's three
#       units, option_env's, and the stream's template unit (the runtime
#       has the stream itself), beside DTest's C face; and the describers'
#       units, with db's common units, which the suite reads db's own type
#       names from, and net's common and URL units, which it reads net's
#       error phrases from and parses its URLs with. Memory's units, arena
#       and pool among them, are the runtime's, whose layout knobs are the
#       whole build's (ruled 2026.11.26), so the describers and the runtime
#       lay memory's types out alike; the suite checks that they agree
#       (d_desc_of_mem_agrees and its kin).
#     - c_desc_secrets_masked_tests and c_desc_secrets_shown_tests: the same
#       suite and units built with D_CFG_DESC_OF_DB_SECRETS and
#       D_CFG_DESC_OF_NET_SECRETS at 1 and at 2, where the vendors' and
#       net's describers show more of their secrets.
#     - c_desc_no_options_tests: the same suite and units built without
#       desc's djin (D_CFG_DESC_OPTIONS 0), where the knobs decide alone.
#     - c_desc_registry_tests: desc's name registry, over types of the
#       suite's own, with its runner in this directory. It links no
#       describer, which a program that finds only the types it registers
#       must not need; c_desc_registry_none_tests is the same built without
#       the registry (D_CFG_DESC_REGISTRY 0), and
#       c_desc_registry_every_tests built to find every described type (2),
#       which links every describer. The library's own table is held to its
#       describers in c_desc_tests.
#     - c_desc_core_contracts_tests: desc_facts.h's, desc_machines.h's and
#       desc_units.h's functions, each held to its header, with its runner
#       in this directory and the units c_desc_tests links but the
#       describers'.
#     - c_desc_session_tests: the engine (tokens, exact numbers, lexicons,
#       English, the grammar, reading and writing) and its first receiver,
#       container/stack/min_stack_desc, in English, and desc's data as
#       desc_gen makes it. They link desc's units, the
#       English pack and its generated data, the stack's generated data, the
#       djinterp units desc uses (text_intern; memory's arena, mem_source
#       and mem_common; parse/source's source_reader, for its UTF-8 decoder;
#       text/symbol/emoji, for its UTF-8 encoder), min_stack and its node,
#       number_to_string_en (the writer desc's English numbers are checked
#       against), beside DTest's C face; and step 5's parser (desc_glr.c)
#       and desc's frontend to parsegen (desc_lr.c), with the units of parse
#       and parsegen they use, which the session reads with (DS8 A); and
#       sums in sentences (desc_calc.c, step 6), with parse's expression
#       core; and packs (desc_pack.c, step 7), read by readers parsegen
#       makes from desc's specs (desc_specs_data.c), with parsegen's ABNF
#       units; and dawk's style sheet told in sentences (dss_desc.c,
#       DS100 A).
#       tests/djinterp/c/desc/probe/units.sh lists the same units for the
#       builds outside CMake.
#     - desc_conflicts: step 4's gate, English's grammars as LR tables with
#       every conflict declared by an expect line (DS3 A); the session's
#       units and the frontend's.
#     - desc_gen (desc_gen.cmake), desc's generator, a host tool built
#       first, whose step makes desc's data before these compile; and its
#       tests, djinterp_desc_gen_check and djinterp_desc_gen_selftest.
#
#
#
# path:      /build/cmake/config/testing/djinterp/c/desc/CMakeLists.txt
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
#                                                            revised: 2026.12.30
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/desc")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")
set(_desc      "${DJINTERP_SRC_ROOT}/djinterp/c/desc")
set(_option    "${DJINTERP_SRC_ROOT}/djinterp/c/option")

set(_desc_suite
        "${CMAKE_CURRENT_SOURCE_DIR}/desc_tests_runner.c"
        "${_tests_dir}/desc_tests.c"
        "${_tests_dir}/desc_units_tests.c"
        "${_tests_dir}/desc_machines_tests.c"
        "${_tests_dir}/desc_of_tests_common.c"
        "${_tests_dir}/desc_of_mem_tests.c"
        "${_tests_dir}/desc_of_filesys_tests.c"
        "${_tests_dir}/desc_of_test_tests.c"
        "${_tests_dir}/desc_of_db_tests.c"
        "${_tests_dir}/desc_of_db_vendor_tests.c"
        "${_tests_dir}/desc_of_net_tests.c"
        "${_tests_dir}/desc_of_net_options_tests.c"
        "${_tests_dir}/desc_of_container_tests.c"
        "${_tests_dir}/desc_of_registry_tests.c"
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
        "${_desc}/of/db_desc.c"
        "${_desc}/of/db_vendor_desc.c"
        "${_desc}/of/net_desc.c"
        "${_desc}/of/net_options_desc.c"
        "${_desc}/of/container_desc.c"
        "${_desc}/of/desc_registry.c"
        "${_desc}/of/desc_of_registry.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/db/c/db_common.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/db/c/db_internal.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c/net_common.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/net/c/net_url.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/container/map/min_enum_map.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/container/registry/registry.c"
        "${_dtest}")

djinterp_add_test_executable(c_desc_tests
    SOURCES   ${_desc_suite}
    INCLUDES  "${_tests_dir}")

# the suite where the vendors' and net's describers mask a password and
# show the rest (D_CFG_DESC_OF_DB_SECRETS and D_CFG_DESC_OF_NET_SECRETS 1),
# and where they show every secret (2)
djinterp_add_test_executable(c_desc_secrets_masked_tests
    SOURCES   ${_desc_suite}
    INCLUDES  "${_tests_dir}"
    DEFINES   D_CFG_DESC_OF_DB_SECRETS=1
              D_CFG_DESC_OF_NET_SECRETS=1)

djinterp_add_test_executable(c_desc_secrets_shown_tests
    SOURCES   ${_desc_suite}
    INCLUDES  "${_tests_dir}"
    DEFINES   D_CFG_DESC_OF_DB_SECRETS=2
              D_CFG_DESC_OF_NET_SECRETS=2)

# and where desc's settings are left out
djinterp_add_test_executable(c_desc_no_options_tests
    SOURCES   ${_desc_suite}
    INCLUDES  "${_tests_dir}"
    DEFINES   D_CFG_DESC_OPTIONS=0)

# the name registry, with no describer to link; without it, where it finds
# nothing; and with every type found, where it links them all
set(_registry_suite
        "${CMAKE_CURRENT_SOURCE_DIR}/desc_registry_tests_runner.c"
        "${_tests_dir}/desc_registry_tests.c"
        "${_desc}/of/desc_registry.c"
        "${_desc}/desc_units.c"
        "${_desc}/desc_options.c"
        "${_desc}/desc_machines.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/ostream_template.c"
        "${_option}/option_env_desc.c"
        "${_option}/option_env.c"
        "${_option}/option_env_registry.c"
        "${_option}/option_set_common.c"
        "${_option}/option_common.c"
        "${_dtest}")

djinterp_add_test_executable(c_desc_registry_tests
    SOURCES   ${_registry_suite}
    INCLUDES  "${_tests_dir}")

djinterp_add_test_executable(c_desc_registry_none_tests
    SOURCES   ${_registry_suite}
    INCLUDES  "${_tests_dir}"
    DEFINES   D_CFG_DESC_REGISTRY=0)

djinterp_add_test_executable(c_desc_registry_every_tests
    SOURCES
        ${_registry_suite}
        "${_desc}/of/desc_of_registry.c"
        "${_desc}/of/mem_desc.c"
        "${_desc}/of/filesys_desc.c"
        "${_desc}/of/test_desc.c"
        "${_desc}/of/db_desc.c"
        "${_desc}/of/db_vendor_desc.c"
        "${_desc}/of/net_desc.c"
        "${_desc}/of/net_options_desc.c"
        "${_desc}/of/container_desc.c"
    INCLUDES  "${_tests_dir}"
    DEFINES   D_CFG_DESC_REGISTRY=2)

# the core's contracts: its three headers, each function held to its words
djinterp_add_test_executable(c_desc_core_contracts_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/desc_core_contracts_tests_runner.c"
        "${_tests_dir}/desc_core_contracts_tests.c"
        "${_desc}/desc_units.c"
        "${_desc}/desc_options.c"
        "${_desc}/desc_machines.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/ostream_template.c"
        "${_option}/option_env_desc.c"
        "${_option}/option_env.c"
        "${_option}/option_env_registry.c"
        "${_option}/option_set_common.c"
        "${_option}/option_common.c"
        "${_dtest}"
    INCLUDES  "${_tests_dir}")

# the session's tests
set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/desc")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")
set(_desc      "${DJINTERP_SRC_ROOT}/djinterp/c/desc")
set(_stack     "${DJINTERP_SRC_ROOT}/djinterp/c/container/stack")

# step 5's parser, desc's frontend to parsegen, the sums of step 6, and the
# units of parse and parsegen they use: grammars, lowering, LR tables and
# counterexamples, the generalized parser, its forest and k-best, parse's
# expression core (its parser, signatures and terms), the pool, sink and
# sets they stand on, and ABNF, its checker, reader and analysis, which the
# packs' readers are made with (in every list units.sh gives)
set(_parse     "${DJINTERP_SRC_ROOT}/djinterp/modules/parse/c")
set(_parsegen  "${DJINTERP_SRC_ROOT}/djinterp/modules/parsegen/c")
set(_lr
    "${_desc}/desc_glr.c"
    "${_desc}/desc_lr.c"
    "${_desc}/desc_calc.c"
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

# desc's units, the English pack and its data, the stack and its data, and
# the djinterp units desc uses (units.sh's "stack")
set(_session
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
    "${DJINTERP_SRC_ROOT}/djinterp/c/text/symbol/emoji/emoji.c")

# the word form and English's and French's questions for it (units.sh's
# "elicit"), which only a program that asks about words links
set(_elicit
    "${_desc}/desc_elicit.c"
    "${_desc}/desc_en_elicit_data.c"
    "${_desc}/desc_fr_elicit_data.c")

# dawk's style sheet told in sentences (units.sh's "sheet"), which needs none
# of dawk
set(_sheet
    "${DJINTERP_SRC_ROOT}/djinterp/tools/dawk/dss_desc.c"
    "${DJINTERP_SRC_ROOT}/djinterp/tools/dawk/dss_desc_data.c")

djinterp_add_test_executable(c_desc_session_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/desc_session_tests_runner.c"
        "${_tests_dir}/desc_session_tests.c"
        "${_tests_dir}/desc_session_tests_data.c"
        "${_tests_dir}/desc_session_tests_lr.c"
        "${_tests_dir}/desc_session_tests_glr.c"
        "${_tests_dir}/desc_session_tests_calc.c"
        "${_tests_dir}/desc_session_tests_pack.c"
        "${_tests_dir}/desc_session_tests_frames.c"
        "${_tests_dir}/desc_session_tests_elicit.c"
        "${_tests_dir}/desc_session_tests_logic.c"
        "${_tests_dir}/desc_session_tests_min_stack.c"
        "${_tests_dir}/desc_session_tests_dss.c"
        ${_session}
        ${_elicit}
        ${_sheet}
        ${_lr}
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/numeric/number_to_string_en.c"
        "${_dtest}"
    INCLUDES  "${_tests_dir}")

# step 4's gate: English's grammars' tables, every conflict declared
djinterp_add_test_executable(desc_conflicts
    SOURCES
        "${_tests_dir}/probe/desc_conflicts.c"
        ${_session}
        ${_lr})

# desc's data made first by desc_gen, a host tool (DS52 A), and its two
# tests: the made files current, and the fixture's layout
include("${DJINTERP_SRC_ROOT}/../build/cmake/djinterp/desc_gen.cmake")
djinterp_desc_gen_first(c_desc_tests
                        c_desc_secrets_masked_tests
                        c_desc_secrets_shown_tests
                        c_desc_session_tests
                        desc_conflicts)

