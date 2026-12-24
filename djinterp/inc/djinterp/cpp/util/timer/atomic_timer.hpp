/*******************************************************************************
* djinterp [utility]                                            atomic_timer.hpp
*
* A lock-free timer.
*   DAtomicTimer gives timer.hpp's operations over a timer whose whole state is
* one atomic word, changed by compare-and-swap. A timer's state is two things,
* the time so far and whether an interval is open, and DTimer keeps them in
* separate members; here both fold into one integer of the duration's rep, so
* a start, a stop or a step is one compare-and-swap:
*
*     state = 2 * v + running
*
* where, stopped, v is the elapsed ticks and, running, v is the elapsed ticks
* less the clock's reading when the interval opened, so that the time now is
* v plus the clock's reading now. C's counterpart is c/util/timer/
* timer_atomic.h, which uses the same word.
*
*   What the folding costs. Elapsed time saturates at half the rep's range
* (max_ticks), and the clock's readings, in ticks since its epoch, must stay
* within it, as steady_clock's do. A running timer no longer keeps its closed
* intervals apart from its open one, so decrement takes time from the whole,
* open interval included, where DTimer takes it from the closed intervals only;
* and a clock wound back below an interval's start takes time off where DTimer
* counts none. Both stop at zero. And there are no children: nesting needs
* coordination that one word cannot carry, so DMutexTimer nests instead. Last, a
* stop delayed between its reading of the clock and its swap, while other
* threads stop the timer and start it again at one tick, finds the word as it
* was, so its swap succeeds and it closes at its reading: the timer loses the
* delay, the time from that reading to the swap. It never gains and never wraps.
* A coarse duration, as microseconds, makes a stop and a start at one tick
* common; nanoseconds on steady_clock all but never meet. Choose nanoseconds for
* a timer stopped and started in quick succession, and DMutexTimer where every
* tick must count.
*
*   Beside the others. timer.hpp holds the unsynchronized DTimer, and
* mutex_timer.hpp the DMutexTimer that nests.
*
*   C++11 or later, and a signed integral rep.
*
* HOW TO USE
* ----------
*     DAtomicTimer<> busy;
*
*     busy.start();                       // from any thread
*     busy.stop();
*
* OPTIONS
* -------
*   The clock and the duration, as template arguments, and the limit, fixed at
* construction.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/timer/atomic_timer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ATOMIC TIMER
    ----------------
    1.  DAtomicTimer
         1.  Construction
         2.  Operations
         3.  Accessors
         4.  The state word
    2.  max_ticks, before C++17
*/

#ifndef DJINTERP_UTIL_TIMER_ATOMIC_TIMER_HPP
#define DJINTERP_UTIL_TIMER_ATOMIC_TIMER_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error.
// Every level compiles first; a port down waits until something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <atomic>       // std::atomic, std::memory_order_*
#include <chrono>       // std::chrono::steady_clock, duration_cast
#include <limits>       // std::numeric_limits
#include <type_traits>  // std::is_integral, std::is_signed
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "./timer.hpp"         // DTimer, for merge


NS_DJINTERP


//==============================================================================
// 1.  THE ATOMIC TIMER
//==============================================================================

// 1.1    DAtomicTimer
//------------------------------------------------------------------------------
// DAtomicTimer
//   class: a lock-free timer on a chosen clock and duration, with an optional
// limit: DTimer's operations, without children. `Clock` meets the Clock named
// requirement; `Duration` is a std::chrono::duration whose rep is a signed
// integer.
template<typename Clock    = std::chrono::steady_clock,
         typename Duration = typename Clock::duration>
class DAtomicTimer
{
private:
    using self_type = DAtomicTimer<Clock, Duration>;
    using base_type = DTimer<Clock, Duration>;
    using rep       = typename Duration::rep;

    D_STATIC_ASSERT(( (std::is_integral<rep>::value) &&
                      (std::is_signed<rep>::value) ),
                    "DAtomicTimer: the duration's rep must be a signed "
                    "integer, so the state fits one atomic word");

public:
    using clock_type    = Clock;
    using duration_type = Duration;
    using rep_type      = rep;

    // max_ticks
    //   constant: the most ticks a DAtomicTimer holds: half the rep's range,
    // so that v and the running bit fit one word.
    static D_CONSTEXPR_VAR rep max_ticks = (std::numeric_limits<rep>::max)() / 2;

    // 1.1.1
    // Construction

    /**
     * @brief Makes a stopped timer at zero, with no limit.
     */
    DAtomicTimer() D_NOEXCEPT
        : m_state(0),
          m_max(Duration::zero()),
          m_has_max(false)
    {}

