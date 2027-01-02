/*******************************************************************************
* djinterp [tools]                                                      dmatch.c
*
* Selector matching:
*   Right-to-left evaluation of a complex selector.  The descendant and
* general-sibling combinators backtrack, because more than one ancestor or
* earlier sibling may satisfy the compound to their left; child and adjacent
* do not, because exactly one candidate exists.
*   Names are compared by resolving the sheet's interned identifier to text
* and finding it in the tree's table.  Sharing one table between sheet and
* tree would make this an integer compare; that is the obvious next
* optimisation and is not done here, because a shared table outlives both and
* the lifetime question has not been ruled on.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dmatch.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dmatch.h"  // corresponding header
// std
#include <limits.h>  // LONG_MAX
#include <stdlib.h>  // malloc, calloc, free
#include <string.h>  // strcmp, strncmp, strlen, strstr, strspn, strcspn,
                     // memcmp, memcpy


/**
 * @brief Compares a sheet's name with a tree's: as symbols when the sheet is
 *        bound to the tree's table, as text otherwise.
 *
 * @param[in] _sheet    the sheet.
 * @param[in] _tree     the node tree.
 * @param[in] _bound    whether the sheet is bound to the tree's symbol table.
 * @param[in] _simple   the simple selector.
 * @param[in] _tree_id  the tree's symbol for the name.
 * @return true when they name the same; false otherwise.
 */
static
bool
d_internal_same_name(
    const struct dj_dss_sheet*  _sheet,
    struct dj_node_tree*        _tree,
    bool                        _bound,
    const struct dj_dss_simple* _simple,
    uint32_t                    _tree_id
)
{
    // an unnamed part, or an unnamed node, matches no name
    if ( (_simple->name == D_DSS_NO_INDEX) ||
         (_tree_id == D_DSS_NO_INDEX) )
    {
        return false;
    }

    // one table: a name is its symbol, and equal names are equal integers
    if (_bound)
    {
        return (_simple->symbol == _tree_id);
    }

    return (strcmp(d_dss_text(_sheet,
                              _simple->name),
                   d_node_name(_tree,
                               _tree_id)) == 0);
}

/**
 * @brief Whether one of a text's words, the runs that white space parts, is
 *        the word given.
 *
 * @param[in] _text    the text.
 * @param[in] _word    the word; empty, or holding white space, it is no
 *                     text's.
 * @param[in] _length  its length.
 * @return true when one is, whole; false otherwise.
 */
static
bool
d_internal_has_word(
    const char* _text,
    const char* _word,
    size_t      _length
)
{
    static const char blanks[] = " \t\r\n\f";

    const char* at = _text + strspn(_text,
                                    blanks);

    // each word, to the text's end
    while (*at)
    {
        const size_t run = strcspn(at,
                                   blanks);

        if ( (run == _length) &&
             (memcmp(at,
                     _word,
                     run) == 0) )
        {
            return true;
        }

        at += run;
        at += strspn(at,
                     blanks);
    }

    return false;
}

/**
 * @brief Evaluates one attribute predicate against a node.
 *
 * @param[in] _sheet   the sheet.
 * @param[in] _tree    the node tree.
 * @param[in] _bound   whether the sheet is bound to the tree's symbol table.
 * @param[in] _node    the node.
 * @param[in] _simple  the simple selector.
 * @return true when the predicate holds; false otherwise.
 *
 * A numeric operator on a non-numeric value never matches, rather than
 * comparing as text: the two readings disagree and the silent one is the wrong
 * one to pick.
 *
 * The operators on text are those of Selectors Level 4: an empty prefix,
 * suffix or substring matches nothing.
 *
 * Long as a dispatch on the predicate's operator is, each operator compared on
 * numbers or on text in a few lines.
 */
