/*******************************************************************************
* re_std [expected]                                                 expected.hpp
*
* expected class header:
*   re_std's back-port of std::expected<T, E> — a discriminated union
* holding either a value (type T) or an unexpected error (type E).
* C++23 in std; re_std targets C++11+ for runtime correctness, with
* constexpr promoted to C++20 (where placement-new becomes constexpr-
* accessible via std::construct_at). Below C++11 a C++98 tier (section
* III) holds the same states by copy: value(), error(), has_value(),
* value_or, emplace (up to two arguments), swap, and the comparisons.
*
*   STORAGE MODEL:
*   A private anonymous union holds either m_val (the value) or
* m_err (the error); a separate bool m_has_value discriminates.
* The union has user-provided ctor/dtor (required when its members
* are non-trivially-destructible) so the active member's lifetime
* is managed manually by the expected class via placement-new and
* explicit destructor calls. Same approach used by libc++ and Microsoft
* STL.
*
*   TRIVIALITY:
*   std::expected is conditionally trivially copyable / movable /
* destructible when T and E both are. re_std's back-port always
* provides user-defined special-member functions — correctness over
* triviality. This loses some optimisation (an empty expected<int, int>
* won't be trivially copyable in re_std; it will in std). Documented;
* may be addressed in a follow-up phase via conditional inheritance
* (the same trick libc++ uses).
*
*   MONADIC OPERATIONS:
*   and_then, or_else, transform, transform_error are implemented
* using direct call-syntax (static_cast<F&&>(f)(args)) rather than
* re_std::invoke (which is blocked on the <functional> phase). This
* supports function objects, lambdas, and free function pointers
* but NOT pointer-to-member-functions. PMF callers must wrap their
* callable; std::expected behaves the same way without invoke.
*
*   REFERENCE SPECIALISATION:
*   expected<T&, E> (added in C++23 via P2655R3) is NOT shipped in
* this initial phase. Its rebinding semantics interact with assignment
* in non-obvious ways and warrant their own dedicated header.
*
*   Uses:
*     unexpect.hpp                 - unexpect_t tag
*     bad_expected_access.hpp      - thrown by value()
*     unexpected.hpp               - the unexpected<E> wrapper
*     in_place.hpp                 - in_place_t tag
*     plus assorted type_traits granular headers (see includes)
*
* HOW TO USE
* ----------
*   Include this header for re_std::expected, re_std::error_type,
* re_std::unexpected_type and re_std::emplace, part of re_std's <expected>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/expected/expected.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  EXPECTED<T, E>
    --------------
2.  EXPECTED<void, E>
    -----------------
3.  THE C++98 TIER
    --------------
*/

#ifndef RE_STD_EXPECTED_HPP
#define RE_STD_EXPECTED_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// two tiers: the classes below from C++11, which need variadic templates,
// rvalue references, decltype and defaulted members; below C++11, the C++98
// classes at the end of this header (section III).
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <initializer_list>  // initializer_list
#include <new>               // placement new
#include <utility>           // std::declval (used in trailing return types)

#include "./unexpect.hpp"             // unexpect, unexpect_t
#include "./bad_expected_access.hpp"  // bad_expected_access
#include "./unexpected.hpp"           // unexpected, error_type, swap
#include "./expected_reinit.hpp"      // expected_reinit

#include "../optional/in_place.hpp"             // in_place, in_place_t
#include "../utility/special_member_param.hpp"  // copy_param, move_param

#include "../type_traits/type_traits.hpp"  // the traits that follow
#include "../type_traits/enable_if.hpp"                      // enable_if
#include "../memory/addressof.hpp"                           // addressof
#include "../type_traits/is_same.hpp"                        // is_same
#include "../type_traits/is_void.hpp"                        // is_void
#include "../type_traits/is_constructible.hpp"               // is_constructible
#include "../type_traits/is_convertible.hpp"                 // is_convertible
#include "../type_traits/is_nothrow_move_constructible.hpp"
#include "../type_traits/is_nothrow_copy_constructible.hpp"
#include "../type_traits/is_default_constructible.hpp"
#include "../type_traits/decay.hpp"                          // decay, U
#include "../type_traits/remove_cv.hpp"                      // remove_cv


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================


namespace re_std
{


//==============================================================================
// 1.  EXPECTED<T, E>
//==============================================================================

template<typename T,
         typename E>
class expected;

namespace internal
{

// is_unexpected
//   trait: whether Type is an unexpected.
template<typename Type>
struct is_unexpected
    : re_std::false_type
{};

// is_unexpected<unexpected<E>>
//   struct: it is.
template<typename E>
struct is_unexpected<unexpected<E> >
    : re_std::true_type
{};

// is_expected
//   trait: whether Type is an expected.
template<typename Type>
struct is_expected
    : re_std::false_type
{};

// is_expected<expected<T, E>>
//   struct: it is.
template<typename T,
         typename E>
struct is_expected<expected<T, E> >
    : re_std::true_type
{};

// converts_from_expected
//   trait: whether Type can be made from an expected<U, G> itself, in which
// case it is taken as a value. Not for bool, which can be made from any.
template<typename Type,
         typename U,
         typename G>
struct converts_from_expected
    : re_std::integral_constant<bool,
          ( (!re_std::is_same<typename re_std::remove_cv<Type>::type,
                              bool>::value) &&
            ( (re_std::is_constructible<Type, expected<U, G>&>::value) ||
              (re_std::is_constructible<Type,
                                        const expected<U, G>&>::value) ||
              (re_std::is_constructible<Type, expected<U, G>&&>::value) ||
              (re_std::is_constructible<Type,
                                        const expected<U, G>&&>::value) ) )>
{};

}  // internal

// expected
//   class: holds either a value of type T or an error of type E.
template<typename T,
         typename E>
class expected
{
public:
    // =================================================================
    // MEMBER TYPES
    // =================================================================

    // value_type
    //   type: T, the value type.
    typedef T value_type;

    // error_type
    //   type: E, the error type.
    typedef E error_type;

    // unexpected_type
    //   type: unexpected<E>.
    typedef unexpected<E> unexpected_type;

    // rebind
    //   struct: names this expected with another value type.
    template<typename U>
    struct rebind
    {
        // type
        //   type: expected<U, E>.
        typedef expected<U, E> type;
    };

    // =================================================================
    // CTORS
    // =================================================================

    /**
     * @brief Makes an expected holding a value-initialized T.
     *
     * @pre T is default-constructible.
     */
    template<typename U = T,
             typename = typename re_std::enable_if<
                 re_std::is_default_constructible<U>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20
    expected()
        : m_storage(),
          m_has_value(true)
    {
        new (static_cast<void*>(&m_storage.m_val)) T();
    }

