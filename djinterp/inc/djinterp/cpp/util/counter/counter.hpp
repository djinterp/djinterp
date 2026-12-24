/*******************************************************************************
* djinterp [utility]                                                 counter.hpp
*
* A bounded, nestable counter of any integer type.
*   DCounter holds a value within [min, max], and gives the five operations
* every counter and timer in djinterp shares: increment, decrement, compare,
* merge and reset. It says, too, whether its value sits on either bound. Its
* thread-safe forms are atomic_counter.hpp and mutex_counter.hpp; the bindings
* that move any of the three when an event fires are counter_event.hpp's. C's
* counterpart is c/util/counter/counter.h.
*
*   A step clamps, never wraps. A step that would pass a bound, or leave the
* value type, stops on the bound and returns false; the sum is compared before
* it is formed, so no step overflows.
*
*   Counters nest two ways. A counter owns children, stored by value and gone
* with it, and observes others, stored by pointer, whose lifetimes are the
* caller's.
*
*   C++17 or later: below it this header is empty. env.h detects the version;
* djinterp.hpp gives the namespace macros.
*
* HOW TO USE
* ----------
*     DCounter<int> hits;                 // at 0, unbounded
*     DCounter<int> slots(0, 0, 8);       // initial, min, max
*
*     hits.increment();
*     slots.decrement(2);                 // false: held at 0
*
* OPTIONS
* -------
*   The value type, and the initial value and bounds given to the constructor.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/counter/counter.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE COUNTER
    -----------
    1.  DCounter
         1.  Construction
         2.  Operations
         3.  Movement
         4.  Accessors
         5.  Owned children
         6.  Observed counters
*/

#ifndef DJINTERP_UTIL_COUNTER_HPP
#define DJINTERP_UTIL_COUNTER_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error.
// Every level compiles first; a port down waits until something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <limits>       // std::numeric_limits
#include <type_traits>  // std::is_integral_v, std::make_unsigned_t
#include <vector>       // std::vector
// djinterp
#include "../../djinterp.hpp"  // framework root
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP


//==============================================================================
// 1.  THE COUNTER
//==============================================================================

// 1.1    DCounter
//------------------------------------------------------------------------------
// DCounter
//   class: a bounded, nestable counter of an integer type. Its value stays
// within [min, max]: a step that would pass a bound clamps on it and returns
// false. Children may be owned (stored by value) or observed (stored by
// pointer).
template<typename ValueType = re_std::int64_t>
class DCounter
{
    D_STATIC_ASSERT(( (std::is_integral_v<ValueType>) &&
                      (!std::is_same_v<ValueType, bool>) ),
                    "`ValueType` must be an integer type, as C's "
                    "counters' are.");

private:
    using self_type     = DCounter<ValueType>;
    using children_type = std::vector<self_type>;
    using observed_type = std::vector<self_type*>;

public:
    using value_type    = ValueType;
    using size_type     = std::size_t;
    // the unsigned type of the value type's width: it holds any movement
    using unsigned_type = std::make_unsigned_t<value_type>;

    // 1.1.1
    // Construction

    /**
     * @brief Makes a counter at zero with no bounds but its type's.
     */
#if D_ENV_CPP_FEATURE_STL_CONSTEXPR_VECTOR
    D_CONSTEXPR_CPP20
#endif  // D_ENV_CPP_FEATURE_STL_CONSTEXPR_VECTOR
    DCounter() D_NOEXCEPT
        : m_value(value_type{0}),
          m_initial(value_type{0}),
          m_min(std::numeric_limits<value_type>::lowest()),
          m_max((std::numeric_limits<value_type>::max)()),
          m_children(),
          m_observed()
    {}

