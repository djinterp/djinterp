/*******************************************************************************
* djinterp [interp]                                                 language.cpp
*
* The command language read, declared in language.hpp: the two readers,
* the separators made tidy, and the parse on expression core v2.
*   The signature is built once, at the first parse, and sealed: core v2's
* table for djinterp.peg's section III, as far as this step goes. A
* command is a custom role on the word's class, which takes the words,
* numbers, strings and blocks after its verb, a block's sequence read by a
* sub-parse; a number and a string are atoms where a command could stand;
* core v2 does the rest.
*   A raw block is the lexer's: where the words since a command began name
* one the caller's resolver gives a `block_end`, the `{` after them is lexed
* with its text, to the brace `block_end` finds, as one RAW token, which
* the command takes as it takes a word.
*
*
* requires:  C++11 <--> C++26
* path:      /src/djinterp/modules/interp/cpp/language.cpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/interp/cpp/language.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::memset, std::strlen
#include <memory>   // std::make_shared
#include <string>   // std::string
#include <utility>  // std::move, std::pair
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/modules/parse/c/diagnostic.h"  // the sink
#include "../../../../../inc/djinterp/modules/parse/c/expr/expr.h"   // core v2
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_INTERP


//==============================================================================
// 1.  THE SCRIPT
//==============================================================================

// DScript::DHeld
//   struct: what a script holds: its tokens, its text, its errors, and the
// term with its root; whether the text ended before what it opened closed.
struct DScript::DHeld
{
    std::vector<DToken>       tokens;
    std::string               text;
    std::vector<DDiagnostic>  errors;
    struct dj_parse_expr_term term;
    re_std::uint32_t          root;
    bool                      incomplete;

    /**
     * @brief Makes an empty term on the heap, with no root yet.
     */
    DHeld()
        : root(D_PARSE_EXPR_NO_NODE),
          incomplete(false)
    {
        d_parse_expr_term_init_heap(&term);
    }

    /**
     * @brief Lets the term's storage go.
     *
     * The term's storage goes with it.
     */
    ~DHeld()
    {
        d_parse_expr_term_release(&term);
    }

    DHeld(
        const DHeld& _other
    ) = delete;

    DHeld& operator=(
        const DHeld& _other
    ) = delete;
};

/*
DScript::DScript
  One DHeld, by make_shared: a copy of the script copies the pointer.
*/
DScript::DScript()
    : m_held(std::make_shared<DHeld>())
{}

/*
DScript::ok
  Read without an error, with a root to evaluate.
*/
bool DScript::ok() const
{
    return ( (m_held->errors.empty()) &&
             (m_held->root != D_PARSE_EXPR_NO_NODE) );
}

/*
DScript::errors
  The held errors, the reader's then the parser's.
*/
const std::vector<DDiagnostic>& DScript::errors() const
{
    return m_held->errors;
}

/*
DScript::incomplete
  m_held's, as parse_tokens found it.
*/
bool DScript::incomplete() const
{
    return m_held->incomplete;
}

/*
DScript::tokens
  m_held's, by reference.
*/
const std::vector<DToken>& DScript::tokens() const
{
    return m_held->tokens;
}

/*
DScript::text
  m_held's, by reference.
*/
const std::string& DScript::text() const
{
    return m_held->text;
}

/*
DScript::term
  The held term, for a script that is ok() only.
*/
const struct dj_parse_expr_term* DScript::term() const
{
    return (ok()) ? &m_held->term : nullptr;
}

/*
DScript::root
  The held root, for a script that is ok() only.
*/
re_std::uint32_t DScript::root() const
{
    return (ok()) ? m_held->root : D_PARSE_EXPR_NO_NODE;
}

/*
DScript::word
  The node from d_parse_expr_term_node; a leaf's word is the token its first
index names, checked against the tokens held. Anything else answers a static
empty string, so the reference outlives the call.
*/
const std::string& DScript::word(
    re_std::uint32_t _node
) const
{
    static const std::string               none;
    const struct dj_parse_expr_node* const node =
        d_parse_expr_term_node(&m_held->term,
                               _node);

    return ( (node != nullptr)                       &&
             (node->kind == D_PARSE_EXPR_NODE_LEAF)  &&
             (node->first < m_held->tokens.size()) )
           ? m_held->tokens[node->first].text
           : none;
}

/**
 * @brief Writes a node and what is under it as an s-expression.
 *
 * @param[in]     _script      the script.
 * @param[in]     _node        the node.
 * @param[in]     _in_command  whether it is under a command, whose leaves are
 *                             its words.
 * @param[in,out] _out         the text, added to.
 *
 * A node and what is under it: a leaf its word, an application its operator's
 * name and its children in brackets. The term's depth is guarded, so the
 * recursion is too.
 */
