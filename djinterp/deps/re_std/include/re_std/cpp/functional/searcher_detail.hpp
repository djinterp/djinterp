/*******************************************************************************
* re_std [functional]                                        searcher_detail.hpp
*
* searcher_detail exception header:
*   internal support for the Boyer-Moore searchers.
*
*   Not a public header.  Provides two things the searchers need and re_std
* does not yet have anywhere else:
*
*     internal::searcher_buffer<T>   a minimal owning dynamic array
*     internal::bad_char_table<...>  the last-occurrence table, in two forms
*
*   WHY A LOCAL BUFFER AND NOT A CONTAINER.
*   libstdc++ builds these tables in std::vector and std::unordered_map.
* re_std has neither yet - <vector> is roadmap 50 and <unordered_map> is 58 -
* so the searchers would be blocked for a long time on containers they barely
* use.  A ~60-line owning buffer is the honest way through: it is an
* implementation detail, never named in the public interface, and it goes away
* the day <vector> lands.
*
*   THE TABLE HAS TWO STRATEGIES, AND THE SPLIT IS NOT A MICRO-OPTIMISATION.
*   For a one-byte value type the alphabet is 256 symbols, so the table is a
* flat array: O(1) lookup, no hashing, no allocation beyond a fixed block.
* That is the case that actually occurs - searching char strings - and it is
* worth having exactly right.
*   For everything else the alphabet is unbounded and the table must be a hash
* map.  It is open-addressed with linear probing rather than chained, because
* chaining would need a node allocation per entry and the table is built once
* and then only read.
*
*   NOTE ON HASH AVAILABILITY.
*   The general strategy needs re_std::hash, which floors at C++11.  The
* one-byte strategy needs no hash at all, which is why default_searcher (no
* table) reaches C++98 while the Boyer-Moore searchers stop at C++11.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <functional> at once: it
* includes each header of its folder, functional/.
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
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/functional/searcher_detail.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_SEARCHER_DETAIL_HPP
#define RE_STD_FUNCTIONAL_SEARCHER_DETAIL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // is_integral
#include "./hash.hpp"                      // hash


namespace re_std
{
namespace internal
{

// searcher_buffer
//   class: a minimal owning dynamic array.  Deliberately not a container -
// no iterators, no growth, no allocator support.  Sized once at construction,
// which is all the searchers need.
template<typename Type>
class searcher_buffer
{
    Type*  m_data;
    size_t m_size;

public:
    /**
     * @brief Makes an empty buffer.
     */
    searcher_buffer() RE_STD_NOEXCEPT
        : m_data(0),
          m_size(0)
    {}

    /**
     * @brief Makes a buffer of _n copies of _fill.
     *
     * @param[in] _n     the size.
     * @param[in] _fill  the value.
     */
    explicit
    searcher_buffer(
        size_t      _n,
        const Type& _fill = Type()
    )
        : m_data(_n ? new Type[_n] : 0),
          m_size(_n)
    {
        for (size_t i = 0; i < m_size; ++i)
        {
            m_data[i] = _fill;
        }

        return;
    }

    /**
     * @brief Copies a buffer, element by element.
     *
     * @param[in] _other  the buffer to copy.
     */
    searcher_buffer(
        const searcher_buffer& _other
    )
        : m_data(_other.m_size ? new Type[_other.m_size] : 0),
          m_size(_other.m_size)
    {
        for (size_t i = 0; i < m_size; ++i)
        {
            m_data[i] = _other.m_data[i];
        }

        return;
    }

    /**
     * @brief Copy-assigns, by copy and swap.
     *
     * @param[in] _other  the buffer to copy.
     * @return *this.
     */
    searcher_buffer& operator=(
        const searcher_buffer& _other
    )
    {
        if (this != &_other)
        {
            searcher_buffer tmp(_other);
            swap(tmp);
        }

        return *this;
    }

    /**
     * @brief Moves a buffer: its storage.
     *
     * @param[in] _other  the buffer to move from.
     * @post   _other is empty.
     */
    searcher_buffer(
        searcher_buffer&& _other
    ) RE_STD_NOEXCEPT
        : m_data(_other.m_data),
          m_size(_other.m_size)
    {
        _other.m_data = 0;
        _other.m_size = 0;

        return;
    }

    /**
     * @brief Move-assigns, freeing its own storage first.
     *
     * @param[in] _other  the buffer to move from.
     * @return *this.
     */
    searcher_buffer& operator=(
        searcher_buffer&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            delete[] m_data;
            m_data       = _other.m_data;
            m_size       = _other.m_size;
            _other.m_data = 0;
            _other.m_size = 0;
        }

        return *this;
    }

    /**
     * @brief Frees the storage.
     */
    ~searcher_buffer()
    {
        delete[] m_data;
    }

    /**
     * @brief Exchanges two buffers' storage.
     *
     * @param[in,out] _other  the buffer to exchange with.
     */
    void swap(
        searcher_buffer& _other
    ) RE_STD_NOEXCEPT
    {
        Type* const d = m_data; m_data = _other.m_data; _other.m_data = d;
        const size_t s = m_size; m_size = _other.m_size; _other.m_size = s;

        return;
    }

    /**
     * @brief Returns the number of elements.
     *
     * @return the size.
     */
    size_t size() const RE_STD_NOEXCEPT
    {
        return m_size;
    }

    /**
     * @brief Tests whether the buffer is empty.
     *
     * @return size() == 0.
     */
    bool empty() const RE_STD_NOEXCEPT
    {
        return m_size == 0;
    }

    /**
     * @brief Returns element _i.
     *
     * @param[in] _i  the index.
     * @pre    _i < size().
     * @return a reference to it.
     */
    Type& operator[](
        size_t _i
    )
    {
        return m_data[_i];
    }

    /**
     * @brief Returns element _i, const.
     *
     * @param[in] _i  the index.
     * @pre    _i < size().
     * @return a const reference to it.
     */
    const Type& operator[](
        size_t _i
    ) const
    {
        return m_data[_i];
    }
};

