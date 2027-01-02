/*******************************************************************************
* djinterp [memory]                                                     t_pool.c
*
*   Pool conformance harness. Covers all three release policies, generational
* handles, slot geometry, iteration and the block-table addressing, and runs
* the whole suite over a buffer-backed arena where no heap exists.
*
*   Build (from the repo root):
*     cc  src/djinterp/c/memory/mem_common.c \
*         src/djinterp/c/memory/mem_source.c \
*         src/djinterp/c/memory/arena.c \
*         src/djinterp/c/memory/pool.c \
*         src/djinterp/c/memory/test/t_pool.c -o t_pool
*   No -I is required: every include is repo-root relative.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/memory/test/t_pool.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <stdio.h>   // printf
#include <string.h>  // memset
// djinterp
#include "../../../../../inc/djinterp/c/memory/arena.h"  // the arena
#include "../../../../../inc/djinterp/c/memory/mem_common.h"  // dj_mem_size
#include "../../../../../inc/djinterp/c/memory/mem_source.h"  // dj_mem_source
#include "../../../../../inc/djinterp/c/memory/pool.h"  // the pool
#include "../../../../../inc/djinterp/config/c/memory/cfg_arena.h"  // D_INTERNAL_ARENA_*
#include "../../../../../inc/djinterp/config/c/memory/cfg_mem_common.h"  // D_INTERNAL_MEM_STRICT_ARGS
#include "../../../../../inc/djinterp/config/c/memory/cfg_pool.h"  // D_INTERNAL_POOL_*


/*   Pool conformance harness.
 *   Like the arena harness, this runs against ANY configuration: a policy the
 * build did not compile is skipped rather than failed, and a build with no
 * heap runs the whole thing over a buffer-backed arena instead.
 */

static int dj_internal_tests_fails   = 0;
static int dj_internal_tests_skipped = 0;

// D_TESTS_CHECK
//   macro: counts a condition that does not hold, says where, and goes on.
#define D_TESTS_CHECK(_cond)                                                   \
    do                                                                         \
    {                                                                          \
        if (!(_cond))                                                          \
        {                                                                      \
            printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #_cond);          \
            ++dj_internal_tests_fails;                                         \
        }                                                                      \
    } while (0)

/* a payload with a strict alignment and a recognisable shape */
struct dj_internal_tests_node
{
    double   value;
    void*    link;
    unsigned tag;
};

/*
d_internal_tests_exercise_basic
  The behaviour every policy shares: slots are distinct, aligned, writable,
and do not overlap.
*/
static
void
d_internal_tests_exercise_basic(
    struct dj_pool* _p,
    int             _count
)
{
    void* slots[128];  // filled before it is read
    int   i = 0;
    int   j = 0;

    if (_count > 128)
    {
        _count = 128;
    }

    for (i = 0; i < _count; ++i)
    {
        slots[i] = d_pool_acquire(_p);
        D_TESTS_CHECK(slots[i] != NULL);

        if (slots[i])
        {
            D_TESTS_CHECK(d_mem_is_aligned(slots[i], d_pool_slot_align(_p)));
            memset(
                slots[i],
                (unsigned char)(i + 1),
                sizeof(struct dj_internal_tests_node));
        }
    }

    D_TESTS_CHECK(d_pool_size(_p) == (dj_pool_index)_count);

    /* every slot is distinct, and every write survived every other write */
    for (i = 0; i < _count; ++i)
    {
        if (!slots[i])
        {
            continue;
        }

        D_TESTS_CHECK(((unsigned char*)slots[i])[0] == (unsigned char)(i + 1));
        D_TESTS_CHECK(((unsigned char*)slots[i])
                          [sizeof(struct dj_internal_tests_node) - 1] ==
                      (unsigned char)(i + 1));

        for (j = i + 1; j < _count; ++j)
        {
            D_TESTS_CHECK(slots[i] != slots[j]);
        }
    }

#if (D_INTERNAL_POOL_OWNS == 1)
    for (i = 0; i < _count; ++i)
    {
        if (slots[i])
        {
            D_TESTS_CHECK(d_pool_owns(_p, slots[i]));
        }
    }

    {
        char elsewhere[16];  // filled before it is read

        D_TESTS_CHECK(!d_pool_owns(_p, elsewhere));

        /* a pointer partway into a slot names no slot */
        if ((slots[0]) && (d_pool_slot_size(_p) > 1))
        {
            D_TESTS_CHECK(!d_pool_owns(_p, (char*)slots[0] + 1));
        }
    }
#endif

    return;
}

