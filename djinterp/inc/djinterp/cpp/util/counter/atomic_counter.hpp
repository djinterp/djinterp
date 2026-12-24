/*******************************************************************************
* djinterp [utility]                                          atomic_counter.hpp
*
* A lock-free bounded counter.
*   DAtomicCounter keeps DCounter's bounds without a mutex: every operation is
* a compare-and-swap loop over a std::atomic. It suits counters many threads
* move at once, where lock-free progress matters: reference counts,
* connection limits, work items in flight.
*
*   It has no children. Nesting needs coordination that cannot be expressed
* lock-free; mutex_counter.hpp's DMutexCounter nests, under its lock.
*
*   Each operation takes its memory orders. The default is acquire-release,
* right for most producer-consumer patterns; a caller may pass relaxed orders
* for plain counting, or sequentially consistent ones for a fence.
*
*   Beside DAtomicSize. sync/atomic.hpp's DAtomicSize wraps a std::size_t with
* no bounds; DAtomicCounter adds clamping at its bounds, a reset to its initial
* value, and signed types. counter.hpp holds the unsynchronized DCounter.
*
*   C++17 or later; from C++20, wait and notify too.
*
* HOW TO USE
* ----------
*     DAtomicCounter<long> hits;
*
*     hits.increment();                   // from any thread
*     hits.value();
*
*   A thread that counts a lot may keep a DCounter<> of its own and merge it
* in once.
*
* OPTIONS
* -------
*   The initial value and bounds, fixed at construction, and the memory orders
* each operation takes (acq_rel and acquire by default).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/counter/atomic_counter.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ATOMIC COUNTER
    ------------------
    1.  DAtomicCounter
         1.  Construction
         2.  Operations
         3.  Accessors
         4.  Compare and swap
         5.  Conversion
         6.  Waiting
         7.  Movement
*/

#ifndef DJINTERP_UTIL_COUNTER_ATOMIC_COUNTER_HPP
#define DJINTERP_UTIL_COUNTER_ATOMIC_COUNTER_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error.
// Every level compiles first; a port down waits until something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <atomic>       // std::atomic, std::memory_order
#include <limits>       // std::numeric_limits
#include <type_traits>  // std::is_integral_v, std::is_signed_v
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "./counter.hpp"       // DCounter, its distance and movement
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP


//==============================================================================
// 1.  THE ATOMIC COUNTER
//==============================================================================

// 1.1    DAtomicCounter
//------------------------------------------------------------------------------
// DAtomicCounter
//   class: a lock-free bounded counter of an integer type. increment and
// decrement clamp at [min, max] and return false when a bound stops the full
// step. Every operation is wait-free when uncontended and lock-free under
// contention, where a compare-and-swap retries. It has no children; use
// DMutexCounter to nest. The value type is an integer: floating-point atomics
// lack the compare-and-swap it needs on most platforms.
template<typename ValueType = re_std::int64_t>
class DAtomicCounter
{
    D_STATIC_ASSERT(std::is_integral_v<ValueType>,
                    "`ValueType` must be an integral type.");

private:
    using self_type = DAtomicCounter<ValueType>;
    using base_type = DCounter<ValueType>;

public:
    using value_type = ValueType;

    // is_threadsafe
    //   constant: `true`, for the traits that ask.
    static D_CONSTEXPR_VAR bool is_threadsafe = true;

    // 1.1.1
    // Construction

    /**
     * @brief Makes a counter at zero with no bounds but its type's.
     */
    DAtomicCounter() D_NOEXCEPT
        : m_value(value_type{0}),
          m_initial(value_type{0}),
          m_min(std::numeric_limits<value_type>::lowest()),
          m_max((std::numeric_limits<value_type>::max)())
    {}

    /**
     * @brief Makes a counter at an initial value, within optional bounds.
     *
     * @param[in] _initial  the value it starts at, and resets to.
     * @param[in] _min      the lower bound; the type's lowest by default.
     * @param[in] _max      the upper bound; the type's max by default.
     */
    DAtomicCounter(
        value_type _initial,
        value_type _min = std::numeric_limits<value_type>::lowest(),
        value_type _max = (std::numeric_limits<value_type>::max)()
    ) D_NOEXCEPT
        : m_value(_initial),
          m_initial(_initial),
          m_min(_min),
          m_max(_max)
    {}

