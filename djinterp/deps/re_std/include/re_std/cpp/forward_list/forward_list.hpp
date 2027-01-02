/*******************************************************************************
* re_std [forward_list]                                         forward_list.hpp
*
* Elements in a row that stay where they are, and that know only the next one:
*   re_std::forward_list<Type, Allocator> keeps each element in a room of its
* own, joined to the one after it. It is a list that goes one way, for a pointer
* less an element; empty, it is as large as one pointer. It has every member
* that std's has, to C++26, and those of a later standard at every level that
* can have them: insert_range_after and the rest that take a range are there
* from C++11, and remove, remove_if and unique say how many went at every level.
*
*   WHAT IS DONE IS DONE AFTER AN ELEMENT, for it is there that the link is
* which changes: insert_after, erase_after, splice_after. before_begin() is the
* place before the first, for what is to come first or go first.
*
*   AN ELEMENT NEVER MOVES. An iterator, a pointer or a reference to one is good
* until that element is erased, also when it goes to another list by
* splice_after or merge, or when the list is sorted.
*
*   IT DOES NOT COUNT ITS ELEMENTS, and has no size(), as std's has none.
*
*   IF SOMETHING THROWS a member that adds elements, however many, leaves the
* list as it was: they are made aside, and joined to the list when all of them
* are there. If the order that sort or merge was given throws, every element is
* still in one of the lists.
*
*   A LIST MAY BE GIVEN ITS OWN ELEMENTS: list.push_front(list.front()) and
* list.remove(list.front()) are right.
*
*   SORT IS STABLE, joins the elements anew and moves none, and needs no room.
*
*   Type MAY BE INCOMPLETE where the list is named, as in a struct that has a
* forward_list of itself, until a member is used.
*
*   IN A CONSTANT EXPRESSION, from C++20, everything here works with re_std's
* allocator, and from C++26 on, where the compiler has constexpr placement new,
* with any. All elements must be given back before the expression ends, as std's
* must.
*
*   WHERE THE LEVEL SHOWS. std's begins at C++11, and re_std's at C++98; there
* it has no move, no list in braces, no range and no emplace.
*
* HOW TO USE
* ----------
*   Include this header for re_std::forward_list, part of re_std's
* <forward_list>. ./forward_list_compare.hpp has the comparisons,
* ./forward_list_erase.hpp erase and erase_if, and ./forward_list_swap.hpp swap;
* the umbrella ./forward_list has all of it.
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
* path:      /include/re_std/cpp/forward_list/forward_list.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FORWARD_LIST
    ------------
2.  WHAT A FORWARD_LIST IS DEDUCED FROM
    -----------------------------------
*/

#ifndef RE_STD_FORWARD_LIST_HPP
#define RE_STD_FORWARD_LIST_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "./forward_list_internal.hpp"       // forward_list_links, _chain ...
#include "../functional/equal_to.hpp"        // equal_to
#include "../functional/less.hpp"            // less
#include "../iterator/iterator_traits.hpp"   // iterator_traits
#include "../memory/addressof.hpp"           // addressof
#include "../memory/allocator.hpp"           // allocator
#include "../memory/container_memory.hpp"    // container_memory, _head
#include "../memory/container_nodes.hpp"     // container_nodes
#include "../type_traits/type_identity.hpp"  // type_identity

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../iterator/move_iterator.hpp"  // move_iterator
    #include "../ranges/from_range.hpp"       // from_range_t
    #include "../ranges/range_value_t.hpp"    // range_value_t
    #include "../ranges/ranges_access.hpp"    // begin, end
    #include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
    #include "../type_traits/is_same.hpp"     // is_same
    #include "../type_traits/remove_cv.hpp"   // remove_cv
    #include "../utility/forward.hpp"         // forward
    #include "../utility/move.hpp"            // move
    // std
    #include <initializer_list>  // initializer_list
#endif

// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  FORWARD_LIST
//==============================================================================

// forward_list
//   class: elements of a Type in a row, each in a room of its own that the list
// owns, and joined to the next. Allocator gives the rooms.
template<typename Type,
         typename Allocator = allocator<Type> >
class forward_list
{
    typedef internal::container_memory<Allocator>         memory;
    typedef internal::forward_list_chain<Type, Allocator> chain;
    typedef internal::container_nodes<Type,
                                      Allocator,
                                      internal::forward_list_links>
        nodes;
    typedef typename nodes::links                         links;
    typedef typename nodes::link                          link;
    typedef typename nodes::node_allocator                node_allocator;
    typedef typename nodes::void_pointer                  void_pointer;

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static_assert(is_same<typename remove_cv<Type>::type, Type>::value,
                      "re_std::forward_list: its elements are not const or "
                      "volatile");
        static_assert(is_same<typename memory::traits::value_type,
                              Type>::value,
                      "re_std::forward_list: its allocator is one of its Type");
    #endif

public:
    // -------------------------------------------------------------------------
    // member types
    // -------------------------------------------------------------------------

    // value_type
    //   type: Type, the element.
    typedef Type value_type;

    // allocator_type
    //   type: Allocator.
    typedef Allocator allocator_type;

    // size_type
    //   type: the allocator's count of elements.
    typedef typename internal::container_size<Allocator>::type size_type;

