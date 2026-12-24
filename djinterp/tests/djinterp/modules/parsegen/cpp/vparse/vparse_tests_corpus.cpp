/*******************************************************************************
* djinterp [parsegen.vparse]                             vparse_tests_corpus.cpp
*
* vparse tests: a corpus made from a grammar, and two programs compared over
* one - the same corpus from the same seed, walks that end however the rules
* recurse, near-misses one character from a walk, two grammars of one
* language agreeing, and a grammar with an alternative dropped found out by
* the inputs it is named for.
*   Where a verdict could come from the code under test, it does not: each
* difference compare() names is run again here, program by program.
*   No section depends on the language level, so every level from the floor
* up runs all of them.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/parsegen/cpp/vparse/vparse_tests_corpus.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.17
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./vparse_tests.hpp"  // helpers, and the section declarations
#if D_ENV_LANG_IS_CPP11_OR_HIGHER  // the floor its header has

// std
#include <algorithm>  // std::min
#include <cstddef>    // std::size_t
#include <string>     // std::string
#include <vector>     // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/parsegen/cpp/vparse/corpus.hpp"  // generate,
                                                                // compare

namespace djinterp
{
namespace testing
{

namespace
{

// EXPRESSIONS
//   constant: expressions, each alternative of Sum and of Prod beginning with
// the same rule.
const char* const EXPRESSIONS =
    "Expr = Sum ;\n"
    "Sum  = Prod '+' Sum | Prod '-' Sum | Prod ;\n"
    "Prod = Atom '*' Prod | Atom '/' Prod | Atom ;\n"
    "Atom = '(' Sum ')' | Num ;\n"
    "Num  = [0-9]+ ;\n";

// FACTORED_EXPRESSIONS
//   constant: the same language, each rule's shared beginning factored out.
const char* const FACTORED_EXPRESSIONS =
    "Expr = Sum ;\n"
    "Sum  = Prod More* ;\n"
    "More = '+' Prod | '-' Prod ;\n"
    "Prod = Atom Then* ;\n"
    "Then = '*' Atom | '/' Atom ;\n"
    "Atom = '(' Sum ')' | Num ;\n"
    "Num  = [0-9]+ ;\n";

// NO_MINUS
//   constant: EXPRESSIONS with one alternative dropped, `Prod '-' Sum`.
const char* const NO_MINUS =
    "Expr = Sum ;\n"
    "Sum  = Prod '+' Sum | Prod ;\n"
    "Prod = Atom '*' Prod | Atom '/' Prod | Atom ;\n"
    "Atom = '(' Sum ')' | Num ;\n"
    "Num  = [0-9]+ ;\n";

// ENOUGH
//   constant: a step limit no run here comes near.
const long ENOUGH = 100000000L;

/**
 * @brief Reads grammar text in the notation into rules.
 *
 * @param[in] _text  the grammar.
 * @return its rules; none where the text is not a grammar.
 */
vp::DRuleset rules_of(
    const char* _text
)
{
    bool read = false;

    return vp::notation::parse_grammar(_text,
                                       &read);
}

/**
 * @brief Gives a corpus's texts, in order.
 *
 * @param[in] _samples  the corpus.
 * @return each sample's text.
 */
std::vector<std::string> texts_of(
    const std::vector<vp::corpus::DSample>& _samples
)
{
    std::vector<std::string> out;

    // each text, in order
    for (const vp::corpus::DSample& each : _samples)
    {
        out.push_back(each.m_text);
    }

    return out;
}

/**
 * @brief Counts the characters two texts differ by, edit for edit.
 *
 * @param[in] _one    a text.
 * @param[in] _other  another.
 * @return the Levenshtein distance between them.
 */
