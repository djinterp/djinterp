/*******************************************************************************
* djinterp [parse]                                                css_parser.hpp
*
* CSS parser:
*   This header implements the parser for a CSS-3-shaped grammar atop the
* djinterp::parse DTextParserBase framework.  Three public parser classes
* are exposed:
*
*   - DCssStylesheetParser      full stylesheets (the typical entry point)
*   - DCssSelectorParser        a single selector list
*   - DCssDeclarationParser     an inline declaration list (`style="..."`)
*
*   All three are CRTP-derived from DTextParserBase and conform to the
* generic parser contract via their `do_parse` member.  The grammar
* productions themselves are implemented as free functions inside the
* `internal` namespace so they can be reused without going through the
* parser_base machinery.
*
*   Parsing is single-pass with no backtracking on the hot path.  Where
* the grammar is locally ambiguous (e.g. selector vs declaration in an
* at-rule body) the parser uses bounded look-ahead.  At top level the
* stylesheet parser performs simple error recovery by skipping to the
* next `}` or `;` so that one bad rule does not poison the rest of the
* input — matching the forgiving semantics of real CSS.
*
* Performance notes:
*   - No std::string allocations in the scanner hot path; strings are
*     materialised only when an actual ident/value/string is being
*     captured.
*   - Specificity is computed once per complex_selector and packed into
*     a uint32_t.
*   - Function-call values nest recursively but the nesting depth is
*     bounded by D_CSS_MAX_VALUE_DEPTH to prevent pathological input
*     from causing stack growth without bound.
*
* Names and escapes:
*   - Escapes are read as CSS Syntax reads them, in identifiers, hashes,
*     strings and unquoted URLs: up to six hex digits and one whitespace
*     after them as a code point, in UTF-8 (U+FFFD for zero, a surrogate
*     or one past U+10FFFF), or else the character after the backslash.
*     In a string, a backslash before a line's end joins the two lines.
*   - Property, at-rule, function and pseudo names are compared without
*     case, so they are kept lowered; a custom name, which begins with
*     two hyphens, keeps its case. Type, id, class and attribute names
*     are kept as written: whether their case counts is the document
*     language's to say.
*   - A declaration whose value is empty is dropped, unless its property
*     is a custom property, whose value may be empty.
*
* HOW TO USE
* ----------
*   Run the stylesheet parser over a whole sheet, the selector parser over a
* selector list, or the declaration parser over a style attribute.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parsers/css/css_parser.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.25
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_PARSE_PARSERS_CSS_PARSER_HPP
#define DJINTERP_PARSE_PARSERS_CSS_PARSER_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <cstdlib>  // std::strtod
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../parse.hpp"  // DParseResult, DTextParseState
#include "./css_ast.hpp"    // NS_CSS, DCssCombinator
// re_std
#include "../../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


// D_CSS_MAX_VALUE_DEPTH
//   macro: maximum recursion depth allowed inside a value list.
// Bounds nested function-call expansion (e.g. calc(calc(...))).
#define D_CSS_MAX_VALUE_DEPTH        32

NS_DJINTERP
NS_CSS

// ================================================================
//  internal - low-level scanner helpers
// ================================================================

NS_INTERNAL

    using parse::DTextParseState;
    using parse::DParseResult;
    using parse::DParseError;

    // ---- character classification ----------------------------

    // is_ident_start
    //   function: tests whether _c may begin a CSS identifier.
    // CSS allows identifiers to start with a letter, underscore,
    // hyphen-followed-by-{letter,_}, or a high-bit byte (UTF-8
    // continuation) which we admit conservatively.
    D_STATIC_CONSTEXPR_INLINE
    bool is_ident_start(
        char _c
    )
    {
        return ( ( (_c >= 'a') && (_c <= 'z') )  ||
                 ( (_c >= 'A') && (_c <= 'Z') )  ||
                 (_c == '_')                     ||
                 (static_cast<unsigned char>(_c) >= 0x80) );
    }

    // is_ident_continue
    //   function: tests whether _c may continue a CSS identifier
    // after the first character.
    D_STATIC_CONSTEXPR_INLINE
    bool is_ident_continue(
        char _c
    )
    {
        return ( is_ident_start(_c)              ||
                 ( (_c >= '0') && (_c <= '9') )  ||
                 (_c == '-') );
    }

    // is_digit
    //   function: tests whether _c is an ASCII decimal digit.
    D_STATIC_CONSTEXPR_INLINE
    bool is_digit(
        char _c
    )
    {
        return ( (_c >= '0') && (_c <= '9') );
    }

    // is_newline
    //   function: whether _c ends a line, as CSS reads a line feed, a
    // carriage return or a form feed.
    D_STATIC_CONSTEXPR_INLINE
    bool is_newline(
        char _c
    )
    {
        return ( (_c == '\n')  ||
                 (_c == '\r')  ||
                 (_c == '\f') );
    }

    // starts_escape
    //   function: whether _c and _next begin an escape: a backslash
    // that does not end its line.
    D_STATIC_CONSTEXPR_INLINE
    bool starts_escape(
        char _c,
        char _next
    )
    {
        return ( (_c == '\\')       &&
                 (!is_newline(_next)) );
    }

    // hex_digit
    //   function: _c's value as a hexadecimal digit, or -1 when it is
    // none.
    D_STATIC_CONSTEXPR_INLINE
    int hex_digit(
        char _c
    )
    {
        return ( (_c >= '0') && (_c <= '9') )
               ? (_c - '0')
               : ( ( (_c >= 'a') && (_c <= 'f') )
                   ? (_c - 'a' + 10)
                   : ( ( (_c >= 'A') && (_c <= 'F') )
                       ? (_c - 'A' + 10)
                       : -1 ) );
    }

    // starts_ident
    //   function: whether the state's next characters start an
    // identifier, as CSS checks three code points: a character that
    // may begin one, or an escape; or a hyphen before one of those,
    // or before a second hyphen.
    inline
    bool starts_ident(
        const DTextParseState& _s
    )
    {
        const char c    = _s.peek_at(0);
        const char next = _s.peek_at(1);

        // nothing left
        if (_s.at_end())
        {
            return false;
        }

        // a hyphen: what follows it decides
        if (c == '-')
        {
            return ( (is_ident_start(next))  ||
                     (next == '-')           ||
                     (starts_escape(next,
                                    _s.peek_at(2))) );
        }

        return ( (is_ident_start(c))       ||
                 (starts_escape(c,
                                next)) );
    }

    // append_utf8
    //   function: appends code point _code to _out, in UTF-8.
    inline
    void append_utf8(
        std::string&  _out,
        unsigned long _code
    )
    {
        // one byte, two, three or four
        if (_code < 0x80ul)
        {
            _out += static_cast<char>(_code);
        }
        else if (_code < 0x800ul)
        {
            _out += static_cast<char>(0xC0ul | (_code >> 6));
            _out += static_cast<char>(0x80ul | (_code & 0x3Ful));
        }
        else if (_code < 0x10000ul)
        {
            _out += static_cast<char>(0xE0ul | (_code >> 12));
            _out += static_cast<char>(0x80ul | ((_code >> 6) & 0x3Ful));
            _out += static_cast<char>(0x80ul | (_code & 0x3Ful));
        }
        else
        {
            _out += static_cast<char>(0xF0ul | (_code >> 18));
            _out += static_cast<char>(0x80ul | ((_code >> 12) & 0x3Ful));
            _out += static_cast<char>(0x80ul | ((_code >> 6) & 0x3Ful));
            _out += static_cast<char>(0x80ul | (_code & 0x3Ful));
        }

        return;
    }

    // consume_escape
    //   function: consumes an escape, its backslash at the state's
    // offset, and appends what it stands for to _out: up to six hex
    // digits, and one whitespace after them, as a code point - U+FFFD
    // for zero, a surrogate or one past U+10FFFF - or else the one
    // character after the backslash; U+FFFD where the input ends.
    inline
    void consume_escape(
        DTextParseState& _s,
        std::string&     _out
    )
    {
        unsigned long code   = 0ul;
        unsigned      digits = 0u;

        _s.advance_tracking(1);

        // a backslash the input ends after
        if (_s.at_end())
        {
            append_utf8(_out,
                        0xFFFDul);

            return;
        }

        // a character escaped as itself
        if (hex_digit(_s.peek()) < 0)
        {
            _out += _s.peek();
            _s.advance_tracking(1);

            return;
        }

        // up to six hex digits
        while ( (!_s.at_end())  &&
                (digits < 6u)   &&
                (hex_digit(_s.peek()) >= 0) )
        {
            code = (code * 16ul) +
                   static_cast<unsigned long>(hex_digit(_s.peek()));
            digits++;
            _s.advance_tracking(1);
        }

        // a carriage return and line feed after them, as one whitespace
        if ( (_s.peek_at(0) == '\r')  &&
             (_s.peek_at(1) == '\n') )
        {
            _s.advance_tracking(2);
        }
        else if ( (!_s.at_end())                                       &&
                  ( (_s.peek() == ' ')   ||
                    (_s.peek() == '\t')  ||
                    (is_newline(_s.peek())) )                          )
        {
            _s.advance_tracking(1);
        }

        // a code point no character has
        if ( (code == 0ul)                                 ||
             ( (code >= 0xD800ul) && (code <= 0xDFFFul) )  ||
             (code > 0x10FFFFul)                           )
        {
            code = 0xFFFDul;
        }

        append_utf8(_out,
                    code);

        return;
    }

    // consume_name
    //   function: consumes the characters an identifier continues with,
    // escapes read, and appends them to _out.
    inline
    void consume_name(
        DTextParseState& _s,
        std::string&     _out
    )
    {
        // each character, or escape, of the name
        while (!_s.at_end())
        {
            const char c = _s.peek();

            // a character a name holds as itself
            if (is_ident_continue(c))
            {
                _out += c;
                _s.advance_tracking(1);
            }
            else if (starts_escape(c,
                                   _s.peek_at(1)))
            {
                consume_escape(_s,
                               _out);
            }
            else
            {
                break;
            }
        }

        return;
    }

    // starts_number
    //   function: whether a number starts with _c, followed by _next
    // and _after: a digit; a `.` before a digit; or a sign before
    // either.
    D_STATIC_CONSTEXPR_INLINE
    bool starts_number(
        char _c,
        char _next,
        char _after
    )
    {
        return ( (is_digit(_c))         ||
                 ( (_c == '.')                  &&
                   (is_digit(_next)) )  ||
                 ( ( (_c == '+')  ||
                     (_c == '-') )              &&
                   ( (is_digit(_next))  ||
                     ( (_next == '.')        &&
                       (is_digit(_after)) ) ) ) );
    }

    // is_value_delim
    //   function: whether _c stands alone in a value as a delimiter:
    // `/` and `,`, which separate; `+`, `-` and `*`, which calc()
    // and its kin compute with; and `:`, `=`, `<` and `>`, which a
    // media query's or @supports' conditions hold.
    D_STATIC_CONSTEXPR_INLINE
    bool is_value_delim(
        char _c
    )
    {
        return ( (_c == '/')  ||
                 (_c == ',')  ||
                 (_c == '+')  ||
                 (_c == '-')  ||
                 (_c == '*')  ||
                 (_c == ':')  ||
                 (_c == '=')  ||
                 (_c == '<')  ||
                 (_c == '>') );
    }

    // ascii_iequals
    //   function: whether _text is _word, ASCII letters compared
    // without their case, as CSS compares its keywords.
    inline
    bool ascii_iequals(
        const std::string& _text,
        const char*        _word
    )
    {
        std::size_t at = 0u;

        // each character of the word, against the text's
        for (; _word[at] != '\0'; ++at)
        {
            // the text ends before the word does
            if (at >= _text.size())
            {
                return false;
            }

            char a = _text[at];
            char b = _word[at];

            // an upper-case letter of the text, as its lower case
            if ( (a >= 'A')  &&
                 (a <= 'Z') )
            {
                a = static_cast<char>((a - 'A') + 'a');
            }

            // and of the word
            if ( (b >= 'A')  &&
                 (b <= 'Z') )
            {
                b = static_cast<char>((b - 'A') + 'a');
            }

            // a character that differs
            if (a != b)
            {
                return false;
            }
        }

        return (at == _text.size());
    }

    // is_custom_name
    //   function: whether _name is a custom name, which begins with
    // two hyphens and keeps its case: a custom property's, or a
    // custom function's.
    inline
    bool is_custom_name(
        const std::string& _name
    )
    {
        return ( (_name.size() >= 2u)  &&
                 (_name[0] == '-')     &&
                 (_name[1] == '-') );
    }

    // ascii_lower
    //   function: _text with its ASCII upper-case letters in lower
    // case, as CSS reads a name it compares without case; any other
    // byte is kept.
    inline
    std::string ascii_lower(
        const std::string& _text
    )
    {
        std::string out(_text);

        // each character, an upper-case letter lowered
        for (std::size_t i = 0u; i < out.size(); ++i)
        {
            // an ASCII upper-case letter
            if ( (out[i] >= 'A')  &&
                 (out[i] <= 'Z') )
            {
                out[i] = static_cast<char>((out[i] - 'A') + 'a');
            }
        }

        return out;
    }

    // css_name
    //   function: _name as CSS compares it: lowered, unless it is a
    // custom name, which keeps its case.
    inline
    std::string css_name(
        const std::string& _name
    )
    {
        return is_custom_name(_name) ? _name
                                     : ascii_lower(_name);
    }

    // ---- whitespace and comments -----------------------------

    // skip_ws_and_comments
    //   function: advances past any sequence of ASCII whitespace
    // and `/* ... */` block comments.  Updates the line/column
    // tracker on the underlying DTextParseState.
    inline
    void skip_ws_and_comments(
        DTextParseState& _s
    )
    {
        // loop: each iteration handles one whitespace run
        // followed by an optional comment.
        for (;;)
        {
            // skip whitespace
            while ( (!_s.at_end()) &&
                    (parse::DCharPredicateIsWhitespace::test(
                        _s.peek())) )
            {
                _s.advance_tracking(1);
            }

            // check for comment start
            if ( (_s.remaining() >= 2u)               &&
                 (_s.m_data[_s.m_offset]     == '/')  &&
                 (_s.m_data[_s.m_offset + 1] == '*') )
            {
                // consume the opening /*
                _s.advance_tracking(2);

                // advance until closing */ or EOF
                while (!_s.at_end())
                {
                    if ( (_s.remaining() >= 2u)               &&
                         (_s.m_data[_s.m_offset]     == '*')  &&
                         (_s.m_data[_s.m_offset + 1] == '/') )
                    {
                        _s.advance_tracking(2);

                        break;
                    }

                    _s.advance_tracking(1);
                }

                // loop to consume any trailing whitespace
                continue;
            }

            // no whitespace and no comment found
            break;
        }

        return;
    }

    // skip_comments
    //   function: advances past any comments at the cursor, and not
    // past whitespace, where a selector tells the two apart.
    inline
    void skip_comments(
        DTextParseState& _s
    )
    {
        // each comment, one directly after another
        while ( (_s.peek() == '/') &&
                (_s.peek_at(1) == '*') )
        {
            _s.advance_tracking(2);

            // to its end, or the input's
            while ( (!_s.at_end())          &&
                    ( (_s.peek() != '*') ||
                      (_s.peek_at(1) != '/') ) )
            {
                _s.advance_tracking(1);
            }

            _s.advance_tracking(2);
        }

        return;
    }

    // ---- identifier ------------------------------------------

    // parse_ident
    //   function: consumes a CSS identifier and returns it as a
    // std::string, its escapes read. CSS allows a leading hyphen
    // before a character that may begin one, an escape or a second
    // hyphen; this function admits each form.
    inline
    DParseResult<std::string> parse_ident(
        DTextParseState& _s
    )
    {
        std::string out;

        // the input ends where an identifier would start
        if (_s.at_end())
        {
            return DParseResult<std::string>::make_error(
                parse::DParseStatusEndOfInput,
                _s.m_offset,
                "expected identifier"
            );
        }

        // no identifier starts here; a stray '-' that belongs to a sign
        // or a combinator stays unconsumed
        if (!starts_ident(_s))
        {
            return DParseResult<std::string>::make_error(
                parse::DParseStatusFailure,
                _s.m_offset,
                "expected identifier"
            );
        }

        // a leading hyphen, taken as itself
        if (_s.peek() == '-')
        {
            out += '-';
            _s.advance_tracking(1);
        }

        consume_name(_s,
                     out);

        return DParseResult<std::string>(out);
    }

    // ---- string literal --------------------------------------

    // parse_string
    //   function: consumes a quoted string literal and returns
    // its contents: the surrounding quotes removed, its escapes
    // read, and a backslash before a line's end joining the two
    // lines, as CSS reads a string.
    //
    //   The literal opens with '"' or '\''. When the current char
    // is neither, a failure is returned with the state unchanged. One
    // the input ends inside fails too, unless _ends_with_input, when
    // the end closes it, as CSS closes a value's.
    inline
    DParseResult<std::string> parse_string(
        DTextParseState& _s,
        bool             _ends_with_input = false
    )
    {
        std::string out;
        char        quote;

        if (_s.at_end())
        {
            return DParseResult<std::string>::make_error(
                parse::DParseStatusEndOfInput,
                _s.m_offset,
                "expected string literal"
            );
        }

        quote = _s.peek();

        if ( (quote != '"') &&
             (quote != '\'') )
        {
            return DParseResult<std::string>::make_error(
                parse::DParseStatusFailure,
                _s.m_offset,
                "expected string literal"
            );
        }

        // consume opening quote
        _s.advance_tracking(1);

        // body
        while (!_s.at_end())
        {
            char c = _s.peek();

            // closing quote terminates the literal
            if (c == quote)
            {
                _s.advance_tracking(1);

                return DParseResult<std::string>(out);
            }

            // unescaped newline inside an unbroken string is
            // a parse error per CSS syntax
            if (is_newline(c))
            {
                return DParseResult<std::string>::make_error(
                    parse::DParseStatusFailure,
                    _s.m_offset,
                    "unterminated string literal"
                );
            }

            // a backslash before a line's end continues the string on
            // the next line; one the input ends after is dropped
            if ( (c == '\\')                                 &&
                 ( (_s.remaining() < 2u) ||
                   (is_newline(_s.peek_at(1))) )              )
            {
                const bool crlf = ( (_s.peek_at(1) == '\r')  &&
                                    (_s.peek_at(2) == '\n') );

                _s.advance_tracking(crlf ? 3u : 2u);

                continue;
            }

            // any other backslash begins an escape
            if (c == '\\')
            {
                consume_escape(_s,
                               out);

                continue;
            }

            out += c;
            _s.advance_tracking(1);
        }

        if (_ends_with_input)
        {
            return DParseResult<std::string>(out);
        }

        return DParseResult<std::string>::make_error(
            parse::DParseStatusEndOfInput,
            _s.m_offset,
            "unterminated string literal"
        );
    }

    // ---- number ----------------------------------------------

    // parse_number_value
    //   function: consumes a numeric literal (with optional sign,
    // fractional part, and exponent) and any trailing dimension
    // unit or `%`.  Produces a css_value of the appropriate kind.
    //
    //   The numeric scan is hand-rolled rather than going through
    // strtod so we know exactly which input bytes were consumed,
    // and so we never overrun the bounded buffer.
    inline
    DParseResult<ast::DCssValue> parse_number_value(
        DTextParseState& _s
    )
    {
        std::size_t start;
        bool        saw_digit;
        char        c;

        if (_s.at_end())
        {
            return DParseResult<ast::DCssValue>::make_error(
                parse::DParseStatusEndOfInput,
                _s.m_offset,
                "expected number"
            );
        }

        start     = _s.m_offset;
        saw_digit = false;

        // optional sign
        c = _s.peek();

        if ( (c == '+') ||
             (c == '-') )
        {
            _s.advance_tracking(1);
        }

        // integer part
        while ( (!_s.at_end()) &&
                (is_digit(_s.peek())) )
        {
            saw_digit = true;
            _s.advance_tracking(1);
        }

        // fractional part
        if ( (!_s.at_end())           &&
             (_s.peek() == '.')       &&
             (_s.peek_at(1) != '\0')  &&
             (is_digit(_s.peek_at(1))) )
        {
            _s.advance_tracking(1); // consume '.'

            while ( (!_s.at_end()) &&
                    (is_digit(_s.peek())) )
            {
                saw_digit = true;
                _s.advance_tracking(1);
            }
        }

        // require at least one digit overall
        if (!saw_digit)
        {
            _s.m_offset = start; // best-effort rollback (line/col
                               // unchanged because no '\n' seen)
            return DParseResult<ast::DCssValue>::make_error(
                parse::DParseStatusFailure,
                start,
                "expected number"
            );
        }

        // exponent
        if ( (!_s.at_end()) &&
             ( (_s.peek() == 'e') ||
               (_s.peek() == 'E') ) )
        {
            std::size_t exp_save = _s.m_offset;
            bool        exp_ok   = false;

            _s.advance_tracking(1);

            if ( (!_s.at_end()) &&
                 ( (_s.peek() == '+') ||
                   (_s.peek() == '-') ) )
            {
                _s.advance_tracking(1);
            }

            while ( (!_s.at_end()) &&
                    (is_digit(_s.peek())) )
            {
                exp_ok = true;
                _s.advance_tracking(1);
            }

            if (!exp_ok)
            {
                // not actually an exponent; restore. (unit may
                // be 'em' or 'ex' starting with 'e'.)
                _s.m_offset = exp_save;
            }
        }

        // materialise the numeric value via std::strtod on a
        // temporary copy.  The byte range is bounded so this is
        // safe and constant-time in practice.
        ast::DCssValue v;
        std::string    num_text(_s.m_data + start, _s.m_offset - start);

        v.m_number = std::strtod(num_text.c_str(), nullptr);

        // dimension unit or percentage
        if ( (!_s.at_end()) &&
             (_s.peek() == '%') )
        {
            _s.advance_tracking(1);
            v.m_kind = ast::DCssValueKindPercentage;
        }
        else if (starts_ident(_s))
        {
            v.m_unit = parse_ident(_s).value();
            v.m_kind = ast::DCssValueKindNumber;
        }
        else
        {
            v.m_kind = ast::DCssValueKindNumber;
        }

        return DParseResult<ast::DCssValue>(v);
    }

    // ---- value component (forward-declared for recursion) ----

    inline
    DParseResult<ast::DCssValue> parse_value_component(
        DTextParseState& _s,
        int              _depth
    );

    // parse_value_list_until
    //   function: consumes a sequence of value components up to
    // (but not including) one of the supplied delimiter chars,
    // ';', '}', '!', or end-of-input.
    inline
    DParseResult<ast::DCssValueList> parse_value_list_until(
        DTextParseState& _s,
        char              _stop_a,
        char              _stop_b,
        int               _depth
    )
    {
        ast::DCssValueList out;

        // bound recursion depth
        if (_depth > D_CSS_MAX_VALUE_DEPTH)
        {
            return DParseResult<ast::DCssValueList>::make_error(
                parse::DParseStatusFailure,
                _s.m_offset,
                "value-list nesting too deep"
            );
        }

        for (;;)
        {
            skip_ws_and_comments(_s);

            if (_s.at_end())
            {
                break;
            }

            char c = _s.peek();

            // structural terminators
            if ( (c == _stop_a)  ||
                 (c == _stop_b)  ||
                 (c == ';')      ||
                 (c == '}')      ||
                 (c == '!') )
            {
                break;
            }

            auto comp = parse_value_component(_s, _depth);

            if (!comp.ok())
            {
                return DParseResult<ast::DCssValueList>(comp.error());
            }

            out.push_back(comp.value());
        }

        return DParseResult<ast::DCssValueList>(out);
    }

    // parse_string_value
    //   function: consumes a quoted string as a string component,
    // its quotes removed and its escapes read; the end of the input
    // closes one it is in.
    inline
    DParseResult<ast::DCssValue> parse_string_value(
        DTextParseState& _s
    )
    {
        auto text = parse_string(_s,
                                 true);

        // a string a line's end breaks off
        if (!text.ok())
        {
            return DParseResult<ast::DCssValue>(text.error());
        }

        ast::DCssValue value;

        value.m_kind = ast::DCssValueKindString;
        value.m_text = text.value();

        return DParseResult<ast::DCssValue>(value);
    }

    // parse_hash_value
    //   function: consumes a hash, `#` and the identifier characters
    // after it (a colour such as #fff), as a hash component holding
    // the characters.
    inline
    DParseResult<ast::DCssValue> parse_hash_value(
        DTextParseState& _s
    )
    {
        const std::size_t start = _s.m_offset;
        ast::DCssValue    value;

        _s.advance_tracking(1);
        consume_name(_s,
                     value.m_text);

        // a `#` with nothing after it
        if (_s.m_offset == (start + 1u))
        {
            return DParseResult<ast::DCssValue>::make_error(
                parse::DParseStatusFailure,
                start,
                "empty hash token"
            );
        }

        value.m_kind = ast::DCssValueKindHash;

        return DParseResult<ast::DCssValue>(value);
    }

    // parse_call_value
    //   function: consumes the arguments of a call whose `(` the
    // caller has consumed, and its `)`, as a function component
    // named _name: a function's name, or empty for a parenthesised
    // group such as a media query's `(min-width: 600px)`. The end of
    // the input closes one it is in, as it closes a block.
    inline
    DParseResult<ast::DCssValue> parse_call_value(
        DTextParseState&   _s,
        const std::string& _name,
        int                _depth
    )
    {
        auto args = parse_value_list_until(_s,
                                           ')',
                                           ')',
                                           _depth + 1);

        // an argument that does not read
        if (!args.ok())
        {
            return DParseResult<ast::DCssValue>(args.error());
        }

        skip_ws_and_comments(_s);

        // the call is not closed, by its `)` or by the input's end
        if ( (!_s.at_end()) &&
             (_s.peek() != ')') )
        {
            return DParseResult<ast::DCssValue>::make_error(
                parse::DParseStatusFailure,
                _s.m_offset,
                "expected ')' in function call"
            );
        }

        _s.advance_tracking(1);

        ast::DCssValue value;

        value.m_kind = ast::DCssValueKindFunction;
        value.m_text = _name;
        value.m_args = args.value();

        return DParseResult<ast::DCssValue>(value);
    }

    // parse_url_value
    //   function: consumes an unquoted URL, the text after `url(` up
    // to its `)`, which the caller has seen is not a quote, as a
    // `url` function component whose one argument is a string
    // holding the URL, as `url("...")` gives it. Spaces may stand
    // around the URL but not inside it, and it holds no quote or
    // `(`; a `\` reads an escape, as CSS reads an unquoted URL, and
    // one before a line's end fails it. The end of the input closes
    // it, as it closes a call.
    inline
    DParseResult<ast::DCssValue> parse_url_value(
        DTextParseState&   _s,
        const std::string& _name
    )
    {
        ast::DCssValue url;

        url.m_kind = ast::DCssValueKindString;

        // the URL's characters, up to a space or its `)`
        while ( (!_s.at_end())      &&
                (_s.peek() != ')')  &&
                (!parse::DCharPredicateIsWhitespace::test(_s.peek())) )
        {
            const char c = _s.peek();

            // an escape, read as what it stands for
            if (starts_escape(c,
                              _s.peek_at(1)))
            {
                consume_escape(_s,
                               url.m_text);

                continue;
            }

            // a character an unquoted URL may not hold
            if ( (c == '"')   ||
                 (c == '\'')  ||
                 (c == '(')   ||
                 (c == '\\') )
            {
                return DParseResult<ast::DCssValue>::make_error(
                    parse::DParseStatusFailure,
                    _s.m_offset,
                    "unexpected character in an unquoted URL"
                );
            }

            url.m_text += c;
            _s.advance_tracking(1);
        }

        skip_ws_and_comments(_s);

        // the URL is not closed, by its `)` or by the input's end
        if ( (!_s.at_end()) &&
             (_s.peek() != ')') )
        {
            return DParseResult<ast::DCssValue>::make_error(
                parse::DParseStatusFailure,
                _s.m_offset,
                "expected ')' after an unquoted URL"
            );
        }

        _s.advance_tracking(1);

        ast::DCssValue value;

        value.m_kind = ast::DCssValueKindFunction;
        value.m_text = _name;
        value.m_args.push_back(url);

        return DParseResult<ast::DCssValue>(value);
    }

    // parse_ident_value
    //   function: consumes an identifier, and the call that follows
    // it at once, if one does: an identifier component, or a
    // function component holding its name and arguments. A `url(`
    // whose argument is not quoted reads its URL whole.
    inline
    DParseResult<ast::DCssValue> parse_ident_value(
        DTextParseState& _s,
        int              _depth
    )
    {
        auto name = parse_ident(_s);

        // no identifier starts here
        if (!name.ok())
        {
            return DParseResult<ast::DCssValue>(name.error());
        }

        // an identifier alone
        if ( (_s.at_end())          ||
             (_s.peek() != '(') )
        {
            ast::DCssValue value;

            value.m_kind = ast::DCssValueKindIdent;
            value.m_text = name.value();

            return DParseResult<ast::DCssValue>(value);
        }

        _s.advance_tracking(1);

        // a url( that holds its URL unquoted
        if (ascii_iequals(name.value(),
                          "url"))
        {
            skip_ws_and_comments(_s);

            // the URL is unquoted, or empty
            if ( (_s.peek() != '"')   &&
                 (_s.peek() != '\'') )
            {
                return parse_url_value(_s,
                                       css_name(name.value()));
            }
        }

        return parse_call_value(_s,
                                css_name(name.value()),
                                _depth);
    }

    // parse_value_component
    //   function: consumes a single value-list component: a number,
    // a string, a hash, an identifier or function call, a
    // parenthesised group, or a delimiter.
    inline
    DParseResult<ast::DCssValue> parse_value_component(
        DTextParseState& _s,
        int              _depth
    )
    {
        // the input ends where a component was expected
        if (_s.at_end())
        {
            return DParseResult<ast::DCssValue>::make_error(
                parse::DParseStatusEndOfInput,
                _s.m_offset,
                "expected value component"
            );
        }

        const char c    = _s.peek();
        const char next = _s.peek_at(1);

        // a number, signed or not
        if (starts_number(c,
                          next,
                          _s.peek_at(2)))
        {
            return parse_number_value(_s);
        }

        // a quoted string
        if ( (c == '"')   ||
             (c == '\'') )
        {
            return parse_string_value(_s);
        }

        // a hash, typically a colour
        if (c == '#')
        {
            return parse_hash_value(_s);
        }

        // an identifier, or a function call
        if (starts_ident(_s))
        {
            return parse_ident_value(_s,
                                     _depth);
        }

        // a parenthesised group
        if (c == '(')
        {
            _s.advance_tracking(1);

            return parse_call_value(_s,
                                    std::string(),
                                    _depth);
        }

        // a delimiter
        if (is_value_delim(c))
        {
            _s.advance_tracking(1);

            ast::DCssValue value;

            value.m_kind = ast::DCssValueKindDelim;
            value.m_text = std::string(1u,
                                       c);

            return DParseResult<ast::DCssValue>(value);
        }

        return DParseResult<ast::DCssValue>::make_error(
            parse::DParseStatusFailure,
            _s.m_offset,
            "unexpected character in value"
        );
    }

    // ---- declarations ----------------------------------------

    // parse_declaration
    //   function: consumes a single property:value declaration,
    // optionally suffixed by `!important`.  The trailing `;` is
    // NOT consumed - the caller handles it as a separator.
    inline
    DParseResult<ast::DCssDeclaration> parse_declaration(
        DTextParseState& _s
    )
    {
        ast::DCssDeclaration decl;

        skip_ws_and_comments(_s);

        // property name
        auto name = parse_ident(_s);

        if (!name.ok())
        {
            return DParseResult<ast::DCssDeclaration>(name.error());
        }

        decl.m_property = css_name(name.value());

        skip_ws_and_comments(_s);

        // mandatory ':'
        if ( (_s.at_end()) ||
             (_s.peek() != ':') )
        {
            return DParseResult<ast::DCssDeclaration>::make_error(
                parse::DParseStatusFailure,
                _s.m_offset,
                "expected ':' after property name"
            );
        }

        _s.advance_tracking(1);

        // value list
        auto vl = parse_value_list_until(_s, ';', '}', 0);

        if (!vl.ok())
        {
            return DParseResult<ast::DCssDeclaration>(vl.error());
        }

        decl.m_value = vl.value();

        skip_ws_and_comments(_s);

        // optional !important
        if ( (!_s.at_end()) &&
             (_s.peek() == '!') )
        {
            _s.advance_tracking(1);

            skip_ws_and_comments(_s);

            auto kw = parse_ident(_s);

            if ( (!kw.ok())                          ||
                 (!ascii_iequals(kw.value(),
                                 "important")) )
            {
                return DParseResult<ast::DCssDeclaration>::make_error(
                    parse::DParseStatusFailure,
                    _s.m_offset,
                    "expected 'important' after '!'"
                );
            }

            decl.m_important = true;

            skip_ws_and_comments(_s);
        }

        // an empty value is no property's value but a custom one's
        if ( (decl.m_value.empty())                &&
             (!is_custom_name(decl.m_property)) )
        {
            return DParseResult<ast::DCssDeclaration>::make_error(
                parse::DParseStatusFailure,
                _s.m_offset,
                "expected a value after ':'"
            );
        }

        return DParseResult<ast::DCssDeclaration>(decl);
    }

    // ---- selector pieces -------------------------------------

    // forward declarations for selector recursion (:not(...))
    inline
    DParseResult<ast::DCssCompoundSelector> parse_compound(
        DTextParseState& _s
    );

    // parse_attribute_selector
    //   function: consumes a `[attr op value i?]` block, with the
    // opening `[` already consumed by the caller.
    inline
    DParseResult<ast::DCssSimpleSelector> parse_attribute_selector(
        DTextParseState& _s
    )
    {
        ast::DCssSimpleSelector ss;

        ss.m_kind = ast::DCssSimpleKindAttribute;

        skip_ws_and_comments(_s);

        auto name = parse_ident(_s);

        if (!name.ok())
        {
            return DParseResult<ast::DCssSimpleSelector>(name.error());
        }

        ss.m_name = name.value();

        skip_ws_and_comments(_s);

        if (_s.at_end())
        {
            return DParseResult<ast::DCssSimpleSelector>::make_error(
                parse::DParseStatusEndOfInput,
                _s.m_offset,
                "unterminated attribute selector"
            );
        }

        char c = _s.peek();

        // bare presence test: `[attr]`
        if (c == ']')
        {
            _s.advance_tracking(1);

            ss.m_attribute_op = ast::DCssAttributeOpPresence;

            return DParseResult<ast::DCssSimpleSelector>(ss);
        }

        // recognise the operator
        ast::DCssAttributeOp op = ast::DCssAttributeOpExact;

        if (c == '=')
        {
            _s.advance_tracking(1);
            op = ast::DCssAttributeOpExact;
        }
        else if ( (_s.remaining() >= 2u) &&
                  (_s.peek_at(1) == '=') )
        {
            switch (c)
            {
                case '~': op = ast::DCssAttributeOpWord;      break;
                case '|': op = ast::DCssAttributeOpLang;      break;
                case '^': op = ast::DCssAttributeOpPrefix;    break;
                case '$': op = ast::DCssAttributeOpSuffix;    break;
                case '*': op = ast::DCssAttributeOpSubstring; break;
                default:
                    return DParseResult<ast::DCssSimpleSelector>::make_error(
                        parse::DParseStatusFailure,
                        _s.m_offset,
                        "unknown attribute selector operator"
                    );
            }

            _s.advance_tracking(2);
        }
        else
        {
            return DParseResult<ast::DCssSimpleSelector>::make_error(
                parse::DParseStatusFailure,
                _s.m_offset,
                "expected attribute selector operator"
            );
        }

        ss.m_attribute_op = op;

        skip_ws_and_comments(_s);

        // value is either a string or an ident
        if (_s.at_end())
        {
            return DParseResult<ast::DCssSimpleSelector>::make_error(
                parse::DParseStatusEndOfInput,
                _s.m_offset,
                "expected attribute value"
            );
        }

        char vc = _s.peek();

        if ( (vc == '"') ||
             (vc == '\'') )
        {
            auto str = parse_string(_s);

            if (!str.ok())
            {
                return DParseResult<ast::DCssSimpleSelector>(str.error());
            }

            ss.m_attribute_value = str.value();
        }
        else
        {
            auto id = parse_ident(_s);

            if (!id.ok())
            {
                return DParseResult<ast::DCssSimpleSelector>(id.error());
            }

            ss.m_attribute_value = id.value();
        }

        skip_ws_and_comments(_s);

        // optional case-insensitive flag (CSS Selectors 4: `i`)
        if ( (!_s.at_end()) &&
             ( (_s.peek() == 'i') || (_s.peek() == 'I') ) )
        {
            ss.m_attribute_case_insensitive = true;
            _s.advance_tracking(1);

            skip_ws_and_comments(_s);
        }

        if ( (_s.at_end()) ||
             (_s.peek() != ']') )
        {
            return DParseResult<ast::DCssSimpleSelector>::make_error(
                parse::DParseStatusFailure,
                _s.m_offset,
                "expected ']' to close attribute selector"
            );
        }

        _s.advance_tracking(1);

        return DParseResult<ast::DCssSimpleSelector>(ss);
    }

    // parse_simple
    //   function: consumes a single simple selector.  Recognises
    // type, *, #id, .class, [attr...], :pseudo, ::pseudo, and
    // :not(...).  Returns an error (with state unchanged) if no
    // simple selector starts at the current position.
    inline
    DParseResult<ast::DCssSimpleSelector> parse_simple(
        DTextParseState& _s
    )
    {
        if (_s.at_end())
        {
            return DParseResult<ast::DCssSimpleSelector>::make_error(
                parse::DParseStatusEndOfInput,
                _s.m_offset,
                "expected simple selector"
            );
        }

        char c = _s.peek();

        // universal
        if (c == '*')
        {
            _s.advance_tracking(1);

            ast::DCssSimpleSelector ss;
            ss.m_kind = ast::DCssSimpleKindUniversal;

            return DParseResult<ast::DCssSimpleSelector>(ss);
        }

        // id
        if (c == '#')
        {
            _s.advance_tracking(1);

            auto id = parse_ident(_s);

            if (!id.ok())
            {
                return DParseResult<ast::DCssSimpleSelector>(id.error());
            }

            ast::DCssSimpleSelector ss;
            ss.m_kind = ast::DCssSimpleKindId;
            ss.m_name = id.value();

            return DParseResult<ast::DCssSimpleSelector>(ss);
        }

        // class
        if (c == '.')
        {
            _s.advance_tracking(1);

            auto id = parse_ident(_s);

            if (!id.ok())
            {
                return DParseResult<ast::DCssSimpleSelector>(id.error());
            }

            ast::DCssSimpleSelector ss;
            ss.m_kind = ast::DCssSimpleKindClass;
            ss.m_name = id.value();

            return DParseResult<ast::DCssSimpleSelector>(ss);
        }

        // attribute
        if (c == '[')
        {
            _s.advance_tracking(1);

            return parse_attribute_selector(_s);
        }

        // pseudo (class or element)
        if (c == ':')
        {
            bool is_element = false;

            _s.advance_tracking(1);

            if ( (!_s.at_end()) &&
                 (_s.peek() == ':') )
            {
                _s.advance_tracking(1);
                is_element = true;
            }

            auto id = parse_ident(_s);

            if (!id.ok())
            {
                return DParseResult<ast::DCssSimpleSelector>(id.error());
            }

            // a pseudo's name is read without regard to case
            ast::DCssSimpleSelector ss;
            ss.m_name = ascii_lower(id.value());

            // the four pseudo-elements CSS 2 wrote with one colon
            is_element = ( (is_element)                              ||
                           (ss.m_name == std::string("before"))      ||
                           (ss.m_name == std::string("after"))       ||
                           (ss.m_name == std::string("first-line"))  ||
                           (ss.m_name == std::string("first-letter")) );

            // :not(...) is a special-cased pseudo-class that
            // hosts a nested compound selector.
            if ( (!is_element)                      &&
                 (ss.m_name == std::string("not"))  &&
                 (!_s.at_end())                     &&
                 (_s.peek() == '(') )
            {
                _s.advance_tracking(1); // consume '('

                skip_ws_and_comments(_s);

                auto inner = parse_compound(_s);

                if (!inner.ok())
                {
                    return DParseResult<ast::DCssSimpleSelector>(
                        inner.error()
                    );
                }

                skip_ws_and_comments(_s);

                if ( (_s.at_end()) ||
                     (_s.peek() != ')') )
                {
                    return DParseResult<ast::DCssSimpleSelector>::make_error(
                        parse::DParseStatusFailure,
                        _s.m_offset,
                        "expected ')' to close :not()"
                    );
                }

                _s.advance_tracking(1);

                ss.m_kind    = ast::DCssSimpleKindNegation;
                ss.m_negated = std::make_shared<ast::DCssCompoundSelector>(
                    inner.value()
                );

                return DParseResult<ast::DCssSimpleSelector>(ss);
            }

            // generic functional pseudo: capture argument as a
            // raw string for the host to interpret.
            if ( (!_s.at_end()) &&
                 (_s.peek() == '(') )
            {
                std::size_t arg_start;

                _s.advance_tracking(1); // consume '('

                arg_start = _s.m_offset;

                // simple greedy scan to matching ')'.  Nesting
                // and quoted strings inside pseudo args are not
                // common but we handle one level of parens.
                int depth = 1;

                while ( (!_s.at_end()) &&
                        (depth > 0) )
                {
                    char pc = _s.peek();

                    if (pc == '(')
                    {
                        depth += 1;
                    }
                    else if (pc == ')')
                    {
                        depth -= 1;

                        if (depth == 0)
                        {
                            break;
                        }
                    }

                    _s.advance_tracking(1);
                }

                if ( (_s.at_end()) ||
                     (_s.peek() != ')') )
                {
                    return DParseResult<ast::DCssSimpleSelector>::make_error(
                        parse::DParseStatusFailure,
                        _s.m_offset,
                        "unterminated pseudo-class argument"
                    );
                }

                ss.m_pseudo_arg = std::string(
                    _s.m_data + arg_start,
                    _s.m_offset - arg_start
                );

                _s.advance_tracking(1); // consume ')'
            }

            ss.m_kind = is_element
                          ? ast::DCssSimpleKindPseudoElement
                          : ast::DCssSimpleKindPseudoClass;

            return DParseResult<ast::DCssSimpleSelector>(ss);
        }

        // type selector (bare ident, possibly leading hyphen)
        if (starts_ident(_s))
        {
            auto id = parse_ident(_s);

            if (!id.ok())
            {
                return DParseResult<ast::DCssSimpleSelector>(id.error());
            }

            ast::DCssSimpleSelector ss;
            ss.m_kind = ast::DCssSimpleKindType;
            ss.m_name = id.value();

            return DParseResult<ast::DCssSimpleSelector>(ss);
        }

        return DParseResult<ast::DCssSimpleSelector>::make_error(
            parse::DParseStatusFailure,
            _s.m_offset,
            "no simple selector at position"
        );
    }

    // parse_compound
    //   function: consumes one or more simple selectors with no
    // whitespace between them; a comment between them is nothing.
    // Fails if no simple selector is present at the current position,
    // or if a type selector or `*` stands anywhere but first.
    inline
    DParseResult<ast::DCssCompoundSelector> parse_compound(
        DTextParseState& _s
    )
    {
        ast::DCssCompoundSelector cs;

        // first simple is mandatory
        auto first = parse_simple(_s);

        if (!first.ok())
        {
            return DParseResult<ast::DCssCompoundSelector>(first.error());
        }

        cs.m_simples.push_back(first.value());

        // greedily collect adjacent simples until a non-simple
        // boundary is hit (whitespace, combinator, comma, '{', ...)
        for (;;)
        {
            skip_comments(_s);

            if (_s.at_end())
            {
                break;
            }

            char c = _s.peek();

            // whitespace and structural chars terminate the
            // compound
            if ( (parse::DCharPredicateIsWhitespace::test(c))  ||
                 (c == ',')                                    ||
                 (c == '{')                                    ||
                 (c == '>')                                    ||
                 (c == '+')                                    ||
                 (c == '~')                                    ||
                 (c == ')') )
            {
                break;
            }

            // a type selector, or `*`, comes first or not at all
            if ( (c == '*') ||
                 (starts_ident(_s)) )
            {
                return DParseResult<ast::DCssCompoundSelector>::make_error(
                    parse::DParseStatusFailure,
                    _s.m_offset,
                    "a type selector after another in its compound"
                );
            }

            auto next = parse_simple(_s);

            // neither a boundary nor a simple selector: no selector
            if (!next.ok())
            {
                return DParseResult<ast::DCssCompoundSelector>(next.error());
            }

            cs.m_simples.push_back(next.value());
        }

        return DParseResult<ast::DCssCompoundSelector>(cs);
    }

    // parse_complex
    //   function: consumes a chain of compounds joined by
    // combinators.  Stops at ',', '{', or end-of-input.
    inline
    DParseResult<ast::DCssComplexSelector> parse_complex(
        DTextParseState& _s
    )
    {
        ast::DCssComplexSelector cx;

        skip_ws_and_comments(_s);

        // head compound
        auto head = parse_compound(_s);

        if (!head.ok())
        {
            return DParseResult<ast::DCssComplexSelector>(head.error());
        }

        cx.m_head = head.value();

        // chain
        for (;;)
        {
            std::size_t before_ws = _s.m_offset;
            bool        had_ws    = false;

            // distinguish "whitespace then more selector" (descendant
            // combinator) from "whitespace at end of selector".
            while ( (!_s.at_end()) &&
                    (parse::DCharPredicateIsWhitespace::test(
                        _s.peek())) )
            {
                _s.advance_tracking(1);
                had_ws = true;
            }

            // also tolerate comments here
            if ( (_s.remaining() >= 2u)               &&
                 (_s.m_data[_s.m_offset]     == '/')  &&
                 (_s.m_data[_s.m_offset + 1] == '*') )
            {
                skip_ws_and_comments(_s);
                had_ws = true;
            }

            if (_s.at_end())
            {
                break;
            }

            char c = _s.peek();

            // end of selector - caller resumes
            if ( (c == ',')  ||
                 (c == '{')  ||
                 (c == ')') )
            {
                break;
            }

            ast::DCssCombinator  combinator = ast::DCssCombinatorDescendant;
            ast::DCssComplexStep step;

            if ( (c == '>')  ||
                 (c == '+')  ||
                 (c == '~') )
            {
                _s.advance_tracking(1);

                combinator = (c == '>') ? ast::DCssCombinatorChild
                           : (c == '+') ? ast::DCssCombinatorAdjacentSibling
                                        : ast::DCssCombinatorGeneralSibling;

                skip_ws_and_comments(_s);
            }
            else if (had_ws)
            {
                combinator = ast::DCssCombinatorDescendant;
            }
            else
            {
                // no whitespace and no explicit combinator - but
                // we did not match a structural terminator either.
                // Restore the offset and bail (the caller decides).
                _s.m_offset = before_ws;
                break;
            }

            auto comp = parse_compound(_s);

            if (!comp.ok())
            {
                return DParseResult<ast::DCssComplexSelector>(comp.error());
            }

            step.m_combinator = combinator;
            step.m_compound   = comp.value();

            cx.m_tail.push_back(step);
        }

        return DParseResult<ast::DCssComplexSelector>(cx);
    }

    // ---- specificity -----------------------------------------

    // pack_specificity
    //   function: composes the three specificity component counts
    // into a single uint32_t with saturation at 255 per byte.
    D_STATIC_CONSTEXPR_INLINE
    re_std::uint32_t pack_specificity(
        unsigned _a,
        unsigned _b,
        unsigned _c
    )
    {
        return ( ( ((_a > 255u) ? 255u : _a) << 16 ) |
                 ( ((_b > 255u) ? 255u : _b) <<  8 ) |
                 ( ((_c > 255u) ? 255u : _c)       ) );
    }

    // accumulate_compound_specificity
    //   function: walks every simple inside _cs and bumps the
    // appropriate specificity component counters.
    inline
    void accumulate_compound_specificity(
        const ast::DCssCompoundSelector& _cs,
        unsigned&                        _a,
        unsigned&                        _b,
        unsigned&                        _c
    )
    {
        std::size_t i;

        for (i = 0u; i < _cs.m_simples.size(); ++i)
        {
            const ast::DCssSimpleSelector& s = _cs.m_simples[i];

            switch (s.m_kind)
            {
                case ast::DCssSimpleKindUniversal:
                    // universal contributes 0
                    break;

                case ast::DCssSimpleKindType:
                case ast::DCssSimpleKindPseudoElement:
                    _c += 1u;
                    break;

                case ast::DCssSimpleKindClass:
                case ast::DCssSimpleKindAttribute:
                case ast::DCssSimpleKindPseudoClass:
                    _b += 1u;
                    break;

                case ast::DCssSimpleKindId:
                    _a += 1u;
                    break;

                case ast::DCssSimpleKindNegation:
                    // :not() contributes the specificity of its
                    // argument, with the wrapper itself adding 0.
                    if (s.m_negated)
                    {
                        accumulate_compound_specificity(*s.m_negated,
                                                        _a,
                                                        _b,
                                                        _c);
                    }
                    break;
            }
        }

        return;
    }

    // compute_specificity
    //   function: computes and stores the packed specificity for
    // a complex selector.
    inline
    void compute_specificity(
        ast::DCssComplexSelector& _cx
    )
    {
        unsigned a = 0u;
        unsigned b = 0u;
        unsigned c = 0u;
        std::size_t i;

        accumulate_compound_specificity(_cx.m_head, a, b, c);

        for (i = 0u; i < _cx.m_tail.size(); ++i)
        {
            accumulate_compound_specificity(_cx.m_tail[i].m_compound,
                                            a,
                                            b,
                                            c);
        }

        _cx.m_specificity = pack_specificity(a, b, c);

        return;
    }

    // ---- selector list ---------------------------------------

    // parse_selector_list
    //   function: consumes a comma-separated list of complex
    // selectors.  Stops at '{' or end-of-input.
    inline
    DParseResult<ast::DCssSelectorList> parse_selector_list(
        DTextParseState& _s
    )
    {
        ast::DCssSelectorList list;

        for (;;)
        {
            auto cx = parse_complex(_s);

            if (!cx.ok())
            {
                return DParseResult<ast::DCssSelectorList>(cx.error());
            }

            ast::DCssComplexSelector resolved = cx.value();
            compute_specificity(resolved);

            list.m_selectors.push_back(resolved);

            skip_ws_and_comments(_s);

            if (_s.at_end())
            {
                break;
            }

            if (_s.peek() != ',')
            {
                break;
            }

            _s.advance_tracking(1);

            skip_ws_and_comments(_s);
        }

        return DParseResult<ast::DCssSelectorList>(list);
    }

    // ---- declaration block -----------------------------------

    // skip_name
    //   function: consumes an identifier, and after `url` an unquoted
    // URL whole, whose quotes and `;` are its own, up to its `)`.
    inline
    void skip_name(
        DTextParseState& _s
    )
    {
        const bool is_url = ascii_iequals(parse_ident(_s).value(),
                                          "url");

        // a name alone, or another function's
        if ( (!is_url) ||
             (_s.peek() != '(') )
        {
            return;
        }

        DTextParseState after = _s;

        after.advance_tracking(1);
        skip_ws_and_comments(after);

        // a quoted URL is a string, which the caller reads
        if ( (after.peek() == '"')   ||
             (after.peek() == '\'') )
        {
            return;
        }

        // to the URL's `)`, an escaped one passed over
        while ( (!_s.at_end()) &&
                (_s.peek() != ')') )
        {
            _s.advance_tracking((_s.peek() == '\\') ? 2u : 1u);
        }

        _s.advance_tracking(1);

        return;
    }

    // skip_declaration
    //   function: consumes a declaration that does not read, up to and
    // not past the `;` that ends it, as CSS drops one: a `;` in a
    // string, a comment, a URL, or brackets of any kind is not its end.
    // In a block, a `}` that closes none of the declaration's own ends
    // it too, brackets left open or not; outside one, a `}` is a part
    // of it like any other.
    inline
    void skip_declaration(
        DTextParseState& _s,
        bool             _in_block
    )
    {
        std::string open;
        std::size_t braces = 0u;

        for (;;)
        {
            skip_ws_and_comments(_s);

            // the input, or the declaration, ends
            if ( (_s.at_end())       ||
                 ( (_s.peek() == ';')  &&
                   (open.empty()) )  ||
                 ( (_s.peek() == '}')  &&
                   (_in_block)         &&
                   (braces == 0u) ) )
            {
                return;
            }

            const char c = _s.peek();

            // a string, and a name, read whole
            if ( (c == '"')   ||
                 (c == '\'') )
            {
                (void)parse_string(_s);

                continue;
            }

            if (starts_ident(_s))
            {
                skip_name(_s);

                continue;
            }

            // a bracket opens, and is known by what closes it
            if ( (c == '(')  ||
                 (c == '[')  ||
                 (c == '{') )
            {
                open   += (c == '(') ? ')' : ( (c == '[') ? ']' : '}' );
                braces += (c == '{') ? 1u : 0u;
            }

            // a `}` closes its `{`, and whatever is open within it
            while ( (c == '}')     &&
                    (braces > 0u)  &&
                    (open[open.size() - 1u] != '}') )
            {
                open.erase(open.size() - 1u);
            }

            // the last bracket open closes
            if ( (!open.empty()) &&
                 (open[open.size() - 1u] == c) )
            {
                open.erase(open.size() - 1u);
                braces -= (c == '}') ? 1u : 0u;
            }

            _s.advance_tracking(1);
        }
    }

    // read_declaration
    //   function: consumes one declaration, up to and not past the `;`,
    // or the end of its block or of the input, that ends it, and adds
    // it to _out. One that does not read, or that ends before those, as
    // `b: c !important d` does, is dropped whole.
    inline
    void read_declaration(
        DTextParseState&                   _s,
        std::vector<ast::DCssDeclaration>& _out,
        bool                               _in_block
    )
    {
        const DTextParseState start = _s;
        auto                  decl  = parse_declaration(_s);

        skip_ws_and_comments(_s);

        // read, and to its end
        if ( (decl.ok()) &&
             ( (_s.at_end())       ||
               (_s.peek() == ';')  ||
               ( (_s.peek() == '}') &&
                 (_in_block) ) ) )
        {
            _out.push_back(decl.value());

            return;
        }

        _s = start;
        skip_declaration(_s,
                         _in_block);

        return;
    }

    // parse_declaration_block
    //   function: consumes `{ decl ; decl ; ... }` and returns
    // the decls.  The opening `{` must be the next non-ws char.
    inline
    DParseResult<std::vector<ast::DCssDeclaration>> parse_declaration_block(
        DTextParseState& _s
    )
    {
        std::vector<ast::DCssDeclaration> decls;

        skip_ws_and_comments(_s);

        if ( (_s.at_end()) ||
             (_s.peek() != '{') )
        {
            return DParseResult<std::vector<ast::DCssDeclaration>>::make_error(
                parse::DParseStatusFailure,
                _s.m_offset,
                "expected '{'"
            );
        }

        _s.advance_tracking(1);

        for (;;)
        {
            skip_ws_and_comments(_s);

            // the input ends: the block closes there, as CSS closes it
            if (_s.at_end())
            {
                break;
            }

            if (_s.peek() == '}')
            {
                _s.advance_tracking(1);

                break;
            }

            // tolerate stray ';'
            if (_s.peek() == ';')
            {
                _s.advance_tracking(1);
                continue;
            }

            read_declaration(_s,
                             decls,
                             true);
        }

        return DParseResult<std::vector<ast::DCssDeclaration>>(decls);
    }

    // ---- style rule ------------------------------------------

    // parse_style_rule
    //   function: consumes a `selector_list { declarations }`.
    inline
    DParseResult<ast::DCssStyleRule> parse_style_rule(
        DTextParseState& _s
    )
    {
        ast::DCssStyleRule rule;

        auto sels = parse_selector_list(_s);

        if (!sels.ok())
        {
            return DParseResult<ast::DCssStyleRule>(sels.error());
        }

        rule.m_selectors = sels.value();

        auto block = parse_declaration_block(_s);

        if (!block.ok())
        {
            return DParseResult<ast::DCssStyleRule>(block.error());
        }

        rule.m_declarations = block.value();

        return DParseResult<ast::DCssStyleRule>(rule);
    }

    // skip_bad_rule
    //   function: skips a rule that did not parse: up to the end of
    // the rule's own block, its braces counted and its strings and
    // comments skipped, or up to, and not past, a `}` met before the
    // rule's block opens, which closes the at-rule's block the rule is
    // in. An at-rule may end at a `;` before a block, too.
    inline
    void skip_bad_rule(
        DTextParseState& _s,
        bool             _is_at_rule = false
    )
    {
        int depth = 0;

        // each character, until the rule's block closes
        while (!_s.at_end())
        {
            skip_comments(_s);

            // a comment the input ends inside
            if (_s.at_end())
            {
                return;
            }

            const char        c    = _s.peek();
            const std::size_t from = _s.m_offset;

            // a string, whose braces are text
            if ( (c == '"')   ||
                 (c == '\'') )
            {
                auto skipped = parse_string(_s);

                (void)skipped;

                // a string that stops at once is a quote alone
                if (_s.m_offset == from)
                {
                    _s.advance_tracking(1);
                }

                continue;
            }

            // a `}` before the rule's block closes the at-rule's
            if ( (c == '}')     &&
                 (depth == 0) )
            {
                return;
            }

            // an escaped character is a part of a name
            _s.advance_tracking((c == '\\') ? 2u : 1u);

            // an at-rule with no block
            if ( (c == ';')     &&
                 (_is_at_rule)  &&
                 (depth == 0) )
            {
                return;
            }

            // a block opens
            if (c == '{')
            {
                depth += 1;
            }

            // a block closes
            if (c == '}')
            {
                depth -= 1;

                // the rule's own block, which ends the rule
                if (depth == 0)
                {
                    return;
                }
            }
        }

        return;
    }

    // ---- at-rule ---------------------------------------------

    // parse_at_rule
    //   function: consumes `@name prelude (; | { body })`.  The
    // `@` must be the next non-ws char on entry.  The body, when
    // present, is parsed as either a list of nested style rules
    // (if it contains `{`-introduced sub-rules) or a list of
    // declarations (if its first non-ws content looks like a
    // property:value pair).
    inline
    DParseResult<ast::DCssAtRule> parse_at_rule(
        DTextParseState& _s
    )
    {
        ast::DCssAtRule at;

        if ( (_s.at_end()) ||
             (_s.peek() != '@') )
        {
            return DParseResult<ast::DCssAtRule>::make_error(
                parse::DParseStatusFailure,
                _s.m_offset,
                "expected '@'"
            );
        }

        _s.advance_tracking(1);

        auto name = parse_ident(_s);

        if (!name.ok())
        {
            return DParseResult<ast::DCssAtRule>(name.error());
        }

        at.m_name = ascii_lower(name.value());

        // prelude: a value list ending at ';' or '{'
        auto prelude = parse_value_list_until(_s, ';', '{', 0);

        if (!prelude.ok())
        {
            return DParseResult<ast::DCssAtRule>(prelude.error());
        }

        at.m_prelude = prelude.value();

        skip_ws_and_comments(_s);

        if (_s.at_end())
        {
            return DParseResult<ast::DCssAtRule>(at);
        }

        // statement form: @name prelude ;
        if (_s.peek() == ';')
        {
            _s.advance_tracking(1);
            at.m_has_block = false;

            return DParseResult<ast::DCssAtRule>(at);
        }

        // block form: @name prelude { ... }
        if (_s.peek() != '{')
        {
            return DParseResult<ast::DCssAtRule>::make_error(
                parse::DParseStatusFailure,
                _s.m_offset,
                "expected ';' or '{' after at-rule prelude"
            );
        }

        at.m_has_block = true;

        // Heuristic:  peek inside the block.  If we see a `{`
        // before any `;` then this is a nested-rules block
        // (e.g. @media); otherwise it is a declarations block
        // (e.g. @font-face).  We do this with bounded scanning
        // so the cost stays linear.
        bool        nested_rules;
        std::size_t scan;
        int         depth;

        nested_rules = false;
        scan         = _s.m_offset + 1u; // skip the '{'
        depth        = 0;

        while (scan < _s.m_length)
        {
            char sc = _s.m_data[scan];

            // an escaped character is a part of a name
            if (sc == '\\')
            {
                scan += 2u;

                continue;
            }

            // a comment, whatever it holds
            if ( (sc == '/')                &&
                 (scan + 1u < _s.m_length)  &&
                 (_s.m_data[scan + 1u] == '*') )
            {
                scan += 2u;

                // to its end, or the input's
                while ( (scan < _s.m_length)          &&
                        ( (_s.m_data[scan] != '*')    ||
                          (scan + 1u >= _s.m_length)  ||
                          (_s.m_data[scan + 1u] != '/') ) )
                {
                    scan += 1u;
                }

                scan += 2u;

                continue;
            }

            if (sc == '"' || sc == '\'')
            {
                // skip quoted string
                char q = sc;

                scan += 1u;

                while ( (scan < _s.m_length) &&
                        (_s.m_data[scan] != q) )
                {
                    if ( (_s.m_data[scan] == '\\') &&
                         (scan + 1u < _s.m_length) )
                    {
                        scan += 2u;
                    }
                    else
                    {
                        scan += 1u;
                    }
                }

                if (scan < _s.m_length)
                {
                    scan += 1u;
                }

                continue;
            }

            if (sc == '{')
            {
                if (depth == 0)
                {
                    nested_rules = true;
                    break;
                }

                depth += 1;
            }
            else if (sc == '}')
            {
                if (depth == 0)
                {
                    break;
                }

                depth -= 1;
            }
            else if (sc == ';')
            {
                if (depth == 0)
                {
                    break;
                }
            }

            scan += 1u;
        }

        // commit the block parse
        if (nested_rules)
        {
            // consume '{', then parse a sequence of style rules
            // until we hit '}'.
            _s.advance_tracking(1);

            for (;;)
            {
                skip_ws_and_comments(_s);

                // the input ends: the block closes there, as CSS
                // closes it
                if (_s.at_end())
                {
                    break;
                }

                if (_s.peek() == '}')
                {
                    _s.advance_tracking(1);
                    break;
                }

                auto sub = parse_style_rule(_s);

                // a rule that does not parse is skipped, and the
                // block's other rules still read
                if (!sub.ok())
                {
                    skip_bad_rule(_s);

                    continue;
                }

                at.m_rules.push_back(sub.value());
            }
        }
        else
        {
            // declarations block
            auto block = parse_declaration_block(_s);

            if (!block.ok())
            {
                return DParseResult<ast::DCssAtRule>(block.error());
            }

            at.m_declarations = block.value();
        }

        return DParseResult<ast::DCssAtRule>(at);
    }

    // ---- stylesheet ------------------------------------------

    // parse_stylesheet
    //   function: top-level driver.  Consumes a sequence of style
    // rules and at-rules, performing block-level error recovery
    // so that one malformed rule does not poison the whole input.
    inline
    DParseResult<ast::DCssStylesheet> parse_stylesheet(
        DTextParseState& _s
    )
    {
        ast::DCssStylesheet sheet;
        const unsigned char* const bom =
            reinterpret_cast<const unsigned char*>(_s.m_data + _s.m_offset);

        // skip BOM
        if ( (_s.remaining() >= 3u)  &&
             (bom[0] == 0xefu)       &&
             (bom[1] == 0xbbu)       &&
             (bom[2] == 0xbfu) )
        {
            _s.advance_tracking(3);
        }

        for (;;)
        {
            skip_ws_and_comments(_s);

            if (_s.at_end())
            {
                break;
            }

            const DTextParseState start = _s;

            if (_s.peek() == '@')
            {
                auto at = parse_at_rule(_s);

                if (at.ok())
                {
                    sheet.m_at_rules.push_back(at.value());
                }
                else
                {
                    // recover: to its ';', or its block's end
                    _s = start;
                    skip_bad_rule(_s,
                                  true);

                    // a '}' with no block of its own is passed over
                    if (_s.peek() == '}')
                    {
                        _s.advance_tracking(1);
                    }
                }

                continue;
            }

            auto rule = parse_style_rule(_s);

            if (rule.ok())
            {
                sheet.m_rules.push_back(rule.value());
            }
            else
            {
                // recover: to its block's end, its inner blocks and
                // strings passed over
                _s = start;
                skip_bad_rule(_s);

                // a '}' with no block of its own is passed over
                if (_s.peek() == '}')
                {
                    _s.advance_tracking(1);
                }
            }
        }

        return DParseResult<ast::DCssStylesheet>(sheet);
    }

