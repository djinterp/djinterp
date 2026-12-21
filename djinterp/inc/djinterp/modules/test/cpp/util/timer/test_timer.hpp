/*******************************************************************************
* djinterp [test]                                                 test_timer.hpp
*
* DTest's timer, for the C++ face.
*   It is the generic timer (cpp/util/timer/timer.hpp), and nothing
* DTest-specific beyond the milliseconds DTest reports in. C's counterpart is
* modules/test/c/test_timer.h, also a wrapper.
*
*   Derived. DTestTimer<Clock, Duration> is a djinterp::DTimer<Clock, Duration>:
* starting, stopping, the five operations, the limit and the children are the
* generic timer's own.
*
*   Timed by hand. Nothing here knows about events: a suite starts and stops a
* test timer itself, or binds the handlers of test_timer_event.hpp, the tie-in,
* to time the span between two events.
*
*   C++11 or later.
*
* HOW TO USE
* ----------
*     DTestTimer<> t;
*
*     t.start();
*     // the work
*     t.stop();
*     t.elapsed_ms();                     // for the report
*
*   test_timer_event.hpp times a span between two events instead.
*
* OPTIONS
* -------
*   The clock and the duration, as template arguments, and the limit given to
* the constructor.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/util/timer/test_timer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.08
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TIMER
    ---------
*/

#ifndef DJINTERP_TEST_UTIL_TIMER_TEST_TIMER_HPP
#define DJINTERP_TEST_UTIL_TIMER_TEST_TIMER_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port to C++98 waits until
// something needs it.
#include "../../../../../env/env.h"  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <chrono>  // std::chrono::steady_clock, std::chrono::duration
#include <ratio>   // std::milli
// djinterp
#include "../../../../../cpp/djinterp.hpp"          // framework root
#include "../../../../../cpp/util/timer/timer.hpp"  // DTimer


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE TIMER
//==============================================================================

// DTestTimer
//   class: the generic timer, as DTest's, reporting in milliseconds. For
// example:
//
//     DTestTimer<> t;
//     t.start();
//     // the work
//     t.stop();
//     double ms = t.elapsed_ms();
template<typename Clock    = std::chrono::steady_clock,
         typename Duration = typename Clock::duration>
class DTestTimer : public DTimer<Clock, Duration>
{
public:
    using base_type     = DTimer<Clock, Duration>;
    using clock_type    = Clock;
    using duration_type = Duration;
    using rep_type      = typename Duration::rep;

    // the generic timer's constructors: (), and (max)
    using base_type::base_type;

    /**
     * @brief Gives the elapsed time in milliseconds, for reports.
     *
     * @return the elapsed duration, an open interval included, in
     *         milliseconds.
     */
    double elapsed_ms() const
    {
        return std::chrono::duration<double, std::milli>(
                   this->elapsed()).count();
    }
};

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_UTIL_TIMER_TEST_TIMER_HPP
