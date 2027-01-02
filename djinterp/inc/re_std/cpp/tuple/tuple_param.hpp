/*******************************************************************************
* djinterp [re_std]                                              tuple_param.hpp
*
* tuple_param support header:
*   What tuple asks of the things it is made of or assigned, as
* ../utility/pair_param.hpp has it for pair. The standard has a constructor of a
* tuple only where all of its elements can be made, and makes it explicit where
* one of them cannot be made without being asked for by name;
* internal::tuple_of_nothing and internal::tuple_from say which it is.
*
*   A TUPLE OF ONE can be taken for its element, and its element for it:
* internal::tuple_is_direct and internal::tuple_is_apart say which is meant.
*
*   WHAT STANDS FOR A TUPLE, as std has it from C++23, is a pair, an array or a
* complex number: internal::tuple_like says so, and gives its parts.
*
* HOW TO USE
* ----------
*   Include this header where a class template is made as a tuple is. It is part
* of re_std's own workings, not of <tuple>.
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
* path:      /inc/re_std/cpp/tuple/tuple_param.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LISTS
    -----
2.  WHAT MAKES ALL ELEMENTS
    -----------------------
3.  WHAT IS MEANT
    -------------
4.  WHAT STANDS FOR A TUPLE
    -----------------------
*/

#ifndef RE_STD_TUPLE_PARAM_HPP
#define RE_STD_TUPLE_PARAM_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../memory/allocator_arg.hpp"           // allocator_arg_t
    #include "../type_traits/disjunction.hpp"        // disjunction
    #include "../type_traits/enable_if.hpp"          // enable_if
    #include "../type_traits/false_type.hpp"         // false_type
    #include "../type_traits/integral_constant.hpp"  // integral_constant
    #include "../type_traits/is_same.hpp"            // is_same
    #include "../type_traits/is_swappable.hpp"       // is_swappable
    #include "../type_traits/negation.hpp"           // negation
    #include "../type_traits/remove_cvref.hpp"       // remove_cvref
    #include "../type_traits/remove_reference.hpp"   // remove_reference
    #include "../type_traits/true_type.hpp"          // true_type
    #include "../utility/forward.hpp"                // forward
    #include "../utility/make_integer_sequence.hpp"  // make_index_sequence
    #include "../utility/pair_param.hpp"             // made_of_braces, ...
    #include "../utility/swap.hpp"                   // swap_exists
    // std
    #include <cstddef>  // size_t


namespace re_std
{

template<typename T1,
         typename T2>
struct pair;  // pair.hpp's; complete wherever a tuple is made of one

namespace internal
{


//==============================================================================
// 1.  LISTS
//==============================================================================

    // tuple_types
    //   struct: a list of types.
    template<typename... Types>
    struct tuple_types
    {};

    // tuple_first
    //   trait: the first of some types.
    template<typename    Type,
             typename... Others>
    struct tuple_first
    {
        // type
        //   type: that.
        typedef Type type;
    };

    /**
     * @brief Declared only, for decltype: taken where every trait is true. They
     *        are asked in their order, and none behind one that is not.
     *
     * @return true, as a type.
     */
    template<typename... Traits>
    typename tuple_first<
        true_type,
        typename enable_if<static_cast<bool>(Traits::value)>::type...>::type
    tuple_all_test(
        int
    );

    /**
     * @brief Declared only, for decltype: taken otherwise.
     *
     * @return false, as a type.
     */
    template<typename... Traits>
    false_type
    tuple_all_test(
        ...
    );

    // tuple_all
    //   trait: whether all of the traits are true; one that need not be asked
    // is not, for asking could stop the compiler.
    template<typename... Traits>
    struct tuple_all
        : decltype(internal::tuple_all_test<Traits...>(0))
    {};


//==============================================================================
// 2.  WHAT MAKES ALL ELEMENTS
//==============================================================================

    // tuple_of_nothing_if
    //   trait: tuple_of_nothing, where it is known whether each element can be
    // made: here one cannot.
    template<bool        CanBe,
             typename... Types>
    struct tuple_of_nothing_if
    {
        // implicitly, explicitly
        //   constant: whether all can, and {} is enough for them; and whether
        // all can, and it is not.
        static const bool implicitly = false;
        static const bool explicitly = false;
    };

