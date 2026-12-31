/*******************************************************************************
* re_std [tuple]                                               tuple_storage.hpp
*
* tuple_storage support header:
*   Where a tuple has its elements. internal::tuple_leaf holds one of them under
* its number, internal::tuple_storage all of them, and internal::tuple_access
* gives one by its number, without a step for each that stands before it.
*
*   AN ELEMENT OF AN EMPTY CLASS takes no room, as long as another element does:
* its leaf is derived from it. Two of one class have a leaf each, and so two
* places.
*
*   AN ALLOCATOR that a tuple is made with goes to each element that has a use
* for one: behind the tag and before the value, if the element has such a
* constructor, or else last.
*
* HOW TO USE
* ----------
*   Include this header where a tuple is written. It is part of re_std's own
* workings, not of <tuple>.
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
* path:      /include/re_std/cpp/tuple/tuple_storage.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HOW AN ELEMENT IS MADE
    ----------------------
2.  ONE ELEMENT
    -----------
3.  ALL OF THEM
    -----------
4.  WHAT REACHES THEM
    -----------------
*/

#ifndef RE_STD_TUPLE_STORAGE_HPP
#define RE_STD_TUPLE_STORAGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../memory/allocator_arg.hpp"          // allocator_arg_t
    #include "../memory/uses_allocator.hpp"         // uses_allocator
    #include "../type_traits/is_constructible.hpp"  // is_constructible
    #include "../type_traits/is_empty.hpp"          // is_empty
    #include "../type_traits/is_final.hpp"          // is_final
    #include "../type_traits/remove_cv.hpp"         // remove_cv
    #include "../type_traits/remove_cvref.hpp"      // remove_cvref
    #include "../utility/forward.hpp"               // forward
    #include "../utility/pair_param.hpp"            // given_with
    #include "../utility/special_member_param.hpp"  // no_argument
    #include "../utility/swap.hpp"                  // swap_values
    #include "./tuple_element.hpp"                  // tuple_element
    #include "./tuple_param.hpp"                    // tuple_like, tuple_types
    // std
    #include <cstddef>  // size_t


namespace re_std
{

template<typename... Types>
class tuple;  // tuple.hpp's, whose elements these are

namespace internal
{


//==============================================================================
// 1.  HOW AN ELEMENT IS MADE
//==============================================================================

    // tuple_given
    //   struct: says that the values behind it are one for each element.
    struct tuple_given
    {};

    // tuple_way
    //   struct: how an element is made where there is an allocator: without it
    // (0), with the tag and it before the value (1), or with it behind (2).
    template<int Way>
    struct tuple_way
    {};

    // tuple_way_of
    //   trait: the way for a Type that is made of Args.
    template<typename    Type,
             typename    Allocator,
             typename... Args>
    struct tuple_way_of
    {
        // type
        //   type: that way.
        typedef tuple_way<
            (!uses_allocator<typename remove_cv<Type>::type,
                             Allocator>::value) ? 0 :
            (is_constructible<Type,
                              allocator_arg_t,
                              const Allocator&,
                              Args...>::value)  ? 1 : 2> type;
    };


//==============================================================================
// 2.  ONE ELEMENT
//==============================================================================

    // tuple_leaf
    //   struct: holds the element that is a Type and has the number At.
    template<std::size_t At,
             typename    Type,
             bool        IsBase = ( (is_empty<Type>::value) &&
                                    (!is_final<Type>::value) )>
    struct tuple_leaf
    {
        Type m_value;

        /**
         * @brief Makes the element of nothing.
         */
        RE_STD_CONSTEXPR
        tuple_leaf()
            : m_value()
        {}

        /**
         * @brief Makes the element of a value.
         *
         * @param[in,out] _value  the value, forwarded.
         */
        template<typename Other>
        RE_STD_CONSTEXPR
        tuple_leaf(
            tuple_given,
            Other&& _value
        )
            : m_value(re_std::forward<Other>(_value))
        {}

