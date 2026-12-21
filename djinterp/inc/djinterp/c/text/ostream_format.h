/*******************************************************************************
* djinterp [text]                                               ostream_format.h
*
* Formatted output onto a stream: a double in the C locale's form whatever the
* program's locale, a double in a locale the caller names, and printf.
*
*   Numbers for machines do not follow the locale. printf's %f, %e and %g take
* their decimal point from LC_NUMERIC, so under a German locale 1.5 prints as
* "1,5" - which is not a number in a PDF content stream, a CSS length or a JSON
* value, and a document that reads correctly on one machine is corrupt on the
* next. d_ostream_write_double writes the C form under every locale. Integers
* need nothing of the kind; ostream.h converts them itself.
*
*   A locale per call. Where the platform has locale objects - POSIX 2008's
* newlocale and uselocale, or the Windows CRT's _create_locale and _snprintf_s_l
* - a double is formatted in one for that call alone: the C locale for the C
* form, made once and shared, or a locale the caller made with
* d_ostream_locale_init for a double meant for people
* (d_ostream_write_double_l). The program's locale is never read or changed, so
* another thread's setlocale cannot reach the call. Elsewhere the stream formats
* in the program's locale and rewrites its decimal point, which may be more than
* one byte, to '.'; that C form races with setlocale, and a named locale cannot
* be made (d_ostream_locale_named says which). The mechanism is the knob
* D_CFG_OSTREAM_FORMAT_LOCALE's (config/c/text/cfg_ostream_format.h).
*
*   printf is for people, and writes in place. d_ostream_printf follows the
* locale exactly as printf does. It formats straight into the stream's window
* when the window has room, so most calls copy nothing; otherwise into a stack
* buffer, and it allocates only for output larger than both. That allocation
* comes from the default memory source (c/memory/mem_source.h), which the knob
* D_CFG_MEM_SOURCE_DEFAULT names; where it is the null source, such output fails
* with ENOMEM. Its va_copy is C99's, which is why formatting lives on the C
* side: C++98 has neither va_copy nor std::vsnprintf, so a C++98 caller hands
* its va_list once to d_ostream_vprintf.
*
*   Grouping is a record, not the locale. A number written for people in the
* reader's convention - a template's "L" form (ostream_template.h) - takes its
* decimal point, its separator and its groups' sizes from a dj_ostream_grouping
* the caller made once: from the build's knobs, from its own values, or from the
* C library's locale, read once. Nothing global is read when a number is
* written, so the bytes are the same on every thread and a test can know each of
* them.
*
* HOW TO USE
* ----------
*   Write a double for a machine - a PDF operand, a CSS length, a JSON number -
* with d_ostream_write_double. For a double meant for people, make a locale once
* with d_ostream_locale_init, write with d_ostream_write_double_l and release it
* with d_ostream_locale_close; d_ostream_locale_named says whether the build can
* make a named one. d_ostream_printf and d_ostream_vprintf write as printf does.
* A record for a template's "L" form comes from d_ostream_grouping_init, the
* build's default, d_ostream_grouping_set, the caller's own values, or
* d_ostream_grouping_from_locale, the C library's locale.
*
* OPTIONS
* -------
*   The locale a double for people is written in, per call (a
* dj_ostream_locale), and the grouping record a run is handed. A double for
* machines has none: it is the C form under every locale.
*
* CONFIGURATION
* -------------
*   D_CFG_OSTREAM_FORMAT_LOCALE, the mechanism a double is formatted in a locale
* by; D_CFG_OSTREAM_FORMAT_POINT, D_CFG_OSTREAM_FORMAT_SEPARATOR and
* D_CFG_OSTREAM_FORMAT_SIZES, the default grouping record. All four are in
* config/c/text/cfg_ostream_format.h.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/ostream_format.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.07
*                                                            revised: 2026.12.05
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FORMATTED OUTPUT
    ----------------
    1.  Doubles
    2.  printf
    3.  Locales
         1.  dj_ostream_locale
    4.  Grouping
         1.  D_OSTREAM_GROUPING_TEXT
         2.  D_OSTREAM_GROUPING_STOP
         3.  dj_ostream_grouping
*/

#ifndef DJINTERP_C_TEXT_OSTREAM_FORMAT_H
#define DJINTERP_C_TEXT_OSTREAM_FORMAT_H 1

