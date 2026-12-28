/*******************************************************************************
* djinterp [test.sync]                                             test_stress.c
*
* The stress runs of test_stress.h.
*   Each run makes one block: the counts, a copy of a mix's kinds and their
* running weights, and what the threads run. The block is counted twice:
* once by the concurrent run, which owns it as its context and lets go of it
* after its last thread, and once by the stress run, which lets go of it
* after copying the counts into the report. Whichever is last frees it.
*   A mix's draws come from splitmix64, seeded with the run's seed and the
* thread's id mixed by the golden ratio, and are made uniform over the total
* weight by rejection; the kind is the first whose running weight passes the
* draw, found by binary search.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/sync/test_stress.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.26
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/sync/test_stress.h"  // corresponding header

// std
#include <limits.h>  // UINT_MAX
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"                       // framework root
#include "../../../../../../inc/djinterp/c/sync/datomic.h"                   // dj_atomic_size_t
#include "../../../../../../inc/djinterp/modules/test/c/test_clock.h"        // d_test_clock_real_ns
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_concurrent.h"  // the run
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_thread.h"      // dj_test_worker_fn
#include "../../../../../../inc/djinterp/c/util/dhash.h"                     // d_hash_splitmix64_next
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_concurrent_options.h"  // dj_test_concurrent_options
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_stress_options.h"  // dj_test_stress_options
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t, SIZE_MAX


// dj_test_stress_block
//   struct: a stress run's block. The arrays live in the same allocation,
// after it: the counts first, then the kinds, then the running weights.
struct dj_test_stress_block
{
    dj_atomic_int             refs;          // the run, and the stress run
    size_t                    thread_count;  // how many threads
    size_t                    iterations;    // fixed and mix: how many
    uint64_t                  duration_ns;   // timed: how long
    dj_test_stress_op_fn      operation;     // fixed and timed: the one
    void*                     context;       // its context
    uint64_t                  seed;          // mix: the seed
    dj_atomic_size_t*         per_thread;    // a count a thread
    dj_atomic_size_t*         per_kind;      // mix: a count a kind
    struct dj_test_stress_op* ops;           // mix: the kinds
    unsigned*                 running;       // mix: the running weights
    size_t                    op_count;      // mix: how many kinds
    dj_test_release_fn        release;       // owns `owned`
    void*                     owned;         // given back last
};

/**
 * @brief Lets go of one reference to a stress block, freeing it with the
 *        last, and giving back what it owns; the concurrent run calls it as
 *        its release.
 *
 * @param[in,out] _block  the struct dj_test_stress_block.
 */
static void
d_internal_stress_release(
    void* _block
)
{
    struct dj_test_stress_block* b = (struct dj_test_stress_block*)_block;

    // someone else still holds it
    if (d_atomic_fetch_sub_int(&b->refs,
                               1) != 1)
    {
        return;
    }

    if (b->release != NULL)
    {
        b->release(b->owned);
    }

    free(b);

    return;
}

/**
 * @brief Makes a stress block with room for its counts and, for a mix, its
 *        kinds; the counts start at 0 and the block holds two references.
 *
 * @param[in] _threads  how many threads.
 * @param[in] _kinds    how many kinds; 0 for a run that is not a mix.
 * @return the block; `NULL` when memory could not be had.
 */
static struct dj_test_stress_block*
d_internal_stress_make(
    size_t _threads,
    size_t _kinds
)
{
    struct dj_test_stress_block* b      = NULL;
    size_t                       counts = 0u;
    size_t                       kinds  = 0u;
    size_t                       i      = 0;

    // too many to count: each part within a quarter of what is left
    if ( (_threads > ((SIZE_MAX / 4u) / sizeof(dj_atomic_size_t))) ||
         (_kinds > ((SIZE_MAX / 4u) / sizeof(struct dj_test_stress_op))) )
    {
        return NULL;
    }

    counts = (_threads + _kinds) * sizeof(dj_atomic_size_t);
    kinds  = _kinds * (sizeof(struct dj_test_stress_op) + sizeof(unsigned));
    b      = (struct dj_test_stress_block*)malloc(sizeof(*b) + counts + kinds);

    // the memory was not there
    if (b == NULL)
    {
        return NULL;
    }

    d_atomic_init_int(&b->refs,
                      2);
    b->thread_count = _threads;
    b->iterations   = 0u;
    b->duration_ns  = 0u;
    b->operation    = NULL;
    b->context      = NULL;
    b->seed         = 0u;
    b->per_thread   = (dj_atomic_size_t*)(void*)(b + 1);
    b->per_kind     = b->per_thread + _threads;
    b->ops          = (struct dj_test_stress_op*)(void*)(b->per_kind +
                                                         _kinds);
    b->running      = (unsigned*)(void*)(b->ops + _kinds);
    b->op_count     = _kinds;
    b->release      = NULL;
    b->owned        = NULL;

    for (i = 0; i < (_threads + _kinds); ++i)
    {
        d_atomic_init_size(&b->per_thread[i],
                           0u);
    }

    return b;
}

