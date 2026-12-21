/*******************************************************************************
* djinterp [tools]                                                    dexplain.h
*
*   What an awk program does, in plain words.
*     An explanation is made from the program's text by dawk's own scanner and
* parser, so it describes exactly what dawk reads. It has three layers, each
* placed in the source by bytes, lines and columns:
*       groups      a BEGIN or END rule, a rule of a pattern and an action,
*                   a function: a panel of the program's storyboard, titled
*                   by when it runs ("For every line that contains error");
*       statements  each action in a group, in order, said as an instruction
*                   ("Add field 2 to total."), with those nested in it below;
*       expressions each value or condition inside a statement ("field 2").
* and every token, comments too, with a short summary and a longer detail of
* what it is where it stands: `>` compares in a condition and writes to a
* file after print.
*     A program dawk cannot read still has its tokens, as far as they go, and
* the error, said plainly. The storyboard groups run in this order: before
* any input (BEGIN), for each line (the rules, in order), after the last line
* (END); functions are helpers, run when called.
*     Every string an explanation holds is its own, valid until it is freed.
* The same explanation is given as JSON, for a front end in another language
* (the web page's), and as text, the storyboard read aloud (dawk --explain).
*
* HOW TO USE
* ----------
*     struct dj_awk_explanation* ex = d_awk_explain(source, length, "prog");
*
*     if ( (ex) &&
*          (d_awk_explain_ok(ex)) )
*     {
*         char* const board = d_awk_explain_text(ex, NULL);  // or _json
*
*         fputs((board) ? board : "", stdout);
*         free(board);
*     }
*     else if (ex)
*     {
*         puts(d_awk_explain_error_plain(ex));  // and _line, _column
*     }
*
*     d_awk_explain_free(ex);
* A front end walks the tokens and items instead, or asks which of them
* holds a byte (d_awk_explain_token_at, d_awk_explain_item_at).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. An explanation is the
* program's, read as dawk reads it.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It needs dawk's scanner and parser
* (dlex.c, dparse.c) and the library's regular expressions (c/util/dregex.c),
* which the parser uses.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dexplain.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Kinds
         1.  dj_awk_explain_level
         2.  dj_awk_explain_stage
         3.  dj_awk_role
         4.  D_AWK_EXPLAIN_NONE
    2.  What is explained
         1.  dj_awk_explained_token
         2.  dj_awk_explained_item
         3.  dj_awk_explanation
2.  OPERATIONS
    ----------
    1.  Explaining
    2.  The program as a whole
    3.  Tokens and items
    4.  Renderings
    5.  Names
*/

#ifndef DJINTERP_TOOLS_DAWK_DEXPLAIN_H
#define DJINTERP_TOOLS_DAWK_DEXPLAIN_H 1

// std
#include <stdbool.h>   // bool
#include <stddef.h>    // size_t
// djinterp
#include "./dlex.h"    // dj_awk_token_kind

