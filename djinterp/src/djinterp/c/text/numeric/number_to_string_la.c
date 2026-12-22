/*******************************************************************************
* djinterp [text]                                          number_to_string_la.c
*
* Latin number words: the word tables, the Roman numerals, and the writers
* behind number_to_string_la.h.
*   Classical vocabulary, the words for large numbers stacked from mille and
* milia; the ordinals' thousands are numeral adverbs, "bis millesimus"; past
* 3999 the forms the header lists.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/numeric/number_to_string_la.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_la.h"  // corresponding header
// std
#include <string.h>  // memcpy, strlen
// djinterp
#include "../../../../../inc/djinterp/config/c/text/numeric/cfg_number_to_string.h"  // D_CFG_NTS_LA_FLAGS
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t


// dj_nts_la_word
//   struct: a word of the tables below, and its length in bytes.
struct dj_nts_la_word
{
    const char*   s;
    unsigned char len;
};

// D_INTERNAL_NTS_LA_WORD
//   macro: a table's entry: the literal and its length.
#define D_INTERNAL_NTS_LA_WORD(lit) { lit, (unsigned char)(sizeof(lit) - 1u) }

enum
{
    NTS_LA_GENDER_MASC   = 0,
    NTS_LA_GENDER_NEUTER = 1
};

static const struct dj_nts_la_word dj_internal_units_masc[] =
{
    D_INTERNAL_NTS_LA_WORD("nihil"),
    D_INTERNAL_NTS_LA_WORD("unus"),
    D_INTERNAL_NTS_LA_WORD("duo"),
    D_INTERNAL_NTS_LA_WORD("tres"),
    D_INTERNAL_NTS_LA_WORD("quattuor"),
    D_INTERNAL_NTS_LA_WORD("quinque"),
    D_INTERNAL_NTS_LA_WORD("sex"),
    D_INTERNAL_NTS_LA_WORD("septem"),
    D_INTERNAL_NTS_LA_WORD("octo"),
    D_INTERNAL_NTS_LA_WORD("novem")
};

static const struct dj_nts_la_word dj_internal_units_neuter[] =
{
    D_INTERNAL_NTS_LA_WORD("nihil"),
    D_INTERNAL_NTS_LA_WORD("unum"),
    D_INTERNAL_NTS_LA_WORD("duo"),
    D_INTERNAL_NTS_LA_WORD("tria"),
    D_INTERNAL_NTS_LA_WORD("quattuor"),
    D_INTERNAL_NTS_LA_WORD("quinque"),
    D_INTERNAL_NTS_LA_WORD("sex"),
    D_INTERNAL_NTS_LA_WORD("septem"),
    D_INTERNAL_NTS_LA_WORD("octo"),
    D_INTERNAL_NTS_LA_WORD("novem")
};

static const struct dj_nts_la_word dj_internal_unit_ordinals[] =
{
    D_INTERNAL_NTS_LA_WORD("nullesimus"),
    D_INTERNAL_NTS_LA_WORD("primus"),
    D_INTERNAL_NTS_LA_WORD("secundus"),
    D_INTERNAL_NTS_LA_WORD("tertius"),
    D_INTERNAL_NTS_LA_WORD("quartus"),
    D_INTERNAL_NTS_LA_WORD("quintus"),
    D_INTERNAL_NTS_LA_WORD("sextus"),
    D_INTERNAL_NTS_LA_WORD("septimus"),
    D_INTERNAL_NTS_LA_WORD("octavus"),
    D_INTERNAL_NTS_LA_WORD("nonus")
};

static const struct dj_nts_la_word dj_internal_teens[] =
{
    D_INTERNAL_NTS_LA_WORD("decem"),
    D_INTERNAL_NTS_LA_WORD("undecim"),
    D_INTERNAL_NTS_LA_WORD("duodecim"),
    D_INTERNAL_NTS_LA_WORD("tredecim"),
    D_INTERNAL_NTS_LA_WORD("quattuordecim"),
    D_INTERNAL_NTS_LA_WORD("quindecim"),
    D_INTERNAL_NTS_LA_WORD("sedecim"),
    D_INTERNAL_NTS_LA_WORD("septendecim"),
    D_INTERNAL_NTS_LA_WORD("duodeviginti"),
    D_INTERNAL_NTS_LA_WORD("undeviginti")
};

static const struct dj_nts_la_word dj_internal_teen_ordinals[] =
{
    D_INTERNAL_NTS_LA_WORD("decimus"),
    D_INTERNAL_NTS_LA_WORD("undecimus"),
    D_INTERNAL_NTS_LA_WORD("duodecimus"),
    D_INTERNAL_NTS_LA_WORD("tertius decimus"),
    D_INTERNAL_NTS_LA_WORD("quartus decimus"),
    D_INTERNAL_NTS_LA_WORD("quintus decimus"),
    D_INTERNAL_NTS_LA_WORD("sextus decimus"),
    D_INTERNAL_NTS_LA_WORD("septimus decimus"),
    D_INTERNAL_NTS_LA_WORD("duodevicesimus"),
    D_INTERNAL_NTS_LA_WORD("undevicesimus")
};

static const struct dj_nts_la_word dj_internal_tens[] =
{
    D_INTERNAL_NTS_LA_WORD(""),
    D_INTERNAL_NTS_LA_WORD(""),
    D_INTERNAL_NTS_LA_WORD("viginti"),
    D_INTERNAL_NTS_LA_WORD("triginta"),
    D_INTERNAL_NTS_LA_WORD("quadraginta"),
    D_INTERNAL_NTS_LA_WORD("quinquaginta"),
    D_INTERNAL_NTS_LA_WORD("sexaginta"),
    D_INTERNAL_NTS_LA_WORD("septuaginta"),
    D_INTERNAL_NTS_LA_WORD("octoginta"),
    D_INTERNAL_NTS_LA_WORD("nonaginta")
};

static const struct dj_nts_la_word dj_internal_tens_ordinals[] =
{
    D_INTERNAL_NTS_LA_WORD(""),
    D_INTERNAL_NTS_LA_WORD(""),
    D_INTERNAL_NTS_LA_WORD("vicesimus"),
    D_INTERNAL_NTS_LA_WORD("tricesimus"),
    D_INTERNAL_NTS_LA_WORD("quadragesimus"),
    D_INTERNAL_NTS_LA_WORD("quinquagesimus"),
    D_INTERNAL_NTS_LA_WORD("sexagesimus"),
    D_INTERNAL_NTS_LA_WORD("septuagesimus"),
    D_INTERNAL_NTS_LA_WORD("octogesimus"),
    D_INTERNAL_NTS_LA_WORD("nonagesimus")
};

static const struct dj_nts_la_word dj_internal_hundreds_masc[] =
{
    D_INTERNAL_NTS_LA_WORD(""),
    D_INTERNAL_NTS_LA_WORD("centum"),
    D_INTERNAL_NTS_LA_WORD("ducenti"),
    D_INTERNAL_NTS_LA_WORD("trecenti"),
    D_INTERNAL_NTS_LA_WORD("quadringenti"),
    D_INTERNAL_NTS_LA_WORD("quingenti"),
    D_INTERNAL_NTS_LA_WORD("sescenti"),
    D_INTERNAL_NTS_LA_WORD("septingenti"),
    D_INTERNAL_NTS_LA_WORD("octingenti"),
    D_INTERNAL_NTS_LA_WORD("nongenti")
};

static const struct dj_nts_la_word dj_internal_hundreds_neuter[] =
{
    D_INTERNAL_NTS_LA_WORD(""),
    D_INTERNAL_NTS_LA_WORD("centum"),
    D_INTERNAL_NTS_LA_WORD("ducenta"),
    D_INTERNAL_NTS_LA_WORD("trecenta"),
    D_INTERNAL_NTS_LA_WORD("quadringenta"),
    D_INTERNAL_NTS_LA_WORD("quingenta"),
    D_INTERNAL_NTS_LA_WORD("sescenta"),
    D_INTERNAL_NTS_LA_WORD("septingenta"),
    D_INTERNAL_NTS_LA_WORD("octingenta"),
    D_INTERNAL_NTS_LA_WORD("nongenta")
};

static const struct dj_nts_la_word dj_internal_hundred_ordinals[] =
{
    D_INTERNAL_NTS_LA_WORD(""),
    D_INTERNAL_NTS_LA_WORD("centesimus"),
    D_INTERNAL_NTS_LA_WORD("ducentesimus"),
    D_INTERNAL_NTS_LA_WORD("trecentesimus"),
    D_INTERNAL_NTS_LA_WORD("quadringentesimus"),
    D_INTERNAL_NTS_LA_WORD("quingentesimus"),
    D_INTERNAL_NTS_LA_WORD("sescentesimus"),
    D_INTERNAL_NTS_LA_WORD("septingentesimus"),
    D_INTERNAL_NTS_LA_WORD("octingentesimus"),
    D_INTERNAL_NTS_LA_WORD("nongentesimus")
};

static const struct dj_nts_la_word dj_internal_adverb_units[] =
{
    D_INTERNAL_NTS_LA_WORD(""),
    D_INTERNAL_NTS_LA_WORD("semel"),
    D_INTERNAL_NTS_LA_WORD("bis"),
    D_INTERNAL_NTS_LA_WORD("ter"),
    D_INTERNAL_NTS_LA_WORD("quater"),
    D_INTERNAL_NTS_LA_WORD("quinquies"),
    D_INTERNAL_NTS_LA_WORD("sexies"),
    D_INTERNAL_NTS_LA_WORD("septies"),
    D_INTERNAL_NTS_LA_WORD("octies"),
    D_INTERNAL_NTS_LA_WORD("novies")
};

static const struct dj_nts_la_word dj_internal_adverb_teens[] =
{
    D_INTERNAL_NTS_LA_WORD("decies"),
    D_INTERNAL_NTS_LA_WORD("undecies"),
    D_INTERNAL_NTS_LA_WORD("duodecies"),
    D_INTERNAL_NTS_LA_WORD("tredecies"),
    D_INTERNAL_NTS_LA_WORD("quattuordecies"),
    D_INTERNAL_NTS_LA_WORD("quindecies"),
    D_INTERNAL_NTS_LA_WORD("sedecies"),
    D_INTERNAL_NTS_LA_WORD("septendecies"),
    D_INTERNAL_NTS_LA_WORD("duodevicies"),
    D_INTERNAL_NTS_LA_WORD("undevicies")
};

static const struct dj_nts_la_word dj_internal_adverb_tens[] =
{
    D_INTERNAL_NTS_LA_WORD(""),
    D_INTERNAL_NTS_LA_WORD(""),
    D_INTERNAL_NTS_LA_WORD("vicies"),
    D_INTERNAL_NTS_LA_WORD("tricies"),
    D_INTERNAL_NTS_LA_WORD("quadragies"),
    D_INTERNAL_NTS_LA_WORD("quinquagies"),
    D_INTERNAL_NTS_LA_WORD("sexagies"),
    D_INTERNAL_NTS_LA_WORD("septuagies"),
    D_INTERNAL_NTS_LA_WORD("octogies"),
    D_INTERNAL_NTS_LA_WORD("nonagies")
};

static const struct dj_nts_la_word dj_internal_adverb_hundreds[] =
{
    D_INTERNAL_NTS_LA_WORD(""),
    D_INTERNAL_NTS_LA_WORD("centies"),
    D_INTERNAL_NTS_LA_WORD("ducenties"),
    D_INTERNAL_NTS_LA_WORD("trecenties"),
    D_INTERNAL_NTS_LA_WORD("quadringenties"),
    D_INTERNAL_NTS_LA_WORD("quingenties"),
    D_INTERNAL_NTS_LA_WORD("sescenties"),
    D_INTERNAL_NTS_LA_WORD("septingenties"),
    D_INTERNAL_NTS_LA_WORD("octingenties"),
    D_INTERNAL_NTS_LA_WORD("nongenties")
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
d_internal_whole_utf8(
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
        size_t end = d_internal_whole_utf8(_dst,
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
        size_t copy = (_n < avail) ? _n : avail;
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
    struct dj_nts_la_word _w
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
 * @brief Appends what comes between two groups: ", " with D_NTS_LA_FLAG_COMMAS,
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
d_internal_put_connector(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _flags
)
{
    if (_flags & D_NTS_LA_FLAG_COMMAS)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           ", ",
                           2u);
    }
    else
    {
        d_internal_put_space(_dst,
                             _dst_cap,
                             _total);
    }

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
 * @brief The cardinal of a unit, in a gender.
 *
 * @param[in] _value   the unit, 0 to 9.
 * @param[in] _gender  NTS_LA_GENDER_MASC or NTS_LA_GENDER_NEUTER.
 * @return the word: "unus" or "unum", "duo", "tres" or "tria", and so on.
 */
