/*******************************************************************************
* djinterp [cpp][utility]                                       layout_parse.hpp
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
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/cpp/util/document/layout/layout_parse.hpp
* link(s):   ch-parsing.tex, ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.06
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
#include "./layout.hpp"                             // DLayoutDoc, DLayoutAtom, apply_node,
                                                    // make_leaf_node
#include "../../../../modules/parse/cpp/parse.hpp"  // parse_state, parse_result, DParseStatus, DParseStatus*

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

        return nullptr;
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

    /**
     * @brief Gives the current character.
     *
     * @param[in] _state  the parse state.
     * @return the character, or '\0' at the end of input.
     */
    D_NODISCARD
    inline
    char
    peek_char(
        parse::parse_state<char>& _state
    )
    {
        return _state.at_end() ? '\0' : (*_state.current());
    }

    /**
     * @brief Tells whether a character is DSL whitespace: a space, tab, line
     *        feed or carriage return.
     *
     * @param[in] _c  the character.
     * @return true if it is.
     */
    D_NODISCARD
    inline
    bool
    is_space_char(
        char _c
    )
    {
        return ( (_c == ' ')  ||
                 (_c == '\t') ||
                 (_c == '\n') ||
                 (_c == '\r') );
    }

    /**
     * @brief Tells whether a character may be part of an identifier: an ASCII
     *        letter or '_'.
     *
     * @param[in] _c  the character.
     * @return true if it may.
     */
    D_NODISCARD
    inline
    bool
    is_ident_char(
        char _c
    )
    {
        return ( ( (_c >= 'a') &&
                   (_c <= 'z') ) ||
                 ( (_c >= 'A') &&
                   (_c <= 'Z') ) ||
                 (_c == '_') );
    }

    /**
     * @brief Consumes any run of whitespace.
     *
     * @param[in,out] _state  the parse state.
     */
    inline
    void
    skip_spaces(
        parse::parse_state<char>& _state
    )
    {
        while ( (!_state.at_end()) &&
                (is_space_char(*_state.current())) )
        {
            _state.advance(1);
        }

        return;
    }

    /**
     * @brief Consumes a run of identifier characters after any whitespace.
     *
     * @param[in,out] _state  the parse state.
     * @return the identifier; empty where none is present.
     */
    D_NODISCARD
    inline
    std::string
    scan_identifier(
        parse::parse_state<char>& _state
    )
    {
        skip_spaces(_state);

        std::string _out;

        while ( (!_state.at_end()) &&
                (is_ident_char(*_state.current())) )
        {
            _out.push_back(*_state.current());
            _state.advance(1);
        }

        return _out;
    }

    /**
     * @brief Consumes a double-quoted literal after any whitespace.
     *
     * @param[in,out] _state  the parse state.
     * @param[out]    _out    the literal's body.
     * @return false where no quote opens, consuming nothing, and on a literal
     *         left unterminated.
     */
    D_NODISCARD
    inline
    bool
    scan_string_literal(
        parse::parse_state<char>& _state,
        std::string&              _out
    )
    {
        skip_spaces(_state);

        if ( (_state.at_end()) ||
             (*_state.current() != '"') )
        {
            return false;
        }

        _state.advance(1);   // opening quote
        _out.clear();

        while ( (!_state.at_end()) &&
                (*_state.current() != '"') )
        {
            _out.push_back(*_state.current());
            _state.advance(1);
        }

        if (_state.at_end())
        {
            return false;    // unterminated
        }

        _state.advance(1);   // closing quote

        return true;
    }

    /**
     * @brief Makes a content-leaf atom of a kind, carrying its argument.
     *
     * @param[in] _kind  the kind: literal, meta_ref, or else body_ref.
     * @param[in] _arg   the argument.
     * @return the atom.
     */
    D_NODISCARD
    inline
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
    parse::parse_result<DLayoutDoc<OpId> >
    parse_block(
        parse::parse_state<char>&   _state,
        const DLayoutGrammar<OpId>& _grammar
    );

    /**
     * @brief Consumes any key="value" pairs into a bag, stopping at the first
     *        token that is not an attribute with its offset restored, so the
     *        caller sees it.
     *
     * @tparam        OpId       the grammar's operator id's type, unused here.
     * @param[in,out] _state     the parse state.
     * @param[in,out] _bag       the bag.
     * @param[out]    _error     the error's text, on failure.
     * @param[out]    _error_at  the error's offset, on failure.
     * @return false only for a key with '=' but no valid quoted value.
     */
    template<typename OpId>
    D_NODISCARD
    bool
    scan_attributes(
        parse::parse_state<char>& _state,
        DDocAttributes&           _bag,
        std::string&              _error,
        std::size_t&              _error_at
    )
    {
        for (;;)
        {
            std::size_t _save = _state.offset;

            std::string _key = scan_identifier(_state);
            if (_key.empty())
            {
                _state.offset = _save;

                return true;
            }

            skip_spaces(_state);

            if ( (_state.at_end()) ||
                 (*_state.current() != '=') )
            {
                _state.offset = _save;   // an identifier, but not an attribute

                return true;
            }

            _state.advance(1);           // '='

            std::string _value;
            if (!scan_string_literal(_state,
                                     _value))
            {
                _error    = "expected a quoted attribute value";
                _error_at = _state.offset;

                return false;
            }

            _bag.set(_key,
                     _value);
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
    parse::parse_result<std::vector<DLayoutDoc<OpId> > >
    parse_block_sequence(
        parse::parse_state<char>&   _state,
        const DLayoutGrammar<OpId>& _grammar,
        bool                        _braced
    )
    {
        using vec_type = std::vector<DLayoutDoc<OpId> >;
        using out_type = parse::parse_result<vec_type>;

        vec_type _out;

        if (_braced)
        {
            skip_spaces(_state);

            if ( (_state.at_end()) ||
                 (*_state.current() != '{') )
            {
                return out_type::make_error(parse::DParseStatusFailure,
                                            _state.offset,
                                            "expected '{'");
            }

            _state.advance(1);
        }

        for (;;)
        {
            skip_spaces(_state);

            if (_braced)
            {
                if ( (!_state.at_end()) &&
                     (*_state.current() == '}') )
                {
                    _state.advance(1);
                    break;
                }

                if (_state.at_end())
                {
                    return out_type::make_error(parse::DParseStatusEndOfInput,
                                                _state.offset,
                                                "unterminated '{' block");
                }
            }
            else
            {
                if (_state.at_end())
                {
                    break;
                }
            }

            parse::parse_result<DLayoutDoc<OpId> > _block =
                parse_block<OpId>(_state,
                                  _grammar);

            if (!_block.ok())
            {
                return out_type(_block.error());
            }

            _out.push_back(_block.value());
        }

        return out_type(_out);
    }

    /**
     * @brief Parses one construct: a keyword, an optional quoted argument,
     *        optional attributes, and, for a block construct, an optional child
     *        block.
     *
     * @note A leaf keyword builds a content leaf; a block keyword builds an
     *       application, its argument put in bag[arg_key].
     *
     * @tparam        OpId      the grammar's operator id's type.
     * @param[in,out] _state    the parse state.
     * @param[in]     _grammar  the grammar.
     * @return the construct, or why it failed.
     */
    template<typename OpId>
    parse::parse_result<DLayoutDoc<OpId> >
    parse_block(
        parse::parse_state<char>&   _state,
        const DLayoutGrammar<OpId>& _grammar
    )
    {
        using out_type = parse::parse_result<DLayoutDoc<OpId> >;

        std::size_t _start = _state.offset;

        std::string _keyword = scan_identifier(_state);
        if (_keyword.empty())
        {
            return out_type::make_error(parse::DParseStatusFailure,
                                        _start,
                                        "expected a construct keyword");
        }

        // optional positional argument
        std::string _arg;
        bool        _has_arg = scan_string_literal(_state,
                                                   _arg);

        // optional attributes
        DDocAttributes _bag;
        std::string    _attr_error;
        std::size_t    _attr_error_at = _state.offset;

        if (!scan_attributes<OpId>(_state,
                                   _bag,
                                   _attr_error,
                                   _attr_error_at))
        {
            return out_type::make_error(parse::DParseStatusFailure,
                                        _attr_error_at,
                                        _attr_error);
        }

        // a content leaf?
        DLayoutAtom::kind_t _kind;
        if (_grammar.leaf_kind_for(_keyword,
                                   _kind))
        {
            if (!_has_arg)
            {
                return out_type::make_error(
                    parse::DParseStatusFailure,
                    _start,
                    "content construct '" + _keyword + "' needs a name");
            }

            return out_type(make_leaf_node<OpId,
                            DLayoutAtom>(_bag, make_leaf_atom(_kind,
                                                              _arg)));
        }

        // a block construct?
        const OpId* _op = _grammar.op_for(_keyword);
        if (_op == nullptr)
        {
            return out_type::make_error(parse::DParseStatusFailure,
                                        _start,
                                        "unknown construct '" + _keyword + "'");
        }

        if (_has_arg)
        {
            _bag.set(_grammar.arg_key,
                     _arg);
        }

        // optional child block
        std::vector<DLayoutDoc<OpId> > _children;

        skip_spaces(_state);

        if ( (!_state.at_end()) &&
             (*_state.current() == '{') )
        {
            parse::parse_result<std::vector<DLayoutDoc<OpId> > > _seq =
                parse_block_sequence<OpId>(_state,
                                           _grammar,
                                           true);

            if (!_seq.ok())
            {
                return out_type(_seq.error());
            }

            _children = _seq.value();
        }

        return out_type(
            apply_node<OpId, DLayoutAtom>(
                _bag,
                *_op,
                static_cast<std::vector<DLayoutDoc<OpId> >&&>(_children)));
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
 * @return the document; a failure for any malformed block, and for input left
 *         over that the grammar did not consume.
 */
template<typename OpId>
D_NODISCARD
parse::parse_result<DLayoutDoc<OpId> >
parse_document(
    parse::parse_state<char>&   _state,
    const DLayoutGrammar<OpId>& _grammar
)
{
    using out_type = parse::parse_result<DLayoutDoc<OpId> >;

    parse::parse_result<std::vector<DLayoutDoc<OpId> > > _seq =
        internal::parse_block_sequence<OpId>(_state,
                                             _grammar,
                                             false);

    if (!_seq.ok())
    {
        return out_type(_seq.error());
    }

    internal::skip_spaces(_state);

    if (!_state.at_end())
    {
        return out_type::make_error(parse::DParseStatusFailure,
                                    _state.offset,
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
parse::parse_result<DLayoutDoc<OpId> >
parse_document(
    const std::string&          _src,
    const DLayoutGrammar<OpId>& _grammar
)
{
    parse::parse_state<char> _state(_src.data(),
                                    _src.size());

    return parse_document<OpId>(_state,
                                _grammar);
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

#endif  // floor, for now

#endif  // DJINTERP_UTIL_DOCUMENT_LAYOUT_PARSE_HPP
