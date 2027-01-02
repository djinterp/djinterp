/*******************************************************************************
* djinterp [parse.expr]                                               describe.c
*
*   desc's descriptions of expression core v2's types: a signature, an
* operator, a role, a term and a node. For each, its plan, its reader, its
* units and its field list, and for the signature, a mixfix operator and the
* term, the contents a level down. A description reads fields only, so this
* unit calls none of the core's functions.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/expr/describe.c
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/parse/c/expr/describe.h"  // corresponding header

#if (D_INTERNAL_PARSE_EXPR_DESCRIBE == 1)

// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t,
                                                             // uint32_t


//==============================================================================
// 1.  WHAT THEY SHARE
//==============================================================================

// D_INTERNAL_DESCRIBE_KEY
//   constant: the room for a place's key: any unsigned long and its NUL.
#define D_INTERNAL_DESCRIBE_KEY  24u

/**
 * @brief A whole number as a fact's value.
 *
 * @param[in] _number  the number.
 * @return the value.
 */
static struct dj_ostream_value
d_internal_describe_number(
    uint32_t _number
)
{
    return d_ostream_value_ulong((unsigned long)_number);
}

/**
 * @brief An operator's id as a fact's value.
 *
 * @param[in] _id  the id.
 * @return the value; none for D_PARSE_EXPR_OP_NONE.
 */
static struct dj_ostream_value
d_internal_describe_id(
    uint32_t _id
)
{
    return (_id == D_PARSE_EXPR_OP_NONE) ? d_ostream_value_none()
                                         : d_internal_describe_number(_id);
}

/**
 * @brief A flag as a fact's value.
 *
 * @param[in] _flags  the flags.
 * @param[in] _bit    the one.
 * @return the value, a truth.
 */
static struct dj_ostream_value
d_internal_describe_flag(
    uint32_t _flags,
    uint32_t _bit
)
{
    return d_ostream_value_bool(((_flags & _bit) != 0u) ? 1 : 0);
}

/**
 * @brief A constant's name as a fact's value, from a table by its number.
 *
 * @param[in] _names  the names, the first for 0.
 * @param[in] _count  how many.
 * @param[in] _value  the constant's number.
 * @return the value; none for a number with no name.
 */
static struct dj_ostream_value
d_internal_describe_name(
    const char* const* _names,
    size_t             _count,
    uint32_t           _value
)
{
    return ( ((size_t)_value < _count) &&
             (_names[_value]) )
           ? d_ostream_value_text(_names[_value])
           : d_ostream_value_none();
}

/**
 * @brief A bit of a plan, where it applies at a ring.
 *
 * @param[in] _applies  whether what it stands for holds.
 * @param[in] _ring     the ring in force.
 * @param[in] _from     the first ring it is wanted at.
 * @param[in] _bit      the bit.
 * @return the bit, or 0.
 */
static uint32_t
d_internal_describe_bit(
    bool     _applies,
    uint32_t _ring,
    uint32_t _from,
    uint32_t _bit
)
{
    return ( (_applies) &&
             (_ring >= _from) ) ? _bit : 0u;
}

/**
 * @brief Writes a place as a key.
 *
 * @param[out] _key    the key.
 * @param[in]  _index  the place, from 0.
 */
static void
d_internal_describe_key(
    char     _key[D_INTERNAL_DESCRIBE_KEY],
    uint32_t _index
)
{
    (void)snprintf(_key,
                   D_INTERNAL_DESCRIBE_KEY,
                   "%lu",
                   (unsigned long)_index);

    return;
}

/**
 * @brief Opens a level keyed by a place.
 *
 * @param[in,out] _sink   the sink.
 * @param[in]     _index  the place, from 0.
 * @return 1 when it is open; 0 when the sink takes no level, or has stopped.
 */
static int
d_internal_describe_place(
    struct dj_desc_sink* _sink,
    uint32_t             _index
)
{
    char key[D_INTERNAL_DESCRIBE_KEY] = {0};

    d_internal_describe_key(key,
                            _index);

    return d_desc_enter(_sink,
                        key,
                        NULL);
}

/**
 * @brief Gives each object of an array, a level each keyed by its place, in a
 *        list of their own.
 *
 * @param[in,out] _sink   the sink.
 * @param[in]     _key    the list's key.
 * @param[in]     _type   the objects' type.
 * @param[in]     _items  the first; may be NULL with 0.
 * @param[in]     _size   an object's size, in bytes.
 * @param[in]     _count  how many.
 * @return 0 while the sink takes facts; 1 once it has stopped.
 */
static int
d_internal_describe_each(
    struct dj_desc_sink*       _sink,
    const char*                _key,
    const struct dj_desc_type* _type,
    const void*                _items,
    size_t                     _size,
    uint32_t                   _count
)
{
    // a sink that takes no contents, or no more
    if (d_desc_enter_list(_sink,
                          _key,
                          NULL) == 0)
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    // each under its place, while the sink takes them
    for (uint32_t i = 0u;
         ( (i < _count) &&
           (_sink->stopped == 0u) );
         ++i)
    {
        // no level below this one
        if (d_internal_describe_place(_sink,
                                      i) == 0)
        {
            break;
        }

        (void)d_desc_facts(_type,
                           (const char*)_items + ((size_t)i * _size),
                           _sink);
        d_desc_leave(_sink);
    }

    d_desc_leave(_sink);

    return (_sink->stopped != 0u) ? 1 : 0;
}


//==============================================================================
// 2.  AN OPERATOR
//==============================================================================

// dj_internal_describe_op_field
//   enum: an operator's facts, in its field list's order.
enum dj_internal_describe_op_field
{
    D_INTERNAL_DESCRIBE_OP_ID = 0,
    D_INTERNAL_DESCRIBE_OP_SPELLING,
    D_INTERNAL_DESCRIBE_OP_FORM,
    D_INTERNAL_DESCRIBE_OP_PRECEDENCE,
    D_INTERNAL_DESCRIBE_OP_ASSOCIATION,
    D_INTERNAL_DESCRIBE_OP_JOIN,
    D_INTERNAL_DESCRIBE_OP_FLATTEN,
    D_INTERNAL_DESCRIBE_OP_WORD,
    D_INTERNAL_DESCRIBE_OP_TRANSPARENT,
    D_INTERNAL_DESCRIBE_OP_COMMUTATIVE,
    D_INTERNAL_DESCRIBE_OP_ASSOCIATIVE,
    D_INTERNAL_DESCRIBE_OP_IDEMPOTENT,
    D_INTERNAL_DESCRIBE_OP_KEYWORD_COUNT,
    D_INTERNAL_DESCRIBE_OP_LEAD,
    D_INTERNAL_DESCRIBE_OP_TAIL,
    D_INTERNAL_DESCRIBE_OP_LIST_HOLE,
    D_INTERNAL_DESCRIBE_OP_MIN_ITEMS,
    D_INTERNAL_DESCRIBE_OP_MAX_ITEMS,
    D_INTERNAL_DESCRIBE_OP_ROW_OPERATOR,
    D_INTERNAL_DESCRIBE_OP_ROWS_OPERATOR,
    D_INTERNAL_DESCRIBE_OP_HOLE_MODE,
    D_INTERNAL_DESCRIBE_OP_COUNT
};

// D_INTERNAL_DESCRIBE_OP_IF_SPELLED
//   constant: an operator's plan bit for one with a spelling, at the line.
#define D_INTERNAL_DESCRIBE_OP_IF_SPELLED      (1u << 0)

// D_INTERNAL_DESCRIBE_OP_IF_BEGUN
//   constant: an operator's plan bit for a mixfix one whose first keyword has a
// spelling, at the line.
#define D_INTERNAL_DESCRIBE_OP_IF_BEGUN        (1u << 1)

// D_INTERNAL_DESCRIBE_OP_IF_BINDS
//   constant: an operator's plan bit for one that takes an operand outside its
// brackets, which its precedence decides, at the line.
#define D_INTERNAL_DESCRIBE_OP_IF_BINDS        (1u << 2)

// D_INTERNAL_DESCRIBE_OP_IF_MIXFIX
//   constant: an operator's plan bit for a mixfix one, at the line.
#define D_INTERNAL_DESCRIBE_OP_IF_MIXFIX       (1u << 3)

// D_INTERNAL_DESCRIBE_OP_IF_SIDED
//   constant: an operator's plan bit for one that associates to a side, at the
// sentence.
#define D_INTERNAL_DESCRIBE_OP_IF_SIDED        (1u << 4)

// D_INTERNAL_DESCRIBE_OP_IF_ALONE
//   constant: an operator's plan bit for one that does not associate, at the
// sentence.
#define D_INTERNAL_DESCRIBE_OP_IF_ALONE        (1u << 5)

// D_INTERNAL_DESCRIBE_OP_IF_CHAINED
//   constant: an operator's plan bit for one whose runs are chains, at the
// sentence.
#define D_INTERNAL_DESCRIBE_OP_IF_CHAINED      (1u << 6)

// D_INTERNAL_DESCRIBE_OP_IF_FLATTEN
//   constant: an operator's plan bit for one whose runs are one node, at the
// sentence.
#define D_INTERNAL_DESCRIBE_OP_IF_FLATTEN      (1u << 7)

// D_INTERNAL_DESCRIBE_OP_IF_TRANSPARENT
//   constant: an operator's plan bit for a group, at the sentence.
#define D_INTERNAL_DESCRIBE_OP_IF_TRANSPARENT  (1u << 8)

