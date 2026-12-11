/*******************************************************************************
* djinterp [utility]                                              layout_parse.c
*
* The recursive descent of layout_parse.hpp, rule for rule: the same scans,
* the same backtracking over an identifier with no `=` after it, and the same
* errors at the same offsets. Where the C++ gathers a block's children and
* then makes the block, the block is made first and its children appended.
*
*
* path:      /src/djinterp/c/util/document/layout/layout_parse.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.11
*******************************************************************************/

#include "../../../../../../inc/djinterp/c/util/document/layout/layout_parse.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcmp, memcpy, memset, strlen
// djinterp
#include "../../../../../../inc/djinterp/c/util/document/document_attributes.h"  // dj_doc_attributes
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL: SCANNING
//==============================================================================

// d_internal_layout_parser
//   struct: one parse: the text, its length, the offset reached, the
// grammar, and the error, set by the first failure.
struct d_internal_layout_parser
{
    const char*                     source;
    size_t                          length;
    size_t                          offset;
    const struct dj_layout_grammar* grammar;
    struct dj_layout_parse_error    error;
};

// d_internal_layout_span
//   struct: a run of the text: where it starts and how long it is.
struct d_internal_layout_span
{
    size_t start;
    size_t length;
};

/**
 * @brief Tells whether the parse has reached the text's end.
 *
 * @param[in] _parser  the parse.
 *
 * @return 1 or 0.
 */
static int32_t
d_internal_layout_at_end(
    const struct d_internal_layout_parser* _parser
)
{
    return (_parser->offset >= _parser->length) ? 1 : 0;
}

/**
 * @brief Tells whether the parse is at a character, not at the end.
 *
 * @param[in] _parser  the parse.
 * @param[in] _c       the character.
 *
 * @return 1 or 0.
 */
static int32_t
d_internal_layout_at(
    const struct d_internal_layout_parser* _parser,
    char                                   _c
)
{
    if (d_internal_layout_at_end(_parser))
    {
        return 0;
    }

    return (_parser->source[_parser->offset] == _c) ? 1 : 0;
}

/**
 * @brief is_space_char: a space, tab, line feed or carriage return.
 *
 * @param[in] _c  the character.
 *
 * @return 1 or 0.
 */
static int32_t
d_internal_layout_is_space(
    char _c
)
{
    switch (_c)
    {
        case ' ':
        case '\t':
        case '\n':
        case '\r':
            return 1;

        default:
            return 0;
    }
}

/**
 * @brief is_ident_char: an ASCII letter or an underscore.
 *
 * @param[in] _c  the character.
 *
 * @return 1 or 0.
 */
static int32_t
d_internal_layout_is_ident(
    char _c
)
{
    if (_c == '_')
    {
        return 1;
    }

    if ( (_c >= 'a') &&
         (_c <= 'z') )
    {
        return 1;
    }

    return ( (_c >= 'A') &&
             (_c <= 'Z') ) ? 1 : 0;
}

/**
 * @brief skip_spaces: moves past spaces.
 *
 * @param[in,out] _parser  the parse.
 */
static void
d_internal_layout_skip_spaces(
    struct d_internal_layout_parser* _parser
)
{
    while (!d_internal_layout_at_end(_parser))
    {
        if (!d_internal_layout_is_space(_parser->source[_parser->offset]))
        {
            return;
        }

        ++_parser->offset;
    }

    return;
}

/**
 * @brief scan_identifier: spaces, then a run of identifier characters,
 *        which may be empty.
 *
 * @param[in,out] _parser  the parse.
 * @param[out]    _span    the run.
 */
static void
d_internal_layout_scan_identifier(
    struct d_internal_layout_parser* _parser,
    struct d_internal_layout_span*   _span
)
{
    d_internal_layout_skip_spaces(_parser);
    _span->start = _parser->offset;

    while (!d_internal_layout_at_end(_parser))
    {
        if (!d_internal_layout_is_ident(_parser->source[_parser->offset]))
        {
            break;
        }

        ++_parser->offset;
    }

    _span->length = _parser->offset - _span->start;

    return;
}

