/*******************************************************************************
* djinterp [re_std]                                           expected_cpp98.hpp
*
* expected for C++98 and C++03:
*   The same names and the same states as expected.hpp's, with everything taken
* and given back by copy, as C++98 can only copy. What it has no way to say is
* left out: the members that move and forward, construction in place, the four
* that call a function, and operator bool, which only `explicit` makes safe:
* has_value() is to be asked.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <expected>, or expected.hpp, which has
* this one below C++11.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++98
* path:      /inc/re_std/cpp/expected/expected_cpp98.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.19
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_EXPECTED_CPP98_HPP
#define RE_STD_EXPECTED_CPP98_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if !RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <cstdlib>  // std::abort, where exceptions are off
#include <new>      // placement new
// re_std
#include "./unexpect.hpp"                   // unexpect, unexpect_t
#include "./bad_expected_access.hpp"        // bad_expected_access
#include "./unexpected.hpp"                 // unexpected, error_type, swap
#include "./expected_reinit.hpp"            // expected_keeper
#include "../type_traits/alignment_of.hpp"  // alignment_of
#include "../type_traits/conditional.hpp"   // conditional


namespace re_std
{

namespace internal
{

    // exp98_max
    //   trait: the larger of two sizes, as a constant expression.
    template<std::size_t A,
             std::size_t B>
    struct exp98_max
    {
        static const std::size_t value = (A > B) ? A : B;
    };

    // exp98_aligner
    //   trait: a fundamental type whose alignment is Align, for raw storage
    // to start on. long double, the strictest fundamental type, serves for
    // anything no candidate matches.
    template<std::size_t Align>
    struct exp98_aligner
    {
        // type
        //   type: the first of char, short, int, long, float, double and long
        // double whose alignment is Align; long double when none is.
        typedef typename conditional<
            alignment_of<char>::value == Align, char,
            typename conditional<
                alignment_of<short>::value == Align, short,
                typename conditional<
                    alignment_of<int>::value == Align, int,
                    typename conditional<
                        alignment_of<long>::value == Align, long,
                        typename conditional<
                            alignment_of<double>::value == Align, double,
                            typename conditional<
                                alignment_of<void*>::value == Align, void*,
                                long double
                            >::type
                        >::type
                    >::type
                >::type
            >::type
        >::type type;
    };

    // exp98_storage
    //   union: raw bytes enough for either A or B, aligned for both. C++98
    // forbids union members with constructors, so the member held is built
    // in the bytes with placement new.
    template<typename A,
             typename B>
    union exp98_storage
    {
        unsigned char m_bytes[exp98_max<sizeof(A), sizeof(B)>::value];
        typename exp98_aligner<
            exp98_max<alignment_of<A>::value,
                      alignment_of<B>::value>::value>::type m_align;
    };

    /**
     * @brief Does what value() does without a value at C++98: throws
     *        bad_expected_access<E> with the error, or, with exceptions off,
     *        aborts.
     *
     * @param[in] _error  the error.
     */
    template<typename E>
    void
    exp98_bad_access(
        const E& _error
    )
    {
#if RE_STD_HAS_EXCEPTIONS
        throw bad_expected_access<E>(_error);
#else
        (void)_error;
        std::abort();
#endif

        return;
    }

}  // internal


// expected<T, E>
//   class: holds either a value of type T or an error of type E (C++98).
template<typename T,
         typename E>
class expected
{
public:
    // value_type
    //   type: T, the value type.
    typedef T value_type;

    // error_type
    //   type: E, the error type.
    typedef E error_type;

    // unexpected_type
    //   type: unexpected<E>.
    typedef unexpected<E> unexpected_type;

    /**
     * @brief Makes an expected holding a value-initialized T (C++98/03).
     */
    expected()
        : m_has_value(true)
    {
        new (m_raw()) T();
    }

    /**
     * @brief Copies _other: its value or its error (C++98/03).
     *
     * @param[in] _other  the expected to copy.
     */
    expected(
        const expected& _other
    )
        : m_has_value(_other.m_has_value)
    {
        m_copy_from(_other);
    }

    /**
     * @brief Makes an expected holding a copy of _value; implicit, as std's is
     *        for a T (C++98/03).
     *
     * @param[in] _value  the value.
     */
    expected(
        const T& _value
    )
        : m_has_value(true)
    {
        new (m_raw()) T(_value);
    }

