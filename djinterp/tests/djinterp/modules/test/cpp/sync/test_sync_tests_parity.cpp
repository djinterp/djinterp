/*******************************************************************************
* djinterp [test.sync]                                test_sync_tests_parity.cpp
*
*   Section TU: the five primitives beside c/sync's meeting points
* (dcoord.h), which they run on now. The same script, drawn from a fixed
* xorshift64 seed, drives each C++ primitive and its C struct, and every
* count, flag, phase and verdict must agree at every step: a latch's counts
* and clamping, a gate's opens and passes, a barrier's phases and completions
* with real threads (a C++ completion that throws is swallowed), a
* rendezvous's values in order, and a start's ready count and signal. A last
* test holds the C++ timeouts to their bounds: none, below none, and longer
* than a deadline can say.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/sync/test_sync_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <chrono>     // std::chrono::milliseconds, std::chrono::hours
#include <cstddef>    // std::size_t
#include <ctime>      // struct timespec
#include <stdexcept>  // std::runtime_error
#include <thread>     // std::thread
#include <vector>     // std::vector
// djinterp
#include "test_sync_tests.hpp"                                 // corresponding header
#include "../../../../../../inc/djinterp/c/sync/dcoord.h"  // the C face


NS_DJINTERP
NS_TESTING

namespace
{

// parity_rng
//   class: xorshift64, from a fixed seed, so a failure reproduces.
class parity_rng
{
public:
    explicit parity_rng(unsigned long long _seed)
        : m_state(_seed)
    {}

    unsigned long long next()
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
    unsigned long long m_state;
};

// parity_past
//   a deadline long gone (the epoch), for a C timed wait that must not wait.
const struct timespec parity_past = { 0, 0 };

// parity_c_completion
//   the C barrier's completion: counts its phases.
void parity_c_completion(void* _context)
{
    ++*static_cast<std::size_t*>(_context);

    return;
}

}  // namespace

/*
tests_sync_parity_latch
  Tests that a DTestLatch and a struct dj_latch, made with the same count and
given the same random count downs (some past what is left), agree at every
step on what is left, what was counted down, and whether they are open, a
timed wait that has run out included.
*/
bool tests_sync_parity_latch()
{
    parity_rng rng(0x5EED1A7C40001ull);

    for (std::size_t trial = 0; trial < 64u; ++trial)
    {
        const std::size_t count = rng.below(9);
        dt::DTestLatch    cpp(count);
        struct dj_latch   c;

        D_HY_CHECK(d_latch_init(&c, count));
        D_HY_CHECK(cpp.initial_count() == count);

        for (std::size_t step = 0; step < 16u; ++step)
        {
            switch (rng.below(4))
            {
                case 0:
                {
                    const std::size_t amount = rng.below(count + 3u);

                    cpp.count_down(amount);
                    d_latch_count_down(&c, amount);

                    break;
                }

                case 1:
                    D_HY_CHECK(cpp.try_wait() == d_latch_try_wait(&c));
                    D_HY_CHECK(cpp.is_open() == d_latch_try_wait(&c));

                    break;

                case 2:
                    D_HY_CHECK(cpp.wait_for(std::chrono::milliseconds(0)) ==
                               d_latch_timedwait(&c, &parity_past));

                    break;

                default:
                    // an open latch lets a wait through at once, on both
                    if (cpp.try_wait())
                    {
                        cpp.wait();
                        d_latch_wait(&c);
                    }

                    break;
            }

            D_HY_CHECK(cpp.remaining() == d_latch_remaining(&c));
            D_HY_CHECK(cpp.arrival_count() == d_latch_arrival_count(&c));
            D_HY_CHECK(cpp.remaining() + cpp.arrival_count() == count);
            D_HY_CHECK(cpp.initial_count() == count);
        }

        d_latch_destroy(&c);
    }

    return true;
}

/*
tests_sync_parity_gate
  Tests that a DTestGate and a struct dj_gate, opened, closed and passed by
the same random script, agree at every step on whether they are open and how
many waits passed, a timed wait on a closed gate counting none.
*/
bool tests_sync_parity_gate()
{
    parity_rng rng(0x5EED6A7E00002ull);

    for (std::size_t trial = 0; trial < 32u; ++trial)
    {
        dt::DTestGate  cpp;
        struct dj_gate c;
        std::size_t    passes = 0;

        D_HY_CHECK(d_gate_init(&c));

        for (std::size_t step = 0; step < 24u; ++step)
        {
            switch (rng.below(4))
            {
                case 0:
                    cpp.open();
                    d_gate_open(&c);

                    break;

                case 1:
                    cpp.close();
                    d_gate_close(&c);

                    break;

                case 2:
                    D_HY_CHECK(cpp.wait_for(std::chrono::milliseconds(0)) ==
                               d_gate_timedwait(&c, &parity_past));

                    break;

                default:
                    // an open gate lets a wait through at once, on both
                    if (cpp.is_open())
                    {
                        cpp.wait();
                        d_gate_wait(&c);
                    }

                    break;
            }

            D_HY_CHECK(cpp.is_open() == d_gate_is_open(&c, &passes));
            D_HY_CHECK(cpp.pass_count() == passes);
        }

        d_gate_destroy(&c);
    }

    return true;
}

