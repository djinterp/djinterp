/*******************************************************************************
* djinterp [desc]                                                      desc_en.c
*
*   desc's English, as code: what its tables cannot hold. The pack itself is
* data (res/desc/en/, made C in desc_en_data.c): its profile, layout, forms
* and the rules that make them, messages, and core lexicon and grammar. Here are
* its hooks, the functions the pack names: its indefinite article, chosen by how
* a word is said ("an hour", "a unicorn", "an 8"), and its numbers read and
* written in words. Their words are the data's still (articles.def,
* numbers.def); how the words combine is this file's.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_en.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_en.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // strtoul
#include <string.h>  // memcmp, strlen
// djinterp
#include "./desc_internal.h"  // the engine's parts
#include "./desc_en_data.h"   // its words' tables
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int16_t, int64_t,
                                                       // uint64_t, INT64_MAX

#if D_CFG_DESC_ENGLISH


//==============================================================================
// 1.  WRITING OUT, AND THE TABLES
//==============================================================================

// D_INTERNAL_DESC_EN_*_WORD, D_INTERNAL_DESC_EN_*_ORDINAL
//   macros: the number words' tables, as numbers.def lists them: units from
// zero, tens from twenty, scales from a thousand.

// D_INTERNAL_DESC_EN_UNIT_WORD
//   macro: a unit's word, zero to nineteen, by its value.
// A macro, so that it reads the table in place, with no call.
#define D_INTERNAL_DESC_EN_UNIT_WORD(_i)                                    \
    (dj_internal_desc_en_numbers_units[(_i)])

// D_INTERNAL_DESC_EN_UNIT_ORDINAL
//   macro: a unit's ordinal word, zeroth to nineteenth, by its value.
// A macro, so that it reads the table in place, with no call.
#define D_INTERNAL_DESC_EN_UNIT_ORDINAL(_i)                                 \
    (dj_internal_desc_en_numbers_unit_ordinals[(_i)])

// D_INTERNAL_DESC_EN_TENS_WORD
//   macro: a ten's word, twenty to ninety, by its digit, 2 to 9.
// A macro, so that it reads the table in place, with no call.
#define D_INTERNAL_DESC_EN_TENS_WORD(_i)                                    \
    (dj_internal_desc_en_numbers_tens[(_i) - 2u])

// D_INTERNAL_DESC_EN_TENS_ORDINAL
//   macro: a ten's ordinal word, twentieth to ninetieth, by its digit.
// A macro, so that it reads the table in place, with no call.
#define D_INTERNAL_DESC_EN_TENS_ORDINAL(_i)                                 \
    (dj_internal_desc_en_numbers_tens_ordinals[(_i) - 2u])

// D_INTERNAL_DESC_EN_SCALE_WORD
//   macro: a scale's word by its power of a thousand, 1 (thousand) to 6.
// A macro, so that it reads the table in place, with no call.
#define D_INTERNAL_DESC_EN_SCALE_WORD(_i)                                   \
    (dj_internal_desc_en_numbers_scales[(_i) - 1u])

// D_INTERNAL_DESC_EN_SCALE_ORDINAL
//   macro: a scale's ordinal word by its power of a thousand.
// A macro, so that it reads the table in place, with no call.
#define D_INTERNAL_DESC_EN_SCALE_ORDINAL(_i)                                \
    (dj_internal_desc_en_numbers_scale_ordinals[(_i) - 1u])

// D_INTERNAL_DESC_EN_HUNDRED_WORD
//   macro: the word "hundred".
#define D_INTERNAL_DESC_EN_HUNDRED_WORD                                     \
    (dj_internal_desc_en_numbers_hundred[0])

// D_INTERNAL_DESC_EN_HUNDREDTH_WORD
//   macro: its ordinal, "hundredth".
#define D_INTERNAL_DESC_EN_HUNDREDTH_WORD                                   \
    (dj_internal_desc_en_numbers_hundred[1])

// D_INTERNAL_DESC_EN_NEGATIVE
//   macro: the word written before a number below 0, the first of those
// read there.
#define D_INTERNAL_DESC_EN_NEGATIVE   (dj_internal_desc_en_numbers_negative[0])

// D_INTERNAL_DESC_EN_POINT
//   macro: the word between a decimal's whole part and its digits.
#define D_INTERNAL_DESC_EN_POINT      (dj_internal_desc_en_numbers_point[0])

// D_INTERNAL_DESC_EN_AND_WORD
//   macro: the word after a hundred or a scale: "one hundred and five".
#define D_INTERNAL_DESC_EN_AND_WORD   (dj_internal_desc_en_numbers_and[0])

// D_INTERNAL_DESC_EN_ONE
//   macro: the word read as one before a hundred or a scale: "a thousand".
#define D_INTERNAL_DESC_EN_ONE        (dj_internal_desc_en_numbers_one[0])

// dj_internal_desc_en_out
//   struct: an answer being written, counted as snprintf counts it.
struct dj_internal_desc_en_out
{
    char*  out;       // the caller's buffer
    size_t capacity;  // its size in bytes
    size_t at;        // the bytes asked for so far, those that did not fit too
};

/**
 * @brief Appends bytes to an answer, counting those that do not fit.
 *
 * @note The count goes on past the buffer, as snprintf's does, so the size the
 *       answer ends with says how much was wanted; the buffer's last byte is
 *       kept for the NUL.
 *
 * @param[in,out] _o     the answer.
 * @param[in]     _text  the bytes.
 * @param[in]     _size  how many.
 */
