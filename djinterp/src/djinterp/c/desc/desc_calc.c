/*******************************************************************************
* djinterp [desc]                                                    desc_calc.c
*
*   Sums in sentences (desc's parser plan, step 6; L20 A). Where a number may
* stand, a sum may: parse's expression core (expr) reads it from that token,
* in a signature of spoken operators, and the meaning is (calc TREE) in
* expr's operator names. The words are the lexicon's: each op entry names in
* its sense the operator it says (core.lex), and a word of several
* ("divided by", "the sum of") is read as one, as every lexeme is. A number
* is read as the {number} slot reads one (desc_read.c), and a sign word
* before it is its own ("minus 5" is -5); ", and" is "and". The expression
* ends at the first word it cannot go on with, so "push 2 plus 3 onto the
* stack" reads "2 plus 3"; where it cannot end whole ("2 plus onto"), the
* longest part that does is read.
*   Which operator binds first is here, the same in every language: + and -
* at 10; *, / and % at 20; a sign before what is not a number at 25; ^ at
* 30, from the right. "the sum of" and its kind take their last operand at
* 8, above everything, so "the sum of 2 and 3 times 4" is (+ 2 (* 3 4)); the
* group "the quantity X," closes at its comma.
*   A sum's value is worked out exactly (d_desc_calc_value): digits times a
* power of ten, as desc's numbers are, never a double. The writer says a sum
* from the shapes kept here (desc_say.c).
*
*
* path:      /src/djinterp/c/desc/desc_calc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.07
*                                                            revised: 2026.12.18
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_calc.h"  // corresponding header
// djinterp
#include "./desc_internal.h"  // the engine
// djinterp: parse's expression core, its parser, signatures and terms
#include "../../../../inc/djinterp/modules/parse/c/expr/parse.h"      // parse
#include "../../../../inc/djinterp/modules/parse/c/expr/signature.h"  // ops
#include "../../../../inc/djinterp/modules/parse/c/expr/term.h"       // terms
// std
#include <stdbool.h>  // bool, true
#include <stddef.h>   // NULL, size_t
#include <stdlib.h>   // calloc, free
#include <string.h>   // memset, strcmp
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint16_t,
                                                       // uint32_t, INT64_MIN


//==============================================================================
// 1.  THE OPERATORS
//==============================================================================

// D_INTERNAL_DESC_CALC_NUMBER, _COMMA, _OP
//   constants: expr's token classes; 0 is its end.

// D_INTERNAL_DESC_CALC_NUMBER
//   constant: a number, an operand.
#define D_INTERNAL_DESC_CALC_NUMBER   1u

// D_INTERNAL_DESC_CALC_COMMA
//   constant: a comma, which closes a group.
#define D_INTERNAL_DESC_CALC_COMMA    2u

// D_INTERNAL_DESC_CALC_OP
//   constant: the first row's words; a row's are its index plus this.
#define D_INTERNAL_DESC_CALC_OP       8u

// D_INTERNAL_DESC_CALC_LIMIT
//   constant: past the most an exact number's 18 digits hold, as desc reads
// them (desc_text.c).
#define D_INTERNAL_DESC_CALC_LIMIT    INT64_C(1000000000000000000)

// dj_internal_desc_calc_ops
//   constant: every operator a sum has, by its sense in the lexicon; expr's
// id for one is its index plus 1.
static const struct dj_desc_calc_op dj_internal_desc_calc_ops[] =
{
    // sense        head   open          form                 right arity
    //                                                           precedence
    { "+",          "+",   "sum",        D_DESC_CALC_INFIX,     0, 2, 10 },
    { "-",          "-",   "difference", D_DESC_CALC_INFIX,     0, 2, 10 },
    { "*",          "*",   "product",    D_DESC_CALC_INFIX,     0, 2, 20 },
    { "/",          "/",   "quotient",   D_DESC_CALC_INFIX,     0, 2, 20 },
    { "%",          "%",   NULL,         D_DESC_CALC_INFIX,     0, 2, 20 },
    { "^",          "^",   NULL,         D_DESC_CALC_INFIX,     1, 2, 30 },
    { "neg",        "neg", "negation",   D_DESC_CALC_PREFIX,    1, 1, 25 },
    { "sum",        "+",   NULL,         D_DESC_CALC_OPEN,      1, 0,  8 },
    { "difference", "-",   NULL,         D_DESC_CALC_OPEN,      1, 2,  8 },
    { "product",    "*",   NULL,         D_DESC_CALC_OPEN,      1, 0,  8 },
    { "quotient",   "/",   NULL,         D_DESC_CALC_OPEN,      1, 2,  8 },
    { "negation",   "neg", NULL,         D_DESC_CALC_OPEN,      1, 1,  8 },
    { "quantity",   NULL,  NULL,         D_DESC_CALC_GROUP,     0, 1,  0 },
    { "and",        NULL,  NULL,         D_DESC_CALC_PART,      0, 0,  0 }
};

// D_INTERNAL_DESC_CALC_OPS
//   constant: how many rows dj_internal_desc_calc_ops has.
#define D_INTERNAL_DESC_CALC_OPS                                              \
    (sizeof(dj_internal_desc_calc_ops) / sizeof(dj_internal_desc_calc_ops[0]))

/*
d_desc_internal_calc_op
  The row whose sense is the name, searched in order; `NULL` for none, and for a
null name.
*/
const struct dj_desc_calc_op*
d_desc_internal_calc_op(
    const char* _sense
)
{
    // the operations, for the one with this sense
    for (size_t i = 0;
         ( (_sense != NULL) &&
           (i < D_INTERNAL_DESC_CALC_OPS) );
         ++i)
    {
        if (strcmp(dj_internal_desc_calc_ops[i].sense,
                   _sense) == 0)
        {
            return &dj_internal_desc_calc_ops[i];
        }
    }

    return NULL;
}

/*
d_desc_internal_calc_head
  A tree's operator by its head: the row whose words stand between its operands,
or before its one (neg); `NULL` for a head no sum has. The explicit forms' rows
share their heads with these and are passed by.
*/
const struct dj_desc_calc_op*
d_desc_internal_calc_head(
    const char* _head
)
{
    // the operations, for the one a list with this head makes
    for (size_t i = 0;
         ( (_head != NULL) &&
           (i < D_INTERNAL_DESC_CALC_OPS) );
         ++i)
    {
        if ( (dj_internal_desc_calc_ops[i].head != NULL)              &&
             (dj_internal_desc_calc_ops[i].form != D_DESC_CALC_OPEN)  &&
             (strcmp(dj_internal_desc_calc_ops[i].head,
                     _head) == 0) )
        {
            return &dj_internal_desc_calc_ops[i];
        }
    }

    return NULL;
}

/**
 * @brief A row's index: expr's id for it is one more, and its words' class
 *        D_INTERNAL_DESC_CALC_OP more.
 *
 * @param[in] _op  the row, one of dj_internal_desc_calc_ops.
 * @return its index.
 */
static uint32_t
d_internal_desc_calc_index(
    const struct dj_desc_calc_op* _op
)
{
    return (uint32_t)(_op - dj_internal_desc_calc_ops);
}