    // difference_type
    //   type: the places from one element to another.
    typedef typename memory::difference_type difference_type;

    // reference
    //   type: Type&.
    typedef Type& reference;

    // const_reference
    //   type: const Type&.
    typedef const Type& const_reference;

    // pointer
    //   type: what the allocator gives.
    typedef typename memory::pointer pointer;

    // const_pointer
    //   type: the same, to const.
    typedef typename memory::const_pointer const_pointer;

    // iterator
    //   type: an iterator that writes.
    typedef internal::forward_list_iterator<Type,
                                            void_pointer,
                                            difference_type>
        iterator;

    // const_iterator
    //   type: an iterator that reads.
    typedef internal::forward_list_iterator<const Type,
                                            void_pointer,
                                            difference_type>
        const_iterator;

    // -------------------------------------------------------------------------
    // construction
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty list.
     */
    RE_STD_CONSTEXPR_CPP20
    forward_list() RE_STD_NOEXCEPT_IF(
        is_nothrow_default_constructible<Allocator>::value)
        : m_head()
    {}

    /**
     * @brief Makes an empty list with an allocator.
     *
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    forward_list(
        const Allocator& _allocator
    ) RE_STD_NOEXCEPT
        : m_head(node_allocator(_allocator))
    {}

    /**
     * @brief Makes a list of elements that are made of nothing: zeros, empty
     *        strings.
     *
     * @param[in] _count      how many.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    forward_list(
        size_type        _count,
        const Allocator& _allocator = Allocator()
    )
        : m_head(node_allocator(_allocator))
    {
        m_add_blanks(m_before(),
                     _count);
    }

    /**
     * @brief Makes a list of copies of one value.
     *
     * @param[in] _count      how many.
     * @param[in] _value      the value.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    forward_list(
        size_type        _count,
        const Type&      _value,
        const Allocator& _allocator = Allocator()
    )
        : m_head(node_allocator(_allocator))
    {
        m_add_copies(m_before(),
                     _count,
                     _value);
    }

    /**
     * @brief Copies what is from one iterator to another.
     *
     * @param[in] _first      the first.
     * @param[in] _last       the end.
     * @param[in] _allocator  the allocator.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    forward_list(
        Iterator         _first,
        Iterator         _last,
        const Allocator& _allocator = Allocator(),
        typename internal::container_if_iterator<Iterator>::type           = 0
    )
        : m_head(node_allocator(_allocator))
    {
        m_add_run(m_before(),
                  _first,
                  _last);
    }

    /**
     * @brief Copies a list.
     *
     * @param[in] _other  the list.
     */
    RE_STD_CONSTEXPR_CPP20
    forward_list(
        const forward_list& _other
    )
        : m_head(internal::container_memory<node_allocator>::for_copy(
              _other.m_head.memory()))
    {
        m_add_run(m_before(),
                  _other.begin(),
                  _other.end());
    }

    /**
     * @brief Copies a list, with an allocator of its own.
     *
     * @param[in] _other      the list.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    forward_list(
        const forward_list&                            _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : m_head(node_allocator(_allocator))
    {
        m_add_run(m_before(),
                  _other.begin(),
                  _other.end());
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the elements of a list, which is then empty.
     *
     * @param[in,out] _other  the list.
     */
    RE_STD_CONSTEXPR_CPP20
    forward_list(
        forward_list&& _other
    ) RE_STD_NOEXCEPT
        : m_head(re_std::move(_other.m_head))
    {
        _other.m_head.away.after = link();
    }

    /**
     * @brief Takes the elements of a list; where the allocators differ each is
     *        moved.
     *
     * @param[in,out] _other      the list.
     * @param[in]     _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    forward_list(
        forward_list&&                                 _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : m_head(node_allocator(_allocator))
    {
        if ( (memory::always_equal) ||
             (m_head.memory() == _other.m_head.memory()) )
        {
            m_take_over(_other);
        }
        else
        {
            m_add_run(m_before(),
                      move_iterator<iterator>(_other.begin()),
                      move_iterator<iterator>(_other.end()));
        }
    }

    /**
     * @brief Copies the elements of a list in braces.
     *
     * @param[in] _list       the elements.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    forward_list(
        std::initializer_list<Type> _list,
        const Allocator&            _allocator = Allocator()
    )
        : m_head(node_allocator(_allocator))
    {
        m_add_run(m_before(),
                  _list.begin(),
                  _list.end());
    }

    /**
     * @brief Copies the elements of a range (C++23).
     *
     * @param[in] _range      the range.
     * @param[in] _allocator  the allocator.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    forward_list(
        from_range_t,
        Range&&          _range,
        const Allocator& _allocator = Allocator(),
        typename internal::container_if_range<Range, Type>::type           = 0
    )
        : m_head(node_allocator(_allocator))
    {
        m_add_run(m_before(),
                  ranges::begin(_range),
                  ranges::end(_range));
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Destroys the elements, and gives back their rooms.
     */
    RE_STD_CONSTEXPR_CPP20
    ~forward_list()
    {
        nodes::unmake_all(m_head.memory(),
                          m_head.away.after,
                          link());
    }

    // -------------------------------------------------------------------------
    // assignment
    // -------------------------------------------------------------------------

