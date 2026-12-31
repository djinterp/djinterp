/*******************************************************************************
* re_std [deque]                                                       deque.hpp
*
* An array that grows at both ends:
*   re_std::deque<Type, Allocator> keeps its elements in blocks, and a map of
* where the blocks are. It has every member that std's has, to C++26, and those
* of a later standard at every level that can have them: append_range and the
* rest that take a range are there from C++11, and so is the reference that
* emplace_front and emplace_back give.
*
*   AN ELEMENT STAYS WHERE IT IS as long as elements come and go at the ends
* alone, and so does what points to it. An iterator is good only until one more
* is asked for, as in std, whether that comes or is refused. Between others an
* element finds its place by moving those before it or those behind it,
* whichever are fewer.
*
*   AN EMPTY DEQUE HAS NO ROOM and asks for none: it gets its first block with
* its first element. A deque that is used as a queue asks for no more either,
* once it has been as long as it gets: the block that empties at one end is the
* next one at the other.
*
*   ELEMENTS MOVE as bytes where their type is trivially copyable.
*
*   IF SOMETHING THROWS while elements are added at an end the deque is as it
* was. While they are put between others, those that were moved apart come back;
* if moving them throws once more, those that are not back yet are lost, as std
* allows.
*
*   A DEQUE MAY BE GIVEN ITS OWN ELEMENTS: line.push_back(line.front()) and
* line.insert(line.begin() + 2, 3, line.back()) are right. What takes two
* iterators or a range takes none of its own, as in std.
*
*   IN A CONSTANT EXPRESSION, from C++20, everything here works with re_std's
* allocator, for a Type that can be made of nothing and assigned to, and from
* C++26 on, where the compiler has constexpr placement new, with any. All
* elements must be given back before the expression ends, as std's must.
*
*   WHERE THE LEVEL SHOWS. Below C++11 there is no move, no list in braces, no
* range and no emplace.
*
* HOW TO USE
* ----------
*   Include this header for re_std::deque, part of re_std's <deque>.
* ./deque_compare.hpp has the comparisons, ./deque_erase.hpp erase and erase_if,
* and ./deque_swap.hpp swap; the umbrella ./deque has all of it.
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
* path:      /include/re_std/cpp/deque/deque.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DEQUE
    -----
2.  WHAT A DEQUE IS DEDUCED FROM
    ----------------------------
*/

#ifndef RE_STD_DEQUE_HPP
#define RE_STD_DEQUE_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "./deque_internal.hpp"              // deque_iterator, deque_run ...
#include "../iterator/distance.hpp"          // distance
#include "../iterator/iterator_traits.hpp"   // iterator_traits
#include "../iterator/reverse_iterator.hpp"  // reverse_iterator
#include "../memory/addressof.hpp"           // addressof
#include "../memory/allocator.hpp"           // allocator
#include "../memory/container_elements.hpp"  // container_work, _room ...
#include "../memory/container_memory.hpp"    // container_memory, _head
#include "../type_traits/type_identity.hpp"  // type_identity
#include "../utility/swap.hpp"               // swap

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
    #include "../vector/vector_range.hpp"     // vector_counts, vector_count
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../type_traits/is_constant_evaluated.hpp"  // the function
    #include "../type_traits/is_constructible.hpp"       // is_constructible
#endif

// std
#include <cstring>  // memmove

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <initializer_list>  // initializer_list
#endif


namespace re_std
{


//==============================================================================
// 1.  DEQUE
//==============================================================================

// deque
//   class: elements of a Type that the deque owns, in blocks, and that may come
// and go at both ends. Allocator gives the room for them and for the map.
//   A place is an element's number counted from the first slot of the map: the
// slot of its block is the place divided by a block's count.
template<typename Type,
         typename Allocator = allocator<Type> >
class deque
{
    typedef internal::container_memory<Allocator>         memory;
    typedef internal::container_work<Type, Allocator>     work;
    typedef internal::container_rollback<Type, Allocator> rollback;
    typedef internal::deque_block<Type>                   block;

    // away, map_allocator, map_memory, map_work
    //   types: the pointer to a block, and what gives the room for the map,
    // which holds those pointers.
    typedef typename memory::pointer                         away;
    typedef typename memory::template rebind<away>::type     map_allocator;
    typedef internal::container_memory<map_allocator>        map_memory;
    typedef internal::container_work<away, map_allocator>    map_work;

    // blanks, copies
    //   type: what new elements are made of: of nothing, and of one value.
    typedef internal::container_blanks<Type, Allocator> blanks;
    typedef internal::container_copies<Type, Allocator> copies;

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static_assert(is_same<typename remove_cv<Type>::type, Type>::value,
                      "re_std::deque: its elements are not const or volatile");
        static_assert(is_same<typename memory::traits::value_type,
                              Type>::value,
                      "re_std::deque: its allocator is one of its Type");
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
    typedef internal::deque_iterator<Type, away, difference_type> iterator;

    // const_iterator
    //   type: an iterator that reads.
    typedef internal::deque_iterator<const Type, away, difference_type>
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
     * @brief Makes an empty deque.
     */
    RE_STD_CONSTEXPR_CPP20
    deque() RE_STD_NOEXCEPT_IF(
        is_nothrow_default_constructible<Allocator>::value)
        : m_head(),
          m_room(0),
          m_first(0),
          m_size(0)
    {}

    /**
     * @brief Makes an empty deque with an allocator.
     *
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    deque(
        const Allocator& _allocator
    ) RE_STD_NOEXCEPT
        : m_head(_allocator),
          m_room(0),
          m_first(0),
          m_size(0)
    {}

    /**
     * @brief Makes a deque of elements that are made of nothing: zeros, empty
     *        strings.
     *
     * @param[in] _count      how many.
     * @param[in] _allocator  the allocator.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    deque(
        size_type        _count,
        const Allocator& _allocator = Allocator()
    )
        : m_head(_allocator),
          m_room(0),
          m_first(0),
          m_size(0)
    {
        undoing guard(*this);

        m_append(_count,
                 blanks());
        guard.keep();
    }

    /**
     * @brief Makes a deque of copies of one value.
     *
     * @param[in] _count      how many.
     * @param[in] _value      the value.
     * @param[in] _allocator  the allocator.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    deque(
        size_type        _count,
        const Type&      _value,
        const Allocator& _allocator = Allocator()
    )
        : m_head(_allocator),
          m_room(0),
          m_first(0),
          m_size(0)
    {
        undoing guard(*this);

        m_append(_count,
                 copies(_value));
        guard.keep();
    }

    /**
     * @brief Copies what is from one iterator to another.
     *
     * @param[in] _first      the first.
     * @param[in] _last       the end.
     * @param[in] _allocator  the allocator.
     * @throws re_std::length_error if there would be more than max_size().
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    deque(
        Iterator         _first,
        Iterator         _last,
        const Allocator& _allocator = Allocator(),
        typename internal::container_if_iterator<Iterator>::type           = 0
    )
        : m_head(_allocator),
          m_room(0),
          m_first(0),
          m_size(0)
    {
        typedef typename iterator_traits<Iterator>::iterator_category category;

        undoing guard(*this);

        m_append_from(_first,
                      _last,
                      category());
        guard.keep();
    }

    /**
     * @brief Copies a deque.
     *
     * @param[in] _other  the deque.
     */
    RE_STD_CONSTEXPR_CPP20
    deque(
        const deque& _other
    )
        : m_head(memory::for_copy(_other.m_head.memory())),
          m_room(0),
          m_first(0),
          m_size(0)
    {
        undoing guard(*this);

        m_append(_other.m_size,
                 reading(_other.begin()));
        guard.keep();
    }