std::size_t distance(
    const std::string& _one,
    const std::string& _other
)
{
    std::vector<std::size_t> row(_other.size() + 1u);

    // the first row: insertions alone
    for (std::size_t at = 0u; at < row.size(); at++)
    {
        row[at] = at;
    }

    // a row for each character of the first
    for (std::size_t i = 1u; i <= _one.size(); i++)
    {
        std::size_t diagonal = row[0];

        row[0] = i;

        // a cell for each character of the second
        for (std::size_t j = 1u; j <= _other.size(); j++)
        {
            const std::size_t above = row[j];
            const std::size_t cost  = (_one[i - 1u] == _other[j - 1u]) ? 0u
                                                                       : 1u;

            row[j]   = std::min(std::min(row[j] + 1u,
                                         row[j - 1u] + 1u),
                                diagonal + cost);
            diagonal = above;
        }
    }

    return row[_other.size()];
}

}  // anonymous namespace

/*
tests_corpus_generate
  A corpus is the grammar's, and the seed's.
  Tests the following:
  - one seed gives one corpus, twice over; another seed gives another
  - each walk comes before its near-miss, every text is in the corpus once,
    and a near-miss, of which there are some, is one character from a text
    before it
  - every walk of the expression grammar is accepted by its program, and the
    length a walk grows to before it takes the shortest way out bounds it
  - at a depth of nothing, every walk takes each rule's shortest way out:
    one digit, for the expression grammar
  - a grammar whose start rule reaches itself before any text has no walk
    that ends, and no corpus; a left-recursive one with a way out has one
*/
bool tests_corpus_generate()
{
    const vp::DRuleset    grammar = rules_of(EXPRESSIONS);
    vp::corpus::DSettings how;

    how.m_walks  = 40u;
    how.m_length = 64u;

    const std::vector<vp::corpus::DSample> first  = vp::corpus::generate(grammar,
                                                                         how);
    const std::vector<vp::corpus::DSample> again  = vp::corpus::generate(grammar,
                                                                         how);

    how.m_seed = 2u;

    const std::vector<vp::corpus::DSample> other  = vp::corpus::generate(grammar,
                                                                         how);
    const vp::peg::DProgram                parser = vp::gen::compile(grammar);

    // one seed, one corpus; two seeds, two
    if ( (first.empty())                       ||
         (texts_of(first) != texts_of(again))  ||
         (texts_of(first) == texts_of(other))  ||
         (!first[0].m_derived) )
    {
        return false;
    }

    std::size_t misses = 0u;

    // each text once, each walk accepted and bounded, each miss near a text
    for (std::size_t at = 0u; at < first.size(); at++)
    {
        const vp::corpus::DSample& each   = first[at];
        bool                       nearby = each.m_derived;

        misses += each.m_derived ? 0u : 1u;

        // a text the corpus holds twice
        for (std::size_t before = 0u; before < at; before++)
        {
            // the same text
            if (first[before].m_text == each.m_text)
            {
                return false;
            }

            nearby = ( (nearby) ||
                       (distance(first[before].m_text,
                                 each.m_text) == 1u) );
        }

        // a walk the program refuses, or one grown far past the length
        if ( (each.m_derived) &&
             ( (!vp::corpus::judge(parser,
                                   each.m_text,
                                   ENOUGH).m_ok) ||
               (each.m_text.size() > (4u * how.m_length)) ) )
        {
            return false;
        }

        // a near-miss further than one edit from every text before it
        if (!nearby)
        {
            return false;
        }
    }

    vp::corpus::DSettings shallow;

    shallow.m_depth = 0u;

    // at no depth, the shortest way out of every rule
    for (const vp::corpus::DSample& each : vp::corpus::generate(grammar,
                                                               shallow))
    {
        // a walk longer than one digit
        if ( (each.m_derived) &&
             ( (each.m_text.size() != 1u)  ||
               (each.m_text[0] < '0')      ||
               (each.m_text[0] > '9') ) )
        {
            return false;
        }
    }

    return ( (misses > 0u)                        &&
             (vp::corpus::generate(rules_of("S = S 'a' ;"),
                                   how).empty())  &&
             (!vp::corpus::generate(rules_of("S = S 'a' | 'b' ;"),
                                    how).empty()) );
}

