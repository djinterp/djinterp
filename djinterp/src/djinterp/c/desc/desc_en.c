/*******************************************************************************
* djinterp [c][desc]                                                   desc_en.c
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
* path:      /src/djinterp/c/desc/desc_en.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.11.25
*******************************************************************************/
#include "./desc_internal.h"                           // the engine's parts
#include "../../../../inc/djinterp/c/desc/desc_en.h"      // corresponding header
#include "./desc_en_data.h"                               // its words' tables
// std
#include <stdlib.h>  // strtoul
#include <string.h>  // memcmp, strlen


#if D_CFG_DESC_ENGLISH

// the number words' tables, as numbers.def lists them: units from zero, tens
// from twenty, scales from a thousand
#define D_INTERNAL_DESC_EN_UNIT_WORD(_i)                                    \
    (d_internal_desc_en_numbers_units[(_i)])
#define D_INTERNAL_DESC_EN_UNIT_ORDINAL(_i)                                 \
    (d_internal_desc_en_numbers_unit_ordinals[(_i)])
#define D_INTERNAL_DESC_EN_TENS_WORD(_i)                                    \
    (d_internal_desc_en_numbers_tens[(_i) - 2u])
#define D_INTERNAL_DESC_EN_TENS_ORDINAL(_i)                                 \
    (d_internal_desc_en_numbers_tens_ordinals[(_i) - 2u])
#define D_INTERNAL_DESC_EN_SCALE_WORD(_i)                                   \
    (d_internal_desc_en_numbers_scales[(_i) - 1u])
#define D_INTERNAL_DESC_EN_SCALE_ORDINAL(_i)                                \
    (d_internal_desc_en_numbers_scale_ordinals[(_i) - 1u])
#define D_INTERNAL_DESC_EN_HUNDRED_WORD                                     \
    (d_internal_desc_en_numbers_hundred[0])
#define D_INTERNAL_DESC_EN_HUNDREDTH_WORD                                   \
    (d_internal_desc_en_numbers_hundred[1])
#define D_INTERNAL_DESC_EN_NEGATIVE   (d_internal_desc_en_numbers_negative[0])
#define D_INTERNAL_DESC_EN_POINT      (d_internal_desc_en_numbers_point[0])
#define D_INTERNAL_DESC_EN_AND_WORD   (d_internal_desc_en_numbers_and[0])
#define D_INTERNAL_DESC_EN_ONE        (d_internal_desc_en_numbers_one[0])


//==============================================================================
// 1.  WRITING OUT, AND THE TABLES
//==============================================================================

struct dj_internal_desc_en_out
{
    char*  out;
    size_t capacity;
    size_t at;
};

static void
d_internal_desc_en_put(
    struct dj_internal_desc_en_out*   _o,
    const char*                       _text,
    size_t                            _size
)
{
    size_t i;

    for (i = 0; i < _size; ++i)
    {
        if (_o->at + 1u < _o->capacity)
        {
            _o->out[_o->at] = _text[i];
        }

        ++_o->at;
    }

    return;
}

static size_t
d_internal_desc_en_end(
    struct dj_internal_desc_en_out* _o
)
{
    if (_o->capacity != 0u)
    {
        _o->out[(_o->at < _o->capacity) ? _o->at : _o->capacity - 1u] = '\0';
    }

    return _o->at;
}

// whether a word, case ignored, is one of a list's or begins with one
static int
d_internal_desc_en_listed(
    const char*        _word,
    size_t             _size,
    const char* const* _list,
    int                _prefix
)
{
    size_t i;
    size_t n;
    size_t k;

    for (i = 0; _list[i] != NULL; ++i)
    {
        n = strlen(_list[i]);

        if ( (n > _size) || (!_prefix && (n != _size)) )
        {
            continue;
        }

        for (k = 0; (k < n) && (d_desc_lower(_word[k]) == _list[i][k]); ++k)
        {
        }

        if (k == n)
        {
            return 1;
        }
    }

    return 0;
}

// whether a number is one of a list's, written in digits
static int
d_internal_desc_en_numbered(
    uint64_t           _value,
    const char* const* _list
)
{
    size_t i;

    for (i = 0; _list[i] != NULL; ++i)
    {
        if ((uint64_t)strtoul(_list[i], NULL, 10) == _value)
        {
            return 1;
        }
    }

    return 0;
}


