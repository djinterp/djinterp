/*******************************************************************************
* djinterp [re_std]                                                   bitset.hpp
*
* bitset header:
*   A fixed-size sequence of N bits with the full standard operator
* surface: test / set / reset / flip, the bitwise operators, shifts,
* and the all / any / none / count observers.
*
*     bitset<8> b(0xA5ull);
*     b.count();        // 4
*     b[0];             // true
*     (b << 1).to_ulong();
*
*   WHAT IS DELIBERATELY MISSING, AND WHY:
*   std::bitset has three members that traffic in std::string -
* the string constructor, to_string, and the stream operators. re_std
* has no <string>, so those cannot be provided without either pulling
* in a dependency that does not exist or inventing a substitute API.
* Neither is acceptable, so they are ABSENT rather than approximated:
*
*     bitset(const char*)      - PROVIDED (needs no string type)
*     bitset(const string&)    - absent until <string> ships
*     to_string()              - absent until <string> ships
*     operator<< / >>          - absent until <ostream> ships
*
*   The char-pointer constructor covers the common case, so a caller
* can still build a bitset from a literal. Everything else waits.
*
*   STORAGE:
*   An array of unsigned long long words, ceil(N / 64) of them. A
* zero-length bitset still allocates one word, because a zero-length
* array is ill-formed and every observer then needs a special case;
* one wasted word is cheaper than that.
*
*   THE UNUSED HIGH BITS OF THE LAST WORD ARE ALWAYS ZERO.
*   Every mutating operation re-trims them. This is load-bearing, not
* tidiness: count(), any() and operator== all read whole words, so a
* stray bit above position N-1 would make a bitset compare unequal to
* itself after a flip, or report a count that is too high. m_trim() is
* called at the end of flip, <<=, >>= and set().
*
*   reference:
*   operator[] on a non-const bitset returns a PROXY, not a bool&,
* because a bit is not addressable. The proxy holds the owning bitset
* and the index, and its operator= writes back.
*
*   PORTABILITY:
*   std::bitset is C++98; re_std requires C++11 for unsigned long long
* and the constexpr surface. Most const observers are constexpr from
* C++11; the mutators are constexpr from C++14, where a constexpr
* function may contain statements. std did not make bitset constexpr
* until C++23, so re_std is ahead here.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bitset, part of re_std's <bitset>; it needs
* C++11 or later.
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
* path:      /inc/re_std/cpp/bitset/bitset.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY
    -------------
1.  BITSET
    ------
2.  FREE BITWISE OPERATORS
    ----------------------
*/

#ifndef RE_STD_BITSET_HPP
#define RE_STD_BITSET_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
#if !RE_STD_HAS_EXCEPTIONS
    #include <cstdlib>  // std::abort, a bad character without exceptions
#endif

// re_std
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../stdexception/out_of_range.hpp"      // out_of_range
#include "../stdexception/overflow_error.hpp"    // overflow_error
#include "../stdexception/invalid_argument.hpp"  // invalid_argument


// RE_STD_INTERNAL_BITSET_THROW
//   macro (internal): every bitset error, as an expression: throw EXC(MSG)
// where exceptions are on, as std's bitset does; std::abort() where they are
// off, as std's does then (the choice function.hpp makes). A macro, not a
// function, so the throw stays usable inside a C++11 constexpr expression.
#if RE_STD_HAS_EXCEPTIONS
    #define RE_STD_INTERNAL_BITSET_THROW(EXC, MSG)   throw EXC(MSG)
#else
    #define RE_STD_INTERNAL_BITSET_THROW(EXC, MSG)   std::abort()
#endif  // RE_STD_HAS_EXCEPTIONS

namespace re_std
{


//==============================================================================
// 0.  COMPATIBILITY
//==============================================================================


//==============================================================================
// 1.  BITSET
//==============================================================================

// bitset
//   class: a fixed sequence of N bits packed into unsigned long long
// words. See the header note on the trimming invariant.
template<std::size_t N>
class bitset
{
private:
    // word_type
    //   type: unsigned long long, the word the bits are packed into.
    typedef unsigned long long word_type;

