/*******************************************************************************
* djinterp [tools]                                                      dparse.c
*
*   Definitions for the non-inline declarations in dparse.h.
*     The precedence ladder is POSIX awk's, and two rungs of it are unusual.
* Concatenation is juxtaposition, so it binds by the absence of an operator and
* has to ask whether the next token could begin an expression at all. And the
* relational operators do not associate, so `a < b < c` is a syntax error
* rather than a comparison against a truth value.
*     `>` inside a print argument list is redirection, not comparison, so the
* expression parser carries a flag that stops there.
*     Every construct is placed as it is read. A node begins at the token it
* is made at and ends there; a primary and a statement are widened to the
* first and last tokens they read, and, once the whole program is read, every
* node to what is beneath it. The scanner gives lines and columns, which an
* index of where each line begins turns into bytes.
*     What a program nests, the parser goes into by calling itself, and it
* measures its stack as it does (dstack.h). A chain of operators it reads in a
* loop, and the walks below go along a chain in a loop too.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dparse.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dparse.h"  // corresponding header
// std
#include <stdio.h>    // snprintf
#include <stdlib.h>   // malloc, realloc, free
#include <string.h>   // memcpy, strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/util/dregex.h"  // d_regex_compile
#include "../../../../inc/djinterp/env/c/env_vendor_attributes.h"  // D_THREAD_LOCAL
#include "./dstack.h"  // dj_internal_stack
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // SIZE_MAX


//==============================================================================
// 1.  PARSER STATE
//==============================================================================

// 1.1    State
//------------------------------------------------------------------------------
// 1.1.1
// dj_internal_parser
//   struct: the scanner, one token of lookahead, and the program under
//   construction.  `no_gt` suppresses `>` as a comparison while a print
//   argument list is being read.  The saved slot is one token of extra
//   lookahead, needed in exactly one place: `for (` followed by a name is
//   the membership loop only when `in` comes next, and by then the name has
//   already been consumed.
//     The rest places what is read: the byte each line begins at, the bytes
//   of the lookahead and of the saved token, and where the last token
//   consumed that is more than a terminator ends - which is where a
//   construct read up to it ends, its closing parenthesis, bracket or brace
//   included and the newline or `;` after it not.  `stack` is what the parse
//   may use of its own.
struct dj_internal_parser
{
    struct dj_awk_lexer*     lexer;
    struct dj_awk_token      token;
    char*                    token_text;
    size_t                   token_length;
    struct dj_awk_token      saved;
    char*                    saved_text;
    size_t                   saved_length;
    bool                     has_saved;
    enum dj_awk_token_kind   previous;
    bool                     at_end;
    bool                     no_gt;
    bool                     failed;
    const char*              origin;
    struct dj_awk_program*   program;
    size_t                   source_length;
    size_t*                  line_starts;
    size_t                   line_count;
    size_t                   token_start;
    size_t                   token_end;
    size_t                   saved_start;
    size_t                   saved_end;
    size_t                   content_end;
    struct dj_internal_stack stack;
};

// dj_internal_error
//   the last parse's diagnostic, one for each thread: a front end may
// explain a program on one thread while another runs one, each parse with
// its own words (2026.12.03). D_THREAD_LOCAL is the framework's, which C99
// has only as the compiler's own; a compiler with no thread-local storage
// keeps one for every thread, as before.
#if D_THREAD_LOCAL_AVAILABLE
    static D_THREAD_LOCAL char dj_internal_error[256];
#else
    static char dj_internal_error[256];
#endif

// forward declarations
/**
 * @brief Parses an expression, assignment included.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_expr(
    struct dj_internal_parser* _p
);

/**
 * @brief Parses exponentiation, which associates to the right and binds tighter
 *        than unary minus.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_power(
    struct dj_internal_parser* _p
);

/**
 * @brief Parses logical negation and arithmetic sign.
 *
 * @note Unary sits BELOW exponentiation in awk, so `-2 ^ 2` is `-(2 ^ 2)` and
 *       not `(-2) ^ 2`.  Putting the sign in the primary parser gets this
 *       wrong, which is why it has a rung of its own.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_unary(
    struct dj_internal_parser* _p
);

/**
 * @brief Attaches any postfix increment or decrement to a primary.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_postfix(
    struct dj_internal_parser* _p
);

/**
 * @brief Parses a primary, placed: from its first token - the `$` of a field,
 *        the `(` of a group - to its last, a call's or a group's `)` or a
 *        subscript's `]`.
 *
 * @param[in] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_primary(
    struct dj_internal_parser* _p
);

/**
 * @brief Parses concatenation, which is juxtaposition and has no operator.
 *
 * @param[in] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_concat(
    struct dj_internal_parser* _p
);

/**
 * @brief Parses one statement, placed: from its keyword, which is read before
 *        its node is made, to its last token - a `)` closing `do`'s condition,
 *        a `]` closing `delete`'s subscript - and never over the terminators an
 *        `if` reads past looking for `else`.
 *
 * @param[in] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_statement(
    struct dj_internal_parser* _p
);

/**
 * @brief Parses a braced statement list.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_block(
    struct dj_internal_parser* _p
);

/**
 * @brief Records the first diagnostic and stops the parse.
 *
 * @param[in,out] _p        the parser.
 * @param[in]     _line     the line's number.
 * @param[in]     _column   the column, counted from 1.
 * @param[in]     _message  the text of the diagnostic.
 */
static
void
d_internal_error_at(
    struct dj_internal_parser* _p,
    size_t                     _line,
    size_t                     _column,
    const char*                _message
)
{
    // every diagnostic reads `file:line:col: syntax error: what`.  The
    // position leads so editors and CI parse it without configuration, and
    // the phrase `syntax error` is there because every awk emits it and
    // scripts grep for it.
    if (!_p->failed)
    {
        snprintf(dj_internal_error,
                 sizeof(dj_internal_error),
                 "%s:%zu:%zu: syntax error: %s",
                 _p->origin ? _p->origin : "-",
                 _line,
                 _column,
                 _message);
        _p->failed = true;
    }

    return;
}

/**
 * @brief Records a diagnostic at the lookahead's position.
 *
 * @param[in] _p        the parser.
 * @param[in] _message  the text of the diagnostic.
 */
static
void
d_internal_error(
    struct dj_internal_parser* _p,
    const char*                _message
)
{
    d_internal_error_at(_p,
                        _p->token.line,
                        _p->token.column,
                        _message);

    return;
}

/**
 * @brief Whether the parse has used the stack it may, which is an error.
 *
 * @param[in,out] _p  the parser.
 * @return true where it goes no deeper, the error recorded; false otherwise.
 */
static
bool
d_internal_too_deep(
    struct dj_internal_parser* _p
)
{
    if (!d_internal_stack_spent(&_p->stack))
    {
        return false;
    }

    d_internal_error(_p,
                     "nested too deep");

    return true;
}

/**
 * @brief The byte of the source a line and column name.
 *
 * @param[in] _p       the parser, holding the index of where each line begins.
 * @param[in] _line    the line, from one.
 * @param[in] _column  the column, from one.
 * @return The offset, never past the end of the source.
 *
 * The scanner counts columns in bytes from one and lines from one, at each LF,
 * as the index here does.
 */
static
size_t
d_internal_offset(
    const struct dj_internal_parser* _p,
    size_t                           _line,
    size_t                           _column
)
{
    // a place outside what was indexed is the end of the source
    if ( (_line == 0u)             ||
         (_line > _p->line_count)  ||
         (!_p->line_starts) )
    {
        return _p->source_length;
    }

    const size_t at = _p->line_starts[_line - 1u] +
                      ((_column > 0u) ? (_column - 1u) : 0u);

    return (at < _p->source_length) ? at : _p->source_length;
}

/**
 * @brief Reads the next token from the scanner into `_out`, copying its text,
 *        which the scanner reuses, into a buffer that grows to hold it.
 *
 * @param[in]     _p         the parser.
 * @param[out]    _out       receives the token, its text in `*_buffer`.
 * @param[in,out] _buffer    the buffer; replaced when it grows.
 * @param[in,out] _capacity  the buffer's size; updated when it grows.
 * @return true when a token was read; false when the scanner is finished, or
 *         the buffer cannot grow.
 */
static
bool
d_internal_take(
    struct dj_internal_parser* _p,
    struct dj_awk_token*       _out,
    char**                     _buffer,
    size_t*                    _capacity
)
{
    struct dj_awk_token next = {0};

    // a scanner that is finished produces nothing further
    if (!d_awk_lexer_next(_p->lexer,
                          &next))
    {
        return false;
    }

    // the scanner reuses its scratch buffer, so the text must be copied
    if (next.length >= *_capacity)
    {
        char* grown = realloc(*_buffer,
                              next.length + 1u);

        // report the failure rather than reading a stale buffer
        if (!grown)
        {
            d_internal_error(_p,
                             "out of memory");

            return false;
        }

        *_buffer   = grown;
        *_capacity = next.length + 1u;
    }

    // a token without text leaves the buffer alone
    if (next.text)
    {
        memcpy(*_buffer,
               next.text,
               next.length);
        (*_buffer)[next.length] = '\0';
        next.text               = *_buffer;
    }

    *_out = next;

    return true;
}

/**
 * @brief Returns the kind of the token after the lookahead, reading it if
 *        needed.
 *
 * @param[in,out] _p  the parser.
 * @return The kind, or D_AWK_TOK_EOF at end of input.
 */
static
enum dj_awk_token_kind
d_internal_peek_kind(
    struct dj_internal_parser* _p
)
{
    // the second token is read once and then held
    if (!_p->has_saved)
    {
        // end of input reports the terminal kind rather than latching
        if (!d_internal_take(_p,
                             &_p->saved,
                             &_p->saved_text,
                             &_p->saved_length))
        {
            return D_AWK_TOK_EOF;
        }

        // the scanner stopped where the saved token ends
        _p->has_saved   = true;
        _p->saved_start = d_internal_offset(_p,
                                            _p->saved.line,
                                            _p->saved.column);
        _p->saved_end   = d_internal_offset(_p,
                                            d_awk_lexer_line(_p->lexer),
                                            d_awk_lexer_column(_p->lexer));
    }

    return _p->saved.kind;
}

/**
 * @brief Moves to the next token, reading it into the lookahead slot and
 *        recording where what has been read now ends.
 *
 * @param[in,out] _p  the parser.
 *
 * Long as the lookahead, the scanner's position and what has been read are each
 * kept in step here.
 */