/*
d_desc_internal_calc_words
  The words a session says an operator's sense with: the first op entry of the
first of its lexicons that has one, as d_desc_internal_find_word looks; `NULL`
where none has. A word a lexicon has taken out is passed by.
*/
const char*
d_desc_internal_calc_words(
    const struct dj_desc* _session,
    const char*           _sense
)
{
    const struct dj_desc_lexicon*   lexicon = NULL;

    // each layer of the session's lexicons, for a word with the sense
    for (size_t l = 0;
         ( (_sense != NULL) &&
           (l < _session->layer_count) );
         ++l)
    {
        lexicon = _session->layers[l];

        // each live entry of the layer
        for (size_t i = 0; i < lexicon->count; ++i)
        {
            const struct dj_desc_entry* entry = &lexicon->entries[i];

            // a live operator word with the sense: its lemma
            if ( (lexicon->dead[i] == 0u)                 &&
                 (entry->category == D_DESC_CATEGORY_OP)  &&
                 (entry->sense != NULL)                   &&
                 (strcmp(entry->sense,
                         _sense) == 0) )
            {
                return entry->lemma;
            }
        }
    }

    return NULL;
}


//==============================================================================
// 2.  THE SIGNATURE
//==============================================================================

// D_INTERNAL_DESC_CALC_EXPR_OPS
//   constant: the most operators expr's signature holds for the rows.
#define D_INTERNAL_DESC_CALC_EXPR_OPS     16u

// D_INTERNAL_DESC_CALC_EXPR_ROLES
//   constant: the most roles its tokens take.
#define D_INTERNAL_DESC_CALC_EXPR_ROLES   32u

// dj_desc_calc
//   struct: what a session reads sums with, made at its first: expr's
// signature of the rows, sealed.
struct dj_desc_calc
{
    struct dj_parse_expr_signature   signature;  // the signature
    struct dj_parse_expr_op          ops[D_INTERNAL_DESC_CALC_EXPR_OPS];
                                                 // its operators
    struct dj_parse_expr_role        roles[D_INTERNAL_DESC_CALC_EXPR_ROLES];
                                                 // its tokens' roles
    int                              status;     // 0 sealed, -1 not
};

/**
 * @brief An explicit form's parts, for two operands or a list: its opening
 *        words, its operands but the last - a list's split at commas - then
 *        "and", and its last operand, which its tail reads at the form's floor.
 *        A group has no tail: a comma closes it.
 *
 * @param[in] _op   the row, an open form or a group.
 * @param[in] _and  the class of "and"'s words.
 * @return the form, as expr's mixfix.
 */
static struct dj_parse_expr_mixfix
d_internal_desc_calc_form(
    const struct dj_desc_calc_op* _op,
    uint32_t                      _and
)
{
    struct dj_parse_expr_mixfix m = { 0 };

    memset(&m,
           0,
           sizeof(m));
    m.parts            = 1u;
    m.part[0]          = D_INTERNAL_DESC_CALC_OP +
                         d_internal_desc_calc_index(_op);
    m.part_spelling[0] = _op->sense;

    // a group, "the sum of A and B", has two parts
    if (_op->form == D_DESC_CALC_GROUP)
    {
        m.parts            = 2u;
        m.part[1]          = D_INTERNAL_DESC_CALC_COMMA;
        m.part_spelling[1] = ",";

        return m;
    }

    m.tail             = 1u;
    m.parts            = 2u;
    m.part[1]          = _and;
    m.part_spelling[1] = "and";

    // an operation of no fixed arity takes a list
    if (_op->arity == 0u)
    {
        m.list_hole          = 1u;
        m.separator          = D_INTERNAL_DESC_CALC_COMMA;
        m.separator_spelling = ",";
        m.min_items          = 1u;
        m.max_items          = D_PARSE_EXPR_ITEMS_UNBOUNDED;
    }

    return m;
}

/**
 * @brief One row into the signature: its operator, and the role its words have.
 *
 * @note An explicit form of one operand, "the negative of", is a prefix that
 *       reads on at the form's floor; a group is transparent, so it leaves no
 *       node. A row that is neither operator nor form (and) defines nothing.
 *
 * @param[in,out] _signature  the signature, not yet sealed.
 * @param[in]     _op         the row.
 * @param[in]     _and        the class of "and"'s words.
 * @return true when defined, false when the signature has no room.
 */
static bool
d_internal_desc_calc_define(
    struct dj_parse_expr_signature* _signature,
    const struct dj_desc_calc_op*   _op,
    uint32_t                        _and
)
{
    struct dj_parse_expr_mixfix   m = { 0 };
    uint32_t                      id  = d_internal_desc_calc_index(_op) + 1u;
    uint32_t                      cls = D_INTERNAL_DESC_CALC_OP + id - 1u;
    uint8_t                       assoc = 0u;

    assoc = _op->right ? D_PARSE_EXPR_ASSOC_RIGHT : D_PARSE_EXPR_ASSOC_LEFT;

    // an explicit form of one operand, "the negative of", is a prefix that
    // reads on at the form's floor
    if ( (_op->form == D_DESC_CALC_PREFIX) ||
         ( (_op->form == D_DESC_CALC_OPEN) &&
           (_op->arity == 1u) ) )
    {
        return ( (d_parse_expr_define_op(_signature,
                                         id,
                                         D_PARSE_EXPR_FORM_PREFIX,
                                         _op->precedence,
                                         assoc,
                                         0u,
                                         _op->sense)) &&
                 (d_parse_expr_define_token(_signature,
                                            cls,
                                            D_PARSE_EXPR_OPERAND,
                                            id,
                                            0u)) );
    }

    // each form defines its construction its own way
    switch (_op->form)
    {
        case D_DESC_CALC_INFIX:
            return ( (d_parse_expr_define_op(_signature,
                                             id,
                                             D_PARSE_EXPR_FORM_INFIX,
                                             _op->precedence,
                                             assoc,
                                             0u,
                                             _op->sense)) &&
                     (d_parse_expr_define_token(_signature,
                                                cls,
                                                D_PARSE_EXPR_OPERATOR,
                                                id,
                                                0u)) );

        case D_DESC_CALC_OPEN:
        case D_DESC_CALC_GROUP:
            m = d_internal_desc_calc_form(_op,
                                          _and);

            return ( (d_parse_expr_define_mixfix(
                   _signature,
                   id,
                   _op->precedence,
                   assoc,
                   (_op->form == D_DESC_CALC_GROUP)
                       ? (uint16_t)D_PARSE_EXPR_OP_TRANSPARENT
                       : (uint16_t)0u,
                   &m)) &&
                     (d_parse_expr_define_token(_signature,
                                                cls,
                                                D_PARSE_EXPR_OPERAND,
                                                id,
                                                0u)) );

        default:
            return true;
    }
}

/**
 * @brief The session's signature, made and sealed at its first sum; `NULL`
 *        where it could not be.
 *
 * @note A signature that could not be made is kept as such, so it is not tried
 *       again.
 *
 * @param[in,out] _session  the session; its calc is set at the first call.
 * @return the signature's holder, or `NULL`.
 */
static const struct dj_desc_calc*
d_internal_desc_calc_made(
    struct dj_desc* _session
)
{
    struct dj_desc_calc*   calc = _session->calc;

    // the calculator made once for the session; a failed one is none
    if (calc != NULL)
    {
        return (calc->status == 0) ? calc : NULL;
    }

    calc = (struct dj_desc_calc*)calloc(1u,
                                        sizeof(*calc));

    // no memory: no calculator
    if (calc == NULL)
    {
        return NULL;
    }

    _session->calc = calc;
    const uint32_t and_ =
        D_INTERNAL_DESC_CALC_OP +
        d_internal_desc_calc_index(d_desc_internal_calc_op("and"));
    d_parse_expr_signature_init(&calc->signature,
                                calc->ops,
                                D_INTERNAL_DESC_CALC_EXPR_OPS,
                                calc->roles,
                                D_INTERNAL_DESC_CALC_EXPR_ROLES);
    bool ok = d_parse_expr_define_atom(&calc->signature,
                                       D_INTERNAL_DESC_CALC_NUMBER,
                                       0u);

    // each operation defined, until one fails
    for (size_t i = 0;
         ( (ok) &&
           (i < D_INTERNAL_DESC_CALC_OPS) );
         ++i)
    {
        ok = d_internal_desc_calc_define(&calc->signature,
                                         &dj_internal_desc_calc_ops[i],
                                         and_);
    }

    ok           = ( (ok) &&
                     (d_parse_expr_signature_seal(&calc->signature,
                                                  NULL)) );
    calc->status = ok ? 0 : -1;

    return ok ? calc : NULL;
}