static
struct dj_nts_la_word
d_internal_unit_cardinal(
    unsigned _value,
    unsigned _gender
)
{
    return (_gender == NTS_LA_GENDER_NEUTER) ? dj_internal_units_neuter[_value]
                                             : dj_internal_units_masc[_value];
}

/**
 * @brief The cardinal of a number of hundreds, in a gender.
 *
 * @param[in] _value   the hundreds, 1 to 9.
 * @param[in] _gender  NTS_LA_GENDER_MASC or NTS_LA_GENDER_NEUTER.
 * @return the word: "ducenti" or "ducenta", and so on.
 */
static
struct dj_nts_la_word
d_internal_hundred_cardinal(
    unsigned _value,
    unsigned _gender
)
{
    return (_gender == NTS_LA_GENDER_NEUTER)
               ? dj_internal_hundreds_neuter[_value]
               : dj_internal_hundreds_masc[_value];
}

/**
 * @brief Appends a cardinal from 20 to 99, in a gender: "viginti", or
 *        "viginti unus", or with D_NTS_LA_FLAG_ET "viginti et unus".
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the number, 20 to 99.
 * @param[in]     _gender   NTS_LA_GENDER_MASC or NTS_LA_GENDER_NEUTER.
 * @param[in]     _flags    the call's flags.
 */