    /**
     * @brief Copies a list.
     *
     * @param[in] _other  the list.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    forward_list&
    operator=(
        const forward_list& _other
    )
    {
        if (this == re_std::addressof(_other))
        {
            return *this;
        }

        if ( (memory::follows_copy)   &&
             (!memory::always_equal)  &&
             (!(m_head.memory() == _other.m_head.memory())) )
        {
            // the other allocator is asked first, as it may refuse; what this
            // one gave, that one could not take back
            forward_list copy(_other,
                              Allocator(_other.m_head.memory()));

            clear();
            internal::container_follow<memory::follows_copy>::copy(
                m_head.memory(),
                _other.m_head.memory());
            m_take_over(copy);

            return *this;
        }

        internal::container_follow<memory::follows_copy>::copy(
            m_head.memory(),
            _other.m_head.memory());
        m_assign_run(_other.begin(),
                     _other.end());

        return *this;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the elements of a list; where the allocators differ and this
     *        one stays, each is moved.
     *
     * @param[in,out] _other  the list.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    forward_list&
    operator=(
        forward_list&& _other
    ) RE_STD_NOEXCEPT_IF(
        (memory::follows_move) ||
        (memory::always_equal))
    {
        if (this == re_std::addressof(_other))
        {
            return *this;
        }

        if ( (memory::follows_move)  ||
             (memory::always_equal)  ||
             (m_head.memory() == _other.m_head.memory()) )
        {
            clear();
            internal::container_follow<memory::follows_move>::copy(
                m_head.memory(),
                _other.m_head.memory());
            m_take_over(_other);
        }
        else
        {
            m_assign_run(move_iterator<iterator>(_other.begin()),
                         move_iterator<iterator>(_other.end()));
        }

        return *this;
    }

    /**
     * @brief Copies the elements of a list in braces.
     *
     * @param[in] _list  the elements.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    forward_list&
    operator=(
        std::initializer_list<Type> _list
    )
    {
        m_assign_run(_list.begin(),
                     _list.end());

        return *this;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes the list copies of one value.
     *
     * @param[in] _count  how many.
     * @param[in] _value  the value; it may be one of the elements.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    assign(
        size_type   _count,
        const Type& _value
    )
    {
        size_type left = _count;
        link      at   = m_before();

        for (; ( (left != 0) && (at->after != link()) ); --left)
        {
            at                  = at->after;
            nodes::value_at(at) = _value;
        }

        if (left != 0)
        {
            m_add_copies(at,
                         left,
                         _value);
        }
        else
        {
            m_drop(at,
                   link());
        }

        return;
    }

    /**
     * @brief Makes the list a copy of what is from one iterator to another.
     *
     * @param[in] _first  the first; not of this list.
     * @param[in] _last   the end.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_iterator<Iterator, void>::type
    assign(
        Iterator _first,
        Iterator _last
    )
    {
        m_assign_run(_first,
                     _last);

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes the list a copy of a list in braces.
     *
     * @param[in] _list  the elements.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    assign(
        std::initializer_list<Type> _list
    )
    {
        m_assign_run(_list.begin(),
                     _list.end());

        return;
    }

    /**
     * @brief Makes the list a copy of a range (C++23).
     *
     * @param[in] _range  the range; not of this list.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, Type, void>::type
    assign_range(
        Range&& _range
    )
    {
        m_assign_run(ranges::begin(_range),
                     ranges::end(_range));

        return;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Gives the allocator.
     *
     * @return a copy of it.
     */
    RE_STD_CONSTEXPR_CPP20
    Allocator
    get_allocator() const RE_STD_NOEXCEPT
    {
        return Allocator(m_head.memory());
    }

    // -------------------------------------------------------------------------
    // iterators
    // -------------------------------------------------------------------------

