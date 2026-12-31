/*******************************************************************************
* re_std [list]                                                         list.hpp
*
* Elements in a row that stay where they are:
*   re_std::list<Type, Allocator> keeps each element in a room of its own,
* joined to the one before and the one after. It has every member that std's
* has, to C++26, and those of a later standard at every level that can have
* them: append_range and the rest that take a range are there from C++11, and
* remove, remove_if and unique say how many went at every level.
*
*   AN ELEMENT NEVER MOVES. An iterator, a pointer or a reference to one is good
* until that element is erased, also when it goes to another list by splice or
* merge, or when the list is sorted.
*
*   IF SOMETHING THROWS a member that adds elements, however many, leaves the
* list as it was: they are made aside, and joined to the list when all of them
* are there. If the order that sort or merge was given throws, every element is
* still in one of the lists, and their sizes are right.
*
*   A LIST MAY BE GIVEN ITS OWN ELEMENTS: list.push_back(list.front()) and
* list.remove(list.front()) are right.
*
*   SORT IS STABLE, joins the elements anew and moves none, and needs no room.
*
*   Type MAY BE INCOMPLETE where the list is named, as in a struct that has a
* list of itself, until a member is used.
*
*   IN A CONSTANT EXPRESSION, from C++20, everything here works with re_std's
* allocator, and from C++26 on, where the compiler has constexpr placement new,
* with any. All elements must be given back before the expression ends, as std's
* must.
*
*   WHERE THE LEVEL SHOWS. Below C++11 there is no move, no list in braces, no
* range and no emplace.
*
* HOW TO USE
* ----------
*   Include this header for re_std::list, part of re_std's <list>.
* ./list_compare.hpp has the comparisons, ./list_erase.hpp erase and erase_if,
* and ./list_swap.hpp swap; the umbrella ./list has all of it.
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
* path:      /include/re_std/cpp/list/list.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LIST
    ----
2.  WHAT A LIST IS DEDUCED FROM
    ---------------------------
*/

#ifndef RE_STD_LIST_HPP
#define RE_STD_LIST_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "./list_internal.hpp"               // list_links, list_chain ...
#include "../functional/equal_to.hpp"        // equal_to
#include "../functional/less.hpp"            // less
#include "../iterator/iterator_traits.hpp"   // iterator_traits
#include "../iterator/reverse_iterator.hpp"  // reverse_iterator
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


namespace re_std
{


//==============================================================================
// 1.  LIST
//==============================================================================

// list
//   class: elements of a Type in a row, each in a room of its own that the list
// owns. Allocator gives the rooms.
template<typename Type,
         typename Allocator = allocator<Type> >
class list
{
    typedef internal::container_memory<Allocator> memory;
    typedef internal::list_chain<Type, Allocator> chain;
    typedef internal::container_nodes<Type, Allocator, internal::list_links>
        nodes;
    typedef typename nodes::links                 links;
    typedef typename nodes::link                  link;
    typedef typename nodes::node_allocator        node_allocator;
    typedef typename nodes::void_pointer          void_pointer;

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static_assert(is_same<typename remove_cv<Type>::type, Type>::value,
                      "re_std::list: its elements are not const or volatile");
        static_assert(is_same<typename memory::traits::value_type,
                              Type>::value,
                      "re_std::list: its allocator is one of its Type");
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
    typedef internal::list_iterator<Type, void_pointer, difference_type>
        iterator;

    // const_iterator
    //   type: an iterator that reads.
    typedef internal::list_iterator<const Type, void_pointer, difference_type>
        const_iterator;

    // reverse_iterator
    //   type: an iterator that writes, from the end.
    typedef re_std::reverse_iterator<iterator> reverse_iterator;

    // const_reverse_iterator
    //   type: an iterator that reads, from the end.
    typedef re_std::reverse_iterator<const_iterator> const_reverse_iterator;

    // -------------------------------------------------------------------------
    // construction
    // -------------------------------------------------------------------------

    /**
     * @brief Makes an empty list.
     */
    RE_STD_CONSTEXPR_CPP20
    list() RE_STD_NOEXCEPT_IF(
        is_nothrow_default_constructible<Allocator>::value)
        : m_head(),
          m_size(0)
    {
        m_forget();
    }

