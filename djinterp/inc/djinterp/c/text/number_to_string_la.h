/*******************************************************************************
* djinterp [c][text]                                       number_to_string_la.h
*
* TBA
*
*
* path:      /inc/djinterp/c/text/number_to_string_la.h
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.04
*                                                            revised: 2026.11.25
*******************************************************************************/
#ifndef DJINTERP_C_TEXT_NUMBER_TO_STRING_LA_H
#define DJINTERP_C_TEXT_NUMBER_TO_STRING_LA_H 1

// std
#include <stddef.h>
// djinterp
#include "../../config/c/text/cfg_number_to_string.h"  // the knobs
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int64_t

// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Flags controlling Classical Latin formatting.
 *
 * NTS_LA_FLAG_COMMAS:
 *   Insert ", " between major recursive thousand-segments in cardinal output.
 *   Disabled by default because plain spacing is the more Latin-looking style.
 *
 * NTS_LA_FLAG_ET:
 *   Insert " et " in a few optional two-part compounds where Latin permits it,
 *   e.g. "viginti et unus" / "centum et unus". The formatter keeps the usual
 *   additive descending order rather than inverting to "unus et viginti".
 */
enum
{
    NTS_LA_FLAG_COMMAS = 1u << 0,
    NTS_LA_FLAG_ET     = 1u << 1,

    // the knob's, D_CFG_NTS_LA_FLAGS: none unless the build says otherwise
    NTS_LA_FLAGS_DEFAULT = D_CFG_NTS_LA_FLAGS
};

// passed as flags, takes the program's flags in their place:
// nts_la_program_flags()
#define NTS_LA_FLAGS_PROGRAM 0x80000000u

/*
 * How an abbreviated ordinal is written past 3999, where the standard
 * numerals end (config/c/text/cfg_number_to_string.h, 1.2): a form, the
 * fallback past a numeral form's reach, and the most Ms the repeating form
 * writes. A field left NTS_LA_LARGE_PROGRAM, or an m_limit of 0, takes the
 * program's.
 *
 *   DIGITS       "4000.", as for 0; every value.
 *   VINCULUM     the thousands with a bar over each letter, U+0305 after
 *                it, then the rest: 4000 -> "I\xCC\x85V\xCC\x85."; to
 *                3,999,999.
 *   APOSTROPHUS  the thousands in U+2180 (1,000), U+2181 (5,000), U+2182
 *                (10,000), U+2187 (50,000) and U+2188 (100,000), then the
 *                rest; to 399,999.
 *   REPEAT       one M for every thousand, as clock faces write IIII:
 *                4000 -> "MMMM."; to m_limit Ms.
 *   REFUSE       nothing: the call returns 0 and writes an empty string.
 *
 * The fallback is DIGITS or REFUSE. 0, and every magnitude to 3999, is
 * written as before whatever the form.
 */
enum dj_nts_la_large_form
{
    NTS_LA_LARGE_PROGRAM     = 0,
    NTS_LA_LARGE_DIGITS      = D_CFG_NTS_LA_LARGE_DIGITS,
    NTS_LA_LARGE_VINCULUM    = D_CFG_NTS_LA_LARGE_VINCULUM,
    NTS_LA_LARGE_APOSTROPHUS = D_CFG_NTS_LA_LARGE_APOSTROPHUS,
    NTS_LA_LARGE_REPEAT      = D_CFG_NTS_LA_LARGE_REPEAT,
    NTS_LA_LARGE_REFUSE      = D_CFG_NTS_LA_LARGE_REFUSE
};

/*
 * The form, the fallback and the Ms' limit, for one call or for the program.
 * A value out of range counts as not given.
 */
struct dj_nts_la_large
{
    int      form;      // a dj_nts_la_large_form
    int      fallback;  // NTS_LA_LARGE_DIGITS or NTS_LA_LARGE_REFUSE
    unsigned m_limit;   // 4 to 700
};

/*
 * The form and the fallback in a call's flags, beside NTS_LA_FLAG_COMMAS and
 * NTS_LA_FLAG_ET: NTS_LA_FLAG_LARGE(NTS_LA_LARGE_VINCULUM), say. 0 in either
 * field takes the program's.
 */
