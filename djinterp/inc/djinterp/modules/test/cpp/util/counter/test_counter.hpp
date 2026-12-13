/*******************************************************************************
* djinterp [test]                                               test_counter.hpp
*
* DTest's counters, for the C++ face.
*   A test counter is the generic counter (cpp/util/counter/counter.hpp) plus
* the step one occurrence moves it by, and a tally is a set of test counters
* kept by key type.
*
*   Nothing here knows what is counted. The owner's rulings of 2026-11-09 and
* 11-10 made DTest default-agnostic: a tally counts under whichever tag types
* its caller names (a test passing, an assertion, a retry, any type at all)
* and holds whichever counters its caller tracks. C's counterpart is
* modules/test/c/test_counter.h, which has the same two types.
*
*   Derived. DTestCounter<V> is a djinterp::DCounter<V>: every operation and
* accessor of the generic counter (the five operations, bounds, children) is
* its own. What it adds is a step, and record(), which moves it by one step for
* one occurrence.
*
*   The tally. DTestTally<V> keeps one test counter per key type, made at zero
* the first time the key is tracked. Counters live in a std::deque, so a
* counter's address, which a handler may hold, never moves while the tally
* lives. Unlike C's, it has no capacity, so it never refuses a key and has no
* overflow.
*
*   Counted by hand. Nothing here knows about events. A suite records and
* increments as it goes; one that wants events to count for it binds the
* handlers of test_counter_event.hpp, the tie-in.
*
*   C++17 or later, as counter.hpp is; below it this file is empty.
*
* HOW TO USE
* ----------
*   Count by hand; a tally is keyed by any type:
*
*     struct retried;
*     DTestTally<> tally;
*
*     tally.record<retried>();            // one step
*     tally.increment<retried>(2);
*     tally.count<retried>();             // 3, at the knobs' step
*
*   To have events count instead, bind the handlers of test_counter_event.hpp.
*
* OPTIONS
* -------
*   DTestCounterOptions<V> sets how a counter starts: its step, how far one
* occurrence moves it, and whether it is held at or above zero. Its defaults
* are the knobs'; a tally hands its options to every counter it tracks.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_COUNTER_STEP and D_CFG_TEST_COUNTER_FLOOR, in
* modules/test/config/c/cfg_test_counter.h, the same knobs as C's.
*
*
* path:      /inc/djinterp/modules/test/cpp/util/counter/test_counter.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.08
*                                                            revised: 2026.12.09
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KEYS (internal)
    ---------------
    1.  test_key
    2.  test_key_has_name
2.  THE TEST COUNTER
    ----------------
    1.  DTestCounterOptions
    2.  DTestCounter
3.  THE TALLY
    ---------
    1.  DTestTally
         1.  Construction
         2.  Counting
         3.  The keys
         4.  Finding and tracking
*/

#ifndef DJINTERP_TEST_UTIL_COUNTER_TEST_COUNTER_HPP
#define DJINTERP_TEST_UTIL_COUNTER_TEST_COUNTER_HPP 1

// the floor, for now: below C++17 this file is empty rather than an error
// (README rule 5). Its module's floor is C++11, but
// cpp/util/counter/counter.hpp, which it includes, needs C++17. Every level
// compiles first; a port down waits until something needs it.
#include "../../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <deque>        // std::deque
#include <limits>       // std::numeric_limits
#include <type_traits>  // std::false_type, std::void_t, std::remove_cv_t
// djinterp
#include "../../../../../cpp/djinterp.hpp"              // framework root
#include "../../../config/c/cfg_test_counter.h"         // the knobs
#include "../../../../../cpp/util/counter/counter.hpp"  // DCounter
// re_std
#include "../../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  KEYS (internal)
//==============================================================================

