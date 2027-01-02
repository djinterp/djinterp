/*******************************************************************************
* djinterp [text]                                                 xml_escape.hpp
*
* Any text, written so that XML can hold it and give it back.
*   XML 1.0 has a character for every one of Unicode's but three kinds: the
* control characters, except a tab and the two that end a line; the surrogates;
* and U+FFFE and U+FFFF. It has no other way to write those, and one of them
* ends the reading of the whole document, as a byte that is not UTF-8 does. So
* U+FFFD stands for each, one for each run of bytes that Unicode calls a maximal
* subpart, as in c/text/unicode/utf.h.
*   What XML can hold, a parser may still change. It reads a carriage return as
* a newline wherever it stands, and a tab or a newline in an attribute's value
* as a space. A reference to the character by its number is read as it is, so
* those are written so.
*   The writers of XML in cpp/text and cpp/util/document use this; c/text's do
* the same for themselves.
*
* HOW TO USE
* ----------
*   xml_escape_append(out, text, how) appends a text to a string. `how` says
* where the text goes and what else is to be written as an entity:
*
*     std::string out = "<name title=\"";
*
*     xml::internal::xml_escape_append(out,
*                                      title,
*                                      xml::internal::xml_escape_value);
*     out += "\">";
*     xml::internal::xml_escape_append(out,
*                                      name,
*                                      xml::internal::xml_escape_text);
*     out += "</name>";
*
* OPTIONS
* -------
*   The flags of a call: xml_escape_quote, xml_escape_apostrophe,
* xml_escape_space and xml_escape_bytes.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/xml/xml_escape.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HOW A TEXT IS WRITTEN
    ---------------------
    1.  Flags (internal)
         1.  xml_escape_quote
         2.  xml_escape_apostrophe
         3.  xml_escape_space
         4.  xml_escape_bytes
    2.  The flags of a place (internal)
         1.  xml_escape_text
         2.  xml_escape_value
         3.  xml_escape_anywhere
2.  WRITING
    -------
    1.  One character (internal)
         1.  xml_letter
         2.  xml_entity
    2.  A text (internal)
         1.  xml_escape_append
*/

#ifndef DJINTERP_TEXT_XML_ESCAPE_HPP
#define DJINTERP_TEXT_XML_ESCAPE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP
NS_XML


//==============================================================================
// 1.  HOW A TEXT IS WRITTEN
//==============================================================================

NS_INTERNAL

    // 1.1    Flags (internal)
    //--------------------------------------------------------------------------
    // 1.1.1
    // xml_escape_quote
    //   constant: flag: a double quote is written &quot;.
    D_CONSTEXPR_INLINE_VAR unsigned xml_escape_quote      = 0x1u;

    // 1.1.2
    // xml_escape_apostrophe
    //   constant: flag: an apostrophe is written &apos;.
    D_CONSTEXPR_INLINE_VAR unsigned xml_escape_apostrophe = 0x2u;

    // 1.1.3
    // xml_escape_space
    //   constant: flag: a tab and a newline are written by their numbers, for
    // an attribute's value, in which a parser reads either as a space.
    D_CONSTEXPR_INLINE_VAR unsigned xml_escape_space      = 0x4u;

    // 1.1.4
    // xml_escape_bytes
    //   constant: flag: a byte past ASCII is written as it is, for a document
    // in an encoding other than UTF-8, whose text is in that encoding too.
    D_CONSTEXPR_INLINE_VAR unsigned xml_escape_bytes      = 0x8u;

    // 1.2    The flags of a place (internal)
    //--------------------------------------------------------------------------
    // 1.2.1
    // xml_escape_text
    //   constant: the flags of an element's text.
    D_CONSTEXPR_INLINE_VAR unsigned xml_escape_text     = 0x0u;

    // 1.2.2
    // xml_escape_value
    //   constant: the flags of an attribute's value between double quotes.
    D_CONSTEXPR_INLINE_VAR unsigned xml_escape_value    = xml_escape_quote |
                                                          xml_escape_space;

    // 1.2.3
    // xml_escape_anywhere
    //   constant: the flags of a text that may stand in either, and in a value
    // between single quotes too.
    D_CONSTEXPR_INLINE_VAR unsigned xml_escape_anywhere =
        xml_escape_quote | xml_escape_apostrophe | xml_escape_space;


