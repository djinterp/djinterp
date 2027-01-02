/*******************************************************************************
* djinterp [utility]                                         document_template.c
*
* Skeletons built and rendered, as DDocumentTemplate's are: the same calls,
* hints and bindings, element for element.
*   The C++ makes a new binding function for each scope; here a scope is a
* record on the stack of the render that opened it, pointing at the one
* outside it, and one lookup walks the chain.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/document_template.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/document_template.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // calloc, malloc, realloc, free
#include <string.h>  // memcmp, memcpy, memset, strlen
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL: BINDINGS
//==============================================================================

// dj_internal_doc_env_kind
//   enum: what answers a key: nothing, the caller's bindings, or a scope.
enum dj_internal_doc_env_kind
{
    D_INTERNAL_DOC_ENV_NONE  = 0,
    D_INTERNAL_DOC_ENV_USER  = 1,
    D_INTERNAL_DOC_ENV_SCOPE = 2
};

// dj_internal_doc_env
//   struct: the bindings in force: none; the caller's; or a scope, whose
// item answers `scope.field` and the bindings outside it everything else.
struct dj_internal_doc_env
{
    int32_t                           kind;
    const struct dj_doc_bindings*     user;
    const char*                       scope;
    size_t                            scope_length;
    struct dj_doc_bindings            item;
    const struct dj_internal_doc_env* outer;
};

// dj_internal_doc_run
//   struct: one render: the context, the renderer, two strings for
// interpolated text and a bag for each call's hints, reused throughout.
struct dj_internal_doc_run
{
    const struct dj_doc_template_context* context;
    const struct dj_doc_renderer*         renderer;
    struct dj_string                      first;
    struct dj_string                      second;
    struct dj_doc_attributes              bag;
};

/**
 * @brief Gives a string's bytes, "" for none yet; it cannot fail.
 *
 * @param[in] _text  the string.
 *
 * @return its bytes.
 */
static const char*
d_internal_doc_text(
    const struct dj_string* _text
)
{
    return (_text->text != NULL) ? _text->text : "";
}

/**
 * @brief Answers a key through the bindings in force: a scope's item for
 *        `scope.field`, longer than the prefix, else the bindings outside;
 *        a dj_text_placeholder_fn.
 *
 * @param[in]     _context  the bindings, a struct dj_internal_doc_env.
 * @param[in]     _key      the key.
 * @param[in]     _length   its length.
 * @param[in,out] _out      the string to append to.
 *
 * @return 1, or 0 when a lookup failed.
 */
static int32_t
d_internal_doc_env_lookup(
    void*             _context,
    const char*       _key,
    size_t            _length,
    struct dj_string* _out
)
{
    const struct dj_internal_doc_env* env =
        (const struct dj_internal_doc_env*)_context;
    const size_t prefix = env->scope_length + 1u;

    if (env->kind == (int32_t)D_INTERNAL_DOC_ENV_USER)
    {
        return env->user->lookup(env->user->context,
                                 _key,
                                 _length,
                                 _out);
    }

    if ( (env->kind == (int32_t)D_INTERNAL_DOC_ENV_SCOPE)  &&
         (_length > prefix)                                &&
         (memcmp(_key,
                 env->scope,
                 env->scope_length) == 0)                  &&
         (_key[env->scope_length] == '.') )
    {
        if (env->item.lookup == NULL)
        {
            return 1;
        }

        return env->item.lookup(env->item.context,
                                _key + prefix,
                                _length - prefix,
                                _out);
    }

    if ( (env->kind != (int32_t)D_INTERNAL_DOC_ENV_SCOPE)  ||
         (env->outer == NULL)                              ||
         (env->outer->kind == (int32_t)D_INTERNAL_DOC_ENV_NONE) )
    {
        return 1;
    }

    return d_internal_doc_env_lookup((void*)env->outer,
                                     _key,
                                     _length,
                                     _out);
}