/*
d_internal_tests_monotonic
  A monotonic pool: it grows block by block, says that it cannot take a slot
back, and a reset gives every slot at once.
*/
static
void
d_internal_tests_monotonic(void)
{
    struct dj_pool        p;    // filled before it is read
    struct dj_pool_config cfg;  // filled before it is read
    void*                s = NULL;

    cfg = d_pool_config_default(sizeof(struct dj_internal_tests_node), 16);
    cfg.policy         = D_POOL_POLICY_MONOTONIC;
    cfg.slots_per_block = 8;

    D_TESTS_CHECK(d_pool_init(&p, &cfg) == D_MEM_OK);
    D_TESTS_CHECK(d_pool_capacity(&p) == 0);   /* nothing until asked */

    d_internal_tests_exercise_basic(&p, 40);
    D_TESTS_CHECK(d_pool_block_count(&p) >= 5);

    /* a monotonic pool says so rather than pretending to free */
    s = d_pool_at(&p, 0);
    D_TESTS_CHECK(s != NULL);
    D_TESTS_CHECK(d_pool_release_slot(&p, s) == D_MEM_ERR_UNSUPPORTED);
    D_TESTS_CHECK(d_pool_size(&p) == 40);

    /* reset returns everything at once and reuses the same storage */
    d_pool_reset(&p);
    D_TESTS_CHECK(d_pool_size(&p) == 0);
    D_TESTS_CHECK(d_pool_acquire(&p) == s);

    d_pool_release(&p);
    D_TESTS_CHECK(d_pool_capacity(&p) == 0);

    return;
}

/*
d_internal_tests_free_list
  A pool with a free list: a slot given back is the next one out, and a
foreign pointer or a second release is refused.
*/
static
void
d_internal_tests_free_list(void)
{
#if (D_INTERNAL_POOL_FREE_LIST == 1)
    struct dj_pool        p;    // filled before it is read
    struct dj_pool_config cfg;  // filled before it is read
    void*                a = NULL;
    void*                b = NULL;
    void*                c = NULL;
    dj_pool_index         cap;

    cfg = d_pool_config_default(sizeof(struct dj_internal_tests_node), 16);
    cfg.policy         = D_POOL_POLICY_FREE_LIST;
    cfg.slots_per_block = 16;

    D_TESTS_CHECK(d_pool_init(&p, &cfg) == D_MEM_OK);
    d_internal_tests_exercise_basic(&p, 32);

    cap = d_pool_capacity(&p);

    /* a released slot comes straight back, and the pool does not grow */
    a = d_pool_at(&p, 3);
    D_TESTS_CHECK(a != NULL);
    D_TESTS_CHECK(d_pool_release_slot(&p, a) == D_MEM_OK);
    D_TESTS_CHECK(d_pool_size(&p) == 31);

    b = d_pool_acquire(&p);
    D_TESTS_CHECK(b == a);
    D_TESTS_CHECK(d_pool_capacity(&p) == cap);

    /* release several, reacquire the same number, still no growth */
    {
        void* held[8];  // filled before it is read
        int   i = 0;

        for (i = 0; i < 8; ++i)
        {
            held[i] = d_pool_at(&p, (dj_pool_index)i);
            D_TESTS_CHECK(d_pool_release_slot(&p, held[i]) == D_MEM_OK);
        }

        D_TESTS_CHECK(d_pool_size(&p) == 24);

        for (i = 0; i < 8; ++i)
        {
            c = d_pool_acquire(&p);
            D_TESTS_CHECK(c != NULL);
        }

        D_TESTS_CHECK(d_pool_capacity(&p) == cap);
        D_TESTS_CHECK(d_pool_size(&p) == 32);
    }

    /* a foreign pointer is refused */
    {
        char elsewhere[64];  // filled before it is read

        D_TESTS_CHECK(d_pool_release_slot(&p, elsewhere) == D_MEM_ERR_FOREIGN);
    }

    /* a double free is caught where the check is compiled */
#if (D_INTERNAL_POOL_DOUBLE_FREE_CHECK == 1)
    a = d_pool_at(&p, 5);
    D_TESTS_CHECK(d_pool_release_slot(&p, a) == D_MEM_OK);
    D_TESTS_CHECK(d_pool_release_slot(&p, a) == D_MEM_ERR_RELEASED);
#else
    ++dj_internal_tests_skipped;
#endif

    d_pool_release(&p);
#else
    ++dj_internal_tests_skipped;
#endif

    return;
}

