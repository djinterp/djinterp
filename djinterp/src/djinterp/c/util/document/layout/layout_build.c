/*******************************************************************************
* djinterp [utility]                                              layout_build.c
*
* The cursor's stack, as DLayoutCursor's: each open construct is a branch
* node, the root's at index 0; closing one moves it into the branch below.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/layout/layout_build.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../../inc/djinterp/c/util/document/layout/layout_build.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // realloc, free
#include <string.h>  // memcpy, memset
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL
//==============================================================================

/**
 * @brief Tells whether a cursor can take a call: it is not null, has not
 *        failed and holds its root.
 *
 * @param[in] _cursor  the cursor, or NULL.
 *
 * @return 1 or 0.
 */
static int32_t
d_internal_layout_cursor_ready(
    const struct dj_layout_cursor* _cursor
)
{
    if (_cursor == NULL)
    {
        return 0;
    }

    if (_cursor->failed)
    {
        return 0;
    }

    return (_cursor->depth > 0u) ? 1 : 0;
}

/**
 * @brief Records a call's outcome: a failure fails the cursor.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _done    the call's outcome.
 *
 * @return the outcome.
 */
static int32_t
d_internal_layout_cursor_result(
    struct dj_layout_cursor* _cursor,
    int32_t                  _done
)
{
    if (!_done)
    {
        _cursor->failed = 1;
    }

    return _done;
}

/**
 * @brief Pushes a construct, made as d_layout_node_init_branch makes one.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _op      the construct.
 * @param[in]     _bag     its parameters, or NULL.
 *
 * @return 1, or 0 when memory could not be had, in which case the stack is
 *         as it was.
 */
static int32_t
d_internal_layout_cursor_push(
    struct dj_layout_cursor*        _cursor,
    int32_t                         _op,
    const struct dj_doc_attributes* _bag
)
{
    struct dj_layout_node* grown    = NULL;
    size_t                 capacity = 0u;

    if (_cursor->depth == _cursor->capacity)
    {
        capacity = (_cursor->capacity == 0u) ? 4u
                                             : (_cursor->capacity * 2u);
        grown    = (struct dj_layout_node*)realloc(_cursor->frames,
                                                   capacity * sizeof(*grown));

        if (grown == NULL)
        {
            return 0;
        }

        _cursor->frames   = grown;
        _cursor->capacity = capacity;
    }

    if (!d_layout_node_init_branch(&_cursor->frames[_cursor->depth],
                                   _op,
                                   _bag))
    {
        return 0;
    }

    ++_cursor->depth;

    return 1;
}


//==============================================================================
// 2.  THE CURSOR
//==============================================================================

/*
d_layout_cursor_init
  The root is the first frame.
*/
int32_t
d_layout_cursor_init(
    struct dj_layout_cursor*        _cursor,
    int32_t                         _op,
    const struct dj_doc_attributes* _bag
)
{
    if (_cursor == NULL)
    {
        return 0;
    }

    memset(_cursor,
           0,
           sizeof(*_cursor));

    return d_internal_layout_cursor_result(
        _cursor,
        d_internal_layout_cursor_push(_cursor,
                                      _op,
                                      _bag));
}

/*
d_layout_cursor_free
  Every open frame, then the stack.
*/
void
d_layout_cursor_free(
    struct dj_layout_cursor* _cursor
)
{
    size_t i = 0u;

    if (_cursor == NULL)
    {
        return;
    }

    for (i = 0u; i < _cursor->depth; ++i)
    {
        d_layout_node_free(&_cursor->frames[i]);
    }

    free(_cursor->frames);
    memset(_cursor,
           0,
           sizeof(*_cursor));

    return;
}

/*
d_layout_cursor_open
  A new innermost frame.
*/
int32_t
d_layout_cursor_open(
    struct dj_layout_cursor*        _cursor,
    int32_t                         _op,
    const struct dj_doc_attributes* _bag
)
{
    if (!d_internal_layout_cursor_ready(_cursor))
    {
        return 0;
    }

    return d_internal_layout_cursor_result(
        _cursor,
        d_internal_layout_cursor_push(_cursor,
                                      _op,
                                      _bag));
}

/*
d_layout_cursor_close
  The innermost frame moves into the one below it; d_layout_add_node makes
room before it moves anything, so a failure leaves the stack whole.
*/
int32_t
d_layout_cursor_close(
    struct dj_layout_cursor* _cursor
)
{
    struct dj_layout_node* moved = NULL;

    if (!d_internal_layout_cursor_ready(_cursor))
    {
        return 0;
    }

    if (_cursor->depth <= 1u)
    {
        return 1;
    }

    moved = d_layout_add_node(&_cursor->frames[_cursor->depth - 2u],
                              &_cursor->frames[_cursor->depth - 1u]);

    if (moved == NULL)
    {
        return d_internal_layout_cursor_result(_cursor,
                                               0);
    }

    --_cursor->depth;

    return 1;
}

/*
d_layout_cursor_leaf
  Into the innermost frame.
*/
int32_t
d_layout_cursor_leaf(
    struct dj_layout_cursor*        _cursor,
    int32_t                         _kind,
    const char*                     _text,
    const struct dj_doc_attributes* _bag
)
{
    struct dj_layout_node* leaf = NULL;

    if (!d_internal_layout_cursor_ready(_cursor))
    {
        return 0;
    }

    leaf = d_layout_add_leaf(&_cursor->frames[_cursor->depth - 1u],
                             _kind,
                             _text,
                             _bag);

    return d_internal_layout_cursor_result(_cursor,
                                           (leaf != NULL) ? 1 : 0);
}

/*
d_layout_cursor_child
  Into the innermost frame.
*/
int32_t
d_layout_cursor_child(
    struct dj_layout_cursor* _cursor,
    struct dj_layout_node*   _node
)
{
    struct dj_layout_node* child = NULL;

    if (!d_internal_layout_cursor_ready(_cursor))
    {
        return 0;
    }

    child = d_layout_add_node(&_cursor->frames[_cursor->depth - 1u],
                              _node);

    return d_internal_layout_cursor_result(_cursor,
                                           (child != NULL) ? 1 : 0);
}

/*
d_layout_cursor_build
  Every frame above the root closed, then the root moved out.
*/
int32_t
d_layout_cursor_build(
    struct dj_layout_cursor* _cursor,
    struct dj_layout_node*   _out
)
{
    if (_out == NULL)
    {
        return 0;
    }

    memset(_out,
           0,
           sizeof(*_out));

    if (!d_internal_layout_cursor_ready(_cursor))
    {
        return 0;
    }

    while (_cursor->depth > 1u)
    {
        if (!d_layout_cursor_close(_cursor))
        {
            return 0;
        }
    }

    memcpy(_out,
           &_cursor->frames[0],
           sizeof(*_out));
    memset(&_cursor->frames[0],
           0,
           sizeof(_cursor->frames[0]));
    _cursor->depth = 0u;

    return 1;
}

/*
d_layout_cursor_depth
  The frames open.
*/
size_t
d_layout_cursor_depth(
    const struct dj_layout_cursor* _cursor
)
{
    if (_cursor == NULL)
    {
        return 0u;
    }

    return _cursor->depth;
}

/*
d_layout_cursor_failed
  The flag a failed call set.
*/
int32_t
d_layout_cursor_failed(
    const struct dj_layout_cursor* _cursor
)
{
    if (_cursor == NULL)
    {
        return 1;
    }

    return _cursor->failed;
}
