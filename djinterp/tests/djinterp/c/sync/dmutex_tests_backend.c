/*******************************************************************************
* djinterp [sync]                                         dmutex_tests_backend.c
*
*   Tests of what the Windows backend once got wrong, run on every backend so
* each holds to one face: a timed lock and a timed wait take an absolute time
* (a wait of 50 ms waits about that long, not a duration read from the
* time), a condition variable hands its mutex over and back with no signal
* lost, a signal with no waiter is not kept for the next one, a broadcast
* wakes every waiter, a read lock is given back as a read lock, a key's
* destructor runs when a thread ends and not when the key is deleted, and a
* mutex is not recursive: its holder's trylock is busy. A timed read or write
* lock gives up at its time too, as the mutex's does. The suite is also built
* with the backend's own timed locks turned off, for the systems without them.
*
*
* requires:  C17
* path:      /tests/djinterp/c/sync/dmutex_tests_backend.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./dmutex_tests.h"  // corresponding header


///////////////////////////////////////////////////////////////////////////////
// file-scope helper structs and worker functions
///////////////////////////////////////////////////////////////////////////////

// D_TESTS_BACKEND_ROUNDS
//   constant: the rounds of the hand-over test.
#define D_TESTS_BACKEND_ROUNDS  2000

// D_TESTS_BACKEND_WAITERS
//   constant: the waiters a broadcast must wake.
#define D_TESTS_BACKEND_WAITERS  4

// dj_test_backend_timed
//   struct: what a timed lock's thread was given, and what it saw.
struct dj_test_backend_timed
{
    dj_mutex_t* mtx;         // held by the main thread
    int         rc;          // what the timed lock returned
    long long   elapsed_ms;  // how long it waited
};

// dj_test_backend_rwtimed
//   struct: what a timed read-write lock's thread was given, and what it saw.
struct dj_test_backend_rwtimed
{
    dj_rwlock_t* lock;        // held by the main thread
    bool         write;       // whether to ask for the write lock
    long         wait_ms;     // the time to give it
    int          rc;          // what the timed lock returned
    long long    elapsed_ms;  // how long it waited
};

// dj_test_backend_ping
//   struct: two threads taking turns through one condition variable.
struct dj_test_backend_ping
{
    dj_mutex_t mtx;    // guards `turn` and `count`
    dj_cond_t  cond;   // each waits here for its turn
    int        turn;   // 0 or 1: whose turn it is
    int        count;  // the turns taken
};

// dj_test_backend_crowd
//   struct: waiters a broadcast lets go.
struct dj_test_backend_crowd
{
    dj_mutex_t mtx;     // guards the rest
    dj_cond_t  cond;    // the waiters wait here
    bool       go;      // set before the broadcast
    int        ready;   // the waiters about to wait
    int        woken;   // the waiters that went
};

// dj_test_backend_key
//   struct: a key, and what its destructor saw.
struct dj_test_backend_key
{
    dj_tss_t key;     // the key
    int      value;   // what the thread sets
    void*    seen;    // what the destructor was given
    int      called;  // how many times it ran
};

// the key test's record, for its destructor, which takes only the value
static struct dj_test_backend_key* dj_internal_tests_backend_key_record = NULL;

/*
d_internal_tests_backend_now_ms
  Gives the realtime clock in milliseconds.
*/
static
long long d_internal_tests_backend_now_ms(void)
{
    struct timespec now;

    d_clock_gettime(CLOCK_REALTIME, &now);

    return ((long long)now.tv_sec * 1000LL) + (now.tv_nsec / 1000000L);
}

/*
d_internal_tests_backend_deadline
  Gives the realtime clock `_ms` milliseconds from now.
*/
static
struct timespec d_internal_tests_backend_deadline(
    long _ms
)
{
    struct timespec at;

    d_clock_gettime(CLOCK_REALTIME, &at);
    at.tv_sec  += _ms / 1000L;
    at.tv_nsec += (_ms % 1000L) * D_TIME_NSEC_PER_MSEC;
    d_timespec_normalize(&at);

    return at;
}