    /**
     * @brief Makes an expected holding an E made from _unexpected's error
     *        (C++98/03).
     *
     * @param[in] _unexpected  the unexpected.
     */
    template<typename G>
    expected(
        const unexpected<G>& _unexpected
    )
        : m_has_value(false)
    {
        new (m_raw()) E(_unexpected.error());
    }

    /**
     * @brief Makes an expected holding an E made from _error (C++98/03).
     *
     * @param[in] _error  the error.
     */
    template<typename G>
    expected(
        unexpect_t,
        const G& _error
    )
        : m_has_value(false)
    {
        new (m_raw()) E(_error);
    }

    /**
     * @brief Destroys the value or the error (C++98/03).
     */
    ~expected()
    {
        m_destroy();
    }

    /**
     * @brief Copy-assigns: the same member on both sides is assigned in place;
     *        otherwise the old one goes and _other's is copied (C++98/03).
     *
     * @warning When the member changes, the old one is destroyed first, so a
     *          constructor that throws leaves the expected broken.
     *
     * @param[in] _other  the expected to copy.
     * @return *this; assigning to itself keeps what it holds.
     */
    expected& operator=(
        const expected& _other
    )
    {
        // assigning an expected to itself keeps what it holds
        if (this == &_other)
        {
            return *this;
        }

        // the same member on both sides is assigned in place
        if (m_has_value == _other.m_has_value)
        {
            if (m_has_value)
            {
                *m_value() = *_other.m_value();
            }
            else
            {
                *m_error() = *_other.m_error();
            }

            return *this;
        }

        // one of each: the old one stands until the new one does
        if (_other.m_has_value)
        {
            m_put_value(*_other.m_value());
        }
        else
        {
            m_put_error(*_other.m_error());
        }

        return *this;
    }

    /**
     * @brief Assigns a value: in place over a value, else in place of the error
     *        (C++98/03).
     *
     * @warning When the member changes, the old one is destroyed first, so a
     *          constructor that throws leaves the expected broken.
     *
     * @param[in] _value  the value.
     * @return *this.
     */
    expected& operator=(
        const T& _value
    )
    {
        // a value replaces a value in place
        if (m_has_value)
        {
            *m_value() = _value;

            return *this;
        }

        m_put_value(_value);

        return *this;
    }

    /**
     * @brief Assigns an error: in place over an error, else in place of the
     *        value (C++98/03).
     *
     * @warning When the member changes, the old one is destroyed first, so a
     *          constructor that throws leaves the expected broken.
     *
     * @param[in] _unexpected  the unexpected.
     * @return *this.
     */
    template<typename G>
    expected& operator=(
        const unexpected<G>& _unexpected
    )
    {
        // an error replaces an error in place
        if (!m_has_value)
        {
            *m_error() = _unexpected.error();

            return *this;
        }

        m_put_error(E(_unexpected.error()));

        return *this;
    }

    /**
     * @brief Destroys what it holds and builds a value-initialized T
     *        (C++98/03).
     *
     * @note    C++98 takes up to two arguments, by const reference.
     * @warning When the member changes, the old one is destroyed first, so a
     *          constructor that throws leaves the expected broken.
     *
     * @return a reference to the new value.
     */
    T& emplace()
    {
        m_put_value(T());

        return *m_value();
    }

    /**
     * @brief Destroys what it holds and builds a T from _a1 (C++98/03).
     *
     * @warning When the member changes, the old one is destroyed first, so a
     *          constructor that throws leaves the expected broken.
     *
     * @param[in] _a1  the argument.
     * @return a reference to the new value.
     */
    template<typename A1>
    T& emplace(
        const A1& _a1
    )
    {
        m_put_value(T(_a1));

        return *m_value();
    }

    /**
     * @brief Destroys what it holds and builds a T from _a1 and _a2 (C++98/03).
     *
     * @warning When the member changes, the old one is destroyed first, so a
     *          constructor that throws leaves the expected broken.
     *
     * @param[in] _a1  the first argument.
     * @param[in] _a2  the second.
     * @return a reference to the new value.
     */
    template<typename A1,
             typename A2>
    T& emplace(
        const A1& _a1,
        const A2& _a2
    )
    {
        m_put_value(T(_a1,
                      _a2));

        return *m_value();
    }

