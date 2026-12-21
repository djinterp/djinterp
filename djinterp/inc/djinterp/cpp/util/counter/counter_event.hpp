/*******************************************************************************
* djinterp [utility]                                           counter_event.hpp
*
* The event tie-in for counters.
*   DCounterHandler is an event handler that increments, decrements, adds to
* or resets a counter each time it is called. It couples a handler to a
* counter and does nothing else: the caller binds it wherever handlers are
* bound, so this file includes no event header. C's counterpart is
* c/util/counter/counter_event.h, a struct dj_event_step for the event core.
*
*   One handler for every counter. DCounterHandler<Counter> takes any type with
* value_type, increment, decrement and reset (DCounter, DAtomicCounter,
* DMutexCounter, or a type of the caller's), and no counter includes this
* file.
*
*   What is counted is the caller's choice. One event may move several counters
* (several handlers on its tag), and one counter may be moved by several events
* (a handler on each).
*
*   The caller owns the counter. A handler keeps a pointer to it, so a counter
* must outlive every handler bound to move it, or they are unbound first.
*
*   C++17 or later, as the counters are; below it this file is empty.
*
* HOW TO USE
* ----------
*   Make a handler and bind it where handlers are bound:
*
*     D_EVENT(on_bytes, "app.bytes", int);
*     DEventDispatcher d;
*     DCounter<int>    bytes;
*
*     d.bind<on_bytes>(make_counter_handler(bytes, DCounterEventOp::add));
*     d.fire<on_bytes>(512);              // bytes.value() == 512
*
* OPTIONS
* -------
*   What each call does, per handler: the operation (DCounterEventOp) and the
* amount for increment and decrement.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/counter/counter_event.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OPERATIONS
    --------------
    1.  DCounterEventOp
2.  ONE OCCURRENCE (internal)
    -------------------------
    1.  The amount of an add
    2.  apply_counter_event
3.  THE HANDLER
    -----------
    1.  DCounterHandler
    2.  make_counter_handler
*/

#ifndef DJINTERP_UTIL_COUNTER_EVENT_HPP
#define DJINTERP_UTIL_COUNTER_EVENT_HPP 1

// the floor, for now: below C++17 this file is empty, as counter.hpp is
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <type_traits>  // std::is_convertible_v
// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  THE OPERATIONS
//==============================================================================

// 1.1    DCounterEventOp
//------------------------------------------------------------------------------
// DCounterEventOp
//   enum: what a binding does to its counter when its event fires.
enum class DCounterEventOp
{
    increment,  // move up by the binding's amount
    decrement,  // move down by the binding's amount
    add,        // move by the occurrence's first payload value
    reset       // return to the start
};


//==============================================================================
// 2.  ONE OCCURRENCE (internal)
//==============================================================================

NS_INTERNAL

    // 2.1    The amount of an add
    //--------------------------------------------------------------------------
    /**
     * @brief The amount an `add` binding moves by, for an occurrence with no
     *        payload: zero.
     *
     * @tparam ValueType  the counter's value type.
     * @return `ValueType{0}`.
     */
    template<typename ValueType>
    D_CONSTEXPR
    ValueType
    counter_event_payload_amount() D_NOEXCEPT
    {
        return ValueType{0};
    }

    /**
     * @brief The amount an `add` binding moves by: the occurrence's first
     *        payload value, where it converts to `ValueType`.
     *
     * @tparam ValueType  the counter's value type.
     * @tparam First      the first payload value's type.
     * @tparam Rest       the other payload values' types; ignored.
     * @param[in] _first  the first payload value.
     * @return `_first` as a `ValueType`, or zero when it does not convert.
     */
    template<typename    ValueType,
             typename    First,
             typename... Rest>
    D_CONSTEXPR_CPP17
    ValueType
    counter_event_payload_amount(
        const First& _first,
        const Rest&...
    ) D_NOEXCEPT
    {
        // only a value that converts can be added
        if constexpr (std::is_convertible_v<const First&, ValueType>)
        {
            return static_cast<ValueType>(_first);
        }
        else
        {
            (void)_first;

            return ValueType{0};
        }
    }

    // 2.2    apply_counter_event
    //--------------------------------------------------------------------------
    /**
     * @brief Applies `_op` to `_counter` once, for one occurrence.
     *
     * @tparam Counter  the counter's type.
     * @tparam Payload  the occurrence's payload types.
     * @param[in,out] _counter  the counter.
     * @param[in]     _op       what the occurrence does.
     * @param[in]     _amount   the step, for increment and decrement.
     * @param[in]     _payload  the occurrence's payload; `add` moves by its
     *                          first value.
     */
    template<typename    Counter,
             typename... Payload>
    void
    apply_counter_event(
        Counter&                     _counter,
        DCounterEventOp              _op,
        typename Counter::value_type _amount,
        const Payload&...            _payload
    )
    {
        using value_type = typename Counter::value_type;

        // one of the counter's functions per operation
        switch (_op)
        {
            case DCounterEventOp::increment:
            {
                (void)_counter.increment(_amount);

                break;
            }

            case DCounterEventOp::decrement:
            {
                (void)_counter.decrement(_amount);

                break;
            }

            case DCounterEventOp::add:
            {
                const value_type amount =
                    counter_event_payload_amount<value_type>(_payload...);

                // a negative amount moves down
                if (amount < value_type{0})
                {
                    (void)_counter.decrement(value_type{0} - amount);
                }
                else
                {
                    (void)_counter.increment(amount);
                }

                break;
            }

            case DCounterEventOp::reset:
            {
                _counter.reset();

                break;
            }
        }

        return;
    }