/*
d_internal_tests_generational
  A generational pool: a handle goes stale with its slot's release, whoever
has the slot next.
*/
static
void
d_internal_tests_generational(void)
{
#if (D_INTERNAL_POOL_GENERATIONAL == 1)
    struct dj_pool        p;         // filled before it is read
    struct dj_pool_config cfg;       // filled before it is read
    struct dj_pool_handle h1;        // filled before it is read
    struct dj_pool_handle h2;        // filled before it is read
    struct dj_pool_handle held[16];  // filled before it is read
    void*                s = NULL;
    int                  i = 0;

    cfg = d_pool_config_default(sizeof(struct dj_internal_tests_node), 16);
    cfg.policy         = D_POOL_POLICY_GENERATIONAL;
    cfg.slots_per_block = 8;

    D_TESTS_CHECK(d_pool_init(&p, &cfg) == D_MEM_OK);

    /* a handle resolves to writable, correctly aligned storage */
    D_TESTS_CHECK(d_pool_acquire_handle(&p, &h1) == D_MEM_OK);
    D_TESTS_CHECK(!d_pool_handle_is_null(h1));

    s = d_pool_resolve(&p, h1);
    D_TESTS_CHECK(s != NULL);
    D_TESTS_CHECK(d_mem_is_aligned(s, d_pool_slot_align(&p)));
    memset(s, 0x7C, sizeof(struct dj_internal_tests_node));

    /* THE POINT OF THE POLICY: a handle held across a release goes stale
       rather than silently naming the next occupant */
    D_TESTS_CHECK(d_pool_release_handle(&p, h1) == D_MEM_OK);
    D_TESTS_CHECK(d_pool_resolve(&p, h1) == NULL);
    D_TESTS_CHECK(!d_pool_handle_is_live(&p, h1));

    {
        void* out = (void*)1;

        D_TESTS_CHECK(d_pool_resolve_ex(&p, h1, &out) == D_MEM_ERR_STALE);
        D_TESTS_CHECK(out == NULL);
    }

    /* the reused slot is a different handle, at the same address */
    D_TESTS_CHECK(d_pool_acquire_handle(&p, &h2) == D_MEM_OK);
    D_TESTS_CHECK(h2.index == h1.index);
    D_TESTS_CHECK(h2.generation != h1.generation);
    D_TESTS_CHECK(d_pool_resolve(&p, h2) == s);
    D_TESTS_CHECK(d_pool_resolve(&p, h1) == NULL);

    /* releasing a stale handle is detected, not double-freed */
    D_TESTS_CHECK(d_pool_release_handle(&p, h1) == D_MEM_ERR_STALE);

    /* the null handle never resolves */
    D_TESTS_CHECK(d_pool_resolve(&p, d_pool_handle_null()) == NULL);

    /* a zeroed handle must not resolve to a never-used slot: this is why
       acquire advances the counter as well as release */
    {
        struct dj_pool_handle zeroed;  // filled before it is read

        memset(&zeroed, 0, sizeof(zeroed));
        D_TESTS_CHECK(d_pool_resolve(&p, zeroed) == NULL);
    }

    /* many handles at once, across several blocks, all distinct and live */
    for (i = 0; i < 16; ++i)
    {
        D_TESTS_CHECK(d_pool_acquire_handle(&p, &held[i]) == D_MEM_OK);
        s = d_pool_resolve(&p, held[i]);
        D_TESTS_CHECK(s != NULL);

        if (s)
        {
            memset(s, (unsigned char)i, sizeof(struct dj_internal_tests_node));
        }
    }

    for (i = 0; i < 16; ++i)
    {
        s = d_pool_resolve(&p, held[i]);
        D_TESTS_CHECK(s != NULL);

        if (s)
        {
            D_TESTS_CHECK(((unsigned char*)s)[0] == (unsigned char)i);
        }
    }

    /* reset must invalidate every outstanding handle */
    d_pool_reset(&p);

    for (i = 0; i < 16; ++i)
    {
        D_TESTS_CHECK(!d_pool_handle_is_live(&p, held[i]));
    }

    D_TESTS_CHECK(!d_pool_handle_is_live(&p, h2));

    d_pool_release(&p);
#else
    ++dj_internal_tests_skipped;
#endif

    return;
}

