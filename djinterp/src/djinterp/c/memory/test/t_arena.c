/*******************************************************************************
* djinterp [memory]                                                    t_arena.c
*
* The arena's conformance harness. It runs against any configuration of the
* memory subframework, a build with no heap included: the MINIMAL preset
* builds no system source, so the default source refuses every request, and
* a section that needs a heap, or a capability the configuration did not
* build, is skipped rather than failed. A knob that made the harness fail
* would be a knob that broke the module.
*   Its sections: an arena over a caller's buffer; an arena over the heap,
* its growth, accounting and budget; an arena drawing from another; the
* counting source; the reuse of the regions a reset or a rewind keeps
* (parsegen's decision 44), counted at a source of the harness's own, with
* the chain's soundness checked as it goes; and zeroed arrays and arrays that
* grow.
*   Build, from the repository's root:
*     cc -std=c99 -D_XOPEN_SOURCE=700 src/djinterp/c/memory/mem_common.c \
*        src/djinterp/c/memory/mem_source.c src/djinterp/c/memory/arena.c \
*        src/re_std/c/cstdint/dstdint.c \
*        src/djinterp/c/memory/test/t_arena.c -o t_arena
*   Every include is relative to this file, so no -I is needed. The exit
* status is 0 when every check passed.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/memory/test/t_arena.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdio.h>   // printf
#include <string.h>  // memset, strcmp
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"           // framework root
#include "../../../../../inc/djinterp/c/memory/arena.h"       // the arena
#include "../../../../../inc/djinterp/c/memory/mem_common.h"  // d_mem_*
#include "../../../../../inc/djinterp/c/memory/mem_source.h"  // sources
#include "../../../../../inc/djinterp/config/c/memory/cfg_arena.h"  // D_INTERNAL_ARENA_*
#include "../../../../../inc/djinterp/config/c/memory/cfg_mem_common.h"  // D_INTERNAL_MEM_*
#include "../../../../../inc/djinterp/config/c/memory/cfg_mem_source.h"  // D_INTERNAL_MEM_SOURCE_*


// D_TESTS_ARENA_CHECK
//   macro: counts a failure, and prints the condition and its line, when the
// condition does not hold. A macro, so that the text and the line are the
// caller's.
#define D_TESTS_ARENA_CHECK(_condition)                                       \
    d_internal_tests_arena_check((_condition) ? true : false,                 \
                        #_condition,                                          \
                                 __LINE__)

// D_TESTS_ARENA_KIB
//   constant: a kibibyte, as a dj_mem_size.
#define D_TESTS_ARENA_KIB ((dj_mem_size)1024u)

// D_TESTS_ARENA_MIB
//   constant: a mebibyte, as a dj_mem_size.
#define D_TESTS_ARENA_MIB ((dj_mem_size)(1024u * 1024u))

// the checks that failed, and the sections a configuration skipped
static int dj_internal_tests_arena_fails   = 0;
static int dj_internal_tests_arena_skipped = 0;


//==============================================================================
// 1.  THE HARNESS
//==============================================================================

/**
 * @brief Counts a failed check, and prints it.
 *
 * @param[in] _holds      whether the condition held.
 * @param[in] _condition  the condition's text.
 * @param[in] _line       the line it is on.
 */
static
void
d_internal_tests_arena_check(
    bool        _holds,
    const char* _condition,
    int         _line
)
{
    // a condition that does not hold is a failure
    if (!_holds)
    {
        printf("  FAIL t_arena.c:%d  %s\n",
               _line,
               _condition);

        dj_internal_tests_arena_fails++;
    }

    return;
}

/**
 * @brief Whether this configuration's default source can give anything: a
 *        block is asked for and given back.
 *
 * @return `true` when it can.
 */
static
bool
d_internal_tests_arena_heap_available(void)
{
    struct dj_mem_source source = d_mem_source_default();
    void* const          block  = d_mem_source_allocate(&source,
                                                        64,
                                                        0);

    // the default source refused
    if (!block)
    {
        return false;
    }

    d_mem_source_release(&source,
                         block,
                         64,
                         0);

    return true;
}

/**
 * @brief Whether every byte of a range holds one value.
 *
 * @param[in] _bytes  the range; not `NULL`.
 * @param[in] _count  its length.
 * @param[in] _value  the value.
 * @return `true` when every byte is `_value`.
 */
static
bool
d_internal_tests_arena_holds(
    const unsigned char* _bytes,
    size_t               _count,
    unsigned char        _value
)
{
    // every byte, until one differs
    for (size_t at = 0; at < _count; ++at)
    {
        // a byte another allocation overwrote
        if (_bytes[at] != _value)
        {
            return false;
        }
    }

    return true;
}


//==============================================================================
// 2.  A COUNTING SOURCE
//==============================================================================
//   Only the sections on reuse count upstream calls, and they need a chain.

#if (D_INTERNAL_ARENA_CHAIN == 1)

// dj_tests_arena_counter
//   struct: a source that hands each request to the default source and
// counts the blocks it is asked for, so a test sees whether an arena asked
// its source at all.
struct dj_tests_arena_counter
{
    struct dj_mem_source upstream;  // the default source
    unsigned long        allocs;    // the blocks asked for
};

/**
 * @brief The counting source's allocate slot.
 *
 * @param[in,out] _context  the struct dj_tests_arena_counter; not `NULL`.
 * @param[in]     _bytes    the size.
 * @param[in]     _align    the alignment.
 * @return the default source's block, or `NULL`.
 */
static
void*
d_internal_tests_arena_counter_allocate(
    void*       _context,
    dj_mem_size _bytes,
    dj_mem_size _align
)
{
    struct dj_tests_arena_counter* const counter =
        (struct dj_tests_arena_counter*)_context;

    counter->allocs++;

    return d_mem_source_allocate(&counter->upstream,
                                 _bytes,
                                 _align);
}

/**
 * @brief The counting source's release slot.
 *
 * @param[in,out] _context  the struct dj_tests_arena_counter; not `NULL`.
 * @param[in]     _ptr      the block.
 * @param[in]     _bytes    its size.
 * @param[in]     _align    its alignment.
 */
static
void
d_internal_tests_arena_counter_release(
    void*       _context,
    void*       _ptr,
    dj_mem_size _bytes,
    dj_mem_size _align
)
{
    struct dj_tests_arena_counter* const counter =
        (struct dj_tests_arena_counter*)_context;

    d_mem_source_release(&counter->upstream,
                         _ptr,
                         _bytes,
                         _align);

    return;
}

// dj_internal_tests_arena_counter_vtable
//   constant: the counting source's operations; it declares no ceiling.
static const struct dj_mem_source_vtable
dj_internal_tests_arena_counter_vtable =
{
    d_internal_tests_arena_counter_allocate,
    d_internal_tests_arena_counter_release
#if (D_INTERNAL_MEM_SOURCE_REALLOC == 1)
    , NULL
#endif  // D_INTERNAL_MEM_SOURCE_REALLOC
#if (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1)
    , NULL
#endif  // D_INTERNAL_MEM_SOURCE_MAX_SIZE
#if (D_INTERNAL_MEM_SOURCE_NAMED == 1)
    , "counter"
#endif  // D_INTERNAL_MEM_SOURCE_NAMED
};

