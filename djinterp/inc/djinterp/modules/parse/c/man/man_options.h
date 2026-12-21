/*******************************************************************************
* djinterp [parse.man]                                             man_options.h
*
* The man-page renderer's options: a run's choices, which a caller fills in
* from their defaults and hands to each of the renderer's readers (man.h).
*   HOW CODE SPANS ARE READ. Each code span of the prose is read for its kind
* by its form, by its mark (Pandoc's attribute: `--output`{.opt}), as an
* option where it begins with -, or not at all; forms and marks may be read
* together, so that a mark settles what a form leaves open (HELP_JSON.md,
* code spans). The knob D_CFG_PARSE_MAN_SPANS is the default; a page's
* manifest entry and a run's option choose again.
*   THE PAGE'S HEAD. Its section, its date as written on it, and its
* operating system line; an mdoc page keeps its own where it gives them.
*
* HOW TO USE
* ----------
*     struct dj_parse_man_options options;
*     d_parse_man_options_init(&options);
*     options.spans = D_PARSE_MAN_SPANS_FORMS | D_PARSE_MAN_SPANS_MARKUP;
*   then hand them to d_parse_man_page_from_help or
* d_parse_man_page_from_mdoc.
*
* OPTIONS
* -------
*   dj_parse_man_options: spans, section, date and os.
* d_parse_man_options_init gives the knob's spans, section 1, no date, and
* the description's operating system line.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_MAN_SPANS is how code spans are read by default; the struct
* and its init are compiled where D_CFG_PARSE_MAN compiles the renderer.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/man/man_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Span modes
2.  TYPES
    -----
    1.  dj_parse_man_options
3.  OPERATIONS
    ----------
    1.  Defaults
*/

#ifndef DJINTERP_C_PARSE_MAN_OPTIONS_H
#define DJINTERP_C_PARSE_MAN_OPTIONS_H 1

// djinterp
#include "../../../../c/djinterp.h"    // framework root
#include "../../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_MAN
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint8_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Span modes
//------------------------------------------------------------------------------
// Span modes
//   constant: how a code span's kind is read; FORMS and MARKUP may be on
// together, so that a mark settles what a form leaves open.
// D_PARSE_MAN_SPANS_OFF
//   constant: never: every span is plain.
#define D_PARSE_MAN_SPANS_OFF      0x00u
// D_PARSE_MAN_SPANS_FORMS
//   constant: by its form, as HELP_JSON.md's table gives it.
#define D_PARSE_MAN_SPANS_FORMS    0x01u
// D_PARSE_MAN_SPANS_MARKUP
//   constant: by its mark, Pandoc's attribute after the span.
#define D_PARSE_MAN_SPANS_MARKUP   0x02u
// D_PARSE_MAN_SPANS_OPTIONS
//   constant: as an option where it begins with -, otherwise plain.
#define D_PARSE_MAN_SPANS_OPTIONS  0x04u

#if (D_INTERNAL_PARSE_MAN == 1)


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    dj_parse_man_options
//------------------------------------------------------------------------------
// dj_parse_man_options
//   struct: a run's choices. `spans`: D_PARSE_MAN_SPANS_* bits. `section`:
// the page's section, 1 to 9; 0 for 1. `date`: the page's date as written on
// it ("December 20, 2026"); NULL for none. `os`: the operating system line;
// NULL for the program and its version, as the description gives them.
struct dj_parse_man_options
{
    unsigned    spans;
    uint8_t     section;
    uint8_t     reserved[3];
    const char* date;
    const char* os;
};


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

// 3.1    Defaults
//------------------------------------------------------------------------------
/**
 * @brief A run's choices at their defaults: spans read as
 *        D_CFG_PARSE_MAN_SPANS says, section 1, no date, the description's
 *        operating system line.
 *
 * @param[out] _options  the choices.
 */
void
d_parse_man_options_init(
    struct dj_parse_man_options* _options
);

#endif  // D_INTERNAL_PARSE_MAN

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_MAN_OPTIONS_H
