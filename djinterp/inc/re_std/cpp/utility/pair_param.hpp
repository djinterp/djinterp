/*******************************************************************************
* djinterp [re_std]                                               pair_param.hpp
*
* pair_param support header:
*   What pair asks of the things it is made of or assigned. The standard has a
* constructor of a pair only where both of its members can be made, and makes it
* explicit where one of them cannot be made without being asked for by name;
* internal::pair_of_nothing, pair_from and pair_from_like say which it is.
*
*   A CONSTRUCTOR IS THERE TWICE, once explicit and once not, and of the two at
* most one can be called. explicit(bool), which would do with one, is C++20's.
*
*   WHAT STANDS FOR A PAIR, as std has it from C++23, is a tuple of two, an
* array of two or a complex number: internal::pair_like says so, and gives the
* two parts. An array has them itself; those of a tuple come from
* ../tuple/pair_piecewise.hpp, and those of a complex number from
* ../complex/complex_get.hpp, which <tuple> and <complex> bring.
*
* HOW TO USE
* ----------
*   Include this header where a class template is made as a pair is. It is part
* of re_std's own workings, not of <utility>.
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
* path:      /inc/re_std/cpp/utility/pair_param.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HOW A MEMBER IS MADE AND GIVEN
    ------------------------------
2.  WHAT MAKES BOTH MEMBERS
    -----------------------
3.  WHAT STANDS FOR A PAIR
    ----------------------
*/

#ifndef RE_STD_UTILITY_PAIR_PARAM_HPP
#define RE_STD_UTILITY_PAIR_PARAM_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP23_OR_HIGHER
    // re_std
    #include "../type_traits/reference_constructs_from_temporary.hpp"  // trait
#endif

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../type_traits/false_type.hpp"                // false_type
    #include "../type_traits/is_assignable.hpp"             // is_assignable
    #include "../type_traits/is_constructible.hpp"          // the trait
    #include "../type_traits/is_convertible.hpp"            // is_convertible
    #include "../type_traits/is_default_constructible.hpp"  // the trait
    #include "../type_traits/is_nothrow_assignable.hpp"     // the trait
    #include "../type_traits/is_nothrow_constructible.hpp"  // the trait
    #include "../type_traits/remove_cvref.hpp"              // remove_cvref
    #include "../type_traits/true_type.hpp"                 // true_type
    #include "./forward.hpp"                                // forward
    // std
    #include <cstddef>  // size_t


namespace re_std
{

template<typename... Types>
class tuple;  // tuple.hpp's; complete wherever a pair is made of two

template<typename    Type,
         std::size_t Size>
struct array;  // array.hpp's

template<typename Type>
class complex;  // complex.hpp's

namespace internal
{


//==============================================================================
// 1.  HOW A MEMBER IS MADE AND GIVEN
//==============================================================================

    // made_of_braces
    //   trait: whether {} makes a Type that has a default constructor: it does
    // unless that is explicit.
    template<typename Type>
    struct made_of_braces
    {
    private:
        template<typename Other>
        static
        void
        m_take(
            const Other& _other
        );

        template<typename Other>
        static
        true_type
        m_test(
            decltype(m_take<Other>({}))*
        );

        template<typename Other>
        static
        false_type
        m_test(
            ...
        );

    public:
        // value
        //   constant: whether it does.
        static const bool value = decltype(m_test<Type>(nullptr))::value;
    };

    // given_with
    //   trait: how a member that is a Type is given where what it is a member
    // of is given as a Holder, a reference: as get gives it.
    template<typename Holder,
             typename Type>
    struct given_with;

    // given_with<Holder&, Type>
    //   trait: of an lvalue.
    template<typename Holder,
             typename Type>
    struct given_with<Holder&, Type>
    {
        // type
        //   type: how it is given.
        typedef Type& type;
    };

    // given_with<const Holder&, Type>
    //   trait: of a const lvalue.
    template<typename Holder,
             typename Type>
    struct given_with<const Holder&, Type>
    {
        // type
        //   type: how it is given.
        typedef const Type& type;
    };

    // given_with<Holder&&, Type>
    //   trait: of an rvalue. A member that is a reference stays what it is.
    template<typename Holder,
             typename Type>
    struct given_with<Holder&&, Type>
    {
        // type
        //   type: how it is given.
        typedef Type&& type;
    };

    // given_with<const Holder&&, Type>
    //   trait: of a const rvalue.
    template<typename Holder,
             typename Type>
    struct given_with<const Holder&&, Type>
    {
        // type
        //   type: how it is given.
        typedef const Type&& type;
    };