static
void
d_internal_format_tens_cardinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    unsigned _gender,
    unsigned _flags
)
{
    const unsigned tens = _value / 10u;
    const unsigned ones = _value % 10u;

    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_tens[tens]);

    if (ones == 0u)
    {
        return;
    }

    if (_flags & D_NTS_LA_FLAG_ET)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           " et ",
                           4u);
    }
    else
    {
        d_internal_put_space(_dst,
                             _dst_cap,
                             _total);
    }

    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        d_internal_unit_cardinal(ones,
                                                 _gender));

    return;
}

/**
 * @brief Appends the cardinal of a number under 1000, in a gender.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the number, 0 to 999.
 * @param[in]     _gender   NTS_LA_GENDER_MASC or NTS_LA_GENDER_NEUTER: neuter
 *                          when it counts milia.
 * @param[in]     _flags    the call's flags.
 *
 * Descending order throughout, "viginti unus"; with D_NTS_LA_FLAG_ET the tens
 * and units take " et ", and so do the hundreds and a unit.
 */
static
void
d_internal_format_cardinal_lt1000(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    unsigned _gender,
    unsigned _flags
)
{
    // 0 to 9, "nihil" for 0
    if (_value < 10u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            d_internal_unit_cardinal(_value,
                                                     _gender));

        return;
    }

    if (_value < 20u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_teens[_value - 10u]);

        return;
    }

    if (_value < 100u)
    {
        d_internal_format_tens_cardinal(_dst,
                                        _dst_cap,
                                        _total,
                                        _value,
                                        _gender,
                                        _flags);

        return;
    }

    unsigned hundreds = _value / 100u;
    unsigned rem      = _value % 100u;

    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        d_internal_hundred_cardinal(hundreds,
                                                    _gender));
    if (rem != 0u)
    {
        if ( (_flags & D_NTS_LA_FLAG_ET) &&
             (rem < 10u) )
        {
            d_internal_put_mem(_dst,
                               _dst_cap,
                               _total,
                               " et ",
                               4u);
        }
        else
        {
            d_internal_put_space(_dst,
                                 _dst_cap,
                                 _total);
        }

        d_internal_format_cardinal_lt1000(_dst,
                                          _dst_cap,
                                          _total,
                                          rem,
                                          _gender,
                                          _flags & ~(unsigned)D_NTS_LA_FLAG_ET);
    }

    return;
}