    // 1.1.2
    // Operations

    /**
     * @brief Moves the value up by an amount, at most to the upper bound, in
     *        one atomic step.
     *
     * @param[in] _amount   how far; a negative amount moves it down.
     * @param[in] _success  the memory order of a swap that succeeds.
     * @param[in] _failure  the memory order of one that fails.
     * @return `true` when the whole amount applied; `false` when the value
     *         clamped on the bound it would pass.
     *
     * A compare-and-swap loop: it loads the value, works out the next one,
     * clamped, and swaps it in, retrying from what it finds if another thread
     * moved the value first.
     */
    bool increment(
        value_type        _amount  = value_type{1},
        std::memory_order _success = std::memory_order_acq_rel,
        std::memory_order _failure = std::memory_order_acquire
    ) D_NOEXCEPT
    {
        value_type current = m_value.load(std::memory_order_relaxed);

        for (;;)
        {
            // would exceed upper bound
            if ( (m_max < current) ||
                 ( (value_type{0} < _amount) &&
                   (base_type::distance(current,
                                        m_max) < _amount) ) )
            {
                // already at max - nothing to do
                if (current >= m_max)
                {
                    return false;
                }

                // clamp to max
                if (m_value.compare_exchange_weak(current,
                                                  m_max,
                                                  _success,
                                                  _failure))
                {
                    return false;
                }

                // the swap failed: retry from the value it found
                continue;
            }

            // only a signed type can step down
            if constexpr (std::is_signed_v<value_type>)
            {
                // a fall past the floor
                if ( (_amount < value_type{0}) &&
                     (base_type::falls_below(current,
                                             _amount,
                                             m_min)) )
                {
                    // already at or below min: nothing to do
                    if (current <= m_min)
                    {
                        return false;
                    }

                    // clamp to min
                    if (m_value.compare_exchange_weak(current,
                                                      m_min,
                                                      _success,
                                                      _failure))
                    {
                        return false;
                    }

                    continue;
                }
            }

            // the whole step
            if (m_value.compare_exchange_weak(current,
                                              current + _amount,
                                              _success,
                                              _failure))
            {
                return true;
            }

            // the swap failed: `current` was reloaded; retry
        }
    }

    /**
     * @brief Moves the value down by an amount, at most to the lower bound,
     *        in one atomic step.
     *
     * @param[in] _amount   how far; a negative amount moves it up.
     * @param[in] _success  the memory order of a swap that succeeds.
     * @param[in] _failure  the memory order of one that fails.
     * @return `true` when the whole amount applied; `false` when the value
     *         clamped on the bound it would pass.
     *
     * increment's loop, downward.
     */
    bool decrement(
        value_type        _amount  = value_type{1},
        std::memory_order _success = std::memory_order_acq_rel,
        std::memory_order _failure = std::memory_order_acquire
    ) D_NOEXCEPT
    {
        value_type current = m_value.load(std::memory_order_relaxed);

        for (;;)
        {
            // would exceed lower bound
            if ( (current < m_min) ||
                 ( (value_type{0} < _amount) &&
                   (base_type::distance(m_min,
                                        current) < _amount) ) )
            {
                // already at min - nothing to do
                if (current <= m_min)
                {
                    return false;
                }

                // clamp to min
                if (m_value.compare_exchange_weak(current,
                                                  m_min,
                                                  _success,
                                                  _failure))
                {
                    return false;
                }

                continue;
            }

            // only a signed type can step up here
            if constexpr (std::is_signed_v<value_type>)
            {
                // a rise past the ceiling
                if ( (_amount < value_type{0}) &&
                     (base_type::rises_above(current,
                                             _amount,
                                             m_max)) )
                {
                    // already at or above max: nothing to do
                    if (current >= m_max)
                    {
                        return false;
                    }

                    // clamp to max
                    if (m_value.compare_exchange_weak(current,
                                                      m_max,
                                                      _success,
                                                      _failure))
                    {
                        return false;
                    }

                    continue;
                }
            }

            // the whole step
            if (m_value.compare_exchange_weak(current,
                                              current - _amount,
                                              _success,
                                              _failure))
            {
                return true;
            }
        }
    }