/**
 * @brief A fixed run's worker: the operation `iterations` times, each
 *        counted once it succeeds.
 *
 * @param[in]     _id     the thread's id.
 * @param[in,out] _block  the struct dj_test_stress_block.
 * @return `false` when the operation failed.
 */
static bool
d_internal_stress_fixed(
    size_t _id,
    void*  _block
)
{
    struct dj_test_stress_block* b = (struct dj_test_stress_block*)_block;
    size_t                       i = 0;

    for (i = 0; i < b->iterations; ++i)
    {
        // this thread is done
        if (!b->operation(_id,
                          i,
                          b->context))
        {
            return false;
        }

        (void)d_atomic_fetch_add_size(&b->per_thread[_id],
                                      1u);
    }

    return true;
}

/**
 * @brief A timed run's worker: the operation over and over until
 *        `duration_ns` has passed since this thread began.
 *
 * @param[in]     _id     the thread's id.
 * @param[in,out] _block  the struct dj_test_stress_block.
 * @return `false` when the operation failed.
 */
static bool
d_internal_stress_timed(
    size_t _id,
    void*  _block
)
{
    struct dj_test_stress_block* b   = (struct dj_test_stress_block*)_block;
    uint64_t                     end =
        (uint64_t)d_test_clock_real_ns() + b->duration_ns;
    size_t                       i   = 0;

    while ((uint64_t)d_test_clock_real_ns() < end)
    {
        // this thread is done
        if (!b->operation(_id,
                          i,
                          b->context))
        {
            return false;
        }

        (void)d_atomic_fetch_add_size(&b->per_thread[_id],
                                      1u);
        ++i;
    }

    return true;
}

/**
 * @brief Draws a kind by weight: a uniform roll below the total weight, by
 *        rejection, then the first kind whose running weight passes it.
 *
 * @param[in]     _block  the block, its running weights made.
 * @param[in,out] _state  the thread's generator.
 * @return the kind's index.
 */
static size_t
d_internal_stress_pick(
    const struct dj_test_stress_block* _block,
    uint64_t*                          _state
)
{
    uint64_t total = (uint64_t)_block->running[_block->op_count - 1u];
    uint64_t limit = UINT64_MAX - (UINT64_MAX % total);
    uint64_t roll  = d_hash_splitmix64_next(_state);
    size_t   low   = 0u;
    size_t   high  = _block->op_count - 1u;

    // the top of the range would favour the low rolls
    while (roll >= limit)
    {
        roll = d_hash_splitmix64_next(_state);
    }

    roll %= total;

    while (low < high)
    {
        size_t mid = low + ((high - low) / 2u);

        if ((uint64_t)_block->running[mid] > roll)
        {
            high = mid;
        }
        else
        {
            low = mid + 1u;
        }
    }

    return low;
}

/**
 * @brief A mix's worker: `iterations` draws, each kind run and counted.
 *
 * @param[in]     _id     the thread's id.
 * @param[in,out] _block  the struct dj_test_stress_block.
 * @return `false` when a kind failed.
 */
static bool
d_internal_stress_chaos(
    size_t _id,
    void*  _block
)
{
    struct dj_test_stress_block* b     = (struct dj_test_stress_block*)_block;
    uint64_t                     state = b->seed ^
                                         ((uint64_t)_id *
                                          0x9E3779B97F4A7C15u);
    size_t                       i     = 0;

    for (i = 0; i < b->iterations; ++i)
    {
        size_t kind = d_internal_stress_pick(b,
                                             &state);

        // this thread is done
        if (!b->ops[kind].action(_id,
                                 i,
                                 b->ops[kind].context))
        {
            return false;
        }

        (void)d_atomic_fetch_add_size(&b->per_kind[kind],
                                      1u);
        (void)d_atomic_fetch_add_size(&b->per_thread[_id],
                                      1u);
    }

    return true;
}

/**
 * @brief Gives back an owned context of a run that will not start.
 *
 * @param[in] _release  the release; `NULL` for nothing owned.
 * @param[in] _owned    what it owns.
 * @return `false`, for the run's return.
 */
static bool
d_internal_stress_refuse(
    dj_test_release_fn _release,
    void*              _owned
)
{
    if (_release != NULL)
    {
        _release(_owned);
    }

    return false;
}

/**
 * @brief Clears a report to a run not started, its arrays none.
 *
 * @param[out] _report  the report.
 */
