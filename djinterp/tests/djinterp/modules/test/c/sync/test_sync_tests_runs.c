/*******************************************************************************
* djinterp [test.sync]                                    test_sync_tests_runs.c
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/sync/test_sync_tests_runs.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_sync_tests.h"  // corresponding header

// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strcmp
// djinterp
#include "../../../../../../inc/djinterp/c/sync/datomic.h"  // dj_atomic_int
#include "../../../../../../inc/djinterp/c/sync/dcoord.h"   // dj_gate, dj_latch


// dj_internal_tests_sync_run_hold
//   struct: what the held worker of a run waits at, and says it is done by.
struct dj_internal_tests_sync_run_hold
{
    struct dj_gate  gate;  // opened to let the worker go
    struct dj_latch done;  // counted down as it ends
};

// dj_internal_tests_sync_phases
//   struct: a pipeline's shared record: how many threads ended each phase,
// whether any began a phase early, and which thread fails, if any.
struct dj_internal_tests_sync_phases
{
    dj_atomic_int ended[3];   // threads past each phase
    dj_atomic_int early;      // phases begun before the last one ended
    size_t        threads;    // how many threads
    size_t        failing;    // the thread whose phase 0 fails; or past
                              // `threads` for none
};

// dj_internal_tests_sync_kinds
//   struct: which ids the readers and the writers ran with.
struct dj_internal_tests_sync_kinds
{
    dj_atomic_int reader_ids;  // one bit an id
    dj_atomic_int writer_ids;  // one bit an id
};

// dj_internal_tests_sync_owned
//   struct: a context a run or a pipeline owns: its held worker's gate and
// latch, and how many times it was given back.
struct dj_internal_tests_sync_owned
{
    // thread 0 waits here
    struct dj_internal_tests_sync_run_hold hold;
    // counted down by the release
    struct dj_latch                        released;
    // the releases
    dj_atomic_int                          releases;
};

/*
d_internal_tests_sync_run_bump
  Adds 1000 to the shared count, one at a time.
*/
static bool
d_internal_tests_sync_run_bump(
    size_t _id,
    void*  _count
)
{
    int i = 0;

    (void)_id;

    for (i = 0; i < 1000; ++i)
    {
        (void)d_atomic_fetch_add_int((dj_atomic_int*)_count,
                                     1);
    }

    return true;
}

/*
d_internal_tests_sync_run_fail_two
  Fails for id 2.
*/
static bool
d_internal_tests_sync_run_fail_two(
    size_t _id,
    void*  _context
)
{
    (void)_context;

    return (_id != 2u);
}

/*
d_internal_tests_sync_run_held
  Thread 0 waits at the gate, then says it is done; every other thread
completes at once.
*/
static bool
d_internal_tests_sync_run_held(
    size_t _id,
    void*  _hold
)
{
    struct dj_internal_tests_sync_run_hold*
    hold = (struct dj_internal_tests_sync_run_hold*)_hold;

    // not the held one
    if (_id != 0u)
    {
        return true;
    }

    d_gate_wait(&hold->gate);
    d_latch_count_down(&hold->done,
                       1u);

    return true;
}

/*
d_internal_tests_sync_reader
  Records its id as a reader's.
*/
static bool
d_internal_tests_sync_reader(
    size_t _id,
    void*  _kinds
)
{
    (void)d_atomic_fetch_or_int(
        &((struct dj_internal_tests_sync_kinds*)_kinds)->reader_ids,
        (int)(1u << _id));

    return true;
}

/*
d_internal_tests_sync_writer
  Records its id as a writer's.
*/
static bool
d_internal_tests_sync_writer(
    size_t _id,
    void*  _kinds
)
{
    (void)d_atomic_fetch_or_int(
        &((struct dj_internal_tests_sync_kinds*)_kinds)->writer_ids,
        (int)(1u << _id));

    return true;
}

/*
d_internal_tests_sync_phase
  Every phase: notes if the last phase had not ended on every thread, fails
phase 0 on the failing thread, and counts itself past this phase.
*/
static bool
d_internal_tests_sync_phase(
    size_t _id,
    size_t _phase,
    void*  _record
)
{
    struct dj_internal_tests_sync_phases*
    r = (struct dj_internal_tests_sync_phases*)_record;
    size_t                                expected = r->threads;

    // a failing thread never ends phase 0, so no phase counts it
    if (r->failing < r->threads)
    {
        expected = r->threads - 1u;
    }

    // the last phase had not ended everywhere
    if ( (_phase > 0u) &&
         ((size_t)d_atomic_load_int(&r->ended[_phase - 1u]) < expected) )
    {
        (void)d_atomic_fetch_add_int(&r->early,
                                     1);
    }

    // this thread fails
    if ( (_phase == 0u) &&
         (_id == r->failing) )
    {
        return false;
    }

    (void)d_atomic_fetch_add_int(&r->ended[_phase],
                                 1);

    return true;
}

