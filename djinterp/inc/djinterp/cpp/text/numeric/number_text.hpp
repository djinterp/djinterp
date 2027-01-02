/*******************************************************************************
* djinterp [text]                                                number_text.hpp
*
* Numbers as a reader is shown them, as a function:
* c/text/numeric/number_text.h's.
*   A DNumberText is a dj_number_text with nothing added; its words outlive it.
*
* HOW TO USE
* ----------
*     DNumberText how(1, "km");
*
*     how.group = ",";
*     how(1234.5);          // "1,234.5 km"
*     how.brief(12900.0);   // "12.9K"
*
* OPTIONS
* -------
*   A DNumberText's fields.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the text folder's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/numeric/number_text.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NUMBERS
    -------
    1.  The type
         1.  DNumberText
*/

#ifndef DJINTERP_TEXT_NUMERIC_NUMBER_TEXT_HPP
#define DJINTERP_TEXT_NUMERIC_NUMBER_TEXT_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"                     // framework root
#include "../../../c/text/numeric/number_text.h"  // dj_number_text
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string


NS_DJINTERP


//==============================================================================
// 1.  NUMBERS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DNumberText
//   struct: how a number is shown: the C one, which can be asked for the text.
struct DNumberText : public ::dj_number_text
{
    /**
     * @brief Shows a number with so many decimals, a full stop before them, and
     *        a unit after it.
     *
     * @param[in] _precision  how many decimals.
     * @param[in] _unit       the unit, which outlives it; "" for none.
     */
    explicit
    DNumberText(
        int         _precision = 3,
        const char* _unit      = ""
    ) D_NOEXCEPT
        : ::dj_number_text(::d_number_text_plain())
    {
        precision = _precision;
        unit      = _unit;
    }

    /**
     * @brief Takes the C face's.
     *
     * @param[in] _of  it.
     */
    DNumberText(
        const ::dj_number_text& _of
    ) D_NOEXCEPT
        : ::dj_number_text(_of)
    {}

    /**
     * @brief A number as it is shown.
     *
     * @param[in] _value  the number.
     * @return the text.
     */
    D_NODISCARD
    std::string operator()(
        double _value
    ) const
    {
        char              text[D_NUMBER_TEXT_MAX];  // filled before it is read
        const std::size_t size = ::d_number_text_write(this,
                                                       _value,
                                                       text);

        return std::string(text,
                           size);
    }

    /**
     * @brief A whole number, however large, with every digit it has.
     *
     * @param[in] _value  the number.
     * @return the text.
     */
    D_NODISCARD
    std::string whole(
        re_std::int64_t _value
    ) const
    {
        char              text[D_NUMBER_TEXT_MAX];  // filled before it is read
        const std::size_t size = ::d_number_text_write_integer(this,
                                                               _value,
                                                               text);

        return std::string(text,
                           size);
    }

    /**
     * @brief A number in a few letters, with no unit: three figures of a large
     *        one.
     *
     * @param[in] _value  the number.
     * @param[in] _words  the words for a large one: K, M and B.
     * @return the text.
     */
    D_NODISCARD
    std::string brief(
        double                   _value,
        const ::dj_number_large& _words = ::d_number_large_plain()
    ) const
    {
        char              text[D_NUMBER_TEXT_MAX];  // filled before it is read
        const std::size_t size = ::d_number_text_write_short(this,
                                                             &_words,
                                                             _value,
                                                             text);

        return std::string(text,
                           size);
    }
};

D_STATIC_ASSERT((sizeof(DNumberText) == sizeof( ::dj_number_text)),
                "a DNumberText is the C struct and adds nothing to it");

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEXT_NUMERIC_NUMBER_TEXT_HPP
