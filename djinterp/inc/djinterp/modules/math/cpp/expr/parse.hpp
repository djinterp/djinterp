/*******************************************************************************
* djinterp [math]                                                      parse.hpp
*
* The parser layer: math text to a term, by expression core v2's parser over
* the language's table; the second half of the second layer (S190).
*   WHAT IT READS: numbers, names and the arithmetic; calls with argument
* lists, f(a, b); vector and matrix literals, [1, 2, 3] and [1, 2; 3, 4];
* indexing, v[i] and A[i, j]; a unary minus told from a binary one by where
* it stands; the factorial and the transpose; relations, their chains and
* logic; piecewise; and the surface syntax's options. A name before an open
* round bracket is a call, a name the standard constant table has is a
* constant, and any other name is a variable.
*   HOW IT PARSES. The tokens (token.hpp) are each given a class of core v2's:
* a number, a name, each symbol, bracket and separator, and the words mod,
* and, or and not, each a class of its own; a token no class fits is
* unexpected, where the first such stands. The brackets and the bars are then
* matched over the tokens, each close closing the innermost open of its
* kind, a bar closing where an operand ends before it and a bar is the
* innermost open. Core v2's parser (parse/cpp/expr/) then reads the tokens in
* one pass over its two stacks, by the language's table (section 2): each
* class has a role in operand position and one in operator position, so that
* a - with no operand before it is the unary minus and one after an operand
* the binary; a ( after a name is a call, a mixfix operator that takes its
* arguments in the same pass, and elsewhere a group; a [ after an operand is
* indexing, and elsewhere a literal; a | where a bar is the innermost open is
* its close, and elsewhere opens a pair. Nothing in the parse recurses, and a
* term's nesting is bounded by memory alone, as core v2's depth guard is set
* unbounded: what folds a term bounds it, as before (S250). Core v2's term,
* an arena of nodes, is then made the language's expr_term, each node once.
*   THE TABLE. The operators are operator.hpp's, at its precedences: or, and,
* not, the relations, + and -, * / and mod, the unary - and +, the transpose,
* ^, the factorial, and calls and indexing above them all, so that sin(x) ^ 2
* is (sin(x)) ^ 2, 2 ^ 3! is 2 ^ 6, -v[1] is -(v[1]), x'[1] is (x')[1], A' ^ 2
* is (A') ^ 2 and A ^ 2' is (A ^ 2)', as MATLAB reads both (S252). With the
* syntax's implied multiplication on, two operands side by side are their
* product, as tight as any *: 2x, 2(x + 1), (a)(b), x y, 2 pi, 2 sin(x),
* 1/2x as (1/2)x; never between two numbers, never at a name before its call's
* bracket, which a group's name, (f)(x), is not, and never at a word, which is
* an operator. A [ after an operand is indexing, and never an implied product
* (S243).
*   A CHAIN of relations, a < b <= c, is the conjunction of its links,
* a < b and b <= c, as in mathematics and in Python, each operand between two
* links one node in both (S214): a = b = c is a = b and b = c, and a < b > c
* is a < b and b > c. A bracketed relation is a group, one operand and no
* link: (a < b) = c compares the boolean a < b with c (S215).
*   A GROUP, (a + b), is the term a + b; |x| is the call abs(x); [a, b, c]
* is the term vector of its elements, [a, b; c, d] the term matrix of its
* rows, each the term row of its elements, and [] the term vector of no
* element (S260); v[i] is the term index(v, i), its indices counted from 1
* when it folds (evaluate.hpp, S249). A literal's elements are any terms, a
* number or a matrix each, [A, b] and [A; B] among them (S261), and its rows
* of numbers alone have as many elements each, its first row's number; rows
* that may hold a matrix, of a variable, a constant or a literal, have their
* shapes only as values.
*   A CALL THAT BINDS A VARIABLE, sum(f, k, a, b), product, series(f, k, a),
* limit(f, x, a), taylor(f, x, a, n) or integral(f, x, a, b), is read as any
* call is, its second argument the variable; limit's fourth, left, right or
* both, is a word there, and names a variable elsewhere (binder.hpp).
*   PIECEWISE is read in the vocabulary of math/function/function.hpp:
* piecewise(when(c1, v1), when(c2, v2), otherwise(d)) is the call
* piecewise(c1, v1, c2, v2, d), each branch's arguments put in its place
* (S216), which render.hpp writes back in its branches. A when or an
* otherwise stands only as a whole argument of piecewise, and an otherwise
* only as its last.
*   ERRORS are expr_errors, each at its place in the text, as the language
* always found them. A token no class fits, the first; then a bracket or a bar
* unmatched, the first met: one that closes nothing, unbalanced at it; one
* that closes while another is open, the innermost open never closed; else
* the innermost never closed at the end. Then the one further left of core
* v2's first error and the language's checks', the checks' where two stand at
* one place: a token out of place, unexpected, a comma outside a call's
* brackets, a literal's and an index's, a semicolon outside a literal's, and
* a ' where no operand ends before it among them; the text ending, a bracket
* closing, a comma or a semicolon, where an operand must stand, a missing
* operand, an empty element [1, ] and an empty index x[] among them; an index
* of three indices or more with no other error in it, a wrong arity at its
* [; a matrix literal's row of numbers alone of more or fewer elements than
* its first, also of numbers alone, with no other error before it in the
* literal, a bad shape, at the semicolon or the bracket that ends the row; a
* when or an otherwise anywhere but as a whole argument of piecewise,
* unexpected at its name; and, of piecewise's arguments with no error in
* them, one that is no branch, unexpected, an otherwise before the last,
* unexpected, and a branch of a number of arguments it does not take, a wrong
* arity, each at its first token. A call that binds a variable is checked
* once its term is made: a second argument that is no variable, or a side of
* limit that is none, is bad_binding, at the argument. The language's checks
* read the tokens and
* their brackets, as core v2's recovery from an error leaves them, so that no
* check is made of a term core v2 built of tokens it passed over.
*   DECLARATIONS follow the term, each after a semicolon in no bracket, as
* the owner ruled for S661: a variable's name, or several parted by commas,
* a colon, and its domain's word, complex, real, positive, integer,
* quaternion or matrix, a matrix's shape after it where known:
* sqrt(x ^ 2); x, y: real; A: matrix(2, 2). expr_parse_declared reads the
* term as expr_parse reads a text of it alone, then the declarations, into
* the expr_declarations of domain.hpp. A domain's word is read only after a
* colon, so that none is kept from naming a variable or a function; a
* word's name or a constant's is no variable to declare. The term's errors
* come first, then the declarations', each at its token. expr_parse reads a
* term alone, as before: a semicolon in no bracket is unexpected at it,
* after any error of the term before it.
*   PLACES. As the owner's rulings of 2026.12.21 asked, an expr_syntax's
* declarations choose the places a text may declare in, after its term
* alone by default, several at once (S691): after a semicolon, as above;
* after its word in no bracket, x ^ 2 where x: real, the word then naming no
* variable (S692); before its term, each before a semicolon in no bracket,
* x: real; x ^ 2, a part that holds a colon in no bracket being a
* declaration; and at a variable's place, a bracket's whole item,
* (x: real) ^ 2 or sin(x: real), cut to its name before the term is parsed.
* Their errors come in the text's order: the declarations before the term;
* then those at its variables' places, which are read with its tokens, as a
* token no class fits is found before the term's errors; then the term's;
* then those after it (S695). Its redeclaration says what a name declared twice
* does, across them all, in the text's order: refused, "'x' is declared
* twice", by default; its last or its first kept; or kept where both say the
* same, else refused, "'x' is declared twice, as real and as integer"
* (S693). expr_parse finds a declaration at any of the syntax's places
* unexpected at its first mark, a colon, the word or a semicolon.
*   STEPS. Step 14 (2b) filled expr_parse for numbers, names and the
* arithmetic, step 15 (2c) for calls, constants, the factorial and the bars,
* step 16 (2d) for relations, logic, chains and piecewise, step 19 (3a) for
* the literals, step 20 (3b) for indexing and the transpose, and step 21
* (3c) for the empty literal and blocks; step 25 (4a) moved it onto core v2:
* no token answers expr_status::not_yet. The names mod, and, or and not are
* operators: none of the four names a variable. Step 25's fourth part added
* the declarations after the term, and chunk 98 their other places; step 27
* (4c), its second part, the check of what a call binds.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp: math::parse and math::try_parse call it.
* expr_parse(text) gives a term or the error at its character;
* expr_parse_declared(text) a term and the declarations after it. A program that
* parses links expression core v2's C units, parse/c/expr/'s six with
* parse/c/diagnostic.c and parse/c/storage.c; the math tests' script builds
* and links them (scripts/ci/check_math_tests.sh).
*
* OPTIONS
* -------
*   An expr_syntax chooses implied multiplication and absolute bars, each off
* by default; the places a text may declare in, after its term by default;
* the word before the declarations after it, "where" by default; and what a
* name declared twice does, refused by default.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. With D_CFG_MATH_EXPR_COMPILED 1
* (cfg_expr.h) sections 2 to 4 are the language's own source's alone.
* cfg_expr.h's D_CFG_MATH_EXPR_DECLARE_* and D_CFG_MATH_EXPR_REDECLARE give the
* declarations' options their defaults (expr_common_options.hpp). Core v2's
* knobs leave it as it is: it sets the depth guard unbounded and the errors to
* the first, whatever D_CFG_PARSE_EXPR_MAX_DEPTH and _MAX_ERRORS choose. It
* compiles from C++11, as the run-time language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/parse.hpp
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ENTRIES
    -----------
    1.  expr_parse_tokens
    2.  expr_parse
    3.  expr_declared_term
    4.  expr_parse_declared
2.  THE LANGUAGE
    ------------
    1.  Classes and operators
         1.  expr_class_*
         2.  expr_core_op_*
         3.  expr_core_id
    2.  The table
         1.  expr_two_numbers
         2.  expr_define_operators
         3.  expr_define_groups
         4.  expr_language
3.  PARSING
    -------
    1.  The tokens
         1.  expr_class_of
         2.  expr_core_tokens
         3.  expr_match_brackets
    2.  What core v2 reports
         1.  expr_record
         2.  expr_keep_record
    3.  The language's checks
         1.  expr_reading
         2.  Branches
         3.  Indices and shapes
    4.  The term
         1.  expr_arena
         2.  expr_term_of
    5.  The error
         1.  expr_bad_binding
         2.  Messages
         3.  expr_first_error
    6.  The parse
         1.  expr_parse_core
    7.  The declarations
         1.  expr_mark_reader
         2.  expr_declaration_shape
         3.  expr_text_parts
         4.  expr_text_parts_of
         5.  expr_cut_marks
         6.  expr_parse_text
4.  THE ENTRIES, DEFINED
    --------------------
    1.  expr_parse_tokens
    2.  expr_parse
    3.  expr_parse_declared
*/

#ifndef DJINTERP_MATH_EXPR_PARSE_HPP
#define DJINTERP_MATH_EXPR_PARSE_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp" // framework root

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../config/cpp/expr/cfg_expr.h"  // D_MATH_EXPR_FN,
                                             // D_INTERNAL_MATH_EXPR_DEFINED
