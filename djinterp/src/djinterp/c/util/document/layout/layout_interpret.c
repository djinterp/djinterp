/*******************************************************************************
* djinterp [utility]                                          layout_interpret.c
*
* The passes over a layout tree, as layout_interpret.hpp's: renumber, a
* pre-order walk threading each run of siblings' count; outline, a pre-order
* walk; and emit, which renders as it walks where the C++ builds a deferred
* action and runs it, the same calls in the same order.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/layout/layout_interpret.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.28
*******************************************************************************/

#include "../../../../../../inc/djinterp/c/util/document/layout/layout_interpret.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // calloc, malloc, realloc, free
#include <string.h>  // memcpy, memset, strlen
// djinterp
#include "../../../../../../inc/djinterp/c/dstring.h"  // dj_string
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL: TEXT
//==============================================================================

/**
 * @brief Writes a number in decimal, as the C++'s to_dec does.
 *
 * @param[in]  _number  the number.
 * @param[out] _digits  room for at least 21 characters.
 *
 * @return the digits, NUL-terminated, within `_digits`.
 */
static const char*
d_internal_layout_decimal(
    size_t _number,
    char*  _digits
)
{
    size_t at = 20u;

    _digits[at] = '\0';

    do
    {
        --at;
        _digits[at] = (char)('0' + (int)(_number % 10u));
        _number    /= 10u;
    }
    while (_number > 0u);

    return &_digits[at];
}

/**
 * @brief Copies a string that is never NULL after: NULL copies as empty.
 *
 * @param[in]  _text  the string, or NULL.
 * @param[out] _copy  the copy.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_layout_text_copy(
    const char* _text,
    char**      _copy
)
{
    size_t length = 0u;

    if (_text != NULL)
    {
        length = strlen(_text);
    }

    *_copy = (char*)malloc(length + 1u);

    if (*_copy == NULL)
    {
        return 0;
    }

    if (length > 0u)
    {
        memcpy(*_copy,
               _text,
               length);
    }

    (*_copy)[length] = '\0';

    return 1;
}


//==============================================================================
// 2.  INTERNAL: NUMBERING
//==============================================================================

// forward declarations
/**
 * @brief Numbers one node into a copy: a leaf as it is, a numbered
 *        construct with the next number of its run, and any other construct
 *        passing its run's number and depth to its children.
 *
 * @param[in]     _node       the node read.
 * @param[in]     _prefix     the run's prefix, or "".
 * @param[in]     _depth      the run's depth.
 * @param[in,out] _counter    the run's count.
 * @param[in]     _signature  the signature.
 * @param[out]    _out        the copy.
 *
 * @return 1, or 0 when memory could not be had, in which case the copy is
 *         zeroed.
 */
static int32_t
d_internal_layout_renumber_node(
    const struct dj_layout_node*      _node,
    const char*                       _prefix,
    size_t                            _depth,
    size_t*                           _counter,
    const struct dj_layout_signature* _signature,
    struct dj_layout_node*            _out
);

