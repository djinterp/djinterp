/*******************************************************************************
* djinterp [re_std]                                                     pair.hpp
*
* heterogeneous two-value aggregate:
*   Provides re_std::pair<T1, T2>, the canonical heterogeneous pair.
* Holds two public members `first` and `second`. The full set of
* comparison operators (==, !=, <, <=, >, >=) and a non-member swap
* are also defined here; tuple_size / tuple_element specializations
* are not provided (no <tuple> exists in re_std yet).
*
*   Tiered implementation:
*     C++11+   adds the perfect-forwarding ctor, move ctor, and
*              their templated converting variants. Constructors and
*              comparison operators are constexpr-qualified (single
*              return / member-init-list bodies - C++11 constexpr-
*              compliant). Move ctor / move assignment carry the
*              standard's conditional-noexcept clauses where the
*              required is_nothrow_* traits are available.
*              From C++20 assignment and swap are constexpr too.
*     C++98/03 default ctor + (const T1&, const T2&) ctor + templated
*              converting copy ctor. No move support.
*
*   noexcept caveats:
*     - Move ctor's conditional noexcept needs
*       is_nothrow_move_constructible (variadic-templates-gated).
*       Falls back to unqualified on rvalue-refs-without-variadic
*       compilers.
*     - Move assignment uses is_nothrow_move_assignable (C++11+).
*     - Member swap stays unqualified pending is_nothrow_swappable.
*
*   piecewise_construct: from C++11 there is a constructor that takes the tag
* and two tuples, and makes each member of the elements of one, in its place:
* what can be neither copied nor moved goes into a pair so. Another makes a pair
* of a tuple of two, as std has it from C++23. They need
* ../tuple/pair_piecewise.hpp too, which <tuple> brings, and whoever has a tuple
* has <tuple>.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pair, re_std::first_type,
* re_std::second_type and re_std::operator, part of re_std's <utility>.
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
* path:      /inc/re_std/cpp/utility/pair.hpp
* link(s):   TBA
* author(s): re_std team                                     created: 2026.04.30
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_UTILITY_PAIR_HPP
#define RE_STD_UTILITY_PAIR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "swap.hpp"          // swap

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "special_member_param.hpp"  // copy_param, move_param
    #include "../type_traits/enable_if.hpp"           // enable_if
    #include "../type_traits/is_constructible.hpp"    // is_constructible
    #include "../type_traits/is_assignable.hpp"       // is_assignable
    #include "../type_traits/is_copy_assignable.hpp"  // is_copy_assignable
    #include "../type_traits/is_move_assignable.hpp"  // is_move_assignable
    #include "../type_traits/is_swappable.hpp"        // is_swappable
    #include "make_integer_sequence.hpp"              // make_index_sequence
    #include "piecewise_construct.hpp"                // piecewise_construct_t
    // std
    #include <cstddef>  // size_t
#endif

#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    #include "move.hpp"     // move
    #include "forward.hpp"  // forward
    #include "../type_traits/is_nothrow_assignable.hpp"       // is_nothrow_assignable
    #include "../type_traits/is_nothrow_move_assignable.hpp"  // is_nothrow_move_assignable
#endif

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES
    #include "../type_traits/is_nothrow_constructible.hpp"       // is_nothrow_constructible
    #include "../type_traits/is_nothrow_move_constructible.hpp"  // is_nothrow_move_constructible
#endif


namespace re_std
{

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

template<typename... Types>
class tuple;  // tuple.hpp's; complete wherever a pair is made of two

namespace internal
{

    // pair_piece
    //   struct: gives an element of a tuple for a pair to be made of. What it
    // is stands in ../tuple/pair_piecewise.hpp: include that, or <tuple>.
    template<std::size_t At>
    struct pair_piece;

}  // internal

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

// =============================================================================
// PAIR
// =============================================================================

// pair
//   class: heterogeneous two-value aggregate.
template<typename T1,
         typename T2>
struct pair
{
    // -----------------------------------------------------------------
    //  member typedefs
    // -----------------------------------------------------------------

    // first_type
    //   type: T1, the type of first.
    typedef T1 first_type;

    // second_type
    //   type: T2, the type of second.
    typedef T2 second_type;

    // -----------------------------------------------------------------
    //  data members (public, by std convention)
    // -----------------------------------------------------------------

    T1 first;
    T2 second;

    // -----------------------------------------------------------------
    //  constructors
    // -----------------------------------------------------------------

    /**
     * @brief Makes a pair with both members value-initialized.
     */
    RE_STD_CONSTEXPR
    pair()
        : first(),
          second()
    {}

    /**
     * @brief Makes a pair copying _x and _y.
     *
     * @param[in] _x  the first value.
     * @param[in] _y  the second value.
     */
    RE_STD_CONSTEXPR
    pair(
        const T1& _x,
        const T2& _y
    )
        : first(_x),
          second(_y)
    {}

    /**
     * @brief Makes a pair from a pair of convertible types, copying each
     *        member.
     *
     * @param[in] _other  the pair to copy.
     */
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    template<typename U1,
             typename U2,
             typename = typename enable_if<
                 ( is_constructible<T1, const U1&>::value &&
                   is_constructible<T2, const U2&>::value )>::type>
