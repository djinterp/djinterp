/*******************************************************************************
* djinterp [text]                                          number_to_string_en.c
*
* English number words: the word tables, and the writers behind
* number_to_string_en.h.
*   Every writer appends through one set of helpers that count what does not
* fit, so a text cut short, or not written at all, still returns its whole
* length. The groups of three digits are written from the highest, with the
* connectors British usage puts between them.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/numeric/number_to_string_en.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.03
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_en.h"  // corresponding header
// std
#include <string.h>  // memcpy
// djinterp
#include "../../../../../inc/djinterp/config/c/text/numeric/cfg_number_to_string.h"  // D_CFG_NTS_EN_FLAGS
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint64_t,
                                                          // UINT64_C


// dj_nts_en_word
//   struct: a word of the tables below, and its length in bytes.
struct dj_nts_en_word
{
    const char*   s;
    unsigned char len;
};

// D_INTERNAL_NTS_WORD
//   macro: a table's entry: the literal and its length.
#define D_INTERNAL_NTS_WORD(lit) { lit, (unsigned char)(sizeof(lit) - 1u) }

static const struct dj_nts_en_word dj_internal_units[] =
{
    D_INTERNAL_NTS_WORD("zero"),
    D_INTERNAL_NTS_WORD("one"),
    D_INTERNAL_NTS_WORD("two"),
    D_INTERNAL_NTS_WORD("three"),
    D_INTERNAL_NTS_WORD("four"),
    D_INTERNAL_NTS_WORD("five"),
    D_INTERNAL_NTS_WORD("six"),
    D_INTERNAL_NTS_WORD("seven"),
    D_INTERNAL_NTS_WORD("eight"),
    D_INTERNAL_NTS_WORD("nine")
};

static const struct dj_nts_en_word dj_internal_unit_ordinals[] =
{
    D_INTERNAL_NTS_WORD("zeroth"),
    D_INTERNAL_NTS_WORD("first"),
    D_INTERNAL_NTS_WORD("second"),
    D_INTERNAL_NTS_WORD("third"),
    D_INTERNAL_NTS_WORD("fourth"),
    D_INTERNAL_NTS_WORD("fifth"),
    D_INTERNAL_NTS_WORD("sixth"),
    D_INTERNAL_NTS_WORD("seventh"),
    D_INTERNAL_NTS_WORD("eighth"),
    D_INTERNAL_NTS_WORD("ninth")
};

static const struct dj_nts_en_word dj_internal_teens[] =
{
    D_INTERNAL_NTS_WORD("ten"),
    D_INTERNAL_NTS_WORD("eleven"),
    D_INTERNAL_NTS_WORD("twelve"),
    D_INTERNAL_NTS_WORD("thirteen"),
    D_INTERNAL_NTS_WORD("fourteen"),
    D_INTERNAL_NTS_WORD("fifteen"),
    D_INTERNAL_NTS_WORD("sixteen"),
    D_INTERNAL_NTS_WORD("seventeen"),
    D_INTERNAL_NTS_WORD("eighteen"),
    D_INTERNAL_NTS_WORD("nineteen")
};

static const struct dj_nts_en_word dj_internal_teen_ordinals[] =
{
    D_INTERNAL_NTS_WORD("tenth"),
    D_INTERNAL_NTS_WORD("eleventh"),
    D_INTERNAL_NTS_WORD("twelfth"),
    D_INTERNAL_NTS_WORD("thirteenth"),
    D_INTERNAL_NTS_WORD("fourteenth"),
    D_INTERNAL_NTS_WORD("fifteenth"),
    D_INTERNAL_NTS_WORD("sixteenth"),
    D_INTERNAL_NTS_WORD("seventeenth"),
    D_INTERNAL_NTS_WORD("eighteenth"),
    D_INTERNAL_NTS_WORD("nineteenth")
};

static const struct dj_nts_en_word dj_internal_tens[] =
{
    D_INTERNAL_NTS_WORD(""),
    D_INTERNAL_NTS_WORD(""),
    D_INTERNAL_NTS_WORD("twenty"),
    D_INTERNAL_NTS_WORD("thirty"),
    D_INTERNAL_NTS_WORD("forty"),
    D_INTERNAL_NTS_WORD("fifty"),
    D_INTERNAL_NTS_WORD("sixty"),
    D_INTERNAL_NTS_WORD("seventy"),
    D_INTERNAL_NTS_WORD("eighty"),
    D_INTERNAL_NTS_WORD("ninety")
};

static const struct dj_nts_en_word dj_internal_tens_ordinals[] =
{
    D_INTERNAL_NTS_WORD(""),
    D_INTERNAL_NTS_WORD(""),
    D_INTERNAL_NTS_WORD("twentieth"),
    D_INTERNAL_NTS_WORD("thirtieth"),
    D_INTERNAL_NTS_WORD("fortieth"),
    D_INTERNAL_NTS_WORD("fiftieth"),
    D_INTERNAL_NTS_WORD("sixtieth"),
    D_INTERNAL_NTS_WORD("seventieth"),
    D_INTERNAL_NTS_WORD("eightieth"),
    D_INTERNAL_NTS_WORD("ninetieth")
};

static const struct dj_nts_en_word dj_internal_magnitudes[] =
{
    D_INTERNAL_NTS_WORD(""),
    D_INTERNAL_NTS_WORD("thousand"),
    D_INTERNAL_NTS_WORD("million"),
    D_INTERNAL_NTS_WORD("billion"),
    D_INTERNAL_NTS_WORD("trillion"),
    D_INTERNAL_NTS_WORD("quadrillion"),
    D_INTERNAL_NTS_WORD("quintillion")
};

static const struct dj_nts_en_word dj_internal_magnitude_ordinals[] =
{
    D_INTERNAL_NTS_WORD(""),
    D_INTERNAL_NTS_WORD("thousandth"),
    D_INTERNAL_NTS_WORD("millionth"),
    D_INTERNAL_NTS_WORD("billionth"),
    D_INTERNAL_NTS_WORD("trillionth"),
    D_INTERNAL_NTS_WORD("quadrillionth"),
    D_INTERNAL_NTS_WORD("quintillionth")
};

static const uint64_t dj_internal_pow1000[] =
{
    UINT64_C(1),
    UINT64_C(1000),
    UINT64_C(1000000),
    UINT64_C(1000000000),
    UINT64_C(1000000000000),
    UINT64_C(1000000000000000),
    UINT64_C(1000000000000000000)
};

/**
 * @brief Terminates the text: after its last byte, or in the buffer's last byte
 *        when the text was cut short.
 *
 * @param[out] _dst      the buffer, or NULL to measure only.
 * @param[in]  _dst_cap  its size in bytes.
 * @param[in]  _total    the text's length, whether it fit or not.
 *
 * Nothing is written when there is no buffer, or no room in it: a NULL _dst
 * or a _dst_cap of 0, either of which is how a caller only measures.
 */