/**
 * @brief Puts text in a string, its placeholders bound; with no bindings,
 *        the text as it stands.
 *
 * @param[in]  _env     the bindings.
 * @param[in]  _source  the placeholder text; NULL is empty.
 * @param[out] _out     the string, emptied first.
 *
 * @return 1, or 0 when memory could not be had or a lookup failed.
 */
static int32_t
d_internal_doc_interpolate(
    const struct dj_internal_doc_env* _env,
    const char*                       _source,
    struct dj_string*                 _out
)
{
    const char* source = (_source != NULL) ? _source : "";

    d_string_clear(_out);

    if (_env->kind == (int32_t)D_INTERNAL_DOC_ENV_NONE)
    {
        return ( (source[0] == '\0') ||
                 (d_string_append_buffer(_out,
                                         source,
                                         strlen(source))) ) ? 1 : 0;
    }

    return d_text_placeholder_render_z(source,
                                       d_internal_doc_env_lookup,
                                       (void*)_env,
                                       _out);
}

/**
 * @brief Answers a key from a bag; a dj_text_placeholder_fn.
 *
 * @param[in]     _context  the bag.
 * @param[in]     _key      the key.
 * @param[in]     _length   its length.
 * @param[in,out] _out      the string to append to.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_bag_lookup(
    void*             _context,
    const char*       _key,
    size_t            _length,
    struct dj_string* _out
)
{
    const struct dj_doc_attributes* bag =
        (const struct dj_doc_attributes*)_context;
    const char* value = NULL;
    size_t      i     = 0u;

    // the key is a span, the bag's keys strings: compare by length first
    for (i = 0u; i < d_doc_attributes_count(bag); ++i)
    {
        if ( (strlen(bag->items[i].key) == _length) &&
             (memcmp(bag->items[i].key,
                     _key,
                     _length) == 0) )
        {
            value = bag->items[i].value;

            break;
        }
    }

    if ( (value == NULL) ||
         (value[0] == '\0') )
    {
        return 1;
    }

    return d_string_append_buffer(_out,
                                  value,
                                  strlen(value)) ? 1 : 0;
}


//==============================================================================
// 2.  INTERNAL: ELEMENTS
//==============================================================================

/**
 * @brief Copies a string, NULL for an empty one.
 *
 * @param[in]  _text  the string, or NULL.
 * @param[out] _copy  the copy, or NULL.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_copy(
    const char* _text,
    char**      _copy
)
{
    size_t length = 0u;

    *_copy = NULL;

    if ( (_text == NULL) ||
         (_text[0] == '\0') )
    {
        return 1;
    }

    length = strlen(_text);
    *_copy = (char*)malloc(length + 1u);

    if (*_copy == NULL)
    {
        return 0;
    }

    memcpy(*_copy,
           _text,
           length + 1u);

    return 1;
}

/**
 * @brief Releases elements, and theirs at every depth; it cannot fail.
 *
 * @param[in,out] _elements  the elements.
 */
static void
d_internal_doc_elements_free(
    struct dj_doc_elements* _elements
)
{
    struct dj_doc_template_element* e = NULL;
    size_t                          i = 0u;

    for (i = 0u; i < _elements->count; ++i)
    {
        e = _elements->items[i];
        d_internal_doc_elements_free(&e->children);
        d_doc_attributes_free(&e->attrs);
        free(e->text);
        free(e->secondary);
        free(e->style);
        free(e->sequence);
        free(e->scope);
        free(e);
    }

    free(_elements->items);
    memset(_elements,
           0,
           sizeof(*_elements));

    return;
}

/**
 * @brief Makes an element of a kind with its defaults, its strings copied,
 *        and appends it; nothing is appended when memory could not be had.
 *
 * @param[in,out] _elements   the elements.
 * @param[in]     _kind       the kind.
 * @param[in]     _text       its text, or NULL.
 * @param[in]     _secondary  its second text, or NULL.
 * @param[in]     _style      its style name, or NULL.
 *
 * @return the element, or NULL when memory could not be had.
 */
