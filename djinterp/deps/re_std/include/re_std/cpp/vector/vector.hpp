/*******************************************************************************
* re_std [vector]                                                     vector.hpp
*
* An array that grows:
*   re_std::vector<Type, Allocator> keeps its elements side by side, in room
* that it moves out of when they no longer fit. It has every member that std's
* has, to C++26, and those of a later standard at every level that can have
* them: append_range and the rest that take a range are there from C++11, and so
* is the reference that emplace_back gives.
*
*   THE ROOM DOUBLES when it is too small, so that a vector built one element at
* a time takes a time in proportion to their number.
*
*   ELEMENTS MOVE where a move cannot throw, or where they cannot be copied, and
* are copied otherwise, as std's are. Those of a trivially copyable type move as
* bytes.
*
*   IF SOMETHING THROWS a member that adds one element, or several at the end,
* leaves the vector as it was, and so does every one that has to get other room.
* One that adds several elsewhere, in room that is there, brings the elements
* back that it has moved apart; if moving them throws once more, those after the
* place are lost, as std allows.
*
*   A VECTOR MAY BE GIVEN ITS OWN ELEMENTS: list.push_back(list.front()),
* list.insert(list.begin(), 3, list.back()) and list.emplace(list.begin(),
* list[2]) are right, whether or not the room moves. What takes two iterators or
* a range takes none of its own, as in std.
*
*   IN A CONSTANT EXPRESSION, from C++20, everything here works with re_std's
* allocator, for a Type that can be made of nothing and assigned to; std's asks
* for std::construct_at first, which re_std does not have. From C++26 on, where
* the compiler has constexpr placement new, any allocator will do. All elements
* must be given back before the expression ends, as std's must.
*
*   VECTOR<BOOL> is a class of its own that keeps bits, as in std, and is in
* ./vector_bool.hpp.
*
*   WHERE THE LEVEL SHOWS. Below C++11 there is no move, no list, no range and
* no emplace, and the allocator itself is asked for what allocator_traits says
* from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::vector, part of re_std's <vector>.
* ./vector_compare.hpp has the comparisons, ./vector_erase.hpp erase and
* erase_if, and ./vector_swap.hpp swap; the umbrella ./vector has all of it.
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
* path:      /include/re_std/cpp/vector/vector.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VECTOR
    ------
2.  WHAT A VECTOR IS DEDUCED FROM
    -----------------------------
*/

#ifndef RE_STD_VECTOR_HPP
#define RE_STD_VECTOR_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "./vector_internal.hpp"             // vector_gap
#include "../iterator/distance.hpp"          // distance
#include "../iterator/iterator_traits.hpp"   // iterator_traits
#include "../iterator/pointer_iterator.hpp"  // pointer_iterator
#include "../iterator/reverse_iterator.hpp"  // reverse_iterator
#include "../memory/addressof.hpp"           // addressof
#include "../memory/allocator.hpp"           // allocator
#include "../memory/container_elements.hpp"  // container_work, _room ...
#include "../memory/container_memory.hpp"    // container_memory, _head
#include "../type_traits/type_identity.hpp"  // type_identity

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "./vector_range.hpp"             // vector_counts, vector_count
    #include "../iterator/move_iterator.hpp"  // move_iterator
    #include "../ranges/from_range.hpp"       // from_range_t
    #include "../ranges/range_value_t.hpp"    // range_value_t
    #include "../ranges/ranges_access.hpp"    // begin, end
    #include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
    #include "../type_traits/is_same.hpp"     // is_same
    #include "../type_traits/remove_cv.hpp"   // remove_cv
    #include "../utility/forward.hpp"         // forward
    #include "../utility/move.hpp"            // move
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../type_traits/is_constant_evaluated.hpp"  // the function
    #include "../type_traits/is_constructible.hpp"       // is_constructible
#endif

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <initializer_list>  // initializer_list
#endif


namespace re_std
{


//==============================================================================
// 1.  VECTOR
//==============================================================================

// vector
//   class: elements of a Type side by side, that the vector owns and that may
// come and go. Allocator gives the room for them.
template<typename Type,
         typename Allocator = allocator<Type> >
class vector
{
    typedef internal::container_memory<Allocator>         memory;
    typedef internal::container_work<Type, Allocator>     work;
    typedef internal::container_room<Allocator>           room;
    typedef internal::container_rollback<Type, Allocator> rollback;

    // blanks, copies, reading, moving
    //   type: what new elements are made of: of nothing, of one value, of
    // elements that lie side by side, and of the same, to be moved from.
    typedef internal::container_blanks<Type, Allocator>           blanks;
    typedef internal::container_copies<Type, Allocator>           copies;
    typedef internal::container_run<const Type*, Type, Allocator> reading;

    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static_assert(is_same<typename remove_cv<Type>::type, Type>::value,
                      "re_std::vector: its elements are not const or volatile");
        static_assert(is_same<typename memory::traits::value_type,
                              Type>::value,
                      "re_std::vector: its allocator is one of its Type");