/*
d_desc_internal_calc_free
  The signature's holder is freed, and the session holds none.
*/
void
d_desc_internal_calc_free(
    struct dj_desc* _session
)
{
    free(_session->calc);
    _session->calc = NULL;

    return;
}


//==============================================================================
// 3.  THE TOKENS
//==============================================================================

// D_INTERNAL_DESC_CALC_NONE
//   constant: no token: where no group closes.
#define D_INTERNAL_DESC_CALC_NONE   ((size_t)-1)

// D_INTERNAL_DESC_CALC_OPEN
//   constant: the most forms kept open, one inside another.
#define D_INTERNAL_DESC_CALC_OPEN   32u

// D_INTERNAL_DESC_CALC_IN_GROUP
//   constant: an open form that is a group, which a comma closes.
#define D_INTERNAL_DESC_CALC_IN_GROUP  1u

// D_INTERNAL_DESC_CALC_IN_FORM
//   constant: an open form that is an explicit form's operands, which "and"
// ends.
#define D_INTERNAL_DESC_CALC_IN_FORM   2u

// dj_internal_desc_calc_source
//   struct: expr's source over a chart. The forms open are kept so that a
// comma before "and" is a group's where a group is innermost, and else the
// serial comma ("the sum of 3, 4, and 5").
struct dj_internal_desc_calc_source
{
    struct dj_desc*                 session;      // the session
    struct dj_desc_chart*           chart;        // the sentence's chart
    size_t                          at;           // the next token
    size_t                          limit;        // the token reading stops at
    size_t                          ended;        // where it last ended
    size_t                          close_at;     // where commas no one wrote
                                                  // close the groups left
                                                  // open; NONE for nowhere
    const struct dj_desc_term**     leaves;       // the numbers read, by a
                                                  // leaf's value
    uint32_t*                       starts;       // where each token given
                                                  // began, for a shorter try
    uint32_t                        leaf_count;   // how many numbers
    uint32_t                        start_count;  // how many tokens given
    uint32_t                        depth;        // the forms open
    uint8_t                         open[D_INTERNAL_DESC_CALC_OPEN];
                                                  // each one's kind, the
                                                  // innermost last
};

/**
 * @brief What the source's innermost open form is: a group, a form's operands,
 *        or 0 for none.
 *
 * @param[in] _s  the source.
 * @return D_INTERNAL_DESC_CALC_IN_GROUP, D_INTERNAL_DESC_CALC_IN_FORM, or 0; 0
 *         too past D_INTERNAL_DESC_CALC_OPEN forms.
 */
static unsigned
d_internal_desc_calc_inner(
    const struct dj_internal_desc_calc_source* _s
)
{
    return ( (_s->depth != 0u) &&
             (_s->depth <= D_INTERNAL_DESC_CALC_OPEN) )
               ? _s->open[_s->depth - 1u] : 0u;
}

/**
 * @brief A form opened, or closed where the innermost is the one that closes.
 *
 * @param[in,out] _s       the source: its open forms.
 * @param[in]     _opened  the form opened, or 0.
 * @param[in]     _closed  the form a comma or "and" closes, or 0.
 */
static void
d_internal_desc_calc_track(
    struct dj_internal_desc_calc_source* _s,
    unsigned                             _opened,
    unsigned                             _closed
)
{
    // an opened group is kept, as deep as it can track
    if (_opened != 0u)
    {
        if (_s->depth < D_INTERNAL_DESC_CALC_OPEN)
        {
            _s->open[_s->depth] = (uint8_t)_opened;
        }

        ++_s->depth;
    }
    else if ( (_closed != 0u) &&
              (d_internal_desc_calc_inner(_s) == _closed) )
    {
        --_s->depth;
    }

    return;
}

/**
 * @brief The longest op word at a token that stands where expr reads (_operand:
 *        an operand's place, else an operator's), within the source's limit:
 *        its row, and the tokens it takes in _words. "-" stands in both: before
 *        an operand it is a sign.
 *
 * @param[in]  _s        the source.
 * @param[in]  _at       the token.
 * @param[in]  _operand  1 for an operand's place, 0 for an operator's.
 * @param[out] _words    the tokens the word takes; 0 for none.
 * @return the word's row, or `NULL` for none.
 */
static const struct dj_desc_calc_op*
d_internal_desc_calc_word(
    const struct dj_internal_desc_calc_source* _s,
    size_t                                     _at,
    int                                        _operand,
    size_t*                                    _words
)
{
    const struct dj_desc_calc_op*   op = NULL;
    const struct dj_desc_calc_op*   best = NULL;

    *_words = 0u;

    // past the sentence's end: no word
    if (_at >= _s->limit)
    {
        return NULL;
    }

    const struct dj_desc_spot* spot = d_desc_internal_spot(_s->session,
                                                           _s->chart,
                                                           _at);

    // each reading of the spot, for the longest operator word
    for (size_t n = 0; n < spot->count; ++n)
    {
        const struct dj_desc_entry* entry = spot->lexemes[n].analysis.entry;
        const size_t words = spot->lexemes[n].analysis.words;
        op    = (entry->category == D_DESC_CATEGORY_OP)
                    ? d_desc_internal_calc_op(entry->sense) : NULL;

        // no operator, too long for the sentence, or no longer than the best:
        // passed over
        if ( (op == NULL)               ||
             (_at + words > _s->limit)  ||
             (words <= *_words) )
        {
            continue;
        }

        const int stands = _operand ? ( (op->form == D_DESC_CALC_PREFIX)  ||
                                        (op->form == D_DESC_CALC_OPEN)    ||
                                        (op->form == D_DESC_CALC_GROUP)   ||
                                        (strcmp(op->sense,
                                                "-") == 0) )
                                    : ( (op->form == D_DESC_CALC_INFIX) ||
                                        (op->form == D_DESC_CALC_PART) );

        // an operator that may stand there is the best so far
        if (stands)
        {
            best    = op;
            *_words = words;
        }
    }

    return best;
}

/**
 * @brief A number made the negative of another, read over its sign word too.
 *
 * @param[in,out] _session  the session, for its scratch.
 * @param[in]     _number   the number.
 * @param[in]     _start    where the sign word starts, in the sentence.
 * @return the negative, or `NULL` when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_calc_negative(
    struct dj_desc*            _session,
    const struct dj_desc_term* _number,
    uint32_t                   _start
)
{
    struct dj_desc_term* made = d_desc_internal_term_new(_session->scratch,
                                                         D_DESC_TERM_NUMBER);

    // a spent arena: no number
    if (made == NULL)
    {
        return NULL;
    }

    made->number         = _number->number;
    made->number.digits  = -_number->number.digits;
    made->start          = _start;
    made->size           = _number->start + _number->size - _start;

    return made;
}

/**
 * @brief What stands at the source's token in an operand's place: a number, as
 *        the {number} slot reads one, or a sign word and the number after it;
 *        else a sign before what is not a number, an explicit form's opening
 *        words, or a group's.
 *
 * @note An explicit form or a group opens where it stands; a number is kept
 *       among the source's leaves.
 *
 * @param[in,out] _s      the source.
 * @param[out]    _taken  the tokens it takes.
 * @param[out]    _value  a number's place among the leaves.
 * @return its class, or 0 for none.
 */
