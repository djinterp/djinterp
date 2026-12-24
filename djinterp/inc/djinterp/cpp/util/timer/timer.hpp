/*******************************************************************************
* djinterp [utility]                                                   timer.hpp
*
* A nestable timer on any clock and duration.
*   DTimer starts, stops, says how long it has run, and may carry a limit past
* which it reads as expired. It shares the five operations every counter and
* timer in djinterp has: increment and decrement, which add and remove time
* directly; compare, by elapsed time; merge, which adds another timer's
* elapsed time; and reset. Its thread-safe forms are atomic_timer.hpp and
* mutex_timer.hpp; the bindings that drive any of them when an event fires are
* timer_event.hpp's. C's counterpart is c/util/timer/timer.h.
*
*   Timers nest two ways. A timer owns children, stored by value and gone with
* it, and observes others, stored by pointer, whose lifetimes are the
* caller's.
*
*   C++11 or later: below it this header is empty. env.h detects the version;
* djinterp.hpp gives the namespace macros.
*
* HOW TO USE
* ----------
*     DTimer<> span;
*
*     span.start();
*     // the work
*     span.stop();
*     span.elapsed();                     // a Duration
*
* OPTIONS
* -------
*   The clock and the duration, as template arguments, and the limit given to
* the constructor, after which the timer reads as expired.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/timer/timer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TIMER
    ---------
    1.  DTimer
         1.  Construction
         2.  Operations
         3.  Accessors
         4.  Owned children
         5.  Observed timers
         6.  Time, held in range
*/

#ifndef DJINTERP_UTIL_TIMER_HPP
#define DJINTERP_UTIL_TIMER_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error.
// Every level compiles first; a port down waits until something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <chrono>   // std::chrono::steady_clock, duration_cast, time_point
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  THE TIMER
//==============================================================================

// 1.1    DTimer
//------------------------------------------------------------------------------
// DTimer
//   class: a nestable timer on a chosen clock and duration, with an optional
// limit. It sums the time between each start and the stop after it; once the
// sum meets a limit set at construction, it reads as expired. `Clock` meets
// the Clock named requirement; `Duration` is a std::chrono::duration.
template<typename Clock    = std::chrono::steady_clock,
         typename Duration = typename Clock::duration>
class DTimer
{
private:
    using self_type      = DTimer<Clock, Duration>;
    using children_type  = std::vector<self_type>;
    using observed_type  = std::vector<self_type*>;
    using time_point     = std::chrono::time_point<Clock, Duration>;

public:
    using clock_type    = Clock;
    using duration_type = Duration;
    using rep_type      = typename Duration::rep;
    using size_type     = std::size_t;

    // 1.1.1
    // Construction

    /**
     * @brief Makes a stopped timer at zero, with no limit.
     */
    DTimer() D_NOEXCEPT
        : m_accumulated(Duration::zero()),
          m_max(Duration::zero()),
          m_start_point(),
          m_running(false),
          m_has_max(false),
          m_children(),
          m_observed()
    {}

    /**
     * @brief Makes a stopped timer at zero, with a limit.
     *
     * @param[in] _max  the limit: the timer reads as expired once its time
     *                  meets it.
     */
    explicit
    DTimer(
        Duration _max
    ) D_NOEXCEPT
        : m_accumulated(Duration::zero()),
          m_max(_max),
          m_start_point(),
          m_running(false),
          m_has_max(true),
          m_children(),
          m_observed()
    {}

    // 1.1.2
    // Operations

    /**
     * @brief Starts the timer, or resumes it.
     *
     * @note Does nothing to a running timer, or an expired one.
     */
    void start() D_NOEXCEPT
    {
        if ( (m_running) ||
             (expired()) )
        {
            return;
        }

        m_start_point = Clock::now();
        m_running     = true;

        return;
    }

    /**
     * @brief Stops the timer, adding the time since its start.
     *
     * @note Does nothing to a stopped timer. The sum is held at
     *       Duration::max(), as increment holds it.
     */
    void stop() D_NOEXCEPT
    {
        if (!m_running)
        {
            return;
        }

        bool is_exact = true;

        m_accumulated = m_add_held(m_accumulated,
                                   m_open_interval(),
                                   is_exact);
        m_running     = false;

        return;
    }

