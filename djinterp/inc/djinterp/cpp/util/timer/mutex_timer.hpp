/*******************************************************************************
* djinterp [utility]                                             mutex_timer.hpp
*
* A thread-safe timer behind a lock policy.
*   DMutexTimer holds a DTimer behind a lock policy from the sync module. Every
* public operation takes, through the policy's guards, a read lock (to read)
* or a write lock (to change); no public function gives an unguarded
* reference to the timer inside.
*
*   Locks are taken parent before child. A child must hold no reference back
* to its parent, or the two could deadlock.
*
*   Beside the lock-free form. atomic_timer.hpp's DAtomicTimer folds the three
* coupled fields (the time so far, the start, the running flag) into one word,
* at the cost of half the duration's range, of a decrement that may shorten an
* open interval, and of children. DMutexTimer serves where any of those
* matter; timer.hpp holds the unsynchronized DTimer.
*
*   C++11 or later.
*
* HOW TO USE
* ----------
*     DMutexTimer<> busy;
*
*     busy.start();                       // under the lock
*     busy.stop();
*
* OPTIONS
* -------
*   The clock, the duration and the lock policy, as template arguments, and the
* limit given to the constructor.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/timer/mutex_timer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE MUTEX TIMER
    ---------------
    1.  DMutexTimer
         1.  Construction
         2.  Operations
         3.  Operations that do not wait
         4.  Accessors
         5.  Owned children
         6.  Observed timers
         7.  The mutex
*/

#ifndef DJINTERP_UTIL_TIMER_MUTEX_TIMER_HPP
#define DJINTERP_UTIL_TIMER_MUTEX_TIMER_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error.
// Every level compiles first; a port down waits until something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <chrono>   // std::chrono::steady_clock
#include <cstddef>  // std::size_t
#include <memory>   // std::unique_ptr
#include <vector>   // std::vector
// djinterp
#include "../../djinterp.hpp"          // framework root
#include "../../sync/lock_policy.hpp"  // DDefaultLockPolicy
#include "../../sync/lock_guard.hpp"   // the scoped read, write and try locks
#include "./timer.hpp"                 // DTimer


NS_DJINTERP


//==============================================================================
// 1.  THE MUTEX TIMER
//==============================================================================

// 1.1    DMutexTimer
//------------------------------------------------------------------------------
// DMutexTimer
//   class: a thread-safe nestable timer behind a lock policy. It holds a
// DTimer; a read takes a shared lock where the policy has one, and a change
// an exclusive lock. Its children are DMutexTimers of the same clock,
// duration and policy, each with its own mutex. `Clock` meets the Clock named
// requirement, `Duration` is a std::chrono::duration, and `Policy` is a lock
// policy struct.
template<typename Clock    = std::chrono::steady_clock,
         typename Duration = typename Clock::duration,
         typename Policy   = DDefaultLockPolicy>
class DMutexTimer
{
private:
    using self_type      = DMutexTimer<Clock, Duration, Policy>;
    using base_type      = DTimer<Clock, Duration>;
    // a child cannot be moved, since its mutex cannot, so each is where it was
    // made for as long as its parent lives
    using child_type     = std::unique_ptr<self_type>;
    using children_type  = std::vector<child_type>;
    using observed_type  = std::vector<self_type*>;
    using read_guard     = DScopedReadLock<Policy>;
    using write_guard    = DScopedWriteLock<Policy>;

public:
    using clock_type       = Clock;
    using duration_type    = Duration;
    using rep_type         = typename Duration::rep;
    using size_type        = std::size_t;
    using lock_policy_type = Policy;
    using mutex_type       = typename Policy::mutex_type;

    // is_threadsafe, is_shared, is_timed
    //   constant: the policy's own, for the traits that ask.
    static D_CONSTEXPR_VAR bool is_threadsafe = Policy::is_threadsafe;
    static D_CONSTEXPR_VAR bool is_shared     = Policy::is_shared;
    static D_CONSTEXPR_VAR bool is_timed      = Policy::is_timed;

    // 1.1.1
    // Construction

    /**
     * @brief Makes a stopped timer at zero, with no limit.
     */
    DMutexTimer()
        : m_timer(),
          m_children(),
          m_observed(),
          m_mutex()
    {}

