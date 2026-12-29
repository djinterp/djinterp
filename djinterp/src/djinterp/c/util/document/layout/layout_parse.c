/*******************************************************************************
* djinterp [utility]                                              layout_parse.c
*
* The layout language's recursive descent over modules/parse/c's scanner:
* the scanner reads names, strings, the marks `{`, `}` and `=`, and stray
* bytes, and the rules here read those tokens, two at a time where a name
* may begin an attribute. Where the C++ gathers a block's children and then
* makes the block, the block is made first and its children appended.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/layout/layout_parse.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.28
*******************************************************************************/

#include "../../../../../../inc/djinterp/c/util/document/layout/layout_parse.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcmp, memset, strlen
// djinterp
#include "../../../../../../inc/djinterp/c/util/document/document_attributes.h"  // dj_doc_attributes
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t,
                                                             // uint32_t


//==============================================================================
// 1.  INTERNAL: KEYWORDS
//==============================================================================

/**
 * @brief Tells whether a grammar's keyword is a run of bytes.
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

#if (D_INTERNAL_PARSE_EXPR_SCAN == 1)


//==============================================================================
// 2.  INTERNAL: TOKENS
//==============================================================================

// D_INTERNAL_LAYOUT_NAME
//   constant: the scanner's class for a name.
#define D_INTERNAL_LAYOUT_NAME   1u

// D_INTERNAL_LAYOUT_STRING
//   constant: the scanner's class for a closed string.
#define D_INTERNAL_LAYOUT_STRING 2u

// D_INTERNAL_LAYOUT_STRAY
//   constant: the scanner's class for a stray byte or an unclosed string.
#define D_INTERNAL_LAYOUT_STRAY  3u

// D_INTERNAL_LAYOUT_OPEN
//   constant: the class of `{`.
#define D_INTERNAL_LAYOUT_OPEN   4u

// D_INTERNAL_LAYOUT_CLOSE
//   constant: the class of `}`.
#define D_INTERNAL_LAYOUT_CLOSE  5u

// D_INTERNAL_LAYOUT_EQUALS
//   constant: the class of `=`.
#define D_INTERNAL_LAYOUT_EQUALS 6u

// dj_internal_layout_marks
//   constant: the marks the scanner reads as words of their own.
static const struct dj_parse_expr_scan_word dj_internal_layout_marks[] =
{
    { "{", D_INTERNAL_LAYOUT_OPEN   },
    { "}", D_INTERNAL_LAYOUT_CLOSE  },
    { "=", D_INTERNAL_LAYOUT_EQUALS }
};

// dj_internal_layout_parser
//   struct: one parse: the text, the grammar, the scanner and its source,
// the two tokens read ahead and how many are held, and the error, set by
// the first failure.
struct dj_internal_layout_parser
{
    const char*                     source;
    size_t                          length;
    const struct dj_layout_grammar* grammar;
    struct dj_parse_expr_source     tokens;
    struct dj_parse_expr_scanner    scanner;
    struct dj_parse_expr_token      ahead[2];
    uint32_t                        held;
    struct dj_layout_parse_error    error;
};

/**
 * @brief The token `_k` places ahead, 0 the next, read from the scanner as
 *        needed; at the end it is the end, again and again.
 *
 * @param[in,out] _parser  the parse.
 * @param[in]     _k       0 or 1.
 *
 * @return the token, owned by the parse until it moves.
 */
static const struct dj_parse_expr_token*
d_internal_layout_peek(
    struct dj_internal_layout_parser* _parser,
    uint32_t                          _k
)
{
    while (_parser->held <= _k)
    {
        (void)_parser->tokens.next(_parser->tokens.ctx,
                                   0u,
                                   0u,
                                   &_parser->ahead[_parser->held]);
        ++_parser->held;
    }

    return &_parser->ahead[_k];
}

/**
 * @brief Moves past the next token.
 *
 * @param[in,out] _parser  the parse.
 */
static void
d_internal_layout_advance(
    struct dj_internal_layout_parser* _parser
)
{
    (void)d_internal_layout_peek(_parser,
                                 0u);
    _parser->ahead[0] = _parser->ahead[1];
    --_parser->held;

    return;
}

/**
 * @brief Tells whether a token is a string the text ends before closing.
 *
 * @param[in] _token  the token.
 *
 * @return 1 or 0.
 */
