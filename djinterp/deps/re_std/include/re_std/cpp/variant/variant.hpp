/*******************************************************************************
* re_std [variant]                                                   variant.hpp
*
* variant class header:
*   re_std's back-port of std::variant<Ts...> — type-safe sum type
* (discriminated union). C++17 in std; re_std targets C++11+.
*
*   STORAGE MODEL:
*   Recursive-union storage (same pattern as libc++ and Microsoft
* STL). Each instantiation holds a head element and a recursive
* tail-union of the remaining types. Access via internal::storage_at<I>,
* a recursive trait that walks the head/tail chain.
*
*   LIFETIME MANAGEMENT:
*   The union has user-provided ctor/dtor with empty bodies — the
* surrounding variant manages active-alternative lifetime via
* placement-new and explicit destructor calls. Same approach used
* by expected<T,E>.
*
*   VALUELESS-BY-EXCEPTION:
*   If an alternative's assignment throws and the variant cannot
* recover (no fallback construction succeeds), m_index becomes
* variant_npos. Subsequent get<I>/get<T>/visit throw bad_variant_access.
* This is rare in practice (requires throwing move ctors), but the
* state must be representable per the standard.
*
*   WHICH ALTERNATIVE A VALUE MAKES:
*   As std has it since C++20 (P0608): the one overload resolution would call,
* among those that take the value without narrowing. variant<bool, string> of
* "abc" holds the string.
*
*   ELSEWHERE:
*   visit<R> and visit of several variants are variant_visit.hpp's, <=> is
* variant_three_way.hpp's and hash<variant> variant_hash.hpp's.
*
*   NOT IMPLEMENTED:
*   - Reference alternatives — deferred (rebinding semantics)
*   - Allocator-aware ctors — niche, skipped
*   - Conditional triviality — always emits user-defined SMFs
*     (correctness over optimisation, documented)
*   - constexpr — not constexpr at this phase (back-port simplification)
*
* HOW TO USE
* ----------
*   Include this header for re_std::variant, re_std::T and re_std::swap, part of
* re_std's <variant>; it needs C++11 or later.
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
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/variant/variant.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  INTERNAL HELPERS
    ----------------
1.  VARIANT<Types...>
    -----------------
*/

#ifndef RE_STD_VARIANT_HPP
#define RE_STD_VARIANT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>           // size_t
#include <initializer_list>  // initializer_list
#include <new>               // placement new
#include <utility>           // std::declval, std::move/forward equivalents

#include "./bad_variant_access.hpp"  // bad_variant_access
#include "./variant_npos.hpp"        // variant_npos

#include "../optional/in_place.hpp"                          // in_place
#include "../utility/in_place_type.hpp"                      // in_place_type_t
#include "../utility/in_place_index.hpp"                     // in_place_index_t
#include "../utility/declval.hpp"                            // declval
#include "../utility/special_member_param.hpp"  // copy_param, move_param
#include "../type_traits/type_traits.hpp"  // void_t, the traits
#include "../type_traits/enable_if.hpp"                      // enable_if
#include "../type_traits/is_same.hpp"                        // is_same
#include "../type_traits/is_constructible.hpp"               // is_constructible
#include "../type_traits/is_nothrow_move_constructible.hpp"
#include "../type_traits/decay.hpp"                          // decay, U
#include "../utility/swap.hpp"  // internal::swap_values


namespace re_std
{


//==============================================================================
// 0.  INTERNAL HELPERS
//==============================================================================

namespace internal
{

    // ------------------------------------------------------------------
    // variant_storage<Types...> — recursive union of alternatives.
    // ------------------------------------------------------------------

    template<typename... Ts>
    union variant_storage;

    // variant_storage<>
    //   union: the empty storage, ending the recursion.
    template<>
    union variant_storage<>
    {
        /**
         * @brief Makes the empty storage that ends the recursion; nothing to
         *        do.
         */
        variant_storage()
        {}

        /**
         * @brief Destroys the empty storage; nothing to do.
         */
        ~variant_storage()
        {}
    };

    // variant_storage<Head, Tail...>
    //   union: Head, or the storage for Tail..., overlaid.
    template<typename Head,
             typename... Tail>
    union variant_storage<Head, Tail...>
    {
        Head m_head;
        variant_storage<Tail...>   m_tail;