        typedef internal::container_run<move_iterator<Type*>, Type, Allocator>
            moving;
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
    //   type: an iterator that writes; a class, so that no 0 is one.
    typedef internal::pointer_iterator<Type*, vector> iterator;

    // const_iterator
    //   type: an iterator that reads.
    typedef internal::pointer_iterator<const Type*, vector> const_iterator;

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
     * @brief Makes an empty vector.
     */
    RE_STD_CONSTEXPR_CPP20
    vector() RE_STD_NOEXCEPT_IF(
        is_nothrow_default_constructible<Allocator>::value)
        : m_head(),
          m_size(0),
          m_room(0)
    {}

    /**
     * @brief Makes an empty vector with an allocator.
     *
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    vector(
        const Allocator& _allocator
    ) RE_STD_NOEXCEPT
        : m_head(_allocator),
          m_size(0),
          m_room(0)
    {}

    /**
     * @brief Makes a vector of elements that are made of nothing: zeros, empty
     *        strings.
     *
     * @param[in] _count      how many.
     * @param[in] _allocator  the allocator.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    vector(
        size_type        _count,
        const Allocator& _allocator = Allocator()
    )
        : m_head(_allocator),
          m_size(0),
          m_room(0)
    {
        m_start(_count,
                blanks());
    }

    /**
     * @brief Makes a vector of copies of one value.
     *
     * @param[in] _count      how many.
     * @param[in] _value      the value.
     * @param[in] _allocator  the allocator.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    vector(
        size_type        _count,
        const Type&      _value,
        const Allocator& _allocator = Allocator()
    )
        : m_head(_allocator),
          m_size(0),
          m_room(0)
    {
        m_start(_count,
                copies(_value));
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
    vector(
        Iterator         _first,
        Iterator         _last,
        const Allocator& _allocator = Allocator(),
        typename internal::container_if_iterator<Iterator>::type           = 0
    )
        : m_head(_allocator),
          m_size(0),
          m_room(0)
    {
        typedef typename iterator_traits<Iterator>::iterator_category category;

        m_start_from(_first,
                     _last,
                     category());
    }

    /**
     * @brief Copies a vector.
     *
     * @param[in] _other  the vector.
     */
    RE_STD_CONSTEXPR_CPP20
    vector(
        const vector& _other
    )
        : m_head(memory::for_copy(_other.m_head.memory())),
          m_size(0),
          m_room(0)
    {
        m_start(_other.m_size,
                reading(_other.data()));
    }

    /**
     * @brief Copies a vector, with an allocator of its own.
     *
     * @param[in] _other      the vector.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    vector(
        const vector&                                  _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : m_head(_allocator),
          m_size(0),
          m_room(0)
    {
        m_start(_other.m_size,
                reading(_other.data()));
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the elements of a vector, which is then empty.
     *
     * @param[in,out] _other  the vector.
     */
    RE_STD_CONSTEXPR_CPP20
    vector(
        vector&& _other
    ) RE_STD_NOEXCEPT
        : m_head(re_std::move(_other.m_head)),
          m_size(_other.m_size),
          m_room(_other.m_room)
    {
        _other.m_forget();
    }

    /**
     * @brief Takes the elements of a vector; where the allocators differ each
     *        is moved.
     *
     * @param[in,out] _other      the vector.
     * @param[in]     _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    vector(
        vector&&                                       _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : m_head(_allocator),
          m_size(0),
          m_room(0)
    {
        if ( (memory::always_equal) ||
             (m_head.memory() == _other.m_head.memory()) )
        {
            m_take_over(_other);
        }
        else
        {
            m_start(_other.m_size,
                    moving(move_iterator<Type*>(_other.data())));
        }
    }

    /**
     * @brief Copies the elements of a list.
     *
     * @param[in] _list       the elements.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    vector(
        std::initializer_list<Type> _list,
        const Allocator&            _allocator = Allocator()
    )
        : m_head(_allocator),
          m_size(0),
          m_room(0)
    {
        m_start(_list.size(),
                reading(_list.begin()));
    }

    /**
     * @brief Copies the elements of a range (C++23).
     *
     * @param[in] _range      the range.
     * @param[in] _allocator  the allocator.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    vector(
        from_range_t,
        Range&&          _range,
        const Allocator& _allocator = Allocator(),
        typename internal::container_if_range<Range, Type>::type           = 0
    )
        : m_head(_allocator),
          m_size(0),
          m_room(0)
    {
        m_start_from_range(_range,
                           internal::vector_counts<Range>());
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Destroys the elements, and gives back their room.
     */
    RE_STD_CONSTEXPR_CPP20
    ~vector()
    {
        m_give_back();
    }

