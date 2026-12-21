/*******************************************************************************
* djinterp [desc]                                                      desc_fr.c
*
*   desc's French, as code: what its tables cannot hold (DS120). The pack
* itself is data (res/desc/fr/, made C in desc_fr_data.c): its profile, layout,
* forms and the rules that make them, orthography, messages, and core lexicon
* and grammar. Here are its hooks, the functions the pack names: its numbers
* read and written in words. Their words are the data's still (numbers.def);
* how the words combine is this file's, in the traditional spelling that
* text/number_to_string_fr.h writes by default ("vingt et un",
* "quatre-vingt-dix").
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_fr.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_fr.h"  // corresponding header

// std
#include <stddef.h>  // NULL, size_t
#include <string.h>  // memcmp, memcpy, strlen
// djinterp
#include "./desc_internal.h"  // the engine's parts
#include "./desc_fr_data.h"   // its words' tables
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint64_t,
                                                       // INT64_MAX

#if D_CFG_DESC_FRENCH


/*
TABLE OF CONTENTS
=================
1.  WRITING OUT
2.  WRITING NUMBERS
3.  READING NUMBERS
*/


//==============================================================================
// 1.  WRITING OUT
//==============================================================================

// dj_internal_desc_fr_out
//   struct: an answer being written: the buffer, its size, and how many bytes
// the whole answer wants so far.
struct dj_internal_desc_fr_out
{
    char*  out;
    size_t capacity;
    size_t at;
};

/**
 * @brief Puts text into an answer: as much as fits, the last byte kept for
 *        the NUL, every byte counted.
 *
 * @param[in,out] _o     the answer.
 * @param[in]     _text  the text.
 */
