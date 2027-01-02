/*******************************************************************************
* djinterp [tools]                                                      dparse.h
*
*   Syntax tree and recursive-descent parser for POSIX awk.
*     One node type carries every construct. Fixed children live in `a` to
* `d`; variadic ones live in `list`. That is less type-safe than a node per
* construct and very much shorter, which matters more while the shape of the
* interpreter is still settling.
*     Every node, rule and function records where in the source it was read
* from, as a line and column and as a range of bytes, so a front end can
* point at a construct and say what it is (dexplain.h does).
*     A chain of operators, `a + b + c`, may be as long as memory allows. What
* a program nests costs stack, and one that would use up what
* D_AWK_STACK_BUDGET_DEFAULT allows is a syntax error.
*
* HOW TO USE
* ----------
*   dinterp runs what this returns; a program that does not parse gives NULL,
* and d_awk_parse_error says why:
*     struct dj_awk_program* p = d_awk_parse(source, length, "prog.awk");
*     d_awk_program_free(p);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The parser reads POSIX
* awk alone.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dparse.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Nodes
         1.  dj_awk_node_kind
         2.  dj_awk_node
    2.  Program
         1.  dj_awk_rule_kind
         2.  dj_awk_rule
         3.  dj_awk_function
         4.  dj_awk_program
    3.  Limits
         1.  D_AWK_STACK_BUDGET_DEFAULT
2.  OPERATIONS
    ----------
    1.  Parsing
    2.  Diagnostics
*/

#ifndef DJINTERP_TOOLS_DAWK_DPARSE_H
#define DJINTERP_TOOLS_DAWK_DPARSE_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "./dlex.h"   // dj_awk_token_kind, used as the operator tag