static
void
d_internal_advance(
    struct dj_internal_parser* _p
)
{
    struct dj_awk_token next = {0};

    _p->previous = _p->token.kind;

    // what has been read now ends with the token consumed, unless it only
    // separates statements
    if ( (!_p->at_end)                          &&
         (_p->token.kind != D_AWK_TOK_NEWLINE)  &&
         (_p->token.kind != D_AWK_TOK_SEMI)     &&
         (_p->token_end > _p->content_end) )
    {
        _p->content_end = _p->token_end;
    }

    // a token already read by the peek is consumed before the scanner is
    if (_p->has_saved)
    {
        _p->has_saved   = false;
        _p->token_start = _p->saved_start;
        _p->token_end   = _p->saved_end;

        // the saved text must be copied, since the buffers are distinct
        if (_p->saved.length >= _p->token_length)
        {
            char* grown = realloc(_p->token_text,
                                  _p->saved.length + 1u);

            // report the failure rather than reading a stale buffer
            if (!grown)
            {
                d_internal_error(_p,
                                 "out of memory");

                return;
            }

            _p->token_text   = grown;
            _p->token_length = _p->saved.length + 1u;
        }

        // a token without text leaves the buffer alone
        if (_p->saved.text)
        {
            memcpy(_p->token_text,
                   _p->saved.text,
                   _p->saved.length);
            _p->token_text[_p->saved.length] = '\0';
            _p->saved.text                   = _p->token_text;
        }

        _p->token = _p->saved;

        return;
    }

    // end of input latches, so the lookahead stays stable afterwards
    if (!d_awk_lexer_next(_p->lexer,
                          &next))
    {
        const char* const message = d_awk_lexer_error(_p->lexer);

        // a scanner diagnostic carries its own position, not the lookahead's
        if (message)
        {
            d_internal_error_at(_p,
                                d_awk_lexer_line(_p->lexer),
                                d_awk_lexer_column(_p->lexer),
                                message);
        }

        _p->at_end            = true;
        _p->token.kind        = D_AWK_TOK_EOF;
        _p->token.text        = NULL;
        _p->token.length      = 0;
        _p->token_start       = _p->source_length;
        _p->token_end         = _p->source_length;

        return;
    }

    // the token begins where the scanner says, and ends where it stopped
    _p->token_start = d_internal_offset(_p,
                                        next.line,
                                        next.column);
    _p->token_end   = d_internal_offset(_p,
                                        d_awk_lexer_line(_p->lexer),
                                        d_awk_lexer_column(_p->lexer));

    // the scanner reuses its scratch buffer, so the text must be copied
    if (next.length >= _p->token_length)
    {
        char* grown = realloc(_p->token_text,
                              next.length + 1u);

        // report the failure rather than reading a stale buffer
        if (!grown)
        {
            d_internal_error(_p,
                             "out of memory");

            return;
        }

        _p->token_text   = grown;
        _p->token_length = next.length + 1u;
    }

    // a token without text leaves the buffer alone
    if (next.text)
    {
        memcpy(_p->token_text,
               next.text,
               next.length);
        _p->token_text[next.length] = '\0';
        next.text                   = _p->token_text;
    }

    _p->token = next;

    return;
}

/**
 * @brief Reports whether the lookahead has a given kind.
 *
 * @param[in] _p     the parser.
 * @param[in] _kind  the kind to test for.
 * @return true if the lookahead matches; false otherwise.
 */
static
bool
d_internal_check(
    struct dj_internal_parser* _p,
    enum dj_awk_token_kind     _kind
)
{
    return ( (!_p->at_end) &&
             (_p->token.kind == _kind) );
}

/**
 * @brief Consumes the lookahead when it has a given kind.
 *
 * @param[in,out] _p     the parser.
 * @param[in]     _kind  the kind to accept.
 * @return true if the token was consumed; false otherwise.
 */
static
bool
d_internal_accept(
    struct dj_internal_parser* _p,
    enum dj_awk_token_kind     _kind
)
{
    // only a matching lookahead is consumed
    if (!d_internal_check(_p,
                          _kind))
    {
        return false;
    }

    d_internal_advance(_p);

    return true;
}

/**
 * @brief Consumes the lookahead, reporting a diagnostic when it does not match.
 *
 * @param[in] _p     the parser.
 * @param[in] _kind  the kind required.
 * @return true if the token was consumed; false otherwise.
 */
static
bool
d_internal_expect(
    struct dj_internal_parser* _p,
    enum dj_awk_token_kind     _kind
)
{
    // a matching lookahead is simply consumed
    if (d_internal_accept(_p,
                          _kind))
    {
        return true;
    }

    char message[128] = {0};

    snprintf(message,
             sizeof(message),
             "expected %s, found %s",
             d_awk_token_name(_kind),
             _p->at_end ? "end of input" : d_awk_token_name(_p->token.kind));
    d_internal_error(_p,
                     message);

    return false;
}

/**
 * @brief Consumes any run of newlines and semicolons.
 *
 * @param[in,out] _p  the parser.
 */
static
void
d_internal_skip_terminators(
    struct dj_internal_parser* _p
)
{
    while ( (d_internal_check(_p,
                              D_AWK_TOK_NEWLINE)) ||
            (d_internal_check(_p,
                              D_AWK_TOK_SEMI)) )
    {
        d_internal_advance(_p);
    }

    return;
}


//==============================================================================
// 2.  NODE CONSTRUCTION
//==============================================================================

/**
 * @brief Allocates a node of a given kind.
 *
 * @param[in] _p     the parser, for diagnostics.
 * @param[in] _kind  the kind of node.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_node(
    struct dj_internal_parser* _p,
    enum dj_awk_node_kind      _kind
)
{
    struct dj_awk_node* node = calloc(1,
                                      sizeof(*node));

    // report the failure rather than returning a null child silently
    if (!node)
    {
        d_internal_error(_p,
                         "out of memory");

        return NULL;
    }

    node->kind   = _kind;
    node->line   = _p->token.line;
    node->column = _p->token.column;
    node->start  = _p->token_start;
    node->end    = _p->token_end;

    return node;
}

/**
 * @brief Widens a construct to begin where its first token did and to end with
 *        the last token of it read: a keyword read before its node was made,
 *        and a closing parenthesis, bracket or brace read after.
 *
 * @param[in]     _p      the parser.
 * @param[in,out] _node   the construct just read; may be NULL.
 * @param[in]     _start  the byte its first token began at.
 */
static
void
d_internal_place(
    const struct dj_internal_parser* _p,
    struct dj_awk_node*              _node,
    size_t                           _start
)
{
    // a construct that failed has nowhere to be
    if (!_node)
    {
        return;
    }

    // only ever wider: the node's own token stays inside it
    if (_start < _node->start)
    {
        _node->start = _start;
    }

    if (_p->content_end > _node->end)
    {
        _node->end = _p->content_end;
    }

    return;
}

/**
 * @brief Widens a node over one of its children.
 *
 * @param[in,out] _node   the node.
 * @param[in]     _child  the child, widened already; may be NULL.
 */
static
void
d_internal_widen_over(
    struct dj_awk_node*       _node,
    const struct dj_awk_node* _child
)
{
    // an absent child adds nothing
    if (!_child)
    {
        return;
    }

    if (_child->start < _node->start)
    {
        _node->start = _child->start;
    }

    if (_child->end > _node->end)
    {
        _node->end = _child->end;
    }

    return;
}

/**
 * @brief Widens a node over everything beneath it, a child at a time, so that
 *        an operator's node covers both its operands and a statement its whole
 *        body, and tells each first child which node is above it.
 *
 * @note It goes down the first children in a loop and comes back up by what it
 *       told them, and calls itself for the others alone.
 *
 * @param[in,out] _p     the parser, whose stack it uses as the parse did.
 * @param[in,out] _node  the node; may be NULL.
 */
static
void
d_internal_widen(
    struct dj_internal_parser* _p,
    struct dj_awk_node*        _node
)
{
    // nothing beneath nothing, and no more of a parse that failed
    if ( (!_node)      ||
         (_p->failed)  ||
         (d_internal_too_deep(_p)) )
    {
        return;
    }

    struct dj_awk_node* at = _node;

    while (at->a)
    {
        at->a->above = at;
        at           = at->a;
    }

    // the lowest first, so that each covers what its first child came to
    for (bool done = false; !done; )
    {
        struct dj_awk_node* const fixed[3] = { at->b, at->c, at->d };

        d_internal_widen_over(at,
                              at->a);

        for (size_t child = 0; child < (3u + at->count); ++child)
        {
            struct dj_awk_node* const below = (child < 3u)
                                              ? fixed[child]
                                              : at->list[child - 3u];

            d_internal_widen(_p,
                             below);
            d_internal_widen_over(at,
                                  below);
        }

        done = (at == _node);
        at   = at->above;
    }

    return;
}

/**
 * @brief Appends a child to a node's variadic list.
 *
 * @param[in]     _p      the parser, for diagnostics.
 * @param[in,out] _node   the node to extend.
 * @param[in]     _child  the child to append.
 * @return true if the child was appended; false otherwise.
 */
static
bool
d_internal_push(
    struct dj_internal_parser* _p,
    struct dj_awk_node*        _node,
    struct dj_awk_node*        _child
)
{
    // a failed child never reaches the list
    if ( (!_node) ||
         (!_child) )
    {
        return false;
    }

    // grow the list when it is full
    if (_node->count == _node->capacity)
    {
        const size_t capacity = (_node->capacity == 0)
                              ? 4u
                              : (_node->capacity * 2u);

        struct dj_awk_node** grown = realloc(_node->list,
                                             capacity * sizeof(*grown));

        // report the failure rather than dropping the child
        if (!grown)
        {
            d_internal_error(_p,
                             "out of memory");

            return false;
        }

        _node->list     = grown;
        _node->capacity = capacity;
    }

    _node->list[_node->count++] = _child;

    return true;
}

/**
 * @brief Copies the lookahead's text onto a node.
 *
 * @param[in]     _p     the parser.
 * @param[in,out] _node  the node to write to.
 * @return true if the text was copied; false otherwise.
 */
static
bool
d_internal_set_text(
    struct dj_internal_parser* _p,
    struct dj_awk_node*        _node
)
{
    char* copy = malloc(_p->token.length + 1u);

    // report the failure rather than leaving a textless node
    if (!copy)
    {
        d_internal_error(_p,
                         "out of memory");

        return false;
    }

    // a zero-length token still needs a terminated buffer
    if (_p->token.length > 0)
    {
        memcpy(copy,
               _p->token.text,
               _p->token.length);
    }

    copy[_p->token.length] = '\0';
    _node->text            = copy;
    _node->length          = _p->token.length;

    return true;
}

/**
 * @brief Releases a node and everything below it.
 *
 * @note In a loop, as a parse that ran out of stack releases what it read: the
 *       nodes still to go are a list, linked by `above`, which none of them
 *       needs any more.
 *
 * @param[in,out] _node  the node to release; may be NULL.
 */
static
void
d_internal_node_free(
    struct dj_awk_node* _node
)
{
    struct dj_awk_node* pending = _node;

    if (pending)
    {
        pending->above = NULL;
    }

    while (pending)
    {
        struct dj_awk_node* const node     = pending;
        struct dj_awk_node* const fixed[4] = { node->a, node->b,
                                               node->c, node->d };

        pending = node->above;

        for (size_t at = 0; at < (4u + node->count); ++at)
        {
            struct dj_awk_node* const child = (at < 4u) ? fixed[at]
                                                        : node->list[at - 4u];

            // each child goes before what was waiting
            if (child)
            {
                child->above = pending;
                pending      = child;
            }
        }

        d_regex_free(node->regex);
        free(node->list);
        free(node->text);
        free(node);
    }

    return;
}