NS_END  // internal


//==============================================================================
// 3.  THE HANDLER
//==============================================================================

// 3.1    DCounterHandler
//------------------------------------------------------------------------------
// DCounterHandler
//   class: an event handler that applies one operation to one counter per
// call. Called with an occurrence's payload, it ignores it, except that `add`
// moves by its first value. It returns no verdict, so it never stops an event
// reaching the handlers bound after it. For example:
//
//     DMutexCounter<long> hits;
//     d.bind<on_hit>(DCounterHandler(hits));   // C++17's deduction
template<typename Counter>
class DCounterHandler
{
public:
    using counter_type = Counter;
    using value_type   = typename Counter::value_type;

    /**
     * @brief Aims a handler at a counter.
     *
     * @param[in,out] _counter  the counter; must outlive the handler.
     * @param[in]     _op       what each call does; increment by default.
     * @param[in]     _amount   the step for increment and decrement.
     */
    explicit
    DCounterHandler(
        Counter&        _counter,
        DCounterEventOp _op     = DCounterEventOp::increment,
        value_type      _amount = value_type{1}
    ) D_NOEXCEPT
        : m_counter(&_counter),
          m_op(_op),
          m_amount(_amount)
    {}

    /**
     * @brief Applies the operation once, for one occurrence.
     *
     * @tparam Payload  the occurrence's payload types.
     * @param[in] _payload  the occurrence's payload; `add` moves by its first
     *                      value, the other operations ignore it.
     */
    template<typename... Payload>
    void operator()(
        const Payload&... _payload
    ) const
    {
        internal::apply_counter_event(*m_counter,
                                      m_op,
                                      m_amount,
                                      _payload...);

        return;
    }

    /**
     * @brief Gives the counter the handler moves.
     *
     * @return the counter.
     */
    Counter& target() const D_NOEXCEPT
    {
        return *m_counter;
    }

    /**
     * @brief Gives what each call does.
     *
     * @return the operation.
     */
    DCounterEventOp op() const D_NOEXCEPT
    {
        return m_op;
    }

    /**
     * @brief Gives the step for increment and decrement.
     *
     * @return the amount.
     */
    value_type amount() const D_NOEXCEPT
    {
        return m_amount;
    }

private:
    Counter*        m_counter;  // the caller's
    DCounterEventOp m_op;       // what a call does
    value_type      m_amount;   // for increment and decrement
};

// 3.2    make_counter_handler
//------------------------------------------------------------------------------
/**
 * @brief Makes the handler that applies `_op` to `_counter` per call, to bind
 *        to an event.
 *
 * @tparam Counter  any type with value_type, increment, decrement and reset.
 * @param[in,out] _counter  the counter; must outlive the handler.
 * @param[in]     _op       what each call does; increment by default.
 * @param[in]     _amount   the step for increment and decrement.
 * @return the handler.
 */
template<typename Counter>
DCounterHandler<Counter>
make_counter_handler(
    Counter&                     _counter,
    DCounterEventOp              _op     = DCounterEventOp::increment,
    typename Counter::value_type _amount = typename Counter::value_type{1}
) D_NOEXCEPT
{
    return DCounterHandler<Counter>(_counter,
                                    _op,
                                    _amount);
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_UTIL_COUNTER_EVENT_HPP
