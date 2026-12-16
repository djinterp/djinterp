/*******************************************************************************
* djinterp [text]                                          number_to_string_fr.c
*
* French number words: the word tables, and the writers behind
* number_to_string_fr.h.
*   The traditional spelling, counting in twenties from 60, with "et" before a
* unit of one; long scale for the big words, million, milliard, billion.
*
*
* path:      /src/djinterp/c/text/number_to_string_fr.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.14
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/number_to_string_fr.h"  // corresponding header
// std
#include <string.h>  // memcpy
// djinterp
#include "../../../../inc/djinterp/config/c/text/cfg_number_to_string.h"  // D_CFG_NTS_FR_FLAGS
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t


// dj_nts_fr_word
//   struct: a word of the tables below, and its length in bytes.
struct dj_nts_fr_word
{
    const char*   s;
    unsigned char len;
};

// D_INTERNAL_NTS_FR_WORD
//   macro: a table's entry: the literal and its length.
#define D_INTERNAL_NTS_FR_WORD(lit) { lit, (unsigned char)(sizeof(lit) - 1u) }

// D_INTERNAL_NTS_FR_INVARIABLE
//   constant: a flag of the file's own, never a caller's: the group stands
// before "mille", so "cent" and "quatre-vingt" stay without their plural's
// "s": "deux cent mille", "quatre-vingt mille".
#define D_INTERNAL_NTS_FR_INVARIABLE 0x40000000u

static const struct dj_nts_fr_word UNITS[] =
{
    D_INTERNAL_NTS_FR_WORD("zéro"),
    D_INTERNAL_NTS_FR_WORD("un"),
    D_INTERNAL_NTS_FR_WORD("deux"),
    D_INTERNAL_NTS_FR_WORD("trois"),
    D_INTERNAL_NTS_FR_WORD("quatre"),
    D_INTERNAL_NTS_FR_WORD("cinq"),
    D_INTERNAL_NTS_FR_WORD("six"),
    D_INTERNAL_NTS_FR_WORD("sept"),
    D_INTERNAL_NTS_FR_WORD("huit"),
    D_INTERNAL_NTS_FR_WORD("neuf")
};

static const struct dj_nts_fr_word CARDINAL_0_16[] =
{
    D_INTERNAL_NTS_FR_WORD("zéro"),
    D_INTERNAL_NTS_FR_WORD("un"),
    D_INTERNAL_NTS_FR_WORD("deux"),
    D_INTERNAL_NTS_FR_WORD("trois"),
    D_INTERNAL_NTS_FR_WORD("quatre"),
    D_INTERNAL_NTS_FR_WORD("cinq"),
    D_INTERNAL_NTS_FR_WORD("six"),
    D_INTERNAL_NTS_FR_WORD("sept"),
    D_INTERNAL_NTS_FR_WORD("huit"),
    D_INTERNAL_NTS_FR_WORD("neuf"),
    D_INTERNAL_NTS_FR_WORD("dix"),
    D_INTERNAL_NTS_FR_WORD("onze"),
    D_INTERNAL_NTS_FR_WORD("douze"),
    D_INTERNAL_NTS_FR_WORD("treize"),
    D_INTERNAL_NTS_FR_WORD("quatorze"),
    D_INTERNAL_NTS_FR_WORD("quinze"),
    D_INTERNAL_NTS_FR_WORD("seize")
};

static const struct dj_nts_fr_word ORDINAL_0_16[] =
{
    D_INTERNAL_NTS_FR_WORD("zéroième"),
    D_INTERNAL_NTS_FR_WORD("unième"),
    D_INTERNAL_NTS_FR_WORD("deuxième"),
    D_INTERNAL_NTS_FR_WORD("troisième"),
    D_INTERNAL_NTS_FR_WORD("quatrième"),
    D_INTERNAL_NTS_FR_WORD("cinquième"),
    D_INTERNAL_NTS_FR_WORD("sixième"),
    D_INTERNAL_NTS_FR_WORD("septième"),
    D_INTERNAL_NTS_FR_WORD("huitième"),
    D_INTERNAL_NTS_FR_WORD("neuvième"),
    D_INTERNAL_NTS_FR_WORD("dixième"),
    D_INTERNAL_NTS_FR_WORD("onzième"),
    D_INTERNAL_NTS_FR_WORD("douzième"),
    D_INTERNAL_NTS_FR_WORD("treizième"),
    D_INTERNAL_NTS_FR_WORD("quatorzième"),
    D_INTERNAL_NTS_FR_WORD("quinzième"),
    D_INTERNAL_NTS_FR_WORD("seizième")
};

static const struct dj_nts_fr_word TENS[] =
{
    D_INTERNAL_NTS_FR_WORD(""),
    D_INTERNAL_NTS_FR_WORD(""),
    D_INTERNAL_NTS_FR_WORD("vingt"),
    D_INTERNAL_NTS_FR_WORD("trente"),
    D_INTERNAL_NTS_FR_WORD("quarante"),
    D_INTERNAL_NTS_FR_WORD("cinquante"),
    D_INTERNAL_NTS_FR_WORD("soixante")
};

static const struct dj_nts_fr_word TENS_ORDINALS[] =
{
    D_INTERNAL_NTS_FR_WORD(""),
    D_INTERNAL_NTS_FR_WORD(""),
    D_INTERNAL_NTS_FR_WORD("vingtième"),
    D_INTERNAL_NTS_FR_WORD("trentième"),
    D_INTERNAL_NTS_FR_WORD("quarantième"),
    D_INTERNAL_NTS_FR_WORD("cinquantième"),
    D_INTERNAL_NTS_FR_WORD("soixantième")
};

static const struct dj_nts_fr_word MAGNITUDES[] =
{
    D_INTERNAL_NTS_FR_WORD(""),
    D_INTERNAL_NTS_FR_WORD("mille"),
    D_INTERNAL_NTS_FR_WORD("million"),
    D_INTERNAL_NTS_FR_WORD("milliard"),
    D_INTERNAL_NTS_FR_WORD("billion"),
    D_INTERNAL_NTS_FR_WORD("billiard"),
    D_INTERNAL_NTS_FR_WORD("trillion")
};

static const struct dj_nts_fr_word MAGNITUDE_ORDINALS[] =
{
    D_INTERNAL_NTS_FR_WORD(""),
    D_INTERNAL_NTS_FR_WORD("millième"),
    D_INTERNAL_NTS_FR_WORD("millionième"),
    D_INTERNAL_NTS_FR_WORD("milliardième"),
    D_INTERNAL_NTS_FR_WORD("billionième"),
    D_INTERNAL_NTS_FR_WORD("billiardième"),
    D_INTERNAL_NTS_FR_WORD("trillionième")
};

/**
 * @brief How many of a cut text's bytes end on a whole UTF-8 character.
 *
 * @param[in] _s    the text's bytes.
 * @param[in] _len  how many of them fit.
 * @return _len, less the bytes of a last character that does not fit whole.
 */
