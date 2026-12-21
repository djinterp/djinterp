/*******************************************************************************
* djinterp [utility]                                       document_attributes.c
*
* The document hint bag: a list of owned key and value strings, in the order
* their keys were first set, searched from the front.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/document_attributes.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/util/document/document_attributes.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memcpy, memset, strcmp, strlen
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, SIZE_MAX


//==============================================================================
// 1.  INTERNAL
//==============================================================================

/**
 * @brief Copies a NUL-terminated string into new memory.
 *
 * @param[in] _text  the string.
 *
 * @return the copy, or NULL when memory could not be had.
 */
static char*
d_internal_doc_copy(
    const char* _text
)
{
    const size_t length = strlen(_text);
    char*        copy   = (char*)malloc(length + 1u);

    if (copy != NULL)
    {
        memcpy(copy,
               _text,
               length + 1u);
    }

    return copy;
}

/**
 * @brief Finds a key's place in a bag; it cannot fail.
 *
 * @param[in] _bag  the bag, or NULL.
 * @param[in] _key  the key, or NULL.
 *
 * @return the place, or the bag's count when the key is absent (0 for a
 *         null bag or key).
 */
static size_t
d_internal_doc_index(
    const struct dj_doc_attributes* _bag,
    const char*                     _key
)
{
    size_t i = 0u;

    if ( (_bag == NULL) ||
         (_key == NULL) )
    {
        return 0u;
    }

    for (i = 0u; i < _bag->count; ++i)
    {
        if (strcmp(_bag->items[i].key,
                   _key) == 0)
        {
            return i;
        }
    }

    return _bag->count;
}


//==============================================================================
// 2.  THE BAG
//==============================================================================

/*
d_doc_attributes_init
  An empty bag holds no list.
*/
void
d_doc_attributes_init(
    struct dj_doc_attributes* _bag
)
{
    if (_bag != NULL)
    {
        memset(_bag,
               0,
               sizeof(*_bag));
    }

    return;
}

/*
d_doc_attributes_free
  Each key and value, then the list.
*/
void
d_doc_attributes_free(
    struct dj_doc_attributes* _bag
)
{
    size_t i = 0u;

    if (_bag == NULL)
    {
        return;
    }

    for (i = 0u; i < _bag->count; ++i)
    {
        free(_bag->items[i].key);
        free(_bag->items[i].value);
    }

    free(_bag->items);
    d_doc_attributes_init(_bag);

    return;
}

/*
d_doc_attributes_set
  The value is copied before anything changes, and the list grown before the
key is, so a failure leaves the bag as it was.
*/
int32_t
d_doc_attributes_set(
    struct dj_doc_attributes* _bag,
    const char*               _key,
    const char*               _value
)
{
    struct dj_doc_attribute* grown    = NULL;
    char*                    value    = NULL;
    char*                    key      = NULL;
    size_t                   at       = 0u;
    size_t                   capacity = 0u;

    if ( (_bag == NULL)  ||
         (_key == NULL)  ||
         (_value == NULL) )
    {
        return 0;
    }

    value = d_internal_doc_copy(_value);

    if (value == NULL)
    {
        return 0;
    }

    at = d_internal_doc_index(_bag,
                              _key);

    // a key already set keeps its place
    if (at < _bag->count)
    {
        free(_bag->items[at].value);
        _bag->items[at].value = value;

        return 1;
    }

    if (_bag->count == _bag->capacity)
    {
        capacity = (_bag->capacity == 0u) ? 4u : (_bag->capacity * 2u);
        grown    = (struct dj_doc_attribute*)realloc(
            _bag->items,
            capacity * sizeof(*grown));

        if (grown == NULL)
        {
            free(value);

            return 0;
        }

        _bag->items    = grown;
        _bag->capacity = capacity;
    }

    key = d_internal_doc_copy(_key);

    if (key == NULL)
    {
        free(value);

        return 0;
    }

    _bag->items[_bag->count].key   = key;
    _bag->items[_bag->count].value = value;
    ++_bag->count;

    return 1;
}

/*
d_doc_attributes_merge
  Each hint of the other bag, set in its order.
*/
int32_t
d_doc_attributes_merge(
    struct dj_doc_attributes*       _bag,
    const struct dj_doc_attributes* _other
)
{
    size_t i = 0u;

    if (_bag == NULL)
    {
        return 0;
    }

    if (_other == NULL)
    {
        return 1;
    }

    for (i = 0u; i < _other->count; ++i)
    {
        if (!d_doc_attributes_set(_bag,
                                  _other->items[i].key,
                                  _other->items[i].value))
        {
            return 0;
        }
    }

    return 1;
}