#ifdef __cplusplus
extern "C"
{
#endif  // __cplusplus


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Kinds
//------------------------------------------------------------------------------
// 1.1.1
// dj_awk_explain_level
//   enum: how deep in the program an item is.
enum dj_awk_explain_level
{
    D_AWK_EXPLAIN_GROUP = 0,      // a rule or a function: a panel
    D_AWK_EXPLAIN_STATEMENT,      // an action: a beat of a panel
    D_AWK_EXPLAIN_EXPRESSION      // a value or a condition inside one
};

// 1.1.2
// dj_awk_explain_stage
//   enum: when a group runs, the order of the storyboard.
enum dj_awk_explain_stage
{
    D_AWK_STAGE_BEFORE = 0,       // BEGIN: before any input is read
    D_AWK_STAGE_EACH,             // a rule: for each line, in order
    D_AWK_STAGE_AFTER,            // END: after the last line
    D_AWK_STAGE_HELPER            // a function: when it is called
};

// 1.1.3
// dj_awk_role
//   enum: what a token is where it stands, which a front end colours by.
enum dj_awk_role
{
    D_AWK_ROLE_KEYWORD = 0,       // if, while, for, print, next, ...
    D_AWK_ROLE_SPECIAL_PATTERN,   // BEGIN, END
    D_AWK_ROLE_BUILTIN_FUNCTION,  // length, substr, gsub, ...
    D_AWK_ROLE_HOST_FUNCTION,     // an extension's: story_open, git_log, ...
    D_AWK_ROLE_USER_FUNCTION,     // one the program defines
    D_AWK_ROLE_UNKNOWN_FUNCTION,  // called, and defined nowhere dawk knows
    D_AWK_ROLE_SPECIAL_VARIABLE,  // NR, NF, FS, ...
    D_AWK_ROLE_VARIABLE,          // a name holding one value
    D_AWK_ROLE_ARRAY,             // a name holding values by key
    D_AWK_ROLE_PARAMETER,         // a function's parameter
    D_AWK_ROLE_LOCAL,             // a parameter used as a local variable
    D_AWK_ROLE_FIELD,             // $
    D_AWK_ROLE_NUMBER,
    D_AWK_ROLE_STRING,
    D_AWK_ROLE_REGEX,             // /.../
    D_AWK_ROLE_OPERATOR,          // + - * / % ^ == < && ! ~ in ...
    D_AWK_ROLE_ASSIGNMENT,        // = += -= ++ -
    D_AWK_ROLE_REDIRECTION,       // > >> | after print, < | with getline
    D_AWK_ROLE_PUNCTUATION,       // ( ) [ ] { } , ? :
    D_AWK_ROLE_TERMINATOR,        // ; and a newline that ends a statement
    D_AWK_ROLE_COMMENT,           // # to the end of the line
    D_AWK_ROLE_COUNT
};

// 1.1.4
// D_AWK_EXPLAIN_NONE
//   constant: the index of no item, a group's parent and a token outside
// every item.
#define D_AWK_EXPLAIN_NONE ((size_t)-1)

// 1.2    What is explained
//------------------------------------------------------------------------------
// 1.2.1
// dj_awk_explained_token
//   struct: one token, or one comment, of the source: where it is, what it
// is, the innermost item that holds it, and what it means there - a summary
// of a few words and a detail of a sentence or more.  `kind` is the
// scanner's; a comment, which the scanner skips, is D_AWK_TOK_EOF with the
// role D_AWK_ROLE_COMMENT.
struct dj_awk_explained_token
{
    enum dj_awk_token_kind kind;
    enum dj_awk_role       role;
    size_t                 line;
    size_t                 column;
    size_t                 start;
    size_t                 end;
    size_t                 item;
    const char*            summary;
    const char*            detail;
};

// 1.2.2
// dj_awk_explained_item
//   struct: one group, statement or expression: where it is, which item it
// is inside, how deep, when its group runs, a name for its kind ("begin",
// "rule", "print", "if", "field", ...), a title - a group's panel caption, a
// statement's beat, an expression's phrase - and a sentence saying what it
// does, with a detail where there is more to say.  `detail` may be "".
struct dj_awk_explained_item
{
    enum dj_awk_explain_level level;
    enum dj_awk_explain_stage stage;
    size_t                    parent;
    size_t                    group;
    size_t                    depth;
    size_t                    line;
    size_t                    column;
    size_t                    start;
    size_t                    end;
    const char*               kind;
    const char*               title;
    const char*               summary;
    const char*               detail;
};

// 1.2.3
// dj_awk_explanation
//   struct: an explained program.  Layout is private.
struct dj_awk_explanation;


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Explaining
//------------------------------------------------------------------------------
/**
 * @brief Explains a program.
 *
 * @param[in] _source  the program's text; need not be terminated.
 * @param[in] _length  its length in bytes.
 * @param[in] _origin  the name diagnostics give it; may be NULL.
 * @post   The caller releases it with `d_awk_explain_free`.
 * @return the explanation - of a program dawk cannot read too, with its
 *         error - or NULL only when memory runs out.
 */
struct dj_awk_explanation*
d_awk_explain(
    const char* _source,
    size_t      _length,
    const char* _origin
);

/**
 * @brief Releases an explanation and every string it holds.
 *
 * @param[in,out] _explanation  the explanation; NULL is accepted.
 */
void
d_awk_explain_free(
    struct dj_awk_explanation* _explanation
);

// 2.2    The program as a whole
//------------------------------------------------------------------------------
// whether dawk could read it, and where and why not; the error as dawk gives
// it, and said plainly for someone who does not write programs.
/**
 * @brief Whether an explanation's program parsed.
 *
 * @param[in] _explanation  the explanation; NULL is not ok.
 * @return true when it did; false otherwise.
 */
bool
d_awk_explain_ok(
    const struct dj_awk_explanation* _explanation
);

/**
 * @brief The parser's message, when the program did not parse.
 *
 * @param[in] _explanation  the explanation.
 * @return the message; NULL when it parsed, or for a missing explanation.
 */
const char*
d_awk_explain_error(
    const struct dj_awk_explanation* _explanation
);

/**
 * @brief The parser's message said for a reader.
 *
 * @param[in] _explanation  the explanation.
 * @return the message; NULL when the program parsed, or for a missing
 *         explanation.
 */
const char*
d_awk_explain_error_plain(
    const struct dj_awk_explanation* _explanation
);

/**
 * @brief The line the parser stopped on.
 *
 * @param[in] _explanation  the explanation.
 * @return the line, counted from 1; 0 when the program parsed.
 */
size_t
d_awk_explain_error_line(
    const struct dj_awk_explanation* _explanation
);

/**
 * @brief The column the parser stopped on, in bytes.
 *
 * @param[in] _explanation  the explanation.
 * @return the column, counted from 1; 0 when the program parsed.
 */
size_t
d_awk_explain_error_column(
    const struct dj_awk_explanation* _explanation
);

// the extensions the program calls functions of, each -x a run needs
// ("story", "git", ...), in the order first called; and remarks about the
// whole program - that it runs commands, that it never reads its input.
/**
 * @brief How many extensions the program needs.
 *
 * @param[in] _explanation  the explanation.
 * @return the count; 0 for a missing explanation.
 */
size_t
d_awk_explain_need_count(
    const struct dj_awk_explanation* _explanation
);

/**
 * @brief An extension the program needs, in the order first called.
 *
 * @param[in] _explanation  the explanation.
 * @param[in] _index        the extension's index.
 * @return the extension's name; NULL past the end.
 */
const char*
d_awk_explain_need(
    const struct dj_awk_explanation* _explanation,
    size_t                           _index
);

/**
 * @brief How many remarks there are about the whole program.
 *
 * @param[in] _explanation  the explanation.
 * @return the count; 0 for a missing explanation.
 */
size_t
d_awk_explain_note_count(
    const struct dj_awk_explanation* _explanation
);

/**
 * @brief A remark about the whole program.
 *
 * @param[in] _explanation  the explanation.
 * @param[in] _index        the remark's index.
 * @return the remark; NULL past the end.
 */
const char*
d_awk_explain_note(
    const struct dj_awk_explanation* _explanation,
    size_t                           _index
);

// whether a run reads its input: false for a program of BEGIN rules alone,
// which runs without any.
/**
 * @brief Whether the program reads its input: a main rule, or a getline from
 *        the input.
 *
 * @param[in] _explanation  the explanation.
 * @return true when it does; false otherwise, or for a missing explanation.
 */
bool
d_awk_explain_reads_input(
    const struct dj_awk_explanation* _explanation
);

// 2.3    Tokens and items
//------------------------------------------------------------------------------
/**
 * @brief How many tokens the source holds, comments included.
 *
 * @param[in] _explanation  the explanation.
 * @return the count; 0 for a missing explanation.
 */
size_t
d_awk_explain_token_count(
    const struct dj_awk_explanation* _explanation
);

/**
 * @brief A token, by index, in the order of the source.
 *
 * @param[in] _explanation  the explanation.
 * @param[in] _index        the token's index.
 * @return the token; NULL past the end.
 */
const struct dj_awk_explained_token*
d_awk_explain_token(
    const struct dj_awk_explanation* _explanation,
    size_t                           _index
);

// the token whose bytes hold `_offset`, or D_AWK_EXPLAIN_NONE between tokens
/**
 * @brief The token holding a byte of the source.
 *
 * @param[in] _explanation  the explanation.
 * @param[in] _offset       the byte's offset.
 * @return the token's index; D_AWK_EXPLAIN_NONE when no token holds the byte.
 */
size_t
d_awk_explain_token_at(
    const struct dj_awk_explanation* _explanation,
    size_t                           _offset
);

/**
 * @brief How many items the explanation holds.
 *
 * @param[in] _explanation  the explanation.
 * @return the count; 0 for a missing explanation.
 */
size_t
d_awk_explain_item_count(
    const struct dj_awk_explanation* _explanation
);

/**
 * @brief An item, by index, in the order made.
 *
 * @param[in] _explanation  the explanation.
 * @param[in] _index        the item's index.
 * @return the item; NULL past the end.
 */
const struct dj_awk_explained_item*
d_awk_explain_item(
    const struct dj_awk_explanation* _explanation,
    size_t                           _index
);

// the innermost item whose bytes hold `_offset`, or D_AWK_EXPLAIN_NONE
/**
 * @brief The innermost item holding a byte of the source.
 *
 * @param[in] _explanation  the explanation.
 * @param[in] _offset       the byte's offset.
 * @return the item's index; D_AWK_EXPLAIN_NONE when no item holds the byte.
 */
size_t
d_awk_explain_item_at(
    const struct dj_awk_explanation* _explanation,
    size_t                           _offset
);

// 2.4    Renderings
//------------------------------------------------------------------------------
/**
 * @brief The explanation as JSON: the program's facts, every token and every
 *        item, and the storyboard's panels in the order they run.
 *
 * @param[in]  _explanation  the explanation.
 * @param[out] _out_length   receives the length in bytes; may be NULL.
 * @post   The caller frees the text with `free`.
 * @return the text, terminated, or NULL when memory runs out.
 */
char*
d_awk_explain_json(
    const struct dj_awk_explanation* _explanation,
    size_t*                          _out_length
);

/**
 * @brief The storyboard in words: each panel's title in the order the
 *        panels run, and its beats, numbered and nested, beneath it.
 *
 * @param[in]  _explanation  the explanation.
 * @param[out] _out_length   receives the length in bytes; may be NULL.
 * @post   The caller frees the text with `free`.
 * @return the text, terminated, or NULL when memory runs out.
 */
char*
d_awk_explain_text(
    const struct dj_awk_explanation* _explanation,
    size_t*                          _out_length
);

// 2.5    Names
//------------------------------------------------------------------------------
// the stable names JSON gives levels, stages and roles: "group", "before",
// "special-variable", ...
/**
 * @brief A level's stable name.
 *
 * @param[in] _level  the level.
 * @return "group", "statement" or "expression"; "unknown" for any other value.
 */
const char*
d_awk_explain_level_name(
    enum dj_awk_explain_level _level
);

/**
 * @brief A stage's stable name.
 *
 * @param[in] _stage  the stage.
 * @return "before", "each", "after" or "helper"; "unknown" for any other value.
 */
const char*
d_awk_explain_stage_name(
    enum dj_awk_explain_stage _stage
);

/**
 * @brief A role's stable name, as JSON gives it.
 *
 * @param[in] _role  the role.
 * @return the name; "unknown" for a value past the roles.
 */
const char*
d_awk_role_name(
    enum dj_awk_role _role
);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_TOOLS_DAWK_DEXPLAIN_H