    /**
     * @brief Copies _other: its value or its error.
     *
     * @param[in] _other  the expected to copy.
     */
    RE_STD_CONSTEXPR_CPP20
    expected(
        typename internal::copy_param<
            expected,
            ( re_std::is_copy_constructible<T>::value &&
              re_std::is_copy_constructible<E>::value )>::type _other
    )
        : m_storage(),
          m_has_value(_other.m_has_value)
    {
        if (_other.m_has_value)
        {
            new (static_cast<void*>(&m_storage.m_val)) T(_other.m_storage.m_val);
        }
        else
        {
            new (static_cast<void*>(&m_storage.m_err)) E(_other.m_storage.m_err);
        }
    }

    /**
     * @brief Moves from _other: its value or its error.
     *
     * @param[in] _other  the expected to move from.
     */
    RE_STD_CONSTEXPR_CPP20
    expected(
        expected&& _other
    ) RE_STD_NOEXCEPT_IF(re_std::is_nothrow_move_constructible<T>::value &&
                         re_std::is_nothrow_move_constructible<E>::value)
        : m_storage(),
          m_has_value(_other.m_has_value)
    {
        if (_other.m_has_value)
        {
            new (static_cast<void*>(&m_storage.m_val))
                T(static_cast<T&&>(_other.m_storage.m_val));
        }
        else
        {
            new (static_cast<void*>(&m_storage.m_err))
                E(static_cast<E&&>(_other.m_storage.m_err));
        }
    }

    /**
     * @brief Makes an expected holding a T built from _v.
     *
     * @note    Not for an expected, an unexpected, in_place_t or unexpect_t, so
     *          it never takes their constructors' place.
     *
     * @param[in] _v  the value, forwarded.
     */
    template<typename U = T,
             typename = typename re_std::enable_if<
                 !re_std::is_same<typename re_std::decay<U>::type, expected>::value &&
                 !re_std::is_same<typename re_std::decay<U>::type, in_place_t>::value &&
                 !re_std::is_same<typename re_std::decay<U>::type, unexpect_t>::value &&
                 !internal::is_unexpected<
                     typename re_std::decay<U>::type>::value &&
                 ( (!re_std::is_same<typename re_std::remove_cv<T>::type,
                                     bool>::value) ||
                   (!internal::is_expected<
                        typename re_std::decay<U>::type>::value) ) &&
                 re_std::is_constructible<T, U>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20
    expected(
        U&& _v
    )
        : m_storage(),
          m_has_value(true)
    {
        new (static_cast<void*>(&m_storage.m_val))
            T(static_cast<U&&>(_v));
    }

    /**
     * @brief Constructs from an expected of other types: a T from its value, or
     *        an E from its error.
     *
     * @param[in] _other  the other expected.
     */
    template<typename U,
             typename G,
             typename = typename re_std::enable_if<
                 ( (!re_std::is_same<expected<U, G>, expected>::value) &&
                   (re_std::is_constructible<T, U const&>::value) &&
                   (re_std::is_constructible<E, G const&>::value) &&
                   (!internal::converts_from_expected<T, U, G>::value) )
             >::type>
    RE_STD_CONSTEXPR_CPP20
    expected(
        expected<U, G> const& _other
    )
        : m_storage(),
          m_has_value(_other.has_value())
    {
        if (m_has_value)
        {
            new (static_cast<void*>(&m_storage.m_val)) T(*_other);
        }
        else
        {
            new (static_cast<void*>(&m_storage.m_err)) E(_other.error());
        }
    }

    /**
     * @brief Constructs from an expected of other types: a T from its value, or
     *        an E from its error, moved.
     *
     * @param[in] _other  the other expected.
     */
    template<typename U,
             typename G,
             typename = typename re_std::enable_if<
                 ( (!re_std::is_same<expected<U, G>, expected>::value) &&
                   (re_std::is_constructible<T, U&&>::value) &&
                   (re_std::is_constructible<E, G&&>::value) &&
                   (!internal::converts_from_expected<T, U, G>::value) )
             >::type>
    RE_STD_CONSTEXPR_CPP20
    expected(
        expected<U, G>&& _other
    )
        : m_storage(),
          m_has_value(_other.has_value())
    {
        if (m_has_value)
        {
            new (static_cast<void*>(&m_storage.m_val))
                T(static_cast<U&&>(*_other));
        }
        else
        {
            new (static_cast<void*>(&m_storage.m_err))
                E(static_cast<G&&>(_other.error()));
        }
    }

    /**
     * @brief Makes an expected holding an error copied from _u's.
     *
     * @param[in] _u  the unexpected.
     */
    template<typename G,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<E, G const&>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20
    expected(
        unexpected<G> const& _u
    )
        : m_storage(),
          m_has_value(false)
    {
        new (static_cast<void*>(&m_storage.m_err)) E(_u.error());
    }

    /**
     * @brief Makes an expected holding an error moved from _u's.
     *
     * @param[in] _u  the unexpected.
     */
    template<typename G,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<E, G>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20
    expected(
        unexpected<G>&& _u
    )
        : m_storage(),
          m_has_value(false)
    {
        new (static_cast<void*>(&m_storage.m_err))
            E(static_cast<G&&>(_u.error()));
    }

    /**
     * @brief Makes an expected holding a T built in place from _args.
     *
     * @param[in] _args  T's constructor's arguments, forwarded.
     */
    template<typename... Args,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<T, Args...>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20 explicit
    expected(
        in_place_t,
        Args&&... _args
    )
        : m_storage(),
          m_has_value(true)
    {
        new (static_cast<void*>(&m_storage.m_val))
            T(static_cast<Args&&>(_args)...);
    }

    /**
     * @brief Makes an expected holding a T built in place from an initializer
     *        list and _args.
     *
     * @param[in] _il    the initializer list.
     * @param[in] _args  the rest, forwarded.
     */
    template<typename U,
             typename... Args,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<T, std::initializer_list<U>&, Args...>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20 explicit
    expected(
        in_place_t,
        std::initializer_list<U> _il,
        Args&&...                _args
    )
        : m_storage(),
          m_has_value(true)
    {
        new (static_cast<void*>(&m_storage.m_val))
            T(_il, static_cast<Args&&>(_args)...);
    }

    /**
     * @brief Makes an expected holding an E built in place from _args.
     *
     * @param[in] _args  E's constructor's arguments, forwarded.
     */
    template<typename... Args,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<E, Args...>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20 explicit
    expected(
        unexpect_t,
        Args&&... _args
    )
        : m_storage(),
          m_has_value(false)
    {
        new (static_cast<void*>(&m_storage.m_err))
            E(static_cast<Args&&>(_args)...);
    }