    /**
     * @brief Exchanges the states of two expecteds: like members by swap, a
     *        value and an error by copies (C++98/03).
     *
     * @warning In the mixed case a copy that throws leaves the two broken.
     *
     * @param[in,out] _other  the expected to exchange with.
     */
    void swap(
        expected& _other
    )
    {
        // like members swap as they are
        if (m_has_value == _other.m_has_value)
        {
            if (m_has_value)
            {
                internal::swap_values(*m_value(),
                                      *_other.m_value());
            }
            else
            {
                internal::swap_values(*m_error(),
                                      *_other.m_error());
            }

            return;
        }

        expected& valued = m_has_value ? *this : _other;
        expected& failed = m_has_value ? _other : *this;
        const T   held(*valued.m_value());

        valued.m_put_error(*failed.m_error());
        failed.m_put_value(held);

        return;
    }

    /**
     * @brief Returns a pointer to the value (C++98/03).
     *
     * @note    Unchecked: value() is the checked way.
     *
     * @pre has_value().
     * @return the pointer.
     */
    const T* operator->() const RE_STD_NOEXCEPT
    {
        return m_value();
    }

    /**
     * @brief Returns a pointer to the value of a const expected (C++98/03).
     *
     * @pre has_value().
     * @return the pointer.
     */
    T* operator->() RE_STD_NOEXCEPT
    {
        return m_value();
    }

    /**
     * @brief Returns the value (C++98/03).
     *
     * @pre has_value().
     * @return a reference to it.
     */
    const T& operator*() const RE_STD_NOEXCEPT
    {
        return *m_value();
    }

    /**
     * @brief Returns the value of a const expected (C++98/03).
     *
     * @pre has_value().
     * @return a const reference to it.
     */
    T& operator*() RE_STD_NOEXCEPT
    {
        return *m_value();
    }

    /**
     * @brief Tests whether it holds a value, not an error (C++98/03).
     *
     * @return true when it does.
     */
    bool has_value() const RE_STD_NOEXCEPT
    {
        return m_has_value;
    }

    /**
     * @brief Returns the value, checked (C++98/03).
     *
     * @return a reference to it; without one, throws bad_expected_access<E>
     *         with the error, or aborts with exceptions off.
     */
    const T& value() const
    {
        // no value: the error goes out as the exception
        if (!m_has_value)
        {
            internal::exp98_bad_access(*m_error());
        }

        return *m_value();
    }

    /**
     * @brief Returns the value of a const expected, checked (C++98/03).
     *
     * @return a const reference to it; without one, throws
     *         bad_expected_access<E>, or aborts with exceptions off.
     */
    T& value()
    {
        // no value: the error goes out as the exception
        if (!m_has_value)
        {
            internal::exp98_bad_access(*m_error());
        }

        return *m_value();
    }

    /**
     * @brief Returns the error (C++98/03).
     *
     * @pre !has_value(); it is not checked.
     * @return a reference to it.
     */
    const E& error() const RE_STD_NOEXCEPT
    {
        return *m_error();
    }

    /**
     * @brief Returns the error of a const expected (C++98/03).
     *
     * @pre !has_value().
     * @return a const reference to it.
     */
    E& error() RE_STD_NOEXCEPT
    {
        return *m_error();
    }

    /**
     * @brief Returns the value, or _fallback converted to T (C++98/03).
     *
     * @param[in] _fallback  the fallback.
     * @return a copy of the value, or T(_fallback).
     */
    template<typename U>
    T value_or(
        const U& _fallback
    ) const
    {
        return (m_has_value) ? *m_value()
                             : static_cast<T>(_fallback);
    }

private:
    /**
     * @brief Returns the storage's bytes.
     *
     * @return a pointer to them.
     */
    void* m_raw() RE_STD_NOEXCEPT
    {
        return static_cast<void*>(m_storage.m_bytes);
    }

    /**
     * @brief Returns the storage's bytes, const.
     *
     * @return a pointer to them.
     */
    const void* m_raw() const RE_STD_NOEXCEPT
    {
        return static_cast<const void*>(m_storage.m_bytes);
    }

    /**
     * @brief Returns the storage as the value.
     *
     * @pre A value lives there.
     * @return a pointer to it.
     */
    T* m_value() RE_STD_NOEXCEPT
    {
        return static_cast<T*>(m_raw());
    }

    /**
     * @brief Returns the storage as the value, const.
     *
     * @pre A value lives there.
     * @return a pointer to it.
     */
    const T* m_value() const RE_STD_NOEXCEPT
    {
        return static_cast<const T*>(m_raw());
    }