/*
d_internal_tests_sync_owned_release
  Gives back an owned context: counts the release, and says it happened.
*/
static void
d_internal_tests_sync_owned_release(
    void* _owned
)
{
    struct dj_internal_tests_sync_owned*
    owned = (struct dj_internal_tests_sync_owned*)_owned;

    (void)d_atomic_fetch_add_int(&owned->releases,
                                 1);
    d_latch_count_down(&owned->released,
                       1u);

    return;
}

/*
d_internal_tests_sync_owned_held
  As d_internal_tests_sync_run_held, on an owned context.
*/
static bool
d_internal_tests_sync_owned_held(
    size_t _id,
    void*  _owned
)
{
    return d_internal_tests_sync_run_held(
               _id,
               &((struct dj_internal_tests_sync_owned*)_owned)->hold);
}

/*
d_internal_tests_sync_owned_phase
  A pipeline's one phase on an owned context: thread 0 is held, as
d_internal_tests_sync_owned_held holds it.
*/
static bool
d_internal_tests_sync_owned_phase(
    size_t _id,
    size_t _phase,
    void*  _owned
)
{
    (void)_phase;

    return d_internal_tests_sync_owned_held(_id,
                                            _owned);
}

/*
d_internal_tests_sync_owned_init
  A closed gate, a latch for the held thread and one for the release, and no
release yet.
*/
static bool
d_internal_tests_sync_owned_init(
    struct dj_internal_tests_sync_owned* _owned
)
{
    d_atomic_init_int(&_owned->releases,
                      0);

    return ( (d_gate_init(&_owned->hold.gate))  &&
             (d_latch_init(&_owned->hold.done,
                           1u))                 &&
             (d_latch_init(&_owned->released,
                           1u)) );
}

/*
d_internal_tests_sync_owned_free
  Gives back the gate and the latches.
*/
static void
d_internal_tests_sync_owned_free(
    struct dj_internal_tests_sync_owned* _owned
)
{
    d_latch_destroy(&_owned->released);
    d_latch_destroy(&_owned->hold.done);
    d_gate_destroy(&_owned->hold.gate);

    return;
}

/*
d_internal_tests_sync_phases_init
  No phase ended, none begun early.
*/
static void
d_internal_tests_sync_phases_init(
    struct dj_internal_tests_sync_phases* _record,
    size_t                      _threads,
    size_t                      _failing
)
{
    size_t p = 0;

    for (p = 0; p < 3u; ++p)
    {
        d_atomic_init_int(&_record->ended[p],
                          0);
    }

    d_atomic_init_int(&_record->early,
                      0);
    _record->threads = _threads;
    _record->failing = _failing;

    return;
}

/*
d_tests_test_sync_run_counts
  Tests the following:
  - eight threads of one worker all complete: the run is a success
  - the shared count is eight thousand, so every worker ran whole
  - the counts agree: eight run, eight completed, none failed or living on
  - the records keep the ids in order, each completed
*/
bool
d_tests_test_sync_run_counts(void)
{
    struct dj_test_concurrent_report r     = D_TEST_CONCURRENT_REPORT_INIT;
    dj_atomic_int                    count;
    size_t                           i     = 0;

    d_atomic_init_int(&count,
                      0);

    D_TEST_REQUIRE(d_test_concurrent_run_simultaneous(
                       8u,
                       d_internal_tests_sync_run_bump,
                       (void*)&count,
                       10000000000u,
                       &r));
    D_TEST_EXPECT(d_test_concurrent_report_success(&r));
    D_TEST_EXPECT(d_atomic_load_int(&count) == 8000);
    D_TEST_EXPECT(r.thread_count == 8u);
    D_TEST_EXPECT(r.completed_count == 8u);
    D_TEST_EXPECT(r.failed_count == 0u);
    D_TEST_EXPECT(r.surviving_count == 0u);
    D_TEST_EXPECT(r.first_failure == 8u);

    for (i = 0; i < r.thread_count; ++i)
    {
        D_TEST_EXPECT(r.threads[i].id == i);
        D_TEST_EXPECT(r.threads[i].final_state == D_TEST_THREAD_COMPLETED);
    }

    d_test_concurrent_report_free(&r);
    D_TEST_EXPECT(r.threads == NULL);
    D_TEST_EXPECT(r.outcome == D_TEST_CONCURRENT_NOT_STARTED);

    return true;
}