/**
 * @brief Prepares an arena over a counting source.
 *
 * @param[out] _arena      the arena; not `NULL`.
 * @param[out] _counter    the counter, which the arena draws through; not
 *                         `NULL`, and it outlives the arena.
 * @param[in]  _max_bytes  the arena's budget; 0 for none.
 * @param[in]  _growth     the growth policy, where the policy is a field.
 * @return `true` when the arena is ready.
 */
static
bool
d_internal_tests_arena_open_counted(
    struct dj_arena*               _arena,
    struct dj_tests_arena_counter* _counter,
    dj_mem_size                    _max_bytes,
    enum dj_arena_growth           _growth
)
{
    struct dj_arena_config config = d_arena_config_default();

    _counter->upstream = d_mem_source_default();
    _counter->allocs   = 0;

    config.source.vtable  = &dj_internal_tests_arena_counter_vtable;
    config.source.context = (void*)_counter;
    config.max_bytes      = _max_bytes;
    config.growth         = _growth;

    return (d_arena_init(_arena,
                         &config) == D_MEM_OK);
}

/**
 * @brief Allocates `_count` blocks of `_bytes` bytes.
 *
 * @param[in,out] _arena  the arena; not `NULL`.
 * @param[in]     _count  the blocks.
 * @param[in]     _bytes  the size of each.
 * @return `true` when every block was given.
 */
static
bool
d_internal_tests_arena_fill(
    struct dj_arena* _arena,
    int              _count,
    dj_mem_size      _bytes
)
{
    // each block in turn, until one is refused
    for (int at = 0; at < _count; ++at)
    {
        // the arena refused a block
        if (!d_arena_allocate(_arena,
                              _bytes,
                              0))
        {
            return false;
        }
    }

    return true;
}

#endif  // D_INTERNAL_ARENA_CHAIN


//==============================================================================
// 3.  ANY ARENA
//==============================================================================

/*
d_internal_tests_arena_exercise_bytes
  The first half of what every arena must do, whatever supplies its
regions: run over a heap-backed arena and a buffer-backed one.
  Tests the following:
  - every alignment the module admits, up to 64, is honoured
  - successive allocations do not overlap
  - a string is copied with its terminator
  - an array whose byte count would wrap is refused
*/
static
void
d_internal_tests_arena_exercise_bytes(
    struct dj_arena* _arena
)
{
    // every power-of-two alignment to 64, each with a byte more than it
    for (dj_mem_size align = 1; align <= 64; align <<= 1)
    {
        void* const block = d_arena_allocate(_arena,
                                             (dj_mem_size)(align + 1),
                                             align);

        D_TESTS_ARENA_CHECK(block != NULL);
        D_TESTS_ARENA_CHECK( (!block) ||
                             (d_mem_is_aligned(block,
                                               align)) );

        // the bytes are writable
        if (block)
        {
            memset(block,
                   0xEE,
                   (size_t)align + 1);
        }
    }

    unsigned char* const first  = (unsigned char*)d_arena_allocate(_arena,
                                                                   64,
                                                                   8);
    unsigned char* const second = (unsigned char*)d_arena_allocate(_arena,
                                                                   64,
                                                                   8);

    D_TESTS_ARENA_CHECK( (first != NULL) &&
                         (second != NULL) );
    D_TESTS_ARENA_CHECK( (!first)                ||
                         (!second)               ||
                         (second >= first + 64)  ||
                         (first >= second + 64) );

    const char* const text = d_arena_duplicate_string(_arena,
                                                      "hello arena");

    D_TESTS_ARENA_CHECK( (text != NULL) &&
                         (strcmp(text,
                                 "hello arena") == 0) );
    D_TESTS_ARENA_CHECK(d_arena_allocate_array(_arena,
                                               D_MEM_SIZE_MAX,
                                               2,
                                               8) == NULL);

    return;
}

/*
d_internal_tests_arena_exercise_marks
  The second half of what every arena must do: marks, and a reset.
  Tests the following:
  - a mark restores the cursor exactly; a foreign mark is refused where
    validation is built
  - reset gives every byte back and keeps the regions
*/
static
void
d_internal_tests_arena_exercise_marks(
    struct dj_arena* _arena,
    bool             _can_grow
)
{
#if (D_INTERNAL_ARENA_MARKS == 1)
    const struct dj_arena_mark mark  = d_arena_mark_get(_arena);
    void* const                taken = d_arena_allocate(_arena,
                                                        128,
                                                        8);

    D_TESTS_ARENA_CHECK(d_arena_rewind(_arena,
                                       mark) == D_MEM_OK);
    D_TESTS_ARENA_CHECK(d_arena_allocate(_arena,
                                         128,
                                         8) == taken);
#else
    dj_internal_tests_arena_skipped++;
#endif  // D_INTERNAL_ARENA_MARKS

#if (D_INTERNAL_ARENA_VALIDATE_MARKS == 1)
    char                       elsewhere[64] = { 0 };
    const struct dj_arena_mark bogus         =
    {
        (struct dj_arena_region*)(void*)elsewhere,  // region
        0                                           // used
    };

    D_TESTS_ARENA_CHECK(d_arena_rewind(_arena,
                                       bogus) == D_MEM_ERR_FOREIGN);
#else
    dj_internal_tests_arena_skipped++;
#endif  // D_INTERNAL_ARENA_VALIDATE_MARKS

    d_arena_reset(_arena);

    D_TESTS_ARENA_CHECK(d_arena_used(_arena) == 0);
    D_TESTS_ARENA_CHECK(d_arena_allocate(_arena,
                                         16,
                                         8) != NULL);
    D_TESTS_ARENA_CHECK( (_can_grow) ||
                         (d_arena_region_count(_arena) <= 1) );

    return;
}


//==============================================================================
// 4.  AN ARENA OVER A CALLER'S BUFFER
//==============================================================================

/*
d_internal_tests_arena_buffer
  An arena over memory the caller owns, which works in every build.
  Tests the following:
  - it holds one region, inside the buffer, and passes the common checks
  - it reports exhaustion rather than writing past the buffer, and what it
    gave before keeps its bytes
  - release leaves the buffer to the caller, and leaves the arena with no
    source: it allocates nothing more, and is no longer valid
*/
static
void
d_internal_tests_arena_buffer(void)
{
    static unsigned char buffer[65536] = { 0 };
    static unsigned char small[512]    = { 0 };
    struct dj_arena      arena  = { 0 };
    struct dj_mem_block  block  = d_mem_block_empty();
    enum dj_mem_status   status = D_MEM_OK;
    dj_mem_size          handed = 0;
    unsigned char*       first  = NULL;

    D_TESTS_ARENA_CHECK(d_arena_init_buffer(&arena,
                                            buffer,
                                            (dj_mem_size)sizeof(buffer)) ==
                        D_MEM_OK);
    D_TESTS_ARENA_CHECK(d_arena_capacity(&arena) > 0);
    D_TESTS_ARENA_CHECK(d_arena_capacity(&arena) <
                        (dj_mem_size)sizeof(buffer));

    d_internal_tests_arena_exercise_bytes(&arena);
    d_internal_tests_arena_exercise_marks(&arena,
                                          false);
    d_arena_release(&arena);

    D_TESTS_ARENA_CHECK(d_arena_capacity(&arena) == 0);
    D_TESTS_ARENA_CHECK(!d_arena_is_valid(&arena));
    D_TESTS_ARENA_CHECK(d_arena_allocate(&arena,
                                         16,
                                         0) == NULL);

    D_TESTS_ARENA_CHECK(d_arena_init_buffer(&arena,
                                            small,
                                            (dj_mem_size)sizeof(small)) ==
                        D_MEM_OK);

    // blocks until the buffer is spent, each written in full
    while (status == D_MEM_OK)
    {
        status = d_arena_allocate_ex(&arena,
                                     32,
                                     8,
                                     &block);

        // a block was given: it lies inside what the buffer can hold
        if (status == D_MEM_OK)
        {
            memset(block.ptr,
                   0x5A,
                   32);

            handed = (dj_mem_size)(handed + 32);
            first  = (first)
                ? first
                : (unsigned char*)block.ptr;

            D_TESTS_ARENA_CHECK(handed <= (dj_mem_size)sizeof(small));
        }
    }

    D_TESTS_ARENA_CHECK(handed > 0);
    D_TESTS_ARENA_CHECK(status == D_MEM_ERR_EXHAUSTED);
    D_TESTS_ARENA_CHECK( (first != NULL) &&
                         (d_internal_tests_arena_holds(first,
                                                       32,
                                                       0x5A)) );

    d_arena_release(&arena);

    return;
}