NS_INTERNAL

    // 1.1    test_key
    //--------------------------------------------------------------------------

    /**
     * @brief The number a tally tracks a key type by: the address of a
     *        variable each instantiation has of its own, which needs no RTTI.
     *
     * @tparam Key  the key type.
     * @return the number.
     */
    template<typename Key>
    std::size_t
    test_key() noexcept
    {
        static const char anchor = '\0';

        return reinterpret_cast<std::size_t>(&anchor);
    }

    // 1.2    test_key_has_name
    //--------------------------------------------------------------------------
    // test_key_has_name
    //   trait: whether a key type has a static name(), for reports.
    template<typename Key,
             typename = void>
    struct test_key_has_name : std::false_type
    {};

    // test_key_has_name<Key, ...>
    //   trait: the case of a key type with a static name().
    template<typename Key>
    struct test_key_has_name<Key,
                             std::void_t<decltype(Key::name())>>
        : std::true_type
    {};

NS_END  // internal


//==============================================================================
// 2.  THE TEST COUNTER
//==============================================================================

// 2.1    DTestCounterOptions
//------------------------------------------------------------------------------
// DTestCounterOptions
//   struct: how a test counter starts. Value-initialized, it holds the knobs'
// defaults; C's counterpart is struct dj_test_counter_options. For example:
//
//     DTestCounterOptions<> options;    // the knobs'
//     options.step      = 2;
//     options.has_floor = true;
//     DTestCounter<>        c(options);
//     DTestTally<>          t(options);
template<typename ValueType = re_std::int64_t>
struct DTestCounterOptions
{
    // how far one occurrence moves a counter; not 0
    ValueType step      = static_cast<ValueType>(D_INTERNAL_TEST_COUNTER_STEP);
    // hold the counter at or above zero
    bool      has_floor = (D_INTERNAL_TEST_COUNTER_FLOOR != 0);
};

// 2.2    DTestCounter
//------------------------------------------------------------------------------
// DTestCounter
//   class: the generic counter, as DTest's, with a step to count by. For
// example:
//
//     DTestCounter<int> retries;
//     retries.record();             // one occurrence: up by the step
//     retries.increment(4);         // the generic counter's own
//     retries.value();              // 5, at the knobs' step
template<typename ValueType = re_std::int64_t>
class DTestCounter : public DCounter<ValueType>
{
public:
    using base_type    = DCounter<ValueType>;
    using value_type   = ValueType;
    using options_type = DTestCounterOptions<ValueType>;

    // the generic counter's constructors: (), and (initial, min, max); either
    // takes the knobs' step
    using base_type::base_type;

    /**
     * @brief Makes a counter at zero from `_options`.
     *
     * @param[in] _options  the step, and whether to hold the counter at or
     *                      above zero; a step of 0 takes the knobs'.
     */
    explicit
    DTestCounter(
        const options_type& _options
    ) noexcept
        : base_type(value_type{0},
                    (_options.has_floor)
                        ? value_type{0}
                        : std::numeric_limits<value_type>::lowest(),
                    std::numeric_limits<value_type>::max()),
          m_step( (_options.step != value_type{0})
                      ? _options.step
                      : options_type().step )
    {}

    /**
     * @brief Gives how far one occurrence moves this counter.
     *
     * @return the step record() moves by.
     */
    value_type step() const noexcept
    {
        return m_step;
    }

    /**
     * @brief Records one occurrence: moves this counter by its step.
     *
     * @return as DCounter::increment.
     */
    bool record()
    {
        return this->increment(m_step);
    }

private:
    value_type m_step = options_type().step;  // per occurrence
};


//==============================================================================
// 3.  THE TALLY
//==============================================================================