static
size_t
nts_fr_whole_utf8(
    const char* _s,
    size_t      _len
)
{
    size_t   start = _len;
    unsigned lead  = 0u;
    size_t   need  = 1u;

    // back to the last character's first byte, past its continuation bytes
    while ( (start > 0u) &&
            (((unsigned char)_s[start - 1u] & 0xC0u) == 0x80u) )
    {
        --start;
    }

    if (start == 0u)
    {
        return 0u;
    }

    --start;
    lead = (unsigned char)_s[start];

    if ((lead & 0xE0u) == 0xC0u)
    {
        need = 2u;
    }
    else if ((lead & 0xF0u) == 0xE0u)
    {
        need = 3u;
    }
    else if ((lead & 0xF8u) == 0xF0u)
    {
        need = 4u;
    }

    return ((_len - start) < need) ? start : _len;
}

/**
 * @brief Terminates the text: after its last byte, or, when the text was cut
 *        short, after its last whole UTF-8 character that fits.
 *
 * @param[out] _dst      the buffer, or NULL to measure only.
 * @param[in]  _dst_cap  its size in bytes.
 * @param[in]  _total    the text's length, whether it fit or not.
 *
 * Nothing is written when there is no buffer, or no room in it: a NULL _dst
 * or a _dst_cap of 0, either of which is how a caller only measures. A cut
 * text never ends inside a character: the bytes of one that does not fit
 * whole are dropped.
 */
