/*******************************************************************************
* djinterp [test.sync]                                         test_concurrent.c
*
* The concurrent runs of test_concurrent.h.
*   Every run, pipeline or not, goes through one engine. It makes a block
* holding the run's starting line, its barrier (for a pipeline), a copy of
* the phases, and a slot per thread naming that thread's worker. Each thread
* runs a wrapper over its slot: it waits at the line, runs its worker unless
* the run was called off, and lets go of the block. The runner holds the
* block too, and lets go of it after collecting, so a thread that outlives a
* timed-out join keeps everything it touches.
*   The report's records are allocated before any thread starts, so a run
* whose workers ran never loses its report to a failed allocation.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/sync/test_concurrent.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.26
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/sync/test_concurrent.h"  // corresponding header

// std
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"                   // framework root
#include "../../../../../../inc/djinterp/c/sync/datomic.h"               // dj_atomic_int
#include "../../../../../../inc/djinterp/c/sync/dcoord.h"                // dj_start_line
#include "../../../../../../inc/djinterp/modules/test/c/test_clock.h"    // d_test_clock_real_ns
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_thread.h"  // the group
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_concurrent_options.h"  // dj_test_concurrent_options
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t, SIZE_MAX


// dj_test_concurrent_slot
//   struct: one thread's part of a run: the block, and the worker it runs.
struct dj_test_concurrent_slot
{
    struct dj_test_concurrent_block* block;    // the run's block
    dj_test_worker_fn                worker;   // the worker
    void*                            context;  // its context
    const char*                      name;     // borrowed
};

// dj_test_concurrent_block
//   struct: a run's shared block, counted between the runner and every
// thread started. `slots` and `phases` live in the same allocation, after
// it.
struct dj_test_concurrent_block
{
    dj_atomic_int                   refs;           // the holders
    dj_atomic_int                   called_off;     // workers must not run
    bool                            simultaneous;   // `line` is in use
    bool                            pipelined;      // `barrier` is in use
    struct dj_start_line            line;           // the mark
    struct dj_barrier               barrier;        // between phases
    size_t                          count;          // threads
    struct dj_test_concurrent_slot* slots;          // one a thread
    dj_test_phase_fn*               phases;         // the pipeline's
    size_t                          phase_count;    // how many
    void*                           phase_context;  // their context
    dj_test_release_fn              release;        // owns `owned`
    void*                           owned;          // given back last
};

/**
 * @brief Lets go of one reference to a run's block, giving back its line,
 *        its barrier and its memory with the last.
 *
 * @param[in,out] _block  the block.
 */
static void
d_internal_concurrent_release(
    struct dj_test_concurrent_block* _block
)
{
    // someone else still holds it
    if (d_atomic_fetch_sub_int(&_block->refs,
                               1) != 1)
    {
        return;
    }

    if (_block->simultaneous)
    {
        d_start_line_destroy(&_block->line);
    }

    if (_block->pipelined)
    {
        d_barrier_destroy(&_block->barrier);
    }

    if (_block->release != NULL)
    {
        _block->release(_block->owned);
    }

    free(_block);

    return;
}

/**
 * @brief Makes a run's block, with its slots and room for its phases.
 *
 * @param[in] _count         how many threads.
 * @param[in] _phase_count   how many phases; 0 for a run not pipelined.
 * @param[in] _simultaneous  whether the threads start on one mark.
 * @param[in] _pipelined     whether the threads meet at a barrier.
 * @return the block, holding one reference, the runner's; `NULL` when
 *         memory, the line or the barrier could not be had.
 */
