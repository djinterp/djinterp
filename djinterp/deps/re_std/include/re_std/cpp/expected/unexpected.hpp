/*******************************************************************************
* re_std [expected]                                               unexpected.hpp
*
* unexpected wrapper header:
*   Provides unexpected<E> — a typed wrapper around an error value of
* type E. Two roles:
*
*     1. CONSTRUCTOR HINT for expected<T, E>:
*          expected<int, std::string> e = unexpected<std::string>("nope");
*        expected has a ctor that takes unexpected<G>; the wrapping is
*        what disambiguates "construct as an error" from "construct as
*        a value" when T and E are convertible from the same source.
*
*     2. RETURN VEHICLE from functions that produce errors:
*          expected<int, std::string> parse(...) {
*              if (bad) return unexpected<std::string>("invalid");
*              return 42;
*          }
*        Lets the function signature stay focused on expected<T, E>
*        while still being able to construct the error path cleanly.
*
*   PORTABILITY:
*   C++98 and up. From C++11 the class below, with its variadic and
* rvalue members; below C++11 a C++98 class with the same names that
* takes and hands back the error by copy.
*
* HOW TO USE
* ----------
*   Include this header for re_std::unexpected, re_std::error_type and
* re_std::swap, part of re_std's <expected>; it needs C++11 or later.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/expected/unexpected.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNEXPECTED<E>
    -------------
2.  DEDUCTION GUIDE (C++17+)
    ------------------------
3.  UNEXPECTED<E>  (C++98)
    ----------------------
*/

#ifndef RE_STD_EXPECTED_UNEXPECTED_HPP
#define RE_STD_EXPECTED_UNEXPECTED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// two tiers: the class below from C++11; below C++11, the C++98 class at
// the end of this header, which holds and hands back the error by copy.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <initializer_list>  // initializer_list
// re_std
#include "../optional/in_place.hpp"             // in_place_t
#include "../type_traits/enable_if.hpp"         // enable_if
#include "../type_traits/is_constructible.hpp"  // is_constructible
#include "../type_traits/is_same.hpp"           // is_same
#include "../type_traits/decay.hpp"             // decay, U
#include "../utility/swap.hpp"                  // internal::swap_values


namespace re_std
{


//==============================================================================
// 1.  UNEXPECTED<E>
//==============================================================================

// unexpected<E>
//   class: wraps an error value of type E. Used by expected<T, E>
// to disambiguate error construction from value construction.
template<typename E>
class unexpected
{
public:
    // =================================================================
    // MEMBER TYPES
    // =================================================================

    // error_type
    //   type: E, the error type.
    typedef E error_type;

    // =================================================================
    // CTORS
    // =================================================================

    /**
     * @brief Copies an unexpected; defaulted, so as trivial as E's.
     */
    unexpected(
        unexpected const&
    ) = default;

    /**
     * @brief Moves an unexpected; defaulted.
     */
    unexpected(
        unexpected&&
    ) = default;

    /**
     * @brief Makes an unexpected holding an E built from _err.
     *
     * @note    Not for an unexpected or in_place_t, and only where E is
     *          constructible from Err.
     *
     * @param[in] _err  the error, forwarded.
     */
    template<typename Err = E,
             typename = typename re_std::enable_if<
                 !re_std::is_same<typename re_std::decay<Err>::type, unexpected>::value &&
                 !re_std::is_same<typename re_std::decay<Err>::type, in_place_t>::value &&
                 re_std::is_constructible<E, Err>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20 explicit
    unexpected(
        Err&& _err
    )
        : m_error(static_cast<Err&&>(_err))
    {}

    /**
     * @brief Makes an unexpected holding an E built in place from _args.
     *
     * @param[in] _args  E's constructor's arguments, forwarded.
     */
    template<typename... Args,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<E, Args...>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20 explicit
    unexpected(
        in_place_t,
        Args&&... _args
    )
        : m_error(static_cast<Args&&>(_args)...)
    {}

    /**
     * @brief Makes an unexpected holding an E built in place from an
     *        initializer list and _args, for an E such as std::vector.
     *
     * @param[in] _il    the initializer list.
     * @param[in] _args  the rest, forwarded.
     */
    template<typename U,
             typename... Args,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<E, std::initializer_list<U>&, Args...>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20 explicit
    unexpected(
        in_place_t,
        std::initializer_list<U> _il,
        Args&&...                _args
    )
        : m_error(_il, static_cast<Args&&>(_args)...)
    {}

