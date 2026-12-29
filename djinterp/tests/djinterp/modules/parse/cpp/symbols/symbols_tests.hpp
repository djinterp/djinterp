/*******************************************************************************
* djinterp [parse]                                             symbols_tests.hpp
*
*   The two-faced suite header for what a front end writes into: the symbol it
* fills (symbol_model.hpp), the parse context that holds the tree of them
* (parse_context.hpp), the sink it is written through (symbol_sink.hpp) and the
* index of the nodes it makes (parsers/cpp/cross_ref.hpp), in DTest's
* DTEST_SPEC_MODE idiom:
*     - normal mode (the section units): the headers, and D_TEST_REQUIRE,
*       which DTest's C face and its C++ one share;
*     - spec mode (the runner): DTest's C++ face and symbols_spec(), the
*       module -> block -> test tree.
*   The tests_symbols_*() declarations are seen by both faces: the section
* units define them, and the spec provider takes their addresses.
*   Every include is a path relative to this file, so a section unit compiles
* with no include directory beyond the one the ladder gives every unit. Below
* C++17, where the headers are empty, this file is empty too.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/symbols/symbols_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TESTS_PARSE_SYMBOLS_TESTS_HPP
#define DJINTERP_TESTS_PARSE_SYMBOLS_TESTS_HPP 1

// the floor the headers under test have
#include "../../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#ifndef DTEST_SPEC_MODE
// std
#include <string>  // std::string
// djinterp
#include "../../../../../../inc/djinterp/modules/parse/cpp/parse_context.hpp"  // DParseContext, DIdentityStringTable
#include "../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/cross_ref.hpp"  // DCrossRef, DCrossRefEntry
#include "../../../../../../inc/djinterp/modules/parse/cpp/symbol_model.hpp"  // DSymbolData, symbol_flag
#include "../../../../../../inc/djinterp/modules/parse/cpp/symbol_sink.hpp"  // DSymbolSink
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"       // D_TEST_REQUIRE
#endif  // DTEST_SPEC_MODE
#ifdef DTEST_SPEC_MODE
#include "../../../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec, run_module
#endif  // DTEST_SPEC_MODE


NS_DJINTERP
NS_TESTING

// the tests, which both faces see
bool tests_symbols_model_made();
bool tests_symbols_model_definition();
bool tests_symbols_model_qualifiers();
bool tests_symbols_context_strings();
bool tests_symbols_context_diagnostics();
bool tests_symbols_context_reset();
bool tests_symbols_sink_emit();
bool tests_symbols_sink_intern();
bool tests_symbols_sink_errors();
bool tests_symbols_sink_contexts();
bool tests_symbols_cross_ref_bind();
bool tests_symbols_cross_ref_rebind();
bool tests_symbols_cross_ref_unbind();
bool tests_symbols_cross_ref_domains();
bool tests_symbols_cross_ref_arena();

#ifdef DTEST_SPEC_MODE

// symbols_spec
//   provider: the suite's description: a block per section unit, every test
// named and described. run_module walks it and runs each test once.
inline
::djinterp::test::DModuleSpec
symbols_spec()
{
    namespace dt = ::djinterp::test;

    return dt::DModuleSpec{
        "parse.symbols",
        "What a front end writes into: the symbol, the parse context, the "
        "sink it writes through, and the index of the nodes it makes.",
        {
            dt::DBlockSpec{
                "model",
                "The symbol a front end fills.",
                {
                    { "tests_symbols_model_made",
                      "A symbol just made says nothing.",
                      &tests_symbols_model_made },
                    { "tests_symbols_model_definition",
                      "Whether it is a definition is a flag of its own.",
                      &tests_symbols_model_definition },
                    { "tests_symbols_model_qualifiers",
                      "Each qualifier's question answers for its own bit.",
                      &tests_symbols_model_qualifiers },
                }
            },
            dt::DBlockSpec{
                "context",
                "The parse context and its default string table.",
                {
                    { "tests_symbols_context_strings",
                      "A text keeps one id; id 0 is the empty text's.",
                      &tests_symbols_context_strings },
                    { "tests_symbols_context_diagnostics",
                      "Diagnostics are kept in order, counted, and dropped "
                      "without losing the count.",
                      &tests_symbols_context_diagnostics },
                    { "tests_symbols_context_reset",
                      "A context reset is as one just made.",
                      &tests_symbols_context_reset },
                }
            },
            dt::DBlockSpec{
                "sink",
                "A context written through a view that leaves its string "
                "table's type out.",
                {
                    { "tests_symbols_sink_emit",
                      "A symbol goes under its parent, last, with its stable "
                      "id, and is counted.",
                      &tests_symbols_sink_emit },
                    { "tests_symbols_sink_intern",
                      "Texts reach the context's own table; the empty text "
                      "does not.",
                      &tests_symbols_sink_intern },
                    { "tests_symbols_sink_errors",
                      "Diagnostics reach the context, kept and counted.",
                      &tests_symbols_sink_errors },
                    { "tests_symbols_sink_contexts",
                      "Contexts of two string tables make sinks of one type; "
                      "what is no context makes none.",
                      &tests_symbols_sink_contexts },
                }
            },
            dt::DBlockSpec{
                "cross_ref",
                "The index from an entity to its nodes, and back.",
                {
                    { "tests_symbols_cross_ref_bind",
                      "An entity's nodes in the order bound, and each node "
                      "back to it; binding a pair twice binds it once.",
                      &tests_symbols_cross_ref_bind },
                    { "tests_symbols_cross_ref_rebind",
                      "A node bound to another entity leaves the first.",
                      &tests_symbols_cross_ref_rebind },
                    { "tests_symbols_cross_ref_unbind",
                      "A node taken away, the others kept in order; the last "
                      "one takes its entity with it.",
                      &tests_symbols_cross_ref_unbind },
                    { "tests_symbols_cross_ref_domains",
                      "One id in two domains is two nodes; a domain goes "
                      "whole and alone.",
                      &tests_symbols_cross_ref_domains },
                    { "tests_symbols_cross_ref_arena",
                      "An arena's live nodes, past a freed one too, and not "
                      "the freed one.",
                      &tests_symbols_cross_ref_arena },
                }
            }
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp

#endif  // the floor


#endif  // DJINTERP_TESTS_PARSE_SYMBOLS_TESTS_HPP
