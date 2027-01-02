/*******************************************************************************
* djinterp [tools]                                                      expr.cpp
*
* Integer expressions: tokenizer, recursive-descent parser, evaluator and
* C printer.
*   The parser is one function per precedence level, from | down to the
* unary operators, each building nodes in the expression's flat list and
* returning the index of the node it built - so the tree is a value, copied
* with the sheet that holds it, and nothing points into it.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/expr.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/expr.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>    // std::min
#include <cctype>       // std::isalnum, std::isalpha, std::isdigit,
                        // std::isspace
#include <cstddef>      // std::size_t
#include <string>       // std::string
#include <string_view>  // std::string_view
#include <utility>      // std::move
#include <vector>       // std::vector


namespace bitwisedom
{

namespace
{

// DTokenKind
//   enum: what one token is.
enum class DTokenKind
{
    number,
    name,
    symbol,
    end
};

// DToken
//   struct: one token, with its text and where it began.
struct DToken
{
    DTokenKind  kind  = DTokenKind::end;
    std::string text;
    DU64        value = 0;
    bool        big   = false;  // wider than 64 bits
    std::size_t at    = 0;
};

/**
 * @brief Whether a character may continue a name or a number.
 *
 * @param[in] _character  the character.
 * @return `true` for a letter, a digit or an underscore.
 */
bool
word_character(
    char _character
)
{
    return ( (std::isalnum(static_cast<unsigned char>(_character))) ||
             (_character == '_') );
}

// MAX_DEPTH
//   constant: how deeply expressions may nest before the parser stops; a
// typed expression never comes close, and a pathological one cannot exhaust
// the stack.
const int MAX_DEPTH = 200;

// DParser
//   class: the recursive descent over one text.
class DParser
{
public:
    /**
     * @brief Makes a parser of a text, from its start.
     *
     * @param[in] _text  the text.
     *
     * A parse of a text, from its start.
     */
    explicit
    DParser(
        std::string_view _text
    )
        : m_text(_text)
    {}

    /**
     * @brief Parses the text.
     *
     * @return the expression; a failure, with its error and where it was, for
     *         empty text, an error, or a token left over.
     *
     * The first token, then the expression from its lowest level, `|`; empty
     * text, an error, or a token left over is a failure, its error and where it
     * was.
     */
    DExpression run()
    {
        m_expression = DExpression{};

        // the first token is no token
        if (!m_advance())
        {
            return m_fail_result();
        }

        // empty text is not an expression
        if (m_current.kind == DTokenKind::end)
        {
            m_error    = "the expression is empty";
            m_error_at = 0;

            return m_fail_result();
        }

        const int root = m_parse_or(0);

        // no expression
        if (root < 0)
        {
            return m_fail_result();
        }

        // a token left over
        if (m_current.kind != DTokenKind::end)
        {
            m_error    = "unexpected '" + m_current.text + "'";
            m_error_at = m_current.at;

            return m_fail_result();
        }

        m_expression.root = root;

        return m_expression;
    }

private:
    /**
     * @brief Makes the failed parse's result.
     *
     * @return an expression with no nodes, and the error that stopped the
     *         parse.
     *
     * An expression with no nodes, and the error that stopped the parse.
     */
    DExpression m_fail_result()
    {
        DExpression failed;
        failed.error    = m_error;
        failed.error_at = m_error_at;

        return failed;
    }

    /**
     * @brief Keeps why the parse failed, where the first error said.
     *
     * @param[in] _message  why.
     * @param[in] _at       where, as an offset in the text.
     * @return `false`, so that a parser returns it.
     *
     * Only the first error is kept: it is the one reported.
     */
    bool m_fail(
        const std::string& _message,
        std::size_t        _at
    )
    {
        // the first error is the one reported
        if (m_error.empty())
        {
            m_error    = _message;
            m_error_at = _at;
        }

        return false;
    }