    // tuple_of_nothing_if<true, Types...>
    //   trait: each can.
    template<typename... Types>
    struct tuple_of_nothing_if<true, Types...>
    {
        // implicitly, explicitly
        //   constant: as above.
        static const bool implicitly =
            tuple_all<made_of_braces<Types>...>::value;
        static const bool explicitly = !implicitly;
    };

    // tuple_of_nothing_each
    //   trait: tuple_of_nothing, unless it is not asked: here it is not.
    template<bool        IsAsked,
             typename... Types>
    struct tuple_of_nothing_each
        : tuple_of_nothing_if<false>
    {};

    // tuple_of_nothing_each<true, Types...>
    //   trait: it is.
    template<typename... Types>
    struct tuple_of_nothing_each<true, Types...>
        : tuple_of_nothing_if<
              tuple_all<is_default_constructible<Types>...>::value,
              Types...>
    {};

    // tuple_of_nothing
    //   trait: whether every one of the Types can be made of nothing, and how.
    // Tag is what stands before an allocator, or would: a class may be derived
    // from it. Pointers can be asked for that, where a class is not whole too.
    template<typename    Tag,
             typename... Types>
    struct tuple_of_nothing
        : tuple_of_nothing_each<
              is_convertible<const Tag*, const allocator_arg_t*>::value,
              Types...>
    {};

    // tuple_from_if
    //   trait: tuple_from, where it is known whether each element can be made:
    // here one cannot.
    template<bool     CanBe,
             typename Types,
             typename Given>
    struct tuple_from_if
    {
        // implicitly, explicitly
        //   constant: whether all can, by conversions; and whether all can, but
        // one of them only by a constructor called by name.
        static const bool implicitly = false;
        static const bool explicitly = false;

        // dangles
        //   constant: whether all can, but an element would be left behind.
        static const bool dangles    = false;

        // value
        //   constant: whether all can, one way or the other.
        static const bool value      = false;
    };

    // tuple_from_if<true, ...>
    //   trait: each can.
    template<typename... Types,
             typename... Given>
    struct tuple_from_if
    <
        true,
        tuple_types<Types...>,
        tuple_types<Given...>
    >
    {
        // dangles, implicitly, explicitly
        //   constant: as above.
        static const bool dangles    =
            !tuple_all<negation<member_dangles<Types, Given> >...>::value;
        static const bool implicitly =
            ( (!dangles) &&
              (tuple_all<is_convertible<Given, Types>...>::value) );
        static const bool explicitly = ( (!dangles) &&
                                         (!implicitly) );

        // value
        //   constant: as above.
        static const bool value      = !dangles;
    };

    // tuple_from_each
    //   trait: tuple_from, unless it is not asked, or there is not one thing
    // for each element: here so.
    template<bool     IsAsked,
             typename Types,
             typename Given>
    struct tuple_from_each
        : tuple_from_if<false, Types, Given>
    {};

    // tuple_from_each<true, ...>
    //   trait: there is, and it is asked.
    template<typename... Types,
             typename... Given>
    struct tuple_from_each
    <
        true,
        tuple_types<Types...>,
        tuple_types<Given...>
    >
        : tuple_from_if<
              tuple_all<is_constructible<Types, Given>...>::value,
              tuple_types<Types...>,
              tuple_types<Given...> >
    {};

    // tuple_from
    //   trait: whether things that are Given make one element each of those
    // that are Types, and how.
    template<typename Types,
             typename Given,
             bool     IsAsked = true>
    struct tuple_from;

    template<typename... Types,
             typename... Given,
             bool        IsAsked>
    struct tuple_from<tuple_types<Types...>, tuple_types<Given...>, IsAsked>
        : tuple_from_each<( (IsAsked) &&
                            (sizeof...(Types) == sizeof...(Given)) ),
                          tuple_types<Types...>,
                          tuple_types<Given...> >
    {};

    // tuple_from_nothrow
    //   trait: whether none of them throws, where there is one for each.
    template<typename Types,
             typename Given>
    struct tuple_from_nothrow;

    template<typename... Types,
             typename... Given>
    struct tuple_from_nothrow<tuple_types<Types...>, tuple_types<Given...> >
        : tuple_all<is_nothrow_constructible<Types, Given>...>
    {};