/**
 * @brief scan_string_literal: spaces, then a quoted string; the parse moves
 *        past what it read even when it fails, as the C++'s does.
 *
 * @param[in,out] _parser  the parse.
 * @param[out]    _span    the text between the quotes.
 *
 * @return 1, or 0 when there is no opening quote or no closing one.
 */
static int32_t
d_internal_layout_scan_string(
    struct d_internal_layout_parser* _parser,
    struct d_internal_layout_span*   _span
)
{
    d_internal_layout_skip_spaces(_parser);

    if (!d_internal_layout_at(_parser,
                              '"'))
    {
        return 0;
    }

    ++_parser->offset;
    _span->start = _parser->offset;

    while (!d_internal_layout_at_end(_parser))
    {
        if (_parser->source[_parser->offset] == '"')
        {
            break;
        }

        ++_parser->offset;
    }

    if (d_internal_layout_at_end(_parser))
    {
        return 0;
    }

    _span->length = _parser->offset - _span->start;
    ++_parser->offset;

    return 1;
}

/**
 * @brief Copies a run of the text as a C string, which ends at any NUL in
 *        the run.
 *
 * @param[in]  _parser  the parse.
 * @param[in]  _span    the run.
 * @param[out] _copy    the copy.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_layout_span_copy(
    const struct d_internal_layout_parser* _parser,
    const struct d_internal_layout_span*   _span,
    char**                                 _copy
)
{
    *_copy = (char*)malloc(_span->length + 1u);

    if (*_copy == NULL)
    {
        return 0;
    }

    if (_span->length > 0u)
    {
        memcpy(*_copy,
               _parser->source + _span->start,
               _span->length);
    }

    (*_copy)[_span->length] = '\0';

    return 1;
}


//==============================================================================
// 2.  INTERNAL: ERRORS
//==============================================================================

/**
 * @brief Records a failure: its status, offset and message, the message
 *        built of a lead, a run of the text and a tail; running out of
 *        memory while building it records that instead.
 *
 * @param[in,out] _parser  the parse.
 * @param[in]     _status  an enum dj_layout_parse_status.
 * @param[in]     _offset  where.
 * @param[in]     _lead    the message, or its lead.
 * @param[in]     _span    the run quoted after the lead, or NULL.
 * @param[in]     _tail    what follows the run, or NULL.
 *
 * @return 0, for the caller to return.
 */
static int32_t
d_internal_layout_fail(
    struct d_internal_layout_parser*     _parser,
    int32_t                              _status,
    size_t                               _offset,
    const char*                          _lead,
    const struct d_internal_layout_span* _span,
    const char*                          _tail
)
{
    struct dj_string* message = &_parser->error.message;
    int32_t           built   = 0;

    _parser->error.status = _status;
    _parser->error.offset = _offset;
    d_string_free_contents(message);
    memset(message,
           0,
           sizeof(*message));
    built = d_string_append_buffer(message,
                                   _lead,
                                   strlen(_lead)) ? 1 : 0;

    if ( (built) &&
         (_span != NULL) )
    {
        built = d_string_append_buffer(message,
                                       _parser->source + _span->start,
                                       _span->length) ? 1 : 0;
    }

    if ( (built) &&
         (_tail != NULL) )
    {
        built = d_string_append_buffer(message,
                                       _tail,
                                       strlen(_tail)) ? 1 : 0;
    }

    if (!built)
    {
        d_string_free_contents(message);
        memset(message,
               0,
               sizeof(*message));
        _parser->error.status = D_LAYOUT_PARSE_NO_MEMORY;
    }

    return 0;
}

/**
 * @brief Records running out of memory at the offset reached.
 *
 * @param[in,out] _parser  the parse.
 *
 * @return 0.
 */