static void
d_internal_stress_clear(
    struct dj_test_stress_report* _report
)
{
    (void)d_test_concurrent_run(NULL,
                                &_report->run);
    _report->total_ops      = 0u;
    _report->ops_per_thread = NULL;
    _report->ops_per_kind   = NULL;
    _report->op_names       = NULL;
    _report->kind_count     = 0u;
    _report->wall_ns        = 0u;

    return;
}

/**
 * @brief Runs a filled block's worker on every thread, then copies the
 *        counts into the report; the stress run's reference to the block is
 *        let go of either way.
 *
 * @param[in,out] _block       the block.
 * @param[in]     _worker      the worker.
 * @param[in]     _timeout_ns  the join's timeout; 0 waits for ever.
 * @param[out]    _report      the report, cleared.
 * @return as d_test_concurrent_run; `false` too when the report's arrays
 *         could not be had.
 */
static bool
d_internal_stress_go(
    struct dj_test_stress_block*  _block,
    dj_test_worker_fn             _worker,
    uint64_t                      _timeout_ns,
    struct dj_test_stress_report* _report
)
{
    struct dj_test_concurrent_options o       = D_TEST_CONCURRENT_OPTIONS_INIT;
    uint64_t                          started = 0u;
    bool                              ran     = false;
    size_t                            i       = 0;

    _report->ops_per_thread = (size_t*)malloc(_block->thread_count *
                                              sizeof(size_t));
    _report->ops_per_kind   = (_block->op_count == 0u)
                                  ? NULL
                                  : (size_t*)malloc(_block->op_count *
                                                    sizeof(size_t));
    _report->op_names       = (_block->op_count == 0u)
                                  ? NULL
                                  : (const char**)malloc(_block->op_count *
                                                         sizeof(char*));

    // no room for the counts: both references go
    if ( (_report->ops_per_thread == NULL)                  ||
         ( (_block->op_count != 0u) &&
           ( (_report->ops_per_kind == NULL) ||
             (_report->op_names == NULL) ) ) )
    {
        d_test_stress_report_free(_report);
        d_internal_stress_release(_block);
        d_internal_stress_release(_block);

        return false;
    }

    o.thread_count    = _block->thread_count;
    o.worker          = _worker;
    o.context         = _block;
    o.join_timeout_ns = _timeout_ns;
    o.release         = d_internal_stress_release;

    started          = (uint64_t)d_test_clock_real_ns();
    ran              = d_test_concurrent_run(&o,
                                             &_report->run);
    _report->wall_ns = (uint64_t)d_test_clock_real_ns() - started;

    for (i = 0; i < _block->thread_count; ++i)
    {
        _report->ops_per_thread[i] = d_atomic_load_size(&_block->per_thread[i]);
        _report->total_ops        += _report->ops_per_thread[i];
    }

    for (i = 0; i < _block->op_count; ++i)
    {
        _report->ops_per_kind[i] = d_atomic_load_size(&_block->per_kind[i]);
        _report->op_names[i]     = _block->ops[i].name;
    }

    _report->kind_count = _block->op_count;
    d_internal_stress_release(_block);

    return ran;
}


//==============================================================================
// 1.  THE REPORT
//==============================================================================

/*
d_test_stress_report_success
  Whether the run beneath was a success.
*/
bool
d_test_stress_report_success(
    const struct dj_test_stress_report* _report
)
{
    return ( (_report != NULL) &&
             (d_test_concurrent_report_success(&_report->run)) );
}

/*
d_test_stress_ops_per_second
  The operations over the run's seconds.
*/
double
d_test_stress_ops_per_second(
    const struct dj_test_stress_report* _report
)
{
    // no run, or no time
    if ( (_report == NULL) ||
         (_report->wall_ns == 0u) )
    {
        return 0.0;
    }

    return ((double)_report->total_ops * 1.0e9) / (double)_report->wall_ns;
}

/*
d_test_stress_report_free
  The arrays given back, and the report cleared.
*/
void
d_test_stress_report_free(
    struct dj_test_stress_report* _report
)
{
    // nothing to give back
    if (_report == NULL)
    {
        return;
    }

    d_test_concurrent_report_free(&_report->run);
    free(_report->ops_per_thread);
    free(_report->ops_per_kind);
    free((void*)_report->op_names);
    d_internal_stress_clear(_report);

    return;
}


//==============================================================================
// 2.  THE RUNS
//==============================================================================