    static const std::size_t m_word_bits = 64;
    // ceil division; the max(...,1) keeps a zero-length bitset legal
    static const std::size_t m_words =
        (N + m_word_bits - 1) / m_word_bits > 0
            ? (N + m_word_bits - 1) / m_word_bits
            : 1;

    word_type m_w[m_words];

    /**
     * @brief Clears the bits above N - 1 in the top word.
     *
     * @note    Every mutator ends with it: count(), any() and operator== read
     *          whole words, so a stray high bit would spoil all three.
     */
    RE_STD_CONSTEXPR_CPP14
    void m_trim()
    {
        const std::size_t used = N % m_word_bits;
        if (used != 0)
        {
            m_w[m_words - 1] &=
                static_cast<word_type>( (static_cast<word_type>(1) << used)
                                        - static_cast<word_type>(1) );
        }

        return;
    }

    /**
     * @brief Counts the set bits of _v, recursively, so it can be constexpr at
     *        C++11.
     *
     * @param[in] _v    the word.
     * @param[in] _acc  the count so far.
     * @return _acc plus the bits set in _v.
     */
    static RE_STD_CONSTEXPR
    int m_popcount(
        word_type _v,
        int       _acc = 0
    )
    {
        return (_v == 0)
            ? _acc
            : m_popcount(static_cast<word_type>(_v >> 1),
                         _acc + static_cast<int>(_v & 1ull));
    }

public:
    // -----------------------------------------------------------------
    // reference proxy
    // -----------------------------------------------------------------

    // reference
    //   class: proxy returned by non-const operator[]. A bit has no
    // address, so a bool& is impossible; the proxy stores the owner and
    // the index and writes back through operator=.
    class reference
    {
    private:
        bitset*     m_owner;
        std::size_t m_pos;

    public:
        /**
         * @brief Makes a reference to bit _p of _b.
         *
         * @param[in,out] _b  the bitset.
         * @param[in]     _p  the position.
         */
        RE_STD_CONSTEXPR_CPP14
        reference(
            bitset&     _b,
            std::size_t _p
        )
            : m_owner(&_b),
              m_pos(_p)
        {}

        /**
         * @brief Makes a reference to the bit _o refers to.
         *
         * @param[in] _o  the other reference.
         */
        reference(
            const reference& _o
        ) = default;

        /**
         * @brief Sets the bit to _v.
         *
         * @param[in] _v  the value.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        reference& operator=(
            bool _v
        )
        {
            m_owner->set(m_pos,
                         _v);

            return *this;
        }

        /**
         * @brief Sets the bit to the value of the bit _o refers to.
         *
         * @param[in] _o  the other reference.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        reference& operator=(
            const reference& _o
        )
        {
            m_owner->set(m_pos,
                         static_cast<bool>(_o));

            return *this;
        }

        /**
         * @brief Reads the bit.
         *
         * @return its value.
         */
        RE_STD_CONSTEXPR
        operator bool() const
        {
            return m_owner->test_unchecked_(m_pos);
        }

        /**
         * @brief Reads the bit, inverted.
         *
         * @return its opposite.
         */
        RE_STD_CONSTEXPR
        bool operator~() const
        {
            return !m_owner->test_unchecked_(m_pos);
        }

        /**
         * @brief Inverts the bit.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        reference& flip()
        {
            m_owner->flip(m_pos);

            return *this;
        }
    };

    /**
     * @brief Reads bit _pos without the bounds check test() makes.
     *
     * @note    Public only because reference needs it.
     *
     * @param[in] _pos  the position.
     * @pre    _pos < N.
     * @return the bit's value.
     */
    RE_STD_CONSTEXPR
    bool test_unchecked_(
        std::size_t _pos
    ) const
    {
        return ( (m_w[_pos / m_word_bits] >> (_pos % m_word_bits)) & 1ull )
               != 0ull;
    }

    // -----------------------------------------------------------------
    // construction
    // -----------------------------------------------------------------