    /**
     * @brief Reads the next token into m_current.
     *
     * @return `true` if a token, or the end, was read; `false` for a number
     *         that is not one, or a character that begins no token.
     *
     * Long on purpose: a lexer, a case for each way a token can begin.
     */
    bool m_advance()
    {
        // blanks
        while ( (m_at < m_text.size()) &&
                (std::isspace(static_cast<unsigned char>(m_text[m_at]))) )
        {
            ++m_at;
        }

        m_current    = DToken{};
        m_current.at = m_at;

        // the end
        if (m_at >= m_text.size())
        {
            m_current.kind = DTokenKind::end;

            return true;
        }

        const char first = m_text[m_at];

        // a number runs over every character a C literal may contain
        if (std::isdigit(static_cast<unsigned char>(first)))
        {
            const std::size_t start = m_at;

            // a number's characters, digit separators among them
            while ( (m_at < m_text.size()) &&
                    ( (word_character(m_text[m_at])) ||
                      (m_text[m_at] == '\'') ) )
            {
                ++m_at;
            }

            m_current.kind = DTokenKind::number;
            m_current.text = std::string(m_text.substr(start,
                                                       m_at - start));

            // any width a sheet can be: the evaluation decides whether it
            // is too wide for the sheet
            const DParsedWide parsed = parse_wide(m_current.text);

            // not a number
            if (!parsed.ok)
            {
                return m_fail("bad number '" + m_current.text + "': " +
                                parsed.error,
                              start);
            }

            m_current.value = parsed.value.low();
            m_current.big   = (parsed.value.highest() >= INTEGER_WIDTH);

            return true;
        }

        // a name
        if ( (std::isalpha(static_cast<unsigned char>(first))) ||
             (first == '_') )
        {
            const std::size_t start = m_at;

            // its characters
            while ( (m_at < m_text.size()) &&
                    (word_character(m_text[m_at])) )
            {
                ++m_at;
            }

            m_current.kind = DTokenKind::name;
            m_current.text = std::string(m_text.substr(start,
                                                       m_at - start));

            return true;
        }

        // the two-character operators first
        if ( (m_at + 1 < m_text.size()) &&
             ( ( (first == '<') &&
                 (m_text[m_at + 1] == '<') ) ||
               ( (first == '>') &&
                 (m_text[m_at + 1] == '>') ) ) )
        {
            m_current.kind = DTokenKind::symbol;
            m_current.text = std::string(m_text.substr(m_at,
                                                       2));
            m_at           += 2;

            return true;
        }

        const std::string singles = "~-+!*/%&^|(),";

        // a one-character symbol
        if (singles.find(first) != std::string::npos)
        {
            m_current.kind = DTokenKind::symbol;
            m_current.text = std::string(1,
                                         first);
            ++m_at;

            return true;
        }

        return m_fail(std::string("unexpected character '") + first + "'",
                      m_at);
    }

    /**
     * @brief Whether the current token is a symbol.
     *
     * @param[in] _text  the symbol's spelling.
     * @return `true` if it is the symbol so spelled.
     */
    bool m_is_symbol(
        const char* _text
    ) const
    {
        return ( (m_current.kind == DTokenKind::symbol) &&
                 (m_current.text == _text) );
    }

    /**
     * @brief Adds a node at the end of the expression's nodes.
     *
     * @param[in] _op    its operator.
     * @param[in] _args  its operands' indices.
     * @return its index.
     */
    int m_add_node(
        DExprOp          _op,
        std::vector<int> _args
    )
    {
        DExprNode node;
        node.op   = _op;
        node.args = std::move(_args);
        m_expression.nodes.push_back(std::move(node));

        return static_cast<int>(m_expression.nodes.size()) - 1;
    }

    /**
     * @brief Parses one left-associative level: operands from the next level,
     *        joined by any of the level's operators.
     *
     * @param[in] _depth      how deeply the parse is nested.
     * @param[in] _operators  the level's operators, as spelled and as nodes.
     * @param[in] _next       the next level's parse.
     * @return the node's index; -1 when the parse fails.
     *
     * one left-associative level: operands from _next, joined by any of the
     * level's operators.
     */
    template<typename Next>
    int m_binary_level(
        int                                                 _depth,
        const std::vector<std::pair<const char*, DExprOp>>& _operators,
        Next                                                _next
    )
    {
        int left = _next(_depth);

        // each operator of the level, joining operands from the left
        while (left >= 0)
        {
            const std::pair<const char*, DExprOp>* matched = nullptr;

            // each of the level's operators
            for (const std::pair<const char*, DExprOp>& each : _operators)
            {
                // the current token
                if (m_is_symbol(each.first))
                {
                    matched = &each;
                }
            }

            // no operator of this level: the operand stands alone
            if (matched == nullptr)
            {
                break;
            }

            // no token after it
            if (!m_advance())
            {
                return -1;
            }

            const int right = _next(_depth);

            // no right operand
            if (right < 0)
            {
                return -1;
            }

            left = m_add_node(matched->second,
                              { left, right });
        }

        return left;
    }

    /**
     * @brief Parses `|`, the lowest level, over `^`.
     *
     * @param[in] _depth  how deeply the parse is nested.
     * @return the node's index; -1 when the parse fails.
     */
    int m_parse_or(
        int _depth
    )
    {
        return m_binary_level(_depth,
                              { { "|", DExprOp::bit_or } },
                              [this](int _d) { return m_parse_xor(_d); });
    }