    /**
     * @brief Returns the storage as the error.
     *
     * @pre An error lives there.
     * @return a pointer to it.
     */
    E* m_error() RE_STD_NOEXCEPT
    {
        return static_cast<E*>(m_raw());
    }

    /**
     * @brief Returns the storage as the error, const.
     *
     * @pre An error lives there.
     * @return a pointer to it.
     */
    const E* m_error() const RE_STD_NOEXCEPT
    {
        return static_cast<const E*>(m_raw());
    }

    /**
     * @brief Puts a value in the place of whichever of the two it holds, which
     *        is back there if copying the value throws.
     *
     * @param[in] _value  the value to copy.
     */
    void m_put_value(
        const T& _value
    )
    {
        if (m_has_value)
        {
            internal::expected_keeper<T> keeper(*m_value());
            new (m_raw()) T(_value);
            keeper.release();
        }
        else
        {
            internal::expected_keeper<E> keeper(*m_error());
            new (m_raw()) T(_value);
            keeper.release();
        }
        m_has_value = true;

        return;
    }

    /**
     * @brief Puts an error in the value's place, which the value is back in if
     *        copying the error throws.
     *
     * @param[in] _error  the error to copy.
     */
    void m_put_error(
        const E& _error
    )
    {
        internal::expected_keeper<T> keeper(*m_value());
        new (m_raw()) E(_error);
        keeper.release();
        m_has_value = false;

        return;
    }

    /**
     * @brief Builds, in the storage, a copy of the member _other holds.
     *
     * @param[in] _other  the expected to copy.
     * @pre    Nothing lives in the storage; m_has_value is already set.
     */
    void m_copy_from(
        const expected& _other
    )
    {
        // the value or the error, as the other holds
        if (_other.m_has_value)
        {
            new (m_raw()) T(*_other.m_value());
        }
        else
        {
            new (m_raw()) E(*_other.m_error());
        }

        return;
    }

    /**
     * @brief Ends the life of the member that lives in the storage; the bytes
     *        stay.
     */
    void m_destroy() RE_STD_NOEXCEPT
    {
        // the value or the error, whichever lives
        if (m_has_value)
        {
            m_value()->~T();
        }
        else
        {
            m_error()->~E();
        }

        return;
    }

    internal::exp98_storage<T, E> m_storage;
    bool                          m_has_value;
};


// expected<void, E>
//   class: success with nothing to hold, or an error of type E (C++98).
template<typename E>
class expected<void, E>
{
public:
    // value_type
    //   type: void: success carries no value.
    typedef void value_type;

    // error_type
    //   type: E, the error type.
    typedef E error_type;

    // unexpected_type
    //   type: unexpected<E>.
    typedef unexpected<E> unexpected_type;

    /**
     * @brief Makes an expected<void, E> in the success state (C++98/03).
     */
    expected()
        : m_has_value(true)
    {}

    /**
     * @brief Copies _other: only an error has anything to copy (C++98/03).
     *
     * @param[in] _other  the expected to copy.
     */
    expected(
        const expected& _other
    )
        : m_has_value(_other.m_has_value)
    {
        // only an error has anything to copy
        if (!m_has_value)
        {
            new (m_raw()) E(*_other.m_error());
        }
    }

    /**
     * @brief Makes an expected<void, E> holding an E made from _unexpected's
     *        error (C++98/03).
     *
     * @param[in] _unexpected  the unexpected.
     */
    template<typename G>
    expected(
        const unexpected<G>& _unexpected
    )
        : m_has_value(false)
    {
        new (m_raw()) E(_unexpected.error());
    }

    /**
     * @brief Makes an expected<void, E> holding an E made from _error
     *        (C++98/03).
     *
     * @param[in] _error  the error.
     */
    template<typename G>
    expected(
        unexpect_t,
        const G& _error
    )
        : m_has_value(false)
    {
        new (m_raw()) E(_error);
    }

    /**
     * @brief Destroys the error, if there is one (C++98/03).
     */
    ~expected()
    {
        m_destroy();
    }

