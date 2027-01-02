/*******************************************************************************
* re_std [forward_list]                                forward_list_internal.hpp
*
* What a forward_list is made of:
*   the link that joins an element to the one after it, and how elements go from
* one place to another; the iterator; and the chain, in which elements wait that
* are in no list yet, or no longer. A node is an element with its link; how one
* is made and destroyed is in memory/container_nodes.hpp, for a list has the
* same.
*
*   THE FIRST ELEMENT IS JOINED LIKE ANY OTHER, to a link that the forward_list
* keeps in itself and that is no element. So what is done to an element is done
* by the link before it, and nothing here has to ask whether it is the first.
* The link of the last one is null.
*
* HOW TO USE
* ----------
*   Include ./forward_list.hpp or the umbrella ./forward_list instead. Nothing
* in this header is for a program.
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
* path:      /include/re_std/cpp/forward_list/forward_list_internal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE LINK
    --------
2.  THE ITERATOR
    ------------
3.  THE CHAIN
    ---------
*/

#ifndef RE_STD_FORWARD_LIST_INTERNAL_HPP
#define RE_STD_FORWARD_LIST_INTERNAL_HPP 1

// re_std
#include "../../config.hpp"                   // RE_STD_* configuration
#include "../iterator/std_iterator_tags.hpp"  // std_forward_tag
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
// 1.  THE LINK
//==============================================================================

    // forward_list_links
    //   struct: what joins an element to the one after it. Void is the
    // allocator's pointer to void.
    template<typename Void>
    struct forward_list_links
    {
        // pointer
        //   type: what refers to an element: a pointer to its links.
        typedef typename node_pointer<Void, forward_list_links>::type pointer;

        // after
        //   the one after, or null.
        pointer after;
    };

    /**
     * @brief Takes elements that follow each other from where they are, and
     *        puts them after another.
     *
     * @param[in] _at      what they are to come after; none of them.
     * @param[in] _before  the one before the first of them, which may be _at.
     * @param[in] _last    the last of them.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    void
    forward_list_move(
        Link _at,
        Link _before,
        Link _last
    ) RE_STD_NOEXCEPT
    {
        const Link first = _before->after;

        _before->after = _last->after;
        _last->after   = _at->after;
        _at->after     = first;

        return;
    }


//==============================================================================
// 2.  THE ITERATOR
//==============================================================================

    // forward_list_iterator
    //   class: an iterator of the elements of a forward_list, by the link to
    // one. Element is const for one that reads; Void is the allocator's pointer
    // to void, and Difference what it counts places in.
    template<typename Element,
             typename Void,
             typename Difference>
    class forward_list_iterator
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
        //   type: std's forward tag, which std's algorithms ask for.
        typedef std_forward_tag iterator_category;

        // link
        //   type: what refers to an element.
        typedef typename forward_list_links<Void>::pointer link;

        /**
         * @brief Makes an iterator that refers to nothing, as the end does.
         */
        RE_STD_CONSTEXPR
        forward_list_iterator() RE_STD_NOEXCEPT
            : m_at()
        {}

        /**
         * @brief Makes an iterator of an element.
         *
         * @param[in] _at  the link to it, or to the place before the first; or
         *                 null, for the end.
         */
        RE_STD_CONSTEXPR explicit
        forward_list_iterator(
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
        forward_list_iterator(
            const forward_list_iterator<Other, Void, Difference>& _other,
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
            typedef container_node<value_type, forward_list_links<Void> > node;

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
        forward_list_iterator&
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
        forward_list_iterator
        operator++(
            int
        ) RE_STD_NOEXCEPT
        {
            const forward_list_iterator before(*this);

            m_at = m_at->after;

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
            const forward_list_iterator& _lhs,
            const forward_list_iterator& _rhs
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
                const forward_list_iterator& _lhs,
                const forward_list_iterator& _rhs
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

    // forward_list_chain
    //   class: elements that are in no list: new ones, before all of them are
    // there, or old ones that are to go. Those still in it at the end are
    // destroyed.
    template<typename Type,
             typename Allocator>
    class forward_list_chain
    {
        typedef container_nodes<Type,
                                Allocator,
                                forward_list_links> nodes;
        typedef typename nodes::links               links;
        typedef typename nodes::link                link;
        typedef typename nodes::node_allocator      node_allocator;

    public:
        /**
         * @brief Makes a chain without elements.
         *
         * @param[in,out] _allocator  the allocator of the list.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        forward_list_chain(
            node_allocator& _allocator
        )
            : m_allocator(_allocator),
              m_before(),
              m_last(nodes::link_to(re_std::addressof(m_before))),
              m_count(0)
        {}

        /**
         * @brief Destroys the elements that are left.
         */
        RE_STD_CONSTEXPR_CPP20
        ~forward_list_chain()
        {
            nodes::unmake_all(m_allocator,
                              m_before.after,
                              link());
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
         * @brief Takes an element that is joined to none, as the last.
         *
         * @param[in] _at  the link to it.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        take(
            link _at
        ) RE_STD_NOEXCEPT
        {
            _at->after    = link();
            m_last->after = _at;
            m_last        = _at;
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
         * @param[in] _at  what they are to come after.
         * @return the link to the last of them, or _at if there are none.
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

            const link before = nodes::link_to(re_std::addressof(m_before));
            const link last   = m_last;

            internal::forward_list_move(_at,
                                        before,
                                        last);
            m_last  = before;
            m_count = 0;

            return last;
        }

    private:
        forward_list_chain(const forward_list_chain&);
        forward_list_chain& operator=(const forward_list_chain&);

        node_allocator& m_allocator;
        links           m_before;
        link            m_last;
        std::size_t     m_count;
    };

}  // internal

}  // re_std


#endif  // RE_STD_FORWARD_LIST_INTERNAL_HPP
