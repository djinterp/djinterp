/*******************************************************************************
* djinterp [text]                                                    text_wrap.h
*
* Plain text wrapped to a width, and indented a line at a time.
*   d_text_next_word reads a line a word at a time, as C++'s `>>` reads one:
* the run of bytes up to one of the C locale's six spaces, the spaces before it
* skipped. d_text_wrap_words writes a line's words rejoined by single spaces,
* starting a new line, after the indent, before a word that would carry the
* line past the width; the width counts the words and their spaces, not the
* indent, as CLI11 wraps a description. d_text_indent writes the indent before
* each line of a text that is not empty, as CLI11's indent_block does.
*   Each writes through a struct dj_pack_sink, so text can be printed,
* captured or measured. The width is in bytes: a terminal's columns are as
* many only for ASCII.
*
* HOW TO USE
* ----------
*   Write a paragraph a line at a time, its lines after the first indented:
*         d_text_wrap_words(sink, line, 60u, 4u);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A width and an indent
* are each call's own.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/text_wrap.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WORDS
    -----
2.  WRAPPING AND INDENTING
    ----------------------
*/

#ifndef DJINTERP_C_TEXT_WRAP_H
#define DJINTERP_C_TEXT_WRAP_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"           // framework root
#include "../util/sink_common.h"  // dj_pack_text, dj_pack_sink


//   C linkage for everything below, so that C and C++ see one set of names.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  WORDS
//==============================================================================

/**
 * @brief Reads the next word of a line.
 *
 * @param[in]     _line  the line.
 * @param[in,out] _at    where to read from; moved past the word.
 * @return the word: the run of bytes up to one of the C locale's six spaces,
 *         the spaces before it skipped; an empty span when none is left.
 */
struct dj_pack_text
d_text_next_word(
    struct dj_pack_text _line,
    size_t*             _at
);


//==============================================================================
// 2.  WRAPPING AND INDENTING
//==============================================================================

/**
 * @brief Writes a line's words wrapped to a width.
 *
 * @note The words are rejoined by single spaces; before a word that would
 *       carry the line past `_width`, a line feed and `_indent` spaces start
 *       another. A word longer than the width stands alone on its line. The
 *       first line's indent is the caller's, written before the call.
 *
 * @param[in] _sink    the sink.
 * @param[in] _line    the line; its own line feeds are spaces between words.
 * @param[in] _width   the most bytes of words and spaces a line holds.
 * @param[in] _indent  the spaces before each line after the first.
 * @return true when the sink took every byte; false when it refused one,
 *         after which nothing more was written.
 */
bool
d_text_wrap_words(
    struct dj_pack_sink _sink,
    struct dj_pack_text _line,
    size_t              _width,
    size_t              _indent
);

/**
 * @brief Writes a text with an indent before each of its lines that is not
 *        empty.
 *
 * @param[in] _sink    the sink.
 * @param[in] _text    the text; its lines end at line feeds, which are kept.
 * @param[in] _indent  the spaces before each line that holds a byte.
 * @return true when the sink took every byte; false when it refused one.
 */
bool
d_text_indent(
    struct dj_pack_sink _sink,
    struct dj_pack_text _text,
    size_t              _indent
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_WRAP_H
