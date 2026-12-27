/*******************************************************************************
* djinterp [text]                                                   float_text.h
*
* Floating-point text in C's own spelling, whatever the locale: reading with
* the strto* functions, writing the shortest text that reads back, and writing
* a fixed count of decimals.
*   C's strtof, strtod and strtold, and printf's %g, read and write the
* current locale's decimal point: "1,5" where the locale is French. A format,
* a configuration file or a command line wants "1.5" everywhere. The readers
* here put the locale's point in place of '.' before strto* reads, and refuse
* text that already holds the locale's own point, so one spelling means one
* number; the writers put '.' back in place of the locale's point, and trim
* an exponent to C99's two digits where an old runtime printed three.
*   The point is found by having printf write 0.5, which, unlike localeconv,
* is safe to call from any thread and follows a thread's own locale where the
* runtime has one.
*   Writing with no precision gives the fewest significant digits that read
* back as the same value, up to the type's decimal digits (C11's
* FLT_DECIMAL_DIG and its kin: 9, 17 and 21 or 36), so 0.1 writes as
* "0.1" and not "0.10000000000000001"; a number whose integer part those
* digits can hold is written in fixed notation, 100 and not 1e+02. NaN and
* the infinities are written "nan", "-nan", "inf" and "-inf" on every
* runtime.
*
* HOW TO USE
* ----------
*   Read the whole of a text as a number, whatever the locale:
*         double value = 0.0;
*         if (d_float_text_read_double(text, length, &value) !=
*             D_FLOAT_TEXT_OK) { ... not a number ... }
* and write one back in C's spelling, into room for D_FLOAT_TEXT_MAX bytes:
*         char         text[D_FLOAT_TEXT_MAX];
*         const size_t length = d_float_text_write_double(value, 0, text);
* or with a count of decimals, for a table, a label or a drawing:
*         d_float_text_write_fixed_double(12.5, 3, false, text, sizeof(text));
* writes "12.500", and with true, which drops the zeros that say nothing,
* "12.5".
*
* OPTIONS
* -------
*   The precision a writer takes: 0 for the shortest text that reads back, a
* positive count for that many significant digits, as %.<count>g. The fixed
* writer takes its decimals, as %.<count>f, and whether to drop their
* trailing zeros.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Under MinGW, whose runtime would
* misread `%Lg`, a `long double` is written with MinGW-w64's own formatter.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/float_text.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS AND TYPES
    -------------------
    1.  D_FLOAT_TEXT_MAX
    2.  D_FLOAT_TEXT_POINT_MAX
    3.  D_FLOAT_TEXT_PLACES_MAX
    4.  D_FLOAT_TEXT_FIXED_MAX
    5.  dj_float_text_status
2.  THE DECIMAL POINT
    -----------------
3.  READING
    -------
4.  WRITING
    -------
*/

#ifndef DJINTERP_C_TEXT_FLOAT_TEXT_H
#define DJINTERP_C_TEXT_FLOAT_TEXT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"  // framework root


//==============================================================================
// 1.  CONSTANTS AND TYPES
//==============================================================================

// 1.1
// D_FLOAT_TEXT_MAX
//   constant: the room a writer needs, its terminator included: a sign, 36
// digits, a point, and an exponent of up to five digits with its mark and
// sign, with room to spare.
#define D_FLOAT_TEXT_MAX        64u

// 1.2
// D_FLOAT_TEXT_POINT_MAX
//   constant: the room for a locale's decimal point, its terminator included;
// a point that would not fit, which no locale has, is read as '.'.
#define D_FLOAT_TEXT_POINT_MAX  8u

// 1.3
// D_FLOAT_TEXT_PLACES_MAX
//   constant: the most decimals the fixed writer gives: past a double's 17
// digits they would say nothing of the value.
#define D_FLOAT_TEXT_PLACES_MAX  17

// 1.4
// D_FLOAT_TEXT_FIXED_MAX
//   constant: the room any double needs in fixed notation, its terminator
// included: a sign, DBL_MAX's 309 digits, a point and the most decimals.
#define D_FLOAT_TEXT_FIXED_MAX  336u

D_EXTERN_C_BEGIN

// 1.5
// dj_float_text_status
//   enum: what a reader found.
enum dj_float_text_status
{
    // the whole text was a number, which fits its type
    D_FLOAT_TEXT_OK           = 0,
    // the text is not a number in C's spelling, or not wholly one
    D_FLOAT_TEXT_INVALID      = 1,
    // the text is a number past its type's range: strto* gave an infinity
    // and set ERANGE, and the value is that infinity; a number too small to
    // keep its precision is read as strto* rounds it, and is D_FLOAT_TEXT_OK
    D_FLOAT_TEXT_OUT_OF_RANGE = 2
};