static
void
d_internal_term(
    char*  _dst,
    size_t _dst_cap,
    size_t _total
)
{
    if ( (_dst == NULL) ||
         (_dst_cap == 0u) )
    {
        return;
    }

    if (_total < _dst_cap)
    {
        _dst[_total] = '\0';
    }
    else
    {
        _dst[_dst_cap - 1u] = '\0';
    }

    return;
}

/**
 * @brief Appends bytes: as many as fit, while counting them all.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _s        the bytes.
 * @param[in]     _n        how many.
 *
 * Counting what did not fit is what lets a call return the length the whole
 * text needs.
 */
static
void
d_internal_put_mem(
    char*       _dst,
    size_t      _dst_cap,
    size_t*     _total,
    const char* _s,
    size_t      _n
)
{
    size_t off = *_total;

    if ( (_dst != NULL) &&
         (off < _dst_cap) )
    {
        size_t avail = _dst_cap - off;
        size_t copy  = (_n < avail) ? _n : avail;
        if (copy != 0u)
        {
            memcpy(_dst + off,
                   _s,
                   copy);
        }
    }

    *_total = off + _n;

    return;
}

/**
 * @brief Appends a word of the tables.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _w        the word, its length counted in bytes.
 */
static
void
d_internal_put_word(
    char*                 _dst,
    size_t                _dst_cap,
    size_t*               _total,
    struct dj_nts_en_word _w
)
{
    d_internal_put_mem(_dst,
                       _dst_cap,
                       _total,
                       _w.s,
                       _w.len);

    return;
}

/**
 * @brief Appends one byte, if it fits, and counts it either way.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _c        the byte.
 */
static
void
d_internal_put_char(
    char*   _dst,
    size_t  _dst_cap,
    size_t* _total,
    char    _c
)
{
    size_t off = *_total;

    if ( (_dst != NULL) &&
         (off < _dst_cap) )
    {
        _dst[off] = _c;
    }

    *_total = off + 1u;

    return;
}

