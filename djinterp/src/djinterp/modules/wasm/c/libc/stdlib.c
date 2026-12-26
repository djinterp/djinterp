/*******************************************************************************
* djinterp [wasm]                                                       stdlib.c
*
* Memory, number reading, the environment and stopping, for a wasm32 build.
*   The heap is a first-fit list of free blocks, kept in address order so a
* freed block merges with its neighbours. Blocks are 16-aligned with a
* 16-byte header. The heap starts at the linker's __heap_base and grows the
* module's memory by four pages, or by what a block needs, up to
* D_CFG_WASM_HEAP_MAX bytes of memory when the library is built with it set.
* A size no block can hold, or one past that limit, gets NULL and ENOMEM. A
* program that allocates in arenas, which keep their blocks, keeps the list
* short.
*   strtod reads a real exactly (real.c), or through the host where
* D_CFG_WASM_REALS says; the integer readers are here. getenv asks the host,
* and holds a value of any length.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/libc/stdlib.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.25
*******************************************************************************/

#include <stdlib.h>    // corresponding header
#include <ctype.h>     // isdigit, isspace, islower, isupper
#include <errno.h>     // errno, EINVAL, ENOMEM, ERANGE
#include <stddef.h>    // size_t, NULL
#include <stdint.h>    // int32_t, uint32_t
#include "internal.h"  // the host's imports, d_libc_stop


// the most memory, in bytes, the heap may grow the module's memory to; 0
// leaves the engine's own limit. A build sets it with -D.
#ifndef D_CFG_WASM_HEAP_MAX
    #define D_CFG_WASM_HEAP_MAX 0
#endif  // D_CFG_WASM_HEAP_MAX


//==============================================================================
// 1.  MEMORY
//==============================================================================

// D_LIBC_ALIGN
//   constant: the alignment of every block malloc gives.
#define D_LIBC_ALIGN  16u

// D_LIBC_HEADER
//   constant: the bytes before each payload, where its block's size is
// kept, and, while it is free, the next free block.
#define D_LIBC_HEADER 16u

// D_LIBC_PAGE
//   constant: a wasm page, the unit the memory grows by.
#define D_LIBC_PAGE   65536u

// D_LIBC_GROWTH
//   constant: what the heap grows by at the least, so that small blocks do
// not grow the memory a page at a time.
#define D_LIBC_GROWTH (4u * D_LIBC_PAGE)

struct dj_libc_block
{
    size_t                size;  // the whole block, header included
    struct dj_libc_block* next;  // the next free block, by address
};

extern unsigned char __heap_base;

static unsigned char*        g_heap_end = NULL;
static struct dj_libc_block* g_free     = NULL;

/**
 * @brief Rounds a size up to D_LIBC_ALIGN.
 *
 * @param[in] _size  the size in bytes.
 * @return the size, a multiple of D_LIBC_ALIGN.
 */
static
size_t
d_libc_round(
    size_t _size
)
{
    return (_size + (D_LIBC_ALIGN - 1u)) & ~(size_t)(D_LIBC_ALIGN - 1u);
}

/**
 * @brief Puts a block on the free list, in address order, merged with the free
 *        blocks it touches.
 *
 * @param[in,out] _block  the block.
 */
static
void
d_libc_release(
    struct dj_libc_block* _block
)
{
    struct dj_libc_block* prev = NULL;
    struct dj_libc_block* at   = g_free;

    // find its place by address
    while ( (at != NULL) &&
            (at < _block) )
    {
        prev = at;
        at   = at->next;
    }

    _block->next = at;

    if (prev != NULL)
    {
        prev->next = _block;
    }
    else
    {
        g_free = _block;
    }

    // merge with the next block when they touch
    if ( (at != NULL) &&
         ((unsigned char*)_block + _block->size == (unsigned char*)at) )
    {
        _block->size += at->size;
        _block->next  = at->next;
    }

    // and with the previous one
    if ( (prev != NULL) &&
         ((unsigned char*)prev + prev->size == (unsigned char*)_block) )
    {
        prev->size += _block->size;
        prev->next  = _block->next;
    }

    return;
}