    /**
     * @brief Makes a bitset with every bit clear.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset()
        : m_w()
    {}

    /**
     * @brief Makes a bitset from the low bits of _v; bits past N are dropped,
     *        and bits past 64 are clear.
     *
     * @param[in] _v  the value.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset(
        unsigned long long _v
    )
        : m_w()
    {
        m_w[0] = static_cast<word_type>(_v);
        m_trim();
    }

    /**
     * @brief Makes a bitset from a string of '0' and '1', the last character
     *        it reads the lowest bit, as std's string constructor does.
     *
     * @note    Of a string longer than N it reads the first N characters
     *          ([bitset.cons]); each of the rest must still be '0' or '1'.
     * @note    There is no std::string overload; the header says why.
     * @warning With exceptions off it aborts instead of throwing.
     *
     * @param[in] _s  the string, null-terminated.
     */
    RE_STD_CONSTEXPR_CPP14 explicit
    bitset(
        const char* _s
    )
        : m_w()
    {
        std::size_t len = 0;
        while (_s[len] != '\0')
        {
            ++len;
        }

        const std::size_t read = (len < N) ? len : N;

        for (std::size_t i = 0; i < len; ++i)
        {
            const char c = _s[i];
            if (c != '0' && c != '1')
            {
                RE_STD_INTERNAL_BITSET_THROW(invalid_argument,
                                        "re_std::bitset: character is not '0' or '1'");
            }

            if (i < read && c == '1')
            {
                set(read - 1 - i,
                    true);
            }
        }
    }

    // -----------------------------------------------------------------
    // observers
    // -----------------------------------------------------------------

    /**
     * @brief Returns the number of bits.
     *
     * @return N.
     */
    RE_STD_CONSTEXPR
    std::size_t size() const
    {
        return N;
    }

    /**
     * @brief Reads bit _pos, unchecked.
     *
     * @param[in] _pos  the position.
     * @pre    _pos < N.
     * @return the bit's value.
     */
    RE_STD_CONSTEXPR
    bool operator[](
        std::size_t _pos
    ) const
    {
        return test_unchecked_(_pos);
    }

    /**
     * @brief Returns a reference to bit _pos, unchecked.
     *
     * @param[in] _pos  the position.
     * @pre    _pos < N.
     * @return the reference.
     */
    RE_STD_CONSTEXPR_CPP14
    reference operator[](
        std::size_t _pos
    )
    {
        return reference(*this,
                         _pos);
    }

    /**
     * @brief Reads bit _pos, checked: what sets it apart from operator[].
     *
     * @warning With exceptions off it aborts instead of throwing.
     *
     * @param[in] _pos  the position.
     * @return the bit's value; throws out_of_range when _pos >= N.
     */
    RE_STD_CONSTEXPR
    bool test(
        std::size_t _pos
    ) const
    {
        return (_pos >= N)
            ? (RE_STD_INTERNAL_BITSET_THROW(out_of_range,
                                       "re_std::bitset::test: position out of range"),
               false)
            : test_unchecked_(_pos);
    }

    /**
     * @brief Counts the bits set.
     *
     * @return the count.
     */
    RE_STD_CONSTEXPR_CPP14
    std::size_t count() const
    {
        std::size_t n = 0;
        for (std::size_t i = 0; i < m_words; ++i)
        {
            n += static_cast<std::size_t>(m_popcount(m_w[i]));
        }

        return n;
    }