    // tuple_takes_each
    //   trait: tuple_takes, where there is not one thing for each element.
    template<bool     AreAsMany,
             typename Types,
             typename Given>
    struct tuple_takes_each
    {
        // value, nothrow
        //   constant: whether each can be assigned what is given for it, and
        // whether none throws.
        static const bool value   = false;
        static const bool nothrow = false;
    };

    // tuple_takes_each<true, ...>
    //   trait: there is.
    template<typename... Types,
             typename... Given>
    struct tuple_takes_each
    <
        true,
        tuple_types<Types...>,
        tuple_types<Given...>
    >
    {
        // value, nothrow
        //   constant: as above.
        static const bool value   =
            tuple_all<is_assignable<Types, Given>...>::value;
        static const bool nothrow =
            tuple_all<is_nothrow_assignable<Types, Given>...>::value;
    };

    // tuple_takes
    //   trait: whether things that are Given can be assigned, one each, to
    // those that are Types, all of them references.
    template<typename Types,
             typename Given>
    struct tuple_takes;

    template<typename... Types,
             typename... Given>
    struct tuple_takes<tuple_types<Types...>, tuple_types<Given...> >
        : tuple_takes_each<(sizeof...(Types) == sizeof...(Given)),
                           tuple_types<Types...>,
                           tuple_types<Given...> >
    {};

    // tuple_swap_nothrow
    //   trait: whether two of a Type, a reference, are swapped without
    // throwing.
    template<typename Type>
    struct tuple_swap_nothrow
        : integral_constant<
              bool,
              swap_exists<typename remove_reference<Type>::type>::nothrow>
    {};

    // tuple_swaps
    //   trait: whether two of each of the Types, all of them references, can be
    // swapped.
    template<typename Types>
    struct tuple_swaps;

    template<typename... Types>
    struct tuple_swaps<tuple_types<Types...> >
        : tuple_all<is_swappable<typename remove_reference<Types>::type>...>
    {};


//==============================================================================
// 3.  WHAT IS MEANT
//==============================================================================

    // tuple_is_direct
    //   trait: whether Others are values for the elements of a Tuple of Types:
    // here they are.
    template<typename    Tuple,
             typename    Types,
             typename... Others>
    struct tuple_is_direct
    {
        // value
        //   constant: whether they are.
        static const bool value = true;
    };

    // tuple_is_direct<Tuple, tuple_types<Type>, Other>
    //   trait: one value, unless it is such a tuple, to be copied or moved.
    template<typename Tuple,
             typename Type,
             typename Other>
    struct tuple_is_direct<Tuple, tuple_types<Type>, Other>
    {
        // value
        //   constant: whether it is.
        static const bool value =
            !is_same<typename remove_cvref<Other>::type, Tuple>::value;
    };

    // tuple_tag_is_meant
    //   trait: whether a First that is the tag before an allocator is meant to
    // be one, and not an element that is a Type.
    template<typename Type,
             typename First>
    struct tuple_tag_is_meant
    {
        // value
        //   constant: whether it is.
        static const bool value =
            ( (is_same<typename remove_cvref<First>::type,
                       allocator_arg_t>::value) &&
              (!is_same<typename remove_cvref<Type>::type,
                        allocator_arg_t>::value) );
    };

    // tuple_is_direct<Tuple, two Types, two Others>
    //   trait: two values, unless they are the tag and an allocator.
    template<typename Tuple,
             typename Type,
             typename Type2,
             typename Other,
             typename Other2>
    struct tuple_is_direct
    <
        Tuple,
        tuple_types<Type, Type2>,
        Other,
        Other2
    >
    {
        // value
        //   constant: whether they are.
        static const bool value = !tuple_tag_is_meant<Type, Other>::value;
    };

    // tuple_is_direct<Tuple, three Types, three Others>
    //   trait: three values, unless they are the tag, an allocator and what
    // makes a tuple.
    template<typename Tuple,
             typename Type,
             typename Type2,
             typename Type3,
             typename Other,
             typename Other2,
             typename Other3>
    struct tuple_is_direct
    <
        Tuple,
        tuple_types<Type, Type2, Type3>,
        Other,
        Other2,
        Other3
    >
    {
        // value
        //   constant: whether they are.
        static const bool value = !tuple_tag_is_meant<Type, Other>::value;
    };