        /**
         * @brief Makes the storage with no member alive: the variant builds the
         *        right one in place.
         */
        variant_storage()
        {}

        /**
         * @brief Destroys the storage without touching a member: the variant
         *        has destroyed the live one first.
         */
        ~variant_storage()
        {}
    };

    // ------------------------------------------------------------------
    // storage_at<I> — walks the head/tail chain to find element I.
    // ------------------------------------------------------------------

    // storage_at
    //   struct: reaches alternative I, one tail at a time.
    template<std::size_t I>
    struct storage_at
    {
        /**
         * @brief Returns alternative I of the storage, by stepping into the
         *        tail.
         *
         * @param[in,out] _s  the storage.
         * @return a reference to alternative I.
         */
        template<typename Head,
                 typename... Tail>
        static
        auto get(
            variant_storage<Head, Tail...>& _s
        ) -> decltype(storage_at<I - 1>::get(_s.m_tail))
        {
            return storage_at<I - 1>::get(_s.m_tail);
        }

        /**
         * @brief Returns alternative I of const storage, by stepping into the
         *        tail.
         *
         * @param[in] _s  the storage.
         * @return a const reference to alternative I.
         */
        template<typename Head,
                 typename... Tail>
        static
        auto get(
            variant_storage<Head, Tail...> const& _s
        ) -> decltype(storage_at<I - 1>::get(_s.m_tail))
        {
            return storage_at<I - 1>::get(_s.m_tail);
        }
    };

    // storage_at<0>
    //   struct: reaches alternative 0: the head.
    template<>
    struct storage_at<0>
    {
        /**
         * @brief Returns alternative 0 of the storage: its head.
         *
         * @param[in,out] _s  the storage.
         * @return a reference to the head.
         */
        template<typename Head,
                 typename... Tail>
        static
        Head& get(
            variant_storage<Head, Tail...>& _s
        )
        {
            return _s.m_head;
        }

        /**
         * @brief Returns alternative 0 of const storage: its head.
         *
         * @param[in] _s  the storage.
         * @return a const reference to the head.
         */
        template<typename Head,
                 typename... Tail>
        static
        Head const& get(
            variant_storage<Head, Tail...> const& _s
        )
        {
            return _s.m_head;
        }
    };

    // ------------------------------------------------------------------
    // type_at<I, Types...> — picks the I-th type from a pack.
    // (Duplicates the trait in variant_alternative.hpp so variant.hpp
    // is self-contained for this commonly-used helper.)
    // ------------------------------------------------------------------

    // va_type_at
    //   trait: the I-th type of Head and Tail....
    template<std::size_t I,
             typename Head,
             typename... Tail>
    struct va_type_at
    {
        // type
        //   type: the (I - 1)-th type of Tail....
        typedef typename va_type_at<I - 1, Tail...>::type type;
    };

    // va_type_at<0, Head, Tail...>
    //   trait: type 0 is Head.
    template<typename Head,
             typename... Tail>
    struct va_type_at<0, Head, Tail...>
    {
        // type
        //   type: Head.
        typedef Head type;
    };

    // ------------------------------------------------------------------
    // index_of<T, Types...> — finds the index of T in the pack.
    // Returns sizeof...(Types) if not found (out-of-range).
    // ------------------------------------------------------------------

    template<typename T,
             typename... Types>
    struct index_of;

    // index_of<T>
    //   trait: T is not in an empty pack: its index is past the end.
    template<typename T>
    struct index_of<T>
    {
        static const std::size_t value = 0;
    };

    // index_of<T, Head, Tail...>
    //   trait: the index of T in Head and Tail....
    template<typename T,
             typename Head,
             typename... Tail>
    struct index_of<T, Head, Tail...>
    {
        static const std::size_t value =
            re_std::is_same<T, Head>::value
                ? 0
                : 1 + index_of<T, Tail...>::value;
    };

    // ------------------------------------------------------------------
    // one_of
    //   struct: an aggregate of one T, which a value is put in by list
    // initialization: that refuses what loses a number's value or makes a bool
    // of a pointer.
    template<typename T>
    struct one_of
    {
        T element[1];
    };