    /**
     * @brief Makes a stopped timer at zero, with a limit.
     *
     * @param[in] _max  the limit; the timer is expired once its elapsed time
     *                  reaches or exceeds it.
     */
    explicit
    DAtomicTimer(
        Duration _max
    ) D_NOEXCEPT
        : m_state(0),
          m_max(_max),
          m_has_max(true)
    {}

    // 1.1.2
    // Operations

    /**
     * @brief Starts or resumes the timer; does nothing if it is running or
     *        expired.
     */
    void start() D_NOEXCEPT
    {
        (void)try_start();

        return;
    }

    /**
     * @brief Stops the timer, closing the open interval into the elapsed
     *        time; does nothing if it is not running.
     */
    void stop() D_NOEXCEPT
    {
        (void)try_stop();

        return;
    }

    /**
     * @brief Starts the timer, reporting whether this call did.
     *
     * @note Of two threads starting a stopped timer, one starts it and the
     *       other is refused.
     *
     * @return `true` when this call started the timer; `false` when it was
     *         running or expired.
     */
    bool try_start() D_NOEXCEPT
    {
        rep state = m_state.load(std::memory_order_acquire);

        // compute from what was loaded; retry when someone else moved it
        for (;;)
        {
            const rep v = m_value_of(state);

            // the two states that cannot start
            if ( (m_running_of(state)) ||
                 ( (m_has_max) &&
                   (m_max.count() <= v) ) )
            {
                return false;
            }

            // the clock, read after the word it is set against: a reading
            // from before another thread moved the word would open the
            // interval at a time before that thread's
            const rep now      = m_now_ticks();
            bool      is_exact = true;
            const rep opened   = m_held_difference(v,
                                                   now,
                                                   -max_ticks,
                                                   max_ticks,
                                                   is_exact);

            // publish; on failure `state` holds the newer word
            if (m_state.compare_exchange_weak(state,
                                              m_encode(opened,
                                                       true),
                                              std::memory_order_acq_rel,
                                              std::memory_order_acquire))
            {
                return true;
            }
        }
    }

    /**
     * @brief Stops the timer, reporting whether this call did.
     *
     * @return `true` when this call stopped the timer; `false` when it was
     *         not running.
     */
    bool try_stop() D_NOEXCEPT
    {
        rep state = m_state.load(std::memory_order_acquire);

        // compute from what was loaded; retry when someone else moved it
        for (;;)
        {
            // nothing to stop
            if (!m_running_of(state))
            {
                return false;
            }

            // the clock, read after the word it closes: a reading from
            // before another thread restarted the timer would close the
            // new interval at a time before it opened, and the time so far,
            // held at zero, would be lost, as the C form reads it too
            const rep now    = m_now_ticks();
            const rep closed = m_time_of(state,
                                         now);

            // publish; on failure `state` holds the newer word
            if (m_state.compare_exchange_weak(state,
                                              m_encode(closed,
                                                       false),
                                              std::memory_order_acq_rel,
                                              std::memory_order_acquire))
            {
                return true;
            }
        }
    }

    /**
     * @brief Stops the timer and clears all accumulated time, in one store.
     *
     * @post The timer is stopped at zero; its limit is unchanged.
     */
    void reset() D_NOEXCEPT
    {
        m_state.store(0,
                      std::memory_order_release);

        return;
    }

    /**
     * @brief Adds `_amount` to the elapsed time, in one successful
     *        compare-and-swap.
     *
     * @param[in] _amount  the duration; negative removes time.
     * @return `true` when the full amount applied; `false` when the elapsed
     *         time was held at zero or at max_ticks.
     */
    bool increment(
        Duration _amount
    ) D_NOEXCEPT
    {
        return m_step(_amount.count(),
                      false);
    }

    /**
     * @brief Removes `_amount` from the elapsed time, in one successful
     *        compare-and-swap.
     *
     * @note Running, the time comes off the whole, so the open interval may
     *       be shortened.
     *
     * @param[in] _amount  the duration; negative adds time.
     * @return as increment.
     */
    bool decrement(
        Duration _amount
    ) D_NOEXCEPT
    {
        return m_step(_amount.count(),
                      true);
    }

    /**
     * @brief Three-way comparison by elapsed time, each timer read once.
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
     * @brief Adds `_other`'s elapsed time, read once, in one step.
     *
     * @note Merging a timer into itself doubles its time once.
     *
     * @param[in] _other  the timer whose elapsed time is added.
     * @return as increment.
     */
    bool merge(
        const self_type& _other
    ) D_NOEXCEPT
    {
        return increment(_other.elapsed());
    }

    /**
     * @brief Adds a plain timer's elapsed time, read before the step.
     *
     * @param[in] _other  the plain timer; the caller's, and not synchronized.
     * @return as increment.
     */
    bool merge(
        const base_type& _other
    ) D_NOEXCEPT
    {
        return increment(_other.elapsed());
    }