static uint32_t
d_internal_desc_calc_operand(
    struct dj_internal_desc_calc_source* _s,
    size_t*                              _taken,
    uint32_t*                            _value
)
{
    const struct dj_desc_term*      number = NULL;
    size_t                          words = 0u;

    size_t k = d_desc_internal_read_number(_s->session,
                                           _s->chart,
                                           _s->at,
                                           &number);

    // an operator word where an operand goes: a sign, or an opened group
    if ( (k == 0u) ||
         (_s->at + k > _s->limit) )
    {
        const struct dj_desc_calc_op* op = d_internal_desc_calc_word(_s,
                                                                     _s->at,
                                                                     1,
                                                                     &words);

        // no operator there: no operand
        if (op == NULL)
        {
            return 0u;
        }

        // an operator that is neither infix nor prefix opens a group
        if ( (op->form != D_DESC_CALC_INFIX) &&
             (op->form != D_DESC_CALC_PREFIX) )
        {
            *_taken = words;
            d_internal_desc_calc_track(
                _s,
                (op->form == D_DESC_CALC_GROUP)
                    ? D_INTERNAL_DESC_CALC_IN_GROUP
                    : (op->arity != 1u) ? D_INTERNAL_DESC_CALC_IN_FORM
                                        : 0u,
                0u);

            return D_INTERNAL_DESC_CALC_OP + d_internal_desc_calc_index(op);
        }

        // a sign: the number after it is negative, else it says negative
        // what follows
        k = d_desc_internal_read_number(_s->session,
                                        _s->chart,
                                        _s->at + words,
                                        &number);

        // no number after the sign: the sign alone
        if ( (k == 0u) ||
             (_s->at + words + k > _s->limit) )
        {
            *_taken = words;

            return D_INTERNAL_DESC_CALC_OP +
                   d_internal_desc_calc_index(d_desc_internal_calc_op("neg"));
        }

        number = d_internal_desc_calc_negative(_s->session,
                                               number,
                                               _s->chart->tokens[_s->at].start);
        k     += words;
    }

    // no number there: no operand
    if (number == NULL)
    {
        return 0u;
    }

    *_value                     = _s->leaf_count;
    _s->leaves[_s->leaf_count++] = number;
    *_taken                     = k;

    return D_INTERNAL_DESC_CALC_NUMBER;
}

/**
 * @brief What stands at the source's token in an operator's place: an
 *        operator's words, "and", which ends a form's operands, or a comma,
 *        which closes a group where one is innermost; a comma "and" follows is
 *        "and" (the serial comma) where no group is.
 *
 * @param[in,out] _s      the source; a comma or "and" closes its form.
 * @param[out]    _taken  the tokens it takes.
 * @return its class, or 0 for none.
 */
static uint32_t
d_internal_desc_calc_operator(
    struct dj_internal_desc_calc_source* _s,
    size_t*                              _taken
)
{
    const struct dj_desc_token*     t = &_s->chart->tokens[_s->at];
    const struct dj_desc_calc_op*   op = NULL;
    size_t                          words = 0u;

    const int comma = ( (t->kind == D_DESC_TOKEN_PUNCT)  &&
                        (t->length == 1u)                &&
                        (t->text[0] == ',') );
    op    = d_internal_desc_calc_word(_s,
                                      _s->at + (comma ? 1u : 0u),
                                      0,
                                      &words);

    // a comma closes the innermost group, unless "and" after it ends a form's
    // operands
    if ( (comma) &&
         ( (op == NULL)                    ||
           (op->form != D_DESC_CALC_PART)  ||
           (d_internal_desc_calc_inner(_s) == D_INTERNAL_DESC_CALC_IN_GROUP) ) )
    {
        *_taken = 1u;
        d_internal_desc_calc_track(_s,
                                   0u,
                                   D_INTERNAL_DESC_CALC_IN_GROUP);

        return D_INTERNAL_DESC_CALC_COMMA;
    }

    // no operator there: none
    if (op == NULL)
    {
        return 0u;
    }

    *_taken = words + (comma ? 1u : 0u);

    // "and" ends a form's operands: noted as within a form
    if (op->form == D_DESC_CALC_PART)
    {
        d_internal_desc_calc_track(_s,
                                   0u,
                                   D_INTERNAL_DESC_CALC_IN_FORM);
    }

    return D_INTERNAL_DESC_CALC_OP + d_internal_desc_calc_index(op);
}

/**
 * @brief expr's source: the next token in the position expr reads it in, its
 *        offset the chart's token it begins at; the end at the limit, and at a
 *        token no sum has; and where the groups left open close, a comma for
 *        each, taking no token, until one is not a group's: there the parse
 *        stops.
 *
 * @param[in,out] _ctx       the source.
 * @param[in]     _position  D_PARSE_EXPR_OPERAND or D_PARSE_EXPR_OPERATOR.
 * @param[in]     _mode      expr's mode, not read.
 * @param[out]    _out       the token.
 * @return 1 for a token, 0 for the end.
 */
static int
d_internal_desc_calc_next(
    void*                       _ctx,
    uint8_t                     _position,
    uint32_t                    _mode,
    struct dj_parse_expr_token* _out
)
{
    struct dj_internal_desc_calc_source*   s =
        (struct dj_internal_desc_calc_source*)_ctx;
    size_t                                 taken = 0u;
    uint32_t                               value = 0u;
    uint32_t                               cls   = 0u;

    (void)_mode;
    memset(_out,
           0,
           sizeof(*_out));
    _out->offset = (uint32_t)s->at;

    // at the group's close, a comma ends it
    if ( (_position == D_PARSE_EXPR_OPERATOR) &&
         (s->at == s->close_at) )
    {
        _out->cls = D_INTERNAL_DESC_CALC_COMMA;
        d_internal_desc_calc_track(s,
                                   0u,
                                   D_INTERNAL_DESC_CALC_IN_GROUP);

        return 1;
    }

    // within the sentence: an operand or an operator, as the position wants
    if (s->at < s->limit)
    {
        cls = (_position == D_PARSE_EXPR_OPERAND)
                  ? d_internal_desc_calc_operand(s,
                                                 &taken,
                                                 &value)
                  : d_internal_desc_calc_operator(s,
                                                  &taken);
    }

    // nothing read: where the sum ended
    if (cls == 0u)
    {
        s->ended = s->at;

        return 0;
    }

    _out->cls                     = cls;
    _out->length                  = (uint32_t)taken;
    _out->value                   = value;
    s->starts[s->start_count++]   = (uint32_t)s->at;
    s->at                        += taken;

    return 1;
}


//==============================================================================
// 4.  READING
//==============================================================================

// dj_internal_desc_calc_room
//   struct: what one parse of a sum needs, in the reading's scratch, for a
// sentence's tokens from one on.
struct dj_internal_desc_calc_room
{
    struct dj_parse_expr_node*   nodes;         // the tree's nodes
    uint32_t*                    args;          // their arguments
    void*                        scratch;       // expr's own scratch
    size_t                       scratch_size;  // its size in bytes
    uint32_t                     node_count;    // the nodes and arguments
                                                // there is room for
};