#else
    template<typename U1,
             typename U2>
#endif
    RE_STD_CONSTEXPR
    pair(
        const pair<U1, U2>& _other
    )
        : first(_other.first),
          second(_other.second)
    {}

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Copies a pair, member by member. Declared because the move
     *        constructor below would otherwise delete it; below C++11 the
     *        implicit one serves.
     *
     * @param[in] _other  the pair to copy.
     */
    pair(
        const pair& _other
    ) = default;

    /**
     * @brief Makes a pair from two arguments, forwarding each.
     *
     * @param[in] _x  the first value, forwarded.
     * @param[in] _y  the second value, forwarded.
     */
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    template<typename U1,
             typename U2,
             typename = typename enable_if<
                 ( is_constructible<T1, U1&&>::value &&
                   is_constructible<T2, U2&&>::value )>::type>
#else
    template<typename U1,
             typename U2>
#endif
    RE_STD_CONSTEXPR
    pair(
        U1&& _x,
        U2&& _y
    )
        : first(re_std::forward<U1>(_x)),
          second(re_std::forward<U2>(_y))
    {}

  #if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

    /**
     * @brief Moves a pair; noexcept when both members move without throwing.
     *
     * @note    Members forward as T1&& and T2&&, not through move: for a
     *          reference member, pair<int&, int>, move would give int&&, which
     *          cannot bind an int&; reference collapsing keeps it int&. C++17's
     *          guaranteed elision hid it; C++11 and C++14 run this constructor.
     *
     * @param[in] _other  the pair to move from.
     */
    RE_STD_CONSTEXPR
    pair(
        pair&& _other
    ) noexcept(
is_nothrow_move_constructible<T1>::value &&
is_nothrow_move_constructible<T2>::value)
        : first(static_cast<T1&&>(_other.first)),
          second(static_cast<T2&&>(_other.second))
    {}

    /**
     * @brief Moves from a pair of convertible types; noexcept when both members
     *        convert without throwing.
     *
     * @note    A member that is a reference gives what it refers to, copied: as
     *          U1&& it stays an lvalue, where move would empty the caller's
     *          object.
     *
     * @param[in] _other  the pair to move from.
     */
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    template<typename U1,
             typename U2,
             typename = typename enable_if<
                 ( is_constructible<T1, U1&&>::value &&
                   is_constructible<T2, U2&&>::value )>::type>
#else
    template<typename U1,
             typename U2>
#endif
    RE_STD_CONSTEXPR
    pair(
        pair<U1, U2>&& _other
    ) noexcept(
is_nothrow_constructible<T1, U1&&>::value &&
is_nothrow_constructible<T2, U2&&>::value)
        : first(static_cast<U1&&>(_other.first)),
          second(static_cast<U2&&>(_other.second))
    {}

  #else  // rvalue refs without variadic templates - no nothrow-ctor trait

    /**
     * @brief Moves a pair: no noexcept, as is_nothrow_move_constructible needs
     *        variadic templates.
     *
     * @param[in] _other  the pair to move from.
     */
    RE_STD_CONSTEXPR
    pair(
        pair&& _other
    )
        : first(static_cast<T1&&>(_other.first)),
          second(static_cast<T2&&>(_other.second))
    {}

    /**
     * @brief Moves from a pair of convertible types: no noexcept, without
     *        variadic templates.
     *
     * @param[in] _other  the pair to move from.
     */
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    template<typename U1,
             typename U2,
             typename = typename enable_if<
                 ( is_constructible<T1, U1&&>::value &&
                   is_constructible<T2, U2&&>::value )>::type>
