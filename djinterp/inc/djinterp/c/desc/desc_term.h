/*******************************************************************************
* djinterp [desc]                                                    desc_term.h
*
*   What a sentence means: a term. A term is a symbol, an exact number, a text,
* or a list of terms, so a meaning is written as an s-expression - (kind keeper
* (parent player) (members rk bk)) - and a list whose first item is a symbol has
* that symbol as its head. desc reserves the heads of its kernel
* (desc_session.h); a module's grammar adds heads of its own, and the module,
* not desc, says what they mean.
*
*   A number is exact: digits times a power of ten, never a double, so 22.692
* is 22692 x 10^-3 on every platform and is written back the same.
*
* HOW TO USE
* ----------
*   d_desc_term_read reads a term from its s-expression and
* d_desc_term_write writes one; d_desc_term_equal compares two. The
* constructors make terms in the session's scratch, which lasts until the next
* reading; d_desc_term_keep copies a term to where it lasts as long as the
* session.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/desc_term.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TERMS
    -----
    1.  Kinds of term
    2.  Flags
    3.  Numbers
    4.  The term
2.  OPERATIONS
    ----------
    1.  Making terms
    2.  Reading and writing
    3.  Comparing and finding
*/

#ifndef DJINTERP_C_DESC_TERM_H
#define DJINTERP_C_DESC_TERM_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"  // framework root
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t, int64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TERMS
//==============================================================================

// 1.1    Kinds of term
//------------------------------------------------------------------------------
//   what a term is.

// D_DESC_TERM_SYMBOL
//   constant: a name: kind, rk, player.
#define D_DESC_TERM_SYMBOL    1u

// D_DESC_TERM_NUMBER
//   constant: an exact number.
#define D_DESC_TERM_NUMBER    2u

// D_DESC_TERM_TEXT
//   constant: a text, as quoted: "Try again".
#define D_DESC_TERM_TEXT      3u

// D_DESC_TERM_LIST
//   constant: terms in order: (members rk bk).
#define D_DESC_TERM_LIST      4u

// D_DESC_TERM_SLOT
//   constant: $n, only in a construction's meaning.
#define D_DESC_TERM_SLOT      5u

// 1.2    Flags
//------------------------------------------------------------------------------
//   a term's flags.

// D_DESC_TERM_FLAG_SPLICE
//   constant: a slot written $n...: its items.
#define D_DESC_TERM_FLAG_SPLICE    0x01u

// D_DESC_TERM_FLAG_NEW
//   constant: a word no lexicon had: written with a trailing *, keeper*.
#define D_DESC_TERM_FLAG_NEW       0x02u

// D_DESC_TERM_FLAG_SENSES
//   constant: a word with senses in other domains: its items, in pairs, each
// domain and its sense, as symbols; a receiver is given its own
// (d_desc_scope_meaning).
#define D_DESC_TERM_FLAG_SENSES    0x04u

// D_DESC_TERM_FLAG_AS_SAID
//   constant: a word no lexicon had, read as it was written where its
// language's rules read it as another word's plural too: written as it was
// in any number, "five gizmos", not "gizmoses" (DS175 A). A reading's mark,
// not its text's: a term read from text has none.
#define D_DESC_TERM_FLAG_AS_SAID   0x08u

// 1.3    Numbers
//------------------------------------------------------------------------------
// dj_desc_number
//   struct: an exact number, digits x 10^exponent, and how it was written.
struct dj_desc_number
{
    int64_t  digits;    // the significand, with its sign
    int16_t  exponent;  // the power of ten; 0 for an integer
    uint8_t  ordinal;   // 1 when said as an ordinal: "third", "3rd"
    uint8_t  form;      // D_DESC_NUMBER_WORDS or _DIGITS, 0 when made
};

// D_DESC_NUMBER_DIGITS
//   constant: written in digits: 28, 22.692.
#define D_DESC_NUMBER_DIGITS    1u

// D_DESC_NUMBER_WORDS
//   constant: written in words: eleven.
#define D_DESC_NUMBER_WORDS     2u

