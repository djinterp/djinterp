/*******************************************************************************
* djinterp [text]                                           cfg_ostream_format.h
*
* Configuration for formatted output onto a stream (c/text/ostream_format.h):
* how a double is formatted in a locale of the caller's choosing, without
* touching the program's locale.
*
*   targets:  c/text/ostream_format.c -> D_INTERNAL_OSTREAM_FORMAT_LOCALE,
*                                        d_ostream_grouping_init
*   requires: cfg_common.h (helpers, D_CFG_TESTING)
*
*   A locale per call, where the platform has one. snprintf takes its decimal
* point from the locale, and setlocale changes the locale for every thread at
* once, so a double formatted while another thread calls setlocale can come out
* in either locale. A locale object used for one call - POSIX 2008's newlocale
* and uselocale, or the Windows CRT's _create_locale and _snprintf_s_l - is
* unaffected by setlocale, and also lets a caller write a double for people in a
* locale the program never set (stream 2). Where the platform has neither, the
* stream formats in the program's locale and rewrites its decimal point to '.',
* as it always has: the C form is still right, but races with setlocale, and a
* named locale cannot be made.
*
*   The knob chooses the mechanism, not the locale. A double for machines is
* written in the C form under every setting (the decimal-point ruling, stream
* 1): a knob that changed it would break every PDF, JSON and CSV the build
* writes. The locale for people is chosen per call, at run time, with a
* dj_ostream_locale.
*
*   AUTO is decided by what ostream_format.c sees. It asks for POSIX 2008
* itself, and takes POSIX where <locale.h> then declares newlocale (keyed on
* LC_NUMERIC_MASK, not on the _l functions, which musl lacks), WINDOWS under the
* Microsoft CRT, and REWRITE otherwise. A pinned mechanism the target cannot
* supply is a build error: a silent downgrade would ship a binary without the
* behaviour it was pinned for.
*
*   Grouping's default is a record's. A template's "L" form takes its separators
* from a dj_ostream_grouping the caller hands to the run; with none, from these
* three knobs, which d_ostream_grouping_init copies. A program that wants the
* reader's convention fills a record from the C library's locale at run time
* instead (d_ostream_grouping_from_locale).
*
* HOW TO USE
* ----------
*   Define a knob before the first header that reads it is included, or on the
* compiler's command line:
* -DD_CFG_OSTREAM_FORMAT_LOCALE=D_CFG_OSTREAM_FORMAT_LOCALE_REWRITE, say. Each
* is checked here, and a value out of range stops the build with its #error.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The locale for people is
* chosen per call (a dj_ostream_locale), and the grouping per run (a
* dj_ostream_grouping).
*
* CONFIGURATION
* -------------
*   The D_CFG_OSTREAM_FORMAT_* knobs, each described where it is defined: the
* locale's mechanism (automatic, the default, or rewriting, POSIX's or
* Windows'), and the default grouping record (the point, the separator and the
* group sizes).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/text/cfg_ostream_format.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  Locale mechanism
         1.  D_CFG_OSTREAM_FORMAT_LOCALE_AUTO
         2.  D_CFG_OSTREAM_FORMAT_LOCALE_REWRITE
         3.  D_CFG_OSTREAM_FORMAT_LOCALE_POSIX
         4.  D_CFG_OSTREAM_FORMAT_LOCALE_WINDOWS
         5.  D_CFG_OSTREAM_FORMAT_LOCALE
    2.  Grouping's default
         1.  D_CFG_OSTREAM_FORMAT_POINT
         2.  D_CFG_OSTREAM_FORMAT_SEPARATOR
         3.  D_CFG_OSTREAM_FORMAT_SIZES
2.  VALIDATION
    ----------
    1.  Literals and ranges
*/

#ifndef DJINTERP_CONFIG_C_TEXT_CFG_OSTREAM_FORMAT_H
#define DJINTERP_CONFIG_C_TEXT_CFG_OSTREAM_FORMAT_H 1