static
void
sexpr_of(
    const DScript&   _script,
    re_std::uint32_t _node,
    bool             _in_command,
    std::string&     _out
)
{
    static const char* const               NAMES[] =
        { "?", "seq", "pipe", "cmd", "group", "or", "and", "not", "==", "!=",
          "<", "<=", ">", ">=", "=~", "block" };
    const struct dj_parse_expr_node* const node    =
        d_parse_expr_term_node(_script.term(),
                               _node);

    // no such node: nothing
    if (node == nullptr)
    {
        return;
    }

    // a STRING literal in quotes; a raw block in its braces; a command's
    // words as written
    if (node->kind != D_PARSE_EXPR_NODE_APPLY)
    {
        const bool quoted = ( (!_in_command) &&
                              (node->op == (re_std::uint32_t)token_string) );
        const bool raw    = (node->op == (re_std::uint32_t)token_raw);

        _out += (node->kind != D_PARSE_EXPR_NODE_LEAF) ? std::string("_")
              : (quoted) ? ("\"" + _script.word(_node) + "\"")
              : (raw) ? ("{" + _script.word(_node) + "}")
                      : _script.word(_node);

        return;
    }

    _out += (node->op <= (re_std::uint32_t)op_block) ? NAMES[node->op] : "?";
    _out += '(';

    // each operand, after a comma
    for (re_std::uint32_t i = 0u; i < node->count; ++i)
    {
        _out += (i > 0u) ? ", " : "";
        sexpr_of(_script,
                 d_parse_expr_term_child(_script.term(),
                                         _node,
                                         i),
                 (node->op == (re_std::uint32_t)op_cmd),
                 _out);
    }

    _out += ')';

    return;
}

/*
DScript::sexpr
  The term from its root, as sexpr_of writes it; nothing for a script with
errors.
*/
std::string DScript::sexpr() const
{
    std::string out;

    // a script that has a term
    if (ok())
    {
        sexpr_of(*this,
                 m_held->root,
                 false,
                 out);
    }

    return out;
}


//==============================================================================
// 2.  READING A LINE
//==============================================================================

/*
is_number
  An optional '-', digits, then '.' and digits only where a digit follows the
'.'; the whole word, or it is no number.
*/
bool
is_number(
    const std::string& _word
)
{
    std::size_t at     = ( (!_word.empty()) &&
                           (_word[0] == '-') ) ? 1u : 0u;
    std::size_t digits = 0u;

    // the whole part's digits
    while ( (at < _word.size())  &&
            (_word[at] >= '0')   &&
            (_word[at] <= '9') )
    {
        ++at;
        ++digits;
    }

    // a '.' with a digit after it: the fraction
    if ( (digits > 0u)             &&
         (at + 1u < _word.size())  &&
         (_word[at] == '.') )
    {
        digits = 0u;
        ++at;

        // the fraction's digits
        while ( (at < _word.size())  &&
                (_word[at] >= '0')   &&
                (_word[at] <= '9') )
        {
            ++at;
            ++digits;
        }
    }

    return ( (digits > 0u) &&
             (at == _word.size()) );
}

/**
 * @brief Says the class a bare word standing alone has.
 *
 * @param[in] _word  the word.
 * @return an operator's, a keyword's, a comparison's, a number's; a word's
 *         otherwise.
 *
 * The class a bare word standing alone has: an operator's, a keyword's, a
 * comparison's, a number's; a word's otherwise.
 */
static
DTokenClass
operator_of(
    const std::string& _word
)
{
    static const std::pair<const char*, DTokenClass> OWN[] = {
        { ";",   token_semi },
        { "|",   token_bar },
        { "(",   token_lparen },
        { ")",   token_rparen },
        { "{",   token_lbrace },
        { "}",   token_rbrace },
        { "and", token_and },
        { "or",  token_or },
        { "not", token_not } };
    static const char* const COMPARE[] =
        { "==", "!=", "<", "<=", ">", ">=", "=~" };

    // each operator's word: its class
    for (const std::pair<const char*, DTokenClass>& each : OWN)
    {
        // the word's own
        if (_word == each.first)
        {
            return each.second;
        }
    }

    // the comparisons, in their classes' order
    for (std::size_t i = 0u; i < sizeof(COMPARE) / sizeof(COMPARE[0]); ++i)
    {
        // the comparison of the word
        if (_word == COMPARE[i])
        {
            return (DTokenClass)((int)token_eq + (int)i);
        }
    }

    return (is_number(_word)) ? token_number : token_word;
}

/**
 * @brief Whether a byte ends a bare word.
 *
 * @param[in] _c  the byte.
 * @return `true` for a blank, a newline, or one of the metacharacters that are
 *         tokens of their own, as the grammar's section I has them.
 */
static
bool
is_meta(
    char _c
)
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             (_c == '\r')  ||
             (_c == '\n')  ||
             (_c == ';')   ||
             (_c == '|')   ||
             (_c == '(')   ||
             (_c == ')')   ||
             (_c == '{')   ||
             (_c == '}') );
}

/**
 * @brief Reads a quoted part of a word, from its opening quote.
 *
 * @param[in]     _text    the text.
 * @param[in]     _at      where the opening quote is.
 * @param[in,out] _word    in,out: the word, with the part's characters added.
 * @param[in,out] _errors  in,out: the errors, an unclosed quote's added.
 * @return the index after the closing quote, or the text's length where there
 *         is none.
 *
 * Single quotes are literal; in double quotes, `\"` and `\\` are read as the
 * character they escape.
 */
static
std::size_t
lex_quoted(
    const std::string&        _text,
    std::size_t               _at,
    std::string&              _word,
    std::vector<DDiagnostic>& _errors
)
{
    const char  quote = _text[_at];
    std::size_t at    = _at + 1u;

    // each character to the closing quote
    while ( (at < _text.size()) &&
            (_text[at] != quote) )
    {
        // in double quotes, an escaped quote or backslash: the character
        if ( (quote == '"')            &&
             (_text[at] == '\\')       &&
             (at + 1u < _text.size())  &&
             ( (_text[at + 1u] == '"') ||
               (_text[at + 1u] == '\\') ) )
        {
            ++at;
        }

        _word += _text[at++];
    }

    // no closing quote
    if (at >= _text.size())
    {
        _errors.push_back(DDiagnostic{ std::string("unclosed ") +
                                      ((quote == '"') ? "double" : "single") +
                                      " quote",
                                       (re_std::uint32_t)_at, 1u });

        return _text.size();
    }

    return at + 1u;
}