    /**
     * @brief Copies a deque, with an allocator of its own.
     *
     * @param[in] _other      the deque.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    deque(
        const deque&                                   _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : m_head(_allocator),
          m_room(0),
          m_first(0),
          m_size(0)
    {
        undoing guard(*this);

        m_append(_other.m_size,
                 reading(_other.begin()));
        guard.keep();
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the elements of a deque, which is then empty.
     *
     * @param[in,out] _other  the deque.
     */
    RE_STD_CONSTEXPR_CPP20
    deque(
        deque&& _other
    ) RE_STD_NOEXCEPT
        : m_head(re_std::move(_other.m_head)),
          m_room(_other.m_room),
          m_first(_other.m_first),
          m_size(_other.m_size)
    {
        _other.m_forget();
    }

    /**
     * @brief Takes the elements of a deque; where the allocators differ each is
     *        moved.
     *
     * @param[in,out] _other      the deque.
     * @param[in]     _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    deque(
        deque&&                                        _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : m_head(_allocator),
          m_room(0),
          m_first(0),
          m_size(0)
    {
        if ( (memory::always_equal) ||
             (m_head.memory() == _other.m_head.memory()) )
        {
            m_take_over(_other);
        }
        else
        {
            undoing guard(*this);

            m_append(_other.m_size,
                     moving(move_iterator<iterator>(_other.begin())));
            guard.keep();
        }
    }

    /**
     * @brief Copies the elements of a list in braces.
     *
     * @param[in] _list       the elements.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    deque(
        std::initializer_list<Type> _list,
        const Allocator&            _allocator = Allocator()
    )
        : m_head(_allocator),
          m_room(0),
          m_first(0),
          m_size(0)
    {
        undoing guard(*this);

        m_append(_list.size(),
                 listed(_list.begin()));
        guard.keep();
    }

    /**
     * @brief Copies the elements of a range (C++23).
     *
     * @param[in] _range      the range.
     * @param[in] _allocator  the allocator.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    deque(
        from_range_t,
        Range&&          _range,
        const Allocator& _allocator = Allocator(),
        typename internal::container_if_range<Range, Type>::type           = 0
    )
        : m_head(_allocator),
          m_room(0),
          m_first(0),
          m_size(0)
    {
        undoing guard(*this);

        m_append_range(_range,
                       internal::vector_counts<Range>());
        guard.keep();
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Destroys the elements, and gives back their room.
     */
    RE_STD_CONSTEXPR_CPP20
    ~deque()
    {
        m_give_back();
    }

    // -------------------------------------------------------------------------
    // assignment
    // -------------------------------------------------------------------------