static int32_t
d_internal_layout_no_memory(
    struct d_internal_layout_parser* _parser
)
{
    d_internal_layout_fail(_parser,
                           D_LAYOUT_PARSE_NO_MEMORY,
                           _parser->offset,
                           "out of memory",
                           NULL,
                           NULL);
    _parser->error.status = D_LAYOUT_PARSE_NO_MEMORY;

    return 0;
}


//==============================================================================
// 3.  INTERNAL: THE RULES
//==============================================================================

static int32_t
d_internal_layout_parse_block(
    struct d_internal_layout_parser* _parser,
    struct dj_layout_node*           _parent
);

/**
 * @brief scan_attributes: key="value" pairs into a bag, until what follows
 *        is not one; an identifier with no `=` after it is left unread.
 *
 * @param[in,out] _parser  the parse.
 * @param[in,out] _bag     the bag.
 *
 * @return 1, or 0 when a value is not a quoted string or memory could not
 *         be had.
 */
static int32_t
d_internal_layout_scan_attributes(
    struct d_internal_layout_parser* _parser,
    struct dj_doc_attributes*        _bag
)
{
    struct d_internal_layout_span key   = { 0u, 0u };
    struct d_internal_layout_span value = { 0u, 0u };
    char*                         k     = NULL;
    char*                         v     = NULL;
    size_t                        save  = 0u;
    int32_t                       set   = 0;

    for (;;)
    {
        save = _parser->offset;
        d_internal_layout_scan_identifier(_parser,
                                          &key);

        if (key.length == 0u)
        {
            _parser->offset = save;

            return 1;
        }

        d_internal_layout_skip_spaces(_parser);

        if (!d_internal_layout_at(_parser,
                                  '='))
        {
            _parser->offset = save;

            return 1;
        }

        ++_parser->offset;

        if (!d_internal_layout_scan_string(_parser,
                                           &value))
        {
            return d_internal_layout_fail(
                _parser,
                D_LAYOUT_PARSE_FAILURE,
                _parser->offset,
                "expected a quoted attribute value",
                NULL,
                NULL);
        }

        set = 0;

        if ( (d_internal_layout_span_copy(_parser,
                                          &key,
                                          &k)) &&
             (d_internal_layout_span_copy(_parser,
                                          &value,
                                          &v)) )
        {
            set = d_doc_attributes_set(_bag,
                                       k,
                                       v);
        }

        free(k);
        free(v);
        k = NULL;
        v = NULL;

        if (!set)
        {
            return d_internal_layout_no_memory(_parser);
        }
    }
}

/**
 * @brief parse_block_sequence: constructs until the end of the text, or,
 *        braced, between `{` and its `}`, each appended to a branch.
 *
 * @param[in,out] _parser  the parse.
 * @param[in,out] _parent  the branch.
 * @param[in]     _braced  whether the run is a braced block.
 *
 * @return 1, or 0 when the text does not parse or memory could not be had.
 */
static int32_t
d_internal_layout_parse_sequence(
    struct d_internal_layout_parser* _parser,
    struct dj_layout_node*           _parent,
    int32_t                          _braced
)
{
    if (_braced)
    {
        d_internal_layout_skip_spaces(_parser);

        if (!d_internal_layout_at(_parser,
                                  '{'))
        {
            return d_internal_layout_fail(_parser,
                                          D_LAYOUT_PARSE_FAILURE,
                                          _parser->offset,
                                          "expected '{'",
                                          NULL,
                                          NULL);
        }

        ++_parser->offset;
    }

    for (;;)
    {
        d_internal_layout_skip_spaces(_parser);

        if ( (_braced) &&
             (d_internal_layout_at(_parser,
                                   '}')) )
        {
            ++_parser->offset;

            return 1;
        }

        if (d_internal_layout_at_end(_parser))
        {
            if (!_braced)
            {
                return 1;
            }

            return d_internal_layout_fail(_parser,
                                          D_LAYOUT_PARSE_END_OF_INPUT,
                                          _parser->offset,
                                          "unterminated '{' block",
                                          NULL,
                                          NULL);
        }

        if (!d_internal_layout_parse_block(_parser,
                                           _parent))
        {
            return 0;
        }
    }
}

