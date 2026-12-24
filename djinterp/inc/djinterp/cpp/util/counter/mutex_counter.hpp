/*******************************************************************************
* djinterp [utility]                                           mutex_counter.hpp
*
* A thread-safe counter behind a lock policy.
*   DMutexCounter holds a DCounter behind a lock policy from the sync module.
* Every public operation takes, through the policy's guards, a read lock (to
* read) or a write lock (to change); no public function gives an unguarded
* reference to the counter inside.
*
*   Locks are taken parent before child. A child must hold no reference back
* to its parent, or the two could deadlock.
*
*   Any lock policy serves. Those of lock_policy.hpp and lock_policy_c.hpp:
* DNullLockPolicy (nothing, for tests), DExclusiveLockPolicy (std::mutex),
* DSharedLockPolicy (std::shared_mutex, concurrent reads), DTimedLockPolicy
* (std::timed_mutex), DSharedTimedLockPolicy (std::shared_timed_mutex), and
* DCExclusive, DCShared, DCRecursive and DCSpinlock.
*
*   Beside the others. counter.hpp holds the unsynchronized DCounter, and
* atomic_counter.hpp the lock-free DAtomicCounter.
*
*   C++17 or later.
*
* HOW TO USE
* ----------
*     DMutexCounter<long> hits;
*
*     hits.increment();                   // under the lock
*
*   snapshot() copies it into a DCounter<> for reading several values
* together.
*
* OPTIONS
* -------
*   The lock policy, a template argument (DDefaultLockPolicy), and the initial
* value and bounds given to the constructor.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/counter/mutex_counter.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE MUTEX COUNTER
    -----------------
    1.  DMutexCounter
         1.  Construction
         2.  Operations
         3.  Operations that do not wait
         4.  Accessors
         5.  Owned children
         6.  Observed counters
         7.  The mutex
*/

#ifndef DJINTERP_UTIL_COUNTER_MUTEX_COUNTER_HPP
#define DJINTERP_UTIL_COUNTER_MUTEX_COUNTER_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error.
// Every level compiles first; a port down waits until something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <limits>       // std::numeric_limits
#include <memory>       // std::unique_ptr
#include <type_traits>  // std::is_integral_v, std::is_same_v
#include <vector>       // std::vector
// djinterp
#include "../../djinterp.hpp"          // framework root
#include "../../sync/lock_policy.hpp"  // DDefaultLockPolicy
#include "../../sync/lock_guard.hpp"   // the scoped read, write and try locks
#include "./counter.hpp"               // DCounter
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP


//==============================================================================
// 1.  THE MUTEX COUNTER
//==============================================================================

// 1.1    DMutexCounter
//------------------------------------------------------------------------------
// DMutexCounter
//   class: a thread-safe bounded counter behind a lock policy. It holds a
// DCounter; a read takes a shared lock where the policy has one, and a change
// an exclusive lock. Its children are DMutexCounters of the same policy, each
// with its own mutex. `Policy` is a lock policy struct.
template<typename ValueType = re_std::int64_t,
         typename Policy    = DDefaultLockPolicy>
class DMutexCounter
{
    D_STATIC_ASSERT(( (std::is_integral_v<ValueType>) &&
                      (!std::is_same_v<ValueType, bool>) ),
                    "`ValueType` must be an integer type, as C's "
                    "counters' are.");

private:
    using self_type     = DMutexCounter<ValueType, Policy>;
    using base_type     = DCounter<ValueType>;
    // a child cannot be moved, since its mutex cannot, so each is where it was
    // made for as long as its parent lives
    using child_type    = std::unique_ptr<self_type>;
    using children_type = std::vector<child_type>;
    using observed_type = std::vector<self_type*>;
    using read_guard    = DScopedReadLock<Policy>;
    using write_guard   = DScopedWriteLock<Policy>;

public:
    using value_type       = ValueType;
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
     * @brief Makes a counter at zero with no bounds but its type's.
     */
    DMutexCounter()
        : m_counter(),
          m_children(),
          m_observed(),
          m_mutex()
    {}