    /**
     * @brief Makes a stopped timer at zero, with a limit.
     *
     * @param[in] _max  the limit: the timer reads as expired once its time
     *                  meets it.
     */
    explicit
    DMutexTimer(
        Duration _max
    )
        : m_timer(_max),
          m_children(),
          m_observed(),
          m_mutex()
    {}

    // 1.1.2
    // Operations

    /**
     * @brief Starts the timer, or resumes it, under the write lock.
     *
     * @note Does nothing to a running timer, or an expired one.
     */
    void start()
    {
        write_guard guard(m_mutex);

        m_timer.start();

        return;
    }

    /**
     * @brief Stops the timer, adding the time since its start, under the
     *        write lock.
     *
     * @note Does nothing to a stopped timer.
     */
    void stop()
    {
        write_guard guard(m_mutex);

        m_timer.stop();

        return;
    }

    /**
     * @brief Stops the timer, if running, and clears its time, under the
     *        write lock.
     *
     * @note Children and observed timers are left as they are.
     */
    void reset()
    {
        write_guard guard(m_mutex);

        m_timer.reset();

        return;
    }

    /**
     * @brief DTimer::increment, under the write lock.
     *
     * @param[in] _amount  the time to add; negative to remove.
     * @return `true` when the whole amount applied.
     */
    bool increment(
        Duration _amount
    )
    {
        write_guard guard(m_mutex);

        return m_timer.increment(_amount);
    }

    /**
     * @brief DTimer::decrement, under the write lock.
     *
     * @param[in] _amount  the time to remove; negative to add.
     * @return `true` when the whole amount applied.
     */
    bool decrement(
        Duration _amount
    )
    {
        write_guard guard(m_mutex);

        return m_timer.decrement(_amount);
    }

    /**
     * @brief Compares two timers by elapsed time.
     *
     * @param[in] _other  the timer to compare with.
     * @return -1, 0 or 1 as this timer has run less than, as long as, or
     *         longer than `_other`.
     *
     * Each timer is read under its own lock, one lock at a time.
     */
    int compare(
        const self_type& _other
    ) const
    {
        const Duration mine   = elapsed();
        const Duration theirs = _other.elapsed();

        return (mine < theirs) ? -1 : ( (theirs < mine) ? 1 : 0 );
    }

    /**
     * @brief Adds another mutex timer's elapsed time.
     *
     * @param[in] _other  the timer whose time is added; it may be this one.
     * @return `true` when the whole time applied.
     *
     * `_other` is read under its read lock, released before this timer's
     * write lock is taken, so no thread holds two of these locks and a timer
     * may merge itself.
     */
    bool merge(
        const self_type& _other
    )
    {
        return increment(_other.elapsed());
    }

    /**
     * @brief Adds a plain timer's elapsed time, read before the lock is
     *        taken.
     *
     * @param[in] _other  the timer whose time is added.
     * @return `true` when the whole time applied.
     */
    bool merge(
        const base_type& _other
    )
    {
        return increment(_other.elapsed());
    }

    /**
     * @brief Resets this timer and every owned child, recursively.
     *
     * @note Observed timers are left as they are.
     *
     * Takes this timer's write lock, then each child's in turn: parent before
     * child.
     */
    void reset_all()
    {
        write_guard guard(m_mutex);

        m_timer.reset();

        for (auto& child : m_children)
        {
            child->reset_all();
        }

        return;
    }

    // 1.1.3
    // Operations that do not wait

    /**
     * @brief start, if the write lock is free.
     *
     * @return `true` when this call started the timer; `false` when the lock
     *         was held elsewhere, or the timer was running or expired.
     */
    bool try_start()
    {
        DScopedTryLock<Policy> guard(m_mutex);

        if (!guard.owns_lock())
        {
            return false;
        }

        if ( (m_timer.running()) ||
             (m_timer.expired()) )
        {
            return false;
        }

        m_timer.start();

        return true;
    }

    /**
     * @brief stop, if the write lock is free.
     *
     * @return `true` when this call stopped the timer; `false` when the lock
     *         was held elsewhere, or the timer was not running.
     */
    bool try_stop()
    {
        DScopedTryLock<Policy> guard(m_mutex);

        if (!guard.owns_lock())
        {
            return false;
        }

        if (!m_timer.running())
        {
            return false;
        }

        m_timer.stop();

        return true;
    }