/*
d_internal_tests_arena_refused
  A configuration the arena refuses leaves an arena that allocates nothing
and is safe to release, which a face whose constructor cannot return the
status relies on.
  Tests the following:
  - an alignment that is no power of two is refused, and the arena is not
    valid, allocates nothing, and releases
  - a buffer too small for a region is refused the same way, and the
    buffer is left alone
*/
static
void
d_internal_tests_arena_refused(void)
{
    static unsigned char   tiny[8] = { 0 };
    struct dj_arena        arena   = { 0 };
    struct dj_arena_config config  = d_arena_config_default();

    config.align = 3;

    D_TESTS_ARENA_CHECK(d_arena_init(&arena,
                                     &config) == D_MEM_ERR_INVALID);
    D_TESTS_ARENA_CHECK(!d_arena_is_valid(&arena));
    D_TESTS_ARENA_CHECK(d_arena_allocate(&arena,
                                         16,
                                         0) == NULL);

    d_arena_release(&arena);

    memset(tiny,
           0x6B,
           sizeof(tiny));

    D_TESTS_ARENA_CHECK(d_arena_init_buffer(&arena,
                                            tiny,
                                            (dj_mem_size)sizeof(tiny)) ==
                        D_MEM_ERR_INVALID);
    D_TESTS_ARENA_CHECK(!d_arena_is_valid(&arena));
    D_TESTS_ARENA_CHECK(d_arena_allocate(&arena,
                                         1,
                                         0) == NULL);

    d_arena_release(&arena);

    D_TESTS_ARENA_CHECK(d_internal_tests_arena_holds(tiny,
                                                     sizeof(tiny),
                                                     0x6B));

    return;
}


//==============================================================================
// 5.  AN ARENA OVER THE HEAP
//==============================================================================

#if (D_INTERNAL_ARENA_CHAIN == 1)

/*
d_internal_tests_arena_growth
  Growth across many regions, which needs a chain.
  Tests the following:
  - enough blocks to take several regions are all served
  - every byte written before the growth is still where it was
  - trim keeps one region
*/
static
void
d_internal_tests_arena_growth(
    struct dj_arena* _arena
)
{
    unsigned char* kept[64] = { NULL };

    // enough blocks to take several regions, each written with its index
    for (int at = 0; at < 64; ++at)
    {
        kept[at] = (unsigned char*)d_arena_allocate(_arena,
                                                    8192,
                                                    16);

        D_TESTS_ARENA_CHECK(kept[at] != NULL);

        // the block is written in full
        if (kept[at])
        {
            memset(kept[at],
                   at,
                   8192);
        }
    }

    // every byte written before the growth is still where it was
    for (int at = 0; at < 64; ++at)
    {
        D_TESTS_ARENA_CHECK( (!kept[at]) ||
                             (d_internal_tests_arena_holds(
                                  kept[at],
                                  8192,
                                  (unsigned char)at)) );
    }

    D_TESTS_ARENA_CHECK(d_arena_region_count(_arena) > 1);

    d_arena_trim(_arena);

    D_TESTS_ARENA_CHECK(d_arena_region_count(_arena) == 1);

    return;
}

#endif  // D_INTERNAL_ARENA_CHAIN

/*
d_internal_tests_arena_heap
  The ordinary arena, over the default source.
  Tests the following:
  - it obtains nothing until asked, then passes the common checks
  - it grows, where it can chain
  - its accounting, where it is built, saw the reservations and acquisitions
  - release gives every region back
*/
static
void
d_internal_tests_arena_heap(void)
{
    struct dj_arena     arena = { 0 };
    struct dj_mem_stats stats = { 0 };

    D_TESTS_ARENA_CHECK(d_arena_init(&arena,
                                     NULL) == D_MEM_OK);
    D_TESTS_ARENA_CHECK(d_arena_region_count(&arena) == 0);

    d_internal_tests_arena_exercise_bytes(&arena);
    d_internal_tests_arena_exercise_marks(&arena,
                                          (D_INTERNAL_ARENA_CHAIN == 1));

#if (D_INTERNAL_ARENA_CHAIN == 1)
    d_internal_tests_arena_growth(&arena);
#else
    dj_internal_tests_arena_skipped++;
#endif  // D_INTERNAL_ARENA_CHAIN

    // the accounting saw it all, where it is built
    if (d_arena_stats(&arena,
                      &stats) == D_MEM_OK)
    {
        D_TESTS_ARENA_CHECK(stats.bytes_reserved > 0);
        D_TESTS_ARENA_CHECK(stats.acquire_count > 0);
    }
    else
    {
        dj_internal_tests_arena_skipped++;
    }

    d_arena_release(&arena);

    D_TESTS_ARENA_CHECK(d_arena_region_count(&arena) == 0);

    return;
}

/*
d_internal_tests_arena_budget
  A total budget is a hard ceiling.
  Tests the following:
  - a request within the budget is served
  - one larger than the whole budget is refused as exhaustion, not by a
    refusal from the source, and the capacity stays within the budget
*/
static
void
d_internal_tests_arena_budget(void)
{
    struct dj_arena        arena  = { 0 };
    struct dj_arena_config config = d_arena_config_default();
    struct dj_mem_block    block  = d_mem_block_empty();

    config.initial_bytes = 1024;
    config.max_bytes     = 2048;

    D_TESTS_ARENA_CHECK(d_arena_init(&arena,
                                     &config) == D_MEM_OK);
    D_TESTS_ARENA_CHECK(d_arena_allocate(&arena,
                                         900,
                                         8) != NULL);
    D_TESTS_ARENA_CHECK(d_arena_allocate_ex(&arena,
                                            8192,
                                            8,
                                            &block) == D_MEM_ERR_EXHAUSTED);
    D_TESTS_ARENA_CHECK(d_arena_capacity(&arena) <= 2048);

    d_arena_release(&arena);

    return;
}

