/*******************************************************************************
* djinterp [utility]                                            layout_parse.hpp
*
* The textual construction surface - a block-form DSL parsed into a DLayoutDoc.
*   A construct is a keyword, an optional quoted argument, optional key="value"
* attributes, and an optional { ... } child block:
*
*     section "Introduction" style="lead" {
*         content "intro.body"
*         section "Motivation" { content "intro.motivation" }
*     }
*
*   The top-level sequence of blocks is wrapped in the dialect's root construct.
* The result is the same annotated term the other surfaces produce.
*
*   Dialect-driven, nothing hardcoded. The grammar is configured by a
* DLayoutGrammar: which keywords are block constructs (keyword -> op), which are
* content leaves (keyword -> atom kind), the root op, and where a positional
* argument lands in the bag. The parser names no construct; a dialect supplies
* the table, exactly as the interpreter is driven by the signature.
*
*   The lexicon is that of modules/parse/c's scanner (expr/scan.h), which the C
* layout parser reads with: a keyword or key is a name (a letter, an underscore
* or a byte from 0x80, then those or digits, so UTF-8 passes whole); a string is
* in "double" or 'single' quotes, a backslash keeping the byte after it, and its
* text drops each backslash; { } = are marks; any other byte is a stray. A
* string the text ends before closing fails, as the end of input. The lexer here
* is this header's own, so the C++ needs no C.
*
*   On the parse subframework. This is a recursive descent over
* parse::parse_state<char>, returning parse::parse_result<...> - the
* subframework's carrier and result. Each sub-parser has the shape (parse_state&
* -> parse_result), which is the signature parser<R, E> erases, so lifting these
* onto the CRTP combinators (parser/combinators.hpp) is mechanical. A recursive
* descent is used here (rather than a self-referential combinator tree) because
* the recursive block rule needs the erased-handle knot, and this form is what
* was validated end to end.
*
*   Note: include paths are relative to /inc/djinterp/cpp/util/document/; adjust
* to your build's -I roots if they differ (the parse subframework sits at
* /inc/djinterp/parse, beside core rather than under it).
*
* HOW TO USE
* ----------
*   Parse text with a dialect's grammar, and check the result:
*
*     auto parsed = parse_document(source, report_grammar());
*
*     if (parsed.ok())
*     {
*         DLayoutDoc<DReportOp> doc = parsed.value();
*     }
*
* OPTIONS
* -------
*   The grammar, a DLayoutGrammar value given to each parse.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/document/layout/layout_parse.hpp
* link(s):   ch-parsing.tex, ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LAYOUT GRAMMAR
    --------------
2.  SCANNING
    --------
3.  BLOCK GRAMMAR
    -------------
4.  ENTRY
    -----
*/

#ifndef DJINTERP_UTIL_DOCUMENT_LAYOUT_PARSE_HPP
#define DJINTERP_UTIL_DOCUMENT_LAYOUT_PARSE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "../../../djinterp.hpp"                    // framework root
#include "./layout.hpp"                             // DLayoutDoc, DLayoutAtom,
                                                    // apply_node,
                                                    // make_leaf_node
#include "../../../../modules/parse/cpp/parse.hpp"  // DParseState,
                                                    // DParseResult,
                                                    // DParseStatus,
                                                    // DParseStatus*

#if D_ENV_LANG_IS_CPP14_OR_HIGHER


NS_DJINTERP


//==============================================================================
// 1.  LAYOUT GRAMMAR
//==============================================================================

// DLayoutGrammar
//   struct: the dialect's parse configuration - everything the generic parser
// needs to turn keywords into constructs, and nothing construct-specific baked
// in.  block_ops maps a keyword to its operator; leaf_words maps a keyword to
// the atom kind of the content leaf it builds; root_op wraps the top level; and
// arg_key names the bag entry a block's positional argument fills (a section's
// title, typically).  Specialised to the default DLayoutAtom, since parsing
// produces content references.
template<typename OpId>
struct DLayoutGrammar
{
    std::vector<std::pair<std::string, OpId> >                  block_ops;
    std::vector<std::pair<std::string, DLayoutAtom::kind_t> >    leaf_words;
    OpId                                                         root_op;
    std::string                                                  arg_key;

    /**
     * @brief Constructs an empty grammar, its positional argument's key
     *        "title".
     */
    DLayoutGrammar()
        : block_ops (),
          leaf_words(),
          root_op   (),
          arg_key   ("title")
    {}