/**
 * @brief Adds a free block at the heap's end.
 *
 * @param[in] _need  its size in bytes, a multiple of 16.
 * @return 1 when the block was added; 0 when it was refused.
 *
 * Adds a free block of _need bytes, a multiple of 16, at the heap's end,
 * growing the memory when the block passes it. It refuses (0) a block whose end
 * would pass the top of the address space or D_CFG_WASM_HEAP_MAX, and one the
 * engine will not grow the memory to hold.
 */
static
int
d_libc_grow(
    size_t _need
)
{
    if (g_heap_end == NULL)
    {
        g_heap_end = (unsigned char*)d_libc_round((size_t)&__heap_base);
    }

    const size_t end = (size_t)g_heap_end;

    // past the top of the address space, the block's end would wrap
    if (_need > (size_t)-1 - end)
    {
        return 0;
    }

    const unsigned long long want = (unsigned long long)end + _need;
    const unsigned long long have =
        (unsigned long long)__builtin_wasm_memory_size(0) * D_LIBC_PAGE;

    if ( (D_CFG_WASM_HEAP_MAX != 0) &&
         (want > (unsigned long long)D_CFG_WASM_HEAP_MAX) )
    {
        return 0;
    }

    // grow the memory when the new block passes its end
    if (want > have)
    {
        const size_t pages =
            (size_t)((want - have + D_LIBC_PAGE - 1u) / D_LIBC_PAGE);

        if (__builtin_wasm_memory_grow(0,
                                       pages) == (size_t)-1)
        {
            return 0;
        }
    }

    struct dj_libc_block* block = (struct dj_libc_block*)g_heap_end;

    block->size  = _need;
    g_heap_end  += _need;
    d_libc_release(block);

    return 1;
}

/*
malloc
  As C's malloc.
*/
void*
malloc(
    size_t _size
)
{
    if (_size == 0u)
    {
        _size = 1u;
    }

    // a size whose rounding and header would wrap is one no block can hold
    if (_size > (size_t)-1 - D_LIBC_HEADER - (D_LIBC_ALIGN - 1u))
    {
        errno = ENOMEM;

        return NULL;
    }

    const size_t need = d_libc_round(_size) + D_LIBC_HEADER;

    for (int attempt = 0; attempt < 2; ++attempt)
    {
        struct dj_libc_block* prev = NULL;

        for (struct dj_libc_block* b = g_free; b != NULL; b = b->next)
        {
            if (b->size >= need)
            {
                // split off what is left when it can hold a block
                if (b->size - need >= D_LIBC_HEADER + D_LIBC_ALIGN)
                {
                    struct dj_libc_block* rest =
                        (struct dj_libc_block*)((unsigned char*)b + need);

                    rest->size = b->size - need;
                    rest->next = b->next;
                    b->size    = need;

                    if (prev != NULL)
                    {
                        prev->next = rest;
                    }
                    else
                    {
                        g_free = rest;
                    }
                }
                else if (prev != NULL)
                {
                    prev->next = b->next;
                }
                else
                {
                    g_free = b->next;
                }

                return (unsigned char*)b + D_LIBC_HEADER;
            }

            prev = b;
        }

        // grow by D_LIBC_GROWTH at the least; when that is refused, by the
        // block alone
        if ( (attempt == 1) ||
             ( (!d_libc_grow((need > D_LIBC_GROWTH) ? need
                                                    : D_LIBC_GROWTH)) &&
               ( (need >= D_LIBC_GROWTH) ||
                 (!d_libc_grow(need)) ) ) )
        {
            break;
        }
    }

    errno = ENOMEM;

    return NULL;
}

/*
free
  As C's free.
*/
void
free(
    void* _block
)
{
    if (_block != NULL)
    {
        d_libc_release((struct dj_libc_block*)((unsigned char*)_block -
                                               D_LIBC_HEADER));
    }

    return;
}

/*
calloc
  As C's calloc.
*/
void*
calloc(
    size_t _count,
    size_t _size
)
{
    if ( (_size != 0u) &&
         (_count > (size_t)-1 / _size) )
    {
        errno = ENOMEM;

        return NULL;
    }

    void* block = malloc(_count * _size);

    // the instruction, memory.fill, as when the library was one source
    if (block != NULL)
    {
        __builtin_memset(block,
                         0,
                         _count * _size);
    }

    return block;
}