/**
 * @brief Appends a space.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 */
static
void
d_internal_put_space(
    char*   _dst,
    size_t  _dst_cap,
    size_t* _total
)
{
    d_internal_put_char(_dst,
                        _dst_cap,
                        _total,
                        ' ');

    return;
}

/**
 * @brief Appends what joins a compound's tens and units: a hyphen, or a space
 *        without D_NTS_FLAG_HYPHENS.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _flags    the call's flags.
 */
static
void
d_internal_put_dash(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _flags
)
{
    d_internal_put_char(_dst,
                        _dst_cap,
                        _total,
                        (_flags & D_NTS_FLAG_HYPHENS) ? '-' : ' ');

    return;
}

/**
 * @brief Appends " and ".
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 */
static
void
d_internal_put_and_connector(
    char*   _dst,
    size_t  _dst_cap,
    size_t* _total
)
{
    d_internal_put_mem(_dst,
                       _dst_cap,
                       _total,
                       " and ",
                       5u);

    return;
}

/**
 * @brief Appends ", ".
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 */
static
void
d_internal_put_comma_connector(
    char*   _dst,
    size_t  _dst_cap,
    size_t* _total
)
{
    d_internal_put_mem(_dst,
                       _dst_cap,
                       _total,
                       ", ",
                       2u);

    return;
}

/**
 * @brief The magnitude of a value, INT64_MIN's included.
 *
 * @param[in] _value  the value.
 * @return the magnitude, 2^63 for INT64_MIN.
 *
 * Negated in unsigned arithmetic, where INT64_MIN's magnitude does not
 * overflow.
 */
static
uint64_t
d_internal_abs_i64(
    int64_t _value
)
{
    uint64_t u = (uint64_t)_value;

    return (_value < 0) ? (UINT64_C(0) - u) : u;
}

/**
 * @brief Appends the cardinal of a group of three digits, 1 to 999.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the group.
 * @param[in]     _flags    the call's flags, the program's already put in their
 *                          place.
 *
 * "and" joins the hundreds to the rest under D_NTS_FLAG_AND, and a hyphen the
 * tens to the units under D_NTS_FLAG_HYPHENS.
 */
static
void
d_internal_parse_triplet_cardinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    unsigned _flags
)
{
    if (_value == 0u)
    {
        return;
    }

    unsigned hundreds = _value / 100u;
    unsigned rem      = _value % 100u;

    if (hundreds != 0u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_units[hundreds]);
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           " hundred",
                           8u);

        if (rem != 0u)
        {
            if (_flags & D_NTS_FLAG_AND)
            {
                d_internal_put_and_connector(_dst,
                                             _dst_cap,
                                             _total);
            }
            else
            {
                d_internal_put_space(_dst,
                                     _dst_cap,
                                     _total);
            }
        }
    }

    if (rem == 0u)
    {
        return;
    }

    if (rem < 10u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_units[rem]);

        return;
    }

    if (rem < 20u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_teens[rem - 10u]);

        return;
    }

    unsigned tens = rem / 10u;
    unsigned ones = rem % 10u;

    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_tens[tens]);
    if (ones != 0u)
    {
        d_internal_put_dash(_dst,
                            _dst_cap,
                            _total,
                            _flags);
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_units[ones]);
    }

    return;
}

/**
 * @brief Appends an ordinal from 20 to 99: "twentieth", or "twenty-first"
 *        with its tens' cardinal and its unit's ordinal.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the number, 20 to 99.
 * @param[in]     _flags    the call's flags.
 */
static
void
d_internal_parse_tens_ordinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    unsigned _flags
)
{
    const unsigned tens = _value / 10u;
    const unsigned ones = _value % 10u;

    if (ones == 0u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_tens_ordinals[tens]);

        return;
    }

    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_tens[tens]);
    d_internal_put_dash(_dst,
                        _dst_cap,
                        _total,
                        _flags);
    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_unit_ordinals[ones]);

    return;
}

/**
 * @brief Appends the ordinal of a group of three digits, 0 to 999: only its
 *        last word takes the ordinal's form.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the group.
 * @param[in]     _flags    the call's flags, the program's already put in their
 *                          place.
 *
 * A round hundred takes "th" on "hundred"; otherwise the hundreds stay cardinal
 * and the tens and units take the ordinal, as "one hundred and first".
 */
