/*******************************************************************************
* djinterp [tools]                                                      expr.hpp
*
* Integer expressions over symbols, as a C macro body spells them.
*   A symbol defined by an expression - `READ | WRITE`, `~MODE & 0xFF`,
* `GENMASK(7, 4)` - keeps its form all the way to the generated header,
* where it becomes `#define D_RW (D_READ | D_WRITE)`. So an expression is
* parsed once into a tree that can be evaluated against the sheet and
* printed back as C with every name replaced by its full macro name.
*   THE LANGUAGE is C's integer operators at C's precedence - unary `~ - + !`,
* then `* / %`, `+ -`, `<< >>`, `&`, `^`, `|` - over integer literals in
* every base C has (bits.hpp's parse_integer reads them), names, parentheses,
* and three functions: BIT(n), MASK(w) and GENMASK(high, low).
*   ARITHMETIC is unsigned and 64 bits wide, and wraps. A shift by 64 or more
* gives zero rather than C's undefined behaviour, and is reported; a division
* by zero is an error.
*   A SHEET WIDER THAN AN INTEGER evaluates its expressions over sets of bits
* instead (evaluate_wide): the bitwise operators, addition, subtraction and
* negation within the sheet's width, a literal of any width, BIT(n) past
* bit 63; a product or a shift needs one integer side, and a quotient two.
*   NOTHING HERE THROWS: a malformed expression is a parse result with an
* error and the position it was found at.
*
* HOW TO USE
* ----------
*   parse_expression turns text into an expression, or an error and its place;
* evaluate gives its value, each name looked up through a DNameLookup,
* evaluate_wide its bits for a sheet wider than an integer; print_c writes it
* back as C with each name its macro name; referenced_names lists the names it
* uses.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The language and its
* arithmetic are fixed, as the description says.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 the file is empty rather
* than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of bitwisedom's
* is.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/bitwisedom/expr.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TREE
    --------
    1.  DExprOp
         1.  DExprOp
    2.  DExprNode
         1.  DExprNode
    3.  expression
         1.  DExpression
2.  OPERATIONS
    ----------
    1.  Parsing
    2.  Evaluation
         1.  DNameLookup
         2.  DEvaluation
         3.  DWideLookup
    3.  Printing
         1.  DLiteralPrinter
         2.  DNamePrinter
*/

#ifndef DJINTERP_TOOLS_BITWISEDOM_EXPR_HPP
#define DJINTERP_TOOLS_BITWISEDOM_EXPR_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <functional>   // std::function
#include <string>       // std::string
#include <string_view>  // std::string_view
#include <vector>       // std::vector
// djinterp
#include "../../cpp/djinterp.hpp"  // framework root
// bitwisedom
#include "./bits.hpp"  // DU64


namespace bitwisedom
{


//==============================================================================
// 1.  THE TREE
//==============================================================================

// 1.1    DExprOp
//------------------------------------------------------------------------------
// 1.1.1
// DExprOp
//   enum: what one node of an expression does.
enum class DExprOp : int
{
    literal,
    name,
    call,
    negate,
    complement,
    logical_not,
    multiply,
    divide,
    modulo,
    add,
    subtract,
    shift_left,
    shift_right,
    bit_and,
    bit_xor,
    bit_or
};

// 1.2    DExprNode
//------------------------------------------------------------------------------
// 1.2.1
// DExprNode
//   struct: one node. `text` is a literal's spelling or a name; `args` are
// indices of the operands within the expression's node list.
struct DExprNode
{
    DExprOp          op    = DExprOp::literal;
    DU64             value = 0;
    bool             big   = false;  // a literal wider than 64 bits
    std::string      text;
    std::vector<int> args;
};

// 1.3    expression
//------------------------------------------------------------------------------
// 1.3.1
// DExpression
//   struct: a parsed expression - its nodes, the root's index, and the
// error that stopped the parse, if one did (then `root` is -1).
struct DExpression
{
    std::vector<DExprNode> nodes;
    int                    root     = -1;
    std::string            error;
    std::size_t            error_at = 0;

