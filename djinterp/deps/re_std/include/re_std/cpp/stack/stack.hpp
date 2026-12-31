/*******************************************************************************
* re_std [stack]                                                       stack.hpp
*
* A stack:
*   re_std::stack<Type, Container> gives back first what was put in last. It is
* a Container, a deque if nothing is said, of which only the end can be reached:
* push puts an element on top, top gives it and pop takes it away. It has every
* member that std's has, to C++26, and those of a later standard at every level
* that can have them: it takes two iterators from C++98 and a range from C++11,
* and from there emplace gives the element.
*
*   THE CONTAINER may be any that has back, push_back and pop_back: re_std's
* deque, vector and list, std's, or a program's own. For small elements a vector
* takes half the time that a deque does; in a deque they stay where they are. As
* in std it is the protected member c, for a class that is made of a stack.
*
*   AN EMPTY STACK has no top, and nothing to pop: as in std, neither may be
* asked of it.
*
*   IN A CONSTANT EXPRESSION all of it works where the container does: re_std's
* from C++20 on, and one that asks for no room from C++14 on.
*
*   WHERE THE LEVEL SHOWS. Below C++11 there is no move, no range, no emplace,
* and no allocator to give beside a container.
*
* HOW TO USE
* ----------
*   Include this header for re_std::stack, part of re_std's <stack>.
* ./stack_compare.hpp has the comparisons, ./stack_swap.hpp swap, and
* ./stack_format.hpp the formatter; the umbrella ./stack has all of it.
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
* path:      /include/re_std/cpp/stack/stack.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STACK
    -----
2.  ITS ALLOCATOR
    -------------
3.  WHAT A STACK IS DEDUCED FROM
    ----------------------------
*/

#ifndef RE_STD_STACK_HPP
#define RE_STD_STACK_HPP 1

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
// 1.  STACK
//==============================================================================

// stack
//   class: a Container that can be reached at its end alone.
template<typename Type,
         typename Container = deque<Type> >
class stack
{
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static_assert(is_same<Type, typename Container::value_type>::value,
                      "re_std::stack: its Container is one of its Type");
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
     * @brief Makes an empty stack.
     */
    RE_STD_CONSTEXPR_CPP14
    stack() RE_STD_NOEXCEPT_IF(
        is_nothrow_default_constructible<Container>::value)
        : c()
    {}

    /**
     * @brief Makes a stack of a copy of a container; its last element is the
     *        top.
     *
     * @param[in] _container  the container.
     */
    RE_STD_CONSTEXPR_CPP14 explicit
    stack(
        const Container& _container
    )
        : c(_container)
    {}

    /**
     * @brief Makes a stack of what is from one iterator to another (C++23); the
     *        last is the top.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP14
    stack(
        Iterator                                       _first,
        typename internal::adaptor_end<Iterator>::type _last
    )
        : c(_first,
            _last)
    {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a stack of a container, which it takes over.
     *
     * @param[in,out] _container  the container.
     */
    RE_STD_CONSTEXPR_CPP14 explicit
    stack(
        Container&& _container
    )
        : c(re_std::move(_container))
    {}

    /**
     * @brief Makes a stack of the elements of a range (C++23); the last is the
     *        top.
     *
     * @param[in] _range  the range.
     */
    template<typename Range,
             typename = internal::adaptor_if_range<Range, Type> >
    RE_STD_CONSTEXPR_CPP14
    stack(
        from_range_t,
        Range&& _range
    )
        : c(ranges::to<Container>(re_std::forward<Range>(_range)))
    {}

    // -------------------------------------------------------------------------
    // construction with an allocator, where the container takes it
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty stack with an allocator.
     *
     * @param[in] _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14 explicit
    stack(
        const Allocator& _allocator
    )
        : c(_allocator)
    {}