// helper: a timed lock on a mutex another thread holds
static
dj_thread_result_t d_internal_tests_backend_timed_locker(
    void* _arg
)
{
    struct dj_test_backend_timed* t = (struct dj_test_backend_timed*)_arg;
    struct timespec               deadline;
    long long                     began;

    deadline      = d_internal_tests_backend_deadline(50);
    began         = d_internal_tests_backend_now_ms();
    t->rc         = d_mutex_timedlock(t->mtx, &deadline);
    t->elapsed_ms = d_internal_tests_backend_now_ms() - began;

    // taken after all: give it back
    if (t->rc == D_MUTEX_SUCCESS)
    {
        d_mutex_unlock(t->mtx);
    }

    return D_THREAD_SUCCESS;
}

// helper: a timed read or write lock on a lock another thread holds
static
dj_thread_result_t d_internal_tests_backend_rwtimed_locker(
    void* _arg
)
{
    struct dj_test_backend_rwtimed* t = (struct dj_test_backend_rwtimed*)_arg;
    struct timespec                 deadline;
    long long                       began;

    deadline      = d_internal_tests_backend_deadline(t->wait_ms);
    began         = d_internal_tests_backend_now_ms();
    t->rc         = t->write ? d_rwlock_timedwrlock(t->lock, &deadline)
                             : d_rwlock_timedrdlock(t->lock, &deadline);
    t->elapsed_ms = d_internal_tests_backend_now_ms() - began;

    // taken after all: give it back
    if (t->rc == D_MUTEX_SUCCESS)
    {
        d_rwlock_unlock(t->lock);
    }

    return D_THREAD_SUCCESS;
}

// helper: a timed read or write lock from another thread, run to its end
static
void d_internal_tests_backend_rwtimed_run(
    struct dj_test_backend_rwtimed* _t,
    dj_rwlock_t*                    _lock,
    bool                            _write,
    long                            _wait_ms
)
{
    dj_thread_t thd;

    _t->lock       = _lock;
    _t->write      = _write;
    _t->wait_ms    = _wait_ms;
    _t->rc         = D_MUTEX_ERROR;
    _t->elapsed_ms = -1;

    if (d_thread_create(&thd, d_internal_tests_backend_rwtimed_locker, _t) ==
        D_MUTEX_SUCCESS)
    {
        d_thread_join(thd, NULL);
    }

    return;
}

// helper: a trylock from another thread
static
dj_thread_result_t d_internal_tests_backend_trylocker(
    void* _arg
)
{
    struct dj_test_backend_timed* t = (struct dj_test_backend_timed*)_arg;

    t->rc = d_mutex_trylock(t->mtx);

    // taken: give it back
    if (t->rc == D_MUTEX_SUCCESS)
    {
        d_mutex_unlock(t->mtx);
    }

    return D_THREAD_SUCCESS;
}

// helper: takes turn 1 of each round, until the rounds are done
static
dj_thread_result_t d_internal_tests_backend_pong(
    void* _arg
)
{
    struct dj_test_backend_ping* p = (struct dj_test_backend_ping*)_arg;
    int                          i;

    for (i = 0; i < D_TESTS_BACKEND_ROUNDS; ++i)
    {
        d_mutex_lock(&p->mtx);

        while (p->turn != 1)
        {
            d_cond_wait(&p->cond, &p->mtx);
        }

        p->turn = 0;
        p->count++;
        d_cond_signal(&p->cond);
        d_mutex_unlock(&p->mtx);
    }

    return D_THREAD_SUCCESS;
}

// helper: says it is about to wait, then waits for the go
static
dj_thread_result_t d_internal_tests_backend_crowd_waiter(
    void* _arg
)
{
    struct dj_test_backend_crowd* c = (struct dj_test_backend_crowd*)_arg;

    d_mutex_lock(&c->mtx);
    c->ready++;

    while (!c->go)
    {
        d_cond_wait(&c->cond, &c->mtx);
    }

    c->woken++;
    d_mutex_unlock(&c->mtx);

    return D_THREAD_SUCCESS;
}