//==============================================================================
// 3.  EXPRESSIONS
//==============================================================================
// the ladder runs, weakest binder first: assignment, conditional, or, and, in,
// match, relational, concatenation, additive, multiplicative, unary, power,
// increment, field, primary.

/**
 * @brief Reports whether a token kind can begin an expression.
 *
 * @note This is what makes concatenation parseable: it binds by juxtaposition,
 *       so the only way to know a second operand follows is to ask whether the
 *       next token could start one.  `+` and `-` are excluded because the
 *       additive rung below has already taken them.
 *
 * @param[in] _kind  the kind to test.
 * @return true if an expression may begin here; false otherwise.
 */
static
bool
d_internal_starts_expr(
    enum dj_awk_token_kind _kind
)
{
    switch (_kind)
    {
        case D_AWK_TOK_NUMBER:
        case D_AWK_TOK_STRING:
        case D_AWK_TOK_ERE:
        case D_AWK_TOK_NAME:
        case D_AWK_TOK_FUNC_NAME:
        case D_AWK_TOK_BUILTIN:
        case D_AWK_TOK_DOLLAR:
        case D_AWK_TOK_NOT:
        case D_AWK_TOK_LPAREN:
        case D_AWK_TOK_INCR:
        case D_AWK_TOK_DECR:
        case D_AWK_TOK_GETLINE:
            return true;

        default:
            return false;
    }
}

/**
 * @brief Reports whether a node can be assigned to.
 *
 * @param[in] _node  the node to test.
 * @return true if the node is a variable, field or subscript; false otherwise.
 */
static
bool
d_internal_is_lvalue(
    const struct dj_awk_node* _node
)
{
    // parameter validation first
    if (!_node)
    {
        return false;
    }

    return ( (_node->kind == D_AWK_N_VAR)    ||
             (_node->kind == D_AWK_N_FIELD)  ||
             (_node->kind == D_AWK_N_INDEX) );
}

/**
 * @brief Holds a builtin call to the arguments its function can take.
 *
 * @note POSIX fixes each builtin's arity, and a call outside it is an error
 *       when the program is read.  Left to the interpreter, `atan2(1)` ran with
 *       a second argument of zero and `split(s, 1)` dereferenced a name that
 *       was not there. Two arguments are places rather than values: split's
 *       array, and the target sub and gsub write back to, which must be a
 *       variable, field or element.
 *
 * @param[in] _p       the parser.
 * @param[in] _node    the builtin call, its arguments parsed.
 * @param[in] _column  the column of the builtin's name, where an error is
 *                     reported; its line is the node's.
 * @return true if the call is well formed; false otherwise, with the error
 *         recorded.
 *
 * Long as the arity table every builtin has is laid out here, then the two
 * arguments that are places checked.
 */
static
bool
d_internal_check_builtin(
    struct dj_internal_parser* _p,
    const struct dj_awk_node*  _node,
    size_t                     _column
)
{
    // dj_internal_arity
    //   struct: the fewest and most arguments a builtin takes; SIZE_MAX is no
    //   upper limit.
    struct dj_internal_arity
    {
        const char* name;
        size_t      least;
        size_t      most;
    };

    static const struct dj_internal_arity arities[] =
    {
        { "length",  0u, 1u       }, { "substr",  2u, 3u },
        { "index",   2u, 2u       }, { "split",   2u, 3u },
        { "sub",     2u, 3u       }, { "gsub",    2u, 3u },
        { "match",   2u, 2u       }, { "sprintf", 1u, SIZE_MAX },
        { "sin",     1u, 1u       }, { "cos",     1u, 1u },
        { "atan2",   2u, 2u       }, { "exp",     1u, 1u },
        { "log",     1u, 1u       }, { "sqrt",    1u, 1u },
        { "int",     1u, 1u       }, { "rand",    0u, 0u },
        { "srand",   0u, 1u       }, { "tolower", 1u, 1u },
        { "toupper", 1u, 1u       }, { "system",  1u, 1u },
        { "close",   1u, 1u       }, { "fflush",  0u, 1u }
    };

    char message[96] = {0};

    for (size_t at = 0; at < (sizeof(arities) / sizeof(arities[0])); ++at)
    {
        // only the entry naming this builtin applies
        if (strcmp(arities[at].name,
                   _node->text) != 0)
        {
            continue;
        }

        // a call outside the builtin's arity is reported by name
        if ( (_node->count < arities[at].least) ||
             (_node->count > arities[at].most) )
        {
            (void)snprintf(message,
                           sizeof(message),
                           "%s called with %s arguments",
                           _node->text,
                           (_node->count < arities[at].least) ? "too few"
                                                              : "too many");
            d_internal_error_at(_p,
                                _node->line,
                                _column,
                                message);

            return false;
        }

        break;
    }

    // split fills an array, so its second argument must name one
    if ( (strcmp(_node->text,
                 "split") == 0) &&
         (_node->list[1]->kind != D_AWK_N_VAR) )
    {
        d_internal_error_at(_p,
                            _node->line,
                            _column,
                            "split's second argument must be an array name");

        return false;
    }

    // sub and gsub write their result back through the third argument
    if ( ( (strcmp(_node->text,
                   "sub") == 0) ||
           (strcmp(_node->text,
                   "gsub") == 0) )  &&
         (_node->count > 2u)        &&
         (!d_internal_is_lvalue(_node->list[2])) )
    {
        (void)snprintf(message,
                       sizeof(message),
                       "%s's third argument must be a variable, field or "
                       "array element",
                       _node->text);
        d_internal_error_at(_p,
                            _node->line,
                            _column,
                            message);

        return false;
    }

    return true;
}

/**
 * @brief Parses a literal, name, call, field, parenthesised group or unary
 *        form.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 *
 * Long as every kind of primary expression awk has is parsed here, a few lines
 * each.
 *
 * Nested five deep where a builtin's arguments are read, inside the dispatch on
 * the primary's kind.
 */
