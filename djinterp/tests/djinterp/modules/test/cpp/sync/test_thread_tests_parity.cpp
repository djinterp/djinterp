/*******************************************************************************
* djinterp [test.sync]                              test_thread_tests_parity.cpp
*
*   Section TU: DTestThread beside its C face, test_thread.h. DTestThread runs
* on a struct dj_test_thread now, so these hold the two faces to one life:
* the same workers, from a fixed xorshift64 seed, run in each tier, a C++
* worker throwing where the C one returns `false`, and each ends the same way
* (a join, a timed join, a detach); the state, the joinable flag, the
* verdicts, the times' order and the captured exception must agree, and the
* start, moved onto the steady clock, must fall when the start was made.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/sync/test_thread_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <chrono>     // std::chrono::seconds, std::chrono::milliseconds
#include <cstddef>    // std::size_t
#include <cstdio>     // std::printf
#include <stdexcept>  // std::runtime_error
#include <thread>     // std::this_thread::yield
// djinterp
#include "test_thread_tests.hpp"                                  // corresponding header
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_thread.h"  // the C face


NS_DJINTERP
NS_TESTING

namespace
{

// parity_rng
//   class: xorshift64, from a fixed seed, so a failure reproduces.
class parity_rng
{
public:
    explicit parity_rng(re_std::uint64_t _seed)
        : m_state(_seed)
    {}

    re_std::uint64_t next()
    {
        m_state ^= m_state << 13;
        m_state ^= m_state >> 7;
        m_state ^= m_state << 17;

        return m_state;
    }

    std::size_t below(std::size_t _n)
    {
        return (_n == 0) ? 0 : static_cast<std::size_t>(next() % _n);
    }

private:
    re_std::uint64_t m_state;
};

// parity_work
//   struct: what a C worker is told, and what it saw.
struct parity_work
{
    bool        fail;  // whether to fail
    std::size_t seen;  // the id it was given
};

// parity_c_worker
//   the C worker: records its id, and returns whether it was to pass.
bool parity_c_worker(std::size_t _id, void* _context)
{
    parity_work* const work = static_cast<parity_work*>(_context);

    work->seen = _id;

    return !work->fail;
}

// parity_same
//   whether the two faces agree on a thread's life, after it has ended.
bool parity_same(std::size_t                  _run,
                 const dt::DTestThread&       _cpp,
                 const struct dj_test_thread* _c)
{
    const int  cpp_state = static_cast<int>(_cpp.state());
    const int  c_state   = static_cast<int>(d_test_thread_state(_c));
    const bool same      =
        ( (cpp_state == c_state)                             &&
          (_cpp.joinable() == d_test_thread_joinable(_c))    &&
          (_cpp.completed() == d_test_thread_completed(_c))  &&
          (_cpp.failed() == d_test_thread_failed(_c))        &&
          ( (_cpp.started_at() == dt::DTestThread::time_point()) ==
            (d_test_thread_started_at_ns(_c) == 0u) )        &&
          ( (_cpp.stopped_at() == dt::DTestThread::time_point()) ==
            (d_test_thread_stopped_at_ns(_c) == 0u) )        &&
          ( (_cpp.stopped_at() == dt::DTestThread::time_point()) ||
            (_cpp.started_at() <= _cpp.stopped_at()) )       &&
          ( (_cpp.exception() != nullptr) == _cpp.failed() ) );

    if (!same)
    {
        std::printf("        run %zu: C state %d, C++ state %d\n",
                    _run, c_state, cpp_state);
    }

    return same;
}

}  // namespace

/*
tests_thread_parity_lives
  300 random threads, each run in both faces: passing or failing, ended by a
join, a timed join, a timed join of no time once the worker is done, or a
detach once it is done. Their lives agree at the end.
*/
bool tests_thread_parity_lives()
{
    parity_rng rng(0x5EED0021ull);

    for (std::size_t run = 0; run < 300; ++run)
    {
        const std::size_t id   = rng.below(1000);
        const bool        fail = (rng.below(3) == 0);
        const std::size_t end  = rng.below(4);
        parity_work       work = { fail, 0 };
        std::size_t       cpp_seen = 0;
        struct dj_test_thread c_thread;

        dt::DTestThread cpp(id,
                            [fail, &cpp_seen](std::size_t _id)
                            {
                                cpp_seen = _id;

                                if (fail)
                                {
                                    throw std::runtime_error("parity");
                                }
                            });

        D_HT_CHECK(d_test_thread_init(&c_thread, id, NULL,
                                      &parity_c_worker, &work));

        const dt::DTestThread::time_point before =
            dt::DTestThread::clock_type::now();

        cpp.start();
        D_HT_CHECK(d_test_thread_start(&c_thread));

        switch (end)
        {
            case 0:
            {
                cpp.join();
                D_HT_CHECK(d_test_thread_join(&c_thread));

                break;
            }

            case 1:
            {
                D_HT_CHECK(cpp.try_join_for(std::chrono::seconds(5)));
                D_HT_CHECK(d_test_thread_try_join_for(&c_thread,
                                                      5000000000ull));

                break;
            }

            default:
            {
                // each worker's end, waited for without a join
                while ( (!cpp.completed()) && (!cpp.failed()) )
                {
                    std::this_thread::yield();
                }

                while ( (!d_test_thread_completed(&c_thread)) &&
                        (!d_test_thread_failed(&c_thread)) )
                {
                    std::this_thread::yield();
                }

                if (end == 2)
                {
                    D_HT_CHECK(cpp.try_join_for(std::chrono::seconds(0)));
                    D_HT_CHECK(d_test_thread_join(&c_thread));
                }
                else
                {
                    cpp.detach();
                    D_HT_CHECK(d_test_thread_detach(&c_thread));
                }

                break;
            }
        }

        // the C thread's start, on the steady clock, falls between the two
        // readings around it, a millisecond's slack for the offset's own
        // two readings
        const dt::DTestThread::time_point after =
            dt::DTestThread::clock_type::now();

        D_HT_CHECK(cpp.started_at() + std::chrono::milliseconds(1) >= before);
        D_HT_CHECK(cpp.started_at() <= after + std::chrono::milliseconds(1));
        D_HT_CHECK(parity_same(run, cpp, &c_thread));
        D_HT_CHECK(cpp_seen == id);
        D_HT_CHECK(work.seen == id);

        // what the C++ worker threw is kept, and only that
        if ( (fail) &&
             (end != 3) )
        {
            D_HT_CHECK(cpp.exception_what() == "parity");
        }

        d_test_thread_destroy(&c_thread);
    }

    return true;
}