/**
 * @brief Makes a leaf of a leaf keyword's argument and hints.
 *
 * @param[in,out] _parser  the parse.
 * @param[in,out] _parent  the branch it is appended to.
 * @param[in]     _kind    the keyword's kind.
 * @param[in]     _arg     the argument.
 * @param[in]     _bag     the hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_layout_leaf(
    struct d_internal_layout_parser*     _parser,
    struct dj_layout_node*               _parent,
    int32_t                              _kind,
    const struct d_internal_layout_span* _arg,
    const struct dj_doc_attributes*      _bag
)
{
    struct dj_layout_node* leaf = NULL;
    char*                  text = NULL;
    int32_t                kind = D_LAYOUT_ATOM_BODY_REF;

    if ( (_kind == D_LAYOUT_ATOM_LITERAL) ||
         (_kind == D_LAYOUT_ATOM_META_REF) )
    {
        kind = _kind;
    }

    if (!d_internal_layout_span_copy(_parser,
                                     _arg,
                                     &text))
    {
        return d_internal_layout_no_memory(_parser);
    }

    leaf = d_layout_add_leaf(_parent,
                             kind,
                             text,
                             _bag);
    free(text);

    if (leaf == NULL)
    {
        return d_internal_layout_no_memory(_parser);
    }

    return 1;
}

/**
 * @brief Makes a construct of a block keyword, its argument under the
 *        grammar's key and its attributes, then parses its block, if one
 *        follows.
 *
 * @param[in,out] _parser   the parse.
 * @param[in,out] _parent   the branch it is appended to.
 * @param[in]     _op       the construct.
 * @param[in]     _arg      the argument, or NULL for none.
 * @param[in,out] _bag      the attributes, which take the argument.
 *
 * @return 1, or 0 when the block does not parse or memory could not be had.
 */
static int32_t
d_internal_layout_branch(
    struct d_internal_layout_parser*     _parser,
    struct dj_layout_node*               _parent,
    int32_t                              _op,
    const struct d_internal_layout_span* _arg,
    struct dj_doc_attributes*            _bag
)
{
    struct dj_layout_node* branch = NULL;
    const char*            key    = _parser->grammar->arg_key;
    char*                  text   = NULL;
    int32_t                set    = 1;

    if (_arg != NULL)
    {
        set = 0;

        if (d_internal_layout_span_copy(_parser,
                                        _arg,
                                        &text))
        {
            set = d_doc_attributes_set(_bag,
                                       (key != NULL) ? key
                                                     : "title",
                                       text);
        }

        free(text);
    }

    if (set)
    {
        branch = d_layout_add_branch(_parent,
                                     _op,
                                     _bag);
    }

    if (branch == NULL)
    {
        return d_internal_layout_no_memory(_parser);
    }

    d_internal_layout_skip_spaces(_parser);

    if (!d_internal_layout_at(_parser,
                              '{'))
    {
        return 1;
    }

    return d_internal_layout_parse_sequence(_parser,
                                            branch,
                                            1);
}

/**
 * @brief parse_block: a keyword, an optional argument, attributes, and for a
 *        construct an optional block; leaf keywords are tried first.
 *
 * @param[in,out] _parser  the parse.
 * @param[in,out] _parent  the branch it is appended to.
 *
 * @return 1, or 0 when the text does not parse or memory could not be had.
 */
