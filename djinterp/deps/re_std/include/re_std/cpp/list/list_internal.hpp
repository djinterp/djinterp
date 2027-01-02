/*******************************************************************************
* re_std [list]                                                list_internal.hpp
*
* What a list is made of:
*   the links that join its elements in a ring, how they are joined and parted;
* the iterator; and the chain, in which elements wait that are in no list yet,
* or no longer. A node is an element with its links; how one is made and
* destroyed is in memory/container_nodes.hpp, for a forward_list has the same.
*
*   THE RING HAS AN END that is no element: a pair of links that the list keeps
* in itself. An empty list is that end, joined to itself, so that nothing here
* has to ask whether there is an element.
*
* HOW TO USE
* ----------
*   Include ./list.hpp or the umbrella ./list instead. Nothing in this header is
* for a program.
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
* path:      /include/re_std/cpp/list/list_internal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE LINKS
    ---------
2.  THE ITERATOR
    ------------
3.  THE CHAIN
    ---------
*/

#ifndef RE_STD_LIST_INTERNAL_HPP
#define RE_STD_LIST_INTERNAL_HPP 1

// re_std
#include "../../config.hpp"                   // RE_STD_* configuration
#include "../iterator/std_iterator_tags.hpp"  // std_bidirectional_tag
#include "../memory/addressof.hpp"            // addressof
#include "../memory/container_memory.hpp"     // container_address
#include "../memory/container_nodes.hpp"      // container_nodes, _node ...
#include "../type_traits/enable_if.hpp"       // enable_if
#include "../type_traits/is_same.hpp"         // is_same
#include "../type_traits/remove_const.hpp"    // remove_const

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../utility/forward.hpp"  // forward
#endif

// std
#include <cstddef>  // size_t


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE LINKS
//==============================================================================

    // list_links
    //   struct: what joins an element to those beside it. Void is the
    // allocator's pointer to void.
    template<typename Void>
    struct list_links
    {
        // pointer
        //   type: what refers to an element: a pointer to its links.
        typedef typename node_pointer<Void, list_links>::type pointer;

        // before, after
        //   the one before, and the one after.
        pointer before;
        pointer after;
    };

    /**
     * @brief Joins two elements, so that one comes after the other.
     *
     * @param[in] _before  the one before.
     * @param[in] _after   the one after.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    void
    list_join(
        Link _before,
        Link _after
    ) RE_STD_NOEXCEPT
    {
        _before->after = _after;
        _after->before = _before;

        return;
    }

    /**
     * @brief Takes elements that follow each other out of their ring, and joins
     *        what is on both sides of them.
     *
     * @param[in] _first  the first of them.
     * @param[in] _last   the last of them, which may be the first.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    void
    list_part(
        Link _first,
        Link _last
    ) RE_STD_NOEXCEPT
    {
        internal::list_join(_first->before,
                            _last->after);

        return;
    }

    /**
     * @brief Puts elements that follow each other into a ring.
     *
     * @param[in] _at     what they are to come before.
     * @param[in] _first  the first of them; in no ring.
     * @param[in] _last   the last of them, which may be the first.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    void
    list_put(
        Link _at,
        Link _first,
        Link _last
    ) RE_STD_NOEXCEPT
    {
        internal::list_join(_at->before,
                            _first);
        internal::list_join(_last,
                            _at);

        return;
    }


//==============================================================================
// 2.  THE ITERATOR
//==============================================================================

    // list_iterator
    //   class: an iterator of the elements of a list, by the link to one.
    // Element is const for one that reads; Void is the allocator's pointer to
    // void, and Difference what it counts places in.
    template<typename Element,
             typename Void,
             typename Difference>
    class list_iterator
    {
    public:
        // value_type
        //   type: the element, without const.
        typedef typename remove_const<Element>::type value_type;

        // difference_type, pointer, reference
        //   type: Difference, and what -> and * give.
        typedef Difference difference_type;
        typedef Element*   pointer;
        typedef Element&   reference;

        // iterator_category
        //   type: std's bidirectional tag, which std's algorithms ask for.
        typedef std_bidirectional_tag iterator_category;

        // link
        //   type: what refers to an element.
        typedef typename list_links<Void>::pointer link;

        /**
         * @brief Makes an iterator that refers to nothing.
         */
        RE_STD_CONSTEXPR
        list_iterator() RE_STD_NOEXCEPT
            : m_at()
        {}

        /**
         * @brief Makes an iterator of an element.
         *
         * @param[in] _at  the link to it, or to the end.
         */
        RE_STD_CONSTEXPR explicit
        list_iterator(
            link _at
        ) RE_STD_NOEXCEPT
            : m_at(_at)
        {}

        /**
         * @brief Makes an iterator that reads from one that writes.
         *
         * @param[in] _other  the iterator.
         */
        template<typename Other>
        RE_STD_CONSTEXPR
        list_iterator(
            const list_iterator<Other, Void, Difference>& _other,
            typename enable_if
            <
                ( (is_same<const Other, Element>::value)  &&
                  (!is_same<Other, Element>::value) ),
                int
            >::type = 0
        ) RE_STD_NOEXCEPT
            : m_at(_other.base())
        {}

        /**
         * @brief Gives the link.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR
        const link&
        base() const RE_STD_NOEXCEPT
        {
            return m_at;
        }

        /**
         * @brief Gives the element.
         *
         * @return the element.
         */
        RE_STD_CONSTEXPR_CPP14
        reference
        operator*() const RE_STD_NOEXCEPT
        {
            typedef container_node<value_type, list_links<Void> > node;

            return static_cast<node*>(internal::container_address(m_at))->value;
        }

        /**
         * @brief Gives a pointer to the element, for a member of it.
         *
         * @return the pointer.
         */
        RE_STD_CONSTEXPR_CPP14
        pointer
        operator->() const RE_STD_NOEXCEPT
        {
            return re_std::addressof(**this);
        }

        /**
         * @brief Steps to the next element.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        list_iterator&
        operator++() RE_STD_NOEXCEPT
        {
            m_at = m_at->after;

            return *this;
        }

        /**
         * @brief Steps to the next element.
         *
         * @return the iterator before the step.
         */
        RE_STD_CONSTEXPR_CPP14
        list_iterator
        operator++(
            int
        ) RE_STD_NOEXCEPT
        {
            const list_iterator before(*this);

            m_at = m_at->after;

            return before;
        }

        /**
         * @brief Steps to the element before.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        list_iterator&
        operator--() RE_STD_NOEXCEPT
        {
            m_at = m_at->before;

            return *this;
        }

        /**
         * @brief Steps to the element before.
         *
         * @return the iterator before the step.
         */
        RE_STD_CONSTEXPR_CPP14
        list_iterator
        operator--(
            int
        ) RE_STD_NOEXCEPT
        {
            const list_iterator before(*this);

            m_at = m_at->before;

            return before;
        }

        /**
         * @brief Tests whether two iterators are at one element.
         *
         * @param[in] _lhs  one.
         * @param[in] _rhs  the other.
         * @return true when they are.
         */
        friend RE_STD_CONSTEXPR
        bool
        operator==(
            const list_iterator& _lhs,
            const list_iterator& _rhs
        ) RE_STD_NOEXCEPT
        {
            return _lhs.m_at == _rhs.m_at;
        }

        #if !RE_STD_LANG_IS_CPP20_OR_HIGHER
            /**
             * @brief Tests whether two iterators are at different elements.
             *
             * @param[in] _lhs  one.
             * @param[in] _rhs  the other.
             * @return true when they are.
             */
            friend RE_STD_CONSTEXPR
            bool
            operator!=(
                const list_iterator& _lhs,
                const list_iterator& _rhs
            ) RE_STD_NOEXCEPT
            {
                return !(_lhs.m_at == _rhs.m_at);
            }
        #endif

    private:
        link m_at;
    };