static
bool
d_internal_attribute_matches(
    const struct dj_dss_sheet*  _sheet,
    struct dj_node_tree*        _tree,
    bool                        _bound,
    const struct dj_node*       _node,
    const struct dj_dss_simple* _simple
)
{
    // the node's attributes
    for (uint32_t at = 0; at < _node->attribute_count; ++at)
    {
        const struct dj_node_attribute* const attribute =
            d_node_attribute_at(_tree,
                                _node->first_attribute + at);

        if (!attribute)
        {
            continue;
        }

        // only the one the selector names
        if (!d_internal_same_name(_sheet,
                                  _tree,
                                  _bound,
                                  _simple,
                                  attribute->name))
        {
            continue;
        }

        // [name] asks only that it be there
        if (_simple->op == D_DSS_ATTR_PRESENCE)
        {
            return true;
        }

        // a numeric test needs a numeric value
        if (_simple->numeric)
        {
            if (!attribute->numeric)
            {
                return false;
            }

            // each operator on numbers
            switch (_simple->op)
            {
                case D_DSS_ATTR_EQUAL:
                    return (attribute->number == _simple->number);
                case D_DSS_ATTR_NOT_EQUAL:
                    return (attribute->number != _simple->number);
                case D_DSS_ATTR_LESS:
                    return (attribute->number <  _simple->number);
                case D_DSS_ATTR_LESS_EQUAL:
                    return (attribute->number <= _simple->number);
                case D_DSS_ATTR_GREATER:
                    return (attribute->number >  _simple->number);
                case D_DSS_ATTR_GREATER_EQUAL:
                    return (attribute->number >= _simple->number);
                default:
                    return false;
            }
        }

        const char* const want = d_dss_text(_sheet,
                                            _simple->value);
        const char* const have = d_node_text(_tree,
                                             attribute->value);

        const size_t want_length = strlen(want);
        const size_t have_length = strlen(have);

        // and on text
        switch (_simple->op)
        {
            case D_DSS_ATTR_EQUAL:
                return (strcmp(have,
                               want) == 0);
            case D_DSS_ATTR_NOT_EQUAL:
                return (strcmp(have,
                               want) != 0);
            case D_DSS_ATTR_PREFIX:
                return ( (want_length > 0)             &&
                         (want_length <= have_length)  &&
                         (strncmp(have,
                                  want,
                                  want_length) == 0) );
            case D_DSS_ATTR_SUFFIX:
                return ( (want_length > 0)             &&
                         (want_length <= have_length)  &&
                         (strcmp(have + (have_length - want_length),
                                 want) == 0) );
            case D_DSS_ATTR_SUBSTRING:
                return ( (want_length > 0) &&
                         (strstr(have,
                                 want) != NULL) );
            case D_DSS_ATTR_WORD:
                return d_internal_has_word(have,
                                           want,
                                           want_length);
            case D_DSS_ATTR_LANG:
                // the value itself, or it and a hyphen: en finds en-US
                return ( (strncmp(have,
                                  want,
                                  want_length) == 0) &&
                         ( (have[want_length] == 0) ||
                           (have[want_length] == '-') ) );
            default:
                return false;
        }
    }

    return false;
}

/**
 * @brief Whether a one-based position is An+B for some n >= 0.
 *
 * @param[in] _a         A.
 * @param[in] _b         B.
 * @param[in] _position  the position, from 1.
 * @return true when it is; false otherwise.
 */
static
bool
d_internal_nth_holds(
    int32_t _a,
    int32_t _b,
    long    _position
)
{
    // A of zero is a single position
    if (_a == 0)
    {
        return (_position == (long)_b);
    }

    const long offset = _position - (long)_b;

    // n = offset / A must be a whole number, and not negative
    return ( ((offset % (long)_a) == 0) &&
             ((offset / (long)_a) >= 0) );
}

/**
 * @brief Counts a node's present siblings on one side of it.
 *
 * @param[in] _tree       the node tree.
 * @param[in] _node       the node.
 * @param[in] _same_type  whether only siblings of its type count.
 * @param[in] _after      whether to count those after it, not those before.
 * @param[in] _most       the count to stop at: 1 where one is enough.
 * @return how many there are, `_most` at most.
 *
 * Position is document position, so an absent node - a placeholder for
 * something the file does not carry - is not a sibling for this purpose.
 */
static
long
d_internal_siblings(
    struct dj_node_tree*  _tree,
    const struct dj_node* _node,
    bool                  _same_type,
    bool                  _after,
    long                  _most
)
{
    long     count = 0;
    uint32_t at    = (_after) ? _node->next_sibling : _node->previous_sibling;

    // away from the node, until there are enough
    while ( (count < _most) &&
            (at != D_DSS_NO_INDEX) )
    {
        const struct dj_node* const other = d_node_at(_tree,
                                                      at);

        // only present siblings, of its type when asked
        if ( (other->present) &&
             ( (!_same_type) ||
               (other->type == _node->type) ) )
        {
            ++count;
        }

        at = (_after) ? other->next_sibling : other->previous_sibling;
    }

    return count;
}

// forward declarations
/**
 * @brief Whether a relative selector, anchored at a node, finds a match.
 *
 * @param[in] _sheet     the sheet.
 * @param[in] _tree      the node tree.
 * @param[in] _anchor    the anchor's index.
 * @param[in] _selector  the selector's index.
 * @return true when it does; false otherwise.
 */
static
bool
d_internal_has(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _anchor,
    uint32_t                   _selector
);

/**
 * @brief :not holds when no argument selector matches, :is when one does, :has
 *        when one of its relative selectors finds a match anchored at the node.
 *
 * @param[in] _sheet       the sheet.
 * @param[in] _tree        the node tree.
 * @param[in] _node_index  the node's index.
 * @param[in] _simple      the simple selector.
 * @return true when the pseudo-class holds; false otherwise.
 */