static int32_t
d_internal_layout_parse_block(
    struct d_internal_layout_parser* _parser,
    struct dj_layout_node*           _parent
)
{
    struct dj_doc_attributes      bag     = D_DOC_ATTRIBUTES_INIT;
    struct d_internal_layout_span keyword = { 0u, 0u };
    struct d_internal_layout_span arg     = { 0u, 0u };
    size_t                        start   = _parser->offset;
    int32_t                       has_arg = 0;
    int32_t                       found   = 0;
    int32_t                       done    = 0;

    d_internal_layout_scan_identifier(_parser,
                                      &keyword);

    if (keyword.length == 0u)
    {
        return d_internal_layout_fail(_parser,
                                      D_LAYOUT_PARSE_FAILURE,
                                      start,
                                      "expected a construct keyword",
                                      NULL,
                                      NULL);
    }

    has_arg = d_internal_layout_scan_string(_parser,
                                            &arg);

    if (!d_internal_layout_scan_attributes(_parser,
                                           &bag))
    {
        d_doc_attributes_free(&bag);

        return 0;
    }

    if (d_layout_grammar_leaf_kind_for(_parser->grammar,
                                       _parser->source + keyword.start,
                                       keyword.length,
                                       &found))
    {
        if (!has_arg)
        {
            done = d_internal_layout_fail(_parser,
                                          D_LAYOUT_PARSE_FAILURE,
                                          start,
                                          "content construct '",
                                          &keyword,
                                          "' needs a name");
        }
        else
        {
            done = d_internal_layout_leaf(_parser,
                                          _parent,
                                          found,
                                          &arg,
                                          &bag);
        }
    }
    else if (d_layout_grammar_op_for(_parser->grammar,
                                     _parser->source + keyword.start,
                                     keyword.length,
                                     &found))
    {
        done = d_internal_layout_branch(_parser,
                                        _parent,
                                        found,
                                        has_arg ? &arg
                                                : NULL,
                                        &bag);
    }
    else
    {
        done = d_internal_layout_fail(_parser,
                                      D_LAYOUT_PARSE_FAILURE,
                                      start,
                                      "unknown construct '",
                                      &keyword,
                                      "'");
    }

    d_doc_attributes_free(&bag);

    return done;
}

/**
 * @brief Tells whether a grammar's keyword is a run of characters.
 *
 * @param[in] _word     the keyword, or NULL.
 * @param[in] _keyword  the run.
 * @param[in] _length   its length.
 *
 * @return 1 or 0.
 */
static int32_t
d_internal_layout_word_is(
    const char* _word,
    const char* _keyword,
    size_t      _length
)
{
    if (_word == NULL)
    {
        return 0;
    }

    if (strlen(_word) != _length)
    {
        return 0;
    }

    return (memcmp(_word,
                   _keyword,
                   _length) == 0) ? 1 : 0;
}


//==============================================================================
// 4.  THE GRAMMAR
//==============================================================================

/*
d_layout_grammar_init
  No keywords, root 0, "title".
*/
void
d_layout_grammar_init(
    struct dj_layout_grammar* _grammar
)
{
    if (_grammar == NULL)
    {
        return;
    }

    memset(_grammar,
           0,
           sizeof(*_grammar));
    _grammar->arg_key = "title";

    return;
}

/*
d_layout_grammar_op_for
  The first match, as op_for's loop.
*/
int32_t
d_layout_grammar_op_for(
    const struct dj_layout_grammar* _grammar,
    const char*                     _keyword,
    size_t                          _length,
    int32_t*                        _op
)
{
    size_t i = 0u;

    if ( (_grammar == NULL) ||
         (_keyword == NULL) ||
         (_op == NULL) )
    {
        return 0;
    }

    for (i = 0u; i < _grammar->block_count; ++i)
    {
        if (d_internal_layout_word_is(_grammar->block_ops[i].keyword,
                                      _keyword,
                                      _length))
        {
            *_op = _grammar->block_ops[i].op;

            return 1;
        }
    }

    return 0;
}

