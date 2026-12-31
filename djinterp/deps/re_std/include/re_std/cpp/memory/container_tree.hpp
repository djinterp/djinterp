/*******************************************************************************
* re_std [memory]                                             container_tree.hpp
*
* What a container that keeps an order is made of:
*   the links that join its elements to a tree, and how the tree stays in
* balance as they come and go; the iterator; and ordered_tree, which has the
* elements and the order. <set> stands on it, by way of
* ./container_ordered.hpp. A node is an element with its links; how one is made
* and destroyed is in ./container_nodes.hpp, for a list has the same.
*
*   A RED-BLACK TREE. Each element is red or black. A red one is never right
* below another, and every way down from the top meets as many black ones as any
* other. So none is more than twice as long as another, and of n elements none
* is more than 2 log2(n + 1) steps away.
*
*   THE END IS A PAIR OF LINKS TOO, which the tree keeps in itself and which is
* no element. The topmost element is below it on the side of what comes before,
* and so a step on from the last element leads to the end, and a step back from
* the end to the last, without a question which of them is which. The links of
* the end that are left over refer to the first element and to the last.
*
*   THE TWO SIDES ARE NUMBERS: 0 for what comes before an element, and 1 for
* what comes after it. So what is done on one side is done on the other by the
* same lines, with 1 less the number.
*
* HOW TO USE
* ----------
*   Include the header of a container, such as ../set/set.hpp, instead. Nothing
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
* path:      /include/re_std/cpp/memory/container_tree.hpp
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
2.  THE BALANCE
    -----------
3.  THE ITERATOR
    ------------
4.  THE TREE
    --------
*/

#ifndef RE_STD_MEMORY_CONTAINER_TREE_HPP
#define RE_STD_MEMORY_CONTAINER_TREE_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../iterator/std_iterator_tags.hpp"     // std_bidirectional_tag
#include "../type_traits/enable_if.hpp"          // enable_if
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/is_same.hpp"            // is_same
#include "../type_traits/is_scalar.hpp"          // is_scalar
#include "../type_traits/remove_const.hpp"       // remove_const
#include "./addressof.hpp"                       // addressof
#include "./container_memory.hpp"                // container_memory, _head
#include "./container_nodes.hpp"                 // container_nodes, _node ...

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../type_traits/is_nothrow_copy_constructible.hpp"     // the trait
    #include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
    #include "../utility/move.hpp"                                  // move
#else
    // re_std
    #include "../type_traits/is_class.hpp"  // is_class
