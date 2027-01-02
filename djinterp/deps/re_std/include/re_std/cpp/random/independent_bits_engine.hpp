/*******************************************************************************
* re_std [random]                                    independent_bits_engine.hpp
*
* The adaptor independent_bits_engine:
*   Numbers of exactly w bits, put together from as many of an engine's as that
* takes, whatever range the engine has: where its range is no power of two, what
* is past the last whole part is drawn again, so that every number is as likely
* as another.
*
* HOW TO USE
* ----------
*   Include this header for re_std::independent_bits_engine, part of re_std's
* <random>.
*
*     re_std::independent_bits_engine<re_std::minstd_rand, 16, unsigned> bits;
*
*     bits();    // a number from 0 to 65535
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
* path:      /include/re_std/cpp/random/independent_bits_engine.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_RANDOM_INDEPENDENT_BITS_ENGINE_HPP
#define RE_STD_RANDOM_INDEPENDENT_BITS_ENGINE_HPP 1

// re_std
#include "../../config.hpp"              // RE_STD_* configuration
#include "../type_traits/enable_if.hpp"  // enable_if
#include "../utility/move.hpp"           // move
#include "./random_internal.hpp"         // random_word, random_object
// std
#include <cstddef>  // size_t


namespace re_std
{

// independent_bits_engine
//   class: numbers of WordSize bits, made of an Engine's.
template<typename    Engine,
         std::size_t WordSize,
         typename    UIntType>
class independent_bits_engine
    : public internal::random_object<
          independent_bits_engine<Engine, WordSize, UIntType> >
{
    RE_STD_STATIC_ASSERT(internal::random_integer<UIntType>::is_unsigned,
                         "the type is an unsigned integer");
    RE_STD_STATIC_ASSERT( ( (0u < WordSize) &&
                            (WordSize <= (sizeof(UIntType) * 8u)) ),
                          "the type holds the bits asked for" );

    friend struct internal::random_access;

public:
    // result_type
    //   type: what a draw gives.
    typedef UIntType result_type;

    /**
     * @brief Finds the least number the adaptor gives.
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
     * @brief Finds the largest number the adaptor gives.
     *
     * @return 2^w - 1.
     */
    static RE_STD_CONSTEXPR
    result_type
    (max)() RE_STD_NOEXCEPT
    {
        return static_cast<result_type>(internal::random_mask(WordSize));
    }

    /**
     * @brief Makes an adaptor of a default engine.
     */
    RE_STD_CONSTEXPR_CPP14
    independent_bits_engine()
        : m_engine()
    {}

    /**
     * @brief Makes an adaptor of an engine's copy.
     *
     * @param[in] _engine  the engine.
     */
    explicit RE_STD_CONSTEXPR_CPP14
    independent_bits_engine(
        const Engine& _engine
    )
        : m_engine(_engine)
    {}

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Makes an adaptor of an engine moved into it.
     *
     * @param[in] _engine  the engine.
     */
    explicit RE_STD_CONSTEXPR_CPP14
    independent_bits_engine(
        Engine&& _engine
    )
        : m_engine(re_std::move(_engine))
    {}

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Makes an adaptor of an engine made from a number.
     *
     * @param[in] _seed  the number.
     */
    explicit RE_STD_CONSTEXPR_CPP14
    independent_bits_engine(
        result_type _seed
    )
        : m_engine(static_cast<typename Engine::result_type>(_seed))
    {}

    /**
     * @brief Makes an adaptor of an engine made from a seed sequence.
     *
     * @param[in,out] _sequence  the sequence.
     */
    template<typename Sequence>
    explicit RE_STD_CONSTEXPR_CPP14
    independent_bits_engine(
        Sequence& _sequence,
        typename enable_if<
            internal::random_seeds<Sequence,
                                   independent_bits_engine,
                                   result_type,
                                   Engine>::value,
            int>::type* = 0
    )
        : m_engine(_sequence)
    {}

    /**
     * @brief Starts the engine again from its default seed.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    seed()
    {
        m_engine.seed();

        return;
    }

    /**
     * @brief Starts the engine again from a number.
     *
     * @param[in] _seed  the number.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    seed(
        result_type _seed
    )
    {
        m_engine.seed(static_cast<typename Engine::result_type>(_seed));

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
                               independent_bits_engine,
                               result_type,
                               Engine>::value>::type
    seed(
        Sequence& _sequence
    )
    {
        m_engine.seed(_sequence);
    }

    /**
     * @brief Draws a number.
     *
     * @note    The standard's names are in the comments: n draws, the first n0
     *          of them giving w0 bits and the others w0 + 1.
     *
     * @return the next one.
     */
    RE_STD_CONSTEXPR_CPP14
    result_type
    operator()()
    {
        const internal::random_word span = internal::random_span<Engine>();
        // m: the whole bits of the range, whose size is span + 1
        const std::size_t whole = static_cast<std::size_t>(
            internal::random_bit_width(span) -
            ((span == internal::random_mask(static_cast<std::size_t>(
                  internal::random_bit_width(span)))) ? 0 : 1));
        std::size_t draws = ((WordSize + whole) - 1u) / whole;

        // one draw more where too much of the range would be drawn again
        {
            const internal::random_word kept = last(span, WordSize / draws);

            // floor((kept + 1) / draws), where kept + 1 may not fit
            if ((span - kept) >
                ((kept / draws) + (((kept % draws) == (draws - 1u)) ? 1u : 0u)))
            {
                ++draws;
            }
        }

        {
            const std::size_t           bits  = WordSize / draws;
            const std::size_t           fewer = draws - (WordSize % draws);
            const internal::random_word top   = last(span, bits);
            const internal::random_word wider = (fewer == draws)
                ? top : last(span, bits + 1u);
            internal::random_word sum = 0u;

            for (std::size_t k = 0u; k < draws; ++k)
            {
                const std::size_t           take = (k < fewer) ? bits
                                                               : (bits + 1u);
                const internal::random_word most = (k < fewer) ? top : wider;
                internal::random_word       draw =
                    internal::random_draw(m_engine);

                while (draw > most)
                {
                    draw = internal::random_draw(m_engine);
                }

                // a shift by a word's own width is undefined
                sum = ((take >= static_cast<std::size_t>(
                            internal::random_word_bits))
                           ? static_cast<internal::random_word>(0u)
                           : (sum << (take % static_cast<std::size_t>(
                                         internal::random_word_bits)))) +
                      (draw & internal::random_mask(take));
            }

            return static_cast<result_type>(sum & (max)());
        }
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

    /**
     * @brief Shows the engine underneath.
     *
     * @return the engine.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    const Engine&
    base() const RE_STD_NOEXCEPT
    {
        return m_engine;
    }

private:
    Engine m_engine;

    /**
     * @brief Finds the last number of a range before a part of 2^_bits that is
     *        not whole.
     *
     * @param[in] _span  the largest number of the range.
     * @param[in] _bits  the bits a part has.
     * @return 2^_bits floor((_span + 1) / 2^_bits) - 1.
     */
    static RE_STD_CONSTEXPR_CPP14
    internal::random_word
    last(
        internal::random_word _span,
        std::size_t           _bits
    ) RE_STD_NOEXCEPT
    {
        const internal::random_word mask = internal::random_mask(_bits);

        // the part _span is in is whole if it ends there
        return ((_span & mask) == mask) ? _span : ((_span & ~mask) - 1u);
    }

    /**
     * @brief Compares two states.
     *
     * @param[in] _other  the other adaptor.
     * @return true if they are the same.
     */
    RE_STD_CONSTEXPR_CPP14
    bool
    same(
        const independent_bits_engine& _other
    ) const
    {
        return (m_engine == _other.m_engine);
    }

    /**
     * @brief Writes the state: the engine's.
     *
     * @param[in,out] _writer  where to.
     */
    template<typename Writer>
    void
    write(
        Writer& _writer
    ) const
    {
        internal::random_access::write(_writer, m_engine);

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
        return internal::random_access::read(_reader, m_engine);
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_INDEPENDENT_BITS_ENGINE_HPP