// D_INTERNAL_DESCRIBE_OP_IF_LIST
//   constant: an operator's plan bit for one whose first hole is a list, at the
// sentence.
#define D_INTERNAL_DESCRIBE_OP_IF_LIST         (1u << 9)

// dj_internal_describe_forms
//   constant: a form's name, by its D_PARSE_EXPR_FORM_ number.
static const char* const dj_internal_describe_forms[] =
{
    NULL, "prefix", "infix", "postfix", "mixfix"
};
D_STATIC_ASSERT( (sizeof(dj_internal_describe_forms) /
                  sizeof(dj_internal_describe_forms[0])) ==
                     (D_PARSE_EXPR_FORM_MIXFIX + 1u),
                 "describe: a name for each form");

// dj_internal_describe_associations
//   constant: an association's name, by its D_PARSE_EXPR_ASSOC_ number.
static const char* const dj_internal_describe_associations[] =
{
    NULL, "left", "right", "none", "chain"
};
D_STATIC_ASSERT( (sizeof(dj_internal_describe_associations) /
                  sizeof(dj_internal_describe_associations[0])) ==
                     (D_PARSE_EXPR_ASSOC_CHAIN + 1u),
                 "describe: a name for each association");

/**
 * @brief An operator's spelling: its own, or a mixfix one's first keyword's.
 *
 * @param[in] _op  the operator.
 * @return the spelling, or NULL for one that has none.
 */
static const char*
d_internal_describe_op_spelling(
    const struct dj_parse_expr_op* _op
)
{
    return ( (!_op->spelling) &&
             (_op->form == D_PARSE_EXPR_FORM_MIXFIX) )
           ? _op->mixfix.part_spelling[0]
           : _op->spelling;
}

/**
 * @brief How an operator groups with one of its precedence.
 *
 * @param[in] _op  the operator.
 * @return a D_PARSE_EXPR_ASSOC_ number; 0 for one whose association nothing
 *         reads, which is neither infix nor a mixfix with a tail.
 */
static uint8_t
d_internal_describe_op_association(
    const struct dj_parse_expr_op* _op
)
{
    return ( (_op->form == D_PARSE_EXPR_FORM_INFIX) ||
             ( (_op->form == D_PARSE_EXPR_FORM_MIXFIX) &&
               (_op->mixfix.tail) ) ) ? _op->assoc : (uint8_t)0u;
}

/**
 * @brief Whether an operator takes an operand outside its keywords, which its
 *        precedence decides.
 *
 * @param[in] _op  the operator.
 * @return true for every operator but a mixfix one with neither a lead nor a
 *         tail, whose precedence nothing reads.
 */
static bool
d_internal_describe_op_binds(
    const struct dj_parse_expr_op* _op
)
{
    return ( (_op->form != D_PARSE_EXPR_FORM_MIXFIX)  ||
             (_op->mixfix.lead)                       ||
             (_op->mixfix.tail) );
}

/**
 * @brief An operator's plan: its spelling, its precedence where it decides
 *        anything and its parts at the line; how it groups at the sentence.
 *
 * @param[in] _object  the operator described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static uint32_t
d_internal_describe_op_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_parse_expr_op* const op      =
        (const struct dj_parse_expr_op*)_object;
    const bool                           mixfix  =
        (op->form == D_PARSE_EXPR_FORM_MIXFIX);
    const char* const                    text    =
        d_internal_describe_op_spelling(op);
    const bool                           spelled =
        ( (text) &&
          (text[0] != '\0') );
    const uint8_t                        assoc   =
        d_internal_describe_op_association(op);
    uint32_t                             bits    = 0u;

    bits |= d_internal_describe_bit(( (spelled) &&
                                      (!mixfix) ),
                                    _ring,
                                    D_DESC_RING_LINE,
                                    D_INTERNAL_DESCRIBE_OP_IF_SPELLED);
    bits |= d_internal_describe_bit(( (spelled) &&
                                      (mixfix) ),
                                    _ring,
                                    D_DESC_RING_LINE,
                                    D_INTERNAL_DESCRIBE_OP_IF_BEGUN);
    bits |= d_internal_describe_bit(d_internal_describe_op_binds(op),
                                    _ring,
                                    D_DESC_RING_LINE,
                                    D_INTERNAL_DESCRIBE_OP_IF_BINDS);
    bits |= d_internal_describe_bit(mixfix,
                                    _ring,
                                    D_DESC_RING_LINE,
                                    D_INTERNAL_DESCRIBE_OP_IF_MIXFIX);
    bits |= d_internal_describe_bit(( (assoc == D_PARSE_EXPR_ASSOC_LEFT) ||
                                      (assoc == D_PARSE_EXPR_ASSOC_RIGHT) ),
                                    _ring,
                                    D_DESC_RING_SENTENCE,
                                    D_INTERNAL_DESCRIBE_OP_IF_SIDED);
    bits |= d_internal_describe_bit((assoc == D_PARSE_EXPR_ASSOC_NONE),
                                    _ring,
                                    D_DESC_RING_SENTENCE,
                                    D_INTERNAL_DESCRIBE_OP_IF_ALONE);
    bits |= d_internal_describe_bit((assoc == D_PARSE_EXPR_ASSOC_CHAIN),
                                    _ring,
                                    D_DESC_RING_SENTENCE,
                                    D_INTERNAL_DESCRIBE_OP_IF_CHAINED);
    bits |= d_internal_describe_bit(
                ((op->flags & D_PARSE_EXPR_OP_FLATTEN) != 0u),
                _ring,
                D_DESC_RING_SENTENCE,
                D_INTERNAL_DESCRIBE_OP_IF_FLATTEN);
    bits |= d_internal_describe_bit(
                ((op->flags & D_PARSE_EXPR_OP_TRANSPARENT) != 0u),
                _ring,
                D_DESC_RING_SENTENCE,
                D_INTERNAL_DESCRIBE_OP_IF_TRANSPARENT);
    bits |= d_internal_describe_bit(( (mixfix) &&
                                      (op->mixfix.list_hole) ),
                                    _ring,
                                    D_DESC_RING_SENTENCE,
                                    D_INTERNAL_DESCRIBE_OP_IF_LIST);

    return bits;
}

/**
 * @brief Reads one of the facts only a mixfix operator has.
 *
 * @param[in] _mixfix  the operator's parts.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a list's bounds where there is no list,
 *         for a list with no upper bound, and for a field that is not a
 *         mixfix's.
 */
static struct dj_ostream_value
d_internal_describe_mixfix_read(
    const struct dj_parse_expr_mixfix* _mixfix,
    uint32_t                           _field
)
{
    // the field, by its number
    switch (_field)
    {
        case D_INTERNAL_DESCRIBE_OP_KEYWORD_COUNT:
            return d_internal_describe_number(_mixfix->parts);
        case D_INTERNAL_DESCRIBE_OP_LEAD:
            return d_ostream_value_bool((_mixfix->lead) ? 1 : 0);
        case D_INTERNAL_DESCRIBE_OP_TAIL:
            return d_ostream_value_bool((_mixfix->tail) ? 1 : 0);
        case D_INTERNAL_DESCRIBE_OP_LIST_HOLE:
            return d_ostream_value_bool((_mixfix->list_hole) ? 1 : 0);
        case D_INTERNAL_DESCRIBE_OP_MIN_ITEMS:
            return (_mixfix->list_hole)
                   ? d_internal_describe_number(_mixfix->min_items)
                   : d_ostream_value_none();
        case D_INTERNAL_DESCRIBE_OP_MAX_ITEMS:
            return ( (_mixfix->list_hole) &&
                     (_mixfix->max_items != D_PARSE_EXPR_ITEMS_UNBOUNDED) )
                   ? d_internal_describe_number(_mixfix->max_items)
                   : d_ostream_value_none();
        case D_INTERNAL_DESCRIBE_OP_ROW_OPERATOR:
            return d_internal_describe_id(_mixfix->row_op);
        case D_INTERNAL_DESCRIBE_OP_ROWS_OPERATOR:
            return d_internal_describe_id(_mixfix->rows_op);
        case D_INTERNAL_DESCRIBE_OP_HOLE_MODE:
            return (_mixfix->hole_mode != 0u)
                   ? d_internal_describe_number(_mixfix->hole_mode)
                   : d_ostream_value_none();
        default:
            return d_ostream_value_none();
    }
}

/**
 * @brief Reads one of an operator's fields.
 *
 * @param[in] _object  the operator described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for what the operator does not have.
 */