/*
d_internal_tests_arena_nested
  An arena drawing its regions from another, where the as-source form and
d_arena_owns are built.
  Tests the following:
  - the inner arena's bytes really come from the outer arena
  - releasing both, inner first, gives everything back
*/
static
void
d_internal_tests_arena_nested(void)
{
#if ( (D_INTERNAL_ARENA_AS_SOURCE == 1) && \
      (D_INTERNAL_ARENA_OWNS == 1) )
    struct dj_arena        outer  = { 0 };
    struct dj_arena        inner  = { 0 };
    struct dj_arena_config config = d_arena_config_default();

    D_TESTS_ARENA_CHECK(d_arena_init(&outer,
                                     NULL) == D_MEM_OK);

    config.source        = d_arena_as_source(&outer);
    config.initial_bytes = 4096;

    D_TESTS_ARENA_CHECK(d_arena_init(&inner,
                                     &config) == D_MEM_OK);

    void* const block = d_arena_allocate(&inner,
                                         100,
                                         8);

    D_TESTS_ARENA_CHECK(block != NULL);
    D_TESTS_ARENA_CHECK(d_arena_owns(&outer,
                                     block));
    D_TESTS_ARENA_CHECK(d_arena_owns(&inner,
                                     block));

    d_arena_release(&inner);
    d_arena_release(&outer);
#else
    dj_internal_tests_arena_skipped++;
#endif  // D_INTERNAL_ARENA_AS_SOURCE, D_INTERNAL_ARENA_OWNS

    return;
}

/*
d_internal_tests_arena_counting
  The memory module's counting source measures what an arena costs its own
source, where the counting source is built.
  Tests the following:
  - a first allocation reaches the source, and leaves bytes live there
  - release leaves nothing live
*/
static
void
d_internal_tests_arena_counting(void)
{
#if (D_INTERNAL_MEM_SOURCE_COUNTER == 1)
    struct dj_mem_counting_source counter = { { NULL, NULL }, { 0 } };
    struct dj_mem_stats           stats   = { 0 };
    struct dj_arena               arena   = { 0 };
    struct dj_arena_config        config  = d_arena_config_default();

    D_TESTS_ARENA_CHECK(d_mem_counting_source_init(&counter,
                                                   d_mem_source_default()) ==
                        D_MEM_OK);

    config.source = d_mem_source_counting(&counter);

    D_TESTS_ARENA_CHECK(d_arena_init(&arena,
                                     &config) == D_MEM_OK);
    D_TESTS_ARENA_CHECK(d_arena_allocate(&arena,
                                         64,
                                         8) != NULL);
    D_TESTS_ARENA_CHECK(d_mem_counting_source_stats(&counter,
                                                    &stats) == D_MEM_OK);
    D_TESTS_ARENA_CHECK(stats.upstream_count >= 1);
    D_TESTS_ARENA_CHECK(stats.bytes_live > 0);

    d_arena_release(&arena);

    D_TESTS_ARENA_CHECK(d_mem_counting_source_stats(&counter,
                                                    &stats) == D_MEM_OK);
    D_TESTS_ARENA_CHECK(stats.bytes_live == 0);
#else
    dj_internal_tests_arena_skipped++;
#endif  // D_INTERNAL_MEM_SOURCE_COUNTER

    return;
}

#if (D_INTERNAL_ARENA_LAST_ALLOC == 1)

/*
d_internal_tests_arena_pop_wide
  Popping an allocation in an arena whose regions are aligned wider than the
allocation: with guard bands, the leading guard of the region alignment is
wider than the allocation's own, and going back by it reached into the
allocation before.
  Tests the following:
  - the allocation popped is given back, and the next is served
  - the allocation before it keeps every byte, and its guard bands, where
    they are built
*/
static
void
d_internal_tests_arena_pop_wide(void)
{
    struct dj_arena        arena  = { 0 };
    struct dj_arena_config config = d_arena_config_default();

    config.align = 64;

    D_TESTS_ARENA_CHECK(d_arena_init(&arena,
                                     &config) == D_MEM_OK);

    unsigned char* const kept   = (unsigned char*)d_arena_allocate(&arena,
                                                                   100,
                                                                   8);
    void* const          popped = d_arena_allocate(&arena,
                                                   40,
                                                   8);

    D_TESTS_ARENA_CHECK( (kept != NULL) &&
                         (popped != NULL) );

    // the allocation before keeps its value through the pop and the next
    if ( (kept) &&
         (popped) )
    {
        memset(kept,
               0x3C,
               100);

        D_TESTS_ARENA_CHECK(d_arena_pop_last(&arena,
                                             popped,
                                             40));

        unsigned char* const next = (unsigned char*)d_arena_allocate(&arena,
                                                                     200,
                                                                     8);

        D_TESTS_ARENA_CHECK(next != NULL);

        // the next allocation is written in full
        if (next)
        {
            memset(next,
                   0x77,
                   200);
        }

        D_TESTS_ARENA_CHECK(d_internal_tests_arena_holds(kept,
                                                         100,
                                                         0x3C));
        D_TESTS_ARENA_CHECK( (D_INTERNAL_MEM_REDZONE != 1) ||
                             (d_mem_redzone_verify(kept,
                                                   100)) );
    }

    d_arena_release(&arena);

    return;
}

#endif  // D_INTERNAL_ARENA_LAST_ALLOC


//==============================================================================
// 6.  THE REGIONS A RESET OR A REWIND KEEPS
//==============================================================================

#if (D_INTERNAL_ARENA_CHAIN == 1)

/**
 * @brief Whether an arena's chain is sound: its count, tail and capacity are
 *        the regions', its cursor is in the chain, no region is over-full,
 *        and every region after the cursor's is empty.
 *
 * @param[in] _arena  the arena; not `NULL`.
 * @return `true` when it is sound.
 */
static
bool
d_internal_tests_arena_chain_sound(
    const struct dj_arena* _arena
)
{
    const struct dj_arena_region* last     = NULL;
    dj_mem_size                   count    = 0;
    dj_mem_size                   capacity = 0;
    bool                          seen     = (_arena->head == NULL);
    bool                          ahead    = false;

    // every region, from the head; a chain that loops stops the walk
    for (const struct dj_arena_region* region = _arena->head;
         region;
         region = region->next)
    {
        // a loop, an over-full region, or a region ahead holding bytes
        if ( (count > 100000)                   ||
             (region->used > region->capacity)  ||
             ( (ahead) && (region->used != 0) ) )
        {
            return false;
        }

        // the regions after the cursor's are ahead of it
        if (region == _arena->current)
        {
            seen  = true;
            ahead = true;
        }

        count    = (dj_mem_size)(count + 1);
        capacity = (dj_mem_size)(capacity + region->capacity);
        last     = region;
    }

    return ( (seen)                           &&
             (count == _arena->region_count)  &&
             (last == _arena->tail)           &&
             (capacity == _arena->capacity) );
}

/*
d_internal_tests_arena_reuse_reset
  The regions a reset keeps serve the cycles after it: parsegen's loop.
  Tests the following:
  - twelve cycles of 64 blocks of 64 KiB, each followed by a reset, ask the
    source for nothing after the first cycle
  - the region count and the capacity after the last cycle are the first's
  - the chain is sound in every cycle
*/
static
void
d_internal_tests_arena_reuse_reset(void)
{
    struct dj_tests_arena_counter counter  = { { NULL, NULL }, 0 };
    struct dj_arena               arena    = { 0 };
    unsigned long                 allocs   = 0;
    dj_mem_size                   regions  = 0;
    dj_mem_size                   capacity = 0;

    D_TESTS_ARENA_CHECK(d_internal_tests_arena_open_counted(
                            &arena,
                            &counter,
                            0,
                            D_ARENA_GROWTH_EXPONENTIAL));

    // the same work in each cycle, and a reset after it
    for (int cycle = 0; cycle < 12; ++cycle)
    {
        D_TESTS_ARENA_CHECK(d_internal_tests_arena_fill(
                                &arena,
                                64,
                                64 * D_TESTS_ARENA_KIB));
        D_TESTS_ARENA_CHECK(d_internal_tests_arena_chain_sound(&arena));

        // the first cycle sets what every later one must match
        if (cycle == 0)
        {
            allocs   = counter.allocs;
            regions  = d_arena_region_count(&arena);
            capacity = d_arena_capacity(&arena);
        }

        d_arena_reset(&arena);
    }

    D_TESTS_ARENA_CHECK(counter.allocs == allocs);
    D_TESTS_ARENA_CHECK(d_arena_region_count(&arena) == regions);
    D_TESTS_ARENA_CHECK(d_arena_capacity(&arena) == capacity);

    d_arena_release(&arena);

    return;
}