    /**
     * @brief Copy-assigns: an error over an error in place; otherwise the state
     *        changes (C++98/03).
     *
     * @warning When the member changes, the old one is destroyed first, so a
     *          constructor that throws leaves the expected broken.
     *
     * @param[in] _other  the expected to copy.
     * @return *this; assigning to itself keeps what it holds.
     */
    expected& operator=(
        const expected& _other
    )
    {
        // assigning an expected to itself keeps what it holds
        if (this == &_other)
        {
            return *this;
        }

        // an error replaces an error in place
        if ( (!m_has_value) &&
             (!_other.m_has_value) )
        {
            *m_error() = *_other.m_error();

            return *this;
        }

        // two values, of nothing
        if (m_has_value && _other.m_has_value)
        {
            return *this;
        }
        // one of each: nothing to destroy, or nothing to make
        if (m_has_value)
        {
            new (m_raw()) E(*_other.m_error());
        }
        else
        {
            m_destroy();
        }
        m_has_value = _other.m_has_value;

        return *this;
    }

    /**
     * @brief Assigns an error: in place over an error, else made new
     *        (C++98/03).
     *
     * @param[in] _unexpected  the unexpected.
     * @return *this.
     */
    template<typename G>
    expected& operator=(
        const unexpected<G>& _unexpected
    )
    {
        // an error replaces an error in place
        if (!m_has_value)
        {
            *m_error() = _unexpected.error();

            return *this;
        }

        new (m_raw()) E(_unexpected.error());
        m_has_value = false;

        return *this;
    }

    /**
     * @brief Returns to the success state, dropping any error (C++98/03).
     */
    void emplace()
    {
        m_destroy();
        m_has_value = true;

        return;
    }

    /**
     * @brief Exchanges the states of two expected<void, E>: two errors swap;
     *        two successes have nothing to swap (C++98/03).
     *
     * @param[in,out] _other  the expected to exchange with.
     */
    void swap(
        expected& _other
    )
    {
        // two errors swap as they are; two successes have nothing to swap
        if (m_has_value == _other.m_has_value)
        {
            if (!m_has_value)
            {
                internal::swap_values(*m_error(),
                                      *_other.m_error());
            }

            return;
        }

        expected& valued = m_has_value ? *this : _other;
        expected& failed = m_has_value ? _other : *this;

        new (valued.m_raw()) E(*failed.m_error());
        valued.m_has_value = false;
        failed.m_destroy();
        failed.m_has_value = true;

        return;
    }

    /**
     * @brief Does nothing: there is no value (C++98/03).
     *
     * @pre has_value(); it is not checked.
     */
    void operator*() const RE_STD_NOEXCEPT
    {
        return;
    }

    /**
     * @brief Tests whether it is in the success state (C++98/03).
     *
     * @return true when it is.
     */
    bool has_value() const RE_STD_NOEXCEPT
    {
        return m_has_value;
    }

    /**
     * @brief Checks for success: without it, throws bad_expected_access<E> with
     *        the error, or aborts with exceptions off (C++98/03).
     */
    void value() const
    {
        // no value: the error goes out as the exception
        if (!m_has_value)
        {
            internal::exp98_bad_access(*m_error());
        }

        return;
    }

    /**
     * @brief Returns the error (C++98/03).
     *
     * @pre !has_value().
     * @return a reference to it.
     */
    const E& error() const RE_STD_NOEXCEPT
    {
        return *m_error();
    }

    /**
     * @brief Returns the error of a const expected (C++98/03).
     *
     * @pre !has_value().
     * @return a const reference to it.
     */
    E& error() RE_STD_NOEXCEPT
    {
        return *m_error();
    }

private:
    /**
     * @brief Returns the storage's bytes.
     *
     * @return a pointer to them.
     */
    void* m_raw() RE_STD_NOEXCEPT
    {
        return static_cast<void*>(m_storage.m_bytes);
    }

    /**
     * @brief Returns the storage as the error.
     *
     * @pre An error lives there.
     * @return a pointer to it.
     */
    E* m_error() RE_STD_NOEXCEPT
    {
        return static_cast<E*>(m_raw());
    }

    /**
     * @brief Returns the storage as the error, const.
     *
     * @pre An error lives there.
     * @return a pointer to it.
     */
    const E* m_error() const RE_STD_NOEXCEPT
    {
        return static_cast<const E*>(
                   static_cast<const void*>(m_storage.m_bytes));
    }

    /**
     * @brief Ends the error's life, if one lives; a success holds nothing.
     */
    void m_destroy() RE_STD_NOEXCEPT
    {
        // a success holds nothing
        if (!m_has_value)
        {
            m_error()->~E();
        }

        return;
    }

    internal::exp98_storage<E, E> m_storage;
    bool                          m_has_value;
};


}  // re_std

#endif  // !RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_EXPECTED_CPP98_HPP