/**
 * @brief Reads a word from where it begins: its bare and quoted parts, until a
 *        blank or a metacharacter outside quotes.
 *
 * @param[in]     _text    the text.
 * @param[in]     _at      where the word begins.
 * @param[out]    _word    the word.
 * @param[out]    _quoted  whether any part was quoted, so that `and` quoted is
 *                         no keyword.
 * @param[out]    _string  whether the word is wholly one quoted part, a STRING.
 * @param[in,out] _errors  in,out: the errors, an unclosed quote's added.
 * @return the index after the word.
 */
static
std::size_t
lex_word(
    const std::string&        _text,
    std::size_t               _at,
    std::string&              _word,
    bool*                     _quoted,
    bool*                     _string,
    std::vector<DDiagnostic>& _errors
)
{
    std::size_t at    = _at;
    std::size_t parts = 0u;
    bool        bare  = false;

    *_quoted = false;

    // each part, until a blank or a metacharacter
    while ( (at < _text.size()) &&
            (!is_meta(_text[at])) )
    {
        // a quoted part
        if ( (_text[at] == '\'') ||
             (_text[at] == '"') )
        {
            *_quoted = true;
            at       = lex_quoted(_text,
                                  at,
                                  _word,
                                  _errors);
            ++parts;

            continue;
        }

        bare = true;
        _word += _text[at++];
    }

    *_string = ( (*_quoted)  &&
                 (!bare)     &&
                 (parts == 1u) );

    return at;
}

/**
 * @brief Keeps the words since a command began, as the tokens come.
 *
 * @param[in]     _token  the token just lexed.
 * @param[in,out] _words  the words since the command began, its verb first.
 * @param[in,out] _outer  the words of each command a `(` or a block's `{`
 *                        interrupted, the innermost last.
 *
 * A word, a number or a string is added. A `(` or a block's `{` keeps the
 * words and starts afresh; the block's `}` takes them back, and a `)` drops
 * them, since nothing follows a group as its argument. A raw block leaves
 * them, and anything else ends the command.
 */
static
void
follow(
    const DToken&                          _token,
    std::vector<std::string>&              _words,
    std::vector<std::vector<std::string>>& _outer
)
{
    // a word of the command
    if ( (_token.cls == token_word)    ||
         (_token.cls == token_number)  ||
         (_token.cls == token_string) )
    {
        _words.push_back(_token.text);
    }
    else if ( (_token.cls == token_lbrace) ||
              (_token.cls == token_lparen) )
    {
        _outer.push_back(_words);
        _words.clear();
    }
    else if ( (_token.cls == token_rbrace) &&
              (!_outer.empty()) )
    {
        _words = _outer.back();
        _outer.pop_back();
    }
    else if ( (_token.cls == token_rparen) &&
              (!_outer.empty()) )
    {
        _outer.pop_back();
        _words.clear();
    }
    else if (_token.cls != token_raw)
    {
        _words.clear();
    }

    return;
}

/**
 * @brief Lexes a raw block, its `{` at the place given: the text to the
 *        brace its command's `block_end` finds.
 *
 * @param[in]     _text    the text.
 * @param[in]     _at      the place of the `{`.
 * @param[in]     _end_of  the command's `block_end`.
 * @param[in,out] _token   in,out: the token, its class and text made a raw
 *                         block's, and its length its braces' span.
 * @param[in,out] _errors  in,out: the errors, the block's added where its
 *                         end was not found.
 * @param[in,out] _open    in,out: cleared where an error added is not one
 *                         the text's end left open.
 * @return the place after the closing brace; the text's end where the end
 *         was not found.
 *
 * `block_end` is given the bytes after the `{`, their span, and a sink of
 * its own for why not. Its errors are the reader's, each open where it says
 * D_PARSE_DIAG_FLAG_INCOMPLETE; one that says nothing has met the text's
 * end, an unclosed raw block. An end past the bytes is an error, not open.
 */
