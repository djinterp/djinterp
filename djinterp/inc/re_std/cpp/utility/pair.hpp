/*******************************************************************************
* djinterp [re_std]                                                     pair.hpp
*
* heterogeneous two-value aggregate:
*   Provides re_std::pair<T1, T2>, the canonical heterogeneous pair: two public
* members, first and second, its comparisons and its swap. What makes it a tuple
* of two, tuple_size, tuple_element and get, is <tuple>'s.
*
*   A CONSTRUCTOR is there only where both members can be made of what it is
* given, and is explicit where one of them would have to be asked for by name:
* a pair<int, unique_ptr<int> > is no implicit pair of an int and an int*. The
* same goes for the default constructor and for an assignment, so a trait tells
* the truth about a pair.
*
*   A pair whose members are copied and moved trivially is so itself, and from
* C++20 on it is assigned trivially too, unless a member is a reference: then a
* pair is a pair of what is referred to, and assigning to it assigns to those.
*
*   Tiered implementation:
*     C++98/03 the constructors from two values and from a pair of other types.
*     C++11+   all of C++23's: moving, the constructors from two tuples and from
*              what stands for a pair, a tuple of two, an array of two or a
*              complex number, and the assignments, those to a const pair of
*              references among them. constexpr, and noexcept where the
*              members' own are.
*     C++20+   assignment and swap are constexpr too.
*     C++23+   a pair that is no const one hands on its members as they are, not
*              as const, and {} may stand for either of two values, of which a
*              member is then moved. A reference that would be bound to what is
*              made for it alone is refused. Before C++23 each of these would
*              change what a call means that is right already.
*     C++26+   == is there only where both members have one.
*
*   piecewise_construct: from C++11 there is a constructor that takes the tag
* and two tuples, and makes each member of the elements of one, in its place:
* what can be neither copied nor moved goes into a pair so. That constructor and
* those from a tuple of two need ../tuple/pair_piecewise.hpp too, which <tuple>
* brings, and whoever has a tuple has <tuple>.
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
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PAIR
    ----
2.  COMPARISON
    ----------
3.  SWAP
    ----
*/

#ifndef RE_STD_UTILITY_PAIR_HPP
#define RE_STD_UTILITY_PAIR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "swap.hpp"          // swap, internal::swap_values

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../type_traits/enable_if.hpp"           // enable_if
    #include "../type_traits/is_copy_assignable.hpp"  // is_copy_assignable
    #include "../type_traits/is_move_assignable.hpp"  // is_move_assignable
    #include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
    #include "../type_traits/is_reference.hpp"        // is_reference
    #include "../type_traits/is_swappable.hpp"        // is_swappable
    #include "../type_traits/remove_reference.hpp"    // remove_reference
    #include "forward.hpp"                            // forward
    #include "make_integer_sequence.hpp"              // make_index_sequence
    #include "pair_param.hpp"                         // pair_from, _takes
    #include "piecewise_construct.hpp"                // the tag
    #include "special_member_param.hpp"               // copy_, move_param
    // std
    #include <cstddef>  // size_t
#endif


namespace re_std
{


//==============================================================================
// 1.  PAIR
//==============================================================================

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

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Copies a pair, member by member.
     *
     * @param[in] _other  the pair to copy.
     */
    pair(
        const pair& _other
    ) = default;

    /**
     * @brief Moves a pair, member by member: noexcept when neither throws. A
     *        member that is a reference stays bound to what it is.
     *
     * @param[in,out] _other  the pair to move from.
     */
    pair(
        pair&& _other
    ) = default;

    /**
     * @brief Makes a pair with both members value-initialized.
     */
    template<typename U1 = T1,
             typename U2 = T2,
             typename enable_if<
                 internal::pair_of_nothing<U1, U2>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    pair() noexcept(
          is_nothrow_default_constructible<T1>::value &&
          is_nothrow_default_constructible<T2>::value)
        : first(),
          second()
    {}

    /**
     * @brief As above, where a member's default constructor is explicit.
     */
    template<typename U1 = T1,
             typename U2 = T2,
             typename enable_if<
                 internal::pair_of_nothing<U1, U2>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    pair() noexcept(
          is_nothrow_default_constructible<T1>::value &&
          is_nothrow_default_constructible<T2>::value)
        : first(),
          second()
    {}