// helper: the key's destructor
static
void d_internal_tests_backend_key_dtor(
    void* _value
)
{
    dj_internal_tests_backend_key_record->seen = _value;
    dj_internal_tests_backend_key_record->called++;

    return;
}

// helper: sets its own value for the key, and ends
static
dj_thread_result_t d_internal_tests_backend_key_setter(
    void* _arg
)
{
    struct dj_test_backend_key* k = (struct dj_test_backend_key*)_arg;

    d_tss_set(k->key, &k->value);

    return D_THREAD_SUCCESS;
}

///////////////////////////////////////////////////////////////////////////////
// test functions
///////////////////////////////////////////////////////////////////////////////

/*
d_tests_backend_timedlock_absolute
  Tests that d_mutex_timedlock reads its time as an absolute one.
  Tests the following:
  - a timed lock for 50 ms on a held mutex times out, after about 50 ms
  - a timed lock whose time has passed takes a free mutex at once
  - the holder's trylock is busy: the mutex is not recursive
*/
bool d_tests_backend_timedlock_absolute(
    struct dj_test_suite* _suite
)
{
    bool                         result;
    dj_mutex_t                   mtx;
    dj_thread_t                  thd;
    struct dj_test_backend_timed t;
    struct timespec              passed;

    d_test_suite_test(_suite, "backend_timedlock_absolute");

    result = true;

    if (d_mutex_init(&mtx) != D_MUTEX_SUCCESS)
    {
        return D_TEST_CHECK_MSG(_suite,
                                "backend_timedlock_init",
                                false,
                                "d_mutex_init should succeed");
    }

    t.mtx        = &mtx;
    t.rc         = D_MUTEX_ERROR;
    t.elapsed_ms = -1;

    // held here, timed out there
    d_mutex_lock(&mtx);

    if (d_thread_create(&thd, d_internal_tests_backend_timed_locker, &t) ==
        D_MUTEX_SUCCESS)
    {
        d_thread_join(thd, NULL);
    }

    result = D_TEST_CHECK_MSG(_suite,
                              "backend_timedlock_times_out",
                              t.rc == D_MUTEX_TIMEDOUT,
                              "a timed lock on a held mutex should time out") && result;
    result = D_TEST_CHECK_MSG(_suite,
                              "backend_timedlock_waits_its_time",
                              (t.elapsed_ms >= 40) && (t.elapsed_ms < 5000),
                              "a 50 ms timed lock should wait about 50 ms") && result;

    // the holder's trylock
    result = D_TEST_CHECK_MSG(_suite,
                              "backend_trylock_holder_busy",
                              d_mutex_trylock(&mtx) == D_MUTEX_BUSY,
                              "the holder's trylock should be busy") && result;

    d_mutex_unlock(&mtx);

    // a time already passed, on a free mutex
    d_clock_gettime(CLOCK_REALTIME, &passed);
    passed.tv_sec -= 1;

    result = D_TEST_CHECK_MSG(_suite,
                              "backend_timedlock_past_free",
                              d_mutex_timedlock(&mtx, &passed) == D_MUTEX_SUCCESS,
                              "a passed time should still take a free mutex") && result;

    d_mutex_unlock(&mtx);
    d_mutex_destroy(&mtx);

    return result;
}