/*
realloc
  As C's realloc.
*/
void*
realloc(
    void*  _block,
    size_t _size
)
{
    if (_block == NULL)
    {
        return malloc(_size);
    }

    const struct dj_libc_block* old =
        (const struct dj_libc_block*)((unsigned char*)_block - D_LIBC_HEADER);
    const size_t have = old->size - D_LIBC_HEADER;

    if (have >= _size)
    {
        return _block;
    }

    void* fresh = malloc(_size);

    // the instruction, memory.copy, as when the library was one source
    if (fresh != NULL)
    {
        __builtin_memcpy(fresh,
                         _block,
                         have);
        free(_block);
    }

    return fresh;
}

/*
aligned_alloc
  A block whose address is a multiple of _alignment, which is a power of two.
Up to 16, that is malloc's own. Past it, malloc gives a block with room for
an aligned start at least a free block's length into it, and the part before
that start is freed as a block of its own; free and realloc then read the
aligned block's header as any other's.
*/
void*
aligned_alloc(
    size_t _alignment,
    size_t _size
)
{
    if ( (_alignment == 0u) ||
         ((_alignment & (_alignment - 1u)) != 0u) )
    {
        errno = EINVAL;

        return NULL;
    }

    if (_alignment <= D_LIBC_ALIGN)
    {
        return malloc(_size);
    }

    if ( (_alignment > (size_t)-1 / 4u) ||
         (_size > (size_t)-1 - 2u * _alignment) )
    {
        errno = ENOMEM;

        return NULL;
    }

    unsigned char* const start = (unsigned char*)malloc(_size +
                                                        2u * _alignment);

    if (start == NULL)
    {
        return NULL;
    }

    const size_t mask = _alignment - 1u;
    size_t       at   = ((size_t)start + mask) & ~mask;

    if (at == (size_t)start)
    {
        return start;
    }

    // the part before the start must hold a header and the least of blocks
    if (at - (size_t)start < D_LIBC_HEADER + D_LIBC_ALIGN)
    {
        at += _alignment;
    }

    struct dj_libc_block* const lead  =
        (struct dj_libc_block*)(start - D_LIBC_HEADER);
    struct dj_libc_block* const block =
        (struct dj_libc_block*)((unsigned char*)at - D_LIBC_HEADER);
    const size_t                gap   = at - (size_t)start;

    block->size = lead->size - gap;
    lead->size  = gap;
    d_libc_release(lead);

    return (void*)at;
}


//==============================================================================
// 2.  NUMBERS
//==============================================================================

/*
abs
  As C's abs.
*/
int
abs(
    int _value
)
{
    return (_value < 0) ? -_value : _value;
}

/*
labs
  As C's labs.
*/
long
labs(
    long _value
)
{
    return (_value < 0) ? -_value : _value;
}

#if D_CFG_WASM_REALS == D_CFG_WASM_REALS_HOST

/*
strtod
  The host reads it, as modules built before had it
*/
double
strtod(
    const char* _text,
    char**      _end
)
{
    int          consumed = 0;
    int          range    = 0;
    const double value    = gt_host_strtod(_text,
                                           &consumed,
                                           &range);

    if (_end != NULL)
    {
        *_end = (char*)(_text + consumed);
    }

    if (range)
    {
        errno = ERANGE;
    }

    return value;
}

#else

/*
strtod
  Read here, exactly (real.c); ERANGE on overflow, and when the value was
below the least normal double and is not exact, as glibc reports it
*/
double
strtod(
    const char* _text,
    char**      _end
)
{
    int          range = 0;
    const double value = d_libc_read_real(_text,
                                          _end,
                                          &range);

    if (range)
    {
        errno = ERANGE;
    }

    return value;
}

#endif

