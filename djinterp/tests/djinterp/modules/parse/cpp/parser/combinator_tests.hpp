/*******************************************************************************
* djinterp [parse]                                          combinator_tests.hpp
*
*   Unit-test suite header for parser/combinators.hpp, parser/parser.hpp and
* primitives.hpp. Two faces, selected by DTEST_SPEC_MODE:
*     - default: the declarations of every tests_* predicate, which the
*       combinator_tests_<section>.cpp files define;
*     - DTEST_SPEC_MODE: the same, and combinator_spec(), which the runner hands to
*       run_module.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/parse/cpp/parser/combinator_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TEST_COMBINATOR_TESTS_
#define DJINTERP_TEST_COMBINATOR_TESTS_ 1

// djinterp
#include "../../../../../../inc/djinterp/modules/parse/cpp/parser/combinators.hpp"  // the header under test
#include "../../../../../../inc/djinterp/modules/parse/cpp/parser/parser.hpp"  // the header under test
#include "../../../../../../inc/djinterp/modules/parse/cpp/primitives.hpp"  // the header under test
#ifdef DTEST_SPEC_MODE
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec, run_module
#endif  // DTEST_SPEC_MODE


NS_DJINTERP
NS_TESTING

// - section: primitives (combinator_tests_primitives.cpp)
bool tests_combinator_elements();
bool tests_combinator_nothing();

// - section: combinators (combinator_tests_combinators.cpp)
bool tests_combinator_sequence();
bool tests_combinator_choice();
bool tests_combinator_repeat();
bool tests_combinator_lists();
bool tests_combinator_ahead();
bool tests_combinator_no_progress();

// - section: grammar (combinator_tests_grammar.cpp)
bool tests_combinator_sums();
bool tests_combinator_erased();

#ifdef DTEST_SPEC_MODE

// combinator_spec
//   function: the suite as data, for run_module.
inline
::djinterp::test::DModuleSpec
combinator_spec()
{
    namespace dt = ::djinterp::test;

    dt::DModuleSpec m;

    m.name       = "combinator";
    m.descriptor = "Parsers of one thing, and parsers made of parsers.";
    m.blocks     =
    {
        dt::DBlockSpec{
            "primitives",
            "Parsers of one element, or of none.",
            std::vector<dt::DTestSpec>{
                { "elements",
                  "literal, one_of, none_of, satisfy, any and the four classes",
                  &tests_combinator_elements },
                { "nothing",
                  "succeed, fail, eof, position and remaining",
                  &tests_combinator_nothing } } },
        dt::DBlockSpec{
            "combinators",
            "Each parser made of others: what it gives, and where it stops.",
            std::vector<dt::DTestSpec>{
                { "sequence",
                  "seq, seq_l, seq_r, ap, between and bind",
                  &tests_combinator_sequence },
                { "choice",
                  "or_, one_of of parsers, optional and try_",
                  &tests_combinator_choice },
                { "repeat",
                  "many, many1, skip_many, count and their ends",
                  &tests_combinator_repeat },
                { "lists",
                  "sep_by, sep_by1 and end_by",
                  &tests_combinator_lists },
                { "ahead",
                  "look_ahead, not_followed_by and label",
                  &tests_combinator_ahead },
                { "no progress",
                  "a repeat of what consumes nothing ends",
                  &tests_combinator_no_progress } } },
        dt::DBlockSpec{
            "grammar",
            "Whole grammars.",
            std::vector<dt::DTestSpec>{
                { "sums",
                  "random sums with brackets, against their values",
                  &tests_combinator_sums },
                { "erased",
                  "a DParser's monad, applicative and choice",
                  &tests_combinator_erased } } }
    };

    return m;
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TEST_COMBINATOR_TESTS_