/*
d_internal_tests_arena_reuse_budget
  A budget that holds one cycle holds every cycle.
  Tests the following:
  - twelve cycles of 4 MiB of work, each followed by a reset, are served
    under a 12 MiB budget; before the kept regions were reused, the arena
    was exhausted in the third cycle while empty
  - the capacity stays within the budget
*/
static
void
d_internal_tests_arena_reuse_budget(void)
{
    struct dj_tests_arena_counter counter = { { NULL, NULL }, 0 };
    struct dj_arena               arena   = { 0 };
    int                           served  = 0;

    D_TESTS_ARENA_CHECK(d_internal_tests_arena_open_counted(
                            &arena,
                            &counter,
                            12 * D_TESTS_ARENA_MIB,
                            D_ARENA_GROWTH_EXPONENTIAL));

    // the cycles, while each is served in full
    while ( (served < 12) &&
            (d_internal_tests_arena_fill(&arena,
                                         64,
                                         64 * D_TESTS_ARENA_KIB)) )
    {
        d_arena_reset(&arena);

        served++;
    }

    D_TESTS_ARENA_CHECK(served == 12);
    D_TESTS_ARENA_CHECK(d_arena_capacity(&arena) <= 12 * D_TESTS_ARENA_MIB);

    d_arena_release(&arena);

    return;
}

/*
d_internal_tests_arena_reuse_oversized
  A request larger than every kept region takes one new region, and the kept
regions still serve the requests after it.
  Tests the following:
  - the cycle with the large request asks the source at least once
  - the same cycle again asks it for nothing: the large region and the
    others are all reused
  - the chain is sound after each
*/
static
void
d_internal_tests_arena_reuse_oversized(void)
{
    struct dj_tests_arena_counter counter = { { NULL, NULL }, 0 };
    struct dj_arena               arena   = { 0 };
    unsigned long                 calls[3] = { 0, 0, 0 };

    D_TESTS_ARENA_CHECK(d_internal_tests_arena_open_counted(
                            &arena,
                            &counter,
                            0,
                            D_ARENA_GROWTH_EXPONENTIAL));

    // the first cycle without the large request, the next two with it
    for (int cycle = 0; cycle < 3; ++cycle)
    {
        const unsigned long before = counter.allocs;

        D_TESTS_ARENA_CHECK( (cycle == 0) ||
                             (d_arena_allocate(&arena,
                                               20 * D_TESTS_ARENA_MIB,
                                               0) != NULL) );
        D_TESTS_ARENA_CHECK(d_internal_tests_arena_fill(
                                &arena,
                                64,
                                64 * D_TESTS_ARENA_KIB));
        D_TESTS_ARENA_CHECK(d_internal_tests_arena_chain_sound(&arena));

        calls[cycle] = counter.allocs - before;

        d_arena_reset(&arena);
    }

    D_TESTS_ARENA_CHECK(calls[1] >= 1);
    D_TESTS_ARENA_CHECK(calls[2] == 0);

    d_arena_release(&arena);

    return;
}

/*
d_internal_tests_arena_reuse_fixed
  A fixed policy's regions are the configured size, however large one had to
be for a request, where the policy is a field of each arena.
  Tests the following:
  - after a region sized to a large request, the next region the arena
    takes is the configured size again, not the large one
*/
static
void
d_internal_tests_arena_reuse_fixed(void)
{
#if (D_INTERNAL_ARENA_GROWTH_RUNTIME == 1)
    struct dj_tests_arena_counter counter = { { NULL, NULL }, 0 };
    struct dj_arena               arena   = { 0 };

    D_TESTS_ARENA_CHECK(d_internal_tests_arena_open_counted(
                            &arena,
                            &counter,
                            0,
                            D_ARENA_GROWTH_FIXED));

    arena.next_bytes = 4096;

    D_TESTS_ARENA_CHECK(d_arena_allocate(&arena,
                                         1000,
                                         8) != NULL);
    D_TESTS_ARENA_CHECK(d_arena_allocate(&arena,
                                         100000,
                                         8) != NULL);
    D_TESTS_ARENA_CHECK(d_arena_allocate(&arena,
                                         4000,
                                         8) != NULL);
    D_TESTS_ARENA_CHECK(d_arena_region_count(&arena) == 3);
    D_TESTS_ARENA_CHECK( (arena.current != NULL) &&
                         (arena.current->capacity == 4096) );

    d_arena_release(&arena);
#else
    dj_internal_tests_arena_skipped++;
#endif  // D_INTERNAL_ARENA_GROWTH_RUNTIME

    return;
}

/*
d_internal_tests_arena_reuse_remaining
  What the arena reports about the next allocation stays an upper bound once
kept regions serve allocations: d_arena_remaining, and the as-source
max_size where it is built, for an arena with budget left that is smaller
than its kept regions.
  Tests the following:
  - after a reset, remaining is at least the largest request served without
    asking the source
  - so is max_size, which before was the budget left alone
*/
static
void
d_internal_tests_arena_reuse_remaining(void)
{
    struct dj_tests_arena_counter counter = { { NULL, NULL }, 0 };
    struct dj_arena               arena   = { 0 };
    dj_mem_size                   served  = 0;

    D_TESTS_ARENA_CHECK(d_internal_tests_arena_open_counted(
                            &arena,
                            &counter,
                            9 * D_TESTS_ARENA_MIB,
                            D_ARENA_GROWTH_EXPONENTIAL));
    D_TESTS_ARENA_CHECK(d_internal_tests_arena_fill(&arena,
                                                    64,
                                                    64 * D_TESTS_ARENA_KIB));

    d_arena_reset(&arena);

    const dj_mem_size   remaining = d_arena_remaining(&arena);
    const dj_mem_size   budget    = arena.max_bytes;
    const unsigned long before    = counter.allocs;

    // while it looks, the arena's budget is what it holds: it cannot grow
    arena.max_bytes = d_arena_capacity(&arena);

    // the largest of a falling series that is served without growing
    for (dj_mem_size ask = 8 * D_TESTS_ARENA_MIB;
         (ask > 0) && (served == 0);
         ask = (dj_mem_size)(ask / 10 * 9))
    {
        // served from the regions the arena holds: the answer
        if (d_arena_allocate(&arena,
                             ask,
                             0) != NULL)
        {
            served = ask;
        }

        d_arena_reset(&arena);
    }

    arena.max_bytes = budget;

    D_TESTS_ARENA_CHECK(counter.allocs == before);
    D_TESTS_ARENA_CHECK(served > 0);
    D_TESTS_ARENA_CHECK(remaining >= served);

#if ( (D_INTERNAL_ARENA_AS_SOURCE == 1) && \
      (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1) )
    const struct dj_mem_source source = d_arena_as_source(&arena);

    D_TESTS_ARENA_CHECK(d_mem_source_max_size(&source) >= served);