NS_END  // internal

// ================================================================
//  DCssSelectorParser
// ================================================================

// DCssSelectorParser
//   class: parses a single comma-separated list of complex
// selectors with no surrounding declaration block.  Suitable for
// the CSS_OM `querySelector(...)` use-case where the caller
// supplies just the selector text.
class DCssSelectorParser
    : public parse::DTextParserBase<DCssSelectorParser>
{
public:
    using result_type = ast::DCssSelectorList;

    // do_parse
    //   member: parses a selector list and returns it; trailing
    // whitespace is consumed but trailing non-selector text is
    // NOT.
    parse::DParseResult<ast::DCssSelectorList> do_parse(
        parse::DTextParseState& _state
    )
    {
        internal::skip_ws_and_comments(_state);

        return internal::parse_selector_list(_state);
    }
};

// ================================================================
//  DCssDeclarationParser
// ================================================================

// DCssDeclarationParser
//   class: parses a sequence of declarations terminated by ';'
// or end-of-input - the shape of an inline `style="..."`
// attribute value (without the surrounding `{}`).
class DCssDeclarationParser
    : public parse::DTextParserBase<DCssDeclarationParser>
{
public:
    using result_type = std::vector<ast::DCssDeclaration>;

    // do_parse
    //   member: parses zero or more declarations.  A malformed one
    // is dropped, up to its `;`; a `}` closes nothing here, and makes
    // malformed the declaration it stands in.
    parse::DParseResult<std::vector<ast::DCssDeclaration>> do_parse(
        parse::DTextParseState& _state
    )
    {
        std::vector<ast::DCssDeclaration> decls;

        for (;;)
        {
            internal::skip_ws_and_comments(_state);

            if (_state.at_end())
            {
                break;
            }

            if (_state.peek() == ';')
            {
                _state.advance_tracking(1);
                continue;
            }

            internal::read_declaration(_state,
                                       decls,
                                       false);
        }

        return parse::DParseResult<std::vector<ast::DCssDeclaration>>(
            decls
        );
    }
};

// ================================================================
//  DCssStylesheetParser
// ================================================================

// DCssStylesheetParser
//   class: parses a complete CSS stylesheet.  This is the
// typical entry point: construct an instance and feed it the
// source via `parse(DTextParseState&)` (inherited from
// DTextParserBase) or one of its convenience overloads.
class DCssStylesheetParser
    : public parse::DTextParserBase<DCssStylesheetParser>
{
public:
    using result_type = ast::DCssStylesheet;

    // do_parse
    //   member: parses a full stylesheet using error recovery
    // so that the entire input is always consumed.
    parse::DParseResult<ast::DCssStylesheet> do_parse(
        parse::DTextParseState& _state
    )
    {
        return internal::parse_stylesheet(_state);
    }
};

NS_END  // css
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_PARSERS_CSS_PARSER_HPP
