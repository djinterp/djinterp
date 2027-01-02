/*******************************************************************************
* re_std [memory]                                           container_memory.hpp
*
* What a container asks of its allocator:
*   at every level: where the room comes from and goes to, how an element is
* made there and destroyed, and whether an allocator follows its elements; the
* head of a container, which holds its allocator and the pointer to the room it
* has from it; the report of too many elements; and the traits by which a member
* picks what it takes.
*
*   THE ALLOCATOR TAKES NO ROOM where it holds nothing: it is the head's base,
* as long as it may be one.
*
*   BELOW C++11 there is no allocator_traits, and the allocator itself is asked.
*
* HOW TO USE
* ----------
*   A header of re_std's containers includes this one; a program has no need to.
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
* path:      /include/re_std/cpp/memory/container_memory.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT GOES WRONG
    ---------------
2.  THE ALLOCATOR
    -------------
3.  THE HEAD
    --------
4.  WHAT A MEMBER TAKES
    -------------------
*/

#ifndef RE_STD_MEMORY_CONTAINER_MEMORY_HPP
#define RE_STD_MEMORY_CONTAINER_MEMORY_HPP 1

// re_std
#include "../../config.hpp"                 // RE_STD_* configuration
#include "../iterator/distance.hpp"         // distance
#include "../iterator/iterator_traits.hpp"  // iterator_traits, the tags
#include "../type_traits/enable_if.hpp"     // enable_if
#include "../type_traits/is_base_of.hpp"    // is_base_of
#include "../utility/swap.hpp"              // swap

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "./allocator_traits.hpp"             // allocator_traits
    #include "./to_address.hpp"                   // to_address
    #include "../ranges/input_range.hpp"          // input_range
    #include "../ranges/ranges_access.hpp"        // begin
    #include "../type_traits/false_type.hpp"      // false_type
    #include "../type_traits/is_convertible.hpp"  // is_convertible
    #include "../type_traits/is_empty.hpp"        // is_empty
    #include "../type_traits/is_final.hpp"        // is_final
    #include "../type_traits/true_type.hpp"       // true_type
    #include "../type_traits/void_t.hpp"          // void_t
    #include "../utility/declval.hpp"             // declval
    #include "../utility/forward.hpp"             // forward
    #include "../utility/move.hpp"                // move
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../type_traits/is_constant_evaluated.hpp"  // the function
    // std
    #include <new>  // placement new
#endif

// std
#include <cstddef>  // size_t

#if RE_STD_HAS_EXCEPTIONS
    // std
    #include <stdexcept>  // length_error, out_of_range
#else
    // std
    #include <cstdlib>  // abort
#endif


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  WHAT GOES WRONG
//==============================================================================

    /**
     * @brief Reports a container larger than one can be.
     *
     * @warning With exceptions off it aborts the program.
     *
     * @param[in] _message  the member that was asked for it.
     * @throws std::length_error.
     */
    inline
    void
    container_throw_length_error(
        const char* _message
    )
    {
        #if RE_STD_HAS_EXCEPTIONS
            throw std::length_error(_message);
        #else
            static_cast<void>(_message);
            std::abort();
        #endif
    }

    /**
     * @brief Reports a place where there is no element.
     *
     * @warning With exceptions off it aborts the program.
     *
     * @param[in] _message  the member that was asked for it.
     * @throws std::out_of_range.
     */
    inline
    void
    container_throw_out_of_range(
        const char* _message
    )
    {
        #if RE_STD_HAS_EXCEPTIONS
            throw std::out_of_range(_message);
        #else
            static_cast<void>(_message);
            std::abort();
        #endif
    }


//==============================================================================
// 2.  THE ALLOCATOR
//==============================================================================