static
bool
d_internal_functional_matches(
    const struct dj_dss_sheet*  _sheet,
    struct dj_node_tree*        _tree,
    uint32_t                    _node_index,
    const struct dj_dss_simple* _simple
)
{
    const bool has = (_simple->pseudo == D_DSS_PSEUDO_HAS);
    const bool is  = (_simple->pseudo == D_DSS_PSEUDO_IS);

    // each selector given to :not, :is or :has
    for (uint32_t at = 0; at < _simple->argument_count; ++at)
    {
        const uint32_t selector = _simple->first_argument + at;
        const bool     hit      = has
            ? d_internal_has(_sheet,
                             _tree,
                             _node_index,
                             selector)
            : d_match_selector(_sheet,
                               _tree,
                               _node_index,
                               selector);

        // a match settles it: true for :is and :has, false for :not
        if (hit)
        {
            return ( (has) ||
                     (is) );
        }
    }

    return !( (has) ||
              (is) );
}

/**
 * @brief Evaluates a pseudo-class: the functional three by their selector
 *        arguments, the structural ones by the node's position among its
 *        present siblings.
 *
 * @param[in] _sheet       the sheet.
 * @param[in] _tree        the node tree.
 * @param[in] _node_index  the node's index.
 * @param[in] _simple      the simple selector.
 * @return true when the pseudo-class holds; false otherwise, and for every
 *         structural one on a root.
 *
 * A root node has no siblings, so every structural pseudo-class is false there;
 * the functional ones still apply.
 */
static
bool
d_internal_pseudo_matches(
    const struct dj_dss_sheet*  _sheet,
    struct dj_node_tree*        _tree,
    uint32_t                    _node_index,
    const struct dj_dss_simple* _simple
)
{
    const struct dj_node* const node = d_node_at(_tree,
                                                 _node_index);
    const bool                  same =
        ( (_simple->pseudo == D_DSS_PSEUDO_FIRST_OF_TYPE) ||
          (_simple->pseudo == D_DSS_PSEUDO_LAST_OF_TYPE) );

    // no node matches nothing
    if (!node)
    {
        return false;
    }

    // a pseudo-class with arguments is functional
    if (_simple->argument_count > 0u)
    {
        return d_internal_functional_matches(_sheet,
                                             _tree,
                                             _node_index,
                                             _simple);
    }

    // the root has no position among siblings
    if (node->parent == D_DSS_NO_INDEX)
    {
        return false;
    }

    // each structural pseudo-class; only the two that count need them all
    switch (_simple->pseudo)
    {
        case D_DSS_PSEUDO_FIRST_CHILD:
        case D_DSS_PSEUDO_FIRST_OF_TYPE:
            return (d_internal_siblings(_tree,
                                        node,
                                        same,
                                        false,
                                        1) == 0);

        case D_DSS_PSEUDO_LAST_CHILD:
        case D_DSS_PSEUDO_LAST_OF_TYPE:
            return (d_internal_siblings(_tree,
                                        node,
                                        same,
                                        true,
                                        1) == 0);

        case D_DSS_PSEUDO_ONLY_CHILD:
            return ( (d_internal_siblings(_tree,
                                          node,
                                          same,
                                          false,
                                          1) == 0) &&
                     (d_internal_siblings(_tree,
                                          node,
                                          same,
                                          true,
                                          1) == 0) );

        case D_DSS_PSEUDO_NTH_CHILD:
            return d_internal_nth_holds(_simple->nth_a,
                                        _simple->nth_b,
                                        d_internal_siblings(_tree,
                                                            node,
                                                            same,
                                                            false,
                                                            LONG_MAX) + 1);

        case D_DSS_PSEUDO_NTH_LAST_CHILD:
            return d_internal_nth_holds(_simple->nth_a,
                                        _simple->nth_b,
                                        d_internal_siblings(_tree,
                                                            node,
                                                            same,
                                                            true,
                                                            LONG_MAX) + 1);

        default:
            return false;
    }
}

// D_INTERNAL_MATCH_PLAIN
//   constant (internal): a compound's simple selectors that the node answers,
// with its ancestors at most.
#define D_INTERNAL_MATCH_PLAIN 1u

// D_INTERNAL_MATCH_LOOKS
//   constant (internal): a compound's simple selectors that hold a :has, which
// may walk every node after this one.
#define D_INTERNAL_MATCH_LOOKS 2u

/**
 * @brief Whether the simple selectors of a compound hold on a node: those of
 *        one kind, or all of them.
 *
 * @param[in] _sheet       the sheet.
 * @param[in] _tree        the node tree.
 * @param[in] _node_index  the node's index.
 * @param[in] _compound    the compound's index.
 * @param[in] _kinds       `D_INTERNAL_MATCH_PLAIN`, `D_INTERNAL_MATCH_LOOKS`
 *                         or both, by `|`.
 * @return true when they all do; false otherwise.
 */