    /**
     * @brief Makes a counter at an initial value, within optional bounds.
     *
     * @param[in] _initial  the value it starts at, and resets to.
     * @param[in] _min      the lower bound; the type's lowest by default.
     * @param[in] _max      the upper bound; the type's max by default.
     */
#if D_ENV_CPP_FEATURE_STL_CONSTEXPR_VECTOR
    D_CONSTEXPR_CPP20
#endif  // D_ENV_CPP_FEATURE_STL_CONSTEXPR_VECTOR
    DCounter(
        value_type _initial,
        value_type _min = std::numeric_limits<value_type>::lowest(),
        value_type _max = (std::numeric_limits<value_type>::max)()
    ) D_NOEXCEPT
        : m_value(_initial),
          m_initial(_initial),
          m_min(_min),
          m_max(_max),
          m_children(),
          m_observed()
    {}

    // 1.1.2
    // Operations

    /**
     * @brief Moves the value up by an amount, at most to the upper bound.
     *
     * @param[in] _amount  how far; a negative amount moves it down.
     * @return `true` when the whole amount applied; `false` when the value
     *         clamped on the bound it would pass: max for a rise, min for a
     *         fall.
     *
     * The sum is compared through distance() or falls_below() before it is
     * formed, so a step that would overflow the value type clamps instead.
     */
    bool increment(
        value_type _amount = value_type{1}
    ) D_NOEXCEPT
    {
        // past the ceiling already, or a rise larger than the room left
        if ( (m_max < m_value) ||
             ( (value_type{0} < _amount) &&
               (distance(m_value,
                         m_max) < _amount) ) )
        {
            m_value = m_max;

            return false;
        }

        // only a signed type can step down
        if constexpr (std::is_signed_v<value_type>)
        {
            // a fall past the floor
            if ( (_amount < value_type{0}) &&
                 (falls_below(m_value,
                              _amount,
                              m_min)) )
            {
                m_value = m_min;

                return false;
            }
        }

        m_value += _amount;

        return true;
    }

    /**
     * @brief Moves the value down by an amount, at most to the lower bound.
     *
     * @param[in] _amount  how far; a negative amount moves it up.
     * @return `true` when the whole amount applied; `false` when the value
     *         clamped on the bound it would pass: min for a fall, max for a
     *         rise.
     *
     * As with increment, the difference is never formed unless it fits.
     */
    bool decrement(
        value_type _amount = value_type{1}
    ) D_NOEXCEPT
    {
        // below the floor already, or a fall larger than the room left
        if ( (m_value < m_min) ||
             ( (value_type{0} < _amount) &&
               (distance(m_min,
                         m_value) < _amount) ) )
        {
            m_value = m_min;

            return false;
        }

        // only a signed type can step up here
        if constexpr (std::is_signed_v<value_type>)
        {
            // a rise past the ceiling
            if ( (_amount < value_type{0}) &&
                 (rises_above(m_value,
                              _amount,
                              m_max)) )
            {
                m_value = m_max;

                return false;
            }
        }

        m_value -= _amount;

        return true;
    }

    /**
     * @brief Sets the value back to the initial value.
     *
     * @note Children and observed counters are left as they are.
     */
    void reset() D_NOEXCEPT
    {
        m_value = m_initial;

        return;
    }

    /**
     * @brief Resets this counter and every owned child, recursively.
     *
     * @note Observed counters are left as they are.
     */
    void reset_all() D_NOEXCEPT
    {
        m_value = m_initial;

        for (auto& child : m_children)
        {
            child.reset_all();
        }

        return;
    }

    /**
     * @brief Compares two counters by value.
     *
     * @param[in] _other  the counter to compare with.
     * @return -1, 0 or 1 as this counter is below, equal to or above
     *         `_other`. Initial values and bounds play no part.
     */
    D_CONSTEXPR
    int compare(
        const self_type& _other
    ) const D_NOEXCEPT
    {
        return (m_value < _other.m_value)
                   ? -1
                   : ( (_other.m_value < m_value) ? 1 : 0 );
    }