    // bool_of_pointer
    //   trait: whether a T made of a U is a bool made of a pointer. That is
    // narrowing (P1957), which GCC knows from 11 on: before that, one_of lets
    // it pass.
    template<typename T,
             typename U>
    struct bool_of_pointer
        : re_std::integral_constant<bool,
              ( (re_std::is_same<typename re_std::remove_cv<T>::type,
                                 bool>::value) &&
                ( (re_std::is_pointer<
                       typename re_std::decay<U>::type>::value) ||
                  (re_std::is_member_pointer<
                       typename re_std::decay<U>::type>::value) ) )>
    {};

    // alternative_call<I, T, U>
    //   struct: the overload pick for the alternative at I. Only a value that
    // converts to T without narrowing has it.
    template<std::size_t I,
             typename    T,
             typename    U,
             typename = void>
    struct alternative_call
    {
        // pick
        //   function: keeps the name in sight of the using-declarations.
        static void pick();
    };

    // alternative_call<I, T, U>
    //   struct: the alternative can take the value.
    template<std::size_t I,
             typename    T,
             typename    U>
    struct alternative_call<
        I, T, U,
        typename re_std::enable_if<
            !bool_of_pointer<T, U>::value,
            re_std::void_t<decltype(
                one_of<T>{{ re_std::declval<U>() }})> >::type>
    {
        // pick
        //   function: overload resolution over every alternative's chooses the
        // best conversion, as it would for functions that take each.
        static re_std::integral_constant<std::size_t, I> pick(T);
    };

    // alternative_calls<U, I, Types...>
    //   struct: the overloads of every alternative from I on.
    template<typename    U,
             std::size_t I,
             typename... Types>
    struct alternative_calls;

    // alternative_calls<U, I, Last>
    //   struct: the last one.
    template<typename    U,
             std::size_t I,
             typename    Last>
    struct alternative_calls<U, I, Last>
        : alternative_call<I, Last, U>
    {
        using alternative_call<I, Last, U>::pick;
    };

    // alternative_calls<U, I, Head, Next, Tail...>
    //   struct: Head's, and the rest's.
    template<typename    U,
             std::size_t I,
             typename    Head,
             typename    Next,
             typename... Tail>
    struct alternative_calls<U, I, Head, Next, Tail...>
        : alternative_call<I, Head, U>,
          alternative_calls<U, I + 1, Next, Tail...>
    {
        using alternative_call<I, Head, U>::pick;
        using alternative_calls<U, I + 1, Next, Tail...>::pick;
    };

    // best_match_index
    //   trait: no alternative takes U, or no one of them best: one past the
    // last index.
    template<typename    Void,
             typename    U,
             typename... Types>
    struct best_match_index
        : re_std::integral_constant<std::size_t, sizeof...(Types)>
    {};

    // best_match_index<void, U, Types...>
    //   struct: the index the overloads agree on.
    template<typename    U,
             typename... Types>
    struct best_match_index<
        typename re_std::void_t<decltype(
            alternative_calls<U, 0, Types...>::pick(re_std::declval<U>()))>,
        U, Types...>
        : decltype(alternative_calls<U, 0, Types...>::pick(
              re_std::declval<U>()))
    {};

    // best_match<U, Types...>
    //   trait: picks the alternative for a value, as std does (P0608): the one
    // whose conversion from U overload resolution likes best, among those that
    // take it without narrowing.
    //   For variant<bool, string> and "abc" that is the string, since a bool of
    // a pointer is narrowing; for variant<float, long> and an int the long.
    template<typename    U,
             typename... Types>
    struct best_match
    {
        // value
        //   constant: the index, or sizeof...(Types) when there is none.
        static const std::size_t value =
            best_match_index<void, U, Types...>::value;
    };

    // all_of
    //   trait: whether every one of the constants is true.
    template<bool... Values>
    struct all_of
        : re_std::true_type
    {};

    // all_of<Head, Tail...>
    //   struct: Head and the rest.
    template<bool    Head,
             bool... Tail>
    struct all_of<Head, Tail...>
        : re_std::integral_constant<bool,
                                    ( (Head) && (all_of<Tail...>::value) )>
    {};

}  // internal


//==============================================================================
// 1.  VARIANT<Types...>
//==============================================================================

// variant
//   class: holds one value of one of Types..., and knows which.
template<typename... Types>
class variant
{
    static_assert(sizeof...(Types) > 0,
                  "re_std::variant must have at least one alternative");

public:
    // =================================================================
    // CTORS
    // =================================================================