#include "../math_common.hpp"                // NS_MATH
#include "./domain.hpp"                      // expr_declarations
#include "./expr_common.hpp"                 // expr_result, expr_syntax
#include "./term.hpp"                        // expr_term
#include "./token.hpp"                       // expr_token, expr_tokenize


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE ENTRIES
//==============================================================================

// 1.1
// expr_parse_tokens
/**
 * @brief Tokens to a term.
 *
 * @param[in] _tokens  the tokens, as expr_tokenize cuts them; an end token
 *                     ends them.
 * @param[in] _syntax  the surface syntax's options.
 * @return the term all the tokens mean; or the error unexpected_token,
 *         missing_operand, unbalanced, wrong_arity or bad_shape, at the
 *         offset of its token, the end being past the last token's text.
 */
D_NODISCARD D_MATH_EXPR_FN expr_result<expr_term>
expr_parse_tokens(
    const std::vector<expr_token>& _tokens,
    const expr_syntax&             _syntax = expr_syntax()
);

// 1.2
// expr_parse
/**
 * @brief Math text to a term.
 *
 * @param[in] _text    the text.
 * @param[in] _syntax  the surface syntax's options.
 * @return the term the whole text means, each number a literal of its text;
 *         or the error bad_character, unexpected_token, missing_operand,
 *         unbalanced, wrong_arity or bad_shape, at its place in _text, the
 *         end being _text's length. A declaration at any of _syntax's
 *         places (expr_parse_declared's) is unexpected at its first mark,
 *         after any error of the term: a semicolon in no bracket after the
 *         term, the word, or a colon before the term or at a variable's
 *         place.
 */
D_NODISCARD D_MATH_EXPR_FN expr_result<expr_term>
expr_parse(
    const std::string& _text,
    const expr_syntax& _syntax = expr_syntax()
);

// 1.3
// expr_declared_term
//   struct: a term, and the declarations its text gives after it: the
// domains of its variables, as declare gives them (domain.hpp).
struct expr_declared_term
{
    expr_term         term;
    expr_declarations declarations;

    // no term, and no declaration.
    expr_declared_term()
        : term(),
          declarations()
    {}

    // _term, its variables of the domains _declarations gives.
    expr_declared_term(
        const expr_term&         _term,
        const expr_declarations& _declarations
    )
        : term(_term),
          declarations(_declarations)
    {}
};

// 1.4
// expr_parse_declared
/**
 * @brief Math text to a term, and the declarations of its variables'
 *        domains written after it.
 *
 * A declaration is one variable's name, or several parted by commas, a
 * colon, and its domain: complex, real, positive, integer, quaternion or
 * matrix, and of a matrix its shape where known, matrix(rows, columns). By
 * default the declarations follow the term, each after a semicolon in no
 * bracket: "sqrt(x ^ 2) + A[1, 1]; x, y: real; A: matrix(2, 2)". _syntax's
 * declarations may add or take the other places: after its word,
 * "x ^ 2 where x: real"; before the term, "x: real; x ^ 2"; and at a
 * variable's place, "sin(x: real)".
 *
 * @param[in] _text    the text.
 * @param[in] _syntax  the surface syntax's options.
 * @return the term, as expr_parse reads a text of it alone, an operand
 *         missing before the semicolon or the word that ends it missing
 *         before that; and the declarations at every place, in the text's
 *         order, a name declared twice as _syntax's redeclaration says;
 *         none where none is. Or the first error, in the text's order (the
 *         declarations before the term; those at its variables' places;
 *         the term's; those after it): unexpected_token, for a token out of
 *         place, a word's or a constant's name, a name declared twice where
 *         that is refused, or a semicolon no place reads; missing_operand
 *         where a declaration ends early, at the end or before what ends
 *         it; unknown_name for a domain the language has not; bad_shape
 *         for a matrix's rows or columns not a whole number from 1. Each is
 *         at its place in _text.
 */
D_NODISCARD D_MATH_EXPR_FN expr_result<expr_declared_term>
expr_parse_declared(
    const std::string& _text,
    const expr_syntax& _syntax = expr_syntax()
);

NS_END  // math
NS_END  // djinterp

#if D_INTERNAL_MATH_EXPR_DEFINED

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../../../cpp/container/container_failure.hpp"
                                                     // container_fail_alloc
#include "../../c/number/literal.h"                  // literal_to_value
#include "../../../parse/c/diagnostic.h"             // the sink, its hook
#include "../../../parse/cpp/expr/parse.hpp"         // parse, DOptions
#include "../../../parse/cpp/expr/signature.hpp"     // DSignature, DMixfix
#include "../value.hpp"                              // value
#include "./binder.hpp"                              // expr_binding_of
#include "./function_table.hpp"                      // the constants
#include "./memory_reserve.hpp"                      // expr_memory_reserve
#include "./operator.hpp"                            // expr_op_kind

NS_DJINTERP
NS_MATH


//==============================================================================
// 2.  THE LANGUAGE
//==============================================================================

// 2.1    Classes and operators
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_class_*
    //   constants: the classes of the tokens core v2 reads: a number, a
    // name, each symbol, bracket and separator, the bar, and the four words.
    // 0 is core v2's, the end of the text.
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_number       = 1u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_name         = 2u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_plus         = 3u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_minus        = 4u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_star         = 5u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_slash        = 6u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_caret        = 7u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_bang         = 8u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_quote        = 9u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_eq           = 10u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_ne           = 11u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_lt           = 12u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_le           = 13u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_gt           = 14u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_ge           = 15u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_open_round   = 16u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_close_round  = 17u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_open_square  = 18u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_close_square = 19u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_comma        = 20u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_semicolon    = 21u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_bar          = 22u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_mod          = 23u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_and          = 24u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_or           = 25u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_class_not          = 26u;

    // 2.1.2
    // expr_core_op_*
    //   constants: the two operators of core v2's table that are no kind of
    // the term's: a group, (a), which makes no node of its own, and a pair
    // of bars, |x|, the call abs(x). Every other operator's id is its kind's
    // number (expr_core_id).
    D_CONSTEXPR_VAR re_std::uint32_t expr_core_op_group = 25u;
    D_CONSTEXPR_VAR re_std::uint32_t expr_core_op_abs   = 26u;

    // 2.1.3
    // expr_core_id
    //   function: the id of a kind's operator in core v2's table, its number.
    D_CONSTEXPR_INLINE re_std::uint32_t
    expr_core_id(
        expr_op_kind _kind
    )
    {
        return static_cast<re_std::uint32_t>(_kind);
    }

NS_END  // internal

// 2.2    The table
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    // expr_two_numbers
    //   function: implied multiplication's hook: two operands side by side
    // are their product but where the one before is a number, a leaf not
    // in brackets, and the token after one too (S196).
    inline bool
    expr_two_numbers(
        void*                        _ctx,
        const ::dj_parse_expr_term*  _term,
        re_std::uint32_t             _left,
        const ::dj_parse_expr_token* _token
    )
    {
        const ::dj_parse_expr_node& left = _term->nodes[_left];

        static_cast<void>(_ctx);

        return !( (left.kind == D_PARSE_EXPR_NODE_LEAF)             &&
                  (left.op == expr_class_number)                    &&
                  ((left.flags & D_PARSE_EXPR_NODE_GROUPED) == 0u)  &&
                  (_token->cls == expr_class_number) );
    }

    // 2.2.2
    // expr_define_operators
    //   function: the atoms, and the prefix, infix and postfix operators,
    // each with the token that begins it: operator.hpp's, at its
    // precedences; the relations a chain joined by and (S214); the words
    // spelled as words.
    inline void
    expr_define_operators(
        ::djinterp::parse::expr::DSignature& _table
    )
    {
        static const re_std::uint32_t    relation[6] =
        {
            expr_core_id(expr_op_kind::eq), expr_core_id(expr_op_kind::ne),
            expr_core_id(expr_op_kind::lt), expr_core_id(expr_op_kind::le),
            expr_core_id(expr_op_kind::gt), expr_core_id(expr_op_kind::ge)
        };
        static const re_std::uint32_t    spelled[6] =
        {
            expr_class_eq, expr_class_ne, expr_class_lt, expr_class_le,
            expr_class_gt, expr_class_ge
        };
        static const char* const         spelling[6] =
        {
            "=", "!=", "<", "<=", ">", ">="
        };
        const re_std::uint8_t            left  = D_PARSE_EXPR_ASSOC_LEFT;
        const re_std::uint8_t            right = D_PARSE_EXPR_ASSOC_RIGHT;
        const re_std::uint16_t           word  = D_PARSE_EXPR_OP_WORD;
        const re_std::uint8_t            on    = D_PARSE_EXPR_OPERATOR;
        const re_std::uint8_t            at    = D_PARSE_EXPR_OPERAND;

        _table.atom(expr_class_number)
              .atom(expr_class_name, D_PARSE_EXPR_ROLE_CALLABLE)
              .prefix(expr_core_id(expr_op_kind::neg), expr_precedence_unary,
                      "-")
              .prefix(expr_core_id(expr_op_kind::pos), expr_precedence_unary,
                      "+")
              .prefix(expr_core_id(expr_op_kind::logical_not),
                      expr_precedence_not, "not", word)
              .infix(expr_core_id(expr_op_kind::add),
                     expr_precedence_additive, left, "+")
              .infix(expr_core_id(expr_op_kind::sub),
                     expr_precedence_additive, left, "-")
              .infix(expr_core_id(expr_op_kind::mul),
                     expr_precedence_multiplicative, left, "*")
              .infix(expr_core_id(expr_op_kind::div),
                     expr_precedence_multiplicative, left, "/")
              .infix(expr_core_id(expr_op_kind::mod),
                     expr_precedence_multiplicative, left, "mod", word)
              .infix(expr_core_id(expr_op_kind::pow), expr_precedence_power,
                     right, "^")
              .infix(expr_core_id(expr_op_kind::logical_and),
                     expr_precedence_and, left, "and", word)
              .infix(expr_core_id(expr_op_kind::logical_or),
                     expr_precedence_or, left, "or", word)
              .postfix(expr_core_id(expr_op_kind::transpose),
                       expr_precedence_transpose, "'")
              .postfix(expr_core_id(expr_op_kind::factorial),
                       expr_precedence_postfix, "!");

        // the relations: a chain, joined by and
        for (std::size_t i = 0; i < 6; ++i)
        {
            _table.chain(relation[i],
                         expr_precedence_relation,
                         expr_core_id(expr_op_kind::logical_and),
                         spelling[i])
                  .token(spelled[i], on, relation[i]);
        }

        _table.token(expr_class_minus, at,
                     expr_core_id(expr_op_kind::neg))
              .token(expr_class_plus, at, expr_core_id(expr_op_kind::pos))
              .token(expr_class_not, at,
                     expr_core_id(expr_op_kind::logical_not))
              .token(expr_class_minus, on, expr_core_id(expr_op_kind::sub))
              .token(expr_class_plus, on, expr_core_id(expr_op_kind::add))
              .token(expr_class_star, on, expr_core_id(expr_op_kind::mul))
              .token(expr_class_slash, on, expr_core_id(expr_op_kind::div))
              .token(expr_class_mod, on, expr_core_id(expr_op_kind::mod))
              .token(expr_class_caret, on, expr_core_id(expr_op_kind::pow))
              .token(expr_class_and, on,
                     expr_core_id(expr_op_kind::logical_and))
              .token(expr_class_or, on,
                     expr_core_id(expr_op_kind::logical_or))
              .token(expr_class_quote, on,
                     expr_core_id(expr_op_kind::transpose))
              .token(expr_class_bang, on,
                     expr_core_id(expr_op_kind::factorial));

        return;
    }

    // 2.2.3
    // expr_define_groups
    //   function: the mixfix operators, each with the bracket that begins
    // it: a group, ( in operand position, transparent; a call, ( in operator
    // position after a name, a list of any number of arguments; indexing,
    // [ in operator position, a list of one index or more, which the
    // language's check holds to two; a literal, [ in operand position, a
    // list of any number of elements in rows parted by semicolons; and,
    // where _bars, a pair of bars, | in operand position. A call and
    // indexing stand at the index's precedence, above every other operator.
    inline void
    expr_define_groups(
        ::djinterp::parse::expr::DSignature& _table,
        bool                                 _bars
    )
    {
        typedef ::djinterp::parse::expr::DMixfix mixfix;

        const re_std::uint8_t on = D_PARSE_EXPR_OPERATOR;
        const re_std::uint8_t at = D_PARSE_EXPR_OPERAND;

        _table.mixfix(expr_core_op_group,
                      0,
                      mixfix().bracket(expr_class_open_round, "(",
                                       expr_class_close_round, ")"),
                      0u,
                      D_PARSE_EXPR_OP_TRANSPARENT)
              .mixfix(expr_core_id(expr_op_kind::call),
                      expr_precedence_index,
                      mixfix().bracket(expr_class_open_round, "(",
                                       expr_class_close_round, ")", 1u)
                              .list(expr_class_comma, ","),
                      D_PARSE_EXPR_ASSOC_LEFT)
              .mixfix(expr_core_id(expr_op_kind::index),
                      expr_precedence_index,
                      mixfix().bracket(expr_class_open_square, "[",
                                       expr_class_close_square, "]", 1u)
                              .list(expr_class_comma, ",", 1u),
                      D_PARSE_EXPR_ASSOC_LEFT)
              .mixfix(expr_core_id(expr_op_kind::vector),
                      0,
                      mixfix().bracket(expr_class_open_square, "[",
                                       expr_class_close_square, "]")
                              .list(expr_class_comma, ",")
                              .rows(expr_class_semicolon, ";",
                                    expr_core_id(expr_op_kind::row),
                                    expr_core_id(expr_op_kind::matrix)))
              .prefix(expr_core_id(expr_op_kind::row), 0, "row")
              .prefix(expr_core_id(expr_op_kind::matrix), 0, "matrix")
              .token(expr_class_open_round, at, expr_core_op_group)
              .token(expr_class_open_round, on,
                     expr_core_id(expr_op_kind::call),
                     D_PARSE_EXPR_ROLE_CALLEE)
              .token(expr_class_open_square, at,
                     expr_core_id(expr_op_kind::vector))
              .token(expr_class_open_square, on,
                     expr_core_id(expr_op_kind::index));

        // the bars, where the syntax has them
        if (_bars)
        {
            _table.mixfix(expr_core_op_abs,
                          0,
                          mixfix().bracket(expr_class_bar, "|",
                                           expr_class_bar, "|"))
                  .token(expr_class_bar, at, expr_core_op_abs);
        }

        return;
    }

    // 2.2.4
    // expr_build_language, expr_language
    //   functions: the language's table for a syntax, sealed: its operators,
    // its groups, and implied multiplication where the syntax asks for it;
    // each of the four built once, and read-only after.
    inline ::djinterp::parse::expr::DSignature
    expr_build_language(
        bool _implied,
        bool _bars
    )
    {
        ::djinterp::parse::expr::DSignature table;

        expr_define_operators(table);
        expr_define_groups(table, _bars);

        // implied multiplication: * as tight as any
        if (_implied)
        {
            table.juxtapose(expr_core_id(expr_op_kind::mul),
                            &expr_two_numbers);
        }

        static_cast<void>(table.seal());

        return table;
    }

    inline const ::djinterp::parse::expr::DSignature&
    expr_language(
        const expr_syntax& _syntax
    )
    {
        static const ::djinterp::parse::expr::DSignature plain =
            expr_build_language(false, false);
        static const ::djinterp::parse::expr::DSignature implied =
            expr_build_language(true, false);
        static const ::djinterp::parse::expr::DSignature bars =
            expr_build_language(false, true);
        static const ::djinterp::parse::expr::DSignature both =
            expr_build_language(true, true);

        return ( (_syntax.implied_multiplication)
                     ? ( (_syntax.absolute_bars) ? both : implied )
                     : ( (_syntax.absolute_bars) ? bars : plain ) );
    }

