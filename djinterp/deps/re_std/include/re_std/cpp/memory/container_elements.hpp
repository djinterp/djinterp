/*******************************************************************************
* re_std [memory]                                         container_elements.hpp
*
* What a container does with its elements, where many lie side by side:
*   they are made in room that has none, moved to other room, given values and
* destroyed; and if one of those steps throws, what was done till then is undone
* by a guard's destructor. <vector> and <deque> have it.
*
*   ELEMENTS THAT ARE NO MORE THAN THEIR BYTES, those of a trivially copyable
* type, are copied and moved as bytes, many at once, unless the allocator has a
* way of its own to make one.
*
*   NEW ELEMENTS COME FROM A SOURCE, which makes any number of them in empty
* room, or gives values to ones that are there: from nothing, from one value, or
* from an iterator. A container's members that take several elements share the
* code that finds room for them, and differ in the source.
*
*   IN A CONSTANT EXPRESSION the room that re_std's allocator gives is an array,
* whose elements are there from the start and are destroyed with it. An element
* is made there by an assignment, up to C++26, where the compiler has constexpr
* placement new and the room is empty there too.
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
* path:      /include/re_std/cpp/memory/container_elements.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HOW ELEMENTS MAY BE TREATED
    ---------------------------
2.  WHAT IS DONE TO THEM
    --------------------
3.  WHAT IS UNDONE AT ITS END
    -------------------------
4.  WHAT NEW ONES ARE MADE OF
    -------------------------
*/

#ifndef RE_STD_MEMORY_CONTAINER_ELEMENTS_HPP
#define RE_STD_MEMORY_CONTAINER_ELEMENTS_HPP 1

// re_std
#include "../../config.hpp"                          // RE_STD_* configuration
#include "./allocator.hpp"                           // allocator
#include "./container_memory.hpp"                    // container_memory
#include "../iterator/pointer_iterator.hpp"          // pointer_iterator
#include "../type_traits/integral_constant.hpp"      // integral_constant
#include "../type_traits/is_trivially_copyable.hpp"  // is_trivially_copyable

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "./addressof.hpp"                                   // addressof
    #include "../type_traits/is_nothrow_move_constructible.hpp"  // the trait
    #include "../type_traits/is_trivially_destructible.hpp"      // the trait
    #include "../type_traits/void_t.hpp"                         // void_t
    #include "../utility/declval.hpp"                            // declval
    #include "../utility/forward.hpp"                            // forward
    #include "../utility/move_if_noexcept.hpp"                   // the function
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../type_traits/is_constant_evaluated.hpp"     // the function
    #include "../type_traits/is_constructible.hpp"          // is_constructible
    #include "../type_traits/is_default_constructible.hpp"  // the trait
    #include "../type_traits/is_move_assignable.hpp"        // the trait
#endif

// std
#include <cstddef>  // size_t
#include <cstring>  // memcpy, memmove


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  HOW ELEMENTS MAY BE TREATED
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // container_makes_itself
    //   trait: whether an allocator has a way of its own to make an element: a
    // member construct.
    template<typename Allocator,
             typename Type,
             typename = void>
    struct container_makes_itself
        : false_type
    {};

    // container_makes_itself<Allocator, Type, void_t<...> >
    //   trait: true, where it has one.
    template<typename Allocator,
             typename Type>
    struct container_makes_itself
    <
        Allocator,
        Type,
        void_t<decltype(re_std::declval<Allocator&>().construct(
                            re_std::declval<Type*>(),
                            re_std::declval<Type>()))>
    >
        : true_type
    {};

    // container_is_plain
    //   trait: whether an allocator leaves it to the language how an element is
    // made and destroyed.
    template<typename Allocator>
    struct container_is_plain
        : integral_constant
          <
              bool,
              !container_makes_itself
              <
                  Allocator,
                  typename container_memory<Allocator>::traits::value_type
              >::value
          >
    {};