    /**
     * @brief Makes a variant holding a value-initialized first alternative.
     *
     * @pre The first alternative is default-constructible.
     */
    template<typename T0 = typename internal::va_type_at<0, Types...>::type,
             typename = typename re_std::enable_if<
                 re_std::is_constructible<T0>::value
             >::type>
    variant()
        : m_storage(),
          m_index(0)
    {
        typedef T0 first_type;
        new (static_cast<void*>(&internal::storage_at<0>::get(m_storage)))
            first_type();
    }

    /**
     * @brief Copies _other: the same alternative, copied; valueless when _other
     *        is.
     *
     * @param[in] _other  the variant to copy.
     */
    variant(
        typename internal::copy_param<
            variant,
            internal::all_of<
                re_std::is_copy_constructible<Types>::value...>::value>::type
            _other
    )
        : m_storage(),
          m_index(_other.m_index)
    {
        if (_other.m_index != variant_npos)
        {
            m_copy_construct_from(_other.m_index, _other.m_storage,
                                  m_index_seq());
        }
    }

    /**
     * @brief Moves from _other: the same alternative, moved; valueless when
     *        _other is.
     *
     * @param[in] _other  the variant to move from.
     */
    variant(
        variant&& _other
    ) RE_STD_NOEXCEPT_IF((internal::all_of<
          re_std::is_nothrow_move_constructible<Types>::value...>::value))
        : m_storage(),
          m_index(_other.m_index)
    {
        if (_other.m_index != variant_npos)
        {
            m_move_construct_from(_other.m_index, _other.m_storage,
                                  m_index_seq());
        }
    }

    /**
     * @brief Makes a variant holding the alternative best_match picks for _u:
     *        an exact match first, else the first constructible.
     *
     * @note    A documented divergence from std's full rule, which ranks every
     *          conversion as an imaginary overload set.
     *
     * @param[in] _u  the value, forwarded.
     */
    template<typename U,
             typename = typename re_std::enable_if<
                 ( (!re_std::is_same<typename re_std::decay<U>::type,
                                     variant>::value) &&
                   (internal::best_match<U, Types...>::value
                      < sizeof...(Types)) )
             >::type>
    variant(
        U&& _u
    )
        : m_storage(),
          m_index(internal::best_match<U, Types...>::value)
    {
        static const std::size_t idx =
            internal::best_match<U, Types...>::value;
        typedef typename internal::va_type_at<idx, Types...>::type T;
        new (static_cast<void*>(&internal::storage_at<idx>::get(m_storage)))
            T(static_cast<U&&>(_u));
    }

    /**
     * @brief Makes a variant holding a T built in place from _args.
     *
     * @param[in] _args  T's constructor's arguments, forwarded.
     */
    template<typename T,
             typename... Args,
             typename = typename re_std::enable_if<
                 ( (internal::index_of<T, Types...>::value
                      < sizeof...(Types)) &&
                   (re_std::is_constructible<T, Args...>::value) )
             >::type>
    explicit
    variant(
        in_place_type_t<T>,
        Args&&... _args
    )
        : m_storage(),
          m_index(internal::index_of<T, Types...>::value)
    {
        static const std::size_t idx = internal::index_of<T, Types...>::value;
        new (static_cast<void*>(&internal::storage_at<idx>::get(m_storage)))
            T(static_cast<Args&&>(_args)...);
    }

    /**
     * @brief Makes a variant holding alternative I built in place from _args.
     *
     * @param[in] _args  the alternative's constructor's arguments, forwarded.
     */
    template<std::size_t I,
             typename... Args,
             typename T = typename internal::va_type_at<I, Types...>::type,
             typename = typename re_std::enable_if<
                 ( (I < sizeof...(Types)) &&
                   (re_std::is_constructible<T, Args...>::value) )
             >::type>
    explicit
    variant(
        in_place_index_t<I>,
        Args&&... _args
    )
        : m_storage(),
          m_index(I)
    {
        typedef typename internal::va_type_at<
            I, Types...>::type alternative_type;
        new (static_cast<void*>(&internal::storage_at<I>::get(m_storage)))
            alternative_type(static_cast<Args&&>(_args)...);
    }

