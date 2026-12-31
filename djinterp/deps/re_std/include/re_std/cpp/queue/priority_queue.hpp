/*******************************************************************************
* re_std [queue]                                              priority_queue.hpp
*
* A queue in which the greatest goes first:
*   re_std::priority_queue<Type, Container, Compare> gives back its elements by
* an order, <, if nothing is said: top gives the one that is before no other,
* and pop takes it away. It is a Container, a vector if nothing is said, whose
* elements stand as a heap: push and pop take as many steps as the heap has
* levels, 20 for a million. It has every member that std's has, to C++26, and
* those of a later standard at every level that can have them: a range goes in
* from C++11.
*
*   THE CONTAINER may be any that has front, push_back, pop_back and random
* access: re_std's vector and deque, std's, or a program's own. As in std it is
* the protected member c, and the order is comp, for a class that is made of a
* priority queue.
*
*   WHICH OF EQUAL ELEMENTS GOES FIRST is not said, as in std.
*
*   THE ORDER IS NOT COPIED as elements come and go: the heap's algorithms get
* it by its address, so one that holds much, or a function<>, costs nothing
* more.
*
*   push_range orders all elements anew only where that takes fewer steps than
* to let the new ones find their places one by one.
*
*   IF THE ORDER THROWS the queue may no longer be in order, as in std; but
* every element is still there.
*
*   AN EMPTY PRIORITY QUEUE has no top, and nothing to pop: as in std, neither
* may be asked of it.
*
*   IN A CONSTANT EXPRESSION all of it works where the container does: re_std's
* from C++20 on, and one that asks for no room from C++14 on.
*
*   WHERE THE LEVEL SHOWS. Below C++11 there is no move, no range, no emplace,
* and no allocator to give beside a container.
*
* HOW TO USE
* ----------
*   Include this header for re_std::priority_queue, part of re_std's <queue>.
* ./priority_queue_swap.hpp has swap, and ./queue_format.hpp the formatter; the
* umbrella ./queue has all of it, and greater, by which the least goes first:
*
*   re_std::priority_queue<int, re_std::vector<int>, re_std::greater<int> > q;
*   q.push(3); q.push(1); q.push(2);    // q.top() is 1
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
* path:      /include/re_std/cpp/queue/priority_queue.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: THE ORDER, BY ITS ADDRESS
    -----------------------------------
2.  PRIORITY_QUEUE
    --------------
3.  ITS ALLOCATOR
    -------------
4.  WHAT A PRIORITY QUEUE IS DEDUCED FROM
    -------------------------------------
*/

#ifndef RE_STD_QUEUE_PRIORITY_QUEUE_HPP
#define RE_STD_QUEUE_PRIORITY_QUEUE_HPP 1

// re_std
#include "../../config.hpp"                 // RE_STD_* configuration
#include "../algorithm/make_heap.hpp"       // make_heap
#include "../algorithm/pop_heap.hpp"        // pop_heap
#include "../algorithm/push_heap.hpp"       // push_heap
#include "../functional/less.hpp"           // less
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../memory/addressof.hpp"          // addressof
#include "../memory/container_adaptor.hpp"  // adaptor_key, adaptor_if_uses ...
#include "../memory/container_memory.hpp"   // container_if_iterator, _if_range
#include "../utility/swap.hpp"              // swap_values
#include "../vector/vector.hpp"             // vector
#include "../vector/vector_bool.hpp"        // vector<bool>
#include "../vector/vector_swap.hpp"        // swap

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../memory/uses_allocator.hpp"  // uses_allocator
    #include "../ranges/from_range.hpp"      // from_range_t
    #include "../ranges/range_value_t.hpp"   // range_value_t
    #include "../ranges/to.hpp"              // to
    #include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
    #include "../type_traits/is_same.hpp"    // is_same
    #include "../utility/forward.hpp"        // forward
    #include "../utility/move.hpp"           // move
#endif


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: THE ORDER, BY ITS ADDRESS
//==============================================================================