/*
d_layout_grammar_leaf_kind_for
  The first match, as leaf_kind_for's loop.
*/
int32_t
d_layout_grammar_leaf_kind_for(
    const struct dj_layout_grammar* _grammar,
    const char*                     _keyword,
    size_t                          _length,
    int32_t*                        _kind
)
{
    size_t i = 0u;

    if ( (_grammar == NULL) ||
         (_keyword == NULL) ||
         (_kind == NULL) )
    {
        return 0;
    }

    for (i = 0u; i < _grammar->leaf_count; ++i)
    {
        if (d_internal_layout_word_is(_grammar->leaf_words[i].keyword,
                                      _keyword,
                                      _length))
        {
            *_kind = _grammar->leaf_words[i].kind;

            return 1;
        }
    }

    return 0;
}


//==============================================================================
// 5.  ERRORS
//==============================================================================

/*
d_layout_parse_error_init
  OK at 0, no message.
*/
void
d_layout_parse_error_init(
    struct dj_layout_parse_error* _error
)
{
    if (_error == NULL)
    {
        return;
    }

    memset(_error,
           0,
           sizeof(*_error));
    _error->status = D_LAYOUT_PARSE_OK;

    return;
}

/*
d_layout_parse_error_free
  The message released, then cleared.
*/
void
d_layout_parse_error_free(
    struct dj_layout_parse_error* _error
)
{
    if (_error == NULL)
    {
        return;
    }

    d_string_free_contents(&_error->message);
    d_layout_parse_error_init(_error);

    return;
}


//==============================================================================
// 6.  PARSING
//==============================================================================

/*
d_layout_parse
  The root made first, its children parsed into it; the trailing-input check
is the C++'s, though a top-level run only ends at the end.
*/
int32_t
d_layout_parse(
    const char*                     _source,
    size_t                          _length,
    const struct dj_layout_grammar* _grammar,
    struct dj_layout_node*          _out,
    struct dj_layout_parse_error*   _error
)
{
    struct d_internal_layout_parser parser = { 0 };  // filled
    int32_t                         done   = 0;

    d_layout_parse_error_free(_error);

    if (_out == NULL)
    {
        return 0;
    }

    memset(_out,
           0,
           sizeof(*_out));

    if ( (_source == NULL) ||
         (_grammar == NULL) )
    {
        return 0;
    }

    parser.source  = _source;
    parser.length  = _length;
    parser.grammar = _grammar;
    d_layout_parse_error_init(&parser.error);

    if (!d_layout_node_init_branch(_out,
                                   _grammar->root_op,
                                   NULL))
    {
        done = d_internal_layout_no_memory(&parser);
    }
    else
    {
        done = d_internal_layout_parse_sequence(&parser,
                                                _out,
                                                0);
    }

    if (done)
    {
        d_internal_layout_skip_spaces(&parser);

        if (!d_internal_layout_at_end(&parser))
        {
            done = d_internal_layout_fail(&parser,
                                          D_LAYOUT_PARSE_FAILURE,
                                          parser.offset,
                                          "trailing input after document",
                                          NULL,
                                          NULL);
        }
    }

    if (!done)
    {
        d_layout_node_free(_out);
    }

    if (_error != NULL)
    {
        *_error = parser.error;
    }
    else
    {
        d_layout_parse_error_free(&parser.error);
    }

    return done;
}

/*
d_layout_parse_z
  The text's length by strlen.
*/
int32_t
d_layout_parse_z(
    const char*                     _source,
    const struct dj_layout_grammar* _grammar,
    struct dj_layout_node*          _out,
    struct dj_layout_parse_error*   _error
)
{
    if (_source == NULL)
    {
        return d_layout_parse(_source,
                              0u,
                              _grammar,
                              _out,
                              _error);
    }

    return d_layout_parse(_source,
                          strlen(_source),
                          _grammar,
                          _out,
                          _error);
}