static void
d_internal_desc_en_put(
    struct dj_internal_desc_en_out* _o,
    const char*                     _text,
    size_t                          _size
)
{
    // each byte that fits, the last kept for the NUL
    for (size_t i = 0; i < _size; ++i)
    {
        if (_o->at + 1u < _o->capacity)
        {
            _o->out[_o->at] = _text[i];
        }

        ++_o->at;
    }

    return;
}

/**
 * @brief Ends an answer with its NUL: after its last byte, or in the buffer's
 *        last when it ran over.
 *
 * @param[in,out] _o  the answer; a buffer of 0 bytes is not written.
 * @return how many bytes were wanted, the NUL aside.
 */
static size_t
d_internal_desc_en_end(
    struct dj_internal_desc_en_out* _o
)
{
    // the text ends, where the buffer has room for it
    if (_o->capacity != 0u)
    {
        _o->out[(_o->at < _o->capacity) ? _o->at : _o->capacity - 1u] = '\0';
    }

    return _o->at;
}

/**
 * @brief Whether a word, an ASCII letter's case ignored, is one of a list's, or
 *        begins with one.
 *
 * @param[in] _word    the word.
 * @param[in] _size    its size in bytes.
 * @param[in] _list    the list, in small letters, `NULL` after its last.
 * @param[in] _prefix  1 when a word that begins with one is listed too, else 0.
 * @return 1 when it is listed, else 0.
 */