    /**
     * @brief Tests whether any bit is set.
     *
     * @return true when one is.
     */
    RE_STD_CONSTEXPR_CPP14
    bool any() const
    {
        for (std::size_t i = 0; i < m_words; ++i)
        {
            if (m_w[i] != 0)
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Tests whether no bit is set.
     *
     * @return !any().
     */
    RE_STD_CONSTEXPR_CPP14
    bool none() const
    {
        return !any();
    }

    /**
     * @brief Tests whether every bit is set.
     *
     * @return true when count() is N.
     */
    RE_STD_CONSTEXPR_CPP14
    bool all() const
    {
        return count() == N;
    }

    // -----------------------------------------------------------------
    // mutators
    // -----------------------------------------------------------------

    /**
     * @brief Sets every bit.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset& set()
    {
        for (std::size_t i = 0; i < m_words; ++i)
        {
            m_w[i] = ~static_cast<word_type>(0);
        }
        m_trim();

        return *this;
    }

    /**
     * @brief Sets bit _pos to _v.
     *
     * @warning With exceptions off it aborts instead of throwing.
     *
     * @param[in] _pos  the position.
     * @param[in] _v    the value; true by default.
     * @return *this; throws out_of_range when _pos >= N.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset& set(
        std::size_t _pos,
        bool        _v = true
    )
    {
        if (_pos >= N)
        {
            RE_STD_INTERNAL_BITSET_THROW(out_of_range,
                                    "re_std::bitset::set: position out of range");
        }

        const word_type bit = static_cast<word_type>(
            static_cast<word_type>(1) << (_pos % m_word_bits));
        if (_v)
        {
            m_w[_pos / m_word_bits] |= bit;
        }
        else
        {
            m_w[_pos / m_word_bits] &= static_cast<word_type>(~bit);
        }

        return *this;
    }

    /**
     * @brief Clears every bit.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset& reset()
    {
        for (std::size_t i = 0; i < m_words; ++i)
        {
            m_w[i] = 0;
        }

        return *this;
    }

    /**
     * @brief Clears bit _pos.
     *
     * @warning With exceptions off it aborts instead of throwing.
     *
     * @param[in] _pos  the position.
     * @return *this; throws out_of_range when _pos >= N.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset& reset(
        std::size_t _pos
    )
    {
        return set(_pos,
                   false);
    }

    /**
     * @brief Inverts every bit.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset& flip()
    {
        for (std::size_t i = 0; i < m_words; ++i)
        {
            m_w[i] = static_cast<word_type>(~m_w[i]);
        }
        m_trim();

        return *this;
    }

    /**
     * @brief Inverts bit _pos.
     *
     * @warning With exceptions off it aborts instead of throwing.
     *
     * @param[in] _pos  the position.
     * @return *this; throws out_of_range when _pos >= N.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset& flip(
        std::size_t _pos
    )
    {
        return set(_pos,
                   !test(_pos));
    }

    // -----------------------------------------------------------------
    // conversion
    // -----------------------------------------------------------------

    /**
     * @brief Returns the bits as an unsigned long long.
     *
     * @note    There is no to_string; the header says why.
     * @warning With exceptions off it aborts instead of throwing.
     *
     * @return the value; throws overflow_error when a bit at 64 or above is set
     *         ([bitset.members]).
     */
    RE_STD_CONSTEXPR_CPP14
    unsigned long long to_ullong() const
    {
        for (std::size_t i = 1; i < m_words; ++i)
        {
            if (m_w[i] != 0)
            {
                RE_STD_INTERNAL_BITSET_THROW(overflow_error,
                                        "re_std::bitset::to_ullong: value does not fit");
            }
        }

        return m_w[0];
    }

    /**
     * @brief Returns the bits as an unsigned long.
     *
     * @warning With exceptions off it aborts instead of throwing.
     *
     * @return the value; throws overflow_error when it does not fit.
     */
    RE_STD_CONSTEXPR_CPP14
    unsigned long to_ulong() const
    {
        const unsigned long long v = to_ullong();
        if (v > static_cast<unsigned long long>(
                     static_cast<unsigned long>(-1)))
        {
            RE_STD_INTERNAL_BITSET_THROW(overflow_error,
                                    "re_std::bitset::to_ulong: value does not fit");
        }

        return static_cast<unsigned long>(v);
    }

    // -----------------------------------------------------------------
    // bitwise
    // -----------------------------------------------------------------

    /**
     * @brief Combines each bit with _o's by AND.
     *
     * @param[in] _o  the other bitset.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset& operator&=(
        const bitset& _o
    )
    {
        for (std::size_t i = 0; i < m_words; ++i)
        {
            m_w[i] &= _o.m_w[i];
        }

        return *this;
    }

    /**
     * @brief Combines each bit with _o's by OR.
     *
     * @param[in] _o  the other bitset.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset& operator|=(
        const bitset& _o
    )
    {
        for (std::size_t i = 0; i < m_words; ++i)
        {
            m_w[i] |= _o.m_w[i];
        }

        return *this;
    }

    /**
     * @brief Combines each bit with _o's by XOR.
     *
     * @param[in] _o  the other bitset.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset& operator^=(
        const bitset& _o
    )
    {
        for (std::size_t i = 0; i < m_words; ++i)
        {
            m_w[i] ^= _o.m_w[i];
        }

        return *this;
    }

    /**
     * @brief Returns a copy with every bit inverted.
     *
     * @return the copy.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset operator~() const
    {
        bitset r(*this);
        r.flip();

        return r;
    }

    /**
     * @brief Shifts the bits toward higher positions by _s, filling with clear
     *        bits.
     *
     * @note    Bit by bit, not word by word: correctness first, as a bitset is
     *          seldom the hot path.
     *
     * @param[in] _s  the distance; N or more clears every bit.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset& operator<<=(
        std::size_t _s
    )
    {
        if (_s >= N)
        {
            return reset();
        }

        for (std::size_t i = N; i-- > 0; )
        {
            set(i,
                (i >= _s) ? test_unchecked_(i - _s) : false);
        }

        return *this;
    }

    /**
     * @brief Shifts the bits toward lower positions by _s, filling with clear
     *        bits.
     *
     * @param[in] _s  the distance; N or more clears every bit.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset& operator>>=(
        std::size_t _s
    )
    {
        if (_s >= N)
        {
            return reset();
        }

        for (std::size_t i = 0; i < N; ++i)
        {
            set(i,
                (i + _s < N) ? test_unchecked_(i + _s) : false);
        }

        return *this;
    }

    /**
     * @brief Returns a copy shifted toward higher positions by _s.
     *
     * @param[in] _s  the distance.
     * @return the copy.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset operator<<(
        std::size_t _s
    ) const
    {

        bitset r(*this); r <<= _s; return r;
    }

    /**
     * @brief Returns a copy shifted toward lower positions by _s.
     *
     * @param[in] _s  the distance.
     * @return the copy.
     */
    RE_STD_CONSTEXPR_CPP14
    bitset operator>>(
        std::size_t _s
    ) const
    {

        bitset r(*this); r >>= _s; return r;
    }

    // -----------------------------------------------------------------
    // comparison
    // -----------------------------------------------------------------

    /**
     * @brief Tests two bitsets for equality, word by word.
     *
     * @param[in] _o  the other bitset.
     * @return true when every bit matches.
     */
    RE_STD_CONSTEXPR_CPP14
    bool operator==(
        const bitset& _o
    ) const
    {
        for (std::size_t i = 0; i < m_words; ++i)
        {
            if (m_w[i] != _o.m_w[i])
            {
                return false;
            }
        }

        return true;
    }

    /**
     * @brief Tests two bitsets for inequality.
     *
     * @param[in] _o  the other bitset.
     * @return !(*this == _o).
     */
    RE_STD_CONSTEXPR_CPP14
    bool operator!=(
        const bitset& _o
    ) const
    {
        return !(*this == _o);
    }
};


//==============================================================================
// 2.  FREE BITWISE OPERATORS
//==============================================================================

/**
 * @brief Returns the bits of _a and _b combined by AND.
 *
 * @param[in] _a  the first bitset.
 * @param[in] _b  the second bitset.
 * @return the result.
 */
template<std::size_t N>
RE_STD_CONSTEXPR_CPP14
bitset<N>
operator&(
    const bitset<N>& _a,
    const bitset<N>& _b
)
{

    bitset<N> _r(_a); _r &= _b; return _r;
}

/**
 * @brief Returns the bits of _a and _b combined by OR.
 *
 * @param[in] _a  the first bitset.
 * @param[in] _b  the second bitset.
 * @return the result.
 */
template<std::size_t N>
RE_STD_CONSTEXPR_CPP14
bitset<N>
operator|(
    const bitset<N>& _a,
    const bitset<N>& _b
)
{

    bitset<N> _r(_a); _r |= _b; return _r;
}

/**
 * @brief Returns the bits of _a and _b combined by XOR.
 *
 * @param[in] _a  the first bitset.
 * @param[in] _b  the second bitset.
 * @return the result.
 */
template<std::size_t N>
RE_STD_CONSTEXPR_CPP14
bitset<N>
operator^(
    const bitset<N>& _a,
    const bitset<N>& _b
)
{

    bitset<N> _r(_a); _r ^= _b; return _r;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_BITSET_HPP
