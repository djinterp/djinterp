/*******************************************************************************
* djinterp [text]                                                  text_region.h
*
*   Text region: a part of a text that a program keeps, between two markers.
*   A region is the lines between a begin marker and an end marker, each an
* HTML comment alone on its line, at the text's top level:
*       <!-- dawk:begin NAME -->
*       the region's text
*       <!-- dawk:end NAME -->
* A program that makes a page writes what it makes as a region, so that a
* later run finds the region and remakes it, and the text written by hand
* around it survives. dawk's wiki documents and wiki host keep the pages
* they make so (dwiki). Regions don't nest.
*   A region's name is one word, compared byte for byte: at least one byte,
* none of them a space, a tab, a CR, an LF or `>`, with no `--` in it, and
* not ending in `-`, so that its marker is a comment that ends where it
* should and reads back as written. d_text_region_name_ok is that rule; the
* writers here, dawk's reader and any later reader all ask it.
*   This writes markers and regions. Reading them needs a reader of the
* markup, to know a comment at the top level from one inside a block, so it
* stays with dwiki until the parse tier reads markup.
*
* HOW TO USE
* ----------
*     size_t length = 0;
*     char*  region = d_text_region_write("api", 3, text, strlen(text),
*                                         &length);
*     if (region)
*     {
*         ... put the region's `length` bytes in the page ...
*         free(region);
*     }
* or, into a buffer of the caller's, a marker at a time:
*     const size_t n = d_text_region_begin("api", 3, NULL, 0);  // its size
*     ... make room for n + 1 bytes at `at` ...
*     d_text_region_begin("api", 3, at, n + 1);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The markers' words, D_TEXT_REGION_BEGIN
* and D_TEXT_REGION_END, are the format's, not a setting.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/text_region.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  The markers' words
         1.  D_TEXT_REGION_BEGIN
         2.  D_TEXT_REGION_END
2.  OPERATIONS
    ----------
    1.  Names
    2.  Markers
    3.  Regions
*/

#ifndef DJINTERP_C_TEXT_REGION_H
#define DJINTERP_C_TEXT_REGION_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    The markers' words
//------------------------------------------------------------------------------
// 1.1.1
// D_TEXT_REGION_BEGIN
//   constant: the word a begin marker says before the name.
#define D_TEXT_REGION_BEGIN "dawk:begin"

// 1.1.2
// D_TEXT_REGION_END
//   constant: the word an end marker says before the name.
#define D_TEXT_REGION_END   "dawk:end"


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Names
//------------------------------------------------------------------------------
/**
 * @brief Whether `_length` bytes from `_name` make a region's name: at least
 *        one byte, none of them a space, a tab, a CR, an LF, `>` or NUL, no
 *        `--`, and no `-` last.
 *
 * @param[in] _name    the name's first byte; NULL is no name.
 * @param[in] _length  its bytes.
 * @return `true` if it is a name a marker can hold.
 */
bool
d_text_region_name_ok(
    const char* _name,
    size_t      _length
);

// 2.2    Markers
//------------------------------------------------------------------------------
// d_text_region_begin and d_text_region_end write a marker and its line ending
// - "<!-- dawk:begin NAME -->\n" and "<!-- dawk:end NAME -->\n" - as snprintf
// writes: into `_out`, terminated, when `_capacity` holds it and its
// terminator, and otherwise nothing; `_out` may be NULL when `_capacity` is
// zero. Each gives the marker's length, without the terminator, whether or not
// it was written, and 0 for a name d_text_region_name_ok refuses.
/**
 * @brief Writes a region's begin marker and its line ending, "<!-- dawk:begin
 *        NAME -->\n".
 *
 * @param[in]  _name      the region's name.
 * @param[in]  _length    its length in bytes.
 * @param[out] _out       the buffer; may be NULL when _capacity is 0.
 * @param[in]  _capacity  its size in bytes.
 * @return the marker's length, without the terminator, whether or not it was
 *         written; 0 for a name d_text_region_name_ok refuses.
 */
size_t
d_text_region_begin(
    const char* _name,
    size_t      _length,
    char*       _out,
    size_t      _capacity
);

/**
 * @brief Writes a region's end marker and its line ending, "<!-- dawk:end NAME
 *        -->\n".
 *
 * @param[in]  _name      the region's name.
 * @param[in]  _length    its length in bytes.
 * @param[out] _out       the buffer; may be NULL when _capacity is 0.
 * @param[in]  _capacity  its size in bytes.
 * @return as d_text_region_begin.
 */
size_t
d_text_region_end(
    const char* _name,
    size_t      _length,
    char*       _out,
    size_t      _capacity
);

// 2.3    Regions
//------------------------------------------------------------------------------
/**
 * @brief Writes a whole region: its begin marker, the text, a line ending
 *        if the text has some and doesn't end with one, and its end marker.
 *
 *        The text is written as it is: it is the caller's markup, and a
 *        line in it that reads as a marker would end the region early, so
 *        a caller that cannot rule that out writes its text escaped.
 *
 * @param[in]  _name         the region's name.
 * @param[in]  _name_length  its bytes.
 * @param[in]  _text         the region's text; NULL when `_text_length` is 0.
 * @param[in]  _text_length  its bytes.
 * @param[out] _out_length   receives the region's length; 0 when there is none.
 *                           May be NULL.
 * @return the region, terminated, for the caller to free; NULL for a name
 *         d_text_region_name_ok refuses, NULL text with a length, or no
 *         memory, which includes a region too long for a size_t.
 */
char*
d_text_region_write(
    const char* _name,
    size_t      _name_length,
    const char* _text,
    size_t      _text_length,
    size_t*     _out_length
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_REGION_H
