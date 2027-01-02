/*******************************************************************************
* re_std [random]                                       discard_block_engine.hpp
*
* The adaptor discard_block_engine, ranlux24 and ranlux48:
*   An engine's numbers in blocks of p, of which the first r are given and the
* rest thrown away. M. Luescher showed how many a subtract-with-carry engine has
* to lose before what is left has no pattern a test can find; ranlux24 and
* ranlux48 are his "luxury" levels 3 and 4.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranlux24, part of re_std's <random>.
*
*     re_std::ranlux24 engine(42u);
*
*     engine();    // of every 223 numbers, 23 are given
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
* path:      /include/re_std/cpp/random/discard_block_engine.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DISCARD_BLOCK_ENGINE
    --------------------
2.  THE STANDARD'S TWO
    ------------------
*/

#ifndef RE_STD_RANDOM_DISCARD_BLOCK_ENGINE_HPP
#define RE_STD_RANDOM_DISCARD_BLOCK_ENGINE_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "../cstdint/cstdint.hpp"            // UINT_FAST64_MAX
#include "../type_traits/enable_if.hpp"      // enable_if
#include "../utility/move.hpp"               // move
#include "./subtract_with_carry_engine.hpp"  // ranlux24_base
#include "./random_internal.hpp"             // random_word, random_object
// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  DISCARD_BLOCK_ENGINE
//==============================================================================

// discard_block_engine
//   class: the first UsedBlock of every BlockSize numbers of an Engine.
template<typename    Engine,
         std::size_t BlockSize,
         std::size_t UsedBlock>
class discard_block_engine
    : public internal::random_object<
          discard_block_engine<Engine, BlockSize, UsedBlock> >
{
    RE_STD_STATIC_ASSERT( ( (0u < UsedBlock) &&
                            (UsedBlock <= BlockSize) ),
                          "some of a block is used" );

    friend struct internal::random_access;

public:
    // result_type
    //   type: what a draw gives.
    typedef typename Engine::result_type result_type;

    // block_size, used_block
    //   constants: p and r.
    static const std::size_t block_size = BlockSize;
    static const std::size_t used_block = UsedBlock;

    /**
     * @brief Finds the least number the adaptor gives.
     *
     * @return the engine's.
     */
    static RE_STD_CONSTEXPR
    result_type
    (min)() RE_STD_NOEXCEPT
    {
        return (Engine::min)();
    }

    /**
     * @brief Finds the largest number the adaptor gives.
     *
     * @return the engine's.
     */
    static RE_STD_CONSTEXPR
    result_type
    (max)() RE_STD_NOEXCEPT
    {
        return (Engine::max)();
    }

    /**
     * @brief Makes an adaptor of a default engine.
     */
    RE_STD_CONSTEXPR_CPP14
    discard_block_engine()
        : m_engine(),
          m_used(0u)
    {}

    /**
     * @brief Makes an adaptor of an engine's copy.
     *
     * @param[in] _engine  the engine.
     */
    explicit RE_STD_CONSTEXPR_CPP14
    discard_block_engine(
        const Engine& _engine
    )
        : m_engine(_engine),
          m_used(0u)
    {}

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Makes an adaptor of an engine moved into it.
     *
     * @param[in] _engine  the engine.
     */
    explicit RE_STD_CONSTEXPR_CPP14
    discard_block_engine(
        Engine&& _engine
    )
        : m_engine(re_std::move(_engine)),
          m_used(0u)
    {}

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Makes an adaptor of an engine made from a number.
     *
     * @param[in] _seed  the number.
     */
    explicit RE_STD_CONSTEXPR_CPP14
    discard_block_engine(
        result_type _seed
    )
        : m_engine(_seed),
          m_used(0u)
    {}

    /**
     * @brief Makes an adaptor of an engine made from a seed sequence.
     *
     * @param[in,out] _sequence  the sequence.
     */
    template<typename Sequence>
    explicit RE_STD_CONSTEXPR_CPP14
    discard_block_engine(
        Sequence& _sequence,
        typename enable_if<
            internal::random_seeds<Sequence,
                                   discard_block_engine,
                                   result_type,
                                   Engine>::value,
            int>::type* = 0
    )
        : m_engine(_sequence),
          m_used(0u)
    {}

    /**
     * @brief Starts the engine again from its default seed.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    seed()
    {
        m_engine.seed();
        m_used = 0u;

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
        m_engine.seed(_seed);
        m_used = 0u;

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
                               discard_block_engine,
                               result_type,
                               Engine>::value>::type
    seed(
        Sequence& _sequence
    )
    {
        m_engine.seed(_sequence);
        m_used = 0u;
    }

    /**
     * @brief Draws a number.
     *
     * @return the next one of those used.
     */
    RE_STD_CONSTEXPR_CPP14
    result_type
    operator()()
    {
        if (m_used >= UsedBlock)
        {
            m_engine.discard(BlockSize - UsedBlock);
            m_used = 0u;
        }

        ++m_used;

        return m_engine();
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
    // the engine, and how many of this block's numbers were given
    Engine      m_engine;
    std::size_t m_used;

    /**
     * @brief Compares two states.
     *
     * @param[in] _other  the other adaptor.
     * @return true if they are the same.
     */
    RE_STD_CONSTEXPR_CPP14
    bool
    same(
        const discard_block_engine& _other
    ) const
    {
        return ( (m_engine == _other.m_engine) &&
                 (m_used == _other.m_used) );
    }

    /**
     * @brief Writes the state: the engine's, and the numbers used.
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
        _writer.put(m_used);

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
        return ( (internal::random_access::read(_reader, m_engine)) &&
                 (_reader.get(m_used)) );
    }
};

// discard_block_engine's constants
//   members: their definitions, which a use by reference needs before C++17.
template<typename Engine, std::size_t BlockSize, std::size_t UsedBlock>
const std::size_t
    discard_block_engine<Engine, BlockSize, UsedBlock>::block_size;

template<typename Engine, std::size_t BlockSize, std::size_t UsedBlock>
const std::size_t
    discard_block_engine<Engine, BlockSize, UsedBlock>::used_block;


//==============================================================================
// 2.  THE STANDARD'S TWO
//==============================================================================

// ranlux24
//   type: 23 of every 223 numbers of ranlux24_base.
typedef discard_block_engine<ranlux24_base, 223u, 23u> ranlux24;

#ifdef UINT_FAST64_MAX

    // ranlux48
    //   type: 11 of every 389 numbers of ranlux48_base.
    typedef discard_block_engine<ranlux48_base, 389u, 11u> ranlux48;

#endif  // UINT_FAST64_MAX

}  // re_std


#endif  // RE_STD_RANDOM_DISCARD_BLOCK_ENGINE_HPP
