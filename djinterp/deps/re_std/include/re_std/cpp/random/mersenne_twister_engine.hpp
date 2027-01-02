/*******************************************************************************
* re_std [random]                                    mersenne_twister_engine.hpp
*
* The engine mersenne_twister_engine, mt19937 and mt19937_64:
*   M. Matsumoto and T. Nishimura's Mersenne twister: a ring of n words, each
* new one made of three before it, and the bits of what it gives stirred.
* mt19937's numbers repeat after 2^19937 - 1.
*
*   ONE WORD IS MADE PER DRAW, not n at a time, so that no draw is slower than
* another, and what << writes is the state the standard describes: the last n
* words, the oldest first. libstdc++ writes its array as it lies and a position
* after it, so its text is another's.
*
*   mt19937_64 NEEDS A 64-BIT INTEGER: ISO strict C++98 has none where long has
* 32 bits, and there it is absent.
*
* HOW TO USE
* ----------
*   Include this header for re_std::mt19937, part of re_std's <random>.
*
*     re_std::mt19937 engine(42u);
*
*     engine();    // 1608637542, with every compiler and library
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
* path:      /include/re_std/cpp/random/mersenne_twister_engine.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MERSENNE_TWISTER_ENGINE
    -----------------------
2.  THE STANDARD'S TWO
    ------------------
*/

#ifndef RE_STD_RANDOM_MERSENNE_TWISTER_ENGINE_HPP
#define RE_STD_RANDOM_MERSENNE_TWISTER_ENGINE_HPP 1

// re_std
#include "../../config.hpp"              // RE_STD_* configuration
#include "../cstdint/cstdint.hpp"        // uint_fast32_t, uint_fast64_t
#include "../type_traits/enable_if.hpp"  // enable_if
#include "./random_internal.hpp"         // random_word, random_object
// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  MERSENNE_TWISTER_ENGINE
//==============================================================================

// mersenne_twister_engine
//   class: StateSize words of WordSize bits, a new one made of the oldest's top
// WordSize - MaskBits bits, the next's other bits and the one ShiftSize on.
template<typename UIntType,
         std::size_t WordSize,
         std::size_t StateSize,
         std::size_t ShiftSize,
         std::size_t MaskBits,
         UIntType    XorMask,
         std::size_t TemperingU,
         UIntType    TemperingD,
         std::size_t TemperingS,
         UIntType    TemperingB,
         std::size_t TemperingT,
         UIntType    TemperingC,
         std::size_t TemperingL,
         UIntType    Multiplier>