static
struct dj_awk_node*
d_internal_primary_body(
    struct dj_internal_parser* _p
)
{
    // a numeric literal
    if (d_internal_check(_p,
                         D_AWK_TOK_NUMBER))
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_NUMBER);

        // abandon the parse when the node could not be held
        if (!node)
        {
            return NULL;
        }

        node->number = _p->token.number;
        d_internal_advance(_p);

        return node;
    }

    // a string literal
    if (d_internal_check(_p,
                         D_AWK_TOK_STRING))
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_STRING);

        // abandon the parse when the node could not be held
        if ( (!node) ||
             (!d_internal_set_text(_p,
                                   node)) )
        {
            d_internal_node_free(node);

            return NULL;
        }

        d_internal_advance(_p);

        return node;
    }

    // a regular-expression literal, compiled once here
    if (d_internal_check(_p,
                         D_AWK_TOK_ERE))
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_REGEX);

        // abandon the parse when the node could not be held
        if ( (!node) ||
             (!d_internal_set_text(_p,
                                   node)) )
        {
            d_internal_node_free(node);

            return NULL;
        }

        enum dj_regex_status status = D_REGEX_OK;

        node->regex = d_regex_compile(node->text,
                                      &status);

        // a pattern that will not compile is a syntax error in the program
        if (!node->regex)
        {
            d_internal_error(_p,
                             d_regex_status_text(status));
            d_internal_node_free(node);

            return NULL;
        }

        d_internal_advance(_p);

        return node;
    }

    // a field reference binds tighter than anything but grouping
    if (d_internal_accept(_p,
                          D_AWK_TOK_DOLLAR))
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_FIELD);

        // abandon the parse when the node could not be held
        if (!node)
        {
            return NULL;
        }

        node->a = d_internal_primary(_p);

        // abandon the parse when the index failed
        if (!node->a)
        {
            d_internal_node_free(node);

            return NULL;
        }

        return node;
    }

    // a prefix increment or decrement
    if ( (d_internal_check(_p,
                           D_AWK_TOK_INCR)) ||
         (d_internal_check(_p,
                           D_AWK_TOK_DECR)) )
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_PREINCR);

        // abandon the parse when the node could not be held
        if (!node)
        {
            return NULL;
        }

        node->op = _p->token.kind;
        d_internal_advance(_p);
        node->a = d_internal_primary(_p);

        // the target of an increment must be assignable
        if (!d_internal_is_lvalue(node->a))
        {
            d_internal_error(_p,
                             "increment requires a variable or field");
            d_internal_node_free(node);

            return NULL;
        }

        return node;
    }

    // a parenthesised group, or a parenthesised subscript list before `in`
    if (d_internal_accept(_p,
                          D_AWK_TOK_LPAREN))
    {
        // inside parentheses a `>` is a comparison again, even within a print
        // argument list: `print (a > b)` compares while `print a > b`
        // redirects.  Every bracketing construct below restores the flag the
        // same way.
        const bool outer_no_gt = _p->no_gt;

        _p->no_gt = false;

        struct dj_awk_node* first = d_internal_expr(_p);

        // abandon the parse when the group failed
        if (!first)
        {
            return NULL;
        }

        // a comma inside makes it a subscript list, which only `in` accepts
        if (d_internal_check(_p,
                             D_AWK_TOK_COMMA))
        {
            _p->no_gt = outer_no_gt;
            struct dj_awk_node* node = d_internal_node(_p,
                                                       D_AWK_N_IN);

            // abandon the parse when the node could not be held
            if ( (!node) ||
                 (!d_internal_push(_p,
                                   node,
                                   first)) )
            {
                d_internal_node_free(node);
                d_internal_node_free(first);

                return NULL;
            }

            while (d_internal_accept(_p,
                                     D_AWK_TOK_COMMA))
            {
                // abandon the parse when a subscript part failed
                if (!d_internal_push(_p,
                                     node,
                                     d_internal_expr(_p)))
                {
                    d_internal_node_free(node);

                    return NULL;
                }
            }

            _p->no_gt = outer_no_gt;

            // abandon the parse when the list is not closed
            if (!d_internal_expect(_p,
                                   D_AWK_TOK_RPAREN))
            {
                d_internal_node_free(node);

                return NULL;
            }

            // A parenthesised comma list is `(subscript) in array` when `in`
            // follows, and otherwise print's argument list - `print (a, b)`.
            // Nothing else in the grammar accepts one, so it is carried as a
            // GROUPLIST that print flattens and every other context rejects.
            if (!d_internal_accept(_p,
                                   D_AWK_TOK_IN))
            {
                node->kind = D_AWK_N_GROUPLIST;

                return node;
            }

            node->b = d_internal_node(_p,
                                      D_AWK_N_VAR);

            // abandon the parse when the array name failed
            if ( (!node->b) ||
                 (!d_internal_set_text(_p,
                                       node->b)) )
            {
                d_internal_node_free(node);

                return NULL;
            }

            // the right operand of `in` must be a name
            if (!d_internal_expect(_p,
                                   D_AWK_TOK_NAME))
            {
                d_internal_node_free(node);

                return NULL;
            }

            return node;
        }

        _p->no_gt = outer_no_gt;

        // abandon the parse when the group is not closed
        if (!d_internal_expect(_p,
                               D_AWK_TOK_RPAREN))
        {
            d_internal_node_free(first);

            return NULL;
        }

        return first;
    }

    // a builtin call, held to its arity once its arguments are read
    if (d_internal_check(_p,
                         D_AWK_TOK_BUILTIN))
    {
        struct dj_awk_node* node   = d_internal_node(_p,
                                                     D_AWK_N_BUILTIN);
        const size_t        column = _p->token.column;

        // abandon the parse when the node could not be held
        if ( (!node) ||
             (!d_internal_set_text(_p,
                                   node)) )
        {
            d_internal_node_free(node);

            return NULL;
        }

        d_internal_advance(_p);

        // length is the one builtin whose parentheses may be omitted
        if (d_internal_accept(_p,
                              D_AWK_TOK_LPAREN))
        {
            const bool outer_no_gt = _p->no_gt;

            _p->no_gt = false;

            // an empty list is permitted, so the close is checked first
            if (!d_internal_check(_p,
                                  D_AWK_TOK_RPAREN))
            {
                do
                {
                    // abandon the parse when an argument failed
                    if (!d_internal_push(_p,
                                         node,
                                         d_internal_expr(_p)))
                    {
                        d_internal_node_free(node);

                        return NULL;
                    }
                }
                while (d_internal_accept(_p,
                                         D_AWK_TOK_COMMA));
            }

            _p->no_gt = outer_no_gt;

            // abandon the parse when the list is not closed
            if (!d_internal_expect(_p,
                                   D_AWK_TOK_RPAREN))
            {
                d_internal_node_free(node);

                return NULL;
            }
        }
        else if (strcmp(node->text,
                        "length") != 0)
        {
            d_internal_error(_p,
                             "builtin call requires an argument list");
            d_internal_node_free(node);

            return NULL;
        }

        // abandon the parse when the call is outside the builtin's arity
        if (!d_internal_check_builtin(_p,
                                      node,
                                      column))
        {
            d_internal_node_free(node);

            return NULL;
        }

        return node;
    }

    // a user-defined function call
    if (d_internal_check(_p,
                         D_AWK_TOK_FUNC_NAME))
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_CALL);

        // abandon the parse when the node could not be held
        if ( (!node) ||
             (!d_internal_set_text(_p,
                                   node)) )
        {
            d_internal_node_free(node);

            return NULL;
        }

        d_internal_advance(_p);

        // abandon the parse when the argument list does not open
        if (!d_internal_expect(_p,
                               D_AWK_TOK_LPAREN))
        {
            d_internal_node_free(node);

            return NULL;
        }

        const bool outer_no_gt = _p->no_gt;

        _p->no_gt = false;

        // an empty list is permitted, so the close is checked first
        if (!d_internal_check(_p,
                              D_AWK_TOK_RPAREN))
        {
            do
            {
                // abandon the parse when an argument failed
                if (!d_internal_push(_p,
                                     node,
                                     d_internal_expr(_p)))
                {
                    d_internal_node_free(node);

                    return NULL;
                }
            }
            while (d_internal_accept(_p,
                                     D_AWK_TOK_COMMA));
        }

        _p->no_gt = outer_no_gt;

        // abandon the parse when the list is not closed
        if (!d_internal_expect(_p,
                               D_AWK_TOK_RPAREN))
        {
            d_internal_node_free(node);

            return NULL;
        }

        return node;
    }

    // a plain name, possibly subscripted
    if (d_internal_check(_p,
                         D_AWK_TOK_NAME))
    {
        struct dj_awk_node* name = d_internal_node(_p,
                                                   D_AWK_N_VAR);

        // abandon the parse when the node could not be held
        if ( (!name) ||
             (!d_internal_set_text(_p,
                                   name)) )
        {
            d_internal_node_free(name);

            return NULL;
        }

        d_internal_advance(_p);

        // a bracket makes it a subscript rather than a scalar
        if (d_internal_accept(_p,
                              D_AWK_TOK_LBRACKET))
        {
            struct dj_awk_node* node = d_internal_node(_p,
                                                       D_AWK_N_INDEX);

            // abandon the parse when the node could not be held
            if (!node)
            {
                d_internal_node_free(name);

                return NULL;
            }

            node->a = name;

            const bool outer_no_gt = _p->no_gt;

            _p->no_gt = false;

            do
            {
                // abandon the parse when a subscript part failed
                if (!d_internal_push(_p,
                                     node,
                                     d_internal_expr(_p)))
                {
                    d_internal_node_free(node);

                    return NULL;
                }
            }
            while (d_internal_accept(_p,
                                     D_AWK_TOK_COMMA));

            _p->no_gt = outer_no_gt;

            // abandon the parse when the subscript is not closed
            if (!d_internal_expect(_p,
                                   D_AWK_TOK_RBRACKET))
            {
                d_internal_node_free(node);

                return NULL;
            }

            return node;
        }

        return name;
    }

    // getline, in the four forms that do not read from a pipe.  The tree is
    // built now and rejected by the interpreter, so a program using getline
    // still parses and the grammar can be exercised against real corpora.
    if (d_internal_check(_p,
                         D_AWK_TOK_GETLINE))
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_GETLINE);

        // abandon the parse when the node could not be held
        if (!node)
        {
            return NULL;
        }

        d_internal_advance(_p);

        // an optional target follows, and it must be assignable
        if ( (d_internal_check(_p,
                               D_AWK_TOK_NAME)) ||
             (d_internal_check(_p,
                               D_AWK_TOK_DOLLAR)) )
        {
            node->a = d_internal_postfix(_p);

            // abandon the parse when the target is not assignable
            if (!d_internal_is_lvalue(node->a))
            {
                d_internal_error(_p,
                                 "getline requires a variable or field");
                d_internal_node_free(node);

                return NULL;
            }
        }

        // a `<` here opens a source file rather than comparing
        if (d_internal_accept(_p,
                              D_AWK_TOK_LT))
        {
            node->op = D_AWK_TOK_LT;
            node->b  = d_internal_concat(_p);

            // abandon the parse when the source failed
            if (!node->b)
            {
                d_internal_node_free(node);

                return NULL;
            }
        }

        return node;
    }

    d_internal_error(_p,
                     "expected an expression");

    return NULL;
}