NS_END  // internal


//==============================================================================
// 3.  PARSING
//==============================================================================

// 3.1    The tokens
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.1.1
    // expr_class_of_symbol, expr_class_of
    //   functions: a token's class, or 0 where none fits it: a number whose
    // text is one unsigned decimal number; a name, or the word it spells,
    // mod, and, or or not; a symbol, + - * / ^ ! ' = != < <= > >=, and | where
    // the syntax's bars are on; a round or a square bracket of its kind; a
    // comma; a semicolon.
    inline re_std::uint32_t
    expr_class_of_symbol(
        const std::string& _text,
        bool               _bars
    )
    {
        static const char* const       symbol[13] =
        {
            "+", "-", "*", "/", "^", "!", "'", "=", "!=", "<", "<=", ">", ">="
        };
        static const re_std::uint32_t  cls[13] =
        {
            expr_class_plus, expr_class_minus, expr_class_star,
            expr_class_slash, expr_class_caret, expr_class_bang,
            expr_class_quote, expr_class_eq, expr_class_ne, expr_class_lt,
            expr_class_le, expr_class_gt, expr_class_ge
        };

        // each symbol of the language's
        for (std::size_t i = 0; i < 13; ++i)
        {
            if (_text == symbol[i])
            {
                return cls[i];
            }
        }

        return ( ( (_bars) &&
                   (_text == "|") ) ? expr_class_bar : 0u );
    }

    inline re_std::uint32_t
    expr_class_of(
        const expr_token&  _token,
        const expr_syntax& _syntax
    )
    {
        // by kind
        switch (_token.kind)
        {
            case expr_token_kind::number:
                return ( expr_unsigned_decimal(_token.text)
                             ? expr_class_number : 0u );

            case expr_token_kind::name:
                return ( (_token.text == "mod") ? expr_class_mod
                       : (_token.text == "and") ? expr_class_and
                       : (_token.text == "or")  ? expr_class_or
                       : (_token.text == "not") ? expr_class_not
                                                : expr_class_name );

            case expr_token_kind::symbol:
                return expr_class_of_symbol(_token.text,
                                            _syntax.absolute_bars);

            case expr_token_kind::open:
                return ( (_token.text == "(") ? expr_class_open_round
                       : (_token.text == "[") ? expr_class_open_square
                                              : 0u );

            case expr_token_kind::close:
                return ( (_token.text == ")") ? expr_class_close_round
                       : (_token.text == "]") ? expr_class_close_square
                                              : 0u );

            case expr_token_kind::comma:
                return expr_class_comma;

            case expr_token_kind::semicolon:
                return expr_class_semicolon;

            default:
                break;
        }

        return 0u;
    }

    // expr_parse_unexpected
    //   function: the error for a token out of place, at its offset.
    inline expr_error
    expr_parse_unexpected(
        const std::string& _text,
        std::size_t        _at
    )
    {
        return expr_error(expr_status::unexpected_token,
                          _at,
                          "unexpected '" + _text + "'");
    }

    // 3.1.2
    // expr_core_tokens
    //   function: the tokens as core v2 reads them, into _out, up to an end
    // token, each its class, its offset and length, and its index among
    // _tokens as its value; true, or false with _error the first token no
    // class fits, or a token after an end token, unexpected.
    inline bool
    expr_core_tokens(
        const std::vector<expr_token>&        _tokens,
        const expr_syntax&                    _syntax,
        std::vector< ::dj_parse_expr_token >& _out,
        expr_error&                           _error
    )
    {
        std::size_t end = 0;

        // left to right, to an end token
        for (std::size_t i = 0; i < _tokens.size(); ++i)
        {
            const expr_token& token = _tokens[i];

            // an end token: the last, or before an unexpected one
            if (token.kind == expr_token_kind::end)
            {
                if (i + 1 < _tokens.size())
                {
                    _error = expr_parse_unexpected(_tokens[i + 1].text,
                                                   _tokens[i + 1].offset);

                    return false;
                }

                break;
            }

            ::dj_parse_expr_token core;

            core.cls    = expr_class_of(token, _syntax);
            core.flags  = ( (token.offset > end)
                                ? D_PARSE_EXPR_TOKEN_SPACE_BEFORE : 0u );
            core.offset = static_cast<re_std::uint32_t>(token.offset);
            core.length = static_cast<re_std::uint32_t>(token.text.size());
            core.value  = static_cast<re_std::uint32_t>(i);

            // a token no class fits
            if (core.cls == 0u)
            {
                _error = expr_parse_unexpected(token.text,
                                               token.offset);

                return false;
            }

            _out.push_back(core);
            end = token.offset + token.text.size();

            if (expr_memory_reserve::is_short())
            {
                _error = expr_no_memory();

                return false;
            }
        }

        return true;
    }

    // 3.1.3
    // expr_match_brackets
    //   what the brackets are, matched over the tokens before the parse.

    // expr_open_role
    //   enum: what an open bracket begins: a group, a call, indexing, a
    // literal, or a pair of bars; none for any other token.
    enum class expr_open_role
    {
        none    = 0,
        group   = 1,
        call    = 2,
        index   = 3,
        literal = 4,
        bars    = 5
    };

    // expr_structure
    //   struct: the brackets as the tokens give them, matched before the
    // parse, by each token's index: each bracket's and bar's partner, or
    // none; each open's role; the innermost open each token stands in, or
    // none; and each comma or semicolon that parts no list, standing in no
    // call's, index's or literal's brackets of its own (a semicolon parts
    // only a literal's).
    struct expr_structure
    {
        std::vector<std::size_t>    partner;
        std::vector<expr_open_role> role;
        std::vector<std::size_t>    enclosing;
        std::vector<bool>           stray;
    };

    // expr_no_partner
    //   constant: the partner, or the open, of a token that has none.
    D_CONSTEXPR_VAR std::size_t expr_no_partner = static_cast<std::size_t>(-1);

    // expr_is_stray
    //   function: whether a comma or a semicolon, of class _cls, parts no
    // list where _open, the innermost open's role, stands, or none does.
    inline bool
    expr_is_stray(
        re_std::uint32_t                   _cls,
        const std::vector<expr_open_role>& _open
    )
    {
        return ( (_open.empty())                                ||
                 ( (_cls == expr_class_semicolon) &&
                   (_open.back() != expr_open_role::literal) )  ||
                 ( (_cls == expr_class_comma) &&
                   ( (_open.back() == expr_open_role::group) ||
                     (_open.back() == expr_open_role::bars) ) ) );
    }

    // expr_match_brackets
    //   function: the tokens' brackets and bars matched, each close closing
    // the innermost open of its kind, into _structure; true, or false with
    // _error, unbalanced, at the first close that opens nothing, or at the
    // innermost open never closed: one open where a close of another kind
    // comes, or at the end. A bar closes where an operand ends before it and
    // a bar is the innermost open, and opens anywhere else; an operand ends
    // at a number, at a name but a call's function, at a close, and at the
    // factorial and the transpose; a ( after a name is a call's, and a [
    // after an operand's end indexing. Core v2 matches its brackets in its
    // own pass, but where it has passed over a token out of place, a bracket
    // that token opened is to it a close that opens nothing: so the brackets
    // are matched first, as the language always ordered them.
    inline bool
    expr_match_brackets(
        const std::vector<expr_token>&              _tokens,
        const std::vector< ::dj_parse_expr_token >& _core,
        expr_structure&                             _structure,
        expr_error&                                 _error
    )
    {
        std::vector<std::size_t>    open;
        std::vector<expr_open_role> role;
        std::vector<bool>           bars;
        bool                        ends = false;

        _structure.partner.assign(_core.size(), expr_no_partner);
        _structure.role.assign(_core.size(), expr_open_role::none);
        _structure.enclosing.assign(_core.size(), expr_no_partner);
        _structure.stray.assign(_core.size(), false);

        // left to right, each open held until closed
        for (std::size_t i = 0; i < _core.size(); ++i)
        {
            const re_std::uint32_t cls  = _core[i].cls;
            const bool             shut =
                ( (cls == expr_class_close_round)   ||
                  (cls == expr_class_close_square)  ||
                  ( (cls == expr_class_bar)  &&
                    (ends)                   &&
                    (!bars.empty())          &&
                    (bars.back()) ) );
            const bool             call =
                ( (i > 0) &&
                  (_core[i - 1].cls == expr_class_name) );

            if (expr_memory_reserve::is_short())
            {
                _error = expr_no_memory();

                return false;
            }

            _structure.enclosing[i] = ( open.empty() ? expr_no_partner
                                                     : open.back() );
            _structure.stray[i]     = ( ( (cls == expr_class_comma) ||
                                          (cls == expr_class_semicolon) )  &&
                                        (expr_is_stray(cls, role)) );

            // an open: round, square, or a bar that does not close
            if ( (cls == expr_class_open_round)   ||
                 (cls == expr_class_open_square)  ||
                 ( (cls == expr_class_bar) &&
                   (!shut) ) )
            {
                open.push_back(i);
                role.push_back( (cls == expr_class_bar)
                                    ? expr_open_role::bars
                              : (cls == expr_class_open_round)
                                    ? ( call ? expr_open_role::call
                                             : expr_open_role::group )
                              : (ends) ? expr_open_role::index
                                       : expr_open_role::literal );
                bars.push_back(cls == expr_class_bar);
                _structure.role[i] = role.back();
                ends               = false;

                continue;
            }

            ends = ( (shut)                      ||
                     (cls == expr_class_number)  ||
                     (cls == expr_class_bang)    ||
                     (cls == expr_class_quote)   ||
                     ( (cls == expr_class_name) &&
                       (!( (i + 1 < _core.size()) &&
                           (_core[i + 1].cls ==
                                expr_class_open_round) )) ) );

            if (!shut)
            {
                continue;
            }

            // the roles' count of the open: a bar's close, or a bracket's
            // where no bar is the innermost
            if ( (cls == expr_class_bar) ||
                 ( (!bars.empty()) &&
                   (!bars.back()) ) )
            {
                bars.pop_back();
            }

            // a close with nothing to close
            if (open.empty())
            {
                _error = expr_error(expr_status::unbalanced,
                                    _core[i].offset,
                                    "'" + _tokens[_core[i].value].text +
                                        "' closes no bracket");

                return false;
            }

            const re_std::uint32_t opened = _core[open.back()].cls;

            // a close of another kind than the innermost open
            if ( (cls == expr_class_bar)
                     ? (opened != expr_class_bar)
                     : ( (cls == expr_class_close_round)
                             ? (opened != expr_class_open_round)
                             : (opened != expr_class_open_square) ) )
            {
                break;
            }

            _structure.partner[i]           = open.back();
            _structure.partner[open.back()] = i;
            open.pop_back();
            role.pop_back();
        }

        // an open never closed: the innermost
        if (!open.empty())
        {
            _error = expr_error(expr_status::unbalanced,
                                _core[open.back()].offset,
                                "'" + _tokens[_core[open.back()].value].text +
                                    "' is never closed");

            return false;
        }

        return true;
    }

