/*******************************************************************************
* re_std [queue]                                                       queue.hpp
*
* A queue:
*   re_std::queue<Type, Container> gives back first what was put in first. It is
* a Container, a deque if nothing is said, of which only the two ends can be
* reached: push puts an element at the back, front gives the one that has waited
* longest and pop takes that away. It has every member that std's has, to C++26,
* and those of a later standard at every level that can have them: it takes two
* iterators from C++98 and a range from C++11, and from there emplace gives the
* element.
*
*   THE CONTAINER may be any that has front, back, push_back and pop_front:
* re_std's deque and list, std's, or a program's own. As in std it is the
* protected member c, for a class that is made of a queue.
*
*   WITH A DEQUE the queue asks for no more room once it has been as long as it
* gets: the block that empties at the front is the next one at the back.
*
*   AN EMPTY QUEUE has no front and no back, and nothing to pop: as in std, none
* of them may be asked of it.
*
*   IN A CONSTANT EXPRESSION all of it works where the container does: re_std's
* from C++20 on, and one that asks for no room from C++14 on.
*
*   WHERE THE LEVEL SHOWS. Below C++11 there is no move, no range, no emplace,
* and no allocator to give beside a container.
*
* HOW TO USE
* ----------
*   Include this header for re_std::queue, part of re_std's <queue>.
* ./queue_compare.hpp has the comparisons, ./queue_swap.hpp swap, and
* ./queue_format.hpp the formatter; the umbrella ./queue has all of it.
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
* path:      /include/re_std/cpp/queue/queue.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  QUEUE
    -----
2.  ITS ALLOCATOR
    -------------
3.  WHAT A QUEUE IS DEDUCED FROM
    ----------------------------
*/

#ifndef RE_STD_QUEUE_HPP
#define RE_STD_QUEUE_HPP 1

// re_std
#include "../../config.hpp"                 // RE_STD_* configuration
#include "../deque/deque.hpp"               // deque
#include "../deque/deque_swap.hpp"          // swap
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../memory/container_adaptor.hpp"  // adaptor_key, adaptor_if_uses ...
#include "../memory/container_memory.hpp"   // container_if_iterator, _if_range
#include "../utility/swap.hpp"              // swap_values

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../memory/uses_allocator.hpp"  // uses_allocator
    #include "../ranges/from_range.hpp"      // from_range_t
    #include "../ranges/range_value_t.hpp"   // range_value_t
    #include "../ranges/to.hpp"              // to
    #include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
    #include "../type_traits/is_same.hpp"    // is_same
    #include "../utility/declval.hpp"        // declval
    #include "../utility/forward.hpp"        // forward
    #include "../utility/move.hpp"           // move
#endif


namespace re_std
{


//==============================================================================
// 1.  QUEUE
//==============================================================================

// queue
//   class: a Container that can be reached at its two ends alone.
template<typename Type,
         typename Container = deque<Type> >
class queue
{
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static_assert(is_same<Type, typename Container::value_type>::value,
                      "re_std::queue: its Container is one of its Type");
    #endif

    friend struct internal::adaptor_key;

public:
    // -------------------------------------------------------------------------
    // member types
    // -------------------------------------------------------------------------

    // container_type
    //   type: Container.
    typedef Container container_type;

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
     * @brief Makes an empty queue.
     */
    RE_STD_CONSTEXPR_CPP14
    queue() RE_STD_NOEXCEPT_IF(
        is_nothrow_default_constructible<Container>::value)
        : c()
    {}

    /**
     * @brief Makes a queue of a copy of a container; its first element is the
     *        front.
     *
     * @param[in] _container  the container.
     */
    RE_STD_CONSTEXPR_CPP14 explicit
    queue(
        const Container& _container
    )
        : c(_container)
    {}

    /**
     * @brief Makes a queue of what is from one iterator to another (C++23); the
     *        first is the front.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP14
    queue(
        Iterator                                       _first,
        typename internal::adaptor_end<Iterator>::type _last
    )
        : c(_first,
            _last)
    {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a queue of a container, which it takes over.
     *
     * @param[in,out] _container  the container.
     */
    RE_STD_CONSTEXPR_CPP14 explicit
    queue(
        Container&& _container
    )
        : c(re_std::move(_container))
    {}

    /**
     * @brief Makes a queue of the elements of a range (C++23); the first is the
     *        front.
     *
     * @param[in] _range  the range.
     */
    template<typename Range,
             typename = internal::adaptor_if_range<Range, Type> >
    RE_STD_CONSTEXPR_CPP14
    queue(
        from_range_t,
        Range&& _range
    )
        : c(ranges::to<Container>(re_std::forward<Range>(_range)))
    {}

    // -------------------------------------------------------------------------
    // construction with an allocator, where the container takes it
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty queue with an allocator.
     *
     * @param[in] _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14 explicit
    queue(
        const Allocator& _allocator
    )
        : c(_allocator)
    {}

