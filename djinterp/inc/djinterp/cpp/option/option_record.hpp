/*******************************************************************************
* djinterp [option]                                            option_record.hpp
*
*   A run-time option record: string keys, scalar values, and a cascade.
* DOptionSet (option_set.hpp) is the compile-time face of options: a typed
* schema whose keys and value types are fixed when it is instantiated. Some
* consumers need the dynamic face instead - a record assembled at run time
* from several modules that do not know each other's keys, as a user
* interface's element attributes and element state are. A record maps keys
* to a small closed set of scalar values: bool, long, double and string.
* overlay is the cascade: the right-hand record's entries win over the
* left's, key by key. The record is an aggregate, so it can be written as a
* braced list of key/value pairs.
*
* HOW TO USE
* ----------
*   DOptionRecord r{ {{"width", 80L}, {"title", std::string("box")}} };
* r.set("width", 120); r.as_long("width", 0) reads 120; overlay(defaults,
* r) cascades. set returns false, and changes nothing, for an integer that a
* long does not hold, which on Windows is one past 32 bits.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++17; below it, the
* header is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/option/option_record.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.22
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VALUES
    ------
    1.  DOptionValue
         1.  DOptionValue
2.  THE RECORD
    ----------
    1.  DOptionRecord
         1.  DOptionRecord
    2.  overlay
         1.  overlay
*/

#ifndef DJINTERP_OPTION_RECORD_HPP
#define DJINTERP_OPTION_RECORD_HPP 1

// djinterp
#include "../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <climits>      // LONG_MAX, LONG_MIN
#include <cstddef>      // std::size_t
#include <map>          // std::map
#include <string>       // std::string
#include <type_traits>  // std::is_integral, std::is_floating_point
#include <utility>      // std::forward, std::move
#include <variant>      // std::variant, std::get_if
// djinterp
#include "../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  VALUES
//==============================================================================

// 1.1    DOptionValue
//------------------------------------------------------------------------------
// 1.1.1
// DOptionValue
//   type: one value in a record. Integers are held as long and reals as double,
// so a record never has to ask which integer width a writer used; one that a
// long does not hold is refused by DOptionRecord::set, never cut.
using DOptionValue = std::variant<bool, long, double, std::string>;


//==============================================================================
// 2.  THE RECORD
//==============================================================================

// 2.1    DOptionRecord
//------------------------------------------------------------------------------
// 2.1.1
// DOptionRecord
//   struct: a string-keyed record of option_values. An aggregate: its one data
// member is public so a record can be brace-initialized from key/value pairs.
// The typed readers return the caller's fallback when the key is absent or
// holds a different type, so reading never throws.
struct DOptionRecord
{
    std::map<std::string, DOptionValue> m_entries;

    /**
     * @brief Stores _value under _key, replacing any previous value. Every
     *        integer type is stored as long and every floating type as double;
     *        a text is stored as a string, never converted to bool. An integer
     *        that a long does not hold is refused, and the record left as it
     *        was: a long has 32 bits on Windows and 64 on most others.
     *
     * @param[in] _key    the key.
     * @param[in] _value  the value; an integer is stored as long, a floating
     *                    value as double, a string literal as a string.
     * @return true once it is stored; false for an integer that a long does
     *         not hold.
     */
    template<typename Value>
    bool set(
        const std::string& _key,
        Value&&            _value
    )
    {
        // an integer past a long's range
        if (!m_fits(_value))
        {
            return false;
        }

        m_entries[_key] = m_to_value(std::forward<Value>(_value));

        return true;
    }

    /**
     * @brief Whether _key holds any value.
     *
     * @param[in] _key  the key.
     * @return true if the key holds a value.
     */
    D_NODISCARD
    bool has(
        const std::string& _key
    ) const
    {
        return (m_entries.find(_key) != m_entries.end());
    }

    /**
     * @brief The value under _key, or nullptr when it is absent.
     *
     * @param[in] _key  the key.
     * @return the value, or nullptr where the key is absent.
     */
    D_NODISCARD
    const DOptionValue* find(
        const std::string& _key
    ) const
    {
        const auto found = m_entries.find(_key);

        return (found == m_entries.end()) ? nullptr
                                        : &found->second;
    }

    /**
     * @brief The value under _key as a bool, or _fallback when the key is
     *        absent or holds another type.
     *
     * @param[in] _key       the key.
     * @param[in] _fallback  what to return where the key is absent or holds
     *                       another type.
     * @return the value, or _fallback.
     */
    D_NODISCARD
    bool as_bool(
        const std::string& _key,
        bool               _fallback
    ) const
    {
        return m_read<bool>(_key, _fallback);
    }

    /**
     * @brief The value under _key as a long, or _fallback when the key is
     *        absent or holds another type.
     *
     * @param[in] _key       the key.
     * @param[in] _fallback  what to return where the key is absent or holds
     *                       another type.
     * @return the value, or _fallback.
     */
    D_NODISCARD
    long as_long(
        const std::string& _key,
        long               _fallback
    ) const
    {
        return m_read<long>(_key, _fallback);
    }

    /**
     * @brief The value under _key as a double, or _fallback when the key is
     *        absent or holds another type.
     *
     * @param[in] _key       the key.
     * @param[in] _fallback  what to return where the key is absent or holds
     *                       another type.
     * @return the value, or _fallback.
     */
    D_NODISCARD
    double as_double(
        const std::string& _key,
        double             _fallback
    ) const
    {
        return m_read<double>(_key, _fallback);
    }