//==============================================================================
// 2.  ARTICLES
//==============================================================================

const char*
d_desc_en_article(
    const char* _word,
    size_t      _size,
    unsigned    _flags
)
{
    uint64_t value = 0;
    size_t   i;
    size_t   capitals = 0;
    char     first[2];

    if (_flags & D_DESC_FLAG_AN)
    {
        return "an";
    }

    if ( (_flags & D_DESC_FLAG_A) || (_word == NULL) || (_size == 0u) )
    {
        return "a";
    }

    // a number is said as its leading group: an 8, an 11, an 18, an 80
    if ( (_word[0] >= '0') && (_word[0] <= '9') )
    {
        for (i = 0; (i < _size) && (value < 1000000000000000000ull); ++i)
        {
            if ( (_word[i] >= '0') && (_word[i] <= '9') )
            {
                value = value * 10u + (uint64_t)(_word[i] - '0');
            }
            else if (_word[i] != ',')
            {
                break;
            }
        }

        while (value >= 1000u)
        {
            value /= 1000u;
        }

        if (d_internal_desc_en_numbered(
                value, d_internal_desc_en_articles_digits_an_groups))
        {
            return "an";
        }

        while (value >= 10u)
        {
            value /= 10u;
        }

        return d_internal_desc_en_numbered(
                   value, d_internal_desc_en_articles_digits_an_leads)
                   ? "an" : "a";
    }

    // said letter by letter: SQL, HTML, a letter alone, SQLite
    for (i = 0; (i < _size) && (_word[i] >= 'A') && (_word[i] <= 'Z'); ++i)
    {
        ++capitals;
    }

    first[0] = _word[0];
    first[1] = '\0';

    if ( (_flags & D_DESC_FLAG_SPELLED) || (capitals >= 2u) ||
         (_size == 1u) || ((_size >= 2u) && (_word[1] == '-')) )
    {
        return d_internal_desc_en_listed(
                   first, 1u, d_internal_desc_en_articles_spelled_an, 0)
                   ? "an" : "a";
    }

    if (d_internal_desc_en_listed(_word, _size,
                                  d_internal_desc_en_articles_an_prefixes,
                                  1))
    {
        return "an";
    }

    if (d_internal_desc_en_listed(_word, _size,
                                  d_internal_desc_en_articles_a_prefixes,
                                  1))
    {
        return "a";
    }

    return d_internal_desc_en_listed(first, 1u,
                                     d_internal_desc_en_articles_vowels, 0)
               ? "an" : "a";
}

const char*
d_internal_desc_en_article(
    const struct dj_desc_language*   _language,
    const char*                      _word,
    size_t                           _size,
    unsigned                         _flags
)
{
    (void)_language;

    return d_desc_en_article(_word, _size, _flags);
}


//==============================================================================
// 3.  NUMBERS
//==============================================================================

static void
d_internal_desc_en_word(
    struct dj_internal_desc_en_out*   _o,
    const char*                       _word
)
{
    d_internal_desc_en_put(_o, _word, strlen(_word));

    return;
}

// " and " where the flags want it, else a space: "one hundred and five"
static void
d_internal_desc_en_and(
    struct dj_internal_desc_en_out*   _o,
    unsigned                          _flags
)
{
    d_internal_desc_en_word(_o, " ");

    if (_flags & D_DESC_EN_AND)
    {
        d_internal_desc_en_word(_o, D_INTERNAL_DESC_EN_AND_WORD);
        d_internal_desc_en_word(_o, " ");
    }

    return;
}