#if !RE_STD_LANG_IS_CPP11_OR_HIGHER

    // container_selects
    //   trait: whether an Allocator says by itself which allocator a copy of a
    // container has, as C++11's allocators may and pmr's does.
    template<typename Allocator>
    struct container_selects
    {
        // no, yes
        //   type: the answers, which have two sizes.
        typedef char no;

        struct yes
        {
            char answer[2];
        };

        // member
        //   struct: declared only: a name for such a member.
        template<typename Class,
                 Class (Class::*)() const>
        struct member;

        // has
        //   function: declared only: whether there is one.
        template<typename Class>
        static
        yes
        has(
            member<Class, &Class::select_on_container_copy_construction>*
        );

        template<typename Class>
        static no has(...);

        // value
        //   constant: whether.
        static const bool value = (sizeof(has<Allocator>(0)) == sizeof(yes));
    };

    // container_selected
    //   struct: finds the allocator of a copy: the one that there is.
    template<bool Selects>
    struct container_selected
    {
        /**
         * @brief Finds it.
         *
         * @param[in] _allocator  the allocator of the container.
         * @return the allocator.
         */
        template<typename Allocator>
        static
        Allocator
        of(
            const Allocator& _allocator
        )
        {
            return _allocator;
        }
    };

    // container_selected<true>
    //   struct: finds the one that the allocator says.
    template<>
    struct container_selected<true>
    {
        /**
         * @brief Finds it.
         *
         * @param[in] _allocator  the allocator of the container.
         * @return the allocator.
         */
        template<typename Allocator>
        static
        Allocator
        of(
            const Allocator& _allocator
        )
        {
            return _allocator.select_on_container_copy_construction();
        }
    };