/**
 * @brief Appends the cardinal of any magnitude, in a gender.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the magnitude.
 * @param[in]     _gender   NTS_LA_GENDER_MASC or NTS_LA_GENDER_NEUTER.
 * @param[in]     _flags    the call's flags.
 *
 * Classical Latin has no word for a million: the thousands are counted as
 * "mille", or as a neuter count and "milia", and the count is written again
 * from here, so the words stack: 2,000,000 is "duo milia milia".
 */
static
void
d_internal_format_cardinal_recursive(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    uint64_t _value,
    unsigned _gender,
    unsigned _flags
)
{
    if (_value < 1000u)
    {
        d_internal_format_cardinal_lt1000(_dst,
                                          _dst_cap,
                                          _total,
                                          (unsigned)_value,
                                          _gender,
                                          _flags);

        return;
    }

    uint64_t high = _value / 1000u;
    unsigned low  = (unsigned)(_value % 1000u);

    if (high == 1u)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "mille",
                           5u);
    }
    else
    {
        d_internal_format_cardinal_recursive(_dst,
                                             _dst_cap,
                                             _total,
                                             high,
                                             NTS_LA_GENDER_NEUTER,
                                             _flags);
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           " milia",
                           6u);
    }

    if (low != 0u)
    {
        if ( (_flags & D_NTS_LA_FLAG_ET) &&
             (low < 10u) )
        {
            d_internal_put_mem(_dst,
                               _dst_cap,
                               _total,
                               " et ",
                               4u);
        }
        else
        {
            d_internal_put_connector(_dst,
                                     _dst_cap,
                                     _total,
                                     _flags);
        }

        d_internal_format_cardinal_lt1000(_dst,
                                          _dst_cap,
                                          _total,
                                          low,
                                          _gender,
                                          _flags & ~(unsigned)D_NTS_LA_FLAG_ET);
    }

    return;
}

/**
 * @brief Appends the numeral adverb of a number under 1000: "semel", "bis",
 *        "ter", "vicies"; nothing for 0.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the number, 0 to 999.
 */