    /**
     * @brief Makes an expected holding an E built in place from an initializer
     *        list and _args.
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
    expected(
        unexpect_t,
        std::initializer_list<U> _il,
        Args&&...                _args
    )
        : m_storage(),
          m_has_value(false)
    {
        new (static_cast<void*>(&m_storage.m_err))
            E(_il, static_cast<Args&&>(_args)...);
    }

    // =================================================================
    // DESTRUCTOR
    // =================================================================

    /**
     * @brief Destroys the value or the error, whichever it holds.
     */
    RE_STD_CONSTEXPR_CPP20
    ~expected()
    {
        m_destroy();
    }

    // =================================================================
    // ASSIGNMENT
    // =================================================================

    /**
     * @brief Copy-assigns _other's value or error: to its own where it holds
     *        the same of the two, and in its place where it holds the other.
     *
     * @note If making the new one throws, the old one is still there.
     *
     * @param[in] _other  the expected to copy.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    expected& operator=(
        typename internal::copy_param<
            expected,
            ( re_std::is_copy_constructible<T>::value &&
              re_std::is_copy_constructible<E>::value &&
              re_std::is_copy_assignable<T>::value    &&
              re_std::is_copy_assignable<E>::value )>::type _other
    )
    {
        if (m_has_value && _other.m_has_value)
        {
            m_storage.m_val = _other.m_storage.m_val;
        }
        else if (m_has_value)
        {
            internal::expected_reinit(m_storage.m_err,
                                      m_storage.m_val,
                                      _other.m_storage.m_err);
            m_has_value = false;
        }
        else if (_other.m_has_value)
        {
            internal::expected_reinit(m_storage.m_val,
                                      m_storage.m_err,
                                      _other.m_storage.m_val);
            m_has_value = true;
        }
        else
        {
            m_storage.m_err = _other.m_storage.m_err;
        }

        return *this;
    }

    /**
     * @brief Move-assigns _other's value or error: to its own where it holds
     *        the same of the two, and in its place where it holds the other.
     *
     * @note If making the new one throws, the old one is still there.
     *
     * @param[in] _other  the expected to move from.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    expected& operator=(
        typename internal::move_param<
            expected,
            ( re_std::is_move_constructible<T>::value &&
              re_std::is_move_constructible<E>::value &&
              re_std::is_move_assignable<T>::value    &&
              re_std::is_move_assignable<E>::value )>::type _other
    ) RE_STD_NOEXCEPT_IF(re_std::is_nothrow_move_constructible<T>::value &&
                         re_std::is_nothrow_move_constructible<E>::value &&
                         re_std::is_nothrow_move_assignable<T>::value    &&
                         re_std::is_nothrow_move_assignable<E>::value)
    {
        if (m_has_value && _other.m_has_value)
        {
            m_storage.m_val = static_cast<T&&>(_other.m_storage.m_val);
        }
        else if (m_has_value)
        {
            internal::expected_reinit(m_storage.m_err,
                                      m_storage.m_val,
                                      static_cast<E&&>(_other.m_storage.m_err));
            m_has_value = false;
        }
        else if (_other.m_has_value)
        {
            internal::expected_reinit(m_storage.m_val,
                                      m_storage.m_err,
                                      static_cast<T&&>(_other.m_storage.m_val));
            m_has_value = true;
        }
        else
        {
            m_storage.m_err = static_cast<E&&>(_other.m_storage.m_err);
        }

        return *this;
    }

    /**
     * @brief Assigns a value: to the one it holds, or in the place of the
     *        error.
     *
     * @note If making the new one throws, the old one is still there.
     *
     * @param[in] _v  the value, forwarded.
     * @return *this.
     */
    template<typename U = T,
             typename = typename re_std::enable_if<
                 ( (!re_std::is_same<typename re_std::decay<U>::type,
                                     expected>::value) &&
                   (!internal::is_unexpected<
                        typename re_std::decay<U>::type>::value) &&
                   (re_std::is_constructible<T, U>::value) &&
                   (re_std::is_assignable<T&, U>::value) )
             >::type>
    RE_STD_CONSTEXPR_CPP20
    expected& operator=(
        U&& _v
    )
    {
        if (m_has_value)
        {
            m_storage.m_val = static_cast<U&&>(_v);
        }
        else
        {
            internal::expected_reinit(m_storage.m_val,
                                      m_storage.m_err,
                                      static_cast<U&&>(_v));
            m_has_value = true;
        }

        return *this;
    }

    /**
     * @brief Assigns _u's error: to the one it holds, or in the value's place.
     *
     * @note If making the new one throws, the old one is still there.
     *
     * @param[in] _u  the unexpected.
     * @return *this.
     */
    template<typename G,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<E, G const&>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20
    expected& operator=(
        unexpected<G> const& _u
    )
    {
        if (!m_has_value)
        {
            m_storage.m_err = _u.error();
        }
        else
        {
            internal::expected_reinit(m_storage.m_err,
                                      m_storage.m_val,
                                      _u.error());
            m_has_value = false;
        }

        return *this;
    }

    /**
     * @brief Assigns _u's error, moved: to the one it holds, or in the value's
     *        place.
     *
     * @note If making the new one throws, the old one is still there.
     *
     * @param[in] _u  the unexpected.
     * @return *this.
     */
    template<typename G,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<E, G>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20
    expected& operator=(
        unexpected<G>&& _u
    )
    {
        if (!m_has_value)
        {
            m_storage.m_err = static_cast<G&&>(_u.error());
        }
        else
        {
            internal::expected_reinit(m_storage.m_err,
                                      m_storage.m_val,
                                      static_cast<G&&>(_u.error()));
            m_has_value = false;
        }

        return *this;
    }

    // =================================================================
    // EMPLACE
    // =================================================================

    /**
     * @brief Destroys what it holds and builds a T in place from _args.
     *
     * @note If making the new one throws, the old one is still there.
     *
     * @param[in] _args  T's constructor's arguments, forwarded.
     * @return a reference to the new value.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    T& emplace(
        Args&&... _args
    )
    {
        // over a value as over an error: the old one stands until the new does
        if (m_has_value)
        {
            internal::expected_reinit(m_storage.m_val,
                                      m_storage.m_val,
                                      static_cast<Args&&>(_args)...);
        }
        else
        {
            internal::expected_reinit(m_storage.m_val,
                                      m_storage.m_err,
                                      static_cast<Args&&>(_args)...);
            m_has_value = true;
        }

        return m_storage.m_val;
    }

    /**
     * @brief Destroys what it holds and builds a T in place from an initializer
     *        list and _args.
     *
     * @note If making the new one throws, the old one is still there.
     *
     * @param[in] _il    the initializer list.
     * @param[in] _args  the rest, forwarded.
     * @return a reference to the new value.
     */
    template<typename U,
             typename... Args>
    RE_STD_CONSTEXPR_CPP20
    T& emplace(
        std::initializer_list<U> _il,
        Args&&...                _args
    )
    {
        // over a value as over an error: the old one stands until the new does
        if (m_has_value)
        {
            internal::expected_reinit(m_storage.m_val,
                                      m_storage.m_val,
                                      _il,
                                      static_cast<Args&&>(_args)...);
        }
        else
        {
            internal::expected_reinit(m_storage.m_val,
                                      m_storage.m_err,
                                      _il,
                                      static_cast<Args&&>(_args)...);
            m_has_value = true;
        }

        return m_storage.m_val;
    }

