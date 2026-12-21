/*******************************************************************************
* djinterp [parse.syntax]                                          syntax_item.h
*
* Declarations, statements, labels and parameters: the items a scope is
* made of, recognized over tokens and their grouping.
*   This layer answers where each declaration and statement begins and
* ends, what it is, what it declares, and how deeply it is nested - and no
* more.  It does not decide what an identifier means.  `T * x;` in a block
* is a statement of kind `simple`, because telling a declaration from a
* multiplication there needs to know whether `T` names a type, which is a
* symbol table's question and not a recognizer's.  Every fact reported here
* is decided by tokens alone.
*   Scopes are walked in the order of their openers, so the item that owns
* a scope always exists before the scope is walked.  Within a scope, the
* chain of open braceless bodies - `if (a) for (;;) x;` - is threaded
* through each item's `parent`, as the grouping threads its stack through
* `parent`, so there is no recursion and no work stack.
*   `level` is the indentation level the structure implies, counting a
* body, a member list, a parameter list, a braceless body and the statements
* under a `case` label, and not counting an `extern "C"` block or a
* namespace.  `pp_depth` counts the preprocessor conditionals opened inside
* the item's own scope.  Both are facts; what column they imply is a style
* sheet's decision.
*   One fact tokens cannot give: which macros open and close a namespace,
* `NS_DJINTERP` and `NS_END`.  A caller who knows names them in a
* dj_syntax_options, and each becomes an item of its own.
*   The recognizer grows its arrays, so it is declared only where parse may
* allocate (D_INTERNAL_PARSE_HEAP, cfg_parse.h); the types and the naming
* functions are always there.
*
* HOW TO USE
* ----------
*   Build the items over tokens and their groups with d_syntax_items_build, or
* with d_syntax_items_build_with and a dj_syntax_options; read each item's
* kind, extent and level, and free them with d_syntax_items_free.
*
* OPTIONS
* -------
*   A dj_syntax_options: the namespace macros that open and close a scope.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/syntax/syntax_item.h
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
         1.  Item flags
    2.  Types
         1.  dj_syntax_item_kind
         2.  dj_syntax_statement
         3.  dj_syntax_item
         4.  dj_syntax_items
         5.  dj_syntax_options
2.  OPERATIONS
    ----------
    1.  Recognition
    2.  Naming
*/

#ifndef DJINTERP_C_PARSE_SYNTAX_ITEM_H
#define DJINTERP_C_PARSE_SYNTAX_ITEM_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t

// djinterp
#include "../../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_HEAP
#include "../lex/lex_token.h"          // dj_token
#include "./syntax_group.h"            // dj_syntax_groups
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint16_t,
                                                      // uint8_t


//==============================================================================
// 1.  TYPES AND CONSTANTS
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// Item flags
//   constant: facts about one item.  RETURNS_VOID, ENDS_RETURN and EMPTY_BODY
// describe a function; FN_POINTER and FN_TYPE a typedef's declarator; the
// parameter flags a single parameter; MACRO_HEAD an item whose head is a
// macro invocation - `D_TEST(name) { ... }` - whose parentheses are the
// macro's arguments and not a parameter list.
//     ALIGNED marks a parameter in a list whose first parameter shares the
// line of its `(`.  Such a list is laid out by alignment under the first
// parameter rather than by indentation, so its `level` says nothing about its
// column; MISALIGNED marks a parameter that begins a line elsewhere than
// beneath the first.  Both are geometry, not judgement.
//     HIDES_TAG marks a typedef whose type is spelled with a `struct`,
// `union` or `enum` keyword at its own level - the one kind the guide's
// Typedefs section forbids - whatever the declarator's form.  DETACHED marks
// every parameter of a declaration whose first parameter begins its own line:
// the guide lays a declaration's parameters out after its `(`, while a
// definition's begin their own lines by rule, so only a declaration has it.
// D_SYNTAX_ITEM_FLAG_NONE
//   constant: no item flag.
#define D_SYNTAX_ITEM_FLAG_NONE          0x0000u
// D_SYNTAX_ITEM_FLAG_RETURNS_VOID
//   constant: returns `void`, not `void*`.
#define D_SYNTAX_ITEM_FLAG_RETURNS_VOID  0x0001u
// D_SYNTAX_ITEM_FLAG_ENDS_RETURN
//   constant: body ends with `return`.
#define D_SYNTAX_ITEM_FLAG_ENDS_RETURN   0x0002u
// D_SYNTAX_ITEM_FLAG_EMPTY_BODY
//   constant: body holds no item.
#define D_SYNTAX_ITEM_FLAG_EMPTY_BODY    0x0004u
// D_SYNTAX_ITEM_FLAG_MACRO_HEAD
//   constant: head is a macro call.
#define D_SYNTAX_ITEM_FLAG_MACRO_HEAD    0x0008u
// D_SYNTAX_ITEM_FLAG_FN_POINTER
//   constant: declares a function pointer.
#define D_SYNTAX_ITEM_FLAG_FN_POINTER    0x0010u
// D_SYNTAX_ITEM_FLAG_FN_TYPE
//   constant: declares a function type.
#define D_SYNTAX_ITEM_FLAG_FN_TYPE       0x0020u
// D_SYNTAX_ITEM_FLAG_VARIADIC
//   constant: parameter is `...`.
#define D_SYNTAX_ITEM_FLAG_VARIADIC      0x0040u
// D_SYNTAX_ITEM_FLAG_VOID
//   constant: parameter list is `(void)`.
#define D_SYNTAX_ITEM_FLAG_VOID          0x0080u
// D_SYNTAX_ITEM_FLAG_UNNAMED
//   constant: declares nothing by name.
#define D_SYNTAX_ITEM_FLAG_UNNAMED       0x0100u
// D_SYNTAX_ITEM_FLAG_UNDER_LABEL
//   constant: under a `case`/`default`.
#define D_SYNTAX_ITEM_FLAG_UNDER_LABEL   0x0200u
// D_SYNTAX_ITEM_FLAG_BRACELESS
//   constant: an unbraced body.
#define D_SYNTAX_ITEM_FLAG_BRACELESS     0x0400u
// D_SYNTAX_ITEM_FLAG_UNTERMINATED
//   constant: its scope ended first.
#define D_SYNTAX_ITEM_FLAG_UNTERMINATED  0x0800u
// D_SYNTAX_ITEM_FLAG_ALIGNED
//   constant: parameters aligned, not indented.
#define D_SYNTAX_ITEM_FLAG_ALIGNED       0x1000u
// D_SYNTAX_ITEM_FLAG_MISALIGNED
//   constant: not under the first one.
#define D_SYNTAX_ITEM_FLAG_MISALIGNED    0x2000u
// D_SYNTAX_ITEM_FLAG_HIDES_TAG
//   constant: typedef names a struct, union or enum type.
#define D_SYNTAX_ITEM_FLAG_HIDES_TAG     0x4000u
// D_SYNTAX_ITEM_FLAG_DETACHED
//   constant: a declaration's first parameter begins a line.
#define D_SYNTAX_ITEM_FLAG_DETACHED      0x8000u