// 3.1    DTestTally
//------------------------------------------------------------------------------
// DTestTally
//   class: test counters kept by key type, in the order they were first
// tracked. A key is any type, complete or not; one with a static name() lends
// it to reports. For example:
//
//     struct retried;
//     DTestTally<> tally;
//     tally.record<retried>();             // one occurrence, by the step
//     tally.increment<retried>(2);
//     tally.count<retried>();              // 3, at the knobs' step
template<typename ValueType = re_std::int64_t>
class DTestTally
{
private:
    // DEntry
    //   struct: one tracked key: its number, its name and its counter;
    // defined with the members, once counter_type is declared.
    struct DEntry;

public:
    using value_type   = ValueType;
    using counter_type = DTestCounter<ValueType>;
    using options_type = DTestCounterOptions<ValueType>;
    using size_type    = std::size_t;

    // 3.1.1
    // Construction

    /**
     * @brief Makes an empty tally whose counters take the knobs' options.
     */
    DTestTally() = default;

    /**
     * @brief Makes an empty tally whose counters take `_options`.
     *
     * @param[in] _options  every tracked counter's step and floor.
     */
    explicit
    DTestTally(
        const options_type& _options
    )
        : m_options(_options),
          m_entries()
    {}

    /**
     * @brief Gives the options every counter this tally tracks starts from.
     *
     * @return the options.
     */
    const options_type& options() const noexcept
    {
        return m_options;
    }

    // 3.1.2
    // Counting

    /**
     * @brief Gives the counter for `Key`, tracking the key at zero the first
     *        time.
     *
     * @warning Allocates the first time a key is tracked.
     *
     * @tparam Key  the key type.
     * @return the key's counter; its address is stable while the tally lives
     *         and is not cleared.
     */
    template<typename Key>
    counter_type& track()
    {
        return m_track_key(m_key_of<Key>(),
                           m_name_of<Key>());
    }

    /**
     * @brief Gives the counter for `Key`, if it is tracked.
     *
     * @tparam Key  the key type.
     * @return the key's counter, or nullptr when it is not tracked.
     */
    template<typename Key>
    counter_type* find() noexcept
    {
        return m_find_key(m_key_of<Key>());
    }

    /**
     * @brief Gives the counter for `Key`, if it is tracked, read-only.
     *
     * @tparam Key  the key type.
     * @return the key's counter, or nullptr when it is not tracked.
     */
    template<typename Key>
    const counter_type* find() const noexcept
    {
        return const_cast<DTestTally*>(this)->m_find_key(m_key_of<Key>());
    }

    /**
     * @brief Records one occurrence of `Key`: moves its counter by its step,
     *        tracking the key if it must.
     *
     * @tparam Key  the key type.
     * @return as DCounter::increment.
     */
    template<typename Key>
    bool record()
    {
        return track<Key>().record();
    }

    /**
     * @brief Moves the counter for `Key` up by `_amount`, tracking the key if
     *        it must.
     *
     * @tparam Key  the key type.
     * @param[in] _amount  how far to move it; negative moves it down.
     * @return as DCounter::increment.
     */
    template<typename Key>
    bool increment(
        value_type _amount
    )
    {
        return track<Key>().increment(_amount);
    }

    /**
     * @brief Gives the count for `Key`.
     *
     * @tparam Key  the key type.
     * @return the counter's value, or zero for a key not tracked.
     */
    template<typename Key>
    value_type count() const noexcept
    {
        const counter_type* const found = find<Key>();

        return (found) ? found->value() : value_type{0};
    }

    /**
     * @brief Adds every counter of `_other` to this tally, key by key.
     *
     * @note A key this tally does not track yet is tracked first. Merging
     *       a tally into itself doubles each count's movement once.
     *
     * @param[in] _other  the tally merged from.
     * @return `true` when every counter merged in full.
     */
    bool merge(
        const DTestTally& _other
    )
    {
        const size_type entries  = _other.m_entries.size();
        bool            is_exact = true;

        // by index, so a self-merge sees only the entries it started with
        for (size_type i = 0; i < entries; ++i)
        {
            const DEntry& from = _other.m_entries[i];
            counter_type& into = m_track_key(from.key,
                                             from.name);

            // a cut merge spoils the result but not the rest
            if (!into.merge(from.counter))
            {
                is_exact = false;
            }
        }

        return is_exact;
    }