    // =================================================================
    // SWAP
    // =================================================================

    /**
     * @brief Exchanges the states of this expected and _other: two values or
     *        two errors by swap, a value and an error by moves.
     *
     * @note In the mixed case one of the moves must not throw, as std requires:
     *       if the other does, neither is broken.
     *
     * @param[in,out] _other  the expected to exchange with.
     */
    RE_STD_CONSTEXPR_CPP20
    void swap(
        expected& _other
    )
    {
        if (m_has_value && _other.m_has_value)
        {
            internal::swap_values(m_storage.m_val,
                                  _other.m_storage.m_val);
        }
        else if (!m_has_value && !_other.m_has_value)
        {
            internal::swap_values(m_storage.m_err,
                                  _other.m_storage.m_err);
        }
        else if (m_has_value)
        {
            // the one whose move cannot throw goes last
            E error(static_cast<E&&>(_other.m_storage.m_err));

            internal::expected_reinit(_other.m_storage.m_val,
                                      _other.m_storage.m_err,
                                      static_cast<T&&>(m_storage.m_val));
            _other.m_has_value = true;
            internal::expected_reinit(m_storage.m_err,
                                      m_storage.m_val,
                                      static_cast<E&&>(error));
            m_has_value = false;
        }
        else  // !m_has_value && _other.m_has_value
        {
            _other.swap(*this);
        }

        return;
    }

    // =================================================================
    // OBSERVERS
    // =================================================================

    /**
     * @brief Returns a pointer to the value.
     *
     * @note    Unchecked: value() is the checked way.
     *
     * @pre has_value().
     * @return the pointer.
     */
    RE_STD_CONSTEXPR_CPP20
    T* operator->() RE_STD_NOEXCEPT
    {
        return &m_storage.m_val;
    }

    /**
     * @brief Returns a pointer to the value of a const expected.
     *
     * @note    Unchecked: value() is the checked way.
     *
     * @pre has_value().
     * @return the pointer.
     */
    RE_STD_CONSTEXPR
    T const* operator->() const RE_STD_NOEXCEPT
    {
        return &m_storage.m_val;
    }

    /**
     * @brief Returns the value.
     *
     * @note    Unchecked: value() is the checked way.
     *
     * @pre has_value().
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP20
    T& operator*() & RE_STD_NOEXCEPT
    {
        return m_storage.m_val;
    }

    /**
     * @brief Returns the value of a const expected.
     *
     * @note    Unchecked: value() is the checked way.
     *
     * @pre has_value().
     * @return a const reference to it.
     */
    RE_STD_CONSTEXPR
    T const& operator*() const & RE_STD_NOEXCEPT
    {
        return m_storage.m_val;
    }

    /**
     * @brief Returns the value to move out of an rvalue expected.
     *
     * @note    Unchecked: value() is the checked way.
     *
     * @pre has_value().
     * @return an rvalue reference to it.
     */
    RE_STD_CONSTEXPR_CPP20
    T&& operator*() && RE_STD_NOEXCEPT
    {
        return static_cast<T&&>(m_storage.m_val);
    }

    /**
     * @brief Returns the value of a const rvalue expected.
     *
     * @note    Unchecked: value() is the checked way.
     *
     * @pre has_value().
     * @return a const rvalue reference to it.
     */
    RE_STD_CONSTEXPR
    T const&& operator*() const && RE_STD_NOEXCEPT
    {
        return static_cast<T const&&>(m_storage.m_val);
    }

    /**
     * @brief Tests whether it holds a value.
     *
     * @return has_value().
     */
    RE_STD_CONSTEXPR explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_has_value;
    }

    /**
     * @brief Tests whether it holds a value, not an error.
     *
     * @return true when it does.
     */
    RE_STD_CONSTEXPR
    bool has_value() const RE_STD_NOEXCEPT
    {
        return m_has_value;
    }

    /**
     * @brief Returns the value, checked.
     *
     * @warning With exceptions off, value() without a value is undefined, as
     *          with libstdc++'s -fno-exceptions.
     *
     * @return a reference to it; throws bad_expected_access<E> with the error
     *         when there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    T& value() &
    {
        if (!m_has_value)
        {
            m_throw_bad_access();
        }

        return m_storage.m_val;
    }

    /**
     * @brief Returns the value of a const expected, checked.
     *
     * @warning With exceptions off, value() without a value is undefined, as
     *          with libstdc++'s -fno-exceptions.
     *
     * @return a const reference to it; throws bad_expected_access<E> with the
     *         error when there is none.
     */
    RE_STD_CONSTEXPR_CPP14
    T const& value() const &
    {
        if (!m_has_value)
        {
            m_throw_bad_access();
        }

        return m_storage.m_val;
    }

    /**
     * @brief Returns the value to move out of an rvalue expected, checked.
     *
     * @warning With exceptions off, value() without a value is undefined, as
     *          with libstdc++'s -fno-exceptions.
     *
     * @return an rvalue reference to it; throws bad_expected_access<E> with the
     *         error when there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    T&& value() &&
    {
        if (!m_has_value)
        {
            m_throw_bad_access();
        }

        return static_cast<T&&>(m_storage.m_val);
    }

    /**
     * @brief Returns the value of a const rvalue expected, checked.
     *
     * @warning With exceptions off, value() without a value is undefined, as
     *          with libstdc++'s -fno-exceptions.
     *
     * @return a const rvalue reference to it; throws bad_expected_access<E>
     *         with the error when there is none.
     */
    RE_STD_CONSTEXPR_CPP14
    T const&& value() const &&
    {
        if (!m_has_value)
        {
            m_throw_bad_access();
        }

        return static_cast<T const&&>(m_storage.m_val);
    }

    /**
     * @brief Returns the error.
     *
     * @pre !has_value().
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP20
    E& error() & RE_STD_NOEXCEPT
    {
        return m_storage.m_err;
    }

    /**
     * @brief Returns the error of a const expected.
     *
     * @pre !has_value().
     * @return a const reference to it.
     */
    RE_STD_CONSTEXPR
    E const& error() const & RE_STD_NOEXCEPT
    {
        return m_storage.m_err;
    }

    /**
     * @brief Returns the error to move out of an rvalue expected.
     *
     * @pre !has_value().
     * @return an rvalue reference to it.
     */
    RE_STD_CONSTEXPR_CPP20
    E&& error() && RE_STD_NOEXCEPT
    {
        return static_cast<E&&>(m_storage.m_err);
    }