    /**
     * @brief Parses `^`, over `&`.
     *
     * @param[in] _depth  how deeply the parse is nested.
     * @return the node's index; -1 when the parse fails.
     */
    int m_parse_xor(
        int _depth
    )
    {
        return m_binary_level(_depth,
                              { { "^", DExprOp::bit_xor } },
                              [this](int _d) { return m_parse_and(_d); });
    }

    /**
     * @brief Parses `&`, over the shifts.
     *
     * @param[in] _depth  how deeply the parse is nested.
     * @return the node's index; -1 when the parse fails.
     */
    int m_parse_and(
        int _depth
    )
    {
        return m_binary_level(_depth,
                              { { "&", DExprOp::bit_and } },
                              [this](int _d) { return m_parse_shift(_d); });
    }

    /**
     * @brief Parses `<<` and `>>`, over the sums.
     *
     * @param[in] _depth  how deeply the parse is nested.
     * @return the node's index; -1 when the parse fails.
     */
    int m_parse_shift(
        int _depth
    )
    {
        return m_binary_level(_depth,
                              { { "<<", DExprOp::shift_left },
                                { ">>", DExprOp::shift_right } },
                              [this](int _d) { return m_parse_sum(_d); });
    }

    /**
     * @brief Parses `+` and `-`, over the products.
     *
     * @param[in] _depth  how deeply the parse is nested.
     * @return the node's index; -1 when the parse fails.
     */
    int m_parse_sum(
        int _depth
    )
    {
        return m_binary_level(_depth,
                              { { "+", DExprOp::add },
                                { "-", DExprOp::subtract } },
                              [this](int _d) { return m_parse_product(_d); });
    }

    /**
     * @brief Parses `*`, `/` and `%`, over the unary operators.
     *
     * @param[in] _depth  how deeply the parse is nested.
     * @return the node's index; -1 when the parse fails.
     */
    int m_parse_product(
        int _depth
    )
    {
        return m_binary_level(_depth,
                              { { "*", DExprOp::multiply },
                                { "/", DExprOp::divide },
                                { "%", DExprOp::modulo } },
                              [this](int _d) { return m_parse_unary(_d); });
    }

    /**
     * @brief Parses a unary operator, or a primary.
     *
     * @param[in] _depth  how deeply the parse is nested.
     * @return the node's index; -1 when the parse fails.
     *
     * `~`, `-` or `+` before an operand, which may itself be one; anything else
     * is a primary. Each operator nests the parse a level deeper, which
     * MAX_DEPTH stops.
     */
    int m_parse_unary(
        int _depth
    )
    {
        // too deep
        if (_depth > MAX_DEPTH)
        {
            m_fail("the expression nests too deeply",
                   m_current.at);

            return -1;
        }

        DExprOp op       = DExprOp::literal;
        bool    is_unary = true;

        // `~`
        if (m_is_symbol("~"))
        {
            op = DExprOp::complement;
        }
        else if (m_is_symbol("-"))
        {
            op = DExprOp::negate;
        }
        else if (m_is_symbol("!"))
        {
            op = DExprOp::logical_not;
        }
        else if (m_is_symbol("+"))
        {
            // unary plus changes nothing; it is read and dropped
            if (!m_advance())
            {
                return -1;
            }

            return m_parse_unary(_depth + 1);
        }
        else
        {
            is_unary = false;
        }

        // no unary operator: a primary
        if (!is_unary)
        {
            return m_parse_primary(_depth);
        }

        // no token after it
        if (!m_advance())
        {
            return -1;
        }

        const int operand = m_parse_unary(_depth + 1);

        return (operand < 0) ? -1
                             : m_add_node(op,
                                          { operand });
    }