    /**
     * @brief Stops the timer, if running, and clears its time.
     *
     * @note Children and observed timers are left as they are.
     */
    void reset() D_NOEXCEPT
    {
        m_running     = false;
        m_accumulated = Duration::zero();

        return;
    }

    /**
     * @brief Adds time directly, of either sign.
     *
     * @param[in] _amount  the time to add; negative to remove.
     * @return `true` when the whole amount applied; `false` when the time was
     *         held at zero or at Duration::max().
     *
     * A running timer's open interval runs on top of the time added.
     */
    bool increment(
        Duration _amount
    ) D_NOEXCEPT
    {
        bool exact = true;

        m_accumulated = m_add_held(m_accumulated,
                                   _amount,
                                   exact);

        return exact;
    }

    /**
     * @brief Removes time directly, as increment adds it.
     *
     * @param[in] _amount  the time to remove; negative to add.
     * @return `true` when the whole amount applied; `false` when the time was
     *         held at zero or at Duration::max().
     *
     * Only closed intervals shorten: removing more than they hold stops at
     * zero.
     */
    bool decrement(
        Duration _amount
    ) D_NOEXCEPT
    {
        // a positive amount, and zero, negate safely
        if (!(_amount < Duration::zero()))
        {
            return increment(Duration::zero() - _amount);
        }

        // a negative amount rises; Duration::min() has no negation, so the
        // rise is taken one tick short and then that tick
        const bool first  = increment(Duration::zero() -
                                      (_amount + Duration(1)));
        const bool second = increment(Duration(1));

        return ( (first) &&
                 (second) );
    }

    /**
     * @brief Compares two timers by elapsed time, open intervals included.
     *
     * @param[in] _other  the timer to compare with.
     * @return -1, 0 or 1 as this timer has run less than, as long as, or
     *         longer than `_other`.
     */
    int compare(
        const self_type& _other
    ) const D_NOEXCEPT
    {
        const Duration mine   = elapsed();
        const Duration theirs = _other.elapsed();

        return (mine < theirs) ? -1 : ( (theirs < mine) ? 1 : 0 );
    }

    /**
     * @brief Adds another timer's elapsed time, its open interval included,
     *        as increment does.
     *
     * @note Children are not merged; a timer merged into itself doubles its
     *       time once.
     *
     * @param[in] _other  the timer whose time is added.
     * @return `true` when the whole time applied.
     */
    bool merge(
        const self_type& _other
    ) D_NOEXCEPT
    {
        return increment(_other.elapsed());
    }

    /**
     * @brief Resets this timer and every owned child, recursively.
     *
     * @note Observed timers are left as they are.
     */
    void reset_all() D_NOEXCEPT
    {
        reset();

        for (auto& child : m_children)
        {
            child.reset_all();
        }

        return;
    }

    // 1.1.3
    // Accessors

    /**
     * @brief Gives the time run, the open interval of a running timer
     *        included.
     *
     * @return the time, held at Duration::max() rather than overflowing.
     */
    Duration elapsed() const D_NOEXCEPT
    {
        if (m_running)
        {
            bool is_exact = true;

            return m_add_held(m_accumulated,
                              m_open_interval(),
                              is_exact);
        }

        return m_accumulated;
    }

    /**
     * @brief Gives the limit.
     *
     * @return the limit, or zero when none is set.
     */
    Duration (max)() const D_NOEXCEPT
    {
        return m_max;
    }

    /**
     * @brief Says whether a limit is set.
     *
     * @return `true` when one is.
     */
    bool has_max() const D_NOEXCEPT
    {
        return m_has_max;
    }

    /**
     * @brief Says whether the timer is running.
     *
     * @return `true` when it is.
     */
    bool running() const D_NOEXCEPT
    {
        return m_running;
    }

    /**
     * @brief Says whether the timer has met its limit.
     *
     * @return `true` when a limit is set and the time meets or exceeds it.
     */
    bool expired() const D_NOEXCEPT
    {
        if (!m_has_max)
        {
            return false;
        }

        return (elapsed() >= m_max);
    }