static
void
d_internal_format_adverb_lt1000(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value
)
{
    if (_value == 0u)
    {
        return;
    }

    if (_value < 10u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_adverb_units[_value]);

        return;
    }

    if (_value < 20u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_adverb_teens[_value - 10u]);

        return;
    }

    if (_value < 100u)
    {
        unsigned tens = _value / 10u;
        unsigned ones = _value % 10u;

        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_adverb_tens[tens]);
        if (ones != 0u)
        {
            d_internal_put_space(_dst,
                                 _dst_cap,
                                 _total);
            d_internal_put_word(_dst,
                                _dst_cap,
                                _total,
                                dj_internal_adverb_units[ones]);
        }

        return;
    }

    unsigned hundreds = _value / 100u;
    unsigned rem      = _value % 100u;

    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_adverb_hundreds[hundreds]);
    if (rem != 0u)
    {
        d_internal_put_space(_dst,
                             _dst_cap,
                             _total);
        d_internal_format_adverb_lt1000(_dst,
                                        _dst_cap,
                                        _total,
                                        rem);
    }

    return;
}

/**
 * @brief Appends the numeral adverb of any magnitude; nothing for 0.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the magnitude.
 *
 * Above 999 the adverb of the thousands, then "millies": the times an ordinal's
 * thousand is taken.
 */
static
void
d_internal_format_adverb_recursive(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    uint64_t _value
)
{
    if (_value == 0u)
    {
        return;
    }

    if (_value < 1000u)
    {
        d_internal_format_adverb_lt1000(_dst,
                                        _dst_cap,
                                        _total,
                                        (unsigned)_value);

        return;
    }

    uint64_t high = _value / 1000u;
    unsigned low  = (unsigned)(_value % 1000u);

    if (high == 1u)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "millies",
                           7u);
    }
    else
    {
        d_internal_format_adverb_recursive(_dst,
                                           _dst_cap,
                                           _total,
                                           high);
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           " millies",
                           8u);
    }

    if (low != 0u)
    {
        d_internal_put_space(_dst,
                             _dst_cap,
                             _total);
        d_internal_format_adverb_lt1000(_dst,
                                        _dst_cap,
                                        _total,
                                        low);
    }

    return;
}

/**
 * @brief Appends the ordinal of a number under 1000, every part in the
 *        ordinal's form: "centesimus primus".
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the number, 0 to 999.
 */
static
void
d_internal_format_ordinal_lt1000(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value
)
{
    if (_value == 0u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_unit_ordinals[0]);

        return;
    }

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
        unsigned tens = _value / 10u;
        unsigned ones = _value % 10u;

        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_tens_ordinals[tens]);
        if (ones != 0u)
        {
            d_internal_put_space(_dst,
                                 _dst_cap,
                                 _total);
            d_internal_put_word(_dst,
                                _dst_cap,
                                _total,
                                dj_internal_unit_ordinals[ones]);
        }

        return;
    }

    unsigned hundreds = _value / 100u;
    unsigned rem      = _value % 100u;

    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_hundred_ordinals[hundreds]);
    if (rem != 0u)
    {
        d_internal_put_space(_dst,
                             _dst_cap,
                             _total);
        d_internal_format_ordinal_lt1000(_dst,
                                         _dst_cap,
                                         _total,
                                         rem);
    }

    return;
}

/**
 * @brief Appends the ordinal of any magnitude.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the magnitude.
 *
 * The thousands are an adverb and "millesimus", "bis millesimus", then the rest
 * under 1000 as an ordinal.
 */
static
void
d_internal_format_ordinal_recursive(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    uint64_t _value
)
{
    if (_value < 1000u)
    {
        d_internal_format_ordinal_lt1000(_dst,
                                         _dst_cap,
                                         _total,
                                         (unsigned)_value);

        return;
    }

    uint64_t thousands = _value / 1000u;
    unsigned rem       = (unsigned)(_value % 1000u);

    if (thousands == 1u)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "millesimus",
                           10u);
    }
    else
    {
        d_internal_format_adverb_recursive(_dst,
                                           _dst_cap,
                                           _total,
                                           thousands);
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           " millesimus",
                           11u);
    }

    if (rem != 0u)
    {
        d_internal_put_space(_dst,
                             _dst_cap,
                             _total);
        d_internal_format_ordinal_lt1000(_dst,
                                         _dst_cap,
                                         _total,
                                         rem);
    }

    return;
}