/**
 * @brief Parses a primary, placed: from its first token - the `$` of a field,
 *        the `(` of a group - to its last, a call's or a group's `)` or a
 *        subscript's `]`.
 *
 * @param[in] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_primary(
    struct dj_internal_parser* _p
)
{
    // a level that the stack has no room for ends the parse
    if (d_internal_too_deep(_p))
    {
        return NULL;
    }

    const size_t              start = _p->token_start;
    struct dj_awk_node* const node  = d_internal_primary_body(_p);

    d_internal_place(_p,
                     node,
                     start);

    return node;
}

/**
 * @brief Attaches any postfix increment or decrement to a primary.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_postfix(
    struct dj_internal_parser* _p
)
{
    struct dj_awk_node* node = d_internal_primary(_p);

    // abandon the parse when the operand failed
    if (!node)
    {
        return NULL;
    }

    // a postfix operator applies only to something assignable
    while ( (d_internal_is_lvalue(node)) &&
            ((d_internal_check(_p,
                               D_AWK_TOK_INCR)) ||
             (d_internal_check(_p,
                               D_AWK_TOK_DECR))) )
    {
        struct dj_awk_node* wrapper = d_internal_node(_p,
                                                      D_AWK_N_POSTINCR);

        // abandon the parse when the node could not be held
        if (!wrapper)
        {
            d_internal_node_free(node);

            return NULL;
        }

        wrapper->op = _p->token.kind;
        wrapper->a  = node;
        node        = wrapper;

        d_internal_advance(_p);
    }

    return node;
}

/**
 * @brief Parses exponentiation, which associates to the right and binds tighter
 *        than unary minus.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_power(
    struct dj_internal_parser* _p
)
{
    struct dj_awk_node* left = d_internal_postfix(_p);

    // abandon the parse when the base failed
    if (!left)
    {
        return NULL;
    }

    // right association is expressed by recursing rather than looping
    if (d_internal_check(_p,
                         D_AWK_TOK_CARET))
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_BINARY);

        // abandon the parse when the node could not be held
        if (!node)
        {
            d_internal_node_free(left);

            return NULL;
        }

        node->op = D_AWK_TOK_CARET;
        node->a  = left;
        d_internal_advance(_p);
        node->b = d_internal_unary(_p);

        // abandon the parse when the exponent failed
        if (!node->b)
        {
            d_internal_node_free(node);

            return NULL;
        }

        return node;
    }

    return left;
}

/**
 * @brief Parses a left-associative rung of the precedence ladder, from its
 *        second operand on.
 *
 * @param[in,out] _p      the parser.
 * @param[in]     _left   the rung's first operand, which it takes; NULL when
 *                        that failed.
 * @param[in]     _next   the parser of the next rung up.
 * @param[in]     _kinds  the operator kinds this rung accepts.
 * @param[in]     _count  how many kinds there are.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_binary_left(
    struct dj_internal_parser*    _p,
    struct dj_awk_node*           _left,
    struct dj_awk_node*         (*_next)(struct dj_internal_parser*),
    const enum dj_awk_token_kind* _kinds,
    size_t                       _count
)
{
    struct dj_awk_node* left = _left;

    // abandon the parse when the first operand failed
    if (!left)
    {
        return NULL;
    }

    // fold each further operand into a left-leaning tree
    while (!_p->at_end)
    {
        bool matched = false;

        for (size_t at = 0; at < _count; ++at)
        {
            if (_p->token.kind == _kinds[at])
            {
                matched = true;
                break;
            }
        }

        // a `>` inside a print argument list is redirection, not comparison
        if ( (matched)    &&
             (_p->no_gt)  &&
             (_p->token.kind == D_AWK_TOK_GT) )
        {
            matched = false;
        }

        // the rung ends at the first token it does not accept
        if (!matched)
        {
            break;
        }

        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_BINARY);

        // abandon the parse when the node could not be held
        if (!node)
        {
            d_internal_node_free(left);

            return NULL;
        }

        node->op = _p->token.kind;
        node->a  = left;
        d_internal_advance(_p);
        node->b = _next(_p);

        // abandon the parse when the operand failed
        if (!node->b)
        {
            d_internal_node_free(node);

            return NULL;
        }

        left = node;
    }

    return left;
}

/**
 * @brief Parses logical negation and arithmetic sign.
 *
 * @note Unary sits BELOW exponentiation in awk, so `-2 ^ 2` is `-(2 ^ 2)` and
 *       not `(-2) ^ 2`.  Putting the sign in the primary parser gets this
 *       wrong, which is why it has a rung of its own.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_unary(
    struct dj_internal_parser* _p
)
{
    // a level that the stack has no room for ends the parse
    if (d_internal_too_deep(_p))
    {
        return NULL;
    }

    // a sign or negation wraps whatever the rung below produces
    if ( (d_internal_check(_p,
                           D_AWK_TOK_NOT))    ||
         (d_internal_check(_p,
                           D_AWK_TOK_MINUS))  ||
         (d_internal_check(_p,
                           D_AWK_TOK_PLUS)) )
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_UNARY);

        // abandon the parse when the node could not be held
        if (!node)
        {
            return NULL;
        }

        node->op = _p->token.kind;
        d_internal_advance(_p);
        node->a = d_internal_unary(_p);

        // abandon the parse when the operand failed
        if (!node->a)
        {
            d_internal_node_free(node);

            return NULL;
        }

        return node;
    }

    return d_internal_power(_p);
}

/**
 * @brief Parses multiplication, division and remainder after their first
 *        operand.
 *
 * @param[in,out] _p     the parser.
 * @param[in]     _left  the first operand, which it takes; NULL when that
 *                       failed.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_multiplicative_after(
    struct dj_internal_parser* _p,
    struct dj_awk_node*        _left
)
{
    static const enum dj_awk_token_kind kinds[] =
    {
        D_AWK_TOK_STAR, D_AWK_TOK_SLASH, D_AWK_TOK_PERCENT
    };

    return d_internal_binary_left(_p,
                                  _left,
                                  d_internal_unary,
                                  kinds,
                                  3u);
}

/**
 * @brief Parses multiplication, division and remainder.
 *
 * @param[in] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_multiplicative(
    struct dj_internal_parser* _p
)
{
    return d_internal_multiplicative_after(_p,
                                           d_internal_unary(_p));
}

/**
 * @brief Parses addition and subtraction after their first operand.
 *
 * @param[in,out] _p     the parser.
 * @param[in]     _left  the first operand, which it takes; NULL when that
 *                       failed.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_additive_after(
    struct dj_internal_parser* _p,
    struct dj_awk_node*        _left
)
{
    static const enum dj_awk_token_kind kinds[] =
    {
        D_AWK_TOK_PLUS, D_AWK_TOK_MINUS
    };

    return d_internal_binary_left(_p,
                                  _left,
                                  d_internal_multiplicative,
                                  kinds,
                                  2u);
}

/**
 * @brief Parses addition and subtraction.
 *
 * @param[in] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_additive(
    struct dj_internal_parser* _p
)
{
    return d_internal_additive_after(_p,
                                     d_internal_multiplicative(_p));
}

/**
 * @brief Parses concatenation after its first operand.
 *
 * @param[in,out] _p     the parser.
 * @param[in]     _left  the first operand, which it takes; NULL when that
 *                       failed.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_concat_after(
    struct dj_internal_parser* _p,
    struct dj_awk_node*        _left
)
{
    struct dj_awk_node* left = _left;

    // abandon the parse when the first operand failed
    if (!left)
    {
        return NULL;
    }

    // another operand follows whenever the next token could begin one
    while ( (!_p->at_end) &&
            (d_internal_starts_expr(_p->token.kind)) )
    {
        // `in` is a keyword, not the start of an operand
        if (_p->token.kind == D_AWK_TOK_IN)
        {
            break;
        }

        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_CONCAT);

        // abandon the parse when the node could not be held
        if (!node)
        {
            d_internal_node_free(left);

            return NULL;
        }

        node->a = left;
        node->b = d_internal_additive(_p);

        // abandon the parse when the operand failed
        if (!node->b)
        {
            d_internal_node_free(node);

            return NULL;
        }

        left = node;
    }

    return left;
}

/**
 * @brief Parses concatenation, which is juxtaposition and has no operator.
 *
 * @param[in] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_concat(
    struct dj_internal_parser* _p
)
{
    return d_internal_concat_after(_p,
                                   d_internal_additive(_p));
}

/**
 * @brief Parses `command | getline [lvalue]`.
 *
 * @note Placement is empirical rather than read off the POSIX precedence table,
 *       which appears to put Getline below the relational group.  A reference
 *       awk runs `while ("cmd" | getline line > 0)` as `("cmd" | getline line)
 *       > 0`, so the pipe binds tighter than a comparison and this rung sits
 *       directly above concatenation. CAUTION: Two tokens of lookahead are
 *       required.  A bare `|` after an expression is print redirection, and
 *       only a following `getline` makes it this operator.
 * @note What it gives is an operand in its turn: `"cmd" | getline + 1` adds,
 *       and `"cmd" | getline x y` joins, as gawk's grammar has it.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_getline_pipe(
    struct dj_internal_parser* _p
)
{
    struct dj_awk_node* left = d_internal_concat(_p);

    // abandon the parse when the command failed
    if (!left)
    {
        return NULL;
    }

    // only `| getline` is this operator; a bare `|` belongs to print
    while ( (d_internal_check(_p,
                              D_AWK_TOK_PIPE)) &&
            (d_internal_peek_kind(_p) == D_AWK_TOK_GETLINE) )
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_GETLINE);

        // abandon the parse when the node could not be held
        if (!node)
        {
            d_internal_node_free(left);

            return NULL;
        }

        node->op = D_AWK_TOK_PIPE;
        node->b  = left;

        d_internal_advance(_p);  // consume the pipe
        d_internal_advance(_p);  // consume getline

        // an optional target follows, and it must be assignable
        if ( (d_internal_check(_p,
                               D_AWK_TOK_NAME)) ||
             (d_internal_check(_p,
                               D_AWK_TOK_DOLLAR)) )
        {
            node->a = d_internal_postfix(_p);

            // abandon the parse when the target is not assignable
            if (!d_internal_is_lvalue(node->a))
            {
                d_internal_error(_p,
                                 "getline requires a variable or field");
                d_internal_node_free(node);

                return NULL;
            }
        }

        // the operators that bind tighter than the pipe go on from it
        left = d_internal_multiplicative_after(_p,
                                               node);
        left = d_internal_additive_after(_p,
                                         left);
        left = d_internal_concat_after(_p,
                                       left);

        // abandon the parse when an operand of theirs failed
        if (!left)
        {
            return NULL;
        }
    }

    return left;
}

/**
 * @brief Parses one comparison.
 *
 * @note The relational operators do not associate in awk, so at most one is
 *       read here and `a < b < c` is rejected rather than being read as a
 *       comparison against a truth value.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_relational(
    struct dj_internal_parser* _p
)
{
    struct dj_awk_node* left = d_internal_getline_pipe(_p);

    // abandon the parse when the first operand failed
    if (!left)
    {
        return NULL;
    }

    const enum dj_awk_token_kind kind          = _p->token.kind;
    const bool                   is_relational =
        ( (kind == D_AWK_TOK_LT)  ||
          (kind == D_AWK_TOK_LE)  ||
          (kind == D_AWK_TOK_NE)  ||
          (kind == D_AWK_TOK_EQ)  ||
          (kind == D_AWK_TOK_GE)  ||
          ( (kind == D_AWK_TOK_GT) &&
            (!_p->no_gt) ) );

    // a single comparison is read, and no more
    if ( (_p->at_end) ||
         (!is_relational) )
    {
        return left;
    }

    struct dj_awk_node* node = d_internal_node(_p,
                                               D_AWK_N_BINARY);

    // abandon the parse when the node could not be held
    if (!node)
    {
        d_internal_node_free(left);

        return NULL;
    }

    node->op = kind;
    node->a  = left;
    d_internal_advance(_p);
    node->b = d_internal_getline_pipe(_p);

    // abandon the parse when the operand failed
    if (!node->b)
    {
        d_internal_node_free(node);

        return NULL;
    }

    return node;
}

/**
 * @brief Parses the regular-expression matching operators.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_match(
    struct dj_internal_parser* _p
)
{
    struct dj_awk_node* left = d_internal_relational(_p);

    // abandon the parse when the subject failed
    if (!left)
    {
        return NULL;
    }

    while ( (d_internal_check(_p,
                              D_AWK_TOK_MATCH)) ||
            (d_internal_check(_p,
                              D_AWK_TOK_NOMATCH)) )
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_MATCH);

        // abandon the parse when the node could not be held
        if (!node)
        {
            d_internal_node_free(left);

            return NULL;
        }

        node->op = _p->token.kind;
        node->a  = left;
        d_internal_advance(_p);
        node->b = d_internal_relational(_p);

        // abandon the parse when the pattern failed
        if (!node->b)
        {
            d_internal_node_free(node);

            return NULL;
        }

        left = node;
    }

    return left;
}

/**
 * @brief Parses the membership operator.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_in(
    struct dj_internal_parser* _p
)
{
    struct dj_awk_node* left = d_internal_match(_p);

    // abandon the parse when the subscript failed
    if (!left)
    {
        return NULL;
    }

    while (d_internal_accept(_p,
                             D_AWK_TOK_IN))
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_IN);

        // abandon the parse when the node could not be held
        if ( (!node) ||
             (!d_internal_push(_p,
                               node,
                               left)) )
        {
            d_internal_node_free(node);
            d_internal_node_free(left);

            return NULL;
        }

        node->b = d_internal_node(_p,
                                  D_AWK_N_VAR);

        // abandon the parse when the array name failed
        if ( (!node->b) ||
             (!d_internal_set_text(_p,
                                   node->b)) )
        {
            d_internal_node_free(node);

            return NULL;
        }

        // the right operand of `in` must be a name
        if (!d_internal_expect(_p,
                               D_AWK_TOK_NAME))
        {
            d_internal_node_free(node);

            return NULL;
        }

        left = node;
    }

    return left;
}

/**
 * @brief Parses logical conjunction.
 *
 * @param[in] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_and(
    struct dj_internal_parser* _p
)
{
    static const enum dj_awk_token_kind kinds[] = { D_AWK_TOK_AND };

    return d_internal_binary_left(_p,
                                  d_internal_in(_p),
                                  d_internal_in,
                                  kinds,
                                  1u);
}

/**
 * @brief Parses logical disjunction.
 *
 * @param[in] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_or(
    struct dj_internal_parser* _p
)
{
    static const enum dj_awk_token_kind kinds[] = { D_AWK_TOK_OR };

    return d_internal_binary_left(_p,
                                  d_internal_and(_p),
                                  d_internal_and,
                                  kinds,
                                  1u);
}

/**
 * @brief Parses the conditional operator, which associates to the right.
 *
 * @param[in] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_ternary(
    struct dj_internal_parser* _p
)
{
    // a level that the stack has no room for ends the parse
    if (d_internal_too_deep(_p))
    {
        return NULL;
    }

    struct dj_awk_node* condition = d_internal_or(_p);

    // abandon the parse when the condition failed
    if (!condition)
    {
        return NULL;
    }

    // a question mark makes it conditional, and the arms recurse
    if (!d_internal_accept(_p,
                           D_AWK_TOK_QUESTION))
    {
        return condition;
    }

    struct dj_awk_node* node = d_internal_node(_p,
                                               D_AWK_N_TERNARY);

    // abandon the parse when the node could not be held
    if (!node)
    {
        d_internal_node_free(condition);

        return NULL;
    }

    node->a = condition;
    node->b = d_internal_ternary(_p);

    // abandon the parse when the first arm failed or the colon is missing
    if ( (!node->b) ||
         (!d_internal_expect(_p,
                             D_AWK_TOK_COLON)) )
    {
        d_internal_node_free(node);

        return NULL;
    }

    node->c = d_internal_ternary(_p);

    // abandon the parse when the second arm failed
    if (!node->c)
    {
        d_internal_node_free(node);

        return NULL;
    }

    return node;
}

/**
 * @brief Parses an expression, assignment included.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_expr(
    struct dj_internal_parser* _p
)
{
    // a level that the stack has no room for ends the parse
    if (d_internal_too_deep(_p))
    {
        return NULL;
    }

    struct dj_awk_node* left = d_internal_ternary(_p);

    // abandon the parse when the left side failed
    if (!left)
    {
        return NULL;
    }

    const enum dj_awk_token_kind kind      = _p->token.kind;
    const bool                   is_assign =
        ( (kind == D_AWK_TOK_ASSIGN)      ||
          (kind == D_AWK_TOK_ADD_ASSIGN)  ||
          (kind == D_AWK_TOK_SUB_ASSIGN)  ||
          (kind == D_AWK_TOK_MUL_ASSIGN)  ||
          (kind == D_AWK_TOK_DIV_ASSIGN)  ||
          (kind == D_AWK_TOK_MOD_ASSIGN)  ||
          (kind == D_AWK_TOK_POW_ASSIGN) );

    // an assignment is recognised only when the left side accepts one
    if ( (_p->at_end) ||
         (!is_assign) )
    {
        return left;
    }

    // the target of an assignment must be assignable
    if (!d_internal_is_lvalue(left))
    {
        d_internal_error(_p,
                         "assignment requires a variable or field");
        d_internal_node_free(left);

        return NULL;
    }

    struct dj_awk_node* node = d_internal_node(_p,
                                               D_AWK_N_ASSIGN);

    // abandon the parse when the node could not be held
    if (!node)
    {
        d_internal_node_free(left);

        return NULL;
    }

    node->op = kind;
    node->a  = left;
    d_internal_advance(_p);
    node->b = d_internal_expr(_p);

    // abandon the parse when the value failed
    if (!node->b)
    {
        d_internal_node_free(node);

        return NULL;
    }

    return node;
}


//==============================================================================
// 4.  STATEMENTS
//==============================================================================

/**
 * @brief Parses the body of a control structure, skipping leading newlines.
 *
 * @note Only newlines are skipped.  POSIX's grammar has `newline_opt` before
 *       the body, and a `;` there is the body: the empty statement.  Skipping
 *       it as a terminator made `while (x) ;` take the statement after it as
 *       the loop body.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_simple_or_block(
    struct dj_internal_parser* _p
)
{
    // a body may start on a later line, but a semicolon is a body itself
    while (d_internal_check(_p,
                            D_AWK_TOK_NEWLINE))
    {
        d_internal_advance(_p);
    }

    return d_internal_statement(_p);
}

/**
 * @brief Parses a print or printf statement.
 *
 * @param[in,out] _p          the parser.
 * @param[in]     _is_printf  true for printf, false for print.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_print(
    struct dj_internal_parser* _p,
    bool                       _is_printf
)
{
    struct dj_awk_node* node = d_internal_node(_p,
                                               _is_printf ? D_AWK_N_PRINTF
                                                          : D_AWK_N_PRINT);

    // abandon the parse when the node could not be held
    if (!node)
    {
        return NULL;
    }

    d_internal_advance(_p);

    const bool saved = _p->no_gt;

    _p->no_gt = true;

    // an argument list is optional for print and required for printf
    if ( (!_p->at_end)                          &&
         (_p->token.kind != D_AWK_TOK_NEWLINE)  &&
         (_p->token.kind != D_AWK_TOK_SEMI)     &&
         (_p->token.kind != D_AWK_TOK_RBRACE)   &&
         (_p->token.kind != D_AWK_TOK_GT)       &&
         (_p->token.kind != D_AWK_TOK_APPEND)   &&
         (_p->token.kind != D_AWK_TOK_PIPE) )
    {
        do
        {
            // abandon the parse when an argument failed
            if (!d_internal_push(_p,
                                 node,
                                 d_internal_expr(_p)))
            {
                _p->no_gt = saved;
                d_internal_node_free(node);

                return NULL;
            }
        }
        while (d_internal_accept(_p,
                                 D_AWK_TOK_COMMA));
    }

    // a redirection target is parsed but not yet executable
    if ( (d_internal_check(_p,
                           D_AWK_TOK_GT))      ||
         (d_internal_check(_p,
                           D_AWK_TOK_APPEND))  ||
         (d_internal_check(_p,
                           D_AWK_TOK_PIPE)) )
    {
        node->op = _p->token.kind;
        d_internal_advance(_p);
        node->b = d_internal_expr(_p);

        // abandon the parse when the target failed
        if (!node->b)
        {
            _p->no_gt = saved;
            d_internal_node_free(node);

            return NULL;
        }
    }

    _p->no_gt = saved;

    // `print (a, b)` parses as one parenthesised list; flatten it so the
    // arguments are the list's elements rather than the list itself
    if ( (node->count == 1u) &&
         (node->list[0]->kind == D_AWK_N_GROUPLIST) )
    {
        struct dj_awk_node* const group = node->list[0];

        free(node->list);
        node->list     = group->list;
        node->count    = group->count;
        node->capacity = group->capacity;

        group->list  = NULL;
        group->count = 0;
        d_internal_node_free(group);
    }

    return node;
}

/**
 * @brief Parses one statement.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 *
 * Long as every kind of statement awk has is parsed here, a few lines each.
 */
