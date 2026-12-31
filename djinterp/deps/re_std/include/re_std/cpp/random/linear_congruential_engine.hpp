/*******************************************************************************
* re_std [random]                                 linear_congruential_engine.hpp
*
* The engine linear_congruential_engine, minstd_rand0 and minstd_rand:
*   One number of state, x, whose next is a x + c to the modulus m. Small and
* quick, and its low bits are poor: the standard keeps it for its adaptors and
* for old results.
*
*   EVERY MODULUS IS EXACT, one that takes 64 bits too: where a x + c does not
* fit in a word, the product is formed in two. A modulus of 0 stands for 2^w, w
* the bits of the type.
*
*   discard IS A POWER, NOT A LOOP: z steps are one step with another a and c,
* found in the bits of z, so that it takes no longer for a billion than for ten.
*
* HOW TO USE
* ----------
*   Include this header for re_std::minstd_rand or an engine of your own
* constants, part of re_std's <random>.
*
*     re_std::minstd_rand engine(42u);
*
*     engine();             // a number from 1 to 2147483646
*     engine.discard(10);   // ten thrown away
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
* path:      /include/re_std/cpp/random/linear_congruential_engine.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LINEAR_CONGRUENTIAL_ENGINE
    --------------------------
2.  THE STANDARD'S TWO
    ------------------
*/

#ifndef RE_STD_RANDOM_LINEAR_CONGRUENTIAL_ENGINE_HPP
#define RE_STD_RANDOM_LINEAR_CONGRUENTIAL_ENGINE_HPP 1

// re_std
#include "../../config.hpp"              // RE_STD_* configuration
#include "../cstdint/cstdint.hpp"        // uint_fast32_t, uint_least32_t
#include "../type_traits/enable_if.hpp"  // enable_if
#include "./random_internal.hpp"         // random_word, random_object