    /**
     * @brief Makes a pair copying _x and _y.
     *
     * @param[in] _x  the first value.
     * @param[in] _y  the second value.
     */
    template<typename U1 = T1,
             typename U2 = T2,
             typename enable_if<
                 internal::pair_from<U1, U2, const U1&, const U2&>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    pair(
        const T1& _x,
        const T2& _y
    ) noexcept(
          internal::pair_from_nothrow<T1, T2, const T1&, const T2&>::value)
        : first(_x),
          second(_y)
    {}

    /**
     * @brief As above, where a member's copy constructor is explicit.
     *
     * @param[in] _x  the first value.
     * @param[in] _y  the second value.
     */
    template<typename U1 = T1,
             typename U2 = T2,
             typename enable_if<
                 internal::pair_from<U1, U2, const U1&, const U2&>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    pair(
        const T1& _x,
        const T2& _y
    ) noexcept(
          internal::pair_from_nothrow<T1, T2, const T1&, const T2&>::value)
        : first(_x),
          second(_y)
    {}

    /**
     * @brief Makes a pair of two arguments, forwarding each.
     *
     * @param[in,out] _x  the first value, forwarded.
     * @param[in,out] _y  the second value, forwarded.
     */
#if RE_STD_LANG_IS_CPP23_OR_HIGHER
    template<typename U1 = T1,
             typename U2 = T2,
             typename enable_if<
                 internal::pair_from<T1, T2, U1&&, U2&&>::implicitly,
                 int>::type = 0>
#else
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_from<T1, T2, U1&&, U2&&>::implicitly,
                 int>::type = 0>
#endif
    RE_STD_CONSTEXPR
    pair(
        U1&& _x,
        U2&& _y
    ) noexcept(
          internal::pair_from_nothrow<T1, T2, U1&&, U2&&>::value)
        : first(re_std::forward<U1>(_x)),
          second(re_std::forward<U2>(_y))
    {}

    /**
     * @brief As above, where a member is made only by an explicit constructor.
     *
     * @param[in,out] _x  the first value, forwarded.
     * @param[in,out] _y  the second value, forwarded.
     */
#if RE_STD_LANG_IS_CPP23_OR_HIGHER
    template<typename U1 = T1,
             typename U2 = T2,
             typename enable_if<
                 internal::pair_from<T1, T2, U1&&, U2&&>::explicitly,
                 int>::type = 0>
#else
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_from<T1, T2, U1&&, U2&&>::explicitly,
                 int>::type = 0>
#endif
    RE_STD_CONSTEXPR explicit
    pair(
        U1&& _x,
        U2&& _y
    ) noexcept(
          internal::pair_from_nothrow<T1, T2, U1&&, U2&&>::value)
        : first(re_std::forward<U1>(_x)),
          second(re_std::forward<U2>(_y))
    {}

#if RE_STD_LANG_IS_CPP23_OR_HIGHER

    /**
     * @brief Refuses two arguments of which one would be made into something
     *        else for a member that is a reference, and be gone when the pair
     *        is there.
     *
     * @param[in] _x  the first value.
     * @param[in] _y  the second value.
     */
    template<typename U1 = T1,
             typename U2 = T2,
             typename enable_if<
                 internal::pair_from<T1, T2, U1&&, U2&&>::dangles,
                 int>::type = 0>
    pair(
        U1&& _x,
        U2&& _y
    ) = delete;

#endif  // RE_STD_LANG_IS_CPP23_OR_HIGHER