// std
#include <stdarg.h>  // va_list
// djinterp
#include "../djinterp.h"              // framework root
#include "../util/ostream/ostream.h"  // struct dj_ostream
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FORMATTED OUTPUT
//==============================================================================

// 1.1    Doubles
//------------------------------------------------------------------------------
/**
 * @brief Writes a double in the C locale's form, whatever the locale.
 *
 * @note Not-a-number writes as "nan" and the infinities as "inf" and "-inf",
 *       on every platform. A precision above 64 is taken as 64.
 *
 * @param[in,out] _os         the stream.
 * @param[in]     _value      the value.
 * @param[in]     _style      'g', 'f' or 'e', as printf's conversions.
 * @param[in]     _precision  as printf's precision; negative for its default
 *                            of 6.
 * @return as d_ostream_write(); 0 as well for an unknown _style, which is
 *         recorded as D_OSTREAM_INVALID.
 */
int32_t
d_ostream_write_double(
    struct dj_ostream* _os,
    double             _value,
    char               _style,
    int32_t            _precision
);

// 1.2    printf
//------------------------------------------------------------------------------
/**
 * @brief Writes printf-formatted text.
 *
 * @note Follows the locale, as printf does. A formatting failure is recorded
 *       as D_OSTREAM_FAILED, with errno; so is an allocation from the default
 *       memory source that fails for output larger than the window and the
 *       stack buffer.
 *
 * @param[in,out] _os      the stream.
 * @param[in]     _format  the format.
 * @param[in]     ...      the values to format.
 * @return as d_ostream_write().
 */
int32_t
d_ostream_printf(
    struct dj_ostream* _os,
    const char*        _format,
    ...
);

/**
 * @brief Writes printf-formatted text from a va_list.
 *
 * @param[in,out] _os      the stream.
 * @param[in]     _format  the format.
 * @param[in]     _args    the values to format; used once.
 * @return as d_ostream_write().
 */
int32_t
d_ostream_vprintf(
    struct dj_ostream* _os,
    const char*        _format,
    va_list            _args
);

// 1.3    Locales
//------------------------------------------------------------------------------
// 1.3.1
// dj_ostream_locale
//   struct: a numeric locale a double is formatted in for one call. Made by
// d_ostream_locale_init and released by d_ostream_locale_close; the caller
// holds it, and djinterp allocates nothing (the platform's locale object is
// the platform's). Read-only once made, so threads may share one. A zeroed
// one, or one whose init failed, is no locale: a write with it is refused.
struct dj_ostream_locale
{
    void*   handle;  // the platform's locale object; NULL for the C form
    int32_t is_c;    // 1 for the C form, which needs no object of its own
};

/**
 * @brief Makes a numeric locale.
 *
 * @note Only LC_NUMERIC is taken from the named locale. "C" and "POSIX" give
 *       the C form under every mechanism; another name needs locale objects
 *       (d_ostream_locale_named).
 *
 * @param[out] _locale  receives the locale; on failure, no locale.
 * @param[in]  _name    a locale's name, as setlocale takes it
 *                      ("de_DE.UTF-8"); "" for the one the environment
 *                      names (LC_ALL, LC_NUMERIC, LANG).
 * @return 1 on success; 0 with errno set: EINVAL for a NULL argument, ENOENT
 *         for a locale the platform does not have, ENOTSUP for a named locale
 *         where the build has no locale objects, ENOMEM.
 */
int32_t
d_ostream_locale_init(
    struct dj_ostream_locale* _locale,
    const char*               _name
);

/**
 * @brief Releases a locale's object, and leaves it no locale.
 *
 * @param[in,out] _locale  the locale; NULL, zeroed or released is fine.
 */
void
d_ostream_locale_close(
    struct dj_ostream_locale* _locale
);

/**
 * @brief Whether this build can make a named locale: whether
 *        D_CFG_OSTREAM_FORMAT_LOCALE resolved to locale objects.
 *
 * @return 1 when it can, 0 when only the C form is available.
 */
int32_t
d_ostream_locale_named(void);

/**
 * @brief Writes a double in a locale: its decimal point, and nothing else of
 *        it (no grouping).
 *
 * @note Not-a-number writes as "nan" and the infinities as "inf" and "-inf",
 *       in every locale. The program's locale is neither read nor changed.
 *
 * @param[in,out] _os         the stream.
 * @param[in]     _value      the value.
 * @param[in]     _style      'g', 'f' or 'e', as printf's conversions.
 * @param[in]     _precision  as printf's precision; negative for its default
 *                            of 6.
 * @param[in]     _locale     the locale; NULL for the C form, as
 *                            d_ostream_write_double.
 * @return as d_ostream_write(); 0 as well for an unknown _style, or a
 *         _locale that is no locale, recorded as D_OSTREAM_INVALID.
 */