    /**
     * @brief increment, giving the value it found.
     *
     * @param[out] _is_successful  set to `false` when the value clamped, and
     *                             to `true` when the whole amount applied.
     * @param[in]  _amount         how far; a negative amount moves it down.
     * @param[in]  _success        the memory order of a swap that succeeds.
     * @param[in]  _failure        the memory order of one that fails.
     * @return the value before the step.
     */
    value_type fetch_increment(
        bool&             _is_successful,
        value_type        _amount  = value_type{1},
        std::memory_order _success = std::memory_order_acq_rel,
        std::memory_order _failure = std::memory_order_acquire
    ) D_NOEXCEPT
    {
        value_type current = m_value.load(std::memory_order_relaxed);

        for (;;)
        {
            // would exceed upper bound
            if ( (m_max < current) ||
                 ( (value_type{0} < _amount) &&
                   (base_type::distance(current,
                                        m_max) < _amount) ) )
            {
                // already at max - nothing to do
                if (current >= m_max)
                {
                    _is_successful = false;

                    return current;
                }

                // clamp to max
                if (m_value.compare_exchange_weak(current,
                                                  m_max,
                                                  _success,
                                                  _failure))
                {
                    _is_successful = false;

                    return current;
                }

                continue;
            }

            // only a signed type can step down
            if constexpr (std::is_signed_v<value_type>)
            {
                // a fall past the floor
                if ( (_amount < value_type{0}) &&
                     (base_type::falls_below(current,
                                             _amount,
                                             m_min)) )
                {
                    // already at or below min: nothing to do
                    if (current <= m_min)
                    {
                        _is_successful = false;

                        return current;
                    }

                    // clamp to min
                    if (m_value.compare_exchange_weak(current,
                                                      m_min,
                                                      _success,
                                                      _failure))
                    {
                        _is_successful = false;

                        return current;
                    }

                    continue;
                }
            }

            // the whole step
            if (m_value.compare_exchange_weak(current,
                                              current + _amount,
                                              _success,
                                              _failure))
            {
                _is_successful = true;

                return current;
            }
        }
    }

    /**
     * @brief decrement, giving the value it found.
     *
     * @param[out] _is_successful  set to `false` when the value clamped, and
     *                             to `true` when the whole amount applied.
     * @param[in]  _amount         how far; a negative amount moves it up.
     * @param[in]  _success        the memory order of a swap that succeeds.
     * @param[in]  _failure        the memory order of one that fails.
     * @return the value before the step.
     */
    value_type fetch_decrement(
        bool&             _is_successful,
        value_type        _amount  = value_type{1},
        std::memory_order _success = std::memory_order_acq_rel,
        std::memory_order _failure = std::memory_order_acquire
    ) D_NOEXCEPT
    {
        value_type current = m_value.load(std::memory_order_relaxed);

        for (;;)
        {
            // would exceed lower bound
            if ( (current < m_min) ||
                 ( (value_type{0} < _amount) &&
                   (base_type::distance(m_min,
                                        current) < _amount) ) )
            {
                // already at min - nothing to do
                if (current <= m_min)
                {
                    _is_successful = false;

                    return current;
                }

                // clamp to min
                if (m_value.compare_exchange_weak(current,
                                                  m_min,
                                                  _success,
                                                  _failure))
                {
                    _is_successful = false;

                    return current;
                }

                continue;
            }

            // only a signed type can step up here
            if constexpr (std::is_signed_v<value_type>)
            {
                // a rise past the ceiling
                if ( (_amount < value_type{0}) &&
                     (base_type::rises_above(current,
                                             _amount,
                                             m_max)) )
                {
                    // already at or above max: nothing to do
                    if (current >= m_max)
                    {
                        _is_successful = false;

                        return current;
                    }

                    // clamp to max
                    if (m_value.compare_exchange_weak(current,
                                                      m_max,
                                                      _success,
                                                      _failure))
                    {
                        _is_successful = false;

                        return current;
                    }

                    continue;
                }
            }

            // the whole step
            if (m_value.compare_exchange_weak(current,
                                              current - _amount,
                                              _success,
                                              _failure))
            {
                _is_successful = true;

                return current;
            }
        }
    }