    /**
     * @brief Adds another counter's movement since its start to this one.
     *
     * @note Movement, not value: two counters that start at 10 and each count
     *       3 merge to 16, which is what one counter counting all 6 would
     *       hold. Children are not merged, and a counter merged into itself
     *       adds its own movement once.
     *
     * @param[in] _other  the counter whose movement is added.
     * @return `true` when the whole movement applied; `false` when this
     *         counter clamped, as increment and decrement do.
     *
     * The movement is exact, as C's d_counter_ref_merge has it: one wider
     * than the value type holds (a signed type's movement can be twice its
     * max()) is applied in steps the type does hold.
     */
    bool merge(
        const self_type& _other
    ) D_NOEXCEPT
    {
        // read both first: `_other` may be this counter
        const value_type value   = _other.m_value;
        const value_type initial = _other.m_initial;

        return apply_movement(*this,
                              !(value < initial),
                              movement(initial,
                                       value));
    }

    // 1.1.3
    // Movement

    /**
     * @brief Gives how far a value lies from an initial value, either way.
     *
     * @param[in] _initial  the value measured from.
     * @param[in] _value    the value measured to.
     * @return the distance, as an unsigned magnitude.
     *
     * Exact for any two values: unsigned arithmetic wraps, and the true
     * distance is below 2^N.
     */
    static D_CONSTEXPR
    unsigned_type movement(
        value_type _initial,
        value_type _value
    ) D_NOEXCEPT
    {
        return (_value < _initial)
            ? static_cast<unsigned_type>(static_cast<unsigned_type>(_initial) -
                                         static_cast<unsigned_type>(_value))
            : static_cast<unsigned_type>(static_cast<unsigned_type>(_value) -
                                         static_cast<unsigned_type>(_initial));
    }

    /**
     * @brief Moves a counter up or down by a magnitude of any size.
     *
     * @param[in,out] _target     the counter moved: any with increment and
     *                            decrement, this kind or an atomic one.
     * @param[in]     _is_up      `true` to move up, `false` to move down.
     * @param[in]     _magnitude  how far.
     * @return `true` when every step applied whole.
     *
     * Moves in steps of at most max(), so that no step overflows the value
     * type.
     */
    template<typename Target>
    static
    bool apply_movement(
        Target&       _target,
        bool          _is_up,
        unsigned_type _magnitude
    ) D_NOEXCEPT
    {
        const unsigned_type most     =
            static_cast<unsigned_type>((std::numeric_limits<value_type>::max)());
        bool                is_exact = true;

        // a signed type's movement can be twice its max(), and one more
        while (_magnitude > most)
        {
            const bool step = (_is_up)
                ? _target.increment((std::numeric_limits<value_type>::max)())
                : _target.decrement((std::numeric_limits<value_type>::max)());

            is_exact    = ( (step) &&
                            (is_exact) );
            _magnitude  = static_cast<unsigned_type>(_magnitude - most);
        }

        const bool last = (_is_up)
            ? _target.increment(static_cast<value_type>(_magnitude))
            : _target.decrement(static_cast<value_type>(_magnitude));

        return ( (last) &&
                 (is_exact) );
    }

    /**
     * @brief Gives how far one value lies above another, saturated.
     *
     * @param[in] _from  the lower value.
     * @param[in] _to    the higher value; not below `_from`.
     * @return the distance, or the type's max when a signed distance does
     *         not fit.
     */
    static D_CONSTEXPR_CPP14
    value_type distance(
        value_type _from,
        value_type _to
    ) D_NOEXCEPT
    {
        // a signed difference can overflow; saturate it
        if (!distance_fits(_from,
                           _to))
        {
            return (std::numeric_limits<value_type>::max)();
        }

        return static_cast<value_type>(_to - _from);
    }

    /**
     * @brief Says whether the distance from one value up to another fits the
     *        value type.
     *
     * @param[in] _from  the lower value.
     * @param[in] _to    the higher value.
     * @return `true` when it fits, so that distance returns it rather than
     *         the type's max.
     *
     * Only a signed integer difference can overflow.
     */
    static D_CONSTEXPR_CPP17
    bool distance_fits(
        value_type _from,
        value_type _to
    ) D_NOEXCEPT
    {
        if constexpr ( (std::is_integral_v<value_type>) &&
                       (std::is_signed_v<value_type>) )
        {
            return !( (_from < value_type{0}) &&
                      (_to > ((std::numeric_limits<value_type>::max)() +
                              _from)) );
        }

        return true;
    }

