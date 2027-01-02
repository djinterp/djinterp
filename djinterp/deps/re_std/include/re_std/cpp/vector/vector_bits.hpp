/*******************************************************************************
* re_std [vector]                                                vector_bits.hpp
*
* What a vector<bool> is made of:
*   bits, kept in words, of which many are read, written and copied at once; a
* reference to one, which stands for a bool&; and the iterators.
*
*   A REFERENCE IS AN OBJECT, as in std: auto bit = flags[0] is one and writes
* to the vector, where bool bit = flags[0] is a copy.
*
* HOW TO USE
* ----------
*   A header of re_std's <vector> includes this one; a program has no need to.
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
* path:      /include/re_std/cpp/vector/vector_bits.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BITS BY THE WORD
    ----------------
2.  A REFERENCE TO A BIT
    --------------------
3.  AN ITERATOR OVER BITS
    ---------------------
4.  TWO RUNS OF BITS
    ----------------
*/

#ifndef RE_STD_VECTOR_BITS_HPP
#define RE_STD_VECTOR_BITS_HPP 1

// re_std
#include "../../config.hpp"                   // RE_STD_* configuration
#include "../climits/climits.hpp"             // CHAR_BIT
#include "../iterator/std_iterator_tags.hpp"  // std_random_access_tag
#include "../type_traits/enable_if.hpp"       // enable_if