#endif


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE LINKS
//==============================================================================

    // tree_links
    //   struct: what joins an element to the one above it and to the two below.
    // Void is the allocator's pointer to void.
    template<typename Void>
    struct tree_links
    {
        // pointer
        //   type: what refers to an element: a pointer to its links.
        typedef typename node_pointer<Void, tree_links>::type pointer;

        // parent
        //   the one above; of the end, the first element.
        pointer parent;

        // child
        //   the one below on each side, or null; of the end, the topmost
        // element, or null, and the last element.
        pointer child[2];

        // is_red
        //   whether it is red. The end is not.
        bool is_red;
    };

    /**
     * @brief Finds the side of the one above that an element is on.
     *
     * @param[in] _at  the element.
     * @return the side; for the topmost 0.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    int
    tree_side(
        Link _at
    ) RE_STD_NOEXCEPT
    {
        return (_at->parent->child[0] == _at) ? 0 : 1;
    }

    /**
     * @brief Goes down on one side for as long as there is an element.
     *
     * @param[in] _at    where from.
     * @param[in] _side  the side.
     * @return the last one there: the first or the last of all that are below
     *         where it began.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    Link
    tree_down(
        Link _at,
        int  _side
    ) RE_STD_NOEXCEPT
    {
        while (_at->child[_side] != Link())
        {
            _at = _at->child[_side];
        }

        return _at;
    }

    /**
     * @brief Finds the next element, or the one before.
     *
     * @param[in] _at    where from; not the end on side 1, nor the first
     *                   element on side 0.
     * @param[in] _side  1 for the next, 0 for the one before.
     * @return the link to it, or to the end.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    Link
    tree_step(
        Link _at,
        int  _side
    ) RE_STD_NOEXCEPT
    {
        if (_at->child[_side] != Link())
        {
            return internal::tree_down(_at->child[_side],
                                       1 - _side);
        }

        while (internal::tree_side(_at) == _side)
        {
            _at = _at->parent;
        }

        return _at->parent;
    }


//==============================================================================
// 2.  THE BALANCE
//==============================================================================

    /**
     * @brief Turns an element down to one side, where the one below it on the
     *        other side comes to its place. The order stays as it is.
     *
     * @param[in] _at    the element.
     * @param[in] _side  the side that it goes down to.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    void
    tree_turn(
        Link _at,
        int  _side
    ) RE_STD_NOEXCEPT
    {
        const Link up      = _at->child[1 - _side];
        const Link between = up->child[_side];

        _at->child[1 - _side] = between;

        if (between != Link())
        {
            between->parent = _at;
        }

        up->parent = _at->parent;
        _at->parent->child[internal::tree_side(_at)] = up;
        up->child[_side] = _at;
        _at->parent      = up;

        return;
    }

    /**
     * @brief Puts an element into a tree, as the last one on some way down.
     *
     * @param[in] _end    the end of the tree.
     * @param[in] _above  the one it is to be below, which has none on that
     *                    side; the end if there is no element.
     * @param[in] _side   the side; below the end 0.
     * @param[in] _at     the element, joined to none.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    void
    tree_join(
        Link _end,
        Link _above,
        int  _side,
        Link _at
    ) RE_STD_NOEXCEPT
    {
        _at->parent          = _above;
        _at->child[0]        = Link();
        _at->child[1]        = Link();
        _at->is_red          = true;
        _above->child[_side] = _at;

        // it may be the first or the last now, and the only one is both
        if ( (_side == 0) &&
             (_above == _end->parent) )
        {
            _end->parent = _at;
        }

        if ( (_above == _end) ||
             ( (_side == 1) &&
               (_above == _end->child[1]) ) )
        {
            _end->child[1] = _at;
        }

        // no red one may be right below another; the end is not red, and the
        // topmost element is not either
        while (_at->parent->is_red)
        {
            Link       above  = _at->parent;
            const Link top    = above->parent;
            const int  side   = internal::tree_side(above);
            const Link beside = top->child[1 - side];

            if ( (beside != Link()) &&
                 (beside->is_red) )
            {
                // the blackness of the one on top goes to the two below it
                above->is_red  = false;
                beside->is_red = false;
                top->is_red    = true;
                _at            = top;

                continue;
            }

            if (internal::tree_side(_at) != side)
            {
                internal::tree_turn(above,
                                    side);
                above = _at;
            }

            above->is_red = false;
            top->is_red   = true;
            internal::tree_turn(top,
                                1 - side);

            break;
        }

        _end->child[0]->is_red = false;

        return;
    }

    /**
     * @brief Gives a tree back its balance where one side of an element has a
     *        black one less than the other.
     *
     * @param[in] _end    the end of the tree.
     * @param[in] _above  the element; the end if there is none above.
     * @param[in] _side   the side that has less.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    void
    tree_mend(
        Link _end,
        Link _above,
        int  _side
    ) RE_STD_NOEXCEPT
    {
        Link below = _above->child[_side];

        while ( (_above != _end) &&
                ( (below == Link()) ||
                  (!below->is_red) ) )
        {
            // it has black ones on its way, so there is one
            Link beside = _above->child[1 - _side];

            if (beside->is_red)
            {
                beside->is_red = false;
                _above->is_red = true;
                internal::tree_turn(_above,
                                    _side);
                beside = _above->child[1 - _side];
            }

            const Link inner = beside->child[_side];
            const Link outer = beside->child[1 - _side];

            const bool is_inner_red = ( (inner != Link()) &&
                                        (inner->is_red) );
            const bool is_outer_red = ( (outer != Link()) &&
                                        (outer->is_red) );

            if ( (!is_inner_red) &&
                 (!is_outer_red) )
            {
                // both sides have one less now, and it is a step further up
                beside->is_red = true;
                below          = _above;
                _above         = below->parent;
                _side          = internal::tree_side(below);

                continue;
            }

            if (!is_outer_red)
            {
                inner->is_red  = false;
                beside->is_red = true;
                internal::tree_turn(beside,
                                    1 - _side);
                beside = inner;
            }

            beside->is_red                   = _above->is_red;
            _above->is_red                   = false;
            beside->child[1 - _side]->is_red = false;
            internal::tree_turn(_above,
                                _side);

            return;
        }

        if (below != Link())
        {
            below->is_red = false;
        }

        return;
    }

    /**
     * @brief Takes an element out of a tree. No other changes its place in the
     *        order, and none is moved.
     *
     * @param[in] _end  the end of the tree.
     * @param[in] _at   the element; its own links are left as they are.
     */
    template<typename Link>
    RE_STD_CONSTEXPR_CPP14
    void
    tree_part(
        Link _end,
        Link _at
    ) RE_STD_NOEXCEPT
    {
        if ( (_at == _end->parent) &&
             (_at == _end->child[1]) )
        {
            // the only one
            _end->parent   = _end;
            _end->child[0] = Link();
            _end->child[1] = _end;

            return;
        }

        if (_at == _end->parent)
        {
            _end->parent = internal::tree_step(_at,
                                               1);
        }
        else if (_at == _end->child[1])
        {
            _end->child[1] = internal::tree_step(_at,
                                                 0);
        }

        // with one below on each side the next one leaves its place, where it
        // has none on side 0, and comes to this one's
        const bool has_two = ( (_at->child[0] != Link()) &&
                               (_at->child[1] != Link()) );
        const Link leaver  = has_two ? internal::tree_down(_at->child[1],
                                                           0)
                                     : _at;
        const Link below   = (leaver->child[0] != Link()) ? leaver->child[0]
                                                          : leaver->child[1];
        const bool was_red = leaver->is_red;
        const int  side    = internal::tree_side(leaver);
        Link       above   = leaver->parent;

        above->child[side] = below;

        if (below != Link())
        {
            below->parent = above;
        }

        if (has_two)
        {
            if (above == _at)
            {
                above = leaver;
            }

            leaver->parent   = _at->parent;
            leaver->child[0] = _at->child[0];
            leaver->child[1] = _at->child[1];
            leaver->is_red   = _at->is_red;

            _at->parent->child[internal::tree_side(_at)] = leaver;
            leaver->child[0]->parent                     = leaver;

            if (leaver->child[1] != Link())
            {
                leaver->child[1]->parent = leaver;
            }
        }

        if (!was_red)
        {
            internal::tree_mend(_end,
                                above,
                                side);
        }

        return;
    }