    /**
     * @brief Returns the error of a const rvalue expected.
     *
     * @pre !has_value().
     * @return a const rvalue reference to it.
     */
    RE_STD_CONSTEXPR
    E const&& error() const && RE_STD_NOEXCEPT
    {
        return static_cast<E const&&>(m_storage.m_err);
    }

    /**
     * @brief Returns the value, or a T made from _default when it holds an
     *        error.
     *
     * @param[in] _default  the fallback, forwarded.
     * @return a copy of the value, or T(_default).
     */
    template<typename U>
    RE_STD_CONSTEXPR
    T value_or(
        U&& _default
    ) const &
    {
        return m_has_value
            ? m_storage.m_val
            : static_cast<T>(static_cast<U&&>(_default));
    }

    /**
     * @brief Returns the value moved out of an rvalue expected, or a T made
     *        from _default.
     *
     * @param[in] _default  the fallback, forwarded.
     * @return the value, moved, or T(_default).
     */
    template<typename U>
    RE_STD_CONSTEXPR_CPP20
    T value_or(
        U&& _default
    ) &&
    {
        return m_has_value
            ? static_cast<T&&>(m_storage.m_val)
            : static_cast<T>(static_cast<U&&>(_default));
    }

    /**
     * @brief Returns the error, or _default when there is none.
     *
     * @param[in] _default  what to return with a value.
     * @return an E.
     */
    template<typename G>
    RE_STD_CONSTEXPR
    E error_or(
        G&& _default
    ) const &
    {
        return m_has_value
            ? static_cast<E>(static_cast<G&&>(_default))
            : m_storage.m_err;
    }

    /**
     * @brief Returns the error, moved, or _default when there is none.
     *
     * @param[in] _default  what to return with a value.
     * @return an E.
     */
    template<typename G>
    RE_STD_CONSTEXPR_CPP20
    E error_or(
        G&& _default
    ) &&
    {
        return m_has_value
            ? static_cast<E>(static_cast<G&&>(_default))
            : static_cast<E&&>(m_storage.m_err);
    }

    // =================================================================
    // MONADIC OPERATIONS
    // =================================================================

    /**
     * @brief With a value, calls _f on it and returns what _f returns, an
     *        expected with the same E; with an error, returns that type holding
     *        the error.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the expected _f returns, or one holding the error.
     */
    template<typename F>
    RE_STD_CONSTEXPR_CPP20
    auto and_then(
        F&& _f
    ) & -> decltype(static_cast<F&&>(_f)(std::declval<T&>()))
    {
        typedef decltype(static_cast<F&&>(_f)(std::declval<T&>())) _ret_t;

        return m_has_value
            ? static_cast<F&&>(_f)(m_storage.m_val)
            : _ret_t(unexpect, m_storage.m_err);
    }

    /**
     * @brief and_then for a const lvalue expected.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the expected _f returns, or one holding the error.
     */
    template<typename F>
    RE_STD_CONSTEXPR
    auto and_then(
        F&& _f
    ) const & -> decltype(static_cast<F&&>(_f)(std::declval<T const&>()))
    {
        typedef decltype(static_cast<F&&>(_f)(std::declval<T const&>())) _ret_t;

        return m_has_value
            ? static_cast<F&&>(_f)(m_storage.m_val)
            : _ret_t(unexpect, m_storage.m_err);
    }

    /**
     * @brief and_then for a rvalue expected.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the expected _f returns, or one holding the error.
     */
    template<typename F>
    RE_STD_CONSTEXPR_CPP20
    auto and_then(
        F&& _f
    ) && -> decltype(static_cast<F&&>(_f)(std::declval<T>()))
    {
        typedef decltype(static_cast<F&&>(_f)(std::declval<T>())) _ret_t;

        return m_has_value
            ? static_cast<F&&>(_f)(static_cast<T&&>(m_storage.m_val))
            : _ret_t(unexpect, static_cast<E&&>(m_storage.m_err));
    }

    /**
     * @brief With an error, calls _f on it and returns what _f returns, an
     *        expected with the same T; with a value, returns that type holding
     *        the value.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the expected _f returns, or one holding the value.
     */
    template<typename F>
    RE_STD_CONSTEXPR_CPP20
    auto or_else(
        F&& _f
    ) & -> decltype(static_cast<F&&>(_f)(std::declval<E&>()))
    {
        typedef decltype(static_cast<F&&>(_f)(std::declval<E&>())) _ret_t;

        return m_has_value
            ? _ret_t(in_place, m_storage.m_val)
            : static_cast<F&&>(_f)(m_storage.m_err);
    }

    /**
     * @brief or_else for a const lvalue expected.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the expected _f returns, or one holding the value.
     */
    template<typename F>
    RE_STD_CONSTEXPR
    auto or_else(
        F&& _f
    ) const & -> decltype(static_cast<F&&>(_f)(std::declval<E const&>()))
    {
        typedef decltype(static_cast<F&&>(_f)(std::declval<E const&>())) _ret_t;

        return m_has_value
            ? _ret_t(in_place, m_storage.m_val)
            : static_cast<F&&>(_f)(m_storage.m_err);
    }

    /**
     * @brief or_else for a rvalue expected.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the expected _f returns, or one holding the value.
     */
    template<typename F>
    RE_STD_CONSTEXPR_CPP20
    auto or_else(
        F&& _f
    ) && -> decltype(static_cast<F&&>(_f)(std::declval<E>()))
    {
        typedef decltype(static_cast<F&&>(_f)(std::declval<E>())) _ret_t;

        return m_has_value
            ? _ret_t(in_place, static_cast<T&&>(m_storage.m_val))
            : static_cast<F&&>(_f)(static_cast<E&&>(m_storage.m_err));
    }

    /**
     * @brief With a value, returns expected<U, E> holding _f(value), U being
     *        its decayed type; with an error, returns expected<U, E> holding
     *        the error.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the new expected.
     */
    template<typename F>
    RE_STD_CONSTEXPR_CPP20
    auto transform(
        F&& _f
    ) & -> expected<typename re_std::remove_cv<
                        decltype(static_cast<F&&>(_f)(std::declval<T&>()))
                    >::type, E>
    {
        typedef expected<typename re_std::remove_cv<
                            decltype(static_cast<F&&>(_f)(std::declval<T&>()))
                        >::type, E> ret_t;

        return m_has_value
            ? ret_t(in_place, static_cast<F&&>(_f)(m_storage.m_val))
            : ret_t(unexpect, m_storage.m_err);
    }

    /**
     * @brief transform for an rvalue expected: the value goes to _f moved.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the new expected.
     */
    template<typename F>
    RE_STD_CONSTEXPR
    auto transform(
        F&& _f
    ) const & -> expected<typename re_std::remove_cv<
                              decltype(static_cast<F&&>(_f)(std::declval<T const&>()))
                          >::type, E>
    {
        typedef expected<typename re_std::remove_cv<
                            decltype(static_cast<F&&>(_f)(std::declval<T const&>()))
                        >::type, E> ret_t;

        return m_has_value
            ? ret_t(in_place, static_cast<F&&>(_f)(m_storage.m_val))
            : ret_t(unexpect, m_storage.m_err);
    }