/*
tests_sync_parity_barrier
  Tests that a DTestBarrier and a struct dj_barrier of the same random ways,
with the same random workers dropping out first, run the same phases with
real threads alike: each worker is told the phases 0, 1, 2 in turn, each
completion runs once a phase, and the counts, arrivals and phase agree after.
The C++ completion throws on every other phase, which is swallowed.
*/
bool tests_sync_parity_barrier()
{
    parity_rng rng(0x5EEDBA2210003ull);

    for (std::size_t trial = 0; trial < 12u; ++trial)
    {
        const std::size_t ways    = 1u + rng.below(4);
        const std::size_t drops   = rng.below(ways);
        const std::size_t phases  = 1u + rng.below(4);
        const std::size_t workers = ways - drops;
        std::size_t       cpp_completions = 0;
        std::size_t       c_completions   = 0;
        dt::DTestBarrier  cpp(ways,
                              [&cpp_completions]()
                              {
                                  ++cpp_completions;

                                  // every other phase throws
                                  if ((cpp_completions % 2u) == 1u)
                                  {
                                      throw std::runtime_error("odd phase");
                                  }
                              });
        struct dj_barrier c;

        D_HY_CHECK(d_barrier_init(&c, ways, &parity_c_completion,
                                  &c_completions));

        // the workers that leave before the first phase
        for (std::size_t i = 0; i < drops; ++i)
        {
            cpp.arrive_and_drop();
            d_barrier_arrive_and_drop(&c);
        }

        std::vector<std::vector<std::size_t> > cpp_seen(workers);
        std::vector<std::vector<std::size_t> > c_seen(workers);
        std::vector<std::thread>               threads;

        for (std::size_t w = 0; w < workers; ++w)
        {
            threads.emplace_back(
                [&cpp, &c, &cpp_seen, &c_seen, w, phases]()
                {
                    for (std::size_t p = 0; p < phases; ++p)
                    {
                        cpp_seen[w].push_back(cpp.arrive_and_wait());
                        c_seen[w].push_back(d_barrier_arrive_and_wait(&c));
                    }
                });
        }

        for (std::thread& t : threads)
        {
            t.join();
        }

        std::size_t count   = 0;
        std::size_t arrived = 0;
        std::size_t phase   = 0;

        d_barrier_state(&c, &count, &arrived, &phase);

        D_HY_CHECK(cpp.expected() == count);
        D_HY_CHECK(cpp.arrived() == arrived);
        D_HY_CHECK(cpp.phase() == phase);
        D_HY_CHECK(phase == phases);
        D_HY_CHECK(count == workers);
        D_HY_CHECK(cpp_completions == phases);
        D_HY_CHECK(c_completions == phases);

        // each worker was told each phase, in turn, by both
        for (std::size_t w = 0; w < workers; ++w)
        {
            D_HY_CHECK(cpp_seen[w] == c_seen[w]);

            for (std::size_t p = 0; p < cpp_seen[w].size(); ++p)
            {
                D_HY_CHECK(cpp_seen[w][p] == p);
            }
        }

        d_barrier_destroy(&c);
    }

    return true;
}

/*
tests_sync_parity_rendezvous
  Tests that a DTestRendezvous<int> and a struct dj_rendezvous, each fed the
same random values by a sender thread, hand them over in order, taken by a
blocking receive or by try_receive in turn; and that both are empty before
and after.
*/
bool tests_sync_parity_rendezvous()
{
    parity_rng           rng(0x5EED2E2D00004ull);
    std::vector<int>     values(12);
    std::vector<int>     cpp_got;
    std::vector<int>     c_got;
    std::vector<bool>    blocking(values.size());
    dt::DTestRendezvous<int> cpp;
    struct dj_rendezvous c;
    int                  probe = -7;
    void*                held  = NULL;

    for (std::size_t i = 0; i < values.size(); ++i)
    {
        values[i]   = static_cast<int>(rng.below(1000));
        blocking[i] = (rng.below(2) == 0);
    }

    D_HY_CHECK(d_rendezvous_init(&c));

    // empty, on both: nothing taken, the out slot untouched
    D_HY_CHECK(!cpp.try_receive(&probe));
    D_HY_CHECK(probe == -7);
    D_HY_CHECK(!d_rendezvous_try_receive(&c, &held));
    D_HY_CHECK(held == NULL);

    std::thread sender(
        [&cpp, &c, &values]()
        {
            for (std::size_t i = 0; i < values.size(); ++i)
            {
                cpp.send(values[i]);
                d_rendezvous_send(&c, &values[i]);
            }
        });

    for (std::size_t i = 0; i < values.size(); ++i)
    {
        // a blocking receive, or try_receive until a value is in hand
        if (blocking[i])
        {
            cpp_got.push_back(cpp.receive());
            c_got.push_back(*static_cast<int*>(d_rendezvous_receive(&c)));
        }
        else
        {
            int got = 0;

            while (!cpp.try_receive(&got))
            {
                std::this_thread::yield();
            }

            cpp_got.push_back(got);

            while (!d_rendezvous_try_receive(&c, &held))
            {
                std::this_thread::yield();
            }

            c_got.push_back(*static_cast<int*>(held));
        }
    }

    sender.join();

    D_HY_CHECK(cpp_got == values);
    D_HY_CHECK(c_got == values);
    D_HY_CHECK(!cpp.try_receive(nullptr));
    D_HY_CHECK(!d_rendezvous_try_receive(&c, NULL));

    d_rendezvous_destroy(&c);

    return true;
}