static
struct dj_awk_node*
d_internal_statement_body(
    struct dj_internal_parser* _p
)
{
    // a brace opens a nested block
    if (d_internal_check(_p,
                         D_AWK_TOK_LBRACE))
    {
        return d_internal_block(_p);
    }

    // an empty statement is a bare terminator
    if ( (d_internal_check(_p,
                           D_AWK_TOK_SEMI)) ||
         (d_internal_check(_p,
                           D_AWK_TOK_NEWLINE)) )
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_BLOCK);

        d_internal_advance(_p);

        return node;
    }

    if (d_internal_check(_p,
                         D_AWK_TOK_PRINT))
    {
        return d_internal_print(_p,
                                false);
    }

    if (d_internal_check(_p,
                         D_AWK_TOK_PRINTF))
    {
        return d_internal_print(_p,
                                true);
    }

    // if, with an optional else arm
    if (d_internal_accept(_p,
                          D_AWK_TOK_IF))
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_IF);

        // abandon the parse when the node could not be held
        if ( (!node) ||
             (!d_internal_expect(_p,
                                 D_AWK_TOK_LPAREN)) )
        {
            d_internal_node_free(node);

            return NULL;
        }

        node->a = d_internal_expr(_p);

        // abandon the parse when the condition failed or is not closed
        if ( (!node->a) ||
             (!d_internal_expect(_p,
                                 D_AWK_TOK_RPAREN)) )
        {
            d_internal_node_free(node);

            return NULL;
        }

        node->b = d_internal_simple_or_block(_p);

        // abandon the parse when the consequent failed
        if (!node->b)
        {
            d_internal_node_free(node);

            return NULL;
        }

        const size_t mark = _p->token.line;

        (void)mark;
        d_internal_skip_terminators(_p);

        // an else arm is optional and may follow any number of terminators
        if (d_internal_accept(_p,
                              D_AWK_TOK_ELSE))
        {
            node->c = d_internal_simple_or_block(_p);

            // abandon the parse when the alternative failed
            if (!node->c)
            {
                d_internal_node_free(node);

                return NULL;
            }
        }

        return node;
    }

    // while
    if (d_internal_accept(_p,
                          D_AWK_TOK_WHILE))
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_WHILE);

        // abandon the parse when the node could not be held
        if ( (!node) ||
             (!d_internal_expect(_p,
                                 D_AWK_TOK_LPAREN)) )
        {
            d_internal_node_free(node);

            return NULL;
        }

        node->a = d_internal_expr(_p);

        // abandon the parse when the condition failed or is not closed
        if ( (!node->a) ||
             (!d_internal_expect(_p,
                                 D_AWK_TOK_RPAREN)) )
        {
            d_internal_node_free(node);

            return NULL;
        }

        node->b = d_internal_simple_or_block(_p);

        // abandon the parse when the body failed
        if (!node->b)
        {
            d_internal_node_free(node);

            return NULL;
        }

        return node;
    }

    // do ... while
    if (d_internal_accept(_p,
                          D_AWK_TOK_DO))
    {
        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_DO);

        // abandon the parse when the node could not be held
        if (!node)
        {
            return NULL;
        }

        node->a = d_internal_simple_or_block(_p);

        // abandon the parse when the body failed
        if (!node->a)
        {
            d_internal_node_free(node);

            return NULL;
        }

        d_internal_skip_terminators(_p);

        // abandon the parse when the trailing condition is malformed
        if ( (!d_internal_expect(_p,
                                 D_AWK_TOK_WHILE)) ||
             (!d_internal_expect(_p,
                                 D_AWK_TOK_LPAREN)) )
        {
            d_internal_node_free(node);

            return NULL;
        }

        node->b = d_internal_expr(_p);

        // abandon the parse when the condition failed or is not closed
        if ( (!node->b) ||
             (!d_internal_expect(_p,
                                 D_AWK_TOK_RPAREN)) )
        {
            d_internal_node_free(node);

            return NULL;
        }

        return node;
    }

    // for, in both its three-clause and its membership forms
    if (d_internal_accept(_p,
                          D_AWK_TOK_FOR))
    {
        // abandon the parse when the header does not open
        if (!d_internal_expect(_p,
                               D_AWK_TOK_LPAREN))
        {
            return NULL;
        }

        // the membership form needs two tokens of lookahead to recognise,
        // since `for (i` may still turn out to be the three-clause form
        if ( (d_internal_check(_p,
                               D_AWK_TOK_NAME)) &&
             (d_internal_peek_kind(_p) == D_AWK_TOK_IN) )
        {
            struct dj_awk_node* name = d_internal_node(_p,
                                                       D_AWK_N_VAR);

            // abandon the parse when the node could not be held
            if ( (!name) ||
                 (!d_internal_set_text(_p,
                                       name)) )
            {
                d_internal_node_free(name);

                return NULL;
            }

            d_internal_advance(_p);

            // the membership form is taken only when `in` actually follows
            if (d_internal_accept(_p,
                                  D_AWK_TOK_IN))
            {
                struct dj_awk_node* node = d_internal_node(_p,
                                                           D_AWK_N_FORIN);

                // abandon the parse when the node could not be held
                if (!node)
                {
                    d_internal_node_free(name);

                    return NULL;
                }

                node->a = name;
                node->b = d_internal_node(_p,
                                          D_AWK_N_VAR);

                // abandon the parse when the array name failed
                if ( (!node->b) ||
                     (!d_internal_set_text(_p,
                                           node->b)) )
                {
                    d_internal_node_free(node);

                    return NULL;
                }

                // abandon the parse when the header is malformed
                if ( (!d_internal_expect(_p,
                                         D_AWK_TOK_NAME)) ||
                     (!d_internal_expect(_p,
                                         D_AWK_TOK_RPAREN)) )
                {
                    d_internal_node_free(node);

                    return NULL;
                }

                node->d = d_internal_simple_or_block(_p);

                // abandon the parse when the body failed
                if (!node->d)
                {
                    d_internal_node_free(node);

                    return NULL;
                }

                return node;
            }

            d_internal_error(_p,
                             "expected `in` after the loop variable");
            d_internal_node_free(name);

            return NULL;
        }

        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_FOR);

        // abandon the parse when the node could not be held
        if (!node)
        {
            return NULL;
        }

        // each of the three clauses is optional
        if (!d_internal_check(_p,
                              D_AWK_TOK_SEMI))
        {
            node->a = d_internal_expr(_p);

            // abandon the parse when the initialiser failed
            if (!node->a)
            {
                d_internal_node_free(node);

                return NULL;
            }
        }

        // abandon the parse when the first separator is missing
        if (!d_internal_expect(_p,
                               D_AWK_TOK_SEMI))
        {
            d_internal_node_free(node);

            return NULL;
        }

        if (!d_internal_check(_p,
                              D_AWK_TOK_SEMI))
        {
            node->b = d_internal_expr(_p);

            // abandon the parse when the condition failed
            if (!node->b)
            {
                d_internal_node_free(node);

                return NULL;
            }
        }

        // abandon the parse when the second separator is missing
        if (!d_internal_expect(_p,
                               D_AWK_TOK_SEMI))
        {
            d_internal_node_free(node);

            return NULL;
        }

        if (!d_internal_check(_p,
                              D_AWK_TOK_RPAREN))
        {
            node->c = d_internal_expr(_p);

            // abandon the parse when the step failed
            if (!node->c)
            {
                d_internal_node_free(node);

                return NULL;
            }
        }

        // abandon the parse when the header is not closed
        if (!d_internal_expect(_p,
                               D_AWK_TOK_RPAREN))
        {
            d_internal_node_free(node);

            return NULL;
        }

        node->d = d_internal_simple_or_block(_p);

        // abandon the parse when the body failed
        if (!node->d)
        {
            d_internal_node_free(node);

            return NULL;
        }

        return node;
    }

    // the jump statements, three of which take an optional expression
    if ( (d_internal_check(_p,
                           D_AWK_TOK_NEXT))      ||
         (d_internal_check(_p,
                           D_AWK_TOK_NEXTFILE))  ||
         (d_internal_check(_p,
                           D_AWK_TOK_BREAK))     ||
         (d_internal_check(_p,
                           D_AWK_TOK_CONTINUE))  ||
         (d_internal_check(_p,
                           D_AWK_TOK_EXIT))      ||
         (d_internal_check(_p,
                           D_AWK_TOK_RETURN)) )
    {
        enum dj_awk_node_kind kind = D_AWK_N_NEXT;

        switch (_p->token.kind)
        {
            case D_AWK_TOK_NEXTFILE: kind = D_AWK_N_NEXTFILE; break;
            case D_AWK_TOK_BREAK:    kind = D_AWK_N_BREAK;    break;
            case D_AWK_TOK_CONTINUE: kind = D_AWK_N_CONTINUE; break;
            case D_AWK_TOK_EXIT:     kind = D_AWK_N_EXIT;     break;
            case D_AWK_TOK_RETURN:   kind = D_AWK_N_RETURN;   break;
            default:                 kind = D_AWK_N_NEXT;     break;
        }

        struct dj_awk_node* node = d_internal_node(_p,
                                                   kind);

        // abandon the parse when the node could not be held
        if (!node)
        {
            return NULL;
        }

        d_internal_advance(_p);

        // exit and return take an optional value, which a sign may begin
        // though no operand of a concatenation may
        if ( ( (kind == D_AWK_N_EXIT) ||
               (kind == D_AWK_N_RETURN) )  &&
             (!_p->at_end)                 &&
             ( (d_internal_starts_expr(_p->token.kind))  ||
               (_p->token.kind == D_AWK_TOK_PLUS)        ||
               (_p->token.kind == D_AWK_TOK_MINUS) ) )
        {
            node->a = d_internal_expr(_p);

            // abandon the parse when the value failed
            if (!node->a)
            {
                d_internal_node_free(node);

                return NULL;
            }
        }

        return node;
    }

    // delete, of one element or of a whole array
    if (d_internal_accept(_p,
                          D_AWK_TOK_DELETE))
    {
        struct dj_awk_node* name = d_internal_node(_p,
                                                   D_AWK_N_VAR);

        // abandon the parse when the node could not be held
        if ( (!name) ||
             (!d_internal_set_text(_p,
                                   name)) )
        {
            d_internal_node_free(name);

            return NULL;
        }

        // abandon the parse when no array name follows
        if (!d_internal_expect(_p,
                               D_AWK_TOK_NAME))
        {
            d_internal_node_free(name);

            return NULL;
        }

        // a subscript makes it an element deletion rather than a clear
        if (d_internal_accept(_p,
                              D_AWK_TOK_LBRACKET))
        {
            struct dj_awk_node* node = d_internal_node(_p,
                                                       D_AWK_N_DELETE);

            // abandon the parse when the node could not be held
            if (!node)
            {
                d_internal_node_free(name);

                return NULL;
            }

            node->a = name;

            do
            {
                // abandon the parse when a subscript part failed
                if (!d_internal_push(_p,
                                     node,
                                     d_internal_expr(_p)))
                {
                    d_internal_node_free(node);

                    return NULL;
                }
            }
            while (d_internal_accept(_p,
                                     D_AWK_TOK_COMMA));

            // abandon the parse when the subscript is not closed
            if (!d_internal_expect(_p,
                                   D_AWK_TOK_RBRACKET))
            {
                d_internal_node_free(node);

                return NULL;
            }

            return node;
        }

        struct dj_awk_node* node = d_internal_node(_p,
                                                   D_AWK_N_DELETE_ALL);

        // abandon the parse when the node could not be held
        if (!node)
        {
            d_internal_node_free(name);

            return NULL;
        }

        // made at the terminator after the name, it is placed on the name;
        // its line stays the one diagnostics have always given
        node->a      = name;
        node->column = name->column;
        node->start  = name->start;
        node->end    = name->end;

        return node;
    }

    struct dj_awk_node* node = d_internal_node(_p,
                                               D_AWK_N_EXPR_STMT);

    // abandon the parse when the node could not be held
    if (!node)
    {
        return NULL;
    }

    node->a = d_internal_expr(_p);

    // abandon the parse when the expression failed
    if (!node->a)
    {
        d_internal_node_free(node);

        return NULL;
    }

    return node;
}