    /**
     * @brief Looks up the operator for a block keyword.
     *
     * @param[in] _keyword  the keyword.
     * @return the operator, or null if the keyword is not a block keyword.
     */
    D_NODISCARD
    const OpId* op_for(
        const std::string& _keyword
    ) const
    {
        for (std::size_t _i = 0; _i < block_ops.size(); ++_i)
        {
            if (block_ops[_i].first == _keyword)
            {
                return &block_ops[_i].second;
            }
        }

        return D_NULLPTR;
    }

    /**
     * @brief Looks up the atom kind for a leaf keyword.
     *
     * @param[in]  _keyword  the keyword.
     * @param[out] _out      the kind, if found.
     * @return false if the keyword is not a leaf keyword.
     */
    D_NODISCARD
    bool leaf_kind_for(
        const std::string&   _keyword,
        DLayoutAtom::kind_t& _out
    ) const
    {
        for (std::size_t _i = 0; _i < leaf_words.size(); ++_i)
        {
            if (leaf_words[_i].first == _keyword)
            {
                _out = leaf_words[_i].second;

                return true;
            }
        }

        return false;
    }
};


//==============================================================================
// 2.  SCANNING
//==============================================================================

NS_INTERNAL

    // DLayoutTokenKind
    //   enum: what a token is: the end, a name, a closed string, a stray (a
    // byte that begins nothing, or a string the text ends before closing), or
    // one of the marks '{', '}' and '='.
    enum DLayoutTokenKind
    {
        layout_token_end,
        layout_token_name,
        layout_token_string,
        layout_token_stray,
        layout_token_open,
        layout_token_close,
        layout_token_equals
    };

    // DLayoutToken
    //   struct: a token: its kind, where it starts and how long it is, quotes
    // and all, and whether it is a string the text ends before closing.
    struct DLayoutToken
    {
        DLayoutTokenKind kind;
        std::size_t      offset;
        std::size_t      length;
        bool             unfinished;
    };

    /**
     * @brief Tells whether a byte is a blank to modules/parse/c's scanner
     *        (expr/scan.h): a space, tab, line feed, carriage return, form
     *        feed or vertical tab.
     *
     * @param[in] _c  the byte.
     * @return true if it is.
     */
    D_NODISCARD inline
    bool
    is_blank_byte(
        unsigned char _c
    )
    {
        return ( (_c == ' ')   ||
                 (_c == '\t')  ||
                 (_c == '\n')  ||
                 (_c == '\r')  ||
                 (_c == '\f')  ||
                 (_c == '\v') );
    }

    /**
     * @brief Tells whether a byte may begin a name: a letter, '_' or a byte
     *        from 0x80, so UTF-8 passes whole.
     *
     * @param[in] _c  the byte.
     * @return true if it may.
     */
    D_NODISCARD inline
    bool
    is_name_start(
        unsigned char _c
    )
    {
        return ( ( (_c >= 'a') &&
                   (_c <= 'z') )  ||
                 ( (_c >= 'A') &&
                   (_c <= 'Z') )  ||
                 (_c == '_')      ||
                 (_c >= 0x80u) );
    }

    /**
     * @brief Tells whether a byte may continue a name: one that may begin it,
     *        or a digit.
     *
     * @param[in] _c  the byte.
     * @return true if it may.
     */
    D_NODISCARD inline
    bool
    is_name_byte(
        unsigned char _c
    )
    {
        return ( (is_name_start(_c)) ||
                 ( (_c >= '0') &&
                   (_c <= '9') ) );
    }

    /**
     * @brief Gives the byte at an offset of the state's text, unsigned.
     *
     * @param[in] _state   the parse state.
     * @param[in] _offset  the offset, within the text.
     * @return the byte.
     */
    D_NODISCARD inline
    unsigned char
    byte_at(
        const parse::DParseState<char>& _state,
        std::size_t                     _offset
    )
    {
        return static_cast<unsigned char>(_state.m_data[_offset]);
    }

    /**
     * @brief Consumes the token after any blanks.
     *
     * @note A string runs to its closing quote, a backslash keeping the byte
     *       after it; one never closed is a stray, unfinished, to the end of
     *       the text.
     *
     * @param[in,out] _state  the parse state, moved past the token.
     * @return the token; at the end of input, the end, at the text's length.
     */
    inline
    DLayoutToken
    next_token(
        parse::DParseState<char>& _state
    )
    {
        // the blanks before it
        while ( (!_state.at_end()) &&
                (is_blank_byte(byte_at(_state,
                                       _state.m_offset))) )
        {
            _state.advance(1);
        }

        DLayoutToken _token = { layout_token_end, _state.m_offset, 0, false };

        // nothing left
        if (_state.at_end())
        {
            return _token;
        }

        const unsigned char _c   = byte_at(_state,
                                           _state.m_offset);
        std::size_t         _end = _state.m_offset + 1;

        // a name, to its last name byte
        if (is_name_start(_c))
        {
            _token.kind = layout_token_name;

            while ( (_end < _state.m_length) &&
                    (is_name_byte(byte_at(_state,
                                          _end))) )
            {
                ++_end;
            }
        }
        // a string, to its closing quote
        else if ( (_c == '"') ||
                  (_c == '\'') )
        {
            _token.kind       = layout_token_stray;
            _token.unfinished = true;

            for (std::size_t _i = _state.m_offset + 1;
                 _i < _state.m_length;
                 ++_i)
            {
                // a backslash keeps the byte after it
                if (byte_at(_state,
                            _i) == '\\')
                {
                    ++_i;

                    continue;
                }

                // the closing quote
                if (byte_at(_state,
                            _i) == _c)
                {
                    _token.kind       = layout_token_string;
                    _token.unfinished = false;
                    _end              = _i + 1;

                    break;
                }
            }

            // never closed: a stray to the end of the text
            if (_token.unfinished)
            {
                _end = _state.m_length;
            }
        }
        // the marks
        else if (_c == '{')
        {
            _token.kind = layout_token_open;
        }
        else if (_c == '}')
        {
            _token.kind = layout_token_close;
        }
        else if (_c == '=')
        {
            _token.kind = layout_token_equals;
        }
        // a byte that begins nothing
        else
        {
            _token.kind = layout_token_stray;
        }

        _token.length = _end - _state.m_offset;
        _state.advance(_token.length);

        return _token;
    }

    /**
     * @brief Gives a token ahead, leaving the state where it is.
     *
     * @param[in] _state  the parse state.
     * @param[in] _k      how many places ahead: 0 for the next token.
     * @return the token.
     */
    D_NODISCARD inline
    DLayoutToken
    peek_token(
        const parse::DParseState<char>& _state,
        std::size_t                     _k
    )
    {
        parse::DParseState<char> _ahead = _state;
        DLayoutToken             _token = next_token(_ahead);

        // the ones before it
        for (std::size_t _i = 0; _i < _k; ++_i)
        {
            _token = next_token(_ahead);
        }

        return _token;
    }

    /**
     * @brief Gives a token's bytes, as they stand in the text.
     *
     * @param[in] _state  the parse state.
     * @param[in] _token  the token.
     * @return the bytes, quotes and all.
     */
    D_NODISCARD inline
    std::string
    token_text(
        const parse::DParseState<char>& _state,
        const DLayoutToken&             _token
    )
    {
        return std::string(_state.m_data + _token.offset,
                           _token.length);
    }

    /**
     * @brief Gives a closed string's text: what lies between its quotes, each
     *        backslash dropped and the byte after it kept.
     *
     * @param[in] _state  the parse state.
     * @param[in] _token  the token, a closed string.
     * @return the text.
     */
    D_NODISCARD inline
    std::string
    string_text(
        const parse::DParseState<char>& _state,
        const DLayoutToken&             _token
    )
    {
        std::string _out;

        // between the quotes
        for (std::size_t _i = _token.offset + 1;
             _i + 1 < _token.offset + _token.length;
             ++_i)
        {
            // a backslash keeps the byte after it
            if (_state.m_data[_i] == '\\')
            {
                ++_i;
            }

            _out.push_back(_state.m_data[_i]);
        }

        return _out;
    }

    /**
     * @brief Makes a content-leaf atom of a kind, carrying its argument.
     *
     * @param[in] _kind  the kind: literal, meta_ref, or else body_ref.
     * @param[in] _arg   the argument.
     * @return the atom.
     */
    D_NODISCARD inline
    DLayoutAtom
    make_leaf_atom(
        DLayoutAtom::kind_t _kind,
        const std::string&  _arg
    )
    {
        if (_kind == DLayoutAtom::kind_literal)
        {
            return DLayoutAtom::literal(_arg);
        }

        if (_kind == DLayoutAtom::kind_meta_ref)
        {
            return DLayoutAtom::meta_ref(_arg);
        }

        return DLayoutAtom::body_ref(_arg);
    }