NS_END  // internal

// 3.2    What core v2 reports
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.2.1
    // expr_record
    //   struct: one diagnostic of core v2's parse, as the sink's hook is
    // given it: its code, whether it continues the one before (a note),
    // whether it stands at the text's end, and its offset.
    struct expr_record
    {
        re_std::uint16_t code;
        bool             note;
        bool             at_end;
        std::size_t      offset;
    };

    // expr_records
    //   struct: what the hook keeps: each record, and whether keeping one
    // failed for want of memory, which no exception may cross core v2's C
    // frames to say.
    struct expr_records
    {
        std::vector<expr_record> kept;
        bool                     failed;

        expr_records()
            : kept(),
              failed(false)
        {}
    };

    // 3.2.2
    // expr_keep_record
    //   function: the sink's hook: each record core v2 reports, kept whether
    // or not the sink has room to store it.
    inline void
    expr_keep_record(
        void*                        _ctx,
        const ::dj_parse_diag_sink*  _sink,
        const ::dj_parse_diagnostic* _diagnostic
    )
    {
        expr_records* records = static_cast<expr_records*>(_ctx);
        expr_record   record;

        static_cast<void>(_sink);

        record.code   = _diagnostic->code;
        record.note   = ((_diagnostic->flags &
                          D_PARSE_DIAG_FLAG_CONTINUATION) != 0u);
        record.at_end = ((_diagnostic->flags &
                          D_PARSE_DIAG_FLAG_INCOMPLETE) != 0u);
        record.offset = static_cast<std::size_t>(_diagnostic->span.offset);

        // kept, or the failure noted
        D_TRY
        {
            records->kept.push_back(record);
        }
        D_CATCH_ALL
        {
            records->failed = true;
        }

        return;
    }

NS_END  // internal

// 3.3    The language's checks
//------------------------------------------------------------------------------
// What core v2's table cannot say: piecewise's branches, indexing's arity,
// and a literal's rows' shapes, each a check over the tokens and their
// brackets' structure (expr_match_brackets), which core v2's recovery from
// an error leaves as they are, so that each check's error is found where
// the language always found it, and is weighed with core v2's alike: a
// branch's place at its open, and the rest as its brackets close, inner
// brackets first, each where no error stands in its text before it. Each
// error is kept in the order found.
NS_INTERNAL

    // 3.3.1
    // expr_reading
    //   struct: the tokens as the checks read them, the language's and core
    // v2's, with their structure; and the errors so far, core v2's places
    // and the checks' own.
    struct expr_reading
    {
        const std::vector<expr_token>&              tokens;
        const std::vector< ::dj_parse_expr_token >& core;
        const expr_structure&                       structure;
        const std::vector<expr_record>&             records;
        std::vector<expr_error>&                    found;

        expr_reading(
            const std::vector<expr_token>&              _tokens,
            const std::vector< ::dj_parse_expr_token >& _core,
            const expr_structure&                       _structure,
            const std::vector<expr_record>&             _records,
            std::vector<expr_error>&                    _found
        )
            : tokens(_tokens),
              core(_core),
              structure(_structure),
              records(_records),
              found(_found)
        {}

        // a token's offset and text
        std::size_t
        at(
            std::size_t _i
        ) const
        {
            return core[_i].offset;
        }

        const std::string&
        text(
            std::size_t _i
        ) const
        {
            return tokens[core[_i].value].text;
        }

        // whether a token is a call's function named _name: a name, then
        // its call's open bracket; none for the place before the first
        bool
        is_call(
            std::size_t        _i,
            const std::string& _name
        ) const
        {
            return ( (_i < core.size())                                &&
                     (_i + 1 < core.size())                            &&
                     (core[_i].cls == expr_class_name)                 &&
                     (structure.role[_i + 1] == expr_open_role::call)  &&
                     (text(_i) == _name) );
        }

        // the separators of class _cls that the brackets opening at _open
        // hold directly, then the close
        std::vector<std::size_t>
        separators(
            std::size_t      _open,
            re_std::uint32_t _cls
        ) const
        {
            const std::size_t        close = structure.partner[_open];
            std::vector<std::size_t> ends;

            for (std::size_t i = _open + 1; i < close; ++i)
            {
                if ( (core[i].cls == _cls) &&
                     (structure.enclosing[i] == _open) )
                {
                    ends.push_back(i);
                }
            }

            ends.push_back(close);

            return ends;
        }

        // whether an error stands from offset _from to _to, both included
        bool
        has_error(
            std::size_t _from,
            std::size_t _to
        ) const
        {
            for (std::size_t i = 0; i < records.size(); ++i)
            {
                if ( (!records[i].note)            &&
                     (records[i].offset >= _from)  &&
                     (records[i].offset <= _to) )
                {
                    return true;
                }
            }

            for (std::size_t i = 0; i < found.size(); ++i)
            {
                if ( (found[i].offset >= _from) &&
                     (found[i].offset <= _to) )
                {
                    return true;
                }
            }

            return false;
        }
    };

    // 3.3.2
    // Branches
    //   piecewise's branches (S216): a when or an otherwise stands only as a
    // whole argument of piecewise, the argument's tokens its own and no
    // more, else it is unexpected at its name; and each argument of
    // piecewise with no error in its text is a branch, else unexpected, an
    // otherwise only as the last, else unexpected, each of the number of
    // arguments it takes, else a wrong arity, each at the argument's first
    // token.

    // expr_is_branch
    //   function: whether a token is the function of a call of when or of
    // otherwise.
    inline bool
    expr_is_branch(
        const expr_reading& _reading,
        std::size_t         _i
    )
    {
        return ( (_reading.is_call(_i, "when")) ||
                 (_reading.is_call(_i, "otherwise")) );
    }

    // expr_is_whole_item
    //   function: whether the tokens from _first to _last, both included,
    // are a whole item of the list the brackets opening at _open hold: the
    // open or a separator of its before them, and the close or a
    // separator of its after.
    inline bool
    expr_is_whole_item(
        const expr_reading& _reading,
        std::size_t         _open,
        std::size_t         _first,
        std::size_t         _last
    )
    {
        const expr_structure& structure = _reading.structure;

        return ( (_first > _open)                                    &&
                 ( (_first - 1 == _open) ||
                   ( (_reading.core[_first - 1].cls == expr_class_comma) &&
                     (structure.enclosing[_first - 1] == _open) ) )  &&
                 ( (_last + 1 == structure.partner[_open]) ||
                   ( (_reading.core[_last + 1].cls == expr_class_comma) &&
                     (structure.enclosing[_last + 1] == _open) ) ) );
    }

    // expr_check_placement
    //   function: each branch not a whole argument of piecewise kept as
    // unexpected, at its name.
    inline void
    expr_check_placement(
        expr_reading& _reading
    )
    {
        for (std::size_t i = 0; i < _reading.core.size(); ++i)
        {
            if (!expr_is_branch(_reading, i))
            {
                continue;
            }

            const std::size_t open = _reading.structure.enclosing[i];

            if ( (open == expr_no_partner)                   ||
                 (!_reading.is_call(open - 1, "piecewise"))  ||
                 (!expr_is_whole_item(_reading,
                                      open,
                                      i,
                                      _reading.structure.partner[i + 1])) )
            {
                _reading.found.push_back(expr_error(
                    expr_status::unexpected_token,
                    _reading.at(i),
                    _reading.text(i) + " stands only as a whole argument "
                    "of piecewise"));
            }
        }

        return;
    }

    // expr_check_argument
    //   function: an argument of piecewise, its tokens from _first to _end,
    // the separator or the close after it, _last whether it is the last,
    // held to a branch, as the section says.
    inline void
    expr_check_argument(
        expr_reading& _reading,
        std::size_t   _first,
        std::size_t   _end,
        bool          _last
    )
    {
        // an empty argument, or one with an error in its text: no check
        if ( (_first == _end)                                    ||
             (_reading.has_error(_reading.at(_first),
                                 _reading.at(_end))) )
        {
            return;
        }

        const std::size_t from = _reading.at(_first);

        // an argument that is no branch, whole
        if ( (!expr_is_branch(_reading, _first))                       ||
             (_reading.structure.partner[_first + 1] + 1 != _end) )
        {
            _reading.found.push_back(expr_error(
                expr_status::unexpected_token,
                from,
                "an argument of piecewise is when(c, v) or otherwise(v)"));

            return;
        }

        const std::size_t open  = _first + 1;
        const bool        when  = _reading.is_call(_first, "when");
        const std::size_t takes = ( when ? 2 : 1 );
        const std::size_t parts =
            ( (_reading.structure.partner[open] == open + 1)
                  ? 0
                  : _reading.separators(open, expr_class_comma).size() );

        // a branch of a number of arguments it does not take
        if (parts != takes)
        {
            _reading.found.push_back(expr_error(
                expr_status::wrong_arity,
                from,
                _reading.text(_first) + " takes " + std::to_string(takes) +
                    ( when ? " arguments, not " : " argument, not " ) +
                    std::to_string(parts)));
        }
        // an otherwise before the last argument
        else if ( (!when) &&
                  (!_last) )
        {
            _reading.found.push_back(expr_error(
                expr_status::unexpected_token,
                from,
                "otherwise is the last branch of piecewise"));
        }

        return;
    }

    // expr_check_piecewise
    //   function: each argument of the call of piecewise whose brackets
    // open at _open held to a branch (expr_check_argument).
    inline void
    expr_check_piecewise(
        expr_reading& _reading,
        std::size_t   _open
    )
    {
        const std::vector<std::size_t> ends =
            _reading.separators(_open, expr_class_comma);
        std::size_t                    first = _open + 1;

        // a call of no argument
        if (ends.front() == first)
        {
            return;
        }

        for (std::size_t k = 0; k < ends.size(); ++k)
        {
            expr_check_argument(_reading,
                                first,
                                ends[k],
                                (k + 1 == ends.size()));
            first = ends[k] + 1;
        }

        return;
    }

