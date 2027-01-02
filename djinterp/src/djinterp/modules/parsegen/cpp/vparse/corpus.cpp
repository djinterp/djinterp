/*******************************************************************************
* djinterp [parsegen.vparse]                                          corpus.cpp
*
* Definitions for `corpus.hpp`.
*   A walk's shortest way out is measured in rules, not characters: a rule's
* height is the fewest rules, one inside the next, that any derivation of it
* must expand, found by a fixpoint that starts every rule at "no way out" and
* lowers each to what its body gives until none moves. Past the depth or the
* length a walk takes, at each choice, the alternative of least height, and
* no repetition and no option: each rule it then enters is lower than the one
* it left, so the walk ends however the rules recurse.
*   The generator's draws are reduced by remainder. Its bias, for the small
* ranges drawn here, is below one part in 2^50, and the remainder is the same
* on every platform, as std::uniform_int_distribution's results are not.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/parsegen/cpp/vparse/corpus.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.17
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "djinterp/modules/parsegen/cpp/vparse/corpus.hpp"  // corresponding header
#if D_ENV_LANG_IS_CPP11_OR_HIGHER  // the floor its header has

// std
#include <algorithm>  // std::max, std::min, std::sort, std::unique
#include <cstddef>    // std::size_t
#include <map>        // std::map
#include <memory>     // std::make_shared
#include <set>        // std::set
#include <string>     // std::string
#include <utility>    // std::make_pair
#include <vector>     // std::vector
// djinterp
#include "djinterp/modules/parse/cpp/parse.hpp"  // DParseState


NS_DJINTERP
NS_PARSEGEN
NS_VPARSE

namespace corpus
{

namespace
{

// NONE
//   constant: the height of a rule, or a node, with no way out.
const std::size_t NONE = static_cast<std::size_t>(-1);

// LETTERS
//   constant: what a walk draws `.` from in a grammar that names no
// character at all.
const char* const LETTERS = "abcdefghijklmnopqrstuvwxyz0123456789";

// DWalker
//   struct: one corpus being made: the rules and their places by name, each
// rule's height, the characters the grammar names, how to walk, and the
// generator's state.
struct DWalker
{
    const ebnf::DRules*                m_rules = nullptr;
    std::map<std::string, std::size_t> m_index;
    std::vector<std::size_t>           m_heights;
    std::string                        m_alphabet;
    const DSettings*                   m_how   = nullptr;
    re_std::uint64_t                   m_state = 0u;
};

/**
 * @brief Draws the generator's next value: splitmix64 (Steele, Lea and
 *        Flood, 2014).
 *
 * @param[in,out] _walker  the corpus being made; its state advances.
 * @return 64 bits.
 */