/*
d_tests_test_sync_run_failure
  Tests the following:
  - one failing worker of five makes the run failed, not a success
  - it is counted, and it is the first failure, at index 2
  - its record says failed; the others completed
*/
bool
d_tests_test_sync_run_failure(void)
{
    struct dj_test_concurrent_options o = D_TEST_CONCURRENT_OPTIONS_INIT;
    struct dj_test_concurrent_report  r = D_TEST_CONCURRENT_REPORT_INIT;

    o.thread_count    = 5u;
    o.worker          = d_internal_tests_sync_run_fail_two;
    o.join_timeout_ns = 10000000000u;

    D_TEST_REQUIRE(d_test_concurrent_run(&o,
                                         &r));
    D_TEST_REQUIRE(r.thread_count == 5u);
    D_TEST_EXPECT(r.outcome == D_TEST_CONCURRENT_FAILED);
    D_TEST_EXPECT(!d_test_concurrent_report_success(&r));
    D_TEST_EXPECT(r.failed_count == 1u);
    D_TEST_EXPECT(r.completed_count == 4u);
    D_TEST_EXPECT(r.first_failure == 2u);
    D_TEST_EXPECT(r.threads[2].failed);
    D_TEST_EXPECT(!r.threads[1].failed);

    d_test_concurrent_report_free(&r);

    return true;
}

/*
d_tests_test_sync_run_timeout
  Tests the following:
  - a run whose one worker waits past the timeout has timed out
  - that worker is counted as living on, and its record says running
  - the run's block outlives the run: the worker, let go afterwards, ends
    on its own (ASan holds this)
*/
bool
d_tests_test_sync_run_timeout(void)
{
    struct dj_test_concurrent_options
    o    = D_TEST_CONCURRENT_OPTIONS_INIT;
    struct dj_test_concurrent_report       r    = D_TEST_CONCURRENT_REPORT_INIT;
    struct dj_internal_tests_sync_run_hold hold;

    D_TEST_REQUIRE(d_gate_init(&hold.gate));
    D_TEST_REQUIRE(d_latch_init(&hold.done,
                                1u));

    o.thread_count    = 3u;
    o.worker          = d_internal_tests_sync_run_held;
    o.context         = &hold;
    o.join_timeout_ns = 20000000u;

    D_TEST_REQUIRE(d_test_concurrent_run(&o,
                                         &r));
    D_TEST_REQUIRE(r.thread_count == 3u);
    D_TEST_EXPECT(r.outcome == D_TEST_CONCURRENT_TIMED_OUT);
    D_TEST_EXPECT(r.surviving_count == 1u);
    D_TEST_EXPECT(r.completed_count == 2u);
    D_TEST_EXPECT(r.threads[0].final_state == D_TEST_THREAD_RUNNING);

    d_test_concurrent_report_free(&r);

    // let go: it ends on its own
    d_gate_open(&hold.gate);
    d_latch_wait(&hold.done);
    d_latch_destroy(&hold.done);
    d_gate_destroy(&hold.gate);

    return true;
}

/*
d_tests_test_sync_run_refused
  Tests the following:
  - no options, no worker, no thread, or a missing worker of several is
    refused, and the report says not started with no records
  - no report is refused
*/
bool
d_tests_test_sync_run_refused(void)
{
    struct dj_test_concurrent_options o          =
        D_TEST_CONCURRENT_OPTIONS_INIT;
    struct dj_test_concurrent_report  r          =
        D_TEST_CONCURRENT_REPORT_INIT;
    struct dj_test_concurrent_worker  workers[2] =
        { { d_internal_tests_sync_run_fail_two, NULL, "a" },
          { NULL, NULL, "b" } };

    D_TEST_EXPECT(!d_test_concurrent_run(NULL,
                                        &r));
    D_TEST_EXPECT(r.outcome == D_TEST_CONCURRENT_NOT_STARTED);

    // no worker
    D_TEST_EXPECT(!d_test_concurrent_run(&o,
                                        &r));
    D_TEST_EXPECT(r.threads == NULL);

    // no thread
    o.worker       = d_internal_tests_sync_run_fail_two;
    o.thread_count = 0u;
    D_TEST_EXPECT(!d_test_concurrent_run(&o,
                                        &r));

    // a missing worker of two
    o.workers      = workers;
    o.worker_count = 2u;
    D_TEST_EXPECT(!d_test_concurrent_run(&o,
                                        &r));
    D_TEST_EXPECT(r.outcome == D_TEST_CONCURRENT_NOT_STARTED);

    // no report
    o.workers = NULL;
    o.thread_count = 1u;
    D_TEST_EXPECT(!d_test_concurrent_run(&o,
                                        NULL));

    // no readers and no writers
    D_TEST_EXPECT(!d_test_concurrent_run_reader_writer(
                       0u,
                       0u,
                       d_internal_tests_sync_reader,
                       d_internal_tests_sync_writer,
                       NULL,
                       0u,
                       &r));

    return true;
}