NS_END  // internal

NS_INTERNAL

    // 3.3.3
    // Indices and shapes
    //   an index of one index or two, else a wrong arity at its [; and a
    // literal's rows of numbers alone, each of as many elements as its
    // first, where both are surely of numbers alone, else a bad shape at the
    // semicolon or the bracket that ends the row (S261); each where no error
    // stands in its text before it.

    // expr_check_index
    //   function: the index whose brackets open at _open, of three indices
    // or more, a wrong arity at its [.
    inline void
    expr_check_index(
        expr_reading& _reading,
        std::size_t   _open
    )
    {
        const std::size_t close = _reading.structure.partner[_open];
        const std::size_t count =
            _reading.separators(_open, expr_class_comma).size();

        if ( (count > 2)                                        &&
             (!_reading.has_error(_reading.at(_open),
                                  _reading.at(close))) )
        {
            _reading.found.push_back(expr_error(
                expr_status::wrong_arity,
                _reading.at(_open),
                "indexing takes 1 or 2 indices, not " +
                    std::to_string(count)));
        }

        return;
    }

    // expr_row_scalar
    //   function: whether a literal's row, its tokens from _first to before
    // _end, is surely of numbers alone: no name in it but a call's function,
    // and no literal. A variable, or a constant, may be bound to a
    // matrix; an operator, a call or indexing of numbers alone gives a
    // number or an error.
    inline bool
    expr_row_scalar(
        const expr_reading& _reading,
        std::size_t         _first,
        std::size_t         _end
    )
    {
        for (std::size_t i = _first; i < _end; ++i)
        {
            const re_std::uint32_t cls = _reading.core[i].cls;

            if ( (_reading.structure.role[i] == expr_open_role::literal)  ||
                 ( (cls == expr_class_name) &&
                   (_reading.structure.role[i + 1] !=
                        expr_open_role::call) ) )
            {
                return false;
            }
        }

        return true;
    }

    // expr_elements_text
    //   function: a number of elements in words: 1 element, 2 elements.
    inline std::string
    expr_elements_text(
        std::size_t _count
    )
    {
        return std::to_string(_count) +
               ( (_count == 1) ? " element" : " elements" );
    }

    // expr_check_shape
    //   function: the literal whose brackets open at _open, its rows of
    // numbers alone held to its first's number of elements, a bad shape at
    // the token that ends a row of another number.
    inline void
    expr_check_shape(
        expr_reading& _reading,
        std::size_t   _open
    )
    {
        const std::vector<std::size_t> ends =
            _reading.separators(_open, expr_class_semicolon);
        const std::vector<std::size_t> commas =
            _reading.separators(_open, expr_class_comma);
        std::vector<std::size_t>       slots(ends.size(), 1);
        std::size_t                    row = 0;

        // each row's elements, its commas and one
        for (std::size_t k = 0; k + 1 < commas.size(); ++k)
        {
            while (ends[row] < commas[k])
            {
                ++row;
            }

            ++slots[row];
        }

        // each row after the first, of another number of elements
        for (std::size_t r = 1; r < ends.size(); ++r)
        {
            if ( (slots[r] != slots[0])                                 &&
                 (expr_row_scalar(_reading, _open + 1, ends[0]))        &&
                 (expr_row_scalar(_reading, ends[r - 1] + 1, ends[r]))  &&
                 (!_reading.has_error(_reading.at(_open),
                                      _reading.at(ends[r]))) )
            {
                _reading.found.push_back(expr_error(
                    expr_status::bad_shape,
                    _reading.at(ends[r]),
                    "a row of " + expr_elements_text(slots[r]) +
                        ", where the first row has " +
                        expr_elements_text(slots[0])));
            }
        }

        return;
    }

    // expr_check
    //   function: the language's checks over the tokens: the branches' places
    // first; then, as each pair of brackets closes, inner ones first, an
    // index's arity, a literal's shapes, and piecewise's arguments.
    inline void
    expr_check(
        expr_reading& _reading
    )
    {
        expr_check_placement(_reading);

        // each pair of brackets, as it closes
        for (std::size_t i = 0; i < _reading.core.size(); ++i)
        {
            const std::size_t open = _reading.structure.partner[i];

            if ( (open == expr_no_partner) ||
                 (open > i) )
            {
                continue;
            }

            const expr_open_role role = _reading.structure.role[open];

            if (role == expr_open_role::index)
            {
                expr_check_index(_reading, open);
            }
            else if (role == expr_open_role::literal)
            {
                expr_check_shape(_reading, open);
            }
            else if ( (role == expr_open_role::call) &&
                      (_reading.is_call(open - 1, "piecewise")) )
            {
                expr_check_piecewise(_reading, open);
            }
        }

        return;
    }

NS_END  // internal

// 3.4    The term
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.4.1
    // expr_arena
    //   struct: what the term reads of core v2's: the tokens, and the arena,
    // each node, its children, and its text where it is a leaf.
    struct expr_arena
    {
        const std::vector<expr_token>& tokens;
        const ::dj_parse_expr_term&    term;

        expr_arena(
            const std::vector<expr_token>& _tokens,
            const ::dj_parse_expr_term&    _term
        )
            : tokens(_tokens),
              term(_term)
        {}

        const ::dj_parse_expr_node&
        node(
            re_std::uint32_t _index
        ) const
        {
            return term.nodes[_index];
        }

        // the index of a node's _k-th child
        re_std::uint32_t
        child(
            re_std::uint32_t _index,
            re_std::uint32_t _k
        ) const
        {
            return term.args[term.nodes[_index].first + _k];
        }

        // a leaf's token's text
        const std::string&
        text(
            re_std::uint32_t _index
        ) const
        {
            return tokens[term.nodes[_index].first].text;
        }
    };

    // expr_atom_of_leaf
    //   function: a leaf's term: a number, its value read exactly by
    // literal.h (0.1 is 1/10) and its text kept as its literal; a name, a
    // constant where the standard constant table has it, a variable
    // otherwise.
    inline expr_term
    expr_atom_of_leaf(
        const expr_arena& _arena,
        re_std::uint32_t  _index
    )
    {
        const std::string& text = _arena.text(_index);

        // a name: a constant, or a variable
        if (_arena.node(_index).op != expr_class_number)
        {
            return ( (expr_standard_constants().find(text) != D_NULLPTR)
                         ? expr_constant(text)
                         : expr_variable(text) );
        }

        dj_math_value exact = d_math_value_none();

        // a decimal number is a literal: its value, exact where it can be
        static_cast<void>(d_math_literal_to_value(&exact,
                                                  text.data(),
                                                  text.size()));

        return expr_number(value::adopt(exact),
                           text);
    }

    // expr_piecewise_of
    //   function: piecewise's call of its branches' arguments, each branch
    // put in its place: when(c, v) as c and v, otherwise(d) as d.
    inline expr_term
    expr_piecewise_of(
        const expr_term* _branches,
        re_std::uint32_t _count
    )
    {
        std::vector<expr_term> arguments;

        for (re_std::uint32_t k = 0u; k < _count; ++k)
        {
            const std::vector<expr_term>& parts =
                expr_operands_of(_branches[k]);

            arguments.insert(arguments.end(),
                             parts.begin(),
                             parts.end());
        }

        return expr_call("piecewise",
                         arguments);
    }

    // 3.4.2
    // expr_term_of
    //   function: the term of a parse with no error, each node's from its
    // children's, children first, each node once, so that a chain's shared
    // operand is one term in both its links: a leaf's atom; a call of its
    // function on its arguments, piecewise's branches put in place; a pair
    // of bars the call of abs; any other operator applied to its operands. No
    // term, where memory runs out (memory_reserve.hpp).
    inline expr_term
    expr_term_of(
        const expr_arena& _arena,
        re_std::uint32_t  _root
    )
    {
        std::vector<expr_term> made(_root + 1u);

        // children before their parents
        for (re_std::uint32_t i = 0u; i <= _root; ++i)
        {
            const ::dj_parse_expr_node& node = _arena.node(i);

            if (expr_memory_reserve::is_short())
            {
                return expr_term();
            }

            if (node.kind != D_PARSE_EXPR_NODE_APPLY)
            {
                made[i] = expr_atom_of_leaf(_arena, i);

                continue;
            }

            std::vector<expr_term> operands;

            for (re_std::uint32_t k = 0u; k < node.count; ++k)
            {
                operands.push_back(made[_arena.child(i, k)]);
            }

            if (node.op == expr_core_id(expr_op_kind::call))
            {
                const std::string& name = _arena.text(_arena.child(i, 0u));

                made[i] = ( (name == "piecewise")
                                ? expr_piecewise_of(&operands[0] + 1,
                                                    node.count - 1u)
                                : expr_call(name,
                                            std::vector<expr_term>(
                                                operands.begin() + 1,
                                                operands.end())) );
            }
            else if (node.op == expr_core_op_abs)
            {
                made[i] = expr_call("abs", operands);
            }
            else
            {
                made[i] = expr_application(
                    expr_op(static_cast<expr_op_kind>(node.op)),
                    operands);
            }
        }

        return made[_root];
    }