    // tuple_is_apart
    //   trait: whether what is given as a Whole, with parts that are Others, is
    // to be taken apart for a tuple of Types: here it is.
    template<typename Types,
             typename Others,
             typename Whole>
    struct tuple_is_apart
    {
        // value
        //   constant: whether it is.
        static const bool value = true;
    };

    // tuple_is_apart<tuple_types<Type>, tuple_types<Other>, Whole>
    //   trait: for a tuple of one it is not if the whole makes the element.
    template<typename Type,
             typename Other,
             typename Whole>
    struct tuple_is_apart<tuple_types<Type>, tuple_types<Other>, Whole>
    {
        // value
        //   constant: whether it is.
        static const bool value =
            !disjunction<is_same<Type, Other>,
                         is_convertible<Whole, Type>,
                         is_constructible<Type, Whole> >::value;
    };

    // tuple_from_lvalue
    //   trait: tuple_from, of the elements of a Whole that is not const and is
    // given as it is.
    template<typename Types,
             typename Others,
             typename Whole>
    struct tuple_from_lvalue;

    // tuple_from_lvalue<Types, tuple_types<Others...>, Whole>
    //   trait: asks. Below C++23, where std passes the elements on as const,
    // only where they make nothing so: then no call means another thing than it
    // did, and a tuple of references is made of what it refers to.
    template<typename    Types,
             typename... Others,
             typename    Whole>
    struct tuple_from_lvalue<Types, tuple_types<Others...>, Whole>
    {
    private:
        // as they are given const
        typedef tuple_from<
            Types,
            tuple_types<const Others&...>,
            ( (!RE_STD_LANG_IS_CPP23_OR_HIGHER) &&
              (tuple_is_apart<Types,
                              tuple_types<Others...>,
                              const Whole&>::value) )> as_const;

        // as they are given
        typedef tuple_from<
            Types,
            tuple_types<Others&...>,
            ( (!as_const::implicitly)  &&
              (!as_const::explicitly)  &&
              (tuple_is_apart<Types,
                              tuple_types<Others...>,
                              Whole&>::value) )> as_it_is;

    public:
        // implicitly, explicitly
        //   constant: as tuple_from's.
        static const bool implicitly = as_it_is::implicitly;
        static const bool explicitly = as_it_is::explicitly;
    };


//==============================================================================
// 4.  WHAT STANDS FOR A TUPLE
//==============================================================================

    // tuple_repeated
    //   trait: a list that has a Type as often as there are Indices.
    template<typename Type,
             typename Indices>
    struct tuple_repeated;

    template<typename       Type,
             std::size_t... At>
    struct tuple_repeated<Type, index_sequence<At...> >
    {
        // the_type
        //   type: Type, whatever the number is.
        template<std::size_t>
        struct the_type
        {
            // type
            //   type: that.
            typedef Type type;
        };

        // type
        //   type: the list.
        typedef tuple_types<typename the_type<At>::type...> type;
    };

    // tuple_like
    //   trait: whether Type stands for a tuple, and its parts: here not. A
    // tuple itself does not stand for one.
    template<typename Type>
    struct tuple_like
    {
        // value
        //   constant: whether it does.
        static const bool value = false;

        // types
        //   type: what its parts are.
        typedef tuple_types<> types;

        // size
        //   constant: how many there are.
        static const std::size_t size = 0;
    };

    // tuple_like<pair<T1, T2> >
    //   trait: a pair.
    template<typename T1,
             typename T2>
    struct tuple_like<pair<T1, T2> >
    {
        // value, types, size
        //   constant, type: it does, and has two parts.
        static const bool value = true;

        typedef tuple_types<T1, T2> types;

        static const std::size_t size = 2;

        /**
         * @brief Gives its first.
         *
         * @param[in,out] _like  the pair, forwarded.
         * @return the part, as get gives it.
         */
        template<typename Like>
        static RE_STD_CONSTEXPR
        typename given_with<Like&&, T1>::type
        part_at(
            Like&& _like,
            integral_constant<std::size_t, 0>
        ) RE_STD_NOEXCEPT
        {
            return static_cast<typename given_with<Like&&, T1>::type>(
                _like.first);
        }