#endif  // D_INTERNAL_ARENA_AS_SOURCE, D_INTERNAL_MEM_SOURCE_MAX_SIZE

    d_arena_release(&arena);

    return;
}

#if (D_INTERNAL_ARENA_MARKS == 1)

/*
d_internal_tests_arena_reuse_rewind
  The regions a rewind keeps serve the bursts after it: what lr_tables.c's
counterexample loop and C++'s DArenaScope do.
  Tests the following:
  - twelve bursts of 64 blocks of 64 KiB, each rewound to one mark, ask the
    source for nothing after the first
  - what was allocated before the mark keeps every byte
  - the chain is sound in every burst
*/
static
void
d_internal_tests_arena_reuse_rewind(void)
{
    struct dj_tests_arena_counter counter = { { NULL, NULL }, 0 };
    struct dj_arena               arena   = { 0 };
    unsigned long                 allocs  = 0;

    D_TESTS_ARENA_CHECK(d_internal_tests_arena_open_counted(
                            &arena,
                            &counter,
                            0,
                            D_ARENA_GROWTH_EXPONENTIAL));

    unsigned char* const       kept = (unsigned char*)d_arena_allocate(&arena,
                                                                       1000,
                                                                       0);
    const struct dj_arena_mark mark = d_arena_mark_get(&arena);

    D_TESTS_ARENA_CHECK(kept != NULL);

    // the bytes before the mark are written, when there are any
    if (kept)
    {
        memset(kept,
               0x5A,
               1000);
    }

    // the same burst each time, and a rewind after it
    for (int burst = 0; burst < 12; ++burst)
    {
        D_TESTS_ARENA_CHECK(d_internal_tests_arena_fill(
                                &arena,
                                64,
                                64 * D_TESTS_ARENA_KIB));
        D_TESTS_ARENA_CHECK(d_internal_tests_arena_chain_sound(&arena));

        // the first burst sets the count every later one must match
        if (burst == 0)
        {
            allocs = counter.allocs;
        }

        D_TESTS_ARENA_CHECK(d_arena_rewind(&arena,
                                           mark) == D_MEM_OK);
        D_TESTS_ARENA_CHECK( (!kept) ||
                             (d_internal_tests_arena_holds(kept,
                                                           1000,
                                                           0x5A)) );
    }

    D_TESTS_ARENA_CHECK(counter.allocs == allocs);

    d_arena_release(&arena);

    return;
}

/**
 * @brief One cycle of marks two deep: an outer allocation and mark, then
 *        four inner allocations, each with a mark, a large burst and a
 *        rewind to it, then a rewind to the outer mark.
 *
 * @param[in,out] _arena  the arena; not `NULL`.
 * @return `true` when every allocation was served and every allocation made
 *         before a mark kept its bytes through the rewinds to it.
 */
static
bool
d_internal_tests_arena_nested_cycle(
    struct dj_arena* _arena
)
{
    unsigned char* const       outer = (unsigned char*)d_arena_allocate(
                                           _arena,
                                           300 * D_TESTS_ARENA_KIB,
                                           0);
    const struct dj_arena_mark first = d_arena_mark_get(_arena);
    bool                       held  = (outer != NULL);

    // the outer bytes, when there are any
    if (outer)
    {
        memset(outer,
               0x11,
               (size_t)(300 * D_TESTS_ARENA_KIB));
    }

    // four inner marks, each over a burst that is rewound
    for (int inner_at = 0; (held) && (inner_at < 4); ++inner_at)
    {
        unsigned char* const inner = (unsigned char*)d_arena_allocate(
                                         _arena,
                                         700 * D_TESTS_ARENA_KIB,
                                         0);

        // an inner allocation was refused
        if (!inner)
        {
            return false;
        }

        memset(inner,
               0x22,
               (size_t)(700 * D_TESTS_ARENA_KIB));

        const struct dj_arena_mark second = d_arena_mark_get(_arena);

        held = ( (d_arena_allocate(_arena,
                                   3 * D_TESTS_ARENA_MIB,
                                   0) != NULL)         &&
                 (d_arena_rewind(_arena,
                                 second) == D_MEM_OK)  &&
                 (d_internal_tests_arena_holds(
                      inner,
                      (size_t)(700 * D_TESTS_ARENA_KIB),
                      0x22))                           &&
                 (d_internal_tests_arena_chain_sound(_arena)) );
    }

    return ( (held)                                &&
             (d_arena_rewind(_arena,
                             first) == D_MEM_OK)   &&
             (d_internal_tests_arena_holds(outer,
                                           (size_t)(300 * D_TESTS_ARENA_KIB),
                                           0x11))  &&
             (d_internal_tests_arena_chain_sound(_arena)) );
}

/*
d_internal_tests_arena_reuse_nested
  Marks two deep inside a reset loop.
  Tests the following:
  - every allocation made before a mark keeps its bytes through the rewinds
    to it, and the chain stays sound
  - the cycles after the first ask the source for nothing
*/
static
void
d_internal_tests_arena_reuse_nested(void)
{
    struct dj_tests_arena_counter counter = { { NULL, NULL }, 0 };
    struct dj_arena               arena   = { 0 };
    unsigned long                 allocs  = 0;

    D_TESTS_ARENA_CHECK(d_internal_tests_arena_open_counted(
                            &arena,
                            &counter,
                            0,
                            D_ARENA_GROWTH_EXPONENTIAL));

    // eight cycles, a reset after each
    for (int cycle = 0; cycle < 8; ++cycle)
    {
        D_TESTS_ARENA_CHECK(d_internal_tests_arena_nested_cycle(&arena));

        // the first cycle sets the count every later one must match
        if (cycle == 0)
        {
            allocs = counter.allocs;
        }

        d_arena_reset(&arena);
    }

    D_TESTS_ARENA_CHECK(counter.allocs == allocs);

    d_arena_release(&arena);

    return;
}

#endif  // D_INTERNAL_ARENA_MARKS

#if (D_INTERNAL_ARENA_LAST_ALLOC == 1)

/*
d_internal_tests_arena_reuse_last
  Extending in place and popping work in a region the cursor reached after a
reset.
  Tests the following:
  - past the head, after a reset, the most recent allocation extends in
    place and is then popped
  - the chain is sound after both
*/
static
void
d_internal_tests_arena_reuse_last(void)
{
    struct dj_tests_arena_counter counter = { { NULL, NULL }, 0 };
    struct dj_arena               arena   = { 0 };

    D_TESTS_ARENA_CHECK(d_internal_tests_arena_open_counted(
                            &arena,
                            &counter,
                            0,
                            D_ARENA_GROWTH_EXPONENTIAL));
    D_TESTS_ARENA_CHECK(d_internal_tests_arena_fill(&arena,
                                                    64,
                                                    64 * D_TESTS_ARENA_KIB));

    d_arena_reset(&arena);

    D_TESTS_ARENA_CHECK(d_internal_tests_arena_fill(&arena,
                                                    4,
                                                    64 * D_TESTS_ARENA_KIB));

    void* const block = d_arena_allocate(&arena,
                                         4096,
                                         0);

    D_TESTS_ARENA_CHECK(block != NULL);
    D_TESTS_ARENA_CHECK(arena.current != arena.head);
    D_TESTS_ARENA_CHECK(d_arena_extend(&arena,
                                       block,
                                       4096,
                                       8192,
                                       0) == block);
    D_TESTS_ARENA_CHECK(d_arena_pop_last(&arena,
                                         block,
                                         8192));
    D_TESTS_ARENA_CHECK(d_internal_tests_arena_chain_sound(&arena));

    d_arena_release(&arena);

    return;
}