    /**
     * @brief Gives an iterator to the place before the first element, after
     *        which something can be put or taken away. There is no element.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    before_begin() RE_STD_NOEXCEPT
    {
        return iterator(m_before());
    }

    /**
     * @brief Gives an iterator to the place before the first element.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_iterator
    before_begin() const RE_STD_NOEXCEPT
    {
        return const_iterator(m_before());
    }

    /**
     * @brief Gives an iterator to the first element.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    begin() RE_STD_NOEXCEPT
    {
        return iterator(m_head.away.after);
    }

    /**
     * @brief Gives an iterator to the first element.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_iterator
    begin() const RE_STD_NOEXCEPT
    {
        return const_iterator(m_head.away.after);
    }

    /**
     * @brief Gives an iterator to the end.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    end() RE_STD_NOEXCEPT
    {
        return iterator();
    }

    /**
     * @brief Gives an iterator to the end.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_iterator
    end() const RE_STD_NOEXCEPT
    {
        return const_iterator();
    }

    /**
     * @brief Gives an iterator that reads, to the place before the first
     *        element.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_iterator
    cbefore_begin() const RE_STD_NOEXCEPT
    {
        return before_begin();
    }

    /**
     * @brief Gives an iterator that reads, to the first element.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_iterator
    cbegin() const RE_STD_NOEXCEPT
    {
        return begin();
    }

    /**
     * @brief Gives an iterator that reads, to the end.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_iterator
    cend() const RE_STD_NOEXCEPT
    {
        return end();
    }

    // -------------------------------------------------------------------------
    // size
    // -------------------------------------------------------------------------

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
        return (m_head.away.after == link());
    }

    /**
     * @brief Finds how many elements there can be.
     *
     * @return the count.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    max_size() const RE_STD_NOEXCEPT
    {
        const size_type most  = static_cast<size_type>(
            internal::container_memory<node_allocator>::most(m_head.memory()));
        const size_type apart = static_cast<size_type>(-1) / 2;

        // the places from the first to the end are a difference_type
        return (most < apart) ? most : apart;
    }

    /**
     * @brief Takes elements away at the end, or adds some that are made of
     *        nothing, until there are as many as asked for.
     *
     * @param[in] _count  how many there are to be.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    resize(
        size_type _count
    )
    {
        size_type  left = _count;
        const link at   = m_place(left);

        if (left != 0)
        {
            m_add_blanks(at,
                         left);
        }
        else
        {
            m_drop(at,
                   link());
        }

        return;
    }

    /**
     * @brief Takes elements away at the end, or adds copies of a value, until
     *        there are as many as asked for.
     *
     * @param[in] _count  how many there are to be.
     * @param[in] _value  the value; it may be one of the elements.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    resize(
        size_type   _count,
        const Type& _value
    )
    {
        size_type  left = _count;
        const link at   = m_place(left);

        if (left != 0)
        {
            m_add_copies(at,
                         left,
                         _value);
        }
        else
        {
            m_drop(at,
                   link());
        }

        return;
    }

    // -------------------------------------------------------------------------
    // access
    // -------------------------------------------------------------------------

    /**
     * @brief Gives the first element.
     *
     * @return the element.
     * @pre    There is one.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    front() RE_STD_NOEXCEPT
    {
        return nodes::value_at(m_head.away.after);
    }

    /**
     * @brief Gives the first element.
     *
     * @return the element.
     * @pre    There is one.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    front() const RE_STD_NOEXCEPT
    {
        return nodes::value_at(m_head.away.after);
    }

    // -------------------------------------------------------------------------
    // elements that come
    // -------------------------------------------------------------------------

    /**
     * @brief Puts a copy of an element before the first.
     *
     * @param[in] _value  the element; it may be one of the list's.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    push_front(
        const Type& _value
    )
    {
        m_add(m_before(),
              nodes::make(m_head.memory(),
                          _value));

        return;
    }

    /**
     * @brief Puts a copy of an element after another.
     *
     * @param[in] _at     where: the other, or the place before the first.
     * @param[in] _value  the element; it may be one of the list's.
     * @return an iterator to it.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert_after(
        const_iterator _at,
        const Type&    _value
    )
    {
        return iterator(m_add(_at.base(),
                              nodes::make(m_head.memory(),
                                          _value)));
    }

    /**
     * @brief Puts copies of a value after an element.
     *
     * @param[in] _at     where: the element, or the place before the first.
     * @param[in] _count  how many.
     * @param[in] _value  the value; it may be one of the elements.
     * @return an iterator to the last of them, or _at if there are none.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert_after(
        const_iterator _at,
        size_type      _count,
        const Type&    _value
    )
    {
        return iterator(m_add_copies(_at.base(),
                                     _count,
                                     _value));
    }

    /**
     * @brief Puts copies of what is from one iterator to another after an
     *        element.
     *
     * @param[in] _at     where: the element, or the place before the first.
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     * @return an iterator to the last of them, or _at if there are none.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_iterator<Iterator, iterator>::type
    insert_after(
        const_iterator _at,
        Iterator       _first,
        Iterator       _last
    )
    {
        return iterator(m_add_run(_at.base(),
                                  _first,
                                  _last));
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Moves an element to the place before the first.
     *
     * @param[in,out] _value  the element.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    push_front(
        Type&& _value
    )
    {
        emplace_front(re_std::move(_value));

        return;
    }

    /**
     * @brief Moves an element to the place after another.
     *
     * @param[in]     _at     where: the other, or the place before the first.
     * @param[in,out] _value  the element.
     * @return an iterator to it.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert_after(
        const_iterator _at,
        Type&&         _value
    )
    {
        return emplace_after(_at,
                             re_std::move(_value));
    }

    /**
     * @brief Puts copies of the elements of a list in braces after an element.
     *
     * @param[in] _at    where: the element, or the place before the first.
     * @param[in] _list  the elements.
     * @return an iterator to the last of them, or _at if there are none.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert_after(
        const_iterator              _at,
        std::initializer_list<Type> _list
    )
    {
        return iterator(m_add_run(_at.base(),
                                  _list.begin(),
                                  _list.end()));
    }

    /**
     * @brief Makes an element before the first.
     *
     * @param[in] _args  what of.
     * @return the element.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    reference
    emplace_front(
        Args&&... _args
    )
    {
        return nodes::value_at(
            m_add(m_before(),
                  nodes::make(m_head.memory(),
                              re_std::forward<Args>(_args)...)));
    }

    /**
     * @brief Makes an element after another.
     *
     * @param[in] _at    where: the other, or the place before the first.
     * @param[in] _args  what of; it may be one of the list's.
     * @return an iterator to it.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    iterator
    emplace_after(
        const_iterator _at,
        Args&&...      _args
    )
    {
        return iterator(m_add(_at.base(),
                              nodes::make(m_head.memory(),
                                          re_std::forward<Args>(_args)...)));
    }

    /**
     * @brief Puts copies of the elements of a range before the first (C++23).
     *
     * @param[in] _range  the range; they keep its order.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, Type, void>::type
    prepend_range(
        Range&& _range
    )
    {
        m_add_run(m_before(),
                  ranges::begin(_range),
                  ranges::end(_range));

        return;
    }

    /**
     * @brief Puts copies of the elements of a range after an element (C++23).
     *
     * @param[in] _at     where: the element, or the place before the first.
     * @param[in] _range  the range.
     * @return an iterator to the last of them, or _at if there are none.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, Type, iterator>::type
    insert_range_after(
        const_iterator _at,
        Range&&        _range
    )
    {
        return iterator(m_add_run(_at.base(),
                                  ranges::begin(_range),
                                  ranges::end(_range)));
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // -------------------------------------------------------------------------
    // elements that go
    // -------------------------------------------------------------------------

    /**
     * @brief Takes the first element away.
     *
     * @pre    There is one.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    pop_front() RE_STD_NOEXCEPT
    {
        m_drop(m_before());

        return;
    }

    /**
     * @brief Takes the element after another away.
     *
     * @param[in] _at  the other, or the place before the first.
     * @return an iterator to the one that is after it now, or the end.
     * @pre    There is one after it.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    erase_after(
        const_iterator _at
    ) RE_STD_NOEXCEPT
    {
        return iterator(m_drop(_at.base()));
    }

    /**
     * @brief Takes the elements between two away.
     *
     * @param[in] _first  the one before the first of them, which stays; or the
     *                    place before the first.
     * @param[in] _last   the one after the last of them, or the end. Where it
     *                    is _first there are none.
     * @return an iterator to that one.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    erase_after(
        const_iterator _first,
        const_iterator _last
    ) RE_STD_NOEXCEPT
    {
        if (_first != _last)
        {
            m_drop(_first.base(),
                   _last.base());
        }

        return iterator(_last.base());
    }

    /**
     * @brief Takes all elements away.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    clear() RE_STD_NOEXCEPT
    {
        m_drop(m_before(),
               link());

        return;
    }

    /**
     * @brief Swaps two lists, by exchanging what they hold.
     *
     * @warning Where the allocators do not go with the elements they have to be
     *          equal, as std's have to.
     *
     * @param[in,out] _other  the other.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        forward_list& _other
    ) RE_STD_NOEXCEPT_IF(memory::always_equal)
    {
        const link mine = m_head.away.after;

        m_head.away.after        = _other.m_head.away.after;
        _other.m_head.away.after = mine;
        internal::container_follow<memory::follows_swap>::swap(
            m_head.memory(),
            _other.m_head.memory());

        return;
    }

    // -------------------------------------------------------------------------
    // elements that change places
    // -------------------------------------------------------------------------

    /**
     * @brief Takes all elements of another list over, after an element. It
     *        takes a step for each of them, but none if there is nothing behind
     *        the element.
     *
     * @param[in]     _at     where: the element, or the place before the first.
     * @param[in,out] _other  the other list; its allocator equals this one's.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    splice_after(
        const_iterator _at,
        forward_list&  _other
    ) RE_STD_NOEXCEPT
    {
        const link at     = _at.base();
        const link behind = at->after;

        if ( (_other.empty()) ||
             (this == re_std::addressof(_other)) )
        {
            return;
        }

        at->after = _other.m_head.away.after;

        if (behind != link())
        {
            link last = at->after;

            while (last->after != link())
            {
                last = last->after;
            }

            last->after = behind;
        }

        _other.m_head.away.after = link();

        return;
    }

    /**
     * @brief Takes an element of a list over, after another.
     *
     * @param[in]     _at      where: the other element, or the place before the
     *                         first.
     * @param[in,out] _other   the list it is in, which may be this one, and
     *                         whose allocator equals this one's.
     * @param[in]     _before  the one before the element.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    splice_after(
        const_iterator _at,
        forward_list&  _other,
        const_iterator _before
    ) RE_STD_NOEXCEPT
    {
        const link which = _before.base()->after;

        (void)_other;

        // it may be the other element itself
        if (_at.base() != which)
        {
            internal::forward_list_move(_at.base(),
                                        _before.base(),
                                        which);
        }

        return;
    }

    /**
     * @brief Takes the elements of a list between two over, after an element.
     *
     * @param[in]     _at      where: the element, or the place before the
     *                         first; none of those that are taken.
     * @param[in,out] _other   the list they are in, which may be this one, and
     *                         whose allocator equals this one's.
     * @param[in]     _before  the one before the first of them.
     * @param[in]     _last    the one after the last of them, or the end. Where
     *                         it is _before there are none.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    splice_after(
        const_iterator _at,
        forward_list&  _other,
        const_iterator _before,
        const_iterator _last
    ) RE_STD_NOEXCEPT
    {
        link last = _before.base();

        (void)_other;

        while ( (_before != _last) &&
                (last->after != _last.base()) )
        {
            last = last->after;
        }

        // there may be none between the two
        if (last != _before.base())
        {
            internal::forward_list_move(_at.base(),
                                        _before.base(),
                                        last);
        }

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes all elements of another list over, after an element.
     *
     * @param[in]     _at     where: the element, or the place before the first.
     * @param[in,out] _other  the other list; its allocator equals this one's.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    splice_after(
        const_iterator _at,
        forward_list&& _other
    ) RE_STD_NOEXCEPT
    {
        splice_after(_at,
                     _other);

        return;
    }

    /**
     * @brief Takes an element of a list over, after another.
     *
     * @param[in]     _at      where: the other element, or the place before the
     *                         first.
     * @param[in,out] _other   the list it is in; its allocator equals this
     *                         one's.
     * @param[in]     _before  the one before the element.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    splice_after(
        const_iterator _at,
        forward_list&& _other,
        const_iterator _before
    ) RE_STD_NOEXCEPT
    {
        splice_after(_at,
                     _other,
                     _before);

        return;
    }

    /**
     * @brief Takes the elements of a list between two over, after an element.
     *
     * @param[in]     _at      where: the element, or the place before the
     *                         first; none of those that are taken.
     * @param[in,out] _other   the list they are in; its allocator equals this
     *                         one's.
     * @param[in]     _before  the one before the first of them.
     * @param[in]     _last    the one after the last of them, or the end.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    splice_after(
        const_iterator _at,
        forward_list&& _other,
        const_iterator _before,
        const_iterator _last
    ) RE_STD_NOEXCEPT
    {
        splice_after(_at,
                     _other,
                     _before,
                     _last);

        return;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes every element equal to a value away.
     *
     * @param[in] _value  the value; it may be one of the elements.
     * @return how many went.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    remove(
        const Type& _value
    )
    {
        return remove_if(internal::element_is<Type>(_value));
    }

    /**
     * @brief Takes every element that a test is true of away.
     *
     * @param[in] _predicate  the test: true for an element that goes.
     * @return how many went.
     */
    template<typename Predicate>
    RE_STD_CONSTEXPR_CPP20
    size_type
    remove_if(
        Predicate _predicate
    )
    {
        // they stay till the end, for the test may refer to one of them
        chain gone(m_head.memory());

        for (link at = m_before(); at->after != link();)
        {
            if (_predicate(nodes::value_at(at->after)))
            {
                m_give_up(gone,
                          at);
            }
            else
            {
                at = at->after;
            }
        }

        return static_cast<size_type>(gone.count());
    }