static
std::size_t
lex_raw(
    const std::string&        _text,
    std::size_t               _at,
    DBlockEndFn               _end_of,
    DToken&                   _token,
    std::vector<DDiagnostic>& _errors,
    bool*                     _open
)
{
    const std::size_t          from   = _at + 1u;
    const std::size_t          length = _text.size() - from;
    const struct dj_parse_span span   =
    {
        0u,
        (re_std::uint32_t)from,
        (re_std::uint32_t)length,
        0u,
        0u
    };
    struct dj_parse_diagnostic items[8];     // filled before it is read
    char                       words[1024];  // filled before it is read
    struct dj_parse_diag_sink  sink;         // filled before it is read
    std::size_t                end    = 0u;
    const std::size_t          before = _errors.size();

    d_parse_diag_sink_init(&sink,
                           items,
                           8u,
                           words,
                           (re_std::uint32_t)sizeof(words));

    const bool found = _end_of(_text.data() + from,
                               length,
                               &span,
                               &sink,
                               &end);

    // its end, within the text
    if ( (found) &&
         (end < length) )
    {
        _token.cls    = token_raw;
        _token.text   = _text.substr(from,
                                     end);
        _token.length = (re_std::uint32_t)(end + 2u);
        d_parse_diag_sink_release(&sink);

        return from + end + 1u;
    }

    // why not, as block_end said it
    for (re_std::uint32_t i = 0u; i < sink.count; ++i)
    {
        const struct dj_parse_diagnostic* const each = d_parse_diag_at(&sink,
                                                                       i);

        // an error
        if ( (each != nullptr) &&
             ((int)each->severity >= (int)D_PARSE_SEVERITY_ERROR) )
        {
            _errors.push_back(DDiagnostic{ d_parse_diag_message(&sink,
                                                                each),
                                           each->span.offset,
                                           each->span.length });
            *_open = ( (*_open) &&
                       ((each->flags & D_PARSE_DIAG_FLAG_INCOMPLETE) != 0u) );
        }
    }

    // an end past the text: not open
    if (found)
    {
        _errors.push_back(DDiagnostic{ "a raw block's end past the text",
                                       (re_std::uint32_t)_at, 1u });
        *_open = false;
    }
    else if (_errors.size() == before)
    {
        _errors.push_back(DDiagnostic{ "unclosed raw block",
                                       (re_std::uint32_t)_at, 1u });
    }

    d_parse_diag_sink_release(&sink);

    return _text.size();
}

/**
 * @brief Lexes every token of a text.
 *
 * @param[in]     _text    the text.
 * @param[in]     _raw     says which commands take a raw block; may be
 *                         empty.
 * @param[in,out] _errors  in,out: the errors, an unclosed quote's added, and
 *                         a raw block's.
 * @param[in,out] _open    in,out: cleared where an error added is not one the
 *                         text's end left open.
 * @return the tokens: each blank passed over, a comment from a `#` where a
 *         token could begin to the line's end, a newline its own token, each
 *         metacharacter its own, raw blocks, and words.
 *
 * A `{` after the words of a command the resolver gives a `block_end` opens
 * a raw block, lexed whole by lex_raw.
 */
static
std::vector<DToken>
lex_line(
    const std::string&        _text,
    const DRawBlocks&         _raw,
    std::vector<DDiagnostic>& _errors,
    bool*                     _open
)
{
    std::vector<DToken>                   out;
    std::vector<std::string>              words;
    std::vector<std::vector<std::string>> outer;
    std::size_t                           at    = 0u;
    bool                                  space = false;
    bool                                  line  = false;

    // each token
    while (at < _text.size())
    {
        const char c = _text[at];

        // a blank: passed over, noted
        if ( (c == ' ')   ||
             (c == '\t')  ||
             (c == '\r') )
        {
            space = true;
            ++at;

            continue;
        }

        // a comment: to the line's end
        if (c == '#')
        {
            // the comment's characters
            while ( (at < _text.size()) &&
                    (_text[at] != '\n') )
            {
                ++at;
            }

            continue;
        }

        DToken            one{ token_word, std::string(),
                               (re_std::uint32_t)at, 0u, space, line };
        bool              quoted = false;
        bool              string = false;
        const DBlockEndFn end_of = ( (c == '{')  &&
                                     (_raw)      &&
                                     (!words.empty()) )
                                   ? _raw(words)
                                   : nullptr;

        // a raw block: its text to the brace its command finds
        if (end_of != nullptr)
        {
            at = lex_raw(_text,
                         at,
                         end_of,
                         one,
                         _errors,
                         _open);

            // its end not found: the reader's error, and no more tokens
            if (one.cls != token_raw)
            {
                break;
            }
        }
        else if (c == '\n')
        {
            one.cls  = token_newline;
            one.text = "\n";
            ++at;
        }
        else if (is_meta(c))
        {
            one.text = std::string(1u,
                                   c);
            one.cls  = operator_of(one.text);
            ++at;
        }
        else
        {
            at      = lex_word(_text,
                               at,
                               one.text,
                               &quoted,
                               &string,
                               _errors);
            one.cls = (string) ? token_string
                     : (quoted) ? token_word
                                : operator_of(one.text);
        }

        one.length = (re_std::uint32_t)(at - one.offset);
        out.push_back(one);
        follow(one,
               words,
               outer);
        space = false;
        line  = (one.cls == token_newline);
    }

    return out;
}


//==============================================================================
// 3.  THE SEPARATORS
//==============================================================================

/**
 * @brief Whether a token ends a pipeline.
 *
 * @param[in] _cls  the token's class.
 * @return `true` for `;` or a newline.
 */
static
bool
is_separator(
    DTokenClass _cls
)
{
    return ( (_cls == token_semi) ||
             (_cls == token_newline) );
}

/**
 * @brief Tidies the separators as the grammar reads them.
 *
 * @param[in,out] _tokens  the tokens, moved.
 * @return the tokens.
 *
 * The separators as the grammar reads them: a newline at the start, at the end,
 * after `(`, `{`, `|`, a keyword, a comparison or another separator, or before
 * `)` or `}`, is passed over - blank lines, and a pipeline or a predicate
 * continued on the next line after its operator; a `;` at the end, or before
 * `)` or `}`, ends its sequence, and is passed over too. Two `;` in a row stay,
 * for the parse to refuse.
 */