static int32_t
d_internal_layout_unfinished(
    const struct dj_parse_expr_token* _token
)
{
    return ( (_token->cls == D_INTERNAL_LAYOUT_STRAY) &&
             ((_token->flags & D_PARSE_EXPR_TOKEN_UNFINISHED) != 0u) ) ? 1
                                                                        : 0;
}

/**
 * @brief Copies a name's bytes as a C string.
 *
 * @param[in]  _parser  the parse.
 * @param[in]  _token   the name.
 * @param[out] _copy    the copy.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_layout_name(
    const struct dj_internal_layout_parser* _parser,
    const struct dj_parse_expr_token*       _token,
    char**                                  _copy
)
{
    *_copy = (char*)malloc((size_t)_token->length + 1u);

    if (*_copy == NULL)
    {
        return 0;
    }

    if (_token->length > 0u)
    {
        memcpy(*_copy,
               _parser->source + _token->offset,
               _token->length);
    }

    (*_copy)[_token->length] = '\0';

    return 1;
}

/**
 * @brief A closed string's text: what lies between its quotes, each
 *        backslash dropped and the byte after it kept; as a C string, which
 *        ends at any NUL in it.
 *
 * @param[in]  _parser  the parse.
 * @param[in]  _token   the string, quotes and all.
 * @param[out] _copy    the text.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_layout_string(
    const struct dj_internal_layout_parser* _parser,
    const struct dj_parse_expr_token*       _token,
    char**                                  _copy
)
{
    const char* body   = _parser->source + _token->offset + 1u;
    size_t      length = (size_t)_token->length - 2u;
    size_t      at     = 0u;
    size_t      i      = 0u;

    *_copy = (char*)malloc(length + 1u);

    if (*_copy == NULL)
    {
        return 0;
    }

    for (i = 0u; i < length; ++i)
    {
        if (body[i] == '\\')
        {
            ++i;
        }

        (*_copy)[at] = body[i];
        ++at;
    }

    (*_copy)[at] = '\0';

    return 1;
}


//==============================================================================
// 3.  INTERNAL: ERRORS
//==============================================================================

/**
 * @brief Records a failure: its status, offset and message, the message
 *        built of a lead, a token's bytes and a tail; running out of memory
 *        while building it records that instead.
 *
 * @param[in,out] _parser  the parse.
 * @param[in]     _status  an enum dj_layout_parse_status.
 * @param[in]     _offset  where.
 * @param[in]     _lead    the message, or its lead.
 * @param[in]     _token   the token quoted after the lead, or NULL.
 * @param[in]     _tail    what follows the token, or NULL.
 *
 * @return 0, for the caller to return.
 */
