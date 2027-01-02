/*******************************************************************************
* djinterp [text]                                                 xml_internal.h
*
* Private to the sources that write XML: what stands for a letter that XML does
* not have, or that a parser would give back as another.
*   XML 1.0 has no letter for the control characters but a tab and the two that
* end a line, nor for U+FFFE and U+FFFF, and no way to write them by a number.
* One of them ends the reading of the whole document, as a byte that is not
* UTF-8 does, so that U+FFFD stands for each.
*   The three it has are read otherwise where they stand as they are: a carriage
* return becomes a newline anywhere, and in an attribute's value a tab and a
* newline each become a space. By its number each is read as it is.
*   The C++'s are in inc/djinterp/cpp/text/xml/xml_escape.hpp.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/xml_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_C_TEXT_XML_INTERNAL_H
#define DJINTERP_C_TEXT_XML_INTERNAL_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"          // framework root
#include "../../../../inc/djinterp/c/text/unicode/utf.h"  // d_utf8_decode_ex
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


/**
 * @brief Gives what stands for a letter in XML; it cannot fail. The characters
 *        that have entities are the caller's to know.
 *
 * @param[in]  _text   the text; its first letter is the one asked about.
 * @param[in]  _left   its length, at least 1.
 * @param[in]  _value  whether it goes into an attribute's value.
 * @param[out] _taken  receives how many of its bytes the letter is, or how many
 *                     that are not UTF-8 are answered for at once.
 * @return a reference to it by its number, U+FFFD, or NULL for a letter that is
 *         written as it is.
 */
static inline
const char*
d_internal_xml_letter(
    const char* _text,
    size_t      _left,
    bool        _value,
    size_t*     _taken
)
{
    uint32_t letter = 0u;

    // U+FFFD for bytes that are not UTF-8
    *_taken = d_utf8_decode_ex(_text,
                               _left,
                               D_UTF_REPLACE,
                               &letter);

    switch (letter)
    {
        case 0x09u:
            return (_value) ? "&#9;" : NULL;

        case 0x0Au:
            return (_value) ? "&#10;" : NULL;

        case 0x0Du:
            return "&#13;";

        case D_UTF_REPLACEMENT_CHARACTER:
        case 0xFFFEu:
        case 0xFFFFu:
            return "\xEF\xBF\xBD";

        default:
            return (letter < 0x20u) ? "\xEF\xBF\xBD" : NULL;
    }
}


#endif  // DJINTERP_C_TEXT_XML_INTERNAL_H