#else
    template<typename U1,
             typename U2>
#endif
    RE_STD_CONSTEXPR
    pair(
        pair<U1, U2>&& _other
    )
        : first(static_cast<U1&&>(_other.first)),
          second(static_cast<U2&&>(_other.second))
    {}

  #endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES

#endif  // rvalue references

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a pair of a tuple of two, copying each element (C++23).
     *
     * @note    It needs ../tuple/pair_piecewise.hpp.
     *
     * @param[in] _other  the tuple.
     */
    template<typename U1,
             typename U2,
             typename = typename enable_if<
                 ( is_constructible<T1, const U1&>::value &&
                   is_constructible<T2, const U2&>::value )>::type>
    RE_STD_CONSTEXPR
    pair(
        const tuple<U1, U2>& _other
    )
        : pair(_other,
               index_sequence<0>(),
               index_sequence<1>())
    {}

    /**
     * @brief Makes a pair of a tuple of two, moving each element, or passing it
     *        on if it is a reference (C++23).
     *
     * @note    It needs ../tuple/pair_piecewise.hpp.
     *
     * @param[in,out] _other  the tuple.
     */
    template<typename U1,
             typename U2,
             typename = typename enable_if<
                 ( is_constructible<T1, U1&&>::value &&
                   is_constructible<T2, U2&&>::value )>::type>
    RE_STD_CONSTEXPR
    pair(
        tuple<U1, U2>&& _other
    )
        : pair(re_std::move(_other),
               index_sequence<0>(),
               index_sequence<1>())
    {}

    /**
     * @brief Makes a pair whose members are each made of the elements of a
     *        tuple, in their place.
     *
     * @note    It needs ../tuple/pair_piecewise.hpp.
     *
     * @param[in] _first   what first is made of.
     * @param[in] _second  what second is made of.
     */
    template<typename... FirstArgs,
             typename... SecondArgs>
    RE_STD_CONSTEXPR_CPP20
    pair(
        piecewise_construct_t,
        tuple<FirstArgs...>  _first,
        tuple<SecondArgs...> _second
    )
        : pair(_first,
               _second,
               make_index_sequence<sizeof...(FirstArgs)>(),
               make_index_sequence<sizeof...(SecondArgs)>())
    {}

private:
    /**
     * @brief Makes a pair of two elements of a tuple, which have numbers.
     *
     * @param[in] _other  the tuple, forwarded.
     */
    template<typename    Tuple,
             std::size_t FirstAt,
             std::size_t SecondAt>
    RE_STD_CONSTEXPR
    pair(
        Tuple&& _other,
        index_sequence<FirstAt>,
        index_sequence<SecondAt>
    )
        : first(internal::pair_piece<FirstAt>::of(
              re_std::forward<Tuple>(_other))),
          second(internal::pair_piece<SecondAt>::of(
              re_std::forward<Tuple>(_other)))
    {}

    /**
     * @brief Makes a pair of two tuples, whose elements have numbers.
     *
     * @param[in,out] _first   what first is made of.
     * @param[in,out] _second  what second is made of.
     */
    template<typename...    FirstArgs,
             typename...    SecondArgs,
             std::size_t... FirstAt,
             std::size_t... SecondAt>
    RE_STD_CONSTEXPR_CPP20
    pair(
        tuple<FirstArgs...>&  _first,
        tuple<SecondArgs...>& _second,
        index_sequence<FirstAt...>,
        index_sequence<SecondAt...>
    )
        : first(static_cast<FirstArgs&&>(
              internal::pair_piece<FirstAt>::of(_first))...),
          second(static_cast<SecondArgs&&>(
              internal::pair_piece<SecondAt>::of(_second))...)
    {
        // of an empty tuple nothing is taken
        (void)_first;
        (void)_second;
    }