    /**
     * @brief With an error, returns expected<T, G> holding _f(error), G being
     *        its decayed type; with a value, returns expected<T, G> holding the
     *        value.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the new expected.
     */
    template<typename F>
    RE_STD_CONSTEXPR_CPP20
    auto transform_error(
        F&& _f
    ) & -> expected<T, typename re_std::remove_cv<
                            decltype(static_cast<F&&>(_f)(std::declval<E&>()))
                        >::type>
    {
        typedef expected<T, typename re_std::remove_cv<
                            decltype(static_cast<F&&>(_f)(std::declval<E&>()))
                        >::type> ret_t;

        return m_has_value
            ? ret_t(in_place, m_storage.m_val)
            : ret_t(unexpect, static_cast<F&&>(_f)(m_storage.m_err));
    }

    /**
     * @brief transform_error for an rvalue expected: the error goes to _f
     *        moved.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the new expected.
     */
    template<typename F>
    RE_STD_CONSTEXPR
    auto transform_error(
        F&& _f
    ) const & -> expected<T, typename re_std::remove_cv<
                              decltype(static_cast<F&&>(_f)(std::declval<E const&>()))
                          >::type>
    {
        typedef expected<T, typename re_std::remove_cv<
                            decltype(static_cast<F&&>(_f)(std::declval<E const&>()))
                        >::type> ret_t;

        return m_has_value
            ? ret_t(in_place, m_storage.m_val)
            : ret_t(unexpect, static_cast<F&&>(_f)(m_storage.m_err));
    }

private:

    // =================================================================
    // STORAGE
    // =================================================================

    // storage_type
    //   union: the value or the error, whichever m_has_val says is live.
    union storage_type
    {
        T m_val;
        E m_err;

        /**
         * @brief Makes the union with no member alive: the expected's
         *        constructor builds the right one at once.
         */
        storage_type()
        {}

        /**
         * @brief Destroys nothing: declared because T or E may have a
         *        non-trivial destructor; the expected destroys the member alive
         *        first.
         */
        ~storage_type()
        {}
    };

    storage_type m_storage;
    bool         m_has_value;

    // =================================================================
    // INTERNAL HELPERS
    // =================================================================

    /**
     * @brief Destroys the member alive, value or error: for the destructor, the
     *        assignments and emplace.
     */
    RE_STD_CONSTEXPR_CPP20
    void m_destroy() RE_STD_NOEXCEPT
    {
        if (m_has_value)
        {
            m_storage.m_val.~T();
        }
        else
        {
            m_storage.m_err.~E();
        }

        return;
    }

    /**
     * @brief Throws bad_expected_access<E> with a copy of the error: apart, so
     *        the constexpr value() bodies hold no throw.
     *
     * @warning With exceptions off it does nothing, and value() goes on to
     *          undefined behaviour.
     */
    void m_throw_bad_access() const
    {
#if RE_STD_HAS_EXCEPTIONS
        throw bad_expected_access<E>(m_storage.m_err);
#else
        // exceptions disabled: undefined behaviour on value() with
        // no value. Matches libstdc++ -fno-exceptions.
        // Touch the storage to silence unused warnings.
        (void)m_storage.m_err;
#endif

        return;
    }
};


//==============================================================================
// 2.  EXPECTED<void, E>
//==============================================================================
// Partial specialisation for the no-value-payload case. There is no
// m_val; the union becomes a single-member union of just E.