static int32_t
d_internal_layout_fail(
    struct dj_internal_layout_parser* _parser,
    int32_t                           _status,
    size_t                            _offset,
    const char*                       _lead,
    const struct dj_parse_expr_token* _token,
    const char*                       _tail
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
         (_token != NULL) )
    {
        built = d_string_append_buffer(message,
                                       _parser->source + _token->offset,
                                       _token->length) ? 1 : 0;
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
 * @brief Records running out of memory at the next token.
 *
 * @param[in,out] _parser  the parse.
 *
 * @return 0.
 */
static int32_t
d_internal_layout_no_memory(
    struct dj_internal_layout_parser* _parser
)
{
    d_internal_layout_fail(_parser,
                           D_LAYOUT_PARSE_NO_MEMORY,
                           d_internal_layout_peek(_parser,
                                                  0u)->offset,
                           "out of memory",
                           NULL,
                           NULL);
    _parser->error.status = D_LAYOUT_PARSE_NO_MEMORY;

    return 0;
}

/**
 * @brief Fails on a string the text ends before closing, where one stands.
 *
 * @param[in,out] _parser  the parse.
 * @param[in]     _token   the token.
 *
 * @return 1 when the token is not one, else 0 with the failure recorded.
 */
static int32_t
d_internal_layout_closed(
    struct dj_internal_layout_parser* _parser,
    const struct dj_parse_expr_token* _token
)
{
    if (!d_internal_layout_unfinished(_token))
    {
        return 1;
    }

    return d_internal_layout_fail(_parser,
                                  D_LAYOUT_PARSE_END_OF_INPUT,
                                  _token->offset,
                                  "unterminated string",
                                  NULL,
                                  NULL);
}


//==============================================================================
// 4.  INTERNAL: THE RULES
//==============================================================================

// forward declarations
/**
 * @brief parse_block: a keyword, an optional argument, attributes, and for a
 *        construct an optional block.
 *
 * @param[in,out] _parser  the parse.
 * @param[in,out] _parent  the branch it is appended to.
 *
 * @return 1, or 0 when the text does not parse or memory could not be had.
 */
static int32_t
d_internal_layout_parse_block(
    struct dj_internal_layout_parser* _parser,
    struct dj_layout_node*            _parent
);

/**
 * @brief Sets one attribute: a name's bytes to a string's text.
 *
 * @param[in,out] _parser  the parse.
 * @param[in]     _key     the name.
 * @param[in]     _value   the string.
 * @param[in,out] _bag     the bag.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_layout_set(
    struct dj_internal_layout_parser* _parser,
    const struct dj_parse_expr_token* _key,
    const struct dj_parse_expr_token* _value,
    struct dj_doc_attributes*         _bag
)
{
    char*   k   = NULL;
    char*   v   = NULL;
    int32_t set = 0;

    if ( (d_internal_layout_name(_parser,
                                 _key,
                                 &k)) &&
         (d_internal_layout_string(_parser,
                                   _value,
                                   &v)) )
    {
        set = d_doc_attributes_set(_bag,
                                   k,
                                   v);
    }

    free(k);
    free(v);

    return set;
}

/**
 * @brief scan_attributes: `name = "value"` pairs into a bag, while a name
 *        and `=` come next; any other token is left for the caller.
 *
 * @param[in,out] _parser  the parse.
 * @param[in,out] _bag     the bag.
 *
 * @return 1, or 0 when a value is not a closed string or memory could not
 *         be had.
 */
static int32_t
d_internal_layout_attributes(
    struct dj_internal_layout_parser* _parser,
    struct dj_doc_attributes*         _bag
)
{
    struct dj_parse_expr_token        key   = { 0u, 0u, 0u, 0u, 0u };
    const struct dj_parse_expr_token* value = NULL;

    for (;;)
    {
        if (d_internal_layout_peek(_parser,
                                   0u)->cls != D_INTERNAL_LAYOUT_NAME)
        {
            return 1;
        }

        if (d_internal_layout_peek(_parser,
                                   1u)->cls != D_INTERNAL_LAYOUT_EQUALS)
        {
            return 1;
        }

        key = *d_internal_layout_peek(_parser,
                                      0u);
        d_internal_layout_advance(_parser);
        d_internal_layout_advance(_parser);
        value = d_internal_layout_peek(_parser,
                                       0u);

        if (!d_internal_layout_closed(_parser,
                                      value))
        {
            return 0;
        }

        if (value->cls != D_INTERNAL_LAYOUT_STRING)
        {
            return d_internal_layout_fail(_parser,
                                          D_LAYOUT_PARSE_FAILURE,
                                          value->offset,
                                          "expected a quoted attribute value",
                                          NULL,
                                          NULL);
        }

        if (!d_internal_layout_set(_parser,
                                   &key,
                                   value,
                                   _bag))
        {
            return d_internal_layout_no_memory(_parser);
        }

        d_internal_layout_advance(_parser);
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
    struct dj_internal_layout_parser* _parser,
    struct dj_layout_node*            _parent,
    int32_t                           _braced
)
{
    const struct dj_parse_expr_token* token = NULL;

    if (_braced)
    {
        token = d_internal_layout_peek(_parser,
                                       0u);

        if (token->cls != D_INTERNAL_LAYOUT_OPEN)
        {
            return d_internal_layout_fail(_parser,
                                          D_LAYOUT_PARSE_FAILURE,
                                          token->offset,
                                          "expected '{'",
                                          NULL,
                                          NULL);
        }

        d_internal_layout_advance(_parser);
    }

    for (;;)
    {
        token = d_internal_layout_peek(_parser,
                                       0u);

        if ( (_braced) &&
             (token->cls == D_INTERNAL_LAYOUT_CLOSE) )
        {
            d_internal_layout_advance(_parser);

            return 1;
        }

        if (token->cls == D_PARSE_EXPR_CLASS_END)
        {
            if (!_braced)
            {
                return 1;
            }

            return d_internal_layout_fail(_parser,
                                          D_LAYOUT_PARSE_END_OF_INPUT,
                                          token->offset,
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
 * @param[in]     _arg     the argument, a closed string.
 * @param[in]     _bag     the hints.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_layout_leaf(
    struct dj_internal_layout_parser* _parser,
    struct dj_layout_node*            _parent,
    int32_t                           _kind,
    const struct dj_parse_expr_token* _arg,
    const struct dj_doc_attributes*   _bag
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

    if (!d_internal_layout_string(_parser,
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
 * @param[in,out] _parser  the parse.
 * @param[in,out] _parent  the branch it is appended to.
 * @param[in]     _op      the construct.
 * @param[in]     _arg     the argument, a closed string, or NULL for none.
 * @param[in,out] _bag     the attributes, which take the argument.
 *
 * @return 1, or 0 when the block does not parse or memory could not be had.
 */
static int32_t
d_internal_layout_branch(
    struct dj_internal_layout_parser* _parser,
    struct dj_layout_node*            _parent,
    int32_t                           _op,
    const struct dj_parse_expr_token* _arg,
    struct dj_doc_attributes*         _bag
)
{
    struct dj_layout_node* branch = NULL;
    const char*            key    = _parser->grammar->arg_key;
    char*                  text   = NULL;
    int32_t                set    = 1;

    if (_arg != NULL)
    {
        set = 0;

        if (d_internal_layout_string(_parser,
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

    if (d_internal_layout_peek(_parser,
                               0u)->cls != D_INTERNAL_LAYOUT_OPEN)
    {
        return 1;
    }

    return d_internal_layout_parse_sequence(_parser,
                                            branch,
                                            1);
}

/**
 * @brief Resolves a keyword against the grammar, leaf keywords first: a
 *        leaf of its argument, a construct of its argument and attributes,
 *        or the failure of a leaf with no argument or an unknown keyword.
 *
 * @param[in,out] _parser   the parse.
 * @param[in,out] _parent   the branch it is appended to.
 * @param[in]     _keyword  the keyword's name.
 * @param[in]     _arg      the argument, or NULL for none.
 * @param[in,out] _bag      the attributes.
 *
 * @return 1, or 0 when the text does not parse or memory could not be had.
 */
static int32_t
d_internal_layout_resolve(
    struct dj_internal_layout_parser* _parser,
    struct dj_layout_node*            _parent,
    const struct dj_parse_expr_token* _keyword,
    const struct dj_parse_expr_token* _arg,
    struct dj_doc_attributes*         _bag
)
{
    const char* word  = _parser->source + _keyword->offset;
    int32_t     found = 0;

    if (d_layout_grammar_leaf_kind_for(_parser->grammar,
                                       word,
                                       _keyword->length,
                                       &found))
    {
        if (_arg == NULL)
        {
            return d_internal_layout_fail(_parser,
                                          D_LAYOUT_PARSE_FAILURE,
                                          _keyword->offset,
                                          "content construct '",
                                          _keyword,
                                          "' needs a name");
        }

        return d_internal_layout_leaf(_parser,
                                      _parent,
                                      found,
                                      _arg,
                                      _bag);
    }

    if (d_layout_grammar_op_for(_parser->grammar,
                                word,
                                _keyword->length,
                                &found))
    {
        return d_internal_layout_branch(_parser,
                                        _parent,
                                        found,
                                        _arg,
                                        _bag);
    }

    return d_internal_layout_fail(_parser,
                                  D_LAYOUT_PARSE_FAILURE,
                                  _keyword->offset,
                                  "unknown construct '",
                                  _keyword,
                                  "'");
}

/*
d_internal_layout_parse_block
  A keyword, an optional argument, attributes, and a construct's optional
block.
*/
static int32_t
d_internal_layout_parse_block(
    struct dj_internal_layout_parser* _parser,
    struct dj_layout_node*            _parent
)
{
    struct dj_doc_attributes   bag     = D_DOC_ATTRIBUTES_INIT;
    struct dj_parse_expr_token keyword = { 0u, 0u, 0u, 0u, 0u };
    struct dj_parse_expr_token arg     = { 0u, 0u, 0u, 0u, 0u };
    int32_t                    has_arg = 0;
    int32_t                    done    = 0;

    keyword = *d_internal_layout_peek(_parser,
                                      0u);

    if (!d_internal_layout_closed(_parser,
                                  &keyword))
    {
        return 0;
    }

    if (keyword.cls != D_INTERNAL_LAYOUT_NAME)
    {
        return d_internal_layout_fail(_parser,
                                      D_LAYOUT_PARSE_FAILURE,
                                      keyword.offset,
                                      "expected a construct keyword",
                                      NULL,
                                      NULL);
    }

    d_internal_layout_advance(_parser);
    arg = *d_internal_layout_peek(_parser,
                                  0u);

    if (!d_internal_layout_closed(_parser,
                                  &arg))
    {
        return 0;
    }

    if (arg.cls == D_INTERNAL_LAYOUT_STRING)
    {
        has_arg = 1;
        d_internal_layout_advance(_parser);
    }

    done = d_internal_layout_attributes(_parser,
                                        &bag);

    if (done)
    {
        done = d_internal_layout_resolve(_parser,
                                         _parent,
                                         &keyword,
                                         has_arg ? &arg
                                                 : NULL,
                                         &bag);
    }

    d_doc_attributes_free(&bag);

    return done;
}

/**
 * @brief Runs a whole parse over a bound scanner: the root, its run of
 *        constructs, and the check for trailing input, which the run only
 *        ends at.
 *
 * @param[in,out] _parser  the parse.
 * @param[out]    _out     the tree.
 *
 * @return 1, or 0 when the text does not parse or memory could not be had.
 */
static int32_t
d_internal_layout_parse_text(
    struct dj_internal_layout_parser* _parser,
    struct dj_layout_node*            _out
)
{
    const struct dj_parse_expr_token* token = NULL;

    if (!d_layout_node_init_branch(_out,
                                   _parser->grammar->root_op,
                                   NULL))
    {
        return d_internal_layout_no_memory(_parser);
    }

    if (!d_internal_layout_parse_sequence(_parser,
                                          _out,
                                          0))
    {
        return 0;
    }

    token = d_internal_layout_peek(_parser,
                                   0u);

    if (token->cls != D_PARSE_EXPR_CLASS_END)
    {
        return d_internal_layout_fail(_parser,
                                      D_LAYOUT_PARSE_FAILURE,
                                      token->offset,
                                      "trailing input after document",
                                      NULL,
                                      NULL);
    }

    return 1;
}

#endif  // D_INTERNAL_PARSE_EXPR_SCAN


//==============================================================================
// 5.  THE GRAMMAR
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

    if ( (_grammar == NULL)  ||
         (_keyword == NULL)  ||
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

    if ( (_grammar == NULL)  ||
         (_keyword == NULL)  ||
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
// 6.  ERRORS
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
// 7.  PARSING
//==============================================================================

#if (D_INTERNAL_PARSE_EXPR_SCAN == 1)

/*
d_layout_parse
  A signature with no operators gives the scanner nothing to spell but the
marks; a text of 4 GiB or more, whose offsets the scanner cannot hold, is
refused.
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
    struct dj_internal_layout_parser parser    = { 0 };  // filled
    struct dj_parse_expr_signature   signature = { 0 };  // filled
    struct dj_parse_expr_scan_config config    = { 0 };  // filled
    int32_t                          done      = 0;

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
    d_parse_expr_signature_init(&signature,
                                NULL,
                                0u,
                                NULL,
                                0u);
    config.name_class   = D_INTERNAL_LAYOUT_NAME;
    config.string_class = D_INTERNAL_LAYOUT_STRING;
    config.stray_class  = D_INTERNAL_LAYOUT_STRAY;
    config.words        = dj_internal_layout_marks;
    config.word_count   = 3u;

    if ( (!d_parse_expr_signature_seal(&signature,
                                       NULL)) ||
         (!d_parse_expr_scan(&parser.tokens,
                             &parser.scanner,
                             &signature,
                             &config,
                             _source,
                             _length)) )
    {
        done = d_internal_layout_fail(&parser,
                                      D_LAYOUT_PARSE_FAILURE,
                                      0u,
                                      "text too long",
                                      NULL,
                                      NULL);
    }
    else
    {
        done = d_internal_layout_parse_text(&parser,
                                            _out);
    }

    d_parse_expr_signature_release(&signature);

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


#endif  // D_INTERNAL_PARSE_EXPR_SCAN
