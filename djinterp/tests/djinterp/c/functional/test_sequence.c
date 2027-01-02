/*******************************************************************************
* djinterp [functional]                                          test_sequence.c
*
*   Conformance for the tier 1 sequence operations: reverse, sorted, zip,
* flat_map, slice, distinct, the searches and the transducer stages. A
* standalone program.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/functional/test_sequence.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <stdio.h>   // printf
// djinterp
#include "../../../../inc/djinterp/c/functional/sequence.h"    // size_t
#include "../../../../inc/djinterp/c/functional/transducer.h"  // dj_transducer_stage
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // intmax_t


static size_t dj_internal_ck = 0;
static size_t dj_internal_ok = 0;

/**
 * @brief Records one check: counts it, and names it when it fails.
 *
 * @param[in] _condition  the check's outcome.
 * @param[in] _label      what was checked.
 */
static
void
ck(
    bool        _condition,
    const char* _label
)
{
    dj_internal_ck++;
    if (_condition)
    {
        dj_internal_ok++;
    }
    else
    {
        printf("    FAIL  %s\n",
               _label);
    }

    return;
}

/**
 * @brief A comparator: whether one intmax_t is below another.
 *
 * @param[in] _a        the first value.
 * @param[in] _b        the second value.
 * @param[in] _context  unused.
 * @return true if *_a < *_b.
 */
static
bool
lt(
    const void* _a,
    const void* _b,
    void*       _context
)
{
    (void)_context;

    return *(const intmax_t*)_a < *(const intmax_t*)_b;
}

/**
 * @brief An equality test for two intmax_t values.
 *
 * @param[in] _a        the first value.
 * @param[in] _b        the second value.
 * @param[in] _context  unused.
 * @return true if they are equal.
 */
static
bool
eq(
    const void* _a,
    const void* _b,
    void*       _context
)
{
    (void)_context;

    return *(const intmax_t*)_a == *(const intmax_t*)_b;
}

/**
 * @brief A predicate admitting even intmax_t values.
 *
 * @param[in] _element  the value.
 * @param[in] _context  unused.
 * @return true if the value is even.
 */
static
bool
even(
    const void* _element,
    void*       _context
)
{
    (void)_context;

    return (*(const intmax_t*)_element % 2) == 0;
}

/**
 * @brief A three-way comparator for intmax_t values.
 *
 * @param[in] _a        the first value.
 * @param[in] _b        the second value.
 * @param[in] _context  unused.
 * @return -1 if *_a < *_b, 1 if *_a > *_b, 0 if they are equal.
 */
static
int
cmp3(
    const void* _a,
    const void* _b,
    void*       _context
)
{
    (void)_context;
    intmax_t l = *(const intmax_t*)_a;
    intmax_t r = *(const intmax_t*)_b;

    return (l < r) ? -1 : ((l > r) ? 1 : 0);
}

/**
 * @brief A zipper adding two intmax_t values.
 *
 * @param[in]  _a        the first value.
 * @param[in]  _b        the second value.
 * @param[out] _out      receives the sum, an intmax_t.
 * @param[in]  _context  unused.
 * @return true.
 */
static
bool
add(
    const void* _a,
    const void* _b,
    void*       _out,
    void*       _context
)
{
    (void)_context;
    *(intmax_t*)_out = *(const intmax_t*)_a + *(const intmax_t*)_b;

    return true;
}

/**
 * @brief An expander writing its intmax_t twice.
 *
 * @param[in]  _element  the value.
 * @param[out] _out      receives the two copies.
 * @param[in]  _cap      the room in _out, in values.
 * @param[in]  _context  unused.
 * @return the number of values written: 2, or 0 when _out has room for fewer.
 */
static
size_t
dup_twice(
    const void* _element,
    void*       _out,
    size_t      _cap,
    void*       _context
)
{
    (void)_context;
    if (_cap < 2)
    {
        return 0;
    }

    ((intmax_t*)_out)[0] = *(const intmax_t*)_element;
    ((intmax_t*)_out)[1] = *(const intmax_t*)_element;

    return 2;
}