    /**
     * @brief Copies a deque.
     *
     * @param[in] _other  the deque.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    deque&
    operator=(
        const deque& _other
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
            deque copy(_other,
                       _other.m_head.memory());

            m_give_back();
            internal::container_follow<memory::follows_copy>::copy(
                m_head.memory(),
                _other.m_head.memory());
            m_take_over(copy);

            return *this;
        }

        internal::container_follow<memory::follows_copy>::copy(
            m_head.memory(),
            _other.m_head.memory());
        m_assign(_other.m_size,
                 reading(_other.begin()));

        return *this;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the elements of a deque; where the allocators differ and
     *        this one stays, each is moved.
     *
     * @param[in,out] _other  the deque.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    deque&
    operator=(
        deque&& _other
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
            m_give_back();
            internal::container_follow<memory::follows_move>::copy(
                m_head.memory(),
                _other.m_head.memory());
            m_take_over(_other);
        }
        else
        {
            m_assign(_other.m_size,
                     moving(move_iterator<iterator>(_other.begin())));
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
    deque&
    operator=(
        std::initializer_list<Type> _list
    )
    {
        m_assign(_list.size(),
                 listed(_list.begin()));

        return *this;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes the deque copies of one value.
     *
     * @param[in] _count  how many.
     * @param[in] _value  the value; it may be one of the elements.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    assign(
        size_type   _count,
        const Type& _value
    )
    {
        m_assign(_count,
                 copies(_value));

        return;
    }

    /**
     * @brief Makes the deque a copy of what is from one iterator to another.
     *
     * @param[in] _first  the first; not of this deque.
     * @param[in] _last   the end.
     * @throws re_std::length_error if there would be more than max_size().
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_iterator<Iterator, void>::type
    assign(
        Iterator _first,
        Iterator _last
    )
    {
        typedef typename iterator_traits<Iterator>::iterator_category category;

        m_assign_from(_first,
                      _last,
                      category());

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes the deque a copy of a list in braces.
     *
     * @param[in] _list  the elements.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    assign(
        std::initializer_list<Type> _list
    )
    {
        m_assign(_list.size(),
                 listed(_list.begin()));

        return;
    }

    /**
     * @brief Makes the deque a copy of a range (C++23).
     *
     * @param[in] _range  the range; not of this deque.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, Type, void>::type
    assign_range(
        Range&& _range
    )
    {
        m_assign_range(_range,
                       internal::vector_counts<Range>());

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
        return m_head.memory();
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
        return m_iterator(m_first);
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
        return m_iterator(m_first);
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
        return m_iterator(m_first + m_size);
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
        return m_iterator(m_first + m_size);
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
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    bool
    empty() const RE_STD_NOEXCEPT
    {
        return (m_size == 0);
    }

    /**
     * @brief Finds how many elements there are.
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
        const size_type most  = memory::most(m_head.memory());
        const size_type apart = static_cast<size_type>(-1) / 2;

        // the places from the first to the end are a difference_type
        return (most < apart) ? most : apart;
    }

    /**
     * @brief Takes elements away at the end, or adds some that are made of
     *        nothing, until there are as many as asked for.
     *
     * @param[in] _count  how many there are to be.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    resize(
        size_type _count
    )
    {
        if (_count > m_size)
        {
            m_append(_count - m_size,
                     blanks());
        }
        else
        {
            m_cut_back(_count);
        }

        return;
    }

    /**
     * @brief Takes elements away at the end, or adds copies of a value, until
     *        there are as many as asked for.
     *
     * @param[in] _count  how many there are to be.
     * @param[in] _value  the value; it may be one of the elements.
     * @throws re_std::length_error if there would be more than max_size().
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
            m_append(_count - m_size,
                     copies(_value));
        }
        else
        {
            m_cut_back(_count);
        }

        return;
    }

    /**
     * @brief Gives back the room that has no elements in it: blocks that wait
     *        for some, and, if there are none at all, the map.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    shrink_to_fit() RE_STD_NOEXCEPT
    {
        if (m_size == 0)
        {
            m_give_back();

            return;
        }

        m_trim(0);

        return;
    }

    // -------------------------------------------------------------------------
    // access
    // -------------------------------------------------------------------------

    /**
     * @brief Gives an element.
     *
     * @param[in] _index  its number; less than size().
     * @return the element.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    operator[](
        size_type _index
    ) RE_STD_NOEXCEPT
    {
        return *m_at(m_first + _index);
    }

    /**
     * @brief Gives an element.
     *
     * @param[in] _index  its number; less than size().
     * @return the element.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    operator[](
        size_type _index
    ) const RE_STD_NOEXCEPT
    {
        return *m_at(m_first + _index);
    }

    /**
     * @brief Gives an element, if there is one.
     *
     * @param[in] _index  its number.
     * @return the element.
     * @throws re_std::out_of_range if there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    at(
        size_type _index
    )
    {
        if (_index >= m_size)
        {
            internal::container_throw_out_of_range("re_std::deque::at");
        }

        return *m_at(m_first + _index);
    }

    /**
     * @brief Gives an element, if there is one.
     *
     * @param[in] _index  its number.
     * @return the element.
     * @throws re_std::out_of_range if there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    at(
        size_type _index
    ) const
    {
        if (_index >= m_size)
        {
            internal::container_throw_out_of_range("re_std::deque::at");
        }

        return *m_at(m_first + _index);
    }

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
        return *m_at(m_first);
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
        return *m_at(m_first);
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
        return *m_at(m_first + m_size - 1);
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
        return *m_at(m_first + m_size - 1);
    }

    // -------------------------------------------------------------------------
    // elements that come
    // -------------------------------------------------------------------------

    /**
     * @brief Puts a copy of an element before the first.
     *
     * @param[in] _value  the element; it may be one of the deque's.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    push_front(
        const Type& _value
    )
    {
        m_open_front();
        work::make(m_head.memory(),
                   m_at(m_first - 1),
                   _value);
        --m_first;
        ++m_size;

        return;
    }

    /**
     * @brief Puts a copy of an element after the last.
     *
     * @param[in] _value  the element; it may be one of the deque's.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    push_back(
        const Type& _value
    )
    {
        m_open_back();
        work::make(m_head.memory(),
                   m_at(m_first + m_size),
                   _value);
        ++m_size;

        return;
    }

    /**
     * @brief Puts a copy of an element before another.
     *
     * @param[in] _at     where: the other, or the end.
     * @param[in] _value  the element; it may be one of the deque's.
     * @return an iterator to it.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert(
        const_iterator _at,
        const Type&    _value
    )
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            return emplace(_at,
                           _value);
        #else
            return insert(_at,
                          size_type(1),
                          _value);
        #endif
    }

    /**
     * @brief Puts copies of a value before an element.
     *
     * @param[in] _at     where: the element, or the end.
     * @param[in] _count  how many.
     * @param[in] _value  the value; it may be one of the elements.
     * @return an iterator to the first of them, or to the element if there are
     *         none.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert(
        const_iterator _at,
        size_type      _count,
        const Type&    _value
    )
    {
        const size_type index = m_index(_at);

        if ( (index == 0) ||
             (index == m_size) )
        {
            m_insert(index,
                     _count,
                     copies(_value));
        }
        else if (_count != 0)
        {
            // copied before anything moves, for it may be what does
            const Type value(_value);

            m_insert(index,
                     _count,
                     copies(value));
        }

        return m_iterator(m_first + index);
    }

    /**
     * @brief Puts copies of what is from one iterator to another before an
     *        element.
     *
     * @param[in] _at     where: the element, or the end.
     * @param[in] _first  the first; not of this deque.
     * @param[in] _last   the end.
     * @return an iterator to the first of them, or to the element if there are
     *         none.
     * @throws re_std::length_error if there would be more than max_size().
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
        typedef typename iterator_traits<Iterator>::iterator_category category;

        const size_type index = m_index(_at);

        m_insert_from(index,
                      _first,
                      _last,
                      category());

        return m_iterator(m_first + index);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Moves an element to the place before the first.
     *
     * @param[in,out] _value  the element.
     * @throws re_std::length_error if there would be more than max_size().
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
     * @throws re_std::length_error if there would be more than max_size().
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
     * @throws re_std::length_error if there would be more than max_size().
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
        const size_type index = m_index(_at);

        m_insert(index,
                 _list.size(),
                 listed(_list.begin()));

        return m_iterator(m_first + index);
    }

    /**
     * @brief Makes an element before the first.
     *
     * @param[in] _args  what of; it may be one of the deque's.
     * @return the element.
     * @throws re_std::length_error if there would be more than max_size().
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    reference
    emplace_front(
        Args&&... _args
    )
    {
        m_open_front();

        Type* const to = m_at(m_first - 1);

        work::make(m_head.memory(),
                   to,
                   re_std::forward<Args>(_args)...);
        --m_first;
        ++m_size;

        return *to;
    }

    /**
     * @brief Makes an element after the last.
     *
     * @param[in] _args  what of; it may be one of the deque's.
     * @return the element.
     * @throws re_std::length_error if there would be more than max_size().
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    reference
    emplace_back(
        Args&&... _args
    )
    {
        m_open_back();

        Type* const to = m_at(m_first + m_size);

        work::make(m_head.memory(),
                   to,
                   re_std::forward<Args>(_args)...);
        ++m_size;

        return *to;
    }

    /**
     * @brief Makes an element before another.
     *
     * @param[in] _at    where: the other, or the end.
     * @param[in] _args  what of; it may be one of the deque's.
     * @return an iterator to it.
     * @throws re_std::length_error if there would be more than max_size().
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    iterator
    emplace(
        const_iterator _at,
        Args&&...      _args
    )
    {
        const size_type index = m_index(_at);

        if (index == m_size)
        {
            emplace_back(re_std::forward<Args>(_args)...);
        }
        else if (index == 0)
        {
            emplace_front(re_std::forward<Args>(_args)...);
        }
        else
        {
            m_emplace_within(index,
                             re_std::forward<Args>(_args)...);
        }

        return m_iterator(m_first + index);
    }

    /**
     * @brief Puts copies of the elements of a range before the first (C++23).
     *
     * @param[in] _range  the range, not of this deque; they keep its order.
     * @throws re_std::length_error if there would be more than max_size().
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, Type, void>::type
    prepend_range(
        Range&& _range
    )
    {
        m_prepend_range(_range,
                        internal::vector_counts<Range>());

        return;
    }

    /**
     * @brief Puts copies of the elements of a range after the last (C++23).
     *
     * @param[in] _range  the range; not of this deque.
     * @throws re_std::length_error if there would be more than max_size().
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, Type, void>::type
    append_range(
        Range&& _range
    )
    {
        m_append_range(_range,
                       internal::vector_counts<Range>());

        return;
    }

    /**
     * @brief Puts copies of the elements of a range before an element (C++23).
     *
     * @param[in] _at     where: the element, or the end.
     * @param[in] _range  the range; not of this deque.
     * @return an iterator to the first of them, or to the element if there are
     *         none.
     * @throws re_std::length_error if there would be more than max_size().
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, Type, iterator>::type
    insert_range(
        const_iterator _at,
        Range&&        _range
    )
    {
        const size_type index = m_index(_at);

        m_insert_range(index,
                       _range,
                       internal::vector_counts<Range>());

        return m_iterator(m_first + index);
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
        Type* const gone = m_at(m_first);

        work::unmake(m_head.memory(),
                     gone,
                     gone + 1);
        ++m_first;
        --m_size;

        if (m_first % block::count == 0)
        {
            m_trim(1);
        }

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
        --m_size;

        Type* const gone = m_at(m_first + m_size);

        work::unmake(m_head.memory(),
                     gone,
                     gone + 1);

        if ((m_first + m_size) % block::count == 0)
        {
            m_trim(1);
        }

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
    )
    {
        return m_erase(m_index(_at),
                       1);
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
    )
    {
        return m_erase(m_index(_first),
                       static_cast<size_type>(_last - _first));
    }

    /**
     * @brief Takes all elements away.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    clear() RE_STD_NOEXCEPT
    {
        m_cut_back(0);

        return;
    }

    /**
     * @brief Swaps two deques, by exchanging what they hold.
     *
     * @warning Where the allocators do not go with the elements they have to be
     *          equal, as std's have to.
     *
     * @param[in,out] _other  the other.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        deque& _other
    ) RE_STD_NOEXCEPT_IF(memory::always_equal)
    {
        re_std::swap(m_head.away,
                     _other.m_head.away);
        re_std::swap(m_room,
                     _other.m_room);
        re_std::swap(m_first,
                     _other.m_first);
        re_std::swap(m_size,
                     _other.m_size);
        internal::container_follow<memory::follows_swap>::swap(
            m_head.memory(),
            _other.m_head.memory());

        return;
    }

private:
    // reading, moving, listed
    //   type: what new elements are made of: copies of those of a deque from a
    // place on, the same, moved from there, and copies of those of a list in
    // braces.
    typedef internal::deque_reading<Type, Allocator> reading;
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        typedef internal::container_run<move_iterator<iterator>,
                                        Type,
                                        Allocator>
            moving;
        typedef internal::container_run<const Type*, Type, Allocator> listed;
    #endif

    // m_head
    //   the allocator; and the map, whose slots have a block each, or null.
    // Those with a block follow each other.
    internal::container_head<Allocator, typename map_memory::pointer> m_head;

    // m_room
    //   how many slots the map has. One of them comes after the last block with
    // elements, as long as there is a map, for that is where the end may be.
    size_type m_room;

    // m_first
    //   the place of the first element.
    size_type m_first;

    // m_size
    //   how many elements there are.
    size_type m_size;

    // -------------------------------------------------------------------------
    // guards
    // -------------------------------------------------------------------------

    // undoing
    //   class: gives back all that a deque has at its end, unless that is kept:
    // where a constructor throws there is no destructor that would.
    class undoing
    {
    public:
        RE_STD_CONSTEXPR_CPP20 explicit
        undoing(
            deque& _of
        ) RE_STD_NOEXCEPT
            : m_of(re_std::addressof(_of))
        {}

        RE_STD_CONSTEXPR_CPP20
        ~undoing()
        {
            if (m_of != 0)
            {
                m_of->m_give_back();
            }
        }

        RE_STD_CONSTEXPR_CPP20
        void
        keep() RE_STD_NOEXCEPT
        {
            m_of = 0;

            return;
        }

    private:
        undoing(const undoing&);
        undoing& operator=(const undoing&);

        deque* m_of;
    };

    // cutting
    //   class: takes the elements away at its end that have come after those
    // that were there, unless they are kept.
    class cutting
    {
    public:
        RE_STD_CONSTEXPR_CPP20 explicit
        cutting(
            deque& _of
        ) RE_STD_NOEXCEPT
            : m_of(re_std::addressof(_of)),
              m_size(_of.m_size)
        {}

        RE_STD_CONSTEXPR_CPP20
        ~cutting()
        {
            if (m_of != 0)
            {
                m_of->m_cut_back(m_size);
            }
        }

        RE_STD_CONSTEXPR_CPP20
        void
        keep() RE_STD_NOEXCEPT
        {
            m_of = 0;

            return;
        }

    private:
        cutting(const cutting&);
        cutting& operator=(const cutting&);

        deque*    m_of;
        size_type m_size;
    };

    // trimming
    //   class: gives blocks without elements back at its end, unless they are
    // kept: those that were got for elements that did not come.
    class trimming
    {
    public:
        RE_STD_CONSTEXPR_CPP20 explicit
        trimming(
            deque& _of
        ) RE_STD_NOEXCEPT
            : m_of(re_std::addressof(_of))
        {}

        RE_STD_CONSTEXPR_CPP20
        ~trimming()
        {
            if (m_of != 0)
            {
                m_of->m_trim(1);
            }
        }

        RE_STD_CONSTEXPR_CPP20
        void
        keep() RE_STD_NOEXCEPT
        {
            m_of = 0;

            return;
        }

    private:
        trimming(const trimming&);
        trimming& operator=(const trimming&);

        deque* m_of;
    };

    // making
    //   class: new elements, in places that have blocks and no elements. Those
    // that are there at its end are destroyed, unless they are kept.
    class making
    {
    public:
        RE_STD_CONSTEXPR_CPP20
        making(
            deque&    _of,
            size_type _place
        ) RE_STD_NOEXCEPT
            : m_of(_of),
              m_place(_place),
              m_count(0)
        {}

        RE_STD_CONSTEXPR_CPP20
        ~making()
        {
            m_of.m_unmake(m_place,
                          m_count);
        }

        /**
         * @brief Makes elements, a block at a time.
         *
         * @param[in]     _count   how many.
         * @param[in,out] _source  what they are made of.
         */
        template<typename Source>
        RE_STD_CONSTEXPR_CPP20
        void
        make(
            size_type _count,
            Source&   _source
        )
        {
            while (m_count != _count)
            {
                const size_type step = m_step(m_place + m_count,
                                              _count - m_count);
                Type* const     at   = m_of.m_at(m_place + m_count);

                _source.build(m_of.m_head.memory(),
                              at,
                              at + step);
                m_count += step;
            }

            return;
        }