    // -------------------------------------------------------------------------
    // assignment
    // -------------------------------------------------------------------------

    /**
     * @brief Copies a vector.
     *
     * @param[in] _other  the vector.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    vector&
    operator=(
        const vector& _other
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
            vector copy(_other,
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
                 reading(_other.data()));

        return *this;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the elements of a vector; where the allocators differ and
     *        this one stays, each is moved.
     *
     * @param[in,out] _other  the vector.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    vector&
    operator=(
        vector&& _other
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
            m_forget();
            internal::container_follow<memory::follows_move>::copy(
                m_head.memory(),
                _other.m_head.memory());
            m_take_over(_other);
        }
        else
        {
            m_assign(_other.m_size,
                     moving(move_iterator<Type*>(_other.data())));
        }

        return *this;
    }

    /**
     * @brief Copies the elements of a list.
     *
     * @param[in] _list  the elements.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    vector&
    operator=(
        std::initializer_list<Type> _list
    )
    {
        assign(_list);

        return *this;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes the vector copies of one value.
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
     * @brief Makes the vector a copy of what is from one iterator to another.
     *
     * @param[in] _first  the first; not of this vector.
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
     * @brief Makes the vector a copy of a list.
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
                 reading(_list.begin()));

        return;
    }

    /**
     * @brief Makes the vector a copy of a range (C++23).
     *
     * @param[in] _range  the range; not of this vector.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, Type, void>::type
    assign_range(
        Range&& _range
    )
    {
        m_assign_from_range(_range,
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
        return iterator(data());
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
        return const_iterator(data());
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
        return iterator(data() + m_size);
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
        return const_iterator(data() + m_size);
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
     * @brief Gives an iterator to the place before the first element.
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
     * @brief Gives an iterator to the place before the first element.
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
     * @brief Gives an iterator to the first element, that reads (C++11).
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
     * @brief Gives an iterator to the end, that reads (C++11).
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
     * @brief Gives an iterator to the last element, that reads, going back
     *        (C++11).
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
     * @brief Gives an iterator to the place before the first element, that
     *        reads (C++11).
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
    // size and room
    // -------------------------------------------------------------------------

    /**
     * @brief Tells whether there are no elements.
     *
     * @return true if there are none.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP20
    bool
    empty() const RE_STD_NOEXCEPT
    {
        return (m_size == 0);
    }

    /**
     * @brief Counts the elements.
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
        const size_type apart = static_cast<size_type>(-1) / 2 / sizeof(Type);

        // the places from the first to the end are a difference_type
        return (most < apart) ? most : apart;
    }

    /**
     * @brief Finds how many elements there is room for.
     *
     * @return the count.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    capacity() const RE_STD_NOEXCEPT
    {
        return m_room;
    }

    /**
     * @brief Gets room for elements to come, so that no iterator is lost till
     *        there are more.
     *
     * @param[in] _count  how many there are to be, together with those there
     *                    are.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    reserve(
        size_type _count
    )
    {
        if (_count > max_size())
        {
            internal::container_throw_length_error("re_std::vector::reserve");
        }

        if (_count > m_room)
        {
            m_move_to(_count);
        }

        return;
    }

    /**
     * @brief Gives back the room that no element is in. It is a wish: where
     *        there is no other room to move to, it is not heard.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    shrink_to_fit()
    {
        if (m_room == m_size)
        {
            return;
        }

        #if RE_STD_HAS_EXCEPTIONS
            try
            {
                m_move_to(m_size);
            }
            catch (...)
            {
                // all is as it was
            }
        #else
            m_move_to(m_size);
        #endif

        return;
    }

    /**
     * @brief Makes the vector shorter, or longer by elements that are made of
     *        nothing.
     *
     * @param[in] _count  how many elements there are to be.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    resize(
        size_type _count
    )
    {
        if (_count <= m_size)
        {
            m_cut(_count);

            return;
        }

        m_insert(m_size,
                 _count - m_size,
                 blanks());

        return;
    }

    /**
     * @brief Makes the vector shorter, or longer by copies of a value.
     *
     * @param[in] _count  how many elements there are to be.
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
        if (_count <= m_size)
        {
            m_cut(_count);

            return;
        }

        m_insert(m_size,
                 _count - m_size,
                 copies(_value));

        return;
    }

    // -------------------------------------------------------------------------
    // elements
    // -------------------------------------------------------------------------

    /**
     * @brief Gives an element.
     *
     * @param[in] _index  its place; before the end.
     * @return the element.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    operator[](
        size_type _index
    ) RE_STD_NOEXCEPT
    {
        return data()[_index];
    }

    /**
     * @brief Gives an element.
     *
     * @param[in] _index  its place; before the end.
     * @return the element.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    operator[](
        size_type _index
    ) const RE_STD_NOEXCEPT
    {
        return data()[_index];
    }

    /**
     * @brief Gives an element, if there is one.
     *
     * @param[in] _index  its place.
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
            internal::container_throw_out_of_range("re_std::vector::at");
        }

        return data()[_index];
    }

    /**
     * @brief Gives an element, if there is one.
     *
     * @param[in] _index  its place.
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
            internal::container_throw_out_of_range("re_std::vector::at");
        }

        return data()[_index];
    }

    /**
     * @brief Gives the first element.
     *
     * @return the element.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    front() RE_STD_NOEXCEPT
    {
        return data()[0];
    }

    /**
     * @brief Gives the first element.
     *
     * @return the element.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    front() const RE_STD_NOEXCEPT
    {
        return data()[0];
    }

    /**
     * @brief Gives the last element.
     *
     * @return the element.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    back() RE_STD_NOEXCEPT
    {
        return data()[m_size - 1];
    }

    /**
     * @brief Gives the last element.
     *
     * @return the element.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    back() const RE_STD_NOEXCEPT
    {
        return data()[m_size - 1];
    }

    /**
     * @brief Gives the address of the first element.
     *
     * @return it; any address, if there is no element.
     */
    RE_STD_CONSTEXPR_CPP20
    Type*
    data() RE_STD_NOEXCEPT
    {
        return internal::container_start(m_head.away,
                                         m_room);
    }