    /**
     * @brief Makes a counter at an initial value, within optional bounds.
     *
     * @param[in] _initial  the value it starts at, and resets to.
     * @param[in] _min      the lower bound; the type's lowest by default.
     * @param[in] _max      the upper bound; the type's max by default.
     */
    DMutexCounter(
        value_type _initial,
        value_type _min = std::numeric_limits<value_type>::lowest(),
        value_type _max = (std::numeric_limits<value_type>::max)()
    )
        : m_counter(_initial,
                    _min,
                    _max),
          m_children(),
          m_observed(),
          m_mutex()
    {}

    // 1.1.2
    // Operations

    /**
     * @brief Moves the value up by an amount, at most to the upper bound,
     *        under the write lock.
     *
     * @param[in] _amount  how far; a negative amount moves it down.
     * @return `true` when the whole amount applied; `false` when the value
     *         clamped on the bound it would pass.
     */
    bool increment(
        value_type _amount = value_type{1}
    )
    {
        write_guard guard(m_mutex);

        return m_counter.increment(_amount);
    }

    /**
     * @brief Moves the value down by an amount, at most to the lower bound,
     *        under the write lock.
     *
     * @param[in] _amount  how far; a negative amount moves it up.
     * @return `true` when the whole amount applied; `false` when the value
     *         clamped on the bound it would pass.
     */
    bool decrement(
        value_type _amount = value_type{1}
    )
    {
        write_guard guard(m_mutex);

        return m_counter.decrement(_amount);
    }

    /**
     * @brief Sets the value back to the initial value, under the write lock.
     *
     * @note Children and observed counters are left as they are.
     */
    void reset()
    {
        write_guard guard(m_mutex);

        m_counter.reset();

        return;
    }

    /**
     * @brief Compares two counters by value.
     *
     * @param[in] _other  the counter to compare with.
     * @return -1, 0 or 1 as this counter is below, equal to or above
     *         `_other`.
     *
     * Each value is read under its own lock, one lock at a time.
     */
    int compare(
        const self_type& _other
    ) const
    {
        const value_type mine   = value();
        const value_type theirs = _other.value();

        return (mine < theirs) ? -1 : ( (theirs < mine) ? 1 : 0 );
    }

    /**
     * @brief Adds another mutex counter's movement since its start to this
     *        one, as DCounter::merge does.
     *
     * @param[in] _other  the counter whose movement is added; it may be this
     *                    one.
     * @return `true` when the whole movement applied; `false` when this
     *         counter clamped.
     *
     * `_other` is copied under its read lock, released before this counter's
     * write lock is taken, so no thread holds two of these locks and a
     * counter may merge itself.
     */
    bool merge(
        const self_type& _other
    )
    {
        return merge(_other.snapshot());
    }

    /**
     * @brief Adds a plain counter's movement since its start to this one,
     *        under the write lock.
     *
     * @param[in] _other  the counter whose movement is added.
     * @return `true` when the whole movement applied; `false` when this
     *         counter clamped.
     */
    bool merge(
        const base_type& _other
    )
    {
        write_guard guard(m_mutex);

        return m_counter.merge(_other);
    }

    /**
     * @brief Copies the counter inside, under the read lock: its value,
     *        start and bounds.
     *
     * @return the copy. This counter's children are kept beside the counter
     *         inside, not in it, so the copy carries none.
     */
    base_type snapshot() const
    {
        read_guard guard(m_mutex);

        return m_counter;
    }

    /**
     * @brief Resets this counter and every owned child, recursively.
     *
     * @note Observed counters are left as they are.
     *
     * Takes this counter's write lock, then each child's in turn: parent
     * before child.
     */
    void reset_all()
    {
        write_guard guard(m_mutex);

        m_counter.reset();

        for (auto& child : m_children)
        {
            child->reset_all();
        }

        return;
    }

    // 1.1.3
    // Operations that do not wait