static struct dj_ostream_value
d_internal_describe_op_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_parse_expr_op* const op =
        (const struct dj_parse_expr_op*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_INTERNAL_DESCRIBE_OP_ID:
            return d_internal_describe_number(op->id);
        case D_INTERNAL_DESCRIBE_OP_SPELLING:
            return d_ostream_value_text(d_internal_describe_op_spelling(op));
        case D_INTERNAL_DESCRIBE_OP_FORM:
            return d_internal_describe_name(
                       dj_internal_describe_forms,
                       sizeof(dj_internal_describe_forms) /
                           sizeof(dj_internal_describe_forms[0]),
                       op->form);
        case D_INTERNAL_DESCRIBE_OP_PRECEDENCE:
            return (d_internal_describe_op_binds(op))
                   ? d_ostream_value_long((long)op->precedence)
                   : d_ostream_value_none();
        case D_INTERNAL_DESCRIBE_OP_ASSOCIATION:
            return d_internal_describe_name(
                       dj_internal_describe_associations,
                       sizeof(dj_internal_describe_associations) /
                           sizeof(dj_internal_describe_associations[0]),
                       d_internal_describe_op_association(op));
        case D_INTERNAL_DESCRIBE_OP_JOIN:
            return d_internal_describe_id(op->join);
        case D_INTERNAL_DESCRIBE_OP_FLATTEN:
            return d_internal_describe_flag(op->flags,
                                            D_PARSE_EXPR_OP_FLATTEN);
        case D_INTERNAL_DESCRIBE_OP_WORD:
            return d_internal_describe_flag(op->flags,
                                            D_PARSE_EXPR_OP_WORD);
        case D_INTERNAL_DESCRIBE_OP_TRANSPARENT:
            return d_internal_describe_flag(op->flags,
                                            D_PARSE_EXPR_OP_TRANSPARENT);
        case D_INTERNAL_DESCRIBE_OP_COMMUTATIVE:
            return d_internal_describe_flag(op->flags,
                                            D_PARSE_EXPR_OP_COMMUTATIVE);
        case D_INTERNAL_DESCRIBE_OP_ASSOCIATIVE:
            return d_internal_describe_flag(op->flags,
                                            D_PARSE_EXPR_OP_ASSOCIATIVE);
        case D_INTERNAL_DESCRIBE_OP_IDEMPOTENT:
            return d_internal_describe_flag(op->flags,
                                            D_PARSE_EXPR_OP_IDEMPOTENT);
        default:
            return (op->form == D_PARSE_EXPR_FORM_MIXFIX)
                   ? d_internal_describe_mixfix_read(&op->mixfix,
                                                     _field)
                   : d_ostream_value_none();
    }
}

/**
 * @brief Gives a keyword's or a separator's token, in a level already open.
 *
 * @param[in,out] _sink      the sink.
 * @param[in]     _class     its token class.
 * @param[in]     _spelling  its spelling, or NULL.
 */
static void
d_internal_describe_token(
    struct dj_desc_sink* _sink,
    uint32_t             _class,
    const char*          _spelling
)
{
    (void)d_desc_emit(_sink,
                      "class",
                      "token class",
                      d_internal_describe_number(_class),
                      (uint32_t)D_DESC_LAYER_TYPE,
                      1u,
                      (uint32_t)D_DESC_TRUTH_OBSERVED);
    (void)d_desc_emit(_sink,
                      "spelling",
                      "spelling",
                      d_ostream_value_text(_spelling),
                      (uint32_t)D_DESC_LAYER_IDENTITY,
                      0u,
                      (uint32_t)D_DESC_TRUTH_OBSERVED);

    return;
}

/**
 * @brief Gives a mixfix operator's separator, a level of its own; nothing for
 *        one it does not have.
 *
 * @param[in,out] _sink      the sink.
 * @param[in]     _key       the level's key.
 * @param[in]     _class     the separator's token class; 0 for none.
 * @param[in]     _spelling  its spelling, or NULL.
 */
static void
d_internal_describe_separator(
    struct dj_desc_sink* _sink,
    const char*          _key,
    uint32_t             _class,
    const char*          _spelling
)
{
    // one it has, where the sink takes its level
    if ( (_class != 0u) &&
         (d_desc_enter(_sink,
                       _key,
                       NULL) != 0) )
    {
        d_internal_describe_token(_sink,
                                  _class,
                                  _spelling);
        d_desc_leave(_sink);
    }

    return;
}

/**
 * @brief An operator's contents: a mixfix one's keywords, a list under
 *        "keywords", and its separators; nothing for any other.
 *
 * @param[in]     _object  the operator.
 * @param[in,out] _sink    the sink.
 * @return 0 while the sink takes facts; 1 once it has stopped.
 */
static int
d_internal_describe_op_contents(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_parse_expr_op* const     op     =
        (const struct dj_parse_expr_op*)_object;
    const struct dj_parse_expr_mixfix* const mixfix = &op->mixfix;

    // a mixfix operator's, where the sink takes contents
    if ( (op->form != D_PARSE_EXPR_FORM_MIXFIX) ||
         (d_desc_enter_list(_sink,
                            "keywords",
                            NULL) == 0) )
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    // each keyword under its place
    for (uint32_t i = 0u;
         ( (i < mixfix->parts)           &&
           (i < D_PARSE_EXPR_MAX_PARTS)  &&
           (d_internal_describe_place(_sink,
                                      i) != 0) );
         ++i)
    {
        d_internal_describe_token(_sink,
                                  mixfix->part[i],
                                  mixfix->part_spelling[i]);
        d_desc_leave(_sink);
    }

    d_desc_leave(_sink);

    // a list's separators
    if (mixfix->list_hole)
    {
        d_internal_describe_separator(_sink,
                                      "separator",
                                      mixfix->separator,
                                      mixfix->separator_spelling);
        d_internal_describe_separator(_sink,
                                      "row_separator",
                                      mixfix->row_separator,
                                      mixfix->row_separator_spelling);
    }

    return (_sink->stopped != 0u) ? 1 : 0;
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, POLICY)
static const struct dj_desc_op dj_internal_describe_op_form[] =
    { D_DESC_F(D_INTERNAL_DESCRIBE_OP_FORM), D_DESC_END };
static const struct dj_desc_op dj_internal_describe_op_precedence[] =
    { D_DESC_T("precedence "), D_DESC_F(D_INTERNAL_DESCRIBE_OP_PRECEDENCE),
      D_DESC_END };
static const struct dj_desc_op dj_internal_describe_op_keywords[] =
    { D_DESC_F(D_INTERNAL_DESCRIBE_OP_KEYWORD_COUNT), D_DESC_T(" keyword"),
      D_DESC_PL, D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_describe_op_spelled[] =
    { D_DESC_T("spelled '"), D_DESC_F(D_INTERNAL_DESCRIBE_OP_SPELLING),
      D_DESC_T("'"), D_DESC_END };
static const struct dj_desc_op dj_internal_describe_op_begun[] =
    { D_DESC_T("begun by '"), D_DESC_F(D_INTERNAL_DESCRIBE_OP_SPELLING),
      D_DESC_T("'"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
static const struct dj_desc_op dj_internal_describe_op_id[] =
    { D_DESC_T("Its id is "), D_DESC_F(D_INTERNAL_DESCRIBE_OP_ID),
      D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_describe_op_sided[] =
    { D_DESC_T("It associates to the "),
      D_DESC_F(D_INTERNAL_DESCRIBE_OP_ASSOCIATION), D_DESC_T("."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_describe_op_alone[] =
    { D_DESC_T("It does not stand beside another of its precedence."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_describe_op_chained[] =
    { D_DESC_T("A run of operators of its precedence is a chain, its links "
               "joined by operator "),
      D_DESC_F(D_INTERNAL_DESCRIBE_OP_JOIN), D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_describe_op_flatten[] =
    { D_DESC_T("A run of it is one node."), D_DESC_END };
static const struct dj_desc_op dj_internal_describe_op_transparent[] =
    { D_DESC_T("It is a group, and its one item stands for it."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_describe_op_list[] =
    { D_DESC_T("Its first hole is a list."), D_DESC_END };
#endif
static const struct dj_desc_op dj_internal_describe_op_noun[] =
    { D_DESC_T("expression operator"), D_DESC_END };

// dj_internal_describe_op_units
//   constant: an operator's units.
static const struct dj_desc_unit dj_internal_describe_op_units[] =
{
#if D_DESC_BUILT(LINE, POLICY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_SHAPE,
                0u,
                0u,
                dj_internal_describe_op_form),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_describe_op_noun),
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_COMPLEMENT,
                D_INTERNAL_DESCRIBE_OP_IF_SPELLED,
                0u,
                dj_internal_describe_op_spelled),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_COMPLEMENT,
                D_INTERNAL_DESCRIBE_OP_IF_BEGUN,
                0u,
                dj_internal_describe_op_begun),
#endif
#if D_DESC_BUILT(LINE, POLICY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_INTERNAL_DESCRIBE_OP_IF_MIXFIX,
                0u,
                dj_internal_describe_op_keywords),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_INTERNAL_DESCRIBE_OP_IF_BINDS,
                0u,
                dj_internal_describe_op_precedence),
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                0u,
                0u,
                dj_internal_describe_op_id),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_OP_IF_SIDED,
                0u,
                dj_internal_describe_op_sided),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_OP_IF_ALONE,
                0u,
                dj_internal_describe_op_alone),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_OP_IF_CHAINED,
                0u,
                dj_internal_describe_op_chained),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_OP_IF_FLATTEN,
                0u,
                dj_internal_describe_op_flatten),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_OP_IF_TRANSPARENT,
                0u,
                dj_internal_describe_op_transparent),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_OP_IF_LIST,
                0u,
                dj_internal_describe_op_list),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