    /**
     * @brief Makes a pair of a pair of other types, copying each member.
     *
     * @param[in] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_from<T1, T2, const U1&, const U2&>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    pair(
        const pair<U1, U2>& _other
    ) noexcept(
          internal::pair_from_nothrow<T1, T2, const U1&, const U2&>::value)
        : first(_other.first),
          second(_other.second)
    {}

    /**
     * @brief As above, where a member is made only by an explicit constructor.
     *
     * @param[in] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_from<T1, T2, const U1&, const U2&>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    pair(
        const pair<U1, U2>& _other
    ) noexcept(
          internal::pair_from_nothrow<T1, T2, const U1&, const U2&>::value)
        : first(_other.first),
          second(_other.second)
    {}

    /**
     * @brief Makes a pair of a pair of other types, moving each member, or
     *        passing it on if it is a reference.
     *
     * @param[in,out] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_from<T1, T2, U1&&, U2&&>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    pair(
        pair<U1, U2>&& _other
    ) noexcept(
          internal::pair_from_nothrow<T1, T2, U1&&, U2&&>::value)
        : first(static_cast<U1&&>(_other.first)),
          second(static_cast<U2&&>(_other.second))
    {}

    /**
     * @brief As above, where a member is made only by an explicit constructor.
     *
     * @param[in,out] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_from<T1, T2, U1&&, U2&&>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    pair(
        pair<U1, U2>&& _other
    ) noexcept(
          internal::pair_from_nothrow<T1, T2, U1&&, U2&&>::value)
        : first(static_cast<U1&&>(_other.first)),
          second(static_cast<U2&&>(_other.second))
    {}

    /**
     * @brief Makes a pair of a pair that is not const, passing on each member
     *        as it is: a pair of references to what a pair has is made so
     *        (C++23). Below C++23 it is there where nothing else makes one.
     *
     * @param[in,out] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_from_lvalue<T1, T2, U1, U2>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    pair(
        pair<U1, U2>& _other
    ) noexcept(
          internal::pair_from_nothrow<T1, T2, U1&, U2&>::value)
        : first(_other.first),
          second(_other.second)
    {}

    /**
     * @brief As above, where a member is made only by an explicit constructor.
     *
     * @param[in,out] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_from_lvalue<T1, T2, U1, U2>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    pair(
        pair<U1, U2>& _other
    ) noexcept(
          internal::pair_from_nothrow<T1, T2, U1&, U2&>::value)
        : first(_other.first),
          second(_other.second)
    {}

#if RE_STD_LANG_IS_CPP23_OR_HIGHER

    /**
     * @brief Makes a pair of a const pair that is given away, passing on each
     *        member as a const rvalue (C++23).
     *
     * @param[in] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_from<
                     T1,
                     T2,
                     const U1&&,
                     const U2&&>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    pair(
        const pair<U1, U2>&& _other
    ) noexcept(
          internal::pair_from_nothrow<T1, T2, const U1&&, const U2&&>::value)
        : first(static_cast<const U1&&>(_other.first)),
          second(static_cast<const U2&&>(_other.second))
    {}

    /**
     * @brief As above, where a member is made only by an explicit constructor.
     *
     * @param[in] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_from<
                     T1,
                     T2,
                     const U1&&,
                     const U2&&>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    pair(
        const pair<U1, U2>&& _other
    ) noexcept(
          internal::pair_from_nothrow<T1, T2, const U1&&, const U2&&>::value)
        : first(static_cast<const U1&&>(_other.first)),
          second(static_cast<const U2&&>(_other.second))
    {}

#endif  // RE_STD_LANG_IS_CPP23_OR_HIGHER

    /**
     * @brief Makes a pair of what stands for one, a tuple of two, an array of
     *        two or a complex number, passing on each of its parts (C++23).
     *
     * @note    A tuple needs ../tuple/pair_piecewise.hpp.
     *
     * @param[in,out] _like  the tuple, array or number, forwarded.
     */
    template<typename Like,
             typename enable_if<
                 internal::pair_from_like<T1, T2, Like>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    pair(
        Like&& _like
    )
        : first(internal::pair_like_of<Like>::template part<0>(
              re_std::forward<Like>(_like))),
          second(internal::pair_like_of<Like>::template part<1>(
              re_std::forward<Like>(_like)))
    {}

    /**
     * @brief As above, where a member is made only by an explicit constructor.
     *
     * @param[in,out] _like  the tuple, array or number, forwarded.
     */
    template<typename Like,
             typename enable_if<
                 internal::pair_from_like<T1, T2, Like>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    pair(
        Like&& _like
    )
        : first(internal::pair_like_of<Like>::template part<0>(
              re_std::forward<Like>(_like))),
          second(internal::pair_like_of<Like>::template part<1>(
              re_std::forward<Like>(_like)))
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

#else  // C++98

    /**
     * @brief Makes a pair with both members value-initialized.
     */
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
    pair(
        const T1& _x,
        const T2& _y
    )
        : first(_x),
          second(_y)
    {}