namespace re_std
{


//==============================================================================
// 1.  LINEAR_CONGRUENTIAL_ENGINE
//==============================================================================

// linear_congruential_engine
//   class: x, whose next is Multiplier x + Increment to the Modulus.
template<typename UIntType,
         UIntType Multiplier,
         UIntType Increment,
         UIntType Modulus>
class linear_congruential_engine
    : public internal::random_object<
          linear_congruential_engine<UIntType, Multiplier, Increment, Modulus> >
{
    RE_STD_STATIC_ASSERT(internal::random_integer<UIntType>::is_unsigned,
                         "the type is an unsigned integer");
    RE_STD_STATIC_ASSERT( ( (Modulus == 0u) ||
                            ( (Multiplier < Modulus) &&
                              (Increment < Modulus) ) ),
                          "the constants are below the modulus" );

    friend struct internal::random_access;

public:
    // result_type
    //   type: what a draw gives.
    typedef UIntType result_type;

    // multiplier
    //   constant: a.
    static const result_type multiplier = Multiplier;

    // increment
    //   constant: c.
    static const result_type increment = Increment;

    // modulus
    //   constant: m; 0 for one past the type's largest value.
    static const result_type modulus = Modulus;

    // default_seed
    //   constant: the seed of an engine made without one.
    static const result_type default_seed = 1u;

    /**
     * @brief Finds the least number the engine gives.
     *
     * @return 1 where there is no increment, since 0 would stay 0; else 0.
     */
    static RE_STD_CONSTEXPR
    result_type
    (min)() RE_STD_NOEXCEPT
    {
        return (Increment == 0u) ? 1u : 0u;
    }

    /**
     * @brief Finds the largest number the engine gives.
     *
     * @return the modulus less 1.
     */
    static RE_STD_CONSTEXPR
    result_type
    (max)() RE_STD_NOEXCEPT
    {
        return static_cast<result_type>(Modulus - 1u);
    }

    /**
     * @brief Makes an engine from the default seed.
     */
    RE_STD_CONSTEXPR_CPP14
    linear_congruential_engine()
        : m_state(reduced(default_seed))
    {}

    /**
     * @brief Makes an engine from a number.
     *
     * @param[in] _seed  the number.
     */
    explicit RE_STD_CONSTEXPR_CPP14
    linear_congruential_engine(
        result_type _seed
    )
        : m_state(reduced(_seed))
    {}

    /**
     * @brief Makes an engine from a seed sequence.
     *
     * @param[in,out] _sequence  the sequence.
     */
    template<typename Sequence>
    explicit RE_STD_CONSTEXPR_CPP14
    linear_congruential_engine(
        Sequence& _sequence,
        typename enable_if<
            internal::random_seeds<Sequence,
                                   linear_congruential_engine,
                                   result_type>::value,
            int>::type* = 0
    )
        : m_state(1u)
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
        m_state = reduced(_seed);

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
                               linear_congruential_engine,
                               result_type>::value>::type
    seed(
        Sequence& _sequence
    )
    {
        // the words a number below the modulus takes, after three unused
        const int      bits     = internal::random_bit_width(
            (Modulus == 0u)
                ? internal::random_mask(
                      internal::random_integer<result_type>::digits)
                : (static_cast<internal::random_word>(Modulus) - 1u));
        const int      count    = (bits + 31) / 32;
        uint_least32_t words[5] = { 0u, 0u, 0u, 0u, 0u };

        _sequence.generate(words, words + (count + 3));

        {
            const internal::random_word sum =
                internal::random_join(words + 3, count);

            m_state = reduced(static_cast<result_type>(
                (Modulus == 0u) ? sum : (sum % divisor())));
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
        m_state = static_cast<result_type>(
            internal::random_modular(Multiplier, m_state, Increment, Modulus));

        return m_state;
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
        // x -> factor x + term is 2^i steps at bit i of the count
        internal::random_word factor = Multiplier;
        internal::random_word term   = Increment;
        internal::random_word state  = m_state;

        for (; _count != 0u; _count >>= 1)
        {
            if ((_count & 1u) != 0u)
            {
                state = internal::random_modular(factor, state, term, Modulus);
            }

            term   = internal::random_modular(factor, term, term, Modulus);
            factor = internal::random_modular(factor, factor, 0u, Modulus);
        }

        m_state = static_cast<result_type>(state);

        return;
    }

private:
    result_type m_state;

    /**
     * @brief Finds what to divide by.
     *
     * @return the modulus; 1 where it is 0, for a division no value reaches.
     */
    static RE_STD_CONSTEXPR
    internal::random_word
    divisor() RE_STD_NOEXCEPT
    {
        return (Modulus == 0u) ? 1u : Modulus;
    }

    /**
     * @brief Turns a seed into a state.
     *
     * @param[in] _seed  the seed.
     * @return the seed to the modulus; 1 for a 0 that would stay one.
     */
    static RE_STD_CONSTEXPR_CPP14
    result_type
    reduced(
        result_type _seed
    ) RE_STD_NOEXCEPT
    {
        const result_type state = static_cast<result_type>(
            (Modulus == 0u) ? _seed : (_seed % divisor()));

        return ( (Increment == 0u) &&
                 (state == 0u) ) ? static_cast<result_type>(1u) : state;
    }

    /**
     * @brief Compares two states.
     *
     * @param[in] _other  the other engine.
     * @return true if they are the same.
     */
    RE_STD_CONSTEXPR_CPP14
    bool
    same(
        const linear_congruential_engine& _other
    ) const
    {
        return (m_state == _other.m_state);
    }

    /**
     * @brief Writes the state: x.
     *
     * @param[in,out] _writer  where to.
     */
    template<typename Writer>
    void
    write(
        Writer& _writer
    ) const
    {
        _writer.put(m_state);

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
        return _reader.get(m_state);
    }
};

// RE_STD_INTERNAL_CONGRUENTIAL_CONSTANT
//   macro: the definition of one of linear_congruential_engine's constants,
// which a use by reference needs before C++17.
#define RE_STD_INTERNAL_CONGRUENTIAL_CONSTANT(name)                            \
    template<typename UIntType, UIntType Multiplier, UIntType Increment,       \
             UIntType Modulus>                                                 \
    const UIntType linear_congruential_engine<UIntType, Multiplier, Increment, \
                                              Modulus>::name;

RE_STD_INTERNAL_CONGRUENTIAL_CONSTANT(multiplier)
RE_STD_INTERNAL_CONGRUENTIAL_CONSTANT(increment)
RE_STD_INTERNAL_CONGRUENTIAL_CONSTANT(modulus)
RE_STD_INTERNAL_CONGRUENTIAL_CONSTANT(default_seed)

#undef RE_STD_INTERNAL_CONGRUENTIAL_CONSTANT


//==============================================================================
// 2.  THE STANDARD'S TWO
//==============================================================================

// minstd_rand0
//   type: S. K. Park and K. W. Miller's "minimal standard" of 1988.
typedef linear_congruential_engine<uint_fast32_t, 16807u, 0u, 2147483647u>
    minstd_rand0;

// minstd_rand
//   type: the same with the multiplier they chose in 1993.
typedef linear_congruential_engine<uint_fast32_t, 48271u, 0u, 2147483647u>
    minstd_rand;

}  // re_std


#endif  // RE_STD_RANDOM_LINEAR_CONGRUENTIAL_ENGINE_HPP
