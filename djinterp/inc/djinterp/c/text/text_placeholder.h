/*******************************************************************************
* djinterp [text]                                             text_placeholder.h
*
* Text with `{key}` placeholders, each replaced by what a caller's lookup
* gives for its key.
*   This is the C++ DTextTemplate's dialect (cpp/text/text_template.hpp) in
* C, and a suite holds the two to one text for any format and lookup:
*     {key}        the lookup's text for `key`
*     { key }      the key without the ASCII whitespace at its ends
*     {{ and }}    a literal `{` and `}`
* A `{` with no `}` after it, and a `}` alone, are literal. The first `}`
* after a `{` closes the key, whatever comes between, so keys do not nest.
* The scan never fails: every format renders.
*   The lookup appends a key's text to the output itself, so a value made on
* demand costs no copy; a key it does not know, it leaves out, and the key
* renders as nothing.
*
* HOW TO USE
* ----------
*   Write a dj_text_placeholder_fn that appends a key's text to a string, and
* render a format with d_text_placeholder_render, or a C string with
* d_text_placeholder_render_z, appending to a string of the caller's.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/text_placeholder.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  dj_text_placeholder_fn
2.  RENDERING
    ---------
    1.  d_text_placeholder_render
    2.  d_text_placeholder_render_z
*/

#ifndef DJINTERP_C_TEXT_PLACEHOLDER_H
#define DJINTERP_C_TEXT_PLACEHOLDER_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"  // framework root
#include "../dstring.h"   // dj_string
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    dj_text_placeholder_fn
//------------------------------------------------------------------------------
// dj_text_placeholder_fn
//   type: a lookup: appends a key's text to the output, or nothing for a key
// it does not know; 1, or 0 when memory could not be had.
typedef int32_t (*dj_text_placeholder_fn)(void*             _context,
                                          const char*       _key,
                                          size_t            _length,
                                          struct dj_string* _out);


//==============================================================================
// 2.  RENDERING
//==============================================================================

// 2.1    d_text_placeholder_render
//------------------------------------------------------------------------------
/**
 * @brief Renders a format, its placeholders replaced through the lookup, and
 *        appends the text to a string.
 *
 * @param[in]     _format   the format; NULL reads as empty.
 * @param[in]     _length   its length in bytes.
 * @param[in]     _lookup   the lookup; NULL renders every key as nothing.
 * @param[in]     _context  what the lookup is given.
 * @param[in,out] _out      the string.
 *
 * @return 1, or 0 when `_out` is NULL, memory could not be had, or the
 *         lookup failed.
 */
int32_t
d_text_placeholder_render(
    const char*            _format,
    size_t                 _length,
    dj_text_placeholder_fn _lookup,
    void*                  _context,
    struct dj_string*      _out
);

// 2.2    d_text_placeholder_render_z
//------------------------------------------------------------------------------
/**
 * @brief d_text_placeholder_render for a C string.
 *
 * @param[in]     _format   the format, terminated; NULL reads as empty.
 * @param[in]     _lookup   the lookup; NULL renders every key as nothing.
 * @param[in]     _context  what the lookup is given.
 * @param[in,out] _out      the string.
 *
 * @return as d_text_placeholder_render.
 */
int32_t
d_text_placeholder_render_z(
    const char*            _format,
    dj_text_placeholder_fn _lookup,
    void*                  _context,
    struct dj_string*      _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_PLACEHOLDER_H
