/*******************************************************************************
* djinterp [re_std]                                          variant_storage.hpp
*
* What a variant keeps, and how it is copied, moved, assigned and destroyed:
*   A union of the alternatives, each inside the one before it, and the number
* of the one that is there, in as few bytes as numbers of that many take: a
* variant of two chars is two bytes.
*
*   TRIVIAL WHERE THE ALTERNATIVES ARE.
*   The destructor is trivial where all of theirs are, and each of the four
* members that copy and assign where all that it would use of them is. The
* layers of utility/special_members.hpp have the other forms.
*
*   A CONSTANT EXPRESSION from C++20 on, all of it. An alternative is begun by
* making the whole union anew, so that every union that it lies in has the
* member that leads to it.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <variant> instead.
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
* path:      /inc/re_std/cpp/variant/variant_storage.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE NUMBER
    ----------
2.  THE UNION
    ---------
3.  WHAT IS DONE WITH THEM
    ----------------------
4.  WHICH MEMBERS THERE ARE
    -----------------------
*/

#ifndef RE_STD_VARIANT_STORAGE_HPP
#define RE_STD_VARIANT_STORAGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/invoke.hpp"        // invoke
#include "../memory/addressof.hpp"         // addressof
#include "../memory/construct_at.hpp"      // construct_at
#include "../type_traits/type_traits.hpp"  // is_same, is_...
#include "../utility/forward.hpp"          // forward
#include "../utility/in_place_index.hpp"   // in_place_index_t
#include "../utility/made_by_call.hpp"     // made_by_call
#include "../utility/move.hpp"             // move
#include "../utility/special_members.hpp"  // special_members
#include "./variant_alternative.hpp"       // type_at
#include "./variant_dispatch.hpp"          // variant_switch


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE NUMBER
//==============================================================================

    // variant_number
    //   trait: the type of a number of Count alternatives, and one more, which
    // says that there is none: the smallest that has them all.
    template<std::size_t Count>
    struct variant_number
    {
        // type
        //   type: unsigned char, short or int.
        typedef typename conditional<
            (Count < static_cast<unsigned char>(-1)),
            unsigned char,
            typename conditional<
                (Count < static_cast<unsigned short>(-1)),
                unsigned short,
                unsigned int>::type>::type type;

        // none
        //   constant: the number of none.
        static constexpr type none = static_cast<type>(-1);
    };