    /**
     * @brief Says whether a negative step would leave the value type or land
     *        below a floor.
     *
     * @param[in] _value   the value stepped from.
     * @param[in] _amount  the step; negative.
     * @param[in] _floor   the lowest value allowed.
     * @return `true` when `_value` + `_amount` would.
     *
     * lowest() - _amount cannot overflow while `_amount` is negative, so the
     * sum is formed only once it is known to fit.
     */
    static D_CONSTEXPR
    bool falls_below(
        value_type _value,
        value_type _amount,
        value_type _floor
    ) D_NOEXCEPT
    {
        return ( (_value < (std::numeric_limits<value_type>::lowest() -
                            _amount)) ||
                 ((_value + _amount) < _floor) );
    }

    /**
     * @brief Says whether stepping back by a negative amount would leave the
     *        value type or land above a ceiling.
     *
     * @param[in] _value    the value stepped from.
     * @param[in] _amount   the step; negative.
     * @param[in] _ceiling  the highest value allowed.
     * @return `true` when `_value` - `_amount` would.
     *
     * max() + _amount cannot overflow while `_amount` is negative, so the
     * difference is formed only once it is known to fit.
     */
    static D_CONSTEXPR
    bool rises_above(
        value_type _value,
        value_type _amount,
        value_type _ceiling
    ) D_NOEXCEPT
    {
        return ( (_value > ((std::numeric_limits<value_type>::max)() +
                            _amount)) ||
                 (_ceiling < (_value - _amount)) );
    }

    // 1.1.4
    // Accessors

    /**
     * @brief Gives the value.
     *
     * @return the value.
     */
    D_CONSTEXPR
    value_type value() const D_NOEXCEPT
    {
        return m_value;
    }

    /**
     * @brief Gives the initial value, which reset returns to.
     *
     * @return the initial value.
     */
    D_CONSTEXPR
    value_type initial() const D_NOEXCEPT
    {
        return m_initial;
    }

    /**
     * @brief Gives the lower bound.
     *
     * @return the lower bound.
     */
    D_CONSTEXPR
    value_type (min)() const D_NOEXCEPT
    {
        return m_min;
    }

    /**
     * @brief Gives the upper bound.
     *
     * @return the upper bound.
     */
    D_CONSTEXPR
    value_type (max)() const D_NOEXCEPT
    {
        return m_max;
    }

    /**
     * @brief Says whether the value sits on its lower bound.
     *
     * @return `true` when it does, or lies below it.
     */
    D_CONSTEXPR
    bool at_min() const D_NOEXCEPT
    {
        return (m_value <= m_min);
    }

    /**
     * @brief Says whether the value sits on its upper bound.
     *
     * @return `true` when it does, or lies above it.
     */
    D_CONSTEXPR
    bool at_max() const D_NOEXCEPT
    {
        return (m_value >= m_max);
    }

    // 1.1.5
    // Owned children

    /**
     * @brief Makes an owned child counter and adds it to this one.
     *
     * @warning Allocates; a later add_child may move every child, so a
     *          reference from an earlier call no longer holds.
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
        m_children.emplace_back(_initial,
                                _min,
                                _max);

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

    // 1.1.6
    // Observed counters

    /**
     * @brief Adds a counter this one observes but does not own.
     *
     * @warning Allocates.
     *
     * @param[in] _target  the counter observed.
     * @pre `_target` outlives this counter; the caller sees to it.
     */
    void observe(
        self_type& _target
    )
    {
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
    ) const D_NOEXCEPT
    {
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
    size_type observed_count() const D_NOEXCEPT
    {
        return m_observed.size();
    }

private:
    value_type    m_value;
    value_type    m_initial;
    value_type    m_min;
    value_type    m_max;
    children_type m_children;
    observed_type m_observed;
};

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_UTIL_COUNTER_HPP