#endif  // D_INTERNAL_ARENA_LAST_ALLOC

#endif  // D_INTERNAL_ARENA_CHAIN


//==============================================================================
// 7.  A RANDOM WORKLOAD
//==============================================================================

#if ( (D_INTERNAL_ARENA_CHAIN == 1) && \
      (D_INTERNAL_ARENA_MARKS == 1) )

// dj_tests_arena_live
//   struct: one live allocation of the random workload, and the byte it was
// filled with.
struct dj_tests_arena_live
{
    unsigned char* bytes;  // the allocation
    size_t         count;  // its length
    unsigned char  tag;    // the byte it holds
};

// dj_tests_arena_random
//   struct: the random workload's state: its generator, its live
// allocations, and the marks it holds with how many allocations each found.
struct dj_tests_arena_random
{
    unsigned long long          state;          // xorshift state
    struct dj_tests_arena_live  live[4096];     // the live allocations
    int                         live_count;     // how many
    struct dj_arena_mark        marks[64];      // the marks held
    int                         mark_live[64];  // live count at each mark
    int                         mark_count;     // how many
    unsigned long               serial;         // allocations made
};

/**
 * @brief The workload's next random number.
 *
 * @param[in,out] _random  the workload; not `NULL`.
 * @return the number.
 */
static
unsigned long
d_internal_tests_arena_random_next(
    struct dj_tests_arena_random* _random
)
{
    _random->state ^= _random->state << 13;
    _random->state ^= _random->state >> 7;
    _random->state ^= _random->state << 17;

    return (unsigned long)(_random->state >> 11);
}

/**
 * @brief One allocation of the workload: mostly small, some to 64 KiB, a
 *        few to 2 MiB, each filled with a byte of its own.
 *
 * @param[in,out] _random  the workload; not `NULL`.
 * @param[in,out] _arena   the arena; not `NULL`.
 * @return `true` when the allocation was served.
 */
static
bool
d_internal_tests_arena_random_allocate(
    struct dj_tests_arena_random* _random,
    struct dj_arena*              _arena
)
{
    const unsigned long kind  =
        d_internal_tests_arena_random_next(_random) % 1000u;
    const unsigned long noise = d_internal_tests_arena_random_next(_random);
    const size_t        count = (kind < 700u)
        ? (size_t)(1u + (noise % 256u))
        : (kind < 990u)
            ? (size_t)(257u + (noise % (64u * 1024u)))
            : (size_t)(65536u + (noise % (2u * 1024u * 1024u)));
    unsigned char* const bytes = (unsigned char*)d_arena_allocate(
                                     _arena,
                                     (dj_mem_size)count,
                                     0);

    // the arena refused a request it must serve
    if (!bytes)
    {
        return false;
    }

    _random->serial++;

    struct dj_tests_arena_live* const live =
        &_random->live[_random->live_count];

    live->bytes = bytes;
    live->count = count;
    live->tag   = (unsigned char)(((_random->serial * 2654435761u) >> 13) |
                                  1u);

    memset(bytes,
           live->tag,
           count);

    _random->live_count++;

    return true;
}

/**
 * @brief Whether every live allocation of the workload keeps its bytes.
 *
 * @param[in] _random  the workload; not `NULL`.
 * @return `true` when none was overwritten.
 */
static
bool
d_internal_tests_arena_random_intact(
    const struct dj_tests_arena_random* _random
)
{
    // every live allocation, in the order it was made
    for (int at = 0; at < _random->live_count; ++at)
    {
        // another allocation overwrote this one
        if (!d_internal_tests_arena_holds(_random->live[at].bytes,
                                          _random->live[at].count,
                                          _random->live[at].tag))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief One step of the workload: an allocation, a mark, a rewind to the
 *        latest mark, or a reset.
 *
 * @param[in,out] _random  the workload; not `NULL`.
 * @param[in,out] _arena   the arena; not `NULL`.
 * @return `true` when the step did what it should.
 */
static
bool
d_internal_tests_arena_random_step(
    struct dj_tests_arena_random* _random,
    struct dj_arena*              _arena
)
{
    const unsigned long choice =
        d_internal_tests_arena_random_next(_random) % 1000u;

    // mostly allocations, while there is room to remember them
    if ( (choice < 900u) &&
         (_random->live_count < 4096) )
    {
        return d_internal_tests_arena_random_allocate(_random,
                                                      _arena);
    }

    // sometimes a mark, while there is room to hold it
    if ( (choice < 960u) &&
         (_random->mark_count < 64) )
    {
        _random->marks[_random->mark_count]     = d_arena_mark_get(_arena);
        _random->mark_live[_random->mark_count] = _random->live_count;
        _random->mark_count++;

        return true;
    }

    // sometimes a rewind to the latest mark, which forgets what came since
    if ( (choice < 995u) &&
         (_random->mark_count > 0) )
    {
        _random->mark_count--;
        _random->live_count = _random->mark_live[_random->mark_count];

        return (d_arena_rewind(_arena,
                               _random->marks[_random->mark_count]) ==
                D_MEM_OK);
    }

    d_arena_reset(_arena);

    _random->live_count = 0;
    _random->mark_count = 0;

    return true;
}

/*
d_internal_tests_arena_random
  A random workload of allocations, marks, rewinds and resets, with a fixed
seed, so every run is the same run.
  Tests the following:
  - every step does what it should, and every live allocation keeps its
    bytes
  - the chain is sound throughout
  - the capacity levels off: at the end it is within half again of what it
    was half way, where it once grew without bound
*/
static
void
d_internal_tests_arena_random(void)
{
    static struct dj_tests_arena_random workload = { 0 };
    struct dj_tests_arena_counter       counter  = { { NULL, NULL }, 0 };
    struct dj_arena                     arena    = { 0 };
    dj_mem_size                         at_half  = 0;
    bool                                held     = true;

    memset(&workload,
           0,
           sizeof(workload));

    workload.state = 0x9e3779b97f4a7c15ull;

    D_TESTS_ARENA_CHECK(d_internal_tests_arena_open_counted(
                            &arena,
                            &counter,
                            0,
                            D_ARENA_GROWTH_EXPONENTIAL));

    // the steps, while each holds; every 64th looks at everything
    for (int step = 0; (held) && (step < 20000); ++step)
    {
        held = d_internal_tests_arena_random_step(&workload,
                                                  &arena);

        // the periodic look
        if ( (held) &&
             ((step % 64) == 0) )
        {
            held = ( (d_internal_tests_arena_random_intact(&workload)) &&
                     (d_internal_tests_arena_chain_sound(&arena)) );
        }

        // the capacity half way, to compare the end with
        if (step == 10000)
        {
            at_half = d_arena_capacity(&arena);
        }
    }

    D_TESTS_ARENA_CHECK(held);
    D_TESTS_ARENA_CHECK(2 * d_arena_capacity(&arena) <= 3 * at_half);

    d_arena_release(&arena);

    return;
}

#endif  // D_INTERNAL_ARENA_CHAIN, D_INTERNAL_ARENA_MARKS


//==============================================================================
// 8.  THE RUN
//==============================================================================

/*
d_internal_tests_arena_reuse
  The reuse of the regions a reset or a rewind keeps: every section that
needs a chain, and the capabilities it uses where they are built.
  Tests the following:
  - the reset loop, the budget loop, the oversized request, the fixed
    policy and the remaining bytes
  - the rewind loop, nested marks and the random workload, where marks are
    built
  - extending and popping after a reset, where last-allocation tracking is
    built
*/
static
void
d_internal_tests_arena_reuse(void)
{
#if (D_INTERNAL_ARENA_CHAIN == 1)
    d_internal_tests_arena_reuse_reset();
    d_internal_tests_arena_reuse_budget();
    d_internal_tests_arena_reuse_oversized();
    d_internal_tests_arena_reuse_fixed();
    d_internal_tests_arena_reuse_remaining();
#else
    dj_internal_tests_arena_skipped++;
#endif  // D_INTERNAL_ARENA_CHAIN

#if ( (D_INTERNAL_ARENA_CHAIN == 1) && \
      (D_INTERNAL_ARENA_MARKS == 1) )
    d_internal_tests_arena_reuse_rewind();
    d_internal_tests_arena_reuse_nested();
    d_internal_tests_arena_random();
#else
    dj_internal_tests_arena_skipped++;
#endif  // D_INTERNAL_ARENA_CHAIN, D_INTERNAL_ARENA_MARKS

#if ( (D_INTERNAL_ARENA_CHAIN == 1) && \
      (D_INTERNAL_ARENA_LAST_ALLOC == 1) )
    d_internal_tests_arena_reuse_last();
#else
    dj_internal_tests_arena_skipped++;
#endif  // D_INTERNAL_ARENA_CHAIN, D_INTERNAL_ARENA_LAST_ALLOC

    return;
}

