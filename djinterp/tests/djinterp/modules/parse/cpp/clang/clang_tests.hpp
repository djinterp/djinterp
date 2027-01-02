/*******************************************************************************
* djinterp [parse]                                               clang_tests.hpp
*
*   The two-faced suite header for the front ends that read through libclang -
* DCParser (parsers/c/c_parser.hpp), DCppParser (parsers/cpp/cpp_parser.hpp) and
* DCppDefParser (parsers/cpp/cpp_def_parser.hpp), their options
* (parsers/cpp/clang_options.hpp) and what they share
* (parsers/cpp/clang_util.hpp) - in DTest's DTEST_SPEC_MODE idiom:
*     - normal mode (the section units): the front ends, a buffer read and its
*       outline (clang_tests_support.hpp), and D_TEST_REQUIRE, which DTest's C
*       face and its C++ one share;
*     - spec mode (the runner): DTest's C++ face and clang_spec(), the
*       module -> block -> test tree.
*   The suite is built with D_CFG_PARSE_LIBCLANG at 1. Where the build has no
* libclang, a test that reads is skipped, saying so, and the options' run.
*   Every include is a path relative to this file, so a section unit compiles
* with no include directory beyond the one the ladder gives every unit. Below
* C++17, and with the knob at 0, this file is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/clang/clang_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TESTS_PARSE_CLANG_TESTS_HPP
#define DJINTERP_TESTS_PARSE_CLANG_TESTS_HPP 1

// the floor the headers under test have, and the knob that asks for them
#include "../../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#include "../../../../../../inc/djinterp/modules/parse/config/c/cfg_parse.h"  // D_CFG_PARSE_LIBCLANG
#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      D_CFG_IS_ON(D_CFG_PARSE_LIBCLANG) )

// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#ifndef DTEST_SPEC_MODE
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE, D_TEST_SKIP
#include "./clang_tests_support.hpp"  // DClReading, cl_read, cl_outline
#endif  // DTEST_SPEC_MODE
#ifdef DTEST_SPEC_MODE
#include "../../../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec, run_module
#endif  // DTEST_SPEC_MODE


NS_DJINTERP
NS_TESTING

// D_CL_NEEDS_LIBCLANG
//   macro: at the top of a test that reads through libclang, skips it where the
// build has none.
#if (D_INTERNAL_PARSE_LIBCLANG == 1)
#   define D_CL_NEEDS_LIBCLANG()  ((void)0)
#else
#   define D_CL_NEEDS_LIBCLANG()  D_TEST_SKIP("no libclang to read through")
#endif

// the tests, which both faces see

// options (clang_tests_options.cpp)
bool tests_clang_options_made();
bool tests_clang_options_statuses();
bool tests_clang_options_parsers();
bool tests_clang_options_unavailable();

// cpp (clang_tests_cpp.cpp)
bool tests_clang_cpp_scopes();
bool tests_clang_cpp_records();
bool tests_clang_cpp_unnamed();
bool tests_clang_cpp_functions();
bool tests_clang_cpp_members();
bool tests_clang_cpp_noexcept();
bool tests_clang_cpp_variables();
bool tests_clang_cpp_bindings();
bool tests_clang_cpp_enums();
bool tests_clang_cpp_aliases();
bool tests_clang_cpp_templates();
bool tests_clang_cpp_concepts();
bool tests_clang_cpp_cpp20();
bool tests_clang_cpp_locals();

// c (clang_tests_c.cpp)
bool tests_clang_c_records();
bool tests_clang_c_functions();
bool tests_clang_c_variables();
bool tests_clang_c_macros();

// definitions (clang_tests_definitions.cpp)
bool tests_clang_definitions_found();
bool tests_clang_definitions_bodies();
bool tests_clang_definitions_nested();
bool tests_clang_definitions_dependent();
bool tests_clang_definitions_options();
bool tests_clang_definitions_deep();

// identity (clang_tests_identity.cpp)
bool tests_clang_identity_stable();
bool tests_clang_identity_distinct();
bool tests_clang_identity_targets();
bool tests_clang_identity_instances();
bool tests_clang_identity_variables();
bool tests_clang_identity_trees();

// reading (clang_tests_reading.cpp)
bool tests_clang_reading_state();
bool tests_clang_reading_middle();
bool tests_clang_reading_places();
bool tests_clang_reading_names();
bool tests_clang_reading_macro_places();
bool tests_clang_reading_level();
bool tests_clang_reading_targets();
bool tests_clang_reading_files();
bool tests_clang_reading_headers();
bool tests_clang_reading_system();
bool tests_clang_reading_report();
bool tests_clang_reading_refuse();
bool tests_clang_reading_unread();
bool tests_clang_reading_left_out();
bool tests_clang_reading_skip_bodies();
bool tests_clang_reading_comments();
bool tests_clang_reading_signatures();

// front_end (clang_tests_front_end.cpp)
bool tests_clang_front_end_own();
bool tests_clang_front_end_throws();
bool tests_clang_front_end_table();

#ifdef DTEST_SPEC_MODE

// clang_spec
//   provider: the suite's description: a block per section unit, every test
// named and described. run_module walks it and runs each test once.
inline
::djinterp::test::DModuleSpec
clang_spec()
{
    namespace dt = ::djinterp::test;

    return dt::DModuleSpec{
        "parse.clang",
        "The front ends that read C and C++ through libclang.",
        {
            dt::DBlockSpec{
                "options",
                "What a front end is asked for, and what it is.",
                {
                    { "tests_clang_options_made",
                      "The options as they are made.",
                      &tests_clang_options_made },
                    { "tests_clang_options_statuses",
                      "Each status is its own, above parse.hpp's.",
                      &tests_clang_options_statuses },
                    { "tests_clang_options_parsers",
                      "Each front end is a parser of characters, and keeps "
                      "what it was asked for.",
                      &tests_clang_options_parsers },
                    { "tests_clang_options_unavailable",
                      "A build without libclang refuses every parse, saying "
                      "so.",
                      &tests_clang_options_unavailable },
                }
            },
            dt::DBlockSpec{
                "cpp",
                "What DCppParser records of C++'s declarations.",
                {
                    { "tests_clang_cpp_scopes",
                      "Namespaces, their aliases and linkage blocks.",
                      &tests_clang_cpp_scopes },
                    { "tests_clang_cpp_records",
                      "Records, their bases, and their members' access.",
                      &tests_clang_cpp_records },
                    { "tests_clang_cpp_unnamed",
                      "What has no name, and what a declarator defines.",
                      &tests_clang_cpp_unnamed },
                    { "tests_clang_cpp_functions",
                      "Functions' text, specifiers and parameters.",
                      &tests_clang_cpp_functions },
                    { "tests_clang_cpp_members",
                      "Member functions' qualifiers and operators' names.",
                      &tests_clang_cpp_members },
                    { "tests_clang_cpp_noexcept",
                      "Which functions are noexcept.",
                      &tests_clang_cpp_noexcept },
                    { "tests_clang_cpp_variables",
                      "Variables, their types and their qualifiers.",
                      &tests_clang_cpp_variables },
                    { "tests_clang_cpp_bindings",
                      "Structured bindings, and each name they bind.",
                      &tests_clang_cpp_bindings },
                    { "tests_clang_cpp_enums",
                      "Enumerations and their values.",
                      &tests_clang_cpp_enums },
                    { "tests_clang_cpp_aliases",
                      "Aliases, using declarations and friends.",
                      &tests_clang_cpp_aliases },
                    { "tests_clang_cpp_templates",
                      "Templates, their specializations and instantiations.",
                      &tests_clang_cpp_templates },
                    { "tests_clang_cpp_concepts",
                      "Concepts, and what they constrain.",
                      &tests_clang_cpp_concepts },
                    { "tests_clang_cpp_cpp20",
                      "Deduction guides, and the rest of C++20's.",
                      &tests_clang_cpp_cpp20 },
                    { "tests_clang_cpp_locals",
                      "What a function's body declares.",
                      &tests_clang_cpp_locals },
                }
            },
            dt::DBlockSpec{
                "c",
                "What DCParser records of C's declarations and macros.",
                {
                    { "tests_clang_c_records",
                      "Structs, unions and enumerations.",
                      &tests_clang_c_records },
                    { "tests_clang_c_functions",
                      "Functions, and what C's own specifiers say.",
                      &tests_clang_c_functions },
                    { "tests_clang_c_variables",
                      "Variables, and C's own qualifiers.",
                      &tests_clang_c_variables },
                    { "tests_clang_c_macros",
                      "Macros' text, over several lines and defined again.",
                      &tests_clang_c_macros },
                }
            },
            dt::DBlockSpec{
                "definitions",
                "What DCppDefParser records of functions and their bodies.",
                {
                    { "tests_clang_definitions_found",
                      "Which functions are defined, and where.",
                      &tests_clang_definitions_found },
                    { "tests_clang_definitions_bodies",
                      "What a body calls, declares, names and returns.",
                      &tests_clang_definitions_bodies },
                    { "tests_clang_definitions_nested",
                      "A local class's functions, lambdas and pointers.",
                      &tests_clang_definitions_nested },
                    { "tests_clang_definitions_dependent",
                      "Names that wait for a template's arguments.",
                      &tests_clang_definitions_dependent },
                    { "tests_clang_definitions_options",
                      "The options that mean something else here, or nothing.",
                      &tests_clang_definitions_options },
                    { "tests_clang_definitions_deep",
                      "Code of any depth is a matter of memory.",
                      &tests_clang_definitions_deep },
                }
            },
            dt::DBlockSpec{
                "identity",
                "What a symbol's identity is, and what it leads to.",
                {
                    { "tests_clang_identity_stable",
                      "An entity's symbols share an identity, wherever they "
                      "are read.",
                      &tests_clang_identity_stable },
                    { "tests_clang_identity_distinct",
                      "Two entities have two identities.",
                      &tests_clang_identity_distinct },
                    { "tests_clang_identity_targets",
                      "A symbol that names another leads to it.",
                      &tests_clang_identity_targets },
                    { "tests_clang_identity_instances",
                      "An instance leads to what is written.",
                      &tests_clang_identity_instances },
                    { "tests_clang_identity_variables",
                      "A variable template's instance leads to its own "
                      "template.",
                      &tests_clang_identity_variables },
                    { "tests_clang_identity_trees",
                      "A cross reference joins the declarations' tree and the "
                      "definitions'.",
                      &tests_clang_identity_trees },
                }
            },
            dt::DBlockSpec{
                "reading",
                "How a buffer is read, and what the options change.",
                {
                    { "tests_clang_reading_state",
                      "What a parse leaves of its buffer, and counts.",
                      &tests_clang_reading_state },
                    { "tests_clang_reading_middle",
                      "A buffer read from its middle keeps its places.",
                      &tests_clang_reading_middle },
                    { "tests_clang_reading_places",
                      "A declaration's place, whole.",
                      &tests_clang_reading_places },
                    { "tests_clang_reading_names",
                      "A declaration's place, its name alone.",
                      &tests_clang_reading_names },
                    { "tests_clang_reading_macro_places",
                      "Where what a macro makes stands.",
                      &tests_clang_reading_macro_places },
                    { "tests_clang_reading_level",
                      "The level, and the arguments that have the last word.",
                      &tests_clang_reading_level },
                    { "tests_clang_reading_targets",
                      "Every target's function templates have their bodies.",
                      &tests_clang_reading_targets },
                    { "tests_clang_reading_files",
                      "Files held in memory, by each way to them.",
                      &tests_clang_reading_files },
                    { "tests_clang_reading_headers",
                      "Headers' symbols, with the buffer's or without.",
                      &tests_clang_reading_headers },
                    { "tests_clang_reading_system",
                      "System headers' symbols, asked for or not.",
                      &tests_clang_reading_system },
                    { "tests_clang_reading_report",
                      "Which diagnostics are recorded, and with what.",
                      &tests_clang_reading_report },
                    { "tests_clang_reading_refuse",
                      "Which diagnostics refuse the parse.",
                      &tests_clang_reading_refuse },
                    { "tests_clang_reading_unread",
                      "What the compiler makes nothing of.",
                      &tests_clang_reading_unread },
                    { "tests_clang_reading_left_out",
                      "Macros, includes and bodies, left out.",
                      &tests_clang_reading_left_out },
                    { "tests_clang_reading_skip_bodies",
                      "What skipping bodies costs.",
                      &tests_clang_reading_skip_bodies },
                    { "tests_clang_reading_comments",
                      "Documentation comments, or any.",
                      &tests_clang_reading_comments },
                    { "tests_clang_reading_signatures",
                      "Signatures, their initializers, or neither.",
                      &tests_clang_reading_signatures },
                }
            },
            dt::DBlockSpec{
                "front_end",
                "clang_read under a front end of the suite's own.",
                {
                    { "tests_clang_front_end_own",
                      "Its kinds, its last look and its own data.",
                      &tests_clang_front_end_own },
                    { "tests_clang_front_end_throws",
                      "What its last look throws comes out of the parse.",
                      &tests_clang_front_end_throws },
                    { "tests_clang_front_end_table",
                      "A context with a string table of its own.",
                      &tests_clang_front_end_table },
                }
            }
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp

#endif  // the floor, and D_CFG_PARSE_LIBCLANG


#endif  // DJINTERP_TESTS_PARSE_CLANG_TESTS_HPP