/*
d_doc_attributes_count
  A null bag is empty.
*/
size_t
d_doc_attributes_count(
    const struct dj_doc_attributes* _bag
)
{
    return (_bag == NULL) ? 0u : _bag->count;
}


//==============================================================================
// 3.  READING HINTS
//==============================================================================

/*
d_doc_attributes_find
  The value at the key's place, if it has one.
*/
const char*
d_doc_attributes_find(
    const struct dj_doc_attributes* _bag,
    const char*                     _key
)
{
    const size_t at = d_internal_doc_index(_bag,
                                           _key);

    if ( (_bag == NULL) ||
         (at >= _bag->count) )
    {
        return NULL;
    }

    return _bag->items[at].value;
}

/*
d_doc_attributes_has
  attr_has.
*/
int32_t
d_doc_attributes_has(
    const struct dj_doc_attributes* _bag,
    const char*                     _key
)
{
    return (d_doc_attributes_find(_bag,
                                  _key) != NULL) ? 1 : 0;
}

/*
d_doc_attributes_value_or
  attr_or.
*/
const char*
d_doc_attributes_value_or(
    const struct dj_doc_attributes* _bag,
    const char*                     _key,
    const char*                     _fallback
)
{
    const char* const value = d_doc_attributes_find(_bag,
                                                    _key);

    return (value != NULL) ? value : _fallback;
}

/*
d_doc_attributes_flag
  attr_flag, with "on" read by its first two letters, so "off" is false.
*/
int32_t
d_doc_attributes_flag(
    const struct dj_doc_attributes* _bag,
    const char*                     _key,
    int32_t                         _fallback
)
{
    const char* const value = d_doc_attributes_find(_bag,
                                                    _key);
    char              first = '\0';

    // an absent or empty flag keeps the caller's default
    if ( (value == NULL) ||
         (value[0] == '\0') )
    {
        return _fallback;
    }

    first = value[0];

    if ( (first == 'o') ||
         (first == 'O') )
    {
        return ( (value[1] == 'n') ||
                 (value[1] == 'N') ) ? 1 : 0;
    }

    return ( (first == 't')  ||
             (first == 'T')  ||
             (first == '1')  ||
             (first == 'y')  ||
             (first == 'Y') ) ? 1 : 0;
}

/*
d_doc_attributes_align
  attr_align.
*/
int32_t
d_doc_attributes_align(
    const struct dj_doc_attributes* _bag,
    int32_t                         _fallback
)
{
    const char* const value = d_doc_attributes_find(_bag,
                                                    D_DOC_ATTR_ALIGN);

    if (value == NULL)
    {
        return _fallback;
    }

    return d_doc_align_from_string(value,
                                   _fallback);
}

/*
d_doc_parse_size
  The leading digits, saturating rather than wrapping.
*/
size_t
d_doc_parse_size(
    const char* _token
)
{
    size_t value = 0u;
    size_t digit = 0u;
    size_t i     = 0u;

    if (_token == NULL)
    {
        return 0u;
    }

    while ( (_token[i] >= '0') &&
            (_token[i] <= '9') )
    {
        digit = (size_t)(_token[i] - '0');

        if (value > ((SIZE_MAX - digit) / 10u))
        {
            return SIZE_MAX;
        }

        value = (value * 10u) + digit;
        ++i;
    }

    return value;
}


//==============================================================================
// 4.  ALIGNMENT TOKENS
//==============================================================================

/*
d_doc_align_to_string
  align_to_string.
*/
const char*
d_doc_align_to_string(
    int32_t _align
)
{
    switch (_align)
    {
        case D_TEXT_ALIGN_CENTER:
        {
            return "center";
        }

        case D_TEXT_ALIGN_RIGHT:
        {
            return "right";
        }

        case D_TEXT_ALIGN_JUSTIFY:
        {
            return "justify";
        }

        default:
        {
            return "left";
        }
    }
}

/*
d_doc_align_from_string
  align_from_string: the first letter decides.
*/
int32_t
d_doc_align_from_string(
    const char* _token,
    int32_t     _fallback
)
{
    if ( (_token == NULL) ||
         (_token[0] == '\0') )
    {
        return _fallback;
    }

    switch (_token[0])
    {
        case 'l':
        case 'L':
        {
            return (int32_t)D_TEXT_ALIGN_LEFT;
        }

        case 'c':
        case 'C':
        {
            return (int32_t)D_TEXT_ALIGN_CENTER;
        }

        case 'r':
        case 'R':
        {
            return (int32_t)D_TEXT_ALIGN_RIGHT;
        }

        case 'j':
        case 'J':
        {
            return (int32_t)D_TEXT_ALIGN_JUSTIFY;
        }

        default:
        {
            return _fallback;
        }
    }
}