/*
d_tests_backend_cond_timedwait_absolute
  Tests that d_cond_timedwait reads its time as an absolute one, keeps no
signal sent before it, and gives the mutex back held.
  Tests the following:
  - a signal with no waiter is not kept: a later 50 ms wait times out
  - the wait took about 50 ms
  - the mutex is held again after it: another thread's trylock is busy
*/
bool d_tests_backend_cond_timedwait_absolute(
    struct dj_test_suite* _suite
)
{
    bool                         result;
    dj_mutex_t                   mtx;
    dj_cond_t                    cond;
    dj_thread_t                  thd;
    struct dj_test_backend_timed t;
    struct timespec              deadline;
    long long                    began;
    long long                    elapsed;
    int                          rc;

    d_test_suite_test(_suite, "backend_cond_timedwait_absolute");

    result = true;

    if ( (d_mutex_init(&mtx) != D_MUTEX_SUCCESS) ||
         (d_cond_init(&cond) != D_MUTEX_SUCCESS) )
    {
        return D_TEST_CHECK_MSG(_suite,
                                "backend_cond_init",
                                false,
                                "d_mutex_init and d_cond_init should succeed");
    }

    // a signal no one waits for
    d_cond_signal(&cond);
    d_cond_broadcast(&cond);

    d_mutex_lock(&mtx);
    deadline = d_internal_tests_backend_deadline(50);
    began    = d_internal_tests_backend_now_ms();

    // a wake with time left is no signal: wait out the rest
    do
    {
        rc = d_cond_timedwait(&cond, &mtx, &deadline);
    } while ( (rc == D_MUTEX_SUCCESS) &&
              (d_internal_tests_backend_now_ms() - began < 45) );

    elapsed = d_internal_tests_backend_now_ms() - began;

    result = D_TEST_CHECK_MSG(_suite,
                              "backend_cond_signal_not_kept",
                              rc == D_MUTEX_TIMEDOUT,
                              "a wait after an unheard signal should time out") && result;
    result = D_TEST_CHECK_MSG(_suite,
                              "backend_cond_waits_its_time",
                              (elapsed >= 40) && (elapsed < 5000),
                              "a 50 ms timed wait should wait about 50 ms") && result;

    // still held: another thread cannot take it
    t.mtx = &mtx;
    t.rc  = D_MUTEX_ERROR;

    if (d_thread_create(
            &thd, d_internal_tests_backend_trylocker, &t) == D_MUTEX_SUCCESS)
    {
        d_thread_join(thd, NULL);
    }

    result = D_TEST_CHECK_MSG(_suite,
                              "backend_cond_mutex_held_after",
                              t.rc == D_MUTEX_BUSY,
                              "the mutex should be held after the wait") && result;

    d_mutex_unlock(&mtx);
    d_cond_destroy(&cond);
    d_mutex_destroy(&mtx);

    return result;
}

/*
d_tests_backend_cond_handover
  Tests that a condition variable hands its mutex over and back with no
signal lost.
  Tests the following:
  - two threads take 2000 turns each through one condition variable, and
    every turn is counted
*/
bool d_tests_backend_cond_handover(
    struct dj_test_suite* _suite
)
{
    bool                        result;
    struct dj_test_backend_ping p;
    dj_thread_t                 thd;
    int                         i;

    d_test_suite_test(_suite, "backend_cond_handover");

    result  = true;
    p.turn  = 0;
    p.count = 0;

    if ( (d_mutex_init(&p.mtx) != D_MUTEX_SUCCESS) ||
         (d_cond_init(&p.cond) != D_MUTEX_SUCCESS) )
    {
        return D_TEST_CHECK_MSG(_suite,
                                "backend_handover_init",
                                false,
                                "d_mutex_init and d_cond_init should succeed");
    }

    if (d_thread_create(
            &thd, d_internal_tests_backend_pong, &p) != D_MUTEX_SUCCESS)
    {
        d_cond_destroy(&p.cond);
        d_mutex_destroy(&p.mtx);

        return D_TEST_CHECK_MSG(_suite,
                                "backend_handover_thread",
                                false,
                                "d_thread_create should succeed");
    }

    // turn 0 of each round, here
    for (i = 0; i < D_TESTS_BACKEND_ROUNDS; ++i)
    {
        d_mutex_lock(&p.mtx);

        while (p.turn != 0)
        {
            d_cond_wait(&p.cond, &p.mtx);
        }

        p.turn = 1;
        p.count++;
        d_cond_signal(&p.cond);
        d_mutex_unlock(&p.mtx);
    }

    d_thread_join(thd, NULL);

    result = D_TEST_CHECK_MSG(_suite,
                              "backend_handover_every_turn",
                              p.count == (2 * D_TESTS_BACKEND_ROUNDS),
                              "every turn of both threads should be counted") && result;

    d_cond_destroy(&p.cond);
    d_mutex_destroy(&p.mtx);

    return result;
}