//==============================================================================
// 3.  THE ITERATOR
//==============================================================================

    // tree_iterator
    //   class: an iterator of the elements of a tree, by the link to one.
    // Element is const for one that reads; Void is the allocator's pointer to
    // void, and Difference what it counts places in.
    template<typename Element,
             typename Void,
             typename Difference>
    class tree_iterator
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
        typedef typename tree_links<Void>::pointer link;

        /**
         * @brief Makes an iterator that refers to nothing.
         */
        RE_STD_CONSTEXPR
        tree_iterator() RE_STD_NOEXCEPT
            : m_at()
        {}

        /**
         * @brief Makes an iterator of an element.
         *
         * @param[in] _at  the link to it, or to the end.
         */
        RE_STD_CONSTEXPR explicit
        tree_iterator(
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
        tree_iterator(
            const tree_iterator<Other, Void, Difference>& _other,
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
            typedef container_node<value_type, tree_links<Void> > node;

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
        tree_iterator&
        operator++() RE_STD_NOEXCEPT
        {
            m_at = internal::tree_step(m_at,
                                       1);

            return *this;
        }

        /**
         * @brief Steps to the next element.
         *
         * @return the iterator before the step.
         */
        RE_STD_CONSTEXPR_CPP14
        tree_iterator
        operator++(
            int
        ) RE_STD_NOEXCEPT
        {
            const tree_iterator before(*this);

            ++*this;

            return before;
        }

        /**
         * @brief Steps to the element before.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        tree_iterator&
        operator--() RE_STD_NOEXCEPT
        {
            m_at = internal::tree_step(m_at,
                                       0);

            return *this;
        }

        /**
         * @brief Steps to the element before.
         *
         * @return the iterator before the step.
         */
        RE_STD_CONSTEXPR_CPP14
        tree_iterator
        operator--(
            int
        ) RE_STD_NOEXCEPT
        {
            const tree_iterator before(*this);

            --*this;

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
            const tree_iterator& _lhs,
            const tree_iterator& _rhs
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
                const tree_iterator& _lhs,
                const tree_iterator& _rhs
            ) RE_STD_NOEXCEPT
            {
                return !(_lhs.m_at == _rhs.m_at);
            }
        #endif

    private:
        link m_at;
    };


//==============================================================================
// 4.  THE TREE
//==============================================================================

    // key_whole
    //   struct: finds the key of an element that is nothing else.
    struct key_whole
    {
        // key
        //   trait: the type of the key.
        template<typename Type>
        struct key
        {
            // type
            //   type: the element's.
            typedef Type type;
        };

        /**
         * @brief Gives the key.
         *
         * @param[in] _element  the element.
         * @return it.
         */
        template<typename Type>
        static RE_STD_CONSTEXPR
        const Type&
        of(
            const Type& _element
        ) RE_STD_NOEXCEPT
        {
            return _element;
        }
    };

    // tree_can_derive
    //   trait: whether an order may be a base, where it takes no room if it has
    // no members. A function is none.
    template<typename Compare>
    struct tree_can_derive
    {
        // value
        //   constant: whether it may.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static const bool value = container_can_derive<Compare>::value;
#else
        static const bool value = is_class<Compare>::value;
#endif
    };

    // tree_body
    //   struct: the order of a tree's elements, their end, and their number.
    template<typename Compare,
             typename Links,
             typename Size,
             bool     Derives = tree_can_derive<Compare>::value>
    struct tree_body
        : Compare
    {
        // end
        //   the links that are no element's.
        Links end;

        // count
        //   how many elements there are.
        Size count;

        /**
         * @brief Makes a body with a new order.
         */
        RE_STD_CONSTEXPR_CPP20
        tree_body()
            : Compare(),
              end(),
              count(0)
        {}

        /**
         * @brief Makes a body with an order.
         *
         * @param[in] _order  the order.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        tree_body(
            const Compare& _order
        )
            : Compare(_order),
              end(),
              count(0)
        {}

        /**
         * @brief Gives the order.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        Compare&
        order() RE_STD_NOEXCEPT
        {
            return *this;
        }

        /**
         * @brief Gives the order.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const Compare&
        order() const RE_STD_NOEXCEPT
        {
            return *this;
        }
    };

    // tree_body<Compare, Links, Size, false>
    //   struct: the same, for an order that is no base.
    template<typename Compare,
             typename Links,
             typename Size>
    struct tree_body<Compare, Links, Size, false>
    {
        // own
        //   the order.
        Compare own;

        // end
        //   the links that are no element's.
        Links end;

        // count
        //   how many elements there are.
        Size count;

        /**
         * @brief Makes a body with a new order.
         */
        RE_STD_CONSTEXPR_CPP20
        tree_body()
            : own(),
              end(),
              count(0)
        {}

        /**
         * @brief Makes a body with an order.
         *
         * @param[in] _order  the order.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        tree_body(
            const Compare& _order
        )
            : own(_order),
              end(),
              count(0)
        {}

        /**
         * @brief Gives the order.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        Compare&
        order() RE_STD_NOEXCEPT
        {
            return own;
        }

        /**
         * @brief Gives the order.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const Compare&
        order() const RE_STD_NOEXCEPT
        {
            return own;
        }
    };

    // tree_is_quick
    //   trait: whether an order tells two apart sooner than a processor takes
    // back a wrong turn: numbers, and other things that are one word.
    template<typename Key,
             typename Other>
    struct tree_is_quick
        : integral_constant<bool,
              ( (is_scalar<Key>::value) &&
                (is_scalar<Other>::value) )>
    {};

    // tree_trail
    //   struct: the way down a tree to where there is no element any more.
    template<typename Link>
    struct tree_trail
    {
        // above, side
        //   the last one on it, or the end, and the side that is free there.
        Link above;
        int  side;

        // passed
        //   the last ones that it left on side 0 and on side 1: the one after
        // the place and the one before it, if there are any.
        Link passed[2];
    };

    // tree_place
    //   struct: where in a tree an element is to go: below which one, on which
    // side; or the element that has its key already, where only one may.
    template<typename Link>
    struct tree_place
    {
        // above, side
        //   the one it is to be below, and the side.
        Link above;
        int  side;

        // same
        //   the one that has the key, or null.
        Link same;

        /**
         * @brief Makes a place below an element.
         *
         * @param[in] _above  the element, or the end.
         * @param[in] _side   the side.
         */
        RE_STD_CONSTEXPR_CPP14
        tree_place(
            Link _above,
            int  _side
        ) RE_STD_NOEXCEPT
            : above(_above),
              side(_side),
              same()
        {}

        /**
         * @brief Makes a place that is taken.
         *
         * @param[in] _same  the element that is there.
         */
        RE_STD_CONSTEXPR_CPP14 explicit
        tree_place(
            Link _same
        ) RE_STD_NOEXCEPT
            : above(),
              side(0),
              same(_same)
        {}
    };

    // ordered_tree
    //   class: elements of a Type in the order that Compare gives their keys,
    // which KeyOf finds; and the allocator of their nodes. It has them, and
    // destroys those that are left. Nothing in it asks whether two may have the
    // same key: whoever puts one in finds its place first.
    template<typename Type,
             typename KeyOf,
             typename Compare,
             typename Allocator>
    class ordered_tree
    {
    public:
        // nodes, links, link, node_allocator, void_pointer
        //   type: what the elements are in, and what refers to one.
        typedef container_nodes<Type, Allocator, tree_links> nodes;
        typedef typename nodes::links                        links;
        typedef typename nodes::link                         link;
        typedef typename nodes::node_allocator               node_allocator;
        typedef typename nodes::void_pointer                 void_pointer;

        // size_type
        //   type: a count of elements.
        typedef typename container_memory<Allocator>::size_type size_type;

        // place
        //   type: where an element is to go.
        typedef tree_place<link> place;

        /**
         * @brief Makes a tree without elements, with a new order and a new
         *        allocator.
         */
        RE_STD_CONSTEXPR_CPP20
        ordered_tree() RE_STD_NOEXCEPT_IF(
            (is_nothrow_default_constructible<Compare>::value) &&
            (is_nothrow_default_constructible<node_allocator>::value))
            : m_head()
        {
            m_reset();
        }

        /**
         * @brief Makes a tree without elements.
         *
         * @param[in] _order      the order.
         * @param[in] _allocator  the allocator.
         */
        RE_STD_CONSTEXPR_CPP20
        ordered_tree(
            const Compare&        _order,
            const node_allocator& _allocator
        ) RE_STD_NOEXCEPT_IF(is_nothrow_copy_constructible<Compare>::value)
            : m_head(_allocator,
                     body(_order))
        {
            m_reset();
        }

        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            /**
             * @brief Takes the elements of a tree, which has none afterwards,
             *        and its allocator, and copies its order, which it needs
             *        still.
             *
             * @param[in,out] _other  the other.
             */
            RE_STD_CONSTEXPR_CPP20
            ordered_tree(
                ordered_tree&& _other
            ) RE_STD_NOEXCEPT_IF(is_nothrow_copy_constructible<Compare>::value)
                : m_head(re_std::move(_other.memory()),
                         body(_other.order()))
            {
                m_reset();
                take_over(_other);
            }
        #endif

        /**
         * @brief Destroys the elements, and gives back their rooms.
         */
        RE_STD_CONSTEXPR_CPP20
        ~ordered_tree()
        {
            m_unmake_below(top());
        }

        // ---------------------------------------------------------------------
        // what it has
        // ---------------------------------------------------------------------

        /**
         * @brief Gives the allocator.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        node_allocator&
        memory() RE_STD_NOEXCEPT
        {
            return m_head.memory();
        }

        /**
         * @brief Gives the allocator.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const node_allocator&
        memory() const RE_STD_NOEXCEPT
        {
            return m_head.memory();
        }

        /**
         * @brief Gives the order.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        Compare&
        order() RE_STD_NOEXCEPT
        {
            return m_head.away.order();
        }

        /**
         * @brief Gives the order.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const Compare&
        order() const RE_STD_NOEXCEPT
        {
            return m_head.away.order();
        }

        /**
         * @brief Gives the number of elements.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        size_type
        count() const RE_STD_NOEXCEPT
        {
            return m_head.away.count;
        }

        /**
         * @brief Gives the link to the end.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        link
        end() const RE_STD_NOEXCEPT
        {
            // links are not const to an iterator, whether it writes or not
            return nodes::link_to(
                const_cast<links*>(re_std::addressof(m_head.away.end)));
        }

        /**
         * @brief Gives the link to the first element.
         *
         * @return it, or the end.
         */
        RE_STD_CONSTEXPR_CPP20
        link
        first() const RE_STD_NOEXCEPT
        {
            return m_head.away.end.parent;
        }

        /**
         * @brief Gives the link to the last element.
         *
         * @return it, or the end.
         */
        RE_STD_CONSTEXPR_CPP20
        link
        last() const RE_STD_NOEXCEPT
        {
            return m_head.away.end.child[1];
        }

        /**
         * @brief Gives the link to the topmost element.
         *
         * @return it, or null.
         */
        RE_STD_CONSTEXPR_CPP20
        link
        top() const RE_STD_NOEXCEPT
        {
            return m_head.away.end.child[0];
        }

        // ---------------------------------------------------------------------
        // finding
        // ---------------------------------------------------------------------

        /**
         * @brief Tests whether an element comes before a key.
         *
         * @param[in] _at   the link to the element.
         * @param[in] _key  the key, or what the order takes for one.
         * @return true when it does.
         */
        template<typename Key>
        RE_STD_CONSTEXPR_CPP20
        bool
        is_before(
            link       _at,
            const Key& _key
        ) const
        {
            return static_cast<bool>(order()(KeyOf::of(nodes::value_at(_at)),
                                             _key));
        }

        /**
         * @brief Tests whether an element comes after a key.
         *
         * @param[in] _at   the link to the element.
         * @param[in] _key  the key, or what the order takes for one.
         * @return true when it does.
         */
        template<typename Key>
        RE_STD_CONSTEXPR_CPP20
        bool
        is_after(
            link       _at,
            const Key& _key
        ) const
        {
            return static_cast<bool>(order()(_key,
                                             KeyOf::of(nodes::value_at(_at))));
        }

        /**
         * @brief Finds the first element that does not come before a key.
         *
         * @param[in] _key  the key, or what the order takes for one.
         * @return the link to it, or to the end.
         */
        template<typename Key>
        RE_STD_CONSTEXPR_CPP20
        link
        lower(
            const Key& _key
        ) const
        {
            return m_go_down<those_before>(top(),
                                           end(),
                                           _key).passed[0];
        }

        /**
         * @brief Finds the first element that comes after a key.
         *
         * @param[in] _key  the key, or what the order takes for one.
         * @return the link to it, or to the end.
         */
        template<typename Key>
        RE_STD_CONSTEXPR_CPP20
        link
        upper(
            const Key& _key
        ) const
        {
            return m_go_down<those_not_after>(top(),
                                              end(),
                                              _key).passed[0];
        }

        /**
         * @brief Finds an element by its key.
         *
         * @param[in] _key  the key, or what the order takes for one.
         * @return the link to the first that has it, or to the end.
         */
        template<typename Key>
        RE_STD_CONSTEXPR_CPP20
        link
        find(
            const Key& _key
        ) const
        {
            const link at = lower(_key);

            return ( (at != end()) &&
                     (!is_after(at, _key)) ) ? at : end();
        }

        /**
         * @brief Finds all elements with a key.
         *
         * @param[in]  _key    the key, or what the order takes for one.
         * @param[out] _first  the link to the first of them, or to the one that
         *                     would be after them.
         * @param[out] _last   the link to the one after them, or to the end.
         */
        template<typename Key>
        RE_STD_CONSTEXPR_CPP20
        void
        find_all(
            const Key& _key,
            link&      _first,
            link&      _last
        ) const
        {
            link at    = top();
            link after = end();

            while (at != link())
            {
                if (is_before(at, _key))
                {
                    at = at->child[1];
                }
                else if (is_after(at, _key))
                {
                    after = at;
                    at    = at->child[0];
                }
                else
                {
                    // one of them: the others are on both sides
                    _first = m_go_down<those_before>(at->child[0],
                                                     at,
                                                     _key).passed[0];
                    _last  = m_go_down<those_not_after>(at->child[1],
                                                        after,
                                                        _key).passed[0];

                    return;
                }
            }

            _first = after;
            _last  = after;

            return;
        }

        /**
         * @brief Finds the place of a key that only one element may have.
         *
         * @param[in] _key  the key.
         * @return the place, or the element that has the key.
         */
        template<typename Key>
        RE_STD_CONSTEXPR_CPP20
        place
        place_alone(
            const Key& _key
        ) const
        {
            const tree_trail<link> way = m_go_down<those_not_after>(top(),
                                                                    end(),
                                                                    _key);

            // the last that does not come after the key has it, or comes before
            // it; there may be none
            return ( (way.passed[1] == link()) ||
                     (is_before(way.passed[1], _key)) )
                       ? place(way.above, way.side)
                       : place(way.passed[1]);
        }

        /**
         * @brief Finds the place of a key that only one element may have,
         *        beginning with a guess.
         *
         * @param[in] _near  the guess: the link to the one it is to be before,
         *                   or to the end.
         * @param[in] _key   the key.
         * @return the place, or the element that has the key.
         */
        template<typename Key>
        RE_STD_CONSTEXPR_CPP20
        place
        place_alone(
            link       _near,
            const Key& _key
        ) const
        {
            if (_near == end())
            {
                if (count() == 0)
                {
                    return place(_near,
                                 0);
                }

                // elements that come in order, some of them more than once,
                // are found here with two comparisons at most
                if (is_before(last(), _key))
                {
                    return place(last(),
                                 1);
                }

                return is_after(last(), _key) ? place_alone(_key)
                                              : place(last());
            }

            if (is_after(_near, _key))
            {
                if (_near == first())
                {
                    return place(_near,
                                 0);
                }

                const link before = internal::tree_step(_near,
                                                        0);

                return is_before(before, _key) ? m_between(before, _near)
                                               : place_alone(_key);
            }

            if (is_before(_near, _key))
            {
                if (_near == last())
                {
                    return place(_near,
                                 1);
                }

                const link after = internal::tree_step(_near,
                                                       1);

                return is_after(after, _key) ? m_between(_near, after)
                                             : place_alone(_key);
            }

            return place(_near);
        }

        /**
         * @brief Finds the place of a key after all elements that have it.
         *
         * @param[in] _key  the key.
         * @return the place.
         */
        template<typename Key>
        RE_STD_CONSTEXPR_CPP20
        place
        place_among(
            const Key& _key
        ) const
        {
            const tree_trail<link> way = m_go_down<those_not_after>(top(),
                                                                    end(),
                                                                    _key);

            return place(way.above,
                         way.side);
        }

        /**
         * @brief Finds the place of a key among the elements that have it, as
         *        close to one of them as the order allows.
         *
         * @param[in] _near  the one it is to be before, or the end.
         * @param[in] _key   the key.
         * @return the place.
         */
        template<typename Key>
        RE_STD_CONSTEXPR_CPP20
        place
        place_among(
            link       _near,
            const Key& _key
        ) const
        {
            if ( (_near != end()) &&
                 (is_before(_near, _key)) )
            {
                // further on: before all that have the key
                const tree_trail<link> way = m_go_down<those_before>(top(),
                                                                     end(),
                                                                     _key);

                return place(way.above,
                             way.side);
            }

            if (_near == first())
            {
                // there may be no element at all
                return place(_near,
                             0);
            }

            const link before = (_near == end()) ? last()
                                                 : internal::tree_step(_near,
                                                                       0);

            return is_after(before, _key) ? place_among(_key)
                                          : m_between(before, _near);
        }

        // ---------------------------------------------------------------------
        // elements that come and go
        // ---------------------------------------------------------------------

        /**
         * @brief Puts an element into the tree.
         *
         * @param[in] _where  its place, which is not taken.
         * @param[in] _at     the link to it; it is joined to none.
         * @return the link to it.
         */
        RE_STD_CONSTEXPR_CPP20
        link
        join(
            const place& _where,
            link         _at
        ) RE_STD_NOEXCEPT
        {
            internal::tree_join(end(),
                                _where.above,
                                _where.side,
                                _at);
            ++m_head.away.count;

            return _at;
        }

        /**
         * @brief Takes an element out of the tree, for someone else to have.
         *
         * @param[in] _at  the link to it.
         * @return the link to it.
         */
        RE_STD_CONSTEXPR_CPP20
        link
        part(
            link _at
        ) RE_STD_NOEXCEPT
        {
            internal::tree_part(end(),
                                _at);
            --m_head.away.count;

            return _at;
        }

        /**
         * @brief Destroys an element.
         *
         * @param[in] _at  the link to it.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        drop(
            link _at
        ) RE_STD_NOEXCEPT
        {
            nodes::unmake(memory(),
                          part(_at));

            return;
        }

        /**
         * @brief Destroys all elements.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        clear() RE_STD_NOEXCEPT
        {
            m_unmake_below(top());
            m_reset();

            return;
        }

        /**
         * @brief Takes all elements of another tree.
         *
         * @param[in,out] _other  the other; its allocator equals this one's.
         * @pre    This tree has none.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        take_over(
            ordered_tree& _other
        ) RE_STD_NOEXCEPT
        {
            if (_other.count() != 0)
            {
                m_head.away.end   = _other.m_head.away.end;
                m_head.away.count = _other.m_head.away.count;
                top()->parent     = end();
                _other.m_reset();
            }

            return;
        }

        /**
         * @brief Exchanges all elements with another tree.
         *
         * @param[in,out] _other  the other. The allocators are left as they
         *                        are.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        swap_elements(
            ordered_tree& _other
        ) RE_STD_NOEXCEPT
        {
            const links     mine  = m_head.away.end;
            const size_type count = m_head.away.count;

            m_reset();
            take_over(_other);

            if (count != 0)
            {
                _other.m_head.away.end   = mine;
                _other.m_head.away.count = count;
                _other.top()->parent     = _other.end();
            }

            return;
        }

        /**
         * @brief Makes an element of each of another tree's, joined as they
         *        are, so that nothing has to be compared.
         *
         * @param[in,out] _other  the other tree.
         * @param[in]     _make   what makes the node of one: it is given the
         *                        allocator and the element.
         * @pre    This tree has none.
         * @note   If one throws, those that are there are left to be destroyed,
         *         and good for nothing else.
         */
        template<typename Other,
                 typename Maker>
        RE_STD_CONSTEXPR_CPP20
        void
        copy_from(
            Other&       _other,
            const Maker& _make
        )
        {
            if (_other.count() == 0)
            {
                return;
            }

            const link top = m_copy_below(_make,
                                          _other.top(),
                                          end(),
                                          0);

            m_head.away.end.parent   = internal::tree_down(top, 0);
            m_head.away.end.child[1] = internal::tree_down(top, 1);
            m_head.away.count        = _other.count();

            return;
        }

    private:
        // body
        //   type: the order, the end and the count.
        typedef tree_body<Compare, links, size_type> body;

        ordered_tree(const ordered_tree&);
        ordered_tree& operator=(const ordered_tree&);

        // m_head
        //   the allocator, for nodes; and the body.
        container_head<node_allocator, body> m_head;

        /**
         * @brief Makes the end the end of a tree without elements.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_reset() RE_STD_NOEXCEPT
        {
            m_head.away.end.parent   = end();
            m_head.away.end.child[0] = link();
            m_head.away.end.child[1] = end();
            m_head.away.end.is_red   = false;
            m_head.away.count        = 0;

            return;
        }

        /**
         * @brief Destroys an element and all that are below it. Nothing is
         *        joined anew.
         *
         * @param[in] _at  the link to it, or null.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_unmake_below(
            link _at
        ) RE_STD_NOEXCEPT
        {
            while (_at != link())
            {
                const link gone = _at;

                m_unmake_below(_at->child[1]);
                _at = _at->child[0];
                nodes::unmake(memory(),
                              gone);
            }

            return;
        }

        /**
         * @brief Makes an element like another tree's, with no element below
         *        it yet.
         *
         * @param[in] _make   what makes the node.
         * @param[in] _from   the link to the other tree's.
         * @param[in] _above  what it is to be below.
         * @param[in] _side   on which side.
         * @return the link to it.
         */
        template<typename Maker>
        RE_STD_CONSTEXPR_CPP20
        link
        m_copy(
            const Maker& _make,
            link         _from,
            link         _above,
            int          _side
        )
        {
            const link at = _make(memory(),
                                  nodes::value_at(_from));

            at->parent           = _above;
            at->child[0]         = link();
            at->child[1]         = link();
            at->is_red           = _from->is_red;
            _above->child[_side] = at;

            return at;
        }

        /**
         * @brief Makes an element like another tree's, and all that are below
         *        it: on side 1 of each by a call, and down side 0 by steps.
         *
         * @param[in] _make   what makes a node.
         * @param[in] _from   the link to the other tree's.
         * @param[in] _above  what it is to be below.
         * @param[in] _side   on which side.
         * @return the link to the element.
         */
        template<typename Maker>
        RE_STD_CONSTEXPR_CPP20
        link
        m_copy_below(
            const Maker& _make,
            link         _from,
            link         _above,
            int          _side
        )
        {
            const link top = m_copy(_make, _from, _above, _side);
            link       to  = top;

            while (true)
            {
                if (_from->child[1] != link())
                {
                    m_copy_below(_make,
                                 _from->child[1],
                                 to,
                                 1);
                }

                _from = _from->child[0];

                if (_from == link())
                {
                    return top;
                }

                to = m_copy(_make, _from, to, 0);
            }
        }

        // those_before
        //   struct: a question that is true of the elements that come before a
        // key, and so of the first ones up to some, and false of the others.
        struct those_before
        {
            /**
             * @brief Asks it.
             *
             * @param[in] _tree  the elements.
             * @param[in] _at    the link to one.
             * @param[in] _key   the key.
             * @return the answer.
             */
            template<typename Key>
            static RE_STD_CONSTEXPR_CPP20
            bool
            has(
                const ordered_tree& _tree,
                link                _at,
                const Key&          _key
            )
            {
                return _tree.is_before(_at,
                                       _key);
            }
        };

        // those_not_after
        //   struct: the same of the elements that do not come after a key, for
        // those that have it are to be among the first.
        struct those_not_after
        {
            /**
             * @brief Asks it.
             *
             * @param[in] _tree  the elements.
             * @param[in] _at    the link to one.
             * @param[in] _key   the key.
             * @return the answer.
             */
            template<typename Key>
            static RE_STD_CONSTEXPR_CPP20
            bool
            has(
                const ordered_tree& _tree,
                link                _at,
                const Key&          _key
            )
            {
                return !_tree.is_after(_at,
                                       _key);
            }
        };

        /**
         * @brief Goes down to where the elements that a question is true of
         *        end, and the others begin.
         *
         * @param[in] _at     the link to the topmost of some elements, or null.
         * @param[in] _after  what is after them.
         * @param[in] _key    the key that it is asked with.
         * @return the way there.
         */
        template<typename Those,
                 typename Key>
        RE_STD_CONSTEXPR_CPP20
        tree_trail<link>
        m_go_down(
            link       _at,
            link       _after,
            const Key& _key
        ) const
        {
            typedef typename KeyOf::template key<Type>::type own_key;

            return m_go_down_by<Those>(
                _at,
                _after,
                _key,
                integral_constant<bool,
                                  tree_is_quick<Key, own_key>::value>());
        }

        /**
         * @brief Does so where the order is quick: the side is a number, and
         *        there is no turn that may be a wrong one.
         *
         * @param[in] _at     the link to the topmost of the elements, or null.
         * @param[in] _after  what is after them.
         * @param[in] _key    the key.
         * @return the way.
         */
        template<typename Those,
                 typename Key>
        RE_STD_CONSTEXPR_CPP20
        tree_trail<link>
        m_go_down_by(
            link       _at,
            link       _after,
            const Key& _key,
            integral_constant<bool, true>
        ) const
        {
            // each by itself, and together when it is over: a compiler makes
            // more of them so
            link above     = end();
            link passed[2] = { _after, link() };
            int  side      = 0;

            while (_at != link())
            {
                above        = _at;
                side         = Those::has(*this, _at, _key) ? 1 : 0;
                passed[side] = _at;
                _at          = _at->child[side];
            }

            const tree_trail<link> way =
                { above, side, { passed[0], passed[1] } };

            return way;
        }

        /**
         * @brief Does so where the order may be slow: each side has a way of
         *        its own, so that a processor can go on to the next element, by
         *        a guess, while two keys are compared.
         *
         * @param[in] _at     the link to the topmost of the elements, or null.
         * @param[in] _after  what is after them.
         * @param[in] _key    the key.
         * @return the way.
         */
        template<typename Those,
                 typename Key>
        RE_STD_CONSTEXPR_CPP20
        tree_trail<link>
        m_go_down_by(
            link       _at,
            link       _after,
            const Key& _key,
            integral_constant<bool, false>
        ) const
        {
            tree_trail<link> way = { end(), 0, { _after, link() } };

            while (_at != link())
            {
                way.above = _at;

                if (Those::has(*this, _at, _key))
                {
                    way.passed[1] = _at;

                    if (_at->child[1] == link())
                    {
                        way.side = 1;

                        break;
                    }

                    _at = _at->child[1];

                    continue;
                }

                way.passed[0] = _at;

                if (_at->child[0] == link())
                {
                    way.side = 0;

                    break;
                }

                _at = _at->child[0];
            }

            return way;
        }

        /**
         * @brief Gives the place between two elements that follow each other.
         *
         * @param[in] _before  the link to the first of them.
         * @param[in] _after   the link to the second, or to the end.
         * @return the place: one of the two has no element on that side.
         */
        RE_STD_CONSTEXPR_CPP20
        place
        m_between(
            link _before,
            link _after
        ) const RE_STD_NOEXCEPT
        {
            return (_before->child[1] == link()) ? place(_before, 1)
                                                 : place(_after, 0);
        }
    };

}  // internal

}  // re_std


#endif  // RE_STD_MEMORY_CONTAINER_TREE_HPP