#ifdef __cplusplus
extern "C"
{
#endif  // __cplusplus


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Nodes
//------------------------------------------------------------------------------
// 1.1.1
// dj_awk_node_kind
//   enum: the constructs of the language.  Expressions and statements share
//   one enumeration because awk lets an expression stand as a statement.
enum dj_awk_node_kind
{
    // expressions
    D_AWK_N_NUMBER = 0,
    D_AWK_N_STRING,
    D_AWK_N_REGEX,        // bare /re/, meaning a match against $0
    D_AWK_N_VAR,          // text
    D_AWK_N_FIELD,        // a
    D_AWK_N_INDEX,        // a = array name node, list = subscript parts
    D_AWK_N_ASSIGN,       // op, a = target, b = value
    D_AWK_N_TERNARY,      // a ? b : c
    D_AWK_N_BINARY,       // op, a, b
    D_AWK_N_UNARY,        // op, a
    D_AWK_N_CONCAT,       // a, b
    D_AWK_N_MATCH,        // op is MATCH or NOMATCH; a, b
    D_AWK_N_IN,           // list = subscript parts, b = array name node
    D_AWK_N_GROUPLIST,    // list = elements of a parenthesised comma list
    D_AWK_N_PREINCR,      // op is INCR or DECR; a
    D_AWK_N_POSTINCR,     // op is INCR or DECR; a
    D_AWK_N_CALL,         // text = name, list = arguments
    D_AWK_N_BUILTIN,      // text = name, list = arguments
    D_AWK_N_GETLINE,      // reserved for step 4
    // statements
    D_AWK_N_BLOCK,        // list
    D_AWK_N_EXPR_STMT,    // a
    D_AWK_N_PRINT,        // list = arguments, op = redirection, b = target
    D_AWK_N_PRINTF,       // list = arguments, op = redirection, b = target
    D_AWK_N_IF,           // a = condition, b = then, c = else
    D_AWK_N_WHILE,        // a = condition, b = body
    D_AWK_N_DO,           // a = body, b = condition
    D_AWK_N_FOR,          // a = init, b = condition, c = step, d = body
    D_AWK_N_FORIN,        // a = variable, b = array name node, d = body
    D_AWK_N_NEXT,
    D_AWK_N_NEXTFILE,
    D_AWK_N_EXIT,         // a, optional
    D_AWK_N_RETURN,       // a, optional
    D_AWK_N_BREAK,
    D_AWK_N_CONTINUE,
    D_AWK_N_DELETE,       // a = array name node, list = subscript parts
    D_AWK_N_DELETE_ALL    // a = array name node
};

// 1.1.2
// dj_awk_node
//   struct: one syntax node.  `op` holds a token kind for the operator nodes;
//   `regex` holds the compiled pattern for a REGEX node so compilation happens
//   once rather than per record.  `line` and `column` are where the token the
//   node was made at begins - an operator's, a keyword's, a name's - and
//   `start` to `end` are the bytes of the source the whole construct was read
//   from, its keyword, parentheses and brackets among them and the terminator
//   after it not, so a reader can point at exactly what a node is.
//     `above` is the node whose `a` it is, or NULL: the way back up a chain of
//   operators, whose first operands nest as deep as the chain is long.
struct dj_awk_node
{
    enum dj_awk_node_kind  kind;
    enum dj_awk_token_kind op;
    double                 number;
    char*                  text;
    size_t                 length;
    struct dj_regex*       regex;
    struct dj_awk_node*    a;
    struct dj_awk_node*    b;
    struct dj_awk_node*    c;
    struct dj_awk_node*    d;
    struct dj_awk_node**   list;
    size_t                 count;
    size_t                 capacity;
    size_t                 line;
    size_t                 column;
    size_t                 start;
    size_t                 end;
    struct dj_awk_node*    above;
};

// 1.2    Program
//------------------------------------------------------------------------------
// 1.2.1
// dj_awk_rule_kind
//   enum: which part of the main loop a rule belongs to.
enum dj_awk_rule_kind
{
    D_AWK_RULE_BEGIN = 0,
    D_AWK_RULE_END,
    D_AWK_RULE_MAIN
};

// 1.2.2
// dj_awk_rule
//   struct: one pattern and its action.  A NULL pattern matches every record;
//   a non-NULL `pattern_end` makes it a range, whose state lives in `active`.
//   `line` and `column` are where the rule begins, and `start` to `end` its
//   bytes in the source: from BEGIN, END or its pattern to its action's
//   closing brace, or to its pattern's end where it has no action.
struct dj_awk_rule
{
    enum dj_awk_rule_kind kind;
    struct dj_awk_node*   pattern;
    struct dj_awk_node*   pattern_end;
    struct dj_awk_node*   action;
    bool                  active;
    size_t                line;
    size_t                column;
    size_t                start;
    size_t                end;
};

// 1.2.3
// dj_awk_function
//   struct: one user-defined function.  Parameters past those supplied at the
//   call are awk's way of declaring locals.  `line`, `column`, `start` and
//   `end` place the definition, from `function` to its body's closing brace.
struct dj_awk_function
{
    char*               name;
    char**              params;
    size_t              param_count;
    struct dj_awk_node* body;
    size_t              line;
    size_t              column;
    size_t              start;
    size_t              end;
};

// 1.2.4
// dj_awk_program
//   struct: a parsed program.
struct dj_awk_program
{
    struct dj_awk_rule*     rules;
    size_t                  rule_count;
    size_t                  rule_capacity;
    struct dj_awk_function* functions;
    size_t                  function_count;
    size_t                  function_capacity;
};

// 1.3    Limits
//------------------------------------------------------------------------------
// 1.3.1
// D_AWK_STACK_BUDGET_DEFAULT
//   constant: how many bytes of stack a parse and an explanation may use, and a
// run where d_awk_interp_set_limits gives it no other number.  A count of
// levels cannot bound the stack on its own - a level of nesting costs from
// under 100 bytes of it to over 1 KB, and a call up to nearly 4 KB - so each
// measures its own use against this.  It leaves headroom under the platform's
// default main-thread stack: 1 MB on Windows, 8 MB on the others.
#if defined(_WIN32)
    #define D_AWK_STACK_BUDGET_DEFAULT 786432u
#else
    #define D_AWK_STACK_BUDGET_DEFAULT 6291456u
#endif


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Parsing
//------------------------------------------------------------------------------
/**
 * @brief Parses a complete awk program.
 *
 * @note A program that nests deeper than D_AWK_STACK_BUDGET_DEFAULT allows is
 *       refused, "nested too deep"; a thread whose stack is smaller than that
 *       is not seen.
 *
 * @param[in] _source  the program text.
 * @param[in] _length  its length in bytes.
 * @param[in] _origin  the name used in diagnostics; may be NULL.
 * @return The program, or NULL on failure, with the diagnostic in
 *         d_awk_parse_error.
 */
struct dj_awk_program*
d_awk_parse(
    const char* _source,
    size_t      _length,
    const char* _origin
);

/**
 * @brief Releases a parsed program.
 *
 * @param[in,out] _program  the program to release; may be NULL.
 */
void
d_awk_program_free(
    struct dj_awk_program* _program
);

// 2.2    Diagnostics
//------------------------------------------------------------------------------
// the diagnostic of the last parse on the calling thread that failed, or
// NULL after one that succeeded: each thread its own, so two may parse at
// once.
/**
 * @brief The diagnostic from the most recent failed parse on the calling
 *        thread.
 *
 * @return The diagnostic, or NULL when the last parse succeeded.
 */
const char*
d_awk_parse_error(void);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_TOOLS_DAWK_DPARSE_H