/**
 * @brief Parses one statement, placed: from its keyword, which is read before
 *        its node is made, to its last token - a `)` closing `do`'s condition,
 *        a `]` closing `delete`'s subscript - and never over the terminators an
 *        `if` reads past looking for `else`.
 *
 * @param[in] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_statement(
    struct dj_internal_parser* _p
)
{
    // a level that the stack has no room for ends the parse
    if (d_internal_too_deep(_p))
    {
        return NULL;
    }

    const size_t              start = _p->token_start;
    struct dj_awk_node* const node  = d_internal_statement_body(_p);

    d_internal_place(_p,
                     node,
                     start);

    return node;
}

/**
 * @brief Parses a braced statement list.
 *
 * @param[in,out] _p  the parser.
 * @return The node, or NULL on failure.
 */
static
struct dj_awk_node*
d_internal_block(
    struct dj_internal_parser* _p
)
{
    struct dj_awk_node* node = d_internal_node(_p,
                                               D_AWK_N_BLOCK);

    // abandon the parse when the node could not be held
    if ( (!node) ||
         (!d_internal_expect(_p,
                             D_AWK_TOK_LBRACE)) )
    {
        d_internal_node_free(node);

        return NULL;
    }

    d_internal_skip_terminators(_p);

    // statements accumulate until the closing brace
    while ( (!_p->at_end) &&
            (!d_internal_check(_p,
                               D_AWK_TOK_RBRACE)) )
    {
        // abandon the parse when a statement failed
        if (!d_internal_push(_p,
                             node,
                             d_internal_statement(_p)))
        {
            d_internal_node_free(node);

            return NULL;
        }

        // a statement ends at a newline, a `;` or the brace closing the
        // block, or is one that ended with a brace or a terminator of its
        // own; another may not simply follow it
        if ( (!_p->at_end)                           &&
             (!d_internal_check(_p,
                                D_AWK_TOK_RBRACE))   &&
             (!d_internal_check(_p,
                                D_AWK_TOK_NEWLINE))  &&
             (!d_internal_check(_p,
                                D_AWK_TOK_SEMI))     &&
             (_p->previous != D_AWK_TOK_RBRACE)      &&
             (_p->previous != D_AWK_TOK_NEWLINE)     &&
             (_p->previous != D_AWK_TOK_SEMI) )
        {
            char message[128] = {0};

            (void)snprintf(message,
                           sizeof(message),
                           "expected a newline or ; before %s",
                           d_awk_token_name(_p->token.kind));
            d_internal_error(_p,
                             message);
            d_internal_node_free(node);

            return NULL;
        }

        d_internal_skip_terminators(_p);
    }

    // abandon the parse when the block is not closed
    if (!d_internal_expect(_p,
                           D_AWK_TOK_RBRACE))
    {
        d_internal_node_free(node);

        return NULL;
    }

    return node;
}


//==============================================================================
// 5.  PROGRAM
//==============================================================================

/**
 * @brief Appends a rule to the program.
 *
 * @param[in] _p     the parser.
 * @param[in] _rule  the rule to append.
 * @return true if the rule was appended; false otherwise.
 */
static
bool
d_internal_add_rule(
    struct dj_internal_parser* _p,
    const struct dj_awk_rule*  _rule
)
{
    struct dj_awk_program* program = _p->program;

    // grow the rule vector when it is full
    if (program->rule_count == program->rule_capacity)
    {
        const size_t capacity = (program->rule_capacity == 0)
                              ? 8u
                              : (program->rule_capacity * 2u);

        struct dj_awk_rule* grown = realloc(program->rules,
                                            capacity * sizeof(*grown));

        // report the failure rather than dropping the rule
        if (!grown)
        {
            d_internal_error(_p,
                             "out of memory");

            return false;
        }

        program->rules         = grown;
        program->rule_capacity = capacity;
    }

    program->rules[program->rule_count++] = *_rule;

    return true;
}

/**
 * @brief Parses a function definition.
 *
 * @param[in,out] _p  the parser.
 * @return true if the definition was parsed; false otherwise.
 *
 * Long as a function's name, parameters and body are each parsed and checked in
 * turn.
 */