static struct dj_test_concurrent_block*
d_internal_concurrent_make(
    size_t _count,
    size_t _phase_count,
    bool   _simultaneous,
    bool   _pipelined
)
{
    struct dj_test_concurrent_block* b         = NULL;
    size_t                           slot_size = sizeof(*b->slots);
    size_t                           head      = sizeof(*b);
    size_t                           tail      = 0u;

    // too many to count: each part within half of what is left, so their
    // sum is too
    if ( (_count > ((SIZE_MAX - head) / slot_size / 2u)) ||
         (_phase_count > ((SIZE_MAX - head) / sizeof(dj_test_phase_fn) /
                          2u)) )
    {
        return NULL;
    }

    tail = (_count * slot_size) + (_phase_count * sizeof(dj_test_phase_fn));
    b    = (struct dj_test_concurrent_block*)malloc(head + tail);

    // the memory was not there
    if (b == NULL)
    {
        return NULL;
    }

    d_atomic_init_int(&b->refs,
                      1);
    d_atomic_init_int(&b->called_off,
                      0);
    b->simultaneous  = false;
    b->pipelined     = false;
    b->count         = _count;
    b->slots         = (struct dj_test_concurrent_slot*)(void*)(b + 1);
    b->phases        = (dj_test_phase_fn*)(void*)(b->slots + _count);
    b->phase_count   = _phase_count;
    b->phase_context = NULL;
    b->release       = NULL;
    b->owned         = NULL;

    // the mark could not be made
    if ( (_simultaneous) &&
         (!d_start_line_init(&b->line,
                             _count)) )
    {
        free(b);

        return NULL;
    }

    b->simultaneous = _simultaneous;

    // the barrier could not be made
    if ( (_pipelined) &&
         (!d_barrier_init(&b->barrier,
                          _count,
                          NULL,
                          NULL)) )
    {
        d_internal_concurrent_release(b);

        return NULL;
    }

    b->pipelined = _pipelined;

    return b;
}

/**
 * @brief The worker every run's thread runs: waits at the mark, runs its
 *        slot's worker unless the run was called off, and lets go of the
 *        block.
 *
 * @param[in]     _id    the thread's id.
 * @param[in,out] _slot  its struct dj_test_concurrent_slot.
 * @return what the slot's worker returned; `true` when it did not run.
 */
static bool
d_internal_concurrent_wrap(
    size_t _id,
    void*  _slot
)
{
    struct dj_test_concurrent_slot*  slot  =
        (struct dj_test_concurrent_slot*)_slot;
    struct dj_test_concurrent_block* block = slot->block;
    bool                             ok    = true;

    if (block->simultaneous)
    {
        d_start_line_ready_and_go(&block->line);
    }

    if (d_atomic_load_int(&block->called_off) == 0)
    {
        ok = slot->worker(_id,
                          slot->context);
    }

    d_internal_concurrent_release(block);

    return ok;
}

/**
 * @brief A pipeline thread's worker: every phase in turn, a barrier after
 *        each; a failing phase leaves the barrier for good.
 *
 * @param[in]     _id     the thread's id.
 * @param[in,out] _block  the run's struct dj_test_concurrent_block.
 * @return `false` when a phase failed.
 */
static bool
d_internal_pipeline_worker(
    size_t _id,
    void*  _block
)
{
    struct dj_test_concurrent_block* block =
        (struct dj_test_concurrent_block*)_block;
    size_t                           p     = 0;

    for (p = 0; p < block->phase_count; ++p)
    {
        // this thread is out; the others go on without it
        if (!block->phases[p](_id,
                              p,
                              block->phase_context))
        {
            d_barrier_arrive_and_drop(&block->barrier);

            return false;
        }

        (void)d_barrier_arrive_and_wait(&block->barrier);
    }

    return true;
}

/**
 * @brief Fills a report from a group after its join: each record, the
 *        counts and the outcome.
 *
 * @param[in]     _group      the group.
 * @param[in]     _joined     whether every thread joined.
 * @param[in]     _wall_ns    the run's time.
 * @param[in,out] _report     the report, its records allocated.
 */