    /**
     * @brief Makes a pair of a pair of other types, copying each member.
     *
     * @param[in] _other  the pair.
     */
    template<typename U1,
             typename U2>
    pair(
        const pair<U1, U2>& _other
    )
        : first(_other.first),
          second(_other.second)
    {}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // -----------------------------------------------------------------
    //  assignment
    // -----------------------------------------------------------------

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

private:
    // m_copies, m_moves
    //   constant: whether both members can be assigned a copy, and whether both
    // can be moved to.
    static const bool m_copies = ( (is_copy_assignable<T1>::value) &&
                                   (is_copy_assignable<T2>::value) );
    static const bool m_moves  = ( (is_move_assignable<T1>::value) &&
                                   (is_move_assignable<T2>::value) );

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // m_plain
    //   constant: whether the assignments the language makes will do, which are
    // trivial where the members' are: they will unless a member is a reference.
    // Below C++20 a class cannot choose.
    static const bool m_plain = ( (!is_reference<T1>::value) &&
                                  (!is_reference<T2>::value) );

public:

    /**
     * @brief Copy-assigns each member.
     *
     * @param[in] _other  the pair to copy.
     * @return *this.
     */
    pair&
    operator=(
        const pair& _other
    )
    requires (m_plain && m_copies) = default;

    /**
     * @brief Copy-assigns each member, through it if it is a reference.
     *
     * @param[in] _other  the pair to copy.
     * @return *this.
     */
    constexpr
    pair&
    operator=(
        const pair& _other
    ) noexcept(internal::pair_takes<T1&, T2&, const T1&, const T2&>::nothrow)
    requires (!m_plain && m_copies)
    {
        first  = _other.first;
        second = _other.second;

        return *this;
    }

    /**
     * @brief Move-assigns each member.
     *
     * @param[in,out] _other  the pair to move from.
     * @return *this.
     */
    pair&
    operator=(
        pair&& _other
    )
    requires (m_plain && m_moves) = default;

    /**
     * @brief Move-assigns each member, through it if it is a reference.
     *
     * @param[in,out] _other  the pair to move from.
     * @return *this.
     */
    constexpr
    pair&
    operator=(
        pair&& _other
    ) noexcept(internal::pair_takes<T1&, T2&, T1&&, T2&&>::nothrow)
    requires (!m_plain && m_moves)
    {
        first  = static_cast<T1&&>(_other.first);
        second = static_cast<T2&&>(_other.second);

        return *this;
    }

#else

public:

    /**
     * @brief Copy-assigns each member, through it if it is a reference.
     *
     * @param[in] _other  the pair to copy.
     * @return *this.
     */
    pair&
    operator=(
        typename internal::copy_param<pair, m_copies>::type _other
    ) noexcept(internal::pair_takes<T1&, T2&, const T1&, const T2&>::nothrow)
    {
        first  = _other.first;
        second = _other.second;

        return *this;
    }

