/*******************************************************************************
* djinterp [sync]                                          dcoord_tests_points.c
*
* dcoord.h's meeting points, alone and under real threads: each thread test
* joins every thread it starts, so a broken point hangs rather than passes.
*
*
* requires:  C17
* path:      /tests/djinterp/c/sync/dcoord_tests_points.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./dcoord_tests.h"  // corresponding header


// dj_internal_tests_dcoord_shared
//   struct: what the threads of one test share.
struct dj_internal_tests_dcoord_shared
{
    struct dj_latch       latch;
    struct dj_barrier     barrier;
    struct dj_gate        gate;
    struct dj_rendezvous  meet;
    struct dj_start_line  line;
    dj_mutex_t            mutex;
    int                   count;
    int                   phases;
    int                   values[3];
};

/*
d_internal_tests_dcoord_soon
  A deadline `_ms` milliseconds from now.
*/
static void
d_internal_tests_dcoord_soon(
    long             _ms,
    struct timespec* _out
)
{
    struct timespec now  = { 0, 0 };
    struct timespec span = { 0, 0 };

    d_timespec_get(&now,
                   TIME_UTC);
    span.tv_sec  = (time_t)(_ms / 1000L);
    span.tv_nsec = (_ms % 1000L) * 1000000L;
    d_timespec_add(&now,
                   &span,
                   _out);

    return;
}

/*
d_internal_tests_dcoord_bump
  Adds one to the shared count, under its mutex.
*/
static void
d_internal_tests_dcoord_bump(
    struct dj_internal_tests_dcoord_shared* _s
)
{
    d_mutex_lock(&_s->mutex);
    ++_s->count;
    d_mutex_unlock(&_s->mutex);

    return;
}

/*
d_internal_tests_dcoord_count
  Reads the shared count, under its mutex.
*/
static int
d_internal_tests_dcoord_count(
    struct dj_internal_tests_dcoord_shared* _s
)
{
    int n = 0;

    d_mutex_lock(&_s->mutex);
    n = _s->count;
    d_mutex_unlock(&_s->mutex);

    return n;
}

static dj_thread_result_t
d_internal_tests_dcoord_latch_worker(
    void* _arg
)
{
    struct dj_internal_tests_dcoord_shared*
    s = (struct dj_internal_tests_dcoord_shared*)_arg;

    d_latch_arrive_and_wait(&s->latch);
    d_internal_tests_dcoord_bump(s);

    return D_THREAD_SUCCESS;
}

static void
d_internal_tests_dcoord_on_phase(
    void* _context
)
{
    struct dj_internal_tests_dcoord_shared*
    s = (struct dj_internal_tests_dcoord_shared*)_context;

    ++s->phases;

    return;
}

static dj_thread_result_t
d_internal_tests_dcoord_barrier_worker(
    void* _arg
)
{
    struct dj_internal_tests_dcoord_shared*
    s = (struct dj_internal_tests_dcoord_shared*)_arg;
    int                                     i = 0;

    for (i = 0; i < 5; ++i)
    {
        d_internal_tests_dcoord_bump(s);
        d_barrier_arrive_and_wait(&s->barrier);
    }

    return D_THREAD_SUCCESS;
}

static dj_thread_result_t
d_internal_tests_dcoord_drop_worker(
    void* _arg
)
{
    struct dj_internal_tests_dcoord_shared*
    s = (struct dj_internal_tests_dcoord_shared*)_arg;

    d_barrier_arrive_and_drop(&s->barrier);

    return D_THREAD_SUCCESS;
}

static dj_thread_result_t
d_internal_tests_dcoord_gate_worker(
    void* _arg
)
{
    struct dj_internal_tests_dcoord_shared*
    s = (struct dj_internal_tests_dcoord_shared*)_arg;

    d_gate_wait(&s->gate);
    d_internal_tests_dcoord_bump(s);

    return D_THREAD_SUCCESS;
}

static dj_thread_result_t
d_internal_tests_dcoord_sender(
    void* _arg
)
{
    struct dj_internal_tests_dcoord_shared*
    s = (struct dj_internal_tests_dcoord_shared*)_arg;
    int                                     i = 0;

    for (i = 0; i < 3; ++i)
    {
        d_rendezvous_send(&s->meet,
                          &s->values[i]);
    }

    return D_THREAD_SUCCESS;
}

