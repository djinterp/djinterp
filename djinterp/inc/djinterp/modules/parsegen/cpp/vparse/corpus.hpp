/*******************************************************************************
* djinterp [parsegen.vparse]                                          corpus.hpp
*
* Inputs made from a grammar, and two programs run over the same inputs and
* compared.
*   generate() walks a grammar's rules at random from its start rule, each
* choice and each repetition drawn from a seeded generator, and, past a depth
* or a length, takes each rule's shortest way out, so every walk ends. Each
* derivation is then copied with one character deleted, inserted or replaced:
* a near-miss, for the inputs a grammar should refuse. Derived is not
* accepted: read as a PEG, ordered choice and greedy repetition can refuse a
* string the rules derive, which is one of the things a corpus is for.
*   compare() runs two programs over a corpus and names every input they say
* different things of: one matches and the other does not, one reads further,
* or one finishes where the other runs out of steps. Two programs "agree" over
* a corpus when it names none.
*   The generator is splitmix64 and its draws are reduced here, so one seed
* gives one corpus on every platform and at every language level.
*
* HOW TO USE
* ----------
*   Fill in a DSettings, generate inputs from a grammar - derivations and their
* near-misses - and run two programs over them to compare.
*
* OPTIONS
* -------
*   DSettings: how many walks a generation makes, the depth and length they keep
* to, the repeats and near-misses each gives, and the seed, chosen at run time
* for each call.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parsegen/cpp/vparse/corpus.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.17
*                                                            revised: 2027.01.01
*******************************************************************************/

#ifndef DJINTERP_PARSEGEN_VPARSE_CORPUS_HPP
#define DJINTERP_PARSEGEN_VPARSE_CORPUS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error, as
// the vparse headers it stands on are.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "./ebnf.hpp"     // ebnf::rules, the tree a walk follows
#include "./peg.hpp"      // peg::program
#include "./ruleset.hpp"  // DRuleset
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP
NS_PARSEGEN
NS_VPARSE

// corpus
//   namespace: inputs made from a grammar, and differential runs over them.
namespace corpus
{

// DSettings
//   struct: how a corpus is made: how many walks, how deep a walk goes in
// rules before it takes the shortest way out, how long a walk's text grows
// before it does the same, how many times a repetition repeats at most, how
// many near-misses each walk is copied to, and the seed.
struct DSettings
{
    std::size_t      m_walks   = 50u;
    std::size_t      m_depth   = 8u;
    std::size_t      m_length  = 256u;
    std::size_t      m_repeats = 3u;
    std::size_t      m_misses  = 1u;
    re_std::uint64_t m_seed    = 1u;
};

// DSample
//   struct: one input of a corpus: its text, and whether a walk derived it
// or it is a near-miss copied from one.
struct DSample
{
    std::string m_text;
    bool        m_derived = true;
};

// DVerdict
//   struct: what one program said of one input: whether it matched, how far
// it read, how many steps it took, and whether it finished within the step
// limit.
struct DVerdict
{
    bool        m_ok       = false;
    std::size_t m_consumed = 0u;
    long        m_steps    = 0;
    bool        m_finished = true;
};

// DDifference
//   struct: an input two programs said different things of, by its place in
// the corpus, and what each said.
struct DDifference
{
    std::size_t m_index = 0u;
    DVerdict    m_first;
    DVerdict    m_second;
};

// DComparison
//   struct: two programs over one corpus: how many inputs, how many both
// matched, the inputs they said different things of, in corpus order, and
// each program's steps over the whole corpus.
struct DComparison
{
    std::size_t              m_inputs       = 0u;
    std::size_t              m_matched      = 0u;
    std::vector<DDifference> m_differences;
    long                     m_first_steps  = 0;
    long                     m_second_steps = 0;
};

/**
 * @brief Makes a corpus from a grammar EBNF's frontend read.
 *
 * @note A rule with no way out - every alternative reaches it again before
 *       any text - cannot be walked, and is left out of each walk's choices;
 *       a start rule with none gives no walks at all.
 *
 * @param[in] _rules     the grammar's rules, the first the start rule.
 * @param[in] _settings  how to make it.
 * @return the walks' texts and their near-misses, each text once, in the
 *         order first made.
 */
std::vector<DSample> generate(
    const ebnf::DRules& _rules,
    const DSettings&    _settings
);

/**
 * @brief Makes a corpus from a grammar in the metacircular notation.
 *
 * @param[in] _grammar   the grammar, the first rule the start rule.
 * @param[in] _settings  how to make it.
 * @return the corpus generate() makes from the same rules, as EBNF's tree
 *         spells them.
 */
std::vector<DSample> generate(
    const DRuleset&  _grammar,
    const DSettings& _settings
);

/**
 * @brief Runs two programs over one corpus, and names the inputs they say
 *        different things of.
 *
 * @param[in] _first       a program.
 * @param[in] _second      another, of the same language or not.
 * @param[in] _inputs      the corpus.
 * @param[in] _step_limit  the steps either may take over one input.
 * @return each difference, and each program's steps.
 */
DComparison compare(
    const peg::DProgram&            _first,
    const peg::DProgram&            _second,
    const std::vector<std::string>& _inputs,
    long                            _step_limit
);

/**
 * @brief Runs one program over one input.
 *
 * @param[in] _program     the program.
 * @param[in] _input       the input.
 * @param[in] _step_limit  the steps it may take.
 * @return what it said.
 */
DVerdict judge(
    const peg::DProgram& _program,
    const std::string&   _input,
    long                 _step_limit
);

}  // namespace corpus

NS_END  // vparse
NS_END  // parsegen
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSEGEN_VPARSE_CORPUS_HPP
