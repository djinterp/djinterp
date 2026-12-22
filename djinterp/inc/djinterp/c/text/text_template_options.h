/*******************************************************************************
* djinterp [text]                                        text_template_options.h
*
* A text template's list options: how a list binding renders its items, which
* a caller fills in and hands to d_text_template_bind_list (text_template.h).
*   ZERO IS THE DEFAULT. A zeroed struct, or NULL in its place, writes no
* separator, an empty string for no items, and _number from 1, padded with
* '0' to the digit width of the count.
*   THE BINDING KEEPS ITS OWN COPY, strings and all, so the caller's struct
* and its strings need not outlive the call.
*
* HOW TO USE
* ----------
*     struct dj_text_template_list_options options = { 0 };
*     options.separator  = ", ";
*     options.empty_text = "(none)";
*   then hand them to d_text_template_bind_list.
*
* OPTIONS
* -------
*   struct dj_text_template_list_options: separator, empty_text,
* number_pad_width, number_pad_char and number_from_zero.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/text_template_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LIST OPTIONS
    ------------
    1.  dj_text_template_list_options
*/

#ifndef DJINTERP_C_TEXT_TEMPLATE_OPTIONS_H
#define DJINTERP_C_TEXT_TEMPLATE_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"  // framework root


//==============================================================================
// 1.  LIST OPTIONS
//==============================================================================

// 1.1    dj_text_template_list_options
//------------------------------------------------------------------------------
// dj_text_template_list_options
//   struct: configuration for list binding rendering behavior. Passed to
// `d_text_template_bind_list()`. All fields have sensible defaults when
// the struct is zero-initialized or when NULL is passed as the options
// parameter.
//
// Default behavior (NULL or zero-initialized):
//   - no separator between items
//   - empty string when count is 0
//   - _number starts at 1 (1-based)
//   - _number is zero-padded to the digit width of count
//   - pad character is '0'
struct dj_text_template_list_options
{
    // string inserted between consecutive rendered items; NULL or empty
    // string means no separator is inserted
    const char* separator;

    // string rendered when the item count is 0; NULL means empty string;
    // this allows displaying "(no items)" or similar placeholder text
    // without requiring a conditional wrapper in the calling code
    const char* empty_text;

    // minimum width for the _number auto-key; 0 means auto-detect from
    // the digit width of count (e.g., count=21 gives width 2, so _number
    // is "01", "02", ... "21"); a fixed value overrides this
    size_t      number_pad_width;

    // character used for padding _number; default (when zero) is '0';
    // common alternatives: ' ' for space-padded numbers
    char        number_pad_char;

    // when true, _number starts at 0 instead of 1; _index is always
    // 0-based regardless of this setting; default (false) gives 1-based
    // numbering which is typical for display purposes
    bool        number_from_zero;
};


#endif  // DJINTERP_C_TEXT_TEMPLATE_OPTIONS_H