// =============================================================================
// BAD-CHARACTER TABLE
// =============================================================================

// bad_char_table
//   class: maps a value to the index of its LAST occurrence in the pattern,
// or -1 when it does not occur.  Primary template is the general (hashed)
// strategy; the one-byte specialisation follows.
template<typename Value,
         typename Hash,
         typename Pred,
         bool Direct = ( is_integral<Value>::value && sizeof(Value) == 1)>
class bad_char_table
{
    //   open-addressed, linear-probed, power-of-two capacity.  Built once and
    // then read-only, so there is no erase and no tombstone handling.
    searcher_buffer<Value>     m_keys;
    searcher_buffer<ptrdiff_t> m_vals;
    searcher_buffer<char>      m_used;
    size_t                     m_mask;
    Hash                       m_hash;
    Pred                       m_pred;

    /**
     * @brief Finds _key's slot by hashing and linear probing.
     *
     * @param[in] _key  the element.
     * @return the slot holding it, or the empty one where it would go.
     */
    size_t m_slot_for(
        const Value& _key
    ) const
    {
        size_t i = static_cast<size_t>(m_hash(_key)) & m_mask;
        while (m_used[i] && !m_pred(m_keys[i], _key))
        {
            i = (i + 1) & m_mask;
        }

        return i;
    }

public:
    /**
     * @brief Makes a hashed bad-character table, its capacity the next power of
     *        two at least twice the pattern's length, so probing stays short.
     *
     * @param[in] _pattern_size  the pattern's length.
     * @param[in] _h             the hash.
     * @param[in] _p             the equality predicate.
     */
    bad_char_table(
        size_t _pattern_size,
        Hash   _h,
        Pred   _p
    )
        : m_keys(),
          m_vals(),
          m_used(),
          m_mask(0),
          m_hash(_h),
          m_pred(_p)
    {
        //   capacity is the next power of two at least twice the pattern
        // length, so the load factor stays under 0.5 and linear probing does
        // not degrade.  A pattern of length 0 still needs one slot so that
        // m_slot_for has somewhere to land.
        size_t cap = 8;
        while (cap < (_pattern_size * 2 + 1))
        {
            cap <<= 1;
        }
        m_keys = searcher_buffer<Value>(cap);
        m_vals = searcher_buffer<ptrdiff_t>(cap,
                                            -1);
        m_used = searcher_buffer<char>(cap,
                                       0);
        m_mask = cap - 1;

        return;
    }

    /**
     * @brief Records _index as _key's last position in the pattern.
     *
     * @param[in] _key    the element.
     * @param[in] _index  its position.
     */
    void set(
        const Value& _key,
        ptrdiff_t    _index
    )
    {
        const size_t i = m_slot_for(_key);
        m_keys[i] = _key;
        m_vals[i] = _index;
        m_used[i] = 1;

        return;
    }

    /**
     * @brief Returns _key's last position in the pattern.
     *
     * @param[in] _key  the element.
     * @return the position; -1 when it is not in the pattern.
     */
    ptrdiff_t get(
        const Value& _key
    ) const
    {
        const size_t i = m_slot_for(_key);

        return m_used[i] ? m_vals[i] : static_cast<ptrdiff_t>(-1);
    }
};

// bad_char_table<..., true>
//   class: flat-array strategy for one-byte value types.  256 entries, direct
// indexing, no hashing.  This is the case that actually occurs.
template<typename Value,
         typename Hash,
         typename Pred>
class bad_char_table<Value, Hash, Pred, true>
{
    ptrdiff_t m_table[256];

    /**
     * @brief Indexes a character through unsigned char, so a negative signed
     *        char lands in [0, 256): the usual signedness bug of hand-written
     *        Boyer-Moore.
     *
     * @param[in] _v  the character.
     * @return the index.
     */
    static
    size_t m_index_of(
        const Value& _v
    )
    {
        return static_cast<size_t>(
            static_cast<unsigned char>(static_cast<char>(_v)));
    }

public:
    /**
     * @brief Makes a direct 256-entry table, for single-byte elements, every
     *        entry -1.
     */
    bad_char_table(
        size_t,
        Hash,
        Pred
    )
    {
        for (size_t i = 0; i < 256; ++i)
        {
            m_table[i] = -1;
        }

        return;
    }

    /**
     * @brief Records _index as _key's last position in the pattern.
     *
     * @param[in] _key    the character.
     * @param[in] _index  its position.
     */
    void set(
        const Value& _key,
        ptrdiff_t    _index
    )
    {
        m_table[m_index_of(_key)] = _index;

        return;
    }

    /**
     * @brief Returns _key's last position in the pattern.
     *
     * @param[in] _key  the character.
     * @return the position; -1 when it is not in the pattern.
     */
    ptrdiff_t get(
        const Value& _key
    ) const
    {
        return m_table[m_index_of(_key)];
    }
};

}  // internal
}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FUNCTIONAL_SEARCHER_DETAIL_HPP