#endif  // !RE_STD_LANG_IS_CPP11_OR_HIGHER

    // container_memory
    //   trait: what a container asks of its allocator: allocator_traits from
    // C++11, and the allocator itself below, where that is not there.
    template<typename Allocator>
    struct container_memory
    {
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        // traits
        //   type: the allocator's traits.
        typedef allocator_traits<Allocator> traits;

        // pointer
        //   type: what the allocator gives.
        typedef typename traits::pointer pointer;

        // const_pointer
        //   type: the same, to const.
        typedef typename traits::const_pointer const_pointer;

        // size_type
        //   type: a count of elements.
        typedef typename traits::size_type size_type;

        // difference_type
        //   type: the places from one element to another.
        typedef typename traits::difference_type difference_type;

        // follows_copy
        //   constant: whether copy assignment takes the source's allocator.
        static const bool follows_copy =
            traits::propagate_on_container_copy_assignment::value;

        // follows_move
        //   constant: whether move assignment takes the source's allocator.
        static const bool follows_move =
            traits::propagate_on_container_move_assignment::value;

        // follows_swap
        //   constant: whether swap swaps the allocators.
        static const bool follows_swap =
            traits::propagate_on_container_swap::value;

        // always_equal
        //   constant: whether any two of the allocators are equal.
        static const bool always_equal = traits::is_always_equal::value;

        // rebind
        //   trait: the allocator, for elements of another type.
        template<typename Other>
        struct rebind
        {
            // type
            //   type: its kind for an Other.
            typedef typename traits::template rebind_alloc<Other> type;
        };

        /**
         * @brief Gets room for elements.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _count      how many elements.
         * @return the room.
         */
        static RE_STD_CONSTEXPR_CPP20
        pointer
        take(
            Allocator& _allocator,
            size_type  _count
        )
        {
            return traits::allocate(_allocator,
                                    _count);
        }

        /**
         * @brief Gives room back.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         the room.
         * @param[in]     _count      how many elements it was asked for.
         */
        static RE_STD_CONSTEXPR_CPP20
        void
        give(
            Allocator& _allocator,
            pointer    _at,
            size_type  _count
        ) RE_STD_NOEXCEPT
        {
            traits::deallocate(_allocator,
                               _at,
                               _count);

            return;
        }

        /**
         * @brief Finds the most elements the allocator can give.
         *
         * @param[in] _allocator  the allocator.
         * @return the count.
         */
        static RE_STD_CONSTEXPR_CPP20
        size_type
        most(
            const Allocator& _allocator
        ) RE_STD_NOEXCEPT
        {
            return traits::max_size(_allocator);
        }

        /**
         * @brief Finds the allocator of a copy of a container.
         *
         * @param[in] _allocator  the allocator of the container.
         * @return the allocator.
         */
        static RE_STD_CONSTEXPR_CPP20
        Allocator
        for_copy(
            const Allocator& _allocator
        )
        {
            return traits::select_on_container_copy_construction(_allocator);
        }

        /**
         * @brief Makes an element, by the allocator if it has a way of its own.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         where, in room that has none there.
         * @param[in]     _args       what of.
         */
        template<typename Type,
                 typename... Args>
        static RE_STD_CONSTEXPR_CPP20
        void
        make(
            Allocator& _allocator,
            Type*      _at,
            Args&&...  _args
        )
        {
            traits::construct(_allocator,
                              _at,
                              re_std::forward<Args>(_args)...);

            return;
        }

        /**
         * @brief Destroys an element, by the allocator if it has a way of its
         *        own.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         where it is.
         */
        template<typename Type>
        static RE_STD_CONSTEXPR_CPP20
        void
        unmake(
            Allocator& _allocator,
            Type*      _at
        ) RE_STD_NOEXCEPT
        {
            traits::destroy(_allocator,
                            _at);

            return;
        }

#else

        // pointer
        //   type: what the allocator gives.
        typedef typename Allocator::pointer pointer;

        // const_pointer
        //   type: the same, to const.
        typedef typename Allocator::const_pointer const_pointer;

        // size_type
        //   type: a count of elements.
        typedef typename Allocator::size_type size_type;

        // difference_type
        //   type: the places from one element to another.
        typedef typename Allocator::difference_type difference_type;

        // follows_copy
        //   constant: false: an assignment keeps the target's allocator.
        static const bool follows_copy = false;

        // follows_move
        //   constant: false.
        static const bool follows_move = false;

        // follows_swap
        //   constant: true: the storage goes, and its allocator with it.
        static const bool follows_swap = true;

        // always_equal
        //   constant: false: the allocators are asked.
        static const bool always_equal = false;

        // rebind
        //   trait: the allocator, for elements of another type.
        template<typename Other>
        struct rebind
        {
            // type
            //   type: its kind for an Other.
            typedef typename Allocator::template rebind<Other>::other type;
        };

        /**
         * @brief Gets room for elements.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _count      how many elements.
         * @return the room.
         */
        static
        pointer
        take(
            Allocator& _allocator,
            size_type  _count
        )
        {
            return _allocator.allocate(_count);
        }

        /**
         * @brief Gives room back.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         the room.
         * @param[in]     _count      how many elements it was asked for.
         */
        static
        void
        give(
            Allocator& _allocator,
            pointer    _at,
            size_type  _count
        )
        {
            _allocator.deallocate(_at,
                                  _count);

            return;
        }

        /**
         * @brief Finds the most elements the allocator can give.
         *
         * @param[in] _allocator  the allocator.
         * @return the count.
         */
        static
        size_type
        most(
            const Allocator& _allocator
        )
        {
            return _allocator.max_size();
        }

        /**
         * @brief Finds the allocator of a copy of a container.
         *
         * @param[in] _allocator  the allocator of the container.
         * @return the allocator: the same, unless it says another.
         */
        static
        Allocator
        for_copy(
            const Allocator& _allocator
        )
        {
            return container_selected<
                container_selects<Allocator>::value>::of(_allocator);
        }

        /**
         * @brief Makes a copy of an element, by the allocator.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         where, in room that has none there.
         * @param[in]     _value      the element.
         */
        template<typename Type>
        static
        void
        make(
            Allocator&  _allocator,
            Type*       _at,
            const Type& _value
        )
        {
            _allocator.construct(_at,
                                 _value);

            return;
        }

        /**
         * @brief Makes an element of something else, by the allocator, which
         *        takes no more than an element.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         where, in room that has none there.
         * @param[in]     _value      what of.
         */
        template<typename Type,
                 typename Value>
        static
        void
        make(
            Allocator&   _allocator,
            Type*        _at,
            const Value& _value
        )
        {
            _allocator.construct(_at,
                                 Type(_value));

            return;
        }

        /**
         * @brief Destroys an element, by the allocator.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         where it is.
         */
        template<typename Type>
        static
        void
        unmake(
            Allocator& _allocator,
            Type*      _at
        )
        {
            _allocator.destroy(_at);

            return;
        }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER
    };

    // container_follow
    //   class: what is done to an allocator that stays with its
    // container: nothing.
    template<bool Follows>
    struct container_follow
    {
        /**
         * @brief Leaves the allocator as it is.
         */
        template<typename Allocator>
        static RE_STD_CONSTEXPR_CPP20
        void
        copy(
            Allocator&,
            const Allocator&
        ) RE_STD_NOEXCEPT
        {
            return;
        }

        /**
         * @brief Leaves the allocators as they are.
         */
        template<typename Allocator>
        static RE_STD_CONSTEXPR_CPP20
        void
        swap(
            Allocator&,
            Allocator&
        ) RE_STD_NOEXCEPT
        {
            return;
        }
    };

    // container_follow<true>
    //   class: what is done to an allocator that goes with the elements.
    template<>
    struct container_follow<true>
    {
        /**
         * @brief Copies an allocator.
         *
         * @param[out] _to    the target's.
         * @param[in]  _from  the source's.
         */
        template<typename Allocator>
        static RE_STD_CONSTEXPR_CPP20
        void
        copy(
            Allocator&       _to,
            const Allocator& _from
        )
        {
            _to = _from;

            return;
        }

        /**
         * @brief Swaps two allocators.
         *
         * @param[in,out] _first   one.
         * @param[in,out] _second  the other.
         */
        template<typename Allocator>
        static RE_STD_CONSTEXPR_CPP20
        void
        swap(
            Allocator& _first,
            Allocator& _second
        )
        {
            // by its full name: one of a type of std's would find std's too
            re_std::swap(_first,
                         _second);

            return;
        }
    };

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

    // container_if_allocator
    //   type: void where Type is an allocator, and nothing elsewhere: what a
    // container is deduced from has to tell.
    template<typename Type>
    using container_if_allocator =
        void_t
        <
            typename Type::value_type,
            decltype(re_std::declval<Type&>().allocate(std::size_t()))
        >;

    // container_is_allocator
    //   trait: whether Type is an allocator: not here.
    template<typename Type,
             typename = void>
    struct container_is_allocator
        : false_type
    {};

    // container_is_allocator<Type, container_if_allocator<Type> >
    //   trait: it is.
    template<typename Type>
    struct container_is_allocator<Type, container_if_allocator<Type> >
        : true_type
    {};

    // container_if_order
    //   type: int where Type is no allocator, and nothing elsewhere: what a
    // container is deduced from may be given either in one place.
    template<typename Type>
    using container_if_order =
        typename enable_if<!container_is_allocator<Type>::value, int>::type;

    // container_size
    //   trait: what a container counts its elements in: nothing, where
    // Allocator is no allocator, so that no container is deduced of it.
    template<typename Allocator,
             typename = void>
    struct container_size
    {
    };

    // container_size<Allocator, container_if_allocator<Allocator> >
    //   trait: the allocator's size_type.
    template<typename Allocator>
    struct container_size<Allocator, container_if_allocator<Allocator> >
    {
        // type
        //   type: the allocator's size_type.
        typedef typename container_memory<Allocator>::size_type type;
    };