// dj_internal_describe_op_fields
//   constant: an operator's field list.
static const struct dj_desc_field dj_internal_describe_op_fields[] =
{
    D_DESC_FIELD("id",
                 "id",
                 D_DESC_LAYER_IDENTITY,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("spelling",
                 "spelling",
                 D_DESC_LAYER_IDENTITY,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("form",
                 "form",
                 D_DESC_LAYER_POLICY,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("precedence",
                 "precedence",
                 D_DESC_LAYER_POLICY,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("association",
                 "association",
                 D_DESC_LAYER_POLICY,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("join",
                 "operator a chain's links are joined by",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("flatten",
                 "a run is one node",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("word",
                 "spelled as a word",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("transparent",
                 "a group",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("commutative",
                 "commutative",
                 D_DESC_LAYER_POLICY,
                 3u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("associative",
                 "associative",
                 D_DESC_LAYER_POLICY,
                 3u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("idempotent",
                 "idempotent",
                 D_DESC_LAYER_POLICY,
                 3u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("keyword_count",
                 "keywords",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("lead",
                 "follows an operand",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("tail",
                 "ends in an operand",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("list_hole",
                 "its first hole is a list",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("min_items",
                 "fewest items",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("max_items",
                 "most items",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("row_operator",
                 "operator of a row",
                 D_DESC_LAYER_POLICY,
                 3u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("rows_operator",
                 "operator of the rows",
                 D_DESC_LAYER_POLICY,
                 3u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("hole_mode",
                 "mode its holes are read in",
                 D_DESC_LAYER_POLICY,
                 3u,
                 D_DESC_TRUTH_OBSERVED)
};
D_STATIC_ASSERT( (sizeof(dj_internal_describe_op_fields) /
                  sizeof(dj_internal_describe_op_fields[0])) ==
                     (size_t)D_INTERNAL_DESCRIBE_OP_COUNT,
                 "describe: a row for each of an operator's facts");
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

// dj_desc_type_dj_parse_expr_op
//   constant: an operator, as desc describes it.
const struct dj_desc_type dj_desc_type_dj_parse_expr_op =
{
    "parse_expr_op",
    "expression operator",
    D_DESC_UNITS_TABLE(dj_internal_describe_op_units),
    D_DESC_FIELDS_TABLE(dj_internal_describe_op_fields),
    d_internal_describe_op_plan,
    d_internal_describe_op_read,
    d_internal_describe_op_contents
};


//==============================================================================
// 3.  A ROLE
//==============================================================================

// dj_internal_describe_role_field
//   enum: a role's facts, in its field list's order.
enum dj_internal_describe_role_field
{
    D_INTERNAL_DESCRIBE_ROLE_CLASS = 0,
    D_INTERNAL_DESCRIBE_ROLE_POSITION,
    D_INTERNAL_DESCRIBE_ROLE_KIND,
    D_INTERNAL_DESCRIBE_ROLE_OPERATOR,
    D_INTERNAL_DESCRIBE_ROLE_MODES,
    D_INTERNAL_DESCRIBE_ROLE_CALLABLE,
    D_INTERNAL_DESCRIBE_ROLE_CALLEE,
    D_INTERNAL_DESCRIBE_ROLE_ADJACENT,
    D_INTERNAL_DESCRIBE_ROLE_NO_JUXTAPOSE,
    D_INTERNAL_DESCRIBE_ROLE_COUNT
};

// D_INTERNAL_DESCRIBE_ROLE_IF_ATOM
//   constant: a role's plan bit for one that makes its token a leaf, at the
// sentence.
#define D_INTERNAL_DESCRIBE_ROLE_IF_ATOM    (1u << 0)

// D_INTERNAL_DESCRIBE_ROLE_IF_OP
//   constant: a role's plan bit for one that begins an operator, at the
// sentence.
#define D_INTERNAL_DESCRIBE_ROLE_IF_OP      (1u << 1)

// D_INTERNAL_DESCRIBE_ROLE_IF_CUSTOM
//   constant: a role's plan bit for one read by the language's hook, at the
// sentence.
#define D_INTERNAL_DESCRIBE_ROLE_IF_CUSTOM  (1u << 2)

// D_INTERNAL_DESCRIBE_ROLE_IF_MODES
//   constant: a role's plan bit for one that is not there in every mode, at the
// sentence.
#define D_INTERNAL_DESCRIBE_ROLE_IF_MODES   (1u << 3)

// dj_internal_describe_positions
//   constant: a position's name, by its number, D_PARSE_EXPR_OPERAND or
// _OPERATOR.
static const char* const dj_internal_describe_positions[] =
{
    "operand", "operator"
};

// dj_internal_describe_role_kinds
//   constant: a role kind's name, by its D_PARSE_EXPR_ROLE_ number.
static const char* const dj_internal_describe_role_kinds[] =
{
    NULL, "atom", "operator", "custom"
};
D_STATIC_ASSERT( (sizeof(dj_internal_describe_role_kinds) /
                  sizeof(dj_internal_describe_role_kinds[0])) ==
                     (D_PARSE_EXPR_ROLE_CUSTOM + 1u),
                 "describe: a name for each role kind");

/**
 * @brief A role's plan: its kind, and its modes where it has any, at the
 *        sentence.
 *
 * @param[in] _object  the role described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static uint32_t
d_internal_describe_role_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_parse_expr_role* const role =
        (const struct dj_parse_expr_role*)_object;
    uint32_t                               bits = 0u;

    bits |= d_internal_describe_bit((role->kind == D_PARSE_EXPR_ROLE_ATOM),
                                    _ring,
                                    D_DESC_RING_SENTENCE,
                                    D_INTERNAL_DESCRIBE_ROLE_IF_ATOM);
    bits |= d_internal_describe_bit((role->kind == D_PARSE_EXPR_ROLE_OP),
                                    _ring,
                                    D_DESC_RING_SENTENCE,
                                    D_INTERNAL_DESCRIBE_ROLE_IF_OP);
    bits |= d_internal_describe_bit((role->kind == D_PARSE_EXPR_ROLE_CUSTOM),
                                    _ring,
                                    D_DESC_RING_SENTENCE,
                                    D_INTERNAL_DESCRIBE_ROLE_IF_CUSTOM);
    bits |= d_internal_describe_bit((role->modes != 0u),
                                    _ring,
                                    D_DESC_RING_SENTENCE,
                                    D_INTERNAL_DESCRIBE_ROLE_IF_MODES);

    return bits;
}

/**
 * @brief Reads one of a role's fields.
 *
 * @param[in] _object  the role described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for what the role does not have.
 */
static struct dj_ostream_value
d_internal_describe_role_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_parse_expr_role* const role =
        (const struct dj_parse_expr_role*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_INTERNAL_DESCRIBE_ROLE_CLASS:
            return d_internal_describe_number(role->cls);
        case D_INTERNAL_DESCRIBE_ROLE_POSITION:
            return d_internal_describe_name(
                       dj_internal_describe_positions,
                       sizeof(dj_internal_describe_positions) /
                           sizeof(dj_internal_describe_positions[0]),
                       role->position);
        case D_INTERNAL_DESCRIBE_ROLE_KIND:
            return d_internal_describe_name(
                       dj_internal_describe_role_kinds,
                       sizeof(dj_internal_describe_role_kinds) /
                           sizeof(dj_internal_describe_role_kinds[0]),
                       role->kind);
        case D_INTERNAL_DESCRIBE_ROLE_OPERATOR:
            return d_internal_describe_id(role->op);
        case D_INTERNAL_DESCRIBE_ROLE_MODES:
            return (role->modes != 0u)
                   ? d_internal_describe_number(role->modes)
                   : d_ostream_value_none();
        case D_INTERNAL_DESCRIBE_ROLE_CALLABLE:
            return d_internal_describe_flag(role->flags,
                                            D_PARSE_EXPR_ROLE_CALLABLE);
        case D_INTERNAL_DESCRIBE_ROLE_CALLEE:
            return d_internal_describe_flag(role->flags,
                                            D_PARSE_EXPR_ROLE_CALLEE);
        case D_INTERNAL_DESCRIBE_ROLE_ADJACENT:
            return d_internal_describe_flag(role->flags,
                                            D_PARSE_EXPR_ROLE_ADJACENT);
        case D_INTERNAL_DESCRIBE_ROLE_NO_JUXTAPOSE:
            return d_internal_describe_flag(role->flags,
                                            D_PARSE_EXPR_ROLE_NO_JUXTAPOSE);
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_describe_role_of[] =
    { D_DESC_T("of token class "), D_DESC_F(D_INTERNAL_DESCRIBE_ROLE_CLASS),
      D_DESC_T(" in "), D_DESC_F(D_INTERNAL_DESCRIBE_ROLE_POSITION),
      D_DESC_T(" position"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_describe_role_atom[] =
    { D_DESC_T("The token is a leaf."), D_DESC_END };
static const struct dj_desc_op dj_internal_describe_role_op[] =
    { D_DESC_T("The token begins operator "),
      D_DESC_F(D_INTERNAL_DESCRIBE_ROLE_OPERATOR), D_DESC_T("."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_describe_role_custom[] =
    { D_DESC_T("A hook of the language's reads the token."), D_DESC_END };
static const struct dj_desc_op dj_internal_describe_role_modes[] =
    { D_DESC_T("It is there only in the modes whose bits make "),
      D_DESC_F(D_INTERNAL_DESCRIBE_ROLE_MODES), D_DESC_T("."), D_DESC_END };
#endif
static const struct dj_desc_op dj_internal_describe_role_noun[] =
    { D_DESC_T("expression role"), D_DESC_END };

// dj_internal_describe_role_units
//   constant: a role's units.
static const struct dj_desc_unit dj_internal_describe_role_units[] =
{
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_describe_role_noun),
#if D_DESC_BUILT(LINE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_COMPLEMENT,
                0u,
                0u,
                dj_internal_describe_role_of),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_ROLE_IF_ATOM,
                0u,
                dj_internal_describe_role_atom),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_ROLE_IF_OP,
                0u,
                dj_internal_describe_role_op),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_ROLE_IF_CUSTOM,
                0u,
                dj_internal_describe_role_custom),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_ROLE_IF_MODES,
                0u,
                dj_internal_describe_role_modes),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
// dj_internal_describe_role_fields
//   constant: a role's field list.
static const struct dj_desc_field dj_internal_describe_role_fields[] =
{
    D_DESC_FIELD("class",
                 "token class",
                 D_DESC_LAYER_IDENTITY,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("position",
                 "position",
                 D_DESC_LAYER_IDENTITY,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("kind",
                 "kind",
                 D_DESC_LAYER_POLICY,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("operator",
                 "operator",
                 D_DESC_LAYER_POLICY,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("modes",
                 "modes it is there in",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("callable",
                 "may be called",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("callee",
                 "calls what it follows",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("adjacent",
                 "only where no space precedes",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("no_juxtapose",
                 "never begins a juxtaposed operand",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED)
};
D_STATIC_ASSERT( (sizeof(dj_internal_describe_role_fields) /
                  sizeof(dj_internal_describe_role_fields[0])) ==
                     (size_t)D_INTERNAL_DESCRIBE_ROLE_COUNT,
                 "describe: a row for each of a role's facts");
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

// dj_desc_type_dj_parse_expr_role
//   constant: a role, as desc describes it.
const struct dj_desc_type dj_desc_type_dj_parse_expr_role =
{
    "parse_expr_role",
    "expression role",
    D_DESC_UNITS_TABLE(dj_internal_describe_role_units),
    D_DESC_FIELDS_TABLE(dj_internal_describe_role_fields),
    d_internal_describe_role_plan,
    d_internal_describe_role_read,
    NULL
};


//==============================================================================
// 4.  THE SIGNATURE
//==============================================================================

// dj_internal_describe_signature_field
//   enum: a signature's facts, in its field list's order.
enum dj_internal_describe_signature_field
{
    D_INTERNAL_DESCRIBE_SIGNATURE_SEALED = 0,
    D_INTERNAL_DESCRIBE_SIGNATURE_OPERATOR_COUNT,
    D_INTERNAL_DESCRIBE_SIGNATURE_ROLE_COUNT,
    D_INTERNAL_DESCRIBE_SIGNATURE_JUXTAPOSE,
    D_INTERNAL_DESCRIBE_SIGNATURE_JUXTAPOSE_ASKS,
    D_INTERNAL_DESCRIBE_SIGNATURE_OPERATOR_CAPACITY,
    D_INTERNAL_DESCRIBE_SIGNATURE_ROLE_CAPACITY,
    D_INTERNAL_DESCRIBE_SIGNATURE_COUNT
};

// D_INTERNAL_DESCRIBE_SIGNATURE_IF_SEALED
//   constant: a signature's plan bit for one checked and indexed, at the line.
#define D_INTERNAL_DESCRIBE_SIGNATURE_IF_SEALED     (1u << 0)

// D_INTERNAL_DESCRIBE_SIGNATURE_IF_UNSEALED
//   constant: a signature's plan bit for one that is not yet, at the line.
#define D_INTERNAL_DESCRIBE_SIGNATURE_IF_UNSEALED   (1u << 1)

// D_INTERNAL_DESCRIBE_SIGNATURE_IF_EMPTY
//   constant: a signature's plan bit for one with neither operators nor roles,
// at the line.
#define D_INTERNAL_DESCRIBE_SIGNATURE_IF_EMPTY      (1u << 2)

// D_INTERNAL_DESCRIBE_SIGNATURE_IF_JUXTAPOSE
//   constant: a signature's plan bit for one that reads two operands side by
// side, whichever they are, at the sentence.
#define D_INTERNAL_DESCRIBE_SIGNATURE_IF_JUXTAPOSE  (1u << 3)

// D_INTERNAL_DESCRIBE_SIGNATURE_IF_ASKS
//   constant: a signature's plan bit for one that reads two operands side by
// side where the language allows it, at the sentence.
#define D_INTERNAL_DESCRIBE_SIGNATURE_IF_ASKS       (1u << 4)

/**
 * @brief A signature's plan: sealed or not, and empty, at the line; what two
 *        operands side by side are at the sentence.
 *
 * @param[in] _object  the signature described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static uint32_t
d_internal_describe_signature_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_parse_expr_signature* const signature =
        (const struct dj_parse_expr_signature*)_object;
    const bool                                  sealed    =
        ((signature->flags & D_PARSE_EXPR_SIGNATURE_SEALED) != 0u);
    const bool                                  juxtapose =
        (signature->juxtapose != D_PARSE_EXPR_OP_NONE);
    const bool                                  asks      =
        (signature->may_juxtapose != NULL);
    uint32_t                                    bits      = 0u;

    bits |= d_internal_describe_bit(sealed,
                                    _ring,
                                    D_DESC_RING_LINE,
                                    D_INTERNAL_DESCRIBE_SIGNATURE_IF_SEALED);
    bits |= d_internal_describe_bit(!sealed,
                                    _ring,
                                    D_DESC_RING_LINE,
                                    D_INTERNAL_DESCRIBE_SIGNATURE_IF_UNSEALED);
    bits |= d_internal_describe_bit(( (signature->op_count == 0u) &&
                                      (signature->role_count == 0u) ),
                                    _ring,
                                    D_DESC_RING_LINE,
                                    D_INTERNAL_DESCRIBE_SIGNATURE_IF_EMPTY);
    bits |= d_internal_describe_bit(( (juxtapose) &&
                                      (!asks) ),
                                    _ring,
                                    D_DESC_RING_SENTENCE,
                                    D_INTERNAL_DESCRIBE_SIGNATURE_IF_JUXTAPOSE);
    bits |= d_internal_describe_bit(( (juxtapose) &&
                                      (asks) ),
                                    _ring,
                                    D_DESC_RING_SENTENCE,
                                    D_INTERNAL_DESCRIBE_SIGNATURE_IF_ASKS);

    return bits;
}

/**
 * @brief Reads one of a signature's fields.
 *
 * @param[in] _object  the signature described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for what the signature does not have.
 */
static struct dj_ostream_value
d_internal_describe_signature_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_parse_expr_signature* const signature =
        (const struct dj_parse_expr_signature*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_INTERNAL_DESCRIBE_SIGNATURE_SEALED:
            return d_internal_describe_flag(signature->flags,
                                            D_PARSE_EXPR_SIGNATURE_SEALED);
        case D_INTERNAL_DESCRIBE_SIGNATURE_OPERATOR_COUNT:
            return d_internal_describe_number(signature->op_count);
        case D_INTERNAL_DESCRIBE_SIGNATURE_ROLE_COUNT:
            return d_internal_describe_number(signature->role_count);
        case D_INTERNAL_DESCRIBE_SIGNATURE_JUXTAPOSE:
            return d_internal_describe_id(signature->juxtapose);
        case D_INTERNAL_DESCRIBE_SIGNATURE_JUXTAPOSE_ASKS:
            // of a signature that has the operator alone
            return (signature->juxtapose != D_PARSE_EXPR_OP_NONE)
                   ? d_ostream_value_bool((signature->may_juxtapose) ? 1 : 0)
                   : d_ostream_value_none();
        case D_INTERNAL_DESCRIBE_SIGNATURE_OPERATOR_CAPACITY:
            return d_internal_describe_number(signature->op_capacity);
        case D_INTERNAL_DESCRIBE_SIGNATURE_ROLE_CAPACITY:
            return d_internal_describe_number(signature->role_capacity);
        default:
            return d_ostream_value_none();
    }
}

/**
 * @brief A signature's contents: its operators, then its roles, a list of
 *        each.
 *
 * @param[in]     _object  the signature.
 * @param[in,out] _sink    the sink.
 * @return 0 while the sink takes facts; 1 once it has stopped.
 */
static int
d_internal_describe_signature_contents(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_parse_expr_signature* const signature =
        (const struct dj_parse_expr_signature*)_object;

    // its operators, then its roles
    if (d_internal_describe_each(_sink,
                                 "operators",
                                 &dj_desc_type_dj_parse_expr_op,
                                 signature->ops,
                                 sizeof(signature->ops[0]),
                                 signature->op_count) != 0)
    {
        return 1;
    }

    return d_internal_describe_each(_sink,
                                    "roles",
                                    &dj_desc_type_dj_parse_expr_role,
                                    signature->roles,
                                    sizeof(signature->roles[0]),
                                    signature->role_count);
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_describe_signature_sealed[] =
    { D_DESC_T("sealed"), D_DESC_END };
static const struct dj_desc_op dj_internal_describe_signature_unsealed[] =
    { D_DESC_T("unsealed"), D_DESC_END };
static const struct dj_desc_op dj_internal_describe_signature_empty[] =
    { D_DESC_T("empty"), D_DESC_END };
static const struct dj_desc_op dj_internal_describe_signature_operators[] =
    { D_DESC_F(D_INTERNAL_DESCRIBE_SIGNATURE_OPERATOR_COUNT),
      D_DESC_T(" operator"), D_DESC_PL, D_DESC_END };
static const struct dj_desc_op dj_internal_describe_signature_roles[] =
    { D_DESC_F(D_INTERNAL_DESCRIBE_SIGNATURE_ROLE_COUNT), D_DESC_T(" role"),
      D_DESC_PL, D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_describe_signature_juxtapose[] =
    { D_DESC_T("Two operands side by side are its operator "),
      D_DESC_F(D_INTERNAL_DESCRIBE_SIGNATURE_JUXTAPOSE), D_DESC_T("."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_describe_signature_asks[] =
    { D_DESC_T("Two operands side by side are its operator "),
      D_DESC_F(D_INTERNAL_DESCRIBE_SIGNATURE_JUXTAPOSE),
      D_DESC_T(", where the language allows it."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, COST)
static const struct dj_desc_op dj_internal_describe_signature_room[] =
    { D_DESC_T("It has room for "),
      D_DESC_F(D_INTERNAL_DESCRIBE_SIGNATURE_OPERATOR_CAPACITY),
      D_DESC_T(" operator"), D_DESC_PL, D_DESC_T(" and "),
      D_DESC_F(D_INTERNAL_DESCRIBE_SIGNATURE_ROLE_CAPACITY),
      D_DESC_T(" role"), D_DESC_PL, D_DESC_T("."), D_DESC_END };
#endif
static const struct dj_desc_op dj_internal_describe_signature_noun[] =
    { D_DESC_T("expression signature"), D_DESC_END };

// dj_internal_describe_signature_units
//   constant: a signature's units.
static const struct dj_desc_unit dj_internal_describe_signature_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_INTERNAL_DESCRIBE_SIGNATURE_IF_SEALED,
                0u,
                dj_internal_describe_signature_sealed),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_INTERNAL_DESCRIBE_SIGNATURE_IF_UNSEALED,
                0u,
                dj_internal_describe_signature_unsealed),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_INTERNAL_DESCRIBE_SIGNATURE_IF_EMPTY,
                0u,
                dj_internal_describe_signature_empty),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_describe_signature_noun),
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                D_INTERNAL_DESCRIBE_SIGNATURE_IF_EMPTY,
                dj_internal_describe_signature_operators),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                D_INTERNAL_DESCRIBE_SIGNATURE_IF_EMPTY,
                dj_internal_describe_signature_roles),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_SIGNATURE_IF_JUXTAPOSE,
                0u,
                dj_internal_describe_signature_juxtapose),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_SIGNATURE_IF_ASKS,
                0u,
                dj_internal_describe_signature_asks),
#endif
#if D_DESC_BUILT(DETAILED, COST)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_COST,
                D_DESC_SLOT_REMARK,
                0u,
                0u,
                dj_internal_describe_signature_room),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
// dj_internal_describe_signature_fields
//   constant: a signature's field list.
static const struct dj_desc_field dj_internal_describe_signature_fields[] =
{
    D_DESC_FIELD("sealed",
                 "sealed",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("operator_count",
                 "operators",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("role_count",
                 "roles",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("juxtapose",
                 "juxtaposition operator",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("juxtapose_asks",
                 "the language is asked first",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("operator_capacity",
                 "room for operators",
                 D_DESC_LAYER_COST,
                 3u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("role_capacity",
                 "room for roles",
                 D_DESC_LAYER_COST,
                 3u,
                 D_DESC_TRUTH_OBSERVED)
};
D_STATIC_ASSERT( (sizeof(dj_internal_describe_signature_fields) /
                  sizeof(dj_internal_describe_signature_fields[0])) ==
                     (size_t)D_INTERNAL_DESCRIBE_SIGNATURE_COUNT,
                 "describe: a row for each of a signature's facts");
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

// dj_desc_type_dj_parse_expr_signature
//   constant: a signature, as desc describes it.
const struct dj_desc_type dj_desc_type_dj_parse_expr_signature =
{
    "parse_expr_signature",
    "expression signature",
    D_DESC_UNITS_TABLE(dj_internal_describe_signature_units),
    D_DESC_FIELDS_TABLE(dj_internal_describe_signature_fields),
    d_internal_describe_signature_plan,
    d_internal_describe_signature_read,
    d_internal_describe_signature_contents
};


//==============================================================================
// 5.  A NODE
//==============================================================================

// dj_internal_describe_node_field
//   enum: a node's facts, in its field list's order.
enum dj_internal_describe_node_field
{
    D_INTERNAL_DESCRIBE_NODE_KIND = 0,
    D_INTERNAL_DESCRIBE_NODE_OPERATOR,
    D_INTERNAL_DESCRIBE_NODE_OPERAND_COUNT,
    D_INTERNAL_DESCRIBE_NODE_CLASS,
    D_INTERNAL_DESCRIBE_NODE_VALUE,
    D_INTERNAL_DESCRIBE_NODE_DEPTH,
    D_INTERNAL_DESCRIBE_NODE_OFFSET,
    D_INTERNAL_DESCRIBE_NODE_LENGTH,
    D_INTERNAL_DESCRIBE_NODE_GROUPED,
    D_INTERNAL_DESCRIBE_NODE_CHAIN,
    D_INTERNAL_DESCRIBE_NODE_JUXTAPOSED,
    D_INTERNAL_DESCRIBE_NODE_FLATTENED,
    D_INTERNAL_DESCRIBE_NODE_ROWS,
    D_INTERNAL_DESCRIBE_NODE_COUNT
};

// D_INTERNAL_DESCRIBE_NODE_IF_LEAF
//   constant: a node's plan bit for a leaf, at the line.
#define D_INTERNAL_DESCRIBE_NODE_IF_LEAF     (1u << 0)

// D_INTERNAL_DESCRIBE_NODE_IF_APPLY
//   constant: a node's plan bit for an application, at the line.
#define D_INTERNAL_DESCRIBE_NODE_IF_APPLY    (1u << 1)

// D_INTERNAL_DESCRIBE_NODE_IF_HOLE
//   constant: a node's plan bit for a hole, at the line.
#define D_INTERNAL_DESCRIBE_NODE_IF_HOLE     (1u << 2)

// D_INTERNAL_DESCRIBE_NODE_IF_GROUPED
//   constant: a node's plan bit for one written in a group's brackets, at the
// sentence.
#define D_INTERNAL_DESCRIBE_NODE_IF_GROUPED  (1u << 3)

// D_INTERNAL_DESCRIBE_NODE_IF_READ
//   constant: a node's plan bit for one with bytes of its own, at the sentence.
#define D_INTERNAL_DESCRIBE_NODE_IF_READ     (1u << 4)

// dj_internal_describe_node_kinds
//   constant: a node kind's name, by its D_PARSE_EXPR_NODE_ number.
static const char* const dj_internal_describe_node_kinds[] =
{
    NULL, "leaf", "apply", "hole"
};
D_STATIC_ASSERT( (sizeof(dj_internal_describe_node_kinds) /
                  sizeof(dj_internal_describe_node_kinds[0])) ==
                     (D_PARSE_EXPR_NODE_HOLE + 1u),
                 "describe: a name for each node kind");

/**
 * @brief A node's plan: its kind at the line, and its brackets at the
 *        sentence.
 *
 * @param[in] _object  the node described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static uint32_t
d_internal_describe_node_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_parse_expr_node* const node =
        (const struct dj_parse_expr_node*)_object;
    uint32_t                               bits = 0u;

    bits |= d_internal_describe_bit((node->kind == D_PARSE_EXPR_NODE_LEAF),
                                    _ring,
                                    D_DESC_RING_LINE,
                                    D_INTERNAL_DESCRIBE_NODE_IF_LEAF);
    bits |= d_internal_describe_bit((node->kind == D_PARSE_EXPR_NODE_APPLY),
                                    _ring,
                                    D_DESC_RING_LINE,
                                    D_INTERNAL_DESCRIBE_NODE_IF_APPLY);
    bits |= d_internal_describe_bit((node->kind == D_PARSE_EXPR_NODE_HOLE),
                                    _ring,
                                    D_DESC_RING_LINE,
                                    D_INTERNAL_DESCRIBE_NODE_IF_HOLE);
    bits |= d_internal_describe_bit(
                ((node->flags & D_PARSE_EXPR_NODE_GROUPED) != 0u),
                _ring,
                D_DESC_RING_SENTENCE,
                D_INTERNAL_DESCRIBE_NODE_IF_GROUPED);
    bits |= d_internal_describe_bit((node->length != 0u),
                                    _ring,
                                    D_DESC_RING_SENTENCE,
                                    D_INTERNAL_DESCRIBE_NODE_IF_READ);

    return bits;
}

/**
 * @brief Reads one of a node's fields.
 *
 * @param[in] _object  the node described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for what a node of its kind does not have.
 */
static struct dj_ostream_value
d_internal_describe_node_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_parse_expr_node* const node  =
        (const struct dj_parse_expr_node*)_object;
    const bool                             leaf  =
        (node->kind == D_PARSE_EXPR_NODE_LEAF);
    const bool                             apply =
        (node->kind == D_PARSE_EXPR_NODE_APPLY);

    // the field, by its number
    switch (_field)
    {
        case D_INTERNAL_DESCRIBE_NODE_KIND:
            return d_internal_describe_name(
                       dj_internal_describe_node_kinds,
                       sizeof(dj_internal_describe_node_kinds) /
                           sizeof(dj_internal_describe_node_kinds[0]),
                       node->kind);
        case D_INTERNAL_DESCRIBE_NODE_OPERATOR:
            return (apply) ? d_internal_describe_number(node->op)
                           : d_ostream_value_none();
        case D_INTERNAL_DESCRIBE_NODE_OPERAND_COUNT:
            return (apply) ? d_internal_describe_number(node->count)
                           : d_ostream_value_none();
        case D_INTERNAL_DESCRIBE_NODE_CLASS:
            return (leaf) ? d_internal_describe_number(node->op)
                          : d_ostream_value_none();
        case D_INTERNAL_DESCRIBE_NODE_VALUE:
            return (leaf) ? d_internal_describe_number(node->first)
                          : d_ostream_value_none();
        case D_INTERNAL_DESCRIBE_NODE_DEPTH:
            return d_internal_describe_number(node->depth);
        case D_INTERNAL_DESCRIBE_NODE_OFFSET:
            return d_internal_describe_number(node->offset);
        case D_INTERNAL_DESCRIBE_NODE_LENGTH:
            return d_internal_describe_number(node->length);
        case D_INTERNAL_DESCRIBE_NODE_GROUPED:
            return d_internal_describe_flag(node->flags,
                                            D_PARSE_EXPR_NODE_GROUPED);
        case D_INTERNAL_DESCRIBE_NODE_CHAIN:
            return d_internal_describe_flag(node->flags,
                                            D_PARSE_EXPR_NODE_CHAIN);
        case D_INTERNAL_DESCRIBE_NODE_JUXTAPOSED:
            return d_internal_describe_flag(node->flags,
                                            D_PARSE_EXPR_NODE_JUXTAPOSED);
        case D_INTERNAL_DESCRIBE_NODE_FLATTENED:
            return d_internal_describe_flag(node->flags,
                                            D_PARSE_EXPR_NODE_FLATTENED);
        case D_INTERNAL_DESCRIBE_NODE_ROWS:
            return d_internal_describe_flag(node->flags,
                                            D_PARSE_EXPR_NODE_ROWS);
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_describe_node_leaf[] =
    { D_DESC_T("made from a token of class "),
      D_DESC_F(D_INTERNAL_DESCRIBE_NODE_CLASS), D_DESC_END };
static const struct dj_desc_op dj_internal_describe_node_apply[] =
    { D_DESC_T("applying operator "),
      D_DESC_F(D_INTERNAL_DESCRIBE_NODE_OPERATOR), D_DESC_T(" to "),
      D_DESC_F(D_INTERNAL_DESCRIBE_NODE_OPERAND_COUNT), D_DESC_T(" operand"),
      D_DESC_PL, D_DESC_END };
static const struct dj_desc_op dj_internal_describe_node_hole[] =
    { D_DESC_T("standing for a missing operand"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, PROVENANCE)
static const struct dj_desc_op dj_internal_describe_node_span[] =
    { D_DESC_T("It was read from "),
      D_DESC_F(D_INTERNAL_DESCRIBE_NODE_LENGTH), D_DESC_T(" byte"),
      D_DESC_PL, D_DESC_T(" at offset "),
      D_DESC_F(D_INTERNAL_DESCRIBE_NODE_OFFSET), D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_describe_node_place[] =
    { D_DESC_T("It stands at offset "),
      D_DESC_F(D_INTERNAL_DESCRIBE_NODE_OFFSET), D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, STATE)
static const struct dj_desc_op dj_internal_describe_node_grouped[] =
    { D_DESC_T("It was written in a group's brackets."), D_DESC_END };
#endif
static const struct dj_desc_op dj_internal_describe_node_noun[] =
    { D_DESC_T("expression node"), D_DESC_END };

// dj_internal_describe_node_units
//   constant: a node's units.
static const struct dj_desc_unit dj_internal_describe_node_units[] =
{
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_describe_node_noun),
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_COMPLEMENT,
                D_INTERNAL_DESCRIBE_NODE_IF_LEAF,
                0u,
                dj_internal_describe_node_leaf),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_COMPLEMENT,
                D_INTERNAL_DESCRIBE_NODE_IF_APPLY,
                0u,
                dj_internal_describe_node_apply),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_COMPLEMENT,
                D_INTERNAL_DESCRIBE_NODE_IF_HOLE,
                0u,
                dj_internal_describe_node_hole),
#endif
#if D_DESC_BUILT(SENTENCE, PROVENANCE)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_PROVENANCE,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_NODE_IF_READ,
                0u,
                dj_internal_describe_node_span),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_PROVENANCE,
                D_DESC_SLOT_REMARK,
                0u,
                D_INTERNAL_DESCRIBE_NODE_IF_READ,
                dj_internal_describe_node_place),
#endif
#if D_DESC_BUILT(SENTENCE, STATE)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_NODE_IF_GROUPED,
                0u,
                dj_internal_describe_node_grouped),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
// dj_internal_describe_node_fields
//   constant: a node's field list.
static const struct dj_desc_field dj_internal_describe_node_fields[] =
{
    D_DESC_FIELD("kind",
                 "kind",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("operator",
                 "operator",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("operand_count",
                 "operands",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("class",
                 "token class",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("value",
                 "value",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("depth",
                 "depth",
                 D_DESC_LAYER_STATE,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("offset",
                 "offset",
                 D_DESC_LAYER_PROVENANCE,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("length",
                 "length",
                 D_DESC_LAYER_PROVENANCE,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("grouped",
                 "written in a group",
                 D_DESC_LAYER_STATE,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("chain",
                 "joins a chain's links",
                 D_DESC_LAYER_STATE,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("juxtaposed",
                 "written with no operator",
                 D_DESC_LAYER_STATE,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("flattened",
                 "collects a run",
                 D_DESC_LAYER_STATE,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("rows",
                 "written in rows",
                 D_DESC_LAYER_STATE,
                 2u,
                 D_DESC_TRUTH_OBSERVED)
};
D_STATIC_ASSERT( (sizeof(dj_internal_describe_node_fields) /
                  sizeof(dj_internal_describe_node_fields[0])) ==
                     (size_t)D_INTERNAL_DESCRIBE_NODE_COUNT,
                 "describe: a row for each of a node's facts");
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

// dj_desc_type_dj_parse_expr_node
//   constant: a node, as desc describes it.
const struct dj_desc_type dj_desc_type_dj_parse_expr_node =
{
    "parse_expr_node",
    "expression node",
    D_DESC_UNITS_TABLE(dj_internal_describe_node_units),
    D_DESC_FIELDS_TABLE(dj_internal_describe_node_fields),
    d_internal_describe_node_plan,
    d_internal_describe_node_read,
    NULL
};


//==============================================================================
// 6.  THE TERM
//==============================================================================

// dj_internal_describe_term_field
//   enum: a term's facts, in its field list's order.
enum dj_internal_describe_term_field
{
    D_INTERNAL_DESCRIBE_TERM_NODE_COUNT = 0,
    D_INTERNAL_DESCRIBE_TERM_DEPTH,
    D_INTERNAL_DESCRIBE_TERM_ROOT,
    D_INTERNAL_DESCRIBE_TERM_HOLES,
    D_INTERNAL_DESCRIBE_TERM_ARGUMENTS,
    D_INTERNAL_DESCRIBE_TERM_NODE_CAPACITY,
    D_INTERNAL_DESCRIBE_TERM_ARGUMENT_CAPACITY,
    D_INTERNAL_DESCRIBE_TERM_COUNT
};

// D_INTERNAL_DESCRIBE_TERM_IF_EMPTY
//   constant: a term's plan bit for one with no node, at the line.
#define D_INTERNAL_DESCRIBE_TERM_IF_EMPTY    (1u << 0)

// D_INTERNAL_DESCRIBE_TERM_IF_HOLES
//   constant: a term's plan bit for one with a hole, at the sentence.
#define D_INTERNAL_DESCRIBE_TERM_IF_HOLES    (1u << 1)

// D_INTERNAL_DESCRIBE_TERM_IF_COUNTED
//   constant: a term's plan bit for one whose holes are counted, which costs a
// walk, at the detailed ring.
#define D_INTERNAL_DESCRIBE_TERM_IF_COUNTED  (1u << 2)

// D_INTERNAL_DESCRIBE_TERM_IF_ROOTED
//   constant: a term's plan bit for one with a root, at the detailed ring.
#define D_INTERNAL_DESCRIBE_TERM_IF_ROOTED   (1u << 3)

/**
 * @brief A term's plan: empty at the line; that it has holes at the sentence,
 *        and how many, with its root, at the detailed ring.
 *
 * @param[in] _object  the term described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static uint32_t
d_internal_describe_term_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_parse_expr_term* const term  =
        (const struct dj_parse_expr_term*)_object;
    const bool                             holes =
        ((term->flags & D_PARSE_EXPR_TERM_HAS_HOLES) != 0u);
    uint32_t                               bits  = 0u;

    bits |= d_internal_describe_bit((term->node_count == 0u),
                                    _ring,
                                    D_DESC_RING_LINE,
                                    D_INTERNAL_DESCRIBE_TERM_IF_EMPTY);
    bits |= d_internal_describe_bit(( (holes) &&
                                      (_ring < D_DESC_RING_DETAILED) ),
                                    _ring,
                                    D_DESC_RING_SENTENCE,
                                    D_INTERNAL_DESCRIBE_TERM_IF_HOLES);
    bits |= d_internal_describe_bit(holes,
                                    _ring,
                                    D_DESC_RING_DETAILED,
                                    D_INTERNAL_DESCRIBE_TERM_IF_COUNTED);
    bits |= d_internal_describe_bit((term->root < term->node_count),
                                    _ring,
                                    D_DESC_RING_DETAILED,
                                    D_INTERNAL_DESCRIBE_TERM_IF_ROOTED);

    return bits;
}

/**
 * @brief How many of a term's nodes are holes.
 *
 * @param[in] _term  the term.
 * @return the count; 0 without a walk where the term says it has none.
 */
static uint32_t
d_internal_describe_holes(
    const struct dj_parse_expr_term* _term
)
{
    uint32_t holes = 0u;

    // a term with none says so
    if ((_term->flags & D_PARSE_EXPR_TERM_HAS_HOLES) == 0u)
    {
        return 0u;
    }

    // each node
    for (uint32_t i = 0u; i < _term->node_count; ++i)
    {
        holes += (_term->nodes[i].kind == D_PARSE_EXPR_NODE_HOLE) ? 1u : 0u;
    }

    return holes;
}

/**
 * @brief Reads one of a term's fields.
 *
 * @param[in] _object  the term described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for the root of a term that has none.
 */
static struct dj_ostream_value
d_internal_describe_term_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_parse_expr_term* const term =
        (const struct dj_parse_expr_term*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_INTERNAL_DESCRIBE_TERM_NODE_COUNT:
            return d_internal_describe_number(term->node_count);
        case D_INTERNAL_DESCRIBE_TERM_DEPTH:
            return d_internal_describe_number(term->depth);
        case D_INTERNAL_DESCRIBE_TERM_ROOT:
            // a term with no node has no root, whatever it holds
            return (term->root < term->node_count)
                   ? d_internal_describe_number(term->root)
                   : d_ostream_value_none();
        case D_INTERNAL_DESCRIBE_TERM_HOLES:
            return d_internal_describe_number(d_internal_describe_holes(term));
        case D_INTERNAL_DESCRIBE_TERM_ARGUMENTS:
            return d_internal_describe_number(term->arg_count);
        case D_INTERNAL_DESCRIBE_TERM_NODE_CAPACITY:
            return d_internal_describe_number(term->node_capacity);
        case D_INTERNAL_DESCRIBE_TERM_ARGUMENT_CAPACITY:
            return d_internal_describe_number(term->arg_capacity);
        default:
            return d_ostream_value_none();
    }
}

/**
 * @brief Gives where an application's children are among its term's nodes, a
 *        fact each keyed by its place, in a list of their own.
 *
 * @param[in,out] _sink  the sink.
 * @param[in]     _term  the term.
 * @param[in]     _node  the node; nothing is given for one that is not an
 *                       application.
 */
static void
d_internal_describe_operands(
    struct dj_desc_sink*             _sink,
    const struct dj_parse_expr_term* _term,
    const struct dj_parse_expr_node* _node
)
{
    // an application's, where the sink takes their list
    if ( (_node->kind != D_PARSE_EXPR_NODE_APPLY) ||
         (d_desc_enter_list(_sink,
                            "operands",
                            NULL) == 0) )
    {
        return;
    }

    // each child the term has room for, so that a term gone wrong is described
    // and not run past
    for (uint32_t i = 0u;
         ( (i < _node->count)                 &&
           (_node->first < _term->arg_count)  &&
           (i < (uint32_t)(_term->arg_count - _node->first)) );
         ++i)
    {
        char key[D_INTERNAL_DESCRIBE_KEY] = {0};

        d_internal_describe_key(key,
                                i);

        // the child's place; a sink that stops ends them
        if (d_desc_emit(_sink,
                        key,
                        NULL,
                        d_internal_describe_number(
                            _term->args[_node->first + i]),
                        (uint32_t)D_DESC_LAYER_STATE,
                        1u,
                        (uint32_t)D_DESC_TRUTH_OBSERVED) != 0)
        {
            break;
        }
    }

    d_desc_leave(_sink);

    return;
}

/**
 * @brief A term's contents: its nodes, a list under "nodes", an
 *        application's with its children's places.
 *
 * @param[in]     _object  the term.
 * @param[in,out] _sink    the sink.
 * @return 0 while the sink takes facts; 1 once it has stopped.
 */
static int
d_internal_describe_term_contents(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_parse_expr_term* const term =
        (const struct dj_parse_expr_term*)_object;

    // a sink that takes no contents, or no more
    if (d_desc_enter_list(_sink,
                          "nodes",
                          NULL) == 0)
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    // each under its place, which is what names it, while the sink takes them
    for (uint32_t i = 0u;
         ( (i < term->node_count)  &&
           (_sink->stopped == 0u)  &&
           (d_internal_describe_place(_sink,
                                      i) != 0) );
         ++i)
    {
        (void)d_desc_facts(&dj_desc_type_dj_parse_expr_node,
                           &term->nodes[i],
                           _sink);
        d_internal_describe_operands(_sink,
                                     term,
                                     &term->nodes[i]);
        d_desc_leave(_sink);
    }

    d_desc_leave(_sink);

    return (_sink->stopped != 0u) ? 1 : 0;
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_describe_term_empty[] =
    { D_DESC_T("empty"), D_DESC_END };
static const struct dj_desc_op dj_internal_describe_term_nodes[] =
    { D_DESC_F(D_INTERNAL_DESCRIBE_TERM_NODE_COUNT), D_DESC_T(" node"),
      D_DESC_PL, D_DESC_END };
static const struct dj_desc_op dj_internal_describe_term_depth[] =
    { D_DESC_T("a depth of "), D_DESC_F(D_INTERNAL_DESCRIBE_TERM_DEPTH),
      D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, HEALTH)
static const struct dj_desc_op dj_internal_describe_term_holes[] =
    { D_DESC_T("It lacks operands."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, HEALTH)
static const struct dj_desc_op dj_internal_describe_term_counted[] =
    { D_DESC_T("It lacks "), D_DESC_F(D_INTERNAL_DESCRIBE_TERM_HOLES),
      D_DESC_T(" operand"), D_DESC_PL, D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, STATE)
static const struct dj_desc_op dj_internal_describe_term_root[] =
    { D_DESC_T("Its root is node "),
      D_DESC_F(D_INTERNAL_DESCRIBE_TERM_ROOT), D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, COST)
static const struct dj_desc_op dj_internal_describe_term_room[] =
    { D_DESC_T("It has room for "),
      D_DESC_F(D_INTERNAL_DESCRIBE_TERM_NODE_CAPACITY), D_DESC_T(" node"),
      D_DESC_PL, D_DESC_T(" and "),
      D_DESC_F(D_INTERNAL_DESCRIBE_TERM_ARGUMENT_CAPACITY),
      D_DESC_T(" argument"), D_DESC_PL, D_DESC_T("."), D_DESC_END };
#endif
static const struct dj_desc_op dj_internal_describe_term_noun[] =
    { D_DESC_T("expression term"), D_DESC_END };

// dj_internal_describe_term_units
//   constant: a term's units.
static const struct dj_desc_unit dj_internal_describe_term_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_INTERNAL_DESCRIBE_TERM_IF_EMPTY,
                0u,
                dj_internal_describe_term_empty),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_describe_term_noun),
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                D_INTERNAL_DESCRIBE_TERM_IF_EMPTY,
                dj_internal_describe_term_nodes),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                D_INTERNAL_DESCRIBE_TERM_IF_EMPTY,
                dj_internal_describe_term_depth),
#endif
#if D_DESC_BUILT(SENTENCE, HEALTH)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_HEALTH,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_TERM_IF_HOLES,
                0u,
                dj_internal_describe_term_holes),
#endif
#if D_DESC_BUILT(DETAILED, HEALTH)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_HEALTH,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_TERM_IF_COUNTED,
                0u,
                dj_internal_describe_term_counted),
#endif
#if D_DESC_BUILT(DETAILED, STATE)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_REMARK,
                D_INTERNAL_DESCRIBE_TERM_IF_ROOTED,
                0u,
                dj_internal_describe_term_root),
#endif
#if D_DESC_BUILT(DETAILED, COST)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_COST,
                D_DESC_SLOT_REMARK,
                0u,
                0u,
                dj_internal_describe_term_room),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
// dj_internal_describe_term_fields
//   constant: a term's field list.
static const struct dj_desc_field dj_internal_describe_term_fields[] =
{
    D_DESC_FIELD("node_count",
                 "nodes",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("depth",
                 "depth",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("root",
                 "root",
                 D_DESC_LAYER_STATE,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("holes",
                 "missing operands",
                 D_DESC_LAYER_HEALTH,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("arguments",
                 "arguments",
                 D_DESC_LAYER_STATE,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("node_capacity",
                 "room for nodes",
                 D_DESC_LAYER_COST,
                 3u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("argument_capacity",
                 "room for arguments",
                 D_DESC_LAYER_COST,
                 3u,
                 D_DESC_TRUTH_OBSERVED)
};
D_STATIC_ASSERT( (sizeof(dj_internal_describe_term_fields) /
                  sizeof(dj_internal_describe_term_fields[0])) ==
                     (size_t)D_INTERNAL_DESCRIBE_TERM_COUNT,
                 "describe: a row for each of a term's facts");
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

// dj_desc_type_dj_parse_expr_term
//   constant: a term, as desc describes it.
const struct dj_desc_type dj_desc_type_dj_parse_expr_term =
{
    "parse_expr_term",
    "expression term",
    D_DESC_UNITS_TABLE(dj_internal_describe_term_units),
    D_DESC_FIELDS_TABLE(dj_internal_describe_term_fields),
    d_internal_describe_term_plan,
    d_internal_describe_term_read,
    d_internal_describe_term_contents
};


#endif  // D_INTERNAL_PARSE_EXPR_DESCRIBE