/**
 * @brief renumber_children: each child numbered into a new child of the
 *        copy, one count running through the run.
 *
 * @param[in]     _nodes      the children read.
 * @param[in]     _prefix     the number the run's numbers extend, or "".
 * @param[in]     _depth      the run's depth.
 * @param[in]     _signature  the signature.
 * @param[in,out] _out        the branch the copies go into.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_layout_renumber_children(
    const struct dj_layout_nodes*     _nodes,
    const char*                       _prefix,
    size_t                            _depth,
    const struct dj_layout_signature* _signature,
    struct dj_layout_node*            _out
)
{
    struct dj_layout_node child   = { 0 };  // filled
    size_t                counter = 0u;
    size_t                i       = 0u;

    for (i = 0u; i < _nodes->count; ++i)
    {
        if (!d_internal_layout_renumber_node(_nodes->items[i],
                                             _prefix,
                                             _depth,
                                             &counter,
                                             _signature,
                                             &child))
        {
            return 0;
        }

        if (d_layout_add_node(_out,
                              &child) == NULL)
        {
            d_layout_node_free(&child);

            return 0;
        }
    }

    return 1;
}

/**
 * @brief Sets a numbered construct's `number`, `level` and `anchor`.
 *
 * @param[in,out] _bag     the construct's copied bag.
 * @param[in]     _number  its number.
 * @param[in]     _depth   its depth.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_layout_number_bag(
    struct dj_doc_attributes* _bag,
    const struct dj_string*   _number,
    size_t                    _depth
)
{
    struct dj_string anchor     = { 0 };  // filled
    char             digits[21] = { 0 };
    int32_t          done       = 0;

    done = d_doc_attributes_set(_bag,
                                "number",
                                _number->text);

    if (done)
    {
        done = d_doc_attributes_set(_bag,
                                    "level",
                                    d_internal_layout_decimal(_depth,
                                                              digits));
    }

    if (done)
    {
        done = d_string_append_buffer(&anchor,
                                      "sec-",
                                      4u) ? 1 : 0;
    }

    if (done)
    {
        done = d_string_append_buffer(&anchor,
                                      _number->text,
                                      _number->size) ? 1 : 0;
    }

    if (done)
    {
        done = d_doc_attributes_set(_bag,
                                    "anchor",
                                    anchor.text);
    }

    d_string_free_contents(&anchor);

    return done;
}

/*
d_internal_layout_renumber_node
  A leaf is copied as it is, a numbered construct takes the next number of its
run, and any other construct hands its run's number and depth down.
*/
static int32_t
d_internal_layout_renumber_node(
    const struct dj_layout_node*      _node,
    const char*                       _prefix,
    size_t                            _depth,
    size_t*                           _counter,
    const struct dj_layout_signature* _signature,
    struct dj_layout_node*            _out
)
{
    const struct dj_layout_descriptor* descriptor = NULL;
    struct dj_string                   number     = { 0 };  // filled
    char                               digits[21] = { 0 };
    const char*                        decimal    = NULL;
    int32_t                            done       = 0;

    if (_node->is_leaf)
    {
        return d_layout_node_copy(_node,
                                  _out);
    }

    if (!d_layout_node_init_branch(_out,
                                   _node->op,
                                   &_node->bag))
    {
        return 0;
    }

    descriptor = d_layout_signature_describe(_signature,
                                             _node->op);

    if ( (descriptor == NULL) ||
         (!descriptor->numbered) )
    {
        done = d_internal_layout_renumber_children(&_node->children,
                                                   _prefix,
                                                   _depth,
                                                   _signature,
                                                   _out);
    }
    else
    {
        ++(*_counter);
        decimal = d_internal_layout_decimal(*_counter,
                                            digits);
        done    = 1;

        if (_prefix[0] != '\0')
        {
            done = d_string_append_buffer(&number,
                                          _prefix,
                                          strlen(_prefix)) ? 1 : 0;

            if (done)
            {
                done = d_string_append_buffer(&number,
                                              ".",
                                              1u) ? 1 : 0;
            }
        }

        if (done)
        {
            done = d_string_append_buffer(&number,
                                          decimal,
                                          strlen(decimal)) ? 1 : 0;
        }

        if (done)
        {
            done = d_internal_layout_number_bag(&_out->bag,
                                                &number,
                                                _depth);
        }

        if (done)
        {
            done = d_internal_layout_renumber_children(&_node->children,
                                                       number.text,
                                                       _depth + 1u,
                                                       _signature,
                                                       _out);
        }

        d_string_free_contents(&number);
    }

    if (!done)
    {
        d_layout_node_free(_out);
    }

    return done;
}


//==============================================================================
// 3.  INTERNAL: THE OUTLINE AND EMITTING
//==============================================================================

/**
 * @brief Appends an outline entry read from a construct's bag.
 *
 * @param[in,out] _outline  the outline.
 * @param[in]     _bag      the construct's bag.
 *
 * @return 1, or 0 when memory could not be had, in which case the outline is
 *         as it was.
 */