/**
 * @brief Writes the Latin cardinal of a value, with its flags resolved.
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
    uint64_t mag = d_internal_abs_i64(_value);

    if (_value < 0)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "minus ",
                           6u);
    }

    d_internal_format_cardinal_recursive(_dst,
                                         _dst_cap,
                                         &total,
                                         mag,
                                         NTS_LA_GENDER_MASC,
                                         _flags);
    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

/**
 * @brief Writes the Latin ordinal word of a value, with its flags resolved.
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
    size_t total = 0u;
    uint64_t mag = d_internal_abs_i64(_value);
    (void)_flags;

    if (_value < 0)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "minus ",
                           6u);
    }

    d_internal_format_ordinal_recursive(_dst,
                                        _dst_cap,
                                        &total,
                                        mag);
    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

// dj_internal_program
//   the program's flags, D_NTS_LA_FLAGS_PROGRAM's: the knob's until set.
static unsigned dj_internal_program = (unsigned)D_CFG_NTS_LA_FLAGS;

// D_INTERNAL_NTS_LA_FLAGS_OWN
//   constant: the module's own flags, the ones the program's flags keep.
#define D_INTERNAL_NTS_LA_FLAGS_OWN                                            \
    (unsigned)(D_NTS_LA_FLAG_COMMAS | D_NTS_LA_FLAG_ET)

/**
 * @brief A call's flags, or the program's in their place when the call passes
 *        D_NTS_LA_FLAGS_PROGRAM.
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
    return (_flags & D_NTS_LA_FLAGS_PROGRAM) ? dj_internal_program : _flags;
}

/*
d_nts_la_program_flags
  Reads dj_internal_program, the file's one copy of them; nothing locks it, as
the header warns.
*/
unsigned
d_nts_la_program_flags(void)
{
    return dj_internal_program;
}

/*
d_nts_la_set_program_flags
  Keeps only the module's own flags, D_INTERNAL_NTS_LA_FLAGS_OWN, so a flag of
another module, or D_NTS_LA_FLAGS_PROGRAM itself, never reaches
dj_internal_program.
*/
void
d_nts_la_set_program_flags(
    unsigned _flags
)
{
    dj_internal_program = _flags & D_INTERNAL_NTS_LA_FLAGS_OWN;

    return;
}