static int
d_internal_desc_en_listed(
    const char*        _word,
    size_t             _size,
    const char* const* _list,
    int                _prefix
)
{
    size_t k = 0u;

    // each listed word, compared with the word's start or the whole word
    for (size_t i = 0; _list[i] != NULL; ++i)
    {
        const size_t n = strlen(_list[i]);

        // too long, or, where the whole word must match, not the same size
        if ( (n > _size) ||
             ((!_prefix) &&
              (n != _size)) )
        {
            continue;
        }

        // the letters alike, as far as the listed word goes
        for (k = 0;
             ( (k < n) &&
               (d_desc_internal_lower(_word[k]) == _list[i][k]) );
             ++k)
        {
        }

        // all of it alike: listed
        if (k == n)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a number is one of a list's, written in digits.
 *
 * @param[in] _value  the number.
 * @param[in] _list   the list, in decimal digits, `NULL` after its last.
 * @return 1 when it is listed, else 0.
 */
static int
d_internal_desc_en_numbered(
    uint64_t           _value,
    const char* const* _list
)
{
    // each listed number, compared with the value
    for (size_t i = 0; _list[i] != NULL; ++i)
    {
        if ((uint64_t)strtoul(_list[i],
                              NULL,
                              10) == _value)
        {
            return 1;
        }
    }

    return 0;
}


//==============================================================================
// 2.  ARTICLES
//==============================================================================

/**
 * @brief The article a number takes, said as its leading group of three,
 *        commas skipped: the groups articles.def says take "an" (8, 11, 18,
 *        80...), else by its leading digit.
 *
 * @param[in] _word  the number's text, beginning with a digit.
 * @param[in] _size  its size in bytes.
 * @return "an" or "a".
 */
static const char*
d_internal_desc_en_number_article(
    const char* _word,
    size_t      _size
)
{
    uint64_t   value = 0;

    // the digits as a number, while it stays below 10^18
    for (size_t i = 0;
         ( (i < _size) &&
           (value < 1000000000000000000ull) );
         ++i)
    {
        // a digit adds to the number; a comma between groups is passed over
        if ( (_word[i] >= '0') &&
             (_word[i] <= '9') )
        {
            value = value * 10u + (uint64_t)(_word[i] - '0');
        }
        else if (_word[i] != ',')
        {
            break;
        }
    }

    // only the first group of three digits is heard first: drop the others
    while (value >= 1000u)
    {
        value /= 1000u;
    }

    // a first group said with a vowel: 11, 18, 80
    if (d_internal_desc_en_numbered(
            value,
            dj_internal_desc_en_articles_digits_an_groups))
    {
        return "an";
    }

    // otherwise the first digit decides: an 8
    while (value >= 10u)
    {
        value /= 10u;
    }

    return d_internal_desc_en_numbered(
               value,
               dj_internal_desc_en_articles_digits_an_leads) ? "an" : "a";
}

/*
d_desc_en_article
  The flags decide first: D_DESC_FLAG_AN and D_DESC_FLAG_A, and no word takes
"a". A number is said as its leading group of three
(d_internal_desc_en_number_article). A word said letter by letter
(D_DESC_FLAG_SPELLED, two capitals or more at its start, one letter, or a
letter and a hyphen) takes what its first letter's name takes. Then the
prefixes that take "an", those that take "a", and last whether its first
letter is a vowel.
*/
const char*
d_desc_en_article(
    const char* _word,
    size_t      _size,
    unsigned    _flags
)
{
    size_t   capitals = 0;
    char     first[2] = { 0 };

    // an entry flagged "an" takes it
    if (_flags & D_DESC_FLAG_AN)
    {
        return "an";
    }

    // an entry flagged "a", or no word, takes "a"
    if ( (_flags & D_DESC_FLAG_A)  ||
         (_word == NULL)           ||
         (_size == 0u) )
    {
        return "a";
    }

    // a number is said as its leading group: an 8, an 11, an 18, an 80
    if ( (_word[0] >= '0') &&
         (_word[0] <= '9') )
    {
        return d_internal_desc_en_number_article(_word,
                                                 _size);
    }

    // said letter by letter: SQL, HTML, a letter alone, SQLite
    for (size_t i = 0;
         ( (i < _size)        &&
           (_word[i] >= 'A')  &&
           (_word[i] <= 'Z') );
         ++i)
    {
        ++capitals;
    }

    first[0] = _word[0];
    first[1] = '\0';

    if ( (_flags & D_DESC_FLAG_SPELLED)  ||
         (capitals >= 2u)                ||
         (_size == 1u)                   ||
         ( (_size >= 2u) &&
           (_word[1] == '-') ) )
    {
        // a letter whose name starts with a vowel's sound: an S, an F
        if (d_internal_desc_en_listed(first,
                                      1u,
                                      dj_internal_desc_en_articles_spelled_an,
                                      0))
        {
            return "an";
        }

        return "a";
    }

    // a start said with a vowel's sound: an hour, an honest
    if (d_internal_desc_en_listed(_word,
                                  _size,
                                  dj_internal_desc_en_articles_an_prefixes,
                                  1))
    {
        return "an";
    }

    // a vowel said as a consonant: a unicorn, a one
    if (d_internal_desc_en_listed(_word,
                                  _size,
                                  dj_internal_desc_en_articles_a_prefixes,
                                  1))
    {
        return "a";
    }

    return d_internal_desc_en_listed(first,
                                     1u,
                                     dj_internal_desc_en_articles_vowels,
                                     0) ? "an" : "a";
}

/*
d_internal_desc_en_article
  English's article hook: d_desc_en_article, the language aside.
*/
const char*
d_internal_desc_en_article(
    const struct dj_desc_language* _language,
    const char*                    _word,
    size_t                         _size,
    unsigned                       _flags
)
{
    (void)_language;

    return d_desc_en_article(_word,
                             _size,
                             _flags);
}


//==============================================================================
// 3.  NUMBERS
//==============================================================================

/**
 * @brief Appends a word.
 *
 * @param[in,out] _o     the answer.
 * @param[in]     _word  the word.
 */
static void
d_internal_desc_en_word(
    struct dj_internal_desc_en_out* _o,
    const char*                     _word
)
{
    d_internal_desc_en_put(_o,
                           _word,
                           strlen(_word));

    return;
}

/**
 * @brief " and " where the flags want it, else a space: "one hundred and five".
 *
 * @param[in,out] _o      the answer.
 * @param[in]     _flags  D_DESC_EN_*; D_DESC_EN_AND asks for "and".
 */
static void
d_internal_desc_en_and(
    struct dj_internal_desc_en_out* _o,
    unsigned                        _flags
)
{
    d_internal_desc_en_word(_o,
                            " ");

    // "and" between the hundreds and the rest, when asked for
    if (_flags & D_DESC_EN_AND)
    {
        d_internal_desc_en_word(_o,
                                D_INTERNAL_DESC_EN_AND_WORD);
        d_internal_desc_en_word(_o,
                                " ");
    }

    return;
}

/**
 * @brief A group of three, 1 to 999, in words; its last word an ordinal's when
 *        _ordinal.
 *
 * @note A hundred with nothing after it ends the group, "hundred" or
 *       "hundredth". A ten and a unit are joined by a hyphen where
 *       D_DESC_EN_HYPHENS asks, else by a space.
 *
 * @param[in,out] _o        the answer.
 * @param[in]     _value    the group, 1 to 999.
 * @param[in]     _flags    D_DESC_EN_AND and D_DESC_EN_HYPHENS.
 * @param[in]     _ordinal  1 when the group's last word is the number's last,
 *                          an ordinal's, else 0.
 */
static void
d_internal_desc_en_group(
    struct dj_internal_desc_en_out* _o,
    unsigned                        _value,
    unsigned                        _flags,
    int                             _ordinal
)
{
    unsigned hundreds = _value / 100u;
    unsigned rest     = _value % 100u;

    // the hundreds: "three hundred"
    if (hundreds != 0u)
    {
        d_internal_desc_en_word(_o,
                                D_INTERNAL_DESC_EN_UNIT_WORD(hundreds));
        d_internal_desc_en_word(_o,
                                " ");

        // nothing after the hundreds: done
        if (rest == 0u)
        {
            d_internal_desc_en_word(_o,
                                    _ordinal
                                    ? D_INTERNAL_DESC_EN_HUNDREDTH_WORD
                                    : D_INTERNAL_DESC_EN_HUNDRED_WORD);

            return;
        }

        d_internal_desc_en_word(_o,
                                D_INTERNAL_DESC_EN_HUNDRED_WORD);
        d_internal_desc_en_and(_o,
                               _flags);
    }

    // under twenty: one word
    if (rest < 20u)
    {
        d_internal_desc_en_word(_o,
                                _ordinal ? D_INTERNAL_DESC_EN_UNIT_ORDINAL(rest)
                                         : D_INTERNAL_DESC_EN_UNIT_WORD(rest));

        return;
    }

    // a round ten: one word; otherwise the ten and the unit, joined
    if ((rest % 10u) == 0u)
    {
        d_internal_desc_en_word(
            _o,
            _ordinal ? D_INTERNAL_DESC_EN_TENS_ORDINAL(rest / 10u)
                     : D_INTERNAL_DESC_EN_TENS_WORD(rest / 10u));

        return;
    }

    d_internal_desc_en_word(_o,
                            D_INTERNAL_DESC_EN_TENS_WORD(rest / 10u));
    d_internal_desc_en_word(_o,
                            (_flags & D_DESC_EN_HYPHENS) ? "-" : " ");
    d_internal_desc_en_word(
        _o,
        _ordinal ? D_INTERNAL_DESC_EN_UNIT_ORDINAL(rest % 10u)
                 : D_INTERNAL_DESC_EN_UNIT_WORD(rest % 10u));

    return;
}

/**
 * @brief Writes a whole number's groups of three in words, from the largest
 *        scale down: each after a space, or after ", " where
 *        D_DESC_EN_COMMAS asks; D_DESC_EN_AND puts "and" before a last part
 *        under a hundred.
 *
 * @param[in,out] _o          the buffer.
 * @param[in]     _magnitude  the number's magnitude, not 0.
 * @param[in]     _flags      D_DESC_EN_*.
 * @param[in]     _ordinal    1 for the ordinal, else 0.
 */
static void
d_internal_desc_en_scales(
    struct dj_internal_desc_en_out* _o,
    uint64_t                        _magnitude,
    unsigned                        _flags,
    int                             _ordinal
)
{
    static const uint64_t   power[7] =
    {
        1ull, 1000ull, 1000000ull, 1000000000ull, 1000000000000ull,
        1000000000000000ull, 1000000000000000000ull
    };
    unsigned                groups[7] = { 0 };
    uint64_t                left = 0u;
    int                     top = 0;
    int                     last = 0;
    int                     i = 0;
    int                     wrote = 0;

    // the number in groups of three digits, the lowest first
    for (i = 0, left = _magnitude; i < 7; ++i)
    {
        groups[i] = (unsigned)(left % 1000u);
        left     /= 1000u;
    }

    // the highest group that is not zero
    for (top = 6;
         ( (top > 0) &&
           (groups[top] == 0u) );
         --top)
    {
    }

    // the lowest group that is not zero
    for (last = 0;
         ( (last < 7) &&
           (groups[last] == 0u) );
         ++last)
    {
    }

    // each group from the highest down, with its scale
    for (i = top, left = _magnitude; i >= 0; --i)
    {
        // a group of zero says nothing
        if (groups[i] == 0u)
        {
            continue;
        }

        // "and" before a last group under a hundred, when asked for
        if ( (wrote)                   &&
             (_flags & D_DESC_EN_AND)  &&
             (left < 100u) )
        {
            d_internal_desc_en_and(_o,
                                   _flags);
        }
        else if (wrote)
        {
            d_internal_desc_en_word(_o,
                                    (_flags & D_DESC_EN_COMMAS) ? ", " : " ");
        }

        d_internal_desc_en_group(_o,
                                 groups[i],
                                 _flags,
                                 ( (_ordinal)   &&
                                   (i == last)  &&
                                   (i == 0) ));

        // every group but the last takes its scale: thousand, million
        if (i != 0)
        {
            d_internal_desc_en_word(_o,
                                    " ");
            d_internal_desc_en_word(
                _o,
                ( (_ordinal) &&
                  (i == last) )
                    ? D_INTERNAL_DESC_EN_SCALE_ORDINAL((unsigned)i)
                    : D_INTERNAL_DESC_EN_SCALE_WORD((unsigned)i));
        }

        wrote = 1;
        left %= power[i];
    }

    return;
}

/**
 * @brief A whole number in words, cardinal or ordinal, into a buffer.
 *
 * @note Groups of three go from the largest scale down
 *       (d_internal_desc_en_scales). A number below 0 begins with the
 *       negative word.
 *
 * @param[in]  _value     the number.
 * @param[in]  _flags     D_DESC_EN_*.
 * @param[in]  _ordinal   1 for the ordinal, else 0.
 * @param[out] _out       the buffer; not written when _capacity is 0.
 * @param[in]  _capacity  its size in bytes.
 * @return the bytes the words need, the NUL aside, as snprintf counts them.
 */
static size_t
d_internal_desc_en_number(
    int64_t  _value,
    unsigned _flags,
    int      _ordinal,
    char*    _out,
    size_t   _capacity
)
{
    struct dj_internal_desc_en_out o = { 0 };

    o.out      = _out;
    o.capacity = _capacity;
    o.at       = 0;

    // zero is its own word
    if (_value == 0)
    {
        d_internal_desc_en_word(&o,
                                _ordinal ? D_INTERNAL_DESC_EN_UNIT_ORDINAL(0)
                                         : D_INTERNAL_DESC_EN_UNIT_WORD(0));

        return d_internal_desc_en_end(&o);
    }

    // a negative number starts with "minus"
    if (_value < 0)
    {
        d_internal_desc_en_word(&o,
                                D_INTERNAL_DESC_EN_NEGATIVE);
        d_internal_desc_en_word(&o,
                                " ");
    }

    d_internal_desc_en_scales(&o,
                              (_value < 0) ? (uint64_t)0 - (uint64_t)_value
                                           : (uint64_t)_value,
                              _flags,
                              _ordinal);

    return d_internal_desc_en_end(&o);
}

/*
d_desc_en_cardinal
  d_internal_desc_en_number, its cardinal.
*/
size_t
d_desc_en_cardinal(
    int64_t  _value,
    unsigned _flags,
    char*    _out,
    size_t   _capacity
)
{
    return d_internal_desc_en_number(_value,
                                     _flags,
                                     0,
                                     _out,
                                     _capacity);
}

/*
d_desc_en_ordinal
  d_internal_desc_en_number, its ordinal.
*/
size_t
d_desc_en_ordinal(
    int64_t  _value,
    unsigned _flags,
    char*    _out,
    size_t   _capacity
)
{
    return d_internal_desc_en_number(_value,
                                     _flags,
                                     1,
                                     _out,
                                     _capacity);
}

/*
d_internal_desc_en_number_write
  English's hook that writes a number in words. A whole number, cardinal or
ordinal, goes to d_internal_desc_en_number; a decimal is its whole part, the
point word, and each digit after it by name ("three point one four"). An ordinal
that is not whole has no words: 0, and the buffer is not written. English
numbers agree with nothing, so the features are not read.
*/
size_t
d_internal_desc_en_number_write(
    const struct dj_desc_language* _language,
    const struct dj_desc_number*   _value,
    unsigned                       _flags,
    dj_desc_features               _features,
    char*                          _out,
    size_t                         _capacity
)
{
    struct dj_internal_desc_en_out   o = { 0 };
    struct dj_desc_number            whole = { 0 };
    char                             digits[48] = { 0 };
    int64_t                          integer = 0;
    size_t                           point = 0u;

    // English numbers agree with nothing
    (void)_language;
    (void)_features;

    // a whole number: in words
    if (d_desc_internal_number_integer(_value,
                                       &integer) == 0)
    {
        return d_internal_desc_en_number(integer,
                                         _flags,
                                         _value->ordinal != 0u,
                                         _out,
                                         _capacity);
    }

    // an ordinal with a fraction is not said
    if (_value->ordinal != 0u)
    {
        return 0;
    }

    // a decimal: its whole part, "point", and each digit after
    const size_t n = d_desc_internal_number_write_digits(_value,
                                                         ",",
                                                         ".",
                                                         0,
                                                         digits,
                                                         sizeof(digits));

    // the digits up to the point
    for (point = 0;
         ( (point < n) &&
           (digits[point] != '.') );
         ++point)
    {
    }

    whole.digits   = 0;
    whole.exponent = 0;

    // the whole part, read from its digits
    for (size_t i = (digits[0] == '-') ? 1u : 0u; i < point; ++i)
    {
        whole.digits = whole.digits * 10 + (digits[i] - '0');
    }

    o.out      = _out;
    o.capacity = _capacity;
    o.at       = 0;

    // a negative number starts with "minus"
    if (digits[0] == '-')
    {
        d_internal_desc_en_word(&o,
                                D_INTERNAL_DESC_EN_NEGATIVE);
        d_internal_desc_en_word(&o,
                                " ");
    }

    o.at += d_internal_desc_en_number(whole.digits,
                                      _flags,
                                      0,
                                      (o.at < _capacity) ? _out + o.at : NULL,
                                      (o.at < _capacity) ? _capacity - o.at
                                                         : 0u);
    d_internal_desc_en_word(&o,
                            " ");
    d_internal_desc_en_word(&o,
                            D_INTERNAL_DESC_EN_POINT);

    // each digit after the point, one word each
    for (size_t i = point + 1u; i < n; ++i)
    {
        d_internal_desc_en_word(&o,
                                " ");
        d_internal_desc_en_word(
            &o,
            D_INTERNAL_DESC_EN_UNIT_WORD((unsigned)(digits[i] - '0')));
    }

    return d_internal_desc_en_end(&o);
}

/**
 * @brief Whether a word is a text, byte for byte.
 *
 * @param[in] _word  the word.
 * @param[in] _size  its size in bytes.
 * @param[in] _what  the text.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_en_is(
    const char* _word,
    size_t      _size,
    const char* _what
)
{
    return ( (strlen(_what) == _size) &&
             (memcmp(_word,
                     _what,
                     _size) == 0) )
               ? 1 : 0;
}

/**
 * @brief Whether a word is one of a list's, byte for byte.
 *
 * @param[in] _word  the word.
 * @param[in] _size  its size in bytes.
 * @param[in] _list  the list, `NULL` after its last.
 * @return 1 when it is listed, else 0.
 */
static int
d_internal_desc_en_one_of(
    const char*        _word,
    size_t             _size,
    const char* const* _list
)
{
    // each listed word, compared whole
    for (size_t i = 0; _list[i] != NULL; ++i)
    {
        if (d_internal_desc_en_is(_word,
                                  _size,
                                  _list[i]))
        {
            return 1;
        }
    }

    return 0;
}

// D_INTERNAL_DESC_EN_UNIT, _TEEN, _TENS, _HUNDRED, _SCALE
//   constants: what a number word is, its class; 0 is none.

// D_INTERNAL_DESC_EN_UNIT
//   constant: a unit, zero to nine.
#define D_INTERNAL_DESC_EN_UNIT      1

// D_INTERNAL_DESC_EN_TEEN
//   constant: ten to nineteen.
#define D_INTERNAL_DESC_EN_TEEN      2

// D_INTERNAL_DESC_EN_TENS
//   constant: twenty to ninety.
#define D_INTERNAL_DESC_EN_TENS      3

// D_INTERNAL_DESC_EN_HUNDRED
//   constant: hundred.
#define D_INTERNAL_DESC_EN_HUNDRED   4

// D_INTERNAL_DESC_EN_SCALE
//   constant: a scale, thousand and up.
#define D_INTERNAL_DESC_EN_SCALE     5

/**
 * @brief What a number word is: its class, its value, and whether it is an
 *        ordinal's.
 *
 * @param[in]  _word     the word.
 * @param[in]  _size     its size in bytes.
 * @param[out] _value    its value: 0 to 19, a ten, 100, or a scale's power of a
 *                       thousand; written over for a word that is none.
 * @param[out] _ordinal  1 when it is an ordinal's word, else 0.
 * @return its class, D_INTERNAL_DESC_EN_UNIT to D_INTERNAL_DESC_EN_SCALE, or 0
 *         when it is no number word.
 */
static int
d_internal_desc_en_class(
    const char* _word,
    size_t      _size,
    uint64_t*   _value,
    int*        _ordinal
)
{
    unsigned i = 0u;

    *_ordinal = 0;

    // the units, zero to nineteen
    for (i = 0; i < 20u; ++i)
    {
        if ( (strlen(D_INTERNAL_DESC_EN_UNIT_WORD(i)) == _size) &&
             (memcmp(D_INTERNAL_DESC_EN_UNIT_WORD(i),
                     _word,
                     _size) == 0) )
        {
            *_value = i;

            return (i < 10u) ? D_INTERNAL_DESC_EN_UNIT
                             : D_INTERNAL_DESC_EN_TEEN;
        }

        if ( (strlen(D_INTERNAL_DESC_EN_UNIT_ORDINAL(i)) == _size) &&
             (memcmp(D_INTERNAL_DESC_EN_UNIT_ORDINAL(i),
                     _word,
                     _size) == 0) )
        {
            *_value   = i;
            *_ordinal = 1;

            return (i < 10u) ? D_INTERNAL_DESC_EN_UNIT
                             : D_INTERNAL_DESC_EN_TEEN;
        }
    }

    // the tens, twenty to ninety
    for (i = 2; i < 10u; ++i)
    {
        if ( (strlen(D_INTERNAL_DESC_EN_TENS_WORD(i)) == _size) &&
             (memcmp(D_INTERNAL_DESC_EN_TENS_WORD(i),
                     _word,
                     _size) == 0) )
        {
            *_value = i * 10u;

            return D_INTERNAL_DESC_EN_TENS;
        }

        if ( (strlen(D_INTERNAL_DESC_EN_TENS_ORDINAL(i)) == _size) &&
             (memcmp(D_INTERNAL_DESC_EN_TENS_ORDINAL(i),
                     _word,
                     _size) == 0) )
        {
            *_value   = i * 10u;
            *_ordinal = 1;

            return D_INTERNAL_DESC_EN_TENS;
        }
    }

    if (d_internal_desc_en_is(_word,
                              _size,
                              D_INTERNAL_DESC_EN_HUNDRED_WORD))
    {
        *_value = 100u;

        return D_INTERNAL_DESC_EN_HUNDRED;
    }

    if (d_internal_desc_en_is(_word,
                              _size,
                              D_INTERNAL_DESC_EN_HUNDREDTH_WORD))
    {
        *_value   = 100u;
        *_ordinal = 1;

        return D_INTERNAL_DESC_EN_HUNDRED;
    }

    // the scales, thousand and up
    for (i = 1, *_value = 1000u; i < 7u; ++i, *_value *= 1000u)
    {
        if ( (strlen(D_INTERNAL_DESC_EN_SCALE_WORD(i)) == _size) &&
             (memcmp(D_INTERNAL_DESC_EN_SCALE_WORD(i),
                     _word,
                     _size) == 0) )
        {
            return D_INTERNAL_DESC_EN_SCALE;
        }

        if ( (strlen(D_INTERNAL_DESC_EN_SCALE_ORDINAL(i)) == _size) &&
             (memcmp(D_INTERNAL_DESC_EN_SCALE_ORDINAL(i),
                     _word,
                     _size) == 0) )
        {
            *_ordinal = 1;

            return D_INTERNAL_DESC_EN_SCALE;
        }
    }

    return 0;
}

/**
 * @brief Whether a word is a joiner a number in words keeps where a number
 *        word follows: a hyphen between a ten and a unit, "and" after a
 *        hundred or a scale, a comma after a scale.
 *
 * @param[in] _word    the word.
 * @param[in] _size    its size in bytes.
 * @param[in] _before  the last number word's class, 0 none.
 * @param[in] _group   the group read so far.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_en_joiner(
    const char* _word,
    size_t      _size,
    int         _before,
    uint64_t    _group
)
{
    return ( ( (d_internal_desc_en_is(_word,
                                      _size,
                                      "-"))          &&
               (_before == D_INTERNAL_DESC_EN_TENS)  &&
               ((_group % 10u) == 0u) )                     ||
             ( (d_internal_desc_en_is(_word,
                                      _size,
                                      D_INTERNAL_DESC_EN_AND_WORD)) &&
               ( (_before == D_INTERNAL_DESC_EN_HUNDRED) ||
                 (_before == D_INTERNAL_DESC_EN_SCALE) ) )  ||
             ( (d_internal_desc_en_is(_word,
                                      _size,
                                      ",")) &&
               (_before == D_INTERNAL_DESC_EN_SCALE) ) );
}

/**
 * @brief Whether a number word of a class may come next in a number in
 *        words: zero stands alone; a unit not after a unit, a teen, or a ten
 *        with its unit; a teen or a ten not after a number under a hundred;
 *        hundred after a unit alone; a scale after a group, below the one
 *        before it.
 *
 * @param[in] _class      its class, 0 for no number word.
 * @param[in] _value      its value.
 * @param[in] _before     the last number word's class, 0 none.
 * @param[in] _group      the group read so far.
 * @param[in] _scale_was  the last scale's value.
 * @return 1 when it may, else 0.
 */
static int
d_internal_desc_en_follows(
    int      _class,
    uint64_t _value,
    int      _before,
    uint64_t _group,
    uint64_t _scale_was
)
{
    switch (_class)
    {
        case D_INTERNAL_DESC_EN_UNIT:
            return !( ( (_value == 0u) &&
                        (_before != 0) )                    ||
                      (_before == D_INTERNAL_DESC_EN_UNIT)  ||
                      (_before == D_INTERNAL_DESC_EN_TEEN)  ||
                      ( (_before == D_INTERNAL_DESC_EN_TENS) &&
                        ((_group % 10u) != 0u) ) );

        case D_INTERNAL_DESC_EN_TEEN:
        case D_INTERNAL_DESC_EN_TENS:
            return ( (_before != D_INTERNAL_DESC_EN_UNIT)  &&
                     (_before != D_INTERNAL_DESC_EN_TEEN)  &&
                     (_before != D_INTERNAL_DESC_EN_TENS) );

        case D_INTERNAL_DESC_EN_HUNDRED:
            return ( (_before == D_INTERNAL_DESC_EN_UNIT)  &&
                     (_group < 10u)                        &&
                     (_group != 0u) );

        case D_INTERNAL_DESC_EN_SCALE:
            return ( (_group != 0u)                         &&
                     (_value < _scale_was)                  &&
                     (_before != D_INTERNAL_DESC_EN_SCALE)  &&
                     (_before != 0) );

        default:
            return 0;
    }
}

/**
 * @brief Reads "point" and digits after a cardinal read in words, up to 12
 *        places: "three point one four".
 *
 * @param[in]     _words     the words.
 * @param[in]     _sizes     their sizes in bytes.
 * @param[in]     _count     how many.
 * @param[in]     _good      the words the cardinal took.
 * @param[in]     _whole     the cardinal's magnitude.
 * @param[in]     _negative  1 when it began with its negative word.
 * @param[in,out] _out       the number: its digits and exponent, when any
 *                           place is read.
 * @return the words read in all.
 */
static size_t
d_internal_desc_en_point(
    const char* const*     _words,
    const size_t*          _sizes,
    size_t                 _count,
    size_t                 _good,
    int64_t                _whole,
    int                    _negative,
    struct dj_desc_number* _out
)
{
    int64_t    digits = _whole;
    uint64_t   value = 0u;
    int        places = 0;
    int        ordinal = 0;

    // no "point" after the whole number, or nothing after it: the number as
    // read
    if ( (_good + 1u >= _count) ||
         (!d_internal_desc_en_is(_words[_good],
                                 _sizes[_good],
                                 D_INTERNAL_DESC_EN_POINT)) )
    {
        return _good;
    }

    // the digits after the point, one word each, up to twelve
    for (size_t i = _good + 1u;
         ( (i < _count) &&
           (places < 12) );
         ++i)
    {
        // a word that is no unit, or an ordinal, or too many digits, ends them
        if ( (d_internal_desc_en_class(_words[i],
                                       _sizes[i],
                                       &value,
                                       &ordinal) !=
              D_INTERNAL_DESC_EN_UNIT)  ||
             (ordinal)                  ||
             (digits > INT64_MAX / 10) )
        {
            break;
        }

        digits = digits * 10 + (int64_t)value;
        ++places;
    }

    // no digit after the point: "point" is not the number's
    if (places == 0)
    {
        return _good;
    }

    _out->digits   = _negative ? -digits : digits;
    _out->exponent = (int16_t)-places;

    return _good + 1u + (size_t)places;
}

/**
 * @brief Whether the word at _words[_at] is "a" read as one: before hundred
 *        or a scale ("a hundred", "a million").
 *
 * @param[in] _words  the words.
 * @param[in] _sizes  their sizes in bytes.
 * @param[in] _count  how many.
 * @param[in] _at     the word.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_en_a_one(
    const char* const* _words,
    const size_t*      _sizes,
    size_t             _count,
    size_t             _at
)
{
    uint64_t   value = 0u;
    int        ordinal = 0;

    // "a" counts as one only before another word
    if ( (_at + 1u >= _count) ||
         (!d_internal_desc_en_is(_words[_at],
                                 _sizes[_at],
                                 D_INTERNAL_DESC_EN_ONE)) )
    {
        return 0;
    }

    const int cls = d_internal_desc_en_class(_words[_at + 1u],
                                             _sizes[_at + 1u],
                                             &value,
                                             &ordinal);

    return ( (cls == D_INTERNAL_DESC_EN_HUNDRED) ||
             (cls == D_INTERNAL_DESC_EN_SCALE) );
}

/**
 * @brief Adds a number word to a number in words: a hundred multiplies the
 *        group; a scale closes the group, multiplied, into the total; any
 *        other is added to the group.
 *
 * @param[in]     _class      the word's class.
 * @param[in]     _value      its value.
 * @param[in,out] _total      the scales read so far.
 * @param[in,out] _group      the group read so far.
 * @param[in,out] _scale_was  the last scale's value.
 * @return 0, or -1 when the number would pass INT64_MAX: reading stops
 *         before the word.
 */
static int
d_internal_desc_en_add(
    int       _class,
    uint64_t  _value,
    uint64_t* _total,
    uint64_t* _group,
    uint64_t* _scale_was
)
{
    if (_class == D_INTERNAL_DESC_EN_HUNDRED)
    {
        *_group *= 100u;
    }
    else if (_class != D_INTERNAL_DESC_EN_SCALE)
    {
        *_group += _value;
    }
    else if (*_group > (uint64_t)INT64_MAX / _value)
    {
        return -1;
    }
    else
    {
        *_total    += *_group * _value;
        *_group     = 0;
        *_scale_was = _value;
    }

    return (*_total + *_group > (uint64_t)INT64_MAX) ? -1 : 0;
}

/*
d_internal_desc_en_number_read
  Reads a number in words from the start of _words: groups in order, a scale
only below the one before it ("a million and two thousand" is not one), a hyphen
only between a ten and a unit, "and" after a hundred or a scale, a comma after a
scale (d_internal_desc_en_joiner, d_internal_desc_en_follows), "a" before
hundred or a scale, "negative" or "minus" first, "point" and digits after a
cardinal (d_internal_desc_en_point). The longest such run is read, and an
ordinal's word ends it; a number past INT64_MAX ends it before that word. It
answers how many words it read, and sets _out only when that is not 0.
*/
size_t
d_internal_desc_en_number_read(
    const struct dj_desc_language* _language,
    const char* const*             _words,
    const size_t*                  _sizes,
    size_t                         _count,
    struct dj_desc_number*         _out
)
{
    uint64_t   total     = 0;
    uint64_t   group     = 0;
    uint64_t   value     = 0;
    uint64_t   scale_was = (uint64_t)-1;
    size_t     good      = 0;
    int64_t    good_v    = 0;
    int        good_ord  = 0;
    int        before    = 0;   // the last word's class, 0 none
    int        ordinal   = 0;

    (void)_language;

    int negative = ( (_count != 0u) &&
                     (d_internal_desc_en_one_of(
                          _words[0],
                          _sizes[0],
                          dj_internal_desc_en_numbers_negative)) );
    size_t i = (size_t)negative;

    for (; i < _count; ++i)
    {
        // joiners: kept only when a number word follows them
        if (d_internal_desc_en_joiner(_words[i],
                                      _sizes[i],
                                      before,
                                      group))
        {
            continue;
        }

        // "a" before hundred or a scale: one
        if ( (before == 0) &&
             (d_internal_desc_en_a_one(_words,
                                       _sizes,
                                       _count,
                                       i)) )
        {
            group  = 1;
            before = D_INTERNAL_DESC_EN_UNIT;

            continue;
        }

        const int cls = d_internal_desc_en_class(_words[i],
                                                 _sizes[i],
                                                 &value,
                                                 &ordinal);

        // a word that cannot follow the one before ends the number
        if (!d_internal_desc_en_follows(cls,
                                        value,
                                        before,
                                        group,
                                        scale_was))
        {
            break;
        }

        if (d_internal_desc_en_add(cls,
                                   value,
                                   &total,
                                   &group,
                                   &scale_was) != 0)
        {
            break;
        }

        before = cls;

        good     = i + 1u;
        good_v   = (int64_t)(total + group);
        good_ord = ordinal;

        if (ordinal)
        {
            break;
        }
    }

    if (good == 0u)
    {
        return 0;
    }

    _out->digits   = negative ? -good_v : good_v;
    _out->exponent = 0;
    _out->ordinal  = (uint8_t)good_ord;
    _out->form     = D_DESC_NUMBER_WORDS;

    // "point" and digits, after a cardinal
    return good_ord ? good
                    : d_internal_desc_en_point(_words,
                                               _sizes,
                                               _count,
                                               good,
                                               good_v,
                                               negative,
                                               _out);
}


#endif  // D_CFG_DESC_ENGLISH