/*
d_tests_backend_broadcast_all
  Tests that one broadcast wakes every waiter.
  Tests the following:
  - four threads wait; one broadcast lets all four go
*/
bool d_tests_backend_broadcast_all(
    struct dj_test_suite* _suite
)
{
    bool                         result;
    struct dj_test_backend_crowd c;
    dj_thread_t                  thd[D_TESTS_BACKEND_WAITERS];
    bool                         made[D_TESTS_BACKEND_WAITERS];
    int                          i;
    int                          ready;

    d_test_suite_test(_suite, "backend_broadcast_all");

    result  = true;
    c.go    = false;
    c.ready = 0;
    c.woken = 0;

    if ( (d_mutex_init(&c.mtx) != D_MUTEX_SUCCESS) ||
         (d_cond_init(&c.cond) != D_MUTEX_SUCCESS) )
    {
        return D_TEST_CHECK_MSG(_suite,
                                "backend_broadcast_init",
                                false,
                                "d_mutex_init and d_cond_init should succeed");
    }

    for (i = 0; i < D_TESTS_BACKEND_WAITERS; ++i)
    {
        made[i] = (d_thread_create(&thd[i],
                                   d_internal_tests_backend_crowd_waiter,
                                   &c) == D_MUTEX_SUCCESS);
    }

    // until every waiter is at the wait: each says so, then waits, and the
    // mutex is free only once it waits
    do
    {
        d_mutex_lock(&c.mtx);
        ready = c.ready;
        d_mutex_unlock(&c.mtx);
        d_thread_yield();
    } while (ready < D_TESTS_BACKEND_WAITERS);

    d_mutex_lock(&c.mtx);
    c.go = true;
    d_cond_broadcast(&c.cond);
    d_mutex_unlock(&c.mtx);

    for (i = 0; i < D_TESTS_BACKEND_WAITERS; ++i)
    {
        if (made[i])
        {
            d_thread_join(thd[i], NULL);
        }
    }

    result = D_TEST_CHECK_MSG(_suite,
                              "backend_broadcast_wakes_all",
                              c.woken == D_TESTS_BACKEND_WAITERS,
                              "one broadcast should wake every waiter") && result;

    d_cond_destroy(&c.cond);
    d_mutex_destroy(&c.mtx);

    return result;
}

/*
d_tests_backend_rwlock_modes
  Tests that d_rwlock_unlock gives a lock back in the mode it was taken.
  Tests the following:
  - a read lock given back leaves the lock free for a writer
  - a write lock given back leaves it free for a reader
  - so again, in turn, a hundred times
*/
bool d_tests_backend_rwlock_modes(
    struct dj_test_suite* _suite
)
{
    bool               result;
    struct dj_rwlock_t rw;
    int                i;
    bool               free_for_writer;
    bool               free_for_reader;

    d_test_suite_test(_suite, "backend_rwlock_modes");

    result          = true;
    free_for_writer = true;
    free_for_reader = true;

    if (d_rwlock_init(&rw) != D_MUTEX_SUCCESS)
    {
        return D_TEST_CHECK_MSG(_suite,
                                "backend_rwlock_init",
                                false,
                                "d_rwlock_init should succeed");
    }

    for (i = 0; i < 100; ++i)
    {
        d_rwlock_rdlock(&rw);
        d_rwlock_unlock(&rw);

        // a writer, now
        if (d_rwlock_trywrlock(&rw) == D_MUTEX_SUCCESS)
        {
            d_rwlock_unlock(&rw);
        }
        else
        {
            free_for_writer = false;
        }

        // a reader, now
        if (d_rwlock_tryrdlock(&rw) == D_MUTEX_SUCCESS)
        {
            d_rwlock_unlock(&rw);
        }
        else
        {
            free_for_reader = false;
        }
    }

    result = D_TEST_CHECK_MSG(_suite,
                              "backend_rwlock_read_given_back",
                              free_for_writer,
                              "a read lock given back should free the lock for a writer") && result;
    result = D_TEST_CHECK_MSG(_suite,
                              "backend_rwlock_write_given_back",
                              free_for_reader,
                              "a write lock given back should free the lock for a reader") && result;

    d_rwlock_destroy(&rw);

    return result;
}