    /**
     * @brief Takes every element away that equals the one before it.
     *
     * @return how many went.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    unique()
    {
        return unique(equal_to<Type>());
    }

    /**
     * @brief Takes every element away of which a test is true, together with
     *        the last one before it that stays.
     *
     * @param[in] _same  the test: true for two that are the same.
     * @return how many went.
     */
    template<typename Predicate>
    RE_STD_CONSTEXPR_CPP20
    size_type
    unique(
        Predicate _same
    )
    {
        chain gone(m_head.memory());

        for (link at = m_head.away.after; ( (at != link()) &&
                                            (at->after != link()) );)
        {
            if (_same(nodes::value_at(at->after),
                      nodes::value_at(at)))
            {
                m_give_up(gone,
                          at);
            }
            else
            {
                at = at->after;
            }
        }

        return static_cast<size_type>(gone.count());
    }

    /**
     * @brief Takes the elements of another list over, each to its place: both
     *        lists are in order, and so is the outcome. Of equal ones this
     *        list's come first.
     *
     * @param[in,out] _other  the other list; its allocator equals this one's.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    merge(
        forward_list& _other
    )
    {
        merge(_other,
              less<Type>());

        return;
    }

    /**
     * @brief Takes the elements of another list over, each to its place: both
     *        lists are in an order, and so is the outcome. Of equal ones this
     *        list's come first.
     *
     * @param[in,out] _other  the other list; its allocator equals this one's.
     * @param[in]     _less   the order: true where its first comes before its
     *                        second.
     */
    template<typename Compare>
    RE_STD_CONSTEXPR_CPP20
    void
    merge(
        forward_list& _other,
        Compare       _less
    )
    {
        if (this == re_std::addressof(_other))
        {
            return;
        }

        const link theirs = _other.m_before();
        link       at     = m_before();

        while ( (at->after != link()) &&
                (theirs->after != link()) )
        {
            if (_less(nodes::value_at(theirs->after),
                      nodes::value_at(at->after)))
            {
                // as many as go before that one go at once
                link last = theirs->after;

                while ( (last->after != link()) &&
                        (_less(nodes::value_at(last->after),
                               nodes::value_at(at->after))) )
                {
                    last = last->after;
                }

                internal::forward_list_move(at,
                                            theirs,
                                            last);
                at = last;
            }

            at = at->after;
        }

        splice_after(const_iterator(at),
                     _other);

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the elements of another list over, each to its place: both
     *        lists are in order, and so is the outcome.
     *
     * @param[in,out] _other  the other list; its allocator equals this one's.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    merge(
        forward_list&& _other
    )
    {
        merge(_other);

        return;
    }