NS_END  // internal


//==============================================================================
// 3.  BLOCK GRAMMAR
//==============================================================================

NS_INTERNAL

    // forward declarations
    /**
     * @brief Declares parse_block ahead of its definition, as a block may hold
     *        a braced sequence of blocks.
     *
     * @tparam        OpId      the grammar's operator id's type.
     * @param[in,out] _state    the parse state.
     * @param[in]     _grammar  the grammar.
     * @return the block, or why it failed.
     */
    template<typename OpId>
    parse::DParseResult<DLayoutDoc<OpId> >
    parse_block(
        parse::DParseState<char>&   _state,
        const DLayoutGrammar<OpId>& _grammar
    );

    /**
     * @brief Makes the failure a string the text ends before closing gives,
     *        wherever it stands: the end of input, as more text could close
     *        it.
     *
     * @tparam    Result  the parse result's type.
     * @param[in] _token  the unfinished string.
     * @return the failure.
     */
    template<typename Result>
    D_NODISCARD
    Result
    unterminated_string(
        const DLayoutToken& _token
    )
    {
        return Result::make_error(parse::DParseStatusEndOfInput,
                                  _token.offset,
                                  "unterminated string");
    }

    /**
     * @brief Consumes name = "value" pairs into a bag while a name and '='
     *        come next; any other token is left for the caller.
     *
     * @tparam        OpId       the grammar's operator id's type, unused here.
     * @param[in,out] _state     the parse state.
     * @param[in,out] _bag       the bag.
     * @param[out]    _error     the error's text, on failure.
     * @param[out]    _error_at  the error's offset, on failure.
     * @param[out]    _status    the error's status, on failure: the end of
     *                           input for a string the text ends before
     *                           closing, else a failure.
     * @return false only for a value that is not a closed string.
     */
    template<typename OpId>
    D_NODISCARD
    bool
    scan_attributes(
        parse::DParseState<char>& _state,
        DDocAttributes&           _bag,
        std::string&              _error,
        std::size_t&              _error_at,
        parse::DParseStatus&      _status
    )
    {
        for (;;)
        {
            const DLayoutToken _key = peek_token(_state,
                                                 0);

            // not a name and '=': not an attribute
            if ( (_key.kind != layout_token_name) ||
                 (peek_token(_state,
                             1).kind != layout_token_equals) )
            {
                return true;
            }

            (void)next_token(_state);    // the name
            (void)next_token(_state);    // '='

            const DLayoutToken _value = peek_token(_state,
                                                   0);

            // a string the text ends before closing
            if (_value.unfinished)
            {
                _error    = "unterminated string";
                _error_at = _value.offset;
                _status   = parse::DParseStatusEndOfInput;

                return false;
            }

            // anything else but a closed string
            if (_value.kind != layout_token_string)
            {
                _error    = "expected a quoted attribute value";
                _error_at = _value.offset;
                _status   = parse::DParseStatusFailure;

                return false;
            }

            (void)next_token(_state);
            _bag.set(token_text(_state,
                                _key),
                     string_text(_state,
                                 _value));
        }
    }

    /**
     * @brief Parses a run of blocks: braced, it ends at the matching '}';
     *        otherwise it runs to the end of input, as at the top level.
     *
     * @tparam        OpId      the grammar's operator id's type.
     * @param[in,out] _state    the parse state.
     * @param[in]     _grammar  the grammar.
     * @param[in]     _braced   true if the run is in braces.
     * @return the blocks, or why the run failed.
     */
    template<typename OpId>
    D_NODISCARD
    parse::DParseResult<std::vector<DLayoutDoc<OpId> > >
    parse_block_sequence(
        parse::DParseState<char>&   _state,
        const DLayoutGrammar<OpId>& _grammar,
        bool                        _braced
    )
    {
        using vec_type = std::vector<DLayoutDoc<OpId> >;
        using out_type = parse::DParseResult<vec_type>;

        vec_type _out;

        // the opening brace
        if (_braced)
        {
            const DLayoutToken _open = peek_token(_state,
                                                  0);

            // anything but '{'
            if (_open.kind != layout_token_open)
            {
                return out_type::make_error(parse::DParseStatusFailure,
                                            _open.offset,
                                            "expected '{'");
            }

            (void)next_token(_state);
        }

        for (;;)
        {
            const DLayoutToken _next = peek_token(_state,
                                                  0);

            // the matching brace ends a braced run
            if ( (_braced) &&
                 (_next.kind == layout_token_close) )
            {
                (void)next_token(_state);

                break;
            }

            // the end of input ends the top level, and fails a braced run
            if (_next.kind == layout_token_end)
            {
                if (!_braced)
                {
                    break;
                }

                return out_type::make_error(parse::DParseStatusEndOfInput,
                                            _next.offset,
                                            "unterminated '{' block");
            }

            parse::DParseResult<DLayoutDoc<OpId> > _block =
                parse_block<OpId>(_state,
                                  _grammar);

            // a block that failed fails the run
            if (!_block.ok())
            {
                return out_type(_block.error());
            }

            _out.push_back(_block.value());
        }

        return out_type(_out);
    }

    // DLayoutHead
    //   struct: what a construct begins with: its keyword and where that
    // stands, its argument where it has one, and its attributes.
    struct DLayoutHead
    {
        std::string    keyword;
        std::size_t    offset;
        std::string    argument;
        bool           has_argument;
        DDocAttributes attributes;
    };

    /**
     * @brief Parses what a construct begins with: a keyword, an optional quoted
     *        argument and optional attributes.
     *
     * @note A string the text ends before closing fails as the end of input.
     *
     * @tparam        OpId    the grammar's operator id's type.
     * @param[in,out] _state  the parse state.
     * @return what was read, or why it failed.
     */
    template<typename OpId>
    D_NODISCARD
    parse::DParseResult<DLayoutHead>
    parse_head(
        parse::DParseState<char>& _state
    )
    {
        using out_type = parse::DParseResult<DLayoutHead>;

        const DLayoutToken word = peek_token(_state,
                                             0);

        // a string the text ends before closing
        if (word.unfinished)
        {
            return unterminated_string<out_type>(word);
        }

        // anything but a name
        if (word.kind != layout_token_name)
        {
            return out_type::make_error(parse::DParseStatusFailure,
                                        word.offset,
                                        "expected a construct keyword");
        }

        (void)next_token(_state);

        DLayoutHead head = {};

        head.keyword = token_text(_state,
                                  word);
        head.offset  = word.offset;

        const DLayoutToken next = peek_token(_state,
                                             0);

        // a string the text ends before closing
        if (next.unfinished)
        {
            return unterminated_string<out_type>(next);
        }

        // a closed string is the argument
        if (next.kind == layout_token_string)
        {
            (void)next_token(_state);
            head.argument     = string_text(_state,
                                            next);
            head.has_argument = true;
        }

        std::string         error;
        std::size_t         error_at = 0;
        parse::DParseStatus status   = parse::DParseStatusFailure;

        // an attribute whose value is no closed string
        if (!scan_attributes<OpId>(_state,
                                   head.attributes,
                                   error,
                                   error_at,
                                   status))
        {
            return out_type::make_error(status,
                                        error_at,
                                        error);
        }

        return out_type(head);
    }

    /**
     * @brief Parses one construct: a keyword, an optional quoted argument,
     *        optional attributes, and, for a block construct, an optional child
     *        block.
     *
     * @note A leaf keyword builds a content leaf; a block keyword builds an
     *       application, its argument put in bag[arg_key]. A string the text
     *       ends before closing fails as the end of input.
     *
     * @tparam        OpId      the grammar's operator id's type.
     * @param[in,out] _state    the parse state.
     * @param[in]     _grammar  the grammar.
     * @return the construct, or why it failed.
     */
    template<typename OpId>
    parse::DParseResult<DLayoutDoc<OpId> >
    parse_block(
        parse::DParseState<char>&   _state,
        const DLayoutGrammar<OpId>& _grammar
    )
    {
        using out_type = parse::DParseResult<DLayoutDoc<OpId> >;

        parse::DParseResult<DLayoutHead> parsed = parse_head<OpId>(_state);

        // what it begins with failed, and the construct with it
        if (!parsed.ok())
        {
            return out_type(parsed.error());
        }

        DLayoutHead&        head = parsed.value();
        DLayoutAtom::kind_t kind;  // filled before it is read

        // a content leaf, which its argument names
        if (_grammar.leaf_kind_for(head.keyword,
                                   kind))
        {
            if (!head.has_argument)
            {
                return out_type::make_error(
                    parse::DParseStatusFailure,
                    head.offset,
                    "content construct '" + head.keyword + "' needs a name");
            }

            return out_type(make_leaf_node<OpId, DLayoutAtom>(
                head.attributes,
                make_leaf_atom(kind,
                               head.argument)));
        }

        const OpId* const op = _grammar.op_for(head.keyword);

        // no block construct either
        if (op == D_NULLPTR)
        {
            return out_type::make_error(
                parse::DParseStatusFailure,
                head.offset,
                "unknown construct '" + head.keyword + "'");
        }

        // a block's argument is one of its attributes
        if (head.has_argument)
        {
            head.attributes.set(_grammar.arg_key,
                                head.argument);
        }

        std::vector<DLayoutDoc<OpId> > children;

        // an optional child block
        if (peek_token(_state,
                       0).kind == layout_token_open)
        {
            parse::DParseResult<std::vector<DLayoutDoc<OpId> > > sequence =
                parse_block_sequence<OpId>(_state,
                                           _grammar,
                                           true);

            if (!sequence.ok())
            {
                return out_type(sequence.error());
            }

            children = sequence.value();
        }

        return out_type(
            apply_node<OpId, DLayoutAtom>(
                head.attributes,
                *op,
                static_cast<std::vector<DLayoutDoc<OpId> >&&>(children)));
    }