    // =================================================================
    // DESTRUCTOR
    // =================================================================

    /**
     * @brief Destroys the alternative held.
     */
    ~variant()
    {
        m_destroy();
    }

    // =================================================================
    // ASSIGNMENT
    // =================================================================

    /**
     * @brief Copy-assigns _other's alternative: to its own where both hold the
     *        same one, and in its place where they do not.
     *
     * @warning A copy that throws leaves this variant valueless when the
     *          alternative's move can throw as well, and as it was otherwise.
     *
     * @param[in] _other  the variant to copy.
     * @return *this.
     */
    variant& operator=(
        typename internal::copy_param<
            variant,
            internal::all_of<
                ( re_std::is_copy_constructible<Types>::value &&
                  re_std::is_copy_assignable<Types>::value )...>::value>::type
            _other
    )
    {
        if (_other.m_index == variant_npos)
        {
            m_destroy();
        }
        else
        {
            m_copy_assign_from(_other.m_index, _other.m_storage,
                               m_index_seq());
        }

        return *this;
    }

    /**
     * @brief Move-assigns _other's alternative: to its own where both hold the
     *        same one, and in its place where they do not.
     *
     * @warning A move that throws leaves this variant valueless.
     *
     * @param[in] _other  the variant to move from.
     * @return *this.
     */
    variant& operator=(
        typename internal::move_param<
            variant,
            internal::all_of<
                ( re_std::is_move_constructible<Types>::value &&
                  re_std::is_move_assignable<Types>::value )...>::value>::type
            _other
    ) RE_STD_NOEXCEPT_IF((internal::all_of<
          ( re_std::is_nothrow_move_constructible<Types>::value &&
            re_std::is_nothrow_move_assignable<Types>::value )...>::value))
    {
        if (_other.m_index == variant_npos)
        {
            m_destroy();
        }
        else
        {
            m_move_assign_from(_other.m_index, _other.m_storage,
                               m_index_seq());
        }

        return *this;
    }

    /**
     * @brief Assigns _u to the alternative best_match picks: to the one held if
     *        it is that one, and in its place if it is not.
     *
     * @warning A construction that throws leaves this variant valueless when
     *          the alternative's move can throw as well, and as it was
     *          otherwise.
     *
     * @param[in] _u  the value, forwarded.
     * @return *this.
     */
    template<typename U,
             typename = typename re_std::enable_if<
                 ( (!re_std::is_same<typename re_std::decay<U>::type,
                                     variant>::value) &&
                   (internal::best_match<U, Types...>::value
                      < sizeof...(Types)) )
             >::type>
    variant& operator=(
        U&& _u
    )
    {
        static const std::size_t idx =
            internal::best_match<U, Types...>::value;
        typedef typename internal::va_type_at<idx, Types...>::type T;

        if (m_index == idx)
        {
            internal::storage_at<idx>::get(m_storage) = static_cast<U&&>(_u);
        }
        else
        {
            m_replace<idx>(
                re_std::integral_constant<
                    bool,
                    ( (re_std::is_nothrow_constructible<T, U&&>::value) ||
                      (!re_std::is_nothrow_move_constructible<T>::value) )>(),
                static_cast<U&&>(_u));
        }

        return *this;
    }

    // =================================================================
    // EMPLACE
    // =================================================================

    /**
     * @brief Replaces the alternative held with a T built from _args.
     *
     * @warning A construction that throws leaves this variant valueless.
     *
     * @param[in] _args  T's constructor's arguments, forwarded.
     * @return a reference to the new T.
     */
    template<typename T,
             typename... Args>
    T& emplace(
        Args&&... _args
    )
    {
        m_destroy();
        static const std::size_t idx = internal::index_of<T, Types...>::value;
        new (static_cast<void*>(&internal::storage_at<idx>::get(m_storage)))
            T(static_cast<Args&&>(_args)...);
        m_index = idx;

        return internal::storage_at<idx>::get(m_storage);
    }