// expected<void, E>
//   class: holds either nothing, for success, or an error of type E.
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

    // rebind
    //   struct: names this expected with another value type.
    template<typename U>
    struct rebind
    {
        // type
        //   type: expected<U, E>.
        typedef expected<U, E> type;
    };

    // =================================================================
    // CTORS
    // =================================================================

    /**
     * @brief Makes an expected<void, E> in the success state.
     */
    RE_STD_CONSTEXPR
    expected()
        : m_storage(),
          m_has_value(true)
    {}

    /**
     * @brief Copies _other: success, or its error.
     *
     * @param[in] _other  the expected to copy.
     */
    RE_STD_CONSTEXPR_CPP20
    expected(
        typename internal::copy_param<
            expected,
            re_std::is_copy_constructible<E>::value>::type _other
    )
        : m_storage(),
          m_has_value(_other.m_has_value)
    {
        if (!_other.m_has_value)
        {
            new (static_cast<void*>(&m_storage.m_err)) E(_other.m_storage.m_err);
        }
    }

    /**
     * @brief Moves from _other: success, or its error.
     *
     * @param[in] _other  the expected to move from.
     */
    RE_STD_CONSTEXPR_CPP20
    expected(
        expected&& _other
    ) RE_STD_NOEXCEPT_IF(re_std::is_nothrow_move_constructible<E>::value)
        : m_storage(),
          m_has_value(_other.m_has_value)
    {
        if (!_other.m_has_value)
        {
            new (static_cast<void*>(&m_storage.m_err))
                E(static_cast<E&&>(_other.m_storage.m_err));
        }
    }

    /**
     * @brief Makes an expected<void, E> holding an error copied from _u's.
     *
     * @param[in] _u  the unexpected.
     */
    template<typename G,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<E, G const&>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20
    expected(
        unexpected<G> const& _u
    )
        : m_storage(),
          m_has_value(false)
    {
        new (static_cast<void*>(&m_storage.m_err)) E(_u.error());
    }

    /**
     * @brief Makes an expected<void, E> holding an error moved from _u's.
     *
     * @param[in] _u  the unexpected.
     */
    template<typename G,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<E, G>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20
    expected(
        unexpected<G>&& _u
    )
        : m_storage(),
          m_has_value(false)
    {
        new (static_cast<void*>(&m_storage.m_err))
            E(static_cast<G&&>(_u.error()));
    }

    /**
     * @brief Makes an expected<void, E> in the success state: in_place takes no
     *        arguments for void.
     */
    RE_STD_CONSTEXPR explicit
    expected(
        in_place_t
    )
        : m_storage(),
          m_has_value(true)
    {}

    /**
     * @brief Makes an expected<void, E> holding an E built in place from _args.
     *
     * @param[in] _args  E's constructor's arguments, forwarded.
     */
    template<typename... Args,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<E, Args...>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20 explicit
    expected(
        unexpect_t,
        Args&&... _args
    )
        : m_storage(),
          m_has_value(false)
    {
        new (static_cast<void*>(&m_storage.m_err))
            E(static_cast<Args&&>(_args)...);
    }

    /**
     * @brief Makes an expected<void, E> holding an E built in place from an
     *        initializer list and _args.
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
    expected(
        unexpect_t,
        std::initializer_list<U> _il,
        Args&&...                _args
    )
        : m_storage(),
          m_has_value(false)
    {
        new (static_cast<void*>(&m_storage.m_err))
            E(_il, static_cast<Args&&>(_args)...);
    }

    // =================================================================
    // DESTRUCTOR
    // =================================================================

    /**
     * @brief Destroys the error, if it holds one.
     */
    RE_STD_CONSTEXPR_CPP20
    ~expected()
    {
        m_destroy();
    }

    // =================================================================
    // ASSIGNMENT
    // =================================================================

    /**
     * @brief Copy-assigns: drops any error, then copies _other's state.
     *
     * @note If making the new one throws, the old one is still there.
     *
     * @param[in] _other  the expected to copy.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    expected& operator=(
        typename internal::copy_param<
            expected,
            ( re_std::is_copy_constructible<E>::value &&
              re_std::is_copy_assignable<E>::value )>::type _other
    )
    {
        if (_other.m_has_value)
        {
            m_destroy();
            m_has_value = true;
        }
        else if (m_has_value)
        {
            ::new (static_cast<void*>(re_std::addressof(m_storage.m_err)))
                E(_other.m_storage.m_err);
            m_has_value = false;
        }
        else
        {
            m_storage.m_err = _other.m_storage.m_err;
        }

        return *this;
    }

    /**
     * @brief Move-assigns: drops any error, then moves _other's state.
     *
     * @note If making the new one throws, the old one is still there.
     *
     * @param[in] _other  the expected to move from.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    expected& operator=(
        typename internal::move_param<
            expected,
            ( re_std::is_move_constructible<E>::value &&
              re_std::is_move_assignable<E>::value )>::type _other
    ) RE_STD_NOEXCEPT_IF(re_std::is_nothrow_move_constructible<E>::value &&
                         re_std::is_nothrow_move_assignable<E>::value)
    {
        if (_other.m_has_value)
        {
            m_destroy();
            m_has_value = true;
        }
        else if (m_has_value)
        {
            ::new (static_cast<void*>(re_std::addressof(m_storage.m_err)))
                E(static_cast<E&&>(_other.m_storage.m_err));
            m_has_value = false;
        }
        else
        {
            m_storage.m_err = static_cast<E&&>(_other.m_storage.m_err);
        }

        return *this;
    }

    /**
     * @brief Assigns an error copied from _u's.
     *
     * @note If making the new one throws, the old one is still there.
     *
     * @param[in] _u  the unexpected.
     * @return *this.
     */
    template<typename G,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<E, G const&>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20
    expected& operator=(
        unexpected<G> const& _u
    )
    {
        if (m_has_value)
        {
            ::new (static_cast<void*>(re_std::addressof(m_storage.m_err)))
                E(_u.error());
            m_has_value = false;
        }
        else
        {
            m_storage.m_err = _u.error();
        }

        return *this;
    }

    /**
     * @brief Assigns an error moved from _u's.
     *
     * @note If making the new one throws, the old one is still there.
     *
     * @param[in] _u  the unexpected.
     * @return *this.
     */
    template<typename G,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<E, G>::value
             >::type>
    RE_STD_CONSTEXPR_CPP20
    expected& operator=(
        unexpected<G>&& _u
    )
    {
        if (m_has_value)
        {
            ::new (static_cast<void*>(re_std::addressof(m_storage.m_err)))
                E(static_cast<G&&>(_u.error()));
            m_has_value = false;
        }
        else
        {
            m_storage.m_err = static_cast<G&&>(_u.error());
        }

        return *this;
    }

    // =================================================================
    // EMPLACE
    // =================================================================

    /**
     * @brief Returns to the success state, dropping any error.
     */
    RE_STD_CONSTEXPR_CPP20
    void emplace() RE_STD_NOEXCEPT
    {
        m_destroy();
        m_has_value = true;

        return;
    }

    // =================================================================
    // SWAP
    // =================================================================

    /**
     * @brief Exchanges the states of two expected<void, E>: two errors by swap,
     *        an error and a success by a move.
     *
     * @param[in,out] _other  the expected to exchange with.
     */
    RE_STD_CONSTEXPR_CPP20
    void swap(
        expected& _other
    )
    {
        if (m_has_value && _other.m_has_value)
        {
            // both success — nothing to swap.
        }
        else if (!m_has_value && !_other.m_has_value)
        {
            internal::swap_values(m_storage.m_err,
                                  _other.m_storage.m_err);
        }
        else if (m_has_value)  // && !_other.m_has_value
        {
            new (static_cast<void*>(&m_storage.m_err))
                E(static_cast<E&&>(_other.m_storage.m_err));
            _other.m_storage.m_err.~E();
            m_has_value = false;
            _other.m_has_value = true;
        }
        else
        {
            _other.swap(*this);
        }

        return;
    }

    // =================================================================
    // OBSERVERS
    // =================================================================

    /**
     * @brief Tests whether it is in the success state.
     *
     * @return has_value().
     */
    RE_STD_CONSTEXPR explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_has_value;
    }

    /**
     * @brief Tests whether it is in the success state, not an error.
     *
     * @return true when it is.
     */
    RE_STD_CONSTEXPR
    bool has_value() const RE_STD_NOEXCEPT
    {
        return m_has_value;
    }

    /**
     * @brief Does nothing: there is no value; it is there so generic code can
     *        write *e.
     *
     * @pre has_value(); it is not checked.
     */
    RE_STD_CONSTEXPR_CPP14
    void operator*() const RE_STD_NOEXCEPT
    {
        return;
    }

    /**
     * @brief Checks for success: throws bad_expected_access<E> with the error
     *        when there is none.
     *
     * @warning With exceptions off it does not stop.
     */
    RE_STD_CONSTEXPR_CPP20
    void value() const &
    {
        if (!m_has_value)
        {
            m_throw_bad_access();
        }

        return;
    }

    /**
     * @brief Checks for success on an rvalue expected, throwing
     *        bad_expected_access<E> with the error moved.
     *
     * @warning With exceptions off it does not stop.
     */
    RE_STD_CONSTEXPR_CPP20
    void value() &&
    {
        if (!m_has_value)
        {
            m_throw_bad_access();
        }

        return;
    }

    /**
     * @brief Returns the error.
     *
     * @pre !has_value().
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP20
    E& error() & RE_STD_NOEXCEPT
    {
        return m_storage.m_err;
    }

    /**
     * @brief Returns the error of a const expected.
     *
     * @pre !has_value().
     * @return a const reference to it.
     */
    RE_STD_CONSTEXPR
    E const& error() const & RE_STD_NOEXCEPT
    {
        return m_storage.m_err;
    }

    /**
     * @brief Returns the error to move out of an rvalue expected.
     *
     * @pre !has_value().
     * @return an rvalue reference to it.
     */
    RE_STD_CONSTEXPR_CPP20
    E&& error() && RE_STD_NOEXCEPT
    {
        return static_cast<E&&>(m_storage.m_err);
    }

    /**
     * @brief Returns the error of a const rvalue expected.
     *
     * @pre !has_value().
     * @return a const rvalue reference to it.
     */
    RE_STD_CONSTEXPR
    E const&& error() const && RE_STD_NOEXCEPT
    {
        return static_cast<E const&&>(m_storage.m_err);
    }

    // =================================================================
    // MONADIC OPERATIONS  (void specialisation)
    // =================================================================

    /**
     * @brief Returns the error, or _default when there is none.
     *
     * @param[in] _default  what to return with a value.
     * @return an E.
     */
    template<typename G>
    RE_STD_CONSTEXPR
    E error_or(
        G&& _default
    ) const &
    {
        return m_has_value
            ? static_cast<E>(static_cast<G&&>(_default))
            : m_storage.m_err;
    }

    /**
     * @brief Returns the error, moved, or _default when there is none.
     *
     * @param[in] _default  what to return with a value.
     * @return an E.
     */
    template<typename G>
    RE_STD_CONSTEXPR_CPP20
    E error_or(
        G&& _default
    ) &&
    {
        return m_has_value
            ? static_cast<E>(static_cast<G&&>(_default))
            : static_cast<E&&>(m_storage.m_err);
    }

    /**
     * @brief In the success state, calls _f with no arguments and returns what
     *        it returns, an expected with the same E; with an error, returns
     *        that type holding it.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the expected _f returns, or one holding the error.
     */
    template<typename F>
    RE_STD_CONSTEXPR_CPP20
    auto and_then(
        F&& _f
    ) & -> decltype(static_cast<F&&>(_f)())
    {
        typedef decltype(static_cast<F&&>(_f)()) _ret_t;

        return m_has_value
            ? static_cast<F&&>(_f)()
            : _ret_t(unexpect, m_storage.m_err);
    }

    /**
     * @brief and_then for an rvalue expected<void, E>.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the expected _f returns, or one holding the error.
     */
    template<typename F>
    RE_STD_CONSTEXPR
    auto and_then(
        F&& _f
    ) const & -> decltype(static_cast<F&&>(_f)())
    {
        typedef decltype(static_cast<F&&>(_f)()) _ret_t;

        return m_has_value
            ? static_cast<F&&>(_f)()
            : _ret_t(unexpect, m_storage.m_err);
    }

    /**
     * @brief With an error, calls _f on it and returns what it returns, an
     *        expected<void, ...>; in the success state, returns that type in
     *        success.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the expected _f returns, or one in success.
     */
    template<typename F>
    RE_STD_CONSTEXPR_CPP20
    auto or_else(
        F&& _f
    ) & -> decltype(static_cast<F&&>(_f)(std::declval<E&>()))
    {
        typedef decltype(static_cast<F&&>(_f)(std::declval<E&>())) _ret_t;

        return m_has_value
            ? _ret_t()
            : static_cast<F&&>(_f)(m_storage.m_err);
    }

    /**
     * @brief or_else for an rvalue expected<void, E>: the error goes to _f
     *        moved.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the expected _f returns, or one in success.
     */
    template<typename F>
    RE_STD_CONSTEXPR
    auto or_else(
        F&& _f
    ) const & -> decltype(static_cast<F&&>(_f)(std::declval<E const&>()))
    {
        typedef decltype(static_cast<F&&>(_f)(std::declval<E const&>())) _ret_t;

        return m_has_value
            ? _ret_t()
            : static_cast<F&&>(_f)(m_storage.m_err);
    }

    /**
     * @brief In the success state, returns expected<U, E> holding _f(), U being
     *        its decayed type; with an error, holding the error.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the new expected.
     */
    template<typename F>
    RE_STD_CONSTEXPR_CPP20
    auto transform(
        F&& _f
    ) & -> expected<typename re_std::remove_cv<
                        decltype(static_cast<F&&>(_f)())
                    >::type, E>
    {
        typedef expected<typename re_std::remove_cv<
                            decltype(static_cast<F&&>(_f)())
                        >::type, E> ret_t;

        return m_has_value
            ? ret_t(in_place, static_cast<F&&>(_f)())
            : ret_t(unexpect, m_storage.m_err);
    }

    /**
     * @brief With an error, returns expected<void, G> holding _f(error); in the
     *        success state, returns it in success.
     *
     * @param[in] _f  the callable, forwarded.
     * @return the new expected.
     */
    template<typename F>
    RE_STD_CONSTEXPR_CPP20
    auto transform_error(
        F&& _f
    ) & -> expected<void, typename re_std::remove_cv<
                              decltype(static_cast<F&&>(_f)(std::declval<E&>()))
                          >::type>
    {
        typedef expected<void, typename re_std::remove_cv<
                                  decltype(static_cast<F&&>(_f)(std::declval<E&>()))
                              >::type> ret_t;

        return m_has_value
            ? ret_t()
            : ret_t(unexpect, static_cast<F&&>(_f)(m_storage.m_err));
    }