// std
#include <cstddef>  // size_t, ptrdiff_t

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <compare>  // strong_ordering
#endif


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  BITS BY THE WORD
//==============================================================================

    // bits_word
    //   type: the word that a vector<bool> keeps its bits in, the first bit in
    // the lowest place.
    typedef std::size_t bits_word;

    // bits_each
    //   constant: how many bits a word has.
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR std::size_t bits_each =
        sizeof(bits_word) * CHAR_BIT;

    /**
     * @brief Counts the words that some bits take.
     *
     * @param[in] _count  how many bits.
     * @return how many words.
     */
    RE_STD_CONSTEXPR_INLINE
    std::size_t
    bits_words(
        std::size_t _count
    ) RE_STD_NOEXCEPT
    {
        return (_count / bits_each) +
               static_cast<std::size_t>((_count % bits_each) != 0);
    }

    /**
     * @brief Makes a word whose lowest bits are 1.
     *
     * @param[in] _count  how many bits; not more than a word has.
     * @return the word.
     */
    RE_STD_CONSTEXPR_INLINE
    bits_word
    bits_low(
        std::size_t _count
    ) RE_STD_NOEXCEPT
    {
        return (_count == bits_each)
                   ? ~static_cast<bits_word>(0)
                   : ((static_cast<bits_word>(1) << _count) - 1);
    }

    /**
     * @brief Reads up to a word of bits from any place.
     *
     * @param[in] _at     the words.
     * @param[in] _index  the place of the first bit.
     * @param[in] _count  how many; from 1 to a word of them.
     * @return the bits, the first one lowest.
     */
    inline RE_STD_CONSTEXPR_CPP20
    bits_word
    bits_read(
        const bits_word* _at,
        std::size_t      _index,
        std::size_t      _count
    ) RE_STD_NOEXCEPT
    {
        const std::size_t shift = _index % bits_each;
        const bits_word*  word  = _at + (_index / bits_each);
        bits_word         bits  = *word >> shift;

        // the rest of them is in the next word
        if (_count > bits_each - shift)
        {
            bits |= word[1] << (bits_each - shift);
        }

        return bits & internal::bits_low(_count);
    }

    /**
     * @brief Writes bits into one word.
     *
     * @param[in,out] _at     the words.
     * @param[in]     _index  the place of the first bit.
     * @param[in]     _count  how many; not more than that word has from there
     *                        on.
     * @param[in]     _bits   the bits, the first one lowest; no others are 1.
     */
    inline RE_STD_CONSTEXPR_CPP20
    void
    bits_write(
        bits_word*  _at,
        std::size_t _index,
        std::size_t _count,
        bits_word   _bits
    ) RE_STD_NOEXCEPT
    {
        const std::size_t shift = _index % bits_each;
        bits_word&        word  = _at[_index / bits_each];

        word = (word & ~(internal::bits_low(_count) << shift)) |
               (_bits << shift);

        return;
    }

    /**
     * @brief Makes bits all alike.
     *
     * @param[in,out] _at     the words.
     * @param[in]     _first  the place of the first bit.
     * @param[in]     _last   the end of them.
     * @param[in]     _value  what they become.
     */
    inline RE_STD_CONSTEXPR_CPP20
    void
    bits_fill(
        bits_word*  _at,
        std::size_t _first,
        std::size_t _last,
        bool        _value
    ) RE_STD_NOEXCEPT
    {
        const bits_word all = _value ? ~static_cast<bits_word>(0)
                                     : static_cast<bits_word>(0);

        while (_first != _last)
        {
            // to the end of a word, or a whole one
            const std::size_t rest  = bits_each - (_first % bits_each);
            const std::size_t count = (_last - _first < rest) ? (_last - _first)
                                                              : rest;

            internal::bits_write(_at,
                                 _first,
                                 count,
                                 all & internal::bits_low(count));
            _first += count;
        }

        return;
    }

    /**
     * @brief Reads a whole word of bits from any place.
     *
     * @param[in] _at     the word that the first bit is in.
     * @param[in] _shift  the place of the first bit there.
     * @return the bits, the first one lowest.
     */
    inline RE_STD_CONSTEXPR_CPP20
    bits_word
    bits_read_word(
        const bits_word* _at,
        std::size_t      _shift
    ) RE_STD_NOEXCEPT
    {
        return (_shift == 0)
                   ? *_at
                   : ((*_at >> _shift) | (_at[1] << (bits_each - _shift)));
    }

    /**
     * @brief Copies bits, the first ones first: to anywhere, or down in the
     *        same words.
     *
     * @param[in]     _from   the words they are in.
     * @param[in]     _first  the place of the first one there.
     * @param[in]     _count  how many.
     * @param[in,out] _to     the words they go to.
     * @param[in]     _index  the place of the first one there.
     */
    inline RE_STD_CONSTEXPR_CPP20
    void
    bits_copy(
        const bits_word* _from,
        std::size_t      _first,
        std::size_t      _count,
        bits_word*       _to,
        std::size_t      _index
    ) RE_STD_NOEXCEPT
    {
        const std::size_t lead = (bits_each - (_index % bits_each)) % bits_each;

        // to where a word of the target begins
        if ( (lead != 0) &&
             (_count != 0) )
        {
            const std::size_t count = (_count < lead) ? _count : lead;

            internal::bits_write(_to,
                                 _index,
                                 count,
                                 internal::bits_read(_from, _first, count));
            _first += count;
            _index += count;
            _count -= count;
        }

        const std::size_t      shift = _first % bits_each;
        const std::size_t      words = _count / bits_each;
        const bits_word* const from  = _from + (_first / bits_each);
        bits_word* const       to    = _to + (_index / bits_each);

        for (std::size_t i = 0; i < words; ++i)
        {
            to[i] = internal::bits_read_word(from + i,
                                             shift);
        }

        const std::size_t done = words * bits_each;

        if (_count != done)
        {
            internal::bits_write(_to,
                                 _index + done,
                                 _count - done,
                                 internal::bits_read(_from,
                                                     _first + done,
                                                     _count - done));
        }

        return;
    }

    /**
     * @brief Copies bits up in the same words, the last ones first.
     *
     * @param[in,out] _at     the words.
     * @param[in]     _first  the place of the first one.
     * @param[in]     _count  how many.
     * @param[in]     _index  the place where the first one goes; after _first.
     */
    inline RE_STD_CONSTEXPR_CPP20
    void
    bits_copy_up(
        bits_word*  _at,
        std::size_t _first,
        std::size_t _count,
        std::size_t _index
    ) RE_STD_NOEXCEPT
    {
        const std::size_t tail = (_index + _count) % bits_each;

        // from the end to where a word of the target begins
        if ( (tail != 0) &&
             (_count != 0) )
        {
            const std::size_t count = (_count < tail) ? _count : tail;

            _count -= count;
            internal::bits_write(_at,
                                 _index + _count,
                                 count,
                                 internal::bits_read(_at,
                                                     _first + _count,
                                                     count));
        }

        const std::size_t shift = (_first + _count) % bits_each;

        for (; _count >= bits_each; _count -= bits_each)
        {
            const std::size_t from = (_first + _count) / bits_each;

            _at[((_index + _count) / bits_each) - 1] =
                internal::bits_read_word(_at + from - 1,
                                         shift);
        }

        if (_count != 0)
        {
            internal::bits_write(_at,
                                 _index,
                                 _count,
                                 internal::bits_read(_at, _first, _count));
        }

        return;
    }