        RE_STD_CONSTEXPR_CPP20
        void
        keep() RE_STD_NOEXCEPT
        {
            m_count = 0;

            return;
        }

    private:
        making(const making&);
        making& operator=(const making&);

        deque&    m_of;
        size_type m_place;  // where the first is
        size_type m_count;  // how many there are
    };

    // opening
    //   class: a gap for new elements between others, which go to the end that
    // is nearer. Unless it is filled they come back at its end, as far as they
    // can: where a move throws once more, those that are not back are lost.
    class opening
    {
    public:
        /**
         * @brief Says where a gap is to be.
         *
         * @param[in,out] _of     the deque.
         * @param[in]     _index  how many elements are before it.
         * @param[in]     _count  how wide it is to be; not 0.
         */
        RE_STD_CONSTEXPR_CPP20
        opening(
            deque&    _of,
            size_type _index,
            size_type _count
        ) RE_STD_NOEXCEPT
            : m_of(_of),
              m_index(_index),
              m_count(_count),
              m_moved(0),
              m_is_front(_index < _of.m_size - _index)
        {}

        /**
         * @brief Closes the gap, if nothing has filled it.
         */
        RE_STD_CONSTEXPR_CPP20
        ~opening()
        {
            if (m_count == 0)
            {
                return;
            }

            #if RE_STD_HAS_EXCEPTIONS
                try
                {
                    m_close();
                }
                catch (...)
                {
                    m_lose();
                }
            #else
                m_close();
            #endif
        }

        /**
         * @brief Opens the gap.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        open()
        {
            if (m_is_front)
            {
                m_of.m_extend_front(m_count);
            }
            else
            {
                m_of.m_extend_back(m_count);
            }

            #if RE_STD_LANG_IS_CPP20_OR_HIGHER
                if (re_std::is_constant_evaluated())
                {
                    m_open(false_type());

                    return;
                }
            #endif

            m_open(typename work::by_bytes());

            return;
        }

        /**
         * @brief Gives the place of the gap.
         *
         * @return the place.
         */
        RE_STD_CONSTEXPR_CPP20
        size_type
        start() const RE_STD_NOEXCEPT
        {
            return m_of.m_first + m_index - (m_is_front ? m_count : 0);
        }