#else

    // container_size
    //   trait: what a container counts its elements in.
    template<typename Allocator>
    struct container_size
    {
        // type
        //   type: the allocator's size_type.
        typedef typename container_memory<Allocator>::size_type type;
    };

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER


//==============================================================================
// 3.  THE HEAD
//==============================================================================

    // container_can_derive
    //   trait: whether an allocator may be a base, where it takes no room if it
    // has no members.
    template<typename Allocator>
    struct container_can_derive
    {
        // value
        //   constant: true, unless the allocator holds something or is final.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static const bool value = ( (is_empty<Allocator>::value) &&
                                    (!is_final<Allocator>::value) );
#else
        static const bool value = true;
#endif
    };

    // container_head
    //   class: a container's allocator, and the pointer to the room it has from
    // it.
    template<typename Allocator,
             typename Pointer,
             bool     Derives = container_can_derive<Allocator>::value>
    struct container_head
        : Allocator
    {
        // away
        //   the room the allocator gave; null while there is none.
        Pointer away;

        /**
         * @brief Makes a head with a new allocator, and no room.
         */
        RE_STD_CONSTEXPR_CPP20
        container_head()
            : Allocator(),
              away()
        {}

        /**
         * @brief Makes a head with an allocator, and no room.
         *
         * @param[in] _allocator  the allocator.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        container_head(
            const Allocator& _allocator
        )
            : Allocator(_allocator),
              away()
        {}

        /**
         * @brief Makes a head with an allocator, and what is to be beside it.
         *
         * @param[in] _allocator  the allocator.
         * @param[in] _away       the room, or what a container has instead.
         */
        RE_STD_CONSTEXPR_CPP20
        container_head(
            const Allocator& _allocator,
            const Pointer&   _away
        )
            : Allocator(_allocator),
              away(_away)
        {}

        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            /**
             * @brief Makes a head with an allocator that is moved, and what is
             *        to be beside it.
             *
             * @param[in,out] _allocator  the allocator.
             * @param[in]     _away       the room, or what a container has
             *                            instead.
             */
            RE_STD_CONSTEXPR_CPP20
            container_head(
                Allocator&&    _allocator,
                const Pointer& _away
            )
                : Allocator(re_std::move(_allocator)),
                  away(_away)
            {}
        #endif

        /**
         * @brief Gives the allocator.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        Allocator&
        memory() RE_STD_NOEXCEPT
        {
            return *this;
        }

        /**
         * @brief Gives the allocator.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const Allocator&
        memory() const RE_STD_NOEXCEPT
        {
            return *this;
        }
    };

    // container_head<Allocator, Pointer, false>
    //   class: the same, for an allocator that is no base.
    template<typename Allocator,
             typename Pointer>
    struct container_head<Allocator, Pointer, false>
    {
        // own
        //   the allocator.
        Allocator own;

        // away
        //   the room the allocator gave, or null.
        Pointer away;

        /**
         * @brief Makes a head with a new allocator, and no room.
         */
        RE_STD_CONSTEXPR_CPP20
        container_head()
            : own(),
              away()
        {}

        /**
         * @brief Makes a head with an allocator, and no room.
         *
         * @param[in] _allocator  the allocator.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        container_head(
            const Allocator& _allocator
        )
            : own(_allocator),
              away()
        {}

        /**
         * @brief Makes a head with an allocator, and what is to be beside it.
         *
         * @param[in] _allocator  the allocator.
         * @param[in] _away       the room, or what a container has instead.
         */
        RE_STD_CONSTEXPR_CPP20
        container_head(
            const Allocator& _allocator,
            const Pointer&   _away
        )
            : own(_allocator),
              away(_away)
        {}

        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            /**
             * @brief Makes a head with an allocator that is moved, and what is
             *        to be beside it.
             *
             * @param[in,out] _allocator  the allocator.
             * @param[in]     _away       the room, or what a container has
             *                            instead.
             */
            RE_STD_CONSTEXPR_CPP20
            container_head(
                Allocator&&    _allocator,
                const Pointer& _away
            )
                : own(re_std::move(_allocator)),
                  away(_away)
            {}
        #endif

        /**
         * @brief Gives the allocator.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        Allocator&
        memory() RE_STD_NOEXCEPT
        {
            return own;
        }

        /**
         * @brief Gives the allocator.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const Allocator&
        memory() const RE_STD_NOEXCEPT
        {
            return own;
        }
    };

    /**
     * @brief Gives the address a pointer holds.
     *
     * @param[in] _at  the pointer.
     * @return it.
     */
    template<typename Type>
    RE_STD_CONSTEXPR
    Type*
    container_address(
        Type* _at
    ) RE_STD_NOEXCEPT
    {
        return _at;
    }

    /**
     * @brief Gives the address an allocator's own kind of pointer holds.
     *
     * @param[in] _at  the pointer; not null.
     * @return the address.
     */
    template<typename Pointer>
    RE_STD_CONSTEXPR_CPP20
    typename iterator_traits<Pointer>::value_type*
    container_address(
        const Pointer& _at
    )
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            return re_std::to_address(_at);
        #else
            return &*_at;
        #endif
    }

    /**
     * @brief Makes characters or words in new room, where they have to be
     *        there before they are written: in a constant expression, as of
     *        C++26. Before that only re_std's allocator will do there, and has
     *        made them itself.
     *
     * @param[out] _at     the room.
     * @param[in]  _count  how many.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    void
    container_begin(
        Type*       _at,
        std::size_t _count
    ) RE_STD_NOEXCEPT
    {
        #if ( defined(__cpp_constexpr) && (__cpp_constexpr >= 202406L) )
            if (re_std::is_constant_evaluated())
            {
                for (std::size_t i = 0; i < _count; ++i)
                {
                    ::new (static_cast<void*>(_at + i)) Type();
                }
            }
        #else
            static_cast<void>(_at);
            static_cast<void>(_count);
        #endif

        return;
    }

    /**
     * @brief Gives the address that the room of a container begins at.
     *
     * @param[in] _at  the pointer to it.
     * @return the address.
     */
    template<typename Type>
    RE_STD_CONSTEXPR
    Type*
    container_start(
        Type* _at,
        std::size_t
    ) RE_STD_NOEXCEPT
    {
        return _at;
    }

    /**
     * @brief Gives the address that the room of a container begins at, where
     *        the pointer is of the allocator's own kind.
     *
     * @param[in] _at    the pointer to it.
     * @param[in] _room  how many elements it is for; for 0 there is none, and
     *                   the pointer is not asked.
     * @return the address, or null.
     */
    template<typename Pointer>
    RE_STD_CONSTEXPR_CPP20
    typename iterator_traits<Pointer>::value_type*
    container_start(
        const Pointer& _at,
        std::size_t    _room
    )
    {
        typedef typename iterator_traits<Pointer>::value_type Type;

        return (_room == 0) ? static_cast<Type*>(0)
                            : internal::container_address(_at);
    }