static
std::vector<DToken>
tidy(
    std::vector<DToken>&& _tokens
)
{
    std::vector<DToken> out;

    // each token, the separators tidied
    for (std::size_t i = 0u; i < _tokens.size(); ++i)
    {
        const DTokenClass cls  = _tokens[i].cls;
        const DTokenClass last = (out.empty()) ? token_end : out.back().cls;
        const DTokenClass next = (i + 1u < _tokens.size())
                                 ? _tokens[i + 1u].cls
                                 : token_end;
        const bool        lead = ( (last == token_end)        ||
                                   (last == token_lparen)     ||
                                   (last == token_lbrace)     ||
                                   (last == token_bar)        ||
                                   (last == token_and)        ||
                                   (last == token_or)         ||
                                   (last == token_not)        ||
                                   ( (last >= token_eq) &&
                                     (last <= token_match) )  ||
                                   (is_separator(last)) );
        const bool        tail = ( (next == token_end)     ||
                                   (next == token_rparen)  ||
                                   (next == token_rbrace)  ||
                                   (next == token_newline) );

        // a newline at either end, or a `;` before a `)` or a `}`: dropped
        if ( ( (cls == token_newline) &&
               ( (lead) ||
                 (tail) ) ) ||
             ( (cls == token_semi) &&
               ( (next == token_end)     ||
                 (next == token_rparen)  ||
                 (next == token_rbrace) ) ) )
        {
            continue;
        }

        out.push_back(std::move(_tokens[i]));
    }

    return out;
}


//==============================================================================
// 4.  THE PARSE
//==============================================================================

/**
 * @brief Reads a block, its `{` taken: the sequence inside, and its `}`.
 *
 * @param[in,out] _parser  the parser.
 * @param[in]     _open    the `{`, taken.
 * @param[out]    _end     where the block ends: after its `}`, or after what
 *                         was read inside it where no `}` follows.
 * @return the `block` node; none where the term refused a node or the
 *         sub-parse stopped.
 *
 * The sequence is a sub-parse with no floor, which ends at the first token it
 * cannot go on with: the `}`, which is taken, or a token the parse then
 * refuses where it stands. Braces holding nothing make a `block` node of no
 * child.
 */
static
re_std::uint32_t
take_block(
    struct dj_parse_expr_parser*      _parser,
    const struct dj_parse_expr_token& _open,
    re_std::uint32_t*                 _end
)
{
    struct dj_parse_expr_term* const term  = d_parse_expr_parser_term(_parser);
    re_std::uint32_t                 inner = D_PARSE_EXPR_NO_NODE;
    re_std::uint32_t                 count = 0u;
    // filled before it is read
    struct dj_parse_expr_token       next;

    *_end = _open.offset + _open.length;

    // a sequence before the `}`: read by a sub-parse
    if ( (d_parse_expr_peek(_parser,
                            D_PARSE_EXPR_OPERAND,
                            0u,
                            &next) > 0) &&
         (next.cls != (re_std::uint32_t)token_rbrace) )
    {
        // the sub-parse stopped the parse
        if (d_parse_expr_sub(_parser,
                             D_PARSE_EXPR_FLOOR_NONE,
                             0u,
                             &inner) < 0)
        {
            return D_PARSE_EXPR_NO_NODE;
        }

        const struct dj_parse_expr_node* const read =
            d_parse_expr_term_node(term,
                                   inner);

        count = 1u;
        *_end = (read != nullptr) ? read->offset + read->length : *_end;
    }

    // the `}`: taken, the block ending after it
    if ( (d_parse_expr_peek(_parser,
                            D_PARSE_EXPR_OPERATOR,
                            0u,
                            &next) > 0) &&
         (next.cls == (re_std::uint32_t)token_rbrace) )
    {
        (void)d_parse_expr_take(_parser,
                                D_PARSE_EXPR_OPERATOR,
                                0u,
                                &next);
        *_end = next.offset + next.length;
    }

    return d_parse_expr_term_apply(term,
                                   (re_std::uint32_t)op_block,
                                   (count > 0u) ? &inner : nullptr,
                                   count,
                                   _open.offset,
                                   *_end - _open.offset);
}

/**
 * @brief The command's role, for the parser.
 *
 * @param[in]     _ctx     unused.
 * @param[in,out] _parser  the parser.
 * @param[in]     _token   the verb's token.
 * @param[in]     _left    the node on the left, unused.
 * @param[out]    _out     the `cmd` node made.
 * @return 1 if the node was made; -1 if the term refused a node.
 *
 * The verb's leaf, then a leaf for each argument after it while the next
 * token is a word, a number, a string or a raw block, and a `block` node for
 * each block of the language;
 * one `cmd` node over them, spanning them. A leaf's value is its token's
 * place, so the script can give its word.
 */