/*
d_internal_tests_arena_arrays
  Zeroed arrays and arrays that grow.
  Tests the following:
  - a zeroed array is zeroed, and a count of 0 gets one element, not NULL
  - a product that overflows gives NULL, for both calls
  - an array grown with nothing allocated between stays where it was, its
    kept elements kept and the rest zeroed
  - an array grown after another allocation moves, keeping its elements
  - an array with no storage yet gets some; a shrink is refused
*/
static
void
d_internal_tests_arena_arrays(void)
{
    struct dj_arena   arena = { 0 };
    const dj_mem_size huge  = (dj_mem_size)-1;

    D_TESTS_ARENA_CHECK(d_arena_init(&arena,
                                     NULL) == D_MEM_OK);

    unsigned char* const one =
        (unsigned char*)d_arena_allocate_zeroed_array(&arena,
                                                      0,
                                                      24,
                                                      8);

    D_TESTS_ARENA_CHECK(one != NULL);
    D_TESTS_ARENA_CHECK(d_internal_tests_arena_holds(one,
                                                   24,
                                                   0));
    D_TESTS_ARENA_CHECK(d_arena_allocate_zeroed_array(&arena,
                                                      huge,
                                                      2,
                                                      8) == NULL);

    unsigned char* array =
        (unsigned char*)d_arena_grow_array(&arena,
                                           NULL,
                                           0,
                                           0,
                                           4,
                                           8,
                                           8);

    D_TESTS_ARENA_CHECK(array != NULL);
    D_TESTS_ARENA_CHECK(d_internal_tests_arena_holds(array,
                                                   32,
                                                   0));
    memset(array,
           0x5A,
           32);

    unsigned char* const same =
        (unsigned char*)d_arena_grow_array(&arena,
                                           array,
                                           3,
                                           4,
                                           8,
                                           8,
                                           8);

    // in place where the arena tracks its last allocation
#if (D_INTERNAL_ARENA_LAST_ALLOC == 1)
    D_TESTS_ARENA_CHECK(same == array);
#endif  // D_INTERNAL_ARENA_LAST_ALLOC
    D_TESTS_ARENA_CHECK(same != NULL);
    D_TESTS_ARENA_CHECK(d_internal_tests_arena_holds(same,
                                                   24,
                                                   0x5A));
    D_TESTS_ARENA_CHECK(d_internal_tests_arena_holds(same + 24,
                                                   40,
                                                   0));
    D_TESTS_ARENA_CHECK(d_arena_allocate(&arena,
                                         16,
                                         8) != NULL);

    unsigned char* const moved =
        (unsigned char*)d_arena_grow_array(&arena,
                                           same,
                                           8,
                                           8,
                                           16,
                                           8,
                                           8);

    D_TESTS_ARENA_CHECK(moved != NULL);
    D_TESTS_ARENA_CHECK(moved != same);
    D_TESTS_ARENA_CHECK(d_internal_tests_arena_holds(moved,
                                                   24,
                                                   0x5A));
    D_TESTS_ARENA_CHECK(d_internal_tests_arena_holds(moved + 24,
                                                   104,
                                                   0));
    D_TESTS_ARENA_CHECK(d_arena_grow_array(&arena,
                                           moved,
                                           4,
                                           16,
                                           8,
                                           8,
                                           8) == NULL);
    D_TESTS_ARENA_CHECK(d_arena_grow_array(&arena,
                                           moved,
                                           4,
                                           16,
                                           huge,
                                           8,
                                           8) == NULL);

    d_arena_release(&arena);

    return;
}

/*
main
  Runs every section the configuration built, the buffer arena first since
it needs no heap, and reports.
*/
int
main(void)
{
    const bool heap = d_internal_tests_arena_heap_available();

    printf("arena harness: heap=%s  chain=%d  marks=%d  last=%d  stats=%d  "
           "redzone=%d  size_bits=%d\n",
           heap ? "yes" : "no",
           (int)D_INTERNAL_ARENA_CHAIN,
           (int)D_INTERNAL_ARENA_MARKS,
           (int)D_INTERNAL_ARENA_LAST_ALLOC,
           (int)D_INTERNAL_MEM_STATS,
           (int)D_INTERNAL_MEM_REDZONE,
           (int)D_INTERNAL_MEM_SIZE_BITS);

    d_internal_tests_arena_buffer();
    d_internal_tests_arena_refused();

    // the rest needs a heap
    if (heap)
    {
        d_internal_tests_arena_heap();
        d_internal_tests_arena_budget();
        d_internal_tests_arena_nested();
        d_internal_tests_arena_counting();
        d_internal_tests_arena_reuse();
        d_internal_tests_arena_arrays();

#if (D_INTERNAL_ARENA_LAST_ALLOC == 1)
        d_internal_tests_arena_pop_wide();
#else
        dj_internal_tests_arena_skipped++;
#endif  // D_INTERNAL_ARENA_LAST_ALLOC
    }
    else
    {
        printf("arena harness: no heap in this configuration; the heap "
               "sections are skipped\n");
    }

    printf("arena harness: %d section(s) skipped by configuration\n",
           dj_internal_tests_arena_skipped);

    // a failure is counted in the report and in the exit status
    if (dj_internal_tests_arena_fails != 0)
    {
        printf("ARENA: %d FAILURE(S)\n",
               dj_internal_tests_arena_fails);

        return 1;
    }

    printf("ARENA: all checks passed\n");

    return 0;
}