//==============================================================================
// 4.  WHAT A MEMBER TAKES
//==============================================================================

    // container_is_iterator
    //   trait: whether Type is an iterator that can be read, by its category.
    template<typename Type>
    struct container_is_iterator
    {
    private:
        // yes, no
        //   types: two sizes to tell apart.
        typedef char yes;
        struct no { char room[2]; };

        // chosen where it has such a category, and where it does not
        template<typename Iterator>
        static yes test(
            typename enable_if
            <
                is_base_of
                <
                    input_iterator_tag,
                    typename iterator_traits<Iterator>::iterator_category
                >::value,
                int
            >::type*);
        template<typename Iterator>
        static no  test(...);

    public:
        // value
        //   constant: whether it is.
        static const bool value = (sizeof(test<Type>(0)) == sizeof(yes));
    };

    // container_if_iterator
    //   trait: Result where Type is an iterator, and nothing elsewhere.
    template<typename Type,
             typename Result = int>
    struct container_if_iterator
        : enable_if<container_is_iterator<Type>::value, Result>
    {
    };

    /**
     * @brief Counts what two iterators have between them, where counting does
     *        not use it up.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     * @return the count.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    std::size_t
    container_distance(
        Iterator _first,
        Iterator _last,
        forward_iterator_tag
    )
    {
        return static_cast<std::size_t>(re_std::distance(_first,
                                                         _last));
    }

    /**
     * @brief Counts nothing, for iterators that can be walked once.
     *
     * @return 0: not known.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    std::size_t
    container_distance(
        Iterator,
        Iterator,
        input_iterator_tag
    )
    {
        return 0;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // container_if_range
    //   trait: Result where Range is a range whose elements convert to Type,
    // and nothing elsewhere: here, where it is no range.
    template<typename Range,
             typename Type,
             typename Result = int,
             bool     IsRange = input_range<Range>::value>
    struct container_if_range
    {
    };

    // container_if_range<Range, Type, Result, true>
    //   trait: Result where the range's elements convert.
    template<typename Range,
             typename Type,
             typename Result>
    struct container_if_range<Range, Type, Result, true>
        : enable_if
          <
              is_convertible
              <
                  decltype(*ranges::begin(re_std::declval<Range&>())),
                  Type
              >::value,
              Result
          >
    {
    };

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // internal

}  // re_std


#endif  // RE_STD_MEMORY_CONTAINER_MEMORY_HPP