static int32_t
d_internal_layout_outline_push(
    struct dj_layout_outline*       _outline,
    const struct dj_doc_attributes* _bag
)
{
    struct dj_layout_outline_entry* grown    = NULL;
    struct dj_layout_outline_entry  entry    = { 0 };  // filled
    size_t                          capacity = 0u;

    if (_outline->count == _outline->capacity)
    {
        capacity = (_outline->capacity == 0u) ? 8u
                                              : (_outline->capacity * 2u);
        grown    = (struct dj_layout_outline_entry*)realloc(
            _outline->entries,
            capacity * sizeof(*grown));

        if (grown == NULL)
        {
            return 0;
        }

        _outline->entries  = grown;
        _outline->capacity = capacity;
    }

    entry.level = d_layout_parse_level(d_doc_attributes_value_or(_bag,
                                                                 "level",
                                                                 ""));

    if ( (!d_internal_layout_text_copy(d_doc_attributes_value_or(_bag,
                                                                 "number",
                                                                 ""),
                                       &entry.number))  ||
         (!d_internal_layout_text_copy(d_doc_attributes_value_or(_bag,
                                                                 "title",
                                                                 ""),
                                       &entry.title))   ||
         (!d_internal_layout_text_copy(d_doc_attributes_value_or(_bag,
                                                                 "anchor",
                                                                 ""),
                                       &entry.anchor)) )
    {
        free(entry.number);
        free(entry.title);
        free(entry.anchor);

        return 0;
    }

    _outline->entries[_outline->count] = entry;
    ++_outline->count;

    return 1;
}

/**
 * @brief The outline fold: a construct's own entry, then its children's.
 *
 * @param[in]     _node       the node.
 * @param[in]     _signature  the signature.
 * @param[in,out] _outline    the outline.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_layout_outline_walk(
    const struct dj_layout_node*      _node,
    const struct dj_layout_signature* _signature,
    struct dj_layout_outline*         _outline
)
{
    const struct dj_layout_descriptor* descriptor = NULL;
    size_t                             i          = 0u;

    if (_node->is_leaf)
    {
        return 1;
    }

    descriptor = d_layout_signature_describe(_signature,
                                             _node->op);

    if ( (descriptor != NULL) &&
         (descriptor->in_outline) )
    {
        if (!d_internal_layout_outline_push(_outline,
                                            &_node->bag))
        {
            return 0;
        }
    }

    for (i = 0u; i < _node->children.count; ++i)
    {
        if (!d_internal_layout_outline_walk(_node->children.items[i],
                                            _signature,
                                            _outline))
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief emit_leaf: a body reference as the resolver renders it, or
 *        `[unresolved: name]`; a metadata reference's value; a literal's
 *        text; the last two as paragraphs with the leaf's hints.
 *
 * @param[in] _node      the leaf.
 * @param[in] _ctx       the context.
 * @param[in] _renderer  the renderer.
 *
 * @return 1, or 0 when memory could not be had, or a call or the resolver
 *         failed.
 */
static int32_t
d_internal_layout_emit_leaf(
    const struct dj_layout_node*       _node,
    const struct dj_layout_render_ctx* _ctx,
    const struct dj_doc_renderer*      _renderer
)
{
    struct dj_string text  = { 0 };  // filled
    const char*      value = NULL;
    int32_t          found = 0;
    int32_t          done  = 0;

    if (_node->atom.kind == D_LAYOUT_ATOM_META_REF)
    {
        value = d_doc_attributes_value_or(_ctx->metadata,
                                          _node->atom.text,
                                          "");

        return d_doc_render_paragraph(_renderer,
                                      value,
                                      strlen(value),
                                      &_node->bag);
    }

    if (_node->atom.kind != D_LAYOUT_ATOM_BODY_REF)
    {
        return d_doc_render_paragraph(_renderer,
                                      _node->atom.text,
                                      strlen(_node->atom.text),
                                      &_node->bag);
    }

    if (_ctx->body != NULL)
    {
        if (!_ctx->body(_ctx->body_context,
                        &_node->atom,
                        _renderer,
                        &found))
        {
            return 0;
        }
    }

    if (found)
    {
        return 1;
    }

    done = ( (d_string_append_buffer(&text,
                                     "[unresolved: ",
                                     13u))                       &&
             (d_string_append_buffer(&text,
                                     _node->atom.text,
                                     strlen(_node->atom.text)))  &&
             (d_string_append_buffer(&text,
                                     "]",
                                     1u)) ) ? 1 : 0;

    if (done)
    {
        done = d_doc_render_paragraph(_renderer,
                                      text.text,
                                      text.size,
                                      &_node->bag);
    }

    d_string_free_contents(&text);

    return done;
}