    /**
     * @brief Parses a primary: a number, a name, a call, or a bracketed
     *        expression.
     *
     * @param[in] _depth  how deeply the parse is nested.
     * @return the node's index; -1 when the parse fails.
     *
     * A number; a name, or a call where a `(` follows it; or a bracketed
     * expression.
     */
    int m_parse_primary(
        int _depth
    )
    {
        // a number: a literal
        if (m_current.kind == DTokenKind::number)
        {
            const int node = m_add_node(DExprOp::literal,
                                        {});
            m_expression.nodes[static_cast<std::size_t>(node)].value =
                m_current.value;
            m_expression.nodes[static_cast<std::size_t>(node)].big   =
                m_current.big;
            m_expression.nodes[static_cast<std::size_t>(node)].text  =
                m_current.text;

            return m_advance() ? node : -1;
        }

        // a name, or a call
        if (m_current.kind == DTokenKind::name)
        {
            const std::string name = m_current.text;
            const std::size_t at   = m_current.at;

            // no token after it
            if (!m_advance())
            {
                return -1;
            }

            // a name followed by '(' is a call
            if (m_is_symbol("("))
            {
                return m_parse_call(name,
                                    at,
                                    _depth);
            }

            const int node = m_add_node(DExprOp::name,
                                        {});
            m_expression.nodes[static_cast<std::size_t>(node)].text = name;

            return node;
        }

        // a bracketed expression
        if (m_is_symbol("("))
        {
            // no token after it
            if (!m_advance())
            {
                return -1;
            }

            const int inner = m_parse_or(_depth + 1);

            // no expression inside
            if (inner < 0)
            {
                return -1;
            }

            // not closed
            if (!m_is_symbol(")"))
            {
                m_fail("expected ')'",
                       m_current.at);

                return -1;
            }

            return m_advance() ? inner : -1;
        }

        m_fail((m_current.kind == DTokenKind::end)
                 ? std::string("the expression ends too soon")
                 : "unexpected '" + m_current.text + "'",
               m_current.at);

        return -1;
    }

    /**
     * @brief Parses a call: BIT and MASK take one argument and GENMASK two.
     *
     * @param[in] _name   the function's name.
     * @param[in] _at     where the name began.
     * @param[in] _depth  how deeply the parse is nested.
     * @return the node's index; -1 when the parse fails.
     *
     * BIT and MASK take one argument and GENMASK two; any other name is an
     * unknown function.
     */
    int m_parse_call(
        const std::string& _name,
        std::size_t        _at,
        int                _depth
    )
    {
        // only the three functions the language knows
        std::size_t expected = 0;

        // BIT or MASK: one argument
        if ( (_name == "BIT") ||
             (_name == "MASK") )
        {
            expected = 1;
        }
        else if (_name == "GENMASK")
        {
            expected = 2;
        }
        else
        {
            m_fail("unknown function '" + _name + "'",
                   _at);

            return -1;
        }

        // no token after the `(`
        if (!m_advance())
        {
            return -1;
        }

        std::vector<int> args;

        // each argument, to the `)`
        while (!m_is_symbol(")"))
        {
            const int argument = m_parse_or(_depth + 1);

            // no argument
            if (argument < 0)
            {
                return -1;
            }

            args.push_back(argument);

            // another argument
            if (m_is_symbol(","))
            {
                // no token after the `,`
                if (!m_advance())
                {
                    return -1;
                }
            }
            else if (!m_is_symbol(")"))
            {
                m_fail("expected ',' or ')'",
                       m_current.at);

                return -1;
            }
        }

        // the wrong count
        if (args.size() != expected)
        {
            m_fail(_name + " takes " + format_dec(expected) + " argument" +
                     ((expected == 1) ? "" : "s"),
                   _at);

            return -1;
        }

        const int node = m_add_node(DExprOp::call,
                                    std::move(args));
        m_expression.nodes[static_cast<std::size_t>(node)].text = _name;

        return m_advance() ? node : -1;
    }

    std::string_view m_text;
    std::size_t      m_at       = 0;
    DToken           m_current;
    DExpression      m_expression;
    std::string      m_error;
    std::size_t      m_error_at = 0;
};

/**
 * @brief Shifts left or right, giving zero, and saying so, past 63.
 *
 * @param[in]  _value      the value.
 * @param[in]  _count      the count.
 * @param[in]  _left       whether it is to the left.
 * @param[out] _overshift  receives whether the count passed 63.
 * @return the result.
 *
 * a left or right shift that gives zero, and says so, past 63.
 */
DU64
shift(
    DU64  _value,
    DU64  _count,
    bool  _left,
    bool& _overshift
)
{
    // past 63: zero, and said
    if (_count >= 64)
    {
        _overshift = true;

        return 0;
    }

    const int count = static_cast<int>(_count);

    return _left ? (_value << count)
                 : (_value >> count);
}

/**
 * @brief Evaluates one node, and its operands first, in 64 bits.
 *
 * @param[in]     _expression  the expression.
 * @param[in]     _index       the node's index.
 * @param[in]     _lookup      the names' values.
 * @param[in,out] _result      in,out: the evaluation, its error and whether a
 *                             shift went past 63 bits.
 * @param[out]    _value       the node's value.
 * @return `true` if the node evaluated; `false`, the error in `_result`, if
 *         not.
 *
 * Long on purpose: a dispatch over the node's operator, a case for each.
 */