        /**
         * @brief Makes the gap a part of the deque, now that it is filled.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        fill() RE_STD_NOEXCEPT
        {
            if (m_is_front)
            {
                m_of.m_first -= m_count;
            }

            m_of.m_size += m_count;
            m_count      = 0;

            return;
        }

    private:
        opening(const opening&);
        opening& operator=(const opening&);

        /**
         * @brief Moves the elements on one side apart from the others, as
         *        bytes.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_open(
            true_type
        ) RE_STD_NOEXCEPT
        {
            if (m_is_front)
            {
                m_of.m_bytes_down(m_of.m_first,
                                  m_of.m_first - m_count,
                                  m_index);
                m_moved = m_index;
            }
            else
            {
                m_moved = m_of.m_size - m_index;
                m_of.m_bytes_up(m_of.m_first + m_index,
                                m_of.m_first + m_index + m_count,
                                m_moved);
            }

            return;
        }

        /**
         * @brief Moves the elements on one side apart from the others, one by
         *        one, the one at the end first.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_open(
            false_type
        )
        {
            if (m_is_front)
            {
                for (; m_moved != m_index; ++m_moved)
                {
                    const size_type place = m_of.m_first + m_moved;

                    m_of.m_move(place,
                                place - m_count);
                }
            }
            else
            {
                for (; m_moved != m_of.m_size - m_index; ++m_moved)
                {
                    const size_type place =
                        m_of.m_first + m_of.m_size - 1 - m_moved;

                    m_of.m_move(place,
                                place + m_count);
                }
            }

            return;
        }

        /**
         * @brief Moves the elements back, the last that has gone first.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_close()
        {
            for (; m_moved != 0; --m_moved)
            {
                if (m_is_front)
                {
                    const size_type place = m_of.m_first + m_moved - 1;

                    m_of.m_move(place - m_count,
                                place);
                }
                else
                {
                    const size_type place =
                        m_of.m_first + m_of.m_size - m_moved;

                    m_of.m_move(place + m_count,
                                place);
                }
            }

            return;
        }

        /**
         * @brief Destroys the elements that have not come back.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_lose() RE_STD_NOEXCEPT
        {
            if (m_is_front)
            {
                m_of.m_unmake(m_of.m_first - m_count,
                              m_moved);
                m_of.m_first += m_moved;
            }
            else
            {
                m_of.m_unmake(m_of.m_first + m_of.m_size + m_count - m_moved,
                              m_moved);
            }

            m_of.m_size -= m_moved;

            return;
        }

        deque&     m_of;
        size_type  m_index;     // how many elements are before it
        size_type  m_count;     // how wide it is; 0 once it is filled
        size_type  m_moved;     // how many have gone to one end
        const bool m_is_front;  // whether that end is the front
    };

    // -------------------------------------------------------------------------
    // places
    // -------------------------------------------------------------------------

    /**
     * @brief Gives the slots of the map.
     *
     * @return the first of them, or null if there is no map.
     */
    RE_STD_CONSTEXPR_CPP20
    away*
    m_slots() const RE_STD_NOEXCEPT
    {
        return internal::container_start(m_head.away,
                                         m_room);
    }

    /**
     * @brief Gives the address of a place.
     *
     * @param[in] _place  the place; its slot has a block.
     * @return the address.
     */
    RE_STD_CONSTEXPR_CPP20
    Type*
    m_at(
        size_type _place
    ) const RE_STD_NOEXCEPT
    {
        return internal::container_address(m_slots()[_place / block::count]) +
               (_place % block::count);
    }

    /**
     * @brief Makes an iterator of a place.
     *
     * @param[in] _place  the place: an element's, or the end.
     * @return the iterator.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    m_iterator(
        size_type _place
    ) const RE_STD_NOEXCEPT
    {
        if (m_room == 0)
        {
            return iterator();
        }

        return iterator(m_slots() + (_place / block::count),
                        _place % block::count);
    }

    /**
     * @brief Finds the number of the element that an iterator is at.
     *
     * @param[in] _at  the iterator.
     * @return the number; that of the elements, for the end.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    m_index(
        const const_iterator& _at
    ) const RE_STD_NOEXCEPT
    {
        return static_cast<size_type>(_at - begin());
    }

    /**
     * @brief Finds how many of some elements lie side by side.
     *
     * @param[in] _place  the place of the first of them.
     * @param[in] _count  how many they are.
     * @return the count, up to the end of the block.
     */
    static RE_STD_CONSTEXPR_CPP20
    size_type
    m_step(
        size_type _place,
        size_type _count
    ) RE_STD_NOEXCEPT
    {
        const size_type left = block::count - (_place % block::count);

        return (_count < left) ? _count : left;
    }

    /**
     * @brief Gives the slot after that of the last element.
     *
     * @return the slot; that of the first place, if there is no element.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    m_slot_end() const RE_STD_NOEXCEPT
    {
        return (m_size == 0)
                   ? (m_first / block::count)
                   : (((m_first + m_size - 1) / block::count) + 1);
    }

    // -------------------------------------------------------------------------
    // room
    // -------------------------------------------------------------------------

    /**
     * @brief Makes the deque one that has nothing, whatever it had.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_forget() RE_STD_NOEXCEPT
    {
        m_head.away = typename map_memory::pointer();
        m_room      = 0;
        m_first     = 0;
        m_size      = 0;

        return;
    }

    /**
     * @brief Destroys the elements, and gives back the blocks and the map.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_give_back() RE_STD_NOEXCEPT
    {
        if (m_room != 0)
        {
            away* const   slots = m_slots();
            map_allocator maps(m_head.memory());

            m_unmake(m_first,
                     m_size);

            for (size_type slot = 0; slot != m_room; ++slot)
            {
                if (!(slots[slot] == away()))
                {
                    m_drop(slots[slot]);
                }
            }

            map_work::unmake(maps,
                             slots,
                             slots + m_room);
            map_memory::give(maps,
                             m_head.away,
                             m_room);
        }

        m_forget();

        return;
    }

    /**
     * @brief Takes over what another deque has; this one has nothing.
     *
     * @param[in,out] _other  the other, which then has nothing.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_take_over(
        deque& _other
    ) RE_STD_NOEXCEPT
    {
        m_head.away = _other.m_head.away;
        m_room      = _other.m_room;
        m_first     = _other.m_first;
        m_size      = _other.m_size;
        _other.m_forget();

        return;
    }

    /**
     * @brief Gives a block back.
     *
     * @param[in,out] _slot  the slot it is in, which is then empty.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_drop(
        away& _slot
    ) RE_STD_NOEXCEPT
    {
        memory::give(m_head.memory(),
                     _slot,
                     block::count);
        _slot = away();

        return;
    }

    /**
     * @brief Gives blocks without elements back.
     *
     * @param[in] _spare  how many may stay on each side of those with elements.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_trim(
        size_type _spare
    ) RE_STD_NOEXCEPT
    {
        away* const slots = m_slots();

        for (size_type slot = m_slot_end() + _spare;
             ( (slot < m_room) && (!(slots[slot] == away())) );
             ++slot)
        {
            m_drop(slots[slot]);
        }

        for (size_type slot = m_first / block::count;
             ( (slot > _spare) && (!(slots[slot - 1 - _spare] == away())) );
             --slot)
        {
            m_drop(slots[slot - 1 - _spare]);
        }

        return;
    }

    /**
     * @brief Sees to it that the map has slots enough: some before that of the
     *        first element, some after that of the last, and one for the end.
     *
     * @param[in] _before  how many before.
     * @param[in] _after   how many after.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_make_slots(
        size_type _before,
        size_type _after
    )
    {
        const size_type first = m_first / block::count;
        const size_type end   = m_slot_end();

        if ( (first >= _before) &&
             (end + _after < m_room) )
        {
            return;
        }

        // blocks without elements go along with the others
        away* const slots = m_slots();
        size_type   low   = first;
        size_type   high  = end;

        while ( (m_room != 0)  &&
                (low != 0)     &&
                (!(slots[low - 1] == away())) )
        {
            --low;
        }

        while ( (high < m_room) &&
                (!(slots[high] == away())) )
        {
            ++high;
        }

        const size_type blocks = high - low;
        const size_type before =
            (_before > first - low) ? _before : (first - low);
        const size_type after  = (_after > high - end) ? _after : (high - end);
        const size_type needed = before + (end - first) + after + 1;

        // in a map that is half empty they go to its middle, and otherwise to
        // that of one twice as large as they need
        const bool      is_new = (needed > m_room / 2);
        const size_type room   = (!is_new)    ? m_room
                                 : (needed > 4) ? (needed * 2)
                                                : 8;
        const size_type there  = before + ((room - needed) / 2);
        const size_type to     = there - (first - low);

        if (is_new)
        {
            m_new_map(room,
                      low,
                      to,
                      blocks);
        }
        else
        {
            m_shift_map(low,
                        to,
                        blocks);
        }

        m_first = (there * block::count) + (m_first % block::count);

        return;
    }

    /**
     * @brief Gets another map, and moves the blocks to it.
     *
     * @param[in] _room    how many slots it has.
     * @param[in] _from    the slot of the first block in the old one.
     * @param[in] _to      the slot of the first block in the new one.
     * @param[in] _blocks  how many blocks there are.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_new_map(
        size_type _room,
        size_type _from,
        size_type _to,
        size_type _blocks
    )
    {
        map_allocator                           maps(m_head.memory());
        internal::container_room<map_allocator> fresh(maps,
                                                      _room);
        away* const                             slots = m_slots();
        away* const                             to    = fresh.start();

        for (size_type slot = 0; slot != _room; ++slot)
        {
            const bool is_block = ( (slot >= _to) &&
                                    (slot - _to < _blocks) );

            map_work::make(maps,
                           to + slot,
                           is_block ? slots[_from + (slot - _to)] : away());
        }

        if (m_room != 0)
        {
            map_work::unmake(maps,
                             slots,
                             slots + m_room);
        }

        // the old one goes back in the place of the new one
        const typename map_memory::pointer old = m_head.away;

        m_head.away = fresh.at;
        fresh.at    = old;
        fresh.count = m_room;
        m_room      = _room;

        return;
    }

    /**
     * @brief Moves the blocks to other slots of the map.
     *
     * @param[in] _from    the slot of the first block.
     * @param[in] _to      the slot it is to have.
     * @param[in] _blocks  how many blocks there are.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_shift_map(
        size_type _from,
        size_type _to,
        size_type _blocks
    ) RE_STD_NOEXCEPT
    {
        away* const slots = m_slots();

        for (size_type i = 0; i != _blocks; ++i)
        {
            // from the side that they go to
            const size_type at = (_to < _from) ? i : (_blocks - 1 - i);

            slots[_to + at] = slots[_from + at];
        }

        for (size_type slot = _from; slot != _from + _blocks; ++slot)
        {
            if ( (slot < _to) ||
                 (slot - _to >= _blocks) )
            {
                slots[slot] = away();
            }
        }

        return;
    }

    /**
     * @brief Finds how many blocks more it takes for some elements.
     *
     * @param[in] _count  how many elements.
     * @param[in] _left   for how many of them there is room in a block that has
     *                    others.
     * @return the count.
     */
    static RE_STD_CONSTEXPR_CPP20
    size_type
    m_blocks(
        size_type _count,
        size_type _left
    ) RE_STD_NOEXCEPT
    {
        return (_count > _left)
                   ? (((_count - _left - 1) / block::count) + 1)
                   : 0;
    }