namespace internal
{

    // queue_order
    //   class: an order that is somewhere else. The heap's algorithms take
    // theirs by value and hand it on, and this is small, whatever that one is.
    template<typename Compare>
    class queue_order
    {
    public:
        /**
         * @brief Makes one of an order.
         *
         * @param[in] _order  the order; it has to be there as long as this is.
         */
        RE_STD_CONSTEXPR_CPP14 explicit
        queue_order(
            Compare& _order
        ) RE_STD_NOEXCEPT
            : m_order(re_std::addressof(_order))
        {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Asks the order.
         *
         * @param[in] _left   one element.
         * @param[in] _right  another.
         * @return true if the first is before the second.
         */
        template<typename Left,
                 typename Right>
        RE_STD_CONSTEXPR_CPP14
        bool
        operator()(
            Left&&  _left,
            Right&& _right
        ) const
        {
            return static_cast<bool>(
                (*m_order)(re_std::forward<Left>(_left),
                           re_std::forward<Right>(_right)));
        }

#else

        /**
         * @brief Asks the order.
         *
         * @param[in] _left   one element.
         * @param[in] _right  another.
         * @return true if the first is before the second.
         */
        template<typename Left,
                 typename Right>
        bool
        operator()(
            const Left&  _left,
            const Right& _right
        ) const
        {
            return static_cast<bool>((*m_order)(_left,
                                                _right));
        }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    private:
        Compare* m_order;
    };

    /**
     * @brief Makes a queue_order of an order.
     *
     * @param[in] _order  the order.
     * @return the other.
     */
    template<typename Compare>
    RE_STD_CONSTEXPR_CPP14
    queue_order<Compare>
    queue_by(
        Compare& _order
    ) RE_STD_NOEXCEPT
    {
        return queue_order<Compare>(_order);
    }

}  // internal


//==============================================================================
// 2.  PRIORITY_QUEUE
//==============================================================================

// priority_queue
//   class: a Container whose elements stand as a heap by a Compare, and that
// can be reached at the greatest of them alone.
template<typename Type,
         typename Container = vector<Type>,
         typename Compare   = less<typename Container::value_type> >
class priority_queue
{
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static_assert(is_same<Type, typename Container::value_type>::value,
                      "re_std::priority_queue: its Container is one of its "
                      "Type");
    #endif

    friend struct internal::adaptor_key;

    // iterator, difference_type
    //   types: where an element of the container is, and the places from one to
    // another.
    typedef typename Container::iterator iterator;
    typedef typename iterator_traits<iterator>::difference_type difference_type;

public:
    // -------------------------------------------------------------------------
    // member types
    // -------------------------------------------------------------------------

    // container_type
    //   type: Container.
    typedef Container container_type;

    // value_compare
    //   type: Compare, the order.
    typedef Compare value_compare;

    // value_type
    //   type: Type, the element.
    typedef typename Container::value_type value_type;

    // size_type
    //   type: the container's count of elements.
    typedef typename Container::size_type size_type;

    // reference
    //   type: what the container gives an element as.
    typedef typename Container::reference reference;

    // const_reference
    //   type: the same, to read.
    typedef typename Container::const_reference const_reference;

    // -------------------------------------------------------------------------
    // construction
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty priority queue.
     */
    RE_STD_CONSTEXPR_CPP14
    priority_queue() RE_STD_NOEXCEPT_IF(
        is_nothrow_default_constructible<Container>::value  &&
        is_nothrow_default_constructible<Compare>::value)
        : c(),
          comp()
    {}

    /**
     * @brief Makes an empty priority queue with an order.
     *
     * @param[in] _order  the order.
     */
    RE_STD_CONSTEXPR_CPP14 explicit
    priority_queue(
        const Compare& _order
    )
        : c(),
          comp(_order)
    {}

    /**
     * @brief Makes a priority queue of a copy of a container, whose elements
     *        may stand anyhow.
     *
     * @param[in] _order      the order.
     * @param[in] _container  the container.
     */
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        const Compare&   _order,
        const Container& _container
    )
        : c(_container),
          comp(_order)
    {
        m_order_all();
    }