static void
d_internal_concurrent_collect(
    const struct dj_test_thread_group* _group,
    bool                               _joined,
    uint64_t                           _wall_ns,
    struct dj_test_concurrent_report*  _report
)
{
    size_t i = 0;

    _report->thread_count    = _group->count;
    _report->completed_count = 0u;
    _report->failed_count    = 0u;
    _report->surviving_count = 0u;
    _report->first_failure   = _group->count;
    _report->wall_ns         = _wall_ns;

    for (i = 0; i < _group->count; ++i)
    {
        const struct dj_test_thread*  t = &_group->threads[i];
        struct dj_test_thread_report* r = &_report->threads[i];

        r->id          = t->id;
        r->name        = t->name;
        r->final_state = d_test_thread_state(t);
        r->failed      = (r->final_state == D_TEST_THREAD_FAILED);
        r->elapsed_ns  = d_test_thread_elapsed_ns(t);

        if (r->final_state == D_TEST_THREAD_COMPLETED)
        {
            ++_report->completed_count;
        }

        if (r->failed)
        {
            ++_report->failed_count;

            if (_report->first_failure == _group->count)
            {
                _report->first_failure = i;
            }
        }

        if (d_test_thread_joinable(t))
        {
            ++_report->surviving_count;
        }
    }

    if (!_joined)
    {
        _report->outcome = D_TEST_CONCURRENT_TIMED_OUT;
    }
    else if (_report->failed_count != 0u)
    {
        _report->outcome = D_TEST_CONCURRENT_FAILED;
    }
    else if (_report->completed_count == _group->count)
    {
        _report->outcome = D_TEST_CONCURRENT_SUCCESS;
    }
    else
    {
        _report->outcome = D_TEST_CONCURRENT_UNKNOWN;
    }

    return;
}

/**
 * @brief Starts every thread of a group, each holding a reference to the
 *        block, stopping at the first that will not start.
 *
 * @param[in,out] _block  the block.
 * @param[in,out] _group  the group, a thread a slot.
 * @return `false` when one would not start.
 */
static bool
d_internal_concurrent_start(
    struct dj_test_concurrent_block* _block,
    struct dj_test_thread_group*     _group
)
{
    size_t i = 0;

    for (i = 0; i < _group->count; ++i)
    {
        (void)d_atomic_fetch_add_int(&_block->refs,
                                     1);

        // this one would not start: its reference back
        if (!d_test_thread_start(&_group->threads[i]))
        {
            (void)d_atomic_fetch_sub_int(&_block->refs,
                                         1);

            return false;
        }
    }

    return true;
}

/**
 * @brief Starts a thread a slot, releases them on the mark, joins them
 *        within the timeout, and fills the report; the runner's reference
 *        to the block is let go of either way.
 *
 * @param[in,out] _block       the block, its slots filled.
 * @param[in]     _timeout_ns  the join's timeout; 0 waits for ever.
 * @param[out]    _report      the report.
 * @return `false` when memory or a thread could not be had.
 */
static bool
d_internal_concurrent_go(
    struct dj_test_concurrent_block*  _block,
    uint64_t                          _timeout_ns,
    struct dj_test_concurrent_report* _report
)
{
    struct dj_test_thread_group group   = D_TEST_THREAD_GROUP_INIT;
    uint64_t                    started = 0u;
    bool                        made    = true;
    bool                        joined  = true;
    size_t                      i       = 0;

    _report->threads = (struct dj_test_thread_report*)malloc(
                           _block->count * sizeof(*_report->threads));

    // no room for the records
    if (_report->threads == NULL)
    {
        d_internal_concurrent_release(_block);

        return false;
    }

    for (i = 0; i < _block->count; ++i)
    {
        // no room for this thread
        if (d_test_thread_group_add(&group,
                                    i,
                                    _block->slots[i].name,
                                    d_internal_concurrent_wrap,
                                    &_block->slots[i]) == NULL)
        {
            made = false;

            break;
        }
    }

    started = (uint64_t)d_test_clock_real_ns();

    if (made)
    {
        made = d_internal_concurrent_start(_block,
                                           &group);
    }

    // called off: whoever is at the mark ends without working
    if (!made)
    {
        d_atomic_store_int(&_block->called_off,
                           1);
    }

    if ( (_block->simultaneous) &&
         (made) )
    {
        d_start_line_wait_then_signal(&_block->line);
    }
    else if (_block->simultaneous)
    {
        d_start_line_signal(&_block->line);
    }

    joined = d_test_thread_group_try_join_all_for(&group,
                                                  _timeout_ns);
    d_internal_concurrent_collect(&group,
                                  joined,
                                  (uint64_t)d_test_clock_real_ns() - started,
                                  _report);

    if (!made)
    {
        _report->outcome = D_TEST_CONCURRENT_NOT_STARTED;
    }

    d_test_thread_group_destroy(&group);
    d_internal_concurrent_release(_block);

    return made;
}