/*
d_tests_test_sync_run_reader_writer
  Tests the following:
  - three readers take ids 0 to 2, two writers ids 3 and 4
  - each kind's records carry its name
  - the run is a success
*/
bool
d_tests_test_sync_run_reader_writer(void)
{
    struct dj_test_concurrent_report    r = D_TEST_CONCURRENT_REPORT_INIT;
    struct dj_internal_tests_sync_kinds kinds;

    d_atomic_init_int(&kinds.reader_ids,
                      0);
    d_atomic_init_int(&kinds.writer_ids,
                      0);

    D_TEST_REQUIRE(d_test_concurrent_run_reader_writer(
                       3u,
                       2u,
                       d_internal_tests_sync_reader,
                       d_internal_tests_sync_writer,
                       &kinds,
                       10000000000u,
                       &r));
    D_TEST_EXPECT(d_test_concurrent_report_success(&r));
    D_TEST_EXPECT(d_atomic_load_int(&kinds.reader_ids) == 0x07);
    D_TEST_EXPECT(d_atomic_load_int(&kinds.writer_ids) == 0x18);
    D_TEST_REQUIRE(r.thread_count == 5u);
    D_TEST_EXPECT(strcmp(r.threads[0].name,
                        "reader") == 0);
    D_TEST_EXPECT(strcmp(r.threads[4].name,
                        "writer") == 0);

    d_test_concurrent_report_free(&r);

    return true;
}

/*
d_tests_test_sync_pipeline_lock_step
  Tests the following:
  - four threads through three phases: no phase begins on any thread
    before the last phase ended on all four
  - every thread passed every phase; the run is a success
*/
bool
d_tests_test_sync_pipeline_lock_step(void)
{
    struct dj_test_pipeline_options  o         = D_TEST_PIPELINE_OPTIONS_INIT;
    struct dj_test_concurrent_report r         = D_TEST_CONCURRENT_REPORT_INIT;
    const dj_test_phase_fn           phases[3] =
        { d_internal_tests_sync_phase, d_internal_tests_sync_phase,
          d_internal_tests_sync_phase };
    struct dj_internal_tests_sync_phases record;

    d_internal_tests_sync_phases_init(&record,
                                      4u,
                                      4u);

    o.thread_count    = 4u;
    o.phases          = phases;
    o.phase_count     = 3u;
    o.context         = &record;
    o.join_timeout_ns = 10000000000u;

    D_TEST_REQUIRE(d_test_pipeline_run(&o,
                                       &r));
    D_TEST_EXPECT(d_test_concurrent_report_success(&r));
    D_TEST_EXPECT(d_atomic_load_int(&record.early) == 0);
    D_TEST_EXPECT(d_atomic_load_int(&record.ended[0]) == 4);
    D_TEST_EXPECT(d_atomic_load_int(&record.ended[2]) == 4);

    d_test_concurrent_report_free(&r);

    return true;
}

/*
d_tests_test_sync_pipeline_failure
  Tests the following:
  - a thread whose phase 0 fails leaves the barrier: the other three go
    through every phase in lock step instead of waiting for ever
  - the run is failed, with that thread its one failure
*/
bool
d_tests_test_sync_pipeline_failure(void)
{
    struct dj_test_pipeline_options  o         = D_TEST_PIPELINE_OPTIONS_INIT;
    struct dj_test_concurrent_report r         = D_TEST_CONCURRENT_REPORT_INIT;
    const dj_test_phase_fn           phases[3] =
        { d_internal_tests_sync_phase, d_internal_tests_sync_phase,
          d_internal_tests_sync_phase };
    struct dj_internal_tests_sync_phases record;

    d_internal_tests_sync_phases_init(&record,
                                      4u,
                                      1u);

    o.thread_count    = 4u;
    o.phases          = phases;
    o.phase_count     = 3u;
    o.context         = &record;
    o.join_timeout_ns = 10000000000u;

    D_TEST_REQUIRE(d_test_pipeline_run(&o,
                                       &r));
    D_TEST_EXPECT(r.outcome == D_TEST_CONCURRENT_FAILED);
    D_TEST_EXPECT(r.failed_count == 1u);
    D_TEST_EXPECT(r.first_failure == 1u);
    D_TEST_EXPECT(d_atomic_load_int(&record.ended[2]) == 3);
    D_TEST_EXPECT(d_atomic_load_int(&record.early) == 0);

    d_test_concurrent_report_free(&r);

    return true;
}