NS_END  // internal

// 3.5    The error
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.5.1
    // expr_bad_binding
    //   function: whether a call that binds a variable (binder.hpp), in a
    // parse with no other error, names none second, or a limit's side that
    // is none fourth; with _error the leftmost, at the argument. A number of
    // arguments it does not take is the fold's to find, as any call's is.
    inline bool
    expr_bad_binding(
        const expr_arena& _arena,
        re_std::uint32_t  _root,
        expr_error&       _error
    )
    {
        bool found = false;

        // each call of a name that binds
        for (re_std::uint32_t i = 0u; i <= _root; ++i)
        {
            const ::dj_parse_expr_node& node = _arena.node(i);

            if ( (node.kind != D_PARSE_EXPR_NODE_APPLY)       ||
                 (node.op != expr_core_id(expr_op_kind::call)) )
            {
                continue;
            }

            const std::string& name    = _arena.text(_arena.child(i, 0u));
            const expr_binding binding =
                expr_binding_of(expr_op::call(name));

            // its second argument, then a limit's fourth
            for (re_std::uint32_t k = 2u; k <= 4u; k += 2u)
            {
                if ( (binding == expr_binding::none)  ||
                     (node.count <= k)                ||
                     ( (k == 4u) && (binding != expr_binding::limit) ) )
                {
                    continue;
                }

                const re_std::uint32_t      child    = _arena.child(i, k);
                const ::dj_parse_expr_node& argument = _arena.node(child);
                const bool                  leaf     =
                    (argument.kind != D_PARSE_EXPR_NODE_APPLY);
                const std::size_t           offset   =
                    ( (leaf) ? _arena.tokens[argument.first].offset
                             : argument.offset );
                expr_limit_side             side     = expr_limit_side::both;
                const bool                  fine     =
                    ( (leaf) &&
                      ( (k == 2u)
                            ? expr_is_variable(
                                  expr_atom_of_leaf(_arena, child))
                            : expr_side_named(
                                  expr_atom_of_leaf(_arena, child),
                                  side) ) );

                if ( (!fine) &&
                     ( (!found) || (offset < _error.offset) ) )
                {
                    _error = expr_error(
                        expr_status::bad_binding,
                        offset,
                        ( (k == 2u)
                              ? name + " binds its second argument, which "
                                       "must be a variable"
                              : std::string("a limit's side is left, right "
                                            "or both") ));
                    found  = true;
                }
            }
        }

        return found;
    }

    // 3.5.2
    // Messages
    //   each of core v2's errors as the language says it, at its place: a
    // token, by its text; a bracket, by the open one never closed or the
    // close that opens none; the end of the text, by name.

    // expr_text_at
    //   function: the text of the token at _offset, or "" where none is.
    inline std::string
    expr_text_at(
        const std::vector<expr_token>& _tokens,
        std::size_t                    _offset
    )
    {
        for (std::size_t i = 0; i < _tokens.size(); ++i)
        {
            if ( (_tokens[i].kind != expr_token_kind::end) &&
                 (_tokens[i].offset == _offset) )
            {
                return _tokens[i].text;
            }
        }

        return std::string();
    }

    // expr_error_of
    //   function: core v2's record _i as the language's error: a missing
    // operand before a token or at the end, but before a comma or a
    // semicolon that parts no list, a token out of place; and any other a
    // token out of place, unexpected at its token. The brackets were matched
    // before the parse (expr_match_brackets), so that a bracket core v2
    // finds unmatched is one it passed over, or a bar it read in another
    // role: a token out of place.
    inline expr_error
    expr_error_of(
        const expr_reading& _reading,
        std::size_t         _i,
        std::size_t         _end
    )
    {
        const expr_record& record = _reading.records[_i];
        const std::string  text   = expr_text_at(_reading.tokens,
                                                 record.offset);
        bool               stray  = false;

        for (std::size_t k = 0; k < _reading.core.size(); ++k)
        {
            stray = ( (stray) ||
                      ( (_reading.at(k) == record.offset) &&
                        (_reading.structure.stray[k]) ) );
        }

        // a missing operand: at the end, or before a token
        if ( (record.code == D_PARSE_EXPR_DIAG_MISSING_OPERAND) &&
             (!stray) )
        {
            return ( ( (record.at_end) ||
                       (record.offset >= _end) )
                         ? expr_error(expr_status::missing_operand,
                                      _end,
                                      "an operand is missing at the end")
                         : expr_error(expr_status::missing_operand,
                                      record.offset,
                                      "an operand is missing before '" +
                                          text + "'") );
        }

        return expr_parse_unexpected(text,
                                     record.offset);
    }

    // 3.5.3
    // expr_first_error
    //   function: the parse's error, where it has one: the one further left
    // of core v2's and the language's; of two at one place, the language's,
    // as a group's error came before its operand's out of place, and of
    // two of one kind, the first found. True with _error, or false where
    // there is none.
    inline bool
    expr_first_error(
        const expr_reading& _reading,
        std::size_t         _end,
        expr_error&         _error
    )
    {
        const std::vector<expr_record>& records = _reading.records;
        const std::vector<expr_error>&  checks  = _reading.found;
        bool                            found   = false;

        // core v2's, its notes aside
        for (std::size_t i = 0; i < records.size(); ++i)
        {
            if (records[i].note)
            {
                continue;
            }

            const expr_error error = expr_error_of(_reading, i, _end);

            if ( (!found) ||
                 (error.offset < _error.offset) )
            {
                _error = error;
                found  = true;
            }
        }

        bool own = false;

        // the language's, where further left, or at one place
        for (std::size_t i = 0; i < checks.size(); ++i)
        {
            if ( (!found)                            ||
                 (checks[i].offset < _error.offset)  ||
                 ( (checks[i].offset == _error.offset) &&
                   (!own) ) )
            {
                _error = checks[i];
                found  = true;
                own    = true;
            }
        }

        return found;
    }

NS_END  // internal

// 3.6    The parse
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.6.1
    // expr_parse_core
    //   function: the tokens, _end the offset of the text's end, as one term:
    // each given its class; core v2's parse over the language's table, each
    // of its records kept; the language's checks over its arena; then the
    // first error, or the term. Where memory runs out it does what a
    // container does: throws std::bad_alloc, or, with exceptions off, ends the
    // program; or gives the error no_memory, where some was kept back
    // (memory_reserve.hpp).
    inline expr_result<expr_term>
    expr_parse_core(
        const std::vector<expr_token>& _tokens,
        const expr_syntax&             _syntax,
        std::size_t                    _end
    )
    {
        std::vector< ::dj_parse_expr_token > core;
        expr_structure                       structure;
        expr_error                           error;

        // a token no class fits, or a bracket unmatched
        if ( (!expr_core_tokens(_tokens, _syntax, core, error))          ||
             (!expr_match_brackets(_tokens, core, structure, error)) )
        {
            return err<expr_term, expr_error>(error);
        }

        ::djinterp::parse::expr::DOptions options;
        ::dj_parse_diagnostic             room;
        ::dj_parse_diag_sink              sink;
        expr_records                      records;

        options.max_depth   = D_PARSE_EXPR_DEPTH_UNBOUNDED;
        options.max_errors  = 1u;
        options.error_order = D_PARSE_EXPR_ORDER_LEFTMOST;
        d_parse_diag_sink_init(&sink, &room, 1u, D_NULLPTR, 0u);
        static_cast<void>(d_parse_diag_sink_carry(&sink, 0u));
        d_parse_diag_sink_hook(&sink, &expr_keep_record, &records);

        const ::djinterp::parse::expr::DResult parsed =
            ::djinterp::parse::expr::parse(
                expr_language(_syntax),
                core,
                static_cast<re_std::uint32_t>(_end),
                &options,
                &sink);

        // a want of memory: core v2's, or the hook's
        if ( (records.failed) ||
             ( (parsed.status() == D_PARSE_EXPR_FATAL) &&
               (parsed.domain() != D_PARSE_DIAG_DOMAIN_EXPR) ) )
        {
            if (!expr_memory_reserve::is_short())
            {
                ::djinterp::internal::container_fail_alloc();
            }
        }

        // where some was kept back
        if (expr_memory_reserve::is_short())
        {
            return err<expr_term, expr_error>(expr_no_memory());
        }

        std::vector<expr_error> found;
        expr_reading            reading(_tokens,
                                        core,
                                        structure,
                                        records.kept,
                                        found);

        expr_check(reading);

        // the first error, or the term
        if (expr_first_error(reading, _end, error))
        {
            return err<expr_term, expr_error>(error);
        }

        const expr_arena arena(_tokens, *parsed.term().get());

        // a call that binds no variable
        if (expr_bad_binding(arena, parsed.root(), error))
        {
            return err<expr_term, expr_error>(error);
        }

        const expr_term made = expr_term_of(arena, parsed.root());

        return ( (made.empty())
                     ? err<expr_term, expr_error>(expr_no_memory())
                     : ok<expr_term, expr_error>(made) );
    }

NS_END  // internal