static
bool
d_internal_compound_holds(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _node_index,
    uint32_t                   _compound,
    unsigned                   _kinds
)
{
    const struct dj_dss_compound* const compound = d_dss_compound_at(_sheet,
                                                                     _compound);

    struct dj_node* const node = d_node_at(_tree,
                                           _node_index);

    // no compound, or no node
    if ( (!compound) ||
         (!node) )
    {
        return false;
    }

    // one pointer compare per compound buys integer name tests below
    const bool bound = ( (d_dss_symbols(_sheet) != NULL) &&
                         (d_dss_symbols(_sheet) ==
                          d_node_tree_symbols(_tree)) );

    // every part of the compound must match
    for (uint32_t at = 0; at < compound->simple_count; ++at)
    {
        const struct dj_dss_simple* const simple =
            d_dss_simple_at(_sheet,
                            compound->first_simple + at);

        if (!simple)
        {
            return false;
        }

        // the kind not asked for waits for its own call
        if ((_kinds & ((simple->looks) ? D_INTERNAL_MATCH_LOOKS
                                       : D_INTERNAL_MATCH_PLAIN)) == 0u)
        {
            continue;
        }

        // each by its kind
        switch (simple->kind)
        {
            case D_DSS_SIMPLE_UNIVERSAL:
                break;

            case D_DSS_SIMPLE_TYPE:
                if (!d_internal_same_name(_sheet,
                                          _tree,
                                          bound,
                                          simple,
                                          node->type))
                {
                    return false;
                }

                break;

            case D_DSS_SIMPLE_ATTRIBUTE:
                if (!d_internal_attribute_matches(_sheet,
                                                  _tree,
                                                  bound,
                                                  node,
                                                  simple))
                {
                    return false;
                }

                break;

            case D_DSS_SIMPLE_PSEUDO_CLASS:
                if (!d_internal_pseudo_matches(_sheet,
                                               _tree,
                                               _node_index,
                                               simple))
                {
                    return false;
                }

                break;

            // classes and pseudo-elements have no host facts yet
            default:
                return false;
        }
    }

    return true;
}

/**
 * @brief Whether every simple selector of a compound holds on a node.
 *
 * @param[in] _sheet       the sheet.
 * @param[in] _tree        the node tree.
 * @param[in] _node_index  the node's index.
 * @param[in] _compound    the compound's index.
 * @return true when they all do; false otherwise.
 */
static
bool
d_internal_compound_matches(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _node_index,
    uint32_t                   _compound
)
{
    return d_internal_compound_holds(_sheet,
                                     _tree,
                                     _node_index,
                                     _compound,
                                     D_INTERNAL_MATCH_PLAIN |
                                     D_INTERNAL_MATCH_LOOKS);
}

/**
 * @brief Having matched the compound at `_step_index` on `_node_index`,
 *        satisfies everything to its left.
 *
 * @param[in] _sheet       the sheet.
 * @param[in] _tree        the node tree.
 * @param[in] _node_index  the node's index.
 * @param[in] _selector    the selector.
 * @param[in] _step_index  the step's index; D_DSS_NO_INDEX at the head.
 * @return true when the selector is satisfied; false otherwise.
 *
 * A step index of D_DSS_NO_INDEX means the head has been reached and the
 * selector is satisfied.
 *
 * Long as a dispatch on the combinator is, each walking the tree its own way.
 */
static
bool
d_internal_chain(
    const struct dj_dss_sheet*    _sheet,
    struct dj_node_tree*          _tree,
    uint32_t                      _node_index,
    const struct dj_dss_selector* _selector,
    uint32_t                      _step_index
)
{
    // no step left: the chain has matched
    if (_step_index == D_DSS_NO_INDEX)
    {
        return true;
    }

    const struct dj_dss_step* const step =
        d_dss_step_at(_sheet,
                      _selector->first_step + _step_index);

    if (!step)
    {
        return false;
    }

    // the compound to the left is the previous step's, or the head
    const uint32_t target = (_step_index == 0)
                          ? _selector->head
                          : d_dss_step_at(_sheet,
                                          _selector->first_step
                                          + _step_index - 1u)->compound;

    const uint32_t next_step = (_step_index == 0) ? D_DSS_NO_INDEX
                                                  : (_step_index - 1u);

    struct dj_node* const node = d_node_at(_tree,
                                           _node_index);

    if (!node)
    {
        return false;
    }

    // each combinator walks its own way
    switch (step->combinator)
    {
        case D_DSS_COMBINATOR_CHILD:
        {
            // the root has no parent
            if (node->parent == D_DSS_NO_INDEX)
            {
                return false;
            }

            if (!d_internal_compound_matches(_sheet,
                                             _tree,
                                             node->parent,
                                             target))
            {
                return false;
            }

            return d_internal_chain(_sheet,
                                    _tree,
                                    node->parent,
                                    _selector,
                                    next_step);
        }

        case D_DSS_COMBINATOR_DESCENDANT:
        {
            uint32_t ancestor = node->parent;

            // any ancestor may satisfy it, so a failure keeps climbing
            while (ancestor != D_DSS_NO_INDEX)
            {
                if ( (d_internal_compound_matches(_sheet,
                                                  _tree,
                                                  ancestor,
                                                  target)) &&
                     (d_internal_chain(_sheet,
                                       _tree,
                                       ancestor,
                                       _selector,
                                       next_step)) )
                {
                    return true;
                }

                struct dj_node* const up = d_node_at(_tree,
                                                     ancestor);

                ancestor = up ? up->parent : D_DSS_NO_INDEX;
            }

            return false;
        }

        case D_DSS_COMBINATOR_ADJACENT:
        {
            const uint32_t previous = node->previous_sibling;

            // the first child has no sibling before it
            if (previous == D_DSS_NO_INDEX)
            {
                return false;
            }

            if (!d_internal_compound_matches(_sheet,
                                             _tree,
                                             previous,
                                             target))
            {
                return false;
            }

            return d_internal_chain(_sheet,
                                    _tree,
                                    previous,
                                    _selector,
                                    next_step);
        }

        case D_DSS_COMBINATOR_SIBLING:
        {
            uint32_t previous = node->previous_sibling;

            // any earlier sibling may begin the rest
            while (previous != D_DSS_NO_INDEX)
            {
                if ( (d_internal_compound_matches(_sheet,
                                                  _tree,
                                                  previous,
                                                  target)) &&
                     (d_internal_chain(_sheet,
                                       _tree,
                                       previous,
                                       _selector,
                                       next_step)) )
                {
                    return true;
                }

                previous = d_node_at(_tree,
                                     previous)->previous_sibling;
            }

            return false;
        }

        default:
            return false;
    }
}