//==============================================================================
// 2.  THE DECIMAL POINT
//==============================================================================

/**
 * @brief Finds the decimal point printf and strto* use now.
 *
 * @param[out] _out  receives the point, terminated; not NULL.
 * @return its length in bytes, at least 1; "." where the runtime writes no
 *         point that fits.
 */
size_t
d_float_text_point(
    char _out[D_FLOAT_TEXT_POINT_MAX]
);


//==============================================================================
// 3.  READING
//==============================================================================
//   Each reads a whole text as its strto* reads it in the "C" locale -
// decimal and hexadecimal forms, inf, infinity and nan, white space before
// the number skipped - with '.' as the point whatever the locale. errno is
// left as it was.

/**
 * @brief Reads a whole text as a float.
 *
 * @param[in]  _text    the text; need not be terminated.
 * @param[in]  _length  its length.
 * @param[out] _out     receives the value where the text is a number; not
 *                      NULL.
 * @return a dj_float_text_status.
 */
int
d_float_text_read_float(
    const char* _text,
    size_t      _length,
    float*      _out
);

/**
 * @brief Reads a whole text as a double.
 *
 * @param[in]  _text    the text; need not be terminated.
 * @param[in]  _length  its length.
 * @param[out] _out     receives the value where the text is a number; not
 *                      NULL.
 * @return a dj_float_text_status.
 */
int
d_float_text_read_double(
    const char* _text,
    size_t      _length,
    double*     _out
);

/**
 * @brief Reads a whole text as a long double.
 *
 * @param[in]  _text    the text; need not be terminated.
 * @param[in]  _length  its length.
 * @param[out] _out     receives the value where the text is a number; not
 *                      NULL.
 * @return a dj_float_text_status.
 */
int
d_float_text_read_long_double(
    const char*  _text,
    size_t       _length,
    long double* _out
);


//==============================================================================
// 4.  WRITING
//==============================================================================

/**
 * @brief Writes a float in C's spelling.
 *
 * @param[in]  _value      the value.
 * @param[in]  _precision  0 for the fewest significant digits that read back
 *                         as the value; a positive count for that many.
 * @param[out] _out        receives the text, terminated; room for
 *                         D_FLOAT_TEXT_MAX bytes.
 * @return the text's length; 0 when the runtime could not write it.
 */
size_t
d_float_text_write_float(
    float _value,
    int   _precision,
    char  _out[D_FLOAT_TEXT_MAX]
);

/**
 * @brief Writes a double in C's spelling.
 *
 * @param[in]  _value      the value.
 * @param[in]  _precision  0 for the fewest significant digits that read back
 *                         as the value; a positive count for that many.
 * @param[out] _out        receives the text, terminated; room for
 *                         D_FLOAT_TEXT_MAX bytes.
 * @return the text's length; 0 when the runtime could not write it.
 */
size_t
d_float_text_write_double(
    double _value,
    int    _precision,
    char   _out[D_FLOAT_TEXT_MAX]
);

/**
 * @brief Writes a long double in C's spelling.
 *
 * @param[in]  _value      the value.
 * @param[in]  _precision  0 for the fewest significant digits that read back
 *                         as the value; a positive count for that many.
 * @param[out] _out        receives the text, terminated; room for
 *                         D_FLOAT_TEXT_MAX bytes.
 * @return the text's length; 0 when the runtime could not write it.
 */
size_t
d_float_text_write_long_double(
    long double _value,
    int         _precision,
    char        _out[D_FLOAT_TEXT_MAX]
);

/**
 * @brief Writes a double in fixed notation, never with an exponent.
 *
 * @param[in]  _value     the value; NaN and the infinities are written as the
 *                        other writers write them.
 * @param[in]  _places    the decimals, rounded to as printf's %f rounds: the
 *                        exact value to the nearest, a tie to the even digit.
 *                        Fewer than 0 is 0, more than
 *                        D_FLOAT_TEXT_PLACES_MAX that many.
 * @param[in]  _trim      true to drop the decimals' trailing zeros, the point
 *                        with the last of them, and the sign of a zero.
 * @param[out] _out       receives the text, terminated; untouched on a
 *                        failure.
 * @param[in]  _capacity  the room at `_out` in bytes; D_FLOAT_TEXT_FIXED_MAX
 *                        is enough for any value.
 * @return the text's length; 0 when it does not fit, or the runtime could not
 *         write it.
 */
size_t
d_float_text_write_fixed_double(
    double _value,
    int    _places,
    bool   _trim,
    char*  _out,
    size_t _capacity
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_FLOAT_TEXT_H