static void
d_internal_desc_fr_put(
    struct dj_internal_desc_fr_out* _o,
    const char*                     _text
)
{
    // each byte that fits
    for (size_t i = 0; _text[i] != '\0'; ++i)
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
d_internal_desc_fr_end(
    struct dj_internal_desc_fr_out* _o
)
{
    // the text ends, where the buffer has room for it
    if (_o->capacity != 0u)
    {
        _o->out[(_o->at < _o->capacity) ? _o->at : _o->capacity - 1u] = '\0';
    }

    return _o->at;
}


//==============================================================================
// 2.  WRITING NUMBERS
//==============================================================================

// D_INTERNAL_DESC_FR_WORDS
//   constant: room for a number's last word as it is built: its ordinal's
// ending added.
#define D_INTERNAL_DESC_FR_WORDS 64u

/**
 * @brief A number below twenty: a unit, or dix and a unit (dix-sept).
 *
 * @param[in,out] _o  the answer.
 * @param[in]     _n  the number, below twenty.
 */
static void
d_internal_desc_fr_below_twenty(
    struct dj_internal_desc_fr_out* _o,
    unsigned                        _n
)
{
    // zéro to seize
    if (_n <= 16u)
    {
        d_internal_desc_fr_put(_o,
                               dj_internal_desc_fr_numbers_units[_n]);

        return;
    }

    d_internal_desc_fr_put(_o,
                           dj_internal_desc_fr_numbers_dix[0]);
    d_internal_desc_fr_put(_o,
                           "-");
    d_internal_desc_fr_put(_o,
                           dj_internal_desc_fr_numbers_units[_n - 10u]);

    return;
}

/**
 * @brief A number below a hundred, in the traditional spelling: a hyphen
 *        inside a compound, "et" spaced before un and onze ("vingt et un",
 *        "soixante et onze"), soixante-dix to quatre-vingt-dix-neuf; "vingts"
 *        where quatre-vingts ends the number.
 *
 * @param[in,out] _o     the answer.
 * @param[in]     _n     the number, below a hundred.
 * @param[in]     _last  1 where nothing follows it but a noun's scale.
 */
static void
d_internal_desc_fr_below_hundred_said(
    struct dj_internal_desc_fr_out* _o,
    unsigned                        _n,
    int                             _last
)
{
    unsigned ten  = _n / 10u;
    unsigned unit = _n % 10u;

    // below twenty
    if (_n < 20u)
    {
        d_internal_desc_fr_below_twenty(_o,
                                        _n);

        return;
    }

    // soixante-dix to soixante-dix-neuf, and quatre-vingt-dix-neuf: sixty or
    // eighty, and what is below twenty
    if ( (ten == 7u) ||
         (ten == 9u) )
    {
        unit += 10u;
        ten  -= 1u;
    }

    // quatre-vingt(s), else the ten's own word
    if (ten == 8u)
    {
        d_internal_desc_fr_put(_o,
                               dj_internal_desc_fr_numbers_units[4]);
        d_internal_desc_fr_put(_o,
                               "-");
        d_internal_desc_fr_put(_o,
                               dj_internal_desc_fr_numbers_tens[0]);

        // quatre-vingts, where it ends the number
        if ( (unit == 0u) &&
             _last )
        {
            d_internal_desc_fr_put(_o,
                                   "s");
        }
    }
    else
    {
        d_internal_desc_fr_put(_o,
                               dj_internal_desc_fr_numbers_tens[ten - 2u]);
    }

    // nothing after it
    if (unit == 0u)
    {
        return;
    }

    // et un, et onze, but quatre-vingt-un, quatre-vingt-onze
    if ( ( (unit == 1u) ||
           (unit == 11u) ) &&
         (ten != 8u) )
    {
        d_internal_desc_fr_put(_o,
                               " ");
        d_internal_desc_fr_put(_o,
                               dj_internal_desc_fr_numbers_and[0]);
        d_internal_desc_fr_put(_o,
                               " ");
    }
    else
    {
        d_internal_desc_fr_put(_o,
                               "-");
    }

    d_internal_desc_fr_below_twenty(_o,
                                    unit);

    return;
}

/**
 * @brief A number below a thousand: its hundreds ("cent", "deux cents", "deux
 *        cent un") and what is below a hundred; "cents" and "vingts" only
 *        where they end the number or a noun's scale follows.
 *
 * @param[in,out] _o     the answer.
 * @param[in]     _n     the number, 1 to 999.
 * @param[in]     _last  1 where nothing follows it but a noun's scale
 *                       (million, milliard); 0 before mille.
 */
static void
d_internal_desc_fr_below_thousand_said(
    struct dj_internal_desc_fr_out* _o,
    unsigned                        _n,
    int                             _last
)
{
    const unsigned hundreds = _n / 100u;
    const unsigned rest     = _n % 100u;

    // no hundreds
    if (hundreds == 0u)
    {
        d_internal_desc_fr_below_hundred_said(_o,
                                              rest,
                                              _last);

        return;
    }

    // deux cents: the hundreds' count first, but for one
    if (hundreds > 1u)
    {
        d_internal_desc_fr_put(_o,
                               dj_internal_desc_fr_numbers_units[hundreds]);
        d_internal_desc_fr_put(_o,
                               " ");
    }

    d_internal_desc_fr_put(_o,
                           dj_internal_desc_fr_numbers_hundred[0]);

    // cents where it ends the number
    if ( (rest == 0u)     &&
         (hundreds > 1u)  &&
         _last )
    {
        d_internal_desc_fr_put(_o,
                               "s");
    }

    // what is below a hundred
    if (rest != 0u)
    {
        d_internal_desc_fr_put(_o,
                               " ");
        d_internal_desc_fr_below_hundred_said(_o,
                                              rest,
                                              _last);
    }

    return;
}

/**
 * @brief A whole number's cardinal, masculine: zéro; "moins" and the rest; its
 *        milliards, millions and milliers, each its count before it ("deux
 *        millions", "mille", "deux mille"), then what is below a thousand.
 *
 * @param[in,out] _o      the answer.
 * @param[in]     _value  the number.
 */
static void
d_internal_desc_fr_cardinal_said(
    struct dj_internal_desc_fr_out* _o,
    int64_t                         _value
)
{
    static const uint64_t powers[] = { 1000000000000000000u,
                                       1000000000000000u, 1000000000000u,
                                       1000000000u, 1000000u, 1000u };
    uint64_t              n = (_value < 0) ? (uint64_t)(-(_value + 1)) + 1u
                                           : (uint64_t)_value;
    int                   said = 0;

    // zéro
    if (n == 0u)
    {
        d_internal_desc_fr_put(_o,
                               dj_internal_desc_fr_numbers_units[0]);

        return;
    }

    // moins
    if (_value < 0)
    {
        d_internal_desc_fr_put(_o,
                               dj_internal_desc_fr_numbers_negative[0]);
        d_internal_desc_fr_put(_o,
                               " ");
    }

    // each scale, the largest first: trillion (5) to mille (0)
    for (size_t k = 0; k < 6u; ++k)
    {
        const unsigned count = (unsigned)(n / powers[k]);

        // none of it
        if (count == 0u)
        {
            continue;
        }

        n -= (uint64_t)count * powers[k];

        // a space after what was said
        if (said)
        {
            d_internal_desc_fr_put(_o,
                                   " ");
        }

        // mille alone for one thousand, else its count before it
        if ( (k != 5u) ||
             (count != 1u) )
        {
            d_internal_desc_fr_below_thousand_said(_o,
                                                   count,
                                                   (k != 5u));
            d_internal_desc_fr_put(_o,
                                   " ");
        }

        d_internal_desc_fr_put(_o,
                               dj_internal_desc_fr_numbers_scales[5u - k]);

        // millions, milliards: a noun's plural
        if ( (k != 5u) &&
             (count > 1u) )
        {
            d_internal_desc_fr_put(_o,
                                   "s");
        }

        said = 1;
    }

    // what is below a thousand
    if (n != 0u)
    {
        if (said)
        {
            d_internal_desc_fr_put(_o,
                                   " ");
        }

        d_internal_desc_fr_below_thousand_said(_o,
                                               (unsigned)n,
                                               1);
    }

    return;
}

/*
d_desc_fr_cardinal
  A whole number's cardinal (d_internal_desc_fr_cardinal_said), with "un" made
"une" where it ends the number and is feminine: "une", "vingt et une",
"quatre-vingt-une".
*/
size_t
d_desc_fr_cardinal(
    int64_t _value,
    int     _feminine,
    char*   _out,
    size_t  _capacity
)
{
    struct dj_internal_desc_fr_out o = { NULL, 0u, 0u };
    const size_t                   n = strlen(
        dj_internal_desc_fr_numbers_units[1]);

    o.out      = _out;
    o.capacity = _capacity;
    d_internal_desc_fr_cardinal_said(&o,
                                     _value);

    // un at its end, feminine: une
    if ( _feminine           &&
         (o.at >= n)         &&
         (o.at < _capacity)  &&
         (memcmp(_out + o.at - n,
                 dj_internal_desc_fr_numbers_units[1],
                 n) == 0)    &&
         ( (o.at == n)                   ||
           (_out[o.at - n - 1u] == ' ')  ||
           (_out[o.at - n - 1u] == '-') ) )
    {
        d_internal_desc_fr_put(&o,
                               dj_internal_desc_fr_numbers_une[0] + n);
    }

    return d_internal_desc_fr_end(&o);
}

/*
d_desc_fr_ordinal
  A whole number's ordinal: premier, or première for a feminine, for one;
else its cardinal with its last word made an ordinal's, a final e dropped
(quatrième, onzième, millième), cinq made cinqu and neuf neuv, and a plural's
s dropped (deux centième).
*/
size_t
d_desc_fr_ordinal(
    int64_t _value,
    int     _feminine,
    char*   _out,
    size_t  _capacity
)
{
    struct dj_internal_desc_fr_out o = { NULL, 0u, 0u };
    char                           whole[160];
    size_t                         n = 0u;
    size_t                         start = 0u;

    o.out      = _out;
    o.capacity = _capacity;

    // premier, première
    if (_value == 1)
    {
        d_internal_desc_fr_put(&o,
                               dj_internal_desc_fr_numbers_first[_feminine
                                                                     ? 1
                                                                     : 0]);

        return d_internal_desc_fr_end(&o);
    }

    n = d_desc_fr_cardinal(_value,
                           0,
                           whole,
                           sizeof(whole));

    // too long to make an ordinal of: none
    if (n + 8u >= sizeof(whole))
    {
        return d_internal_desc_fr_end(&o);
    }

    // its last word's start
    for (start = n;
         ( (start > 0u)                &&
           (whole[start - 1u] != ' ')  &&
           (whole[start - 1u] != '-') );
         --start)
    {
    }

    // a plural's s dropped (cents, vingts, millions: not trois's), then a
    // final e; cinq and neuf changed
    if ( (n > start + 1u)        &&
         (whole[n - 1u] == 's')  &&
         (whole[n - 2u] != 'i') )
    {
        --n;
    }

    if (whole[n - 1u] == 'e')
    {
        --n;
    }
    else if (whole[n - 1u] == 'q')
    {
        whole[n++] = 'u';
    }
    else if ( (n >= start + 4u) &&
              (memcmp(whole + n - 4u,
                      "neuf",
                      4u) == 0) )
    {
        whole[n - 1u] = 'v';
    }

    whole[n] = '\0';
    d_internal_desc_fr_put(&o,
                           whole);
    d_internal_desc_fr_put(&o,
                           dj_internal_desc_fr_numbers_ordinal[0]);

    return d_internal_desc_fr_end(&o);
}

/*
d_internal_desc_fr_number_write
  French's hook that writes a number in words. A whole number, cardinal or
ordinal, in the gender its features say; a decimal is its whole part,
"virgule", and each digit after it by name ("trois virgule un quatre"). An
ordinal that is not whole has no words: 0, and the buffer is not written.
*/
size_t
d_internal_desc_fr_number_write(
    const struct dj_desc_language* _language,
    const struct dj_desc_number*   _value,
    unsigned                       _flags,
    dj_desc_features               _features,
    char*                          _out,
    size_t                         _capacity
)
{
    struct dj_internal_desc_fr_out   o = { NULL, 0u, 0u };
    char                             digits[48] = { 0 };
    int64_t                          integer = 0;
    int64_t                          whole = 0;
    size_t                           point = 0u;
    const int                        feminine = (_language != NULL) &&
                                                D_DESC_IS(_language,
                                                          _features,
                                                          GENDER,
                                                          FEM);

    // no flags of French's own yet
    (void)_flags;

    // a whole number: in words
    if (d_desc_internal_number_integer(_value,
                                       &integer) == 0)
    {
        return (_value->ordinal != 0u) ? d_desc_fr_ordinal(integer,
                                                           feminine,
                                                           _out,
                                                           _capacity)
                                       : d_desc_fr_cardinal(integer,
                                                            feminine,
                                                            _out,
                                                            _capacity);
    }

    // an ordinal with a fraction is not said
    if (_value->ordinal != 0u)
    {
        return 0;
    }

    // a decimal: its whole part, "virgule", and each digit after
    const size_t n = d_desc_internal_number_write_digits(_value,
                                                         "",
                                                         ".",
                                                         0,
                                                         digits,
                                                         sizeof(digits));

    // the digits up to the point, and the whole part they make
    for (point = (digits[0] == '-') ? 1u : 0u;
         ( (point < n) &&
           (digits[point] != '.') );
         ++point)
    {
        whole = whole * 10 + (digits[point] - '0');
    }

    o.out      = _out;
    o.capacity = _capacity;
    d_internal_desc_fr_cardinal_said(&o,
                                     (digits[0] == '-') ? -whole : whole);

    // -0,5: moins zéro
    if ( (digits[0] == '-') &&
         (whole == 0) )
    {
        o.at = 0u;
        d_internal_desc_fr_put(&o,
                               dj_internal_desc_fr_numbers_negative[0]);
        d_internal_desc_fr_put(&o,
                               " ");
        d_internal_desc_fr_put(&o,
                               dj_internal_desc_fr_numbers_units[0]);
    }

    d_internal_desc_fr_put(&o,
                           " ");
    d_internal_desc_fr_put(&o,
                           dj_internal_desc_fr_numbers_point[0]);

    // each digit after the point, one word each
    for (size_t i = point + 1u; i < n; ++i)
    {
        d_internal_desc_fr_put(&o,
                               " ");
        d_internal_desc_fr_put(
            &o,
            dj_internal_desc_fr_numbers_units[(unsigned)(digits[i] - '0')]);
    }

    return d_internal_desc_fr_end(&o);
}


//==============================================================================
// 3.  READING NUMBERS
//==============================================================================

// D_INTERNAL_DESC_FR_UNIT, _TEN, _HUNDRED, _SCALE
//   constants: a number word's kinds.
#define D_INTERNAL_DESC_FR_UNIT    1
#define D_INTERNAL_DESC_FR_TEN     2
#define D_INTERNAL_DESC_FR_HUNDRED 3
#define D_INTERNAL_DESC_FR_SCALE   4

// dj_internal_desc_fr_reader
//   struct: a number being read: its words, how many, where reading is, and
// whether the last word read was an ordinal's, which ends the number.
struct dj_internal_desc_fr_reader
{
    const char* const* words;
    const size_t*      sizes;
    size_t             count;
    size_t             at;
    int                ordinal;
};

/**
 * @brief Whether a word is a text, byte for byte.
 *
 * @param[in] _word  the word.
 * @param[in] _size  its size in bytes.
 * @param[in] _text  the text.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_fr_same(
    const char* _word,
    size_t      _size,
    const char* _text
)
{
    const size_t n = strlen(_text);

    return ( (_size == n) &&
             (memcmp(_word,
                     _text,
                     n) == 0) ) ? 1 : 0;
}

/**
 * @brief A word's place in a list, or -1.
 *
 * @param[in] _word  the word.
 * @param[in] _size  its size in bytes.
 * @param[in] _list  the list, `NULL` after its last.
 * @return its place, or -1 when it is not listed.
 */
static int
d_internal_desc_fr_place(
    const char*        _word,
    size_t             _size,
    const char* const* _list
)
{
    // each word the list has
    for (int k = 0; _list[k] != NULL; ++k)
    {
        if (d_internal_desc_fr_same(_word,
                                    _size,
                                    _list[k]))
        {
            return k;
        }
    }

    return -1;
}

/**
 * @brief A cardinal's word: a unit (zéro to seize, un and une alike), a ten
 *        (vingt to soixante, and the vingts of quatre-vingts), cent or cents,
 *        or a scale, singular or plural (mille, millions).
 *
 * @param[in]  _word   the word.
 * @param[in]  _size   its size in bytes.
 * @param[out] _value  its value: a unit's, a ten's, 100, or a scale's.
 * @return its kind (D_INTERNAL_DESC_FR_UNIT ...), or 0 for none.
 */
static int
d_internal_desc_fr_cardinal_word(
    const char* _word,
    size_t      _size,
    uint64_t*   _value
)
{
    static const uint64_t scales[] = { 1000u, 1000000u, 1000000000u,
                                       1000000000000u, 1000000000000000u,
                                       1000000000000000000u };
    int                   k = d_internal_desc_fr_place(
        _word,
        _size,
        dj_internal_desc_fr_numbers_units);

    // a unit, un and une alike
    if ( (k >= 0) ||
         d_internal_desc_fr_same(_word,
                                 _size,
                                 dj_internal_desc_fr_numbers_une[0]) )
    {
        *_value = (k >= 0) ? (uint64_t)k : 1u;

        return D_INTERNAL_DESC_FR_UNIT;
    }

    k = d_internal_desc_fr_place(_word,
                                 _size,
                                 dj_internal_desc_fr_numbers_tens);

    // a ten, and quatre-vingts' vingts
    if ( (k >= 0) ||
         d_internal_desc_fr_same(_word,
                                 _size,
                                 "vingts") )
    {
        *_value = (k >= 0) ? 20u + 10u * (uint64_t)k : 20u;

        return D_INTERNAL_DESC_FR_TEN;
    }

    // cent, cents
    if ( d_internal_desc_fr_same(_word,
                                 _size,
                                 dj_internal_desc_fr_numbers_hundred[0]) ||
         d_internal_desc_fr_same(_word,
                                 _size,
                                 "cents") )
    {
        *_value = 100u;

        return D_INTERNAL_DESC_FR_HUNDRED;
    }

    // a scale, singular or plural
    for (k = 0; dj_internal_desc_fr_numbers_scales[k] != NULL; ++k)
    {
        const char*  scale = dj_internal_desc_fr_numbers_scales[k];
        const size_t n     = strlen(scale);

        if ( ( (_size == n) ||
               ( (_size == n + 1u) &&
                 (_word[n] == 's') ) )  &&
             (memcmp(_word,
                     scale,
                     n) == 0) )
        {
            *_value = scales[k];

            return D_INTERNAL_DESC_FR_SCALE;
        }
    }

    return 0;
}

/**
 * @brief A number's word at the reading's place: a cardinal's, or an
 *        ordinal's, read as its cardinal's (deuxième: deux; cinquième: cinq;
 *        neuvième: neuf; quatrième: quatre; unième: un), and premier,
 *        première, second and seconde as 1 and 2.
 *
 * @param[in,out] _r      the reading: its ordinal set where the word is one.
 * @param[in]     _at     the word's place.
 * @param[out]    _value  its value.
 * @return its kind, or 0 for none.
 */
static int
d_internal_desc_fr_word(
    struct dj_internal_desc_fr_reader* _r,
    size_t                             _at,
    uint64_t*                          _value
)
{
    const char* const ending = dj_internal_desc_fr_numbers_ordinal[0];
    const size_t      e      = strlen(ending);
    const char*       word   = NULL;
    size_t            size   = 0u;
    char              stem[32];
    int               kind   = 0;

    // nothing there
    if (_at >= _r->count)
    {
        return 0;
    }

    word = _r->words[_at];
    size = _r->sizes[_at];

    // premier, première; second, seconde
    if ( (d_internal_desc_fr_place(word,
                                   size,
                                   dj_internal_desc_fr_numbers_first) >= 0)  ||
         d_internal_desc_fr_same(word,
                                 size,
                                 "second")                                   ||
         d_internal_desc_fr_same(word,
                                 size,
                                 "seconde") )
    {
        *_value     = (word[0] == 's') ? 2u : 1u;
        _r->ordinal = 1;

        return D_INTERNAL_DESC_FR_UNIT;
    }

    // a cardinal's word
    kind = d_internal_desc_fr_cardinal_word(word,
                                            size,
                                            _value);

    // or no ordinal's ending, or one too long: none
    if ( (kind != 0)                     ||
         (size <= e)                     ||
         (size - e + 2u > sizeof(stem))  ||
         (memcmp(word + size - e,
                 ending,
                 e) != 0) )
    {
        return kind;
    }

    size -= e;
    memcpy(stem,
           word,
           size);
    stem[size] = '\0';

    // cinquième, neuvième
    if ( (size >= 5u) &&
         (memcmp(stem + size - 5u,
                 "cinqu",
                 5u) == 0) )
    {
        stem[--size] = '\0';
    }
    else if ( (size >= 4u) &&
              (memcmp(stem + size - 4u,
                      "neuv",
                      4u) == 0) )
    {
        stem[size - 1u] = 'f';
    }

    kind = d_internal_desc_fr_cardinal_word(stem,
                                            size,
                                            _value);

    // quatrième, onzième, trentième, millième: the stem and its "e"
    if (kind == 0)
    {
        stem[size]      = 'e';
        stem[size + 1u] = '\0';
        kind            = d_internal_desc_fr_cardinal_word(stem,
                                                           size + 1u,
                                                           _value);
    }

    _r->ordinal = (kind != 0) ? 1 : 0;

    return kind;
}

/**
 * @brief Whether the reading's place is a hyphen, or "et", and a word after
 *        it.
 *
 * @param[in] _r     the reading.
 * @param[in] _join  "-" or "et".
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_fr_joined(
    const struct dj_internal_desc_fr_reader* _r,
    const char*                              _join
)
{
    return ( (_r->at + 1u < _r->count) &&
             d_internal_desc_fr_same(_r->words[_r->at],
                                     _r->sizes[_r->at],
                                     _join) ) ? 1 : 0;
}

/**
 * @brief What follows a ten or a ten's twin: "et un" (vingt et un, soixante
 *        et onze), or a hyphen and a unit (vingt-deux, soixante-dix-sept,
 *        quatre-vingt-dix), the highest it may add said.
 *
 * @param[in,out] _r    the reading: its place after what it read.
 * @param[in]     _top  the most it may add: 9 after vingt to cinquante, 19
 *                      after soixante and quatre-vingt.
 * @return what it adds, 0 for nothing.
 */
static uint64_t
d_internal_desc_fr_tail(
    struct dj_internal_desc_fr_reader* _r,
    uint64_t                           _top
)
{
    struct dj_internal_desc_fr_reader at = *_r;
    uint64_t                          u = 0u;
    uint64_t                          more = 0u;

    // et un, et onze (soixante et onze): the unit after "et"
    if ( d_internal_desc_fr_joined(&at,
                                   dj_internal_desc_fr_numbers_and[0]) )
    {
        ++at.at;

        if ( (d_internal_desc_fr_word(&at,
                                      at.at,
                                      &u) == D_INTERNAL_DESC_FR_UNIT) &&
             ( (u == 1u) ||
               ( (u == 11u) &&
                 (_top == 19u) ) ) )
        {
            *_r     = at;
            _r->at += 1u;

            return u;
        }

        return 0u;
    }

    // a hyphen, and a unit: dix-sept after soixante as well
    if ( !d_internal_desc_fr_joined(&at,
                                    "-") )
    {
        return 0u;
    }

    ++at.at;

    if ( (d_internal_desc_fr_word(&at,
                                  at.at,
                                  &u) != D_INTERNAL_DESC_FR_UNIT)  ||
         (u == 0u)                                                 ||
         (u > _top) )
    {
        return 0u;
    }

    ++at.at;

    // dix-sept, dix-huit, dix-neuf
    if ( (u == 10u)     &&
         (!at.ordinal)  &&
         d_internal_desc_fr_joined(&at,
                                   "-") )
    {
        struct dj_internal_desc_fr_reader teen = at;

        ++teen.at;

        if ( (d_internal_desc_fr_word(&teen,
                                      teen.at,
                                      &more) == D_INTERNAL_DESC_FR_UNIT)  &&
             (more >= 7u)                                                 &&
             (more <= 9u) )
        {
            at     = teen;
            at.at += 1u;
            u     += more;
        }
    }

    *_r = at;

    return u;
}

/**
 * @brief A number below a hundred: a unit (dix-sept as well), a ten and what
 *        follows it, or quatre-vingt(s) and what follows it.
 *
 * @param[in,out] _r      the reading: its place after what it read.
 * @param[out]    _value  what it read.
 * @return 1 when it read one, else 0.
 */
static int
d_internal_desc_fr_below_hundred(
    struct dj_internal_desc_fr_reader* _r,
    uint64_t*                          _value
)
{
    struct dj_internal_desc_fr_reader at = *_r;
    uint64_t                          v = 0u;
    uint64_t                          twin = 0u;
    const int                         kind = d_internal_desc_fr_word(&at,
                                                                     at.at,
                                                                     &v);

    // neither a unit nor a ten
    if ( (kind != D_INTERNAL_DESC_FR_UNIT) &&
         (kind != D_INTERNAL_DESC_FR_TEN) )
    {
        return 0;
    }

    ++at.at;

    // quatre-vingt(s): eighty, and what follows "vingt"
    if ( (kind == D_INTERNAL_DESC_FR_UNIT)  &&
         (v == 4u)                          &&
         (!at.ordinal)                      &&
         d_internal_desc_fr_joined(&at,
                                   "-") )
    {
        struct dj_internal_desc_fr_reader eighty = at;

        ++eighty.at;

        if ( (d_internal_desc_fr_word(&eighty,
                                      eighty.at,
                                      &twin) == D_INTERNAL_DESC_FR_TEN) &&
             (twin == 20u) )
        {
            ++eighty.at;
            at = eighty;
            v  = 80u;
            v += at.ordinal ? 0u : d_internal_desc_fr_tail(&at,
                                                           19u);
        }
    }
    // a ten, and what follows it
    else if ( (kind == D_INTERNAL_DESC_FR_TEN) &&
              (!at.ordinal) )
    {
        v += d_internal_desc_fr_tail(&at,
                                     (v == 60u) ? 19u : 9u);
    }
    // dix-sept, dix-huit, dix-neuf
    else if ( (v == 10u)     &&
              (!at.ordinal)  &&
              d_internal_desc_fr_joined(&at,
                                        "-") )
    {
        struct dj_internal_desc_fr_reader teen = at;

        ++teen.at;

        if ( (d_internal_desc_fr_word(&teen,
                                      teen.at,
                                      &twin) == D_INTERNAL_DESC_FR_UNIT)  &&
             (twin >= 7u)                                                 &&
             (twin <= 9u) )
        {
            at     = teen;
            at.at += 1u;
            v     += twin;
        }
    }

    *_r     = at;
    *_value = v;

    return 1;
}

/**
 * @brief A number below a thousand: what is below a hundred, "cent" or
 *        "cents" after it (or alone: "cent"), and what is below a hundred
 *        after that.
 *
 * @param[in,out] _r      the reading: its place after what it read.
 * @param[out]    _value  what it read.
 * @return 1 when it read one, else 0.
 */
static int
d_internal_desc_fr_below_thousand(
    struct dj_internal_desc_fr_reader* _r,
    uint64_t*                          _value
)
{
    struct dj_internal_desc_fr_reader at = *_r;
    uint64_t                          v = 0u;
    uint64_t                          c = 0u;
    const int                         had = d_internal_desc_fr_below_hundred(
        &at,
        &v);

    // cent after it, or alone, unless an ordinal ended it
    if ( (!at.ordinal)      &&
         ( (!had) ||
           ( (v >= 2u) &&
             (v <= 9u) ) )  &&
         (d_internal_desc_fr_word(&at,
                                  at.at,
                                  &c) == D_INTERNAL_DESC_FR_HUNDRED) )
    {
        uint64_t rest = 0u;

        ++at.at;
        v = (had ? v : 1u) * 100u;

        // what is below a hundred after it
        if ( (!at.ordinal) &&
             d_internal_desc_fr_below_hundred(&at,
                                              &rest) )
        {
            v += rest;
        }
    }
    else if (!had)
    {
        return 0;
    }

    *_r     = at;
    *_value = v;

    return 1;
}

/*
d_internal_desc_fr_number_read
  Reads a number in words from the start of _words: "moins" first, then
groups below a thousand, each before a scale smaller than the one before it
("deux millions trois cent mille quatre"), "mille" alone for a thousand; an
ordinal's word ends it ("vingt et unième"). It answers how many words it read,
and sets _out only when that is not 0.
*/
size_t
d_internal_desc_fr_number_read(
    const struct dj_desc_language* _language,
    const char* const*             _words,
    const size_t*                  _sizes,
    size_t                         _count,
    struct dj_desc_number*         _out
)
{
    struct dj_internal_desc_fr_reader r = { NULL, NULL, 0u, 0u, 0 };
    uint64_t                          total = 0u;
    uint64_t                          last = (uint64_t)-1;
    size_t                            good = 0u;
    uint64_t                          good_v = 0u;

    (void)_language;

    r.words = _words;
    r.sizes = _sizes;
    r.count = _count;

    const int negative = ( (_count != 0u) &&
                           (d_internal_desc_fr_place(
                                _words[0],
                                _sizes[0],
                                dj_internal_desc_fr_numbers_negative) >= 0) );

    r.at = (size_t)negative;

    // each group, and the scale after it
    while (r.at < r.count)
    {
        uint64_t                          group = 0u;
        uint64_t                          scale = 0u;
        struct dj_internal_desc_fr_reader at = r;
        const int                         had =
            d_internal_desc_fr_below_thousand(&at,
                                              &group);

        // a group: as far as is good, unless a scale follows
        if (had)
        {
            good   = at.at;
            good_v = total + group;
        }

        // a scale after it, smaller than the last; "mille" alone too
        if ( (!at.ordinal)                                                  &&
             (d_internal_desc_fr_word(&at,
                                      at.at,
                                      &scale) == D_INTERNAL_DESC_FR_SCALE)  &&
             (scale < last)                                                 &&
             ( had ||
               (scale == 1000u) ) )
        {
            group  = had ? group : 1u;

            // past what a number holds: the scale is not read
            if (group > (uint64_t)INT64_MAX / scale)
            {
                break;
            }

            total += group * scale;
            last   = scale;
            at.at += 1u;
            r      = at;
            good   = r.at;
            good_v = total;

            // an ordinal's scale ends it: millième
            if (r.ordinal)
            {
                break;
            }

            continue;
        }

        r = at;

        break;
    }

    // nothing read, or past what a number holds
    if ( (good == 0u) ||
         (good_v > (uint64_t)INT64_MAX) )
    {
        return 0;
    }

    _out->digits   = negative ? -(int64_t)good_v : (int64_t)good_v;
    _out->exponent = 0;
    _out->ordinal  = (uint8_t)(r.ordinal ? 1u : 0u);
    _out->form     = D_DESC_NUMBER_WORDS;

    return good;
}


#endif  // D_CFG_DESC_FRENCH