//==============================================================================
// 2.  A REFERENCE TO A BIT
//==============================================================================

    // bit_reference
    //   class: a bit of a vector<bool>, to be read and written like a bool&.
    class bit_reference
    {
        bits_word* m_at;    // the word that it is in
        bits_word  m_mask;  // that bit of it

    public:
        /**
         * @brief Refers to a bit.
         *
         * @param[in] _at     the words.
         * @param[in] _index  the place of the bit.
         */
        RE_STD_CONSTEXPR
        bit_reference(
            bits_word*  _at,
            std::size_t _index
        ) RE_STD_NOEXCEPT
            : m_at(_at + (_index / bits_each)),
              m_mask(static_cast<bits_word>(1) << (_index % bits_each))
        {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        /**
         * @brief Refers to the same bit as another.
         */
        bit_reference(const bit_reference&) = default;
#endif

        /**
         * @brief Reads the bit.
         *
         * @return what it is.
         */
        RE_STD_CONSTEXPR
        operator bool() const RE_STD_NOEXCEPT
        {
            return ((*m_at & m_mask) != 0);
        }

        /**
         * @brief Writes the bit.
         *
         * @param[in] _value  what it becomes.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        bit_reference&
        operator=(
            bool _value
        ) RE_STD_NOEXCEPT
        {
            m_write(_value);

            return *this;
        }

        /**
         * @brief Writes the bit through a reference that is const, as an
         *        algorithm of C++20 may have it (C++23).
         *
         * @param[in] _value  what it becomes.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        const bit_reference&
        operator=(
            bool _value
        ) const RE_STD_NOEXCEPT
        {
            m_write(_value);

            return *this;
        }

        /**
         * @brief Writes what another bit is.
         *
         * @param[in] _other  the other.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        bit_reference&
        operator=(
            const bit_reference& _other
        ) RE_STD_NOEXCEPT
        {
            m_write(static_cast<bool>(_other));

            return *this;
        }

        /**
         * @brief Turns the bit over.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        flip() RE_STD_NOEXCEPT
        {
            *m_at ^= m_mask;

            return;
        }

    private:
        /**
         * @brief Writes the bit.
         *
         * @param[in] _value  what it becomes.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        m_write(
            bool _value
        ) const RE_STD_NOEXCEPT
        {
            if (_value)
            {
                *m_at |= m_mask;
            }
            else
            {
                *m_at &= ~m_mask;
            }

            return;
        }
    };

    /**
     * @brief Swaps two bits.
     *
     * @param[in] _first   one.
     * @param[in] _second  the other.
     */
    inline RE_STD_CONSTEXPR_CPP20
    void
    swap(
        bit_reference _first,
        bit_reference _second
    ) RE_STD_NOEXCEPT
    {
        const bool value = _first;

        _first  = static_cast<bool>(_second);
        _second = value;

        return;
    }

    /**
     * @brief Swaps a bit and a bool.
     *
     * @param[in]     _first   the bit.
     * @param[in,out] _second  the bool.
     */
    inline RE_STD_CONSTEXPR_CPP20
    void
    swap(
        bit_reference _first,
        bool&         _second
    ) RE_STD_NOEXCEPT
    {
        const bool value = _first;

        _first  = _second;
        _second = value;

        return;
    }

    /**
     * @brief Swaps a bool and a bit.
     *
     * @param[in,out] _first   the bool.
     * @param[in]     _second  the bit.
     */
    inline RE_STD_CONSTEXPR_CPP20
    void
    swap(
        bool&         _first,
        bit_reference _second
    ) RE_STD_NOEXCEPT
    {
        const bool value = _first;

        _first  = static_cast<bool>(_second);
        _second = value;

        return;
    }


//==============================================================================
// 3.  AN ITERATOR OVER BITS
//==============================================================================

    // bit_iterator_types
    //   trait: what an iterator over bits gives: a bool, if it only reads.
    template<bool Reads>
    struct bit_iterator_types
    {
        typedef bool             reference;
        typedef const bool*      pointer;
        typedef const bits_word* words;
    };

    // bit_iterator_types<false>
    //   trait: a reference, if it writes too.
    template<>
    struct bit_iterator_types<false>
    {
        typedef bit_reference  reference;
        typedef bit_reference* pointer;
        typedef bits_word*     words;
    };

    // bit_iterator
    //   class: an iterator over the bits of a vector<bool>: the words, and the
    // place of a bit in them. Reads is whether it only reads.
    template<bool Reads>
    class bit_iterator
    {
    public:
        // value_type, reference, pointer, difference_type
        //   type: bool, what * gives, a pointer to that, and std::ptrdiff_t.
        typedef bool                                          value_type;
        typedef typename bit_iterator_types<Reads>::reference reference;
        typedef typename bit_iterator_types<Reads>::pointer   pointer;
        typedef std::ptrdiff_t                                difference_type;

        // iterator_category
        //   type: std's random access tag, which std's algorithms ask for.
        typedef std_random_access_tag iterator_category;

        // words_type
        //   type: a pointer to the words.
        typedef typename bit_iterator_types<Reads>::words words_type;

        /**
         * @brief Makes an iterator that refers to nothing.
         */
        RE_STD_CONSTEXPR
        bit_iterator() RE_STD_NOEXCEPT
            : m_words(),
              m_index(0)
        {}

        /**
         * @brief Makes an iterator to a bit.
         *
         * @param[in] _words  the words.
         * @param[in] _index  the place of the bit.
         */
        RE_STD_CONSTEXPR
        bit_iterator(
            words_type  _words,
            std::size_t _index
        ) RE_STD_NOEXCEPT
            : m_words(_words),
              m_index(_index)
        {}

        /**
         * @brief Makes one that reads from one that writes.
         *
         * @param[in] _other  the iterator.
         */
        template<bool Other>
        RE_STD_CONSTEXPR
        bit_iterator(
            const bit_iterator<Other>& _other,
            typename enable_if<((Reads) && (!Other)), int>::type = 0
        ) RE_STD_NOEXCEPT
            : m_words(_other.words()),
              m_index(_other.index())
        {}

        /**
         * @brief Gives the words.
         *
         * @return them.
         */
        RE_STD_CONSTEXPR
        words_type
        words() const RE_STD_NOEXCEPT
        {
            return m_words;
        }

        /**
         * @brief Gives the place of the bit.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR
        std::size_t
        index() const RE_STD_NOEXCEPT
        {
            return m_index;
        }

        /**
         * @brief Gives the bit.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR
        reference
        operator*() const RE_STD_NOEXCEPT
        {
            return m_bit(m_words,
                         m_index);
        }

        /**
         * @brief Gives the bit some places on.
         *
         * @param[in] _count  how many places.
         * @return it.
         */
        RE_STD_CONSTEXPR
        reference
        operator[](
            difference_type _count
        ) const RE_STD_NOEXCEPT
        {
            return *(*this + _count);
        }

        /**
         * @brief Steps to the next bit.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        bit_iterator&
        operator++() RE_STD_NOEXCEPT
        {
            ++m_index;

            return *this;
        }

        /**
         * @brief Steps to the next bit.
         *
         * @return the iterator before the step.
         */
        RE_STD_CONSTEXPR_CPP14
        bit_iterator
        operator++(
            int
        ) RE_STD_NOEXCEPT
        {
            const bit_iterator was = *this;

            ++m_index;

            return was;
        }

        /**
         * @brief Steps to the bit before.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        bit_iterator&
        operator--() RE_STD_NOEXCEPT
        {
            --m_index;

            return *this;
        }

        /**
         * @brief Steps to the bit before.
         *
         * @return the iterator before the step.
         */
        RE_STD_CONSTEXPR_CPP14
        bit_iterator
        operator--(
            int
        ) RE_STD_NOEXCEPT
        {
            const bit_iterator was = *this;

            --m_index;

            return was;
        }

        /**
         * @brief Steps some places on.
         *
         * @param[in] _count  how many places.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        bit_iterator&
        operator+=(
            difference_type _count
        ) RE_STD_NOEXCEPT
        {
            m_index += static_cast<std::size_t>(_count);

            return *this;
        }

        /**
         * @brief Gives the iterator some places on.
         *
         * @param[in] _count  how many places.
         * @return it.
         */
        RE_STD_CONSTEXPR
        bit_iterator
        operator+(
            difference_type _count
        ) const RE_STD_NOEXCEPT
        {
            return bit_iterator(m_words,
                                m_index + static_cast<std::size_t>(_count));
        }

        /**
         * @brief Steps some places back.
         *
         * @param[in] _count  how many places.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        bit_iterator&
        operator-=(
            difference_type _count
        ) RE_STD_NOEXCEPT
        {
            m_index -= static_cast<std::size_t>(_count);

            return *this;
        }

        /**
         * @brief Gives the iterator some places back.
         *
         * @param[in] _count  how many places.
         * @return it.
         */
        RE_STD_CONSTEXPR
        bit_iterator
        operator-(
            difference_type _count
        ) const RE_STD_NOEXCEPT
        {
            return bit_iterator(m_words,
                                m_index - static_cast<std::size_t>(_count));
        }

    private:
        words_type  m_words;
        std::size_t m_index;

        /**
         * @brief Refers to a bit.
         *
         * @param[in] _words  the words.
         * @param[in] _index  the place of the bit.
         * @return the reference.
         */
        static RE_STD_CONSTEXPR
        bit_reference
        m_bit(
            bits_word*  _words,
            std::size_t _index
        ) RE_STD_NOEXCEPT
        {
            return bit_reference(_words,
                                 _index);
        }

        /**
         * @brief Reads a bit.
         *
         * @param[in] _words  the words.
         * @param[in] _index  the place of the bit.
         * @return what it is.
         */
        static RE_STD_CONSTEXPR_CPP14
        bool
        m_bit(
            const bits_word* _words,
            std::size_t      _index
        ) RE_STD_NOEXCEPT
        {
            const bits_word word = _words[_index / bits_each];

            return (((word >> (_index % bits_each)) & 1u) != 0);
        }
    };

    /**
     * @brief Gives the iterator some places on.
     *
     * @param[in] _count  how many places.
     * @param[in] _at     the iterator.
     * @return it.
     */
    template<bool Reads>
    RE_STD_CONSTEXPR
    bit_iterator<Reads>
    operator+(
        std::ptrdiff_t             _count,
        const bit_iterator<Reads>& _at
    ) RE_STD_NOEXCEPT
    {
        return _at + _count;
    }

    /**
     * @brief Counts the places from one iterator to another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return the places from _rhs to _lhs.
     */
    template<bool Left,
             bool Right>
    RE_STD_CONSTEXPR
    std::ptrdiff_t
    operator-(
        const bit_iterator<Left>&  _lhs,
        const bit_iterator<Right>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return static_cast<std::ptrdiff_t>(_lhs.index()) -
               static_cast<std::ptrdiff_t>(_rhs.index());
    }

    /**
     * @brief Tests whether one iterator is at the same place as another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return true when it is.
     */
    template<bool Left,
             bool Right>
    RE_STD_CONSTEXPR
    bool
    operator==(
        const bit_iterator<Left>&  _lhs,
        const bit_iterator<Right>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.index() == _rhs.index());
    }

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Orders two iterators.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return the order.
     */
    template<bool Left,
             bool Right>
    constexpr
    std::strong_ordering
    operator<=>(
        const bit_iterator<Left>&  _lhs,
        const bit_iterator<Right>& _rhs
    ) noexcept
    {
        return _lhs.index() <=> _rhs.index();
    }

#else

    /**
     * @brief Tests whether one iterator is at another place than another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return true when it is.
     */
    template<bool Left,
             bool Right>
    RE_STD_CONSTEXPR
    bool
    operator!=(
        const bit_iterator<Left>&  _lhs,
        const bit_iterator<Right>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.index() != _rhs.index());
    }

    /**
     * @brief Tests whether one iterator is before another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return true when it is.
     */
    template<bool Left,
             bool Right>
    RE_STD_CONSTEXPR
    bool
    operator<(
        const bit_iterator<Left>&  _lhs,
        const bit_iterator<Right>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.index() < _rhs.index());
    }

    /**
     * @brief Tests whether one iterator is not after another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return true when it is.
     */
    template<bool Left,
             bool Right>
    RE_STD_CONSTEXPR
    bool
    operator<=(
        const bit_iterator<Left>&  _lhs,
        const bit_iterator<Right>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.index() <= _rhs.index());
    }

    /**
     * @brief Tests whether one iterator is after another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return true when it is.
     */
    template<bool Left,
             bool Right>
    RE_STD_CONSTEXPR
    bool
    operator>(
        const bit_iterator<Left>&  _lhs,
        const bit_iterator<Right>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.index() > _rhs.index());
    }

    /**
     * @brief Tests whether one iterator is not before another.
     *
     * @param[in] _lhs  the left iterator.
     * @param[in] _rhs  the right iterator.
     * @return true when it is.
     */
    template<bool Left,
             bool Right>
    RE_STD_CONSTEXPR
    bool
    operator>=(
        const bit_iterator<Left>&  _lhs,
        const bit_iterator<Right>& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.index() >= _rhs.index());
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


