/*******************************************************************************
* djinterp [desc]                                                    desc_en.hpp
*
*   English in C++: DEnglish, the language as an object; DBritishEnglish,
* English but for one hook; English's features, constructions and numbers.
*
*   DBritishEnglish is the shape a variety takes when it differs in code: one
* override, number_write, so that "105" is "one hundred and five", called by the
* C engine through its language's hook, and every table English's. (Here a flag
* would do as well - D_DESC_EN_AND - and the data is where a difference that
* a table or a flag can hold belongs; the class shows the path that code takes
* when it must.) features<lang::english> is as many octets as English's word
* is: two, since its pronouns tell case apart (I, me).
*
* HOW TO USE
* ----------
*   DEnglish english; DSession session(english) - or DSession
* session(english()), the C language itself. DBritishEnglish british; DSession
* uk(british). english_cardinal(21) is "twenty-one"; english_ordinal(21) is
* "twenty-first"; english_article("hour") is "an".
*
* OPTIONS
* -------
*   The flags of english_cardinal and english_ordinal, desc_en.h's
* D_DESC_EN_*: hyphens, commas, "and".
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_ENGLISH builds the language; without it this header declares
* nothing. C++98 or later.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/desc_en.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE LANGUAGE
    ------------
    1.  english
    2.  DEnglish
    3.  DBritishEnglish
2.  WORDS
    -----
    1.  english_cardinal
        english_ordinal
    2.  english_article
*/

#ifndef DJINTERP_DESC_EN_HPP
#define DJINTERP_DESC_EN_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "./desc_common.hpp"           // NS_DESC, whole_text
#include "./desc_language.hpp"         // DLanguage
#include "./desc_features.hpp"         // features
#include "./desc_en_grammar.hpp"       // en::*, English's constructions
#include "../../c/desc/desc_en.h"      // English, in C
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // int64_t

#if D_CFG_DESC_ENGLISH


NS_DJINTERP
NS_DESC


//==============================================================================
// 1.  THE LANGUAGE
//==============================================================================

// 1.1    english
//------------------------------------------------------------------------------
/**
 * @brief English, the C language.
 *
 * @return dj_desc_en.
 */
inline const ::dj_desc_language&
english() D_NOEXCEPT
{
    return ::dj_desc_en;
}

// 1.2    british_english
//------------------------------------------------------------------------------
/**
 * @brief British English, the C language (L34 B).
 *
 * @return dj_desc_en_gb.
 */
inline const ::dj_desc_language&
british_english() D_NOEXCEPT
{
    return ::dj_desc_en_gb;
}

// 1.3    DEnglish
//------------------------------------------------------------------------------
// DEnglish
//   class: English as a language object, hook for hook its own.
class DEnglish : public DLanguage
{
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DEnglish, DLanguage)

public:
    /**
     * @brief English, its hooks C's (dj_desc_en).
     */
    DEnglish()
        : DLanguage(::dj_desc_en)
    {}

protected:
    /**
     * @brief A variant of English, its hooks C's: a C language based on
     *        English's (dj_desc_en_gb).
     *
     * @param[in] _language  the variant.
     */
    explicit
    DEnglish(
        const ::dj_desc_language& _language
    )
        : DLanguage(_language)
    {}
};

// 1.4    DBritishEnglish
//------------------------------------------------------------------------------
// DBritishEnglish
//   class: English as written in Britain: British English's C language
// (dj_desc_en_gb, L34 B), its spelling, and its numbers' "and", which
// number_write adds as an override does (D_DESC_EN_AND).
class DBritishEnglish : public DEnglish
{
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DBritishEnglish, DEnglish)

public:
    /**
     * @brief English as written in Britain, tagged "en-GB" and named "British
     *        English".
     */
    DBritishEnglish()
        : DEnglish(::dj_desc_en_gb)
    {}

    /**
     * @brief Writes a number in words, its hundreds and its last two digits
     *        joined by "and" (D_DESC_EN_AND).
     *
     * @param[in]  _value     the number.
     * @param[in]  _flags     how to write it, D_DESC_EN_*; D_DESC_EN_AND is
     *                        added.
     * @param[in]  _features  the features it agrees with.
     * @param[out] _out       the buffer; cut to _capacity.
     * @param[in]  _capacity  its size, in bytes.
     * @return the length the whole text has, cut or not.
     */
    std::size_t
    number_write(
        const ::dj_desc_number& _value,
        unsigned                _flags,
        ::dj_desc_features      _features,
        char*                   _out,
        std::size_t             _capacity
    ) const D_OVERRIDE
    {
        return DEnglish::number_write(_value,
                                      _flags | D_DESC_EN_AND,
                                      _features,
                                      _out,
                                      _capacity);
    }
};

// English's word is the octets its layout says, and features<lang::english>
// holds them and no more
D_STATIC_ASSERT(sizeof(features<lang::english>) == D_DESC_EN_OCTETS,
                "features<lang::english> holds English's octets, and no more");


//==============================================================================
// 2.  WORDS
//==============================================================================

NS_INTERNAL

    // write_english
    //   struct: d_desc_en_cardinal or _ordinal, as whole_text calls a
    // writer.
    struct write_english
    {
        /**
         * @brief Writes the number's words: d_desc_en_ordinal, or
         *        d_desc_en_cardinal.
         *
         * @param[out] _out       the buffer; cut to _capacity.
         * @param[in]  _capacity  its size, in bytes.
         * @return the length the whole text has, cut or not.
         */
        std::size_t
        operator()(
            char*       _out,
            std::size_t _capacity
        ) const
        {
            return ordinal
                       ? ::d_desc_en_ordinal(value,
                                             flags,
                                             _out,
                                             _capacity)
                       : ::d_desc_en_cardinal(value,
                                              flags,
                                              _out,
                                              _capacity);
        }

        int64_t  value;
        unsigned flags;
        bool     ordinal;
    };

NS_END  // internal

// 2.1    english_cardinal, english_ordinal
//------------------------------------------------------------------------------
/**
 * @brief A number in English words: "twenty-one".
 *
 * @param[in] _value  the number.
 * @param[in] _flags  desc_en.h's D_DESC_EN_*; hyphens by default.
 * @return the words.
 */
inline std::string
english_cardinal(
    int64_t  _value,
    unsigned _flags = D_DESC_EN_HYPHENS
)
{
    internal::write_english writer = { _value, _flags, false };

    return internal::whole_text(writer);
}

/**
 * @brief A number in English ordinal words: "twenty-first".
 *
 * @param[in] _value  the number.
 * @param[in] _flags  desc_en.h's D_DESC_EN_*; hyphens by default.
 * @return the words.
 */
inline std::string
english_ordinal(
    int64_t  _value,
    unsigned _flags = D_DESC_EN_HYPHENS
)
{
    internal::write_english writer = { _value, _flags, true };

    return internal::whole_text(writer);
}

// 2.2    english_article
//------------------------------------------------------------------------------
/**
 * @brief "a" or "an" before a word, by how it is said: "an hour", "a unicorn",
 *        "an SQLite".
 *
 * @param[in] _word   the word.
 * @param[in] _flags  the entry's D_DESC_FLAG_AN, _A or _SPELLED; or 0.
 * @return "a" or "an".
 */
inline std::string
english_article(
    const std::string& _word,
    unsigned           _flags = 0u
)
{
    return std::string(::d_desc_en_article(_word.data(),
                                           _word.size(),
                                           _flags));
}

NS_END  // desc
NS_END  // djinterp

#endif  // D_CFG_DESC_ENGLISH


#endif  // DJINTERP_DESC_EN_HPP