        /**
         * @brief Makes the element of what is behind the way, for which an
         *        allocator is no use.
         *
         * @param[in,out] _args  a value or nothing, forwarded.
         */
        template<typename    Allocator,
                 typename... Args>
        RE_STD_CONSTEXPR
        tuple_leaf(
            tuple_way<0>,
            const Allocator&,
            Args&&... _args
        )
            : m_value(re_std::forward<Args>(_args)...)
        {}

        /**
         * @brief Makes the element with an allocator, which goes before.
         *
         * @param[in]     _allocator  the allocator.
         * @param[in,out] _args       a value or nothing, forwarded.
         */
        template<typename    Allocator,
                 typename... Args>
        RE_STD_CONSTEXPR
        tuple_leaf(
            tuple_way<1>,
            const Allocator& _allocator,
            Args&&...        _args
        )
            : m_value(allocator_arg_t(),
                      _allocator,
                      re_std::forward<Args>(_args)...)
        {}

        /**
         * @brief Makes the element with an allocator, which goes last.
         *
         * @param[in]     _allocator  the allocator.
         * @param[in,out] _args       a value or nothing, forwarded.
         */
        template<typename    Allocator,
                 typename... Args>
        RE_STD_CONSTEXPR
        tuple_leaf(
            tuple_way<2>,
            const Allocator& _allocator,
            Args&&...        _args
        )
            : m_value(re_std::forward<Args>(_args)...,
                      _allocator)
        {}

        /**
         * @brief Gives the element.
         *
         * @param[in,out] _leaf  what holds it.
         * @return the element.
         */
        static RE_STD_CONSTEXPR
        Type&
        value(
            tuple_leaf& _leaf
        ) RE_STD_NOEXCEPT
        {
            return _leaf.m_value;
        }

        /**
         * @brief Gives the element of what is const.
         *
         * @param[in] _leaf  what holds it.
         * @return the element, const unless it is a reference.
         */
        static RE_STD_CONSTEXPR
        const Type&
        value(
            const tuple_leaf& _leaf
        ) RE_STD_NOEXCEPT
        {
            return _leaf.m_value;
        }
    };

    // tuple_leaf<At, Type, true>
    //   struct: holds an element of an empty class, by being derived from it.
    template<std::size_t At,
             typename    Type>
    struct tuple_leaf<At, Type, true>
        : Type
    {
        /**
         * @brief Makes the element of nothing.
         */
        RE_STD_CONSTEXPR
        tuple_leaf()
            : Type()
        {}

        /**
         * @brief Makes the element of a value.
         *
         * @param[in,out] _value  the value, forwarded.
         */
        template<typename Other>
        RE_STD_CONSTEXPR
        tuple_leaf(
            tuple_given,
            Other&& _value
        )
            : Type(re_std::forward<Other>(_value))
        {}

        /**
         * @brief Makes the element of what is behind the way, for which an
         *        allocator is no use.
         *
         * @param[in,out] _args  a value or nothing, forwarded.
         */
        template<typename    Allocator,
                 typename... Args>
        RE_STD_CONSTEXPR
        tuple_leaf(
            tuple_way<0>,
            const Allocator&,
            Args&&... _args
        )
            : Type(re_std::forward<Args>(_args)...)
        {}

        /**
         * @brief Makes the element with an allocator, which goes before.
         *
         * @param[in]     _allocator  the allocator.
         * @param[in,out] _args       a value or nothing, forwarded.
         */
        template<typename    Allocator,
                 typename... Args>
        RE_STD_CONSTEXPR
        tuple_leaf(
            tuple_way<1>,
            const Allocator& _allocator,
            Args&&...        _args
        )
            : Type(allocator_arg_t(),
                   _allocator,
                   re_std::forward<Args>(_args)...)
        {}

        /**
         * @brief Makes the element with an allocator, which goes last.
         *
         * @param[in]     _allocator  the allocator.
         * @param[in,out] _args       a value or nothing, forwarded.
         */
        template<typename    Allocator,
                 typename... Args>
        RE_STD_CONSTEXPR
        tuple_leaf(
            tuple_way<2>,
            const Allocator& _allocator,
            Args&&...        _args
        )
            : Type(re_std::forward<Args>(_args)...,
                   _allocator)
        {}

        /**
         * @brief Gives the element.
         *
         * @param[in,out] _leaf  what holds it.
         * @return the element.
         */
        static RE_STD_CONSTEXPR
        Type&
        value(
            tuple_leaf& _leaf
        ) RE_STD_NOEXCEPT
        {
            return _leaf;
        }

        /**
         * @brief Gives the element of what is const.
         *
         * @param[in] _leaf  what holds it.
         * @return the element, const.
         */
        static RE_STD_CONSTEXPR
        const Type&
        value(
            const tuple_leaf& _leaf
        ) RE_STD_NOEXCEPT
        {
            return _leaf;
        }
    };


//==============================================================================
// 3.  ALL OF THEM
//==============================================================================