    /**
     * @brief Sets the value back to the initial value, in one atomic store.
     *
     * @param[in] _order  the store's memory order.
     */
    void reset(
        std::memory_order _order = std::memory_order_release
    ) D_NOEXCEPT
    {
        m_value.store(m_initial,
                      _order);

        return;
    }

    /**
     * @brief Compares two counters by value.
     *
     * @param[in] _other  the counter to compare with.
     * @param[in] _order  the loads' memory order.
     * @return -1, 0 or 1 as this counter is below, equal to or above
     *         `_other`.
     *
     * Each value is loaded once, so the answer holds for two moments that may
     * differ.
     */
    int compare(
        const self_type&  _other,
        std::memory_order _order = std::memory_order_acquire
    ) const D_NOEXCEPT
    {
        const value_type mine   = m_value.load(_order);
        const value_type theirs = _other.m_value.load(_order);

        return (mine < theirs) ? -1 : ( (theirs < mine) ? 1 : 0 );
    }

    /**
     * @brief Adds another atomic counter's movement since its start to this
     *        one, as DCounter::merge does.
     *
     * @param[in] _other  the counter whose movement is added; loaded once.
     * @param[in] _order  the load's memory order.
     * @return `true` when the whole movement applied; `false` when this
     *         counter clamped.
     */
    bool merge(
        const self_type&  _other,
        std::memory_order _order = std::memory_order_acquire
    ) D_NOEXCEPT
    {
        return m_add_movement(_other.m_initial,
                              _other.m_value.load(_order));
    }

    /**
     * @brief Adds a plain counter's movement since its start to this one.
     *
     * @note How a thread folds its own tally into a shared one: in a single
     *       atomic step, or two or three for a movement wider than the value
     *       type holds.
     *
     * @param[in] _other  the counter whose movement is added.
     * @return `true` when the whole movement applied; `false` when this
     *         counter clamped.
     */
    bool merge(
        const base_type& _other
    ) D_NOEXCEPT
    {
        return m_add_movement(_other.initial(),
                              _other.value());
    }

    // 1.1.3
    // Accessors

    /**
     * @brief Gives the value, in one atomic load.
     *
     * @param[in] _order  the load's memory order.
     * @return the value.
     */
    value_type load(
        std::memory_order _order = std::memory_order_acquire
    ) const D_NOEXCEPT
    {
        return m_value.load(_order);
    }

    /**
     * @brief Gives the value: load(), with an acquire load.
     *
     * @return the value.
     */
    value_type value() const D_NOEXCEPT
    {
        return m_value.load(std::memory_order_acquire);
    }

    /**
     * @brief Gives the initial value, which reset returns to.
     *
     * @return the initial value; fixed at construction, so read without
     *         synchronization.
     */
    D_CONSTEXPR
    value_type initial() const D_NOEXCEPT
    {
        return m_initial;
    }

    /**
     * @brief Gives the lower bound.
     *
     * @return the lower bound; fixed at construction, so read without
     *         synchronization.
     */
    D_CONSTEXPR
    value_type (min)() const D_NOEXCEPT
    {
        return m_min;
    }

    /**
     * @brief Gives the upper bound.
     *
     * @return the upper bound; fixed at construction, so read without
     *         synchronization.
     */
    D_CONSTEXPR
    value_type (max)() const D_NOEXCEPT
    {
        return m_max;
    }

    /**
     * @brief Says whether the value sits on its lower bound.
     *
     * @param[in] _order  the load's memory order.
     * @return `true` when it does, or lies below it.
     */
    bool at_min(
        std::memory_order _order = std::memory_order_acquire
    ) const D_NOEXCEPT
    {
        return (m_value.load(_order) <= m_min);
    }