// a group of three, 1 to 999; its last word an ordinal's when _ordinal
static void
d_internal_desc_en_group(
    struct dj_internal_desc_en_out*   _o,
    unsigned                          _value,
    unsigned                          _flags,
    int                               _ordinal
)
{
    unsigned hundreds = _value / 100u;
    unsigned rest     = _value % 100u;

    if (hundreds != 0u)
    {
        d_internal_desc_en_word(_o, D_INTERNAL_DESC_EN_UNIT_WORD(hundreds));
        d_internal_desc_en_word(_o, " ");

        if (rest == 0u)
        {
            d_internal_desc_en_word(_o, _ordinal
                                        ? D_INTERNAL_DESC_EN_HUNDREDTH_WORD
                                        : D_INTERNAL_DESC_EN_HUNDRED_WORD);

            return;
        }

        d_internal_desc_en_word(_o, D_INTERNAL_DESC_EN_HUNDRED_WORD);
        d_internal_desc_en_and(_o, _flags);
    }

    if (rest < 20u)
    {
        d_internal_desc_en_word(
            _o, _ordinal ? D_INTERNAL_DESC_EN_UNIT_ORDINAL(rest)
                         : D_INTERNAL_DESC_EN_UNIT_WORD(rest));

        return;
    }

    if ((rest % 10u) == 0u)
    {
        d_internal_desc_en_word(
            _o, _ordinal ? D_INTERNAL_DESC_EN_TENS_ORDINAL(rest / 10u)
                         : D_INTERNAL_DESC_EN_TENS_WORD(rest / 10u));

        return;
    }

    d_internal_desc_en_word(_o, D_INTERNAL_DESC_EN_TENS_WORD(rest / 10u));
    d_internal_desc_en_word(_o, (_flags & D_DESC_EN_HYPHENS) ? "-" : " ");
    d_internal_desc_en_word(
        _o, _ordinal ? D_INTERNAL_DESC_EN_UNIT_ORDINAL(rest % 10u)
                     : D_INTERNAL_DESC_EN_UNIT_WORD(rest % 10u));

    return;
}

static size_t
d_internal_desc_en_number(
    int64_t  _value,
    unsigned _flags,
    int      _ordinal,
    char*    _out,
    size_t   _capacity
)
{
    struct dj_internal_desc_en_out   o;
    static const uint64_t            power[7] =
    {
        1ull, 1000ull, 1000000ull, 1000000000ull, 1000000000000ull,
        1000000000000000ull, 1000000000000000000ull
    };
    uint64_t magnitude;
    uint64_t left;
    unsigned groups[7];
    int      top;
    int      last;
    int      i;
    int      wrote = 0;

    o.out      = _out;
    o.capacity = _capacity;
    o.at       = 0;

    if (_value == 0)
    {
        d_internal_desc_en_word(&o, _ordinal
                                          ? D_INTERNAL_DESC_EN_UNIT_ORDINAL(0)
                                          : D_INTERNAL_DESC_EN_UNIT_WORD(0));

        return d_internal_desc_en_end(&o);
    }

    magnitude = (_value < 0) ? (uint64_t)0 - (uint64_t)_value
                             : (uint64_t)_value;

    if (_value < 0)
    {
        d_internal_desc_en_word(&o, D_INTERNAL_DESC_EN_NEGATIVE);
        d_internal_desc_en_word(&o, " ");
    }

    for (i = 0, left = magnitude; i < 7; ++i)
    {
        groups[i] = (unsigned)(left % 1000u);
        left /= 1000u;
    }

    for (top = 6; (top > 0) && (groups[top] == 0u); --top)
    {
    }

    for (last = 0; (last < 7) && (groups[last] == 0u); ++last)
    {
    }

    left = magnitude;

    for (i = top; i >= 0; --i)
    {
        if (groups[i] == 0u)
        {
            continue;
        }

        if (wrote)
        {
            if ( (_flags & D_DESC_EN_AND) && (left < 100u) )
            {
                d_internal_desc_en_and(&o, _flags);
            }
            else
            {
                d_internal_desc_en_word(&o, (_flags & D_DESC_EN_COMMAS)
                                                  ? ", " : " ");
            }
        }

        d_internal_desc_en_group(&o, groups[i], _flags,
                                 _ordinal && (i == last) && (i == 0));

        if (i != 0)
        {
            d_internal_desc_en_word(&o, " ");
            d_internal_desc_en_word(
                &o, (_ordinal && (i == last))
                        ? D_INTERNAL_DESC_EN_SCALE_ORDINAL((unsigned)i)
                        : D_INTERNAL_DESC_EN_SCALE_WORD((unsigned)i));
        }

        wrote = 1;
        left %= power[i];
    }

    return d_internal_desc_en_end(&o);
}