static dj_thread_result_t
d_internal_tests_dcoord_runner(
    void* _arg
)
{
    struct dj_internal_tests_dcoord_shared*
    s = (struct dj_internal_tests_dcoord_shared*)_arg;

    d_start_line_ready_and_go(&s->line);
    d_internal_tests_dcoord_bump(s);

    return D_THREAD_SUCCESS;
}

/*
d_internal_tests_dcoord_run
  Starts `_n` threads on `_fn` and `_s`, and joins them; false when one
could not be started or joined.
*/
static bool
d_internal_tests_dcoord_run(
    dj_thread_func_t              _fn,
    struct dj_internal_tests_dcoord_shared* _s,
    size_t                        _n
)
{
    dj_thread_t threads[8];
    size_t      i  = 0;
    bool        ok = true;

    for (i = 0; i < _n; ++i)
    {
        ok = ok && (d_thread_create(&threads[i],
                                    _fn,
                                    _s) == D_MUTEX_SUCCESS);
    }

    for (i = 0; i < _n; ++i)
    {
        ok = ok && (d_thread_join(threads[i],
                                  NULL) == D_MUTEX_SUCCESS);
    }

    return ok;
}

bool
d_tests_dcoord_latch_counts(void)
{
    struct dj_latch latch;
    struct timespec soon = { 0, 0 };

    D_TEST_REQUIRE(d_latch_init(&latch,
                                3u));
    D_TEST_REQUIRE(d_latch_remaining(&latch) == 3u);
    D_TEST_REQUIRE(!d_latch_try_wait(&latch));

    // a timed wait on a closed latch gives up
    d_internal_tests_dcoord_soon(10L,
                                 &soon);
    D_TEST_REQUIRE(!d_latch_timedwait(&latch,
                                      &soon));

    d_latch_count_down(&latch,
                       2u);
    D_TEST_REQUIRE(d_latch_remaining(&latch) == 1u);
    D_TEST_REQUIRE(d_latch_arrival_count(&latch) == 2u);

    // no further than 0
    d_latch_count_down(&latch,
                       5u);
    D_TEST_REQUIRE(d_latch_remaining(&latch) == 0u);
    D_TEST_REQUIRE(d_latch_arrival_count(&latch) == 3u);
    D_TEST_REQUIRE(d_latch_try_wait(&latch));
    d_latch_wait(&latch);
    d_internal_tests_dcoord_soon(10L,
                                 &soon);
    D_TEST_REQUIRE(d_latch_timedwait(&latch,
                                     &soon));
    d_latch_destroy(&latch);

    // made open
    D_TEST_REQUIRE(d_latch_init(&latch,
                                0u));
    D_TEST_REQUIRE(d_latch_try_wait(&latch));
    d_latch_destroy(&latch);
    D_TEST_REQUIRE(!d_latch_init(NULL,
                                 1u));

    return true;
}

bool
d_tests_dcoord_latch_threads(void)
{
    struct dj_internal_tests_dcoord_shared s;

    s.count = 0;
    D_TEST_REQUIRE(d_mutex_init(&s.mutex) == D_MUTEX_SUCCESS);
    D_TEST_REQUIRE(d_latch_init(&s.latch,
                                4u));
    D_TEST_REQUIRE(d_internal_tests_dcoord_run(
                       d_internal_tests_dcoord_latch_worker,
                       &s,
                       4u));
    D_TEST_REQUIRE(d_internal_tests_dcoord_count(&s) == 4);
    D_TEST_REQUIRE(d_latch_arrival_count(&s.latch) == 4u);
    d_latch_destroy(&s.latch);
    d_mutex_destroy(&s.mutex);

    return true;
}