    /**
     * @brief Replaces the alternative held with alternative I built from _args.
     *
     * @warning A construction that throws leaves this variant valueless.
     *
     * @param[in] _args  the alternative's constructor's arguments, forwarded.
     * @return a reference to the new alternative.
     */
    template<std::size_t I,
             typename... Args>
    typename internal::va_type_at<I, Types...>::type& emplace(
        Args&&... _args
    )
    {
        m_destroy();
        typedef typename internal::va_type_at<I, Types...>::type T;
        new (static_cast<void*>(&internal::storage_at<I>::get(m_storage)))
            T(static_cast<Args&&>(_args)...);
        m_index = I;

        return internal::storage_at<I>::get(m_storage);
    }

    // =================================================================
    // OBSERVERS
    // =================================================================

    /**
     * @brief Returns the index of the alternative held.
     *
     * @return the index, or variant_npos when valueless.
     */
    std::size_t index() const RE_STD_NOEXCEPT
    {
        return m_index;
    }

    /**
     * @brief Tests whether the variant holds nothing, an earlier change having
     *        thrown.
     *
     * @return true when index() is variant_npos.
     */
    bool valueless_by_exception() const RE_STD_NOEXCEPT
    {
        return m_index == variant_npos;
    }

    // =================================================================
    // SWAP
    // =================================================================

    /**
     * @brief Exchanges the states of this variant and _other: the held values
     *        swapped when the alternatives match, else the variants moved
     *        across.
     *
     * @param[in,out] _other  the variant to exchange with.
     */
    void swap(
        variant& _other
    )
    {
        if (m_index == _other.m_index)
        {
            if (m_index != variant_npos)
            {
                m_swap_same_index(_other.m_index, m_storage, _other.m_storage,
                                  m_index_seq());
            }
        }
        else
        {
            // different alternatives: copy through a temporary.
            variant tmp(static_cast<variant&&>(*this));
            *this  = static_cast<variant&&>(_other);
            _other = static_cast<variant&&>(tmp);
        }

        return;
    }

    // =================================================================
    // INTERNAL ACCESSORS (for get<I> / visit / etc.)
    // =================================================================
    // not strictly "private", but conventionally treated as such — the
    // _ prefix marks them as implementation detail. Free functions in
    // sibling headers reach in through these.

    /**
     * @brief Returns alternative I, unchecked; for get, get_if and visit.
     *
     * @pre The variant holds alternative I.
     * @return a reference to alternative I.
     */
    template<std::size_t I>
    typename internal::va_type_at<I, Types...>::type& _ref()
    {
        return internal::storage_at<I>::get(m_storage);
    }

    /**
     * @brief Returns alternative I of a const variant, unchecked.
     *
     * @pre The variant holds alternative I.
     * @return a const reference to alternative I.
     */
    template<std::size_t I>
    typename internal::va_type_at<I, Types...>::type const& _ref() const
    {
        return internal::storage_at<I>::get(m_storage);
    }

private:

    // =================================================================
    // STORAGE
    // =================================================================

    internal::variant_storage<Types...>    m_storage;
    std::size_t m_index;

    // =================================================================
    // INTERNAL HELPERS — index-dispatched lifetime ops
    // =================================================================
    // we need to destroy / copy / move / swap the alternative at a
    // RUNTIME index. The dispatch is a compile-time unrolled if-else
    // chain over the index range [0, sizeof...(Types)).

    // index_seq
    //   struct: a pack of indices, so that variant needs no integer_sequence.
    template<std::size_t...>
    struct index_seq {};

    // make_index_seq
    //   trait: builds index_seq<0, ..., N - 1>, one index at a time.
    template<std::size_t N,
             std::size_t... Acc>
    struct make_index_seq : make_index_seq<N - 1, N - 1, Acc...> {};

    // make_index_seq<0, Acc...>
    //   trait: the end of the recursion: the indices gathered.
    template<std::size_t... Acc>
    struct make_index_seq<0, Acc...>
    {
        // type
        //   type: index_seq<Acc...>.
        typedef index_seq<Acc...> type;
    };

    // index_seq_type
    //   type: the indices of the alternatives.
    typedef typename make_index_seq<sizeof...(Types)>::type index_seq_type;

    /**
     * @brief Returns the pack of the alternatives' indices, to expand over.
     *
     * @return index_seq<0, ..., sizeof...(Types) - 1>.
     */
    static
    index_seq_type m_index_seq()
    {
        return index_seq_type();
    }