//==============================================================================
// 2.  WRITING
//==============================================================================

    // 2.1    One character (internal)
    //--------------------------------------------------------------------------
    // 2.1.1
    /**
     * @brief Measures the character past ASCII that a text begins with, and
     *        says whether XML can hold it.
     *
     * @param[in]  _text  the text; its first byte is 0x80 or above.
     * @param[in]  _size  its length, at least 1.
     * @param[out] _held  receives whether the bytes are a character in UTF-8
     *                    that XML has.
     * @return how many bytes the character takes; where they are none, how many
     *         one U+FFFD stands for.
     */
    inline
    std::size_t
    xml_letter(
        const char* _text,
        std::size_t _size,
        bool&       _held
    )
    {
        const unsigned char* const bytes =
            reinterpret_cast<const unsigned char*>(_text);
        const unsigned char lead = bytes[0];
        unsigned char       low  = 0x80u;
        unsigned char       high = 0xBFu;
        std::size_t         need = 0;

        _held = false;

        // how many bytes the lead asks for, and the second's narrower range:
        // no form longer than it need be, no surrogate, none past U+10FFFF
        if ( (lead >= 0xC2u) &&
             (lead <= 0xDFu) )
        {
            need = 2;
        }
        else if ( (lead >= 0xE0u) &&
                  (lead <= 0xEFu) )
        {
            need = 3;
            low  = (lead == 0xE0u) ? 0xA0u : 0x80u;
            high = (lead == 0xEDu) ? 0x9Fu : 0xBFu;
        }
        else if ( (lead >= 0xF0u) &&
                  (lead <= 0xF4u) )
        {
            need = 4;
            low  = (lead == 0xF0u) ? 0x90u : 0x80u;
            high = (lead == 0xF4u) ? 0x8Fu : 0xBFu;
        }
        else
        {
            return 1;
        }

        for (std::size_t at = 1; at < need; ++at)
        {
            // cut short, or a byte out of its range: the run ends before it
            if ( (at >= _size)      ||
                 (bytes[at] < low)  ||
                 (bytes[at] > high) )
            {
                return at;
            }

            low  = 0x80u;
            high = 0xBFu;
        }

        // U+FFFE and U+FFFF are characters of Unicode's, and not of XML's
        _held = ( (lead != 0xEFu)      ||
                  (bytes[1] != 0xBFu)  ||
                  (bytes[2] < 0xBEu) );

        return need;
    }

    // 2.1.2
    /**
     * @brief Says how an ASCII character is written, where it is not written as
     *        it is.
     *
     * @param[in] _c    the character, below 0x80.
     * @param[in] _how  the flags of the place.
     * @return its entity, a reference to it by its number, or U+FFFD where XML
     *         has neither; NULL where it stands as it is.
     */
    inline
    const char*
    xml_entity(
        char     _c,
        unsigned _how
    )
    {
        switch (_c)
        {
            case '&':  return "&amp;";
            case '<':  return "&lt;";
            case '>':  return "&gt;";
            case '\r': return "&#13;";
            case '"':
                return ((_how & xml_escape_quote) != 0u) ? "&quot;" : NULL;
            case '\'':
                return ((_how & xml_escape_apostrophe) != 0u) ? "&apos;"
                                                              : NULL;
            case '\t':
                return ((_how & xml_escape_space) != 0u) ? "&#9;" : NULL;
            case '\n':
                return ((_how & xml_escape_space) != 0u) ? "&#10;" : NULL;
            default:
                break;
        }

        // the other control characters
        return (static_cast<unsigned char>(_c) < 0x20u) ? "\xEF\xBF\xBD" : NULL;
    }

    // 2.2    A text (internal)
    //--------------------------------------------------------------------------
    // 2.2.1
    /**
     * @brief Appends a text, written so that XML can hold it: each run of plain
     *        characters as it is, and each other one as its entity, its number
     *        or U+FFFD.
     *
     * @param[in,out] _out   the string, std::string or one with its append.
     * @param[in]     _text  the text, a string with data and size.
     * @param[in]     _how   the flags of the place it goes to.
     */
    template<typename Out,
             typename Text>
    void
    xml_escape_append(
        Out&        _out,
        const Text& _text,
        unsigned    _how
    )
    {
        const char* const text = _text.data();
        const std::size_t size = _text.size();
        std::size_t       run  = 0;
        std::size_t       at   = 0;

        while (at < size)
        {
            const char  c       = text[at];
            const char* written = NULL;
            std::size_t taken   = 1;

            if (static_cast<unsigned char>(c) < 0x80u)
            {
                written = xml_entity(c,
                                     _how);
            }
            else if ((_how & xml_escape_bytes) == 0u)
            {
                bool held = false;

                taken   = xml_letter(text + at,
                                     size - at,
                                     held);
                written = (held) ? NULL : "\xEF\xBF\xBD";
            }

            // the run so far, then what stands for the character
            if (written)
            {
                _out.append(text + run,
                            at - run);
                _out += written;
                run   = at + taken;
            }

            at += taken;
        }

        _out.append(text + run,
                    size - run);

        return;
    }

NS_END  // internal

NS_END  // xml
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_XML_ESCAPE_HPP