    /**
     * @brief Makes a stack of a copy of a container, with an allocator.
     *
     * @param[in] _container  the container.
     * @param[in] _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    stack(
        const Container& _container,
        const Allocator& _allocator
    )
        : c(_container,
            _allocator)
    {}

    /**
     * @brief Makes a stack of a container, which it takes over, with an
     *        allocator.
     *
     * @param[in,out] _container  the container.
     * @param[in]     _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    stack(
        Container&&      _container,
        const Allocator& _allocator
    )
        : c(re_std::move(_container),
            _allocator)
    {}

    /**
     * @brief Copies a stack, with an allocator.
     *
     * @param[in] _other      the stack.
     * @param[in] _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    stack(
        const stack&     _other,
        const Allocator& _allocator
    )
        : c(_other.c,
            _allocator)
    {}

    /**
     * @brief Takes the elements of a stack, with an allocator.
     *
     * @param[in,out] _other      the stack.
     * @param[in]     _allocator  the allocator.
     */
    template<typename Allocator,
             typename = internal::adaptor_if_uses<Container, Allocator> >
    RE_STD_CONSTEXPR_CPP14
    stack(
        stack&&          _other,
        const Allocator& _allocator
    )
        : c(re_std::move(_other.c),
            _allocator)
    {}

    /**
     * @brief Makes a stack of what is from one iterator to another, with an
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
    stack(
        Iterator                                       _first,
        typename internal::adaptor_end<Iterator>::type _last,
        const Allocator&                               _allocator
    )
        : c(_first,
            _last,
            _allocator)
    {}

    /**
     * @brief Makes a stack of the elements of a range, with an allocator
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
    stack(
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
     * @brief Gives the element on top.
     *
     * @return the element.
     * @pre    The stack is not empty.
     */
    RE_STD_CONSTEXPR_CPP14
    reference
    top()
    {
        return c.back();
    }

    /**
     * @brief Gives the element on top, to read.
     *
     * @return the element.
     * @pre    The stack is not empty.
     */
    RE_STD_CONSTEXPR_CPP14
    const_reference
    top() const
    {
        return c.back();
    }

    // -------------------------------------------------------------------------
    // changing it
    // -------------------------------------------------------------------------

    /**
     * @brief Puts a copy of a value on top.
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
     * @brief Takes the element on top away.
     *
     * @pre The stack is not empty.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    pop()
    {
        c.pop_back();

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Moves a value on top.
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
     * @brief Puts copies of the elements of a range on top (C++23); the last of
     *        them is the top.
     *
     * @param[in] _range  the range; not of this stack.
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
     * @brief Makes an element on top.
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
     * @brief Exchanges two stacks, by exchanging their containers.
     *
     * @param[in,out] _other  the other.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    swap(
        stack& _other
    ) RE_STD_NOEXCEPT_IF(internal::swap_exists<Container>::nothrow)
    {
        internal::swap_values(c,
                              _other.c);

        return;
    }

protected:
    // c
    //   the container; its last element is the top. The name is std's.
    Container c;
};


//==============================================================================
// 2.  ITS ALLOCATOR
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// uses_allocator<stack<Type, Container>, Allocator>
//   trait: whether a stack takes an allocator: whether its container does.
template<typename Type,
         typename Container,
         typename Allocator>
struct uses_allocator<stack<Type, Container>, Allocator>
    : uses_allocator<Container, Allocator>::type
{
};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 3.  WHAT A STACK IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Container,
         typename = internal::adaptor_if_no_allocator<Container> >
stack(
    Container
)
    -> stack<typename Container::value_type,
             Container>;

template<typename Container,
         typename Allocator,
         typename = internal::adaptor_if_no_allocator<Container>,
         typename = internal::adaptor_if_uses<Container, Allocator> >
stack(
    Container,
    Allocator
)
    -> stack<typename Container::value_type,
             Container>;

template<typename Iterator,
         typename Allocator =
             allocator<typename iterator_traits<Iterator>::value_type>,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_allocator<Allocator> >
stack(
    Iterator,
    Iterator,
    Allocator = Allocator()
)
    -> stack<typename iterator_traits<Iterator>::value_type,
             deque<typename iterator_traits<Iterator>::value_type,
                   Allocator> >;

template<typename Range,
         typename Value     = range_value_t<Range>,
         typename Allocator = allocator<Value>,
         typename           = internal::container_if_allocator<Allocator> >
stack(
    from_range_t,
    Range&&,
    Allocator = Allocator()
)
    -> stack<Value,
             deque<Value, Allocator> >;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_STACK_HPP