class mersenne_twister_engine
    : public internal::random_object<
          mersenne_twister_engine<UIntType, WordSize, StateSize, ShiftSize,
                                  MaskBits, XorMask, TemperingU, TemperingD,
                                  TemperingS, TemperingB, TemperingT,
                                  TemperingC, TemperingL, Multiplier> >
{
    RE_STD_STATIC_ASSERT(internal::random_integer<UIntType>::is_unsigned,
                         "the type is an unsigned integer");
    RE_STD_STATIC_ASSERT( ( (0u < ShiftSize)          &&
                            (ShiftSize <= StateSize)  &&
                            (2u < WordSize)           &&
                            (MaskBits <= WordSize)    &&
                            (TemperingU <= WordSize)  &&
                            (TemperingS <= WordSize)  &&
                            (TemperingT <= WordSize)  &&
                            (TemperingL <= WordSize) ),
                          "the sizes and shifts fit the word" );

    friend struct internal::random_access;

public:
    // result_type
    //   type: what a draw gives.
    typedef UIntType result_type;

    // word_size, state_size, shift_size, mask_bits
    //   constants: w, n, m and r.
    static const std::size_t word_size  = WordSize;
    static const std::size_t state_size = StateSize;
    static const std::size_t shift_size = ShiftSize;
    static const std::size_t mask_bits  = MaskBits;

    // xor_mask
    //   constant: a.
    static const result_type xor_mask = XorMask;

    // tempering_u, tempering_d, tempering_s, tempering_b, tempering_t,
    // tempering_c, tempering_l
    //   constants: the shifts and masks that stir what is given.
    static const std::size_t tempering_u = TemperingU;
    static const result_type tempering_d = TemperingD;
    static const std::size_t tempering_s = TemperingS;
    static const result_type tempering_b = TemperingB;
    static const std::size_t tempering_t = TemperingT;
    static const result_type tempering_c = TemperingC;
    static const std::size_t tempering_l = TemperingL;

    // initialization_multiplier
    //   constant: f, which spreads a seed over the words.
    static const result_type initialization_multiplier = Multiplier;

    // default_seed
    //   constant: the seed of an engine made without one.
    static const result_type default_seed = 5489u;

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
    mersenne_twister_engine()
        : m_state(),
          m_oldest(0u)
    {
        seed(static_cast<result_type>(default_seed));
    }

    /**
     * @brief Makes an engine from a number.
     *
     * @param[in] _seed  the number.
     */
    explicit RE_STD_CONSTEXPR_CPP14
    mersenne_twister_engine(
        result_type _seed
    )
        : m_state(),
          m_oldest(0u)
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
    mersenne_twister_engine(
        Sequence& _sequence,
        typename enable_if<
            internal::random_seeds<Sequence,
                                   mersenne_twister_engine,
                                   result_type>::value,
            int>::type* = 0
    )
        : m_state(),
          m_oldest(0u)
    {
        seed(_sequence);
    }

    /**
     * @brief Starts the engine again from a number.
     *
     * @param[in] _seed  the number.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    seed(
        result_type _seed = default_seed
    )
    {
        const internal::random_word mask  = internal::random_mask(WordSize);
        internal::random_word       value = _seed & mask;

        m_state[0] = static_cast<result_type>(value);
        m_oldest   = 0u;

        for (std::size_t i = 1u; i < StateSize; ++i)
        {
            value = ((Multiplier * (value ^ (value >> (WordSize - 2u)))) + i) &
                    mask;
            m_state[i] = static_cast<result_type>(value);
        }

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
                               mersenne_twister_engine,
                               result_type>::value>::type
    seed(
        Sequence& _sequence
    )
    {
        // words_each
        //   constant: the 32-bit words one of the state's takes.
        enum { words_each = static_cast<int>((WordSize + 31u) / 32u) };

        uint_least32_t words[StateSize * words_each] = { 0u };
        bool           zero                          = true;

        _sequence.generate(words, words + (StateSize * words_each));
        m_oldest = 0u;

        for (std::size_t i = 0u; i < StateSize; ++i)
        {
            m_state[i] = static_cast<result_type>(
                internal::random_join(words + (i * words_each), words_each) &
                internal::random_mask(WordSize));
            // of the oldest word only the top bits are part of the state
            zero = ( (zero) &&
                     ((m_state[i] & ((i == 0u) ? upper() : (max)())) == 0u) );
        }

        // a state of zeros would stay one
        if (zero)
        {
            m_state[0] = static_cast<result_type>(
                static_cast<internal::random_word>(1u) << (WordSize - 1u));
        }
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
        const std::size_t next  = after(m_oldest, 1u);
        const result_type mixed = static_cast<result_type>(
            (m_state[m_oldest] & upper()) | (m_state[next] & lower()));
        const result_type made  = static_cast<result_type>(
            m_state[after(m_oldest, ShiftSize)] ^ (mixed >> 1) ^
            (((mixed & 1u) != 0u) ? XorMask : static_cast<result_type>(0u)));
        internal::random_word value = made;

        m_state[m_oldest] = made;
        m_oldest          = next;

        // a shift by the whole word gives nothing, and is not made
        value ^= shifted_down(value, TemperingU) & TemperingD;
        value ^= shifted_up(value, TemperingS) & TemperingB;
        value ^= shifted_up(value, TemperingT) & TemperingC;
        value ^= shifted_down(value, TemperingL);

        return static_cast<result_type>(value & (max)());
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
    // the last StateSize words, in a ring whose oldest is at m_oldest
    result_type m_state[StateSize];
    std::size_t m_oldest;

    /**
     * @brief Goes on round the ring.
     *
     * @param[in] _index  a place.
     * @param[in] _steps  how many places on; no more than the ring has.
     * @return the place there.
     */
    static RE_STD_CONSTEXPR
    std::size_t
    after(
        std::size_t _index,
        std::size_t _steps
    ) RE_STD_NOEXCEPT
    {
        return (_index + _steps) -
               (((_index + _steps) >= StateSize) ? StateSize : 0u);
    }

    /**
     * @brief Makes the mask of the bits taken from the oldest word.
     *
     * @return its top WordSize - MaskBits bits.
     */
    static RE_STD_CONSTEXPR
    result_type
    upper() RE_STD_NOEXCEPT
    {
        return static_cast<result_type>(internal::random_mask(WordSize) ^
                                        internal::random_mask(MaskBits));
    }

    /**
     * @brief Makes the mask of the bits taken from the word after it.
     *
     * @return the low MaskBits bits.
     */
    static RE_STD_CONSTEXPR
    result_type
    lower() RE_STD_NOEXCEPT
    {
        return static_cast<result_type>(internal::random_mask(MaskBits));
    }

    /**
     * @brief Shifts a word down.
     *
     * @param[in] _value  the word.
     * @param[in] _bits   how far.
     * @return the word shifted; 0 where nothing is left of it.
     */
    static RE_STD_CONSTEXPR
    internal::random_word
    shifted_down(
        internal::random_word _value,
        std::size_t           _bits
    ) RE_STD_NOEXCEPT
    {
        return (_bits >= WordSize) ? static_cast<internal::random_word>(0u)
                                   : (_value >> (_bits % WordSize));
    }

    /**
     * @brief Shifts a word up.
     *
     * @param[in] _value  the word.
     * @param[in] _bits   how far.
     * @return the word shifted; 0 where nothing is left of it.
     */
    static RE_STD_CONSTEXPR
    internal::random_word
    shifted_up(
        internal::random_word _value,
        std::size_t           _bits
    ) RE_STD_NOEXCEPT
    {
        return (_bits >= WordSize) ? static_cast<internal::random_word>(0u)
                                   : (_value << (_bits % WordSize));
    }

    /**
     * @brief Compares two states, wherever their rings begin.
     *
     * @param[in] _other  the other engine.
     * @return true if the two will give the same numbers.
     */
    RE_STD_CONSTEXPR_CPP14
    bool
    same(
        const mersenne_twister_engine& _other
    ) const
    {
        // of the oldest word only the top bits are part of the state
        if (((m_state[m_oldest] ^ _other.m_state[_other.m_oldest]) & upper()) !=
            0u)
        {
            return false;
        }

        for (std::size_t i = 1u; i < StateSize; ++i)
        {
            if (m_state[after(m_oldest, i)] !=
                _other.m_state[after(_other.m_oldest, i)])
            {
                return false;
            }
        }

        return true;
    }

    /**
     * @brief Writes the state: the words, the oldest first.
     *
     * @param[in,out] _writer  where to.
     */
    template<typename Writer>
    void
    write(
        Writer& _writer
    ) const
    {
        for (std::size_t i = 0u; i < StateSize; ++i)
        {
            _writer.put(m_state[after(m_oldest, i)]);
        }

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

        for (std::size_t i = 0u; i < StateSize; ++i)
        {
            if (!_reader.get(m_state[i]))
            {
                return false;
            }
        }

        return true;
    }
};