#else

    // container_is_plain
    //   trait: whether an allocator leaves it to the language how an element is
    // made and destroyed. Below C++11 it always has a way of its own.
    template<typename Allocator>
    struct container_is_plain
        : false_type
    {};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // container_is_plain<allocator<Type> >
    //   trait: true: what re_std's has for it is what the language does.
    template<typename Type>
    struct container_is_plain<allocator<Type> >
        : true_type
    {};

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // container_is_alive
    //   trait: whether the room that an allocator gives in a constant
    // expression has elements in it from the start. re_std's makes an array
    // there, for room without elements is given there by std's alone.
    template<typename Allocator>
    struct container_is_alive
        : false_type
    {};

    #if ( !defined(__cpp_constexpr) || (__cpp_constexpr < 202406L) )
        // container_is_alive<allocator<Type> >
        //   trait: whether it can make that array. From C++26 on it empties it.
        template<typename Type>
        struct container_is_alive<allocator<Type> >
            : is_default_constructible<Type>
        {};
    #endif

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Gives an element away.
     *
     * @param[in,out] _value  the element.
     * @return it, to be moved from.
     */
    template<typename Type>
    RE_STD_CONSTEXPR
    Type&&
    container_pass(
        Type& _value
    ) RE_STD_NOEXCEPT
    {
        return static_cast<Type&&>(_value);
    }

    /**
     * @brief Gives an element away, unless moving it might throw and it can be
     *        copied.
     *
     * @param[in,out] _value  the element.
     * @return it, to be moved from, or to be copied.
     */
    template<typename Type>
    RE_STD_CONSTEXPR
    decltype(re_std::move_if_noexcept(re_std::declval<Type&>()))
    container_pass_safely(
        Type& _value
    ) RE_STD_NOEXCEPT
    {
        return re_std::move_if_noexcept(_value);
    }