/**
 * @brief The node after `_at` in a preorder walk of the subtree rooted at
 *        `_root`, or D_DSS_NO_INDEX when the walk is done.
 *
 * @param[in] _tree  the node tree.
 * @param[in] _root  the subtree's root.
 * @param[in] _at    the index.
 * @return the next node's index; D_DSS_NO_INDEX when the walk is done.
 *
 * Iterative, so a deep tree costs no stack.
 */
static
uint32_t
d_internal_next_in_subtree(
    struct dj_node_tree* _tree,
    uint32_t             _root,
    uint32_t             _at
)
{
    const struct dj_node* node = d_node_at(_tree,
                                           _at);

    // down first
    if (node->first_child != D_DSS_NO_INDEX)
    {
        return node->first_child;
    }

    // then right, climbing until a sibling exists, never above the root
    while (_at != _root)
    {
        // the next sibling, if there is one
        if (node->next_sibling != D_DSS_NO_INDEX)
        {
            return node->next_sibling;
        }

        _at  = node->parent;
        node = d_node_at(_tree,
                         _at);
    }

    return D_DSS_NO_INDEX;
}

/**
 * @brief Satisfies a relative selector's compounds left to right from an
 *        anchor: the compound at `_part` (0 is the head) must match a node
 *        related to `_anchor` by the combinator that introduces it, and the
 *        rest must follow from there.
 *
 * @param[in] _sheet     the sheet.
 * @param[in] _tree      the node tree.
 * @param[in] _anchor    the anchor's index.
 * @param[in] _selector  the relative selector.
 * @param[in] _part      the compound's place in it; 0 is the head.
 * @return true when the rest follows; false otherwise.
 *
 * Recursion is bounded by the selector's length, not the tree's size.
 */
static
bool
d_internal_forward(
    const struct dj_dss_sheet*    _sheet,
    struct dj_node_tree*          _tree,
    uint32_t                      _anchor,
    const struct dj_dss_selector* _selector,
    uint32_t                      _part
)
{
    const struct dj_dss_step* const step = (_part == 0u)
        ? NULL
        : d_dss_step_at(_sheet,
                        _selector->first_step + _part - 1u);

    const uint32_t compound   = step ? step->compound : _selector->head;
    const uint8_t  combinator = step ? step->combinator : _selector->leading;
    const bool     last       = (_part == _selector->step_count);

    const struct dj_node* const anchor = d_node_at(_tree,
                                                   _anchor);

    // children and descendants start below the anchor, siblings beside it
    uint32_t at = ( (combinator == D_DSS_COMBINATOR_CHILD) ||
                    (combinator == D_DSS_COMBINATOR_DESCENDANT) )
                ? anchor->first_child
                : anchor->next_sibling;

    // forward through the subtree
    while (at != D_DSS_NO_INDEX)
    {
        const struct dj_node* const node = d_node_at(_tree,
                                                     at);

        if ( (node->present)                          &&
             (d_internal_compound_matches(_sheet,
                                          _tree,
                                          at,
                                          compound))  &&
             ( (last) ||
               (d_internal_forward(_sheet,
                                   _tree,
                                   at,
                                   _selector,
                                   _part + 1u)) ) )
        {
            return true;
        }

        // `+` looks at the next present sibling only
        if ( (combinator == D_DSS_COMBINATOR_ADJACENT) &&
             (node->present) )
        {
            return false;
        }

        at = (combinator == D_DSS_COMBINATOR_DESCENDANT)
           ? d_internal_next_in_subtree(_tree,
                                        _anchor,
                                        at)
           : node->next_sibling;
    }

    return false;
}