/*
tests_thread_parity_moved
  A thread moved while it runs, in C++ by its move, in C by copying the
struct, ends as the one never moved does, and the one moved from is idle.
*/
bool tests_thread_parity_moved()
{
    parity_work           work = { false, 0 };
    struct dj_test_thread c_first;
    struct dj_test_thread c_second;
    dt::DTestThread       cpp_first(7,
                                    [](std::size_t)
                                    {
                                    });

    D_HT_CHECK(d_test_thread_init(&c_first, 7, NULL,
                                  &parity_c_worker, &work));

    cpp_first.start();
    D_HT_CHECK(d_test_thread_start(&c_first));

    dt::DTestThread cpp_second(static_cast<dt::DTestThread&&>(cpp_first));

    c_second         = c_first;
    c_first.shared   = NULL;
    c_first.joinable = false;

    cpp_second.join();
    D_HT_CHECK(d_test_thread_join(&c_second));

    D_HT_CHECK(parity_same(0, cpp_second, &c_second));
    D_HT_CHECK(parity_same(1, cpp_first, &c_first));
    D_HT_CHECK(cpp_first.is_idle());

    d_test_thread_destroy(&c_second);
    d_test_thread_destroy(&c_first);

    return true;
}

NS_END  // testing
NS_END  // djinterp