    /**
     * @brief Gives the address of the first element.
     *
     * @return it; any address, if there is no element.
     */
    RE_STD_CONSTEXPR_CPP20
    const Type*
    data() const RE_STD_NOEXCEPT
    {
        return internal::container_start(m_head.away,
                                         m_room);
    }

    // -------------------------------------------------------------------------
    // elements that come and go
    // -------------------------------------------------------------------------

    /**
     * @brief Adds a copy of an element at the end.
     *
     * @param[in] _value  the element; it may be one of the vector's.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    push_back(
        const Type& _value
    )
    {
        if (m_size == m_room)
        {
            m_emplace_anew(m_size,
                           _value);

            return;
        }

        work::make(m_head.memory(),
                   data() + m_size,
                   _value);
        ++m_size;

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Adds an element at the end, by moving it there.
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
     * @brief Makes an element at the end.
     *
     * @param[in] _args  what of.
     * @return it.
     * @throws re_std::length_error if there would be more than max_size().
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    reference
    emplace_back(
        Args&&... _args
    )
    {
        if (m_size == m_room)
        {
            m_emplace_anew(m_size,
                           re_std::forward<Args>(_args)...);
        }
        else
        {
            work::make(m_head.memory(),
                       data() + m_size,
                       re_std::forward<Args>(_args)...);
            ++m_size;
        }

        return back();
    }

    /**
     * @brief Adds copies of the elements of a range at the end (C++23).
     *
     * @param[in] _range  the range; not of this vector.
     * @throws re_std::length_error if there would be more than max_size().
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, Type, void>::type
    append_range(
        Range&& _range
    )
    {
        m_insert_from_range(m_size,
                            _range,
                            internal::vector_counts<Range>());

        return;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the last element away.
     *
     * @pre    There is one.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    pop_back() RE_STD_NOEXCEPT
    {
        m_cut(m_size - 1);

        return;
    }

    /**
     * @brief Puts a copy of an element before another.
     *
     * @param[in] _at     where: the other, or the end.
     * @param[in] _value  the element; it may be one of the vector's.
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
            const size_type index = m_place(_at);

            if (m_size == m_room)
            {
                m_emplace_anew(index,
                               _value);
            }
            else
            {
                // copied before anything moves, for it may be what does
                const Type value(_value);

                m_insert(index,
                         1,
                         copies(value));
            }

            return begin() + static_cast<difference_type>(index);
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
        const size_type index = m_place(_at);

        if ( (_count > m_room - m_size) ||
             (index == m_size) )
        {
            // they are made before anything moves
            m_insert(index,
                     _count,
                     copies(_value));
        }
        else if (_count != 0)
        {
            const Type value(_value);

            m_insert(index,
                     _count,
                     copies(value));
        }

        return begin() + static_cast<difference_type>(index);
    }

    /**
     * @brief Puts copies of what is from one iterator to another before an
     *        element.
     *
     * @param[in] _at     where: the element, or the end.
     * @param[in] _first  the first; not of this vector.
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

        const size_type index = m_place(_at);

        m_insert_from(index,
                      _first,
                      _last,
                      category());

        return begin() + static_cast<difference_type>(index);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Puts an element before another, by moving it there.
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
     * @brief Puts copies of the elements of a list before an element.
     *
     * @param[in] _at    where: the element, or the end.
     * @param[in] _list  the elements.
     * @return an iterator to the first of them, or to the element if there are
     *         none.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert(
        const_iterator              _at,
        std::initializer_list<Type> _list
    )
    {
        const size_type index = m_place(_at);

        m_insert(index,
                 _list.size(),
                 reading(_list.begin()));

        return begin() + static_cast<difference_type>(index);
    }

    /**
     * @brief Makes an element before another.
     *
     * @param[in] _at    where: the other, or the end.
     * @param[in] _args  what of; it may be made of elements of the vector.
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
        const size_type index = m_place(_at);

        if (index == m_size)
        {
            emplace_back(re_std::forward<Args>(_args)...);
        }
        else if (m_size == m_room)
        {
            m_emplace_anew(index,
                           re_std::forward<Args>(_args)...);
        }
        else
        {
            m_emplace_within(index,
                             re_std::forward<Args>(_args)...);
        }

        return begin() + static_cast<difference_type>(index);
    }

    /**
     * @brief Puts copies of the elements of a range before an element (C++23).
     *
     * @param[in] _at     where: the element, or the end.
     * @param[in] _range  the range; not of this vector.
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
        const size_type index = m_place(_at);

        m_insert_from_range(index,
                            _range,
                            internal::vector_counts<Range>());

        return begin() + static_cast<difference_type>(index);
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes an element away.
     *
     * @param[in] _at  where it is.
     * @return an iterator to the one that was after it, or the end.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    erase(
        const_iterator _at
    )
    {
        return erase(_at,
                     _at + 1);
    }

    /**
     * @brief Takes the elements from one place to another away.
     *
     * @param[in] _first  where the first is.
     * @param[in] _last   the end of them.
     * @return an iterator to the one that was after them, or the end.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    erase(
        const_iterator _first,
        const_iterator _last
    )
    {
        const size_type first = m_place(_first);
        const size_type last  = m_place(_last);

        if (first != last)
        {
            Type* const end = work::shift_down(data() + last,
                                               data() + m_size,
                                               data() + first);

            m_cut(static_cast<size_type>(end - data()));
        }

        return begin() + static_cast<difference_type>(first);
    }

    /**
     * @brief Takes all elements away. Their room stays.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    clear() RE_STD_NOEXCEPT
    {
        m_cut(0);

        return;
    }

    /**
     * @brief Swaps two vectors, by exchanging what they hold.
     *
     * @param[in,out] _other  the other.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        vector& _other
    ) RE_STD_NOEXCEPT_IF(
        (memory::follows_swap) ||
        (memory::always_equal))
    {
        const pointer   away = m_head.away;
        const size_type size = m_size;
        const size_type count = m_room;

        internal::container_follow<memory::follows_swap>::swap(
            m_head.memory(),
            _other.m_head.memory());

        m_head.away        = _other.m_head.away;
        m_size             = _other.m_size;
        m_room             = _other.m_room;
        _other.m_head.away = away;
        _other.m_size      = size;
        _other.m_room      = count;

        return;
    }

private:
    internal::container_head<Allocator, pointer> m_head;  // allocator, room
    size_type                                    m_size;  // elements there are
    size_type                                    m_room;  // there is room for

    // cutting
    //   class: takes the elements away at its end that have come after those
    // that were there, unless they are kept.
    class cutting
    {
    public:
        RE_STD_CONSTEXPR_CPP20 explicit
        cutting(
            vector& _of
        ) RE_STD_NOEXCEPT
            : m_of(re_std::addressof(_of)),
              m_size(_of.m_size)
        {}

        RE_STD_CONSTEXPR_CPP20
        ~cutting()
        {
            if (m_of != 0)
            {
                m_of->m_cut(m_size);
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

        vector*   m_of;
        size_type m_size;
    };

    /**
     * @brief Finds the place of an iterator.
     *
     * @param[in] _at  the iterator.
     * @return the place.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    m_place(
        const_iterator _at
    ) const RE_STD_NOEXCEPT
    {
        return static_cast<size_type>(_at.base() -
                                      static_cast<const Type*>(data()));
    }

    /**
     * @brief Finds how much room to ask for: twice what there is, or what is
     *        needed where that is more.
     *
     * @param[in] _more  how many elements are to come.
     * @return how many elements to ask room for.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    m_growth(
        size_type _more
    ) const
    {
        const size_type most = max_size();

        if (_more > most - m_size)
        {
            internal::container_throw_length_error("re_std::vector");
        }

        if (m_room > most / 2)
        {
            return most;
        }

        return ((m_size + _more) > (m_room * 2)) ? (m_size + _more)
                                                 : (m_room * 2);
    }

    /**
     * @brief Destroys the elements, and gives back their room.
     *
     * @note    The vector is none until m_forget() or m_take_over() follows.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_give_back() RE_STD_NOEXCEPT
    {
        if (m_room != 0)
        {
            m_cut(0);
            memory::give(m_head.memory(),
                         m_head.away,
                         m_room);
        }

        return;
    }

    /**
     * @brief Makes the vector an empty one, without giving anything back.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_forget() RE_STD_NOEXCEPT
    {
        m_head.away = pointer();
        m_size      = 0;
        m_room      = 0;

        return;
    }

    /**
     * @brief Takes what another vector holds, whose allocator is equal.
     *
     * @param[in,out] _other  the other; it is empty then.
     * @pre    This one holds nothing.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_take_over(
        vector& _other
    ) RE_STD_NOEXCEPT
    {
        m_head.away = _other.m_head.away;
        m_size      = _other.m_size;
        m_room      = _other.m_room;
        _other.m_forget();

        return;
    }

    /**
     * @brief Takes the last elements away.
     *
     * @param[in] _count  how many stay; not more than there are.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_cut(
        size_type _count
    ) RE_STD_NOEXCEPT
    {
        Type* const first = data();

        work::unmake(m_head.memory(),
                     first + _count,
                     first + m_size);
        m_size = _count;

        return;
    }

    /**
     * @brief Exchanges the room of the vector for another, which has its
     *        elements.
     *
     * @param[in,out] _other  the other; it has the old one then, and gives it
     *                        back.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_change_room(
        room& _other
    ) RE_STD_NOEXCEPT
    {
        const pointer   away  = m_head.away;
        const size_type count = m_room;

        m_head.away  = _other.at;
        m_room       = _other.count;
        _other.at    = away;
        _other.count = count;

        return;
    }

    /**
     * @brief Moves the elements to other room.
     *
     * @param[in] _room  how many elements that is for; at least as many as
     *                   there are.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_move_to(
        size_type _room
    )
    {
        room        other(m_head.memory(),
                          _room);
        Type* const from = data();

        work::transfer(m_head.memory(),
                       from,
                       from + m_size,
                       other.start());
        work::settle(m_head.memory(),
                     from,
                     from + m_size);
        m_change_room(other);

        return;
    }

    /**
     * @brief Moves the elements to other room, to where they leave a place for
     *        new ones, which are there already.
     *
     * @param[in,out] _other  the other room.
     * @param[in]     _index  the place of the new ones.
     * @param[in]     _count  how many they are.
     * @param[in]     _rest   how many elements go behind them; counted before
     *                        the room was asked for, for GCC does not see that
     *                        the size is still what it was, and warns.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_move_around(
        room&     _other,
        size_type _index,
        size_type _count,
        size_type _rest
    )
    {
        Allocator&  allocator = m_head.memory();
        Type* const from      = data();
        Type* const to        = _other.start();

        // if this fails, all that is in the other room is destroyed
        rollback fresh(allocator,
                       to + _index,
                       to + _index + _count);
        rollback before(allocator,
                        to);

        before.last = work::transfer(allocator,
                                     from,
                                     from + _index,
                                     to);
        work::transfer(allocator,
                       from + _index,
                       from + _index + _rest,
                       to + _index + _count);
        before.keep();
        fresh.keep();
        work::settle(allocator,
                     from,
                     from + m_size);
        m_size += _count;
        m_change_room(_other);

        return;
    }

    /**
     * @brief Makes new elements between those there are.
     *
     * @param[in] _index   where the first is to be.
     * @param[in] _count   how many.
     * @param[in] _source  what they are made of. Where there is not room
     *                     enough, they are made before the others move.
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
        if (_count == 0)
        {
            return;
        }

        if (_count > m_room - m_size)
        {
            const size_type rest = m_size - _index;

            room        other(m_head.memory(),
                              m_growth(_count));
            Type* const to = other.start() + _index;

            _source.build(m_head.memory(),
                          to,
                          to + _count);
            m_move_around(other,
                          _index,
                          _count,
                          rest);

            return;
        }

        Type* const                           at = data() + _index;
        internal::vector_gap<Type, Allocator> gap(m_head.memory(),
                                                  m_size,
                                                  at,
                                                  _count,
                                                  m_size - _index);

        gap.open();
        _source.build(m_head.memory(),
                      at,
                      at + _count);
        gap.fill();

        return;
    }

    /**
     * @brief Gives the elements other values, and makes or destroys the rest.
     *
     * @param[in] _count   how many there are to be.
     * @param[in] _source  where the values come from.
     */
    template<typename Source>
    RE_STD_CONSTEXPR_CPP20
    void
    m_assign(
        size_type _count,
        Source    _source
    )
    {
        Allocator& allocator = m_head.memory();

        if (_count > m_room)
        {
            if (_count > max_size())
            {
                internal::container_throw_length_error("re_std::vector");
            }

            room        other(allocator,
                              _count);
            Type* const to = other.start();

            _source.build(allocator,
                          to,
                          to + _count);
            m_cut(0);
            m_size = _count;
            m_change_room(other);

            return;
        }

        Type* const first = data();

        if (_count <= m_size)
        {
            _source.assign(first,
                           first + _count);
            m_cut(_count);

            return;
        }

        _source.assign(first,
                       first + m_size);
        _source.build(allocator,
                      first + m_size,
                      first + _count);
        m_size = _count;

        return;
    }