/*
d_nts_la_cardinal_i64
  Resolves D_NTS_LA_FLAGS_PROGRAM, then writes with d_internal_cardinal_i64_raw.
*/
size_t
d_nts_la_cardinal_i64(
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
d_nts_la_ordinal_i64
  Resolves D_NTS_LA_FLAGS_PROGRAM, then writes with d_internal_ordinal_i64_raw.
*/
size_t
d_nts_la_ordinal_i64(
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

// dj_internal_roman
//   constant: the standard numerals, M for 1000 down to I.
static const struct
{
    uint64_t    value;
    const char* numerals;
} dj_internal_roman[] =
{
    { UINT64_C(1000), "M" },
    { UINT64_C(900),  "CM" },
    { UINT64_C(500),  "D" },
    { UINT64_C(400),  "CD" },
    { UINT64_C(100),  "C" },
    { UINT64_C(90),   "XC" },
    { UINT64_C(50),   "L" },
    { UINT64_C(40),   "XL" },
    { UINT64_C(10),   "X" },
    { UINT64_C(9),    "IX" },
    { UINT64_C(5),    "V" },
    { UINT64_C(4),    "IV" },
    { UINT64_C(1),    "I" }
};

// dj_internal_apostrophus
//   constant: the apostrophus's signs, in thousands: U+2188 for 100, U+2187
// for 50, U+2182 for 10, U+2181 for 5 and U+2180 for 1, subtracting as the
// standard numerals do.
static const struct
{
    uint64_t    thousands;
    const char* signs;
} dj_internal_apostrophus[] =
{
    { UINT64_C(100), "\xE2\x86\x88" },
    { UINT64_C(90),  "\xE2\x86\x82\xE2\x86\x88" },
    { UINT64_C(50),  "\xE2\x86\x87" },
    { UINT64_C(40),  "\xE2\x86\x82\xE2\x86\x87" },
    { UINT64_C(10),  "\xE2\x86\x82" },
    { UINT64_C(9),   "\xE2\x86\x80\xE2\x86\x82" },
    { UINT64_C(5),   "\xE2\x86\x81" },
    { UINT64_C(4),   "\xE2\x86\x80\xE2\x86\x81" },
    { UINT64_C(1),   "\xE2\x86\x80" }
};

// dj_internal_large_program
//   the program's forms past 3999: the knobs' until set.
static struct dj_nts_la_large dj_internal_large_program =
{
    D_CFG_NTS_LA_LARGE,
    D_CFG_NTS_LA_LARGE_FALLBACK,
    (unsigned)D_CFG_NTS_LA_M_LIMIT
};

/**
 * @brief Whether a value is one of the forms past 3999.
 *
 * @param[in] _form  the value.
 * @return 1 if it is, else 0.
 */
static
int
d_internal_form_ok(
    int _form
)
{
    return ( (_form >= D_NTS_LA_LARGE_DIGITS) &&
             (_form <= D_NTS_LA_LARGE_REFUSE) );
}

/**
 * @brief Whether a value is a fallback: D_NTS_LA_LARGE_DIGITS or
 *        D_NTS_LA_LARGE_REFUSE.
 *
 * @param[in] _form  the value.
 * @return 1 if it is, else 0.
 */
static
int
d_internal_fallback_ok(
    int _form
)
{
    return ( (_form == D_NTS_LA_LARGE_DIGITS) ||
             (_form == D_NTS_LA_LARGE_REFUSE) );
}

/**
 * @brief Whether a limit on the repeating form's Ms is in range, 4 to 700.
 *
 * @param[in] _m_limit  the limit.
 * @return 1 if it is, else 0.
 */
static
int
d_internal_m_limit_ok(
    unsigned _m_limit
)
{
    return ( (_m_limit >= 4u) &&
             (_m_limit <= 700u) );
}

/**
 * @brief The forms past 3999 for one call: the record's, then the flags', then
 *        the program's, field by field.
 *
 * @param[in]  _flags  the call's flags, resolved.
 * @param[in]  _large  the call's record, or NULL.
 * @param[out] _out    the forms to write with.
 *
 * A field out of range counts as not given, so a bad record or flag falls back
 * to the program's choice rather than failing.
 */
static
void
d_internal_resolve(
    unsigned                      _flags,
    const struct dj_nts_la_large* _large,
    struct dj_nts_la_large*       _out
)
{
    const int form     = (int)((_flags >> 4) & 7u);
    const int fallback = (int)((_flags >> 8) & 7u);

    *_out = dj_internal_large_program;

    if (d_internal_form_ok(form))
    {
        _out->form = form;
    }

    if (d_internal_fallback_ok(fallback))
    {
        _out->fallback = fallback;
    }

    if (_large == NULL)
    {
        return;
    }

    if (d_internal_form_ok(_large->form))
    {
        _out->form = _large->form;
    }

    if (d_internal_fallback_ok(_large->fallback))
    {
        _out->fallback = _large->fallback;
    }

    if (d_internal_m_limit_ok(_large->m_limit))
    {
        _out->m_limit = _large->m_limit;
    }

    return;
}

/**
 * @brief Appends the standard numerals of a magnitude, each letter with a bar
 *        over it when asked.
 *
 * @param[out]    _dst       the buffer, or NULL to measure only.
 * @param[in]     _dst_cap   its size in bytes.
 * @param[in,out] _total     the text's length so far, advanced by every byte
 *                           appended, whether it fit or not.
 * @param[in]     _mag       the magnitude, 1 to 3999.
 * @param[in]     _overline  whether to put U+0305 after each letter.
 */
static
void
d_internal_put_roman(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    uint64_t _mag,
    int      _overline
)
{
    for (unsigned i = 0u;
         i < (unsigned)(sizeof(dj_internal_roman) /
                        sizeof(dj_internal_roman[0]));
         ++i)
    {
        while (_mag >= dj_internal_roman[i].value)
        {
            const char* c = dj_internal_roman[i].numerals;

            for (; *c != '\0'; ++c)
            {
                d_internal_put_char(_dst,
                                    _dst_cap,
                                    _total,
                                *c);

                if (_overline)
                {
                    d_internal_put_mem(_dst,
                                       _dst_cap,
                                       _total,
                                       "\xCC\x85",
                                       2u);
                }
            }

            _mag -= dj_internal_roman[i].value;
        }
    }

    return;
}

/**
 * @brief Appends the thousands of a value past 3999 in a numeral form: barred,
 *        the apostrophus's signs, or one M each.
 *
 * @param[out]    _dst        the buffer, or NULL to measure only.
 * @param[in]     _dst_cap    its size in bytes.
 * @param[in,out] _total      the text's length so far, advanced by every byte
 *                            appended, whether it fit or not.
 * @param[in]     _thousands  the thousands.
 * @param[in]     _form       D_NTS_LA_LARGE_VINCULUM,
 *                            D_NTS_LA_LARGE_APOSTROPHUS or
 *                            D_NTS_LA_LARGE_REPEAT.
 */
static
void
d_internal_put_thousands(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    uint64_t _thousands,
    int      _form
)
{
    if (_form == D_NTS_LA_LARGE_VINCULUM)
    {
        d_internal_put_roman(_dst,
                             _dst_cap,
                             _total,
                             _thousands,
                             1);

        return;
    }

    if (_form == D_NTS_LA_LARGE_APOSTROPHUS)
    {
        for (unsigned i = 0u;
             i < (unsigned)(sizeof(dj_internal_apostrophus) /
                            sizeof(dj_internal_apostrophus[0]));
             ++i)
        {
            while (_thousands >= dj_internal_apostrophus[i].thousands)
            {
                d_internal_put_mem(_dst,
                                   _dst_cap,
                                   _total,
                                   dj_internal_apostrophus[i].signs,
                                   strlen(dj_internal_apostrophus[i].signs));
                _thousands -= dj_internal_apostrophus[i].thousands;
            }
        }

        return;
    }

    for (; _thousands != 0u; --_thousands)
    {
        d_internal_put_char(_dst,
                            _dst_cap,
                            _total,
                            'M');
    }

    return;
}

/**
 * @brief Appends a magnitude's digits.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _mag      the magnitude.
 */
static
void
d_internal_put_digits(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    uint64_t _mag
)
{
    unsigned count = 0u;

    char digits[20] = { 0 };
    do
    {
        digits[count++] = (char)('0' + (int)(_mag % 10u));
        _mag /= 10u;
    } while (_mag != 0u);

    while (count != 0u)
    {
        d_internal_put_char(_dst,
                            _dst_cap,
                            _total,
                            digits[--count]);
    }

    return;
}

/*
d_nts_la_ordinal_abbrev_i64_with
  Up to 3999 the standard numerals and a period, whatever the form. Past it the
form chosen, unless the value is past that form's reach (3,999,999 barred,
399,999 in the apostrophus, the limit's Ms repeated), when the fallback is
written instead: the digits, or nothing at all.
*/
size_t
d_nts_la_ordinal_abbrev_i64_with(
    char*                         _dst,
    size_t                        _dst_cap,
    int64_t                       _value,
    unsigned                      _flags,
    const struct dj_nts_la_large* _large
)
{
    size_t         total     = 0u;
    const uint64_t mag       = d_internal_abs_i64(_value);
    const uint64_t thousands = mag / 1000u;
    int            form      = 0;  // 0: the standard numerals

    struct dj_nts_la_large how;  // filled before it is read
    d_internal_resolve(d_internal_flags(_flags),
                       _large,
                       &how);

    if (mag > UINT64_C(3999))
    {
        form = how.form;

        // past a numeral form's reach, the fallback
        if ( ( (form == D_NTS_LA_LARGE_VINCULUM) &&
               (thousands > UINT64_C(3999)) )  ||
             ( (form == D_NTS_LA_LARGE_APOSTROPHUS) &&
               (thousands > UINT64_C(399)) )   ||
             ( (form == D_NTS_LA_LARGE_REPEAT) &&
               (thousands > (uint64_t)how.m_limit) ) )
        {
            form = how.fallback;
        }
    }

    if (form == D_NTS_LA_LARGE_REFUSE)
    {
        d_internal_term(_dst,
                        _dst_cap,
                        0u);

        return 0u;
    }

    if (_value < 0)
    {
        d_internal_put_char(_dst,
                            _dst_cap,
                            &total,
                            '-');
    }

    // 0 has no numeral: digits, as past the numerals' reach
    if ( (mag == 0u) ||
         (form == D_NTS_LA_LARGE_DIGITS) )
    {
        d_internal_put_digits(_dst,
                              _dst_cap,
                              &total,
                              mag);
    }
    else if (form == 0)
    {
        d_internal_put_roman(_dst,
                             _dst_cap,
                             &total,
                             mag,
                             0);
    }
    else
    {
        d_internal_put_thousands(_dst,
                                 _dst_cap,
                                 &total,
                                 thousands,
                                 form);
        d_internal_put_roman(_dst,
                             _dst_cap,
                             &total,
                             mag % 1000u,
                             0);
    }

    d_internal_put_char(_dst,
                        _dst_cap,
                        &total,
                        '.');
    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

/*
d_nts_la_ordinal_abbrev_i64
  d_nts_la_ordinal_abbrev_i64_with without a record: the flags' forms, then the
program's.
*/
size_t
d_nts_la_ordinal_abbrev_i64(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
)
{
    return d_nts_la_ordinal_abbrev_i64_with(_dst,
                                            _dst_cap,
                                            _value,
                                            _flags,
                                            NULL);
}

/*
d_nts_la_program_large
  Copies dj_internal_large_program; nothing locks it, as the header warns.
*/
void
d_nts_la_program_large(
    struct dj_nts_la_large* _out
)
{
    if (_out != NULL)
    {
        *_out = dj_internal_large_program;
    }

    return;
}

/*
d_nts_la_set_program_large
  Builds the next forms in a copy and checks every field given before any is
kept, so a refused call changes nothing.
*/
int
d_nts_la_set_program_large(
    const struct dj_nts_la_large* _large
)
{
    struct dj_nts_la_large next = dj_internal_large_program;

    if (_large == NULL)
    {
        return 0;
    }

    if (_large->form != D_NTS_LA_LARGE_PROGRAM)
    {
        if (!d_internal_form_ok(_large->form))
        {
            return 0;
        }

        next.form = _large->form;
    }

    if (_large->fallback != D_NTS_LA_LARGE_PROGRAM)
    {
        if (!d_internal_fallback_ok(_large->fallback))
        {
            return 0;
        }

        next.fallback = _large->fallback;
    }

    if (_large->m_limit != 0u)
    {
        if (!d_internal_m_limit_ok(_large->m_limit))
        {
            return 0;
        }

        next.m_limit = _large->m_limit;
    }

    dj_internal_large_program = next;

    return 1;
}
