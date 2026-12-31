/*******************************************************************************
* re_std [random]                                              philox_engine.hpp
*
* The engine philox_engine, philox4x32 and philox4x64:
*   J. K. Salmon and others' counter-based engine, C++26's: the numbers are a
* cipher of a counter, n of them for each value of it, so that any part of a
* sequence can be had at once and thousands of threads can each have their own.
*
*   discard TAKES THE SAME TIME FOR ANY COUNT: it adds to the counter.
*
*   THE ALGORITHM IS THE WORKING PAPER'S AFTER LWG 4134, which is the authors'
* own: the paper that brought the engine in, P2075R6, had another order. The
* 10,000th numbers are the ones the standard gives.
*
*   THE FLOOR IS C++11: the constants are a pack of template arguments.
*
* HOW TO USE
* ----------
*   Include this header for re_std::philox4x32, part of re_std's <random>.
*
*     re_std::philox4x32 engine(42u);
*
*     engine.set_counter({ 0u, 0u, 0u, thread });    // a stream of its own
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
* path:      /include/re_std/cpp/random/philox_engine.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE CONSTANTS
    -------------
2.  PHILOX_ENGINE
    -------------
3.  THE STANDARD'S TWO
    ------------------
*/

#ifndef RE_STD_RANDOM_PHILOX_ENGINE_HPP
#define RE_STD_RANDOM_PHILOX_ENGINE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../array/array.hpp"                    // array
#include "../cstdint/cstdint.hpp"                // uint_fast32_t, uint_fast64_t
#include "../type_traits/enable_if.hpp"          // enable_if
#include "../utility/integer_sequence.hpp"       // index_sequence
#include "../utility/make_integer_sequence.hpp"  // make_index_sequence
#include "./random_internal.hpp"                 // random_word, random_object
// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  THE CONSTANTS
//==============================================================================

namespace internal
{

    /**
     * @brief Picks one of a pack of constants.
     *
     * @param[in] _index  which.
     * @param[in] _first  the first of them.
     * @return it.
     */
    template<typename Value>
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    Value
    philox_pick(
        std::size_t _index,
        Value       _first
    ) RE_STD_NOEXCEPT
    {
        return (_index == 0u) ? _first : static_cast<Value>(0u);
    }

    /**
     * @brief Picks one of a pack of constants.
     *
     * @param[in] _index  which.
     * @param[in] _first  the first of them.
     * @param[in] _rest   the others.
     * @return it.
     */
    template<typename    Value,
             typename... Values>
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    Value
    philox_pick(
        std::size_t _index,
        Value       _first,
        Values...   _rest
    ) RE_STD_NOEXCEPT
    {
        return (_index == 0u) ? _first : philox_pick(_index - 1u, _rest...);
    }

    // philox_constants
    //   struct: every other constant of a pack: the multipliers from Start 0,
    // the round constants from 1.
    template<typename    Value,
             std::size_t Start,
             Value...    Constants>
    struct philox_constants
    {
        /**
         * @brief Makes the array of them.
         *
         * @return the array.
         */
        template<std::size_t... Indices>
        static RE_STD_CONSTEXPR
        array<Value, sizeof...(Indices)>
        make(
            index_sequence<Indices...>
        ) RE_STD_NOEXCEPT
        {
            return array<Value, sizeof...(Indices)>
                { { philox_pick((2u * Indices) + Start, Constants...)... } };
        }
    };

}  // internal


//==============================================================================
// 2.  PHILOX_ENGINE
//==============================================================================

// philox_engine
//   class: a counter of WordCount words of WordSize bits and a key of half as
// many, enciphered in RoundCount rounds.
template<typename    UIntType,
         std::size_t WordSize,
         std::size_t WordCount,
         std::size_t RoundCount,
         UIntType... Constants>