#else

    /**
     * @brief Gives an element to be copied, as there are no moves.
     *
     * @param[in] _value  the element.
     * @return it.
     */
    template<typename Type>
    const Type&
    container_pass(
        const Type& _value
    )
    {
        return _value;
    }

    /**
     * @brief Gives an element to be copied, as there are no moves.
     *
     * @param[in] _value  the element.
     * @return it.
     */
    template<typename Type>
    const Type&
    container_pass_safely(
        const Type& _value
    )
    {
        return _value;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 2.  WHAT IS DONE TO THEM
//==============================================================================

    template<typename Type,
             typename Allocator>
    class container_rollback;

    // container_work
    //   class: what is done to the elements of a container, one by one or many
    // at once: as bytes where they are no more than that.
    template<typename Type,
             typename Allocator>
    struct container_work
    {
        // memory
        //   type: what is asked of the allocator.
        typedef container_memory<Allocator> memory;

        // by_bytes
        //   type: whether elements are copied, moved and destroyed as bytes.
        typedef integral_constant
                <
                    bool,
                    ( (is_trivially_copyable<Type>::value) &&
                      (container_is_plain<Allocator>::value) )
                >
                    by_bytes;

        // silently
        //   type: whether nothing is done to destroy one.
        // going
        //   type: how elements go to other room. 2: as bytes. 1: one after the
        // other, each destroyed as it has gone, for no move can throw. 0: all
        // of them, and then the old ones are destroyed.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        typedef integral_constant
                <
                    bool,
                    ( (is_trivially_destructible<Type>::value) &&
                      (container_is_plain<Allocator>::value) )
                >
                    silently;
        typedef integral_constant
                <
                    int,
                    by_bytes::value
                        ? 2
                        : ( ( (is_nothrow_move_constructible<Type>::value) &&
                              (container_is_plain<Allocator>::value) ) ? 1 : 0 )
                >
                    going;
#else
        typedef by_bytes                                        silently;
        typedef integral_constant<int, by_bytes::value ? 2 : 0> going;
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

        // is_alive
        //   constant: whether the room has elements in it in a constant
        // expression.
        static constexpr bool is_alive = container_is_alive<Allocator>::value;

        // can_remake
        //   trait: whether such an element can be made anew there.
        template<typename... Args>
        struct can_remake
            : integral_constant
              <
                  bool,
                  ( (is_constructible<Type, Args...>::value) &&
                    (is_move_assignable<Type>::value) )
              >
        {};

        /**
         * @brief Makes an element anew in a constant expression, where there is
         *        one already.
         *
         * @param[out] _at    where.
         * @param[in]  _args  what of.
         */
        template<typename... Args>
        static constexpr
        void
        remake(
            Type*     _at,
            Args&&... _args
        )
        {
            *_at = Type(re_std::forward<Args>(_args)...);

            return;
        }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Makes an element in room that has none there.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[out]    _at         where.
         * @param[in]     _args       what of.
         */
        template<typename... Args>
        static RE_STD_CONSTEXPR_CPP20
        void
        make(
            Allocator& _allocator,
            Type*      _at,
            Args&&...  _args
        )
        {
            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                if constexpr ( (is_alive) &&
                               (can_remake<Args...>::value) )
                {
                    if (re_std::is_constant_evaluated())
                    {
                        remake(_at,
                               re_std::forward<Args>(_args)...);

                        return;
                    }
                }
            #endif

            memory::make(_allocator,
                         _at,
                         re_std::forward<Args>(_args)...);

            return;
        }

#else

        /**
         * @brief Makes an element in room that has none there.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[out]    _at         where.
         * @param[in]     _value      what of.
         */
        template<typename Value>
        static
        void
        make(
            Allocator&   _allocator,
            Type*        _at,
            const Value& _value
        )
        {
            memory::make(_allocator,
                         _at,
                         _value);

            return;
        }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Destroys elements.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in,out] _first      the first.
         * @param[in,out] _last       the end.
         */
        static RE_STD_CONSTEXPR_CPP20
        void
        unmake(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last
        ) RE_STD_NOEXCEPT
        {
            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                if constexpr (is_alive)
                {
                    if (re_std::is_constant_evaluated())
                    {
                        // the array destroys them at its end; what they hold
                        // goes now
                        if constexpr ( (!silently::value) &&
                                       (can_remake<>::value) )
                        {
                            for (; _first != _last; ++_first)
                            {
                                remake(_first);
                            }
                        }

                        return;
                    }
                }
            #endif

            m_unmake(_allocator,
                     _first,
                     _last,
                     silently());

            return;
        }

        /**
         * @brief Moves elements to room that has none, or copies them there
         *        where a move might throw. If one does, those that were made
         *        are destroyed.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in,out] _first      the first.
         * @param[in,out] _last       the end.
         * @param[out]    _to         where to.
         * @return the end of those there.
         */
        static RE_STD_CONSTEXPR_CPP20
        Type*
        transfer(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last,
            Type*      _to
        )
        {
            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                if (re_std::is_constant_evaluated())
                {
                    return m_transfer(_allocator,
                                      _first,
                                      _last,
                                      _to,
                                      integral_constant<int, 0>());
                }
            #endif

            return m_transfer(_allocator,
                              _first,
                              _last,
                              _to,
                              going());
        }

        /**
         * @brief Destroys the elements that a transfer has left where they
         *        were.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in,out] _first      the first.
         * @param[in,out] _last       the end.
         */
        static RE_STD_CONSTEXPR_CPP20
        void
        settle(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last
        ) RE_STD_NOEXCEPT
        {
            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                if (re_std::is_constant_evaluated())
                {
                    unmake(_allocator,
                           _first,
                           _last);

                    return;
                }
            #endif

            m_settle(_allocator,
                     _first,
                     _last,
                     going());

            return;
        }

        /**
         * @brief Moves elements some places down, over those that are there.
         *
         * @param[in,out] _first  the first.
         * @param[in,out] _last   the end.
         * @param[out]    _to     where to; before the first.
         * @return the end of those there.
         */
        static RE_STD_CONSTEXPR_CPP20
        Type*
        shift_down(
            Type* _first,
            Type* _last,
            Type* _to
        )
        {
            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                if (re_std::is_constant_evaluated())
                {
                    return m_shift_down(_first,
                                        _last,
                                        _to,
                                        false_type());
                }
            #endif

            return m_shift_down(_first,
                                _last,
                                _to,
                                by_bytes());
        }

    private:
        /**
         * @brief Destroys elements by doing nothing.
         */
        static RE_STD_CONSTEXPR_CPP20
        void
        m_unmake(
            Allocator&,
            Type*,
            Type*,
            true_type
        ) RE_STD_NOEXCEPT
        {
            return;
        }

        /**
         * @brief Destroys elements one by one.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in,out] _first      the first.
         * @param[in,out] _last       the end.
         */
        static RE_STD_CONSTEXPR_CPP20
        void
        m_unmake(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last,
            false_type
        ) RE_STD_NOEXCEPT
        {
            for (; _first != _last; ++_first)
            {
                memory::unmake(_allocator,
                               _first);
            }

            return;
        }

        /**
         * @brief Moves elements to room that has none, as bytes.
         *
         * @param[in]  _first  the first.
         * @param[in]  _last   the end.
         * @param[out] _to     where to.
         * @return the end of those there.
         */
        static RE_STD_CONSTEXPR_CPP20
        Type*
        m_transfer(
            Allocator&,
            Type* _first,
            Type* _last,
            Type* _to,
            integral_constant<int, 2>
        ) RE_STD_NOEXCEPT
        {
            const std::size_t count = static_cast<std::size_t>(_last - _first);

            if (count != 0)
            {
                std::memcpy(static_cast<void*>(_to),
                            static_cast<const void*>(_first),
                            count * sizeof(Type));
            }

            return _to + count;
        }

        /**
         * @brief Moves elements to room that has none, and destroys each as it
         *        has gone.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in,out] _first      the first.
         * @param[in,out] _last       the end.
         * @param[out]    _to         where to.
         * @return the end of those there.
         */
        static RE_STD_CONSTEXPR_CPP20
        Type*
        m_transfer(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last,
            Type*      _to,
            integral_constant<int, 1>
        ) RE_STD_NOEXCEPT
        {
            for (; _first != _last; ++_first, ++_to)
            {
                memory::make(_allocator,
                             _to,
                             internal::container_pass(*_first));
                memory::unmake(_allocator,
                               _first);
            }

            return _to;
        }

        /**
         * @brief Moves elements to room that has none, or copies them, and
         *        leaves the old ones where they are.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in,out] _first      the first.
         * @param[in,out] _last       the end.
         * @param[out]    _to         where to.
         * @return the end of those there.
         */
        static RE_STD_CONSTEXPR_CPP20
        Type*
        m_transfer(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last,
            Type*      _to,
            integral_constant<int, 0>
        )
        {
            container_rollback<Type, Allocator> made(_allocator,
                                                     _to);

            for (; _first != _last; ++_first, ++made.last)
            {
                make(_allocator,
                     made.last,
                     internal::container_pass_safely(*_first));
            }

            return made.keep();
        }

        /**
         * @brief Does nothing: the elements have gone.
         */
        template<int Going>
        static RE_STD_CONSTEXPR_CPP20
        void
        m_settle(
            Allocator&,
            Type*,
            Type*,
            integral_constant<int, Going>
        ) RE_STD_NOEXCEPT
        {
            return;
        }

        /**
         * @brief Destroys the old elements.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in,out] _first      the first.
         * @param[in,out] _last       the end.
         */
        static RE_STD_CONSTEXPR_CPP20
        void
        m_settle(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last,
            integral_constant<int, 0>
        ) RE_STD_NOEXCEPT
        {
            unmake(_allocator,
                   _first,
                   _last);

            return;
        }

        /**
         * @brief Moves elements some places down, as bytes.
         *
         * @param[in]  _first  the first.
         * @param[in]  _last   the end.
         * @param[out] _to     where to.
         * @return the end of those there.
         */
        static RE_STD_CONSTEXPR_CPP20
        Type*
        m_shift_down(
            Type* _first,
            Type* _last,
            Type* _to,
            true_type
        ) RE_STD_NOEXCEPT
        {
            const std::size_t count = static_cast<std::size_t>(_last - _first);

            if (count != 0)
            {
                std::memmove(static_cast<void*>(_to),
                             static_cast<const void*>(_first),
                             count * sizeof(Type));
            }

            return _to + count;
        }

        /**
         * @brief Moves elements some places down, one by one.
         *
         * @param[in,out] _first  the first.
         * @param[in,out] _last   the end.
         * @param[out]    _to     where to.
         * @return the end of those there.
         */
        static RE_STD_CONSTEXPR_CPP20
        Type*
        m_shift_down(
            Type* _first,
            Type* _last,
            Type* _to,
            false_type
        )
        {
            for (; _first != _last; ++_first, ++_to)
            {
                *_to = internal::container_pass(*_first);
            }

            return _to;
        }
    };