    /**
     * @brief Says whether the value sits on its upper bound.
     *
     * @param[in] _order  the load's memory order.
     * @return `true` when it does, or lies above it.
     */
    bool at_max(
        std::memory_order _order = std::memory_order_acquire
    ) const D_NOEXCEPT
    {
        return (m_value.load(_order) >= m_max);
    }

    // 1.1.4
    // Compare and swap

    /**
     * @brief The value's own weak compare-and-swap, for a pattern increment
     *        and decrement do not cover, such as a conditional set.
     *
     * @warning It does not hold the value within its bounds.
     *
     * @param[in,out] _expected  the value expected; set to the value found
     *                           when the swap fails.
     * @param[in]     _desired   the value to swap in.
     * @param[in]     _success   the memory order of a swap that succeeds.
     * @param[in]     _failure   the memory order of one that fails.
     * @return `true` when it swapped; it may fail spuriously.
     */
    bool compare_exchange_weak(
        value_type&       _expected,
        value_type        _desired,
        std::memory_order _success = std::memory_order_acq_rel,
        std::memory_order _failure = std::memory_order_acquire
    ) D_NOEXCEPT
    {
        return m_value.compare_exchange_weak(_expected,
                                             _desired,
                                             _success,
                                             _failure);
    }

    /**
     * @brief The value's own strong compare-and-swap.
     *
     * @warning It does not hold the value within its bounds.
     *
     * @param[in,out] _expected  the value expected; set to the value found
     *                           when the swap fails.
     * @param[in]     _desired   the value to swap in.
     * @param[in]     _success   the memory order of a swap that succeeds.
     * @param[in]     _failure   the memory order of one that fails.
     * @return `true` when it swapped.
     */
    bool compare_exchange_strong(
        value_type&       _expected,
        value_type        _desired,
        std::memory_order _success = std::memory_order_acq_rel,
        std::memory_order _failure = std::memory_order_acquire
    ) D_NOEXCEPT
    {
        return m_value.compare_exchange_strong(_expected,
                                               _desired,
                                               _success,
                                               _failure);
    }

    // 1.1.5
    // Conversion

    /**
     * @brief Gives the value, as value() does.
     *
     * @return the value.
     */
    operator value_type() const D_NOEXCEPT
    {
        return m_value.load(std::memory_order_acquire);
    }

    // 1.1.6
    // Waiting

#if D_ENV_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Blocks until the value differs from a value.
     *
     * @param[in] _old    the value waited away from.
     * @param[in] _order  the loads' memory order.
     */
    void wait(
        value_type        _old,
        std::memory_order _order = std::memory_order_acquire
    ) const D_NOEXCEPT
    {
        m_value.wait(_old,
                     _order);

        return;
    }

    /**
     * @brief Wakes one thread waiting on this counter.
     */
    void notify_one() D_NOEXCEPT
    {
        m_value.notify_one();

        return;
    }

    /**
     * @brief Wakes every thread waiting on this counter.
     */
    void notify_all() D_NOEXCEPT
    {
        m_value.notify_all();

        return;
    }

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER

private:
    // not copyable: its atomic is not
    D_DELETED_FN(DAtomicCounter(const DAtomicCounter&))

    D_DELETED_FN(DAtomicCounter& operator=(const DAtomicCounter&))

    // 1.1.7
    // Movement

    /**
     * @brief Moves this counter by a movement, `_value` - `_initial`, up or
     *        down, as DCounter::merge moves a counter.
     *
     * @param[in] _initial  where the movement starts.
     * @param[in] _value    where it ends.
     * @return `true` when the whole movement applied.
     *
     * Exact, as the plain counter's merge: in one atomic step when the value
     * type holds the movement, and in two or three when it does not, each
     * step one compare-and-swap loop.
     */
    bool m_add_movement(
        value_type _initial,
        value_type _value
    ) D_NOEXCEPT
    {
        return base_type::apply_movement(*this,
                                         !(_value < _initial),
                                         base_type::movement(_initial,
                                                             _value));
    }

    std::atomic<value_type> m_value;
    const value_type        m_initial;
    const value_type        m_min;
    const value_type        m_max;
};

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_UTIL_COUNTER_ATOMIC_COUNTER_HPP
