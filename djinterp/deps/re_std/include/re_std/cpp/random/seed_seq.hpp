/*******************************************************************************
* re_std [random]                                                   seed_seq.hpp
*
* The class seed_seq:
*   Any number of numbers, stirred into as many 32-bit words as an engine asks
* for, so that every one of them has a part in every word: how to start an
* engine from more than one number. What it gives is the standard's, bit for
* bit.
*
* HOW TO USE
* ----------
*   Include this header for re_std::seed_seq, part of re_std's <random>.
*
*     re_std::random_device device;
*     unsigned int          words[4] = { device(), device(), device(),
*                                        device() };
*     re_std::seed_seq      sequence(words, words + 4);
*     re_std::mt19937       engine(sequence);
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
* path:      /include/re_std/cpp/random/seed_seq.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_RANDOM_SEED_SEQ_HPP
#define RE_STD_RANDOM_SEED_SEQ_HPP 1

// re_std
#include "../../config.hpp"                 // RE_STD_* configuration
#include "../cstdint/cstdint.hpp"           // uint_least32_t
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../vector/vector.hpp"             // vector
#include "./random_internal.hpp"            // random_word
// std
#include <cstddef>  // size_t
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include <initializer_list>  // initializer_list
#endif


namespace re_std
{

// seed_seq
//   class: the numbers an engine is started from.
class seed_seq
{
public:
    // result_type
    //   type: a word, of 32 bits or more.
    typedef uint_least32_t result_type;

    /**
     * @brief Makes a sequence of no numbers.
     */
    seed_seq() RE_STD_NOEXCEPT
        : m_seeds()
    {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a sequence of the numbers of a list.
     *
     * @param[in] _list  the numbers; 32 bits of each are kept.
     */
    template<typename Number>
    seed_seq(
        std::initializer_list<Number> _list
    )
        : m_seeds()
    {
        keep(_list.begin(), _list.end());
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a sequence of a range's numbers.
     *
     * @param[in] _first  the first; 32 bits of each are kept.
     * @param[in] _last   one past the last.
     */
    template<typename InputIt>
    seed_seq(
        InputIt _first,
        InputIt _last
    )
        : m_seeds()
    {
        keep(_first, _last);
    }

    /**
     * @brief Fills a range with words made of all the numbers.
     *
     * @param[out] _first  the first word.
     * @param[out] _last   one past the last.
     */
    template<typename RandomIt>
    void
    generate(
        RandomIt _first,
        RandomIt _last
    ) const
    {
        typedef typename iterator_traits<RandomIt>::value_type      word_type;
        typedef typename iterator_traits<RandomIt>::difference_type step_type;

        if (_first == _last)
        {
            return;
        }

        // the standard's names: n words, s seeds, and t, p, q and m of them
        const std::size_t n = static_cast<std::size_t>(_last - _first);
        const std::size_t s = m_seeds.size();
        const std::size_t t = (n >= 623u) ? 11u
                                          : ((n >= 68u) ? 7u
                                          : ((n >= 39u) ? 5u
                                          : ((n >= 7u) ? 3u
                                                       : ((n - 1u) / 2u))));
        const std::size_t p = (n - t) / 2u;
        const std::size_t q = p + t;
        const std::size_t m = ((s + 1u) > n) ? (s + 1u) : n;

        for (RandomIt word = _first; word != _last; ++word)
        {
            *word = static_cast<word_type>(0x8b8b8b8bu);
        }

        // every seed is added in
        for (std::size_t k = 0u; k < m; ++k)
        {
            const step_type at   = static_cast<step_type>(k % n);
            const step_type at_p = static_cast<step_type>((k + p) % n);
            const step_type at_q = static_cast<step_type>((k + q) % n);
            const step_type back = static_cast<step_type>(((k + n) - 1u) % n);
            const result_type added = cut(1664525u * stirred(
                word_of(_first[at]) ^ word_of(_first[at_p]) ^
                word_of(_first[back])));
            const result_type mixed = cut(added +
                ((k == 0u) ? s
                           : ((k <= s) ? ((k % n) + m_seeds[k - 1u])
                                       : (k % n))));

            _first[at_p] = static_cast<word_type>(
                cut(word_of(_first[at_p]) + added));
            _first[at_q] = static_cast<word_type>(
                cut(word_of(_first[at_q]) + mixed));
            _first[at]   = static_cast<word_type>(mixed);
        }

        // and every word stirred once more
        for (std::size_t k = m; k < (m + n); ++k)
        {
            const step_type at   = static_cast<step_type>(k % n);
            const step_type at_p = static_cast<step_type>((k + p) % n);
            const step_type at_q = static_cast<step_type>((k + q) % n);
            const step_type back = static_cast<step_type>(((k + n) - 1u) % n);
            const result_type taken = cut(1566083941u * stirred(cut(
                static_cast<internal::random_word>(word_of(_first[at])) +
                word_of(_first[at_p]) + word_of(_first[back]))));
            const result_type mixed = cut(
                static_cast<internal::random_word>(taken) - (k % n));

            _first[at_p] = static_cast<word_type>(
                word_of(_first[at_p]) ^ taken);
            _first[at_q] = static_cast<word_type>(
                word_of(_first[at_q]) ^ mixed);
            _first[at]   = static_cast<word_type>(mixed);
        }

        return;
    }

    /**
     * @brief Counts the numbers.
     *
     * @return how many there are.
     */
    RE_STD_NODISCARD
    std::size_t
    size() const RE_STD_NOEXCEPT
    {
        return m_seeds.size();
    }

    /**
     * @brief Copies the numbers out.
     *
     * @param[out] _output  where to.
     */
    template<typename OutputIt>
    void
    param(
        OutputIt _output
    ) const
    {
        for (std::size_t i = 0u; i < m_seeds.size(); ++i)
        {
            *_output = m_seeds[i];
            ++_output;
        }

        return;
    }

private:
    // not copied, as the standard has it
    RE_STD_DELETED_FN(seed_seq(const seed_seq&))
    RE_STD_DELETED_FN(seed_seq& operator=(const seed_seq&))

    vector<result_type> m_seeds;

    /**
     * @brief Takes a range's numbers.
     *
     * @param[in] _first  the first.
     * @param[in] _last   one past the last.
     */
    template<typename InputIt>
    void
    keep(
        InputIt _first,
        InputIt _last
    )
    {
        for (; _first != _last; ++_first)
        {
            m_seeds.push_back(
                cut(static_cast<internal::random_word>(*_first)));
        }

        return;
    }

    /**
     * @brief Keeps 32 bits of a number.
     *
     * @param[in] _value  the number.
     * @return its low 32 bits.
     */
    static
    result_type
    cut(
        internal::random_word _value
    ) RE_STD_NOEXCEPT
    {
        return static_cast<result_type>(_value & 0xffffffffu);
    }

    /**
     * @brief Reads a word a range holds in a type of its own.
     *
     * @param[in] _word  the word.
     * @return its low 32 bits.
     */
    template<typename Word>
    static
    result_type
    word_of(
        const Word& _word
    )
    {
        return cut(static_cast<internal::random_word>(_word));
    }

    /**
     * @brief Mixes a word's high bits into its low ones.
     *
     * @param[in] _word  the word.
     * @return the standard's T of it.
     */
    static
    internal::random_word
    stirred(
        result_type _word
    ) RE_STD_NOEXCEPT
    {
        return static_cast<internal::random_word>(_word ^ (_word >> 27));
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_SEED_SEQ_HPP