//==============================================================================
// 3.  WHAT IS UNDONE AT ITS END
//==============================================================================

    // container_room
    //   class: room from an allocator, which goes back at its end.
    template<typename Allocator>
    class container_room
    {
        typedef container_memory<Allocator> memory;

        Allocator& m_allocator;

        container_room(const container_room&);
        container_room& operator=(const container_room&);

    public:
        // value_type, pointer, size_type
        //   type: the allocator's.
        typedef typename Allocator::value_type value_type;
        typedef typename memory::pointer       pointer;
        typedef typename memory::size_type     size_type;

        // at, count
        //   the room, and how many elements it is for.
        pointer   at;
        size_type count;

        /**
         * @brief Gets room.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _count      how many elements for.
         */
        RE_STD_CONSTEXPR_CPP20
        container_room(
            Allocator& _allocator,
            size_type  _count
        )
            : m_allocator(_allocator),
              at(),
              count(_count)
        {
            if (_count != 0)
            {
                at = memory::take(_allocator,
                                  _count);
            }
        }

        /**
         * @brief Gives it back.
         */
        RE_STD_CONSTEXPR_CPP20
        ~container_room()
        {
            if (count != 0)
            {
                memory::give(m_allocator,
                             at,
                             count);
            }
        }

        /**
         * @brief Gives the address that it begins at.
         *
         * @return the address.
         */
        RE_STD_CONSTEXPR_CPP20
        value_type*
        start() const RE_STD_NOEXCEPT
        {
            return internal::container_start(at,
                                             count);
        }
    };

    // container_rollback
    //   class: elements that are destroyed at its end, unless they are kept.
    template<typename Type,
             typename Allocator>
    class container_rollback
    {
        Allocator& m_allocator;
        Type*      m_first;

        container_rollback(const container_rollback&);
        container_rollback& operator=(const container_rollback&);

    public:
        // last
        //   the end of the elements that were made.
        Type* last;

        /**
         * @brief Begins with no elements.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         where the first is to be.
         */
        RE_STD_CONSTEXPR_CPP20
        container_rollback(
            Allocator& _allocator,
            Type*      _at
        ) RE_STD_NOEXCEPT
            : m_allocator(_allocator),
              m_first(_at),
              last(_at)
        {}

        /**
         * @brief Begins with some.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _first      the first.
         * @param[in]     _last       the end.
         */
        RE_STD_CONSTEXPR_CPP20
        container_rollback(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last
        ) RE_STD_NOEXCEPT
            : m_allocator(_allocator),
              m_first(_first),
              last(_last)
        {}

        /**
         * @brief Destroys them.
         */
        RE_STD_CONSTEXPR_CPP20
        ~container_rollback()
        {
            container_work<Type, Allocator>::unmake(m_allocator,
                                                    m_first,
                                                    last);
        }

        /**
         * @brief Keeps them.
         *
         * @return their end.
         */
        RE_STD_CONSTEXPR_CPP20
        Type*
        keep() RE_STD_NOEXCEPT
        {
            m_first = last;

            return last;
        }
    };

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // container_spare
    //   class: an element by itself, made by the allocator of a container.
    template<typename Type,
             typename Allocator>
    class container_spare
    {
        typedef container_memory<Allocator> memory;

        union
        {
            char m_none;
            Type m_value;
        };

        Allocator& m_allocator;

    public:
        container_spare(const container_spare&) = delete;
        container_spare& operator=(const container_spare&) = delete;

        /**
         * @brief Makes the element.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _args       what of.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20 explicit
        container_spare(
            Allocator& _allocator,
            Args&&...  _args
        )
            : m_none(),
              m_allocator(_allocator)
        {
            memory::make(m_allocator,
                         re_std::addressof(m_value),
                         re_std::forward<Args>(_args)...);
        }

        /**
         * @brief Destroys it.
         */
        RE_STD_CONSTEXPR_CPP20
        ~container_spare()
        {
            memory::unmake(m_allocator,
                           re_std::addressof(m_value));
        }

        /**
         * @brief Gives it.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        Type&
        value() RE_STD_NOEXCEPT
        {
            return m_value;
        }
    };

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 4.  WHAT NEW ONES ARE MADE OF
//==============================================================================

    // container_blanks
    //   class: new elements that are made of nothing.
    template<typename Type,
             typename Allocator>
    class container_blanks
    {
        typedef container_work<Type, Allocator> work;

    public:
        /**
         * @brief Makes elements.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[out]    _first      where the first is to be.
         * @param[out]    _last       the end of them.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        build(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last
        )
        {
            container_rollback<Type, Allocator> made(_allocator,
                                                     _first);

            for (; made.last != _last; ++made.last)
            {
                #if RE_STD_LANG_IS_CPP11_OR_HIGHER
                    work::make(_allocator,
                               made.last);
                #else
                    work::make(_allocator,
                               made.last,
                               Type());
                #endif
            }

            made.keep();

            return;
        }
    };

    // container_copies
    //   class: new elements that are copies of one value.
    template<typename Type,
             typename Allocator>
    class container_copies
    {
        typedef container_work<Type, Allocator> work;

        const Type& m_value;

    public:
        /**
         * @brief Takes the value.
         *
         * @param[in] _value  the value.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        container_copies(
            const Type& _value
        ) RE_STD_NOEXCEPT
            : m_value(_value)
        {}

        /**
         * @brief Makes elements.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[out]    _first      where the first is to be.
         * @param[out]    _last       the end of them.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        build(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last
        )
        {
            container_rollback<Type, Allocator> made(_allocator,
                                                     _first);

            for (; made.last != _last; ++made.last)
            {
                work::make(_allocator,
                           made.last,
                           m_value);
            }

            made.keep();

            return;
        }

        /**
         * @brief Gives elements that are there new values.
         *
         * @param[out] _first  the first.
         * @param[out] _last   the end.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        assign(
            Type* _first,
            Type* _last
        )
        {
            for (; _first != _last; ++_first)
            {
                *_first = m_value;
            }

            return;
        }
    };

    // container_moved
    //   class: one new element, which another one is moved to.
    template<typename Type,
             typename Allocator>
    class container_moved
    {
        typedef container_work<Type, Allocator> work;

        Type& m_value;

    public:
        /**
         * @brief Takes the element.
         *
         * @param[in,out] _value  the element.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        container_moved(
            Type& _value
        ) RE_STD_NOEXCEPT
            : m_value(_value)
        {}

        /**
         * @brief Makes elements.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[out]    _first      where the first is to be.
         * @param[out]    _last       the end of them.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        build(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last
        )
        {
            work::make(_allocator,
                       _first,
                       internal::container_pass(m_value));
            static_cast<void>(_last);

            return;
        }
    };

    // container_place
    //   trait: what a run of elements is read by: a pointer where they lie side
    // by side and are bytes, and otherwise the iterator itself.
    template<typename Iterator,
             typename Type,
             bool     ByBytes>
    struct container_place
    {
        // type
        //   type: Iterator.
        typedef Iterator type;

        // is_bytes
        //   type: whether it is such a pointer.
        typedef false_type is_bytes;

        /**
         * @brief Gives the iterator, which may be one that cannot be copied.
         *
         * @param[in,out] _at  the iterator.
         * @return it.
         */
        static RE_STD_CONSTEXPR_CPP20
        Iterator
        of(
            Iterator& _at
        )
        {
            return Iterator(internal::container_pass(_at));
        }
    };

    // container_place<Type*, Type, true>
    //   trait: a pointer.
    template<typename Type>
    struct container_place<Type*, Type, true>
    {
        // type
        //   type: const Type*.
        typedef const Type* type;

        // is_bytes
        //   type: true_type.
        typedef true_type is_bytes;

        /**
         * @brief Gives the pointer.
         *
         * @param[in] _at  where the element is.
         * @return it.
         */
        static RE_STD_CONSTEXPR_CPP20
        const Type*
        of(
            Type* _at
        ) RE_STD_NOEXCEPT
        {
            return _at;
        }
    };

    // container_place<const Type*, Type, true>
    //   trait: a pointer.
    template<typename Type>
    struct container_place<const Type*, Type, true>
    {
        // type
        //   type: const Type*.
        typedef const Type* type;

        // is_bytes
        //   type: true_type.
        typedef true_type is_bytes;

        /**
         * @brief Gives the pointer.
         *
         * @param[in] _at  where the element is.
         * @return it.
         */
        static RE_STD_CONSTEXPR_CPP20
        const Type*
        of(
            const Type* _at
        ) RE_STD_NOEXCEPT
        {
            return _at;
        }
    };

    // container_place<pointer_iterator<Type*, Container>, Type, true>
    //   trait: a pointer.
    template<typename Type,
             typename Container>
    struct container_place<pointer_iterator<Type*, Container>, Type, true>
    {
        // type
        //   type: const Type*.
        typedef const Type* type;

        // is_bytes
        //   type: true_type.
        typedef true_type is_bytes;

        /**
         * @brief Gives the pointer.
         *
         * @param[in] _at  where the element is.
         * @return it.
         */
        static RE_STD_CONSTEXPR_CPP20
        const Type*
        of(
            const pointer_iterator<Type*, Container>& _at
        ) RE_STD_NOEXCEPT
        {
            return _at.base();
        }
    };

    // container_place<pointer_iterator<const Type*, Container>, Type, true>
    //   trait: a pointer.
    template<typename Type,
             typename Container>
    struct container_place<pointer_iterator<const Type*, Container>, Type, true>
    {
        // type
        //   type: const Type*.
        typedef const Type* type;

        // is_bytes
        //   type: true_type.
        typedef true_type is_bytes;

        /**
         * @brief Gives the pointer.
         *
         * @param[in] _at  where the element is.
         * @return it.
         */
        static RE_STD_CONSTEXPR_CPP20
        const Type*
        of(
            const pointer_iterator<const Type*, Container>& _at
        ) RE_STD_NOEXCEPT
        {
            return _at.base();
        }
    };

    // container_run
    //   class: new elements that are copies of what an iterator has from a
    // place on, or are moved from there where that is what the iterator does.
    template<typename Iterator,
             typename Type,
             typename Allocator>
    class container_run
    {
        typedef container_work<Type, Allocator> work;

        // place
        //   type: what they are read by.
        typedef container_place<Iterator, Type, work::by_bytes::value> place;

        typename place::type m_at;

        /**
         * @brief Copies bytes, to where there may be elements.
         *
         * @param[out] _first  where the first goes.
         * @param[in]  _last   the end of them.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_copy(
            Type* _first,
            Type* _last
        ) RE_STD_NOEXCEPT
        {
            if (_first != _last)
            {
                std::memmove(static_cast<void*>(_first),
                             static_cast<const void*>(m_at),
                             static_cast<std::size_t>(_last - _first) *
                                 sizeof(Type));
                m_at += _last - _first;
            }

            return;
        }

        /**
         * @brief Makes elements of bytes.
         *
         * @param[out] _first  where the first is to be.
         * @param[in]  _last   the end of them.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_build(
            Allocator&,
            Type* _first,
            Type* _last,
            true_type
        ) RE_STD_NOEXCEPT
        {
            m_copy(_first,
                   _last);

            return;
        }

        /**
         * @brief Makes elements one by one.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[out]    _first      where the first is to be.
         * @param[in]     _last       the end of them.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_build(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last,
            false_type
        )
        {
            container_rollback<Type, Allocator> made(_allocator,
                                                     _first);

            for (; made.last != _last; ++made.last, (void)++m_at)
            {
                work::make(_allocator,
                           made.last,
                           *m_at);
            }

            made.keep();

            return;
        }

        /**
         * @brief Gives elements that are bytes new values.
         *
         * @param[out] _first  the first.
         * @param[in]  _last   the end.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_assign(
            Type* _first,
            Type* _last,
            true_type
        ) RE_STD_NOEXCEPT
        {
            m_copy(_first,
                   _last);

            return;
        }

        /**
         * @brief Gives elements new values one by one.
         *
         * @param[out] _first  the first.
         * @param[in]  _last   the end.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_assign(
            Type* _first,
            Type* _last,
            false_type
        )
        {
            for (; _first != _last; ++_first, (void)++m_at)
            {
                *_first = *m_at;
            }

            return;
        }

    public:
        /**
         * @brief Takes the place.
         *
         * @param[in] _at  an iterator there.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        container_run(
            Iterator _at
        )
            : m_at(place::of(_at))
        {}

        /**
         * @brief Makes elements.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[out]    _first      where the first is to be.
         * @param[out]    _last       the end of them.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        build(
            Allocator& _allocator,
            Type*      _first,
            Type*      _last
        )
        {
            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                if (re_std::is_constant_evaluated())
                {
                    m_build(_allocator,
                            _first,
                            _last,
                            false_type());

                    return;
                }
            #endif

            m_build(_allocator,
                    _first,
                    _last,
                    typename place::is_bytes());

            return;
        }

        /**
         * @brief Gives elements that are there new values.
         *
         * @param[out] _first  the first.
         * @param[out] _last   the end.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        assign(
            Type* _first,
            Type* _last
        )
        {
            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                if (re_std::is_constant_evaluated())
                {
                    m_assign(_first,
                             _last,
                             false_type());

                    return;
                }
            #endif

            m_assign(_first,
                     _last,
                     typename place::is_bytes());

            return;
        }
    };

}  // internal

}  // re_std


#endif  // RE_STD_MEMORY_CONTAINER_ELEMENTS_HPP