static
int
take_command(
    void*                             _ctx,
    struct dj_parse_expr_parser*      _parser,
    const struct dj_parse_expr_token* _token,
    re_std::uint32_t                  _left,
    re_std::uint32_t*                 _out
)
{
    struct dj_parse_expr_term* const term = d_parse_expr_parser_term(_parser);
    std::vector<re_std::uint32_t>    parts;
    re_std::uint32_t                 end  = _token->offset + _token->length;
    // filled before it is read
    struct dj_parse_expr_token next;

    (void)_ctx;
    (void)_left;

    parts.push_back(d_parse_expr_term_leaf(term,
                                           _token->cls,
                                           _token->value,
                                           _token->offset,
                                           _token->length));

    // the words, numbers, strings and blocks that are the command's
    while ( (d_parse_expr_peek(_parser,
                               D_PARSE_EXPR_OPERATOR,
                               0u,
                               &next) > 0) &&
            ( (next.cls == (re_std::uint32_t)token_word)    ||
              (next.cls == (re_std::uint32_t)token_number)  ||
              (next.cls == (re_std::uint32_t)token_string)  ||
              (next.cls == (re_std::uint32_t)token_raw)     ||
              (next.cls == (re_std::uint32_t)token_lbrace) ) )
    {
        (void)d_parse_expr_take(_parser,
                                D_PARSE_EXPR_OPERATOR,
                                0u,
                                &next);

        // a block: its sequence, read to its `}`
        if (next.cls == (re_std::uint32_t)token_lbrace)
        {
            parts.push_back(take_block(_parser,
                                       next,
                                       &end));

            // the parse stopped inside it
            if (parts.back() == D_PARSE_EXPR_NO_NODE)
            {
                return -1;
            }

            continue;
        }

        parts.push_back(d_parse_expr_term_leaf(term,
                                               next.cls,
                                               next.value,
                                               next.offset,
                                               next.length));
        end = next.offset + next.length;
    }

    // each part made
    for (re_std::uint32_t part : parts)
    {
        // a part that could not be made
        if (part == D_PARSE_EXPR_NO_NODE)
        {
            return -1;
        }
    }

    *_out = d_parse_expr_term_apply(term,
                                    (re_std::uint32_t)op_cmd,
                                    parts.data(),
                                    (re_std::uint32_t)parts.size(),
                                    _token->offset,
                                    end - _token->offset);

    return (*_out != D_PARSE_EXPR_NO_NODE) ? 1 : -1;
}

/**
 * @brief Defines the operators of the first step.
 *
 * @param[in,out] _s  the signature they are defined in.
 * @return `true` if every definition was taken.
 *
 * `;` and the newline are one flattened `seq` at 10; `|` a flattened `pipe` at
 * 20; the command, which only its role builds, is at 90; and the brackets leave
 * no node.
 */
static
bool
define_operators(
    struct dj_parse_expr_signature* _s
)
{
    // filled before it is read
    struct dj_parse_expr_mixfix group;

    std::memset(&group,
                0,
                sizeof(group));
    group.parts            = 2u;
    group.part[0]          = (re_std::uint32_t)token_lparen;
    group.part[1]          = (re_std::uint32_t)token_rparen;
    group.part_spelling[0] = "(";
    group.part_spelling[1] = ")";

    return ( (d_parse_expr_define_op(_s,
                                     op_seq,
                                     D_PARSE_EXPR_FORM_INFIX,
                                     10,
                                     D_PARSE_EXPR_ASSOC_LEFT,
                                     D_PARSE_EXPR_OP_FLATTEN,
                                     ";"))         &&
             (d_parse_expr_define_op(_s,
                                     op_pipe,
                                     D_PARSE_EXPR_FORM_INFIX,
                                     20,
                                     D_PARSE_EXPR_ASSOC_LEFT,
                                     D_PARSE_EXPR_OP_FLATTEN,
                                     "|"))         &&
             (d_parse_expr_define_op(_s,
                                     op_cmd,
                                     D_PARSE_EXPR_FORM_INFIX,
                                     90,
                                     D_PARSE_EXPR_ASSOC_LEFT,
                                     D_PARSE_EXPR_OP_FLATTEN,
                                     ""))          &&
             (d_parse_expr_define_mixfix(_s,
                                         op_group,
                                         0,
                                         0u,
                                         D_PARSE_EXPR_OP_TRANSPARENT,
                                         &group))  &&
             (d_parse_expr_define_token(_s,
                                        token_semi,
                                        D_PARSE_EXPR_OPERATOR,
                                        op_seq,
                                        0u))       &&
             (d_parse_expr_define_token(_s,
                                        token_newline,
                                        D_PARSE_EXPR_OPERATOR,
                                        op_seq,
                                        0u))       &&
             (d_parse_expr_define_token(_s,
                                        token_bar,
                                        D_PARSE_EXPR_OPERATOR,
                                        op_pipe,
                                        0u))       &&
             (d_parse_expr_define_token(_s,
                                        token_lparen,
                                        D_PARSE_EXPR_OPERAND,
                                        op_group,
                                        0u)) );
}

/**
 * @brief Defines the operators of the second step.
 *
 * @param[in,out] _s  the signature they are defined in.
 * @return `true` if every definition was taken.
 *
 * `or` is a flattened `or` at 30 and `and` a flattened `and` at 40, each
 * spelled as a word; `not` a prefix at 50; the comparisons are at 60, none
 * beside another; and a number and a string are atoms, literals where a command
 * could stand.
 */