NS_END  // internal


//==============================================================================
// 4.  ENTRY
//==============================================================================

/**
 * @brief Parses a whole document: a top-level sequence of blocks wrapped in the
 *        grammar's root construct.
 *
 * @note The core entry: it takes the parse state, so a caller may position or
 *       reuse it.
 *
 * @tparam        OpId      the grammar's operator id's type.
 * @param[in,out] _state    the parse state.
 * @param[in]     _grammar  the grammar.
 * @return the document; a failure for any malformed block, for input left
 *         over that the grammar did not consume, and for a text of 4 GiB or
 *         more, as the C scanner's 32-bit offsets refuse.
 */
template<typename OpId>
D_NODISCARD
parse::DParseResult<DLayoutDoc<OpId> >
parse_document(
    parse::DParseState<char>&   _state,
    const DLayoutGrammar<OpId>& _grammar
)
{
    using out_type = parse::DParseResult<DLayoutDoc<OpId> >;

    // a text the C scanner's offsets cannot hold
    if (_state.remaining() >= static_cast<std::size_t>(0xFFFFFFFFu))
    {
        return out_type::make_error(parse::DParseStatusFailure,
                                    0,
                                    "text too long");
    }

    parse::DParseResult<std::vector<DLayoutDoc<OpId> > > _seq =
        internal::parse_block_sequence<OpId>(_state,
                                             _grammar,
                                             false);

    if (!_seq.ok())
    {
        return out_type(_seq.error());
    }

    const internal::DLayoutToken _rest = internal::peek_token(_state,
                                                              0);

    // input the grammar did not consume
    if (_rest.kind != internal::layout_token_end)
    {
        return out_type::make_error(parse::DParseStatusFailure,
                                    _rest.offset,
                                    "trailing input after document");
    }

    return out_type(
               apply_node<OpId, DLayoutAtom>(DDocAttributes(),
                                             _grammar.root_op,
                                             _seq.value()));
}

/**
 * @brief Parses a whole document from a source string, through a parse state
 *        over its characters.
 *
 * @tparam    OpId      the grammar's operator id's type.
 * @param[in] _src      the source.
 * @param[in] _grammar  the grammar.
 * @return the document, or why it failed.
 */
template<typename OpId>
D_NODISCARD
parse::DParseResult<DLayoutDoc<OpId> >
parse_document(
    const std::string&          _src,
    const DLayoutGrammar<OpId>& _grammar
)
{
    parse::DParseState<char> _state(_src.data(),
                                    _src.size());

    return parse_document<OpId>(_state,
                                _grammar);
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_LAYOUT_PARSE_HPP
