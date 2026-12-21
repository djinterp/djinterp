/*******************************************************************************
* djinterp [utility]                                              layout_parse.h
*
* The textual surface: a block-form language parsed into a layout tree. A
* construct is a keyword, an optional quoted argument, optional key="value"
* attributes, and an optional { ... } block of children:
*
*       section "Introduction" style="lead" {
*           content "intro.body"
*           section "Motivation" { content "intro.motivation" }
*       }
*
* The top-level run of constructs is wrapped in the dialect's root construct.
*   This is the C++ DLayoutGrammar and parse_document (cpp/util/document/
* layout/layout_parse.hpp) in C, and a suite holds the two to one tree, or
* one error, status, offset and message alike, for the same text.
*   THE GRAMMAR is the dialect's: which keywords are constructs, which are
* leaves and of which kind, the root construct, and the key a construct's
* argument is set under. A leaf keyword needs its argument, which becomes
* its atom's text; its attributes become its hints. The parser names no
* construct of its own.
*   THE LEXICON is modules/parse/c's scanner's (parse/c/expr/scan.h), which
* reads the text: blanks are spaces, tabs, line ends, form feeds and vertical
* tabs; a keyword or key is a name, a letter, an underscore or a byte from
* 0x80, then those or digits, so UTF-8 passes whole; a string is in `"` or
* `'`, a backslash keeping the byte after it, and its text is what lies
* between the quotes with each backslash dropped; `{`, `}` and `=` are marks;
* any other byte is a stray. A name with no `=` after it is not an
* attribute but the next construct. A string the text ends before closing
* fails the parse, D_LAYOUT_PARSE_END_OF_INPUT, as more text could close it.
* The C++ (layout_parse.hpp) reads the same language with a lexer of its
* own.
*   A string's text is a C string here: a NUL inside one ends it.
*
* HOW TO USE
* ----------
*   Give a struct dj_layout_grammar over the dialect's keywords (see
* report_surfaces.h), and parse with d_layout_parse or d_layout_parse_z. On
* failure, a struct dj_layout_parse_error says where and why; release its
* message with d_layout_parse_error_free.
*
* OPTIONS
* -------
*   The grammar of each parse.
*
* CONFIGURATION
* -------------
*   d_layout_parse and d_layout_parse_z are built only with
* D_CFG_PARSE_EXPR_SCAN on (cfg_parse.h), as the scanner they read with is;
* the grammar and the errors are built always.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/layout/layout_parse.h
* link(s):   ch-parsing.tex, ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE GRAMMAR
    -----------
    1.  dj_layout_block_word
    2.  dj_layout_leaf_word
    3.  dj_layout_grammar
    4.  d_layout_grammar_init
    5.  d_layout_grammar_op_for
    6.  d_layout_grammar_leaf_kind_for
2.  ERRORS
    ------
    1.  dj_layout_parse_status
    2.  dj_layout_parse_error
    3.  d_layout_parse_error_init
    4.  d_layout_parse_error_free
3.  PARSING
    -------
    1.  d_layout_parse
    2.  d_layout_parse_z
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_LAYOUT_PARSE_H
#define DJINTERP_C_UTIL_DOCUMENT_LAYOUT_PARSE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../djinterp.h"  // framework root
#include "../../../dstring.h"   // dj_string
#include "../../../../modules/parse/c/expr/scan.h"  // d_parse_expr_scan, D_INTERNAL_PARSE_EXPR_SCAN
#include "./layout.h"           // dj_layout_node
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE GRAMMAR
//==============================================================================

// 1.1    dj_layout_block_word
//------------------------------------------------------------------------------
// dj_layout_block_word
//   struct: a keyword that opens a construct, and the construct.
struct dj_layout_block_word
{
    const char* keyword;
    int32_t     op;
};

// 1.2    dj_layout_leaf_word
//------------------------------------------------------------------------------
// dj_layout_leaf_word
//   struct: a keyword that makes a leaf, and its enum dj_layout_atom_kind; a
// kind out of range makes a body reference, as the C++'s make_leaf_atom.
struct dj_layout_leaf_word
{
    const char* keyword;
    int32_t     kind;
};

// 1.3    dj_layout_grammar
//------------------------------------------------------------------------------
// dj_layout_grammar
//   struct: DLayoutGrammar: the construct keywords and the leaf keywords,
// each borrowed with its count; the root construct; and the key an argument
// is set under, NULL reading as "title", the C++'s default.
struct dj_layout_grammar
{
    const struct dj_layout_block_word* block_ops;
    size_t                             block_count;
    const struct dj_layout_leaf_word*  leaf_words;
    size_t                             leaf_count;
    int32_t                            root_op;
    const char*                        arg_key;
};

// 1.4    d_layout_grammar_init
//------------------------------------------------------------------------------
/**
 * @brief Empties a grammar, its argument key "title" and its root 0, as a
 *        default-made DLayoutGrammar's; it cannot fail.
 *
 * @param[out] _grammar  the grammar.
 */