/*
d_tests_backend_tss_destructor
  Tests a key's destructor.
  Tests the following:
  - it runs once with a thread's value when that thread ends
  - it does not run for a value still held when the key is deleted
  - on Windows before Vista, which keeps no destructor, it never runs
*/
bool d_tests_backend_tss_destructor(
    struct dj_test_suite* _suite
)
{
    bool                       result;
    struct dj_test_backend_key k;
    dj_thread_t                thd;
    int                        expected;
    int                        mine;

    d_test_suite_test(_suite, "backend_tss_destructor");

    result   = true;
    k.value  = 7;
    k.seen   = NULL;
    k.called = 0;
    mine     = 8;

    // before Vista, Windows keeps no destructor (see the contract)
#if D_MUTEX_HAS_WINDOWS_THREADS && !D_MUTEX_HAS_WINDOWS_FLS
    expected = 0;
#else
    expected = 1;
#endif

    dj_internal_tests_backend_key_record = &k;

    if (d_tss_create(
            &k.key, d_internal_tests_backend_key_dtor) != D_MUTEX_SUCCESS)
    {
        return D_TEST_CHECK_MSG(_suite,
                                "backend_tss_create",
                                false,
                                "d_tss_create should succeed");
    }

    if (d_thread_create(&thd, d_internal_tests_backend_key_setter, &k) ==
        D_MUTEX_SUCCESS)
    {
        d_thread_join(thd, NULL);
    }

    result = D_TEST_CHECK_MSG(_suite,
                              "backend_tss_dtor_at_thread_end",
                              k.called == expected,
                              "the destructor should run once when the thread ends") && result;
    result = D_TEST_CHECK_MSG(_suite,
                              "backend_tss_dtor_given_value",
                              (expected == 0) || (k.seen == &k.value),
                              "the destructor should be given the thread's value") && result;

    // held here when the key goes: no destructor
    d_tss_set(k.key, &mine);
    d_tss_delete(k.key);

    result = D_TEST_CHECK_MSG(_suite,
                              "backend_tss_no_dtor_on_delete",
                              k.called == expected,
                              "deleting the key should run no destructor") && result;

    dj_internal_tests_backend_key_record = NULL;

    return result;
}

