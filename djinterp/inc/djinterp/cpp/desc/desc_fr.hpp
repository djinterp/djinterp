/*******************************************************************************
* djinterp [desc]                                                    desc_fr.hpp
*
*   French in C++ (DS120): DFrench, the language as an object, and its number
* words as std::string. As desc_en.hpp is English's, so this is French's: the
* C language (desc_fr.h) is the language, and the class the shape it takes in
* C++, whose hooks are C's. features<lang::french> holds the octets French's
* word needs, which its layout says, in the narrowest word that holds them.
*
* HOW TO USE
* ----------
*   DFrench french_language; DSession session(french_language) - or DSession
* session(french()), the C language itself. french_cardinal(21) is "vingt et
* un", french_cardinal(21, true) "vingt et une"; french_ordinal(21) is "vingt
* et unième".
*
* OPTIONS
* -------
*   The gender of french_cardinal and french_ordinal: masculine by default.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_FRENCH builds the language; without it this header declares
* nothing. C++98 or later.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/desc_fr.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE LANGUAGE
    ------------
    1.  french
    2.  DFrench
2.  WORDS
    -----
    1.  french_cardinal
        french_ordinal
*/

#ifndef DJINTERP_DESC_FR_HPP
#define DJINTERP_DESC_FR_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "./desc_common.hpp"           // NS_DESC, whole_text
#include "./desc_language.hpp"         // DLanguage
#include "./desc_features.hpp"         // features
#include "./desc_fr_grammar.hpp"       // fr::*, French's constructions
#include "../../c/desc/desc_fr.h"      // French, in C
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // int64_t

#if D_CFG_DESC_FRENCH


NS_DJINTERP
NS_DESC


//==============================================================================
// 1.  THE LANGUAGE
//==============================================================================

// 1.1    french
//------------------------------------------------------------------------------
/**
 * @brief French, the C language (DS120).
 *
 * @return dj_desc_fr.
 */
inline const ::dj_desc_language&
french() D_NOEXCEPT
{
    return ::dj_desc_fr;
}

// 1.2    DFrench
//------------------------------------------------------------------------------
// DFrench
//   class: French as a language object, hook for hook its own.
class DFrench : public DLanguage
{
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DFrench, DLanguage)

public:
    /**
     * @brief French, its hooks C's (dj_desc_fr).
     */
    DFrench()
        : DLanguage(::dj_desc_fr)
    {}
};

// French's word is the octets its layout says (three), and
// features<lang::french> holds them in the narrowest word that does (four)
D_STATIC_ASSERT( (sizeof(features<lang::french>) >= D_DESC_FR_OCTETS) &&
                 (sizeof(features<lang::french>) ==
                  sizeof(language_traits<lang::french>::storage)),
                "features<lang::french> holds French's octets, in the "
                "narrowest word that does");


//==============================================================================
// 2.  WORDS
//==============================================================================

NS_INTERNAL

    // write_french
    //   struct: d_desc_fr_cardinal or _ordinal, as whole_text calls a writer.
    struct write_french
    {
        /**
         * @brief Writes the number as asked.
         *
         * @param[out] _out       where to write.
         * @param[in]  _capacity  _out's size.
         * @return the length the whole text has.
         */
        std::size_t
        operator()(
            char*       _out,
            std::size_t _capacity
        ) const
        {
            return ordinal
                       ? ::d_desc_fr_ordinal(value,
                                             feminine ? 1 : 0,
                                             _out,
                                             _capacity)
                       : ::d_desc_fr_cardinal(value,
                                              feminine ? 1 : 0,
                                              _out,
                                              _capacity);
        }

        int64_t value;
        bool    feminine;
        bool    ordinal;
    };

NS_END  // internal

// 2.1    french_cardinal, french_ordinal
//------------------------------------------------------------------------------
/**
 * @brief A whole number's cardinal in French words: "vingt et un", "vingt et
 *        une" for the feminine.
 *
 * @param[in] _value     the number.
 * @param[in] _feminine  true for the feminine.
 * @return the words.
 */
inline std::string
french_cardinal(
    int64_t _value,
    bool    _feminine = false
)
{
    internal::write_french writer = { _value, _feminine, false };

    return internal::whole_text(writer);
}

/**
 * @brief A whole number's ordinal in French words: "premier" (or "première"),
 *        "vingt et unième".
 *
 * @param[in] _value     the number.
 * @param[in] _feminine  true for the feminine.
 * @return the words.
 */
inline std::string
french_ordinal(
    int64_t _value,
    bool    _feminine = false
)
{
    internal::write_french writer = { _value, _feminine, true };

    return internal::whole_text(writer);
}

NS_END  // desc
NS_END  // djinterp

#endif  // D_CFG_DESC_FRENCH


#endif  // DJINTERP_DESC_FR_HPP