static struct dj_doc_template_element*
d_internal_doc_element(
    struct dj_doc_elements* _elements,
    int32_t                 _kind,
    const char*             _text,
    const char*             _secondary,
    const char*             _style
)
{
    struct dj_doc_template_element*  e        = NULL;
    struct dj_doc_template_element** grown    = NULL;
    size_t                           capacity = 0u;

    if (_elements == NULL)
    {
        return NULL;
    }

    e = (struct dj_doc_template_element*)calloc(1u,
                                                sizeof(*e));

    if (e == NULL)
    {
        return NULL;
    }

    e->kind   = _kind;
    e->level  = 1u;
    e->amount = 6.0;
    d_doc_attributes_init(&e->attrs);

    if (_elements->count == _elements->capacity)
    {
        capacity = (_elements->capacity == 0u) ? 8u
                                               : (_elements->capacity * 2u);
        grown    = (struct dj_doc_template_element**)realloc(
            _elements->items,
            capacity * sizeof(*grown));

        if (grown != NULL)
        {
            _elements->items    = grown;
            _elements->capacity = capacity;
        }
    }

    if ( (_elements->count == _elements->capacity)  ||
         (!d_internal_doc_copy(_text,
                               &e->text))           ||
         (!d_internal_doc_copy(_secondary,
                               &e->secondary))      ||
         (!d_internal_doc_copy(_style,
                               &e->style)) )
    {
        free(e->text);
        free(e->secondary);
        d_doc_attributes_free(&e->attrs);
        free(e);

        return NULL;
    }

    _elements->items[_elements->count] = e;
    ++_elements->count;

    return e;
}

/**
 * @brief Gives a repeat or table its sequence and scope, the scope the
 *        sequence's name when none is given.
 *
 * @param[in,out] _elements  the elements it was just added to.
 * @param[in,out] _element   the element, or NULL.
 * @param[in]     _sequence  the sequence's name, or NULL.
 * @param[in]     _scope     the scope, or NULL.
 *
 * @return the element, or NULL when memory could not be had; then the
 *         element is taken back out of the elements.
 */
static struct dj_doc_template_element*
d_internal_doc_sequenced(
    struct dj_doc_elements*         _elements,
    struct dj_doc_template_element* _element,
    const char*                     _sequence,
    const char*                     _scope
)
{
    const char* scope = ( (_scope != NULL) &&
                          (_scope[0] != '\0') ) ? _scope : _sequence;

    if (_element == NULL)
    {
        return NULL;
    }

    if ( (!d_internal_doc_copy(_sequence,
                               &_element->sequence)) ||
         (!d_internal_doc_copy(scope,
                               &_element->scope)) )
    {
        free(_element->sequence);
        d_doc_attributes_free(&_element->attrs);
        free(_element);
        --_elements->count;

        return NULL;
    }

    return _element;
}


//==============================================================================
// 3.  INTERNAL: RENDERING
//==============================================================================

// forward declarations
/**
 * @brief render_elements: each element in order.
 *
 * @param[in,out] _run       the run.
 * @param[in]     _elements  the elements.
 * @param[in]     _env       the bindings in force.
 *
 * @return 1, or 0 when a call failed.
 */
static int32_t
d_internal_doc_render(
    struct dj_internal_doc_run*       _run,
    const struct dj_doc_elements*     _elements,
    const struct dj_internal_doc_env* _env
);

/**
 * @brief Puts in the run's bag an element's hints, then its style name as
 *        `style` when it has one.
 *
 * @param[in,out] _run      the run.
 * @param[in]     _element  the element.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_hints(
    struct dj_internal_doc_run*           _run,
    const struct dj_doc_template_element* _element
)
{
    d_doc_attributes_free(&_run->bag);
    d_doc_attributes_init(&_run->bag);

    if (!d_doc_attributes_merge(&_run->bag,
                                &_element->attrs))
    {
        return 0;
    }

    if (_element->style == NULL)
    {
        return 1;
    }

    return d_doc_attributes_set(&_run->bag,
                                D_DOC_ATTR_STYLE,
                                _element->style) ? 1 : 0;
}

/**
 * @brief Finds the sequence a name names, through the context.
 *
 * @param[in]  _run       the run.
 * @param[in]  _name      the name, or NULL for "".
 * @param[out] _sequence  the sequence.
 *
 * @return 1 when it is found and has items to give, and 0 otherwise.
 */