    // =================================================================
    // ASSIGNMENT
    // =================================================================

    /**
     * @brief Copy-assigns; defaulted.
     *
     * @return *this.
     */
    unexpected& operator=(
        unexpected const&
    ) = default;

    /**
     * @brief Move-assigns; defaulted.
     *
     * @return *this.
     */
    unexpected& operator=(
        unexpected&&
    ) = default;

    // =================================================================
    // ACCESSORS
    // =================================================================

    /**
     * @brief Returns the error.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP20
    E& error() & RE_STD_NOEXCEPT
    {
        return m_error;
    }

    /**
     * @brief Returns the error of a const unexpected.
     *
     * @return a const reference to it.
     */
    RE_STD_CONSTEXPR
    E const& error() const & RE_STD_NOEXCEPT
    {
        return m_error;
    }

    /**
     * @brief Returns the error to move out of an rvalue unexpected.
     *
     * @return an rvalue reference to it.
     */
    RE_STD_CONSTEXPR_CPP20
    E&& error() && RE_STD_NOEXCEPT
    {
        return static_cast<E&&>(m_error);
    }

    /**
     * @brief Returns the error of a const rvalue unexpected.
     *
     * @return a const rvalue reference to it.
     */
    RE_STD_CONSTEXPR
    E const&& error() const && RE_STD_NOEXCEPT
    {
        return static_cast<E const&&>(m_error);
    }

    // =================================================================
    // SWAP
    // =================================================================

    /**
     * @brief Exchanges the errors of two unexpecteds, by the swap
     *        argument-dependent lookup finds, re_std::swap the fallback.
     *
     * @param[in,out] _other  the unexpected to exchange with.
     */
    RE_STD_CONSTEXPR_CPP20
    void swap(
        unexpected& _other
    ) RE_STD_NOEXCEPT_IF(internal::swap_exists<E>::nothrow)
    {
        internal::swap_values(m_error,
                              _other.m_error);

        return;
    }

private:

    E m_error;
};


//==============================================================================
// 2.  DEDUCTION GUIDE (C++17+)
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

/**
 * @brief Deduces unexpected<E> from the argument's type (C++17).
 */
template<typename E>
unexpected(
    E
) -> unexpected<E>;

#endif


}  // re_std


#else  // C++98

// re_std
#include "../utility/swap.hpp"  // internal::swap_values


namespace re_std
{


//==============================================================================
// 3.  UNEXPECTED<E>  (C++98)
//==============================================================================

// unexpected<E>
//   class: wraps an error value of type E, so expected<T, E> can tell error
// construction from value construction. The C++98 tier: the error is taken
// and handed back by copy, as C++98 can only copy; the in_place forms
// (variadic) and the deduction guide (C++17) have no C++98 spelling.
template<typename E>
class unexpected
{
public:
    // error_type
    //   type: E, the error type.
    typedef E error_type;

    /**
     * @brief Makes an unexpected holding an E made from _err; explicit, as
     *        std's is (C++98/03).
     *
     * @param[in] _err  the error.
     */
    template<typename Err>
    explicit
    unexpected(
        const Err& _err
    )
        : m_error(_err)
    {}

    /**
     * @brief Copies an unexpected; preferred to the template above for one
     *        (C++98/03).
     *
     * @param[in] _other  the unexpected to copy.
     */
    unexpected(
        const unexpected& _other
    )
        : m_error(_other.m_error)
    {}

    /**
     * @brief Returns the error held (C++98/03).
     *
     * @return a reference to it.
     */
    E& error() RE_STD_NOEXCEPT
    {
        return m_error;
    }

    /**
     * @brief Returns the error held, through a const unexpected (C++98/03).
     *
     * @return a const reference to it.
     */
    const E& error() const RE_STD_NOEXCEPT
    {
        return m_error;
    }

    /**
     * @brief Exchanges the errors of two unexpecteds, by the swap
     *        argument-dependent lookup finds, re_std::swap the fallback
     *        (C++98/03).
     *
     * @param[in,out] _other  the unexpected to exchange with.
     */
    void swap(
        unexpected& _other
    )
    {
        internal::swap_values(m_error,
                              _other.m_error);

        return;
    }

private:
    E m_error;
};


}  // re_std


#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_EXPECTED_UNEXPECTED_HPP