    /**
     * @brief Destroys the alternative held, if any.
     *
     * @post The variant is valueless.
     */
    void m_destroy()
    {
        if (m_index != variant_npos)
        {
            m_destroy_dispatch(m_index,
                               m_index_seq());
        }

        m_index = variant_npos;

        return;
    }

    /**
     * @brief Destroys alternative _i: m_destroy_one for every index, left to
     *        right; only the matching one acts.
     *
     * @param[in] _i  the index of the alternative held.
     */
    template<std::size_t... Is>
    void m_destroy_dispatch(
        std::size_t _i,
        index_seq<Is...>
    )
    {
        // evaluate left-to-right; calls m_destroy_one<I>() exactly once
        // for the matching I via an initializer-list expansion.
        // Cast to void array to discard the result and ensure ordering.
        using expander = int[];
        (void)expander{ 0, (m_destroy_one<Is>(_i), 0)... };

        return;
    }

    /**
     * @brief Destroys alternative I when it is the one held.
     *
     * @param[in] _active  the index of the alternative held.
     */
    template<std::size_t I>
    void m_destroy_one(
        std::size_t _active
    )
    {
        if (_active == I)
        {
            typedef typename internal::va_type_at<I, Types...>::type T;
            internal::storage_at<I>::get(m_storage).~T();
        }

        return;
    }

    /**
     * @brief Puts alternative I in the place of the one held, made there: where
     *        making it cannot throw, or making it elsewhere would not help.
     *
     * @param[in] _from  what to make it from, forwarded.
     */
    template<std::size_t I,
             typename    From>
    void m_replace(
        re_std::true_type,
        From&& _from
    )
    {
        this->template emplace<I>(static_cast<From&&>(_from));

        return;
    }

    /**
     * @brief Puts alternative I in the place of the one held, made before that
     *        one is destroyed.
     *
     * @param[in] _from  what to make it from, forwarded.
     */
    template<std::size_t I,
             typename    From>
    void m_replace(
        re_std::false_type,
        From&& _from
    )
    {
        typedef typename internal::va_type_at<I, Types...>::type T;

        T made(static_cast<From&&>(_from));
        this->template emplace<I>(static_cast<T&&>(made));

        return;
    }

    /**
     * @brief Copy-assigns from _src's alternative.
     *
     * @param[in] _i    the index of _src's alternative.
     * @param[in] _src  the storage to copy from.
     */
    template<std::size_t... Is>
    void m_copy_assign_from(
        std::size_t                                _i,
        internal::variant_storage<Types...> const& _src,
        index_seq<Is...>
    )
    {
        using expander = int[];
        (void)expander{ 0, (m_copy_assign_one<Is>(_i, _src), 0)... };

        return;
    }

    /**
     * @brief Copy-assigns alternative I from _src when I is the index held.
     *
     * @param[in] _active  the index _src holds.
     * @param[in] _src     the storage to copy from.
     */
    template<std::size_t I>
    void m_copy_assign_one(
        std::size_t                                _active,
        internal::variant_storage<Types...> const& _src
    )
    {
        typedef typename internal::va_type_at<I, Types...>::type T;

        if (_active != I)
        {
            return;
        }
        if (m_index == I)
        {
            internal::storage_at<I>::get(m_storage) =
                internal::storage_at<I>::get(_src);
        }
        else
        {
            m_replace<I>(
                re_std::integral_constant<
                    bool,
                    ( (re_std::is_nothrow_copy_constructible<T>::value) ||
                      (!re_std::is_nothrow_move_constructible<T>::value) )>(),
                internal::storage_at<I>::get(_src));
        }

        return;
    }

    /**
     * @brief Move-assigns from _src's alternative.
     *
     * @param[in]     _i    the index of _src's alternative.
     * @param[in,out] _src  the storage to move from.
     */
    template<std::size_t... Is>
    void m_move_assign_from(
        std::size_t                          _i,
        internal::variant_storage<Types...>& _src,
        index_seq<Is...>
    )
    {
        using expander = int[];
        (void)expander{ 0, (m_move_assign_one<Is>(_i, _src), 0)... };

        return;
    }