    /**
     * @brief Makes an empty list with an allocator.
     *
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    list(
        const Allocator& _allocator
    ) RE_STD_NOEXCEPT
        : m_head(node_allocator(_allocator)),
          m_size(0)
    {
        m_forget();
    }

    /**
     * @brief Makes a list of elements that are made of nothing: zeros, empty
     *        strings.
     *
     * @param[in] _count      how many.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    list(
        size_type        _count,
        const Allocator& _allocator = Allocator()
    )
        : m_head(node_allocator(_allocator)),
          m_size(0)
    {
        m_forget();
        m_add_blanks(_count);
    }

    /**
     * @brief Makes a list of copies of one value.
     *
     * @param[in] _count      how many.
     * @param[in] _value      the value.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    list(
        size_type        _count,
        const Type&      _value,
        const Allocator& _allocator = Allocator()
    )
        : m_head(node_allocator(_allocator)),
          m_size(0)
    {
        m_forget();
        m_add_copies(m_end(),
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
    list(
        Iterator         _first,
        Iterator         _last,
        const Allocator& _allocator = Allocator(),
        typename internal::container_if_iterator<Iterator>::type           = 0
    )
        : m_head(node_allocator(_allocator)),
          m_size(0)
    {
        m_forget();
        m_add_run(m_end(),
                  _first,
                  _last);
    }

    /**
     * @brief Copies a list.
     *
     * @param[in] _other  the list.
     */
    RE_STD_CONSTEXPR_CPP20
    list(
        const list& _other
    )
        : m_head(internal::container_memory<node_allocator>::for_copy(
              _other.m_head.memory())),
          m_size(0)
    {
        m_forget();
        m_add_run(m_end(),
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
    list(
        const list&                                    _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : m_head(node_allocator(_allocator)),
          m_size(0)
    {
        m_forget();
        m_add_run(m_end(),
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
    list(
        list&& _other
    ) RE_STD_NOEXCEPT
        : m_head(re_std::move(_other.m_head)),
          m_size(0)
    {
        m_take_over(_other);
    }

    /**
     * @brief Takes the elements of a list; where the allocators differ each is
     *        moved.
     *
     * @param[in,out] _other      the list.
     * @param[in]     _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    list(
        list&&                                         _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : m_head(node_allocator(_allocator)),
          m_size(0)
    {
        if ( (memory::always_equal) ||
             (m_head.memory() == _other.m_head.memory()) )
        {
            m_take_over(_other);
        }
        else
        {
            m_forget();
            m_add_run(m_end(),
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
    list(
        std::initializer_list<Type> _list,
        const Allocator&            _allocator = Allocator()
    )
        : m_head(node_allocator(_allocator)),
          m_size(0)
    {
        m_forget();
        m_add_run(m_end(),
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
    list(
        from_range_t,
        Range&&          _range,
        const Allocator& _allocator = Allocator(),
        typename internal::container_if_range<Range, Type>::type           = 0
    )
        : m_head(node_allocator(_allocator)),
          m_size(0)
    {
        m_forget();
        m_add_run(m_end(),
                  ranges::begin(_range),
                  ranges::end(_range));
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Destroys the elements, and gives back their rooms.
     */
    RE_STD_CONSTEXPR_CPP20
    ~list()
    {
        nodes::unmake_all(m_head.memory(),
                          m_head.away.after,
                          m_end());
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
    list&
    operator=(
        const list& _other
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
            list copy(_other,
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
    list&
    operator=(
        list&& _other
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
    list&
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
        link      at   = m_head.away.after;

        for (; ( (left != 0) && (at != m_end()) ); --left)
        {
            nodes::value_at(at) = _value;
            at                  = at->after;
        }

        if (left != 0)
        {
            m_add_copies(m_end(),
                         left,
                         _value);
        }
        else
        {
            m_drop(at,
                   m_end());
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
        return iterator(m_end());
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
        return const_iterator(m_end());
    }

    /**
     * @brief Gives an iterator to the last element, going back.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    reverse_iterator
    rbegin() RE_STD_NOEXCEPT
    {
        return reverse_iterator(end());
    }

    /**
     * @brief Gives an iterator to the last element, going back.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reverse_iterator
    rbegin() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(end());
    }

    /**
     * @brief Gives an iterator to the place before the first element, where one
     *        that goes back ends.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    reverse_iterator
    rend() RE_STD_NOEXCEPT
    {
        return reverse_iterator(begin());
    }

    /**
     * @brief Gives an iterator to the place before the first element, where one
     *        that goes back ends.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reverse_iterator
    rend() const RE_STD_NOEXCEPT
    {
        return const_reverse_iterator(begin());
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

    /**
     * @brief Gives an iterator that reads, to the last element, going back.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reverse_iterator
    crbegin() const RE_STD_NOEXCEPT
    {
        return rbegin();
    }

    /**
     * @brief Gives an iterator that reads, to the place before the first
     *        element.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reverse_iterator
    crend() const RE_STD_NOEXCEPT
    {
        return rend();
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
        return (m_size == 0);
    }

    /**
     * @brief Finds how many elements there are, which the list has counted.
     *
     * @return the count.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    size() const RE_STD_NOEXCEPT
    {
        return m_size;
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
        if (_count > m_size)
        {
            m_add_blanks(_count - m_size);
        }
        else
        {
            m_drop(m_place(_count),
                   m_end());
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
        if (_count > m_size)
        {
            m_add_copies(m_end(),
                         _count - m_size,
                         _value);
        }
        else
        {
            m_drop(m_place(_count),
                   m_end());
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

    /**
     * @brief Gives the last element.
     *
     * @return the element.
     * @pre    There is one.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    back() RE_STD_NOEXCEPT
    {
        return nodes::value_at(m_head.away.before);
    }

    /**
     * @brief Gives the last element.
     *
     * @return the element.
     * @pre    There is one.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    back() const RE_STD_NOEXCEPT
    {
        return nodes::value_at(m_head.away.before);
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
        m_add(m_head.away.after,
              nodes::make(m_head.memory(),
                          _value));

        return;
    }

    /**
     * @brief Puts a copy of an element after the last.
     *
     * @param[in] _value  the element; it may be one of the list's.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    push_back(
        const Type& _value
    )
    {
        m_add(m_end(),
              nodes::make(m_head.memory(),
                          _value));

        return;
    }

    /**
     * @brief Puts a copy of an element before another.
     *
     * @param[in] _at     where: the other, or the end.
     * @param[in] _value  the element; it may be one of the list's.
     * @return an iterator to it.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert(
        const_iterator _at,
        const Type&    _value
    )
    {
        return iterator(m_add(_at.base(),
                              nodes::make(m_head.memory(),
                                          _value)));
    }

    /**
     * @brief Puts copies of a value before an element.
     *
     * @param[in] _at     where: the element, or the end.
     * @param[in] _count  how many.
     * @param[in] _value  the value; it may be one of the elements.
     * @return an iterator to the first of them, or to the element if there are
     *         none.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert(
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
     * @brief Puts copies of what is from one iterator to another before an
     *        element.
     *
     * @param[in] _at     where: the element, or the end.
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     * @return an iterator to the first of them, or to the element if there are
     *         none.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_iterator<Iterator, iterator>::type
    insert(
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
     * @brief Moves an element to the place after the last.
     *
     * @param[in,out] _value  the element.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    push_back(
        Type&& _value
    )
    {
        emplace_back(re_std::move(_value));

        return;
    }

    /**
     * @brief Moves an element to the place before another.
     *
     * @param[in]     _at     where: the other, or the end.
     * @param[in,out] _value  the element.
     * @return an iterator to it.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert(
        const_iterator _at,
        Type&&         _value
    )
    {
        return emplace(_at,
                       re_std::move(_value));
    }

    /**
     * @brief Puts copies of the elements of a list in braces before an element.
     *
     * @param[in] _at    where: the element, or the end.
     * @param[in] _list  the elements.
     * @return an iterator to the first of them, or to the element if there are
     *         none.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert(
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
            m_add(m_head.away.after,
                  nodes::make(m_head.memory(),
                              re_std::forward<Args>(_args)...)));
    }

    /**
     * @brief Makes an element after the last.
     *
     * @param[in] _args  what of.
     * @return the element.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    reference
    emplace_back(
        Args&&... _args
    )
    {
        return nodes::value_at(
            m_add(m_end(),
                  nodes::make(m_head.memory(),
                              re_std::forward<Args>(_args)...)));
    }

    /**
     * @brief Makes an element before another.
     *
     * @param[in] _at    where: the other, or the end.
     * @param[in] _args  what of; it may be one of the list's.
     * @return an iterator to it.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    iterator
    emplace(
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
        m_add_run(m_head.away.after,
                  ranges::begin(_range),
                  ranges::end(_range));

        return;
    }

    /**
     * @brief Puts copies of the elements of a range after the last (C++23).
     *
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, Type, void>::type
    append_range(
        Range&& _range
    )
    {
        m_add_run(m_end(),
                  ranges::begin(_range),
                  ranges::end(_range));

        return;
    }

    /**
     * @brief Puts copies of the elements of a range before an element (C++23).
     *
     * @param[in] _at     where: the element, or the end.
     * @param[in] _range  the range.
     * @return an iterator to the first of them, or to the element if there are
     *         none.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, Type, iterator>::type
    insert_range(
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
        m_drop(m_head.away.after);

        return;
    }

    /**
     * @brief Takes the last element away.
     *
     * @pre    There is one.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    pop_back() RE_STD_NOEXCEPT
    {
        m_drop(m_head.away.before);

        return;
    }

    /**
     * @brief Takes an element away.
     *
     * @param[in] _at  the element.
     * @return an iterator to the one after it.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    erase(
        const_iterator _at
    ) RE_STD_NOEXCEPT
    {
        return iterator(m_drop(_at.base()));
    }

    /**
     * @brief Takes the elements from one to another away.
     *
     * @param[in] _first  the first of them.
     * @param[in] _last   the one after them, or the end.
     * @return an iterator to that one.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    erase(
        const_iterator _first,
        const_iterator _last
    ) RE_STD_NOEXCEPT
    {
        m_drop(_first.base(),
               _last.base());

        return iterator(_last.base());
    }

    /**
     * @brief Takes all elements away.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    clear() RE_STD_NOEXCEPT
    {
        nodes::unmake_all(m_head.memory(),
                          m_head.away.after,
                          m_end());
        m_forget();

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
        list& _other
    ) RE_STD_NOEXCEPT_IF(memory::always_equal)
    {
        const links     mine = m_head.away;
        const size_type size = m_size;

        m_hold(_other.m_head.away,
               _other.m_size);
        _other.m_hold(mine,
                      size);
        internal::container_follow<memory::follows_swap>::swap(
            m_head.memory(),
            _other.m_head.memory());

        return;
    }

    // -------------------------------------------------------------------------
    // elements that change places
    // -------------------------------------------------------------------------

    /**
     * @brief Takes all elements of another list over, before an element.
     *
     * @param[in]     _at     where: the element, or the end.
     * @param[in,out] _other  the other list; its allocator equals this one's.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    splice(
        const_iterator _at,
        list&          _other
    ) RE_STD_NOEXCEPT
    {
        if ( (_other.m_size != 0) &&
             (this != re_std::addressof(_other)) )
        {
            m_take(_at.base(),
                   _other,
                   _other.m_head.away.after,
                   _other.m_head.away.before,
                   _other.m_size);
        }

        return;
    }

    /**
     * @brief Takes an element of a list over, before another.
     *
     * @param[in]     _at     where: the other element, or the end.
     * @param[in,out] _other  the list it is in, which may be this one, and
     *                        whose allocator equals this one's.
     * @param[in]     _which  the element.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    splice(
        const_iterator _at,
        list&          _other,
        const_iterator _which
    ) RE_STD_NOEXCEPT
    {
        const link which = _which.base();

        // it may be there already
        if ( (_at.base() != which) &&
             (_at.base() != which->after) )
        {
            m_take(_at.base(),
                   _other,
                   which,
                   which,
                   1);
        }

        return;
    }

    /**
     * @brief Takes the elements of a list from one to another over, before an
     *        element.
     *
     * @param[in]     _at     where: the element, or the end; none of those that
     *                        are taken.
     * @param[in,out] _other  the list they are in, which may be this one, and
     *                        whose allocator equals this one's.
     * @param[in]     _first  the first of them.
     * @param[in]     _last   the one after them, or the end.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    splice(
        const_iterator _at,
        list&          _other,
        const_iterator _first,
        const_iterator _last
    ) RE_STD_NOEXCEPT
    {
        // there may be none, or they may be there already
        if ( (_first == _last) ||
             (_at == _last) )
        {
            return;
        }

        size_type count = 0;

        if (this != re_std::addressof(_other))
        {
            for (link at = _first.base(); at != _last.base(); at = at->after)
            {
                ++count;
            }
        }

        m_take(_at.base(),
               _other,
               _first.base(),
               _last.base()->before,
               count);

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes all elements of another list over, before an element.
     *
     * @param[in]     _at     where: the element, or the end.
     * @param[in,out] _other  the other list; its allocator equals this one's.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    splice(
        const_iterator _at,
        list&&         _other
    ) RE_STD_NOEXCEPT
    {
        splice(_at,
               _other);

        return;
    }

    /**
     * @brief Takes an element of a list over, before another.
     *
     * @param[in]     _at     where: the other element, or the end.
     * @param[in,out] _other  the list it is in; its allocator equals this
     *                        one's.
     * @param[in]     _which  the element.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    splice(
        const_iterator _at,
        list&&         _other,
        const_iterator _which
    ) RE_STD_NOEXCEPT
    {
        splice(_at,
               _other,
               _which);

        return;
    }

    /**
     * @brief Takes the elements of a list from one to another over, before an
     *        element.
     *
     * @param[in]     _at     where: the element, or the end; none of those that
     *                        are taken.
     * @param[in,out] _other  the list they are in; its allocator equals this
     *                        one's.
     * @param[in]     _first  the first of them.
     * @param[in]     _last   the one after them, or the end.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    splice(
        const_iterator _at,
        list&&         _other,
        const_iterator _first,
        const_iterator _last
    ) RE_STD_NOEXCEPT
    {
        splice(_at,
               _other,
               _first,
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
        // they stay till the end, for one of them may be the value
        chain gone(m_head.memory());

        for (link at = m_head.away.after; at != m_end();)
        {
            const link next = at->after;

            if (nodes::value_at(at) == _value)
            {
                m_give_up(gone,
                          at);
            }

            at = next;
        }

        return static_cast<size_type>(gone.count());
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

        for (link at = m_head.away.after; at != m_end();)
        {
            const link next = at->after;

            if (_predicate(nodes::value_at(at)))
            {
                m_give_up(gone,
                          at);
            }

            at = next;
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
        if (m_size == 0)
        {
            return 0;
        }

        chain gone(m_head.memory());
        link  stays = m_head.away.after;

        for (link at = stays->after; at != m_end();)
        {
            const link next = at->after;

            if (_same(nodes::value_at(at),
                      nodes::value_at(stays)))
            {
                m_give_up(gone,
                          at);
            }
            else
            {
                stays = at;
            }

            at = next;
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
        list& _other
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
        list&   _other,
        Compare _less
    )
    {
        if (this == re_std::addressof(_other))
        {
            return;
        }

        link at    = m_head.away.after;
        link first = _other.m_head.away.after;

        while ( (at != m_end()) &&
                (first != _other.m_end()) )
        {
            if (_less(nodes::value_at(first),
                      nodes::value_at(at)))
            {
                // as many as go before that one go at once
                link      last  = first;
                size_type count = 1;

                while ( (last->after != _other.m_end()) &&
                        (_less(nodes::value_at(last->after),
                               nodes::value_at(at))) )
                {
                    last = last->after;
                    ++count;
                }

                const link next = last->after;

                m_take(at,
                       _other,
                       first,
                       last,
                       count);
                first = next;
            }

            at = at->after;
        }

        splice(end(),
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
        list&& _other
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
        list&&  _other,
        Compare _less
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
        if (m_size > 1)
        {
            m_sort(m_head.away.after,
                   m_size,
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
        link at = m_end();

        do
        {
            const link next = at->after;

            at->after  = at->before;
            at->before = next;
            at         = next;
        }
        while (at != m_end());

        return;
    }

private:
    // m_head
    //   the allocator, for nodes; and the end, which is in the ring with the
    // elements: the first is after it, and the last before it.
    internal::container_head<node_allocator, links> m_head;

    // m_size
    //   how many elements there are.
    size_type m_size;

    /**
     * @brief Gives the link to the end.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    link
    m_end() const RE_STD_NOEXCEPT
    {
        // links are not const to an iterator, whether it writes or not
        return nodes::link_to(
            const_cast<links*>(re_std::addressof(m_head.away)));
    }

    /**
     * @brief Makes the list one without elements, whatever was in it.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_forget() RE_STD_NOEXCEPT
    {
        internal::list_join(m_end(),
                            m_end());
        m_size = 0;

        return;
    }

    /**
     * @brief Finds an element by its number, from the end that is nearer.
     *
     * @param[in] _index  the number; not more than there are.
     * @return the link to it, or to the end.
     */
    RE_STD_CONSTEXPR_CPP20
    link
    m_place(
        size_type _index
    ) const RE_STD_NOEXCEPT
    {
        link at = m_end();

        if (_index > m_size / 2)
        {
            for (size_type i = m_size; i != _index; --i)
            {
                at = at->before;
            }
        }
        else
        {
            at = at->after;

            for (size_type i = 0; i != _index; ++i)
            {
                at = at->after;
            }
        }

        return at;
    }

    /**
     * @brief Makes the list one of the elements that were another's, whatever
     *        was in it.
     *
     * @param[in] _ends  the links of the other's end.
     * @param[in] _size  how many elements there are.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_hold(
        const links& _ends,
        size_type    _size
    ) RE_STD_NOEXCEPT
    {
        if (_size == 0)
        {
            m_forget();
        }
        else
        {
            const link first = _ends.after;
            const link last  = _ends.before;

            internal::list_join(m_end(),
                                first);
            internal::list_join(last,
                                m_end());
            m_size = _size;
        }

        return;
    }

    /**
     * @brief Takes the elements of another list over, whatever was in this one.
     *
     * @param[in,out] _other  the other, which is then empty.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_take_over(
        list& _other
    ) RE_STD_NOEXCEPT
    {
        m_hold(_other.m_head.away,
               _other.m_size);
        _other.m_forget();

        return;
    }

    /**
     * @brief Takes elements of a list that follow each other over.
     *
     * @param[in]     _at     what they are to come before; none of them.
     * @param[in,out] _other  the list they are in, which may be this one.
     * @param[in]     _first  the first of them.
     * @param[in]     _last   the last of them.
     * @param[in]     _count  how many they are.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_take(
        link      _at,
        list&     _other,
        link      _first,
        link      _last,
        size_type _count
    ) RE_STD_NOEXCEPT
    {
        internal::list_part(_first,
                            _last);
        internal::list_put(_at,
                           _first,
                           _last);
        _other.m_size -= _count;
        m_size        += _count;

        return;
    }

    /**
     * @brief Puts a new element into the list.
     *
     * @param[in] _at   what it is to come before.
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
        internal::list_put(_at,
                           _new,
                           _new);
        ++m_size;

        return _new;
    }

    /**
     * @brief Puts the elements of a chain into the list.
     *
     * @param[in]     _at   what they are to come before.
     * @param[in,out] _new  the chain.
     * @return the link to the first of them, or _at if there are none.
     */
    RE_STD_CONSTEXPR_CPP20
    link
    m_add_all(
        link   _at,
        chain& _new
    ) RE_STD_NOEXCEPT
    {
        m_size += static_cast<size_type>(_new.count());

        return _new.give(_at);
    }

    /**
     * @brief Makes copies of a value.
     *
     * @param[in] _at     what they are to come before.
     * @param[in] _count  how many.
     * @param[in] _value  the value; it may be one of the elements.
     * @return the link to the first of them, or _at if there are none.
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

        return m_add_all(_at,
                         fresh);
    }

    /**
     * @brief Makes elements of nothing, at the end.
     *
     * @param[in] _count  how many.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_add_blanks(
        size_type _count
    )
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            chain fresh(m_head.memory());

            for (size_type i = 0; i != _count; ++i)
            {
                fresh.add();
            }

            m_add_all(m_end(),
                      fresh);
        #else
            m_add_copies(m_end(),
                         _count,
                         Type());
        #endif

        return;
    }

    /**
     * @brief Makes elements of what is from an iterator to an end.
     *
     * @param[in] _at     what they are to come before.
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     * @return the link to the first of them, or _at if there are none.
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

        return m_add_all(_at,
                         fresh);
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
        link at = m_head.away.after;

        for (; ( (at != m_end()) && (_first != _last) ); ++_first)
        {
            nodes::value_at(at) = *_first;
            at                  = at->after;
        }

        if (at != m_end())
        {
            m_drop(at,
                   m_end());
        }
        else
        {
            #if RE_STD_LANG_IS_CPP11_OR_HIGHER
                m_add_run(m_end(),
                          re_std::move(_first),
                          re_std::move(_last));
            #else
                m_add_run(m_end(),
                          _first,
                          _last);
            #endif
        }

        return;
    }

    /**
     * @brief Takes an element away.
     *
     * @param[in] _at  the link to it.
     * @return the link to the one after it.
     */
    RE_STD_CONSTEXPR_CPP20
    link
    m_drop(
        link _at
    ) RE_STD_NOEXCEPT
    {
        const link next = _at->after;

        internal::list_part(_at,
                            _at);
        --m_size;
        nodes::unmake(m_head.memory(),
                      _at);

        return next;
    }

    /**
     * @brief Takes elements that follow each other away.
     *
     * @param[in] _first  the link to the first of them.
     * @param[in] _last   the link to the one after them.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_drop(
        link _first,
        link _last
    ) RE_STD_NOEXCEPT
    {
        for (link at = _first; at != _last;)
        {
            at = m_drop(at);
        }

        return;
    }

    /**
     * @brief Hands an element over to a chain.
     *
     * @param[in,out] _to  the chain.
     * @param[in]     _at  the link to the element.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_give_up(
        chain& _to,
        link   _at
    ) RE_STD_NOEXCEPT
    {
        internal::list_part(_at,
                            _at);
        --m_size;
        _to.take(_at);

        return;
    }

    /**
     * @brief Sorts elements that follow each other. They stay in the ring all
     *        the while, so that none is lost if the order throws.
     *
     * @param[in]     _first  the link to the first of them.
     * @param[in]     _count  how many they are; not 0.
     * @param[in,out] _less   the order.
     * @return the link to the one after them, or to the end.
     */
    template<typename Compare>
    RE_STD_CONSTEXPR_CPP20
    link
    m_sort(
        link      _first,
        size_type _count,
        Compare&  _less
    )
    {
        const link next = _first->after;

        if (_count == 1)
        {
            return next;
        }

        if (_count == 2)
        {
            const link end = next->after;

            if (_less(nodes::value_at(next),
                      nodes::value_at(_first)))
            {
                internal::list_part(next,
                                    next);
                internal::list_put(_first,
                                   next,
                                   next);
            }

            return end;
        }

        // each half is sorted, and then the second goes between the first
        const link before = _first->before;
        const link middle = m_sort(_first,
                                   _count / 2,
                                   _less);
        const link last   = middle->before;
        const link end    = m_sort(middle,
                                   _count - _count / 2,
                                   _less);

        // but not where they are in order already, which costs next to nothing
        // to see in a long run
        if ( (_count < 16) ||
             (_less(nodes::value_at(last->after),
                    nodes::value_at(last))) )
        {
            m_sort_merge(before->after,
                         last,
                         end,
                         _less);
        }

        return end;
    }

    /**
     * @brief Merges two runs of sorted elements that follow each other.
     *
     * @param[in]     _left   the link to the first element of the first.
     * @param[in]     _last   the link to its last element.
     * @param[in]     _end    the link to what comes after the second.
     * @param[in,out] _less   the order.
     */
    template<typename Compare>
    RE_STD_CONSTEXPR_CPP20
    void
    m_sort_merge(
        link     _left,
        link     _last,
        link     _end,
        Compare& _less
    )
    {
        link left  = _left;
        link right = _last->after;

        while (right != _end)
        {
            if (_less(nodes::value_at(right),
                      nodes::value_at(left)))
            {
                // as many as go before that one go at once
                const link first = right;
                link       last  = right;

                right = right->after;

                while ( (right != _end) &&
                        (_less(nodes::value_at(right),
                               nodes::value_at(left))) )
                {
                    last  = right;
                    right = right->after;
                }

                internal::list_part(first,
                                    last);
                internal::list_put(left,
                                   first,
                                   last);
            }

            // what follows the last of the first run is in its place
            if (left == _last)
            {
                return;
            }

            left = left->after;
        }

        return;
    }
};


//==============================================================================
// 2.  WHAT A LIST IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Iterator,
         typename Allocator =
             allocator<typename iterator_traits<Iterator>::value_type>,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_allocator<Allocator> >
list(
    Iterator,
    Iterator,
    Allocator = Allocator()
)
    -> list<typename iterator_traits<Iterator>::value_type,
            Allocator>;

template<typename Range,
         typename Value     = range_value_t<Range>,
         typename Allocator = allocator<Value>,
         typename           = internal::container_if_allocator<Allocator> >
list(
    from_range_t,
    Range&&,
    Allocator = Allocator()
)
    -> list<Value, Allocator>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_LIST_HPP