public:

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // -----------------------------------------------------------------
    //  assignment
    // -----------------------------------------------------------------

    /**
     * @brief Copy-assigns each member from _other.
     *
     * @param[in] _other  the pair to copy.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    pair&
    operator=(
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        typename internal::copy_param<
            pair,
            ( is_copy_assignable<T1>::value &&
              is_copy_assignable<T2>::value )>::type _other
#else
        const pair& _other
#endif
    )
    {
        first = _other.first;
        second = _other.second;

        return *this;
    }

    /**
     * @brief Copy-assigns each member from a pair of convertible types.
     *
     * @param[in] _other  the pair to copy.
     * @return *this.
     */
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    template<typename U1,
             typename U2,
             typename = typename enable_if<
                 ( is_assignable<T1&, const U1&>::value &&
                   is_assignable<T2&, const U2&>::value )>::type>
#else
    template<typename U1,
             typename U2>
#endif
    RE_STD_CONSTEXPR_CPP20
    pair&
    operator=(
        const pair<U1, U2>& _other
    )
    {
        first = _other.first;
        second = _other.second;

        return *this;
    }

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Move-assigns each member from _other; noexcept when both do not
     *        throw.
     *
     * @note    Members forward as T1&& and T2&&, as in the move constructor:
     *          what a reference member refers to is copied, not moved from.
     *
     * @param[in] _other  the pair to move from.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    pair&
    operator=(
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        typename internal::move_param<
            pair,
            ( is_move_assignable<T1>::value &&
              is_move_assignable<T2>::value )>::type _other
#else
        pair&& _other
#endif
    ) noexcept(
is_nothrow_move_assignable<T1>::value &&
is_nothrow_move_assignable<T2>::value)
    {
        first  = static_cast<T1&&>(_other.first);
        second = static_cast<T2&&>(_other.second);

        return *this;
    }

    /**
     * @brief Move-assigns each member from a pair of convertible types;
     *        noexcept when both do not throw.
     *
     * @param[in] _other  the pair to move from.
     * @return *this.
     */
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    template<typename U1,
             typename U2,
             typename = typename enable_if<
                 ( is_assignable<T1&, U1&&>::value &&
                   is_assignable<T2&, U2&&>::value )>::type>
#else
    template<typename U1,
             typename U2>
#endif
    RE_STD_CONSTEXPR_CPP20
    pair&
    operator=(
        pair<U1, U2>&& _other
    ) noexcept(
is_nothrow_assignable<T1&, U1&&>::value &&
is_nothrow_assignable<T2&, U2&&>::value)
    {
        first = static_cast<U1&&>(_other.first);
        second = static_cast<U2&&>(_other.second);

        return *this;
    }

#endif  // rvalue references

    // -----------------------------------------------------------------
    //  swap
    // -----------------------------------------------------------------

    /**
     * @brief Exchanges each member with _other's.
     *
     * @note    noexcept when neither member's swap throws, from C++11.
     *
     * @param[in,out] _other  the pair to exchange with.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        pair& _other
    ) RE_STD_NOEXCEPT_IF(
          internal::swap_exists<
              typename remove_reference<T1>::type>::nothrow &&
          internal::swap_exists<
              typename remove_reference<T2>::type>::nothrow)
    {
        internal::swap_values(first,
                              _other.first);
        internal::swap_values(second,
                              _other.second);

        return;
    }
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// pair(T1, T2)
//   guide: of what is given, by value: an array is a pointer, as in a call.
template<typename T1,
         typename T2>
pair(
    T1,
    T2
)
    -> pair<T1, T2>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

// =============================================================================
// COMPARISON OPERATORS
// =============================================================================
//
// Lexicographic ordering: (a.first, a.second) compares as a 2-tuple.

/**
 * @brief Tests whether _lhs is equal to _rhs, comparing first, then second.
 *
 * @param[in] _lhs  the left pair.
 * @param[in] _rhs  the right pair.
 * @return true when both members are equal.
 */