    /**
     * @brief Says whether the parse succeeded: the root is a node's index.
     *
     * @return whether it did.
     */
    D_NODISCARD
    bool ok() const
    {
        return (root >= 0);
    }
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Parsing
//------------------------------------------------------------------------------
/**
 * @brief Parses an expression.
 *
 * @param[in] _text  the expression's text.
 * @return the tree, or `ok() == false` with the error and its position. An
 *         empty text is an error: there is nothing to evaluate.
 */
D_NODISCARD
DExpression
parse_expression(
    std::string_view _text
);

/**
 * @brief Lists every name an expression refers to, in order of appearance.
 *
 * @param[in] _expression  the expression.
 * @return the names; none for an expression that did not parse.
 */
D_NODISCARD
std::vector<std::string>
referenced_names(
    const DExpression& _expression
);

// 2.2    Evaluation
//------------------------------------------------------------------------------
// 2.2.1
// DNameLookup
//   type: resolves a name to its value; returns false and sets the message
// when it cannot.
using DNameLookup = std::function<bool(const std::string& _name,
                                       DU64&              _value,
                                       std::string&       _error)>;

// 2.2.2
// DEvaluation
//   struct: what came of evaluating an expression.
struct DEvaluation
{
    bool        ok        = false;
    DU64        value     = 0;
    bool        overshift = false;
    std::string error;
};

/**
 * @brief Evaluates a parsed expression.
 *
 * @param[in] _expression  a parsed expression; one that failed to parse
 *                         evaluates to its parse error.
 * @param[in] _lookup      resolves each name the expression uses.
 * @return the 64-bit value, or `ok == false` and why: an unknown name, a
 *         division by zero, or the parse error. `overshift` reports a shift
 *         by 64 or more, which gave zero.
 */
D_NODISCARD
DEvaluation
evaluate(
    const DExpression& _expression,
    const DNameLookup& _lookup
);

// 2.2.3
// DWideLookup
//   type: what an evaluation over sets of bits asks a name's value of: `true`
// with the value, or `false` with why.
using DWideLookup = std::function<bool(const std::string& _name,
                                       DWide&             _value,
                                       std::string&       _error)>;

// DWideEvaluation
//   struct: the result of an evaluation over sets of bits: the value, whether a
// shift went past 63 bits, or why there is none.
struct DWideEvaluation
{
    bool        ok        = false;
    DWide       value;
    bool        overshift = false;
    std::string error;
};

/**
 * @brief Evaluates a parsed expression over sets of bits, within a width.
 *
 * @param[in] _expression  the tree.
 * @param[in] _lookup      resolves names to their bits.
 * @param[in] _width       the sheet's width: complements, negations and
 *                         sums are taken within it, and the result is cut
 *                         to it.
 * @return the bits, or an error: an unknown name, a product of two values
 *         wider than an integer, a quotient of any, BIT or GENMASK past
 *         the width. `overshift` reports a shift past the width.
 */
D_NODISCARD
DWideEvaluation
evaluate_wide(
    const DExpression& _expression,
    const DWideLookup& _lookup,
    int                _width
);

// 2.3    Printing
//------------------------------------------------------------------------------
// 2.3.1
// DLiteralPrinter
//   type: prints a literal the way the generated header wants it.
using DLiteralPrinter = std::function<std::string(DU64 _value)>;

// 2.3.2
// DNamePrinter
//   type: prints a name: a symbol's local name becomes its macro name.
using DNamePrinter = std::function<std::string(const std::string& _name)>;

/**
 * @brief Prints an expression back as C.
 *
 * @note Every binary operation is parenthesized, so the result means the
 *       same wherever a macro is expanded. A function call prints as the
 *       literal it evaluates to; a shift's count prints as written.
 *
 * @param[in] _expression  a parsed expression.
 * @param[in] _names       prints each name.
 * @param[in] _literals    prints each literal and each folded call.
 * @param[in] _lookup      resolves names inside a call, to fold it.
 * @return the C text, or the empty string for an expression that did not
 *         parse.
 */
D_NODISCARD
std::string
print_c(
    const DExpression&     _expression,
    const DNamePrinter&    _names,
    const DLiteralPrinter& _literals,
    const DNameLookup&     _lookup
);

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TOOLS_BITWISEDOM_EXPR_HPP
