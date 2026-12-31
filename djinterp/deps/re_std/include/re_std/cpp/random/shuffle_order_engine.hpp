/*******************************************************************************
* re_std [random]                                       shuffle_order_engine.hpp
*
* The adaptor shuffle_order_engine, and knuth_b:
*   An engine's numbers in another order: a table of k of them, from which the
* last number given picks the next, its place filled by a new one (C. Bays and
* S. D. Durham, D. E. Knuth's algorithm B). It breaks up what successive numbers
* of a linear congruential engine have to do with each other.
*
* HOW TO USE
* ----------
*   Include this header for re_std::knuth_b, part of re_std's <random>.
*
*     re_std::knuth_b engine(42u);
*
*     engine();    // minstd_rand0's numbers, through a table of 256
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
* path:      /include/re_std/cpp/random/shuffle_order_engine.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHUFFLE_ORDER_ENGINE
    --------------------
2.  THE STANDARD'S ONE
    ------------------
*/

#ifndef RE_STD_RANDOM_SHUFFLE_ORDER_ENGINE_HPP
#define RE_STD_RANDOM_SHUFFLE_ORDER_ENGINE_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "../type_traits/enable_if.hpp"      // enable_if
#include "../utility/move.hpp"               // move
#include "./linear_congruential_engine.hpp"  // minstd_rand0
#include "./random_internal.hpp"             // random_word, random_object
// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  SHUFFLE_ORDER_ENGINE
//==============================================================================

// shuffle_order_engine
//   class: an Engine's numbers, through a table of TableSize.
template<typename    Engine,
         std::size_t TableSize>
class shuffle_order_engine
    : public internal::random_object<shuffle_order_engine<Engine, TableSize> >
{
    RE_STD_STATIC_ASSERT((0u < TableSize), "the table has a place");

    friend struct internal::random_access;

public:
    // result_type
    //   type: what a draw gives.
    typedef typename Engine::result_type result_type;

    // table_size
    //   constant: k.
    static const std::size_t table_size = TableSize;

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
    shuffle_order_engine()
        : m_engine(),
          m_table(),
          m_last(0u)
    {
        fill();
    }

    /**
     * @brief Makes an adaptor of an engine's copy.
     *
     * @param[in] _engine  the engine.
     */
    explicit RE_STD_CONSTEXPR_CPP14
    shuffle_order_engine(
        const Engine& _engine
    )
        : m_engine(_engine),
          m_table(),
          m_last(0u)
    {
        fill();
    }

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Makes an adaptor of an engine moved into it.
     *
     * @param[in] _engine  the engine.
     */
    explicit RE_STD_CONSTEXPR_CPP14
    shuffle_order_engine(
        Engine&& _engine
    )
        : m_engine(re_std::move(_engine)),
          m_table(),
          m_last(0u)
    {
        fill();
    }

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES

    /**
     * @brief Makes an adaptor of an engine made from a number.
     *
     * @param[in] _seed  the number.
     */
    explicit RE_STD_CONSTEXPR_CPP14
    shuffle_order_engine(
        result_type _seed
    )
        : m_engine(_seed),
          m_table(),
          m_last(0u)
    {
        fill();
    }

    /**
     * @brief Makes an adaptor of an engine made from a seed sequence.
     *
     * @param[in,out] _sequence  the sequence.
     */
    template<typename Sequence>
    explicit RE_STD_CONSTEXPR_CPP14
    shuffle_order_engine(
        Sequence& _sequence,
        typename enable_if<
            internal::random_seeds<Sequence,
                                   shuffle_order_engine,
                                   result_type,
                                   Engine>::value,
            int>::type* = 0
    )
        : m_engine(_sequence),
          m_table(),
          m_last(0u)
    {
        fill();
    }

    /**
     * @brief Starts the engine again from its default seed.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    seed()
    {
        m_engine.seed();
        fill();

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
        fill();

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
                               shuffle_order_engine,
                               result_type,
                               Engine>::value>::type
    seed(
        Sequence& _sequence
    )
    {
        m_engine.seed(_sequence);
        fill();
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
        const std::size_t place = picked();

        m_last         = m_table[place];
        m_table[place] = m_engine();

        return m_last;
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
    // the engine, the table, and the number given last
    Engine      m_engine;
    result_type m_table[TableSize];
    result_type m_last;

    /**
     * @brief Fills the table, and takes a first number to pick by.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    fill()
    {
        for (std::size_t i = 0u; i < TableSize; ++i)
        {
            m_table[i] = m_engine();
        }

        m_last = m_engine();

        return;
    }

    /**
     * @brief Finds the place the last number picks.
     *
     * @return floor(k (y - min) / (max - min + 1)), exactly.
     */
    RE_STD_CONSTEXPR_CPP14
    std::size_t
    picked() const
    {
        const internal::random_word span = internal::random_span<Engine>();
        const internal::random_double_word product = internal::random_multiply(
            TableSize,
            static_cast<internal::random_word>(m_last) -
                static_cast<internal::random_word>((Engine::min)()));

        // a range of the word's own size: the product's high word
        if (span == ~static_cast<internal::random_word>(0))
        {
            return static_cast<std::size_t>(product.high);
        }

        if (product.high == 0u)
        {
            return static_cast<std::size_t>(product.low / (span + 1u));
        }

        {
            internal::random_word rest = 0u;

            return static_cast<std::size_t>(
                internal::random_divide(product, span + 1u, rest));
        }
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
        const shuffle_order_engine& _other
    ) const
    {
        for (std::size_t i = 0u; i < TableSize; ++i)
        {
            if (m_table[i] != _other.m_table[i])
            {
                return false;
            }
        }

        return ( (m_engine == _other.m_engine) &&
                 (m_last == _other.m_last) );
    }

    /**
     * @brief Writes the state: the engine's, the table and the last number.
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

        for (std::size_t i = 0u; i < TableSize; ++i)
        {
            _writer.put(m_table[i]);
        }

        _writer.put(m_last);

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
        if (!internal::random_access::read(_reader, m_engine))
        {
            return false;
        }

        for (std::size_t i = 0u; i < TableSize; ++i)
        {
            if (!_reader.get(m_table[i]))
            {
                return false;
            }
        }

        return _reader.get(m_last);
    }
};

// shuffle_order_engine<Engine, TableSize>::table_size
//   member: its definition, which a use by reference needs before C++17.
template<typename Engine, std::size_t TableSize>
const std::size_t shuffle_order_engine<Engine, TableSize>::table_size;


//==============================================================================
// 2.  THE STANDARD'S ONE
//==============================================================================

// knuth_b
//   type: minstd_rand0 through a table of 256.
typedef shuffle_order_engine<minstd_rand0, 256u> knuth_b;

}  // re_std


#endif  // RE_STD_RANDOM_SHUFFLE_ORDER_ENGINE_HPP