static int32_t
d_internal_doc_sequence(
    const struct dj_internal_doc_run* _run,
    const char*                       _name,
    struct dj_doc_sequence*           _sequence
)
{
    memset(_sequence,
           0,
           sizeof(*_sequence));

    if ( (_run->context->sequences == NULL) ||
         (!_run->context->sequences(_run->context->sequences_context,
                                    (_name != NULL) ? _name : "",
                                    _sequence)) )
    {
        return 0;
    }

    return (_sequence->at != NULL) ? 1 : 0;
}

/**
 * @brief Opens a scope over an item of a sequence.
 *
 * @param[out] _scope     the scope.
 * @param[in]  _element   the repeat or table, whose scope it is.
 * @param[in]  _sequence  the sequence.
 * @param[in]  _index     the item.
 * @param[in]  _outer     the bindings outside.
 *
 * @return 1, or 0 when the sequence failed to give the item.
 */
static int32_t
d_internal_doc_scope(
    struct dj_internal_doc_env*           _scope,
    const struct dj_doc_template_element* _element,
    const struct dj_doc_sequence*         _sequence,
    size_t                                _index,
    const struct dj_internal_doc_env*     _outer
)
{
    memset(_scope,
           0,
           sizeof(*_scope));
    _scope->kind         = (int32_t)D_INTERNAL_DOC_ENV_SCOPE;
    _scope->scope        = (_element->scope != NULL) ? _element->scope : "";
    _scope->scope_length = strlen(_scope->scope);
    _scope->outer        = _outer;

    return _sequence->at(_sequence->context,
                         _index,
                         &_scope->item);
}

/**
 * @brief A repeat: its children once for each item of its sequence, in the
 *        item's scope; nothing for a sequence not found.
 *
 * @param[in,out] _run      the run.
 * @param[in]     _element  the repeat.
 * @param[in]     _env      the bindings in force.
 *
 * @return 1, or 0 when a call failed.
 */