//==============================================================================
// 4.  TWO RUNS OF BITS
//==============================================================================

    /**
     * @brief Tests whether two runs of bits are equal, by the word.
     *
     * @param[in] _lhs    the first run.
     * @param[in] _rhs    the second.
     * @param[in] _count  how many bits each has.
     * @return true when they are.
     */
    inline RE_STD_CONSTEXPR_CPP20
    bool
    vector_same(
        const bit_iterator<true>& _lhs,
        const bit_iterator<true>& _rhs,
        std::size_t               _count
    ) RE_STD_NOEXCEPT
    {
        for (std::size_t i = 0; i < _count; i += bits_each)
        {
            const std::size_t rest  = _count - i;
            const std::size_t count = (rest < bits_each) ? rest : bits_each;

            if (internal::bits_read(_lhs.words(), _lhs.index() + i, count) !=
                internal::bits_read(_rhs.words(), _rhs.index() + i, count))
            {
                return false;
            }
        }

        return true;
    }

    /**
     * @brief Finds the first place where two runs of bits differ, by the word.
     *
     * @param[in] _lhs    the first run.
     * @param[in] _rhs    the second.
     * @param[in] _count  how many bits are looked at.
     * @return the place, or the count where they do not.
     */
    inline RE_STD_CONSTEXPR_CPP20
    std::size_t
    vector_differ(
        const bit_iterator<true>& _lhs,
        const bit_iterator<true>& _rhs,
        std::size_t               _count
    ) RE_STD_NOEXCEPT
    {
        for (std::size_t i = 0; i < _count; i += bits_each)
        {
            const std::size_t rest  = _count - i;
            const std::size_t count = (rest < bits_each) ? rest : bits_each;
            bits_word         apart =
                internal::bits_read(_lhs.words(), _lhs.index() + i, count) ^
                internal::bits_read(_rhs.words(), _rhs.index() + i, count);

            if (apart != 0)
            {
                for (; (apart & 1u) == 0; apart >>= 1)
                {
                    ++i;
                }

                return i;
            }
        }

        return _count;
    }

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Orders two runs of bits by the first that differ: 0 is before 1.
     *
     * @param[in] _lhs    the first run.
     * @param[in] _rhs    the second.
     * @param[in] _count  how many bits are looked at.
     * @return their order; equal, where none do.
     */
    inline constexpr
    std::strong_ordering
    vector_order(
        const bit_iterator<true>& _lhs,
        const bit_iterator<true>& _rhs,
        std::size_t               _count
    ) RE_STD_NOEXCEPT
    {
        const std::size_t at = internal::vector_differ(_lhs,
                                                       _rhs,
                                                       _count);

        if (at == _count)
        {
            return std::strong_ordering::equal;
        }

        return _rhs[static_cast<std::ptrdiff_t>(at)]
                   ? std::strong_ordering::less
                   : std::strong_ordering::greater;
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // internal

}  // re_std


#endif  // RE_STD_VECTOR_BITS_HPP