bool
evaluate_node(
    const DExpression& _expression,
    int                _index,
    const DNameLookup& _lookup,
    DEvaluation&       _result,
    DU64&              _value
)
{
    const DExprNode& node = _expression.nodes[static_cast<std::size_t>(_index)];
    DU64             a    = 0;
    DU64             b    = 0;

    // operands first; a failure anywhere fails the whole
    if ( (!node.args.empty()) &&
         (!evaluate_node(_expression,
                         node.args[0],
                         _lookup,
                         _result,
                         a)) )
    {
        return false;
    }

    // the second operand
    if ( (node.args.size() > 1) &&
         (!evaluate_node(_expression,
                         node.args[1],
                         _lookup,
                         _result,
                         b)) )
    {
        return false;
    }

    // each operator
    switch (node.op)
    {
        case DExprOp::literal:
            // a literal past 64 bits
            if (node.big)
            {
                _result.error = node.text + " does not fit in 64 bits";

                return false;
            }

            _value = node.value;

            return true;

        case DExprOp::name:
        {
            std::string error;

            // a name the lookup does not know
            if (!_lookup(node.text,
                         _value,
                         error))
            {
                _result.error = error.empty()
                                    ? "unknown name '" + node.text + "'"
                                    : error;

                return false;
            }

            return true;
        }

        case DExprOp::call:
            // BIT, MASK or GENMASK
            if (node.text == "BIT")
            {
                _value = shift(1u,
                               a,
                               true,
                               _result.overshift);
            }
            else if (node.text == "MASK")
            {
                _value = (a >= 64) ? ~DU64(0)
                                   : ((DU64(1) << a) - 1u);
            }
            else
            {
                // GENMASK(high, low): bits low through high
                if ( (a >= 64) ||
                     (b > a) )
                {
                    _result.error = "GENMASK wants high >= low, both below 64";

                    return false;
                }

                _value = range_mask(static_cast<int>(b),
                                    static_cast<int>(a - b + 1));
            }

            return true;

        case DExprOp::negate:
            _value = ~a + 1u;

            return true;

        case DExprOp::complement:
            _value = ~a;

            return true;

        case DExprOp::logical_not:
            _value = (a == 0) ? 1u : 0u;

            return true;

        case DExprOp::multiply:
            _value = a * b;

            return true;

        case DExprOp::add:
            _value = a + b;

            return true;

        case DExprOp::subtract:
            _value = a - b;

            return true;

        case DExprOp::bit_and:
            _value = a & b;

            return true;

        case DExprOp::bit_xor:
            _value = a ^ b;

            return true;

        case DExprOp::bit_or:
            _value = a | b;

            return true;

        case DExprOp::shift_left:
            _value = shift(a,
                           b,
                           true,
                           _result.overshift);

            return true;

        case DExprOp::shift_right:
            _value = shift(a,
                           b,
                           false,
                           _result.overshift);

            return true;

        case DExprOp::divide:
        case DExprOp::modulo:
            // division by zero
            if (b == 0)
            {
                _result.error = "division by zero";

                return false;
            }

            _value = (node.op == DExprOp::divide) ? (a / b)
                                                  : (a % b);

            return true;
    }

    return false;
}

/**
 * @brief Evaluates one node, and its operands first, over sets of bits.
 *
 * @param[in]     _expression  the expression.
 * @param[in]     _index       the node's index.
 * @param[in]     _lookup      the names' values.
 * @param[in]     _width       the sheet's width, which shifts and masks stop
 *                             at.
 * @param[in,out] _result      in,out: the evaluation, its error and whether a
 *                             shift went past the width.
 * @param[out]    _value       the node's value.
 * @return `true` if the node evaluated; `false`, the error in `_result`, if
 *         not.
 *
 * A count, an index or a divisor must be an integer, 64 bits or fewer, and so
 * must one side of a product.
 *
 * Long on purpose: a dispatch over the node's operator, a case for each.
 */
