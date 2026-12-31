/*******************************************************************************
* re_std [memory]                                           container_handle.hpp
*
* An element between two containers:
*   the node handle, which extract gives and insert takes, and what insert says
* of one. The element stays in the room it has, and is neither copied nor moved;
* while a handle has it, its key can be changed.
*
*   THE HANDLE HAS THE ALLOCATOR as long as it has an element, as std's has, for
* it destroys the element if no container takes it. An allocator without members
* takes no room in it.
*
*   std has it from C++17, and re_std from C++11: before that there is no way to
* give something away. Containers with the same links have the same handle, so
* that an element goes from a set to a multiset.
*
*   IN A CONSTANT EXPRESSION, from C++20, a handle works with an allocator that
* has no members, such as re_std's, and from C++26 on with any.
*
* HOW TO USE
* ----------
*   A program names a container's node_type and insert_return_type; it need not
* include this header.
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
* path:      /include/re_std/cpp/memory/container_handle.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ALLOCATOR OF A HANDLE
    -------------------------
2.  THE HANDLE
    ----------
3.  WHAT INSERT SAYS OF ONE
    -----------------------
*/

#ifndef RE_STD_MEMORY_CONTAINER_HANDLE_HPP
#define RE_STD_MEMORY_CONTAINER_HANDLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../type_traits/false_type.hpp"  // false_type
    #include "../type_traits/is_default_constructible.hpp"  // the trait
    #include "./addressof.hpp"                // addressof
    #include "./container_memory.hpp"         // container_memory, _follow
    #include "./container_nodes.hpp"          // container_nodes
    #include "./uses_allocator.hpp"           // uses_allocator
    // std
    #include <new>  // placement new


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE ALLOCATOR OF A HANDLE
//==============================================================================

    // handle_can_ask
    //   trait: whether a handle can have a new allocator made whenever it needs
    // one, since all of them are the same.
    template<typename Allocator>
    struct handle_can_ask
    {
        // value
        //   constant: whether it can.
        static const bool value =
            ( (container_can_derive<Allocator>::value)     &&
              (container_memory<Allocator>::always_equal)  &&
              (is_default_constructible<Allocator>::value) );
    };

    // handle_memory
    //   class: room for an allocator, which is there only at times.
    template<typename Allocator,
             bool     CanAsk = handle_can_ask<Allocator>::value>
    class handle_memory
    {
    public:
        /**
         * @brief Makes room without an allocator.
         */
        RE_STD_CONSTEXPR_CPP20
        handle_memory() RE_STD_NOEXCEPT
        {}

        /**
         * @brief Leaves the room, whose allocator is gone before.
         */
        RE_STD_CONSTEXPR_CPP20
        ~handle_memory()
        {}

        handle_memory(const handle_memory&)            = delete;
        handle_memory& operator=(const handle_memory&) = delete;

        /**
         * @brief Puts an allocator into the room, where there is none.
         *
         * @param[in] _allocator  what it is a copy of.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        begin(
            const Allocator& _allocator
        ) RE_STD_NOEXCEPT
        {
            ::new (static_cast<void*>(re_std::addressof(m_own)))
                Allocator(_allocator);

            return;
        }

        /**
         * @brief Destroys the allocator.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        finish() RE_STD_NOEXCEPT
        {
            m_own.~Allocator();

            return;
        }

        /**
         * @brief Gives a copy of the allocator.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        Allocator
        copy() const RE_STD_NOEXCEPT
        {
            return m_own;
        }

        /**
         * @brief Exchanges two allocators, if they go with their elements.
         *
         * @param[in,out] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        exchange(
            handle_memory& _other
        ) RE_STD_NOEXCEPT
        {
            container_follow<container_memory<Allocator>::follows_swap>::swap(
                m_own,
                _other.m_own);

            return;
        }

    private:
        // m_own
        //   the allocator. In a union, so that it is there when it is made.
        union
        {
            Allocator m_own;
        };
    };

    // handle_memory<Allocator, true>
    //   class: no room at all.
    template<typename Allocator>
    class handle_memory<Allocator, true>
    {
    public:
        /**
         * @brief Does nothing: one allocator is as good as another.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        begin(
            const Allocator&
        ) RE_STD_NOEXCEPT
        {
            return;
        }

        /**
         * @brief Does nothing.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        finish() RE_STD_NOEXCEPT
        {
            return;
        }

        /**
         * @brief Gives a new allocator.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        Allocator
        copy() const RE_STD_NOEXCEPT
        {
            return Allocator();
        }

        /**
         * @brief Does nothing.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        exchange(
            handle_memory&
        ) RE_STD_NOEXCEPT
        {
            return;
        }
    };


//==============================================================================
// 2.  THE HANDLE
//==============================================================================

    // handle_access
    //   struct: how a container makes a handle, and takes the element of one.
    struct handle_access
    {
        /**
         * @brief Makes a handle of an element.
         *
         * @param[in] _at         the link to it; no container has it any more.
         * @param[in] _allocator  the allocator that its node is from.
         * @return the handle.
         */
        template<typename Handle>
        static RE_STD_CONSTEXPR_CPP20
        Handle
        make(
            typename Handle::link                  _at,
            const typename Handle::node_allocator& _allocator
        ) RE_STD_NOEXCEPT
        {
            Handle made;

            made.m_begin(_at,
                         _allocator);

            return made;
        }

        /**
         * @brief Gives the link to the element of a handle.
         *
         * @param[in] _handle  the handle.
         * @return the link, or null if it has none.
         */
        template<typename Handle>
        static RE_STD_CONSTEXPR_CPP20
        typename Handle::link
        at(
            const Handle& _handle
        ) RE_STD_NOEXCEPT
        {
            return _handle.m_at;
        }

        /**
         * @brief Takes the element of a handle.
         *
         * @param[in,out] _handle  the handle, which has none afterwards.
         * @return the link to it.
         */
        template<typename Handle>
        static RE_STD_CONSTEXPR_CPP20
        typename Handle::link
        take(
            Handle& _handle
        ) RE_STD_NOEXCEPT
        {
            return _handle.m_take();
        }
    };

    // node_handle
    //   class: an element, or none, and the allocator of its node: what the
    // handles of all containers have in common. Links is what joins the
    // elements of the container.
    template<typename Type,
             typename Allocator,
             template<typename> class Links>
    class node_handle
        : private handle_memory
          <
              typename container_nodes<Type, Allocator, Links>::node_allocator
          >
    {
        typedef container_nodes<Type, Allocator, Links> nodes;
        typedef typename nodes::link                    link;
        typedef typename nodes::node_allocator          node_allocator;
        typedef container_memory<node_allocator>        memory;
        typedef handle_memory<node_allocator>           room;

        friend struct handle_access;

    public:
        // allocator_type
        //   type: Allocator.
        typedef Allocator allocator_type;

        /**
         * @brief Makes a handle without an element.
         */
        RE_STD_CONSTEXPR_CPP20
        node_handle() RE_STD_NOEXCEPT
            : room(),
              m_at()
        {}

        /**
         * @brief Takes the element of another handle.
         *
         * @param[in,out] _other  the other, which has none afterwards.
         */
        RE_STD_CONSTEXPR_CPP20
        node_handle(
            node_handle&& _other
        ) RE_STD_NOEXCEPT
            : room(),
              m_at()
        {
            m_take_over(_other);
        }

        /**
         * @brief Destroys the element, if there is one.
         */
        RE_STD_CONSTEXPR_CPP20
        ~node_handle()
        {
            m_drop();
        }

        /**
         * @brief Destroys the element, if there is one, and takes another
         *        handle's.
         *
         * @param[in,out] _other  the other, which has none afterwards.
         * @return *this.
         * @pre    The allocators are equal, or go with the elements that are
         *         moved.
         */
        RE_STD_CONSTEXPR_CPP20
        node_handle&
        operator=(
            node_handle&& _other
        ) RE_STD_NOEXCEPT
        {
            if (this == re_std::addressof(_other))
            {
                return *this;
            }

            m_drop();
            m_take_over(_other);

            return *this;
        }

        /**
         * @brief Gives the allocator.
         *
         * @return a copy of it.
         * @pre    There is an element.
         */
        RE_STD_CONSTEXPR_CPP20
        allocator_type
        get_allocator() const
        {
            return allocator_type(room::copy());
        }

        /**
         * @brief Tests whether there is an element.
         *
         * @return true when there is one.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        operator bool() const RE_STD_NOEXCEPT
        {
            return (m_at != link());
        }

        /**
         * @brief Tests whether there is no element.
         *
         * @return true when there is none.
         */
        RE_STD_NODISCARD
        RE_STD_CONSTEXPR_CPP20
        bool
        empty() const RE_STD_NOEXCEPT
        {
            return (m_at == link());
        }

        /**
         * @brief Exchanges the elements of two handles.
         *
         * @param[in,out] _other  the other.
         * @pre    One of them has none, or the allocators are equal or go with
         *         the elements that are swapped.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        swap(
            node_handle& _other
        ) RE_STD_NOEXCEPT_IF(
            (memory::follows_swap) ||
            (memory::always_equal))
        {
            const link mine = m_at;

            if ( (m_at != link()) &&
                 (_other.m_at != link()) )
            {
                room::exchange(_other);
                m_at        = _other.m_at;
                _other.m_at = mine;
            }
            else if (m_at != link())
            {
                _other.m_take_over(*this);
            }
            else
            {
                m_take_over(_other);
            }

            return;
        }

    protected:
        /**
         * @brief Gives the element.
         *
         * @return it.
         * @pre    There is one.
         */
        RE_STD_CONSTEXPR_CPP20
        Type&
        m_element() const RE_STD_NOEXCEPT
        {
            return nodes::value_at(m_at);
        }

    private:
        // m_at
        //   the link to the element, or null.
        link m_at;

        /**
         * @brief Takes an element, where there is none.
         *
         * @param[in] _at         the link to it.
         * @param[in] _allocator  the allocator that its node is from.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_begin(
            link                  _at,
            const node_allocator& _allocator
        ) RE_STD_NOEXCEPT
        {
            room::begin(_allocator);
            m_at = _at;

            return;
        }

        /**
         * @brief Leaves the element to the caller.
         *
         * @return the link to it.
         */
        RE_STD_CONSTEXPR_CPP20
        link
        m_take() RE_STD_NOEXCEPT
        {
            const link taken = m_at;

            room::finish();
            m_at = link();

            return taken;
        }

        /**
         * @brief Takes the element of another handle, where there is none.
         *
         * @param[in,out] _other  the other.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_take_over(
            node_handle& _other
        ) RE_STD_NOEXCEPT
        {
            if (_other.m_at != link())
            {
                room::begin(_other.room::copy());
                m_at = _other.m_take();
            }

            return;
        }

        /**
         * @brief Destroys the element, if there is one.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_drop() RE_STD_NOEXCEPT
        {
            if (m_at != link())
            {
                node_allocator allocator(room::copy());

                nodes::unmake(allocator,
                              m_at);
                room::finish();
                m_at = link();
            }

            return;
        }
    };

    // set_handle
    //   class: the handle of a container whose elements are keys.
    template<typename Key,
             typename Allocator,
             template<typename> class Links>
    class set_handle
        : public node_handle<Key, Allocator, Links>
    {
    public:
        // value_type
        //   type: Key.
        typedef Key value_type;

        /**
         * @brief Gives the element, which can be changed as long as no
         *        container has it.
         *
         * @return it.
         * @pre    There is one.
         */
        RE_STD_CONSTEXPR_CPP20
        value_type&
        value() const
        {
            return this->m_element();
        }

        /**
         * @brief Exchanges the elements of two handles.
         *
         * @param[in,out] _left   one.
         * @param[in,out] _right  the other.
         */
        friend RE_STD_CONSTEXPR_CPP20
        void
        swap(
            set_handle& _left,
            set_handle& _right
        ) RE_STD_NOEXCEPT_IF(noexcept(_left.swap(_right)))
        {
            _left.swap(_right);

            return;
        }
    };


//==============================================================================
// 3.  WHAT INSERT SAYS OF ONE
//==============================================================================

    // insert_return
    //   struct: what has become of a handle that was given to a container where
    // each key is there once.
    template<typename Iterator,
             typename Handle>
    struct insert_return
    {
        // position
        //   the element, or the one that has its key; the end if there was no
        // element to put in.
        Iterator position;

        // inserted
        //   whether the container has it.
        bool inserted;

        // node
        //   the handle, with the element if the container has it not.
        Handle node;
    };

}  // internal

// uses_allocator<set_handle<Key, Allocator, Links>, Any>
//   trait: false: a handle has an allocator, and is given none.
template<typename Key,
         typename Allocator,
         template<typename> class Links,
         typename Any>
struct uses_allocator<internal::set_handle<Key, Allocator, Links>, Any>
    : false_type
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_CONTAINER_HANDLE_HPP