//==============================================================================
// 2.  THE UNION
//==============================================================================

    // variant_union
    //   union: the alternatives, after the last one; IsTrivial says whether all
    // of them have a trivial destructor.
    template<bool        IsTrivial,
             typename... Types>
    union variant_union
    {};

    // variant_union<true, Head, Tail...>
    //   union: an alternative, or one of those after it, or none.
    template<typename    Head,
             typename... Tail>
    union variant_union<true, Head, Tail...>
    {
        /**
         * @brief Holds none.
         */
        RE_STD_CONSTEXPR
        variant_union() RE_STD_NOEXCEPT
            : m_none()
        {}

        /**
         * @brief Holds the first alternative, made of _args.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR explicit
        variant_union(
            in_place_index_t<0>,
            Args&&... _args
        )
            : m_head(re_std::forward<Args>(_args)...)
        {}

        /**
         * @brief Holds the first alternative, made of what a call gives, which
         *        is not moved from C++17 on.
         *
         * @param[in] _function  what is called, forwarded.
         * @param[in] _args      what it is called with, forwarded.
         */
        template<typename    Function,
                 typename... Args>
        RE_STD_CONSTEXPR explicit
        variant_union(
            in_place_index_t<0>,
            made_by_call,
            Function&& _function,
            Args&&...  _args
        )
            : m_head(re_std::invoke(re_std::forward<Function>(_function),
                                    re_std::forward<Args>(_args)...))
        {}

        /**
         * @brief Holds a later alternative, made of _args.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<std::size_t Index,
                 typename... Args>
        RE_STD_CONSTEXPR explicit
        variant_union(
            in_place_index_t<Index>,
            Args&&... _args
        )
            : m_tail(in_place_index_t<Index - 1>(),
                     re_std::forward<Args>(_args)...)
        {}

        char                         m_none;
        Head                         m_head;
        variant_union<true, Tail...> m_tail;
    };

    // variant_union<false, Head, Tail...>
    //   union: an alternative, or one of those after it, or none, where a
    // destructor is not trivial.
    template<typename    Head,
             typename... Tail>
    union variant_union<false, Head, Tail...>
    {
        /**
         * @brief Holds none.
         */
        RE_STD_CONSTEXPR
        variant_union() RE_STD_NOEXCEPT
            : m_none()
        {}

        /**
         * @brief Holds the first alternative, made of _args.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR explicit
        variant_union(
            in_place_index_t<0>,
            Args&&... _args
        )
            : m_head(re_std::forward<Args>(_args)...)
        {}

        /**
         * @brief Holds the first alternative, made of what a call gives, which
         *        is not moved from C++17 on.
         *
         * @param[in] _function  what is called, forwarded.
         * @param[in] _args      what it is called with, forwarded.
         */
        template<typename    Function,
                 typename... Args>
        RE_STD_CONSTEXPR explicit
        variant_union(
            in_place_index_t<0>,
            made_by_call,
            Function&& _function,
            Args&&...  _args
        )
            : m_head(re_std::invoke(re_std::forward<Function>(_function),
                                    re_std::forward<Args>(_args)...))
        {}

        /**
         * @brief Holds a later alternative, made of _args.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<std::size_t Index,
                 typename... Args>
        RE_STD_CONSTEXPR explicit
        variant_union(
            in_place_index_t<Index>,
            Args&&... _args
        )
            : m_tail(in_place_index_t<Index - 1>(),
                     re_std::forward<Args>(_args)...)
        {}

        variant_union(
            const variant_union&
        ) = default;

        variant_union(
            variant_union&&
        ) = default;

        variant_union&
        operator=(
            const variant_union&
        ) = default;

        variant_union&
        operator=(
            variant_union&&
        ) = default;

        /**
         * @brief Ends nothing: the storage has ended what there was.
         */
        RE_STD_CONSTEXPR_CPP20
        ~variant_union()
        {}

        char                          m_none;
        Head                          m_head;
        variant_union<false, Tail...> m_tail;
    };

    // variant_element
    //   struct: alternative Index of a union.
    template<std::size_t Index,
             bool        IsFar = (Index >= 8)>
    struct variant_element
    {
        /**
         * @brief Gives the alternative, there or not.
         *
         * @param[in] _union  the union, const or not.
         * @return a reference to it.
         */
        template<typename Union>
        static RE_STD_CONSTEXPR
        auto
        of(
            Union& _union
        ) RE_STD_NOEXCEPT
            -> decltype(variant_element<Index - 1>::of(_union.m_tail))
        {
            return variant_element<Index - 1>::of(_union.m_tail);
        }
    };

    // variant_element<Index, true>
    //   struct: one that is far in, found eight unions a step, so that many
    // alternatives take fewer functions.
    template<std::size_t Index>
    struct variant_element<Index, true>
    {
        /**
         * @brief Gives the alternative, there or not.
         *
         * @param[in] _union  the union, const or not.
         * @return a reference to it.
         */
        template<typename Union>
        static RE_STD_CONSTEXPR
        auto
        of(
            Union& _union
        ) RE_STD_NOEXCEPT
            -> decltype(variant_element<Index - 8>::of(
                _union.m_tail.m_tail.m_tail.m_tail.m_tail.m_tail.m_tail.m_tail))
        {
            return variant_element<Index - 8>::of(
                _union.m_tail.m_tail.m_tail.m_tail.m_tail.m_tail.m_tail.m_tail);
        }
    };

    // variant_element<0, false>
    //   struct: the first one.
    template<>
    struct variant_element<0, false>
    {
        /**
         * @brief Gives the alternative, there or not.
         *
         * @param[in] _union  the union, const or not.
         * @return a reference to it.
         */
        template<typename Union>
        static RE_STD_CONSTEXPR
        auto
        of(
            Union& _union
        ) RE_STD_NOEXCEPT
            -> decltype((_union.m_head))
        {
            return _union.m_head;
        }
    };

// GCC warns at -O3 of an alternative that is ended without having been made: it
// does not see that the number says which one there is
#if ( defined(__GNUC__) && !defined(__clang__) )
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif

    // variant_ends
    //   struct: the step that ends an alternative.
    struct variant_ends
    {
        /**
         * @brief Ends alternative Index.
         *
         * @param[in,out] _union  the union that it is in.
         */
        template<std::size_t Index,
                 typename    Union>
        static RE_STD_CONSTEXPR_CPP20
        void
        at(
            Union& _union
        ) RE_STD_NOEXCEPT
        {
            // element
            //   type: the alternative's.
            typedef typename remove_reference<
                decltype(variant_element<Index>::of(_union))>::type element;

            variant_element<Index>::of(_union).~element();

            return;
        }
    };