/**
 * @brief Says whether a run's options name a worker for every one of
 *        `_count` threads.
 *
 * @param[in] _options  the options.
 * @param[in] _count    the threads they make.
 * @return `false` for no thread, or a thread without a worker.
 */
static bool
d_internal_concurrent_valid(
    const struct dj_test_concurrent_options* _options,
    size_t                                   _count
)
{
    size_t i = 0;

    // no thread, or no worker
    if ( (_count == 0u) ||
         ( (_options->workers == NULL) &&
           (_options->worker == NULL) ) )
    {
        return false;
    }

    if (_options->workers != NULL)
    {
        for (i = 0; i < _count; ++i)
        {
            // a thread without a worker
            if (_options->workers[i].worker == NULL)
            {
                return false;
            }
        }
    }

    return true;
}


//==============================================================================
// 1.  THE REPORT
//==============================================================================

/*
d_test_concurrent_report_success
  Whether the outcome is success.
*/
bool
d_test_concurrent_report_success(
    const struct dj_test_concurrent_report* _report
)
{
    return ( (_report != NULL) &&
             (_report->outcome == D_TEST_CONCURRENT_SUCCESS) );
}

/*
d_test_concurrent_report_free
  The records given back, and the report reset.
*/
void
d_test_concurrent_report_free(
    struct dj_test_concurrent_report* _report
)
{
    // nothing to give back
    if (_report == NULL)
    {
        return;
    }

    free(_report->threads);

    _report->outcome         = D_TEST_CONCURRENT_NOT_STARTED;
    _report->thread_count    = 0u;
    _report->completed_count = 0u;
    _report->failed_count    = 0u;
    _report->surviving_count = 0u;
    _report->first_failure   = 0u;
    _report->wall_ns         = 0u;
    _report->threads         = NULL;

    return;
}


//==============================================================================
// 2.  THE RUN
//==============================================================================

/*
d_test_concurrent_run
  The options checked, a slot a thread filled, and the engine run.
*/
bool
d_test_concurrent_run(
    const struct dj_test_concurrent_options* _options,
    struct dj_test_concurrent_report*        _report
)
{
    struct dj_test_concurrent_block* block = NULL;
    size_t                           count = 0u;
    size_t                           i     = 0;

    // nowhere to report: an owned context goes back
    if (_report == NULL)
    {
        if ( (_options != NULL) &&
             (_options->release != NULL) )
        {
            _options->release(_options->context);
        }

        return false;
    }

    _report->outcome         = D_TEST_CONCURRENT_NOT_STARTED;
    _report->thread_count    = 0u;
    _report->completed_count = 0u;
    _report->failed_count    = 0u;
    _report->surviving_count = 0u;
    _report->first_failure   = 0u;
    _report->wall_ns         = 0u;
    _report->threads         = NULL;

    // nothing to run
    if (_options == NULL)
    {
        return false;
    }

    count = (_options->workers != NULL) ? _options->worker_count
                                        : _options->thread_count;

    block = d_internal_concurrent_valid(_options,
                                        count)
                ? d_internal_concurrent_make(count,
                                             0u,
                                             _options->simultaneous,
                                             false)
                : NULL;

    // refused, or the block could not be had: an owned context goes back
    if (block == NULL)
    {
        if (_options->release != NULL)
        {
            _options->release(_options->context);
        }

        return false;
    }

    block->release = _options->release;
    block->owned   = _options->context;

    for (i = 0; i < count; ++i)
    {
        struct dj_test_concurrent_slot* s = &block->slots[i];

        s->block = block;

        if (_options->workers != NULL)
        {
            s->worker  = _options->workers[i].worker;
            s->context = _options->workers[i].context;
            s->name    = _options->workers[i].name;
        }
        else
        {
            s->worker  = _options->worker;
            s->context = _options->context;
            s->name    = NULL;
        }
    }

    return d_internal_concurrent_go(block,
                                    _options->join_timeout_ns,
                                    _report);
}


//==============================================================================
// 3.  THE PATTERNS
//==============================================================================

