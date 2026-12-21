/*******************************************************************************
* djinterp [parse.syntax]                                         syntax_group.h
*
* Bracket and directive structure over a token stream: the first layer
* above lexing, and the one every other structural question rests on.
*   Grouping needs no language.  `{`, `[` and `(` pair the same way in C and
* C++, and a digraph arrives already carrying its bracket's kind, so this
* module consults no dialect and is written once.
*   A directive line is a group of its own.  A macro body may leave a
* bracket open - `#define BEGIN {` is legal and common - so a bracket
* opened on a directive line pairs only within that line, and whatever it
* left open closes when the line does.  Without that rule one such macro
* would swallow the rest of the file.
*   The result is two parallel arrays indexed by token, which is the
* layout measured faster than interleaved records in the tree work.  The
* nesting stack is threaded through the parent array itself, so grouping
* allocates the two arrays and nothing else, and does not recurse.
*
* HOW TO USE
* ----------
*   Group a scanned token array with d_syntax_group, read each token's partner
* (`match`) and enclosing opener (`parent`) from the dj_syntax_groups, and
* free them with d_syntax_groups_free.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Grouping needs no
* language.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/syntax/syntax_group.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES AND CONSTANTS
    -------------------
    1.  Constants
         1.  D_SYNTAX_NONE
    2.  Types
         1.  dj_syntax_groups
2.  OPERATIONS
    ----------
    1.  Grouping
    2.  Classification
*/

#ifndef DJINTERP_C_PARSE_SYNTAX_GROUP_H
#define DJINTERP_C_PARSE_SYNTAX_GROUP_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t

// djinterp
#include "../lex/lex_token.h"  // dj_token
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  TYPES AND CONSTANTS
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_SYNTAX_NONE
//   constant: the index reported for no token - no parent at the top level,
// no partner for an unpaired bracket.
#define D_SYNTAX_NONE ((uint32_t)-1)

// 1.2    Types
//------------------------------------------------------------------------------
// 1.2.1
// dj_syntax_groups
//   struct: the structure of one token stream.  `parent[i]` is the opening
//   bracket or directive `#` that encloses token i; `match[i]` is the partner
//   of a bracket, or for a directive `#` the last token of its line.  A
//   closing bracket's parent is its opener's parent, so the pair are siblings
//   and everything between them is beneath the opener.
//     The three counts describe the stream's balance outside directives,
//   where imbalance is a defect.  Inside a directive it is not counted, since
//   a macro body may be unbalanced by design.
struct dj_syntax_groups
{
    size_t     count;       // tokens described
    uint32_t*  parent;      // enclosing opener, or D_SYNTAX_NONE
    uint32_t*  match;       // partner, or D_SYNTAX_NONE

    size_t     unclosed;    // openers never closed
    size_t     unopened;    // closers with no opener in scope
    size_t     mismatched;  // closers that closed past an unclosed opener
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Grouping
//------------------------------------------------------------------------------
// d_syntax_group describes a token array.  Imbalance is recovered from rather
// than rejected: a closer pairs with the nearest opener of its kind, leaving
// any opener it passes unclosed, and a closer with no such opener is a leaf.
// The return is false only when the arrays could not be allocated.
/**
 * @brief Describes the bracket and directive structure of a token array.
 *
 * @note Imbalance is recovered from, not rejected; see the counts.
 *
 * @param[in]  _tokens      the tokens, in source order.
 * @param[in]  _count       how many.
 * @param[out] _out_groups  receives the arrays and the balance counts.
 * @post The arrays are released with d_syntax_groups_free.
 * @return `true` on success, `false` if the arrays could not be allocated.
 */
bool
d_syntax_group(
    const struct dj_token*   _tokens,
    size_t                   _count,
    struct dj_syntax_groups* _out_groups
);

/**
 * @brief Releases a description's arrays.
 *
 * @param[in,out] _groups  the description; may be `NULL`.
 * @post The arrays are invalid and the count is zero.  The structure itself
 *       is the caller's.
 */
void
d_syntax_groups_free(
    struct dj_syntax_groups* _groups
);

// 2.2    Classification
//------------------------------------------------------------------------------
/**
 * @brief Whether a kind opens a bracket group: `{`, `[` or `(`.
 *
 * @param[in] _kind  a dj_token_kind value.
 * @return true for an opener, false otherwise.
 */
bool
d_syntax_is_opener(
    int _kind
);

/**
 * @brief Whether a kind closes a bracket group: `}`, `]` or `)`.
 *
 * @param[in] _kind  a dj_token_kind value.
 * @return true for a closer, false otherwise.
 */
bool
d_syntax_is_closer(
    int _kind
);

/**
 * @brief Whether a token is the `#` that opens a directive line.
 *
 * @note A `#` inside a macro body is the stringizing operator, told apart by
 *       not standing first on its line.
 *
 * @param[in] _token  the token; may be NULL.
 * @return true for a directive's `#`, false otherwise and for NULL.
 */
bool
d_syntax_is_directive_start(
    const struct dj_token* _token
);

/**
 * @brief The kind that closes an opener.
 *
 * @param[in] _opener_kind  a brace, bracket or parenthesis that opens.
 * @return its closer, or D_TOKEN_END for a kind that opens nothing.
 */
int
d_syntax_closer_for(
    int _opener_kind
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_SYNTAX_GROUP_H