void
d_layout_grammar_init(
    struct dj_layout_grammar* _grammar
);

// 1.5    d_layout_grammar_op_for
//------------------------------------------------------------------------------
/**
 * @brief op_for: the construct the first matching keyword opens; it cannot
 *        fail.
 *
 * @param[in]  _grammar  the grammar.
 * @param[in]  _keyword  the keyword.
 * @param[in]  _length   its length.
 * @param[out] _op       the construct, set only when found.
 *
 * @return 1, or 0 when the keyword opens none or a pointer is null.
 */
int32_t
d_layout_grammar_op_for(
    const struct dj_layout_grammar* _grammar,
    const char*                     _keyword,
    size_t                          _length,
    int32_t*                        _op
);

// 1.6    d_layout_grammar_leaf_kind_for
//------------------------------------------------------------------------------
/**
 * @brief leaf_kind_for: the atom kind of the first matching leaf keyword; it
 *        cannot fail.
 *
 * @param[in]  _grammar  the grammar.
 * @param[in]  _keyword  the keyword.
 * @param[in]  _length   its length.
 * @param[out] _kind     the kind, set only when found.
 *
 * @return 1, or 0 when the keyword makes no leaf or a pointer is null.
 */
int32_t
d_layout_grammar_leaf_kind_for(
    const struct dj_layout_grammar* _grammar,
    const char*                     _keyword,
    size_t                          _length,
    int32_t*                        _kind
);


//==============================================================================
// 2.  ERRORS
//==============================================================================

// 2.1    dj_layout_parse_status
//------------------------------------------------------------------------------
// dj_layout_parse_status
//   enum: a parse's outcome, numbered as the C++'s DParseStatus codes are,
// and one of its own, for memory, at the first code a derived parser may
// use.
enum dj_layout_parse_status
{
    D_LAYOUT_PARSE_OK           = 0,
    D_LAYOUT_PARSE_FAILURE      = 1,
    D_LAYOUT_PARSE_END_OF_INPUT = 2,
    D_LAYOUT_PARSE_NO_MEMORY    = 64
};

// 2.2    dj_layout_parse_error
//------------------------------------------------------------------------------
// dj_layout_parse_error
//   struct: parse_error: an enum dj_layout_parse_status, the offset in the
// text where the parse failed, and a message, the C++'s word for word.
struct dj_layout_parse_error
{
    int32_t          status;
    size_t           offset;
    struct dj_string message;
};

// 2.3    d_layout_parse_error_init
//------------------------------------------------------------------------------
/**
 * @brief Clears an error to D_LAYOUT_PARSE_OK at 0 with no message; it
 *        cannot fail.
 *
 * @param[out] _error  the error.
 */
void
d_layout_parse_error_init(
    struct dj_layout_parse_error* _error
);

// 2.4    d_layout_parse_error_free
//------------------------------------------------------------------------------
/**
 * @brief Releases an error's message and clears it; it cannot fail.
 *
 * @param[in,out] _error  the error, or NULL.
 */
void
d_layout_parse_error_free(
    struct dj_layout_parse_error* _error
);


//==============================================================================
// 3.  PARSING
//==============================================================================

#if (D_INTERNAL_PARSE_EXPR_SCAN == 1)

// 3.1    d_layout_parse
//------------------------------------------------------------------------------
/**
 * @brief parse_document: parses a text into a tree under the grammar's
 *        root construct.
 *
 * @param[in]  _source   the text.
 * @param[in]  _length   its length.
 * @param[in]  _grammar  the dialect's grammar.
 * @param[out] _out      the tree.
 * @param[out] _error    where and why it failed, or NULL: an error made
 *                       by d_layout_parse_error_init, whose old message is
 *                       released first.
 *
 * @return 1, or 0 when a pointer is null, the text does not parse or is
 *         4 GiB or more, or memory could not be had, in which case the tree
 *         is zeroed.
 */
int32_t
d_layout_parse(
    const char*                     _source,
    size_t                          _length,
    const struct dj_layout_grammar* _grammar,
    struct dj_layout_node*          _out,
    struct dj_layout_parse_error*   _error
);

// 3.2    d_layout_parse_z
//------------------------------------------------------------------------------
/**
 * @brief d_layout_parse over a NUL-terminated text.
 *
 * @param[in]  _source   the text.
 * @param[in]  _grammar  the dialect's grammar.
 * @param[out] _out      the tree.
 * @param[out] _error    as d_layout_parse's.
 *
 * @return as d_layout_parse.
 */
int32_t
d_layout_parse_z(
    const char*                     _source,
    const struct dj_layout_grammar* _grammar,
    struct dj_layout_node*          _out,
    struct dj_layout_parse_error*   _error
);

#endif  // D_INTERNAL_PARSE_EXPR_SCAN

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_LAYOUT_PARSE_H