    /**
     * @brief increment, if the write lock is free.
     *
     * @param[in] _amount  how far; a negative amount moves it down.
     * @return `false` when the lock was held elsewhere, or when the value
     *         clamped (on max); `true` when the whole amount applied.
     */
    bool try_increment(
        value_type _amount = value_type{1}
    )
    {
        DScopedTryLock<Policy> guard(m_mutex);

        if (!guard.owns_lock())
        {
            return false;
        }

        return m_counter.increment(_amount);
    }

    /**
     * @brief decrement, if the write lock is free.
     *
     * @param[in] _amount  how far; a negative amount moves it up.
     * @return `false` when the lock was held elsewhere, or when the value
     *         clamped (on min); `true` when the whole amount applied.
     */
    bool try_decrement(
        value_type _amount = value_type{1}
    )
    {
        DScopedTryLock<Policy> guard(m_mutex);

        if (!guard.owns_lock())
        {
            return false;
        }

        return m_counter.decrement(_amount);
    }

    // 1.1.4
    // Accessors

    /**
     * @brief Gives the value, under the read lock.
     *
     * @return the value.
     */
    value_type value() const
    {
        read_guard guard(m_mutex);

        return m_counter.value();
    }

    /**
     * @brief Gives the initial value, which reset returns to.
     *
     * @return the initial value.
     */
    value_type initial() const
    {
        read_guard guard(m_mutex);

        return m_counter.initial();
    }

    /**
     * @brief Gives the lower bound.
     *
     * @return the lower bound.
     */
    value_type (min)() const
    {
        read_guard guard(m_mutex);

        return (m_counter.min)();
    }

    /**
     * @brief Gives the upper bound.
     *
     * @return the upper bound.
     */
    value_type (max)() const
    {
        read_guard guard(m_mutex);

        return (m_counter.max)();
    }

    /**
     * @brief Says whether the value sits on its lower bound.
     *
     * @return `true` when it does, or lies below it.
     */
    bool at_min() const
    {
        read_guard guard(m_mutex);

        return m_counter.at_min();
    }

    /**
     * @brief Says whether the value sits on its upper bound.
     *
     * @return `true` when it does, or lies above it.
     */
    bool at_max() const
    {
        read_guard guard(m_mutex);

        return m_counter.at_max();
    }

    // 1.1.5
    // Owned children

    /**
     * @brief Makes an owned child counter, with a mutex of its own, and adds
     *        it to this one.
     *
     * @note Allocates. The child stays where it is, so a reference to it holds
     *       for as long as this counter does.
     *
     * @param[in] _initial  the child's initial value.
     * @param[in] _min      the child's lower bound.
     * @param[in] _max      the child's upper bound.
     * @return the new child.
     */
    self_type& add_child(
        value_type _initial = value_type{0},
        value_type _min     = std::numeric_limits<value_type>::lowest(),
        value_type _max     = (std::numeric_limits<value_type>::max)()
    )
    {
        write_guard guard(m_mutex);

        m_children.push_back(child_type(new self_type(_initial,
                                                      _min,
                                                      _max)));

        return *m_children.back();
    }

    /**
     * @brief Gives an owned child.
     *
     * @note The child has its own mutex; a caller may use it without holding
     *       this counter's lock.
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
    // Observed counters

    /**
     * @brief Adds a counter this one observes but does not own.
     *
     * @param[in] _target  the counter observed.
     * @pre `_target` outlives this counter; the caller sees to it.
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
     * @brief Gives an observed counter.
     *
     * @param[in] _index  its index.
     * @return the counter, or `nullptr` when `_index` is out of range.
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
     * @brief Gives the number of observed counters.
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
     * @brief Gives the mutex, for synchronization outside the counter or a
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
    D_DELETED_FN(DMutexCounter(const DMutexCounter&))

    D_DELETED_FN(DMutexCounter& operator=(const DMutexCounter&))

    base_type          m_counter;
    children_type      m_children;
    observed_type      m_observed;
    mutable mutex_type m_mutex;
};

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_UTIL_COUNTER_MUTEX_COUNTER_HPP