    /**
     * @brief Makes the elements of a new vector.
     *
     * @param[in] _count   how many.
     * @param[in] _source  what of.
     * @pre    It has none, and no room.
     */
    template<typename Source>
    RE_STD_CONSTEXPR_CPP20
    void
    m_start(
        size_type _count,
        Source    _source
    )
    {
        if (_count == 0)
        {
            return;
        }

        if (_count > max_size())
        {
            internal::container_throw_length_error("re_std::vector");
        }

        room        fresh(m_head.memory(),
                          _count);
        Type* const to = fresh.start();

        _source.build(m_head.memory(),
                      to,
                      to + _count);
        m_size = _count;
        m_change_room(fresh);

        return;
    }

    /**
     * @brief Makes the elements of a new vector of what can be counted.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    void
    m_start_from(
        Iterator _first,
        Iterator _last,
        forward_iterator_tag
    )
    {
        const size_type count =
            static_cast<size_type>(re_std::distance(_first, _last));

        m_start(count,
                internal::container_run<Iterator, Type, Allocator>(
                    _first));

        return;
    }

    /**
     * @brief Makes the elements of a new vector of what can be read once.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    void
    m_start_from(
        Iterator _first,
        Iterator _last,
        input_iterator_tag
    )
    {
        vector fresh(m_head.memory());

        fresh.m_insert_from(0,
                            _first,
                            _last,
                            input_iterator_tag());
        m_take_over(fresh);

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
        const size_type count =
            static_cast<size_type>(re_std::distance(_first, _last));

        m_assign(count,
                 internal::container_run<Iterator, Type, Allocator>(
                     _first));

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
        size_type count = 0;

        for (; ( (count != m_size) && (_first != _last) );
             ++_first, (void)++count)
        {
            data()[count] = *_first;
        }

        m_cut(count);
        m_insert_from(m_size,
                      _first,
                      _last,
                      input_iterator_tag());

        return;
    }

    /**
     * @brief Makes new elements of what can be counted.
     *
     * @param[in] _index  where the first is to be.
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
        const size_type count =
            static_cast<size_type>(re_std::distance(_first, _last));

        m_insert(_index,
                 count,
                 internal::container_run<Iterator, Type, Allocator>(
                     _first));

        return;
    }

    /**
     * @brief Makes new elements of what can be read once: at the end, or in a
     *        vector of their own first.
     *
     * @param[in] _index  where the first is to be.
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
            cutting guard(*this);

            for (; _first != _last; ++_first)
            {
                #if RE_STD_LANG_IS_CPP11_OR_HIGHER
                    emplace_back(*_first);
                #else
                    push_back(*_first);
                #endif
            }

            guard.keep();

            return;
        }

        vector fresh(m_head.memory());

        fresh.m_insert_from(0,
                            _first,
                            _last,
                            input_iterator_tag());
        m_insert_all(_index,
                     fresh);

        return;
    }

    /**
     * @brief Moves all elements of another vector between those of this one.
     *
     * @param[in]     _index  where the first is to be.
     * @param[in,out] _other  the other.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_insert_all(
        size_type _index,
        vector&   _other
    )
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            m_insert(_index,
                     _other.m_size,
                     moving(move_iterator<Type*>(_other.data())));
        #else
            m_insert(_index,
                     _other.m_size,
                     reading(_other.data()));
        #endif

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes an element in new room, and moves the others there.
     *
     * @param[in] _index  where it is to be.
     * @param[in] _args   what of.
     */
    template<typename... Args>
    RE_STD_CONSTEXPR_CPP20
    void
    m_emplace_anew(
        size_type _index,
        Args&&... _args
    )
    {
        const size_type rest = m_size - _index;

        room other(m_head.memory(),
                   m_growth(1));

        work::make(m_head.memory(),
                   other.start() + _index,
                   re_std::forward<Args>(_args)...);
        m_move_around(other,
                      _index,
                      1,
                      rest);

        return;
    }