/*
tests_sync_parity_start
  Tests that a DSimultaneousStart and a struct dj_start_line, for the same
random number of workers, agree on the workers at the line and whether all
are, a timed wait that has run out included, before and after the signal;
and that after it, go and ready_and_go return at once on both.
*/
bool tests_sync_parity_start()
{
    parity_rng rng(0x5EED57A2700005ull);

    for (std::size_t trial = 0; trial < 32u; ++trial)
    {
        const std::size_t      expected = rng.below(5);
        const std::size_t      ready    = rng.below(expected + 1u);
        dt::DSimultaneousStart cpp(expected);
        struct dj_start_line   c;
        bool                   fired = true;

        D_HY_CHECK(d_start_line_init(&c, expected));
        D_HY_CHECK(cpp.expected() == expected);

        for (std::size_t i = 0; i < ready; ++i)
        {
            cpp.ready();
            d_start_line_ready(&c);
        }

        D_HY_CHECK(cpp.ready_count() == d_start_line_ready_count(&c, &fired));
        D_HY_CHECK(cpp.fired() == fired);
        D_HY_CHECK(!fired);
        D_HY_CHECK(cpp.wait_until_ready_for(std::chrono::milliseconds(0)) ==
                   d_start_line_timedwait_until_ready(&c, &parity_past));
        D_HY_CHECK(cpp.wait_until_ready_for(std::chrono::milliseconds(0)) ==
                   (ready >= expected));

        // the signal, then the workers that come after it
        cpp.signal();
        d_start_line_signal(&c);
        cpp.go();
        d_start_line_go(&c);
        cpp.ready_and_go();
        d_start_line_ready_and_go(&c);

        D_HY_CHECK(cpp.ready_count() == d_start_line_ready_count(&c, &fired));
        D_HY_CHECK(cpp.ready_count() == ready + 1u);
        D_HY_CHECK(cpp.fired() == fired);
        D_HY_CHECK(fired);

        d_start_line_destroy(&c);
    }

    return true;
}

/*
tests_sync_parity_wait_bounds
  Tests the C++ timeouts at their bounds, which the C deadline cannot say
alike: a timeout of none or below none on a closed latch gives `false` at
once; one of 50 ms waits about that long; the longest timeouts on an open
latch give `true` at once; a timeout of seconds ends `true` when another
thread opens the gate within it; and a timeout longer than a deadline can
say waits, with none, until another thread opens the gate.
*/
bool tests_sync_parity_wait_bounds()
{
    dt::DTestLatch closed(1);
    dt::DTestLatch open(0);
    dt::DTestGate  gate;
    dt::DTestGate  soon;

    D_HY_CHECK(!closed.wait_for(std::chrono::milliseconds(0)));
    D_HY_CHECK(!closed.wait_for(std::chrono::milliseconds(-5)));
    // the parentheses keep windows.h's min and max macros, which dcoord.h
    // brings in on Windows, off the names
    D_HY_CHECK(!closed.wait_for((std::chrono::nanoseconds::min)()));
    D_HY_CHECK(open.wait_for((std::chrono::hours::max)()));
    D_HY_CHECK(open.wait_for((std::chrono::nanoseconds::max)()));
    D_HY_CHECK(open.wait_for(std::chrono::duration<double>(1.0e300)));

    // 50 ms, waited
    const std::chrono::steady_clock::time_point began =
        std::chrono::steady_clock::now();

    D_HY_CHECK(!closed.wait_for(std::chrono::milliseconds(50)));
    D_HY_CHECK(std::chrono::steady_clock::now() - began >=
               std::chrono::milliseconds(40));

    // seconds, ended early by an open
    std::thread soon_opener(
        [&soon]()
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            soon.open();
        });

    D_HY_CHECK(soon.wait_for(std::chrono::seconds(10)));

    soon_opener.join();

    std::thread opener(
        [&gate]()
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            gate.open();
        });

    // about 114 years: past what a deadline says, so no deadline at all
    D_HY_CHECK(gate.wait_for(std::chrono::hours(1000000)));

    opener.join();

    D_HY_CHECK(gate.pass_count() == 1u);

    return true;
}

NS_END  // testing
NS_END  // djinterp
