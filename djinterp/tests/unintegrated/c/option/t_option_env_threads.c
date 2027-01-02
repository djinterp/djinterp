/*******************************************************************************
* djinterp [option]                                       t_option_env_threads.c
*
*   option_env's frames read while a thread changes them, under
* D_CFG_OPTION_THREADSAFE 1 (the sequence lock) or 2 (the mutex): a stress
* test, run plain and under ThreadSanitizer. Two writers rebind a root
* frame's settings, one by value and by statement, the other by value, so
* that changes meet changes; three readers read them through a child frame,
* each value checked against a form only a whole write gives, and each text
* a reader keeps checked again later, since nothing in an arena moves under
* a lock. The threads are dmutex.h's, so it runs wherever c/sync does.
*   Build, from the project's root, with c/sync's two units and c/text's two
* that option_env.c asks:
*     cc -std=c11 -D_XOPEN_SOURCE=700 -DD_CFG_OPTION_THREADSAFE=1 -I inc
*        src/djinterp/c/option/option_env.c
*        src/djinterp/c/option/option_env_registry.c
*        src/djinterp/c/option/option_set_common.c
*        src/djinterp/c/option/option_common.c src/djinterp/c/dstdlib.c
*        src/djinterp/c/text/float_text.c
*        src/djinterp/c/text/text_distance.c
*        src/djinterp/c/sync/datomic.c src/djinterp/c/sync/dmutex.c
*        tests/unintegrated/c/option/t_option_env_threads.c -pthread -lm
*
*
* requires:  C99 <--> C23
* path:      /tests/unintegrated/c/option/t_option_env_threads.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <math.h>    // floor
#include <stdio.h>   // printf, snprintf
#include <stdlib.h>  // exit, strtoll
#include <string.h>  // strcmp, strncmp
// djinterp
#include "../../../../inc/djinterp/c/option/option_env.h"  // option_env
#include "../../../../inc/djinterp/c/sync/datomic.h"       // the flags
#include "../../../../inc/djinterp/c/sync/dmutex.h"        // the threads

#if (D_CFG_OPTION_THREADSAFE == 0)
    #error "build with D_CFG_OPTION_THREADSAFE 1 or 2: 0 has no lock"
#endif

// D_TESTS_THREADS_WRITES
//   constant: the writer's changes.
#define D_TESTS_THREADS_WRITES   50000

// D_TESTS_THREADS_READERS
//   constant: the reader threads.
#define D_TESTS_THREADS_READERS  3

// D_TESTS_THREADS_SHIFT
//   constant: a count's two halves: k above, k again below.
#define D_TESTS_THREADS_SHIFT    20

// the schema: a count, a tag and a ratio
static const struct dj_option_env_var dj_internal_threads_schema[] =
{
    D_OPTION_ENV_INT("count",
                     0,
                     "a count, k twice"),
    D_OPTION_ENV_TEXT("tag",
                      "none",
                      "a tag, k twice"),
    D_OPTION_ENV_REAL("ratio",
                      0.5,
                      "a ratio")
};

enum
{
    D_TESTS_THREADS_COUNT = 0,
    D_TESTS_THREADS_TAG   = 1,
    D_TESTS_THREADS_RATIO = 2,
    D_TESTS_THREADS_VARS  = 3
};

// the root has room for every tag the writer binds, as nothing is reclaimed
D_OPTION_ENV_DECLARE(dj_tests_threads_root,
                     16,
                     8,
                     262144);

D_OPTION_ENV_DECLARE(dj_tests_threads_child,
                     8,
                     0,
                     64);

// dj_tests_threads_reader
//   struct: what a reader saw.
struct dj_tests_threads_reader
{
    unsigned long reads;    // the values read
    unsigned long wrong;    // the values no whole write gives
    unsigned long moved;    // the kept texts that changed
    unsigned long behind;   // the generations that went back
};

static struct dj_option_env           dj_internal_threads_root_env;
static struct dj_option_env           dj_internal_threads_child_env;
static struct dj_tests_threads_root   dj_internal_threads_root_storage;
static struct dj_tests_threads_child  dj_internal_threads_child_storage;
static struct dj_tests_threads_reader dj_internal_threads_readers[
                                          D_TESTS_THREADS_READERS];
static dj_atomic_int                  dj_internal_threads_done;
static dj_atomic_int                  dj_internal_threads_started;
static unsigned long                  dj_internal_threads_checks = 0u;
static unsigned long                  dj_internal_threads_failed = 0u;

/**
 * @brief Records a check.
 *
 * @param[in] _ok    whether it held.
 * @param[in] _what  what it checks.
 */
