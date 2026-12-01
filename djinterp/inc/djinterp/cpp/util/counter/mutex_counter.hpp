/*******************************************************************************
* djinterp [cpp][utility]                                      mutex_counter.hpp
*
* Lock-policy-based thread-safe counter.
*   Wraps the base `counter<ValueType>` with a configurable lock policy
* from the threadsafe module.  Every public operation acquires
* either a read lock (accessors) or a write lock (mutations) through the
* policy's RAII guards.
*
*   The underlying counter is accessed only through the lock - no public
* method exposes an unguarded reference to the internal state.
*
* LOCK ORDERING
* -------------
*   Parent locks are always acquired before child locks.  Children must
* not hold references back to the parent to avoid deadlock.
*
* POLICY COMPATIBILITY
* --------------------
*   Any policy from lock_policy.hpp or lock_policy_c.hpp is accepted:
*   - null_lock_policy         (compiles to nothing - useful for testing)
*   - exclusive_lock_policy    (std::mutex)
*   - shared_lock_policy       (std::shared_mutex, concurrent reads)
*   - timed_lock_policy        (std::timed_mutex)
*   - shared_timed_lock_policy (std::shared_timed_mutex)
*   - c_exclusive, c_shared, c_recursive, c_spinlock
*
* SEE ALSO
* --------
*   counter.hpp         - unsynchronized base
*   atomic_counter.hpp  - lock-free std::atomic variant
*
* PORTABILITY
* -----------
*   Requires C++17 or later.
*
* HOW TO USE
* ----------
*     mutex_counter<long> hits;
*
*     hits.increment();                   // under the lock
*
*   snapshot() copies it into a counter<> for reading several values together.
*
* OPTIONS
* -------
*   The lock policy, a template argument (default_lock_policy), and the initial
* value and bounds given to the constructor.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/cpp/util/counter/mutex_counter.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.11.24
*******************************************************************************/

#ifndef DJINTERP_UTIL_COUNTER_MUTEX_COUNTER_HPP
#define DJINTERP_UTIL_COUNTER_MUTEX_COUNTER_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <limits>
// djinterp
#include "../../djinterp.hpp"
#include "../../sync/lock_policy.hpp"
#include "../../sync/lock_guard.hpp"
#include "./counter.hpp"
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP


// mutex_counter
//   class: a thread-safe bounded counter with configurable lock policy.
//
//   Wraps `counter<ValueType>` by composition.  Read operations acquire
// a shared lock (when the policy supports it); write operations acquire
// an exclusive lock.  Children are mutex_counter objects with the same policy,
// each with their own mutex.
//
//   Template parameter `ValueType` must be an arithmetic type.
//   Template parameter `Policy` must be a lock policy struct.
template<typename ValueType = re_std::int64_t,
         typename Policy    = default_lock_policy>
class mutex_counter
{
    static_assert( (std::is_integral_v<ValueType>) &&
                   (!std::is_same_v<ValueType, bool>),
                  "`ValueType` must be an integer type, as C's counters' are.");

private:
    using self_type     = mutex_counter<ValueType, Policy>;
    using base_type     = counter<ValueType>;
    using children_type = std::vector<self_type>;
    using observed_type = std::vector<self_type*>;
    using read_guard    = DScopedReadLock<Policy>;
    using write_guard   = DScopedWriteLock<Policy>;

public:
    using value_type       = ValueType;
    using size_type        = std::size_t;
    using lock_policy_type = Policy;
    using mutex_type       = typename Policy::mutex_type;

    // --- policy descriptors ---
    static constexpr bool is_threadsafe = Policy::is_threadsafe;
    static constexpr bool is_shared     = Policy::is_shared;
    static constexpr bool is_timed      = Policy::is_timed;

    // -----------------------------------------------------------------
    // constructors
    // -----------------------------------------------------------------

    // mutex_counter()
    //   constructor: default-constructs a counter at zero with no bounds.
    mutex_counter()
        : m_counter(),
          m_children(),
          m_observed(),
          m_mutex()
    {}

    // mutex_counter(_initial, _min, _max)
    //   constructor: constructs a counter with an initial value and
    // optional min/max bounds.
    mutex_counter(
        value_type _initial,
        value_type _min = std::numeric_limits<value_type>::lowest(),
        value_type _max = std::numeric_limits<value_type>::max()
    )
        : m_counter(_initial, _min, _max),
          m_children(),
          m_observed(),
          m_mutex()
    {}

    // non-copyable (mutex is non-copyable)
    mutex_counter(const mutex_counter&)            = delete;
    mutex_counter& operator=(const mutex_counter&) = delete;

    // -----------------------------------------------------------------
    // operations (write-locked)
    // -----------------------------------------------------------------

    // increment
    //   increments the counter by `_amount`. returns false and clamps
    // to max if the operation would exceed the upper bound.
    bool increment(
        value_type _amount = value_type{1}
    )
    {
        write_guard guard(m_mutex);

        return m_counter.increment(_amount);
    }

    // decrement
    //   decrements the counter by `_amount`. returns false and clamps
    // to min if the operation would exceed the lower bound.
    bool decrement(
        value_type _amount = value_type{1}
    )
    {
        write_guard guard(m_mutex);

        return m_counter.decrement(_amount);
    }

    // reset
    //   resets the counter to its initial value. does not affect
    // children or observed counters.
    void reset()
    {
        write_guard guard(m_mutex);

        m_counter.reset();

        return;
    }

