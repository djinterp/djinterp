/*******************************************************************************
* re_std [random]                                 subtract_with_carry_engine.hpp
*
* The engine subtract_with_carry_engine, ranlux24_base and ranlux48_base:
*   G. Marsaglia and A. Zaman's lagged Fibonacci: a ring of r words, each new
* one the difference of two before it, with the borrow of the last taken along.
* Its numbers alone are not random enough; what the standard has it for is
* ranlux24 and ranlux48, in discard_block_engine.hpp, which throw most of them
* away.
*
*   A SEED IS SPREAD BY AN ENGINE OF 32 BITS WHATEVER THE TYPE, as LWG 3809 and
* 4014 have it, so a type of 16 bits works, and the numbers of the usual ones
* are those of every library.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranlux24_base, part of re_std's <random>.
*
*     re_std::ranlux24_base engine;
*
*     engine();    // a number from 0 to 16777215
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
* path:      /include/re_std/cpp/random/subtract_with_carry_engine.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUBTRACT_WITH_CARRY_ENGINE
    --------------------------
2.  THE STANDARD'S TWO
    ------------------
*/

#ifndef RE_STD_RANDOM_SUBTRACT_WITH_CARRY_ENGINE_HPP
#define RE_STD_RANDOM_SUBTRACT_WITH_CARRY_ENGINE_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "../cstdint/cstdint.hpp"            // uint_fast32_t, uint_fast64_t
#include "../type_traits/enable_if.hpp"      // enable_if
#include "./linear_congruential_engine.hpp"  // linear_congruential_engine
#include "./random_internal.hpp"             // random_word, random_object
// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  SUBTRACT_WITH_CARRY_ENGINE
//==============================================================================

// subtract_with_carry_engine
//   class: LongLag words of WordSize bits, a new one the word ShortLag back
// less the one LongLag back and the borrow.
template<typename UIntType,
         std::size_t WordSize,
         std::size_t ShortLag,
         std::size_t LongLag>