// djinterp
#include "../../cfg_common.h"  // the root, first: overrides, D_CFG_NORM,
                               // D_CFG_IS_INT_LITERAL


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    Locale mechanism
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_OSTREAM_FORMAT_LOCALE_AUTO
//   constant: mechanism selector: the best the target has (the default).
#define D_CFG_OSTREAM_FORMAT_LOCALE_AUTO     0

// 1.1.2
// D_CFG_OSTREAM_FORMAT_LOCALE_REWRITE
//   constant: mechanism selector: no locale objects; the program's locale,
// its decimal point rewritten to '.'. Named locales cannot be made.
#define D_CFG_OSTREAM_FORMAT_LOCALE_REWRITE  1

// 1.1.3
// D_CFG_OSTREAM_FORMAT_LOCALE_POSIX
//   constant: mechanism selector: newlocale, uselocale and freelocale (POSIX
// 2008); on NetBSD, which has no uselocale, its snprintf_l and localeconv_l in
// that one's place.
#define D_CFG_OSTREAM_FORMAT_LOCALE_POSIX    2

// 1.1.4
// D_CFG_OSTREAM_FORMAT_LOCALE_WINDOWS
//   constant: mechanism selector: _create_locale, _snprintf_s_l and
// _free_locale (the Microsoft CRT).
#define D_CFG_OSTREAM_FORMAT_LOCALE_WINDOWS  3

// 1.1.5
// D_CFG_OSTREAM_FORMAT_LOCALE
//   knob: how a double is formatted in a locale; one of the selectors above.
#ifndef D_CFG_OSTREAM_FORMAT_LOCALE
    #define D_CFG_OSTREAM_FORMAT_LOCALE D_CFG_OSTREAM_FORMAT_LOCALE_AUTO
#endif  // D_CFG_OSTREAM_FORMAT_LOCALE

// 1.2    Grouping's default
//------------------------------------------------------------------------------
//   Each is a string literal of at most seven bytes of UTF-8, as
// d_ostream_grouping_set takes them; ostream_format.c refuses a longer one
// when it compiles, and the stream's suite checks the rest of the rule.

// 1.2.1
// D_CFG_OSTREAM_FORMAT_POINT
//   knob: the default record's decimal point. Not empty.
#ifndef D_CFG_OSTREAM_FORMAT_POINT
    #define D_CFG_OSTREAM_FORMAT_POINT "."
#endif  // D_CFG_OSTREAM_FORMAT_POINT

// 1.2.2
// D_CFG_OSTREAM_FORMAT_SEPARATOR
//   knob: the default record's separator between groups of digits; "" for
// none.
#ifndef D_CFG_OSTREAM_FORMAT_SEPARATOR
    #define D_CFG_OSTREAM_FORMAT_SEPARATOR ","
#endif  // D_CFG_OSTREAM_FORMAT_SEPARATOR

// 1.2.3
// D_CFG_OSTREAM_FORMAT_SIZES
//   knob: the default record's groups' sizes, as the C library writes them:
// "\3" for threes, "\3\2" for India's three, then twos; "" for none.
#ifndef D_CFG_OSTREAM_FORMAT_SIZES
    #define D_CFG_OSTREAM_FORMAT_SIZES "\3"
#endif  // D_CFG_OSTREAM_FORMAT_SIZES


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Literals and ranges
//------------------------------------------------------------------------------
// Whether the target supplies a pinned mechanism is checked where it is used,
// in c/text/ostream_format.c, after <locale.h>.
#if !D_CFG_IS_INT_LITERAL(D_CFG_OSTREAM_FORMAT_LOCALE)
    #error "D_CFG_OSTREAM_FORMAT_LOCALE must name one of its values"
#endif

#if ( (D_CFG_NORM(D_CFG_OSTREAM_FORMAT_LOCALE) <                               \
       D_CFG_OSTREAM_FORMAT_LOCALE_AUTO) ||                                    \
      (D_CFG_NORM(D_CFG_OSTREAM_FORMAT_LOCALE) >                               \
       D_CFG_OSTREAM_FORMAT_LOCALE_WINDOWS) )
    #error "D_CFG_OSTREAM_FORMAT_LOCALE must be a locale mechanism selector"
#endif


#endif  // DJINTERP_CONFIG_C_TEXT_CFG_OSTREAM_FORMAT_H