/*
d_tests_test_sync_run_owned
  Tests the following:
  - a refused run gives an owned context back at once, once
  - a run that timed out keeps it while its held thread lives on: it is
    given back once, only after that thread is let go and ends
*/
bool
d_tests_test_sync_run_owned(void)
{
    struct dj_test_concurrent_options   o = D_TEST_CONCURRENT_OPTIONS_INIT;
    struct dj_test_concurrent_report    r = D_TEST_CONCURRENT_REPORT_INIT;
    struct dj_internal_tests_sync_owned owned;

    D_TEST_REQUIRE(d_internal_tests_sync_owned_init(&owned));

    // refused: no thread
    o.thread_count = 0u;
    o.worker       = d_internal_tests_sync_owned_held;
    o.context      = &owned;
    o.release      = d_internal_tests_sync_owned_release;
    D_TEST_EXPECT(!d_test_concurrent_run(&o,
                                        &r));
    D_TEST_EXPECT(d_atomic_load_int(&owned.releases) == 1);

    d_internal_tests_sync_owned_free(&owned);
    D_TEST_REQUIRE(d_internal_tests_sync_owned_init(&owned));

    // timed out, thread 0 held
    o.thread_count    = 3u;
    o.join_timeout_ns = 20000000u;
    D_TEST_REQUIRE(d_test_concurrent_run(&o,
                                         &r));
    D_TEST_EXPECT(r.outcome == D_TEST_CONCURRENT_TIMED_OUT);
    D_TEST_EXPECT(d_atomic_load_int(&owned.releases) == 0);

    d_test_concurrent_report_free(&r);

    // let go: the release follows its end
    d_gate_open(&owned.hold.gate);
    d_latch_wait(&owned.released);
    D_TEST_EXPECT(d_atomic_load_int(&owned.releases) == 1);

    d_internal_tests_sync_owned_free(&owned);

    return true;
}

/*
d_tests_test_sync_pipeline_owned
  Tests the following:
  - a refused pipeline gives an owned context back at once, once
  - a pipeline that timed out keeps it while its held thread lives on: it
    is given back once, only after that thread is let go and ends
*/
bool
d_tests_test_sync_pipeline_owned(void)
{
    struct dj_test_pipeline_options
    o         = D_TEST_PIPELINE_OPTIONS_INIT;
    struct dj_test_concurrent_report
    r         = D_TEST_CONCURRENT_REPORT_INIT;
    const dj_test_phase_fn              phases[1] =
        { d_internal_tests_sync_owned_phase };
    struct dj_internal_tests_sync_owned owned;

    D_TEST_REQUIRE(d_internal_tests_sync_owned_init(&owned));

    // refused: phases missing
    o.thread_count = 3u;
    o.phase_count  = 1u;
    o.context      = &owned;
    o.release      = d_internal_tests_sync_owned_release;
    D_TEST_EXPECT(!d_test_pipeline_run(&o,
                                      &r));
    D_TEST_EXPECT(d_atomic_load_int(&owned.releases) == 1);

    d_internal_tests_sync_owned_free(&owned);
    D_TEST_REQUIRE(d_internal_tests_sync_owned_init(&owned));

    // timed out, thread 0 held in its one phase
    o.phases          = phases;
    o.join_timeout_ns = 20000000u;
    D_TEST_REQUIRE(d_test_pipeline_run(&o,
                                       &r));
    D_TEST_EXPECT(r.outcome == D_TEST_CONCURRENT_TIMED_OUT);
    D_TEST_EXPECT(d_atomic_load_int(&owned.releases) == 0);

    d_test_concurrent_report_free(&r);

    // let go: the release follows its end
    d_gate_open(&owned.hold.gate);
    d_latch_wait(&owned.released);
    D_TEST_EXPECT(d_atomic_load_int(&owned.releases) == 1);

    d_internal_tests_sync_owned_free(&owned);

    return true;
}