    /**
     * @brief Makes a priority queue of what is from one iterator to another.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     * @param[in] _order  the order.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        Iterator                                       _first,
        typename internal::adaptor_end<Iterator>::type _last,
        const Compare&                                 _order = Compare()
    )
        : c(_first,
            _last),
          comp(_order)
    {
        m_order_all();
    }

    /**
     * @brief Makes a priority queue of a copy of a container and what is from
     *        one iterator to another.
     *
     * @param[in] _first      the first.
     * @param[in] _last       the end.
     * @param[in] _order      the order.
     * @param[in] _container  the container.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        Iterator                                       _first,
        typename internal::adaptor_end<Iterator>::type _last,
        const Compare&                                 _order,
        const Container&                               _container
    )
        : c(_container),
          comp(_order)
    {
        c.insert(c.end(),
                 _first,
                 _last);
        m_order_all();
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a priority queue of a container, which it takes over.
     *
     * @param[in]     _order      the order.
     * @param[in,out] _container  the container.
     */
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        const Compare& _order,
        Container&&    _container
    )
        : c(re_std::move(_container)),
          comp(_order)
    {
        m_order_all();
    }

    /**
     * @brief Makes a priority queue of a container, which it takes over, and
     *        what is from one iterator to another.
     *
     * @param[in]     _first      the first.
     * @param[in]     _last       the end.
     * @param[in]     _order      the order.
     * @param[in,out] _container  the container.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        Iterator                                       _first,
        typename internal::adaptor_end<Iterator>::type _last,
        const Compare&                                 _order,
        Container&&                                    _container
    )
        : c(re_std::move(_container)),
          comp(_order)
    {
        c.insert(c.end(),
                 _first,
                 _last);
        m_order_all();
    }

    /**
     * @brief Makes a priority queue of the elements of a range (C++23).
     *
     * @param[in] _range  the range.
     * @param[in] _order  the order.
     */
    template<typename Range,
             typename = internal::adaptor_if_range<Range, Type> >
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        from_range_t,
        Range&&        _range,
        const Compare& _order = Compare()
    )
        : c(ranges::to<Container>(re_std::forward<Range>(_range))),
          comp(_order)
    {
        m_order_all();
    }

    // -------------------------------------------------------------------------
    // construction with an allocator, where the container takes it
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty priority queue with an allocator.
     *
     * @param[in] _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14 explicit
    priority_queue(
        const Allocator& _allocator
    )
        : c(_allocator),
          comp()
    {}

    /**
     * @brief Makes an empty priority queue with an order and an allocator.
     *
     * @param[in] _order      the order.
     * @param[in] _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        const Compare&   _order,
        const Allocator& _allocator
    )
        : c(_allocator),
          comp(_order)
    {}

    /**
     * @brief Makes a priority queue of a copy of a container, with an
     *        allocator.
     *
     * @param[in] _order      the order.
     * @param[in] _container  the container.
     * @param[in] _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        const Compare&   _order,
        const Container& _container,
        const Allocator& _allocator
    )
        : c(_container,
            _allocator),
          comp(_order)
    {
        m_order_all();
    }

    /**
     * @brief Makes a priority queue of a container, which it takes over, with
     *        an allocator.
     *
     * @param[in]     _order      the order.
     * @param[in,out] _container  the container.
     * @param[in]     _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        const Compare&   _order,
        Container&&      _container,
        const Allocator& _allocator
    )
        : c(re_std::move(_container),
            _allocator),
          comp(_order)
    {
        m_order_all();
    }

    /**
     * @brief Copies a priority queue, with an allocator.
     *
     * @param[in] _other      the priority queue.
     * @param[in] _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        const priority_queue& _other,
        const Allocator&      _allocator
    )
        : c(_other.c,
            _allocator),
          comp(_other.comp)
    {}

    /**
     * @brief Takes the elements of a priority queue, with an allocator.
     *
     * @param[in,out] _other      the priority queue.
     * @param[in]     _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        priority_queue&& _other,
        const Allocator& _allocator
    )
        : c(re_std::move(_other.c),
            _allocator),
          comp(re_std::move(_other.comp))
    {}

    /**
     * @brief Makes a priority queue of what is from one iterator to another,
     *        with an allocator.
     *
     * @param[in] _first      the first.
     * @param[in] _last       the end.
     * @param[in] _allocator  the allocator.
     */
    template<typename Iterator,
             typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        Iterator                                       _first,
        typename internal::adaptor_end<Iterator>::type _last,
        const Allocator&                               _allocator
    )
        : c(_first,
            _last,
            _allocator),
          comp()
    {
        m_order_all();
    }

    /**
     * @brief Makes a priority queue of what is from one iterator to another,
     *        with an order and an allocator.
     *
     * @param[in] _first      the first.
     * @param[in] _last       the end.
     * @param[in] _order      the order.
     * @param[in] _allocator  the allocator.
     */
    template<typename Iterator,
             typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        Iterator                                       _first,
        typename internal::adaptor_end<Iterator>::type _last,
        const Compare&                                 _order,
        const Allocator&                               _allocator
    )
        : c(_first,
            _last,
            _allocator),
          comp(_order)
    {
        m_order_all();
    }

    /**
     * @brief Makes a priority queue of a copy of a container and what is from
     *        one iterator to another, with an allocator.
     *
     * @param[in] _first      the first.
     * @param[in] _last       the end.
     * @param[in] _order      the order.
     * @param[in] _container  the container.
     * @param[in] _allocator  the allocator.
     */
    template<typename Iterator,
             typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        Iterator                                       _first,
        typename internal::adaptor_end<Iterator>::type _last,
        const Compare&                                 _order,
        const Container&                               _container,
        const Allocator&                               _allocator
    )
        : c(_container,
            _allocator),
          comp(_order)
    {
        c.insert(c.end(),
                 _first,
                 _last);
        m_order_all();
    }

    /**
     * @brief Makes a priority queue of a container, which it takes over, and
     *        what is from one iterator to another, with an allocator.
     *
     * @param[in]     _first      the first.
     * @param[in]     _last       the end.
     * @param[in]     _order      the order.
     * @param[in,out] _container  the container.
     * @param[in]     _allocator  the allocator.
     */
    template<typename Iterator,
             typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        Iterator                                       _first,
        typename internal::adaptor_end<Iterator>::type _last,
        const Compare&                                 _order,
        Container&&                                    _container,
        const Allocator&                               _allocator
    )
        : c(re_std::move(_container),
            _allocator),
          comp(_order)
    {
        c.insert(c.end(),
                 _first,
                 _last);
        m_order_all();
    }

    /**
     * @brief Makes a priority queue of the elements of a range, with an
     *        allocator (C++23).
     *
     * @param[in] _range      the range.
     * @param[in] _allocator  the allocator.
     */
    template<typename Range,
             typename Allocator,
             typename = internal::adaptor_if_range<Range, Type>,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        from_range_t,
        Range&&          _range,
        const Allocator& _allocator
    )
        : c(ranges::to<Container>(re_std::forward<Range>(_range),
                                  _allocator)),
          comp()
    {
        m_order_all();
    }

    /**
     * @brief Makes a priority queue of the elements of a range, with an order
     *        and an allocator (C++23).
     *
     * @param[in] _range      the range.
     * @param[in] _order      the order.
     * @param[in] _allocator  the allocator.
     */
    template<typename Range,
             typename Allocator,
             typename = internal::adaptor_if_range<Range, Type>,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    priority_queue(
        from_range_t,
        Range&&          _range,
        const Compare&   _order,
        const Allocator& _allocator
    )
        : c(ranges::to<Container>(re_std::forward<Range>(_range),
                                  _allocator)),
          comp(_order)
    {
        m_order_all();
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // -------------------------------------------------------------------------
    // its elements
    // -------------------------------------------------------------------------

    /**
     * @brief Tests whether there is no element.
     *
     * @return true when there is none.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
    bool
    empty() const
    {
        return c.empty();
    }

    /**
     * @brief Counts the elements.
     *
     * @return the count.
     */
    RE_STD_CONSTEXPR_CPP14
    size_type
    size() const
    {
        return c.size();
    }

    /**
     * @brief Gives the greatest element, to read: it may not change, for its
     *        place is by its value.
     *
     * @return the element.
     * @pre    The priority queue is not empty.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reference
    top() const
    {
        return c.front();
    }

    // -------------------------------------------------------------------------
    // changing it
    // -------------------------------------------------------------------------

    /**
     * @brief Puts a copy of a value in.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    push(
        const value_type& _value
    )
    {
        c.push_back(_value);
        m_order_last();

        return;
    }

    /**
     * @brief Takes the greatest element away.
     *
     * @pre The priority queue is not empty.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    pop()
    {
        re_std::pop_heap(c.begin(),
                         c.end(),
                         internal::queue_by(comp));
        c.pop_back();

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Moves a value in.
     *
     * @param[in,out] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    push(
        value_type&& _value
    )
    {
        c.push_back(re_std::move(_value));
        m_order_last();

        return;
    }

    /**
     * @brief Puts copies of the elements of a range in (C++23).
     *
     * @param[in] _range  the range; not of this priority queue.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP14
    internal::adaptor_if_range<Range, Type>
    push_range(
        Range&& _range
    )
    {
        const size_type before = c.size();

        internal::adaptor_append(c,
                                 re_std::forward<Range>(_range),
                                 internal::adaptor_appends<Container, Range>());
        m_order_from(before);

        return;
    }

    /**
     * @brief Makes an element in it.
     *
     * @param[in] _args  what of.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP14
    void
    emplace(
        Args&&... _args
    )
    {
        c.emplace_back(re_std::forward<Args>(_args)...);
        m_order_last();

        return;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Exchanges two priority queues, by exchanging their containers and
     *        their orders.
     *
     * @param[in,out] _other  the other.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    swap(
        priority_queue& _other
    ) RE_STD_NOEXCEPT_IF(internal::swap_exists<Container>::nothrow  &&
                         internal::swap_exists<Compare>::nothrow)
    {
        internal::swap_values(c,
                              _other.c);
        internal::swap_values(comp,
                              _other.comp);

        return;
    }

protected:
    // c
    //   the container; its elements stand as a heap. The name is std's.
    Container c;

    // comp
    //   the order. The name is std's.
    Compare comp;

private:
    /**
     * @brief Makes a heap of the container.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    m_order_all()
    {
        re_std::make_heap(c.begin(),
                          c.end(),
                          internal::queue_by(comp));

        return;
    }

    /**
     * @brief Finds the place of the last element, where all others are a heap.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    m_order_last()
    {
        re_std::push_heap(c.begin(),
                          c.end(),
                          internal::queue_by(comp));

        return;
    }

    /**
     * @brief Makes a heap of the container, where its first elements are one.
     *
     * @param[in] _count  how many are.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    m_order_from(
        size_type _count
    )
    {
        const size_type size   = c.size();
        size_type       levels = 0;

        for (size_type left = size; left != 0; left /= 2)
        {
            ++levels;
        }

        // one at a time each takes a step for every level, at worst; all at
        // once the heap takes about as many as it has elements
        if ( (levels == 0) ||
             ((size - _count) >= (size / levels)) )
        {
            m_order_all();

            return;
        }

        iterator end = c.begin() + static_cast<difference_type>(_count);

        while (end != c.end())
        {
            ++end;
            re_std::push_heap(c.begin(),
                              end,
                              internal::queue_by(comp));
        }

        return;
    }
};


//==============================================================================
// 3.  ITS ALLOCATOR
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// uses_allocator<priority_queue<Type, Container, Compare>, Allocator>
//   trait: whether a priority queue takes an allocator: whether its container
// does.
template<typename Type,
         typename Container,
         typename Compare,
         typename Allocator>
struct uses_allocator<priority_queue<Type, Container, Compare>, Allocator>
    : uses_allocator<Container, Allocator>::type
{
};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 4.  WHAT A PRIORITY QUEUE IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Compare,
         typename Container,
         typename = internal::adaptor_if_no_allocator<Compare>,
         typename = internal::adaptor_if_no_allocator<Container> >
priority_queue(
    Compare,
    Container
)
    -> priority_queue<typename Container::value_type,
                      Container,
                      Compare>;

template<typename Compare,
         typename Container,
         typename Allocator,
         typename = internal::adaptor_if_no_allocator<Compare>,
         typename = internal::adaptor_if_no_allocator<Container>,
         typename = internal::adaptor_if_uses<Container, Allocator> >
priority_queue(
    Compare,
    Container,
    Allocator
)
    -> priority_queue<typename Container::value_type,
                      Container,
                      Compare>;

template<typename Iterator,
         typename Compare =
             less<typename iterator_traits<Iterator>::value_type>,
         typename Container =
             vector<typename iterator_traits<Iterator>::value_type>,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::adaptor_if_no_allocator<Compare>,
         typename = internal::adaptor_if_no_allocator<Container> >
priority_queue(
    Iterator,
    Iterator,
    Compare = Compare(),
    Container = Container()
)
    -> priority_queue<typename iterator_traits<Iterator>::value_type,
                      Container,
                      Compare>;

template<typename Iterator,
         typename Allocator,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_allocator<Allocator> >
priority_queue(
    Iterator,
    Iterator,
    Allocator
)
    -> priority_queue<typename iterator_traits<Iterator>::value_type,
                      vector<typename iterator_traits<Iterator>::value_type,
                             Allocator>,
                      less<typename iterator_traits<Iterator>::value_type> >;

template<typename Iterator,
         typename Compare,
         typename Allocator,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::adaptor_if_no_allocator<Compare>,
         typename = internal::container_if_allocator<Allocator> >
priority_queue(
    Iterator,
    Iterator,
    Compare,
    Allocator
)
    -> priority_queue<typename iterator_traits<Iterator>::value_type,
                      vector<typename iterator_traits<Iterator>::value_type,
                             Allocator>,
                      Compare>;

template<typename Iterator,
         typename Compare,
         typename Container,
         typename Allocator,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::adaptor_if_no_allocator<Compare>,
         typename = internal::adaptor_if_no_allocator<Container>,
         typename = internal::adaptor_if_uses<Container, Allocator> >
priority_queue(
    Iterator,
    Iterator,
    Compare,
    Container,
    Allocator
)
    -> priority_queue<typename Container::value_type,
                      Container,
                      Compare>;

template<typename Range,
         typename Compare = less<range_value_t<Range> >,
         typename = internal::adaptor_if_no_allocator<Compare> >
priority_queue(
    from_range_t,
    Range&&,
    Compare = Compare()
)
    -> priority_queue<range_value_t<Range>,
                      vector<range_value_t<Range> >,
                      Compare>;

template<typename Range,
         typename Allocator,
         typename = internal::container_if_allocator<Allocator> >
priority_queue(
    from_range_t,
    Range&&,
    Allocator
)
    -> priority_queue<range_value_t<Range>,
                      vector<range_value_t<Range>, Allocator> >;

template<typename Range,
         typename Compare,
         typename Allocator,
         typename = internal::adaptor_if_no_allocator<Compare>,
         typename = internal::container_if_allocator<Allocator> >
priority_queue(
    from_range_t,
    Range&&,
    Compare,
    Allocator
)
    -> priority_queue<range_value_t<Range>,
                      vector<range_value_t<Range>, Allocator>,
                      Compare>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_QUEUE_PRIORITY_QUEUE_HPP