/*
d_test_concurrent_run_simultaneous
  One worker, every thread, one mark.
*/
bool
d_test_concurrent_run_simultaneous(
    size_t                            _thread_count,
    dj_test_worker_fn                 _worker,
    void*                             _context,
    uint64_t                          _timeout_ns,
    struct dj_test_concurrent_report* _report
)
{
    struct dj_test_concurrent_options o = D_TEST_CONCURRENT_OPTIONS_INIT;

    o.thread_count    = _thread_count;
    o.worker          = _worker;
    o.context         = _context;
    o.join_timeout_ns = _timeout_ns;
    o.simultaneous    = true;

    return d_test_concurrent_run(&o,
                                 _report);
}

/*
d_test_concurrent_run_reader_writer
  A worker per thread: the readers first, then the writers.
*/
bool
d_test_concurrent_run_reader_writer(
    size_t                            _readers,
    size_t                            _writers,
    dj_test_worker_fn                 _reader,
    dj_test_worker_fn                 _writer,
    void*                             _context,
    uint64_t                          _timeout_ns,
    struct dj_test_concurrent_report* _report
)
{
    struct dj_test_concurrent_options o       =
        D_TEST_CONCURRENT_OPTIONS_INIT;
    struct dj_test_concurrent_worker* workers = NULL;
    size_t                            i       = 0;
    bool                              ran     = false;

    // no thread, or too many to count: the report of a run not started
    if ( ((_readers + _writers) == 0u)       ||
         (_readers > (SIZE_MAX - _writers))  ||
         ((_readers + _writers) > (SIZE_MAX / sizeof(*workers))) )
    {
        return d_test_concurrent_run(NULL,
                                     _report);
    }

    workers = (struct dj_test_concurrent_worker*)malloc(
                  (_readers + _writers) * sizeof(*workers));

    // the memory was not there
    if (workers == NULL)
    {
        return d_test_concurrent_run(NULL,
                                     _report);
    }

    for (i = 0; i < (_readers + _writers); ++i)
    {
        workers[i].worker  = (i < _readers) ? _reader
                                            : _writer;
        workers[i].context = _context;
        workers[i].name    = (i < _readers) ? "reader"
                                            : "writer";
    }

    o.workers         = workers;
    o.worker_count    = (_readers + _writers);
    o.join_timeout_ns = _timeout_ns;
    o.simultaneous    = true;

    ran = d_test_concurrent_run(&o,
                                _report);
    free(workers);

    return ran;
}

/*
d_test_pipeline_run
  A pipelined block, its phases copied in, every slot the pipeline worker,
and an owned context given back with the block.
*/
bool
d_test_pipeline_run(
    const struct dj_test_pipeline_options* _options,
    struct dj_test_concurrent_report*      _report
)
{
    struct dj_test_concurrent_block* block = NULL;
    size_t                           i     = 0;

    // nowhere to report, nothing to run, or phases missing: the report of a
    // run not started, and an owned context goes back
    if ( (_report == NULL)               ||
         (_options == NULL)              ||
         (_options->thread_count == 0u)  ||
         ( (_options->phases == NULL) &&
           (_options->phase_count != 0u) ) )
    {
        if ( (_options != NULL) &&
             (_options->release != NULL) )
        {
            _options->release(_options->context);
        }

        return d_test_concurrent_run(NULL,
                                     _report);
    }

    (void)d_test_concurrent_run(NULL,
                                _report);

    block = d_internal_concurrent_make(_options->thread_count,
                                       _options->phase_count,
                                       true,
                                       true);

    // the block could not be had: an owned context goes back
    if (block == NULL)
    {
        if (_options->release != NULL)
        {
            _options->release(_options->context);
        }

        return false;
    }

    if (_options->phase_count != 0u)
    {
        memcpy(block->phases,
               _options->phases,
               _options->phase_count * sizeof(*block->phases));
    }

    block->phase_context = _options->context;
    block->release       = _options->release;
    block->owned         = _options->context;

    for (i = 0; i < block->count; ++i)
    {
        block->slots[i].block   = block;
        block->slots[i].worker  = d_internal_pipeline_worker;
        block->slots[i].context = block;
        block->slots[i].name    = NULL;
    }

    return d_internal_concurrent_go(block,
                                    _options->join_timeout_ns,
                                    _report);
}