static
void
d_internal_threads_check(
    int         _ok,
    const char* _what
)
{
    ++dj_internal_threads_checks;

    // a failed check is counted and named
    if (!_ok)
    {
        ++dj_internal_threads_failed;
        printf("    FAILED: %s\n",
               _what);
    }

    return;
}

/**
 * @brief Whether a count is one a whole write gives: 0, or k above and k
 *        again below.
 *
 * @param[in] _count  the count.
 * @return 1 when it is.
 */
static
int
d_internal_threads_count_is_whole(
    int64_t _count
)
{
    return ( (_count >> D_TESTS_THREADS_SHIFT) ==
             (_count & ((1 << D_TESTS_THREADS_SHIFT) - 1)) ) ? 1 : 0;
}

/**
 * @brief Whether a tag is one a whole write gives: "none", or "tag-K-K".
 *
 * @param[in] _tag  the tag.
 * @return 1 when it is.
 */
static
int
d_internal_threads_tag_is_whole(
    const char* _tag
)
{
    long long first = 0;
    long long second = 0;
    char*     end = NULL;

    // a missing tag, or the default
    if ( (_tag == NULL) ||
         (strcmp(_tag,
                 "none") == 0) )
    {
        return (_tag != NULL) ? 1 : 0;
    }

    // "tag-", a number, "-", the same number, and the end
    if (strncmp(_tag,
                "tag-",
                4u) != 0)
    {
        return 0;
    }

    first = strtoll(_tag + 4,
                    &end,
                    10);

    // a dash after the first number
    if (*end != '-')
    {
        return 0;
    }

    second = strtoll(end + 1,
                     &end,
                     10);

    return ( (*end == '\0') &&
             (first == second) ) ? 1 : 0;
}

/**
 * @brief The writer: counts by value, by statement and by both, and a tag
 *        every eighth.
 *
 * @param[in] _unused  nothing.
 * @return D_THREAD_SUCCESS.
 */
static
dj_thread_result_t
d_internal_threads_write(
    void* _unused
)
{
    char statement[64] = { 0 };
    char tag[32] = { 0 };

    (void)_unused;

    // the readers are all reading before the first change
    while (d_atomic_load_int(&dj_internal_threads_started) <
           D_TESTS_THREADS_READERS)
    {
        d_thread_yield();
    }

    // each change a whole count, and now and then a tag
    for (int64_t k = 1; k <= D_TESTS_THREADS_WRITES; ++k)
    {
        const int64_t count = (k << D_TESTS_THREADS_SHIFT) | k;

        // by statement every fourth, by value otherwise
        if ((k % 4) == 0)
        {
            (void)snprintf(statement,
                           sizeof(statement),
                           "count=%lld",
                           (long long)count);
            (void)d_option_env_put(&dj_internal_threads_root_env,
                                   statement);
        }
        else
        {
            (void)d_option_env_set_int(&dj_internal_threads_root_env,
                                       0u,
                                       D_TESTS_THREADS_COUNT,
                                       count);
        }

        // a tag every eighth
        if ((k % 8) == 0)
        {
            const int length = snprintf(tag,
                                        sizeof(tag),
                                        "tag-%lld-%lld",
                                        (long long)k,
                                        (long long)k);

            (void)d_option_env_set_text_copy(&dj_internal_threads_root_env,
                                             0u,
                                             D_TESTS_THREADS_TAG,
                                             tag,
                                             (size_t)length);
        }
    }

    d_atomic_store_int(&dj_internal_threads_done,
                       1);

    return D_THREAD_SUCCESS;
}