bool
evaluate_wide_node(
    const DExpression& _expression,
    int                _index,
    const DWideLookup& _lookup,
    int                _width,
    DWideEvaluation&   _result,
    DWide&             _value
)
{
    const DExprNode& node = _expression.nodes[static_cast<std::size_t>(_index)];
    DWide            a;
    DWide            b;

    // the first operand
    if ( (!node.args.empty()) &&
         (!evaluate_wide_node(_expression,
                              node.args[0],
                              _lookup,
                              _width,
                              _result,
                              a)) )
    {
        return false;
    }

    // the second operand
    if ( (node.args.size() > 1) &&
         (!evaluate_wide_node(_expression,
                              node.args[1],
                              _lookup,
                              _width,
                              _result,
                              b)) )
    {
        return false;
    }

    // integer: an operand that must be an integer - a count, an index, a
    // divisor
    auto integer = [&_result](const DWide& _operand,
                              const char*  _what,
                              DU64&        _out)
    {
        // past bit 63: not an integer
        if (_operand.highest() >= INTEGER_WIDTH)
        {
            _result.error = std::string(_what) + " must be an integer, not a "
                            "set of bits past bit 63";

            return false;
        }

        _out = _operand.low();

        return true;
    };

    const DU64 width = static_cast<DU64>(_width);
    DU64       n     = 0;
    DU64       m     = 0;

    // each operator
    switch (node.op)
    {
        case DExprOp::literal:
            _value = parse_wide(node.text).value;

            return true;

        case DExprOp::name:
        {
            std::string error;

            // a name the lookup does not know
            if (!_lookup(node.text,
                         _value,
                         error))
            {
                _result.error = error.empty()
                                    ? "unknown name '" + node.text + "'"
                                    : error;

                return false;
            }

            return true;
        }

        case DExprOp::call:
            // an argument that is no integer
            if (!integer(a,
                         "an argument",
                         n))
            {
                return false;
            }

            // BIT
            if (node.text == "BIT")
            {
                // past the width
                if (n >= width)
                {
                    _result.error = "BIT(" + format_dec(n) + ") is past the " +
                                    format_dec(width) + "-bit width";

                    return false;
                }

                _value = DWide::bit(static_cast<int>(n));
            }
            else if (node.text == "MASK")
            {
                _value = DWide::run(0,
                                    static_cast<int>(std::min(n,
                                                              width)));
            }
            else
            {
                // GENMASK's high below its low, or past the width
                if ( (!integer(b,
                               "an argument",
                               m))  ||
                     (n >= width)   ||
                     (m > n) )
                {
                    // said once
                    if (_result.error.empty())
                    {
                        _result.error = "GENMASK wants high >= low, both "
                                        "below " + format_dec(width);
                    }

                    return false;
                }

                _value = DWide::run(static_cast<int>(m),
                                    static_cast<int>(n - m + 1));
            }

            return true;

        case DExprOp::negate:
            _value = negate(a,
                            _width);

            return true;

        case DExprOp::complement:
            _value = complement(a,
                                _width);

            return true;

        case DExprOp::logical_not:
            _value = a.any() ? DWide() : DWide(1u);

            return true;

        case DExprOp::add:
            _value = add(a,
                         b,
                         _width);

            return true;

        case DExprOp::subtract:
            _value = subtract(a,
                              b,
                              _width);

            return true;

        case DExprOp::bit_and:
            _value = a & b;

            return true;

        case DExprOp::bit_xor:
            _value = a ^ b;

            return true;

        case DExprOp::bit_or:
            _value = a | b;

            return true;

        case DExprOp::multiply:
            // one side an integer: the other multiplied by it
            if (b.highest() < INTEGER_WIDTH)
            {
                _value = multiply(a,
                                  b.low(),
                                  _width);
            }
            else if (a.highest() < INTEGER_WIDTH)
            {
                _value = multiply(b,
                                  a.low(),
                                  _width);
            }
            else
            {
                _result.error = "a product needs one side that is an "
                                "integer";

                return false;
            }

            return true;

        case DExprOp::shift_left:
        case DExprOp::shift_right:
            // a count that is no integer
            if (!integer(b,
                         "a shift's count",
                         n))
            {
                return false;
            }

            // past the width: zero, and said
            if (n >= width)
            {
                _result.overshift = true;
                _value            = DWide();

                return true;
            }

            _value = (node.op == DExprOp::shift_left)
                         ? shift_left(a,
                                      static_cast<int>(n),
                                      _width)
                         : shift_right(a,
                                       static_cast<int>(n));

            return true;

        case DExprOp::divide:
        case DExprOp::modulo:
            // a dividend or a divisor that is no integer
            if ( (!integer(a,
                           "a dividend",
                           n)) ||
                 (!integer(b,
                           "a divisor",
                           m)) )
            {
                return false;
            }

            // division by zero
            if (m == 0)
            {
                _result.error = "division by zero";

                return false;
            }

            _value = DWide((node.op == DExprOp::divide) ? (n / m)
                                                        : (n % m));

            return true;
    }

    return false;
}

/**
 * @brief The C spelling of a binary operator.
 *
 * @param[in] _op  the operator.
 * @return its spelling; "?" for an operator that is not binary.
 */
