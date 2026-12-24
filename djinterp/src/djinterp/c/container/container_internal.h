/*******************************************************************************
* djinterp [container]                                      container_internal.h
*
* Private to the containers' sources: how a container is given its own elements.
*   A call that puts elements into a container may be given a pointer to some of
* those it holds already. Growing the storage can move them, and opening a gap
* moves those after it, so the pointer is turned into an offset before either
* and the elements are copied from where they went. std::vector does the same
* for push_back(v[0]).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/container_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_C_CONTAINER_CONTAINER_INTERNAL_H
#define DJINTERP_C_CONTAINER_CONTAINER_INTERNAL_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"        // framework root
#include "../../../../inc/djinterp/c/memory/dmemory.h"  // d_memcpy
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uintptr_t, SIZE_MAX


// D_INTERNAL_CONTAINER_NOT_OWN
//   constant: the offset of a source that is not in the container.
#define D_INTERNAL_CONTAINER_NOT_OWN SIZE_MAX

/**
 * @brief Finds where in a container's storage a source is. To be asked before
 *        the storage is grown.
 *
 * @param[in] _elements  the container's elements; may be NULL.
 * @param[in] _bytes     how many bytes of it are elements.
 * @param[in] _source    the source.
 * @return its offset in bytes, or D_INTERNAL_CONTAINER_NOT_OWN if it is
 *         somewhere else.
 */
static inline
size_t
d_internal_container_own_offset(
    const void* _elements,
    size_t      _bytes,
    const void* _source
)
{
    const uintptr_t elements = (uintptr_t)_elements;
    const uintptr_t source   = (uintptr_t)_source;

    return ( (_elements)           &&
             (source >= elements)  &&
             (source - elements < _bytes) )
           ? (size_t)(source - elements)
           : D_INTERNAL_CONTAINER_NOT_OWN;
}

/**
 * @brief Copies elements into the gap opened for them. The elements after the
 *        gap have been moved along by its size already.
 *
 * @param[in,out] _elements  the container's elements, where they are now.
 * @param[in]     _at        the gap's offset in bytes.
 * @param[in]     _source    the source, if it is not the container's own.
 * @param[in]     _offset    what d_internal_container_own_offset said of it.
 * @param[in]     _size      the gap's size in bytes.
 * @return _elements, or NULL if there was nothing to copy from.
 */
static inline
void*
d_internal_container_put(
    void*       _elements,
    size_t      _at,
    const void* _source,
    size_t      _offset,
    size_t      _size
)
{
    char* const elements = (char*)_elements;
    size_t      before   = 0;

    if (_offset == D_INTERNAL_CONTAINER_NOT_OWN)
    {
        return d_memcpy(elements + _at,
                        _source,
                        _size)
               ? _elements
               : NULL;
    }

    // those of its own from before the gap are where they were
    if (_offset < _at)
    {
        before = (_at - _offset < _size) ? _at - _offset : _size;
        d_memcpy(elements + _at,
                 elements + _offset,
                 before);
    }

    // those from after it have moved along
    if (before < _size)
    {
        d_memcpy(elements + _at + before,
                 elements + _offset + before + _size,
                 _size - before);
    }

    return _elements;
}

/**
 * @brief Stores an element that came through `...` as an int. One of a char's
 *        size or a short's was promoted on the way, and is converted back: the
 *        int's first bytes are its low ones on a little-endian machine only.
 *
 * @param[out] _at     where the element goes.
 * @param[in]  _value  what va_arg gave.
 * @param[in]  _size   the element's size in bytes; at most an int's.
 */
static inline
void
d_internal_container_put_int(
    void*  _at,
    int    _value,
    size_t _size
)
{
    const unsigned char  as_char  = (unsigned char)_value;
    const unsigned short as_short = (unsigned short)_value;
    const void*          source   = &_value;

    if (_size == sizeof(as_char))
    {
        source = &as_char;
    }
    else if (_size == sizeof(as_short))
    {
        source = &as_short;
    }

    d_memcpy(_at,
             source,
             _size);

    return;
}


#endif  // DJINTERP_C_CONTAINER_CONTAINER_INTERNAL_H