int32_t
d_ostream_write_double_l(
    struct dj_ostream*              _os,
    double                          _value,
    char                            _style,
    int32_t                         _precision,
    const struct dj_ostream_locale* _locale
);

// 1.4    Grouping
//------------------------------------------------------------------------------
// 1.4.1
// D_OSTREAM_GROUPING_TEXT
//   constant: the bytes of each of a grouping record's three texts, its NUL
// included: a decimal point or a separator of up to seven bytes of UTF-8,
// which every locale's is, and up to seven groups.
#define D_OSTREAM_GROUPING_TEXT  8

// 1.4.2
// D_OSTREAM_GROUPING_STOP
//   constant: a size in a record's `sizes` that ends grouping: the digits to
// its left are not grouped, as CHAR_MAX in the C library's own.
#define D_OSTREAM_GROUPING_STOP  127

// 1.4.3
// dj_ostream_grouping
//   struct: how a number is written for people: its decimal point, the
// separator between groups of its integer digits, and the groups' sizes.
// `sizes` is the C library's grouping, in bytes: the first group's size,
// rightmost first, then the next's; the last repeats; STOP ends grouping;
// empty, or an empty separator, groups nothing. "\3" is threes; "\3\2" is
// India's three, then twos. The caller holds it; the three texts are its own
// arrays, so it can be copied and shared between threads freely.
struct dj_ostream_grouping
{
    char decimal_point[D_OSTREAM_GROUPING_TEXT];  // UTF-8, never empty
    char separator[D_OSTREAM_GROUPING_TEXT];      // UTF-8; empty groups none
    char sizes[D_OSTREAM_GROUPING_TEXT];          // 1 to 126, or STOP
};

/**
 * @brief Gives a record the build's default: D_CFG_OSTREAM_FORMAT_POINT,
 *        D_CFG_OSTREAM_FORMAT_SEPARATOR and D_CFG_OSTREAM_FORMAT_SIZES,
 *        which are ".", "," and threes unless the build says otherwise.
 *
 * @param[out] _grouping  the record; NULL does nothing.
 */
void
d_ostream_grouping_init(
    struct dj_ostream_grouping* _grouping
);

/**
 * @brief Gives a record the caller's own values, checked.
 *
 * @note Each text must be well-formed UTF-8 of at most seven bytes, without
 *       a control character, a digit, a quote or a brace; the decimal point
 *       must not be empty, and must differ from the separator. A size is 1 to
 *       126, or D_OSTREAM_GROUPING_STOP.
 *
 * @param[out] _grouping   the record; unchanged on failure.
 * @param[in]  _point      the decimal point.
 * @param[in]  _separator  the separator; "" for none.
 * @param[in]  _sizes      the groups' sizes; "" for none.
 * @return 0, or EINVAL for a NULL argument or a value refused above.
 */
int32_t
d_ostream_grouping_set(
    struct dj_ostream_grouping* _grouping,
    const char*                 _point,
    const char*                 _separator,
    const char*                 _sizes
);

/**
 * @brief Fills a record from the C library's locale, once, so that numbers
 *        written with it follow that locale's convention.
 *
 * @note A name is read through a locale object of its own (newlocale under
 *       POSIX, a thread's own locale under the Microsoft CRT), so neither the
 *       program's locale nor another thread's is read or changed. NULL reads
 *       the program's current locale (localeconv), as setlocale left it: do
 *       that before the program starts its threads.
 *
 * @param[out] _grouping  the record; unchanged on failure.
 * @param[in]  _name      a locale's name, as setlocale takes it
 *                        ("de_DE.UTF-8"; "" for the environment's); NULL for
 *                        the program's current locale.
 * @return 0, or an errno value: EINVAL for a NULL record, ENOENT for a locale
 *         the platform does not have, ENOTSUP for a name other than "C" and
 *         "POSIX" where the build has no locale objects
 *         (d_ostream_locale_named), ERANGE for a locale whose texts the
 *         record cannot hold.
 */
int32_t
d_ostream_grouping_from_locale(
    struct dj_ostream_grouping* _grouping,
    const char*                 _name
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_OSTREAM_FORMAT_H