// 3.7    The declarations
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.7.1
    // expr_mark_reader
    //   struct: declarations, read a token at a time: the tokens, the index
    // of the next, the index past which none is read, the offset and the
    // words where what is missing is missing, what a name declared twice
    // does, and the declarations read so far, from every place a text
    // declares in, in its order.
    struct expr_mark_reader
    {
        const std::vector<expr_token>& tokens;
        std::size_t                    next;
        std::size_t                    stop;
        std::size_t                    end;
        std::string                    place;
        expr_redeclaration             redeclaration;
        expr_declarations              declared;

        expr_mark_reader(
            const std::vector<expr_token>& _tokens,
            expr_redeclaration             _redeclaration
        )
            : tokens(_tokens),
              next(0),
              stop(_tokens.size()),
              end(0),
              place(" at the end"),
              redeclaration(_redeclaration),
              declared()
        {}

        // whether the next token is past the last to read: the stop, an
        // end token, or none.
        D_NODISCARD bool
        at_end() const
        {
            return ( (next >= stop)           ||
                     (next >= tokens.size())  ||
                     (tokens[next].kind == expr_token_kind::end) );
        }

        // whether the next token is of _kind and of the text _text.
        D_NODISCARD bool
        sees(
            expr_token_kind    _kind,
            const std::string& _text
        ) const
        {
            return ( (!at_end())                   &&
                     (tokens[next].kind == _kind)  &&
                     (tokens[next].text == _text) );
        }

        // the error where the next token is not what must stand: at the
        // stop, _what is missing, at the end or before what follows; else
        // the token is unexpected.
        D_NODISCARD expr_error
        wanting(
            const std::string& _what
        ) const
        {
            return ( (at_end())
                         ? expr_error(expr_status::missing_operand,
                                      end,
                                      _what + " is missing" + place)
                         : expr_parse_unexpected(tokens[next].text,
                                                 tokens[next].offset) );
        }

        // reads a name to declare into _name; false, with _error, where the
        // next token is no name, or names a word or a constant, or, where a
        // name declared twice is refused, a name declared before.
        bool
        name(
            const std::vector<std::string>& _list,
            std::string&                    _name,
            expr_error&                     _error
        )
        {
            // no name
            if ( (at_end()) ||
                 (tokens[next].kind != expr_token_kind::name) )
            {
                _error = wanting("a variable's name");

                return false;
            }

            const expr_token& token = tokens[next];
            bool              twice = (declared.find(token.text) != D_NULLPTR);

            for (std::size_t i = 0; i < _list.size(); ++i)
            {
                twice = ( (twice) ||
                          (_list[i] == token.text) );
            }

            // a word, a constant, or a name declared before
            if ( (token.text == "mod")  ||
                 (token.text == "and")  ||
                 (token.text == "or")   ||
                 (token.text == "not") )
            {
                _error = expr_error(expr_status::unexpected_token,
                                    token.offset,
                                    "'" + token.text + "' is an operator, "
                                    "not a variable to declare");

                return false;
            }

            if (expr_standard_constants().find(token.text) != D_NULLPTR)
            {
                _error = expr_error(expr_status::unexpected_token,
                                    token.offset,
                                    "'" + token.text + "' is a constant, "
                                    "not a variable to declare");

                return false;
            }

            if ( (twice) &&
                 (redeclaration == expr_redeclaration::refuse) )
            {
                _error = expr_error(expr_status::unexpected_token,
                                    token.offset,
                                    "'" + token.text + "' is declared twice");

                return false;
            }

            _name = token.text;
            ++next;

            return true;
        }

        // reads a matrix's rows or columns into _count: a whole number from
        // 1, its digits alone; false, with _error, where none stands.
        bool
        count(
            std::size_t& _count,
            expr_error&  _error
        )
        {
            // no number
            if ( (at_end()) ||
                 (tokens[next].kind != expr_token_kind::number) )
            {
                _error = wanting("a matrix's shape");

                return false;
            }

            const expr_token& token = tokens[next];
            const std::size_t most  = static_cast<std::size_t>(-1) / 10u;
            std::size_t       value = 0;
            bool              whole = true;

            for (std::size_t i = 0; i < token.text.size(); ++i)
            {
                const char c = token.text[i];

                whole = ( (whole)     &&
                          (c >= '0')  &&
                          (c <= '9')  &&
                          (value < most) );
                value = ( (whole) ? (value * 10u) +
                                        static_cast<std::size_t>(c - '0')
                                  : value );
            }

            // a fraction, an exponent, 0, or too large
            if ( (!whole) ||
                 (value == 0) )
            {
                _error = expr_error(expr_status::bad_shape,
                                    token.offset,
                                    "a matrix's rows and columns are whole "
                                    "numbers from 1");

                return false;
            }

            _count = value;
            ++next;

            return true;
        }

        // reads the domain after a declaration's colon into _declaration:
        // its word, and of a matrix its shape where one is given; false,
        // with _error, where none stands.
        bool
        domain(
            expr_declaration& _declaration,
            expr_error&       _error
        )
        {
            expr_domain named = expr_domain::complex;

            // no word
            if ( (at_end()) ||
                 (tokens[next].kind != expr_token_kind::name) )
            {
                _error = wanting("a domain");

                return false;
            }

            // a word that names no domain
            if (!expr_domain_named(tokens[next].text, named))
            {
                _error = expr_error(expr_status::unknown_name,
                                    tokens[next].offset,
                                    "no domain named '" + tokens[next].text +
                                        "'");

                return false;
            }

            ++next;
            _declaration = expr_declaration(named);

            // a matrix of no shape given
            if ( (named != expr_domain::matrix) ||
                 (!sees(expr_token_kind::open, "(")) )
            {
                return true;
            }

            std::size_t rows    = 0;
            std::size_t columns = 0;

            ++next;

            // matrix(rows, columns)
            if (!count(rows, _error))
            {
                return false;
            }

            if (!sees(expr_token_kind::comma, ","))
            {
                _error = wanting("a matrix's shape");

                return false;
            }

            ++next;

            if (!count(columns, _error))
            {
                return false;
            }

            if (!sees(expr_token_kind::close, ")"))
            {
                _error = wanting("a matrix's shape");

                return false;
            }

            ++next;
            _declaration = expr_declaration(rows,
                                            columns);

            return true;
        }

        // the words of _declaration, as a text writes it: its domain's
        // word, and a matrix's shape where it has one.
        static std::string
        words_of(
            const expr_declaration& _declaration
        )
        {
            std::string words = expr_domain_name(_declaration.domain);

            if ( (_declaration.domain == expr_domain::matrix) &&
                 (_declaration.rows > 0) )
            {
                words += "(" + std::to_string(_declaration.rows) + ", " +
                         std::to_string(_declaration.columns) + ")";
            }

            return words;
        }

        // puts _name's declaration _read into declared, as redeclaration
        // says of a name declared before: its last kept, its first, or,
        // where they differ, refused; false, with _error at _offset, there.
        bool
        put(
            const std::string&      _name,
            std::size_t             _offset,
            const expr_declaration& _read,
            expr_error&             _error
        )
        {
            const expr_declaration* had = declared.find(_name);

            // a name new, or its last declaration kept
            if ( (had == D_NULLPTR) ||
                 (redeclaration == expr_redeclaration::keep_last) )
            {
                declared.at(_name,
                            _read);

                return true;
            }

            // its first kept, or the same twice
            if ( (redeclaration == expr_redeclaration::keep_first) ||
                 ( (had->domain == _read.domain)  &&
                   (had->rows == _read.rows)      &&
                   (had->columns == _read.columns) ) )
            {
                return true;
            }

            _error = expr_error(expr_status::unexpected_token,
                                _offset,
                                "'" + _name + "' is declared twice, as " +
                                    words_of(*had) + " and as " +
                                    words_of(_read));

            return false;
        }

        // reads one declaration, names, a colon and a domain, into declared;
        // false, with _error, where it is not one.
        bool
        declaration(
            expr_error& _error
        )
        {
            std::vector<std::string> names;
            std::vector<std::size_t> places;
            std::string              name_read;

            // its names, parted by commas, to its colon
            for (;;)
            {
                const std::size_t at = ( (at_end()) ? end
                                                    : tokens[next].offset );

                if (!name(names, name_read, _error))
                {
                    return false;
                }

                names.push_back(name_read);
                places.push_back(at);

                if (sees(expr_token_kind::comma, ","))
                {
                    ++next;

                    continue;
                }

                if (sees(expr_token_kind::symbol, ":"))
                {
                    ++next;

                    break;
                }

                _error = wanting("a declaration's ':'");

                return false;
            }

            expr_declaration declaration_read;

            // its domain, each name's
            if (!domain(declaration_read, _error))
            {
                return false;
            }

            for (std::size_t i = 0; i < names.size(); ++i)
            {
                if (!put(names[i], places[i], declaration_read, _error))
                {
                    return false;
                }
            }

            return true;
        }

        // reads the declarations from the token _begin to the token _stop,
        // each before a semicolon of the next, _end the offset and _place
        // the words where what is missing is missing; false, with _error
        // the first error among them.
        bool
        list(
            std::size_t        _begin,
            std::size_t        _stop,
            std::size_t        _end,
            const std::string& _place,
            expr_error&        _error
        )
        {
            next  = _begin;
            stop  = _stop;
            end   = _end;
            place = _place;

            // a declaration, then a semicolon before the next, to the stop
            for (;;)
            {
                if (!declaration(_error))
                {
                    return false;
                }

                if (at_end())
                {
                    return true;
                }

                if (!sees(expr_token_kind::semicolon, ";"))
                {
                    _error = expr_parse_unexpected(tokens[next].text,
                                                   tokens[next].offset);

                    return false;
                }

                ++next;
            }
        }
    };

    // 3.7.2
    // expr_declaration_shape
    //   function: the index among _tokens of the colon of a declaration
    // that stands from _begin to _stop as the whole part, its names parted
    // by commas, then its colon: a part that begins so is a declaration,
    // as no term begins with a name and a colon or a comma in no bracket;
    // _stop where the part does not begin so.
    inline std::size_t
    expr_declaration_shape(
        const std::vector<expr_token>& _tokens,
        std::size_t                    _begin,
        std::size_t                    _stop
    )
    {
        std::size_t i = _begin;

        // names, parted by commas, to a colon
        while ( (i + 1 < _stop)                             &&
                (_tokens[i].kind == expr_token_kind::name) )
        {
            if ( (_tokens[i + 1].kind == expr_token_kind::symbol) &&
                 (_tokens[i + 1].text == ":") )
            {
                return i + 1;
            }

            if (_tokens[i + 1].kind != expr_token_kind::comma)
            {
                return _stop;
            }

            i += 2;
        }

        return _stop;
    }

    // 3.7.3
    // expr_text_parts
    //   struct: where a text's term and its declarations lie among its
    // tokens, as an expr_syntax's places find them: the token past the
    // last, the semicolons in no bracket, the term's first token and the
    // token that ends it (the last's index where nothing does); whether
    // declarations follow it, and their first token; and the first token
    // that marks a declaration, a colon, the word or a semicolon (the
    // last's where none does).
    struct expr_text_parts
    {
        std::size_t              last;
        std::vector<std::size_t> semicolons;
        std::size_t              begin;
        std::size_t              follow;
        std::size_t              after;
        bool                     listed;
        std::size_t              mark;
    };

    // 3.7.4
    // expr_text_parts_of
    //   function: the parts of the text whose tokens are _tokens, as
    // _syntax's places find them. The declarations before the term are the
    // first parts in no bracket, each ended by a semicolon, that begin as a
    // declaration does, names and a colon; the term is the next part, cut
    // where the word stands in it in no bracket, the declarations after the
    // word running to the end; else the declarations after the term begin
    // after its semicolon, where that place is the syntax's. A semicolon no
    // place reads ends the term, and is unexpected.
    inline expr_text_parts
    expr_text_parts_of(
        const std::vector<expr_token>& _tokens,
        const expr_syntax&             _syntax
    )
    {
        expr_text_parts parts;
        std::size_t     depth = 0;

        parts.last  = _tokens.size();
        parts.begin = 0;

        // the end, and the semicolons in no bracket before it
        for (std::size_t i = 0; i < _tokens.size(); ++i)
        {
            const expr_token_kind kind = _tokens[i].kind;

            if (kind == expr_token_kind::end)
            {
                parts.last = i;

                break;
            }

            if (kind == expr_token_kind::open)
            {
                ++depth;
            }
            else if ( (kind == expr_token_kind::close) &&
                      (depth > 0) )
            {
                --depth;
            }
            else if ( (kind == expr_token_kind::semicolon) &&
                      (depth == 0) )
            {
                parts.semicolons.push_back(i);
            }
        }

        parts.mark = parts.last;

        std::size_t k = 0;

        // the declarations before the term
        if ((_syntax.declarations & expr_declare_before) != 0u)
        {
            while (k < parts.semicolons.size())
            {
                const std::size_t colon =
                    expr_declaration_shape(_tokens,
                                           parts.begin,
                                           parts.semicolons[k]);

                if (colon >= parts.semicolons[k])
                {
                    break;
                }

                parts.mark  = ( (parts.mark < colon) ? parts.mark : colon );
                parts.begin = parts.semicolons[k] + 1;
                ++k;
            }
        }

        const std::size_t stop = ( (k < parts.semicolons.size())
                                       ? parts.semicolons[k]
                                       : parts.last );
        const std::string word = ( (_syntax.declaration_word != D_NULLPTR)
                                       ? _syntax.declaration_word
                                       : "" );

        parts.follow = stop;
        parts.after  = parts.last;
        parts.listed = false;
        depth        = 0;

        // the word, in no bracket
        if ( ((_syntax.declarations & expr_declare_where) != 0u) &&
             (!word.empty()) )
        {
            for (std::size_t i = parts.begin; i < stop; ++i)
            {
                const expr_token_kind kind = _tokens[i].kind;

                if (kind == expr_token_kind::open)
                {
                    ++depth;
                }
                else if ( (kind == expr_token_kind::close) &&
                          (depth > 0) )
                {
                    --depth;
                }
                else if ( (kind == expr_token_kind::name)  &&
                          (_tokens[i].text == word)        &&
                          (depth == 0) )
                {
                    parts.follow = i;
                    parts.after  = i + 1;
                    parts.listed = true;

                    break;
                }
            }
        }

        // else after the term's semicolon, where that place is the syntax's
        if ( (!parts.listed)      &&
             (stop < parts.last)  &&
             ((_syntax.declarations & expr_declare_after) != 0u) )
        {
            parts.after  = stop + 1;
            parts.listed = true;
        }

        parts.mark = ( ( (parts.follow < parts.last) &&
                         (parts.follow < parts.mark) ) ? parts.follow
                                                       : parts.mark );

        return parts;
    }

    // 3.7.5
    // expr_cut_marks
    //   function: the term's tokens, from _parts' begin to its follow, each
    // declaration at a variable's place read into _reader and cut to its
    // name: a name and a colon that stand first in a bracket, after its
    // open, a comma or a semicolon, then a domain, then a comma, a semicolon
    // or a close. True; or false, with _error the first mark's error, and
    // the tokens from that mark on as they stand.
    inline bool
    expr_cut_marks(
        const std::vector<expr_token>& _tokens,
        const expr_text_parts&         _parts,
        expr_mark_reader&              _reader,
        std::vector<expr_token>&       _term,
        expr_error&                    _error
    )
    {
        std::size_t depth = 0;
        bool        fine  = true;

        _reader.stop = _parts.follow;

        for (std::size_t i = _parts.begin; i < _parts.follow; ++i)
        {
            const expr_token& token = _tokens[i];

            // a mark: a name and a colon first in a bracket
            if ( (fine)                                                   &&
                 (depth > 0)                                              &&
                 (i > _parts.begin)                                       &&
                 ( (_tokens[i - 1].kind == expr_token_kind::open)   ||
                   (_tokens[i - 1].kind == expr_token_kind::comma)  ||
                   (_tokens[i - 1].kind == expr_token_kind::semicolon) )  &&
                 (token.kind == expr_token_kind::name)                    &&
                 (i + 1 < _parts.follow)                                  &&
                 (_tokens[i + 1].kind == expr_token_kind::symbol)         &&
                 (_tokens[i + 1].text == ":") )
            {
                expr_error found;

                _reader.next = i;

                const bool read = _reader.declaration(found);

                // its domain, then the item's end: cut to its name
                if ( (read) &&
                     ( (_reader.at_end())                ||
                       (_tokens[_reader.next].kind ==
                            expr_token_kind::comma)      ||
                       (_tokens[_reader.next].kind ==
                            expr_token_kind::semicolon)  ||
                       (_tokens[_reader.next].kind ==
                            expr_token_kind::close) ) )
                {
                    _term.push_back(token);
                    i = _reader.next - 1;

                    continue;
                }

                // a mark read but not a whole item: its next token
                _error = ( (read) ? expr_parse_unexpected(
                                        _tokens[_reader.next].text,
                                        _tokens[_reader.next].offset)
                                  : found );
                fine   = false;
            }

            if (token.kind == expr_token_kind::open)
            {
                ++depth;
            }
            else if ( (token.kind == expr_token_kind::close) &&
                      (depth > 0) )
            {
                --depth;
            }

            _term.push_back(token);
        }

        return fine;
    }

    // 3.7.6
    // expr_parse_text
    //   function: the term of the text whose tokens are _tokens, _end the
    // offset of its end, as _syntax's places find it; where _declaring, its
    // declarations read into _declared, else each found unexpected. The
    // errors, first met first: the declarations' before the term, each at
    // its token; then the first of its variables' places', read with its
    // tokens, as a token no class fits is found before the term's errors;
    // then the term's; then those after it.
    // An operand missing at the term's end, where a semicolon or the word
    // ends it, is missing before that. Without _declaring, a declaration
    // found is unexpected at its first mark, after any error of the term.
    inline expr_result<expr_term>
    expr_parse_text(
        const std::vector<expr_token>& _tokens,
        const expr_syntax&             _syntax,
        std::size_t                    _end,
        bool                           _declaring,
        expr_declarations&             _declared
    )
    {
        const expr_text_parts parts  = expr_text_parts_of(_tokens, _syntax);
        expr_mark_reader      reader(_tokens, _syntax.redeclaration);
        expr_error            error;

        reader.end = _end;

        // the declarations before the term, each before its semicolon
        for (std::size_t k = 0;
             ( (_declaring)                   &&
               (k < parts.semicolons.size())  &&
               (parts.semicolons[k] < parts.begin) );
             ++k)
        {
            const std::size_t from = ( (k == 0) ? 0
                                                : parts.semicolons[k - 1] + 1 );

            if (!reader.list(from,
                             parts.semicolons[k],
                             _tokens[parts.semicolons[k]].offset,
                             " before ';'",
                             error))
            {
                return err<expr_term, expr_error>(error);
            }
        }

        std::vector<expr_token> term;
        expr_error              marked;
        bool                    fine  = true;
        const std::size_t       until = ( (parts.follow < parts.last)
                                              ? _tokens[parts.follow].offset
                                              : _end );

        // the declarations at the variables' places, cut to their names
        if ( (_declaring) &&
             ((_syntax.declarations & expr_declare_inline) != 0u) )
        {
            reader.end   = until;
            reader.place = ( (parts.follow < parts.last)
                                 ? " before '" + _tokens[parts.follow].text +
                                       "'"
                                 : std::string(" at the end") );
            fine         = expr_cut_marks(_tokens,
                                        parts,
                                        reader,
                                        term,
                                        marked);
        }
        else
        {
            term.assign(_tokens.begin() +
                            static_cast<std::ptrdiff_t>(parts.begin),
                        _tokens.begin() +
                            static_cast<std::ptrdiff_t>(parts.follow));
        }

        expr_result<expr_term> read = expr_parse_core(term, _syntax, until);

        // an operand missing at the term's end: before what ends it
        if ( (read.is_err())                                        &&
             (read.error().status == expr_status::missing_operand)  &&
             (read.error().offset == until)                         &&
             (parts.follow < parts.last) )
        {
            read = err<expr_term, expr_error>(
                expr_error(expr_status::missing_operand,
                           until,
                           "an operand is missing before '" +
                               _tokens[parts.follow].text + "'"));
        }

        // a mark's error, read with the tokens: before the term's, as a
        // token no class fits is
        if (!fine)
        {
            return err<expr_term, expr_error>(marked);
        }

        if (read.is_err())
        {
            return read;
        }

        // a declaration where none is read: unexpected at its first mark
        if (!_declaring)
        {
            return ( (parts.mark < parts.last)
                         ? err<expr_term, expr_error>(
                               expr_parse_unexpected(
                                   _tokens[parts.mark].text,
                                   _tokens[parts.mark].offset))
                         : read );
        }

        // the declarations after the term, or a semicolon no place reads
        if (parts.listed)
        {
            if (!reader.list(parts.after,
                             parts.last,
                             _end,
                             " at the end",
                             error))
            {
                return err<expr_term, expr_error>(error);
            }
        }
        else if (parts.follow < parts.last)
        {
            return err<expr_term, expr_error>(
                expr_parse_unexpected(_tokens[parts.follow].text,
                                      _tokens[parts.follow].offset));
        }

        _declared = reader.declared;

        return read;
    }