/*
main
  Runs the sequence conformance checks and reports the tally.

Parameter(s):
  none.
Return:
  0 if every check passed, or 1 otherwise.
*/
int
main(void)
{
    intmax_t a[8]     = {0};
    intmax_t b[8]     = {0};
    intmax_t o[32]    = {0};
    intmax_t seen[16] = {0};
    intmax_t scr[8]   = {0};
    printf("djinterp [functional] sequence conformance (tier 1 completion)\n");
    // reverse
    for (size_t i = 0; i < 5; i++)
    {
        a[i] = (intmax_t)i + 1;
    }
    d_reverse(a,
              5,
              sizeof(intmax_t));
    ck(( (a[0] == 5) &&
         (a[4] == 1) ),
       "reverse in place");
    d_reverse_into(a,
                   5,
                   sizeof(intmax_t),
                   o);
    ck(( (o[0] == 1) &&
         (o[4] == 5) ),
       "reverse_into leaves the source alone");
    ck(a[0] == 5,
       "reverse_into does not disturb the source");
    ck(d_reverse(a,
                 0,
                 sizeof(intmax_t)),
       "reverse of empty succeeds");
    // even length: an odd-length array hides an off-by-one at the midpoint
    for (size_t i = 0; i < 4; i++)
    {
        a[i] = (intmax_t)i + 1;
    }
    d_reverse(a,
              4,
              sizeof(intmax_t));
    ck(( (a[0] == 4)  &&
         (a[1] == 3)  &&
         (a[2] == 2)  &&
         (a[3] == 1) ),
       "reverse of an even-length array");
    for (size_t i = 0; i < 2; i++)
    {
        a[i] = (intmax_t)i + 1;
    }
    d_reverse(a,
              2,
              sizeof(intmax_t));
    ck(( (a[0] == 2) &&
         (a[1] == 1) ),
       "reverse of an adjacent pair");
    // sorted
    a[0] = 5;
    a[1] = 1;
    a[2] = 4;
    a[3] = 1;
    a[4] = 3;
    a[5] = 9;
    a[6] = 2;
    a[7] = 6;
    ck(!d_is_sorted(a,
                    8,
                    sizeof(intmax_t),
                    lt,
                    NULL),
       "unsorted reads unsorted");
    d_sorted(a,
             8,
             sizeof(intmax_t),
             lt,
             NULL);
    ck(d_is_sorted(a,
                   8,
                   sizeof(intmax_t),
                   lt,
                   NULL),
       "heapsort orders the array");
    ck(( (a[0] == 1)  &&
         (a[1] == 1)  &&
         (a[7] == 9) ),
       "heapsort keeps every element");
    ck(d_is_sorted(a,
                   0,
                   sizeof(intmax_t),
                   lt,
                   NULL),
       "empty is vacuously sorted");
    ck(d_is_sorted(a,
                   1,
                   sizeof(intmax_t),
                   lt,
                   NULL),
       "one element is vacuously sorted");
    // comparator bridge
    {
        struct dj_comparator_binding cb = {0};
        cb.compare = cmp3;
        cb.context = NULL;
        a[0] = 3;
        a[1] = 1;
        a[2] = 2;
        d_sorted(a,
                 3,
                 sizeof(intmax_t),
                 d_precedes_from_comparator,
                 &cb);
        ck(( (a[0] == 1) &&
             (a[2] == 3) ),
           "three-way comparator bridges to the bool ordering");
    }
    // zip
    for (size_t i = 0; i < 4; i++)
    {
        a[i] = (intmax_t)i;
        b[i] = (intmax_t)i * 10;
    }
    size_t n = d_zip(a,
                     sizeof(intmax_t),
                     b,
                     sizeof(intmax_t),
                     4,
                     o,
                     32);
    ck(( (n == 4)     &&
         (o[0] == 0)  &&
         (o[1] == 0)  &&
         (o[2] == 1)  &&
         (o[3] == 10) ),
       "zip concatenates the arms");
    n = d_zip(a,
              sizeof(intmax_t),
              b,
              sizeof(intmax_t),
              4,
              o,
              2);
    ck(n == 2,
       "zip stops at the capacity");
    n = d_zip_with(a,
                   sizeof(intmax_t),
                   b,
                   sizeof(intmax_t),
                   4,
                   o,
                   sizeof(intmax_t),
                   32,
                   add,
                   NULL);
    ck(( (n == 4)     &&
         (o[0] == 0)  &&
         (o[3] == 33) ),
       "zip_with combines without materialising pairs");
    // flat_map
    for (size_t i = 0; i < 3; i++)
    {
        a[i] = (intmax_t)i + 1;
    }
    n = d_flat_map(a,
                   3,
                   sizeof(intmax_t),
                   dup_twice,
                   NULL,
                   o,
                   sizeof(intmax_t),
                   32);
    ck(( (n == 6)     &&
         (o[0] == 1)  &&
         (o[1] == 1)  &&
         (o[5] == 3) ),
       "flat_map expands n to m");
    n = d_flat_map(a,
                   3,
                   sizeof(intmax_t),
                   dup_twice,
                   NULL,
                   o,
                   sizeof(intmax_t),
                   3);
    ck(n <= 3,
       "flat_map respects the capacity");
    // slice
    for (size_t i = 0; i < 8; i++)
    {
        a[i] = (intmax_t)i;
    }
    n = d_slice(a,
                8,
                sizeof(intmax_t),
                2,
                5,
                o,
                32);
    ck(( (n == 3)     &&
         (o[0] == 2)  &&
         (o[2] == 4) ),
       "slice copies the half-open range");
    ck(d_slice(a,
               8,
               sizeof(intmax_t),
               5,
               2,
               o,
               32) == 0,
       "an inverted slice yields nothing");
    ck(d_slice(a,
               8,
               sizeof(intmax_t),
               2,
               99,
               o,
               32) == 6,
       "slice clips to the array");
    // distinct
    {
        struct dj_distinct_state st = {0};
        a[0] = 1;
        a[1] = 2;
        a[2] = 1;
        a[3] = 3;
        a[4] = 2;
        a[5] = 3;
        d_distinct_state_init(&st,
                              seen,
                              16,
                              sizeof(intmax_t),
                              eq,
                              NULL);
        n = d_distinct(a,
                       6,
                       &st,
                       o,
                       32);
        ck(( (n == 3)     &&
             (o[0] == 1)  &&
             (o[1] == 2)  &&
             (o[2] == 3) ),
           "distinct keeps first occurrences");
        ck(n <= 6,
           "distinct never grows the stream");
    }
    // searches
    for (size_t i = 0; i < 6; i++)
    {
        a[i] = (intmax_t)i;
    }
    {
        size_t idx = 0;
        ck(( (d_index_of(a,
                         6,
                         sizeof(intmax_t),
                         even,
                         NULL,
                         &idx)) &&
             (idx == 0) ),
           "index_of finds the first");
        ck(( (d_last_index_of(a,
                              6,
                              sizeof(intmax_t),
                              even,
                              NULL,
                              &idx)) &&
             (idx == 4) ),
           "last_index_of finds the last");
        ck(*(intmax_t*)d_find_last(a,
                                   6,
                                   sizeof(intmax_t),
                                   even,
                                   NULL) == 4,
           "find_last returns the last match");
        a[0] = 1;
        a[1] = 3;
        a[2] = 5;
        ck(!d_index_of(a,
                       3,
                       sizeof(intmax_t),
                       even,
                       NULL,
                       &idx),
           "index_of reports absence");
        ck(d_find_last(a,
                       3,
                       sizeof(intmax_t),
                       even,
                       NULL) == NULL,
           "find_last reports absence");
    }
    // transducer stages
    {
        struct dj_transducer_stage st[2] = {0};
        for (size_t i = 0; i < 3; i++)
        {
            a[i] = (intmax_t)i + 1;
        }

        struct dj_flat_map_state fm = {0};

        d_flat_map_state_init(&fm,
                              dup_twice,
                              NULL,
                              scr,
                              8,
                              sizeof(intmax_t));
        st[0] = d_transducer_flat_map(&fm);

        size_t w = 0;

        d_transduce_into_array(st,
                               1,
                               a,
                               3,
                               sizeof(intmax_t),
                               o,
                               32,
                               &w);
        ck(w == 6,
           "flat_map stage expands in a chain");
        st[0] = d_transducer_flat_map(&fm);
        st[1] = d_transducer_take(4);
        w = 0;
        d_transduce_into_array(st,
                               2,
                               a,
                               3,
                               sizeof(intmax_t),
                               o,
                               32,
                               &w);
        ck(w == 4,
           "take bounds an expanding chain");

        struct dj_distinct_state ds = {0};

        d_distinct_state_init(&ds,
                              seen,
                              16,
                              sizeof(intmax_t),
                              eq,
                              NULL);
        st[0] = d_transducer_flat_map(&fm);
        st[1] = d_transducer_distinct(&ds);
        w = 0;
        d_transduce_into_array(st,
                               2,
                               a,
                               3,
                               sizeof(intmax_t),
                               o,
                               32,
                               &w);
        ck(w == 3,
           "distinct stage collapses the duplicates flat_map made");
    }
    printf("\n  %lu / %lu assertions passed\n",
           (unsigned long)dj_internal_ok,
           (unsigned long)dj_internal_ck);

    return (dj_internal_ok == dj_internal_ck) ? 0 : 1;
}