    // 1.1.3
    // Accessors

    /**
     * @brief Gives the elapsed time of one load.
     *
     * @return the elapsed time, reading the clock only when the timer is
     *         running.
     */
    Duration elapsed() const D_NOEXCEPT
    {
        const rep state = m_state.load(std::memory_order_acquire);

        return Duration(m_time_of(state,
                                  (m_running_of(state)) ? m_now_ticks()
                                                        : rep(0)));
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
     * @return `true` when the timer can expire.
     */
    bool has_max() const D_NOEXCEPT
    {
        return m_has_max;
    }

    /**
     * @brief Says whether the timer is running.
     *
     * @return the running bit of one load.
     */
    bool running() const D_NOEXCEPT
    {
        return m_running_of(m_state.load(std::memory_order_acquire));
    }

    /**
     * @brief Says whether the timer has reached its limit.
     *
     * @return `true` when a limit is set and the elapsed time meets or
     *         exceeds it.
     */
    bool expired() const D_NOEXCEPT
    {
        return ( (m_has_max) &&
                 (m_max <= elapsed()) );
    }

    /**
     * @brief Gives the time left before the limit.
     *
     * @return the limit less the elapsed time; zero when no limit is set or
     *         the timer is expired.
     */
    Duration remaining() const D_NOEXCEPT
    {
        // no limit to approach
        if (!m_has_max)
        {
            return Duration::zero();
        }

        const Duration done = elapsed();

        return (done < m_max) ? (m_max - done) : Duration::zero();
    }

private:
    // not copyable: the state is atomic
    D_DELETED_FN(DAtomicTimer(const DAtomicTimer&))

    D_DELETED_FN(DAtomicTimer& operator=(const DAtomicTimer&))

    // 1.1.4
    // The state word

    /**
     * @brief Reads the clock.
     *
     * @return the reading, in ticks of Duration since the clock's epoch.
     */
    static
    rep m_now_ticks() D_NOEXCEPT
    {
        return std::chrono::duration_cast<Duration>(
                   Clock::now().time_since_epoch()).count();
    }

    /**
     * @brief Encodes v and the running bit as a state word.
     *
     * @param[in] _v           the value; within +/-max_ticks, so the word
     *                         cannot overflow.
     * @param[in] _is_running  whether an interval is open.
     * @return 2 * `_v` + `_is_running`.
     */
    static D_CONSTEXPR
    rep m_encode(
        rep  _v,
        bool _is_running
    ) D_NOEXCEPT
    {
        return static_cast<rep>( (_v * 2) + ( (_is_running) ? 1 : 0 ) );
    }

    /**
     * @brief Says whether a state word's interval is open.
     *
     * @param[in] _state  the word.
     * @return its running bit.
     */
    static D_CONSTEXPR
    bool m_running_of(
        rep _state
    ) D_NOEXCEPT
    {
        return ( (_state % 2) != 0 );
    }

    /**
     * @brief Gives a state word's v.
     *
     * @param[in] _state  the word.
     * @return (`_state` - its running bit) / 2, exact for either sign.
     */
    static D_CONSTEXPR
    rep m_value_of(
        rep _state
    ) D_NOEXCEPT
    {
        return static_cast<rep>(
                   (_state - ( (m_running_of(_state)) ? 1 : 0 )) / 2 );
    }

    /**
     * @brief Gives `_a` + `_b`, held to [`_lo`, `_hi`].
     *
     * @note The sum is formed only where it cannot overflow.
     *
     * @param[in]  _a         the value.
     * @param[in]  _b         the amount.
     * @param[in]  _lo        the lower bound.
     * @param[in]  _hi        the upper bound; not below `_lo`.
     * @param[out] _is_exact  cleared when the sum was held.
     * @return the held sum.
     */
    static
    rep m_held_sum(
        rep   _a,
        rep   _b,
        rep   _lo,
        rep   _hi,
        bool& _is_exact
    ) D_NOEXCEPT
    {
        // past the rep's top: held at the upper bound
        if ( (rep(0) < _b) &&
             (((std::numeric_limits<rep>::max)() - _b) < _a) )
        {
            _is_exact = false;

            return _hi;
        }

        // past the rep's bottom: held at the lower bound
        if ( (_b < rep(0)) &&
             (_a < ((std::numeric_limits<rep>::min)() - _b)) )
        {
            _is_exact = false;

            return _lo;
        }

        const rep sum = static_cast<rep>(_a + _b);

        // within the rep; now within the bounds
        if (sum < _lo)
        {
            _is_exact = false;

            return _lo;
        }

        // above the upper bound
        if (_hi < sum)
        {
            _is_exact = false;

            return _hi;
        }

        return sum;
    }

    /**
     * @brief Gives `_a` - `_b`, held to [`_lo`, `_hi`], as m_held_sum.
     *
     * @note The rep's minimum, which has no negation, is taken as a step down
     *       by the maximum and then by one.
     *
     * @param[in]  _a         the value.
     * @param[in]  _b         the amount.
     * @param[in]  _lo        the lower bound.
     * @param[in]  _hi        the upper bound; not below `_lo`.
     * @param[out] _is_exact  cleared when the difference was held.
     * @return the held difference.
     */
    static
    rep m_held_difference(
        rep   _a,
        rep   _b,
        rep   _lo,
        rep   _hi,
        bool& _is_exact
    ) D_NOEXCEPT
    {
        // every other amount negates safely
        if (_b != (std::numeric_limits<rep>::min)())
        {
            return m_held_sum(_a,
                              static_cast<rep>(-_b),
                              _lo,
                              _hi,
                              _is_exact);
        }

        const rep first = m_held_sum(_a,
                                     (std::numeric_limits<rep>::max)(),
                                     _lo,
                                     _hi,
                                     _is_exact);

        return m_held_sum(first,
                          rep(1),
                          _lo,
                          _hi,
                          _is_exact);
    }

    /**
     * @brief Gives the elapsed ticks a state word stands for.
     *
     * @param[in] _state  the word.
     * @param[in] _now    the clock's reading; used only when running.
     * @return v when stopped; v + `_now`, held to [0, max_ticks], when
     *         running.
     */
    static
    rep m_time_of(
        rep _state,
        rep _now
    ) D_NOEXCEPT
    {
        bool is_exact = true;

        return (m_running_of(_state))
                   ? m_held_sum(m_value_of(_state),
                                _now,
                                rep(0),
                                max_ticks,
                                is_exact)
                   : m_value_of(_state);
    }

    /**
     * @brief Moves the elapsed time by `_amount` ticks with one successful
     *        compare-and-swap.
     *
     * @note Stopped, v is the time and moves within [0, max_ticks]; running,
     *       v moves within the range that keeps v + now there. The clock is
     *       read only when a running word is first seen.
     *
     * @param[in] _amount        the ticks.
     * @param[in] _is_decrement  `true` to subtract `_amount`, `false` to add
     *                           it.
     * @return whether the published step applied in full.
     */
    bool m_step(
        rep  _amount,
        bool _is_decrement
    ) D_NOEXCEPT
    {
        rep  state   = m_state.load(std::memory_order_acquire);
        rep  now     = 0;
        bool has_now = false;

        // compute from what was loaded; retry when someone else moved it
        for (;;)
        {
            const bool is_running = m_running_of(state);

            // the clock, once, and only for a running timer
            if ( (is_running) &&
                 (!has_now) )
            {
                now     = m_now_ticks();
                has_now = true;
            }

            bool      is_ignored = true;
            const rep lo         = (is_running)
                                       ? m_held_difference(rep(0),
                                                           now,
                                                           -max_ticks,
                                                           max_ticks,
                                                           is_ignored)
                                       : rep(0);
            const rep hi         = (is_running)
                                       ? m_held_difference(max_ticks,
                                                           now,
                                                           -max_ticks,
                                                           max_ticks,
                                                           is_ignored)
                                       : max_ticks;
            bool      is_exact   = true;
            const rep next       = (_is_decrement)
                                       ? m_held_difference(m_value_of(state),
                                                           _amount,
                                                           lo,
                                                           hi,
                                                           is_exact)
                                       : m_held_sum(m_value_of(state),
                                                    _amount,
                                                    lo,
                                                    hi,
                                                    is_exact);

            // publish; on failure `state` holds the newer word
            if (m_state.compare_exchange_weak(state,
                                              m_encode(next,
                                                       is_running),
                                              std::memory_order_acq_rel,
                                              std::memory_order_acquire))
            {
                return is_exact;
            }
        }
    }

    std::atomic<rep> m_state;    // 2 * v + running; see the file's banner
    Duration         m_max;      // the limit, when m_has_max
    bool             m_has_max;  // whether the timer can expire
};

// 1.2    max_ticks, before C++17
//------------------------------------------------------------------------------
//   before C++17 a static constexpr member that is odr-used needs a
// definition.
#if !D_ENV_LANG_IS_CPP17_OR_HIGHER
    template<typename Clock,
             typename Duration>
    D_CONSTEXPR_VAR typename Duration::rep
    DAtomicTimer<Clock, Duration>::max_ticks;
#endif  // !D_ENV_LANG_IS_CPP17_OR_HIGHER

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_UTIL_TIMER_ATOMIC_TIMER_HPP