size_t
d_desc_en_cardinal(
    int64_t  _value,
    unsigned _flags,
    char*    _out,
    size_t   _capacity
)
{
    return d_internal_desc_en_number(_value, _flags, 0, _out, _capacity);
}

size_t
d_desc_en_ordinal(
    int64_t  _value,
    unsigned _flags,
    char*    _out,
    size_t   _capacity
)
{
    return d_internal_desc_en_number(_value, _flags, 1, _out, _capacity);
}

size_t
d_internal_desc_en_number_write(
    const struct dj_desc_language*   _language,
    const struct dj_desc_number*     _value,
    unsigned                         _flags,
    dj_desc_features                 _features,
    char*                            _out,
    size_t                           _capacity
)
{
    struct dj_internal_desc_en_out   o;
    struct dj_desc_number            whole;
    char                             digits[48];
    int64_t                          integer;
    size_t                           n;
    size_t                           i;
    size_t                           point;

    // English numbers agree with nothing
    (void)_language;
    (void)_features;

    if (d_desc_number_integer(_value, &integer) == 0)
    {
        return d_internal_desc_en_number(integer, _flags,
                                         _value->ordinal != 0u, _out,
                                         _capacity);
    }

    if (_value->ordinal != 0u)
    {
        return 0;
    }

    // a decimal: its whole part, "point", and each digit after
    n = d_desc_number_write_digits(_value, ",", ".", 0, digits,
                                   sizeof(digits));

    for (point = 0; (point < n) && (digits[point] != '.'); ++point)
    {
    }

    whole.digits   = 0;
    whole.exponent = 0;

    for (i = (digits[0] == '-') ? 1u : 0u; i < point; ++i)
    {
        whole.digits = whole.digits * 10 + (digits[i] - '0');
    }

    o.out      = _out;
    o.capacity = _capacity;
    o.at       = 0;

    if (digits[0] == '-')
    {
        d_internal_desc_en_word(&o, D_INTERNAL_DESC_EN_NEGATIVE);
        d_internal_desc_en_word(&o, " ");
    }

    o.at += d_internal_desc_en_number(whole.digits, _flags, 0,
                                      (o.at < _capacity) ? _out + o.at : NULL,
                                      (o.at < _capacity)   ? _capacity - o.at
                                                           : 0u);
    d_internal_desc_en_word(&o, " ");
    d_internal_desc_en_word(&o, D_INTERNAL_DESC_EN_POINT);

    for (i = point + 1u; i < n; ++i)
    {
        d_internal_desc_en_word(&o, " ");
        d_internal_desc_en_word(
            &o, D_INTERNAL_DESC_EN_UNIT_WORD((unsigned)(digits[i] - '0')));
    }

    return d_internal_desc_en_end(&o);
}

static int
d_internal_desc_en_is(
    const char* _word,
    size_t      _size,
    const char* _what
)
{
    return ( (strlen(_what) == _size) && (memcmp(_word, _what, _size) == 0) )
               ? 1 : 0;
}

static int
d_internal_desc_en_one_of(
    const char*        _word,
    size_t             _size,
    const char* const* _list
)
{
    size_t i;

    for (i = 0; _list[i] != NULL; ++i)
    {
        if (d_internal_desc_en_is(_word, _size, _list[i]))
        {
            return 1;
        }
    }

    return 0;
}

// what a number word is: its value and class
#define D_INTERNAL_DESC_EN_UNIT      1   // 1 to 9 (and zero)
#define D_INTERNAL_DESC_EN_TEEN      2   // 10 to 19
#define D_INTERNAL_DESC_EN_TENS      3   // 20 to 90
#define D_INTERNAL_DESC_EN_HUNDRED   4
#define D_INTERNAL_DESC_EN_SCALE     5