/**
 * @brief Emits a node: a leaf by d_internal_layout_emit_leaf, a construct by
 *        its lowering, or its children in order when it has none.
 *
 * @param[in] _node       the node.
 * @param[in] _signature  the signature, or NULL.
 * @param[in] _ctx        the context.
 * @param[in] _renderer   the renderer.
 *
 * @return 1, or 0 when anything failed.
 */
static int32_t
d_internal_layout_emit_node(
    const struct dj_layout_node*       _node,
    const struct dj_layout_signature*  _signature,
    const struct dj_layout_render_ctx* _ctx,
    const struct dj_doc_renderer*      _renderer
)
{
    const struct dj_layout_descriptor* descriptor = NULL;
    struct dj_layout_children          children   = { 0 };  // filled

    if (_node->is_leaf)
    {
        return d_internal_layout_emit_leaf(_node,
                                           _ctx,
                                           _renderer);
    }

    descriptor         = d_layout_signature_describe(_signature,
                                                     _node->op);
    children.nodes     = &_node->children;
    children.signature = _signature;
    children.ctx       = _ctx;

    if ( (descriptor != NULL) &&
         (descriptor->lower != NULL) )
    {
        return descriptor->lower(&_node->bag,
                                 &children,
                                 _renderer,
                                 _ctx);
    }

    return d_layout_emit_children(&children,
                                  _renderer);
}


//==============================================================================
// 4.  THE OUTLINE
//==============================================================================

/*
d_layout_outline_free
  Each entry's three strings, then the list.
*/
void
d_layout_outline_free(
    struct dj_layout_outline* _outline
)
{
    size_t i = 0u;

    if (_outline == NULL)
    {
        return;
    }

    for (i = 0u; i < _outline->count; ++i)
    {
        free(_outline->entries[i].number);
        free(_outline->entries[i].title);
        free(_outline->entries[i].anchor);
    }

    free(_outline->entries);
    memset(_outline,
           0,
           sizeof(*_outline));

    return;
}


//==============================================================================
// 5.  THE CONTEXT
//==============================================================================

/*
d_layout_children_count
  The nodes' count.
*/
size_t
d_layout_children_count(
    const struct dj_layout_children* _children
)
{
    if ( (_children == NULL) ||
         (_children->nodes == NULL) )
    {
        return 0u;
    }

    return _children->nodes->count;
}

/*
d_layout_emit_child
  One node, with the handle's signature and context.
*/
int32_t
d_layout_emit_child(
    const struct dj_layout_children* _children,
    size_t                           _index,
    const struct dj_doc_renderer*    _renderer
)
{
    if ( (_children == NULL)       ||
         (_children->ctx == NULL)  ||
         (_renderer == NULL) )
    {
        return 0;
    }

    if (_index >= d_layout_children_count(_children))
    {
        return 0;
    }

    return d_internal_layout_emit_node(_children->nodes->items[_index],
                                       _children->signature,
                                       _children->ctx,
                                       _renderer);
}

/*
d_layout_emit_children
  Each node in order.
*/
int32_t
d_layout_emit_children(
    const struct dj_layout_children* _children,
    const struct dj_doc_renderer*    _renderer
)
{
    size_t count = 0u;
    size_t i     = 0u;

    count = d_layout_children_count(_children);

    for (i = 0u; i < count; ++i)
    {
        if (!d_layout_emit_child(_children,
                                 i,
                                 _renderer))
        {
            return 0;
        }
    }

    return 1;
}


//==============================================================================
// 6.  THE SIGNATURE
//==============================================================================

/*
d_layout_signature_describe
  The first entry for the construct, as operator_signature's describe.
*/
const struct dj_layout_descriptor*
d_layout_signature_describe(
    const struct dj_layout_signature* _signature,
    int32_t                           _op
)
{
    size_t i = 0u;

    if ( (_signature == NULL) ||
         (_signature->entries == NULL) )
    {
        return NULL;
    }

    for (i = 0u; i < _signature->count; ++i)
    {
        if (_signature->entries[i].op == _op)
        {
            return &_signature->entries[i];
        }
    }

    return NULL;
}

