/*******************************************************************************
* djinterp [text]                                                   text_align.h
*
* How a line of text sits across the width it is given: at the left, centred,
* at the right, or justified to fill it.
*   The values are cpp/text/text_align.hpp's DTextAlignment, in its order, so a
* caller bridging C and C++ casts between the two; a static assertion in each
* tier's code that crosses them is what keeps that true. Justify spreads the
* words of every line but a paragraph's last; where a line has one word, or
* its words already fill the width, it falls back to the left.
*
* HOW TO USE
* ----------
*   Include it where text is placed in a width: a layout stores an enum
* dj_text_align, d_text_align_is_valid checks one that came from outside, and
* d_text_align_name gives its name for messages and output.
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
* path:      /inc/djinterp/c/text/text_align.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  dj_text_align
2.  OPERATIONS
    ----------
    1.  d_text_align_is_valid
    2.  d_text_align_name
*/

#ifndef DJINTERP_C_TEXT_ALIGN_H
#define DJINTERP_C_TEXT_ALIGN_H 1

// djinterp
#include "../djinterp.h"  // framework root
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    dj_text_align
//------------------------------------------------------------------------------
// dj_text_align
//   enum: where a line sits across its width. Values are DTextAlignment's.
enum dj_text_align
{
    D_TEXT_ALIGN_LEFT    = 0,
    D_TEXT_ALIGN_CENTER  = 1,
    D_TEXT_ALIGN_RIGHT   = 2,
    D_TEXT_ALIGN_JUSTIFY = 3,
    D_TEXT_ALIGN_COUNT   = 4
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    d_text_align_is_valid
//------------------------------------------------------------------------------
/**
 * @brief Tells whether a value names an alignment; it cannot fail.
 *
 * @param[in] _align  the value, as an enum dj_text_align is stored.
 *
 * @return 1 when it is one of the four alignments, and 0 otherwise.
 */
D_INLINE int32_t
d_text_align_is_valid(
    int32_t _align
)
{
    return ( (_align >= (int32_t)D_TEXT_ALIGN_LEFT) &&
             (_align < (int32_t)D_TEXT_ALIGN_COUNT) ) ? 1 : 0;
}

// 2.2    d_text_align_name
//------------------------------------------------------------------------------
/**
 * @brief Names an alignment, for messages and logs; it cannot fail.
 *
 * @param[in] _align  the value, as an enum dj_text_align is stored.
 *
 * @return "left", "center", "right" or "justify", or "unknown" for a value
 *         that names none of them.
 */
D_INLINE const char*
d_text_align_name(
    int32_t _align
)
{
    static const char* const names[] =
    {
        "left",
        "center",
        "right",
        "justify"
    };

    return d_text_align_is_valid(_align) ? names[_align] : "unknown";
}

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_ALIGN_H