class philox_engine
    : public internal::random_object<
          philox_engine<UIntType, WordSize, WordCount, RoundCount,
                        Constants...> >
{
    RE_STD_STATIC_ASSERT(internal::random_integer<UIntType>::is_unsigned,
                         "the type is an unsigned integer");
    RE_STD_STATIC_ASSERT( ( (WordCount == 2u) ||
                            (WordCount == 4u) ),
                          "the counter has two words or four" );
    RE_STD_STATIC_ASSERT( ( (sizeof...(Constants) == WordCount)  &&
                            (RoundCount > 0u)                    &&
                            (WordSize > 0u) ),
                          "there is a round, and a constant a word" );

    friend struct internal::random_access;

    // half
    //   constant: the words of the key.
    static constexpr std::size_t half = WordCount / 2u;

public:
    // result_type
    //   type: what a draw gives.
    typedef UIntType result_type;

    // word_size, word_count, round_count
    //   constants: w, n and r.
    static constexpr std::size_t word_size   = WordSize;
    static constexpr std::size_t word_count  = WordCount;
    static constexpr std::size_t round_count = RoundCount;

    // multipliers
    //   constant: what the words are multiplied by.
    static constexpr array<UIntType, WordCount / 2u> multipliers =
        internal::philox_constants<UIntType, 0u, Constants...>::make(
            make_index_sequence<WordCount / 2u>());

    // round_consts
    //   constant: what the key grows by, round after round.
    static constexpr array<UIntType, WordCount / 2u> round_consts =
        internal::philox_constants<UIntType, 1u, Constants...>::make(
            make_index_sequence<WordCount / 2u>());

    // default_seed
    //   constant: the seed of an engine made without one.
    static constexpr uint_least32_t default_seed = 20111115u;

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
    philox_engine()
        : m_counter(),
          m_key(),
          m_output(),
          m_index(0u)
    {
        seed(static_cast<result_type>(default_seed));
    }

    /**
     * @brief Makes an engine from a number.
     *
     * @param[in] _seed  the number.
     */
    explicit RE_STD_CONSTEXPR_CPP14
    philox_engine(
        result_type _seed
    )
        : m_counter(),
          m_key(),
          m_output(),
          m_index(0u)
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
    philox_engine(
        Sequence& _sequence,
        typename enable_if<
            internal::random_seeds<Sequence,
                                   philox_engine,
                                   result_type>::value,
            int>::type* = 0
    )
        : m_counter(),
          m_key(),
          m_output(),
          m_index(0u)
    {
        seed(_sequence);
    }

    /**
     * @brief Starts the engine again from a number: the key's first word, the
     *        counter 0.
     *
     * @param[in] _seed  the number.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    seed(
        result_type _seed = static_cast<result_type>(default_seed)
    )
    {
        for (std::size_t i = 0u; i < half; ++i)
        {
            m_key[i] = 0u;
        }

        m_key[0] = static_cast<result_type>(_seed & (max)());
        start();

        return;
    }

    /**
     * @brief Starts the engine again from a seed sequence, which gives the key.
     *
     * @param[in,out] _sequence  the sequence.
     */
    template<typename Sequence>
    RE_STD_CONSTEXPR_CPP14
    typename enable_if<
        internal::random_seeds<Sequence,
                               philox_engine,
                               result_type>::value>::type
    seed(
        Sequence& _sequence
    )
    {
        // words_each
        //   constant: the 32-bit words one of the key's takes.
        enum { words_each = static_cast<int>((WordSize + 31u) / 32u) };

        uint_least32_t words[half * words_each] = { 0u };

        _sequence.generate(words, words + (half * words_each));

        for (std::size_t i = 0u; i < half; ++i)
        {
            m_key[i] = static_cast<result_type>(
                internal::random_join(words + (i * words_each), words_each) &
                (max)());
        }

        start();
    }

    /**
     * @brief Sets the counter, and so the place in the sequence.
     *
     * @param[in] _counter  its words, the most significant first.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    set_counter(
        const array<result_type, WordCount>& _counter
    )
    {
        for (std::size_t i = 0u; i < WordCount; ++i)
        {
            m_counter[i] = static_cast<result_type>(
                _counter[(WordCount - 1u) - i] & (max)());
        }

        m_index = WordCount - 1u;

        return;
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
        ++m_index;

        if (m_index == WordCount)
        {
            encipher();
            advance(1u);
            m_index = 0u;
        }

        return m_output[m_index];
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
        const internal::random_word left = (WordCount - 1u) - m_index;

        // within the numbers already made
        if (_count <= left)
        {
            m_index += static_cast<std::size_t>(_count);

            return;
        }

        // the counters passed over, and the one the last number is of
        _count -= left + 1u;
        advance(_count / WordCount);
        encipher();
        advance(1u);
        m_index = static_cast<std::size_t>(_count % WordCount);

        return;
    }

private:
    // the counter and the key, the least significant word first; the numbers of
    // the counter before; and which of them was given last
    result_type m_counter[WordCount];
    result_type m_key[WordCount / 2u];
    result_type m_output[WordCount];
    std::size_t m_index;

    /**
     * @brief Sets the counter to 0, with no numbers made of it.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    start()
    {
        for (std::size_t i = 0u; i < WordCount; ++i)
        {
            m_counter[i] = 0u;
            m_output[i]  = 0u;
        }

        m_index = WordCount - 1u;

        return;
    }

    /**
     * @brief Adds to the counter.
     *
     * @param[in] _steps  how much.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    advance(
        internal::random_word _steps
    )
    {
        internal::random_word carry = _steps;

        for (std::size_t i = 0u; ( (i < WordCount) &&
                                   (carry != 0u) ); ++i)
        {
            // the word's own bits of what is carried, and the rest of it
            const internal::random_word own  = carry & (max)();
            const internal::random_word room = (max)() - m_counter[i];
            const bool                  over = (own > room);

            carry = ((WordSize >= static_cast<std::size_t>(
                          internal::random_word_bits))
                         ? static_cast<internal::random_word>(0u)
                         : (carry >> (WordSize %
                                      static_cast<std::size_t>(
                                          internal::random_word_bits)))) +
                    (over ? 1u : 0u);
            m_counter[i] = static_cast<result_type>(
                (m_counter[i] + own) & (max)());
        }

        return;
    }

    /**
     * @brief Multiplies two words of WordSize bits.
     *
     * @param[in] _a  a factor.
     * @param[in] _b  the other.
     * @return the product, its two halves.
     */
    static RE_STD_CONSTEXPR_CPP14
    internal::random_double_word
    multiplied(
        internal::random_word _a,
        internal::random_word _b
    ) RE_STD_NOEXCEPT
    {
        const std::size_t word = static_cast<std::size_t>(
            internal::random_word_bits);
        internal::random_double_word product = { 0u, 0u };

        // the whole product in one word
        if ((2u * WordSize) <= word)
        {
            const internal::random_word whole = _a * _b;

            product.high = whole >> (WordSize % word);
            product.low  = whole & (max)();

            return product;
        }

        product = internal::random_multiply(_a, _b);

        if (WordSize < word)
        {
            product.high = (product.high << ((word - WordSize) % word)) |
                           (product.low >> (WordSize % word));
            product.low &= (max)();
        }

        return product;
    }

    /**
     * @brief Makes the numbers of the counter.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    encipher()
    {
        result_type key[WordCount / 2u] = { 0u };

        for (std::size_t i = 0u; i < half; ++i)
        {
            key[i] = m_key[i];
        }

        for (std::size_t i = 0u; i < WordCount; ++i)
        {
            m_output[i] = m_counter[i];
        }

        for (std::size_t round = 0u; round < RoundCount; ++round)
        {
            // of four words, the first and the third change places
            if (WordCount == 4u)
            {
                const result_type first = m_output[0];

                m_output[0]             = m_output[WordCount - 2u];
                m_output[WordCount - 2u] = first;
            }

            for (std::size_t k = 0u; k < half; ++k)
            {
                const internal::random_double_word product =
                    multiplied(m_output[2u * k], constant((2u * k)));
                const internal::random_word mixed =
                    product.high ^ key[k] ^ m_output[(2u * k) + 1u];

                m_output[2u * k]        = static_cast<result_type>(mixed);
                m_output[(2u * k) + 1u] =
                    static_cast<result_type>(product.low);
                key[k] = static_cast<result_type>(
                    (static_cast<internal::random_word>(key[k]) +
                     constant((2u * k) + 1u)) & (max)());
            }
        }

        return;
    }

    /**
     * @brief Picks one of the constants, in the order they were given.
     *
     * @param[in] _index  which.
     * @return it.
     */
    static RE_STD_CONSTEXPR
    result_type
    constant(
        std::size_t _index
    ) RE_STD_NOEXCEPT
    {
        return internal::philox_pick(_index, Constants...);
    }

    /**
     * @brief Compares two states. The numbers made follow from the rest.
     *
     * @param[in] _other  the other engine.
     * @return true if they are the same.
     */
    RE_STD_CONSTEXPR_CPP14
    bool
    same(
        const philox_engine& _other
    ) const
    {
        for (std::size_t i = 0u; i < half; ++i)
        {
            if (m_key[i] != _other.m_key[i])
            {
                return false;
            }
        }

        for (std::size_t i = 0u; i < WordCount; ++i)
        {
            if (m_counter[i] != _other.m_counter[i])
            {
                return false;
            }
        }

        return (m_index == _other.m_index);
    }

    /**
     * @brief Writes the state: the key, the counter and the index.
     *
     * @param[in,out] _writer  where to.
     */
    template<typename Writer>
    void
    write(
        Writer& _writer
    ) const
    {
        for (std::size_t i = 0u; i < half; ++i)
        {
            _writer.put(m_key[i]);
        }

        for (std::size_t i = 0u; i < WordCount; ++i)
        {
            _writer.put(m_counter[i]);
        }

        _writer.put(m_index);

        return;
    }

    /**
     * @brief Reads the state, and makes the numbers it is in the middle of.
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
        for (std::size_t i = 0u; i < half; ++i)
        {
            if (!_reader.get(m_key[i]))
            {
                return false;
            }
        }

        for (std::size_t i = 0u; i < WordCount; ++i)
        {
            if (!_reader.get(m_counter[i]))
            {
                return false;
            }
        }

        if (!_reader.get(m_index))
        {
            return false;
        }

        if (m_index >= WordCount)
        {
            _reader.refuse();

            return false;
        }

        // they are of the counter before: back by one, all its bits, and on
        for (std::size_t i = 0u; i < WordCount; ++i)
        {
            const bool borrow = (m_counter[i] == 0u);

            m_counter[i] = static_cast<result_type>(
                (m_counter[i] - 1u) & (max)());

            if (!borrow)
            {
                break;
            }
        }

        encipher();
        advance(1u);

        return true;
    }
};

#if !RE_STD_LANG_IS_CPP17_OR_HIGHER

// RE_STD_INTERNAL_PHILOX_CONSTANT
//   macro: the definition of one of philox_engine's constants, which a use by
// reference needs before C++17, and which is redundant from it.
#define RE_STD_INTERNAL_PHILOX_CONSTANT(type, name)                            \
    template<typename UIntType, std::size_t WordSize, std::size_t WordCount,   \
             std::size_t RoundCount, UIntType... Constants>                    \
    constexpr type philox_engine<UIntType, WordSize, WordCount, RoundCount,    \
                                 Constants...>::name;

RE_STD_INTERNAL_PHILOX_CONSTANT(std::size_t, half)
RE_STD_INTERNAL_PHILOX_CONSTANT(std::size_t, word_size)
RE_STD_INTERNAL_PHILOX_CONSTANT(std::size_t, word_count)
RE_STD_INTERNAL_PHILOX_CONSTANT(std::size_t, round_count)
RE_STD_INTERNAL_PHILOX_CONSTANT(uint_least32_t, default_seed)

#undef RE_STD_INTERNAL_PHILOX_CONSTANT

// philox_engine's multipliers
//   member: their definition, for the same reason.
template<typename UIntType, std::size_t WordSize, std::size_t WordCount,
         std::size_t RoundCount, UIntType... Constants>
constexpr array<UIntType, WordCount / 2u>
    philox_engine<UIntType, WordSize, WordCount, RoundCount,
                  Constants...>::multipliers;

// philox_engine's round_consts
//   member: their definition, for the same reason.
template<typename UIntType, std::size_t WordSize, std::size_t WordCount,
         std::size_t RoundCount, UIntType... Constants>
constexpr array<UIntType, WordCount / 2u>
    philox_engine<UIntType, WordSize, WordCount, RoundCount,
                  Constants...>::round_consts;

#endif  // !RE_STD_LANG_IS_CPP17_OR_HIGHER


//==============================================================================
// 3.  THE STANDARD'S TWO
//==============================================================================

// philox4x32
//   type: four words of 32 bits, ten rounds.
typedef philox_engine<uint_fast32_t, 32u, 4u, 10u,
                      0xCD9E8D57u, 0x9E3779B9u,
                      0xD2511F53u, 0xBB67AE85u>
    philox4x32;

#ifdef UINT_FAST64_MAX

    // philox4x64
    //   type: four words of 64 bits, ten rounds.
    typedef philox_engine<uint_fast64_t, 64u, 4u, 10u,
                          UINT64_C(0xCA5A826395121157),
                          UINT64_C(0x9E3779B97F4A7C15),
                          UINT64_C(0xD2E7470EE14C6C93),
                          UINT64_C(0xBB67AE8584CAA73B)>
        philox4x64;

#endif  // UINT_FAST64_MAX

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANDOM_PHILOX_ENGINE_HPP