static
bool
define_logic(
    struct dj_parse_expr_signature* _s
)
{
    static const char* const COMPARE[] =
        { "==", "!=", "<", "<=", ">", ">=", "=~" };
    bool                     made      =
        ( (d_parse_expr_define_op(_s,
                                  op_or,
                                  D_PARSE_EXPR_FORM_INFIX,
                                  30,
                                  D_PARSE_EXPR_ASSOC_LEFT,
                                  D_PARSE_EXPR_OP_FLATTEN |
                                  D_PARSE_EXPR_OP_WORD,
                                  "or"))   &&
          (d_parse_expr_define_op(_s,
                                  op_and,
                                  D_PARSE_EXPR_FORM_INFIX,
                                  40,
                                  D_PARSE_EXPR_ASSOC_LEFT,
                                  D_PARSE_EXPR_OP_FLATTEN |
                                  D_PARSE_EXPR_OP_WORD,
                                  "and"))  &&
          (d_parse_expr_define_op(_s,
                                  op_not,
                                  D_PARSE_EXPR_FORM_PREFIX,
                                  50,
                                  D_PARSE_EXPR_ASSOC_RIGHT,
                                  D_PARSE_EXPR_OP_WORD,
                                  "not"))  &&
          (d_parse_expr_define_token(_s,
                                     token_or,
                                     D_PARSE_EXPR_OPERATOR,
                                     op_or,
                                     0u))  &&
          (d_parse_expr_define_token(_s,
                                     token_and,
                                     D_PARSE_EXPR_OPERATOR,
                                     op_and,
                                     0u))  &&
          (d_parse_expr_define_token(_s,
                                     token_not,
                                     D_PARSE_EXPR_OPERAND,
                                     op_not,
                                     0u))  &&
          (d_parse_expr_define_atom(_s,
                                    token_number,
                                    0u))   &&
          (d_parse_expr_define_atom(_s,
                                    token_string,
                                    0u)) );

    // each comparison its own operator and token, in DOpId's order
    for (re_std::uint32_t i = 0u;
         ( (made) &&
           (i < sizeof(COMPARE) / sizeof(COMPARE[0])) );
         ++i)
    {
        made = ( (d_parse_expr_define_op(_s,
                                         (re_std::uint32_t)op_eq + i,
                                         D_PARSE_EXPR_FORM_INFIX,
                                         60,
                                         D_PARSE_EXPR_ASSOC_NONE,
                                         0u,
                                         COMPARE[i])) &&
                 (d_parse_expr_define_token(_s,
                                            (re_std::uint32_t)token_eq + i,
                                            D_PARSE_EXPR_OPERATOR,
                                            (re_std::uint32_t)op_eq + i,
                                            0u)) );
    }

    return made;
}

/**
 * @brief The language's signature, built and sealed at the first call.
 *
 * @return the signature, or `nullptr` where it could not be made.
 */
static
const struct dj_parse_expr_signature*
signature()
{
    // made
    //   struct: the signature and whether it was made, for the program's life.
    struct made
    {
        struct dj_parse_expr_signature table;
        bool                           ok;

        /**
         * @brief Makes the signature: the operators, the logic and a command's
         *        role, then sealed.
         */
        made()
            : ok(false)
        {
            // filled before it is read
            struct dj_parse_expr_role command;

            std::memset(&command,
                        0,
                        sizeof(command));
            command.cls      = (re_std::uint32_t)token_word;
            command.position = D_PARSE_EXPR_OPERAND;
            command.kind     = D_PARSE_EXPR_ROLE_CUSTOM;
            command.custom   = take_command;

            d_parse_expr_signature_init_heap(&table);
            ok = ( (define_operators(&table))            &&
                   (define_logic(&table))                &&
                   (d_parse_expr_define_role(&table,
                                             &command))  &&
                   (d_parse_expr_signature_seal(&table,
                                                nullptr)) );
        }

        /**
         * @brief Lets the signature's storage go.
         */
        ~made()
        {
            d_parse_expr_signature_release(&table);
        }
    };

    static made once;

    return (once.ok) ? &once.table : nullptr;
}

/**
 * @brief Collects the parse's errors, each with its words and span.
 *
 * @param[in]     _sink    the parse's diagnostic sink.
 * @param[in]     _result  the parse's result, whose own error is taken where
 *                         the sink kept none.
 * @param[in,out] _errors  the errors, added to.
 * @return `true` where there were errors and each was one the text's end left
 *         open, as core v2 marks it (D_PARSE_DIAG_FLAG_INCOMPLETE).
 *
 * The parse's errors, from its sink, each with its words and span; the result's
 * own where the sink kept none, which is not marked.
 */
static
bool
collect(
    const struct dj_parse_diag_sink*   _sink,
    const struct dj_parse_expr_result& _result,
    std::vector<DDiagnostic>&          _errors
)
{
    const std::size_t before = _errors.size();
    bool              open   = true;

    // each diagnostic the sink kept
    for (re_std::uint32_t i = 0u; i < _sink->count; ++i)
    {
        const struct dj_parse_diagnostic* const each = d_parse_diag_at(_sink,
                                                                       i);

        // an error
        if ( (each != nullptr) &&
             ((int)each->severity >= (int)D_PARSE_SEVERITY_ERROR) )
        {
            _errors.push_back(DDiagnostic{ d_parse_diag_message(_sink,
                                                                each),
                                           each->span.offset,
                                           each->span.length });
            open = ( (open) &&
                     ((each->flags & D_PARSE_DIAG_FLAG_INCOMPLETE) != 0u) );
        }
    }

    // none kept: the result's own
    if ( (_errors.size() == before) &&
         (_result.status != D_PARSE_EXPR_OK) )
    {
        _errors.push_back(DDiagnostic{ "the text could not be read",
                                       _result.span.offset,
                                       _result.span.length });
        open = false;
    }

    return ( (open) &&
             (_errors.size() > before) );
}

/**
 * @brief Finds a brace the tokens leave open at their end.
 *
 * @param[in]  _tokens  the tidied tokens.
 * @param[out] _at      the innermost open brace's offset, where there is one.
 * @return `true` where a `{` has no `}` after it to close it. A `}` with no
 *         `{` before it is left for the parse to refuse.
 */