/**
 * @brief The second writer: ratios, k and a quarter.
 *
 * @param[in] _unused  nothing.
 * @return D_THREAD_SUCCESS.
 */
static
dj_thread_result_t
d_internal_threads_write_ratio(
    void* _unused
)
{
    (void)_unused;

    // the readers are all reading before the first change
    while (d_atomic_load_int(&dj_internal_threads_started) <
           D_TESTS_THREADS_READERS)
    {
        d_thread_yield();
    }

    // each ratio k and a quarter
    for (int k = 1; k <= D_TESTS_THREADS_WRITES; ++k)
    {
        (void)d_option_env_set_real(&dj_internal_threads_root_env,
                                    0u,
                                    D_TESTS_THREADS_RATIO,
                                    (double)k + 0.25);
    }

    return D_THREAD_SUCCESS;
}

/**
 * @brief A reader: reads the count, the tag and the count's text through
 *        the child until the writer is done, and keeps one tag to look at
 *        again.
 *
 * @param[out] _seen  what it saw, a struct dj_tests_threads_reader.
 * @return D_THREAD_SUCCESS.
 */
static
dj_thread_result_t
d_internal_threads_read(
    void* _seen
)
{
    struct dj_tests_threads_reader* const seen = _seen;
    const struct dj_option_env* const     child =
        &dj_internal_threads_child_env;
    char                                  copy[32] = { 0 };
    char                                  text[32] = { 0 };
    const char*                           kept = NULL;
    uint32_t                              last = 0u;

    (void)d_atomic_fetch_add_int(&dj_internal_threads_started,
                                 1);

    // until the writer is done, and once more after
    do
    {
        const int64_t     count = d_option_env_int(child,
                                                   0u,
                                                   D_TESTS_THREADS_COUNT);
        const char* const tag = d_option_env_text(child,
                                                  0u,
                                                  D_TESTS_THREADS_TAG);
        const uint32_t    generation = d_option_env_generation(child);
        const double      ratio = d_option_env_real(child,
                                                    0u,
                                                    D_TESTS_THREADS_RATIO);

        (void)d_option_env_format(child,
                                  0u,
                                  D_TESTS_THREADS_COUNT,
                                  text,
                                  sizeof(text));
        seen->reads += 4u;

        // each value as a whole write gave it
        if ( (!d_internal_threads_count_is_whole(count))  ||
             (!d_internal_threads_tag_is_whole(tag))      ||
             ( (ratio != 0.5) &&
               (ratio - floor(ratio) != 0.25) )           ||
             (!d_internal_threads_count_is_whole(strtoll(text,
                                                       NULL,
                                                       10))) )
        {
            ++seen->wrong;
        }

        // a generation never goes back
        if (generation < last)
        {
            ++seen->behind;
        }

        last = generation;

        // the first tag past the default is kept, and copied
        if ( (kept == NULL)  &&
             (tag != NULL)   &&
             (strcmp(tag,
                     "none") != 0) )
        {
            kept = tag;
            (void)snprintf(copy,
                           sizeof(copy),
                           "%s",
                           tag);
        }

        // what was kept still reads as it did
        if ( (kept != NULL) &&
             (strcmp(kept,
                     copy) != 0) )
        {
            ++seen->moved;
        }
    }
    while (d_atomic_load_int(&dj_internal_threads_done) == 0);

    return D_THREAD_SUCCESS;
}

/**
 * @brief Starts one of the test's threads. Without any one of them the
 *        others would wait for it, or show nothing, so one that does not
 *        start ends the program.
 *
 * @param[out] _thread  receives the thread.
 * @param[in]  _run     what it runs.
 * @param[in]  _arg     what that is given.
 */