bool
d_tests_dcoord_barrier_phases(void)
{
    struct dj_internal_tests_dcoord_shared s;
    size_t                                 count   = 0;
    size_t                                 arrived = 0;
    size_t                                 phase   = 0;

    s.count  = 0;
    s.phases = 0;
    D_TEST_REQUIRE(d_mutex_init(&s.mutex) == D_MUTEX_SUCCESS);
    D_TEST_REQUIRE(d_barrier_init(&s.barrier,
                                  3u,
                                  d_internal_tests_dcoord_on_phase,
                                  &s));
    D_TEST_REQUIRE(d_internal_tests_dcoord_run(
                       d_internal_tests_dcoord_barrier_worker,
                       &s,
                       3u));
    D_TEST_REQUIRE(d_internal_tests_dcoord_count(&s) == 15);
    D_TEST_REQUIRE(s.phases == 5);
    d_barrier_state(&s.barrier,
                    &count,
                    &arrived,
                    &phase);
    D_TEST_REQUIRE(count == 3u);
    D_TEST_REQUIRE(arrived == 0u);
    D_TEST_REQUIRE(phase == 5u);
    d_barrier_destroy(&s.barrier);
    d_mutex_destroy(&s.mutex);

    return true;
}

bool
d_tests_dcoord_barrier_drop(void)
{
    struct dj_internal_tests_dcoord_shared s;
    dj_thread_t                            dropper;
    size_t                                 count = 0;
    size_t                                 phase = 0;

    s.phases = 0;
    D_TEST_REQUIRE(d_barrier_init(&s.barrier,
                                  2u,
                                  d_internal_tests_dcoord_on_phase,
                                  &s));

    // this thread waits; the other drops, and so completes the phase
    D_TEST_REQUIRE(d_thread_create(&dropper,
                                   d_internal_tests_dcoord_drop_worker,
                                   &s) == D_MUTEX_SUCCESS);
    D_TEST_REQUIRE(d_barrier_arrive_and_wait(&s.barrier) == 0u);
    D_TEST_REQUIRE(d_thread_join(dropper,
                                 NULL) == D_MUTEX_SUCCESS);
    d_barrier_state(&s.barrier,
                    &count,
                    NULL,
                    &phase);
    D_TEST_REQUIRE(count == 1u);
    D_TEST_REQUIRE(phase == 1u);
    D_TEST_REQUIRE(s.phases == 1);

    // alone now, a phase completes at once
    D_TEST_REQUIRE(d_barrier_arrive_and_wait(&s.barrier) == 1u);
    D_TEST_REQUIRE(s.phases == 2);
    d_barrier_destroy(&s.barrier);

    return true;
}

bool
d_tests_dcoord_gate(void)
{
    struct dj_internal_tests_dcoord_shared s;
    struct timespec                        soon   = { 0, 0 };
    size_t                                 passes = 0;

    s.count = 0;
    D_TEST_REQUIRE(d_mutex_init(&s.mutex) == D_MUTEX_SUCCESS);
    D_TEST_REQUIRE(d_gate_init(&s.gate));
    D_TEST_REQUIRE(!d_gate_is_open(&s.gate,
                                   &passes));
    D_TEST_REQUIRE(passes == 0u);
    d_internal_tests_dcoord_soon(10L,
                                 &soon);
    D_TEST_REQUIRE(!d_gate_timedwait(&s.gate,
                                     &soon));

    // opened under three waiters
    d_gate_open(&s.gate);
    D_TEST_REQUIRE(d_internal_tests_dcoord_run(
                       d_internal_tests_dcoord_gate_worker,
                       &s,
                       3u));
    D_TEST_REQUIRE(d_internal_tests_dcoord_count(&s) == 3);
    D_TEST_REQUIRE(d_gate_is_open(&s.gate,
                                  &passes));
    D_TEST_REQUIRE(passes == 3u);

    // closed again
    d_gate_close(&s.gate);
    d_internal_tests_dcoord_soon(10L,
                                 &soon);
    D_TEST_REQUIRE(!d_gate_timedwait(&s.gate,
                                     &soon));
    d_gate_destroy(&s.gate);
    d_mutex_destroy(&s.mutex);

    return true;
}

bool
d_tests_dcoord_rendezvous(void)
{
    struct dj_internal_tests_dcoord_shared s;
    dj_thread_t                            sender;
    void*                                  got = NULL;
    int                                    i   = 0;

    s.values[0] = 10;
    s.values[1] = 20;
    s.values[2] = 30;
    D_TEST_REQUIRE(d_rendezvous_init(&s.meet));
    D_TEST_REQUIRE(!d_rendezvous_try_receive(&s.meet,
                                             &got));
    D_TEST_REQUIRE(d_thread_create(&sender,
                                   d_internal_tests_dcoord_sender,
                                   &s) == D_MUTEX_SUCCESS);

    // each value, once, in order
    for (i = 0; i < 3; ++i)
    {
        got = d_rendezvous_receive(&s.meet);
        D_TEST_REQUIRE(got == &s.values[i]);
    }

    D_TEST_REQUIRE(d_thread_join(sender,
                                 NULL) == D_MUTEX_SUCCESS);
    D_TEST_REQUIRE(!d_rendezvous_try_receive(&s.meet,
                                             NULL));
    d_rendezvous_destroy(&s.meet);

    return true;
}