    // compare
    //   three-way comparison by value: -1, 0 or 1 as this counter is below,
    // equal to or above `_other`. each value is read under its own lock,
    // one lock at a time.
    int compare(
        const self_type& _other
    ) const
    {
        const value_type mine   = value();
        const value_type theirs = _other.value();

        return (mine < theirs) ? -1 : ( (theirs < mine) ? 1 : 0 );
    }

    // merge
    //   adds `_other`'s movement since its start to this counter, as
    // counter::merge does. `_other` is copied under its read lock and
    // released before this counter's write lock is taken, so no thread
    // holds two of these locks and a counter may merge itself.
    bool merge(
        const self_type& _other
    )
    {
        return merge(_other.snapshot());
    }

    // merge
    //   adds a plain counter's movement since its start, under the write
    // lock.
    bool merge(
        const base_type& _other
    )
    {
        write_guard guard(m_mutex);

        return m_counter.merge(_other);
    }

    // snapshot
    //   returns a copy of the guarded counter, taken under the read lock:
    // its value, start and bounds. this mutex_counter's children are kept
    // beside the guarded counter, not in it, so the copy carries none.
    base_type snapshot() const
    {
        read_guard guard(m_mutex);

        return m_counter;
    }

    // reset_all
    //   resets this counter and all owned children recursively.
    // observed counters are not reset.
    //
    // NOTE: acquires this counter's write lock, then each child's
    // write lock in sequence (parent-before-child ordering).
    void reset_all()
    {
        write_guard guard(m_mutex);

        m_counter.reset();

        for (auto& child : m_children)
        {
            child.reset_all();
        }

        return;
    }

    // -----------------------------------------------------------------
    // try-operations (non-blocking)
    // -----------------------------------------------------------------

    // try_increment
    //   attempts a non-blocking increment. returns false if the lock
    // could not be acquired or if the counter would exceed its upper
    // bound (clamped to max in the latter case).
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

    // try_decrement
    //   attempts a non-blocking decrement. returns false if the lock
    // could not be acquired or if the counter would exceed its lower
    // bound (clamped to min in the latter case).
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

    // -----------------------------------------------------------------
    // accessors (read-locked)
    // -----------------------------------------------------------------

    // value
    //   returns the current counter value.
    value_type value() const
    {
        read_guard guard(m_mutex);

        return m_counter.value();
    }

    // initial
    //   returns the initial value the counter was constructed with.
    value_type initial() const
    {
        read_guard guard(m_mutex);

        return m_counter.initial();
    }

    // min
    //   returns the lower bound.
    value_type min() const
    {
        read_guard guard(m_mutex);

        return m_counter.min();
    }

    // max
    //   returns the upper bound.
    value_type max() const
    {
        read_guard guard(m_mutex);

        return m_counter.max();
    }

    // at_min
    //   returns true if the counter is at its lower bound.
    bool at_min() const
    {
        read_guard guard(m_mutex);

        return m_counter.at_min();
    }

    // at_max
    //   returns true if the counter is at its upper bound.
    bool at_max() const
    {
        read_guard guard(m_mutex);

        return m_counter.at_max();
    }

    // -----------------------------------------------------------------
    // children (owning)
    // -----------------------------------------------------------------

    // add_child
    //   constructs and appends an owned child counter. returns a
    // reference to the newly added child.
    //
    // WARNING: the returned reference is invalidated if the
    // children vector reallocates on a subsequent add_child call.
    // The child has its own mutex for independent operation.
    self_type& add_child(
        value_type _initial = value_type{0},
        value_type _min     = std::numeric_limits<value_type>::lowest(),
        value_type _max     = std::numeric_limits<value_type>::max()
    )
    {
        write_guard guard(m_mutex);

        m_children.emplace_back(_initial,
                                _min,
                                _max);

        return m_children.back();
    }

    // child
    //   returns a reference to the owned child at `_index`.
    // the child has its own mutex; callers may operate on it
    // without holding the parent lock.
    self_type& child(
        size_type _index
    )
    {
        read_guard guard(m_mutex);

        return m_children[_index];
    }

    // child (const)
    //   returns a const reference to the owned child at `_index`.
    const self_type& child(
        size_type _index
    ) const
    {
        read_guard guard(m_mutex);

        return m_children[_index];
    }

    // child_count
    //   returns the number of owned children.
    size_type child_count() const
    {
        read_guard guard(m_mutex);

        return m_children.size();
    }

    // -----------------------------------------------------------------
    // children (non-owning / observed)
    // -----------------------------------------------------------------

    // observe
    //   registers a non-owning reference to an external counter.
    // the caller is responsible for ensuring the observed counter
    // outlives this counter.
    void observe(
        self_type& _target
    )
    {
        write_guard guard(m_mutex);

        m_observed.push_back(&_target);

        return;
    }

    // observed
    //   returns a pointer to the observed counter at `_index`,
    // or nullptr if out of range.
    self_type* observed(
        size_type _index
    ) const
    {
        read_guard guard(m_mutex);

        if (_index >= m_observed.size())
        {
            return nullptr;
        }

        return m_observed[_index];
    }

    // observed_count
    //   returns the number of observed (non-owning) children.
    size_type observed_count() const
    {
        read_guard guard(m_mutex);

        return m_observed.size();
    }

    // -----------------------------------------------------------------
    // mutex access
    // -----------------------------------------------------------------

    // mutex
    //   returns a reference to the underlying mutex for external
    // synchronization or use with portable_condvar.
    mutex_type& mutex() const noexcept
    {
        return m_mutex;
    }

private:
    base_type          m_counter;
    children_type      m_children;
    observed_type      m_observed;
    mutable mutex_type m_mutex;
};


NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_UTIL_COUNTER_MUTEX_COUNTER_HPP