    /**
     * @brief Gives the time left before the limit.
     *
     * @return the time left, or zero when no limit is set or it has passed.
     */
    Duration remaining() const D_NOEXCEPT
    {
        if (!m_has_max)
        {
            return Duration::zero();
        }

        auto rem = m_max - elapsed();

        if (rem < Duration::zero())
        {
            return Duration::zero();
        }

        return rem;
    }

    // 1.1.4
    // Owned children

    /**
     * @brief Makes an owned child timer, with no limit, and adds it to this
     *        one.
     *
     * @warning Allocates; a later add_child may move every child, so a
     *          reference from an earlier call no longer holds.
     *
     * @return the new child.
     */
    self_type& add_child()
    {
        m_children.emplace_back();

        return m_children.back();
    }

    /**
     * @brief Makes an owned child timer, with a limit, and adds it to this
     *        one.
     *
     * @warning Allocates; a later add_child may move every child, so a
     *          reference from an earlier call no longer holds.
     *
     * @param[in] _max  the child's limit.
     * @return the new child.
     */
    self_type& add_child(
        Duration _max
    )
    {
        m_children.emplace_back(_max);

        return m_children.back();
    }

    /**
     * @brief Gives an owned child.
     *
     * @param[in] _index  its index; below child_count().
     * @return the child.
     */
    self_type& child(
        size_type _index
    )
    {
        return m_children[_index];
    }

    /**
     * @brief Gives an owned child, read-only.
     *
     * @param[in] _index  its index; below child_count().
     * @return the child.
     */
    const self_type& child(
        size_type _index
    ) const
    {
        return m_children[_index];
    }

    /**
     * @brief Gives the number of owned children.
     *
     * @return the number.
     */
    size_type child_count() const D_NOEXCEPT
    {
        return m_children.size();
    }

    // 1.1.5
    // Observed timers

    /**
     * @brief Adds a timer this one observes but does not own.
     *
     * @warning Allocates.
     *
     * @param[in] _target  the timer observed.
     * @pre `_target` outlives this timer; the caller sees to it.
     */
    void observe(
        self_type& _target
    )
    {
        m_observed.push_back(&_target);

        return;
    }

    /**
     * @brief Gives an observed timer.
     *
     * @param[in] _index  its index.
     * @return the timer, or `nullptr` when `_index` is out of range.
     */
    self_type* observed(
        size_type _index
    ) const D_NOEXCEPT
    {
        if (_index >= m_observed.size())
        {
            return D_NULLPTR;
        }

        return m_observed[_index];
    }

    /**
     * @brief Gives the number of observed timers.
     *
     * @return the number.
     */
    size_type observed_count() const D_NOEXCEPT
    {
        return m_observed.size();
    }

private:
    // 1.1.6
    // Time, held in range

    /**
     * @brief Gives the time since the last start.
     *
     * @return the time, held at zero should the clock read earlier than it
     *         did then, as the C timer holds it.
     */
    Duration m_open_interval() const D_NOEXCEPT
    {
        const Duration open =
            std::chrono::duration_cast<Duration>(Clock::now() -
                                                 m_start_point);

        return (open < Duration::zero()) ? Duration::zero() : open;
    }

    /**
     * @brief Adds two times, held to [zero, Duration::max()].
     *
     * @param[in]  _value     the time added to; within that range.
     * @param[in]  _amount    the time added, of either sign.
     * @param[out] _is_exact  cleared when the sum was held.
     * @return the sum, held.
     *
     * `_value` lies in the range, so the sum is formed only where it cannot
     * overflow.
     */
    static
    Duration m_add_held(
        Duration _value,
        Duration _amount,
        bool&    _is_exact
    ) D_NOEXCEPT
    {
        // a rise: compared against the room left before adding
        if (Duration::zero() < _amount)
        {
            if ( ((Duration::max)() - _amount) < _value )
            {
                _is_exact = false;

                return (Duration::max)();
            }

            return _value + _amount;
        }

        // a fall: _value is not negative, so the sum cannot overflow
        const Duration sum = _value + _amount;

        // held at zero
        if (sum < Duration::zero())
        {
            _is_exact = false;

            return Duration::zero();
        }

        return sum;
    }

    Duration      m_accumulated;
    Duration      m_max;
    time_point    m_start_point;
    bool          m_running;
    bool          m_has_max;
    children_type m_children;
    observed_type m_observed;
};

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_UTIL_TIMER_HPP