    /**
     * @brief The value under _key as a string, or _fallback when the key is
     *        absent or holds another type.
     *
     * @param[in] _key       the key.
     * @param[in] _fallback  what to return where the key is absent or holds
     *                       another type.
     * @return a copy of the value, or of _fallback.
     */
    D_NODISCARD
    std::string as_string(
        const std::string& _key,
        const std::string& _fallback
    ) const
    {
        return m_read<std::string>(_key, _fallback);
    }

    /**
     * @brief How many keys the record holds.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t size() const
    {
        return m_entries.size();
    }

    /**
     * @brief Whether the record holds no key.
     *
     * @return true when it holds none.
     */
    D_NODISCARD
    bool empty() const
    {
        return m_entries.empty();
    }

private:
    /**
     * @brief The value under _key if it holds a Type, else _fallback.
     *
     * @param[in] _key       the key.
     * @param[in] _fallback  what to return where the key is absent or holds
     *                       another type.
     * @return the value, or _fallback.
     */
    template<typename Type>
    Type m_read(
        const std::string& _key,
        const Type&        _fallback
    ) const
    {
        const DOptionValue* value = find(_key);

        // absent key or a value of another type both read as the fallback
        if (!value)
        {
            return _fallback;
        }

        const Type* held = std::get_if<Type>(value);

        return (held != nullptr) ? *held
                                 : _fallback;
    }

    /**
     * @brief Whether a value is held whole: an integer, where a long has it in
     *        its range; any other value, always.
     *
     * @param[in] _value  the value.
     * @return true when it is.
     */
    template<typename Value>
    static
    bool m_fits(
        const Value& _value
    )
    {
        (void)_value;

        // only an integer as wide as a long, or wider, can be past it
        if constexpr (std::is_integral<Value>::value)
        {
            if constexpr (std::is_signed<Value>::value)
            {
                if constexpr (sizeof(Value) > sizeof(long))
                {
                    return ( (_value >= LONG_MIN) &&
                             (_value <= LONG_MAX) );
                }
            }
            else if constexpr (sizeof(Value) >= sizeof(long))
            {
                return (_value <= static_cast<unsigned long>(LONG_MAX));
            }
        }

        return true;
    }

    /**
     * @brief Map a written value onto the four alternatives explicitly, so
     *        overload resolution never picks bool for a pointer or a narrowing
     *        conversion for an integer.
     *
     * @param[in] _value  the value.
     * @return the value as a DOptionValue.
     */
    static
    DOptionValue m_to_value(
        bool _value
    )
    {
        return DOptionValue(_value);
    }

    /**
     * @brief A text as a DOptionValue: a string, null being the empty string.
     *
     * @param[in] _value  the text, or null.
     * @return the value as a DOptionValue.
     */
    static
    DOptionValue m_to_value(
        const char* _value
    )
    {
        return DOptionValue(std::string(_value ? _value : ""));
    }

    /**
     * @brief A text that may be written to, a char array among them, as a
     *        DOptionValue: as one that may not.
     *
     * @param[in] _value  the text, or null.
     * @return the value as a DOptionValue.
     */
    static
    DOptionValue m_to_value(
        char* _value
    )
    {
        return m_to_value(static_cast<const char*>(_value));
    }

    /**
     * @brief A string as a DOptionValue, copied.
     *
     * @param[in] _value  the string.
     * @return the value as a DOptionValue.
     */
    static
    DOptionValue m_to_value(
        const std::string& _value
    )
    {
        return DOptionValue(_value);
    }

    /**
     * @brief A string as a DOptionValue, moved in.
     *
     * @param[in] _value  the string, moved from.
     * @return the value as a DOptionValue.
     */
    static
    DOptionValue m_to_value(
        std::string&& _value
    )
    {
        return DOptionValue(std::move(_value));
    }

    /**
     * @brief A DOptionValue as itself.
     *
     * @param[in] _value  the value.
     * @return a copy of _value.
     */
    static
    DOptionValue m_to_value(
        const DOptionValue& _value
    )
    {
        return _value;
    }

    /**
     * @brief A number as a DOptionValue: an integer as a long, a
     *        floating-point number as a double.
     *
     * @param[in] _value  the number.
     * @return the value as a DOptionValue.
     */
    template<typename Number>
    static
    DOptionValue m_to_value(
        Number _value
    )
    {
        D_STATIC_ASSERT(( (std::is_integral<Number>::value) ||
                          (std::is_floating_point<Number>::value) ),
                        "option_record::set: a value must be a bool, a number, "
                        "a string or an option_value");

        if constexpr (std::is_integral<Number>::value)
        {
            return DOptionValue(static_cast<long>(_value));
        }
        else
        {
            return DOptionValue(static_cast<double>(_value));
        }
    }
};

// 2.2    overlay
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief The cascade. A copy of _base with every entry of _over written on top,
 *        so _over wins wherever both hold a key.
 *
 * @param[in] _base  the base record.
 * @param[in] _over  the record laid over it; its entries win.
 * @return the cascaded record.
 */
D_NODISCARD inline
DOptionRecord
overlay(
    const DOptionRecord& _base,
    const DOptionRecord& _over
)
{
    DOptionRecord result = _base;

    // later layers win, key by key
    for (const auto& entry : _over.m_entries)
    {
        result.m_entries[entry.first] = entry.second;
    }

    return result;
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_OPTION_RECORD_HPP