/*
d_layout_parse_level
  Leading digits only; 0 reads as 1.
*/
size_t
d_layout_parse_level(
    const char* _token
)
{
    size_t value = 0u;
    size_t i     = 0u;

    if (_token == NULL)
    {
        return 1u;
    }

    while ( (_token[i] >= '0') &&
            (_token[i] <= '9') )
    {
        value = (value * 10u) + (size_t)(_token[i] - '0');
        ++i;
    }

    return (value == 0u) ? 1u : value;
}


//==============================================================================
// 7.  THE PASSES
//==============================================================================

/*
d_layout_renumber
  The root is numbered as the only member of a run at depth 1 with no
prefix, as the C++'s does.
*/
int32_t
d_layout_renumber(
    const struct dj_layout_node*      _doc,
    const struct dj_layout_signature* _signature,
    struct dj_layout_node*            _out
)
{
    size_t counter = 0u;

    if (_out == NULL)
    {
        return 0;
    }

    memset(_out,
           0,
           sizeof(*_out));

    if (_doc == NULL)
    {
        return 0;
    }

    return d_internal_layout_renumber_node(_doc,
                                           "",
                                           1u,
                                           &counter,
                                           _signature,
                                           _out);
}

/*
d_layout_outline
  The walk, into an outline started empty.
*/
int32_t
d_layout_outline(
    const struct dj_layout_node*      _doc,
    const struct dj_layout_signature* _signature,
    struct dj_layout_outline*         _out
)
{
    if (_out == NULL)
    {
        return 0;
    }

    memset(_out,
           0,
           sizeof(*_out));

    if (_doc == NULL)
    {
        return 0;
    }

    if (!d_internal_layout_outline_walk(_doc,
                                        _signature,
                                        _out))
    {
        d_layout_outline_free(_out);

        return 0;
    }

    return 1;
}

/*
d_layout_emit
  A NULL context is an empty one at base level 1.
*/
int32_t
d_layout_emit(
    const struct dj_layout_node*       _doc,
    const struct dj_layout_signature*  _signature,
    const struct dj_layout_render_ctx* _ctx,
    const struct dj_doc_renderer*      _renderer
)
{
    struct dj_layout_render_ctx none = { 0 };  // filled

    if ( (_doc == NULL) ||
         (_renderer == NULL) )
    {
        return 0;
    }

    none.base_level = 1u;

    return d_internal_layout_emit_node(_doc,
                                       _signature,
                                       (_ctx != NULL) ? _ctx
                                                      : &none,
                                       _renderer);
}

/*
d_layout_render_document
  Numbered, outlined, then emitted between the document's ends; nothing is
rendered when the first two fail.
*/
int32_t
d_layout_render_document(
    const struct dj_layout_node*      _doc,
    const struct dj_layout_signature* _signature,
    dj_layout_resolve_fn              _body,
    void*                             _body_context,
    const struct dj_doc_attributes*   _metadata,
    const struct dj_doc_renderer*     _renderer
)
{
    struct dj_layout_node       numbered = { 0 };  // filled
    struct dj_layout_outline    outline  = { 0 };  // filled
    struct dj_layout_render_ctx ctx      = { 0 };  // filled
    struct dj_doc_attributes    frame    = D_DOC_ATTRIBUTES_INIT;
    int32_t                     done     = 0;

    if ( (_doc == NULL) ||
         (_renderer == NULL) )
    {
        return 0;
    }

    done = d_layout_renumber(_doc,
                             _signature,
                             &numbered);

    if (done)
    {
        done = d_layout_outline(&numbered,
                                _signature,
                                &outline);
    }

    ctx.body         = _body;
    ctx.body_context = _body_context;
    ctx.metadata     = _metadata;
    ctx.outline      = &outline;
    ctx.base_level   = 1u;

    if (done)
    {
        done = d_doc_render_begin_document(_renderer,
                                           &frame);
    }

    if (done)
    {
        done = d_layout_emit(&numbered,
                             _signature,
                             &ctx,
                             _renderer);
    }

    if (done)
    {
        done = d_doc_render_end_document(_renderer);
    }

    d_layout_outline_free(&outline);
    d_layout_node_free(&numbered);

    return done;
}