static
void
d_internal_parse_triplet_ordinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    unsigned _flags
)
{
    if (_value < 10u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_unit_ordinals[_value]);

        return;
    }

    if (_value < 20u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_teen_ordinals[_value - 10u]);

        return;
    }

    if (_value < 100u)
    {
        d_internal_parse_tens_ordinal(_dst,
                                      _dst_cap,
                                      _total,
                                      _value,
                                      _flags);

        return;
    }

    unsigned hundreds = _value / 100u;
    unsigned rem      = _value % 100u;

    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_units[hundreds]);
    d_internal_put_mem(_dst,
                       _dst_cap,
                       _total,
                       " hundred",
                       8u);

    if (rem == 0u)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "th",
                           2u);

        return;
    }

    if (_flags & D_NTS_FLAG_AND)
    {
        d_internal_put_and_connector(_dst,
                                     _dst_cap,
                                     _total);
    }
    else
    {
        d_internal_put_space(_dst,
                             _dst_cap,
                             _total);
    }

    d_internal_parse_triplet_ordinal(_dst,
                                     _dst_cap,
                                     _total,
                                     rem,
                                     _flags);

    return;
}

/**
 * @brief Appends what comes between two groups: " and " before a last group
 *        under 100 with D_NTS_FLAG_AND, ", " with D_NTS_FLAG_COMMAS, else a
 *        space.
 *
 * @param[out]    _dst        the buffer, or NULL to measure only.
 * @param[in]     _dst_cap    its size in bytes.
 * @param[in,out] _total      the text's length so far, advanced by every byte
 *                            appended, whether it fit or not.
 * @param[in]     _flags      the call's flags.
 * @param[in]     _remaining  what is left of the magnitude to write, the groups
 *                            below this point.
 *
 * British usage: "one thousand and one", but "one thousand, two hundred".
 */
static
void
d_internal_put_segment_connector(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _flags,
    uint64_t _remaining
)
{
    if ( (_flags & D_NTS_FLAG_AND) &&
         (_remaining < 100u) )
    {
        d_internal_put_and_connector(_dst,
                                     _dst_cap,
                                     _total);

        return;
    }

    if (_flags & D_NTS_FLAG_COMMAS)
    {
        d_internal_put_comma_connector(_dst,
                                       _dst_cap,
                                       _total);

        return;
    }

    d_internal_put_space(_dst,
                         _dst_cap,
                         _total);

    return;
}

/**
 * @brief Splits a magnitude into its seven groups of three digits.
 *
 * @param[in]  _mag       the magnitude.
 * @param[out] _triplets  the groups of three digits, the units' first.
 * @return the place of the highest group that is not 0; 0 when none is.
 */
static
int
d_internal_split_triplets(
    uint64_t _mag,
    unsigned _triplets[7]
)
{
    uint64_t work = _mag;
    int      i    = 0;
    int      hi   = 0;

    for (i = 0; i < 7; ++i)
    {
        _triplets[i] = (unsigned)(work % 1000u);
        work /= 1000u;
    }

    for (hi = 6;
         ( (hi > 0) &&
           (_triplets[hi] == 0u) );
         --hi)
    {
    }

    return hi;
}

/**
 * @brief Appends a group of an ordinal: cardinal, with its big word, unless it
 *        is the last group that is not 0, which takes the ordinal's form.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _part     the group, 1 to 999.
 * @param[in]     _index    the group's place: 0 for the units, 1 for the
 *                          thousands, 2 for the millions, and so on.
 * @param[in]     _last     whether it is the last group that is not 0.
 * @param[in]     _flags    the call's flags, the program's already put in their
 *                          place.
 *
 * The last group's big word is the ordinal ("two thousandth"); in the units it
 * is the group's own last word ("twenty-first").
 */
static
void
d_internal_put_ordinal_group(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _part,
    int      _index,
    int      _last,
    unsigned _flags
)
{
    if ( (_last) &&
         (_index == 0) )
    {
        d_internal_parse_triplet_ordinal(_dst,
                                         _dst_cap,
                                         _total,
                                         _part,
                                         _flags);

        return;
    }

    d_internal_parse_triplet_cardinal(_dst,
                                      _dst_cap,
                                      _total,
                                      _part,
                                      _flags);

    if (_index != 0)
    {
        d_internal_put_space(_dst,
                             _dst_cap,
                             _total);
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            _last ? dj_internal_magnitude_ordinals[_index]
                                  : dj_internal_magnitudes[_index]);
    }

    return;
}