// 1.2    Types
//------------------------------------------------------------------------------
// 1.2.1
// dj_syntax_item_kind
//   enum: what an item is.  BLOCK is an `extern "C" { }` or a namespace,
//   whose contents belong to the scope around it for every purpose but
//   grouping.
enum dj_syntax_item_kind
{
    D_SYNTAX_ITEM_DECLARATION = 0,
    D_SYNTAX_ITEM_FN_DEF,
    D_SYNTAX_ITEM_FN_DECL,
    D_SYNTAX_ITEM_TYPEDEF,
    D_SYNTAX_ITEM_STATEMENT,
    D_SYNTAX_ITEM_LABEL,
    D_SYNTAX_ITEM_PARAM,
    D_SYNTAX_ITEM_ENUMERATOR,
    D_SYNTAX_ITEM_BLOCK
};

// 1.2.2
// dj_syntax_statement
//   enum: what a statement is, by its leading token - which is as far as
//   tokens can tell.  SIMPLE is an expression statement or a declaration
//   whose type is a typedef name; the two are not told apart.  MACRO is a
//   macro invocation followed by a braced body, `D_FOREACH(x) { }`.  OPEN
//   and CLOSE are a block's: a macro the caller named as opening or closing
//   a namespace, `NS_DJINTERP` or `D_NAMESPACE(x)` and `NS_END`, standing
//   alone with its arguments (dj_syntax_options).
enum dj_syntax_statement
{
    D_SYNTAX_STMT_NONE = 0,
    D_SYNTAX_STMT_SIMPLE,
    D_SYNTAX_STMT_COMPOUND,
    D_SYNTAX_STMT_EMPTY,
    D_SYNTAX_STMT_IF,
    D_SYNTAX_STMT_FOR,
    D_SYNTAX_STMT_WHILE,
    D_SYNTAX_STMT_DO,
    D_SYNTAX_STMT_SWITCH,
    D_SYNTAX_STMT_RETURN,
    D_SYNTAX_STMT_BREAK,
    D_SYNTAX_STMT_CONTINUE,
    D_SYNTAX_STMT_GOTO,
    D_SYNTAX_STMT_TRY,
    D_SYNTAX_STMT_MACRO,
    D_SYNTAX_STMT_CASE,
    D_SYNTAX_STMT_DEFAULT,
    D_SYNTAX_STMT_NAMED,
    D_SYNTAX_STMT_ACCESS,
    D_SYNTAX_STMT_OPEN,
    D_SYNTAX_STMT_CLOSE
};

// 1.2.3
// dj_syntax_item
//   struct: one item, as an inclusive range of token indices.  `scope` is
//   the opener whose interior holds the item; `parent` is the item holding
//   it within that scope, which is set only for a braceless body.  `name`,
//   `params` and `body` are token indices of the declared identifier, the
//   parameter group's opener and the body or member group's opener.
struct dj_syntax_item
{
    uint32_t first;
    uint32_t last;
    uint32_t parent;
    uint32_t scope;
    uint32_t name;
    uint32_t params;
    uint32_t body;
    uint16_t flags;        // D_SYNTAX_ITEM_FLAG_* bits
    uint8_t  kind;         // dj_syntax_item_kind
    uint8_t  statement;    // dj_syntax_statement; LABEL items use it too
    uint8_t  level;        // indentation level the structure implies
    uint8_t  pp_depth;     // conditionals opened within the item's scope
    uint8_t  pp_total;     // conditionals around it, include guard excluded
};

