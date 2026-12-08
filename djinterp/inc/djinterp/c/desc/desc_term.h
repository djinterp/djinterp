/*******************************************************************************
* djinterp [c][desc]                                                 desc_term.h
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
*   None.
*
* CONFIGURATION
* -------------
*   None.
*
*
* path:      /inc/djinterp/c/desc/desc_term.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.08
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TERMS
    -----
    1.  D_DESC_TERM_*
    2.  D_DESC_TERM_FLAG_*
    3.  dj_desc_number
    4.  dj_desc_term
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
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t, int64_t
// djinterp
#include "../djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TERMS
//==============================================================================

// 1.1
// D_DESC_TERM_*
//   constants: what a term is.
#define D_DESC_TERM_SYMBOL    1u  // a name: kind, rk, player
#define D_DESC_TERM_NUMBER    2u  // an exact number
#define D_DESC_TERM_TEXT      3u  // a text, as quoted: "Try again"
#define D_DESC_TERM_LIST      4u  // terms in order: (members rk bk)
#define D_DESC_TERM_SLOT      5u  // $n, only in a construction's meaning

// 1.2
// D_DESC_TERM_FLAG_*
//   constants: a term's flags.
#define D_DESC_TERM_FLAG_SPLICE    0x01u  // a slot written $n...: its items
#define D_DESC_TERM_FLAG_NEW       0x02u  // a word no lexicon had: written
                                          // with a trailing *, keeper*
#define D_DESC_TERM_FLAG_SENSES    0x04u  // a word with senses in other
                                          // domains: its items, in pairs,
                                          // each domain and its sense, as
                                          // symbols; a receiver is given
                                          // its own (d_desc_scope_meaning)

// 1.3
// dj_desc_number
//   struct: an exact number, digits x 10^exponent, and how it was written.
struct dj_desc_number
{
    int64_t  digits;    // the significand, with its sign
    int16_t  exponent;  // the power of ten; 0 for an integer
    uint8_t  ordinal;   // 1 when said as an ordinal: "third", "3rd"
    uint8_t  form;      // D_DESC_NUMBER_WORDS or _DIGITS, 0 when made
};

#define D_DESC_NUMBER_DIGITS    1u  // written in digits: 28, 22.692
#define D_DESC_NUMBER_WORDS     2u  // written in words: eleven

// 1.4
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
// d_desc_term_symbol, d_desc_term_number, d_desc_term_text,
// d_desc_term_list
//   functions: a term made in the session's scratch; NULL when the scratch
// is spent or an argument is NULL.
const struct dj_desc_term* d_desc_term_symbol(struct dj_desc*       _session,
                                              const char*           _name);
const struct dj_desc_term* d_desc_term_integer(struct dj_desc*       _session,
                                               int64_t               _value);
const struct dj_desc_term* d_desc_term_number(
    struct dj_desc*                _session,
    const struct dj_desc_number*   _value
);
const struct dj_desc_term* d_desc_term_text(struct dj_desc*       _session,
                                            const char*           _text,
                                            size_t                _size);
const struct dj_desc_term* d_desc_term_list(
    struct dj_desc*                     _session,
    const struct dj_desc_term* const*   _items,
    size_t                              _count
);

// d_desc_term_keep
//   function: a copy of a term that lasts as long as the session.
const struct dj_desc_term* d_desc_term_keep(
    struct dj_desc*              _session,
    const struct dj_desc_term*   _term
);

// 2.2    Reading and writing
//------------------------------------------------------------------------------
// d_desc_term_read
//   function: the term an s-expression writes, in the session's scratch:
// symbols, numbers (12, -3, 22.692), texts in double quotes with \" and \\,
// lists in parentheses, and in a construction's meaning $1 and $1... .
// NULL when the text is not one whole term.
const struct dj_desc_term* d_desc_term_read(struct dj_desc*       _session,
                                            const char*           _text,
                                            size_t                _size);

// d_desc_term_write
//   function: writes a term as its s-expression into _out, which is always
// terminated when _capacity is not 0. Returns the length the whole would
// have, so a result at or past _capacity was cut.
size_t d_desc_term_write(const struct dj_desc*          _session,
                         const struct dj_desc_term*     _term,
                         char*                          _out,
                         size_t                         _capacity);

// 2.3    Comparing and finding
//------------------------------------------------------------------------------
// d_desc_term_equal
//   function: 1 when two terms are the same term: same kind, symbol, value,
// flags, and items in order; spans, and how a number was written, are not
// compared.
int d_desc_term_equal(const struct dj_desc_term* _a,
                      const struct dj_desc_term* _b);

// d_desc_term_integer_of
//   function: 0, with the value in _out, when the term is a number that is
// an integer (12, 12.0); -1 otherwise.
int d_desc_term_integer_of(const struct dj_desc_term*     _term,
                           int64_t*                       _out);

// d_desc_term_head
//   function: a list's head symbol, or 0 when it has none.
uint32_t d_desc_term_head(const struct dj_desc_term* _term);

// d_desc_term_is
//   function: 1 when a term is a list headed by the symbol named.
int d_desc_term_is(const struct dj_desc*          _session,
                   const struct dj_desc_term*     _term,
                   const char*                    _head);

// d_desc_term_part
//   function: the first item of a list that is a list headed by the symbol
// named - a clause's (subj X), an entity's (det a) - or NULL.
const struct dj_desc_term* d_desc_term_part(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _term,
    const char*                  _head
);

// d_desc_term_item
//   function: a list's item, or NULL past its end or for a term not a list.
const struct dj_desc_term* d_desc_term_item(
    const struct dj_desc_term*   _term,
    size_t                       _index
);

// d_desc_symbol, d_desc_symbol_find, d_desc_symbol_text
//   functions: a name's symbol in the session, added when new; found without
// adding (0 when absent); and a symbol's name, valid until the next symbol
// is added ("" for 0).
uint32_t    d_desc_symbol(struct dj_desc*     _session,
                          const char*         _text,
                          size_t              _size);
uint32_t    d_desc_symbol_find(const struct   dj_desc*   _session,
                               const char*               _text,
                               size_t                    _size);
const char* d_desc_symbol_text(const struct dj_desc*     _session,
                               uint32_t                  _symbol);


D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_TERM_H