/**
 * @brief expr's node as a desc term: a leaf its number; an application a list
 *        headed by its operator's head, a sign before a number made that
 *        number's negative.
 *
 * @param[in,out] _session  the session, for its scratch and its symbols.
 * @param[in]     _term     expr's tree.
 * @param[in]     _node     the node.
 * @param[in]     _leaves   the numbers read, by a leaf's value.
 * @return the term, or `NULL` when the scratch is spent or the node is no
 *         sum's.
 */
static const struct dj_desc_term*
d_internal_desc_calc_tree(
    struct dj_desc*                   _session,
    const struct dj_parse_expr_term*  _term,
    uint32_t                          _node,
    const struct dj_desc_term* const* _leaves
)
{
    const struct dj_parse_expr_node*   n = &_term->nodes[_node];
    const struct dj_desc_term**        items = NULL;

    // a leaf is a number already made
    if (n->kind == D_PARSE_EXPR_NODE_LEAF)
    {
        return _leaves[n->first];
    }

    // only an application of a known operation is a sum
    if ( (n->kind != D_PARSE_EXPR_NODE_APPLY)  ||
         (n->op == 0u)                         ||
         (n->op > D_INTERNAL_DESC_CALC_OPS) )
    {
        return NULL;
    }

    const struct dj_desc_calc_op* op = &dj_internal_desc_calc_ops[n->op - 1u];
    items = (const struct dj_desc_term**)d_desc_internal_arena_get(
                _session->scratch,
                sizeof(*items) * (n->count + 1u));

    // a spent arena, or an operation with no head: no term
    if ( (items == NULL) ||
         (op->head == NULL) )
    {
        return NULL;
    }

    items[0] = d_desc_term_symbol(_session,
                                  op->head);

    // each operand, as its own tree
    for (uint32_t i = 0; i < n->count; ++i)
    {
        items[i + 1u] = d_internal_desc_calc_tree(_session,
                                                  _term,
                                                  _term->args[n->first + i],
                                                  _leaves);

        // an operand that could not be made: no term
        if (items[i + 1u] == NULL)
        {
            return NULL;
        }
    }

    // minus before a number is a negative number
    if ( (op->arity == 1u)  &&
         (n->count == 1u)   &&
         (items[1]->kind == D_DESC_TERM_NUMBER) )
    {
        return d_internal_desc_calc_negative(_session,
                                             items[1],
                                             items[1]->start);
    }

    return d_desc_term_list(_session,
                            items,
                            n->count + 1u);
}

/**
 * @brief One parse from the source's first token to its limit, with the stop
 *        option: what it read, and where it ended, the token it stopped at
 *        unread.
 *
 * @param[in]     _calc    the signature.
 * @param[in,out] _s       the source, begun again at _at.
 * @param[in]     _at      the token the sum begins at.
 * @param[in]     _room    the room the parse has.
 * @param[out]    _term    the tree read.
 * @param[out]    _result  where it ended, and what it said.
 * @return D_PARSE_EXPR_OK, ERROR or FATAL.
 */
static int
d_internal_desc_calc_parse(
    const struct dj_desc_calc*               _calc,
    struct dj_internal_desc_calc_source*     _s,
    size_t                                   _at,
    const struct dj_internal_desc_calc_room* _room,
    struct dj_parse_expr_term*               _term,
    struct dj_parse_expr_result*             _result
)
{
    struct dj_parse_expr_source    source = { 0 };
    struct dj_parse_expr_options   options = { 0 };

    _s->at          = _at;
    _s->leaf_count  = 0u;
    _s->start_count = 0u;
    _s->depth       = 0u;
    source.next     = d_internal_desc_calc_next;
    source.ctx      = _s;
    memset(&options,
           0,
           sizeof(options));
    options.flags        = D_PARSE_EXPR_OPTION_STOP;
    options.scratch      = _room->scratch;
    options.scratch_size = _room->scratch_size;
    d_parse_expr_term_init(_term,
                           _room->nodes,
                           _room->node_count,
                           _room->args,
                           _room->node_count);

    return d_parse_expr_parse(&_calc->signature,
                              &source,
                              &options,
                              _term,
                              NULL,
                              _result);
}

/**
 * @brief Whether a sum may begin at a token: a number and an operator after it,
 *        or words that stand first in one (a sign, "the sum of", "the
 *        quantity").
 *
 * @param[in] _s   the source.
 * @param[in] _at  the token.
 * @return 1 when one may, else 0.
 */
static int
d_internal_desc_calc_begins(
    struct dj_internal_desc_calc_source* _s,
    size_t                               _at
)
{
    const struct dj_desc_term*   number = NULL;
    size_t                       words = 0u;

    const size_t k = d_desc_internal_read_number(_s->session,
                                                 _s->chart,
                                                 _at,
                                                 &number);

    // a word that begins an operand
    if (k != 0u)
    {
        return (d_internal_desc_calc_word(_s,
                                          _at + k,
                                          0,
                                          &words) != NULL);
    }

    return (d_internal_desc_calc_word(_s,
                                      _at,
                                      1,
                                      &words) != NULL);
}

/**
 * @brief The room one parse from a token needs, in the reading's scratch:
 *        expr's nodes, arguments and scratch, and the source's leaves and
 *        starts.
 *
 * @param[in,out] _session  the session, for its scratch.
 * @param[in,out] _s        the source; its leaves and starts are set.
 * @param[out]    _room     the room.
 * @param[in]     _tokens   the tokens from the sum's first to the sentence's
 *                          end.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_calc_room(
    struct dj_desc*                      _session,
    struct dj_internal_desc_calc_source* _s,
    struct dj_internal_desc_calc_room*   _room,
    size_t                               _tokens
)
{
    _room->node_count   = (uint32_t)(2u * _tokens + 2u);
    _room->scratch_size = d_parse_expr_scratch_size((uint32_t)_tokens + 1u);
    _room->nodes        = (struct dj_parse_expr_node*)d_desc_internal_arena_get(
                              _session->scratch,
                              sizeof(*_room->nodes) * _room->node_count);
    _room->args         = (uint32_t*)d_desc_internal_arena_get(
                              _session->scratch,
                              sizeof(*_room->args) * _room->node_count);
    _room->scratch      = d_desc_internal_arena_get(_session->scratch,
                                                    _room->scratch_size);
    _s->leaves          =
        (const struct dj_desc_term**)d_desc_internal_arena_get(
            _session->scratch,
            sizeof(*_s->leaves) * (_tokens + 1u));
    _s->starts          = (uint32_t*)d_desc_internal_arena_get(
                              _session->scratch,
                              sizeof(*_s->starts) * (_tokens + 1u));

    return ( (_room->nodes == NULL)       ||
             (_room->args == NULL)        ||
             (_room->scratch == NULL)     ||
             (_room->scratch_size == 0u)  ||
             (_s->leaves == NULL)         ||
             (_s->starts == NULL) ) ? -1 : 0;
}

/**
 * @brief One stretch read, and where it leaves a group open, again with the
 *        group closed where the stretch ends, as the writer leaves a group
 *        before a mark (desc_say.c).
 *
 * @param[in]     _calc    the signature.
 * @param[in,out] _s       the source.
 * @param[in]     _at      the token the sum begins at.
 * @param[in]     _room    the room the parse has.
 * @param[out]    _term    the tree read.
 * @param[out]    _result  where it ended, and what it said.
 * @return D_PARSE_EXPR_OK, ERROR or FATAL.
 */