static
void
nts_fr_term(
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
        size_t end = nts_fr_whole_utf8(_dst,
                                       _dst_cap - 1u);

        _dst[end] = '\0';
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
nts_fr_put_mem(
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
nts_fr_put_word(
    char*                 _dst,
    size_t                _dst_cap,
    size_t*               _total,
    struct dj_nts_fr_word _w
)
{
    nts_fr_put_mem(_dst,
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
nts_fr_put_char(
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
nts_fr_put_space(
    char*   _dst,
    size_t  _dst_cap,
    size_t* _total
)
{
    nts_fr_put_char(_dst,
                    _dst_cap,
                    _total,
                    ' ');

    return;
}

/**
 * @brief Appends what joins the parts of a compound: a hyphen with
 *        D_NTS_FR_FLAG_HYPHENS, else a space.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _flags    the call's flags.
 */
static
void
nts_fr_put_joiner(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _flags
)
{
    nts_fr_put_char(_dst,
                    _dst_cap,
                    _total,
                    (_flags & D_NTS_FR_FLAG_HYPHENS) ? '-' : ' ');

    return;
}

/**
 * @brief Appends " et ", as in "vingt et un".
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 */
static
void
nts_fr_put_et(
    char*   _dst,
    size_t  _dst_cap,
    size_t* _total
)
{
    nts_fr_put_mem(_dst,
                   _dst_cap,
                   _total,
                   " et ",
                   4u);

    return;
}

/**
 * @brief Appends what comes between two groups: ", " with D_NTS_FR_FLAG_COMMAS,
 *        else a space.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _flags    the call's flags.
 */
static
void
nts_fr_put_group_connector(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _flags
)
{
    if (_flags & D_NTS_FR_FLAG_COMMAS)
    {
        nts_fr_put_mem(_dst,
                       _dst_cap,
                       _total,
                       ", ",
                       2u);

        return;
    }

    nts_fr_put_space(_dst,
                     _dst_cap,
                     _total);

    return;
}

/**
 * @brief Appends "quatre", the joiner and "vingt": the base of 80 to 99.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _flags    the call's flags.
 */
static
void
nts_fr_put_quatre_vingt_base(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _flags
)
{
    nts_fr_put_word(_dst,
                    _dst_cap,
                    _total,
                    UNITS[4]);
    nts_fr_put_joiner(_dst,
                      _dst_cap,
                      _total,
                      _flags);
    nts_fr_put_mem(_dst,
                   _dst_cap,
                   _total,
                   "vingt",
                   5u);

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
nts_fr_abs_i64(
    int64_t _value
)
{
    uint64_t u = (uint64_t)_value;

    return (_value < 0) ? (UINT64_C(0) - u) : u;
}

/**
 * @brief Appends the cardinal of 17 to 69.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the number, 17 to 69.
 * @param[in]     _flags    the call's flags, the program's already put in their
 *                          place.
 *
 * 17 to 19 are "dix" and the unit; from 20 the tens, then "et un" for 1, else
 * the joiner and the unit.
 */
static
void
nts_fr_put_tens_cardinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    unsigned _flags
)
{
    unsigned ones = _value % 10u;

    // 17 to 19: dix, then the unit
    if (_value < 20u)
    {
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        CARDINAL_0_16[10u]);
        nts_fr_put_joiner(_dst,
                          _dst_cap,
                          _total,
                          _flags);
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        UNITS[_value - 10u]);

        return;
    }

    nts_fr_put_word(_dst,
                    _dst_cap,
                    _total,
                    TENS[_value / 10u]);

    if (ones == 0u)
    {
        return;
    }

    if (ones == 1u)
    {
        nts_fr_put_et(_dst,
                      _dst_cap,
                      _total);
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        UNITS[1]);

        return;
    }

    nts_fr_put_joiner(_dst,
                      _dst_cap,
                      _total,
                      _flags);
    nts_fr_put_word(_dst,
                    _dst_cap,
                    _total,
                    UNITS[ones]);

    return;
}

/**
 * @brief Appends the cardinal of a number under 100.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the number, 0 to 99.
 * @param[in]     _flags    the call's flags, the program's already put in their
 *                          place.
 *
 * French counts in twenties from 60: 70 to 79 are "soixante" and 10 to 19, 80
 * to 99 "quatre-vingt" and 0 to 19, with the plural "quatre-vingts" for 80
 * alone, but before "mille", where it stays "quatre-vingt".
 */
static
void
nts_fr_parse_sub100_cardinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    unsigned _flags
)
{
    if (_value <= 16u)
    {
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        CARDINAL_0_16[_value]);

        return;
    }

    if (_value < 70u)
    {
        nts_fr_put_tens_cardinal(_dst,
                                 _dst_cap,
                                 _total,
                                 _value,
                                 _flags);

        return;
    }

    if (_value < 80u)
    {
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        TENS[6]);
        if (_value == 71u)
        {
            nts_fr_put_et(_dst,
                          _dst_cap,
                          _total);
            nts_fr_put_word(_dst,
                            _dst_cap,
                            _total,
                            CARDINAL_0_16[11]);

            return;
        }

        nts_fr_put_joiner(_dst,
                          _dst_cap,
                          _total,
                          _flags);
        nts_fr_parse_sub100_cardinal(_dst,
                                     _dst_cap,
                                     _total,
                                     _value - 60u,
                                     _flags);

        return;
    }

    nts_fr_put_quatre_vingt_base(_dst,
                                 _dst_cap,
                                 _total,
                                 _flags);
    if (_value == 80u)
    {
        if (!(_flags & D_INTERNAL_NTS_FR_INVARIABLE))
        {
            nts_fr_put_char(_dst,
                            _dst_cap,
                            _total,
                            's');
        }

        return;
    }

    nts_fr_put_joiner(_dst,
                      _dst_cap,
                      _total,
                      _flags);
    nts_fr_parse_sub100_cardinal(_dst,
                                 _dst_cap,
                                 _total,
                                 _value - 80u,
                                 _flags);

    return;
}