    /**
     * @brief Makes a queue of a copy of a container, with an allocator.
     *
     * @param[in] _container  the container.
     * @param[in] _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    queue(
        const Container& _container,
        const Allocator& _allocator
    )
        : c(_container,
            _allocator)
    {}

    /**
     * @brief Makes a queue of a container, which it takes over, with an
     *        allocator.
     *
     * @param[in,out] _container  the container.
     * @param[in]     _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    queue(
        Container&&      _container,
        const Allocator& _allocator
    )
        : c(re_std::move(_container),
            _allocator)
    {}

    /**
     * @brief Copies a queue, with an allocator.
     *
     * @param[in] _other      the queue.
     * @param[in] _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    queue(
        const queue&     _other,
        const Allocator& _allocator
    )
        : c(_other.c,
            _allocator)
    {}

    /**
     * @brief Takes the elements of a queue, with an allocator.
     *
     * @param[in,out] _other      the queue.
     * @param[in]     _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    queue(
        queue&&          _other,
        const Allocator& _allocator
    )
        : c(re_std::move(_other.c),
            _allocator)
    {}

    /**
     * @brief Makes a queue of what is from one iterator to another, with an
     *        allocator (C++23).
     *
     * @param[in] _first      the first.
     * @param[in] _last       the end.
     * @param[in] _allocator  the allocator.
     */
    template<typename Iterator,
             typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    queue(
        Iterator                                       _first,
        typename internal::adaptor_end<Iterator>::type _last,
        const Allocator&                               _allocator
    )
        : c(_first,
            _last,
            _allocator)
    {}

    /**
     * @brief Makes a queue of the elements of a range, with an allocator
     *        (C++23).
     *
     * @param[in] _range      the range.
     * @param[in] _allocator  the allocator.
     */
    template<typename Range,
             typename Allocator,
             typename = internal::adaptor_if_range<Range, Type>,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    queue(
        from_range_t,
        Range&&          _range,
        const Allocator& _allocator
    )
        : c(ranges::to<Container>(re_std::forward<Range>(_range),
                                  _allocator))
    {}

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
     * @brief Gives the element that has waited longest.
     *
     * @return the element.
     * @pre    The queue is not empty.
     */
    RE_STD_CONSTEXPR_CPP14
    reference
    front()
    {
        return c.front();
    }

    /**
     * @brief Gives the element that has waited longest, to read.
     *
     * @return the element.
     * @pre    The queue is not empty.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reference
    front() const
    {
        return c.front();
    }

    /**
     * @brief Gives the element that was put in last.
     *
     * @return the element.
     * @pre    The queue is not empty.
     */
    RE_STD_CONSTEXPR_CPP14
    reference
    back()
    {
        return c.back();
    }

    /**
     * @brief Gives the element that was put in last, to read.
     *
     * @return the element.
     * @pre    The queue is not empty.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reference
    back() const
    {
        return c.back();
    }

    // -------------------------------------------------------------------------
    // changing it
    // -------------------------------------------------------------------------

    /**
     * @brief Puts a copy of a value at the back.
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

        return;
    }

    /**
     * @brief Takes the element at the front away.
     *
     * @pre The queue is not empty.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    pop()
    {
        c.pop_front();

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Moves a value to the back.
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

        return;
    }

    /**
     * @brief Puts copies of the elements of a range at the back (C++23), in the
     *        range's order.
     *
     * @param[in] _range  the range; not of this queue.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP14
    internal::adaptor_if_range<Range, Type>
    push_range(
        Range&& _range
    )
    {
        internal::adaptor_append(c,
                                 re_std::forward<Range>(_range),
                                 internal::adaptor_appends<Container, Range>());

        return;
    }

    /**
     * @brief Makes an element at the back.
     *
     * @param[in] _args  what of.
     * @return what the container's emplace_back gives: re_std's gives the
     *         element, and std's does from C++17 on.
     */
    template<typename... Args,
             typename    Kept = Container>
    RE_STD_CONSTEXPR_CPP14
    auto
    emplace(
        Args&&... _args
    )
        -> decltype(re_std::declval<Kept&>().emplace_back(
               re_std::forward<Args>(_args)...))
    {
        return c.emplace_back(re_std::forward<Args>(_args)...);
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Exchanges two queues, by exchanging their containers.
     *
     * @param[in,out] _other  the other.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    swap(
        queue& _other
    ) RE_STD_NOEXCEPT_IF(internal::swap_exists<Container>::nothrow)
    {
        internal::swap_values(c,
                              _other.c);

        return;
    }

protected:
    // c
    //   the container; its first element is the front. The name is std's.
    Container c;
};


//==============================================================================
// 2.  ITS ALLOCATOR
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// uses_allocator<queue<Type, Container>, Allocator>
//   trait: whether a queue takes an allocator: whether its container does.
template<typename Type,
         typename Container,
         typename Allocator>
struct uses_allocator<queue<Type, Container>, Allocator>
    : uses_allocator<Container, Allocator>::type
{
};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 3.  WHAT A QUEUE IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Container,
         typename = internal::adaptor_if_no_allocator<Container> >
queue(
    Container
)
    -> queue<typename Container::value_type,
             Container>;

template<typename Container,
         typename Allocator,
         typename = internal::adaptor_if_no_allocator<Container>,
         typename = internal::adaptor_if_uses<Container, Allocator> >
queue(
    Container,
    Allocator
)
    -> queue<typename Container::value_type,
             Container>;

template<typename Iterator,
         typename Allocator =
             allocator<typename iterator_traits<Iterator>::value_type>,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_allocator<Allocator> >
queue(
    Iterator,
    Iterator,
    Allocator = Allocator()
)
    -> queue<typename iterator_traits<Iterator>::value_type,
             deque<typename iterator_traits<Iterator>::value_type,
                   Allocator> >;

template<typename Range,
         typename Value     = range_value_t<Range>,
         typename Allocator = allocator<Value>,
         typename           = internal::container_if_allocator<Allocator> >
queue(
    from_range_t,
    Range&&,
    Allocator = Allocator()
)
    -> queue<Value,
             deque<Value, Allocator> >;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_QUEUE_HPP