    /**
     * @brief Gives the first place of a deque without elements anew, so that
     *        those to come have a whole block, one that is there if there is
     *        one.
     *
     * @param[in] _is_front  whether they are to come at the front.
     * @param[in] _count     how many are to come.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_begin_anew(
        bool      _is_front,
        size_type _count
    )
    {
        if (_count > max_size() - m_size)
        {
            internal::container_throw_length_error("re_std::deque");
        }

        if (m_size != 0)
        {
            return;
        }

        // the slot of the first place has a block, or the one before it; where
        // neither does, room was refused, and this comes to the same place
        // however often it is
        size_type slot = (m_room != 0) ? (m_first / block::count) : 0;

        if ( (slot != 0) &&
             (m_slots()[slot] == away()) )
        {
            --slot;
        }

        m_first = (slot + (_is_front ? 1 : 0)) * block::count;

        return;
    }

    /**
     * @brief Gets blocks for elements that are to come after the last.
     *
     * @param[in] _count  how many; not 0.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_extend_back(
        size_type _count
    )
    {
        m_begin_anew(false,
                     _count);

        const size_type more = m_blocks(
            _count,
            (m_slot_end() * block::count) - (m_first + m_size));

        m_make_slots(0,
                     more);

        away* const     slots = m_slots();
        const size_type end   = m_slot_end();

        for (size_type slot = end; slot != end + more; ++slot)
        {
            if (slots[slot] == away())
            {
                size_type spare = m_first / block::count;

                // the farthest of those that wait at the front
                while ( (spare != 0) &&
                        (!(slots[spare - 1] == away())) )
                {
                    --spare;
                }

                m_get_block(slot,
                            spare,
                            (spare != m_first / block::count));
            }
        }

        return;
    }

    /**
     * @brief Gets blocks for elements that are to come before the first.
     *
     * @param[in] _count  how many; not 0.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_extend_front(
        size_type _count
    )
    {
        m_begin_anew(true,
                     _count);

        const size_type more = m_blocks(_count,
                                        m_first % block::count);

        m_make_slots(more,
                     0);

        away* const     slots = m_slots();
        const size_type first = m_first / block::count;

        for (size_type slot = first; slot != first - more; --slot)
        {
            if (slots[slot - 1] == away())
            {
                size_type spare = m_slot_end();

                // the farthest of those that wait at the back
                while ( (spare != m_room) &&
                        (!(slots[spare] == away())) )
                {
                    ++spare;
                }

                m_get_block(slot - 1,
                            spare - 1,
                            (spare != m_slot_end()));
            }
        }

        return;
    }

    /**
     * @brief Gives a slot a block.
     *
     * @param[in] _slot      the slot, which has none.
     * @param[in] _spare     the slot of a block that waits.
     * @param[in] _is_spare  whether there is one.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_get_block(
        size_type _slot,
        size_type _spare,
        bool      _is_spare
    )
    {
        away* const slots = m_slots();

        if (_is_spare)
        {
            slots[_slot]  = slots[_spare];
            slots[_spare] = away();
        }
        else
        {
            slots[_slot] = memory::take(m_head.memory(),
                                        block::count);
        }

        return;
    }

    /**
     * @brief Sees to it that there is room for one element after the last.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_open_back()
    {
        // the last one's block has room, but for one time in many
        if ( (m_size == 0) ||
             ((m_first + m_size) % block::count == 0) )
        {
            m_extend_back(1);
        }

        return;
    }

    /**
     * @brief Sees to it that there is room for one element before the first.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_open_front()
    {
        if ( (m_size == 0) ||
             (m_first % block::count == 0) )
        {
            m_extend_front(1);
        }

        return;
    }

    // -------------------------------------------------------------------------
    // elements
    // -------------------------------------------------------------------------

    /**
     * @brief Destroys elements, and leaves their places as they are.
     *
     * @param[in] _place  the place of the first.
     * @param[in] _count  how many.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_unmake(
        size_type _place,
        size_type _count
    ) RE_STD_NOEXCEPT
    {
        if (work::silently::value)
        {
            return;
        }

        while (_count != 0)
        {
            const size_type step = m_step(_place,
                                          _count);
            Type* const     at   = m_at(_place);

            work::unmake(m_head.memory(),
                         at,
                         at + step);
            _place += step;
            _count -= step;
        }

        return;
    }

    /**
     * @brief Moves an element to a place that has none.
     *
     * @param[in] _from  its place.
     * @param[in] _to    the other place.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_move(
        size_type _from,
        size_type _to
    )
    {
        Type* const from = m_at(_from);

        work::make(m_head.memory(),
                   m_at(_to),
                   internal::container_pass(*from));
        work::unmake(m_head.memory(),
                     from,
                     from + 1);

        return;
    }

    /**
     * @brief Moves the bytes of elements to places that come before theirs.
     *
     * @param[in] _from   the place of the first.
     * @param[in] _to     the place it goes to.
     * @param[in] _count  how many.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_bytes_down(
        size_type _from,
        size_type _to,
        size_type _count
    ) RE_STD_NOEXCEPT
    {
        while (_count != 0)
        {
            const size_type step = m_step(_to,
                                          m_step(_from,
                                                 _count));

            std::memmove(static_cast<void*>(m_at(_to)),
                         static_cast<const void*>(m_at(_from)),
                         step * sizeof(Type));
            _from  += step;
            _to    += step;
            _count -= step;
        }

        return;
    }

    /**
     * @brief Moves the bytes of elements to places that come after theirs, the
     *        last ones first.
     *
     * @param[in] _from   the place of the first.
     * @param[in] _to     the place it goes to.
     * @param[in] _count  how many.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_bytes_up(
        size_type _from,
        size_type _to,
        size_type _count
    ) RE_STD_NOEXCEPT
    {
        while (_count != 0)
        {
            // as many as end both blocks
            const size_type from = ((_from + _count - 1) % block::count) + 1;
            const size_type to   = ((_to + _count - 1) % block::count) + 1;
            const size_type both = (from < to) ? from : to;
            const size_type step = (_count < both) ? _count : both;

            _count -= step;
            std::memmove(static_cast<void*>(m_at(_to + _count)),
                         static_cast<const void*>(m_at(_from + _count)),
                         step * sizeof(Type));
        }

        return;
    }

    /**
     * @brief Moves elements over others that come before them.
     *
     * @param[in] _from   the place of the first.
     * @param[in] _to     the place it goes to.
     * @param[in] _count  how many.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_shift_down(
        size_type _from,
        size_type _to,
        size_type _count
    )
    {
        if (m_goes_by_bytes())
        {
            m_bytes_down(_from,
                         _to,
                         _count);

            return;
        }

        iterator from = m_iterator(_from);
        iterator to   = m_iterator(_to);

        for (; _count != 0; --_count)
        {
            *to = internal::container_pass(*from);
            ++to;
            ++from;
        }

        return;
    }

    /**
     * @brief Moves elements over others that come after them, the last first.
     *
     * @param[in] _from   the place of the first.
     * @param[in] _to     the place it goes to.
     * @param[in] _count  how many.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_shift_up(
        size_type _from,
        size_type _to,
        size_type _count
    )
    {
        if (m_goes_by_bytes())
        {
            m_bytes_up(_from,
                       _to,
                       _count);

            return;
        }

        iterator from = m_iterator(_from + _count);
        iterator to   = m_iterator(_to + _count);

        for (; _count != 0; --_count)
        {
            --to;
            --from;
            *to = internal::container_pass(*from);
        }

        return;
    }

    /**
     * @brief Finds whether elements are moved as bytes.
     *
     * @return true when they are; never in a constant expression.
     */
    static RE_STD_CONSTEXPR_CPP20
    bool
    m_goes_by_bytes() RE_STD_NOEXCEPT
    {
        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            if (re_std::is_constant_evaluated())
            {
                return false;
            }
        #endif

        return work::by_bytes::value;
    }