/**
 * @brief Writes the English cardinal of a value, with its flags resolved.
 *
 * @param[out] _dst      the buffer, or NULL to measure only.
 * @param[in]  _dst_cap  its size in bytes.
 * @param[in]  _value    the value.
 * @param[in]  _flags    the call's flags, the program's already put in their
 *                       place.
 * @return the length of the whole text, its '\0' not counted.
 */
static
size_t
d_internal_cardinal_i64_raw(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
)
{
    size_t total = 0u;
    int    hi    = 0;
    int    wrote = 0;

    if (_value == 0)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            &total,
                            dj_internal_units[0]);
        d_internal_term(_dst,
                        _dst_cap,
                        total);

        return total;
    }

    uint64_t mag = d_internal_abs_i64(_value);
    if (_value < 0)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "negative ",
                           9u);
    }

    unsigned triplets[7];  // filled before it is read
    hi = d_internal_split_triplets(mag,
                                   triplets);

    uint64_t remaining = mag;

    for (int i = hi; i >= 0; --i)
    {
        unsigned part = triplets[i];
        if (part == 0u)
        {
            continue;
        }

        if (wrote)
        {
            d_internal_put_segment_connector(_dst,
                                             _dst_cap,
                                             &total,
                                             _flags,
                                             remaining);
        }

        d_internal_parse_triplet_cardinal(_dst,
                                          _dst_cap,
                                          &total,
                                          part,
                                          _flags);
        if (i != 0)
        {
            d_internal_put_space(_dst,
                                 _dst_cap,
                                 &total);
            d_internal_put_word(_dst,
                                _dst_cap,
                                &total,
                                dj_internal_magnitudes[i]);
        }

        wrote = 1;
        remaining %= dj_internal_pow1000[i];
    }

    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

/**
 * @brief Writes the English ordinal word of a value, with its flags resolved.
 *
 * @param[out] _dst      the buffer, or NULL to measure only.
 * @param[in]  _dst_cap  its size in bytes.
 * @param[in]  _value    the value.
 * @param[in]  _flags    the call's flags, the program's already put in their
 *                       place.
 * @return the length of the whole text, its '\0' not counted.
 */
static
size_t
d_internal_ordinal_i64_raw(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
)
{
    size_t total  = 0u;
    int    hi     = 0;
    int    target = 0;
    int    wrote  = 0;

    if (_value == 0)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            &total,
                            dj_internal_unit_ordinals[0]);
        d_internal_term(_dst,
                        _dst_cap,
                        total);

        return total;
    }

    uint64_t mag = d_internal_abs_i64(_value);
    if (_value < 0)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "negative ",
                           9u);
    }

    unsigned triplets[7];  // filled before it is read
    hi = d_internal_split_triplets(mag,
                                   triplets);

    for (target = 0;
         ( (target < 7) &&
           (triplets[target] == 0u) );
         ++target)
    {
    }

    uint64_t remaining = mag;

    for (int i = hi; i >= 0; --i)
    {
        unsigned part = triplets[i];
        if (part == 0u)
        {
            continue;
        }

        if (wrote)
        {
            d_internal_put_segment_connector(_dst,
                                             _dst_cap,
                                             &total,
                                             _flags,
                                             remaining);
        }

        d_internal_put_ordinal_group(_dst,
                                     _dst_cap,
                                     &total,
                                     part,
                                     i,
                                     (i == target),
                                     _flags);

        wrote = 1;
        remaining %= dj_internal_pow1000[i];
    }

    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

/**
 * @brief Which suffix an abbreviated ordinal takes.
 *
 * @param[in] _mag  the magnitude.
 * @return 1 for "st", 2 for "nd", 3 for "rd", 0 for "th".
 *
 * The last two digits decide first, since 11 to 13 take "th"; then the last
 * digit.
 */
static
unsigned
d_internal_ordinal_suffix(
    uint64_t _mag
)
{
    unsigned last2 = (unsigned)(_mag % 100u);
    if ( (last2 >= 11u) &&
         (last2 <= 13u) )
    {
        return 0u;
    }

    switch ((unsigned)(_mag % 10u))
    {
        case 1u: return 1u;
        case 2u: return 2u;
        case 3u: return 3u;
        default: return 0u;
    }
}

/**
 * @brief Writes the abbreviated English ordinal of a value, with its flags
 *        resolved.
 *
 * @param[out] _dst      the buffer, or NULL to measure only.
 * @param[in]  _dst_cap  its size in bytes.
 * @param[in]  _value    the value.
 * @param[in]  _flags    the call's flags, the program's already put in their
 *                       place.
 * @return the length of the whole text, its '\0' not counted.
 */