const char*
binary_text(
    DExprOp _op
)
{
    // each binary operator's spelling
    switch (_op)
    {
        case DExprOp::multiply:    return "*";
        case DExprOp::divide:      return "/";
        case DExprOp::modulo:      return "%";
        case DExprOp::add:         return "+";
        case DExprOp::subtract:    return "-";
        case DExprOp::shift_left:  return "<<";
        case DExprOp::shift_right: return ">>";
        case DExprOp::bit_and:     return "&";
        case DExprOp::bit_xor:     return "^";
        case DExprOp::bit_or:      return "|";
        default:                   return "?";
    }
}

/**
 * @brief Whether a chain of one operator may drop its inner parentheses on both
 *        sides.
 *
 * @param[in] _op  the operator.
 * @return `true` for `|`, `^`, `&`, `+` and `*`; subtraction and division drop
 *         them on the left only, as C groups them.
 */
bool
associative(
    DExprOp _op
)
{
    return ( (_op == DExprOp::bit_or)   ||
             (_op == DExprOp::bit_and)  ||
             (_op == DExprOp::bit_xor)  ||
             (_op == DExprOp::add)      ||
             (_op == DExprOp::multiply) );
}

/**
 * @brief Prints the operands of a run of one operator, left to right.
 *
 * @param[in]     _expression  the expression.
 * @param[in]     _index       the node's index.
 * @param[in]     _op          the operator.
 * @param[in]     _print       prints an operand.
 * @param[in,out] _parts       the operands printed, added to.
 *
 * the operands of a run of one operator, left to right, each printed by _print;
 * operands of another operator are printed whole.
 */
template<typename Print>
void
chain(
    const DExpression&        _expression,
    int                       _index,
    DExprOp                   _op,
    const Print&              _print,
    std::vector<std::string>& _parts
)
{
    const DExprNode& node = _expression.nodes[static_cast<std::size_t>(_index)];

    // each operand
    for (std::size_t i = 0; i < node.args.size(); ++i)
    {
        const int        operand = node.args[i];
        const DExprNode& inner   =
            _expression.nodes[static_cast<std::size_t>(operand)];
        const bool       flatten = ( (inner.op == _op) &&
                                     ( (i == 0) ||
                                       (associative(_op)) ) );

        // the same operator, in a chain: flattened
        if (flatten)
        {
            chain(_expression,
                  operand,
                  _op,
                  _print,
                  _parts);
        }
        else
        {
            _parts.push_back(_print(operand));
        }
    }

    return;
}

/**
 * @brief Prints one node.
 *
 * @param[in] _expression  the expression.
 * @param[in] _index       the node's index.
 * @param[in] _names       prints a name.
 * @param[in] _literals    prints a number.
 * @param[in] _lookup      finds a name's value, for folding.
 * @param[in] _count       whether it is a shift's right operand, which keeps
 *                         its spelling and takes no suffix.
 * @return the text.
 *
 * prints one node; _count marks a shift's right operand, which keeps its
 * spelling and takes no suffix.
 *
 * Long on purpose: a dispatch over the node's kind, a case for each.
 */
std::string
print_node(
    const DExpression&     _expression,
    int                    _index,
    const DNamePrinter&    _names,
    const DLiteralPrinter& _literals,
    const DNameLookup&     _lookup,
    bool                   _count
)
{
    const DExprNode& node = _expression.nodes[static_cast<std::size_t>(_index)];

    // operand: prints one operand of this node
    auto operand = [&](std::size_t _which,
                       bool        _is_count)
    {
        return print_node(_expression,
                          node.args[_which],
                          _names,
                          _literals,
                          _lookup,
                          _is_count);
    };

    // each kind of node
    switch (node.op)
    {
        case DExprOp::literal:
            return _count ? format_dec(node.value)
                          : _literals(node.value);

        case DExprOp::name:
            return _names(node.text);

        case DExprOp::call:
        {
            DEvaluation scratch;
            DU64        value = 0;

            // a call folds to the literal it makes; a failure keeps the call
            if (evaluate_node(_expression,
                              _index,
                              _lookup,
                              scratch,
                              value))
            {
                return _literals(value);
            }

            std::string text = node.text + "(";

            // each argument, after a comma
            for (std::size_t i = 0; i < node.args.size(); ++i)
            {
                text += ((i == 0) ? "" : ", ") + operand(i,
                                                         true);
            }

            return text + ")";
        }

        case DExprOp::negate:
            return "(-" + operand(0,
                                  false) + ")";

        case DExprOp::complement:
            return "(~" + operand(0,
                                  false) + ")";

        case DExprOp::logical_not:
            return "(!" + operand(0,
                                  false) + ")";

        default:
            break;
    }

    const bool shifting = ( (node.op == DExprOp::shift_left) ||
                            (node.op == DExprOp::shift_right) );

    // a chain of one operator reads as one parenthesized list
    if (!shifting)
    {
        std::vector<std::string> parts;

        chain(_expression,
              _index,
              node.op,
              [&](int _operand)
              {
                  return print_node(_expression,
                                    _operand,
                                    _names,
                                    _literals,
                                    _lookup,
                                    false);
              },
              parts);

        std::string text = "(";

        // each part, the operator between
        for (std::size_t i = 0; i < parts.size(); ++i)
        {
            text += (i == 0) ? "" : std::string(" ") +
                                        binary_text(node.op) + " ";
            text += parts[i];
        }

        return text + ")";
    }

    return "(" + operand(0,
                         false) + " " + binary_text(node.op) + " " +
           operand(1,
                   shifting) + ")";
}

