/*******************************************************************************
* djinterp [utility]                                      timer_tests_atomic.cpp
*
* The timer suite's tests for DAtomicTimer: its operations on the
* hand-advanced test clock, and the order in which start and stop read the
* clock and the timer's word, on a clock that can let another start or stop
* in between.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/timer/timer_tests_atomic.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "timer_tests.hpp"
#include "../../../../../inc/djinterp/cpp/util/timer/atomic_timer.hpp"


NS_DJINTERP
NS_TESTING

namespace
{

// between_clock
//   helper: a hand-driven nanosecond clock that, once armed, lets something
// happen between the moment it is read and the moment its reading is used:
// now() takes the reading, then runs the hook once, then returns the
// reading, as a thread preempted just after reading the clock would.
struct between_clock
{
    using duration   = std::chrono::nanoseconds;
    using rep        = duration::rep;
    using period     = duration::period;
    using time_point = std::chrono::time_point<between_clock, duration>;

    static constexpr bool is_steady = true;

    static
    time_point now() D_NOEXCEPT
    {
        const rep reading = s_ticks;

        // the hook runs once, and is gone before it runs
        if (s_hook != nullptr)
        {
            void (*const hook)() = s_hook;

            s_hook = nullptr;
            hook();
        }

        return time_point(duration(reading));
    }

    static rep    s_ticks;
    static void (*s_hook)();
};

between_clock::rep between_clock::s_ticks = 0;
void (*between_clock::s_hook)()           = nullptr;

// DBetweenTimer
//   type: the atomic timer under test, on the clock above.
using DBetweenTimer = DAtomicTimer<between_clock, DNsec>;

// g_between
//   variable: the timer the hooks act on.
DBetweenTimer* g_between = nullptr;

// the other thread: stops the timer at 300, and starts it again at 350
void restart_at_350()
{
    between_clock::s_ticks = 300;
    g_between->stop();
    between_clock::s_ticks = 350;
    g_between->start();

    return;
}

// the other thread: starts the stopped timer at 150, stops it at 200
void run_150_to_200()
{
    between_clock::s_ticks = 150;
    g_between->start();
    between_clock::s_ticks = 200;
    g_between->stop();

    return;
}

}   // namespace

/*
tests_atomic_timer_operations
  DAtomicTimer.
  Tests the following:
  - start, stop and elapsed act as timer's, on the test clock
  - a second start, or a stop of a stopped timer, is refused
  - increment, decrement and compare act on the elapsed time
*/
bool tests_atomic_timer_operations()
{
    reset_clock();

    DAtomicTimer<test_clock, DMsec> t;
    DAtomicTimer<test_clock, DMsec> other;

    D_TM_CHECK(t.try_start());
    D_TM_CHECK(!t.try_start());
    test_clock::advance(DMsec(30));
    D_TM_CHECK(t.elapsed() == DMsec(30));
    D_TM_CHECK(t.try_stop());
    D_TM_CHECK(!t.try_stop());
    test_clock::advance(DMsec(30));
    D_TM_CHECK(t.elapsed() == DMsec(30));
    D_TM_CHECK(t.increment(DMsec(5)));
    D_TM_CHECK(t.decrement(DMsec(10)));
    D_TM_CHECK(t.elapsed() == DMsec(25));
    D_TM_CHECK(other.increment(DMsec(1)));
    D_TM_CHECK(t.compare(other) == 1);

    return true;
}

/*
tests_atomic_timer_clock_order
  Start and stop read the clock after the word they act on.
  Tests the following:
  - a stop whose clock reading another thread's stop and start overtake
    keeps the time so far: the stop retries with a later reading, so none
    is lost
  - a start whose reading another thread's start and stop overtake does not
    count that thread's interval twice
*/
bool tests_atomic_timer_clock_order()
{
    DBetweenTimer t;

    g_between = &t;

    // a stop, overtaken by a stop at 300 and a start at 350: it retries,
    // and closes the new interval at 350
    between_clock::s_ticks = 100;
    t.start();
    between_clock::s_ticks = 200;
    between_clock::s_hook  = &restart_at_350;
    t.stop();
    D_TM_CHECK(t.elapsed() == DNsec(200));

    // a start, overtaken by a start at 150 and a stop at 200
    t.reset();
    D_TM_CHECK(t.increment(DNsec(50)));
    between_clock::s_ticks = 100;
    between_clock::s_hook  = &run_150_to_200;
    t.start();
    between_clock::s_ticks = 300;
    D_TM_CHECK(t.elapsed() <= DNsec(200));
    D_TM_CHECK(t.elapsed() >= DNsec(100));

    g_between = nullptr;

    return true;
}

NS_END  // testing
NS_END  // djinterp