/**
 * @brief Whether a relative selector, anchored at a node, finds a match.
 *
 * @param[in] _sheet     the sheet.
 * @param[in] _tree      the node tree.
 * @param[in] _anchor    the anchor's index.
 * @param[in] _selector  the selector's index.
 * @return true when it does; false otherwise.
 */
static
bool
d_internal_has(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _anchor,
    uint32_t                   _selector
)
{
    const struct dj_dss_selector* const selector = d_dss_selector_at(_sheet,
                                                                     _selector);

    return ( (selector) &&
             (d_internal_forward(_sheet,
                                 _tree,
                                 _anchor,
                                 selector,
                                 0u)) );
}

/*
d_match_selector
  Tests one complex selector against one node.
*/
bool
d_match_selector(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _node,
    uint32_t                   _selector
)
{
    // parameter validation first
    if ( (!_sheet) ||
         (!_tree) )
    {
        return false;
    }

    const struct dj_dss_selector* const selector = d_dss_selector_at(_sheet,
                                                                     _selector);

    if (!selector)
    {
        return false;
    }

    // a selector with no steps is its head alone
    if (selector->step_count == 0)
    {
        return d_internal_compound_matches(_sheet,
                                           _tree,
                                           _node,
                                           selector->head);
    }

    const uint32_t last = selector->step_count - 1u;

    const struct dj_dss_step* const step =
        d_dss_step_at(_sheet,
                      selector->first_step + last);

    if (!step)
    {
        return false;
    }

    // rightmost first: a failure here costs nothing further.  What may walk
    // every node after this one waits until all to the left of it holds, or
    // a long list of siblings would be walked once for each of them
    return ( (d_internal_compound_holds(_sheet,
                                        _tree,
                                        _node,
                                        step->compound,
                                        D_INTERNAL_MATCH_PLAIN))  &&
             (d_internal_chain(_sheet,
                               _tree,
                               _node,
                               selector,
                               last))                             &&
             (d_internal_compound_holds(_sheet,
                                        _tree,
                                        _node,
                                        step->compound,
                                        D_INTERNAL_MATCH_LOOKS)) );
}