bool
d_tests_dcoord_start_line(void)
{
    struct dj_internal_tests_dcoord_shared s;
    dj_thread_t                            threads[4];
    struct timespec                        soon  = { 0, 0 };
    bool                                   fired = true;
    size_t                                 i     = 0;

    s.count = 0;
    D_TEST_REQUIRE(d_mutex_init(&s.mutex) == D_MUTEX_SUCCESS);
    D_TEST_REQUIRE(d_start_line_init(&s.line,
                                     4u));
    d_internal_tests_dcoord_soon(10L,
                                 &soon);
    D_TEST_REQUIRE(!d_start_line_timedwait_until_ready(&s.line,
                                                       &soon));

    for (i = 0; i < 4u; ++i)
    {
        D_TEST_REQUIRE(d_thread_create(&threads[i],
                                       d_internal_tests_dcoord_runner,
                                       &s) == D_MUTEX_SUCCESS);
    }

    // all at the line, none gone
    d_start_line_wait_until_ready(&s.line);
    D_TEST_REQUIRE(d_start_line_ready_count(&s.line,
                                            &fired) == 4u);
    D_TEST_REQUIRE(!fired);
    D_TEST_REQUIRE(d_internal_tests_dcoord_count(&s) == 0);

    d_start_line_signal(&s.line);

    for (i = 0; i < 4u; ++i)
    {
        D_TEST_REQUIRE(d_thread_join(threads[i],
                                     NULL) == D_MUTEX_SUCCESS);
    }

    D_TEST_REQUIRE(d_internal_tests_dcoord_count(&s) == 4);
    D_TEST_REQUIRE(d_start_line_ready_count(&s.line,
                                            &fired) == 4u);
    D_TEST_REQUIRE(fired);
    d_start_line_destroy(&s.line);
    d_mutex_destroy(&s.mutex);

    return true;
}

/*
d_internal_tests_dcoord_opener
  Opens the latch or the gate it is given, by its kind in `count`.
*/
static dj_thread_result_t
d_internal_tests_dcoord_opener(
    void* _shared
)
{
    struct dj_internal_tests_dcoord_shared*
    s = (struct dj_internal_tests_dcoord_shared*)_shared;

    if (s->count == 0)
    {
        d_latch_count_down(&s->latch,
                           1u);
    }
    else
    {
        d_gate_open(&s->gate);
    }

    return D_THREAD_SUCCESS;
}

/*
d_tests_dcoord_destroy_after_wait
  Tests the following, two hundred times each, so TSan and ASan can see a
  signal that outlives the point it signals:
  - a thread waiting on a latch destroys it the moment its wait returns,
    while the opener may still be in d_latch_count_down
  - the same for a gate and d_gate_open
*/
bool
d_tests_dcoord_destroy_after_wait(void)
{
    struct dj_internal_tests_dcoord_shared s;
    dj_thread_t                            opener;
    int                                    i = 0;

    for (i = 0; i < 400; ++i)
    {
        s.count = (i < 200) ? 0 : 1;

        if (s.count == 0)
        {
            D_TEST_REQUIRE(d_latch_init(&s.latch,
                                        1u));
        }
        else
        {
            D_TEST_REQUIRE(d_gate_init(&s.gate));
        }

        D_TEST_REQUIRE(d_thread_create(&opener,
                                       d_internal_tests_dcoord_opener,
                                       &s) == D_MUTEX_SUCCESS);

        // wait, and give back at once
        if (s.count == 0)
        {
            d_latch_wait(&s.latch);
            d_latch_destroy(&s.latch);
        }
        else
        {
            d_gate_wait(&s.gate);
            d_gate_destroy(&s.gate);
        }

        D_TEST_REQUIRE(d_thread_join(opener,
                                     NULL) == D_MUTEX_SUCCESS);
    }

    return true;
}