static int
d_internal_desc_en_class(
    const char* _word,
    size_t      _size,
    uint64_t*   _value,
    int*        _ordinal
)
{
    unsigned i;

    *_ordinal = 0;

    for (i = 0; i < 20u; ++i)
    {
        if ( (strlen(D_INTERNAL_DESC_EN_UNIT_WORD(i)) == _size) &&
             (memcmp(D_INTERNAL_DESC_EN_UNIT_WORD(i), _word, _size) == 0) )
        {
            *_value = i;

            return (i < 10u) ? D_INTERNAL_DESC_EN_UNIT
                             : D_INTERNAL_DESC_EN_TEEN;
        }

        if ( (strlen(D_INTERNAL_DESC_EN_UNIT_ORDINAL(i)) == _size) &&
             (memcmp(D_INTERNAL_DESC_EN_UNIT_ORDINAL(i), _word,
                     _size) == 0) )
        {
            *_value   = i;
            *_ordinal = 1;

            return (i < 10u) ? D_INTERNAL_DESC_EN_UNIT
                             : D_INTERNAL_DESC_EN_TEEN;
        }
    }

    for (i = 2; i < 10u; ++i)
    {
        if ( (strlen(D_INTERNAL_DESC_EN_TENS_WORD(i)) == _size) &&
             (memcmp(D_INTERNAL_DESC_EN_TENS_WORD(i), _word, _size) == 0) )
        {
            *_value = i * 10u;

            return D_INTERNAL_DESC_EN_TENS;
        }

        if ( (strlen(D_INTERNAL_DESC_EN_TENS_ORDINAL(i)) == _size) &&
             (memcmp(D_INTERNAL_DESC_EN_TENS_ORDINAL(i), _word,
                     _size) == 0) )
        {
            *_value   = i * 10u;
            *_ordinal = 1;

            return D_INTERNAL_DESC_EN_TENS;
        }
    }

    if (d_internal_desc_en_is(_word, _size,
                              D_INTERNAL_DESC_EN_HUNDRED_WORD))
    {
        *_value = 100u;

        return D_INTERNAL_DESC_EN_HUNDRED;
    }

    if (d_internal_desc_en_is(_word, _size,
                              D_INTERNAL_DESC_EN_HUNDREDTH_WORD))
    {
        *_value   = 100u;
        *_ordinal = 1;

        return D_INTERNAL_DESC_EN_HUNDRED;
    }

    for (i = 1, *_value = 1000u; i < 7u; ++i, *_value *= 1000u)
    {
        if ( (strlen(D_INTERNAL_DESC_EN_SCALE_WORD(i)) == _size) &&
             (memcmp(D_INTERNAL_DESC_EN_SCALE_WORD(i), _word, _size) == 0) )
        {
            return D_INTERNAL_DESC_EN_SCALE;
        }

        if ( (strlen(D_INTERNAL_DESC_EN_SCALE_ORDINAL(i)) == _size) &&
             (memcmp(D_INTERNAL_DESC_EN_SCALE_ORDINAL(i), _word,
                     _size) == 0) )
        {
            *_ordinal = 1;

            return D_INTERNAL_DESC_EN_SCALE;
        }
    }

    return 0;
}