    /**
     * @brief Takes the elements after some away.
     *
     * @param[in] _size  how many stay.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_cut_back(
        size_type _size
    ) RE_STD_NOEXCEPT
    {
        m_unmake(m_first + _size,
                 m_size - _size);
        m_size = _size;
        m_trim(1);

        return;
    }

    /**
     * @brief Takes elements away.
     *
     * @param[in] _index  how many are before them.
     * @param[in] _count  how many they are.
     * @return an iterator to the one after them.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    m_erase(
        size_type _index,
        size_type _count
    )
    {
        const size_type behind = m_size - _index - _count;

        if (_count != 0)
        {
            if (_index < behind)
            {
                m_shift_up(m_first,
                           m_first + _count,
                           _index);
                m_unmake(m_first,
                         _count);
                m_first += _count;
                m_size  -= _count;
                m_trim(1);
            }
            else
            {
                m_shift_down(m_first + _index + _count,
                             m_first + _index,
                             behind);
                m_cut_back(m_size - _count);
            }
        }

        return m_iterator(m_first + _index);
    }

    /**
     * @brief Makes new elements.
     *
     * @param[in] _index   how many are to be before them.
     * @param[in] _count   how many.
     * @param[in] _source  what they are made of.
     */
    template<typename Source>
    RE_STD_CONSTEXPR_CPP20
    void
    m_insert(
        size_type _index,
        size_type _count,
        Source    _source
    )
    {
        if (_index == m_size)
        {
            m_append(_count,
                     internal::container_pass(_source));
        }
        else if (_index == 0)
        {
            m_prepend(_count,
                      internal::container_pass(_source));
        }
        else if (_count != 0)
        {
            trimming guard(*this);
            opening  gap(*this,
                         _index,
                         _count);

            gap.open();

            making fresh(*this,
                         gap.start());

            fresh.make(_count,
                       _source);
            fresh.keep();
            gap.fill();
            guard.keep();
        }

        return;
    }

    /**
     * @brief Makes new elements after the last, of a type that need not move.
     *
     * @param[in] _count   how many.
     * @param[in] _source  what they are made of.
     */
    template<typename Source>
    RE_STD_CONSTEXPR_CPP20
    void
    m_append(
        size_type _count,
        Source    _source
    )
    {
        if (_count == 0)
        {
            return;
        }

        trimming guard(*this);

        m_extend_back(_count);

        making fresh(*this,
                     m_first + m_size);

        fresh.make(_count,
                   _source);
        fresh.keep();
        guard.keep();
        m_size += _count;

        return;
    }

    /**
     * @brief Makes new elements before the first, of a type that need not move.
     *
     * @param[in] _count   how many.
     * @param[in] _source  what they are made of.
     */
    template<typename Source>
    RE_STD_CONSTEXPR_CPP20
    void
    m_prepend(
        size_type _count,
        Source    _source
    )
    {
        if (_count == 0)
        {
            return;
        }

        trimming guard(*this);

        m_extend_front(_count);

        making fresh(*this,
                     m_first - _count);

        fresh.make(_count,
                   _source);
        fresh.keep();
        guard.keep();
        m_first -= _count;
        m_size  += _count;

        return;
    }

    /**
     * @brief Gives the elements new values, and makes more of them or takes
     *        some away.
     *
     * @param[in] _count   how many there are to be.
     * @param[in] _source  what they are made of.
     */
    template<typename Source>
    RE_STD_CONSTEXPR_CPP20
    void
    m_assign(
        size_type _count,
        Source    _source
    )
    {
        const size_type both = (_count < m_size) ? _count : m_size;

        for (size_type done = 0; done != both;)
        {
            const size_type step = m_step(m_first + done,
                                          both - done);
            Type* const     at   = m_at(m_first + done);

            _source.assign(at,
                           at + step);
            done += step;
        }

        if (_count > m_size)
        {
            m_append(_count - m_size,
                     internal::container_pass(_source));
        }
        else
        {
            m_cut_back(_count);
        }

        return;
    }

    // -------------------------------------------------------------------------
    // elements of iterators
    // -------------------------------------------------------------------------