// 1.2.4
// dj_syntax_items
//   struct: every item of a token stream.  `item_of[i]` is the innermost item
//   containing token i; `level_of[o]` is, for an opener that is some item's
//   body, the level of the item that owns it; `pp_of[i]` is how many
//   preprocessor conditionals are open around token i, the include guard
//   excluded as an item's `pp_total` excludes it (a conditional's own
//   directive lines stand outside it; 255 at most).  All three are parallel
//   to the tokens, as the grouping's arrays are.
struct dj_syntax_items
{
    struct dj_syntax_item* items;
    size_t                 count;
    size_t                 capacity;
    uint32_t*              item_of;
    uint8_t*               level_of;
    size_t                 token_count;
    uint8_t*               pp_of;
};

// 1.2.5
// dj_syntax_options
//   struct: what a caller knows that tokens cannot tell.  `scope_open`
//   names the macros that open a namespace, `NS_DJINTERP`, or open one they
//   name, `D_NAMESPACE`; `scope_close` the macros that close one, `NS_END`.
//   Each list is NULL-terminated and may be NULL.  The spellings are the
//   caller's: djinterp's are in c/djinterp_cpp.h, which parse does not read.
struct dj_syntax_options
{
    const char* const* scope_open;
    const char* const* scope_close;
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Recognition
//------------------------------------------------------------------------------
#if (D_INTERNAL_PARSE_HEAP == 1)

// d_syntax_items_build recognizes the items of a grouped token stream.
// `_text` is the source the tokens index, read only to spell the names of
// directives and of the macros an options names.  Returns false only when
// memory ran out; a construct the recognizer does not understand still
// becomes an item, of the most general kind that fits.
// d_syntax_items_build_with does the same with options; with none it is
// d_syntax_items_build.
/**
 * @brief Recognizes the declarations, statements, labels and parameters of a
 *        grouped token stream.
 *
 * @param[in]  _tokens     the tokens, in source order.
 * @param[in]  _count      how many.
 * @param[in]  _groups     their grouping, from d_syntax_group.
 * @param[in]  _text       the source the tokens index; read only to spell
 *                         directive names.
 * @param[out] _out_items  receives the items.
 * @pre  `_groups` describes exactly `_tokens`.
 * @post The items are released with d_syntax_items_free.
 * @return `true` on success, `false` only if memory ran out.
 */
bool
d_syntax_items_build(
    const struct dj_token*         _tokens,
    size_t                         _count,
    const struct dj_syntax_groups* _groups,
    const char*                    _text,
    struct dj_syntax_items*        _out_items
);

/**
 * @brief Recognizes the items of a grouped token stream, told what tokens
 *        cannot tell.
 *
 * @note A macro `_options` names as opening or closing a namespace, beginning
 *       an item at file or namespace scope, is a `block` item of its own, with
 *       the statement `open` or `close` and the flag MACRO_HEAD; an argument
 *       group on its line is its `params`. The items between an open and its
 *       close are the scope around them, as a namespace's are.
 *
 * @param[in]  _tokens     the tokens, in source order.
 * @param[in]  _count      how many.
 * @param[in]  _groups     their grouping, from d_syntax_group.
 * @param[in]  _text       the source the tokens index.
 * @param[in]  _options    what the caller knows; may be `NULL`.
 * @param[out] _out_items  receives the items.
 * @pre  `_groups` describes exactly `_tokens`.
 * @post The items are released with d_syntax_items_free.
 * @return `true` on success, `false` only if memory ran out.
 */
bool
d_syntax_items_build_with(
    const struct dj_token*          _tokens,
    size_t                          _count,
    const struct dj_syntax_groups*  _groups,
    const char*                     _text,
    const struct dj_syntax_options* _options,
    struct dj_syntax_items*         _out_items
);

/**
 * @brief Releases a recognition's arrays.
 *
 * @param[in,out] _items  the recognition; may be `NULL`.
 * @post Every array is invalid and every count zero.
 */
void
d_syntax_items_free(
    struct dj_syntax_items* _items
);

#endif  // D_INTERNAL_PARSE_HEAP

// 2.2    Naming
//------------------------------------------------------------------------------
/**
 * @brief Spells an item kind as a node type, `fn-def` for one.
 *
 * @param[in] _kind  the item kind.
 * @return the spelling; "item" for a kind that is none.
 */
const char*
d_syntax_item_kind_name(
    unsigned _kind
);

/**
 * @brief Spells a statement kind as an attribute value, `if` for one.
 *
 * @param[in] _statement  the statement kind.
 * @return the spelling; "" for a kind that is none.
 */
const char*
d_syntax_statement_name(
    unsigned _statement
);


#endif  // DJINTERP_C_PARSE_SYNTAX_ITEM_H