//==============================================================================
// 3.  THE CHAIN
//==============================================================================

    // list_chain
    //   class: elements that are in no list: new ones, before all of them are
    // there, or old ones that are to go. They are a ring of their own, and
    // those still in it at the end are destroyed.
    template<typename Type,
             typename Allocator>
    class list_chain
    {
        typedef container_nodes<Type, Allocator, list_links> nodes;
        typedef typename nodes::links                        links;
        typedef typename nodes::link                         link;
        typedef typename nodes::node_allocator               node_allocator;

    public:
        /**
         * @brief Makes a chain without elements.
         *
         * @param[in,out] _allocator  the allocator of the list.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        list_chain(
            node_allocator& _allocator
        )
            : m_allocator(_allocator),
              m_ends(),
              m_count(0)
        {
            internal::list_join(end(),
                                end());
        }

        /**
         * @brief Destroys the elements that are left.
         */
        RE_STD_CONSTEXPR_CPP20
        ~list_chain()
        {
            nodes::unmake_all(m_allocator,
                              m_ends.after,
                              end());
        }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Makes an element at the end.
         *
         * @param[in] _args  what of.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20
        void
        add(
            Args&&... _args
        )
        {
            take(nodes::make(m_allocator,
                             re_std::forward<Args>(_args)...));

            return;
        }

#else

        /**
         * @brief Makes an element at the end.
         *
         * @param[in] _value  what of.
         */
        template<typename Value>
        void
        add(
            const Value& _value
        )
        {
            take(nodes::make(m_allocator,
                             _value));

            return;
        }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Takes an element that is in no ring, as the last.
         *
         * @param[in] _at  the link to it.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        take(
            link _at
        ) RE_STD_NOEXCEPT
        {
            internal::list_put(end(),
                               _at,
                               _at);
            ++m_count;

            return;
        }

        /**
         * @brief Finds how many elements there are.
         *
         * @return the count.
         */
        RE_STD_CONSTEXPR_CPP20
        std::size_t
        count() const RE_STD_NOEXCEPT
        {
            return m_count;
        }

        /**
         * @brief Puts all elements into a list.
         *
         * @param[in] _at  what they are to come before.
         * @return the link to the first of them, or _at if there are none.
         */
        RE_STD_CONSTEXPR_CPP20
        link
        give(
            link _at
        ) RE_STD_NOEXCEPT
        {
            if (m_count == 0)
            {
                return _at;
            }

            const link first = m_ends.after;

            internal::list_put(_at,
                               first,
                               m_ends.before);
            internal::list_join(end(),
                                end());
            m_count = 0;

            return first;
        }

    private:
        list_chain(const list_chain&);
        list_chain& operator=(const list_chain&);

        /**
         * @brief Gives the link to the end.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        link
        end() RE_STD_NOEXCEPT
        {
            return nodes::link_to(re_std::addressof(m_ends));
        }

        node_allocator& m_allocator;
        links           m_ends;
        std::size_t     m_count;
    };

}  // internal

}  // re_std


#endif  // RE_STD_LIST_INTERNAL_HPP