/*
strtof
  Read here, exactly (real.c), in every build, one rounding to a float's
precision; ERANGE on overflow, and when the value rounded to that precision
is below the least normal float and the float is not exact, as glibc
reports it
*/
float
strtof(
    const char* _text,
    char**      _end
)
{
    int         range = 0;
    const float value = d_libc_read_float(_text,
                                          _end,
                                          &range);

    if (range)
    {
        errno = ERANGE;
    }

    return value;
}

/*
strtold
  Read here, exactly (real.c), in every build, one rounding to a long
double's precision, binary128's on wasm32; ERANGE as strtof's
*/
long double
strtold(
    const char* _text,
    char**      _end
)
{
    int               range = 0;
    const long double value = d_libc_read_long(_text,
                                               _end,
                                               &range);

    if (range)
    {
        errno = ERANGE;
    }

    return value;
}

/**
 * @brief A character's value as a digit of a base up to 36.
 *
 * @param[in] _c  the character.
 * @return 0 to 9 for a decimal digit, 10 to 35 for a letter of either case; 99
 *         for any other character.
 */
static
int
d_libc_digit(
    int _c
)
{
    if (isdigit(_c))
    {
        return _c - '0';
    }

    if (islower(_c))
    {
        return _c - 'a' + 10;
    }

    if (isupper(_c))
    {
        return _c - 'A' + 10;
    }

    return 99;
}

/**
 * @brief Reads an integer's sign and magnitude.
 *
 * @param[in]  _text      the text.
 * @param[out] _end       receives where the reading stopped; may be `NULL`.
 * @param[in]  _base      the base: 0, or 2 to 36.
 * @param[out] _negative  set to nonzero for a '-'.
 * @param[out] _overflow  set to nonzero when the magnitude overflowed.
 * @return the magnitude.
 *
 * The one reader under the four strto*l: it reads a magnitude and a sign, and
 * says whether the magnitude overflowed; each caller clamps to its own type.
 */
static
unsigned long long
d_libc_strtoull(
    const char* _text,
    char**      _end,
    int         _base,
    int*        _negative,
    int*        _overflow
)
{
    const char*        p     = _text;
    unsigned long long value = 0u;
    int                any   = 0;

    *_negative = 0;
    *_overflow = 0;

    while (isspace((unsigned char)*p))
    {
        ++p;
    }

    if ( (*p == '+') ||
         (*p == '-') )
    {
        *_negative = (*p == '-');
        ++p;
    }

    if ( ( (_base == 0) ||
           (_base == 16) )  &&
         (p[0] == '0')      &&
         ( (p[1] == 'x') ||
           (p[1] == 'X') )  &&
         (d_libc_digit((unsigned char)p[2]) < 16) )
    {
        p     += 2;
        _base  = 16;
    }
    else if (_base == 0)
    {
        _base = (p[0] == '0') ? 8 : 10;
    }

    for (;; ++p)
    {
        const int d = d_libc_digit((unsigned char)*p);

        if (d >= _base)
        {
            break;
        }

        if (value > (~0ull - (unsigned long long)d) / (unsigned)_base)
        {
            *_overflow = 1;
        }

        value = value * (unsigned)_base + (unsigned)d;
        any   = 1;
    }

    if (_end != NULL)
    {
        *_end = (char*)(any ? p : _text);
    }

    return any ? value : 0u;
}

/*
strtoll
  As C's strtoll.
*/
long long
strtoll(
    const char* _text,
    char**      _end,
    int         _base
)
{
    int                      negative = 0;
    int                      overflow = 0;
    const unsigned long long m        = d_libc_strtoull(_text, _end, _base,
                                                         &negative, &overflow);
    const unsigned long long limit    = negative ? 0x8000000000000000ull
                                                 : 0x7fffffffffffffffull;

    if ( overflow ||
         (m > limit) )
    {
        errno = ERANGE;

        return negative ? (-0x7fffffffffffffffll - 1) : 0x7fffffffffffffffll;
    }

    return negative ? (long long)(0u - m) : (long long)m;
}

/*
strtol
  As C's strtol.
*/
long
strtol(
    const char* _text,
    char**      _end,
    int         _base
)
{
    const long long value = strtoll(_text,
                                    _end,
                                    _base);

    if (value > 0x7fffffffll)
    {
        errno = ERANGE;

        return 0x7fffffffl;
    }

    if (value < -0x7fffffffll - 1)
    {
        errno = ERANGE;

        return -0x7fffffffl - 1;
    }

    return (long)value;
}

