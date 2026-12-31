/*******************************************************************************
* re_std [vector]                                                vector_bool.hpp
*
* A vector of bits:
*   re_std::vector<bool, Allocator> has the members of a vector, but for data(),
* and keeps a bit for each bool, as std's does: 64 of them are a word. flip()
* turns all of them over.
*
*   WHAT AN INDEX GIVES IS AN OBJECT, not a bool&: auto flag = flags[0] writes
* to the vector. bool flag = flags[0] is the copy that it looks like.
*
*   MANY BITS AT ONCE: what fills, copies, inserts, erases or compares goes by
* the word.
*
*   IN A CONSTANT EXPRESSION, from C++20, everything here works with re_std's
* allocator, and from C++26 on with any, as vector.hpp says.
*
* HOW TO USE
* ----------
*   Include this header for re_std::vector<bool>, part of re_std's <vector>.
* ./vector_bool_hash.hpp has its hash.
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
* path:      /include/re_std/cpp/vector/vector_bool.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_VECTOR_BOOL_HPP
#define RE_STD_VECTOR_BOOL_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "./vector.hpp"                      // vector
#include "./vector_bits.hpp"                 // bit_iterator, bits_copy ...
#include "../iterator/distance.hpp"          // distance
#include "../iterator/iterator_traits.hpp"   // iterator_traits, the tags
#include "../iterator/reverse_iterator.hpp"  // reverse_iterator
#include "../memory/addressof.hpp"           // addressof
#include "../memory/container_elements.hpp"  // container_room
#include "../memory/container_memory.hpp"    // container_memory, _head
#include "../type_traits/type_identity.hpp"  // type_identity

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "./vector_range.hpp"              // vector_counts, vector_count
    #include "../memory/allocator_traits.hpp"  // allocator_traits
    #include "../ranges/from_range.hpp"        // from_range_t
    #include "../ranges/ranges_access.hpp"     // begin, end
    #include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
    #include "../utility/forward.hpp"          // forward
    #include "../utility/move.hpp"             // move
#endif

// std
#include <cstddef>  // size_t, ptrdiff_t

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <initializer_list>  // initializer_list
#endif


namespace re_std
{

// vector<bool, Allocator>
//   class: bits side by side, that the vector owns and that may come and go.
// Allocator gives the room for the words that they are in.
template<typename Allocator>
class vector<bool, Allocator>
{
    // words_allocator
    //   type: Allocator, for words.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    typedef typename allocator_traits<Allocator>
                ::template rebind_alloc<internal::bits_word> words_allocator;
#else
    typedef typename Allocator::template rebind<internal::bits_word>::other
        words_allocator;
#endif

    typedef internal::container_memory<words_allocator> memory;
    typedef internal::container_room<words_allocator>   room;
    typedef internal::bits_word                         word;

public:
    // -------------------------------------------------------------------------
    // member types
    // -------------------------------------------------------------------------

    // value_type
    //   type: bool.
    typedef bool value_type;

    // allocator_type
    //   type: Allocator.
    typedef Allocator allocator_type;

    // size_type
    //   type: a count of bits.
    typedef std::size_t size_type;

    // difference_type
    //   type: the places from one bit to another.
    typedef std::ptrdiff_t difference_type;

    // reference
    //   type: an object that stands for a bool&.
    typedef internal::bit_reference reference;

    // const_reference
    //   type: bool.
    typedef bool const_reference;

    // iterator
    //   type: an iterator that writes.
    typedef internal::bit_iterator<false> iterator;

    // const_iterator
    //   type: an iterator that reads.
    typedef internal::bit_iterator<true> const_iterator;

    // pointer, const_pointer
    //   type: what the iterators give.
    typedef iterator       pointer;
    typedef const_iterator const_pointer;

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
        : m_head(words_allocator(_allocator)),
          m_size(0),
          m_room(0)
    {}

    /**
     * @brief Makes a vector of bits that are 0.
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
        : m_head(words_allocator(_allocator)),
          m_size(0),
          m_room(0)
    {
        m_insert_all(0,
                     _count,
                     false);
    }

    /**
     * @brief Makes a vector of bits that are all alike.
     *
     * @param[in] _count      how many.
     * @param[in] _value      what they are.
     * @param[in] _allocator  the allocator.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    vector(
        size_type        _count,
        const bool&      _value,
        const Allocator& _allocator = Allocator()
    )
        : m_head(words_allocator(_allocator)),
          m_size(0),
          m_room(0)
    {
        m_insert_all(0,
                     _count,
                     _value);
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
        : m_head(words_allocator(_allocator)),
          m_size(0),
          m_room(0)
    {
        vector fresh(_allocator);

        fresh.insert(fresh.begin(),
                     _first,
                     _last);
        m_take_over(fresh);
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
        m_copy(_other);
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
        : m_head(words_allocator(_allocator)),
          m_size(0),
          m_room(0)
    {
        m_copy(_other);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the bits of a vector, which is then empty.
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
     * @brief Takes the bits of a vector, or copies them where the allocators
     *        differ.
     *
     * @param[in,out] _other      the vector.
     * @param[in]     _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    vector(
        vector&&                                       _other,
        const typename type_identity<Allocator>::type& _allocator
    )
        : m_head(words_allocator(_allocator)),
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
            m_copy(_other);
        }
    }

    /**
     * @brief Copies the bits of a list.
     *
     * @param[in] _list       the bits.
     * @param[in] _allocator  the allocator.
     */
    RE_STD_CONSTEXPR_CPP20
    vector(
        std::initializer_list<bool> _list,
        const Allocator&            _allocator = Allocator()
    )
        : m_head(words_allocator(_allocator)),
          m_size(0),
          m_room(0)
    {
        assign(_list.begin(),
               _list.end());
    }

    /**
     * @brief Copies the bits of a range (C++23).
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
        typename internal::container_if_range<Range, bool>::type           = 0
    )
        : m_head(words_allocator(_allocator)),
          m_size(0),
          m_room(0)
    {
        vector fresh(_allocator);

        fresh.append_range(re_std::forward<Range>(_range));
        m_take_over(fresh);
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Gives back the room of the bits.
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

        if ( (_other.m_size > capacity())  ||
             ( (memory::follows_copy)   &&
               (!memory::always_equal)  &&
               (!(m_head.memory() == _other.m_head.memory())) ) )
        {
            // the room is got first, as the allocator may refuse
            vector copy(_other,
                        memory::follows_copy ? _other.get_allocator()
                                             : get_allocator());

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
        m_size = 0;
        m_copy(_other);

        return *this;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the bits of a vector, or copies them where the allocators
     *        differ and this one stays.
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

            return *this;
        }

        return operator=(static_cast<const vector&>(_other));
    }

    /**
     * @brief Copies the bits of a list.
     *
     * @param[in] _list  the bits.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    vector&
    operator=(
        std::initializer_list<bool> _list
    )
    {
        assign(_list);

        return *this;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes the vector bits that are all alike.
     *
     * @param[in] _count  how many.
     * @param[in] _value  what they are.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    assign(
        size_type   _count,
        const bool& _value
    )
    {
        const bool value = _value;

        clear();
        m_insert_all(0,
                     _count,
                     value);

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
        clear();
        insert(begin(),
               _first,
               _last);

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes the vector a copy of a list.
     *
     * @param[in] _list  the bits.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    assign(
        std::initializer_list<bool> _list
    )
    {
        assign(_list.begin(),
               _list.end());

        return;
    }

    /**
     * @brief Makes the vector a copy of a range (C++23).
     *
     * @param[in] _range  the range; not of this vector.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, bool, void>::type
    assign_range(
        Range&& _range
    )
    {
        clear();
        append_range(re_std::forward<Range>(_range));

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
     * @brief Gives an iterator to the first bit.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    begin() RE_STD_NOEXCEPT
    {
        return iterator(m_words(),
                        0);
    }

    /**
     * @brief Gives an iterator to the first bit.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_iterator
    begin() const RE_STD_NOEXCEPT
    {
        return const_iterator(m_words(),
                              0);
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
        return iterator(m_words(),
                        m_size);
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
        return const_iterator(m_words(),
                              m_size);
    }

    /**
     * @brief Gives an iterator to the last bit, going back.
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
     * @brief Gives an iterator to the last bit, going back.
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
     * @brief Gives an iterator to the place before the first bit.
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
     * @brief Gives an iterator to the place before the first bit.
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
     * @brief Gives an iterator to the first bit, that reads (C++11).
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
     * @brief Gives an iterator to the last bit, that reads, going back (C++11).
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
     * @brief Gives an iterator to the place before the first bit, that reads
     *        (C++11).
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
     * @brief Tells whether there are no bits.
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
     * @brief Counts the bits.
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
     * @brief Finds how many bits there can be.
     *
     * @return the count.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    max_size() const RE_STD_NOEXCEPT
    {
        const size_type words = memory::most(m_head.memory());
        const size_type most  = static_cast<size_type>(-1) / 2;

        // the places from the first to the end are a difference_type
        return (words < most / internal::bits_each)
                   ? (words * internal::bits_each)
                   : most;
    }

    /**
     * @brief Finds how many bits there is room for.
     *
     * @return the count.
     */
    RE_STD_CONSTEXPR_CPP20
    size_type
    capacity() const RE_STD_NOEXCEPT
    {
        return m_room * internal::bits_each;
    }

    /**
     * @brief Gets room for bits to come, so that no iterator is lost till there
     *        are more.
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

        if (_count > capacity())
        {
            m_move_to(internal::bits_words(_count));
        }

        return;
    }

    /**
     * @brief Gives back the words that no bit is in. It is a wish: where there
     *        is no other room to move to, it is not heard.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    shrink_to_fit()
    {
        const size_type words = internal::bits_words(m_size);

        if (m_room == words)
        {
            return;
        }

        #if RE_STD_HAS_EXCEPTIONS
            try
            {
                m_move_to(words);
            }
            catch (...)
            {
                // all is as it was
            }
        #else
            m_move_to(words);
        #endif

        return;
    }

    /**
     * @brief Makes the vector shorter, or longer by bits that are all alike.
     *
     * @param[in] _count  how many bits there are to be.
     * @param[in] _value  what the new ones are.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    resize(
        size_type _count,
        bool      _value = false
    )
    {
        if (_count <= m_size)
        {
            m_size = _count;

            return;
        }

        m_insert_all(m_size,
                     _count - m_size,
                     _value);

        return;
    }

    // -------------------------------------------------------------------------
    // bits
    // -------------------------------------------------------------------------

    /**
     * @brief Gives a bit.
     *
     * @param[in] _index  its place; before the end.
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    operator[](
        size_type _index
    ) RE_STD_NOEXCEPT
    {
        return begin()[static_cast<difference_type>(_index)];
    }

    /**
     * @brief Gives a bit.
     *
     * @param[in] _index  its place; before the end.
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    operator[](
        size_type _index
    ) const RE_STD_NOEXCEPT
    {
        return begin()[static_cast<difference_type>(_index)];
    }

    /**
     * @brief Gives a bit, if there is one.
     *
     * @param[in] _index  its place.
     * @return it.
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

        return begin()[static_cast<difference_type>(_index)];
    }

    /**
     * @brief Gives a bit, if there is one.
     *
     * @param[in] _index  its place.
     * @return it.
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

        return begin()[static_cast<difference_type>(_index)];
    }

    /**
     * @brief Gives the first bit.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    front() RE_STD_NOEXCEPT
    {
        return *begin();
    }

    /**
     * @brief Gives the first bit.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    front() const RE_STD_NOEXCEPT
    {
        return *begin();
    }

    /**
     * @brief Gives the last bit.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    reference
    back() RE_STD_NOEXCEPT
    {
        return *(end() - 1);
    }

    /**
     * @brief Gives the last bit.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const_reference
    back() const RE_STD_NOEXCEPT
    {
        return *(end() - 1);
    }

    /**
     * @brief Turns every bit over.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    flip() RE_STD_NOEXCEPT
    {
        word* const     words = m_words();
        const size_type count = internal::bits_words(m_size);

        for (size_type i = 0; i < count; ++i)
        {
            words[i] = ~words[i];
        }

        return;
    }

    /**
     * @brief Swaps two bits, of any vectors.
     *
     * @param[in] _first   one.
     * @param[in] _second  the other.
     */
    static RE_STD_CONSTEXPR_CPP20
    void
    swap(
        reference _first,
        reference _second
    ) RE_STD_NOEXCEPT
    {
        internal::swap(_first,
                       _second);

        return;
    }

    // -------------------------------------------------------------------------
    // bits that come and go
    // -------------------------------------------------------------------------

    /**
     * @brief Adds a bit at the end.
     *
     * @param[in] _value  what it is.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    push_back(
        const bool& _value
    )
    {
        const bool value = _value;

        if (m_size == capacity())
        {
            m_move_to(m_growth(1));
        }

        ++m_size;
        back() = value;

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a bit at the end.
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
        push_back(bool(re_std::forward<Args>(_args)...));

        return back();
    }

    /**
     * @brief Adds copies of the bits of a range at the end (C++23).
     *
     * @param[in] _range  the range; not of this vector.
     * @throws re_std::length_error if there would be more than max_size().
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, bool, void>::type
    append_range(
        Range&& _range
    )
    {
        insert_range(end(),
                     re_std::forward<Range>(_range));

        return;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes the last bit away.
     *
     * @pre    There is one.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    pop_back() RE_STD_NOEXCEPT
    {
        --m_size;

        return;
    }

    /**
     * @brief Puts a bit before another.
     *
     * @param[in] _at     where: the other, or the end.
     * @param[in] _value  what it is.
     * @return an iterator to it.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert(
        const_iterator _at,
        const bool&    _value
    )
    {
        return insert(_at,
                      1,
                      _value);
    }

    /**
     * @brief Puts bits that are all alike before another.
     *
     * @param[in] _at     where: the other, or the end.
     * @param[in] _count  how many.
     * @param[in] _value  what they are.
     * @return an iterator to the first of them, or to the other if there are
     *         none.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert(
        const_iterator _at,
        size_type      _count,
        const bool&    _value
    )
    {
        const size_type index = _at.index();

        m_insert_all(index,
                     _count,
                     _value);

        return begin() + static_cast<difference_type>(index);
    }

    /**
     * @brief Puts copies of what is from one iterator to another before a bit.
     *
     * @param[in] _at     where: the bit, or the end.
     * @param[in] _first  the first; not of this vector.
     * @param[in] _last   the end.
     * @return an iterator to the first of them, or to the bit if there are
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

        const size_type index = _at.index();

        m_insert_from(index,
                      _first,
                      _last,
                      category());

        return begin() + static_cast<difference_type>(index);
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Puts copies of the bits of a list before a bit.
     *
     * @param[in] _at    where: the bit, or the end.
     * @param[in] _list  the bits.
     * @return an iterator to the first of them, or to the bit if there are
     *         none.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    insert(
        const_iterator              _at,
        std::initializer_list<bool> _list
    )
    {
        return insert(_at,
                      _list.begin(),
                      _list.end());
    }

    /**
     * @brief Makes a bit before another.
     *
     * @param[in] _at    where: the other, or the end.
     * @param[in] _args  what of.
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
        return insert(_at,
                      bool(re_std::forward<Args>(_args)...));
    }

    /**
     * @brief Puts copies of the bits of a range before a bit (C++23).
     *
     * @param[in] _at     where: the bit, or the end.
     * @param[in] _range  the range; not of this vector.
     * @return an iterator to the first of them, or to the bit if there are
     *         none.
     * @throws re_std::length_error if there would be more than max_size().
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    typename internal::container_if_range<Range, bool, iterator>::type
    insert_range(
        const_iterator _at,
        Range&&        _range
    )
    {
        const size_type index = _at.index();

        m_insert_from_range(index,
                            _range,
                            internal::vector_counts<Range>());

        return begin() + static_cast<difference_type>(index);
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Takes a bit away.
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
     * @brief Takes the bits from one place to another away.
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
        const size_type first = _first.index();
        const size_type last  = _last.index();

        if (first != last)
        {
            internal::bits_copy(m_words(),
                                last,
                                m_size - last,
                                m_words(),
                                first);
            m_size -= last - first;
        }

        return begin() + static_cast<difference_type>(first);
    }

    /**
     * @brief Takes all bits away. Their room stays.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    clear() RE_STD_NOEXCEPT
    {
        m_size = 0;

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
        const typename memory::pointer away  = m_head.away;
        const size_type                size  = m_size;
        const size_type                count = m_room;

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
    // what is after the last bit, in its word and in those there is only room
    // for, may be anything, but has been written once
    internal::container_head<words_allocator, typename memory::pointer> m_head;
    size_type m_size;  // bits there are
    size_type m_room;  // words there is room for

    /**
     * @brief Gives the words.
     *
     * @return the address of the first; any, if there is none.
     */
    RE_STD_CONSTEXPR_CPP20
    word*
    m_words() const RE_STD_NOEXCEPT
    {
        return internal::container_start(m_head.away,
                                         m_room);
    }

    /**
     * @brief Finds how much room to ask for: twice what there is, or what is
     *        needed where that is more.
     *
     * @param[in] _more  how many bits are to come.
     * @return how many words to ask room for.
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

        const size_type needed = internal::bits_words(m_size + _more);
        const size_type words  = internal::bits_words(most);

        if (m_room > words / 2)
        {
            return words;
        }

        return (needed > (m_room * 2)) ? needed : (m_room * 2);
    }

    /**
     * @brief Gives back the room.
     *
     * @note    The vector is none until m_forget() or m_take_over() follows.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_give_back() RE_STD_NOEXCEPT
    {
        if (m_room != 0)
        {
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
        m_head.away = typename memory::pointer();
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
     * @brief Makes an empty vector a copy of another.
     *
     * @param[in] _other  the other.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_copy(
        const vector& _other
    )
    {
        reserve(_other.m_size);
        internal::bits_copy(_other.m_words(),
                            0,
                            _other.m_size,
                            m_words(),
                            0);
        m_size = _other.m_size;

        return;
    }

    /**
     * @brief Moves the bits to other room, and leaves a gap between them for
     *        others.
     *
     * @param[in] _room   how many words that is for; enough for all.
     * @param[in] _index  where the gap is.
     * @param[in] _count  how wide.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_move_apart(
        size_type _room,
        size_type _index,
        size_type _count
    )
    {
        room        other(m_head.memory(),
                          _room);
        word* const from = m_words();
        word* const to   = other.start();

        internal::container_begin(to,
                                  _room);

        // a word is read before a bit is written into it
        for (size_type i = 0; i < _room; ++i)
        {
            to[i] = 0;
        }

        internal::bits_copy(from,
                            0,
                            _index,
                            to,
                            0);
        internal::bits_copy(from,
                            _index,
                            m_size - _index,
                            to,
                            _index + _count);

        const typename memory::pointer away  = m_head.away;
        const size_type                count = m_room;

        m_head.away = other.at;
        m_room      = other.count;
        other.at    = away;
        other.count = count;

        return;
    }

    /**
     * @brief Moves the bits to other room.
     *
     * @param[in] _room  how many words that is for; enough for all.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_move_to(
        size_type _room
    )
    {
        m_move_apart(_room,
                     m_size,
                     0);

        return;
    }

    /**
     * @brief Opens a gap between bits.
     *
     * @param[in] _index  where.
     * @param[in] _count  how wide.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_open(
        size_type _index,
        size_type _count
    )
    {
        if (_count > capacity() - m_size)
        {
            m_move_apart(m_growth(_count),
                         _index,
                         _count);
        }
        else
        {
            internal::bits_copy_up(m_words(),
                                   _index,
                                   m_size - _index,
                                   _index + _count);
        }

        m_size += _count;

        return;
    }

    /**
     * @brief Puts bits that are all alike between others.
     *
     * @param[in] _index  where the first is to be.
     * @param[in] _count  how many.
     * @param[in] _value  what they are.
     * @throws re_std::length_error if there would be more than max_size().
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_insert_all(
        size_type _index,
        size_type _count,
        bool      _value
    )
    {
        if (_count == 0)
        {
            return;
        }

        m_open(_index,
               _count);
        internal::bits_fill(m_words(),
                            _index,
                            _index + _count,
                            _value);

        return;
    }

    /**
     * @brief Puts copies of bits between others, by the word.
     *
     * @param[in] _index  where the first is to be.
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     */
    template<bool Reads>
    RE_STD_CONSTEXPR_CPP20
    void
    m_insert_from(
        size_type           _index,
        internal::bit_iterator<Reads> _first,
        internal::bit_iterator<Reads> _last,
        forward_iterator_tag
    )
    {
        const size_type count = _last.index() - _first.index();

        if (count != 0)
        {
            m_open(_index,
                   count);
            internal::bits_copy(_first.words(),
                                _first.index(),
                                count,
                                m_words(),
                                _index);
        }

        return;
    }

    /**
     * @brief Puts copies of what can be counted between bits.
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

        if (count != 0)
        {
            m_open(_index,
                   count);

            for (; _first != _last; ++_first, (void)++_index)
            {
                operator[](_index) = static_cast<bool>(*_first);
            }
        }

        return;
    }

    /**
     * @brief Puts copies of what can be read once between bits, from a vector
     *        of their own.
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
        vector fresh(get_allocator());

        for (; _first != _last; ++_first)
        {
            fresh.push_back(static_cast<bool>(*_first));
        }

        m_insert_from(_index,
                      fresh.begin(),
                      fresh.end(),
                      forward_iterator_tag());

        return;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Puts copies of the bits of a range that can be counted between
     *        others.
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

        if (count != 0)
        {
            auto at = ranges::begin(_range);

            m_open(_index,
                   count);

            for (size_type i = 0; i < count; ++i, (void)++at)
            {
                operator[](_index + i) = static_cast<bool>(*at);
            }
        }

        return;
    }

    /**
     * @brief Puts copies of the bits of a range that can be read once between
     *        others, from a vector of their own.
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
        vector     fresh(get_allocator());
        auto       at  = ranges::begin(_range);
        const auto end = ranges::end(_range);

        for (; at != end; ++at)
        {
            fresh.push_back(static_cast<bool>(*at));
        }

        m_insert_from(_index,
                      fresh.begin(),
                      fresh.end(),
                      forward_iterator_tag());

        return;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER
};

}  // re_std


#endif  // RE_STD_VECTOR_BOOL_HPP