static
bool
d_internal_function(
    struct dj_internal_parser* _p
)
{
    const size_t line   = _p->token.line;
    const size_t column = _p->token.column;
    const size_t start  = _p->token_start;

    d_internal_advance(_p);  // consume `function`

    // the name may lex as a call when the parenthesis is adjacent
    if ( (!d_internal_check(_p,
                            D_AWK_TOK_NAME)) &&
         (!d_internal_check(_p,
                            D_AWK_TOK_FUNC_NAME)) )
    {
        d_internal_error(_p,
                         "expected a function name");

        return false;
    }

    struct dj_awk_function entry = {0};

    memset(&entry,
           0,
           sizeof(entry));

    entry.name = malloc(_p->token.length + 1u);

    // abandon the parse when the name could not be held
    if (!entry.name)
    {
        d_internal_error(_p,
                         "out of memory");

        return false;
    }

    memcpy(entry.name,
           _p->token.text,
           _p->token.length);
    entry.name[_p->token.length] = '\0';
    d_internal_advance(_p);

    // abandon the parse when the parameter list does not open
    if (!d_internal_expect(_p,
                           D_AWK_TOK_LPAREN))
    {
        free(entry.name);

        return false;
    }

    // an empty parameter list is permitted
    if (!d_internal_check(_p,
                          D_AWK_TOK_RPAREN))
    {
        do
        {
            // a parameter must be a plain name
            if (!d_internal_check(_p,
                                  D_AWK_TOK_NAME))
            {
                d_internal_error(_p,
                                 "expected a parameter name");
                break;
            }

            char** grown = realloc(entry.params,
                                   (entry.param_count + 1u) *
                                   sizeof(*grown));

            // abandon the parse when the list could not grow
            if (!grown)
            {
                d_internal_error(_p,
                                 "out of memory");
                break;
            }

            entry.params = grown;
            entry.params[entry.param_count] = malloc(_p->token.length + 1u);

            // abandon the parse when the name could not be held
            if (!entry.params[entry.param_count])
            {
                d_internal_error(_p,
                                 "out of memory");
                break;
            }

            memcpy(entry.params[entry.param_count],
                   _p->token.text,
                   _p->token.length);
            entry.params[entry.param_count][_p->token.length] = '\0';
            entry.param_count++;

            d_internal_advance(_p);
        }
        while (d_internal_accept(_p,
                                 D_AWK_TOK_COMMA));
    }

    // abandon the parse when the list is not closed
    if ( (_p->failed) ||
         (!d_internal_expect(_p,
                             D_AWK_TOK_RPAREN)) )
    {
        for (size_t at = 0; at < entry.param_count; ++at)
        {
            free(entry.params[at]);
        }

        free(entry.params);
        free(entry.name);

        return false;
    }

    d_internal_skip_terminators(_p);
    entry.body = d_internal_block(_p);

    // abandon the parse when the body failed
    if (!entry.body)
    {
        for (size_t at = 0; at < entry.param_count; ++at)
        {
            free(entry.params[at]);
        }

        free(entry.params);
        free(entry.name);

        return false;
    }

    entry.line   = line;
    entry.column = column;
    entry.start  = start;
    entry.end    = _p->content_end;

    struct dj_awk_program* program = _p->program;

    // grow the function vector when it is full
    if (program->function_count == program->function_capacity)
    {
        const size_t capacity = (program->function_capacity == 0)
                              ? 4u
                              : (program->function_capacity * 2u);

        struct dj_awk_function* grown = realloc(program->functions,
                                                capacity * sizeof(*grown));

        // report the failure rather than dropping the definition
        if (!grown)
        {
            d_internal_error(_p,
                             "out of memory");

            return false;
        }

        program->functions        = grown;
        program->function_capacity = capacity;
    }

    program->functions[program->function_count++] = entry;

    return true;
}

/*
d_awk_parse
  Parses a complete awk program.
  Long as the lines, the items and the widening of each node over what it holds
are each a pass.
*/
struct dj_awk_program*
d_awk_parse(
    const char* _source,
    size_t      _length,
    const char* _origin
)
{
    dj_internal_error[0] = '\0';

    struct dj_internal_parser parser = {0};

    memset(&parser,
           0,
           sizeof(parser));

    parser.stack.budget = D_AWK_STACK_BUDGET_DEFAULT;
    d_internal_stack_begin(&parser.stack);

    parser.origin  = _origin;
    parser.lexer   = d_awk_lexer_new(_source,
                                     _length,
                                     _origin);
    parser.program = calloc(1,
                            sizeof(*parser.program));

    // where each line begins, so the scanner's lines and columns name bytes
    parser.source_length = (_source) ? _length : 0u;
    parser.line_count    = 1u;

    for (size_t at = 0; at < parser.source_length; ++at)
    {
        parser.line_count += (_source[at] == '\n') ? 1u : 0u;
    }

    parser.line_starts = malloc(parser.line_count *
                                sizeof(*parser.line_starts));

    // abandon the parse when any handle could not be held
    if ( (!parser.lexer)    ||
         (!parser.program)  ||
         (!parser.line_starts) )
    {
        d_awk_lexer_free(parser.lexer);
        free(parser.program);
        free(parser.line_starts);
        snprintf(dj_internal_error,
                 sizeof(dj_internal_error),
                 "out of memory");

        return NULL;
    }

    parser.line_starts[0] = 0u;

    for (size_t at = 0, line = 1u; at < parser.source_length; ++at)
    {
        // the line after a LF begins with the byte after it
        if (_source[at] == '\n')
        {
            parser.line_starts[line++] = at + 1u;
        }
    }

    d_internal_advance(&parser);
    d_internal_skip_terminators(&parser);

    // items accumulate until the source is exhausted
    while ( (!parser.at_end) &&
            (!parser.failed) )
    {
        // a function definition is not a rule
        if (d_internal_check(&parser,
                             D_AWK_TOK_FUNCTION))
        {
            (void)d_internal_function(&parser);
            d_internal_skip_terminators(&parser);
            continue;
        }

        struct dj_awk_rule rule = {0};

        memset(&rule,
               0,
               sizeof(rule));
        rule.kind   = D_AWK_RULE_MAIN;
        rule.line   = parser.token.line;
        rule.column = parser.token.column;
        rule.start  = parser.token_start;

        // BEGIN and END take an action and no pattern
        if (d_internal_accept(&parser,
                              D_AWK_TOK_BEGIN))
        {
            rule.kind = D_AWK_RULE_BEGIN;
        }
        else if (d_internal_accept(&parser,
                                   D_AWK_TOK_END))
        {
            rule.kind = D_AWK_RULE_END;
        }
        else if (!d_internal_check(&parser,
                                   D_AWK_TOK_LBRACE))
        {
            rule.pattern = d_internal_expr(&parser);

            // abandon the parse when the pattern failed
            if (!rule.pattern)
            {
                break;
            }

            // a comma makes it a range, whose second pattern ends it
            if (d_internal_accept(&parser,
                                  D_AWK_TOK_COMMA))
            {
                rule.pattern_end = d_internal_expr(&parser);

                // abandon the parse when the second pattern failed
                if (!rule.pattern_end)
                {
                    d_internal_node_free(rule.pattern);
                    break;
                }
            }
        }

        // an action is optional for a main rule and required for the others
        if (d_internal_check(&parser,
                             D_AWK_TOK_LBRACE))
        {
            rule.action = d_internal_block(&parser);

            // abandon the parse when the action failed
            if (!rule.action)
            {
                d_internal_node_free(rule.pattern);
                d_internal_node_free(rule.pattern_end);
                break;
            }
        }
        else if (rule.kind != D_AWK_RULE_MAIN)
        {
            d_internal_error(&parser,
                             "BEGIN and END require an action");
            d_internal_node_free(rule.pattern);
            break;
        }
        else if ( (!parser.at_end)                        &&
                  (!d_internal_check(&parser,
                                     D_AWK_TOK_NEWLINE))  &&
                  (!d_internal_check(&parser,
                                     D_AWK_TOK_SEMI))     &&
                  (!d_internal_check(&parser,
                                     D_AWK_TOK_BEGIN))    &&
                  (!d_internal_check(&parser,
                                     D_AWK_TOK_END))      &&
                  (!d_internal_check(&parser,
                                     D_AWK_TOK_FUNCTION)) )
        {
            // two patterns with nothing between them are one that did not
            // parse; an item that begins with its keyword may follow, as the
            // one true awk lets it
            char message[128] = {0};

            (void)snprintf(message,
                           sizeof(message),
                           "expected {, a newline or ; before %s",
                           d_awk_token_name(parser.token.kind));
            d_internal_error(&parser,
                             message);
            d_internal_node_free(rule.pattern);
            d_internal_node_free(rule.pattern_end);
            break;
        }

        rule.end = parser.content_end;

        // abandon the parse when the rule could not be recorded
        if (!d_internal_add_rule(&parser,
                                 &rule))
        {
            d_internal_node_free(rule.pattern);
            d_internal_node_free(rule.pattern_end);
            d_internal_node_free(rule.action);
            break;
        }

        d_internal_skip_terminators(&parser);
    }

    // each node widened over what is beneath it, now that all of it is read
    for (size_t at = 0; at < parser.program->rule_count; ++at)
    {
        d_internal_widen(&parser,
                         parser.program->rules[at].pattern);
        d_internal_widen(&parser,
                         parser.program->rules[at].pattern_end);
        d_internal_widen(&parser,
                         parser.program->rules[at].action);
    }

    for (size_t at = 0; at < parser.program->function_count; ++at)
    {
        d_internal_widen(&parser,
                         parser.program->functions[at].body);
    }

    const bool failed = parser.failed;

    free(parser.saved_text);
    free(parser.token_text);
    free(parser.line_starts);
    d_awk_lexer_free(parser.lexer);

    // report the failure rather than returning a partial program
    if (failed)
    {
        d_awk_program_free(parser.program);

        return NULL;
    }

    return parser.program;
}

/*
d_awk_program_free
  Releases a parsed program.
*/
void
d_awk_program_free(
    struct dj_awk_program* _program
)
{
    if (_program)
    {
        for (size_t at = 0; at < _program->rule_count; ++at)
        {
            d_internal_node_free(_program->rules[at].pattern);
            d_internal_node_free(_program->rules[at].pattern_end);
            d_internal_node_free(_program->rules[at].action);
        }

        for (size_t at = 0; at < _program->function_count; ++at)
        {
            for (size_t p = 0; p < _program->functions[at].param_count; ++p)
            {
                free(_program->functions[at].params[p]);
            }

            free(_program->functions[at].params);
            free(_program->functions[at].name);
            d_internal_node_free(_program->functions[at].body);
        }

        free(_program->rules);
        free(_program->functions);
        free(_program);
    }

    return;
}

/*
d_awk_parse_error
  Returns the diagnostic from the most recent failed parse on the calling
thread.
*/
const char*
d_awk_parse_error(void)
{
    return (dj_internal_error[0] == '\0') ? NULL : dj_internal_error;
}