    /**
     * @brief Makes new elements of what can be counted, after the last.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    void
    m_append_from(
        Iterator _first,
        Iterator _last,
        forward_iterator_tag
    )
    {
        m_append(static_cast<size_type>(re_std::distance(_first, _last)),
                 internal::container_run<Iterator, Type, Allocator>(_first));

        return;
    }

    /**
     * @brief Makes new elements of what can be read once, after the last.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    void
    m_append_from(
        Iterator _first,
        Iterator _last,
        input_iterator_tag
    )
    {
        cutting guard(*this);

        for (; _first != _last; ++_first)
        {
            #if RE_STD_LANG_IS_CPP11_OR_HIGHER
                emplace_back(*_first);
            #else
                push_back(Type(*_first));
            #endif
        }

        guard.keep();

        return;
    }

    /**
     * @brief Makes new elements of what can be counted.
     *
     * @param[in] _index  how many are to be before them.
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    void
    m_insert_from(
        size_type _index,
        Iterator  _first,
        Iterator  _last,
        forward_iterator_tag
    )
    {
        m_insert(_index,
                 static_cast<size_type>(re_std::distance(_first, _last)),
                 internal::container_run<Iterator, Type, Allocator>(_first));

        return;
    }

    /**
     * @brief Makes new elements of what can be read once: after the last, or in
     *        a deque of their own first.
     *
     * @param[in] _index  how many are to be before them.
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    void
    m_insert_from(
        size_type _index,
        Iterator  _first,
        Iterator  _last,
        input_iterator_tag
    )
    {
        if (_index == m_size)
        {
            m_append_from(_first,
                          _last,
                          input_iterator_tag());

            return;
        }

        deque fresh(m_head.memory());

        fresh.m_append_from(_first,
                            _last,
                            input_iterator_tag());
        m_insert_all(_index,
                     fresh);

        return;
    }

    /**
     * @brief Moves the elements of another deque between those of this one.
     *
     * @param[in]     _index  how many are to be before them.
     * @param[in,out] _other  the other.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_insert_all(
        size_type _index,
        deque&    _other
    )
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            m_insert(_index,
                     _other.m_size,
                     moving(move_iterator<iterator>(_other.begin())));
        #else
            m_insert(_index,
                     _other.m_size,
                     reading(_other.begin()));
        #endif

        return;
    }

    /**
     * @brief Gives the elements the values of what can be counted.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    void
    m_assign_from(
        Iterator _first,
        Iterator _last,
        forward_iterator_tag
    )
    {
        m_assign(static_cast<size_type>(re_std::distance(_first, _last)),
                 internal::container_run<Iterator, Type, Allocator>(_first));

        return;
    }

    /**
     * @brief Gives the elements the values of what can be read once.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    void
    m_assign_from(
        Iterator _first,
        Iterator _last,
        input_iterator_tag
    )
    {
        size_type done = 0;

        for (iterator at = begin();
             ( (done != m_size) && (_first != _last) );
             ++_first, (void)++done)
        {
            *at = *_first;
            ++at;
        }

        m_cut_back(done);
        m_append_from(_first,
                      _last,
                      input_iterator_tag());

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes an element between two others.
     *
     * @param[in] _index  how many are to be before it.
     * @param[in] _args   what of.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    void
    m_emplace_within(
        size_type _index,
        Args&&... _args
    )
    {
        typedef internal::container_moved<Type, Allocator> moved;

        // it is made before anything moves, for it may be made of what does
        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            if constexpr (is_constructible<Type, Args...>::value)
            {
                if (re_std::is_constant_evaluated())
                {
                    Type value(re_std::forward<Args>(_args)...);

                    m_insert(_index,
                             1,
                             moved(value));

                    return;
                }
            }
        #endif

        internal::container_spare<Type, Allocator> spare(
            m_head.memory(),
            re_std::forward<Args>(_args)...);

        m_insert(_index,
                 1,
                 moved(spare.value()));

        return;
    }

    // -------------------------------------------------------------------------
    // elements of ranges
    // -------------------------------------------------------------------------

    /**
     * @brief Makes new elements of a range that can be counted, after the last.
     *
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    void
    m_append_range(
        Range& _range,
        true_type
    )
    {
        const size_type count =
            static_cast<size_type>(internal::vector_count(_range));

        m_append(count,
                 internal::vector_run_at<Type, Allocator>(
                     ranges::begin(_range)));

        return;
    }

    /**
     * @brief Makes new elements of a range that can be counted, before the
     *        first.
     *
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    void
    m_prepend_range(
        Range& _range,
        true_type
    )
    {
        const size_type count =
            static_cast<size_type>(internal::vector_count(_range));

        m_prepend(count,
                  internal::vector_run_at<Type, Allocator>(
                      ranges::begin(_range)));

        return;
    }

    /**
     * @brief Makes new elements of a range that can be read once, before the
     *        first.
     *
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    void
    m_prepend_range(
        Range& _range,
        false_type
    )
    {
        m_insert_range(0,
                       _range,
                       false_type());

        return;
    }

    /**
     * @brief Makes new elements of a range that can be read once, after the
     *        last.
     *
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    void
    m_append_range(
        Range& _range,
        false_type
    )
    {
        cutting    guard(*this);
        auto       at  = ranges::begin(_range);
        const auto end = ranges::end(_range);

        for (; at != end; ++at)
        {
            emplace_back(*at);
        }

        guard.keep();

        return;
    }

    /**
     * @brief Makes new elements of a range that can be counted.
     *
     * @param[in] _index  how many are to be before them.
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    void
    m_insert_range(
        size_type _index,
        Range&    _range,
        true_type
    )
    {
        const size_type count =
            static_cast<size_type>(internal::vector_count(_range));

        m_insert(_index,
                 count,
                 internal::vector_run_at<Type, Allocator>(
                     ranges::begin(_range)));

        return;
    }

    /**
     * @brief Makes new elements of a range that can be read once.
     *
     * @param[in] _index  how many are to be before them.
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    void
    m_insert_range(
        size_type _index,
        Range&    _range,
        false_type
    )
    {
        if (_index == m_size)
        {
            m_append_range(_range,
                           false_type());

            return;
        }

        deque fresh(m_head.memory());

        fresh.m_append_range(_range,
                             false_type());
        m_insert_all(_index,
                     fresh);

        return;
    }

    /**
     * @brief Gives the elements the values of a range that can be counted.
     *
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    void
    m_assign_range(
        Range& _range,
        true_type
    )
    {
        const size_type count =
            static_cast<size_type>(internal::vector_count(_range));

        m_assign(count,
                 internal::vector_run_at<Type, Allocator>(
                     ranges::begin(_range)));

        return;
    }

    /**
     * @brief Gives the elements the values of a range that can be read once.
     *
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    void
    m_assign_range(
        Range& _range,
        false_type
    )
    {
        auto       from = ranges::begin(_range);
        const auto end  = ranges::end(_range);
        iterator   to   = begin();
        size_type  done = 0;

        for (; ( (done != m_size) && (from != end) ); ++from, (void)++done)
        {
            *to = *from;
            ++to;
        }

        m_cut_back(done);

        for (; from != end; ++from)
        {
            emplace_back(*from);
        }

        return;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER
};


//==============================================================================
// 2.  WHAT A DEQUE IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Iterator,
         typename Allocator =
             allocator<typename iterator_traits<Iterator>::value_type>,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_allocator<Allocator> >
deque(
    Iterator,
    Iterator,
    Allocator = Allocator()
)
    -> deque<typename iterator_traits<Iterator>::value_type,
             Allocator>;

template<typename Range,
         typename Value     = range_value_t<Range>,
         typename Allocator = allocator<Value>,
         typename           = internal::container_if_allocator<Allocator> >
deque(
    from_range_t,
    Range&&,
    Allocator = Allocator()
)
    -> deque<Value, Allocator>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_DEQUE_HPP