static int
d_internal_desc_calc_try(
    const struct dj_desc_calc*               _calc,
    struct dj_internal_desc_calc_source*     _s,
    size_t                                   _at,
    const struct dj_internal_desc_calc_room* _room,
    struct dj_parse_expr_term*               _term,
    struct dj_parse_expr_result*             _result
)
{
    _s->close_at = D_INTERNAL_DESC_CALC_NONE;
    int status = d_internal_desc_calc_parse(_calc,
                                            _s,
                                            _at,
                                            _room,
                                            _term,
                                            _result);

    // a group left open closes where the sum ended
    if ( (status == D_PARSE_EXPR_ERROR) &&
         (_result->code == (uint16_t)D_PARSE_EXPR_DIAG_UNCLOSED) )
    {
        _s->close_at = _s->ended;
        status       = d_internal_desc_calc_parse(_calc,
                                                  _s,
                                                  _at,
                                                  _room,
                                                  _term,
                                                  _result);
    }

    return status;
}

/**
 * @brief The longest sum from a token that reads whole
 *        (d_internal_desc_calc_try): the whole stretch, else each shorter one,
 *        a token at a time, the parse stopping where its source ends.
 *
 * @param[in]     _calc  the signature.
 * @param[in,out] _s     the source; its limit falls with each shorter try.
 * @param[in]     _at    the token the sum begins at.
 * @param[in]     _room  the room the parse has.
 * @param[out]    _end   the token after the sum.
 * @return its tree, or `NULL` where nothing reads.
 */
static const struct dj_desc_term*
d_internal_desc_calc_longest(
    const struct dj_desc_calc*               _calc,
    struct dj_internal_desc_calc_source*     _s,
    size_t                                   _at,
    const struct dj_internal_desc_calc_room* _room,
    size_t*                                  _end
)
{
    struct dj_parse_expr_term     term = { 0 };
    struct dj_parse_expr_result   result = { 0 };

    // the longest span that reads as a sum, from the whole sentence down
    for (;;)
    {
        const int status = d_internal_desc_calc_try(_calc,
                                                    _s,
                                                    _at,
                                                    _room,
                                                    &term,
                                                    &result);

        // a span that reads: the longest
        if (status == D_PARSE_EXPR_OK)
        {
            break;
        }

        // a shorter stretch: up to the last token this one read
        if ( (status != D_PARSE_EXPR_ERROR) ||
             (_s->start_count < 2u) )
        {
            return NULL;
        }

        _s->limit = _s->starts[_s->start_count - 1u];
    }

    *_end = result.next.offset;

    return d_internal_desc_calc_tree(_s->session,
                                     &term,
                                     result.root,
                                     _s->leaves);
}

/*
d_desc_internal_calc_read
  What a sum reads from a token, kept in the token's spot so that every slot
that asks has the same: (calc TREE) and the token after it; a number with its
sign word, which the number reader alone does not read ("minus 5", "negative
2"); or `NULL`, for a token no sum begins at, a sum that is only a number the
slot reads already, or a spent scratch. The spot is read once: a later call
answers what the first kept.
*/
const struct dj_desc_term*
d_desc_internal_calc_read(
    struct dj_desc*       _session,
    struct dj_desc_chart* _chart,
    size_t                _at,
    size_t*               _end
)
{
    struct dj_internal_desc_calc_source   s = { 0 };
    struct dj_internal_desc_calc_room     room = { 0 };
    const struct dj_desc_term*            tree = NULL;
    const struct dj_desc_term*            number = NULL;
    const struct dj_desc_term*            items[2] = { 0 };
    size_t                                end = _at;

    // past the sentence's end: no sum
    if (_at >= _chart->count)
    {
        return NULL;
    }

    struct dj_desc_spot* spot = &_chart->spots[_at];

    // a spot's sum is read once and kept
    if (!spot->sum_done)
    {
        spot->sum_done = 1u;
        memset(&s,
               0,
               sizeof(s));
        s.session  = _session;
        s.chart    = _chart;
        s.limit    = _chart->count;
        s.close_at = D_INTERNAL_DESC_CALC_NONE;
        const struct dj_desc_calc* calc = d_internal_desc_calc_made(_session);
        tree      = ( (calc != NULL)                      &&
                      (d_internal_desc_calc_begins(&s,
                                                   _at))  &&
                      (d_internal_desc_calc_room(_session,
                                                 &s,
                                                 &room,
                                                 _chart->count - _at) == 0) )
                        ? d_internal_desc_calc_longest(calc,
                                                       &s,
                                                       _at,
                                                       &room,
                                                       &end)
                        : NULL;

        // a number reads as a sum only with its sign word, and as its own
        // term, the one the chart keeps for its token being another's
        if ( (tree != NULL) &&
             (tree->kind == D_DESC_TERM_NUMBER) )
        {
            tree = (d_desc_internal_read_number(_session,
                                                _chart,
                                                _at,
                                                &number) != 0u)
                       ? NULL : d_desc_internal_term_copy(_session->scratch,
                                                          tree);
        }
        else if ( (tree != NULL) &&
                  (tree->kind != D_DESC_TERM_NUMBER) )
        {
            items[0] = d_desc_term_symbol(_session,
                                          "calc");
            items[1] = tree;
            tree     = d_desc_term_list(_session,
                                        items,
                                        2u);
        }

        if ( (tree != NULL) &&
             (end > _at) )
        {
            ((struct dj_desc_term*)tree)->start = _chart->tokens[_at].start;
            ((struct dj_desc_term*)tree)->size  =
                _chart->tokens[end - 1u].start +
                _chart->tokens[end - 1u].size - _chart->tokens[_at].start;
            spot->sum     = tree;
            spot->sum_end = (uint16_t)end;
        }
    }

    *_end = spot->sum_end;

    return spot->sum;
}


//==============================================================================
// 5.  VALUES
//==============================================================================

/**
 * @brief a + b, where it fits.
 *
 * @param[in]  _a    a.
 * @param[in]  _b    b.
 * @param[out] _out  the sum; not written where it does not fit.
 * @return 0, or -1 where it does not fit.
 */
static int
d_internal_desc_calc_add64(
    int64_t  _a,
    int64_t  _b,
    int64_t* _out
)
{
    // a sum past 64 bits is too big
    if ( ((_b > 0) &&
          (_a > INT64_MAX - _b)) ||
         ((_b < 0) &&
          (_a < INT64_MIN - _b)) )
    {
        return -1;
    }

    *_out = _a + _b;

    return 0;
}

/**
 * @brief a * b, where it fits.
 *
 * @param[in]  _a    a.
 * @param[in]  _b    b.
 * @param[out] _out  the product; not written where it does not fit.
 * @return 0, or -1 where it does not fit.
 */
static int
d_internal_desc_calc_mul64(
    int64_t  _a,
    int64_t  _b,
    int64_t* _out
)
{
    // zero times anything is zero
    if ( (_a == 0) ||
         (_b == 0) )
    {
        *_out = 0;

        return 0;
    }

    // a product past 64 bits is too big
    if ( (_a > 0) ? ( (_b > 0) ? (_a > INT64_MAX / _b)
                               : (_b < INT64_MIN / _a) )
                  : ( (_b > 0) ? (_a < INT64_MIN / _b)
                               : ( (_a == INT64_MIN)  ||
                                   (_b == INT64_MIN)  ||
                                   (-_a > INT64_MAX / -_b) ) ) )
    {
        return -1;
    }

    *_out = _a * _b;

    return 0;
}

/**
 * @brief A value with its zeros moved into its power of ten (1000 is 1 x 10^3);
 *        zero's power is 0.
 *
 * @param[in,out] _n  the value.
 */