// 1.4    The term
//------------------------------------------------------------------------------
// dj_desc_term
//   struct: a term. Its items, and the term, live in a session's arena.
struct dj_desc_term
{
    uint8_t                             kind;    // D_DESC_TERM_*
    uint8_t                             flags;   // D_DESC_TERM_FLAG_*
    uint16_t                            count;   // a list's items
    uint32_t                            symbol;  // a symbol's or text's
                                                 // symbol; a slot's number
    struct dj_desc_number               number;  // a number's value
    const struct dj_desc_term* const*   items;   // a list's items
    uint32_t                            start;   // where it was read, in
    uint32_t                            size;    // bytes; 0 and 0 if made
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

struct dj_desc;

// 2.1    Making terms
//------------------------------------------------------------------------------
/**
 * @brief Makes a symbol term, a name such as push or stack, in the session's
 *        scratch.
 *
 * @param[in,out] _session  the session, whose scratch holds the term until its
 *                          next reading.
 * @param[in]     _name     the symbol's name, terminated; it is added to the
 *                          session's symbols when new.
 * @return the term, or `NULL` when _session or _name is `NULL` or the scratch
 *         is spent.
 */
const struct dj_desc_term*
d_desc_term_symbol(
    struct dj_desc* _session,
    const char*     _name
);

/**
 * @brief Makes a number term of an integer, in the session's scratch.
 *
 * @param[in,out] _session  the session, whose scratch holds the term until its
 *                          next reading.
 * @param[in]     _value    the integer.
 * @return the term, or `NULL` when _session is `NULL` or the scratch is spent.
 */
const struct dj_desc_term*
d_desc_term_integer(
    struct dj_desc* _session,
    int64_t         _value
);

/**
 * @brief Makes a number term of an exact number, in the session's scratch.
 *
 * @param[in,out] _session  the session, whose scratch holds the term until its
 *                          next reading.
 * @param[in]     _value    the number, copied.
 * @return the term, or `NULL` when _session or _value is `NULL` or the scratch
 *         is spent.
 */
const struct dj_desc_term*
d_desc_term_number(
    struct dj_desc*              _session,
    const struct dj_desc_number* _value
);

/**
 * @brief Makes a text term, a quoted text such as "Try again", in the session's
 *        scratch.
 *
 * @param[in,out] _session  the session, whose scratch holds the term until its
 *                          next reading.
 * @param[in]     _text     the text's bytes; they need not be terminated.
 * @param[in]     _size     how many bytes.
 * @return the term, or `NULL` when _session or _text is `NULL` or the scratch
 *         is spent.
 */
const struct dj_desc_term*
d_desc_term_text(
    struct dj_desc* _session,
    const char*     _text,
    size_t          _size
);

/**
 * @brief Makes a list term of other terms, in order, in the session's scratch.
 *
 * @param[in,out] _session  the session, whose scratch holds the term until its
 *                          next reading.
 * @param[in]     _items    the items, in order; the list copies the pointers,
 *                          and the items must last as long as the list.
 * @param[in]     _count    how many items.
 * @return the term, or `NULL` when _session is `NULL`, an item is `NULL`,
 *         _items is `NULL` with _count not 0, or the scratch is spent.
 */
const struct dj_desc_term*
d_desc_term_list(
    struct dj_desc*                   _session,
    const struct dj_desc_term* const* _items,
    size_t                            _count
);

/**
 * @brief Copies a term, its items with it, into memory that lasts as long as
 *        the session.
 *
 * @param[in,out] _session  the session, whose kept memory holds the copy.
 * @param[in]     _term     the term to copy.
 * @return the copy, or `NULL` when _session or _term is `NULL` or no memory is
 *         left.
 */
const struct dj_desc_term*
d_desc_term_keep(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term
);

// 2.2    Reading and writing
//------------------------------------------------------------------------------
/**
 * @brief Reads a term written as an s-expression: symbols, numbers (12, -3,
 *        22.692), texts in double quotes with \" and \\, lists in parentheses,
 *        and in a construction's meaning $1 and $1... .
 *
 * @param[in,out] _session  the session, whose scratch holds the term until its
 *                          next reading.
 * @param[in]     _text     the s-expression's bytes.
 * @param[in]     _size     how many bytes.
 * @return the term, or `NULL` when the text is not one whole term, _session or
 *         _text is `NULL`, or the scratch is spent.
 */
const struct dj_desc_term*
d_desc_term_read(
    struct dj_desc* _session,
    const char*     _text,
    size_t          _size
);

/**
 * @brief Writes a term as its s-expression.
 *
 * @note The output is always terminated when _capacity is not 0, and is cut
 *       where it does not fit.
 *
 * @param[in]  _session   the session whose symbols the term names.
 * @param[in]  _term      the term; `NULL` writes nothing.
 * @param[out] _out       where to write.
 * @param[in]  _capacity  _out's size, in bytes.
 * @return the length the whole s-expression has, so a result at or past
 *         _capacity means it was cut.
 */
size_t
d_desc_term_write(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    char*                      _out,
    size_t                     _capacity
);

// 2.3    Comparing and finding
//------------------------------------------------------------------------------
/**
 * @brief Compares two terms: their kind, symbol, value, flags, and items in
 *        order.
 *
 * @note Where a term was read, and how a number was written, are not compared.
 *
 * @param[in] _a  one term.
 * @param[in] _b  the other.
 * @return 1 when they are the same term, 0 when not or when only one is `NULL`.
 */
int
d_desc_term_equal(
    const struct dj_desc_term* _a,
    const struct dj_desc_term* _b
);

/**
 * @brief A number term's value, when it is an integer (12, or 12.0).
 *
 * @param[in]  _term  the term.
 * @param[out] _out   the integer.
 * @return 0 with the value in _out, or -1 when the term is not an integer
 *         number or an argument is `NULL`.
 */
int
d_desc_term_integer_of(
    const struct dj_desc_term* _term,
    int64_t*                   _out
);

/**
 * @brief A list's head: the symbol its first item is.
 *
 * @param[in] _term  the term.
 * @return the head's symbol, or 0 when the term is not a list headed by a
 *         symbol.
 */
uint32_t
d_desc_term_head(
    const struct dj_desc_term* _term
);

/**
 * @brief Whether a term is a list headed by a symbol of a given name.
 *
 * @param[in] _session  the session whose symbols the term names.
 * @param[in] _term     the term.
 * @param[in] _head     the head's name, terminated.
 * @return 1 when it is, 0 when not or when _head is `NULL`.
 */
int
d_desc_term_is(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    const char*                _head
);

/**
 * @brief The first item of a list that is itself a list headed by a given name:
 *        a clause's (subj X), an entity's (det a).
 *
 * @param[in] _session  the session whose symbols the term names.
 * @param[in] _term     the list.
 * @param[in] _head     the part's head, terminated.
 * @return the part, or `NULL` when there is none or _term is not a list.
 */
const struct dj_desc_term*
d_desc_term_part(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    const char*                _head
);

/**
 * @brief A list's item by its place.
 *
 * @param[in] _term   the list.
 * @param[in] _index  the place, from 0.
 * @return the item, or `NULL` past the list's end or for a term that is not a
 *         list.
 */
const struct dj_desc_term*
d_desc_term_item(
    const struct dj_desc_term* _term,
    size_t                     _index
);

/**
 * @brief A name's symbol in the session, added when it is new.
 *
 * @param[in,out] _session  the session, whose symbols may grow.
 * @param[in]     _text     the name's bytes.
 * @param[in]     _size     how many bytes.
 * @return the symbol, or 0 when _session or _text is `NULL` or no memory is
 *         left.
 */
uint32_t
d_desc_symbol(
    struct dj_desc* _session,
    const char*     _text,
    size_t          _size
);

/**
 * @brief A name's symbol in the session, found without adding it.
 *
 * @param[in] _session  the session.
 * @param[in] _text     the name's bytes.
 * @param[in] _size     how many bytes.
 * @return the symbol, or 0 when the name is no symbol or an argument is `NULL`.
 */
uint32_t
d_desc_symbol_find(
    const struct dj_desc* _session,
    const char*           _text,
    size_t                _size
);

/**
 * @brief A symbol's name.
 *
 * @note The name is valid until the session adds its next symbol.
 *
 * @param[in] _session  the session.
 * @param[in] _symbol   the symbol.
 * @return the name, terminated; "" for 0 or when _session is `NULL`.
 */
const char*
d_desc_symbol_text(
    const struct dj_desc* _session,
    uint32_t              _symbol
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_TERM_H
