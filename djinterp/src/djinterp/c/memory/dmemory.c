/*******************************************************************************
* djinterp [memory]                                                    dmemory.c
*
* The memory operations of dmemory.h. The plain ones check their pointers and
* call the C library. The bounded ones check as Annex K asks, then copy with the
* platform's memcpy_s where there is one. d_memset_s fills through volatile on
* every platform, since most C libraries, Microsoft's UCRT among them, have no
* memset_s.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/memory/dmemory.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.03
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../inc/djinterp/c/memory/dmemory.h"  // corresponding header
// std
#include <errno.h>   // ERANGE
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy, memset
// djinterp
#include "../../../../inc/djinterp/env/c/env_errno.h"  // EINVAL
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uintptr_t


/*
d_memcpy
  memcpy with its pointers checked first: memcpy's behaviour on a NULL pointer
is undefined even for an amount of 0, so the check comes before the call.
*/
void*
d_memcpy(
    void*       _destination,
    const void* _source,
    size_t      _amount
)
{
    // validate source, destination pointers
    if ( (!_destination) ||
         (!_source) )
    {

        return NULL;
    }

    return memcpy(_destination,
                  _source,
                  _amount);
}

/*
d_memcpy_s
  The checks come in Annex K's order, and each failure that has a destination
of an admissible size clears it, so a caller never reads part of a copy. The
overlap check runs before the platform's memcpy_s is chosen, since MSVC's does
not make it. Where the platform has memcpy_s, the copy is its; elsewhere it is
d_memcpy, which the checks above have made safe.
*/
int
d_memcpy_s(
    void*       _destination,
    size_t      _destination_size,
    const void* _source,
    size_t      _amount
)
{
    // validate the destination pointer
    if (_destination == NULL)
    {

        return EINVAL;
    }

    // reject a size above D_MEMORY_RSIZE_MAX before writing anything, as
    // d_memset_s does: a destination size that large is not one to clear
    if ( (_destination_size > D_MEMORY_RSIZE_MAX) ||
         (_amount > D_MEMORY_RSIZE_MAX) )
    {

        return EINVAL;
    }

    // reject a null source and clear the destination on failure
    if (_source == NULL)
    {
        d_memset(_destination,
                 0,
                 _destination_size);

        return EINVAL;
    }

    // reject an oversized copy and clear the destination on failure
    if (_destination_size < _amount)
    {
        d_memset(_destination,
                 0,
                 _destination_size);

        return ERANGE;
    }

    // reject overlapping regions, which Annex K forbids (K.3.7.1.1) and
    // memcpy leaves undefined; checked before every branch, since MSVC's
    // memcpy_s does not check it
    if ( (_amount > 0)                                             &&
         ((uintptr_t)_destination < (uintptr_t)_source + _amount)  &&
         ((uintptr_t)_source < (uintptr_t)_destination + _amount) )
    {
        d_memset(_destination,
                 0,
                 _destination_size);

        return EINVAL;
    }

    // prefer the platform bounds-checked implementation when available
#if ( defined(_MSC_VER) && (_MSC_VER >= 1400) )
    return memcpy_s(_destination,
                    _destination_size,
                    _source,
                    _amount);

#elif ( defined(__STDC_LIB_EXT1__)       && \
        defined(__STDC_WANT_LIB_EXT1__)  && \
        (__STDC_WANT_LIB_EXT1__ == 1) )
    return memcpy_s(_destination,
                    _destination_size,
                    _source,
                    _amount);

#else
    (void)d_memcpy(_destination,
                   _source,
                   _amount);

    return 0;
#endif
}

/*
d_memdup
  malloc, then d_memcpy; a refused copy frees the allocation again, so a
failure leaks nothing. A copy of no bytes asks for one: malloc may give NULL
for a size of 0, which would read as a failure.
*/
void*
d_memdup(
    const void* _source,
    size_t      _size
)
{

    // validate the source pointer
    if (_source == NULL)
    {

        return NULL;
    }

    void* result = malloc((_size > 0) ? _size : 1);

    // reject allocation failure
    if (result == NULL)
    {

        return NULL;
    }

    // copy through the framework's ordinary memory-copy primitive
    if (d_memcpy(result,
                 _source,
                 _size) == NULL)
    {
        free(result);

        return NULL;
    }

    return result;
}

/*
d_memdup_s
  The size is judged before anything is allocated, against the bound every
bounded function uses (D_MEMORY_RSIZE_MAX), so a negative length converted to
size_t allocates nothing. The copy goes through d_memcpy_s, and a refused copy
frees the allocation.
*/
void*
d_memdup_s(
    const void* _source,
    size_t      _size
)
{

    // validate the source and requested allocation size: D_MEMORY_RSIZE_MAX
    // bounds every bounded function's sizes (dmemory.h, section 1)
    if ( (_source == NULL)  ||
         (_size == 0)       ||
         (_size > D_MEMORY_RSIZE_MAX) )
    {

        return NULL;
    }

    void* destination = malloc(_size);

    // reject allocation failure
    if (destination == NULL)
    {

        return NULL;
    }

    // copy through the framework's bounds-checked memory-copy primitive
    if (d_memcpy_s(destination,
                   _size,
                   _source,
                   _size) != 0)
    {
        free(destination);

        return NULL;
    }

    return destination;
}

/*
d_memset
  memset with its pointer checked first, as d_memcpy checks its own.
*/
void*
d_memset(
    void*  _ptr,
    int    _value,
    size_t _amount
)
{
    // validate the destination pointer
    if (_ptr == NULL)
    {

        return NULL;
    }

    return memset(_ptr,
                  _value,
                  _amount);
}

/*
d_memset_s
  Writes one byte at a time through a volatile pointer: a store through
volatile is an effect the compiler must keep, where a memset of a buffer that
is never read again may be removed as a dead store. When _count exceeds the
destination, the whole destination is filled before ERANGE is returned, as
Annex K asks, so a request that is too large still clears what it can.
*/
int
d_memset_s(
    void*  _destination,
    size_t _destination_size,
    int    _ch,
    size_t _count
)
{
    volatile unsigned char* destination = (volatile unsigned char*)_destination;
    unsigned char           value       = (unsigned char)_ch;
    size_t                  amount      = 0;
    size_t                  index       = 0;

    // validate the destination pointer
    if (_destination == NULL)
    {
        return EINVAL;
    }

    // validate both sizes against the bound, as Annex K does
    if ( (_destination_size > D_MEMORY_RSIZE_MAX) ||
         (_count > D_MEMORY_RSIZE_MAX) )
    {
        return EINVAL;
    }

    amount = (_count < _destination_size)
        ? _count
        : _destination_size;

    // fill the valid portion even when the requested count is too large
    for (index = 0; index < amount; index++)
    {
        destination[index] = value;
    }

    // report a bounds failure after filling the entire valid destination
    return (_count > _destination_size)
        ? ERANGE
        : 0;
}