    /**
     * @brief Makes an element between two others, in the room there is.
     *
     * @param[in] _index  where it is to be.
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
        // it is made before anything moves, for it may be made of what does
        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            if constexpr (is_constructible<Type, Args...>::value)
            {
                if (re_std::is_constant_evaluated())
                {
                    Type value(re_std::forward<Args>(_args)...);

                    m_insert(_index,
                             1,
                             internal::container_moved<Type, Allocator>(value));

                    return;
                }
            }
        #endif

        internal::container_spare<Type, Allocator> spare(
            m_head.memory(),
            re_std::forward<Args>(_args)...);

        m_insert(_index,
                 1,
                 internal::container_moved<Type, Allocator>(spare.value()));

        return;
    }

    /**
     * @brief Makes the elements of a new vector of a range that can be counted.
     *
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    void
    m_start_from_range(
        Range& _range,
        true_type
    )
    {
        const size_type count = static_cast<size_type>(
            internal::vector_count(_range));

        m_start(count,
                internal::vector_run_at<Type, Allocator>(
                    ranges::begin(_range)));

        return;
    }

    /**
     * @brief Makes the elements of a new vector of a range that can be read
     *        once.
     *
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    void
    m_start_from_range(
        Range& _range,
        false_type
    )
    {
        vector fresh(m_head.memory());

        fresh.m_insert_from_range(0,
                                  _range,
                                  false_type());
        m_take_over(fresh);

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
    m_assign_from_range(
        Range& _range,
        true_type
    )
    {
        const size_type count = static_cast<size_type>(
            internal::vector_count(_range));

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
    m_assign_from_range(
        Range& _range,
        false_type
    )
    {
        auto       at    = ranges::begin(_range);
        const auto end   = ranges::end(_range);
        size_type  count = 0;

        for (; ( (count != m_size) && (at != end) ); ++at, (void)++count)
        {
            data()[count] = *at;
        }

        m_cut(count);

        for (; at != end; ++at)
        {
            emplace_back(*at);
        }

        return;
    }

    /**
     * @brief Makes new elements of a range that can be counted.
     *
     * @param[in] _index  where the first is to be.
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    void
    m_insert_from_range(
        size_type _index,
        Range&    _range,
        true_type
    )
    {
        const size_type count = static_cast<size_type>(
            internal::vector_count(_range));

        m_insert(_index,
                 count,
                 internal::vector_run_at<Type, Allocator>(
                     ranges::begin(_range)));

        return;
    }

    /**
     * @brief Makes new elements of a range that can be read once.
     *
     * @param[in] _index  where the first is to be.
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    void
    m_insert_from_range(
        size_type _index,
        Range&    _range,
        false_type
    )
    {
        auto       at  = ranges::begin(_range);
        const auto end = ranges::end(_range);

        if (_index == m_size)
        {
            cutting guard(*this);

            for (; at != end; ++at)
            {
                emplace_back(*at);
            }

            guard.keep();

            return;
        }

        vector fresh(m_head.memory());

        for (; at != end; ++at)
        {
            fresh.emplace_back(*at);
        }

        m_insert_all(_index,
                     fresh);

        return;
    }

#else

    /**
     * @brief Makes an element in new room, and copies the others there.
     *
     * @param[in] _index  where it is to be.
     * @param[in] _value  what of.
     */
    template<typename Value>
    void
    m_emplace_anew(
        size_type    _index,
        const Value& _value
    )
    {
        const size_type rest = m_size - _index;

        room other(m_head.memory(),
                   m_growth(1));

        work::make(m_head.memory(),
                   other.start() + _index,
                   _value);
        m_move_around(other,
                      _index,
                      1,
                      rest);

        return;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER
};

// vector<bool, Allocator>
//   class: bits, each an element. It is ./vector_bool.hpp's, and is named here
// so that a program that has not included that is told so.
template<typename Allocator>
class vector<bool, Allocator>;


//==============================================================================
// 2.  WHAT A VECTOR IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Iterator,
         typename Allocator =
             allocator<typename iterator_traits<Iterator>::value_type>,
         typename = typename internal::container_if_iterator<Iterator>::type,
         typename = internal::container_if_allocator<Allocator> >
vector(
    Iterator,
    Iterator,
    Allocator = Allocator()
)
    -> vector<typename iterator_traits<Iterator>::value_type,
              Allocator>;

template<typename Range,
         typename Value     = range_value_t<Range>,
         typename Allocator = allocator<Value>,
         typename           = internal::container_if_allocator<Allocator> >
vector(
    from_range_t,
    Range&&,
    Allocator = Allocator()
)
    -> vector<Value, Allocator>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std


#endif  // RE_STD_VECTOR_HPP