    // member_dangles
    //   trait: whether a member that is a Type, a reference, would be bound to
    // what is made of a From for it alone, and be left behind. From C++23, as
    // std's, and where the compiler can tell.
    template<typename Type,
             typename From>
    struct member_dangles
    {
        // value
        //   constant: whether it would.
#if ( RE_STD_LANG_IS_CPP23_OR_HIGHER &&                                        \
      RE_STD_HAS_REFERENCE_CONSTRUCTS_FROM_TEMPORARY )
        static const bool value =
            reference_constructs_from_temporary<Type, From>::value;
#else
        static const bool value = false;
#endif
    };


//==============================================================================
// 2.  WHAT MAKES BOTH MEMBERS
//==============================================================================

    // pair_of_nothing
    //   trait: whether a T1 and a T2 can be made of nothing, and how: here one
    // of them cannot.
    template<typename T1,
             typename T2,
             bool     CanBe = ( (is_default_constructible<T1>::value) &&
                                (is_default_constructible<T2>::value) )>
    struct pair_of_nothing
    {
        // implicitly, explicitly
        //   constant: whether both can, and {} is enough for them; and whether
        // both can, and it is not.
        static const bool implicitly = false;
        static const bool explicitly = false;
    };

    // pair_of_nothing<T1, T2, true>
    //   trait: both can.
    template<typename T1,
             typename T2>
    struct pair_of_nothing<T1, T2, true>
    {
        // implicitly, explicitly
        //   constant: as above.
        static const bool implicitly = ( (made_of_braces<T1>::value) &&
                                         (made_of_braces<T2>::value) );
        static const bool explicitly = !implicitly;
    };

    // pair_from
    //   trait: whether a From1 makes a T1 and a From2 a T2, and how: here one
    // of them does not.
    template<typename T1,
             typename T2,
             typename From1,
             typename From2,
             bool     CanBe = ( (is_constructible<T1, From1>::value) &&
                                (is_constructible<T2, From2>::value) )>
    struct pair_from
    {
        // implicitly, explicitly
        //   constant: whether both do, by a conversion; and whether both do,
        // but one of them only by a constructor called by name.
        static const bool implicitly = false;
        static const bool explicitly = false;

        // dangles
        //   constant: whether both do, but a member would be left behind.
        static const bool dangles    = false;
    };

    // pair_from<T1, T2, From1, From2, true>
    //   trait: both do.
    template<typename T1,
             typename T2,
             typename From1,
             typename From2>
    struct pair_from<T1, T2, From1, From2, true>
    {
        // dangles, implicitly, explicitly
        //   constant: as above.
        static const bool dangles    = ( (member_dangles<T1, From1>::value) ||
                                         (member_dangles<T2, From2>::value) );
        static const bool implicitly = ( (!dangles)                          &&
                                         (is_convertible<From1, T1>::value)  &&
                                         (is_convertible<From2, T2>::value) );
        static const bool explicitly = ( (!dangles) &&
                                         (!implicitly) );
    };

    // pair_from_lvalue
    //   trait: pair_from, of the members of a pair of the two that is not const
    // and is given as it is. Below C++23, where std passes them on as const,
    // only where they make nothing so: then no call means another thing than it
    // did, and a pair of references is made of what it refers to.
    template<typename T1,
             typename T2,
             typename U1,
             typename U2,
             bool     IsNew = ( (RE_STD_LANG_IS_CPP23_OR_HIGHER) ||
                                ( (!pair_from<T1,
                                              T2,
                                              const U1&,
                                              const U2&>::implicitly) &&
                                  (!pair_from<T1,
                                              T2,
                                              const U1&,
                                              const U2&>::explicitly) ) )>
    struct pair_from_lvalue
        : pair_from<T1, T2, U1&, U2&>
    {};

    // pair_from_lvalue<T1, T2, U1, U2, false>
    //   trait: a const one makes it.
    template<typename T1,
             typename T2,
             typename U1,
             typename U2>
    struct pair_from_lvalue<T1, T2, U1, U2, false>
        : pair_from<T1, T2, U1&, U2&, false>
    {};

    // pair_from_nothrow
    //   trait: whether neither of the two throws.
    template<typename T1,
             typename T2,
             typename From1,
             typename From2>
    struct pair_from_nothrow
    {
        // value
        //   constant: whether neither does.
        static const bool value =
            ( (is_nothrow_constructible<T1, From1>::value) &&
              (is_nothrow_constructible<T2, From2>::value) );
    };

    // pair_takes
    //   trait: whether a T1 can be assigned a From1 and a T2 a From2, all of
    // them references, and whether neither throws.
    template<typename T1,
             typename T2,
             typename From1,
             typename From2>
    struct pair_takes
    {
        // value, nothrow
        //   constant: whether they can be, and whether neither throws.
        static const bool value   =
            ( (is_assignable<T1, From1>::value) &&
              (is_assignable<T2, From2>::value) );
        static const bool nothrow =
            ( (is_nothrow_assignable<T1, From1>::value) &&
              (is_nothrow_assignable<T2, From2>::value) );
    };


//==============================================================================
// 3.  WHAT STANDS FOR A PAIR
//==============================================================================