/*
d_test_stress_run
  A block with the operation and the count, and the fixed worker.
*/
bool
d_test_stress_run(
    const struct dj_test_stress_options* _options,
    struct dj_test_stress_report*        _report
)
{
    struct dj_test_stress_block* b = NULL;

    // no options
    if (_options == NULL)
    {
        if (_report != NULL)
        {
            d_internal_stress_clear(_report);
        }

        return false;
    }

    // nowhere to report: an owned context goes back
    if (_report == NULL)
    {
        return d_internal_stress_refuse(_options->release,
                                        _options->context);
    }

    d_internal_stress_clear(_report);

    // nothing to run: an owned context goes back
    if ( (_options->operation == NULL)   ||
         (_options->thread_count == 0u)  ||
         (_options->iterations == 0u) )
    {
        return d_internal_stress_refuse(_options->release,
                                        _options->context);
    }

    b = d_internal_stress_make(_options->thread_count,
                               0u);

    // the memory was not there: an owned context goes back
    if (b == NULL)
    {
        return d_internal_stress_refuse(_options->release,
                                        _options->context);
    }

    b->iterations = _options->iterations;
    b->operation  = _options->operation;
    b->context    = _options->context;
    b->release    = _options->release;
    b->owned      = _options->context;

    return d_internal_stress_go(b,
                                d_internal_stress_fixed,
                                _options->join_timeout_ns,
                                _report);
}

/*
d_test_stress_run_timed
  A block with the operation and the duration, and the timed worker; the
join waits the duration and the grace, or for ever with no grace.
*/
bool
d_test_stress_run_timed(
    const struct dj_test_timed_stress_options* _options,
    struct dj_test_stress_report*              _report
)
{
    struct dj_test_stress_block* b       = NULL;
    uint64_t                     timeout = 0u;

    // no options
    if (_options == NULL)
    {
        if (_report != NULL)
        {
            d_internal_stress_clear(_report);
        }

        return false;
    }

    // nowhere to report: an owned context goes back
    if (_report == NULL)
    {
        return d_internal_stress_refuse(_options->release,
                                        _options->context);
    }

    d_internal_stress_clear(_report);

    // nothing to run: an owned context goes back
    if ( (_options->operation == NULL)  ||
         (_options->thread_count == 0u) )
    {
        return d_internal_stress_refuse(_options->release,
                                        _options->context);
    }

    b = d_internal_stress_make(_options->thread_count,
                               0u);

    // the memory was not there: an owned context goes back
    if (b == NULL)
    {
        return d_internal_stress_refuse(_options->release,
                                        _options->context);
    }

    b->duration_ns = _options->duration_ns;
    b->operation   = _options->operation;
    b->context     = _options->context;
    b->release     = _options->release;
    b->owned       = _options->context;

    // the duration and the grace, no further than the clock goes
    if (_options->join_grace_ns != 0u)
    {
        timeout = (_options->duration_ns >
                   (UINT64_MAX - _options->join_grace_ns))
                      ? UINT64_MAX
                      : (_options->duration_ns + _options->join_grace_ns);
    }

    return d_internal_stress_go(b,
                                d_internal_stress_timed,
                                timeout,
                                _report);
}

/*
d_test_stress_run_chaos
  The kinds checked and copied, their running weights made, and the mix's
worker.
*/
bool
d_test_stress_run_chaos(
    const struct dj_test_chaos_options* _options,
    struct dj_test_stress_report*       _report
)
{
    struct dj_test_stress_block* b       = NULL;
    unsigned                     running = 0u;
    size_t                       i       = 0;

    // no options
    if (_options == NULL)
    {
        if (_report != NULL)
        {
            d_internal_stress_clear(_report);
        }

        return false;
    }

    // nowhere to report: what is owned goes back
    if (_report == NULL)
    {
        return d_internal_stress_refuse(_options->release,
                                        _options->owned);
    }

    d_internal_stress_clear(_report);

    // nothing to run: what is owned goes back
    if ( (_options->ops == NULL)         ||
         (_options->op_count == 0u)      ||
         (_options->thread_count == 0u)  ||
         (_options->iterations == 0u) )
    {
        return d_internal_stress_refuse(_options->release,
                                        _options->owned);
    }

    b = d_internal_stress_make(_options->thread_count,
                               _options->op_count);

    // the memory was not there: what is owned goes back
    if (b == NULL)
    {
        return d_internal_stress_refuse(_options->release,
                                        _options->owned);
    }

    b->release = _options->release;
    b->owned   = _options->owned;

    memcpy(b->ops,
           _options->ops,
           _options->op_count * sizeof(*b->ops));

    for (i = 0; i < b->op_count; ++i)
    {
        unsigned weight = (b->ops[i].weight == 0u) ? 1u
                                                   : b->ops[i].weight;

        // a kind with no action, or weights past counting: both
        // references go, and what is owned with them
        if ( (b->ops[i].action == NULL) ||
             (weight > (UINT_MAX - running)) )
        {
            d_internal_stress_release(b);
            d_internal_stress_release(b);

            return false;
        }

        running       += weight;
        b->running[i]  = running;
    }

    b->iterations = _options->iterations;
    b->seed       = _options->seed;

    return d_internal_stress_go(b,
                                d_internal_stress_chaos,
                                _options->join_timeout_ns,
                                _report);
}