#if ( defined(__GNUC__) && !defined(__clang__) )
    #pragma GCC diagnostic pop
#endif

    // variant_room
    //   class: the union and the number; here of alternatives whose destructors
    // are trivial, as this class's then is.
    template<bool        IsTrivial,
             typename... Types>
    class variant_room
    {
    public:
        // number
        //   type: variant_number of so many.
        typedef variant_number<sizeof...(Types)> number;

        /**
         * @brief Holds none.
         */
        RE_STD_CONSTEXPR
        variant_room() RE_STD_NOEXCEPT
            : m_union(),
              m_index(number::none)
        {}

        /**
         * @brief Holds alternative Index, made of _args.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<std::size_t Index,
                 typename... Args>
        RE_STD_CONSTEXPR explicit
        variant_room(
            in_place_index_t<Index> _place,
            Args&&...               _args
        )
            : m_union(_place, re_std::forward<Args>(_args)...),
              m_index(static_cast<typename number::type>(Index))
        {}

        /**
         * @brief Ends the alternative that is there: none needs it.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        finish() RE_STD_NOEXCEPT
        {
            return;
        }

        variant_union<IsTrivial, Types...> m_union;
        typename number::type              m_index;
    };

    // variant_room<false, Types...>
    //   class: the same of any others: the destructor ends what is there.
    template<typename... Types>
    class variant_room<false, Types...>
    {
    public:
        // number
        //   type: variant_number of so many.
        typedef variant_number<sizeof...(Types)> number;

        /**
         * @brief Holds none.
         */
        RE_STD_CONSTEXPR
        variant_room() RE_STD_NOEXCEPT
            : m_union(),
              m_index(number::none)
        {}

        /**
         * @brief Holds alternative Index, made of _args.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<std::size_t Index,
                 typename... Args>
        RE_STD_CONSTEXPR explicit
        variant_room(
            in_place_index_t<Index> _place,
            Args&&...               _args
        )
            : m_union(_place, re_std::forward<Args>(_args)...),
              m_index(static_cast<typename number::type>(Index))
        {}

        variant_room(
            const variant_room&
        ) = default;

        variant_room(
            variant_room&&
        ) = default;

        variant_room&
        operator=(
            const variant_room&
        ) = default;

        variant_room&
        operator=(
            variant_room&&
        ) = default;

        /**
         * @brief Ends the alternative that is there.
         */
        RE_STD_CONSTEXPR_CPP20
        ~variant_room()
        {
            finish();
        }

        /**
         * @brief Ends the alternative that is there.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        finish() RE_STD_NOEXCEPT
        {
            if (m_index != number::none)
            {
                variant_switch<void, variant_ends, 0, sizeof...(Types)>::call(
                    m_index,
                    m_union);
            }

            return;
        }

        variant_union<false, Types...> m_union;
        typename number::type          m_index;
    };


//==============================================================================
// 3.  WHAT IS DONE WITH THEM
//==============================================================================

    // variant_begins
    //   struct: the step that makes an alternative of another variant's, where
    // there is none.
    struct variant_begins
    {
        /**
         * @brief Makes alternative Index of a copy of _there's.
         *
         * @param[in,out] _here   the storage that has none.
         * @param[in]     _there  the storage that has one.
         */
        template<std::size_t Index,
                 typename    Storage>
        static RE_STD_CONSTEXPR_CPP20
        void
        at(
            Storage&       _here,
            const Storage& _there
        )
        {
            _here.template construct<Index>(
                variant_element<Index>::of(_there.m_union));

            return;
        }

        /**
         * @brief Makes alternative Index by moving _there's.
         *
         * @param[in,out] _here   the storage that has none.
         * @param[in]     _there  the storage that has one.
         */
        template<std::size_t Index,
                 typename    Storage>
        static RE_STD_CONSTEXPR_CPP20
        void
        at(
            Storage&  _here,
            Storage&& _there
        )
        {
            _here.template construct<Index>(
                re_std::move(variant_element<Index>::of(_there.m_union)));

            return;
        }
    };

    // variant_assigns
    //   struct: the step that assigns another variant's alternative.
    struct variant_assigns
    {
        /**
         * @brief Assigns a copy of _there's alternative Index.
         *
         * @note    Where the alternative here is another one, and making the
         *          copy may throw but moving it does not, the copy is made
         *          first: so that nothing is lost if it throws.
         *
         * @param[in,out] _here   the storage that is assigned to.
         * @param[in]     _there  the storage that has one.
         */
        template<std::size_t Index,
                 typename    Storage>
        static RE_STD_CONSTEXPR_CPP20
        void
        at(
            Storage&       _here,
            const Storage& _there
        )
        {
            // element
            //   type: the alternative's.
            typedef typename remove_cvref<
                decltype(variant_element<Index>::of(_there.m_union))>::type
                element;

            if (_here.m_index == _there.m_index)
            {
                variant_element<Index>::of(_here.m_union) =
                    variant_element<Index>::of(_there.m_union);

                return;
            }

            _here.template replace<Index>(
                integral_constant<
                    bool,
                    ( (is_nothrow_copy_constructible<element>::value) ||
                      (!is_nothrow_move_constructible<element>::value) )>(),
                variant_element<Index>::of(_there.m_union));

            return;
        }

        /**
         * @brief Assigns _there's alternative Index by moving it.
         *
         * @param[in,out] _here   the storage that is assigned to.
         * @param[in]     _there  the storage that has one.
         */
        template<std::size_t Index,
                 typename    Storage>
        static RE_STD_CONSTEXPR_CPP20
        void
        at(
            Storage&  _here,
            Storage&& _there
        )
        {
            if (_here.m_index == _there.m_index)
            {
                variant_element<Index>::of(_here.m_union) =
                    re_std::move(variant_element<Index>::of(_there.m_union));

                return;
            }

            _here.destroy();
            _here.template construct<Index>(
                re_std::move(variant_element<Index>::of(_there.m_union)));

            return;
        }
    };

    // variant_answers
    //   struct: some answers in one type.
    template<bool... Answers>
    struct variant_answers
    {};

    // variant_all
    //   trait: whether a trait says yes to every one of some types: where all
    // the answers are the same as the one before, and the first is a yes.
    template<template<typename...> class Trait,
             typename...                 Types>
    struct variant_all
        : is_same<variant_answers<true, static_cast<bool>(
                                            Trait<Types>::value)...>,
                  variant_answers<static_cast<bool>(
                                      Trait<Types>::value)..., true> >
    {};

    // variant_storage
    //   class: the room, and what makes and ends an alternative in it.
    template<typename... Types>
    class variant_storage
        : public variant_room<
              variant_all<is_trivially_destructible, Types...>::value,
              Types...>
    {
        // base
        //   type: the room.
        typedef variant_room<
            variant_all<is_trivially_destructible, Types...>::value,
            Types...> base;

    public:
        using base::base;

        // number
        //   type: variant_number of so many.
        typedef variant_number<sizeof...(Types)> number;

        // copies_nothrow ... assigns_move_nothrow
        //   constant: whether each of the four never throws.
        static constexpr bool copies_nothrow =
            variant_all<is_nothrow_copy_constructible, Types...>::value;
        static constexpr bool moves_nothrow =
            variant_all<is_nothrow_move_constructible, Types...>::value;
        static constexpr bool assigns_copy_nothrow =
            ( (variant_all<is_nothrow_copy_constructible, Types...>::value) &&
              (variant_all<is_nothrow_copy_assignable, Types...>::value) );
        static constexpr bool assigns_move_nothrow =
            ( (variant_all<is_nothrow_move_constructible, Types...>::value) &&
              (variant_all<is_nothrow_move_assignable, Types...>::value) );

        /**
         * @brief Begins alternative Index, made of _args.
         *
         * @param[in] _args  what it is made of, forwarded.
         * @pre   There is none.
         * @post  It is there.
         */
        template<std::size_t Index,
                 typename... Args>
        RE_STD_CONSTEXPR_CPP20
        void
        construct(
            Args&&... _args
        )
        {
            re_std::construct_at(re_std::addressof(this->m_union),
                                 in_place_index_t<Index>(),
                                 re_std::forward<Args>(_args)...);
            this->m_index = static_cast<typename number::type>(Index);

            return;
        }

        /**
         * @brief Ends the alternative that is there.
         *
         * @post  There is none.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        destroy() RE_STD_NOEXCEPT
        {
            if (this->m_index != number::none)
            {
                this->finish();
                this->m_index = number::none;

            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                // a union that is copied in a constant expression has to have
                // a member that is alive
                if (re_std::is_constant_evaluated())
                {
                    re_std::construct_at(re_std::addressof(this->m_union));
                }
            #endif
            }

            return;
        }

        /**
         * @brief Has alternative Index in the place of the one that is there,
         *        made there.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<std::size_t Index,
                 typename... Args>
        RE_STD_CONSTEXPR_CPP20
        void
        replace(
            integral_constant<bool, true>,
            Args&&... _args
        )
        {
            destroy();
            construct<Index>(re_std::forward<Args>(_args)...);

            return;
        }

        /**
         * @brief The same, made first and then moved there: if making it throws
         *        the one that is there stays.
         *
         * @param[in] _args  what it is made of, forwarded.
         */
        template<std::size_t Index,
                 typename... Args>
        RE_STD_CONSTEXPR_CPP20
        void
        replace(
            integral_constant<bool, false>,
            Args&&... _args
        )
        {
            typename type_at<Index, Types...>::type made(
                re_std::forward<Args>(_args)...);

            destroy();
            construct<Index>(re_std::move(made));

            return;
        }

        /**
         * @brief Makes a copy of _other's alternative, if it has one.
         *
         * @param[in] _other  the other one.
         * @pre  There is none here.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        copy_from(
            const variant_storage& _other
        )
        {
            if (_other.m_index != number::none)
            {
                variant_switch<void,
                               variant_begins,
                               0,
                               sizeof...(Types)>::call(_other.m_index,
                                                       *this,
                                                       _other);
            }

            return;
        }

        /**
         * @brief Makes an alternative by moving _other's, if it has one.
         *
         * @param[in] _other  the other one, which keeps its own, moved from.
         * @pre  There is none here.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        move_from(
            variant_storage&& _other
        )
        {
            if (_other.m_index != number::none)
            {
                variant_switch<void,
                               variant_begins,
                               0,
                               sizeof...(Types)>::call(_other.m_index,
                                                       *this,
                                                       re_std::move(_other));
            }

            return;
        }

        /**
         * @brief Assigns a copy of _other's alternative, or ends the one here
         *        where it has none.
         *
         * @param[in] _other  the other one.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        assign_copy(
            const variant_storage& _other
        )
        {
            if (_other.m_index == number::none)
            {
                destroy();

                return;
            }

            variant_switch<void,
                           variant_assigns,
                           0,
                           sizeof...(Types)>::call(_other.m_index,
                                                   *this,
                                                   _other);

            return;
        }

        /**
         * @brief Assigns _other's alternative by moving it, or ends the one
         *        here where it has none.
         *
         * @param[in] _other  the other one, which keeps its own, moved from.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        assign_move(
            variant_storage&& _other
        )
        {
            if (_other.m_index == number::none)
            {
                destroy();

                return;
            }

            variant_switch<void,
                           variant_assigns,
                           0,
                           sizeof...(Types)>::call(_other.m_index,
                                                   *this,
                                                   re_std::move(_other));

            return;
        }
    };


//==============================================================================
// 4.  WHICH MEMBERS THERE ARE
//==============================================================================

    // variant_base
    //   type: the storage of some alternatives with those of the four members
    // that all of them have.
    template<typename... Types>
    using variant_base = special_members<
        variant_storage<Types...>,
        member_way_of<
            variant_all<is_copy_constructible, Types...>::value,
            variant_all<is_trivially_copy_constructible,
                        Types...>::value>::value,
        member_way_of<
            variant_all<is_move_constructible, Types...>::value,
            variant_all<is_trivially_move_constructible,
                        Types...>::value>::value,
        member_way_of<
            ( (variant_all<is_copy_constructible, Types...>::value) &&
              (variant_all<is_copy_assignable, Types...>::value) ),
            ( (variant_all<is_trivially_copy_constructible,
                           Types...>::value)  &&
              (variant_all<is_trivially_copy_assignable,
                           Types...>::value)  &&
              (variant_all<is_trivially_destructible,
                           Types...>::value) )>::value,
        member_way_of<
            ( (variant_all<is_move_constructible, Types...>::value) &&
              (variant_all<is_move_assignable, Types...>::value) ),
            ( (variant_all<is_trivially_move_constructible,
                           Types...>::value)  &&
              (variant_all<is_trivially_move_assignable,
                           Types...>::value)  &&
              (variant_all<is_trivially_destructible,
                           Types...>::value) )>::value>;

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_STORAGE_HPP