/**
 * @brief Appends the ordinal of 17 to 69.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the number, 17 to 69.
 * @param[in]     _flags    the call's flags, the program's already put in their
 *                          place.
 *
 * A round ten takes the ordinal whole, "vingtième"; otherwise only the unit
 * does, "vingt et unième".
 */
static
void
nts_fr_put_tens_ordinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    unsigned _flags
)
{
    unsigned tens = _value / 10u;
    unsigned ones = _value % 10u;

    // 17 to 19: dix, then the unit
    if (_value < 20u)
    {
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        CARDINAL_0_16[10u]);
        nts_fr_put_joiner(_dst,
                          _dst_cap,
                          _total,
                          _flags);
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        ORDINAL_0_16[_value - 10u]);

        return;
    }

    if (ones == 0u)
    {
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        TENS_ORDINALS[tens]);

        return;
    }

    nts_fr_put_word(_dst,
                    _dst_cap,
                    _total,
                    TENS[tens]);

    if (ones == 1u)
    {
        nts_fr_put_et(_dst,
                      _dst_cap,
                      _total);
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        ORDINAL_0_16[1]);

        return;
    }

    nts_fr_put_joiner(_dst,
                      _dst_cap,
                      _total,
                      _flags);
    nts_fr_put_word(_dst,
                    _dst_cap,
                    _total,
                    ORDINAL_0_16[ones]);

    return;
}