/*
d_match_rule
  Tests a node against a rule's selector list.  A node matches the rule when
it matches any one selector in the list.
*/
bool
d_match_rule(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _node,
    const struct dj_dss_rule*  _rule
)
{
    // a sheet, a tree and a rule, or nothing matches
    if ( (!_sheet)  ||
         (!_tree)   ||
         (!_rule) )
    {
        return false;
    }

    // a rule matches when any of its selectors does
    for (uint32_t at = 0; at < _rule->selector_count; ++at)
    {
        if (d_match_selector(_sheet,
                             _tree,
                             _node,
                             _rule->first_selector + at))
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Whether an attribute selector could match anything: a test of text
 *        needs text to look for, and a test of order a number.
 *
 * @param[in] _simple  the attribute selector.
 * @return true when it could; false when no value would pass it.
 */
static
bool
d_internal_attribute_can_match(
    const struct dj_dss_simple* _simple
)
{
    switch (_simple->op)
    {
        case D_DSS_ATTR_PREFIX:
        case D_DSS_ATTR_SUFFIX:
        case D_DSS_ATTR_SUBSTRING:
        case D_DSS_ATTR_WORD:
        case D_DSS_ATTR_LANG:
            return (!_simple->numeric);
        case D_DSS_ATTR_LESS:
        case D_DSS_ATTR_LESS_EQUAL:
        case D_DSS_ATTR_GREATER:
        case D_DSS_ATTR_GREATER_EQUAL:
            return _simple->numeric;
        default:
            return true;
    }
}

/**
 * @brief Finds a simple the matcher cannot evaluate in one selector, or an
 *        attribute selector nothing could match, looking inside the arguments
 *        of :not, :is and :has as well; nesting is bounded by the sheet.
 *
 * @param[in] _sheet     the sheet.
 * @param[in] _selector  the selector's index.
 * @return the simple selector; NULL when the matcher can evaluate them all.
 */
static
const struct dj_dss_simple*
d_internal_unsupported_in(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _selector
)
{
    const struct dj_dss_selector* const selector = d_dss_selector_at(_sheet,
                                                                     _selector);

    // the head compound, then each step's
    for (uint32_t part = 0;
         ( (selector) &&
           (part <= selector->step_count) );
         ++part)
    {
        const uint32_t compound_index = (part == 0)
            ? selector->head
            : d_dss_step_at(_sheet,
                            selector->first_step + part - 1u)
                  ->compound;
        const struct dj_dss_compound* const compound =
            d_dss_compound_at(_sheet,
                              compound_index);

        for (uint32_t k = 0; k < compound->simple_count; ++k)
        {
            const struct dj_dss_simple* const simple =
                d_dss_simple_at(_sheet,
                                compound->first_simple + k);
            bool refused = ( (simple->kind == D_DSS_SIMPLE_CLASS) ||
                             (simple->kind == D_DSS_SIMPLE_PSEUDO_ELEMENT) );

            // a pseudo-class this version does not know
            if (simple->kind == D_DSS_SIMPLE_PSEUDO_CLASS)
            {
                refused = (simple->pseudo == D_DSS_PSEUDO_UNKNOWN);
            }

            // text tested against a number, or order against a word
            if (simple->kind == D_DSS_SIMPLE_ATTRIBUTE)
            {
                refused = !d_internal_attribute_can_match(simple);
            }

            if (refused)
            {
                return simple;
            }

            for (uint32_t arg = 0; arg < simple->argument_count; ++arg)
            {
                const struct dj_dss_simple* const inner =
                    d_internal_unsupported_in(_sheet,
                                              simple->first_argument + arg);

                if (inner)
                {
                    return inner;
                }
            }
        }
    }

    return NULL;
}

/*
d_match_unsupported
  Finds the first simple selector in a sheet that the matcher cannot
evaluate, or that nothing could match, and reports the line of the rule that
carries it.  A pseudo-class the matcher does not know would otherwise match
nothing, silently - a typo that disables a rule and says nothing is the worst
failure a linter can have.  So would [text^=0], whose value is a number where
the operator looks for text: [text^="0"] is what was meant.
*/
bool
d_match_unsupported(
    const struct dj_dss_sheet* _sheet,
    uint32_t*                  _out_line,
    const char**               _out_name
)
{
    // every rule's selectors
    for (size_t at = 0; at < d_dss_rule_count(_sheet); ++at)
    {
        const struct dj_dss_rule* const rule = d_dss_rule_at(_sheet,
                                                             at);

        for (uint32_t which = 0; which < rule->selector_count; ++which)
        {
            const struct dj_dss_simple* const simple =
                d_internal_unsupported_in(_sheet,
                                          rule->first_selector + which);

            if (simple)
            {
                *_out_line = rule->line;
                *_out_name = d_dss_text(_sheet,
                                        simple->name);

                return true;
            }
        }
    }

    return false;
}

// dj_match_index
//   struct: rules bucketed by the type their subject compound names, in CSR
// form, plus the rules whose subject names no type.
struct dj_match_index
{
    uint32_t*  offsets;          // limit + 1 entries
    uint32_t*  rules;            // bucketed rule indices, ascending per bucket
    uint32_t*  universal;        // rules any node may match, ascending
    size_t     universal_count;
    size_t     limit;            // symbols known when the index was built
    size_t     rule_count;
};

/**
 * @brief Reports the type symbol a selector's subject compound requires.
 *
 * @param[in] _sheet     a bound sheet.
 * @param[in] _selector  the selector.
 * @return the symbol, or `D_DSS_NO_INDEX` when any type may match.
 */
static
uint32_t
d_internal_subject_type(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _selector
)
{
    const struct dj_dss_selector* const selector = d_dss_selector_at(_sheet,
                                                                     _selector);

    // no selector, no subject
    if (!selector)
    {
        return D_DSS_NO_INDEX;
    }

    const uint32_t subject = (selector->step_count == 0u)
        ? selector->head
        : d_dss_step_at(_sheet,
                        selector->first_step +
                        selector->step_count - 1u)->compound;
    const struct dj_dss_compound* const compound = d_dss_compound_at(_sheet,
                                                                     subject);

    // the subject compound's type, if it names one
    for (uint32_t at = 0u;
         ( (compound) &&
           (at < compound->simple_count) );
         ++at)
    {
        const struct dj_dss_simple* const simple =
            d_dss_simple_at(_sheet,
                            compound->first_simple + at);

        if ( (simple->kind == D_DSS_SIMPLE_TYPE) &&
             (simple->symbol != D_DSS_NO_INDEX) )
        {
            return simple->symbol;
        }
    }

    return D_DSS_NO_INDEX;
}

/*
d_match_index_new
  Two passes over the rules: count each bucket, then fill it.  A rule whose
every subject names a type lands in each distinct bucket; a rule with any
subject naming none goes to the universal list instead, which reaches every
node already.
  Long as the index is built in two passes - counting, then placing - each a
few steps.
*/
struct dj_match_index*
d_match_index_new(
    const struct dj_dss_sheet* _sheet
)
{
    // no sheet, no index
    if (!_sheet)
    {
        return NULL;
    }

    struct dj_text_intern* const symbols = d_dss_symbols(_sheet);
    struct dj_match_index* const index   = calloc(1u,
                                                  sizeof(*index));

    if (!index)
    {
        return NULL;
    }

    index->rule_count = d_dss_rule_count(_sheet);
    index->limit      = symbols ? d_text_intern_count(symbols) : 0u;
    index->offsets    = calloc(index->limit + 1u,
                               sizeof(uint32_t));
    index->universal  = malloc((index->rule_count + 1u) * sizeof(uint32_t));

    // no room for the index
    if ( (!index->offsets) ||
         (!index->universal) )
    {
        d_match_index_free(index);

        return NULL;
    }

    uint32_t* fill = NULL;

    // pass 0 counts each bucket, pass 1 places each rule
    for (int pass = 0; pass < 2; ++pass)
    {
        for (size_t at = 0u; at < index->rule_count; ++at)
        {
            const struct dj_dss_rule* const rule      = d_dss_rule_at(_sheet,
                                                                      at);
            bool                            universal = (!symbols);

            for (uint32_t which = 0u;
                 ( (!universal) &&
                   (which < rule->selector_count) );
                 ++which)
            {
                universal = (d_internal_subject_type(
                    _sheet,
                    rule->first_selector + which)
                             == D_DSS_NO_INDEX);
            }

            // a rule with no type to file it under goes on every node's list
            if (universal)
            {
                if (pass == 1)
                {
                    index->universal[index->universal_count++] =
                        (uint32_t)at;
                }

                continue;
            }

            for (uint32_t which = 0u; which < rule->selector_count; ++which)
            {
                const uint32_t type =
                    d_internal_subject_type(_sheet,
                                            rule->first_selector + which);
                bool           seen = false;

                // a type two selectors share is one bucket entry
                for (uint32_t earlier = 0u; earlier < which; ++earlier)
                {
                    seen = ( (seen) ||
                             (d_internal_subject_type(
                                 _sheet,
                                 rule->first_selector + earlier) == type) );
                }

                // a type already filed for this rule, or past the table
                if ( (seen) ||
                     (type >= index->limit) )
                {
                    continue;
                }

                // pass 0 counts; pass 1 places
                if (pass == 0)
                {
                    ++index->offsets[type + 1u];
                }
                else
                {
                    index->rules[fill[type]++] = (uint32_t)at;
                }
            }
        }

        // after counting, each bucket's start
        if (pass == 0)
        {
            for (size_t type = 0u; type < index->limit; ++type)
            {
                index->offsets[type + 1u] += index->offsets[type];
            }

            index->rules = malloc((index->offsets[index->limit] + 1u) *
                                  sizeof(uint32_t));
            fill         = malloc((index->limit + 1u) * sizeof(uint32_t));

            if ( (!index->rules) ||
                 (!fill) )
            {
                free(fill);
                d_match_index_free(index);

                return NULL;
            }

            memcpy(fill,
                   index->offsets,
                   (index->limit + 1u) * sizeof(uint32_t));
        }
    }

    free(fill);

    return index;
}

/*
d_match_index_free
  Accepts NULL, as free does.
*/
void
d_match_index_free(
    struct dj_match_index* _index
)
{
    if (_index)
    {
        free(_index->offsets);
        free(_index->rules);
        free(_index->universal);
        free(_index);
    }

    return;
}

/*
d_match_index_candidates
  Merges the type's bucket with the universal list, both ascending, so the
caller sees candidates in rule order - the order first-match resolution and
every report depend on.  A type interned after the index was built has no
bucket and meets only the universal rules, which is exact: no rule names it.
*/
size_t
d_match_index_candidates(
    const struct dj_match_index* _index,
    uint32_t                     _type,
    uint32_t*                    _out,
    size_t                       _capacity
)
{
    if ( (!_index) ||
         (!_out) )
    {
        return 0u;
    }

    const bool            bucketed = (_type < _index->limit);
    const uint32_t* const bucket   = bucketed
                                     ? (_index->rules + _index->offsets[_type])
                                     : NULL;
    const size_t          size     = bucketed
                                     ? (size_t)(_index->offsets[_type + 1u] -
                                                _index->offsets[_type])
                                     : 0u;
    size_t                a        = 0u;
    size_t                b        = 0u;
    size_t                count    = 0u;

    // a two-way merge of ascending lists
    while ( (count < _capacity) &&
            ( (a < size) ||
              (b < _index->universal_count) ) )
    {
        const bool from_bucket = ( (b >= _index->universal_count) ||
                                   ( (a < size) &&
                                     (bucket[a] < _index->universal[b]) ) );

        _out[count++] = from_bucket ? bucket[a++] : _index->universal[b++];
    }

    return count;
}

/*
d_match_rule_specificity
  Unlike d_match_rule it cannot stop at the first matching selector: the CSS
cascade ranks a rule by the most specific selector of its list that matched.
*/
bool
d_match_rule_specificity(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _node,
    const struct dj_dss_rule*  _rule,
    uint32_t*                  _out_specificity
)
{
    bool     matched = false;
    uint32_t best    = 0u;

    for (uint32_t at = 0u;
         ( (_rule) &&
           (at < _rule->selector_count) );
         ++at)
    {
        // every selector: the best of the matching ones is the rule's rank
        if (d_match_selector(_sheet,
                             _tree,
                             _node,
                             _rule->first_selector + at))
        {
            const uint32_t specificity =
                d_dss_selector_at(_sheet,
                                  _rule->first_selector + at)
                    ->specificity;

            matched = true;
            best    = (specificity > best) ? specificity : best;
        }
    }

    if (_out_specificity)
    {
        *_out_specificity = best;
    }

    return matched;
}