static int32_t
d_internal_doc_repeat(
    struct dj_internal_doc_run*           _run,
    const struct dj_doc_template_element* _element,
    const struct dj_internal_doc_env*     _env
)
{
    struct dj_doc_sequence     sequence;  // filled before it is read
    struct dj_internal_doc_env scope;     // filled before it is read
    size_t                     i = 0u;

    if (!d_internal_doc_sequence(_run,
                                 _element->sequence,
                                 &sequence))
    {
        return 1;
    }

    for (i = 0u; i < sequence.count; ++i)
    {
        if ( (!d_internal_doc_scope(&scope,
                                    _element,
                                    &sequence,
                                    i,
                                    _env)) ||
             (!d_internal_doc_render(_run,
                                     &_element->children,
                                     &scope)) )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief A table's row: begin_row, a cell per column of its cell text in
 *        the row's scope, end_row.
 *
 * @param[in,out] _run      the run.
 * @param[in]     _element  the table.
 * @param[in]     _row      the row's bindings.
 *
 * @return 1, or 0 when a call failed.
 */
static int32_t
d_internal_doc_table_row(
    struct dj_internal_doc_run*           _run,
    const struct dj_doc_template_element* _element,
    const struct dj_internal_doc_env*     _row
)
{
    const struct dj_doc_template_element* column = NULL;
    size_t                                c      = 0u;

    if (!d_doc_render_begin_row(_run->renderer,
                                NULL))
    {
        return 0;
    }

    for (c = 0u; c < _element->children.count; ++c)
    {
        column = _element->children.items[c];

        if ( (!d_internal_doc_interpolate(_row,
                                          column->secondary,
                                          &_run->first))  ||
             (!d_internal_doc_hints(_run,
                                    column))              ||
             (!d_doc_render_cell(_run->renderer,
                                 d_internal_doc_text(&_run->first),
                                 _run->first.size,
                                 &_run->bag)) )
        {
            return 0;
        }
    }

    return d_doc_render_end_row(_run->renderer);
}

/**
 * @brief A table: begin_table with its own hints, a column per child, a row
 *        per item of its sequence when it has one, end_table.
 *
 * @param[in,out] _run      the run.
 * @param[in]     _element  the table.
 * @param[in]     _env      the bindings in force.
 *
 * @return 1, or 0 when a call failed.
 */
static int32_t
d_internal_doc_table(
    struct dj_internal_doc_run*           _run,
    const struct dj_doc_template_element* _element,
    const struct dj_internal_doc_env*     _env
)
{
    const struct dj_doc_template_element* column = NULL;
    struct dj_doc_sequence                sequence;  // filled before it is read
    struct dj_internal_doc_env            row;       // filled before it is read
    size_t                                c = 0u;
    size_t                                i = 0u;

    if (!d_doc_render_begin_table(_run->renderer,
                                  &_element->attrs))
    {
        return 0;
    }

    for (c = 0u; c < _element->children.count; ++c)
    {
        column = _element->children.items[c];

        if ( (!d_internal_doc_interpolate(_env,
                                          column->text,
                                          &_run->first))  ||
             (!d_internal_doc_hints(_run,
                                    column))              ||
             (!d_doc_render_table_column(_run->renderer,
                                         d_internal_doc_text(&_run->first),
                                         _run->first.size,
                                         &_run->bag)) )
        {
            return 0;
        }
    }

    // a table with no sequence is a header alone
    if ( (_element->sequence != NULL) &&
         (d_internal_doc_sequence(_run,
                                  _element->sequence,
                                  &sequence)) )
    {
        for (i = 0u; i < sequence.count; ++i)
        {
            if ( (!d_internal_doc_scope(&row,
                                        _element,
                                        &sequence,
                                        i,
                                        _env)) ||
                 (!d_internal_doc_table_row(_run,
                                            _element,
                                            &row)) )
            {
                return 0;
            }
        }
    }

    return d_doc_render_end_table(_run->renderer);
}

/**
 * @brief A list: begin_list, an item per child of its text and hints,
 *        end_list.
 *
 * @param[in,out] _run      the run.
 * @param[in]     _element  the list.
 * @param[in]     _env      the bindings in force.
 *
 * @return 1, or 0 when a call failed.
 */
static int32_t
d_internal_doc_list(
    struct dj_internal_doc_run*           _run,
    const struct dj_doc_template_element* _element,
    const struct dj_internal_doc_env*     _env
)
{
    const struct dj_doc_template_element* item = NULL;
    size_t                                k    = 0u;

    if ( (!d_internal_doc_hints(_run,
                                _element)) ||
         (!d_doc_render_begin_list(_run->renderer,
                                   _element->ordered,
                                   &_run->bag)) )
    {
        return 0;
    }

    for (k = 0u; k < _element->children.count; ++k)
    {
        item = _element->children.items[k];

        if ( (!d_internal_doc_interpolate(_env,
                                          item->text,
                                          &_run->first))  ||
             (!d_internal_doc_hints(_run,
                                    item))                ||
             (!d_doc_render_list_item(_run->renderer,
                                      d_internal_doc_text(&_run->first),
                                      _run->first.size,
                                      &_run->bag)) )
        {
            return 0;
        }
    }

    return d_doc_render_end_list(_run->renderer);
}

/**
 * @brief One element of the simple kinds: its text bound, its hints, its
 *        call.
 *
 * @param[in,out] _run      the run.
 * @param[in]     _element  the element.
 * @param[in]     _env      the bindings in force.
 *
 * @return 1, or 0 when a call failed.
 */
static int32_t
d_internal_doc_simple(
    struct dj_internal_doc_run*           _run,
    const struct dj_doc_template_element* _element,
    const struct dj_internal_doc_env*     _env
)
{
    const struct dj_doc_renderer* r = _run->renderer;

    if (!d_internal_doc_hints(_run,
                              _element))
    {
        return 0;
    }

    switch (_element->kind)
    {
        case D_DOC_ELEMENT_HEADING:
            return ( (d_internal_doc_interpolate(_env,
                                                 _element->text,
                                                 &_run->first)) &&
                     (d_doc_render_heading(r,
                                           _element->level,
                                           d_internal_doc_text(&_run->first),
                                           _run->first.size,
                                           &_run->bag)) ) ? 1 : 0;

        case D_DOC_ELEMENT_KEY_VALUE:
            return ( (d_internal_doc_interpolate(_env,
                                                 _element->text,
                                                 &_run->first))   &&
                     (d_internal_doc_interpolate(_env,
                                                 _element->secondary,
                                                 &_run->second))  &&
                     (d_doc_render_key_value(r,
                                             d_internal_doc_text(&_run->first),
                                             _run->first.size,
                                             d_internal_doc_text(&_run->second),
                                             _run->second.size,
                                             &_run->bag)) ) ? 1 : 0;

        case D_DOC_ELEMENT_RULE:
            return d_doc_render_rule(r,
                                     &_run->bag);

        case D_DOC_ELEMENT_SPACE:
            return d_doc_render_vertical_space(r,
                                               _element->amount,
                                               &_run->bag);

        case D_DOC_ELEMENT_PAGE_BREAK:
            return d_doc_render_page_break(r);

        default:
            return ( (d_internal_doc_interpolate(_env,
                                                 _element->text,
                                                 &_run->first)) &&
                     (d_doc_render_paragraph(r,
                                             d_internal_doc_text(&_run->first),
                                             _run->first.size,
                                             &_run->bag)) ) ? 1 : 0;
    }
}

/*
d_internal_doc_render
  Each element in order, under the bindings in force; the first call that
fails ends it.
*/
static int32_t
d_internal_doc_render(
    struct dj_internal_doc_run*       _run,
    const struct dj_doc_elements*     _elements,
    const struct dj_internal_doc_env* _env
)
{
    const struct dj_doc_template_element* e  = NULL;
    size_t                                i  = 0u;
    int32_t                               ok = 1;

    for (i = 0u; i < _elements->count; ++i)
    {
        e = _elements->items[i];

        switch (e->kind)
        {
            case D_DOC_ELEMENT_LIST:
                ok = d_internal_doc_list(_run,
                                         e,
                                         _env);
                break;

            case D_DOC_ELEMENT_TABLE:
                ok = d_internal_doc_table(_run,
                                          e,
                                          _env);
                break;

            case D_DOC_ELEMENT_REPEAT:
                ok = d_internal_doc_repeat(_run,
                                           e,
                                           _env);
                break;

            case D_DOC_ELEMENT_SLOT:
                // a slot not filled is a hole, not a failure
                ok = (_run->context->slots == NULL)
                         ? 1
                         : _run->context->slots(_run->context->slots_context,
                                                (e->text != NULL) ? e->text
                                                                  : "",
                                                _run->renderer);
                break;

            default:
                ok = d_internal_doc_simple(_run,
                                           e,
                                           _env);
                break;
        }

        if (!ok)
        {
            return 0;
        }
    }

    return 1;
}


//==============================================================================
// 4.  BINDINGS
//==============================================================================

/*
d_doc_bindings_over_bag
  map_bindings over a bag.
*/
struct dj_doc_bindings
d_doc_bindings_over_bag(
    const struct dj_doc_attributes* _bag
)
{
    struct dj_doc_bindings bindings;  // filled before it is read

    bindings.lookup  = d_internal_doc_bag_lookup;
    bindings.context = (void*)_bag;

    return bindings;
}


//==============================================================================
// 5.  BUILDING
//==============================================================================

/*
d_doc_template_init
  No elements, an empty frame.
*/
void
d_doc_template_init(
    struct dj_doc_template* _template
)
{
    memset(_template,
           0,
           sizeof(*_template));
    d_doc_attributes_init(&_template->frame);

    return;
}

/*
d_doc_template_free
  The elements at every depth, then the frame.
*/
void
d_doc_template_free(
    struct dj_doc_template* _template
)
{
    if (_template == NULL)
    {
        return;
    }

    d_internal_doc_elements_free(&_template->elements);
    d_doc_attributes_free(&_template->frame);

    return;
}

/*
d_doc_template_elements
  DDocumentTemplate::elements.
*/
struct dj_doc_elements*
d_doc_template_elements(
    struct dj_doc_template* _template
)
{
    return &_template->elements;
}

/*
d_doc_template_frame
  DDocumentTemplate::frame.
*/
struct dj_doc_attributes*
d_doc_template_frame(
    struct dj_doc_template* _template
)
{
    return &_template->frame;
}

/*
d_doc_elements_add
  An element of the kind, with DTemplateElement's defaults.
*/
struct dj_doc_template_element*
d_doc_elements_add(
    struct dj_doc_elements* _elements,
    int32_t                 _kind
)
{
    return d_internal_doc_element(_elements,
                                  _kind,
                                  NULL,
                                  NULL,
                                  NULL);
}

/*
d_doc_elements_add_heading
  tmpl_heading.
*/
struct dj_doc_template_element*
d_doc_elements_add_heading(
    struct dj_doc_elements* _elements,
    size_t                  _level,
    const char*             _text,
    const char*             _style
)
{
    struct dj_doc_template_element* e =
        d_internal_doc_element(_elements,
                               (int32_t)D_DOC_ELEMENT_HEADING,
                               _text,
                               NULL,
                               _style);

    if (e != NULL)
    {
        e->level = _level;
    }

    return e;
}

/*
d_doc_elements_add_paragraph
  tmpl_paragraph.
*/
struct dj_doc_template_element*
d_doc_elements_add_paragraph(
    struct dj_doc_elements* _elements,
    const char*             _text,
    const char*             _style
)
{
    return d_internal_doc_element(_elements,
                                  (int32_t)D_DOC_ELEMENT_PARAGRAPH,
                                  _text,
                                  NULL,
                                  _style);
}

/*
d_doc_elements_add_key_value
  tmpl_key_value.
*/
struct dj_doc_template_element*
d_doc_elements_add_key_value(
    struct dj_doc_elements* _elements,
    const char*             _key,
    const char*             _value,
    const char*             _style
)
{
    return d_internal_doc_element(_elements,
                                  (int32_t)D_DOC_ELEMENT_KEY_VALUE,
                                  _key,
                                  _value,
                                  _style);
}

/*
d_doc_elements_add_rule
  tmpl_rule.
*/
struct dj_doc_template_element*
d_doc_elements_add_rule(
    struct dj_doc_elements* _elements
)
{
    return d_doc_elements_add(_elements,
                              (int32_t)D_DOC_ELEMENT_RULE);
}

/*
d_doc_elements_add_space
  tmpl_space.
*/
struct dj_doc_template_element*
d_doc_elements_add_space(
    struct dj_doc_elements* _elements,
    double                  _amount
)
{
    struct dj_doc_template_element* e =
        d_doc_elements_add(_elements,
                           (int32_t)D_DOC_ELEMENT_SPACE);

    if (e != NULL)
    {
        e->amount = _amount;
    }

    return e;
}

/*
d_doc_elements_add_page_break
  tmpl_page_break.
*/
struct dj_doc_template_element*
d_doc_elements_add_page_break(
    struct dj_doc_elements* _elements
)
{
    return d_doc_elements_add(_elements,
                              (int32_t)D_DOC_ELEMENT_PAGE_BREAK);
}

/*
d_doc_elements_add_list
  tmpl_list, its items added after.
*/
struct dj_doc_template_element*
d_doc_elements_add_list(
    struct dj_doc_elements* _elements,
    int32_t                 _ordered
)
{
    struct dj_doc_template_element* e =
        d_doc_elements_add(_elements,
                           (int32_t)D_DOC_ELEMENT_LIST);

    if (e != NULL)
    {
        e->ordered = _ordered ? 1 : 0;
    }

    return e;
}

/*
d_doc_elements_add_repeat
  tmpl_repeat, its children added after.
*/
struct dj_doc_template_element*
d_doc_elements_add_repeat(
    struct dj_doc_elements* _elements,
    const char*             _sequence,
    const char*             _scope
)
{
    return d_internal_doc_sequenced(
        _elements,
        d_doc_elements_add(_elements,
                           (int32_t)D_DOC_ELEMENT_REPEAT),
        _sequence,
        _scope);
}

/*
d_doc_elements_add_table
  tmpl_table, its columns added after.
*/
struct dj_doc_template_element*
d_doc_elements_add_table(
    struct dj_doc_elements* _elements,
    const char*             _sequence,
    const char*             _scope
)
{
    return d_internal_doc_sequenced(
        _elements,
        d_doc_elements_add(_elements,
                           (int32_t)D_DOC_ELEMENT_TABLE),
        _sequence,
        _scope);
}

/*
d_doc_elements_add_column
  tmpl_column: a paragraph that is not rendered as one.
*/
struct dj_doc_template_element*
d_doc_elements_add_column(
    struct dj_doc_elements* _columns,
    const char*             _header,
    const char*             _cell,
    int32_t                 _align,
    const char*             _style
)
{
    struct dj_doc_template_element* e =
        d_internal_doc_element(_columns,
                               (int32_t)D_DOC_ELEMENT_PARAGRAPH,
                               _header,
                               _cell,
                               _style);

    if ( (e != NULL) &&
         (!d_doc_attributes_set(&e->attrs,
                                D_DOC_ATTR_ALIGN,
                                d_doc_align_to_string(_align))) )
    {
        free(e->text);
        free(e->secondary);
        free(e->style);
        d_doc_attributes_free(&e->attrs);
        free(e);
        --_columns->count;

        return NULL;
    }

    return e;
}

/*
d_doc_elements_add_slot
  tmpl_slot.
*/
struct dj_doc_template_element*
d_doc_elements_add_slot(
    struct dj_doc_elements* _elements,
    const char*             _name
)
{
    return d_internal_doc_element(_elements,
                                  (int32_t)D_DOC_ELEMENT_SLOT,
                                  _name,
                                  NULL,
                                  NULL);
}


//==============================================================================
// 6.  RENDERING
//==============================================================================

/*
d_doc_render_elements
  render_elements, with the context's values as the bindings in force.
*/
int32_t
d_doc_render_elements(
    const struct dj_doc_elements*         _elements,
    const struct dj_doc_template_context* _context,
    const struct dj_doc_renderer*         _renderer
)
{
    struct dj_doc_template_context none;  // filled before it is read
    struct dj_internal_doc_run     run;   // filled before it is read
    struct dj_internal_doc_env     env;   // filled before it is read
    int32_t                        ok = 0;

    if ( (_elements == NULL) ||
         (_renderer == NULL) )
    {
        return 0;
    }

    memset(&none,
           0,
           sizeof(none));
    memset(&run,
           0,
           sizeof(run));
    memset(&env,
           0,
           sizeof(env));
    run.context  = (_context != NULL) ? _context : &none;
    run.renderer = _renderer;
    d_doc_attributes_init(&run.bag);

    if (run.context->values.lookup != NULL)
    {
        env.kind = (int32_t)D_INTERNAL_DOC_ENV_USER;
        env.user = &run.context->values;
    }

    ok = d_internal_doc_render(&run,
                               _elements,
                               &env);

    d_string_free_contents(&run.first);
    d_string_free_contents(&run.second);
    d_doc_attributes_free(&run.bag);

    return ok;
}

/*
d_doc_render_template
  render_template: the frame around the elements.
*/
int32_t
d_doc_render_template(
    const struct dj_doc_template*         _template,
    const struct dj_doc_template_context* _context,
    const struct dj_doc_renderer*         _renderer
)
{
    if ( (_template == NULL) ||
         (_renderer == NULL) )
    {
        return 0;
    }

    return ( (d_doc_render_begin_document(_renderer,
                                          &_template->frame))  &&
             (d_doc_render_elements(&_template->elements,
                                    _context,
                                    _renderer))                &&
             (d_doc_render_end_document(_renderer)) ) ? 1 : 0;
}