template<typename T1,
         typename T2>
RE_STD_CONSTEXPR
bool
operator==(
    const pair<T1, T2>& _lhs,
    const pair<T1, T2>& _rhs
)
{
    return _lhs.first == _rhs.first && _lhs.second == _rhs.second;
}

/**
 * @brief Tests whether _lhs is not equal to _rhs, comparing first, then second.
 *
 * @param[in] _lhs  the left pair.
 * @param[in] _rhs  the right pair.
 * @return true when either member differs: !(_lhs == _rhs).
 */
template<typename T1,
         typename T2>
RE_STD_CONSTEXPR
bool
operator!=(
    const pair<T1, T2>& _lhs,
    const pair<T1, T2>& _rhs
)
{
    return !(_lhs == _rhs);
}

/**
 * @brief Tests whether _lhs is less than _rhs, comparing first, then second.
 *
 * @note    Only operator< is used, so a type with only operator< works. Where
 *          a member has none, from C++20 a pair has none either, as std's.
 *
 * @param[in] _lhs  the left pair.
 * @param[in] _rhs  the right pair.
 * @return true when _lhs.first < _rhs.first, or neither first is less and
 *         _lhs.second < _rhs.second.
 */
template<typename T1,
         typename T2>
RE_STD_CONSTEXPR
bool
operator<(
    const pair<T1, T2>& _lhs,
    const pair<T1, T2>& _rhs
)
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires requires
    {
        static_cast<bool>(_lhs.first < _rhs.first);
        static_cast<bool>(_lhs.second < _rhs.second);
    }
#endif
{
    return _lhs.first < _rhs.first
        || (!(_rhs.first < _lhs.first) && _lhs.second < _rhs.second);
}

/**
 * @brief Tests whether _lhs is less than or equal to _rhs, comparing first,
 *        then second.
 *
 * @param[in] _lhs  the left pair.
 * @param[in] _rhs  the right pair.
 * @return !(_rhs < _lhs).
 */
template<typename T1,
         typename T2>
RE_STD_CONSTEXPR
bool
operator<=(
    const pair<T1, T2>& _lhs,
    const pair<T1, T2>& _rhs
)
{
    return !(_rhs < _lhs);
}

/**
 * @brief Tests whether _lhs is greater than _rhs, comparing first, then second.
 *
 * @param[in] _lhs  the left pair.
 * @param[in] _rhs  the right pair.
 * @return _rhs < _lhs.
 */
template<typename T1,
         typename T2>
RE_STD_CONSTEXPR
bool
operator>(
    const pair<T1, T2>& _lhs,
    const pair<T1, T2>& _rhs
)
{
    return _rhs < _lhs;
}

/**
 * @brief Tests whether _lhs is greater than or equal to _rhs, comparing first,
 *        then second.
 *
 * @param[in] _lhs  the left pair.
 * @param[in] _rhs  the right pair.
 * @return !(_lhs < _rhs).
 */
template<typename T1,
         typename T2>
RE_STD_CONSTEXPR
bool
operator>=(
    const pair<T1, T2>& _lhs,
    const pair<T1, T2>& _rhs
)
{
    return !(_lhs < _rhs);
}

// =============================================================================
// NON-MEMBER SWAP
// =============================================================================

/**
 * @brief Exchanges two pairs, by the member swap; found by argument-dependent
 *        lookup. Where a member cannot be swapped, one that is const for one,
 *        a pair cannot either, from C++11.
 *
 * @param[in,out] _lhs  the first pair.
 * @param[in,out] _rhs  the second pair.
 */
template<typename T1,
         typename T2>
RE_STD_CONSTEXPR_CPP20
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
typename enable_if<
    ( is_swappable<T1>::value &&
      is_swappable<T2>::value )>::type
#else
void
#endif
swap(
    pair<T1, T2>& _lhs,
    pair<T1, T2>& _rhs
) RE_STD_NOEXCEPT_IF(noexcept(_lhs.swap(_rhs)))
{
    _lhs.swap(_rhs);

    return;
}

}  // re_std


#endif  // RE_STD_UTILITY_PAIR_HPP