static
size_t
d_internal_ordinal_abbrev_i64_raw(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
)
{
    size_t   total  = 0u;
    uint64_t mag    = d_internal_abs_i64(_value);
    unsigned digits = 0u;

    if (_value < 0)
    {
        d_internal_put_char(_dst,
                            _dst_cap,
                            &total,
                            '-');
    }

    char tmp[32] = { 0 };
    do
    {
        tmp[digits++] = (char)('0' + (mag % 10u));
        mag /= 10u;
    } while (mag != 0u);

    for (unsigned i = digits; i-- > 0u;)
    {
        if ( (_flags & D_NTS_FLAG_COMMAS)  &&
             (i != (digits - 1u))          &&
             (((i + 1u) % 3u) == 0u) )
        {
            d_internal_put_char(_dst,
                                _dst_cap,
                                &total,
                                ',');
        }

        d_internal_put_char(_dst,
                            _dst_cap,
                            &total,
                            tmp[i]);
    }

    mag             = d_internal_abs_i64(_value);
    unsigned suffix = d_internal_ordinal_suffix(mag);
    switch (suffix)
    {
        case 1u:
            d_internal_put_mem(_dst,
                               _dst_cap,
                               &total,
                               "st",
                               2u);
            break;
        case 2u:
            d_internal_put_mem(_dst,
                               _dst_cap,
                               &total,
                               "nd",
                               2u);
            break;
        case 3u:
            d_internal_put_mem(_dst,
                               _dst_cap,
                               &total,
                               "rd",
                               2u);
            break;
        default:
            d_internal_put_mem(_dst,
                               _dst_cap,
                               &total,
                               "th",
                               2u);
            break;
    }

    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

// dj_internal_program
//   the program's flags, D_NTS_FLAGS_PROGRAM's: the knob's until set.
static unsigned dj_internal_program = (unsigned)D_CFG_NTS_EN_FLAGS;

// D_INTERNAL_NTS_FLAGS_OWN
//   constant: the module's own flags, the ones the program's flags keep.
#define D_INTERNAL_NTS_FLAGS_OWN                                               \
    (D_NTS_FLAG_HYPHENS | D_NTS_FLAG_COMMAS | D_NTS_FLAG_AND)

/**
 * @brief A call's flags, or the program's in their place when the call passes
 *        D_NTS_FLAGS_PROGRAM.
 *
 * @param[in] _flags  the call's flags.
 * @return the flags to write with.
 */
static
unsigned
d_internal_flags(
    unsigned _flags
)
{
    return (_flags & D_NTS_FLAGS_PROGRAM) ? dj_internal_program : _flags;
}

/*
d_nts_program_flags
  Reads dj_internal_program, the file's one copy of them; nothing locks it, as
the header warns.
*/
unsigned
d_nts_program_flags(void)
{
    return dj_internal_program;
}

/*
d_nts_set_program_flags
  Keeps only the module's own flags, D_INTERNAL_NTS_FLAGS_OWN, so a flag of
another module, or D_NTS_FLAGS_PROGRAM itself, never reaches
dj_internal_program.
*/
void
d_nts_set_program_flags(
    unsigned _flags
)
{
    dj_internal_program = _flags & D_INTERNAL_NTS_FLAGS_OWN;

    return;
}

/*
d_nts_cardinal_i64
  Resolves D_NTS_FLAGS_PROGRAM, then writes with d_internal_cardinal_i64_raw.
*/
size_t
d_nts_cardinal_i64(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
)
{
    return d_internal_cardinal_i64_raw(_dst,
                                       _dst_cap,
                                       _value,
                                       d_internal_flags(_flags));
}

/*
d_nts_ordinal_i64
  Resolves D_NTS_FLAGS_PROGRAM, then writes with d_internal_ordinal_i64_raw.
*/
size_t
d_nts_ordinal_i64(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
)
{
    return d_internal_ordinal_i64_raw(_dst,
                                      _dst_cap,
                                      _value,
                                      d_internal_flags(_flags));
}

/*
d_nts_ordinal_abbrev_i64
  Resolves D_NTS_FLAGS_PROGRAM, then writes with
d_internal_ordinal_abbrev_i64_raw.
*/
size_t
d_nts_ordinal_abbrev_i64(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
)
{
    return d_internal_ordinal_abbrev_i64_raw(_dst,
                                             _dst_cap,
                                             _value,
                                             d_internal_flags(_flags));
}