/*
d_internal_tests_ceiling_and_geometry
  A slot ceiling is hard, a stride and an alignment are known before a pool
is, and arguments no pool can have are refused.
*/
static
void
d_internal_tests_ceiling_and_geometry(void)
{
    struct dj_pool        p;    // filled before it is read
    struct dj_pool_config cfg;  // filled before it is read
    struct dj_mem_block   blk;  // filled before it is read
    int                  i = 0;

    /* a slot ceiling is hard */
    cfg = d_pool_config_default(32, 8);
    cfg.slots_per_block = 4;
    cfg.max_slots       = 10;

    D_TESTS_CHECK(d_pool_init(&p, &cfg) == D_MEM_OK);

    for (i = 0; i < 10; ++i)
    {
        D_TESTS_CHECK(d_pool_acquire(&p) != NULL);
    }

    D_TESTS_CHECK(d_pool_acquire_ex(&p, &blk) == D_MEM_ERR_EXHAUSTED);
    /* clamped, not rounded up to 12 */
    D_TESTS_CHECK(d_pool_capacity(&p) == 10);
    d_pool_release(&p);

    /* geometry is answerable before a pool exists, and agrees with one */
    {
        dj_mem_size stride;
        dj_mem_size align;

        stride = d_pool_stride_for(sizeof(struct dj_internal_tests_node), 16,
                                   D_POOL_POLICY_MONOTONIC);
        align  = d_pool_align_for(16, D_POOL_POLICY_MONOTONIC);

        D_TESTS_CHECK(stride >= sizeof(struct dj_internal_tests_node));
        D_TESTS_CHECK((stride % align) == 0);
        D_TESTS_CHECK(align >= 16);

        cfg = d_pool_config_default(sizeof(struct dj_internal_tests_node), 16);
        cfg.policy = D_POOL_POLICY_MONOTONIC;
        D_TESTS_CHECK(d_pool_init(&p, &cfg) == D_MEM_OK);
        D_TESTS_CHECK(d_pool_slot_align(&p) == align);
        d_pool_release(&p);
    }

    /* a one-byte slot still works, and the free list still fits in it */
    cfg = d_pool_config_default(1, 0);
    D_TESTS_CHECK(d_pool_init(&p, &cfg) == D_MEM_OK);

    {
        void* a = d_pool_acquire(&p);
        void* b = d_pool_acquire(&p);

        D_TESTS_CHECK(a && b);
        D_TESTS_CHECK(a != b);

#if (D_INTERNAL_POOL_FREE_LIST == 1)
        D_TESTS_CHECK(d_pool_release_slot(&p, a) == D_MEM_OK);
        D_TESTS_CHECK(d_pool_acquire(&p) == a);
#endif
    }

    d_pool_release(&p);

    /*   Malformed arguments are REPORTED here and ASSERTED under
       D_CFG_MEM_STRICT_ARGS, which is what that knob means - so a strict
       build cannot be asked to return from them. */
#if (D_INTERNAL_MEM_STRICT_ARGS == 0)
    /* a zero-sized slot is refused */
    cfg = d_pool_config_default(0, 0);
    D_TESTS_CHECK(d_pool_init(&p, &cfg) == D_MEM_ERR_INVALID);

    /* an alignment that is not a power of two is refused rather than raised
       to the configured floor, even when the floor would cover it */
    cfg = d_pool_config_default(16, 3);
    D_TESTS_CHECK(d_pool_init(&p, &cfg) == D_MEM_ERR_INVALID);

    /* an alignment above the ceiling is refused too */
    cfg = d_pool_config_default(16, (dj_mem_size)D_MEM_ALIGN_MAX * 2);
    D_TESTS_CHECK(d_pool_init(&p, &cfg) == D_MEM_ERR_INVALID);
#else
    ++dj_internal_tests_skipped;
#endif

    return;
}

/*
d_internal_tests_over_arena
  A pool whose every byte is an arena's, itself over a static array.
*/
static
void
d_internal_tests_over_arena(void)
{
#if (D_INTERNAL_ARENA_AS_SOURCE == 1)
    static char           buffer[262144];
    struct dj_arena        arena;  // filled before it is read
    struct dj_pool         p;      // filled before it is read
    struct dj_pool_config  cfg;    // filled before it is read

    /* an entire pool whose every byte came from a static array: no heap
       anywhere in this section, in any configuration */
    D_TESTS_CHECK(d_arena_init_buffer(&arena,
                                      buffer,
                                      (dj_mem_size)sizeof(buffer)) ==
                  D_MEM_OK);

    cfg = d_pool_config_default(sizeof(struct dj_internal_tests_node), 16);
    cfg.source          = d_arena_as_source(&arena);
    cfg.slots_per_block = 32;

    D_TESTS_CHECK(d_pool_init(&p, &cfg) == D_MEM_OK);
    d_internal_tests_exercise_basic(&p, 64);

#if (D_INTERNAL_ARENA_OWNS == 1)
    {
        void* s = d_pool_at(&p, 0);

        D_TESTS_CHECK(s != NULL);
        /* really from the static array */
        D_TESTS_CHECK(d_arena_owns(&arena, s));
    }
#endif

    d_pool_release(&p);
    d_arena_release(&arena);
#else
    ++dj_internal_tests_skipped;
#endif

    return;
}