re_std::uint64_t next(
    DWalker& _walker
)
{
    re_std::uint64_t mixed = (_walker.m_state += 0x9E3779B97F4A7C15ull);

    mixed = (mixed ^ (mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
    mixed = (mixed ^ (mixed >> 27)) * 0x94D049BB133111EBull;

    return mixed ^ (mixed >> 31);
}

/**
 * @brief Draws a number below a bound.
 *
 * @param[in,out] _walker  the corpus being made; its state advances.
 * @param[in]     _bound   the bound; at least 1.
 * @return a number from 0 to `_bound - 1`.
 */
std::size_t below(
    DWalker&    _walker,
    std::size_t _bound
)
{
    return static_cast<std::size_t>(next(_walker) %
                                    static_cast<re_std::uint64_t>(_bound));
}

// raised
//   function: a height one rule higher, where it has one.
std::size_t raised(
    std::size_t _height
)
{
    return (_height == NONE) ? NONE
                             : _height + 1u;
}

// height_of
//   function: a node's height, by the rules' heights as they stand.
std::size_t height_of(
    const ebnf::DNode& _node,
    const DWalker&     _walker
)
{
    std::size_t out = 0u;

    switch (_node.m_kind)
    {
        // text, or nothing at all
        case ebnf::N_LIT:
        case ebnf::N_ANY:
        case ebnf::N_OPT:
        case ebnf::N_STAR:
        case ebnf::N_NOT:
            break;

        // a class with no member matches nothing
        case ebnf::N_SET:
            out = _node.m_text.empty() ? NONE
                                       : 0u;
            break;

        // a rule, one higher; a rule nothing defines has no way out
        case ebnf::N_REF:
        {
            const auto found = _walker.m_index.find(_node.m_text);

            out = (found == _walker.m_index.end())
                      ? NONE
                      : raised(_walker.m_heights[found->second]);
            break;
        }

        // every part, so the highest of them
        case ebnf::N_SEQ:
            // part by part
            for (const ebnf::DNodePtr& kid : _node.m_kids)
            {
                out = (std::max)(out,
                                 height_of(*kid,
                                           _walker));
            }
            break;

        // any one of them, so the lowest
        case ebnf::N_CHOICE:
            out = NONE;

            // alternative by alternative
            for (const ebnf::DNodePtr& kid : _node.m_kids)
            {
                out = (std::min)(out,
                                 height_of(*kid,
                                           _walker));
            }
            break;

        // at least once
        case ebnf::N_PLUS:
            out = _node.m_kids.empty() ? 0u
                                       : height_of(*_node.m_kids[0],
                                                   _walker);
            break;

        default:
            out = NONE;
            break;
    }

    return out;
}

void walk(
    DWalker&           _walker,
    const ebnf::DNode& _node,
    std::size_t        _depth,
    std::string&       _out
);

/**
 * @brief Picks the alternative of a choice a walk takes.
 *
 * @param[in,out] _walker  the corpus being made, whose generator draws.
 * @param[in]     _node    the choice; one alternative at least ends.
 * @param[in]     _cheap   whether the walk is past its depth or length.
 * @return the alternative: past the limits the first of the lowest that end,
 *         else any that ends, drawn.
 */
std::size_t choose(
    DWalker&           _walker,
    const ebnf::DNode& _node,
    bool               _cheap
)
{
    std::vector<std::size_t> ways;
    std::size_t              lowest = NONE;

    // the alternatives that end, and the height of the lowest
    for (std::size_t at = 0u; at < _node.m_kids.size(); at++)
    {
        const std::size_t height = height_of(*_node.m_kids[at],
                                             _walker);

        // an alternative with no way out is never taken
        if (height != NONE)
        {
            ways.push_back(at);
            lowest = (std::min)(lowest,
                                height);
        }
    }

    // within the limits, any that ends
    if (!_cheap)
    {
        return ways[below(_walker,
                          ways.size())];
    }

    // past the depth or the length, the first of the lowest, in order
    for (const std::size_t way : ways)
    {
        // the first that low
        if (height_of(*_node.m_kids[way],
                      _walker) == lowest)
        {
            return way;
        }
    }

    return ways[0];
}

/**
 * @brief Walks a repetition: up to the repeats, or once for `+`, and no more
 *        than must be past the limits.
 *
 * @param[in,out] _walker  the corpus being made.
 * @param[in]     _node    the star or the plus.
 * @param[in]     _depth   how many rules the walk is inside.
 * @param[in]     _cheap   whether the walk is past its depth or length.
 * @param[in,out] _out     the text so far.
 */
void repeat(
    DWalker&           _walker,
    const ebnf::DNode& _node,
    std::size_t        _depth,
    bool               _cheap,
    std::string&       _out
)
{
    const bool        ends  = (height_of(*_node.m_kids[0],
                                         _walker) != NONE);
    const std::size_t least = (_node.m_kind == ebnf::N_PLUS) ? 1u
                                                             : 0u;
    const std::size_t most  = (std::max)(least,
                                         _walker.m_how->m_repeats);
    const std::size_t times = (!ends)  ? 0u
                            : _cheap   ? least
                                       : least +
                                         below(_walker,
                                               most - least + 1u);

    // each round, while the text is short enough for another
    for (std::size_t round = 0u; round < times; round++)
    {
        // the length reached: no more rounds than must be
        if ( (round >= least) &&
             (_out.size() >= _walker.m_how->m_length) )
        {
            break;
        }

        walk(_walker,
             *_node.m_kids[0],
             _depth,
             _out);
    }

    return;
}

/**
 * @brief Walks one node at random, appending the text it derives.
 *
 * @param[in,out] _walker  the corpus being made.
 * @param[in]     _node    the node; its height is not NONE, so it ends.
 * @param[in]     _depth   how many rules the walk is inside.
 * @param[in,out] _out     the text so far.
 */
void walk(
    DWalker&           _walker,
    const ebnf::DNode& _node,
    std::size_t        _depth,
    std::string&       _out
)
{
    const bool cheap = ( (_depth >= _walker.m_how->m_depth) ||
                         (_out.size() >= _walker.m_how->m_length) );

    switch (_node.m_kind)
    {
        case ebnf::N_LIT:
            _out += _node.m_text;
            break;

        case ebnf::N_ANY:
            _out += _walker.m_alphabet[below(_walker,
                                             _walker.m_alphabet.size())];
            break;

        case ebnf::N_SET:
            _out += _node.m_text[below(_walker,
                                       _node.m_text.size())];
            break;

        // into the rule, one deeper
        case ebnf::N_REF:
        {
            const std::size_t at = _walker.m_index.at(_node.m_text);

            walk(_walker,
                 *(*_walker.m_rules)[at].second,
                 _depth + 1u,
                 _out);
            break;
        }

        // each part in order
        case ebnf::N_SEQ:
            // part by part
            for (const ebnf::DNodePtr& kid : _node.m_kids)
            {
                walk(_walker,
                     *kid,
                     _depth,
                     _out);
            }
            break;

        // the lowest way out, or any way out at all
        case ebnf::N_CHOICE:
            walk(_walker,
                 *_node.m_kids[choose(_walker,
                                      _node,
                                      cheap)],
                 _depth,
                 _out);
            break;

        // taken half the time, until the walk is past its depth or length,
        // where what it holds can end
        case ebnf::N_OPT:
        {
            const bool ends = (height_of(*_node.m_kids[0],
                                         _walker) != NONE);

            // within the limits, an option that ends, and the draw for it
            if ( (!cheap)  &&
                 (ends)    &&
                 (below(_walker,
                        2u) == 1u) )
            {
                walk(_walker,
                     *_node.m_kids[0],
                     _depth,
                     _out);
            }

            break;
        }

        // up to the repeats, or once for `+`, and none past the limits
        case ebnf::N_STAR:
        case ebnf::N_PLUS:
            repeat(_walker,
                   _node,
                   _depth,
                   cheap,
                   _out);
            break;

        // a predicate derives no text
        default:
            break;
    }

    return;
}

/**
 * @brief Copies a text with one character deleted, inserted or replaced.
 *
 * @param[in,out] _walker  the corpus being made.
 * @param[in]     _text    the text.
 * @return the copy; an empty text can only gain a character.
 */
std::string near_miss(
    DWalker&           _walker,
    const std::string& _text
)
{
    std::string       out  = _text;
    const std::size_t kind = _text.empty() ? 1u
                                           : below(_walker,
                                                   3u);
    const char        with =
        _walker.m_alphabet[below(_walker,
                                 _walker.m_alphabet.size())];

    // delete, insert, or replace
    if (kind == 0u)
    {
        out.erase(below(_walker,
                        out.size()),
                  1u);
    }
    else if (kind == 1u)
    {
        out.insert(below(_walker,
                         out.size() + 1u),
                   1u,
                   with);
    }
    else
    {
        const std::size_t at = below(_walker,
                                     out.size());

        // a replacement that changes the character, where one can
        if ( (out[at] == with) &&
             (_walker.m_alphabet.size() > 1u) )
        {
            const std::size_t was  = _walker.m_alphabet.find(with);
            const std::size_t size = _walker.m_alphabet.size();

            out[at] = _walker.m_alphabet[(was + 1u) % size];
        }
        else
        {
            out[at] = with;
        }
    }

    return out;
}

/**
 * @brief Gathers every character a grammar names, in literals and classes.
 *
 * @param[in]     _node  a node of it.
 * @param[in,out] _seen  the characters so far.
 */
void gather(
    const ebnf::DNode& _node,
    std::set<char>&    _seen
)
{
    // a literal's characters, or a class's members
    if ( (_node.m_kind == ebnf::N_LIT) ||
         (_node.m_kind == ebnf::N_SET) )
    {
        _seen.insert(_node.m_text.begin(),
                     _node.m_text.end());
    }

    // and the nodes below
    for (const ebnf::DNodePtr& kid : _node.m_kids)
    {
        gather(*kid,
               _seen);
    }

    return;
}

/**
 * @brief Makes a node of a kind.
 *
 * @param[in] _kind  the kind.
 * @param[in] _text  its text.
 * @return the node, with no children.
 */
ebnf::DNodePtr node_of(
    int                _kind,
    const std::string& _text = std::string()
)
{
    ebnf::DNodePtr out = std::make_shared<ebnf::DNode>();

    out->m_kind = _kind;
    out->m_text = _text;

    return out;
}

/**
 * @brief Lowers each rule's height until none moves: the fewest rules a walk
 *        from it must enter to end.
 *
 * @param[in,out] _walker  the corpus being made, its heights all NONE at
 *                         first.
 * @param[in]     _rules   the rules.
 */
void settle_heights(
    DWalker&            _walker,
    const ebnf::DRules& _rules
)
{
    bool moved = true;

    // the heights, lowered until none moves
    while (moved)
    {
        moved = false;

        // each rule, by its body as the others now stand
        for (std::size_t at = 0u; at < _rules.size(); at++)
        {
            const std::size_t height = _rules[at].second
                                           ? height_of(*_rules[at].second,
                                                       _walker)
                                           : NONE;

            // lower than it was
            if (height < _walker.m_heights[at])
            {
                _walker.m_heights[at] = height;
                moved                 = true;
            }
        }
    }

    return;
}

}  // anonymous namespace

/*
generate
  From EBNF's rules: the heights first, by fixpoint; then the walks, each a
fresh text from the start rule, and its near-misses after it, a text kept only
the first time it is made.
*/
std::vector<DSample> generate(
    const ebnf::DRules& _rules,
    const DSettings&    _settings
)
{
    std::vector<DSample>  out;
    DWalker               w;
    std::set<char>        seen;
    std::set<std::string> kept;

    w.m_rules = &_rules;
    w.m_how   = &_settings;
    w.m_state = _settings.m_seed;
    w.m_heights.assign(_rules.size(),
                       NONE);

    // each rule by name, the first of a name where two share it, and every
    // character the grammar names
    for (std::size_t at = 0u; at < _rules.size(); at++)
    {
        (void)w.m_index.insert(std::make_pair(_rules[at].first,
                                              at));

        // a rule with a body
        if (_rules[at].second)
        {
            gather(*_rules[at].second,
                   seen);
        }
    }

    w.m_alphabet = seen.empty() ? std::string(LETTERS)
                                : std::string(seen.begin(),
                                              seen.end());

    settle_heights(w,
                   _rules);

    // nothing to walk from
    if ( (_rules.empty()) ||
         (w.m_heights[0] == NONE) )
    {
        return out;
    }

    // a text, kept the first time it is made
    const auto keep = [&out, &kept](const std::string& _text,
                                    bool               _derived)
    {
        // a text made before
        if (!kept.insert(_text).second)
        {
            return;
        }

        DSample one;

        one.m_text    = _text;
        one.m_derived = _derived;
        out.push_back(one);

        return;
    };

    // each walk, and its near-misses
    for (std::size_t round = 0u; round < _settings.m_walks; round++)
    {
        std::string text;

        walk(w,
             *_rules[0].second,
             0u,
             text);
        keep(text,
             true);

        // each near-miss of it
        for (std::size_t miss = 0u; miss < _settings.m_misses; miss++)
        {
            keep(near_miss(w,
                           text),
                 false);
        }
    }

    return out;
}

/*
generate
  From the notation's rules, as EBNF's tree spells them: a rule a choice of its
alternatives, an alternative a sequence of its terms, and a starred term a
repetition of it.
*/
std::vector<DSample> generate(
    const DRuleset&  _grammar,
    const DSettings& _settings
)
{
    ebnf::DRules tree;

    // each rule
    for (const DRule& each : _grammar.m_rules)
    {
        ebnf::DNodePtr choice = node_of(ebnf::N_CHOICE);

        // each alternative
        for (const std::vector<DTerm>& alt : each.m_alts)
        {
            ebnf::DNodePtr sequence = node_of(ebnf::N_SEQ);

            // each term, as the node it is
            for (const DTerm& part : alt)
            {
                ebnf::DNodePtr one;

                // the kind of term
                if (part.m_kind == T_CHAR)
                {
                    one = node_of(ebnf::N_LIT,
                                  std::string(1u,
                                              part.m_ch));
                }
                else if (part.m_kind == T_SET)
                {
                    one = node_of(ebnf::N_SET,
                                  part.m_set);
                }
                else if (part.m_kind == T_REF)
                {
                    one = node_of(ebnf::N_REF,
                                  part.m_ref);
                }
                else
                {
                    one = node_of(ebnf::N_ANY);
                }

                // a starred term is a repetition of it
                if (part.m_star)
                {
                    ebnf::DNodePtr repeated = node_of(ebnf::N_STAR);

                    repeated->m_kids.push_back(one);
                    one = repeated;
                }

                sequence->m_kids.push_back(one);
            }

            choice->m_kids.push_back(sequence);
        }

        tree.push_back(std::make_pair(each.m_name,
                                      choice));
    }

    return generate(tree,
                    _settings);
}

/*
judge
  One run, on a machine of its own with the given limit, untraced. A run that
finished is one the machine halted - a MATCH, or a failure with nowhere to
go back to - rather than one the step limit stopped.
*/
DVerdict judge(
    const peg::DProgram& _program,
    const std::string&   _input,
    long                 _step_limit
)
{
    static const DOpSet ops = peg::make_ops();
    DVerdict            out;
    DParseState<char>   state(_input.data(),
                              _input.size(),
                              0);
    DMachine             m;

    m.m_step_limit = _step_limit;

    out.m_ok       = peg::run(m,
                              state,
                              _program,
                              ops);
    out.m_consumed = out.m_ok ? state.m_offset
                              : 0u;
    out.m_steps    = m.m_steps;
    out.m_finished = m.m_halted;

    return out;
}

/*
compare
  Both programs over every input, in corpus order; an input is a difference
when either the verdict, the length read, or having finished differs.
*/
DComparison compare(
    const peg::DProgram&            _first,
    const peg::DProgram&            _second,
    const std::vector<std::string>& _inputs,
    long                            _step_limit
)
{
    DComparison out;

    out.m_inputs = _inputs.size();

    // input by input
    for (std::size_t at = 0u; at < _inputs.size(); at++)
    {
        DDifference one;

        one.m_index  = at;
        one.m_first  = judge(_first,
                             _inputs[at],
                             _step_limit);
        one.m_second = judge(_second,
                             _inputs[at],
                             _step_limit);

        out.m_first_steps  += one.m_first.m_steps;
        out.m_second_steps += one.m_second.m_steps;
        out.m_matched      += ( (one.m_first.m_ok) &&
                                (one.m_second.m_ok) ) ? 1u : 0u;

        // the two said different things
        if ( (one.m_first.m_ok != one.m_second.m_ok)              ||
             (one.m_first.m_consumed != one.m_second.m_consumed)  ||
             (one.m_first.m_finished != one.m_second.m_finished) )
        {
            out.m_differences.push_back(one);
        }
    }

    return out;
}

}  // namespace corpus

NS_END  // vparse
NS_END  // parsegen
NS_END  // djinterp


#endif  // floor, for now
