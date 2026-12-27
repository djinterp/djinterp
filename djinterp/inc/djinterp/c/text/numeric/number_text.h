/*******************************************************************************
* djinterp [text]                                                  number_text.h
*
* Numbers as a reader is shown them: so many decimals, a mark before them and
* one between thousands, a power of ten where one is wanted, a unit after. And
* large ones in a few letters: 12900 is 12.9K.
*   A dj_number_text says how, and its words are the program's, so a number is
* written as the reader's language has it: 1.234,5 km. What another program is
* to read is written by float_text.h.
*
* HOW TO USE
* ----------
*     struct dj_number_text how = d_number_text_plain();
*     char                  text[D_NUMBER_TEXT_MAX];
*
*     how.precision = 1;
*     how.group     = ",";
*     how.unit      = "km";
*     d_number_text_write(&how, 1234.5, text);         // "1,234.5 km"
*
*     const struct dj_number_large words = d_number_large_plain();
*
*     d_number_text_write_short(&how, &words, 12900.0, text);   // "12.9K"
*
* OPTIONS
* -------
*   A dj_number_text's fields, and the words of a dj_number_large.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/numeric/number_text.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HOW A NUMBER IS SHOWN
    ---------------------
    1.  The type
         1.  D_NUMBER_TEXT_MAX
         2.  dj_number_text
    2.  Making one
         1.  d_number_text_plain
2.  SHOWING ONE
    -----------
    1.  In full
         1.  d_number_text_write
         2.  d_number_text_write_integer
    2.  In a few letters
         1.  dj_number_large
         2.  d_number_large_plain
         3.  d_number_large_of
         4.  d_number_text_write_in
         5.  d_number_text_write_short
         6.  d_number_text_row
*/

#ifndef DJINTERP_C_TEXT_NUMERIC_NUMBER_TEXT_H
#define DJINTERP_C_TEXT_NUMERIC_NUMBER_TEXT_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  HOW A NUMBER IS SHOWN
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// D_NUMBER_TEXT_MAX
//   constant: the room a number shown needs, its end included; a unit that is
// too long for it is cut.
#define D_NUMBER_TEXT_MAX 512u

// 1.1.2
// dj_number_text
//   struct: how a number is shown. Its words are the program's, and outlive it.
struct dj_number_text
{
    int         precision;   // decimals
    bool        trim;        // zeros at their end are left out
    bool        scientific;  // a power of ten where a number is very large or
                             // very small
    const char* mark;        // before the decimals
    const char* group;       // between thousands; "" for nothing
    const char* unit;        // after a space; "" for none
};

// 1.2    Making one
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief A number with three decimals and a full stop before them, and nothing
 *        else.
 *
 * @return how it is shown, for its fields to be set.
 */
D_STATIC_INLINE
struct dj_number_text
d_number_text_plain(void)
{
    struct dj_number_text how;  // filled before it is read

    how.precision  = 3;
    how.trim       = false;
    how.scientific = false;
    how.mark       = ".";
    how.group      = "";
    how.unit       = "";

    return how;
}


//==============================================================================
// 2.  SHOWING ONE
//==============================================================================

// 2.1    In full
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Writes a number.
 *
 * @param[in]  _how    how it is shown.
 * @param[in]  _value  the number.
 * @param[out] _out    receives the text, terminated.
 * @return its length.
 */
size_t
d_number_text_write(
    const struct dj_number_text* _how,
    double                       _value,
    char                         _out[D_NUMBER_TEXT_MAX]
);

// 2.1.2
/**
 * @brief Writes a whole number, however large, with every digit it has.
 *
 * @param[in]  _how    how it is shown.
 * @param[in]  _value  the number.
 * @param[out] _out    receives the text, terminated.
 * @return its length.
 */
size_t
d_number_text_write_integer(
    const struct dj_number_text* _how,
    int64_t                      _value,
    char                         _out[D_NUMBER_TEXT_MAX]
);

// 2.2    In a few letters
//------------------------------------------------------------------------------
// 2.2.1
// dj_number_large
//   struct: what is written after a large number for what it is counted in. The
// words are the program's, and outlive it.
struct dj_number_large
{
    const char* thousand;
    const char* million;
    const char* billion;
};

// 2.2.2
/**
 * @brief K, M and B.
 *
 * @return the words.
 */
D_STATIC_INLINE
struct dj_number_large
d_number_large_plain(void)
{
    struct dj_number_large words;  // filled before it is read

    words.thousand = "K";
    words.million  = "M";
    words.billion  = "B";

    return words;
}

// 2.2.3
/**
 * @brief What a large number is counted in: thousands from ten thousand on, and
 *        then millions and billions.
 *
 * @param[in]  _words   the words.
 * @param[in]  _value   the number, or the largest of some that are to be alike.
 * @param[out] _suffix  receives the word after it; "" for none.
 * @return what it is divided by: 1 for one that is not large.
 */
double
d_number_large_of(
    const struct dj_number_large* _words,
    double                        _value,
    const char**                  _suffix
);

// 2.2.4
/**
 * @brief Writes a number in what it is counted in, with no unit: 12.9K for
 *        12900 in thousands.
 *
 * @param[in]  _how     how it is shown.
 * @param[in]  _value   the number.
 * @param[in]  _divide  what it is divided by.
 * @param[in]  _suffix  the word after it.
 * @param[out] _out     receives the text, terminated.
 * @return its length.
 */
size_t
d_number_text_write_in(
    const struct dj_number_text* _how,
    double                       _value,
    double                       _divide,
    const char*                  _suffix,
    char                         _out[D_NUMBER_TEXT_MAX]
);

// 2.2.5
/**
 * @brief Writes a number in a few letters, with no unit: three figures of a
 *        large one, and any other as it is. From a thousand billions on, or
 *        nearer 0 than a hundred thousandth, it is in powers of ten: 1.5e30.
 *
 * @param[in]  _how    how it is shown.
 * @param[in]  _words  the words for a large one.
 * @param[in]  _value  the number.
 * @param[out] _out    receives the text, terminated.
 * @return its length.
 */
size_t
d_number_text_write_short(
    const struct dj_number_text*  _how,
    const struct dj_number_large* _words,
    double                        _value,
    char                          _out[D_NUMBER_TEXT_MAX]
);

// 2.2.6
/**
 * @brief Settles how numbers are written that stand in a row, all in one way:
 *        in what the largest is counted in, with the decimals that tell each
 *        from the next. Those that no word is for are in powers of ten.
 *
 * @param[in,out] _how     how they are shown; its decimals are set, and whether
 *                         it is scientific.
 * @param[in]     _words   the words for a large one.
 * @param[in]     _most    the largest of them, whatever its sign.
 * @param[in]     _step    how far one is from the next, above 0.
 * @param[out]    _suffix  receives the word after each, for
 *                         d_number_text_write_in.
 * @return what they are divided by, for the same.
 */
double
d_number_text_row(
    struct dj_number_text*        _how,
    const struct dj_number_large* _words,
    double                        _most,
    double                        _step,
    const char**                  _suffix
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_NUMERIC_NUMBER_TEXT_H