private:

    // storage_type
    //   union: the error, or nothing while the expected holds success.
    union storage_type
    {
        char m_dummy;
        E    m_err;

        /**
         * @brief Makes the union with no member alive.
         */
        storage_type()
            : m_dummy()
        {}

        /**
         * @brief Destroys nothing; the expected destroys the error first, if
         *        there is one.
         */
        ~storage_type()
        {}
    };

    storage_type m_storage;
    bool         m_has_value;

    /**
     * @brief Destroys the error, if there is one.
     */
    RE_STD_CONSTEXPR_CPP20
    void m_destroy() RE_STD_NOEXCEPT
    {
        if (!m_has_value)
        {
            m_storage.m_err.~E();
        }

        return;
    }

    /**
     * @brief Throws bad_expected_access<E> with a copy of the error.
     *
     * @warning With exceptions off it does nothing.
     */
    void m_throw_bad_access() const
    {
#if RE_STD_HAS_EXCEPTIONS
        throw bad_expected_access<E>(m_storage.m_err);
#else
        (void)m_storage.m_err;
#endif

        return;
    }
};


}  // re_std


#else  // C++98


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


//==============================================================================
// 3.  THE C++98 TIER
//==============================================================================
// Below C++11 expected is the class below: the same names and the same
// states, with everything taken and handed back by copy, as C++98 can only
// copy. What has no C++98 spelling is absent rather than imitated: the
// move and forwarding members, in_place construction (variadic), the
// monadic operations (their result types need decltype), and operator bool,
// which only `explicit` makes safe -- has_value() is the test. As in the
// C++11 tier, an assignment that changes which member is held destroys the
// old member before copying in the new one, so it is exception-safe only
// where that copy cannot throw.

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


#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_EXPECTED_HPP