/*
d_internal_desc_en_number_read
  Reads a number in words from the start of _words: groups in order, a scale
only below the one before it ("a million and two thousand" is not one), a
hyphen only between a ten and a unit, "and" after a hundred or a scale,
a comma after a scale, "a" before hundred or a scale, "negative" or "minus"
first, "point" and digits after a cardinal. The longest such run is read.
*/
size_t
d_internal_desc_en_number_read(
    const struct dj_desc_language*   _language,
    const char* const*               _words,
    const size_t*                    _sizes,
    size_t                           _count,
    struct dj_desc_number*           _out
)
{
    uint64_t total     = 0;
    uint64_t group     = 0;
    uint64_t value     = 0;
    uint64_t scale_was = (uint64_t)-1;
    size_t   i         = 0;
    size_t   good      = 0;
    int64_t  good_v    = 0;
    int      good_ord  = 0;
    int      negative  = 0;
    int      before    = 0;   // the last word's class, 0 none
    int      cls;
    int      ordinal;
    int      places;
    int64_t  digits;

    (void)_language;

    if ( (_count != 0u) &&
         d_internal_desc_en_one_of(_words[0], _sizes[0],
                                   d_internal_desc_en_numbers_negative) )
    {
        negative = 1;
        i        = 1;
    }

    for (; i < _count; ++i)
    {
        // joiners: kept only when a number word follows them
        if ( d_internal_desc_en_is(_words[i], _sizes[i], "-") &&
             (before == D_INTERNAL_DESC_EN_TENS) && ((group % 10u) == 0u) )
        {
            continue;
        }

        if ( d_internal_desc_en_is(_words[i], _sizes[i],
                                   D_INTERNAL_DESC_EN_AND_WORD) &&
             ( (before == D_INTERNAL_DESC_EN_HUNDRED) ||
               (before == D_INTERNAL_DESC_EN_SCALE) ) )
        {
            continue;
        }

        if ( d_internal_desc_en_is(_words[i], _sizes[i], ",") &&
             (before == D_INTERNAL_DESC_EN_SCALE) )
        {
            continue;
        }

        if ( (before == 0) && (i + 1u < _count) &&
             d_internal_desc_en_is(_words[i], _sizes[i],
                                   D_INTERNAL_DESC_EN_ONE) &&
             ( ((cls = d_internal_desc_en_class(_words[i + 1], _sizes[i + 1],
                                                &value, &ordinal)) ==
                D_INTERNAL_DESC_EN_HUNDRED) ||
               (cls == D_INTERNAL_DESC_EN_SCALE) ) )
        {
            group  = 1;
            before = D_INTERNAL_DESC_EN_UNIT;

            continue;
        }

        cls = d_internal_desc_en_class(_words[i], _sizes[i], &value,
                                       &ordinal);

        if (cls == 0)
        {
            break;
        }

        // zero stands alone
        if ( (cls == D_INTERNAL_DESC_EN_UNIT) && (value == 0u) &&
             (before != 0) )
        {
            break;
        }

        if ( (cls == D_INTERNAL_DESC_EN_UNIT) &&
             ( (before == D_INTERNAL_DESC_EN_UNIT) ||
               (before == D_INTERNAL_DESC_EN_TEEN) ||
               ((before == D_INTERNAL_DESC_EN_TENS) &&
                ((group % 10u) != 0u)) ) )
        {
            break;
        }

        if ( ( (cls == D_INTERNAL_DESC_EN_TEEN) ||
               (cls == D_INTERNAL_DESC_EN_TENS) ) &&
             ( (before == D_INTERNAL_DESC_EN_UNIT) ||
               (before == D_INTERNAL_DESC_EN_TEEN) ||
               (before == D_INTERNAL_DESC_EN_TENS) ) )
        {
            break;
        }

        if ( (cls == D_INTERNAL_DESC_EN_HUNDRED) &&
             ( (before != D_INTERNAL_DESC_EN_UNIT) || (group >= 10u) ||
               (group == 0u) ) )
        {
            break;
        }

        if ( (cls == D_INTERNAL_DESC_EN_SCALE) &&
             ( (group == 0u) || (value >= scale_was) ||
               (before == D_INTERNAL_DESC_EN_SCALE) || (before == 0) ) )
        {
            break;
        }

        if ( (cls == D_INTERNAL_DESC_EN_UNIT) ||
             (cls == D_INTERNAL_DESC_EN_TEEN) ||
             (cls == D_INTERNAL_DESC_EN_TENS) )
        {
            group += value;
        }
        else if (cls == D_INTERNAL_DESC_EN_HUNDRED)
        {
            group *= 100u;
        }
        else
        {
            if (group > (uint64_t)INT64_MAX / value)
            {
                break;
            }

            total    += group * value;
            group     = 0;
            scale_was = value;
        }

        before = cls;

        if (total + group > (uint64_t)INT64_MAX)
        {
            break;
        }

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
    if ( !good_ord && (good + 1u < _count) &&
         d_internal_desc_en_is(_words[good], _sizes[good],
                               D_INTERNAL_DESC_EN_POINT) )
    {
        digits = good_v;
        places = 0;

        for (i = good + 1u; (i < _count) && (places < 12); ++i)
        {
            cls = d_internal_desc_en_class(_words[i], _sizes[i], &value,
                                           &ordinal);

            if ( (cls != D_INTERNAL_DESC_EN_UNIT) || ordinal ||
                 (digits > INT64_MAX / 10) )
            {
                break;
            }

            digits = digits * 10 + (int64_t)value;
            ++places;
        }

        if (places != 0)
        {
            _out->digits   = negative ? -digits : digits;
            _out->exponent = (int16_t)-places;
            good           = good + 1u + (size_t)places;
        }
    }

    return good;
}


#endif  // D_CFG_DESC_ENGLISH