// RE_STD_INTERNAL_TWISTER_CONSTANT
//   macro: the definition of one of mersenne_twister_engine's constants, which
// a use by reference needs before C++17.
#define RE_STD_INTERNAL_TWISTER_CONSTANT(type, name)                           \
    template<typename UIntType, std::size_t WordSize, std::size_t StateSize,   \
             std::size_t ShiftSize, std::size_t MaskBits, UIntType XorMask,    \
             std::size_t TemperingU, UIntType TemperingD,                      \
             std::size_t TemperingS, UIntType TemperingB,                      \
             std::size_t TemperingT, UIntType TemperingC,                      \
             std::size_t TemperingL, UIntType Multiplier>                      \
    const type mersenne_twister_engine<                                        \
        UIntType, WordSize, StateSize, ShiftSize, MaskBits, XorMask,           \
        TemperingU, TemperingD, TemperingS, TemperingB, TemperingT,            \
        TemperingC, TemperingL, Multiplier>::name;

RE_STD_INTERNAL_TWISTER_CONSTANT(std::size_t, word_size)
RE_STD_INTERNAL_TWISTER_CONSTANT(std::size_t, state_size)
RE_STD_INTERNAL_TWISTER_CONSTANT(std::size_t, shift_size)
RE_STD_INTERNAL_TWISTER_CONSTANT(std::size_t, mask_bits)
RE_STD_INTERNAL_TWISTER_CONSTANT(UIntType, xor_mask)
RE_STD_INTERNAL_TWISTER_CONSTANT(std::size_t, tempering_u)
RE_STD_INTERNAL_TWISTER_CONSTANT(UIntType, tempering_d)
RE_STD_INTERNAL_TWISTER_CONSTANT(std::size_t, tempering_s)
RE_STD_INTERNAL_TWISTER_CONSTANT(UIntType, tempering_b)
RE_STD_INTERNAL_TWISTER_CONSTANT(std::size_t, tempering_t)
RE_STD_INTERNAL_TWISTER_CONSTANT(UIntType, tempering_c)
RE_STD_INTERNAL_TWISTER_CONSTANT(std::size_t, tempering_l)
RE_STD_INTERNAL_TWISTER_CONSTANT(UIntType, initialization_multiplier)
RE_STD_INTERNAL_TWISTER_CONSTANT(UIntType, default_seed)

#undef RE_STD_INTERNAL_TWISTER_CONSTANT


//==============================================================================
// 2.  THE STANDARD'S TWO
//==============================================================================

// mt19937
//   type: the 32-bit twister of 1998.
typedef mersenne_twister_engine<uint_fast32_t,
                                32u, 624u, 397u, 31u,
                                0x9908b0dfu,
                                11u, 0xffffffffu,
                                7u, 0x9d2c5680u,
                                15u, 0xefc60000u,
                                18u, 1812433253u>
    mt19937;

#ifdef UINT_FAST64_MAX

    RE_STD_LONG_LONG_DIAG_PUSH

    // mt19937_64
    //   type: the 64-bit twister of 2004.
    typedef mersenne_twister_engine<uint_fast64_t,
                                    64u, 312u, 156u, 31u,
                                    UINT64_C(0xb5026f5aa96619e9),
                                    29u, UINT64_C(0x5555555555555555),
                                    17u, UINT64_C(0x71d67fffeda60000),
                                    37u, UINT64_C(0xfff7eee000000000),
                                    43u, UINT64_C(6364136223846793005)>
        mt19937_64;

    RE_STD_LONG_LONG_DIAG_POP

#endif  // UINT_FAST64_MAX

}  // re_std


#endif  // RE_STD_RANDOM_MERSENNE_TWISTER_ENGINE_HPP