/*
strtoull
  As C's strtoull.
*/
unsigned long long
strtoull(
    const char* _text,
    char**      _end,
    int         _base
)
{
    int                      negative = 0;
    int                      overflow = 0;
    const unsigned long long m        = d_libc_strtoull(_text, _end, _base,
                                                         &negative, &overflow);

    if (overflow)
    {
        errno = ERANGE;

        return ~0ull;
    }

    return negative ? (0u - m) : m;
}

/*
strtoul
  As C's strtoul.
*/
unsigned long
strtoul(
    const char* _text,
    char**      _end,
    int         _base
)
{
    const unsigned long long value = strtoull(_text,
                                              _end,
                                              _base);

    if (value > 0xffffffffull)
    {
        errno = ERANGE;

        return 0xfffffffful;
    }

    return (unsigned long)value;
}


//==============================================================================
// 3.  SORTING AND SEARCHING
//==============================================================================

// D_LIBC_SORT_RUN
//   constant: the run insertion sorts before the merges begin.
#define D_LIBC_SORT_RUN 8u

/**
 * @brief Swaps two elements, a byte at a time.
 *
 * @param[in,out] _a     the first.
 * @param[in,out] _b     the second.
 * @param[in]     _size  their size in bytes.
 *
 * Swaps two elements of _size bytes, a byte at a time.
 */
static
void
d_libc_swap(
    unsigned char* _a,
    unsigned char* _b,
    size_t         _size
)
{
    for (size_t i = 0; i < _size; ++i)
    {
        const unsigned char t = _a[i];

        _a[i] = _b[i];
        _b[i] = t;
    }

    return;
}

/**
 * @brief Sorts a run of elements by insertion, stably.
 *
 * @param[in,out] _base     the array.
 * @param[in]     _from     the run's first element.
 * @param[in]     _to       the element after its last.
 * @param[in]     _size     an element's size in bytes.
 * @param[in]     _compare  the comparison, as qsort takes it.
 *
 * Sorts [_from, _to) by insertion, stably: an element moves left past those
 * greater than it, and no further.
 */
static
void
d_libc_insertion_sort(
    unsigned char* _base,
    size_t         _from,
    size_t         _to,
    size_t         _size,
    int (*_compare)(const void*, const void*)
)
{
    for (size_t i = _from + 1u; i < _to; ++i)
    {
        for (size_t j = i;
             (j > _from) &&
             (_compare(_base + (j - 1u) * _size,
                       _base + j * _size) > 0);
             --j)
        {
            d_libc_swap(_base + (j - 1u) * _size,
                        _base + j * _size,
                        _size);
        }
    }

    return;
}

/**
 * @brief Merges two sorted runs of one array into another, stably.
 *
 * @param[in]  _from     the array the runs are in.
 * @param[out] _to       receives the merged run, at the same places.
 * @param[in]  _lo       the left run's first element.
 * @param[in]  _mid      the right run's first element.
 * @param[in]  _hi       the element after the right run's last.
 * @param[in]  _size     an element's size in bytes.
 * @param[in]  _compare  the comparison, as qsort takes it.
 *
 * Merges the sorted [_lo, _mid) and [_mid, _hi) of _from into _to; on a tie the
 * left element goes first, which keeps the sort stable.
 */
static
void
d_libc_merge(
    const unsigned char* _from,
    unsigned char*       _to,
    size_t               _lo,
    size_t               _mid,
    size_t               _hi,
    size_t               _size,
    int (*_compare)(const void*, const void*)
)
{
    size_t i = _lo;
    size_t j = _mid;

    for (size_t k = _lo; k < _hi; ++k)
    {
        const int left = (i < _mid) &&
                         ( (j >= _hi) ||
                           (_compare(_from + i * _size,
                                     _from + j * _size) <= 0) );

        __builtin_memcpy(_to + k * _size,
                         _from + (left ? i++ : j++) * _size, _size);
    }

    return;
}