/**
 * @brief Gathers the names below one node, in order.
 *
 * @param[in]     _expression  the expression.
 * @param[in]     _index       the node's index.
 * @param[in,out] _names       the names, added to.
 */
void
collect_names(
    const DExpression&        _expression,
    int                       _index,
    std::vector<std::string>& _names
)
{
    const DExprNode& node = _expression.nodes[static_cast<std::size_t>(_index)];

    // a name
    if (node.op == DExprOp::name)
    {
        _names.push_back(node.text);
    }

    // each argument's names
    for (int argument : node.args)
    {
        collect_names(_expression,
                      argument,
                      _names);
    }

    return;
}

}  // anonymous namespace

/*
parse_expression
  The text made logical first: a backslash before a newline, CRLF or LF, is a
space, as the C preprocessor's continuation is; then one DParser over it.
*/
DExpression
parse_expression(
    std::string_view _text
)
{
    // a C continuation - a backslash before CRLF or LF - is taken as well
    // as ordinary spaces and newlines: the logical expression is parsed
    std::string logical;
    logical.reserve(_text.size());
    // each character
    for (std::size_t i = 0; i < _text.size(); ++i)
    {
        // a backslash
        if (_text[i] == '\\')
        {
            std::size_t next = i + 1;
            // a CR
            if ( (next < _text.size()) &&
                 (_text[next] == '\r') )
            {
                ++next;
            }

            // an LF after it: a continuation, read as a space
            if ( (next < _text.size()) &&
                 (_text[next] == '\n') )
            {
                logical.push_back(' ');
                i = next;
                continue;
            }
        }

        logical.push_back(_text[i]);
    }
    DParser reader(logical);

    return reader.run();
}

/*
referenced_names
  Each name node, depth first, from the root; none for an expression that did
not parse.
*/
std::vector<std::string>
referenced_names(
    const DExpression& _expression
)
{
    std::vector<std::string> names;

    // an expression that parsed
    if (_expression.ok())
    {
        collect_names(_expression,
                      _expression.root,
                      names);
    }

    return names;
}

/*
evaluate
  evaluate_node from the root; an expression that did not parse fails with its
error.
*/
DEvaluation
evaluate(
    const DExpression& _expression,
    const DNameLookup& _lookup
)
{
    DEvaluation result;

    // not parsed
    if (!_expression.ok())
    {
        result.error = _expression.error;

        return result;
    }

    DU64 value = 0;

    result.ok    = evaluate_node(_expression,
                                 _expression.root,
                                 _lookup,
                                 result,
                                 value);
    result.value = value;

    return result;
}

/*
evaluate_wide
  evaluate_wide_node from the root, the value held to the width; an expression
that did not parse fails with its error.
*/
DWideEvaluation
evaluate_wide(
    const DExpression& _expression,
    const DWideLookup& _lookup,
    int                _width
)
{
    DWideEvaluation result;

    // not parsed
    if (!_expression.ok())
    {
        result.error = _expression.error;

        return result;
    }

    DWide value;

    result.ok = evaluate_wide_node(_expression,
                                   _expression.root,
                                   _lookup,
                                   _width,
                                   result,
                                   value);
    value.trim(_width);
    result.value = value;

    return result;
}

/*
print_c
  print_node from the root; nothing for an expression that did not parse.
*/
std::string
print_c(
    const DExpression&     _expression,
    const DNamePrinter&    _names,
    const DLiteralPrinter& _literals,
    const DNameLookup&     _lookup
)
{
    // not parsed
    if (!_expression.ok())
    {
        return std::string();
    }

    return print_node(_expression,
                      _expression.root,
                      _names,
                      _literals,
                      _lookup,
                      false);
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