static void
d_internal_desc_calc_lean(
    struct dj_desc_number* _n
)
{
    // trailing zeros moved into the exponent
    while ( (_n->digits != 0)         &&
            ((_n->digits % 10) == 0)  &&
            (_n->exponent < 32767) )
    {
        _n->digits /= 10;
        ++_n->exponent;
    }

    // zero has no exponent
    if (_n->digits == 0)
    {
        _n->exponent = 0;
    }

    return;
}

/**
 * @brief A value in its fewest digits, its zeros after the point dropped, and
 *        an integer's zeros kept where 18 digits hold them (30 x 10^-1 is 3;
 *        1000 stays 1000; 10^20 stays 1 x 10^20).
 *
 * @note The value is no ordinal and has no written form after.
 *
 * @param[in,out] _n  the value.
 * @return D_DESC_CALC_EXACT, or TOO_BIG where it needs more than 18 digits.
 */
static int
d_internal_desc_calc_fit(
    struct dj_desc_number* _n
)
{
    int64_t   digits = 0;
    long      e = 0;

    d_internal_desc_calc_lean(_n);

    // an integer's zeros back, where 18 digits hold them all
    for (digits = _n->digits, e = (long)_n->exponent;
         ( (e > 0)                                     &&
           (digits < D_INTERNAL_DESC_CALC_LIMIT / 10)  &&
           (digits > -D_INTERNAL_DESC_CALC_LIMIT / 10) );
         --e)
    {
        digits *= 10;
    }

    if ( (_n->exponent > 0) &&
         (e == 0) )
    {
        _n->digits   = digits;
        _n->exponent = 0;
    }

    _n->ordinal = 0u;
    _n->form    = 0u;

    return ( (_n->digits >= D_INTERNAL_DESC_CALC_LIMIT) ||
             (_n->digits <= -D_INTERNAL_DESC_CALC_LIMIT) )
               ? D_DESC_CALC_TOO_BIG : D_DESC_CALC_EXACT;
}

/**
 * @brief a x b, fitted: each lean first, so that round numbers multiply in
 *        their powers of ten.
 *
 * @param[in]  _a    a.
 * @param[in]  _b    b.
 * @param[out] _out  the product.
 * @return D_DESC_CALC_EXACT, or TOO_BIG where the digits or the power cannot be
 *         held.
 */
static int
d_internal_desc_calc_times(
    struct dj_desc_number  _a,
    struct dj_desc_number  _b,
    struct dj_desc_number* _out
)
{
    d_internal_desc_calc_lean(&_a);
    d_internal_desc_calc_lean(&_b);
    const long e = (long)_a.exponent + (long)_b.exponent;

    // an exponent past 32767, or a product past 64 bits, is too big
    if ( (e > 32767L)   ||
         (e < -32767L)  ||
         (d_internal_desc_calc_mul64(_a.digits,
                                     _b.digits,
                                     &_a.digits) != 0) )
    {
        return D_DESC_CALC_TOO_BIG;
    }

    _a.exponent = (int16_t)e;
    *_out       = _a;

    return d_internal_desc_calc_fit(_out);
}

/**
 * @brief Two values at one power of ten, the lower: the other's digits times
 *        ten until it is there.
 *
 * @param[in,out] _a  one value.
 * @param[in,out] _b  the other.
 * @return D_DESC_CALC_EXACT, or TOO_BIG where a value's digits cannot be held
 *         there.
 */
static int
d_internal_desc_calc_align(
    struct dj_desc_number* _a,
    struct dj_desc_number* _b
)
{
    struct dj_desc_number*   high = (_a->exponent > _b->exponent) ? _a : _b;
    int16_t                  low  = (_a->exponent > _b->exponent)
                                        ? _b->exponent : _a->exponent;

    // the larger exponent brought down to the smaller, ten at a time
    while (high->exponent > low)
    {
        if (d_internal_desc_calc_mul64(high->digits,
                                       10,
                                       &high->digits) != 0)
        {
            return D_DESC_CALC_TOO_BIG;
        }

        --high->exponent;
    }

    return D_DESC_CALC_EXACT;
}

/**
 * @brief The greatest common divisor of two values above 0, by Euclid's steps.
 *
 * @param[in] _a  one value.
 * @param[in] _b  the other.
 * @return their greatest common divisor.
 */
static int64_t
d_internal_desc_calc_gcd(
    int64_t _a,
    int64_t _b
)
{
    // the greatest common divisor, by Euclid's algorithm
    while (_b != 0)
    {
        const int64_t t = _a % _b;
        _a = _b;
        _b = t;
    }

    return _a;
}

/**
 * @brief a / b, exactly: the quotient's decimal ends exactly where b, its
 *        common factors with a gone, has no prime factor but 2 and 5.
 *
 * @param[in]  _a    a.
 * @param[in]  _b    b.
 * @param[out] _out  the quotient.
 * @return D_DESC_CALC_EXACT; UNDEFINED for b 0; NOT_EXACT where the decimal
 *         never ends; TOO_BIG where it ends past 18 digits.
 */
static int
d_internal_desc_calc_divide(
    struct dj_desc_number  _a,
    struct dj_desc_number  _b,
    struct dj_desc_number* _out
)
{
    int64_t   rest = 0;
    long      twos  = 0;
    long      fives = 0;

    // a division by zero is undefined
    if (_b.digits == 0)
    {
        return D_DESC_CALC_UNDEFINED;
    }

    d_internal_desc_calc_lean(&_a);
    d_internal_desc_calc_lean(&_b);
    const int negative = ((_a.digits < 0) != (_b.digits < 0));
    int64_t n = (_a.digits < 0) ? -_a.digits : _a.digits;
    int64_t d = (_b.digits < 0) ? -_b.digits : _b.digits;
    const int64_t g = (n == 0) ? d : d_internal_desc_calc_gcd(n,
                                                              d);
    n       /= g;
    d       /= g;

    // the twos and fives in the divisor
    for (rest = d; (rest % 2) == 0; rest /= 2)
    {
        ++twos;
    }

    for (; (rest % 5) == 0; rest /= 5)
    {
        ++fives;
    }

    // a divisor with any other factor gives no exact decimal
    if (rest != 1)
    {
        return D_DESC_CALC_NOT_EXACT;
    }

    // n / d is n * (10^k / d) * 10^-k, 10^k / d being 2^(k-twos) 5^(k-fives)
    long k = (twos > fives) ? twos : fives;

    // the twos 10^k needs, multiplied in
    for (; twos < k; ++twos)
    {
        if (d_internal_desc_calc_mul64(n,
                                       2,
                                       &n) != 0)
        {
            return D_DESC_CALC_TOO_BIG;
        }
    }

    // the fives 10^k needs, multiplied in
    for (; fives < k; ++fives)
    {
        if (d_internal_desc_calc_mul64(n,
                                       5,
                                       &n) != 0)
        {
            return D_DESC_CALC_TOO_BIG;
        }
    }

    _out->digits   = negative ? -n : n;
    _out->exponent = 0;
    k              = (long)_a.exponent - (long)_b.exponent - k;

    // an exponent past 32767 is too big
    if ( (k > 32767L) ||
         (k < -32767L) )
    {
        return D_DESC_CALC_TOO_BIG;
    }

    _out->exponent = (int16_t)k;

    return d_internal_desc_calc_fit(_out);
}