    // 1.1.4
    // Accessors

    /**
     * @brief Gives the time run, the open interval of a running timer
     *        included, under the read lock.
     *
     * @return the time.
     */
    Duration elapsed() const
    {
        read_guard guard(m_mutex);

        return m_timer.elapsed();
    }

    /**
     * @brief Gives the limit.
     *
     * @return the limit, or zero when none is set.
     */
    Duration (max)() const
    {
        read_guard guard(m_mutex);

        return (m_timer.max)();
    }

    /**
     * @brief Says whether a limit is set.
     *
     * @return `true` when one is.
     */
    bool has_max() const
    {
        read_guard guard(m_mutex);

        return m_timer.has_max();
    }

    /**
     * @brief Says whether the timer is running.
     *
     * @return `true` when it is.
     */
    bool running() const
    {
        read_guard guard(m_mutex);

        return m_timer.running();
    }

    /**
     * @brief Says whether the timer has met its limit.
     *
     * @return `true` when a limit is set and the time meets or exceeds it.
     */
    bool expired() const
    {
        read_guard guard(m_mutex);

        return m_timer.expired();
    }

    /**
     * @brief Gives the time left before the limit.
     *
     * @return the time left, or zero when no limit is set or it has passed.
     */
    Duration remaining() const
    {
        read_guard guard(m_mutex);

        return m_timer.remaining();
    }

    // 1.1.5
    // Owned children

    /**
     * @brief Makes an owned child timer, with no limit and a mutex of its
     *        own, and adds it to this one.
     *
     * @note Allocates. The child stays where it is, so a reference to it holds
     *       for as long as this timer does.
     *
     * @return the new child.
     */
    self_type& add_child()
    {
        write_guard guard(m_mutex);

        m_children.push_back(child_type(new self_type()));

        return *m_children.back();
    }

    /**
     * @brief Makes an owned child timer, with a limit and a mutex of its own,
     *        and adds it to this one.
     *
     * @note Allocates. The child stays where it is, so a reference to it holds
     *       for as long as this timer does.
     *
     * @param[in] _max  the child's limit.
     * @return the new child.
     */
    self_type& add_child(
        Duration _max
    )
    {
        write_guard guard(m_mutex);

        m_children.push_back(child_type(new self_type(_max)));

        return *m_children.back();
    }

    /**
     * @brief Gives an owned child.
     *
     * @note The child has its own mutex; a caller may use it without holding
     *       this timer's lock.
     *
     * @param[in] _index  its index; below child_count().
     * @return the child.
     */
    self_type& child(
        size_type _index
    )
    {
        read_guard guard(m_mutex);

        return *m_children[_index];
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
        read_guard guard(m_mutex);

        return *m_children[_index];
    }

    /**
     * @brief Gives the number of owned children.
     *
     * @return the number.
     */
    size_type child_count() const
    {
        read_guard guard(m_mutex);

        return m_children.size();
    }

    // 1.1.6
    // Observed timers

    /**
     * @brief Adds a timer this one observes but does not own.
     *
     * @param[in] _target  the timer observed.
     * @pre `_target` outlives this timer; the caller sees to it.
     */
    void observe(
        self_type& _target
    )
    {
        write_guard guard(m_mutex);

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
    ) const
    {
        read_guard guard(m_mutex);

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
    size_type observed_count() const
    {
        read_guard guard(m_mutex);

        return m_observed.size();
    }

    // 1.1.7
    // The mutex

    /**
     * @brief Gives the mutex, for synchronization outside the timer or a
     *        DPortableCondvar.
     *
     * @return the mutex.
     */
    mutex_type& mutex() const D_NOEXCEPT
    {
        return m_mutex;
    }

private:
    // not copyable: its mutex is not
    D_DELETED_FN(DMutexTimer(const DMutexTimer&))

    D_DELETED_FN(DMutexTimer& operator=(const DMutexTimer&))

    base_type          m_timer;
    children_type      m_children;
    observed_type      m_observed;
    mutable mutex_type m_mutex;
};

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_UTIL_TIMER_MUTEX_TIMER_HPP