        /**
         * @brief Gives its second.
         *
         * @param[in,out] _like  the pair, forwarded.
         * @return the part, as get gives it.
         */
        template<typename Like>
        static RE_STD_CONSTEXPR
        typename given_with<Like&&, T2>::type
        part_at(
            Like&& _like,
            integral_constant<std::size_t, 1>
        ) RE_STD_NOEXCEPT
        {
            return static_cast<typename given_with<Like&&, T2>::type>(
                _like.second);
        }

        /**
         * @brief Gives one of its parts.
         *
         * @param[in,out] _like  the pair, forwarded.
         * @return the part, as get gives it.
         */
        template<std::size_t At,
                 typename    Like>
        static RE_STD_CONSTEXPR
        auto
        part(
            Like&& _like
        ) RE_STD_NOEXCEPT
            -> decltype(tuple_like::part_at(
                   re_std::forward<Like>(_like),
                   integral_constant<std::size_t, At>()))
        {
            return tuple_like::part_at(re_std::forward<Like>(_like),
                                       integral_constant<std::size_t, At>());
        }
    };

    // tuple_like<array<Type, Size> >
    //   trait: an array.
    template<typename    Type,
             std::size_t Size>
    struct tuple_like<array<Type, Size> >
    {
        // value, types, size
        //   constant, type: it does, and has as many parts as elements.
        static const bool value = true;

        typedef typename tuple_repeated<Type, make_index_sequence<Size> >::type
            types;

        static const std::size_t size = Size;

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

    // tuple_like<complex<Type> >
    //   trait: a complex number, as for pair.
    template<typename Type>
    struct tuple_like<complex<Type> >
        : pair_like<complex<Type> >
    {
        // types, size
        //   type, constant: it has two parts.
        typedef tuple_types<Type, Type> types;

        static const std::size_t size = 2;
    };

    // tuple_given_with
    //   trait: a list of how the parts that are Types are given where what they
    // are parts of is given as a Whole.
    template<typename Whole,
             typename Types>
    struct tuple_given_with;

    template<typename    Whole,
             typename... Types>
    struct tuple_given_with<Whole, tuple_types<Types...> >
    {
        // type
        //   type: the list.
        typedef tuple_types<typename given_with<Whole, Types>::type...> type;
    };

    // tuple_like_other
    //   trait: tuple_like, but not of a pair, for which a tuple has
    // constructors and assignments of its own.
    template<typename Type>
    struct tuple_like_other
        : tuple_like<Type>
    {};

    template<typename T1,
             typename T2>
    struct tuple_like_other<pair<T1, T2> >
        : tuple_like<void>
    {};

    // tuple_from_like
    //   trait: tuple_from of the parts of a Like&& that stands for a tuple; not
    // so where a tuple of one can have the whole for its element.
    template<typename Types,
             typename Like,
             typename Whole =
                 tuple_like_other<typename remove_cvref<Like>::type> >
    struct tuple_from_like
        : tuple_from<
              Types,
              typename tuple_given_with<Like&&, typename Whole::types>::type,
              Whole::value>
    {};

    template<typename Type,
             typename Like,
             typename Whole>
    struct tuple_from_like<tuple_types<Type>, Like, Whole>
        : tuple_from<
              tuple_types<Type>,
              typename tuple_given_with<Like&&, typename Whole::types>::type,
              !disjunction<integral_constant<bool, (Whole::size != 1)>,
                           is_convertible<Like, Type>,
                           is_constructible<Type, Like> >::value>
    {};

    // tuple_takes_like
    //   trait: tuple_takes of the parts of a Like&& that stands for a tuple.
    template<typename Types,
             typename Like,
             typename Whole =
                 tuple_like_other<typename remove_cvref<Like>::type>,
             bool     IsLike = Whole::value>
    struct tuple_takes_like
    {
        // value, nothrow
        //   constant: whether each can be assigned: here it is none.
        static const bool value   = false;
        static const bool nothrow = false;
    };

    template<typename Types,
             typename Like,
             typename Whole>
    struct tuple_takes_like<Types, Like, Whole, true>
        : tuple_takes<
              Types,
              typename tuple_given_with<Like&&, typename Whole::types>::type>
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TUPLE_PARAM_HPP