class subtract_with_carry_engine
    : public internal::random_object<
          subtract_with_carry_engine<UIntType, WordSize, ShortLag, LongLag> >
{
    RE_STD_STATIC_ASSERT(internal::random_integer<UIntType>::is_unsigned,
                         "the type is an unsigned integer");
    RE_STD_STATIC_ASSERT( ( (0u < ShortLag)       &&
                            (ShortLag < LongLag)  &&
                            (0u < WordSize) ),
                          "the lags are in order and the word has bits" );

    friend struct internal::random_access;

public:
    // result_type
    //   type: what a draw gives.
    typedef UIntType result_type;

    // word_size, short_lag, long_lag
    //   constants: w, s and r.
    static const std::size_t word_size = WordSize;
    static const std::size_t short_lag = ShortLag;
    static const std::size_t long_lag  = LongLag;

    // default_seed
    //   constant: the seed of an engine made without one, or from 0.
    static const uint_least32_t default_seed = 19780503u;

    /**
     * @brief Finds the least number the engine gives.
     *
     * @return 0.
     */
    static RE_STD_CONSTEXPR
    result_type
    (min)() RE_STD_NOEXCEPT
    {
        return 0u;
    }

    /**
     * @brief Finds the largest number the engine gives.
     *
     * @return 2^word_size - 1.
     */
    static RE_STD_CONSTEXPR
    result_type
    (max)() RE_STD_NOEXCEPT
    {
        return static_cast<result_type>(internal::random_mask(WordSize));
    }

    /**
     * @brief Makes an engine from the default seed.
     */
    RE_STD_CONSTEXPR_CPP14
    subtract_with_carry_engine()
        : m_state(),
          m_oldest(0u),
          m_borrow(0u)
    {
        seed(static_cast<result_type>(0u));
    }

    /**
     * @brief Makes an engine from a number.
     *
     * @param[in] _seed  the number; 0 for the default seed.
     */
    explicit RE_STD_CONSTEXPR_CPP14
    subtract_with_carry_engine(
        result_type _seed
    )
        : m_state(),
          m_oldest(0u),
          m_borrow(0u)
    {
        seed(_seed);
    }

    /**
     * @brief Makes an engine from a seed sequence.
     *
     * @param[in,out] _sequence  the sequence.
     */
    template<typename Sequence>
    explicit RE_STD_CONSTEXPR_CPP14
    subtract_with_carry_engine(
        Sequence& _sequence,
        typename enable_if<
            internal::random_seeds<Sequence,
                                   subtract_with_carry_engine,
                                   result_type>::value,
            int>::type* = 0
    )
        : m_state(),
          m_oldest(0u),
          m_borrow(0u)
    {
        seed(_sequence);
    }

    /**
     * @brief Starts the engine again from a number.
     *
     * @param[in] _seed  the number; 0 for the default seed.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    seed(
        result_type _seed = 0u
    )
    {
        // spreader
        //   type: the engine the words are drawn from.
        typedef linear_congruential_engine<uint_least32_t, 40014u, 0u,
                                           2147483563u> spreader;

        spreader  source((_seed == 0u)
            ? default_seed
            : static_cast<uint_least32_t>(
                  static_cast<internal::random_word>(_seed) % 2147483563u));
        const int count    = static_cast<int>((WordSize + 31u) / 32u);
        uint_least32_t words[(WordSize + 31u) / 32u] = { 0u };

        for (std::size_t i = 0u; i < LongLag; ++i)
        {
            for (int j = 0; j < count; ++j)
            {
                words[j] = source();
            }

            m_state[i] = static_cast<result_type>(
                internal::random_join(words, count) & (max)());
        }

        start();

        return;
    }

    /**
     * @brief Starts the engine again from a seed sequence.
     *
     * @param[in,out] _sequence  the sequence.
     */
    template<typename Sequence>
    RE_STD_CONSTEXPR_CPP14
    typename enable_if<
        internal::random_seeds<Sequence,
                               subtract_with_carry_engine,
                               result_type>::value>::type
    seed(
        Sequence& _sequence
    )
    {
        // words_each
        //   constant: the 32-bit words one of the state's takes.
        enum { words_each = static_cast<int>((WordSize + 31u) / 32u) };

        uint_least32_t words[LongLag * words_each] = { 0u };

        _sequence.generate(words, words + (LongLag * words_each));

        for (std::size_t i = 0u; i < LongLag; ++i)
        {
            m_state[i] = static_cast<result_type>(
                internal::random_join(words + (i * words_each), words_each) &
                (max)());
        }

        start();
    }

    /**
     * @brief Draws a number.
     *
     * @return the next one.
     */
    RE_STD_CONSTEXPR_CPP14
    result_type
    operator()()
    {
        const std::size_t recent =
            (m_oldest + (LongLag - ShortLag)) % LongLag;
        const internal::random_word from = m_state[recent];
        const internal::random_word less = m_state[m_oldest];
        const internal::random_word made =
            ((from - less) - m_borrow) & (max)();

        // the borrow goes on where the difference is below 0
        m_borrow = ( (from < less) ||
                     ( (from == less) &&
                       (m_borrow != 0u) ) ) ? 1u : 0u;

        m_state[m_oldest] = static_cast<result_type>(made);
        m_oldest          = ((m_oldest + 1u) == LongLag) ? 0u : (m_oldest + 1u);

        return static_cast<result_type>(made);
    }

    /**
     * @brief Throws numbers away.
     *
     * @param[in] _count  how many.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    discard(
        internal::random_word _count
    )
    {
        for (; _count != 0u; --_count)
        {
            (*this)();
        }

        return;
    }

private:
    // the last LongLag words, in a ring whose oldest is at m_oldest, and the
    // borrow, 0 or 1
    result_type  m_state[LongLag];
    std::size_t  m_oldest;
    unsigned int m_borrow;

    /**
     * @brief Sets what a new state has beside its words.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    start()
    {
        m_oldest = 0u;
        m_borrow = (m_state[LongLag - 1u] == 0u) ? 1u : 0u;

        return;
    }

    /**
     * @brief Compares two states, wherever their rings begin.
     *
     * @param[in] _other  the other engine.
     * @return true if they are the same.
     */
    RE_STD_CONSTEXPR_CPP14
    bool
    same(
        const subtract_with_carry_engine& _other
    ) const
    {
        for (std::size_t i = 0u; i < LongLag; ++i)
        {
            if (m_state[(m_oldest + i) % LongLag] !=
                _other.m_state[(_other.m_oldest + i) % LongLag])
            {
                return false;
            }
        }

        return (m_borrow == _other.m_borrow);
    }

    /**
     * @brief Writes the state: the words, the oldest first, and the borrow.
     *
     * @param[in,out] _writer  where to.
     */
    template<typename Writer>
    void
    write(
        Writer& _writer
    ) const
    {
        for (std::size_t i = 0u; i < LongLag; ++i)
        {
            _writer.put(m_state[(m_oldest + i) % LongLag]);
        }

        _writer.put(m_borrow);

        return;
    }

    /**
     * @brief Reads the state.
     *
     * @param[in,out] _reader  where from.
     * @return true if it was there.
     */
    template<typename Reader>
    bool
    read(
        Reader& _reader
    )
    {
        m_oldest = 0u;

        for (std::size_t i = 0u; i < LongLag; ++i)
        {
            if (!_reader.get(m_state[i]))
            {
                return false;
            }
        }

        return _reader.get(m_borrow);
    }
};

// RE_STD_INTERNAL_CARRY_CONSTANT
//   macro: the definition of one of subtract_with_carry_engine's constants,
// which a use by reference needs before C++17.
#define RE_STD_INTERNAL_CARRY_CONSTANT(type, name)                             \
    template<typename UIntType, std::size_t WordSize, std::size_t ShortLag,    \
             std::size_t LongLag>                                              \
    const type subtract_with_carry_engine<UIntType, WordSize, ShortLag,        \
                                          LongLag>::name;

RE_STD_INTERNAL_CARRY_CONSTANT(std::size_t, word_size)
RE_STD_INTERNAL_CARRY_CONSTANT(std::size_t, short_lag)
RE_STD_INTERNAL_CARRY_CONSTANT(std::size_t, long_lag)
RE_STD_INTERNAL_CARRY_CONSTANT(uint_least32_t, default_seed)

#undef RE_STD_INTERNAL_CARRY_CONSTANT


//==============================================================================
// 2.  THE STANDARD'S TWO
//==============================================================================

// ranlux24_base
//   type: what ranlux24 takes its numbers from.
typedef subtract_with_carry_engine<uint_fast32_t, 24u, 10u, 24u> ranlux24_base;

#ifdef UINT_FAST64_MAX

    // ranlux48_base
    //   type: what ranlux48 takes its numbers from. ISO strict C++98 has no
    // 64-bit integer where long has 32 bits, and there it is absent.
    typedef subtract_with_carry_engine<uint_fast64_t, 48u, 5u, 12u>
        ranlux48_base;

#endif  // UINT_FAST64_MAX

}  // re_std


#endif  // RE_STD_RANDOM_SUBTRACT_WITH_CARRY_ENGINE_HPP