    /**
     * @brief Takes the elements of another list over, each to its place: both
     *        lists are in an order, and so is the outcome.
     *
     * @param[in,out] _other  the other list; its allocator equals this one's.
     * @param[in]     _less   the order: true where its first comes before its
     *                        second.
     */
    template<typename Compare>
    RE_STD_CONSTEXPR_CPP20
    void
    merge(
        forward_list&& _other,
        Compare        _less
    )
    {
        merge(_other,
              re_std::move(_less));

        return;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Sorts the elements; equal ones keep their order.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    sort()
    {
        sort(less<Type>());

        return;
    }

    /**
     * @brief Sorts the elements by an order; equal ones keep theirs.
     *
     * @param[in] _less  the order: true where its first comes before its
     *                   second.
     */
    template<typename Compare>
    RE_STD_CONSTEXPR_CPP20
    void
    sort(
        Compare _less
    )
    {
        if (empty())
        {
            return;
        }

        // what is in order already, and as many again: they are not counted
        // first, which would take a step for each
        link last = m_head.away.after;

        for (std::size_t count = 1; last->after != link(); count *= 2)
        {
            const link end = m_sort(last,
                                    count,
                                    _less);

            last = m_sort_merge(m_before(),
                                last,
                                end,
                                count * 2,
                                _less);
        }

        return;
    }

    /**
     * @brief Turns the order of the elements round.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    reverse() RE_STD_NOEXCEPT
    {
        link done = link();

        for (link at = m_head.away.after; at != link();)
        {
            const link next = at->after;

            at->after = done;
            done      = at;
            at        = next;
        }

        m_head.away.after = done;

        return;
    }

private:
    // m_head
    //   the allocator, for nodes; and the link to the first element.
    internal::container_head<node_allocator, links> m_head;

    /**
     * @brief Gives the link to the place before the first element.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    link
    m_before() const RE_STD_NOEXCEPT
    {
        // links are not const to an iterator, whether it writes or not
        return nodes::link_to(
            const_cast<links*>(re_std::addressof(m_head.away)));
    }

    /**
     * @brief Finds the last of a number of elements.
     *
     * @param[in,out] _count  the number; then how many there are fewer.
     * @return the link to it, or to the last there is, or to the place before
     *         the first.
     */
    RE_STD_CONSTEXPR_CPP20
    link
    m_place(
        size_type& _count
    ) const RE_STD_NOEXCEPT
    {
        link at = m_before();

        for (; ( (_count != 0) && (at->after != link()) ); --_count)
        {
            at = at->after;
        }

        return at;
    }

    /**
     * @brief Takes the elements of another list over, whatever was in this one.
     *
     * @param[in,out] _other  the other, which is then empty.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_take_over(
        forward_list& _other
    ) RE_STD_NOEXCEPT
    {
        m_head.away.after        = _other.m_head.away.after;
        _other.m_head.away.after = link();

        return;
    }

    /**
     * @brief Puts a new element into the list.
     *
     * @param[in] _at   what it is to come after.
     * @param[in] _new  the link to it.
     * @return the link to it.
     */
    RE_STD_CONSTEXPR_CPP20
    link
    m_add(
        link _at,
        link _new
    ) RE_STD_NOEXCEPT
    {
        _new->after = _at->after;
        _at->after  = _new;

        return _new;
    }

    /**
     * @brief Makes copies of a value.
     *
     * @param[in] _at     what they are to come after.
     * @param[in] _count  how many.
     * @param[in] _value  the value; it may be one of the elements.
     * @return the link to the last of them, or _at if there are none.
     */
    RE_STD_CONSTEXPR_CPP20
    link
    m_add_copies(
        link        _at,
        size_type   _count,
        const Type& _value
    )
    {
        chain fresh(m_head.memory());

        for (size_type i = 0; i != _count; ++i)
        {
            fresh.add(_value);
        }

        return fresh.give(_at);
    }

    /**
     * @brief Makes elements of nothing.
     *
     * @param[in] _at     what they are to come after.
     * @param[in] _count  how many.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_add_blanks(
        link      _at,
        size_type _count
    )
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            chain fresh(m_head.memory());

            for (size_type i = 0; i != _count; ++i)
            {
                fresh.add();
            }

            fresh.give(_at);
        #else
            m_add_copies(_at,
                         _count,
                         Type());
        #endif

        return;
    }

    /**
     * @brief Makes elements of what is from an iterator to an end.
     *
     * @param[in] _at     what they are to come after.
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     * @return the link to the last of them, or _at if there are none.
     */
    template<typename Iterator,
             typename Sentinel>
    RE_STD_CONSTEXPR_CPP20
    link
    m_add_run(
        link     _at,
        Iterator _first,
        Sentinel _last
    )
    {
        chain fresh(m_head.memory());

        for (; _first != _last; ++_first)
        {
            fresh.add(*_first);
        }

        return fresh.give(_at);
    }

    /**
     * @brief Gives the elements the values of what is from an iterator to an
     *        end, and makes more of them or takes some away.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     */
    template<typename Iterator,
             typename Sentinel>
    RE_STD_CONSTEXPR_CPP20
    void
    m_assign_run(
        Iterator _first,
        Sentinel _last
    )
    {
        link at = m_before();

        for (; ( (at->after != link()) && (_first != _last) ); ++_first)
        {
            at                  = at->after;
            nodes::value_at(at) = *_first;
        }

        if (at->after != link())
        {
            m_drop(at,
                   link());
        }
        else
        {
            #if RE_STD_LANG_IS_CPP11_OR_HIGHER
                m_add_run(at,
                          re_std::move(_first),
                          re_std::move(_last));
            #else
                m_add_run(at,
                          _first,
                          _last);
            #endif
        }

        return;
    }

    /**
     * @brief Takes the element after another away.
     *
     * @param[in] _at  the link to the other.
     * @return the link to the one that is after it now, or null.
     */
    RE_STD_CONSTEXPR_CPP20
    link
    m_drop(
        link _at
    ) RE_STD_NOEXCEPT
    {
        const link gone = _at->after;

        _at->after = gone->after;
        nodes::unmake(m_head.memory(),
                      gone);

        return _at->after;
    }

    /**
     * @brief Takes the elements between two away.
     *
     * @param[in] _at    the link to the one before them.
     * @param[in] _last  the link to the one after them, or null.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_drop(
        link _at,
        link _last
    ) RE_STD_NOEXCEPT
    {
        const link first = _at->after;

        _at->after = _last;
        nodes::unmake_all(m_head.memory(),
                          first,
                          _last);

        return;
    }

    /**
     * @brief Hands the element after another over to a chain.
     *
     * @param[in,out] _to  the chain.
     * @param[in]     _at  the link to the other.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_give_up(
        chain& _to,
        link   _at
    ) RE_STD_NOEXCEPT
    {
        const link gone = _at->after;

        _at->after = gone->after;
        _to.take(gone);

        return;
    }

    /**
     * @brief Sorts elements that follow each other. They stay in the list all
     *        the while, so that none is lost if the order throws.
     *
     * @param[in]     _before  the link to the one before the first of them,
     *                         which there is.
     * @param[in]     _count   how many they are at most: a power of two. There
     *                         may be fewer up to the end.
     * @param[in,out] _less    the order.
     * @return the link to the last of them.
     */
    template<typename Compare>
    RE_STD_CONSTEXPR_CPP20
    link
    m_sort(
        link        _before,
        std::size_t _count,
        Compare&    _less
    )
    {
        const link first = _before->after;

        if ( (_count == 1) ||
             (first->after == link()) )
        {
            return first;
        }

        if (_count == 2)
        {
            const link second = first->after;

            if (!_less(nodes::value_at(second),
                       nodes::value_at(first)))
            {
                return second;
            }

            internal::forward_list_move(_before,
                                        first,
                                        second);

            return first;
        }

        // each half is sorted, and then the second goes between the first
        const link middle = m_sort(_before,
                                   _count / 2,
                                   _less);

        if (middle->after == link())
        {
            return middle;
        }

        const link last = m_sort(middle,
                                 _count / 2,
                                 _less);

        return m_sort_merge(_before,
                            middle,
                            last,
                            _count,
                            _less);
    }

    /**
     * @brief Merges two runs of sorted elements that follow each other.
     *
     * @param[in]     _before  the link to the one before the first run.
     * @param[in]     _middle  the link to the last element of the first run.
     * @param[in]     _last    the link to the last element of the second.
     * @param[in]     _count   how many both are at most.
     * @param[in,out] _less    the order.
     * @return the link to the last of all.
     */
    template<typename Compare>
    RE_STD_CONSTEXPR_CPP20
    link
    m_sort_merge(
        link        _before,
        link        _middle,
        link        _last,
        std::size_t _count,
        Compare&    _less
    )
    {
        // they may be in order already, which costs next to nothing to see
        // where they are many
        if ( (_count >= 16) &&
             (!_less(nodes::value_at(_middle->after),
                     nodes::value_at(_middle))) )
        {
            return _last;
        }

        for (link at = _before; at != _middle; at = at->after)
        {
            if (_less(nodes::value_at(_middle->after),
                      nodes::value_at(at->after)))
            {
                // as many as go before that one go at once
                link end = _middle->after;

                while ( (end != _last) &&
                        (_less(nodes::value_at(end->after),
                               nodes::value_at(at->after))) )
                {
                    end = end->after;
                }

                internal::forward_list_move(at,
                                            _middle,
                                            end);

                // the second run may be at its end, and the first one's last
                // is then the last of all
                if (end == _last)
                {
                    return _middle;
                }

                at = end;
            }
        }

        // what is left of the second run is in its place
        return _last;
    }
};


//==============================================================================
// 2.  WHAT A FORWARD_LIST IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// forward_list(Iterator, Iterator)
//   guide: of what the iterator reads.
template<typename Iterator,
         typename Allocator =
             allocator<typename iterator_traits<Iterator>::value_type>,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_allocator<Allocator> >
forward_list(
    Iterator,
    Iterator,
    Allocator = Allocator()
)
    -> forward_list<typename iterator_traits<Iterator>::value_type,
                    Allocator>;

// forward_list(from_range, Range)
//   guide: of the range's elements.
template<typename Range,
         typename Value     = range_value_t<Range>,
         typename Allocator = allocator<Value>,
         typename           = internal::container_if_allocator<Allocator> >
forward_list(
    from_range_t,
    Range&&,
    Allocator = Allocator()
)
    -> forward_list<Value, Allocator>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_FORWARD_LIST_HPP