static
bool
open_brace(
    const std::vector<DToken>& _tokens,
    re_std::uint32_t*          _at
)
{
    std::vector<re_std::uint32_t> opened;

    // each brace, an opening one kept until one closes it
    for (const DToken& each : _tokens)
    {
        // an opening brace: kept
        if (each.cls == token_lbrace)
        {
            opened.push_back(each.offset);

            continue;
        }

        // a closing one: the last kept closed
        if ( (each.cls == token_rbrace) &&
             (!opened.empty()) )
        {
            opened.pop_back();
        }
    }

    *_at = (opened.empty()) ? 0u : opened.back();

    return !opened.empty();
}

/*
parse_tokens
  The tidied tokens go to the C parser, each as its token record, the space and
the line before it as flags; the term it makes, and its errors, are kept with
the tokens and the text. The reader's errors are quotes left open at the end
and raw blocks whose end was not found, and a brace left open at the end is
said before the parse: each leaves the script with no parse, and incomplete
where every one of the reader's is open, as the caller says, or the brace is
the error; the parse's errors leave it so where each is one its end left open.
*/
DScript
parse_tokens(
    std::vector<DToken>&&      _tokens,
    std::string&&              _text,
    std::vector<DDiagnostic>&& _errors,
    bool                       _open
)
{
    DScript                                     out;
    DScript::DHeld&                             held = *out.m_held;
    const struct dj_parse_expr_signature* const s    = signature();

    held.tokens     = tidy(std::move(_tokens));
    held.text       = std::move(_text);
    held.errors     = std::move(_errors);
    held.incomplete = ( (!held.errors.empty()) &&
                        (_open) );

    // no signature: the language could not be made
    if (s == nullptr)
    {
        held.errors.push_back(DDiagnostic{ "the language could not be made",
                                           0u, 0u });
        held.incomplete = false;

        return out;
    }

    // the reader's errors: no parse
    if (!held.errors.empty())
    {
        return out;
    }

    re_std::uint32_t brace = 0u;

    // a brace left open at the end: the reader's error, and no parse
    if (open_brace(held.tokens,
                   &brace))
    {
        held.errors.push_back(DDiagnostic{ "unclosed brace", brace, 1u });
        held.incomplete = true;

        return out;
    }

    std::vector<struct dj_parse_expr_token> raw;

    // each token, as the C parser takes it
    for (std::size_t i = 0u; i < held.tokens.size(); ++i)
    {
        const DToken& each = held.tokens[i];

        raw.push_back(dj_parse_expr_token{
            (re_std::uint32_t)each.cls,
            ( (each.space_before) ? D_PARSE_EXPR_TOKEN_SPACE_BEFORE : 0u ) |
            ( (each.line_before) ? D_PARSE_EXPR_TOKEN_LINE_BEFORE : 0u ),
            each.offset, each.length, (re_std::uint32_t)i });
    }

    struct dj_parse_expr_source       source;      // filled before it is read
    struct dj_parse_expr_array_source state;       // filled before it is read
    struct dj_parse_expr_options      options;     // filled before it is read
    struct dj_parse_expr_result       result;      // filled before it is read
    struct dj_parse_diagnostic        items[32];   // filled before it is read
    char                              text[4096];  // filled before it is read
    struct dj_parse_diag_sink         sink;        // filled before it is read

    d_parse_expr_source_array(&source,
                              &state,
                              raw.data(),
                              (re_std::uint32_t)raw.size(),
                              (re_std::uint32_t)held.text.size());
    std::memset(&options,
                0,
                sizeof(options));
    options.text        = held.text.c_str();
    options.text_length = held.text.size();
    d_parse_diag_sink_init(&sink,
                           items,
                           32u,
                           text,
                           (re_std::uint32_t)
                           sizeof(text));
    (void)d_parse_expr_parse(s,
                             &source,
                             &options,
                             &held.term,
                             &sink,
                             &result);
    held.incomplete = collect(&sink,
                              result,
                              held.errors);

    held.root = (held.errors.empty()) ? result.root : D_PARSE_EXPR_NO_NODE;
    d_parse_diag_sink_release(&sink);

    return out;
}

/*
parse_script
  The text lexed, raw blocks by the resolver, then parsed: parse_tokens with
the reader's errors, and whether each is one the text's end left open.
*/
DScript
parse_script(
    const std::string& _text,
    const DRawBlocks&  _raw
)
{
    std::vector<DDiagnostic> errors;
    bool                     open   = true;
    std::vector<DToken>      tokens = lex_line(_text,
                                               _raw,
                                               errors,
                                               &open);

    return parse_tokens(std::move(tokens),
                        std::string(_text),
                        std::move(errors),
                        open);
}

/*
parse_script_argv
  Each word one token, its class from operator_of; the text the words joined by
a space.
*/
DScript
parse_script_argv(
    const std::vector<std::string>& _words
)
{
    std::vector<DToken> tokens;
    std::string         text;

    // each word, a token
    for (const std::string& each : _words)
    {
        text += (text.empty()) ? "" : " ";

        tokens.push_back(DToken{ operator_of(each), each,
                                 (re_std::uint32_t)text.size(),
                                 (re_std::uint32_t)each.size(),
                                 !tokens.empty(), false });
        text += each;
    }

    return parse_tokens(std::move(tokens),
                        std::move(text),
                        std::vector<DDiagnostic>(),
                        true);
}

NS_END  // interp
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