/*
d_tests_backend_rwlock_timed
  Tests that the timed read-write locks give up at their time.
  Tests the following:
  - a timed read lock for 50 ms against a writer times out, after about 50 ms
  - a timed write lock for 50 ms against a writer, and against a reader, does
    too
  - a timed read lock joins a reader at once
  - a time already passed still takes a free lock, either way
  - a timed lock given time takes the lock once its holder lets go
*/
bool d_tests_backend_rwlock_timed(
    struct dj_test_suite* _suite
)
{
    bool                           result;
    dj_rwlock_t                    lock;
    dj_thread_t                    thd;
    struct dj_test_backend_rwtimed t;
    struct timespec                passed;
    struct timespec                nap;

    d_test_suite_test(_suite, "backend_rwlock_timed");

    result = true;

    if (d_rwlock_init(&lock) != D_MUTEX_SUCCESS)
    {
        return D_TEST_CHECK_MSG(_suite,
                                "backend_rwtimed_init",
                                false,
                                "d_rwlock_init should succeed");
    }

    // a writer holds it
    d_rwlock_wrlock(&lock);

    d_internal_tests_backend_rwtimed_run(&t, &lock, false, 50);
    result = D_TEST_CHECK_MSG(_suite,
                              "backend_rwtimed_read_times_out",
                              t.rc == D_MUTEX_TIMEDOUT,
                              "a timed read lock against a writer should time out") && result;
    result = D_TEST_CHECK_MSG(_suite,
                              "backend_rwtimed_read_waits_its_time",
                              (t.elapsed_ms >= 40) && (t.elapsed_ms < 5000),
                              "a 50 ms timed read lock should wait about 50 ms") && result;

    d_internal_tests_backend_rwtimed_run(&t, &lock, true, 50);
    result = D_TEST_CHECK_MSG(_suite,
                              "backend_rwtimed_write_times_out",
                              t.rc == D_MUTEX_TIMEDOUT,
                              "a timed write lock against a writer should time out") && result;
    result = D_TEST_CHECK_MSG(_suite,
                              "backend_rwtimed_write_waits_its_time",
                              (t.elapsed_ms >= 40) && (t.elapsed_ms < 5000),
                              "a 50 ms timed write lock should wait about 50 ms") && result;

    // let go while another waits
    t.lock       = &lock;
    t.write      = true;
    t.wait_ms    = 20000;
    t.rc         = D_MUTEX_ERROR;
    t.elapsed_ms = -1;
    nap.tv_sec   = 0;
    nap.tv_nsec  = 20L * D_TIME_NSEC_PER_MSEC;

    if (d_thread_create(&thd, d_internal_tests_backend_rwtimed_locker, &t) ==
        D_MUTEX_SUCCESS)
    {
        d_thread_sleep(&nap, NULL);
        d_rwlock_unlock(&lock);
        d_thread_join(thd, NULL);
    }
    else
    {
        d_rwlock_unlock(&lock);
    }

    result = D_TEST_CHECK_MSG(_suite,
                              "backend_rwtimed_taken_when_let_go",
                              (t.rc == D_MUTEX_SUCCESS) && (t.elapsed_ms < 10000),
                              "a timed lock should be taken once its holder lets go") && result;

    // a reader holds it
    d_rwlock_rdlock(&lock);

    d_internal_tests_backend_rwtimed_run(&t, &lock, false, 5000);
    result = D_TEST_CHECK_MSG(_suite,
                              "backend_rwtimed_readers_share",
                              (t.rc == D_MUTEX_SUCCESS) && (t.elapsed_ms < 4000),
                              "a timed read lock should join a reader") && result;

    d_internal_tests_backend_rwtimed_run(&t, &lock, true, 50);
    result = D_TEST_CHECK_MSG(_suite,
                              "backend_rwtimed_write_waits_for_reader",
                              t.rc == D_MUTEX_TIMEDOUT,
                              "a timed write lock against a reader should time out") && result;

    d_rwlock_unlock(&lock);

    // a time already passed, on a free lock
    d_clock_gettime(CLOCK_REALTIME, &passed);
    passed.tv_sec -= 1;

    result = D_TEST_CHECK_MSG(_suite,
                              "backend_rwtimed_past_free_read",
                              d_rwlock_timedrdlock(&lock, &passed) == D_MUTEX_SUCCESS,
                              "a passed time should still take a free lock to read") && result;
    d_rwlock_unlock(&lock);

    result = D_TEST_CHECK_MSG(_suite,
                              "backend_rwtimed_past_free_write",
                              d_rwlock_timedwrlock(&lock, &passed) == D_MUTEX_SUCCESS,
                              "a passed time should still take a free lock to write") && result;
    d_rwlock_unlock(&lock);
    d_rwlock_destroy(&lock);

    return result;
}

/*
d_tests_backend_all
  Aggregation function that runs all the backend tests.
*/
bool d_tests_backend_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "backend_all");

    result = true;

    result = d_tests_backend_timedlock_absolute(_suite) && result;
    result = d_tests_backend_cond_timedwait_absolute(_suite) && result;
    result = d_tests_backend_cond_handover(_suite) && result;
    result = d_tests_backend_broadcast_all(_suite) && result;
    result = d_tests_backend_rwlock_modes(_suite) && result;
    result = d_tests_backend_rwlock_timed(_suite) && result;
    result = d_tests_backend_tss_destructor(_suite) && result;

    return result;
}