#define NTS_LA_FLAG_LARGE(form)     ( ((unsigned)(form) & 7u) << 4 )
#define NTS_LA_FLAG_FALLBACK(form)  ( ((unsigned)(form) & 7u) << 8 )

/*
 * A comfortably safe buffer size for any signed 64-bit Classical-Latin-style
 * cardinal, ordinal word, or abbreviated ordinal produced by this module.
 */
#define NTS_LA_I64_BUFFER_SIZE 768u

/*
 * Writes the Classical Latin cardinal form of value into dst.
 *
 * Notes:
 * - 0 is rendered as "nihil" as a practical modern convenience.
 * - For values beyond the native thousand-scale, the formatter stays within
 *   classical vocabulary by recursively stacking "mille/milia" segments rather
 *   than using post-classical million/billion words.
 *
 * Returns the number of bytes that would have been written, excluding the
 * terminating '\0'. Pass dst = NULL and/or dst_cap = 0 to query length.
 */
size_t nts_la_cardinal_i64(
    char*    dst,
    size_t   dst_cap,
    int64_t  value,
    unsigned flags
);

/*
 * Writes the Classical Latin ordinal word form of value into dst.
 *
 * Masculine nominative singular forms are used: primus, vicesimus primus,
 * centesimus primus, millesimus, bis millesimus, etc.
 *
 * Returns the number of bytes that would have been written, excluding the
 * terminating '\0'. Pass dst = NULL and/or dst_cap = 0 to query length.
 */
size_t nts_la_ordinal_i64(
    char*    dst,
    size_t   dst_cap,
    int64_t  value,
    unsigned flags
);

/*
 * Writes an abbreviated Classical-Latin-style ordinal into dst.
 *
 * This function uses Roman numerals followed by a period, e.g.:
 *   1  -> I.
 *   21 -> XXI.
 *
 * 0 falls back to "0." because Classical Latin has no native zero numeral.
 * A magnitude past 3999 (MMMCMXCIX), where the standard numerals end, is
 * written in the form the flags' NTS_LA_FLAG_LARGE field chooses, else the
 * program's (dj_nts_la_large_form): digits and a period by default, so 4000
 * -> "4000.". -44 -> "-XLIV.". Refused, it returns 0 and writes "".
 *
 * Returns the number of bytes that would have been written, excluding the
 * terminating '\0'. Pass dst = NULL and/or dst_cap = 0 to query length.
 */
size_t nts_la_ordinal_abbrev_i64(
    char*    dst,
    size_t   dst_cap,
    int64_t  value,
    unsigned flags
);

/*
 * nts_la_ordinal_abbrev_i64 with the forms past 3999 given by a record as
 * well: each field of _large that is given wins over the flags', and each
 * flag field that is given over the program's. _large may be NULL.
 */
size_t nts_la_ordinal_abbrev_i64_with(
    char*                         dst,
    size_t                        dst_cap,
    int64_t                       value,
    unsigned                      flags,
    const struct dj_nts_la_large* large
);

/*
 * The program's forms past 3999: they start as the knobs' (D_CFG_NTS_LA_LARGE,
 * _LARGE_FALLBACK and _M_LIMIT); nts_la_set_program_large sets each field
 * given, and so does d_nts_apply (number_to_string_djin.h) from the djin
 * nts_la. Set them before the program starts its threads. The setter returns
 * 1, or 0, changing nothing, when a field given is out of range.
 */
void nts_la_program_large(
    struct dj_nts_la_large* out
);
int  nts_la_set_program_large(
    const struct dj_nts_la_large* large
);

/*
 * The program's flags: what NTS_LA_FLAGS_PROGRAM takes. They start as the
 * knob's, D_CFG_NTS_LA_FLAGS; nts_la_set_program_flags sets them, keeping the
 * module's own flags (commas and et) and dropping the rest, and so does
 * d_nts_apply (number_to_string_djin.h) from the module's djin. Set them
 * before the program starts its threads.
 */
unsigned nts_la_program_flags(void);
void     nts_la_set_program_flags(
    unsigned flags
);

#ifdef __cplusplus
}
#endif

#endif  // RE_STD_HAS_INT64

#endif  // DJINTERP_C_TEXT_NUMBER_TO_STRING_LA_H