/**
 * @brief Appends the ordinal of a number under 100.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the number, 0 to 99.
 * @param[in]     _flags    the call's flags, the program's already put in their
 *                          place.
 *
 * As the cardinal, counting in twenties from 60, with only the last word in the
 * ordinal's form: 80 is "quatre-vingtième", without the cardinal's plural.
 */
static
void
nts_fr_parse_sub100_ordinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    unsigned _flags
)
{
    if (_value <= 16u)
    {
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        ORDINAL_0_16[_value]);

        return;
    }

    if (_value < 70u)
    {
        nts_fr_put_tens_ordinal(_dst,
                                _dst_cap,
                                _total,
                                _value,
                                _flags);

        return;
    }

    // 70 to 79: soixante, then 10 to 19's ordinal, "et onzième" for 71
    if (_value < 80u)
    {
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        TENS[6]);
        if (_value == 71u)
        {
            nts_fr_put_et(_dst,
                          _dst_cap,
                          _total);
            nts_fr_put_word(_dst,
                            _dst_cap,
                            _total,
                            ORDINAL_0_16[11]);

            return;
        }

        nts_fr_put_joiner(_dst,
                          _dst_cap,
                          _total,
                          _flags);
        nts_fr_parse_sub100_ordinal(_dst,
                                    _dst_cap,
                                    _total,
                                    _value - 60u,
                                    _flags);

        return;
    }

    if (_value == 80u)
    {
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        UNITS[4]);
        nts_fr_put_joiner(_dst,
                          _dst_cap,
                          _total,
                          _flags);
        nts_fr_put_mem(_dst,
                       _dst_cap,
                       _total,
                       "vingtième",
                       10u);

        return;
    }

    nts_fr_put_quatre_vingt_base(_dst,
                                 _dst_cap,
                                 _total,
                                 _flags);
    nts_fr_put_joiner(_dst,
                      _dst_cap,
                      _total,
                      _flags);
    nts_fr_parse_sub100_ordinal(_dst,
                                _dst_cap,
                                _total,
                                _value - 80u,
                                _flags);

    return;
}

/**
 * @brief Appends the cardinal of a group of three digits; nothing for 0.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the group, 0 to 999.
 * @param[in]     _flags    the call's flags, the program's already put in their
 *                          place.
 *
 * One hundred is "cent", without "un"; a round number of hundreds above one
 * takes the plural, "deux cents", but before "mille", where it stays "deux
 * cent mille".
 */
static
void
nts_fr_parse_triplet_cardinal(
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

    if (_value < 100u)
    {
        nts_fr_parse_sub100_cardinal(_dst,
                                     _dst_cap,
                                     _total,
                                     _value,
                                     _flags);

        return;
    }

    unsigned hundreds = _value / 100u;
    unsigned rem      = _value % 100u;

    if (hundreds == 1u)
    {
        nts_fr_put_mem(_dst,
                       _dst_cap,
                       _total,
                       "cent",
                       4u);
    }
    else
    {
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        UNITS[hundreds]);
        nts_fr_put_space(_dst,
                         _dst_cap,
                         _total);
        nts_fr_put_mem(_dst,
                       _dst_cap,
                       _total,
                       "cent",
                       4u);
    }

    if (rem == 0u)
    {
        if ( (hundreds > 1u) &&
             !(_flags & D_INTERNAL_NTS_FR_INVARIABLE) )
        {
            nts_fr_put_char(_dst,
                            _dst_cap,
                            _total,
                            's');
        }

        return;
    }

    nts_fr_put_space(_dst,
                     _dst_cap,
                     _total);
    nts_fr_parse_sub100_cardinal(_dst,
                                 _dst_cap,
                                 _total,
                                 rem,
                                 _flags);

    return;
}

/**
 * @brief Appends the ordinal of a group of three digits.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the group, 0 to 999.
 * @param[in]     _flags    the call's flags, the program's already put in their
 *                          place.
 *
 * A round hundred ends in "centième"; otherwise "cent" stays and the rest under
 * 100 takes the ordinal's form.
 */