/*
qsort
  A stable merge sort: runs of D_LIBC_SORT_RUN sorted by insertion, then
merged pairwise through a buffer as large as the array, back and forth.
With no memory for the buffer, the whole is sorted by insertion: still
stable, in time that grows as the square of the count.
*/
void
qsort(
    void*  _base,
    size_t _count,
    size_t _size,
    int (*_compare)(const void*, const void*)
)
{
    unsigned char* base = (unsigned char*)_base;

    if ( (_count < 2u) ||
         (_size == 0u) )
    {
        return;
    }

    unsigned char* spare = (unsigned char*)malloc(_count * _size);

    if (spare == NULL)
    {
        d_libc_insertion_sort(base,
                              0u,
                              _count,
                              _size,
                              _compare);

        return;
    }

    for (size_t from = 0u; from < _count; from += D_LIBC_SORT_RUN)
    {
        d_libc_insertion_sort(base, from,
                              (_count - from > D_LIBC_SORT_RUN)
                                  ? from + D_LIBC_SORT_RUN : _count,
                              _size, _compare);
    }

    unsigned char* in  = base;
    unsigned char* out = spare;

    for (size_t width = D_LIBC_SORT_RUN; width < _count; width *= 2u)
    {
        for (size_t lo = 0u; lo < _count; lo += 2u * width)
        {
            const size_t mid = (_count - lo > width) ? lo + width : _count;
            const size_t hi  = (_count - mid > width) ? mid + width : _count;

            d_libc_merge(in,
                         out,
                         lo,
                         mid,
                         hi,
                         _size,
                         _compare);
        }

        unsigned char* const was = in;

        in  = out;
        out = was;
    }

    if (in != base)
    {
        __builtin_memcpy(base,
                         in,
                         _count * _size);
    }

    free(spare);

    return;
}

/*
bsearch
  As C's bsearch.
*/
void*
bsearch(
    const void* _key,
    const void* _base,
    size_t      _count,
    size_t      _size,
    int (*_compare)(const void*, const void*)
)
{
    const unsigned char* base = (const unsigned char*)_base;
    size_t               lo   = 0u;
    size_t               hi   = _count;

    while (lo < hi)
    {
        const size_t mid   = lo + (hi - lo) / 2u;
        const int    order = _compare(_key,
                                      base + mid * _size);

        if (order == 0)
        {
            return (void*)(base + mid * _size);
        }

        if (order < 0)
        {
            hi = mid;
        }
        else
        {
            lo = mid + 1u;
        }
    }

    return NULL;
}


//==============================================================================
// 4.  THE ENVIRONMENT
//==============================================================================

/*
getenv
  The host's value of _name, held until the next call. A value too long for
the buffer held grows the buffer, and is asked for again, so a value of any
length is read whole. When no memory is left for a longer buffer: NULL, with
ENOMEM.
*/
char*
getenv(
    const char* _name
)
{
    static char   small[256];  // filled before it is read
    static char*  held      = small;
    static size_t held_size = sizeof(small);

    for (;;)
    {
        const int32_t n = d_host_getenv(_name,
                                        held,
                                        (uint32_t)held_size);

        if (n < 0)
        {
            return NULL;
        }

        if ((size_t)n < held_size)
        {
            return held;
        }

        // too long for the buffer: one that holds it, then ask again
        char* const more = (char*)malloc((size_t)n + 1u);

        if (more == NULL)
        {
            return NULL;
        }

        if (held != small)
        {
            free(held);
        }

        held      = more;
        held_size = (size_t)n + 1u;
    }
}


//==============================================================================
// 5.  STOPPING
//==============================================================================

/*
d_libc_stop
  The host is told first, since the trap that follows ends the program with
no word of its own.
*/
__attribute__((noreturn))
void
d_libc_stop(
    const char* _why,
    size_t      _size
)
{
    d_host_abort(_why,
                 (uint32_t)_size);
    __builtin_trap();
}

/*
abort
  As C's abort: the host is told "abort", then the program traps.
*/
__attribute__((noreturn))
void
abort(void)
{
    d_libc_stop("abort",
                5u);
}