    /**
     * @brief Move-assigns each member, through it if it is a reference.
     *
     * @param[in,out] _other  the pair to move from.
     * @return *this.
     */
    pair&
    operator=(
        typename internal::move_param<pair, m_moves>::type _other
    ) noexcept(internal::pair_takes<T1&, T2&, T1&&, T2&&>::nothrow)
    {
        first  = static_cast<T1&&>(_other.first);
        second = static_cast<T2&&>(_other.second);

        return *this;
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Copy-assigns to a const pair, whose members can be assigned to
     *        though it is const, as references can (C++23).
     *
     * @param[in] _other  the pair to copy.
     * @return *this.
     */
    template<typename U1 = T1,
             typename U2 = T2,
             typename enable_if<
                 internal::pair_takes<
                     const U1&,
                     const U2&,
                     const U1&,
                     const U2&>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    const pair&
    operator=(
        const pair& _other
    ) const
    {
        first  = _other.first;
        second = _other.second;

        return *this;
    }

    /**
     * @brief Move-assigns to a const pair (C++23).
     *
     * @param[in,out] _other  the pair to move from.
     * @return *this.
     */
    template<typename U1 = T1,
             typename U2 = T2,
             typename enable_if<
                 internal::pair_takes<
                     const U1&,
                     const U2&,
                     U1&&,
                     U2&&>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    const pair&
    operator=(
        pair&& _other
    ) const
    {
        first  = static_cast<T1&&>(_other.first);
        second = static_cast<T2&&>(_other.second);

        return *this;
    }

    /**
     * @brief Copy-assigns each member from a pair of other types.
     *
     * @param[in] _other  the pair to copy.
     * @return *this.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_takes<T1&, T2&, const U1&, const U2&>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    pair&
    operator=(
        const pair<U1, U2>& _other
    ) noexcept(
          internal::pair_takes<T1&, T2&, const U1&, const U2&>::nothrow)
    {
        first  = _other.first;
        second = _other.second;

        return *this;
    }

    /**
     * @brief Move-assigns each member from a pair of other types, or passes it
     *        on if it is a reference.
     *
     * @param[in,out] _other  the pair to move from.
     * @return *this.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_takes<T1&, T2&, U1&&, U2&&>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    pair&
    operator=(
        pair<U1, U2>&& _other
    ) noexcept(
          internal::pair_takes<T1&, T2&, U1&&, U2&&>::nothrow)
    {
        first  = static_cast<U1&&>(_other.first);
        second = static_cast<U2&&>(_other.second);

        return *this;
    }

    /**
     * @brief Copy-assigns to a const pair from a pair of other types (C++23).
     *
     * @param[in] _other  the pair to copy.
     * @return *this.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_takes<
                     const T1&,
                     const T2&,
                     const U1&,
                     const U2&>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    const pair&
    operator=(
        const pair<U1, U2>& _other
    ) const
    {
        first  = _other.first;
        second = _other.second;

        return *this;
    }

    /**
     * @brief Move-assigns to a const pair from a pair of other types (C++23).
     *
     * @param[in,out] _other  the pair to move from.
     * @return *this.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::pair_takes<
                     const T1&,
                     const T2&,
                     U1&&,
                     U2&&>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    const pair&
    operator=(
        pair<U1, U2>&& _other
    ) const
    {
        first  = static_cast<U1&&>(_other.first);
        second = static_cast<U2&&>(_other.second);

        return *this;
    }

    /**
     * @brief Assigns each member from what stands for a pair, a tuple of two,
     *        an array of two or a complex number (C++23).
     *
     * @note    A tuple needs ../tuple/pair_piecewise.hpp.
     *
     * @param[in,out] _like  the tuple, array or number, forwarded.
     * @return *this.
     */
    template<typename Like,
             typename enable_if<
                 internal::pair_takes_like<T1&, T2&, Like>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    pair&
    operator=(
        Like&& _like
    )
    {
        typedef internal::pair_like_of<Like> like;

        first  = like::template part<0>(re_std::forward<Like>(_like));
        second = like::template part<1>(re_std::forward<Like>(_like));

        return *this;
    }

    /**
     * @brief Assigns to a const pair from what stands for a pair (C++23).
     *
     * @param[in,out] _like  the tuple, array or number, forwarded.
     * @return *this.
     */
    template<typename Like,
             typename enable_if<
                 internal::pair_takes_like<const T1&, const T2&, Like>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    const pair&
    operator=(
        Like&& _like
    ) const
    {
        typedef internal::pair_like_of<Like> like;

        first  = like::template part<0>(re_std::forward<Like>(_like));
        second = like::template part<1>(re_std::forward<Like>(_like));

        return *this;
    }

#else  // C++98: a pair of other types is made into one of these first

    /**
     * @brief Copy-assigns each member, through it if it is a reference.
     *
     * @param[in] _other  the pair to copy.
     * @return *this.
     */
    pair&
    operator=(
        const pair& _other
    )
    {
        first  = _other.first;
        second = _other.second;

        return *this;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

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

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Exchanges each member with _other's, in a const pair whose members
     *        can be swapped though it is const, as references can (C++23).
     *
     * @note    noexcept when neither member's swap throws.
     *
     * @param[in] _other  the pair to exchange with.
     */
    template<typename U1 = T1,
             typename U2 = T2,
             typename enable_if<
                 ( is_swappable<const U1>::value &&
                   is_swappable<const U2>::value ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        const pair& _other
    ) const noexcept(
          internal::swap_exists<
              typename remove_reference<const T1>::type>::nothrow &&
          internal::swap_exists<
              typename remove_reference<const T2>::type>::nothrow)
    {
        internal::swap_values(first,
                              _other.first);
        internal::swap_values(second,
                              _other.second);

        return;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER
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


//==============================================================================
// 2.  COMPARISON
//==============================================================================
//
// Lexicographic ordering: (a.first, a.second) compares as a 2-tuple. The two
// pairs need not be of the same types, only their members comparable.

/**
 * @brief Tests whether _lhs is equal to _rhs, comparing first, then second.
 *
 * @note    Where a member has no ==, from C++26 a pair has none either, as
 *          std's.
 *
 * @param[in] _lhs  the left pair.
 * @param[in] _rhs  the right pair.
 * @return true when both members are equal.
 */
template<typename T1,
         typename T2,
         typename U1,
         typename U2>
RE_STD_CONSTEXPR
bool
operator==(
    const pair<T1, T2>& _lhs,
    const pair<U1, U2>& _rhs
)
#if RE_STD_LANG_IS_CPP26_OR_HIGHER
    requires requires
    {
        static_cast<bool>(_lhs.first == _rhs.first);
        static_cast<bool>(_lhs.second == _rhs.second);
    }
#endif
{
    return ( (_lhs.first == _rhs.first) &&
             (_lhs.second == _rhs.second) );
}

/**
 * @brief Tests whether _lhs is not equal to _rhs, comparing first, then second.
 *
 * @param[in] _lhs  the left pair.
 * @param[in] _rhs  the right pair.
 * @return true when either member differs: !(_lhs == _rhs).
 */
template<typename T1,
         typename T2,
         typename U1,
         typename U2>
RE_STD_CONSTEXPR
bool
operator!=(
    const pair<T1, T2>& _lhs,
    const pair<U1, U2>& _rhs
)
#if RE_STD_LANG_IS_CPP26_OR_HIGHER
    requires requires { _lhs == _rhs; }
#endif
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
         typename T2,
         typename U1,
         typename U2>
RE_STD_CONSTEXPR
bool
operator<(
    const pair<T1, T2>& _lhs,
    const pair<U1, U2>& _rhs
)
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires requires
    {
        static_cast<bool>(_lhs.first < _rhs.first);
        static_cast<bool>(_rhs.first < _lhs.first);
        static_cast<bool>(_lhs.second < _rhs.second);
    }
#endif
{
    return ( (_lhs.first < _rhs.first) ||
             ( (!(_rhs.first < _lhs.first)) &&
               (_lhs.second < _rhs.second) ) );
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
         typename T2,
         typename U1,
         typename U2>
RE_STD_CONSTEXPR
bool
operator<=(
    const pair<T1, T2>& _lhs,
    const pair<U1, U2>& _rhs
)
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires requires { _rhs < _lhs; }
#endif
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
         typename T2,
         typename U1,
         typename U2>
RE_STD_CONSTEXPR
bool
operator>(
    const pair<T1, T2>& _lhs,
    const pair<U1, U2>& _rhs
)
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires requires { _rhs < _lhs; }
#endif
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
         typename T2,
         typename U1,
         typename U2>
RE_STD_CONSTEXPR
bool
operator>=(
    const pair<T1, T2>& _lhs,
    const pair<U1, U2>& _rhs
)
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires requires { _lhs < _rhs; }
#endif
{
    return !(_lhs < _rhs);
}


//==============================================================================
// 3.  SWAP
//==============================================================================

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

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

/**
 * @brief Exchanges what two const pairs hold, where their members can be
 *        swapped though they are const, as references can (C++23).
 *
 * @param[in] _lhs  the first pair.
 * @param[in] _rhs  the second pair.
 */
template<typename T1,
         typename T2>
RE_STD_CONSTEXPR_CPP20
typename enable_if<
    ( is_swappable<const T1>::value &&
      is_swappable<const T2>::value )>::type
swap(
    const pair<T1, T2>& _lhs,
    const pair<T1, T2>& _rhs
) RE_STD_NOEXCEPT_IF(noexcept(_lhs.swap(_rhs)))
{
    _lhs.swap(_rhs);

    return;
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_UTILITY_PAIR_HPP