    /**
     * @brief Returns every counter to its start; the keys stay tracked.
     */
    void reset()
    {
        // each counter, handlers untouched
        for (DEntry& each : m_entries)
        {
            each.counter.reset();
        }

        return;
    }

    /**
     * @brief Forgets every tracked key; the options stay.
     *
     * @pre No handler is bound to a counter of the tally.
     * @post The tally is empty; every counter it gave is invalid.
     */
    void clear() noexcept
    {
        m_entries.clear();

        return;
    }

    // 3.1.3
    // The keys

    /**
     * @brief Gives how many keys are tracked.
     *
     * @return the count of tracked keys.
     */
    size_type size() const noexcept
    {
        return m_entries.size();
    }

    /**
     * @brief Gives the name of the `_index`th tracked key, for reports.
     *
     * @param[in] _index  the position, in the order keys were tracked.
     * @return the key type's name(), or "" for a key with none or an index
     *         out of range.
     */
    const char* name(
        size_type _index
    ) const noexcept
    {
        return (_index < m_entries.size()) ? m_entries[_index].name : "";
    }

    /**
     * @brief Gives the `_index`th tracked counter, for reports.
     *
     * @param[in] _index  the position; less than size().
     * @return the counter.
     */
    const counter_type& at(
        size_type _index
    ) const
    {
        return m_entries[_index].counter;
    }

private:
    // 3.1.4
    // Finding and tracking

    /**
     * @brief Gives the number a key type is tracked by.
     *
     * @tparam Key  the key type.
     * @return DTest's per-type number, which needs no RTTI.
     */
    template<typename Key>
    static
    std::size_t m_key_of() noexcept
    {
        return internal::test_key<std::remove_cv_t<
                   std::remove_reference_t<Key>>>();
    }

    /**
     * @brief Gives the name a key type reports by.
     *
     * @tparam Key  the key type.
     * @return Key::name() where the type has one, and "" otherwise.
     */
    template<typename Key>
    static
    const char* m_name_of() noexcept
    {
        // only a type with a name() has one to give
        if constexpr (internal::test_key_has_name<Key>::value)
        {
            return Key::name();
        }
        else
        {
            return "";
        }
    }

    /**
     * @brief Gives the counter tracked under `_key`, if any.
     *
     * @param[in] _key  the key's number.
     * @return its counter, or nullptr.
     */
    counter_type* m_find_key(
        std::size_t _key
    ) noexcept
    {
        // the first, and only, entry for the key
        for (DEntry& each : m_entries)
        {
            // this key's
            if (each.key == _key)
            {
                return &each.counter;
            }
        }

        return nullptr;
    }

    /**
     * @brief Gives the counter tracked under `_key`, tracking it at zero,
     *        with the tally's options, if new.
     *
     * @warning Allocates for a new key.
     *
     * @param[in] _key   the key's number.
     * @param[in] _name  the key's name, for a new entry.
     * @return the counter.
     */
    counter_type& m_track_key(
        std::size_t _key,
        const char* _name
    )
    {
        counter_type* found = m_find_key(_key);

        // a new key gets a counter at zero, as the options say
        if (!found)
        {
            m_entries.push_back(DEntry{_key,
                                       _name,
                                       counter_type(m_options)});
            found = &m_entries.back().counter;
        }

        return *found;
    }

    // DEntry
    //   struct: one key's counter, with the key's id and name.
    struct DEntry
    {
        std::size_t  key;      // internal::test_key<Key>()
        const char*  name;     // its name: Key::name(), or ""
        counter_type counter;  // the count
    };

    options_type       m_options;  // every new counter's
    std::deque<DEntry> m_entries;  // by first tracking; addresses stable
};

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_TEST_UTIL_COUNTER_TEST_COUNTER_HPP