    // tuple_storage
    //   struct: holds the elements of a tuple, whose numbers are Indices.
    template<typename    Indices,
             typename... Types>
    struct tuple_storage;

    // tuple_storage<index_sequence<At...>, Types...>
    //   struct: a leaf for each.
    template<std::size_t... At,
             typename...    Types>
    struct tuple_storage<index_sequence<At...>, Types...>
        : tuple_leaf<At, Types>...
    {
        /**
         * @brief Makes each element of nothing.
         */
        RE_STD_CONSTEXPR
        tuple_storage()
            : tuple_leaf<At, Types>()...
        {}

        /**
         * @brief Makes each element of a value.
         *
         * @param[in,out] _values  the values, forwarded.
         */
        template<typename... Others>
        RE_STD_CONSTEXPR
        tuple_storage(
            tuple_given,
            Others&&... _values
        )
            : tuple_leaf<At, Types>(tuple_given(),
                                    re_std::forward<Others>(_values))...
        {}

        /**
         * @brief Makes each element of nothing, with an allocator.
         *
         * @param[in] _allocator  the allocator.
         */
        template<typename Allocator>
        RE_STD_CONSTEXPR
        tuple_storage(
            allocator_arg_t,
            const Allocator& _allocator
        )
            : tuple_leaf<At, Types>(
                  typename tuple_way_of<Types, Allocator>::type(),
                  _allocator)...
        {}

        /**
         * @brief Makes each element of a value, with an allocator.
         *
         * @param[in]     _allocator  the allocator.
         * @param[in,out] _values     the values, forwarded.
         */
        template<typename    Allocator,
                 typename... Others>
        RE_STD_CONSTEXPR
        tuple_storage(
            allocator_arg_t,
            const Allocator& _allocator,
            tuple_given,
            Others&&...      _values
        )
            : tuple_leaf<At, Types>(
                  typename tuple_way_of<Types, Allocator, Others&&>::type(),
                  _allocator,
                  re_std::forward<Others>(_values))...
        {}
    };


//==============================================================================
// 4.  WHAT REACHES THEM
//==============================================================================

    // tuple_apart
    //   struct: says that what is behind it is to be taken apart.
    struct tuple_apart
    {};

    // tuple_pieces
    //   trait: the parts of a tuple, or of what stands for one: tuple_like has
    // the latter, and ./tuple_get.hpp whatever has a get of its own.
    template<typename Type,
             typename = void>
    struct tuple_pieces
        : tuple_like<Type>
    {};

    template<typename... Types>
    struct tuple_pieces<tuple<Types...>, void>;

    // tuple_access
    //   struct: tuple's friend, which gives references to its elements.
    struct tuple_access
    {
        /**
         * @brief Gives an element.
         *
         * @param[in,out] _tuple  the tuple.
         * @return the element that has the number At.
         */
        template<std::size_t At,
                 typename... Types>
        static RE_STD_CONSTEXPR
        typename tuple_element<At, tuple<Types...> >::type&
        element(
            tuple<Types...>& _tuple
        ) RE_STD_NOEXCEPT
        {
            return tuple_leaf<
                At,
                typename tuple_element<At, tuple<Types...> >::type>::value(
                    _tuple.m_storage);
        }