    /**
     * @brief Move-assigns alternative I from _src when I is the index held.
     *
     * @param[in]     _active  the index _src holds.
     * @param[in,out] _src     the storage to move from.
     */
    template<std::size_t I>
    void m_move_assign_one(
        std::size_t                          _active,
        internal::variant_storage<Types...>& _src
    )
    {
        typedef typename internal::va_type_at<I, Types...>::type T;

        if (_active != I)
        {
            return;
        }
        if (m_index == I)
        {
            internal::storage_at<I>::get(m_storage) =
                static_cast<T&&>(internal::storage_at<I>::get(_src));
        }
        else
        {
            this->template emplace<I>(
                static_cast<T&&>(internal::storage_at<I>::get(_src)));
        }

        return;
    }

    /**
     * @brief Copy-constructs, at the index held in _src, from _src's
     *        alternative.
     *
     * @param[in] _i    the index of _src's alternative.
     * @param[in] _src  the storage to copy from.
     */
    template<std::size_t... Is>
    void m_copy_construct_from(
        std::size_t                                _i,
        internal::variant_storage<Types...> const& _src,
        index_seq<Is...>
    )
    {
        using expander = int[];
        (void)expander{ 0, (m_copy_one<Is>(_i, _src), 0)... };

        return;
    }

    /**
     * @brief Copy-constructs alternative I from _src when I is the index held.
     *
     * @param[in] _active  the index held.
     * @param[in] _src     the storage to copy from.
     */
    template<std::size_t I>
    void m_copy_one(
        std::size_t                                _active,
        internal::variant_storage<Types...> const& _src
    )
    {
        if (_active == I)
        {
            typedef typename internal::va_type_at<I, Types...>::type T;
            new (static_cast<void*>(&internal::storage_at<I>::get(m_storage)))
                T(internal::storage_at<I>::get(_src));
        }

        return;
    }

    /**
     * @brief Move-constructs, at the index held in _src, from _src's
     *        alternative.
     *
     * @param[in]     _i    the index of _src's alternative.
     * @param[in,out] _src  the storage to move from.
     */
    template<std::size_t... Is>
    void m_move_construct_from(
        std::size_t                          _i,
        internal::variant_storage<Types...>& _src,
        index_seq<Is...>
    )
    {
        using expander = int[];
        (void)expander{ 0, (m_move_one<Is>(_i, _src), 0)... };

        return;
    }

    /**
     * @brief Move-constructs alternative I from _src when I is the index held.
     *
     * @param[in]     _active  the index held.
     * @param[in,out] _src     the storage to move from.
     */
    template<std::size_t I>
    void m_move_one(
        std::size_t                          _active,
        internal::variant_storage<Types...>& _src
    )
    {
        if (_active == I)
        {
            typedef typename internal::va_type_at<I, Types...>::type T;
            new (static_cast<void*>(&internal::storage_at<I>::get(m_storage)))
                T(static_cast<T&&>(internal::storage_at<I>::get(_src)));
        }

        return;
    }

    /**
     * @brief Swaps the held alternatives of two variants holding the same one,
     *        by argument-dependent swap.
     *
     * @param[in]     _i  the index both hold.
     * @param[in,out] _a  the first storage.
     * @param[in,out] _b  the second storage.
     */
    template<std::size_t... Is>
    void m_swap_same_index(
        std::size_t                          _i,
        internal::variant_storage<Types...>& _a,
        internal::variant_storage<Types...>& _b,
        index_seq<Is...>
    )
    {
        using expander = int[];
        (void)expander{ 0, (m_swap_one<Is>(_i, _a, _b), 0)... };

        return;
    }

    /**
     * @brief Swaps alternative I of _a and _b when I is the index held.
     *
     * @param[in]     _active  the index held.
     * @param[in,out] _a       the first storage.
     * @param[in,out] _b       the second storage.
     */
    template<std::size_t I>
    void m_swap_one(
        std::size_t                          _active,
        internal::variant_storage<Types...>& _a,
        internal::variant_storage<Types...>& _b
    )
    {
        if (_active == I)
        {
            internal::swap_values(internal::storage_at<I>::get(_a),
                                  internal::storage_at<I>::get(_b));
        }

        return;
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_HPP