/*
d_internal_tests_iteration
  A cursor visits every slot handed out once, in order, across blocks.
*/
static
void
d_internal_tests_iteration(void)
{
#if (D_INTERNAL_POOL_ITERATE == 1)
    struct dj_pool        p;       // filled before it is read
    struct dj_pool_config cfg;     // filled before it is read
    struct dj_pool_cursor cursor;  // filled before it is read
    dj_pool_index         seen;
    int                  i = 0;

    cfg = d_pool_config_default(sizeof(struct dj_internal_tests_node), 8);
    cfg.policy         = D_POOL_POLICY_MONOTONIC;
    cfg.slots_per_block = 5;   /* deliberately not a power of two */

    D_TESTS_CHECK(d_pool_init(&p, &cfg) == D_MEM_OK);

    for (i = 0; i < 23; ++i)
    {
        void* s = d_pool_acquire(&p);

        D_TESTS_CHECK(s != NULL);

        if (s)
        {
            memset(s, (unsigned char)i, sizeof(struct dj_internal_tests_node));
        }
    }

    /* the walk visits every handed-out slot exactly once, in index order,
       and crosses block boundaries correctly */
    seen   = 0;
    cursor = d_pool_first(&p);

    while (d_pool_cursor_valid(&p, &cursor))
    {
        void* s = d_pool_cursor_slot(&p, &cursor);

        D_TESTS_CHECK(s != NULL);
        D_TESTS_CHECK(s == d_pool_at(&p, seen));

        if (s)
        {
            D_TESTS_CHECK(((unsigned char*)s)[0] == (unsigned char)seen);
        }

        ++seen;
        d_pool_next(&p, &cursor);
    }

    D_TESTS_CHECK(seen == 23);

    d_pool_release(&p);
#else
    ++dj_internal_tests_skipped;
#endif

    return;
}

/*
main
  Every section this build and its heap can run; 1 when a check failed.
*/
int
main(void)
{
    struct dj_mem_source probe;  // filled before it is read
    void*               p = NULL;
    int                 heap = 0;

    probe = d_mem_source_default();
    p     = d_mem_source_allocate(&probe, 64, 0);
    heap  = (p != NULL);

    if (p)
    {
        d_mem_source_release(&probe, p, 64, 0);
    }

    printf("pool harness: heap=%s  free_list=%d  generational=%d  "
           "indexed=%d  index_bits=%d  gen_bits=%d\n",
           heap ? "yes" : "no",
           (int)D_INTERNAL_POOL_FREE_LIST,
           (int)D_INTERNAL_POOL_GENERATIONAL,
           (int)D_INTERNAL_POOL_INDEXED_LINKS,
           (int)D_INTERNAL_POOL_INDEX_BITS,
           (int)D_INTERNAL_POOL_GENERATION_BITS);

    /* this section needs no heap in any configuration */
    d_internal_tests_over_arena();

    if (!heap)
    {
        printf("pool harness: no heap in this configuration; "
               "heap sections skipped\n");
        printf(dj_internal_tests_fails ? "POOL: %d FAILURE(S)\n"
                                       : "POOL: all checks passed\n",
               dj_internal_tests_fails);

        return dj_internal_tests_fails ? 1 : 0;
    }

    d_internal_tests_monotonic();
    d_internal_tests_free_list();
    d_internal_tests_generational();
    d_internal_tests_ceiling_and_geometry();
    d_internal_tests_iteration();

    printf(
        "pool harness: %d section(s) skipped by configuration\n",
        dj_internal_tests_skipped);
    printf(dj_internal_tests_fails ? "POOL: %d FAILURE(S)\n"
                                   : "POOL: all checks passed\n",
           dj_internal_tests_fails);

    return dj_internal_tests_fails ? 1 : 0;
}