/*
tests_corpus_compare
  Two programs over one corpus: agreement, and every difference named.
  Tests the following:
  - the nested and the factored expression grammars agree over a corpus of
    the nested one, and both match the same inputs
  - with `Prod '-' Sum` dropped, the corpus finds the difference, and each
    input it names is one the two programs, run again here, say different
    things of: the full grammar matches it, the other does not
  - a step limit one program runs out under and the other does not is a
    difference too, the one that did not finish said to be so, even where
    neither matched
  - a program and its memoized self agree, the memoized taking fewer steps
*/
bool tests_corpus_compare()
{
    const vp::DRuleset    grammar = rules_of(EXPRESSIONS);
    vp::corpus::DSettings how;

    how.m_walks = 30u;

    const std::vector<std::string> inputs   =
        texts_of(vp::corpus::generate(grammar,
                                      how));
    const vp::peg::DProgram         nested   = vp::gen::compile(grammar);
    const vp::peg::DProgram         factored =
        vp::gen::compile(rules_of(FACTORED_EXPRESSIONS));
    const vp::peg::DProgram         dropped  =
        vp::gen::compile(rules_of(NO_MINUS));
    const vp::corpus::DComparison   same     = vp::corpus::compare(nested,
                                                                  factored,
                                                                  inputs,
                                                                  ENOUGH);
    const vp::corpus::DComparison   found    = vp::corpus::compare(nested,
                                                                  dropped,
                                                                  inputs,
                                                                  ENOUGH);

    // one language, and an alternative short of it
    if ( (same.m_inputs != inputs.size())  ||
         (!same.m_differences.empty())     ||
         (same.m_matched == 0u)            ||
         (found.m_differences.empty()) )
    {
        return false;
    }

    // each difference, run again
    for (const vp::corpus::DDifference& each : found.m_differences)
    {
        const std::string&        input = inputs[each.m_index];
        const vp::corpus::DVerdict full  = vp::corpus::judge(nested,
                                                            input,
                                                            ENOUGH);
        const vp::corpus::DVerdict less  = vp::corpus::judge(dropped,
                                                            input,
                                                            ENOUGH);

        // the input named is not one the two disagree on
        if ( (!full.m_ok)          ||
             (less.m_ok)           ||
             (!each.m_first.m_ok)  ||
             (each.m_second.m_ok) )
        {
            return false;
        }
    }

    const std::vector<std::string> deep     = { "((((1))))" };
    const vp::corpus::DComparison   short_of = vp::corpus::compare(nested,
                                                                  factored,
                                                                  deep,
                                                                  10000L);
    const vp::peg::DLayout          where    = vp::peg::layout_of(nested);
    const vp::corpus::DComparison   memo     =
        vp::corpus::compare(nested,
                            vp::peg::memoized(nested,
                                              where.m_starts),
                            inputs,
                            ENOUGH);

    const std::vector<std::string> a        = { "a" };
    const vp::corpus::DComparison   loops    =
        vp::corpus::compare(vp::gen::compile(rules_of("S = S 'a' | 'a' ;")),
                            vp::gen::compile(rules_of("S = 'b' ;")),
                            a,
                            10000L);

    return ( (short_of.m_differences.size() == 1u)            &&
             (!short_of.m_differences[0].m_first.m_finished)  &&
             (short_of.m_differences[0].m_second.m_finished)  &&
             (short_of.m_differences[0].m_second.m_ok)        &&
             (loops.m_differences.size() == 1u)               &&
             (!loops.m_differences[0].m_first.m_ok)           &&
             (!loops.m_differences[0].m_second.m_ok)          &&
             (!loops.m_differences[0].m_first.m_finished)     &&
             (memo.m_differences.empty())                     &&
             (memo.m_second_steps < memo.m_first_steps) );
}

}  // namespace testing
}  // namespace djinterp


#endif  // floor, for now