/**
 * @brief a ^ b for a whole b, by squaring; a negative b the power's inverse. A
 *        b not whole is NOT_EXACT: a root is not worked out. 0 ^ 0 is 1.
 *
 * @param[in]  _a    a.
 * @param[in]  _b    b.
 * @param[out] _out  the power.
 * @return D_DESC_CALC_EXACT; UNDEFINED for 0 to a power below 0; NOT_EXACT; or
 *         TOO_BIG.
 */
static int
d_internal_desc_calc_power(
    struct dj_desc_number        _a,
    const struct dj_desc_number* _b,
    struct dj_desc_number*       _out
)
{
    struct dj_desc_number   one = { 0 };
    int64_t                 k = 0;
    int                     status = D_DESC_CALC_EXACT;

    // only a whole power is worked out exactly
    if (d_desc_internal_number_integer(_b,
                                       &k) != 0)
    {
        return D_DESC_CALC_NOT_EXACT;
    }

    // zero to a negative power is undefined
    if ( (_a.digits == 0) &&
         (k < 0) )
    {
        return D_DESC_CALC_UNDEFINED;
    }

    memset(&one,
           0,
           sizeof(one));
    one.digits = 1;
    struct dj_desc_number result = one;

    // by squaring: each bit of the power
    for (int64_t left = (k < 0) ? -k : k;
         ( (left > 0) &&
           (status == D_DESC_CALC_EXACT) );
         left >>= 1)
    {
        if (left & 1)
        {
            status = d_internal_desc_calc_times(result,
                                                _a,
                                                &result);
        }

        if ( (left > 1) &&
             (status == D_DESC_CALC_EXACT) )
        {
            status = d_internal_desc_calc_times(_a,
                                                _a,
                                                &_a);
        }
    }

    // a positive power is the product; a negative one its reciprocal
    if ( (status != D_DESC_CALC_EXACT) ||
         (k >= 0) )
    {
        *_out = result;

        return status;
    }

    return d_internal_desc_calc_divide(one,
                                       result,
                                       _out);
}

/**
 * @brief One operator over two values: + - * / % ^. The remainder's sign is the
 *        divisor's (-7 % 3 is 2).
 *
 * @param[in]  _head  the operator's head: its first byte says which.
 * @param[in]  _a     the left value.
 * @param[in]  _b     the right value.
 * @param[out] _out   the value.
 * @return D_DESC_CALC_EXACT, or why it is not: UNDEFINED, NOT_EXACT or TOO_BIG.
 */
static int
d_internal_desc_calc_two(
    const char*            _head,
    struct dj_desc_number  _a,
    struct dj_desc_number  _b,
    struct dj_desc_number* _out
)
{
    // what the operation is
    switch (_head[0])
    {
        case '*':
            return d_internal_desc_calc_times(_a,
                                              _b,
                                              _out);

        case '/':
            return d_internal_desc_calc_divide(_a,
                                               _b,
                                               _out);

        case '^':
            return d_internal_desc_calc_power(_a,
                                              &_b,
                                              _out);

        default:
            break;
    }

    // a remainder by zero is undefined
    if ( (_head[0] == '%') &&
         (_b.digits == 0) )
    {
        return D_DESC_CALC_UNDEFINED;
    }

    const int status = d_internal_desc_calc_align(&_a,
                                                  &_b);

    if (status != D_DESC_CALC_EXACT)
    {
        return status;
    }

    _out->exponent = _a.exponent;

    // a remainder, of the numbers aligned
    if (_head[0] == '%')
    {
        const int64_t r = _a.digits % _b.digits;
        _out->digits = ( (r != 0) &&
                         ((r < 0) != (_b.digits < 0)) )
                           ? r + _b.digits : r;

        return d_internal_desc_calc_fit(_out);
    }

    // a sum or a difference past 64 bits is too big
    if (d_internal_desc_calc_add64(_a.digits,
                                   (_head[0] == '-') ? -_b.digits
                                                     : _b.digits,
                                   &_out->digits) != 0)
    {
        return D_DESC_CALC_TOO_BIG;
    }

    return d_internal_desc_calc_fit(_out);
}

/**
 * @brief A tree's value: a number's own; an operator's, from its operands',
 *        left to right (+ and * over a list of more); neg's, its operand's
 *        negative.
 *
 * @param[in]  _session  the session, for the heads' names.
 * @param[in]  _tree     the tree.
 * @param[out] _out      the value.
 * @return D_DESC_CALC_EXACT, or why not: NOT_A_SUM for a tree no sum makes,
 *         UNDEFINED, NOT_EXACT or TOO_BIG.
 */
static int
d_internal_desc_calc_of(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _tree,
    struct dj_desc_number*     _out
)
{
    struct dj_desc_number           next = { 0 };

    // a number is its own value
    if (_tree->kind == D_DESC_TERM_NUMBER)
    {
        *_out  = _tree->number;

        return d_internal_desc_calc_fit(_out);
    }

    const char* head = d_desc_symbol_text(_session,
                                          d_desc_term_head(_tree));
    const struct dj_desc_calc_op* op = d_desc_internal_calc_head(head);

    // an operation not known, or with the wrong number of operands, is no sum
    if ( (op == NULL)                                                  ||
         (_tree->count < 2u)                                           ||
         ( (op->form == D_DESC_CALC_PREFIX) != (_tree->count == 2u) )  ||
         ( (_tree->count > 3u)  &&
           (head[0] != '+')     &&
           (head[0] != '*') ) )
    {
        return D_DESC_CALC_NOT_A_SUM;
    }

    int status = d_internal_desc_calc_of(_session,
                                         _tree->items[1],
                                         _out);

    // minus before a sum negates it
    if (op->form == D_DESC_CALC_PREFIX)
    {
        _out->digits = -_out->digits;

        return status;
    }

    // each further operand, applied to the value so far
    for (size_t i = 2;
         ( (i < _tree->count) &&
           (status == D_DESC_CALC_EXACT) );
         ++i)
    {
        status = d_internal_desc_calc_of(_session,
                                         _tree->items[i],
                                         &next);

        if (status == D_DESC_CALC_EXACT)
        {
            status = d_internal_desc_calc_two(head,
                                              *_out,
                                              next,
                                              _out);
        }
    }

    return status;
}

/*
d_desc_calc_is
  A list of two whose head is calc.
*/
int
d_desc_calc_is(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term
)
{
    return ( (_session != NULL)                 &&
             (_term != NULL)                    &&
             (_term->kind == D_DESC_TERM_LIST)  &&
             (_term->count == 2u)               &&
             (d_desc_term_is(_session,
                             _term,
                             "calc")) ) ? 1 : 0;
}

/*
d_desc_calc_value
  A number's own value, its digits as they were written (2.50); a sum's, worked
out exactly by d_internal_desc_calc_of, and written only when it is exact.
*/
int
d_desc_calc_value(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    struct dj_desc_number*     _out
)
{
    struct dj_desc_number   value = { 0 };

    // a session, a term and a place for the value are all needed
    if ( (_session == NULL)  ||
         (_term == NULL)     ||
         (_out == NULL) )
    {
        return D_DESC_CALC_NOT_A_SUM;
    }

    // a number's own value, its digits as they were written (2.50)
    if (_term->kind == D_DESC_TERM_NUMBER)
    {
        *_out = _term->number;

        return D_DESC_CALC_EXACT;
    }

    if (!d_desc_calc_is(_session,
                        _term))
    {
        return D_DESC_CALC_NOT_A_SUM;
    }

    _term = _term->items[1];

    memset(&value,
           0,
           sizeof(value));
    const int status = d_internal_desc_calc_of(_session,
                                               _term,
                                               &value);

    if (status == D_DESC_CALC_EXACT)
    {
        *_out = value;
    }

    return status;
}