static
void
nts_fr_parse_triplet_ordinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    unsigned _flags
)
{
    if (_value < 100u)
    {
        nts_fr_parse_sub100_ordinal(_dst,
                                    _dst_cap,
                                    _total,
                                    _value,
                                    _flags);

        return;
    }

    unsigned hundreds = _value / 100u;
    unsigned rem      = _value % 100u;

    if (rem == 0u)
    {
        if (hundreds == 1u)
        {
            nts_fr_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "centième",
                           9u);
        }
        else
        {
            nts_fr_put_word(_dst,
                            _dst_cap,
                            _total,
                            UNITS[hundreds]);
            nts_fr_put_space(_dst,
                             _dst_cap,
                             _total);
            nts_fr_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "centième",
                           9u);
        }

        return;
    }

    if (hundreds == 1u)
    {
        nts_fr_put_mem(_dst,
                       _dst_cap,
                       _total,
                       "cent",
                       4u);
    }
    else
    {
        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        UNITS[hundreds]);
        nts_fr_put_space(_dst,
                         _dst_cap,
                         _total);
        nts_fr_put_mem(_dst,
                       _dst_cap,
                       _total,
                       "cent",
                       4u);
    }

    nts_fr_put_space(_dst,
                     _dst_cap,
                     _total);
    nts_fr_parse_sub100_ordinal(_dst,
                                _dst_cap,
                                _total,
                                rem,
                                _flags);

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
nts_fr_split_triplets(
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
 * @brief Appends a group of a cardinal with its big word.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _part     the group, 1 to 999.
 * @param[in]     _index    the group's place: 0 for the units, 1 for the
 *                          thousands, 2 for the millions, and so on.
 * @param[in]     _flags    the call's flags, the program's already put in their
 *                          place.
 *
 * One thousand is "mille", without "un", and never takes the plural; one
 * million and up keep their "un", and their plural takes "s". Before "mille",
 * "cent" and "quatre-vingt" stay without theirs.
 */
static
void
nts_fr_put_cardinal_group(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _part,
    int      _index,
    unsigned _flags
)
{
    if (_index == 0)
    {
        nts_fr_parse_triplet_cardinal(_dst,
                                      _dst_cap,
                                      _total,
                                      _part,
                                      _flags);

        return;
    }

    // one thousand is "mille"; one million and up keep their "un"
    if (_part == 1u)
    {
        if (_index != 1)
        {
            nts_fr_put_word(_dst,
                            _dst_cap,
                            _total,
                            UNITS[1]);
            nts_fr_put_space(_dst,
                             _dst_cap,
                             _total);
        }

        nts_fr_put_word(_dst,
                        _dst_cap,
                        _total,
                        MAGNITUDES[_index]);

        return;
    }

    nts_fr_parse_triplet_cardinal(_dst,
                                  _dst_cap,
                                  _total,
                                  _part,
                                  (_index == 1)
                                    ? (_flags | D_INTERNAL_NTS_FR_INVARIABLE)
                                    : _flags);
    nts_fr_put_space(_dst,
                     _dst_cap,
                     _total);
    nts_fr_put_word(_dst,
                    _dst_cap,
                    _total,
                    MAGNITUDES[_index]);

    // "mille" never takes the plural; "millions" and up do
    if (_index != 1)
    {
        nts_fr_put_char(_dst,
                        _dst_cap,
                        _total,
                        's');
    }

    return;
}

/**
 * @brief Appends the last group of an ordinal that is not 0: its big word in
 *        the ordinal's form, or in the units the group's own ordinal.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _part     the group, 1 to 999.
 * @param[in]     _index    the group's place: 0 for the units, 1 for the
 *                          thousands, 2 for the millions, and so on.
 * @param[in]     _flags    the call's flags, the program's already put in their
 *                          place.
 *
 * A count of one leaves only the big word: "millième", "millionième".
 */
static
void
nts_fr_put_ordinal_group(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _part,
    int      _index,
    unsigned _flags
)
{
    if (_index == 0)
    {
        nts_fr_parse_triplet_ordinal(_dst,
                                     _dst_cap,
                                     _total,
                                     _part,
                                     _flags);

        return;
    }

    // before "millième" as before "mille", no plural's "s"
    if (_part != 1u)
    {
        nts_fr_parse_triplet_cardinal(_dst,
                                      _dst_cap,
                                      _total,
                                      _part,
                                      (_index == 1)
                                        ? (_flags |
                                           D_INTERNAL_NTS_FR_INVARIABLE)
                                        : _flags);
        nts_fr_put_space(_dst,
                         _dst_cap,
                         _total);
    }

    nts_fr_put_word(_dst,
                    _dst_cap,
                    _total,
                    MAGNITUDE_ORDINALS[_index]);

    return;
}

/**
 * @brief Writes the French cardinal of a value, with its flags resolved.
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
nts_fr_cardinal_i64_raw(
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
        nts_fr_put_word(_dst,
                        _dst_cap,
                        &total,
                        UNITS[0]);
        nts_fr_term(_dst,
                    _dst_cap,
                    total);

        return total;
    }

    uint64_t mag = nts_fr_abs_i64(_value);
    if (_value < 0)
    {
        nts_fr_put_mem(_dst,
                       _dst_cap,
                       &total,
                       "moins ",
                       6u);
    }

    unsigned triplets[7];  // filled before it is read
    hi = nts_fr_split_triplets(mag,
                               triplets);

    for (int i = hi; i >= 0; --i)
    {
        unsigned part = triplets[i];
        if (part == 0u)
        {
            continue;
        }

        if (wrote)
        {
            nts_fr_put_group_connector(_dst,
                                       _dst_cap,
                                       &total,
                                       _flags);
        }

        nts_fr_put_cardinal_group(_dst,
                                  _dst_cap,
                                  &total,
                                  part,
                                  i,
                                  _flags);

        wrote = 1;
    }

    nts_fr_term(_dst,
                _dst_cap,
                total);

    return total;
}

/**
 * @brief Writes the French ordinal word of a value, with its flags resolved.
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
nts_fr_ordinal_i64_raw(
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
        nts_fr_put_word(_dst,
                        _dst_cap,
                        &total,
                        ORDINAL_0_16[0]);
        nts_fr_term(_dst,
                    _dst_cap,
                    total);

        return total;
    }

    uint64_t mag = nts_fr_abs_i64(_value);
    if (_value < 0)
    {
        nts_fr_put_mem(_dst,
                       _dst_cap,
                       &total,
                       "moins ",
                       6u);
    }

    // 1 alone is "premier"; in a compound it is "unième"
    if (mag == 1u)
    {
        nts_fr_put_mem(_dst,
                       _dst_cap,
                       &total,
                       "premier",
                       7u);
        nts_fr_term(_dst,
                    _dst_cap,
                    total);

        return total;
    }

    unsigned triplets[7];  // filled before it is read
    hi = nts_fr_split_triplets(mag,
                               triplets);

    for (target = 0;
         ( (target < 7) &&
           (triplets[target] == 0u) );
         ++target)
    {
    }

    for (int i = hi; i >= 0; --i)
    {
        unsigned part = triplets[i];
        if (part == 0u)
        {
            continue;
        }

        if (wrote)
        {
            nts_fr_put_group_connector(_dst,
                                       _dst_cap,
                                       &total,
                                       _flags);
        }

        if (i == target)
        {
            nts_fr_put_ordinal_group(_dst,
                                     _dst_cap,
                                     &total,
                                     part,
                                     i,
                                     _flags);
        }
        else
        {
            nts_fr_put_cardinal_group(_dst,
                                      _dst_cap,
                                      &total,
                                      part,
                                      i,
                                      _flags);
        }

        wrote = 1;
    }

    nts_fr_term(_dst,
                _dst_cap,
                total);

    return total;
}

/**
 * @brief Writes the abbreviated French ordinal of a value, with its flags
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
nts_fr_ordinal_abbrev_i64_raw(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
)
{
    size_t   total  = 0u;
    uint64_t mag    = nts_fr_abs_i64(_value);
    unsigned digits = 0u;

    if (_value < 0)
    {
        nts_fr_put_char(_dst,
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
        if ( (_flags & D_NTS_FR_FLAG_COMMAS) &&
             (i != (digits - 1u))          &&
             (((i + 1u) % 3u) == 0u) )
        {
            nts_fr_put_char(_dst,
                            _dst_cap,
                            &total,
                            ',');
        }

        nts_fr_put_char(_dst,
                        _dst_cap,
                        &total,
                        tmp[i]);
    }

    if (nts_fr_abs_i64(_value) == 1u)
    {
        nts_fr_put_mem(_dst,
                       _dst_cap,
                       &total,
                       "er",
                       2u);
    }
    else
    {
        nts_fr_put_char(_dst,
                        _dst_cap,
                        &total,
                        'e');
    }

    nts_fr_term(_dst,
                _dst_cap,
                total);

    return total;
}

// nts_fr_program
//   the program's flags, D_NTS_FR_FLAGS_PROGRAM's: the knob's until set.
static unsigned nts_fr_program = (unsigned)D_CFG_NTS_FR_FLAGS;

// D_INTERNAL_NTS_FR_FLAGS_OWN
//   constant: the module's own flags, the ones the program's flags keep.
#define D_INTERNAL_NTS_FR_FLAGS_OWN                                            \
    (unsigned)(D_NTS_FR_FLAG_HYPHENS | D_NTS_FR_FLAG_COMMAS)

/**
 * @brief A call's flags, or the program's in their place when the call passes
 *        D_NTS_FR_FLAGS_PROGRAM.
 *
 * @param[in] _flags  the call's flags.
 * @return the flags to write with.
 */
static
unsigned
nts_fr_flags(
    unsigned _flags
)
{
    unsigned flags = (_flags & D_NTS_FR_FLAGS_PROGRAM) ? nts_fr_program
                                                       : _flags;

    // the file's own flag is never a caller's
    return (flags & ~D_INTERNAL_NTS_FR_INVARIABLE);
}

/*
nts_fr_program_flags
  Reads nts_fr_program, the file's one copy of them; nothing locks it, as the
header warns.
*/
unsigned
nts_fr_program_flags(void)
{
    return nts_fr_program;
}

/*
nts_fr_set_program_flags
  Keeps only the module's own flags, D_INTERNAL_NTS_FR_FLAGS_OWN, so a flag of
another module, or D_NTS_FR_FLAGS_PROGRAM itself, never reaches nts_fr_program.
*/
void
nts_fr_set_program_flags(
    unsigned _flags
)
{
    nts_fr_program = _flags & D_INTERNAL_NTS_FR_FLAGS_OWN;

    return;
}

/*
nts_fr_cardinal_i64
  Resolves D_NTS_FR_FLAGS_PROGRAM, then writes with nts_fr_cardinal_i64_raw.
*/
size_t
nts_fr_cardinal_i64(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
)
{
    return nts_fr_cardinal_i64_raw(_dst,
                                   _dst_cap,
                                   _value,
                                   nts_fr_flags(_flags));
}

/*
nts_fr_ordinal_i64
  Resolves D_NTS_FR_FLAGS_PROGRAM, then writes with nts_fr_ordinal_i64_raw.
*/
size_t
nts_fr_ordinal_i64(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
)
{
    return nts_fr_ordinal_i64_raw(_dst,
                                  _dst_cap,
                                  _value,
                                  nts_fr_flags(_flags));
}

/*
nts_fr_ordinal_abbrev_i64
  Resolves D_NTS_FR_FLAGS_PROGRAM, then writes with
nts_fr_ordinal_abbrev_i64_raw.
*/
size_t
nts_fr_ordinal_abbrev_i64(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
)
{
    return nts_fr_ordinal_abbrev_i64_raw(_dst,
                                         _dst_cap,
                                         _value,
                                         nts_fr_flags(_flags));
}