    // pair_piece, complex_piece
    //   struct: gives a part of a tuple, and of a complex number, by where it
    // stands. What they are stands in ../tuple/pair_piecewise.hpp and in
    // ../complex/complex_get.hpp: include those, or <tuple> and <complex>.
    template<std::size_t At>
    struct pair_piece;

    template<std::size_t At>
    struct complex_piece;

    // pair_like
    //   trait: whether Type stands for a pair, and its two parts: here not.
    template<typename Type>
    struct pair_like
    {
        // value
        //   constant: whether it does.
        static const bool value = false;
    };

    // pair_like<tuple<T1, T2> >
    //   trait: a tuple of two.
    template<typename T1,
             typename T2>
    struct pair_like<tuple<T1, T2> >
    {
        // value
        //   constant: it does.
        static const bool value = true;

        // first_type, second_type
        //   type: what its parts are.
        typedef T1 first_type;
        typedef T2 second_type;

        /**
         * @brief Gives one of its parts.
         *
         * @param[in,out] _like  the tuple, forwarded.
         * @return the part, as get gives it.
         */
        template<std::size_t At,
                 typename    Like>
        static RE_STD_CONSTEXPR
        auto
        part(
            Like&& _like
        ) RE_STD_NOEXCEPT
            -> decltype(pair_piece<At>::of(re_std::forward<Like>(_like)))
        {
            return pair_piece<At>::of(re_std::forward<Like>(_like));
        }
    };

    // pair_like<array<Type, 2> >
    //   trait: an array of two.
    template<typename Type>
    struct pair_like<array<Type, 2> >
    {
        // value
        //   constant: it does.
        static const bool value = true;

        // first_type, second_type
        //   type: what its parts are.
        typedef Type first_type;
        typedef Type second_type;

        /**
         * @brief Gives one of its parts.
         *
         * @param[in,out] _like  the array, forwarded.
         * @return the part, as get gives it.
         */
        template<std::size_t At,
                 typename    Like>
        static RE_STD_CONSTEXPR
        typename given_with<Like&&, Type>::type
        part(
            Like&& _like
        ) RE_STD_NOEXCEPT
        {
            return static_cast<typename given_with<Like&&, Type>::type>(
                _like.m_elems[At]);
        }
    };

    // pair_like<complex<Type> >
    //   trait: a complex number, which has a real part and an imaginary one.
    template<typename Type>
    struct pair_like<complex<Type> >
    {
        // value
        //   constant: it does.
        static const bool value = true;

        // first_type, second_type
        //   type: what its parts are.
        typedef Type first_type;
        typedef Type second_type;

        /**
         * @brief Gives one of its parts.
         *
         * @param[in,out] _like  the number, forwarded.
         * @return the part, as get gives it.
         */
        template<std::size_t At,
                 typename    Like>
        static RE_STD_CONSTEXPR
        auto
        part(
            Like&& _like
        ) RE_STD_NOEXCEPT
            -> decltype(complex_piece<At>::of(re_std::forward<Like>(_like)))
        {
            return complex_piece<At>::of(re_std::forward<Like>(_like));
        }
    };

    // pair_like_of
    //   trait: pair_like of what a Like&& refers to.
    template<typename Like>
    struct pair_like_of
        : pair_like<typename remove_cvref<Like>::type>
    {};

    // pair_from_like
    //   trait: pair_from of the two parts of a Like&& that stands for a pair:
    // here it does not.
    template<typename T1,
             typename T2,
             typename Like,
             bool     IsLike = pair_like_of<Like>::value>
    struct pair_from_like
    {
        // implicitly, explicitly
        //   constant: as pair_from's.
        static const bool implicitly = false;
        static const bool explicitly = false;
    };

    // pair_from_like<T1, T2, Like, true>
    //   trait: it does.
    template<typename T1,
             typename T2,
             typename Like>
    struct pair_from_like<T1, T2, Like, true>
        : pair_from<
              T1,
              T2,
              typename given_with<
                  Like&&,
                  typename pair_like_of<Like>::first_type>::type,
              typename given_with<
                  Like&&,
                  typename pair_like_of<Like>::second_type>::type>
    {};

    // pair_takes_like
    //   trait: pair_takes of the two parts of a Like&& that stands for a pair:
    // here it does not.
    template<typename T1,
             typename T2,
             typename Like,
             bool     IsLike = pair_like_of<Like>::value>
    struct pair_takes_like
    {
        // value
        //   constant: as pair_takes's.
        static const bool value = false;
    };

    // pair_takes_like<T1, T2, Like, true>
    //   trait: it does.
    template<typename T1,
             typename T2,
             typename Like>
    struct pair_takes_like<T1, T2, Like, true>
        : pair_takes<
              T1,
              T2,
              typename given_with<
                  Like&&,
                  typename pair_like_of<Like>::first_type>::type,
              typename given_with<
                  Like&&,
                  typename pair_like_of<Like>::second_type>::type>
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_UTILITY_PAIR_PARAM_HPP