NS_END  // internal


//==============================================================================
// 4.  THE ENTRIES, DEFINED
//==============================================================================

// 4.1
// expr_parse_tokens
//   function: 1.1's, defined.
D_NODISCARD D_MATH_EXPR_FN expr_result<expr_term>
expr_parse_tokens(
    const std::vector<expr_token>& _tokens,
    const expr_syntax&             _syntax
)
{
    std::size_t end = 0;

    // the end: an end token's place, or past the last token's text
    for (std::size_t i = 0; i < _tokens.size(); ++i)
    {
        if (_tokens[i].kind == expr_token_kind::end)
        {
            end = _tokens[i].offset;

            break;
        }

        end = _tokens[i].offset + _tokens[i].text.size();
    }

    return internal::expr_parse_core(_tokens, _syntax, end);
}

// 4.2
// expr_parse
//   function: 1.2's, defined.
D_NODISCARD D_MATH_EXPR_FN expr_result<expr_term>
expr_parse(
    const std::string& _text,
    const expr_syntax& _syntax
)
{
    const expr_result<std::vector<expr_token> > tokens =
        expr_tokenize(_text, _syntax);

    // a character no token begins with
    if (tokens.is_err())
    {
        return err<expr_term, expr_error>(tokens.error());
    }

    expr_declarations none;

    // the term; a declaration, at any place, unexpected
    return internal::expr_parse_text(tokens.value(),
                                     _syntax,
                                     _text.size(),
                                     false,
                                     none);
}

// 4.3
// expr_parse_declared
//   function: 1.4's, defined.
D_NODISCARD D_MATH_EXPR_FN expr_result<expr_declared_term>
expr_parse_declared(
    const std::string& _text,
    const expr_syntax& _syntax
)
{
    const expr_result<std::vector<expr_token> > tokens =
        expr_tokenize(_text, _syntax);

    // a character no token begins with
    if (tokens.is_err())
    {
        return err<expr_declared_term, expr_error>(tokens.error());
    }

    expr_declarations            declared;
    const expr_result<expr_term> term =
        internal::expr_parse_text(tokens.value(),
                                  _syntax,
                                  _text.size(),
                                  true,
                                  declared);

    return ( (term.is_ok())
                 ? ok<expr_declared_term, expr_error>(
                       expr_declared_term(term.value(),
                                          declared))
                 : err<expr_declared_term, expr_error>(term.error()) );
}

NS_END  // math
NS_END  // djinterp

#endif  // D_INTERNAL_MATH_EXPR_DEFINED

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_PARSE_HPP