static
void
d_internal_threads_start(
    dj_thread_t*     _thread,
    dj_thread_func_t _run,
    void*            _arg
)
{
    // no thread, no test
    if (d_thread_create(_thread,
                        _run,
                        _arg) != D_MUTEX_SUCCESS)
    {
        printf("    FAILED: a thread did not start\n");
        exit(1);
    }

    return;
}

/*
main
  The frames, the threads, and what they saw.
*/
int
main(void)
{
    dj_thread_t writer;                            // filled before it is read
    dj_thread_t second;                            // filled before it is read
    dj_thread_t readers[D_TESTS_THREADS_READERS];  // filled before it is read
    char        want[32] = { 0 };

    printf("option_env under threads, D_CFG_OPTION_THREADSAFE %d\n",
           (int)D_CFG_OPTION_THREADSAFE);

    // a root over the schema, and a child that reads through it
    (void)D_OPTION_ENV_VIEW(&dj_internal_threads_root_env,
                            dj_internal_threads_root_storage);
    (void)d_option_env_declare_all(&dj_internal_threads_root_env,
                                   dj_internal_threads_schema,
                                   (uint32_t)D_TESTS_THREADS_VARS);
    (void)D_OPTION_ENV_VIEW(&dj_internal_threads_child_env,
                            dj_internal_threads_child_storage);
    (void)d_option_env_set_parent(&dj_internal_threads_child_env,
                                  &dj_internal_threads_root_env);
    d_atomic_init_int(&dj_internal_threads_done,
                      0);
    d_atomic_init_int(&dj_internal_threads_started,
                      0);

    // the readers first, then the writer
    for (int i = 0; i < D_TESTS_THREADS_READERS; ++i)
    {
        d_internal_threads_start(&readers[i],
                                 d_internal_threads_read,
                                 &dj_internal_threads_readers[i]);
    }

    d_internal_threads_start(&writer,
                             d_internal_threads_write,
                             NULL);
    d_internal_threads_start(&second,
                             d_internal_threads_write_ratio,
                             NULL);
    (void)d_thread_join(second,
                        NULL);
    (void)d_thread_join(writer,
                        NULL);

    // each reader read, and saw only whole values that stayed put
    for (int i = 0; i < D_TESTS_THREADS_READERS; ++i)
    {
        const struct dj_tests_threads_reader* const r =
            &dj_internal_threads_readers[i];

        (void)d_thread_join(readers[i],
                            NULL);
        printf("  reader %d: %lu reads\n",
               i,
               r->reads);
        d_internal_threads_check(r->reads > 0u,
                                 "a reader read");
        d_internal_threads_check(r->wrong == 0u,
                                 "every value read was a whole write's");
        d_internal_threads_check(r->moved == 0u,
                                 "a kept tag still read as it did");
        d_internal_threads_check(r->behind == 0u,
                                 "the generation never went back");
    }

    // the last write stands
    (void)snprintf(want,
                   sizeof(want),
                   "tag-%d-%d",
                   D_TESTS_THREADS_WRITES,
                   D_TESTS_THREADS_WRITES);
    d_internal_threads_check(d_option_env_int(&dj_internal_threads_child_env,
                                              0u,
                                              D_TESTS_THREADS_COUNT) ==
                             (((int64_t)D_TESTS_THREADS_WRITES <<
                               D_TESTS_THREADS_SHIFT) |
                              D_TESTS_THREADS_WRITES),
                             "the last count stands");
    d_internal_threads_check(
        strcmp(d_option_env_text(&dj_internal_threads_child_env,
                                 0u,
                                 D_TESTS_THREADS_TAG),
               want) == 0,
        "the last tag stands");
    d_internal_threads_check(d_option_env_real(&dj_internal_threads_child_env,
                                               0u,
                                               D_TESTS_THREADS_RATIO) ==
                             (double)D_TESTS_THREADS_WRITES + 0.25,
                             "the last ratio stands");

    printf("%lu checks, %lu failed\n",
           dj_internal_threads_checks,
           dj_internal_threads_failed);

    return (dj_internal_threads_failed == 0u) ? 0 : 1;
}