        /**
         * @brief Gives an element of a const tuple.
         *
         * @param[in] _tuple  the tuple.
         * @return the element that has the number At.
         */
        template<std::size_t At,
                 typename... Types>
        static RE_STD_CONSTEXPR
        const typename tuple_element<At, tuple<Types...> >::type&
        element(
            const tuple<Types...>& _tuple
        ) RE_STD_NOEXCEPT
        {
            return tuple_leaf<
                At,
                typename tuple_element<At, tuple<Types...> >::type>::value(
                    _tuple.m_storage);
        }

        /**
         * @brief Assigns each part of one thing to the element of a tuple that
         *        has its number, the first of them first.
         *
         * @param[in,out] _to     the tuple, which may be const.
         * @param[in,out] _whole  what the parts are of, forwarded.
         */
        template<typename       To,
                 typename       Whole,
                 std::size_t... At>
        static RE_STD_CONSTEXPR_CPP14
        void
        assign(
            To&     _to,
            Whole&& _whole,
            index_sequence<At...>
        )
        {
            typedef tuple_pieces<typename remove_cvref<Whole>::type> parts;

            const bool each[] =
            {
                true,
                (static_cast<void>(
                     element<At>(_to) = parts::template part<At>(
                         re_std::forward<Whole>(_whole))),
                 true)...
            };

            (void)each;
            (void)_to;
            (void)_whole;

            return;
        }

        /**
         * @brief Assigns nothing: what stands for the argument of an assignment
         *        that a tuple does not have, below C++20. No call gives one, and
         *        a tuple that is instantiated whole has the assignment compiled.
         */
        template<typename       To,
                 std::size_t... At>
        static RE_STD_CONSTEXPR_CPP14
        void
        assign(
            To&,
            const no_argument&,
            index_sequence<At...>
        )
        {
            return;
        }

        template<typename       To,
                 std::size_t... At>
        static RE_STD_CONSTEXPR_CPP14
        void
        assign(
            To&,
            no_argument&&,
            index_sequence<At...>
        )
        {
            return;
        }

        /**
         * @brief Exchanges each element of a tuple with that of another.
         *
         * @param[in,out] _a  the one, which may be const.
         * @param[in,out] _b  the other.
         */
        template<typename       Tuple,
                 std::size_t... At>
        static RE_STD_CONSTEXPR_CPP14
        void
        swap(
            Tuple& _a,
            Tuple& _b,
            index_sequence<At...>
        )
        {
            const bool each[] =
            {
                true,
                (internal::swap_values(element<At>(_a),
                                       element<At>(_b)),
                 true)...
            };

            (void)each;
            (void)_a;
            (void)_b;

            return;
        }
    };

    // tuple_pieces<tuple<Types...> >
    //   trait: a tuple's own.
    template<typename... Types>
    struct tuple_pieces<tuple<Types...>, void>
    {
        // value, types, size
        //   constant, type: it has parts, which are its elements.
        static const bool value = true;

        typedef tuple_types<Types...> types;

        static const std::size_t size = sizeof...(Types);

        /**
         * @brief Gives one of them.
         *
         * @param[in,out] _tuple  the tuple, forwarded.
         * @return the element, as get gives it.
         */
        template<std::size_t At,
                 typename    Tuple>
        static RE_STD_CONSTEXPR
        typename given_with<
            Tuple&&,
            typename tuple_element<At, tuple<Types...> >::type>::type
        part(
            Tuple&& _tuple
        ) RE_STD_NOEXCEPT
        {
            return static_cast<
                typename given_with<
                    Tuple&&,
                    typename tuple_element<At, tuple<Types...> >::type>::type>(
                        tuple_access::element<At>(_tuple));
        }
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TUPLE_STORAGE_HPP
