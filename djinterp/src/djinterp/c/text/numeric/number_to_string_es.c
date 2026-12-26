/*******************************************************************************
* djinterp [text]                                          number_to_string_es.c
*
* Spanish number words: the word tables, and the writers behind
* number_to_string_es.h.
*   Long scale with thousands between, as Spanish counts: mil, millón, mil
* millones, billón. Millions are counted once, up to 999,999 of them: "mil
* cincuenta millones". "uno" is cut to "un" before a big word, and a one-word
* count joins an ordinal's big word.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/numeric/number_to_string_es.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_es.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <string.h>   // memcpy
// djinterp
#include "../../../../../inc/djinterp/config/c/text/numeric/cfg_number_to_string.h"  // D_CFG_NTS_ES_FLAGS
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t


// dj_nts_es_word
//   struct: a word of the tables below, and its length in bytes.
struct dj_nts_es_word
{
    const char*   s;
    unsigned char len;
};

// D_INTERNAL_NTS_ES_WORD
//   macro: a table's entry: the literal and its length.
#define D_INTERNAL_NTS_ES_WORD(lit) { lit, (unsigned char)(sizeof(lit) - 1u) }

static const struct dj_nts_es_word dj_internal_cardinal_0_29[] =
{
    D_INTERNAL_NTS_ES_WORD("cero"),
    D_INTERNAL_NTS_ES_WORD("uno"),
    D_INTERNAL_NTS_ES_WORD("dos"),
    D_INTERNAL_NTS_ES_WORD("tres"),
    D_INTERNAL_NTS_ES_WORD("cuatro"),
    D_INTERNAL_NTS_ES_WORD("cinco"),
    D_INTERNAL_NTS_ES_WORD("seis"),
    D_INTERNAL_NTS_ES_WORD("siete"),
    D_INTERNAL_NTS_ES_WORD("ocho"),
    D_INTERNAL_NTS_ES_WORD("nueve"),
    D_INTERNAL_NTS_ES_WORD("diez"),
    D_INTERNAL_NTS_ES_WORD("once"),
    D_INTERNAL_NTS_ES_WORD("doce"),
    D_INTERNAL_NTS_ES_WORD("trece"),
    D_INTERNAL_NTS_ES_WORD("catorce"),
    D_INTERNAL_NTS_ES_WORD("quince"),
    D_INTERNAL_NTS_ES_WORD("dieciséis"),
    D_INTERNAL_NTS_ES_WORD("diecisiete"),
    D_INTERNAL_NTS_ES_WORD("dieciocho"),
    D_INTERNAL_NTS_ES_WORD("diecinueve"),
    D_INTERNAL_NTS_ES_WORD("veinte"),
    D_INTERNAL_NTS_ES_WORD("veintiuno"),
    D_INTERNAL_NTS_ES_WORD("veintidós"),
    D_INTERNAL_NTS_ES_WORD("veintitrés"),
    D_INTERNAL_NTS_ES_WORD("veinticuatro"),
    D_INTERNAL_NTS_ES_WORD("veinticinco"),
    D_INTERNAL_NTS_ES_WORD("veintiséis"),
    D_INTERNAL_NTS_ES_WORD("veintisiete"),
    D_INTERNAL_NTS_ES_WORD("veintiocho"),
    D_INTERNAL_NTS_ES_WORD("veintinueve")
};

static const struct dj_nts_es_word dj_internal_cardinal_0_29_apocopated[] =
{
    D_INTERNAL_NTS_ES_WORD("cero"),
    D_INTERNAL_NTS_ES_WORD("un"),
    D_INTERNAL_NTS_ES_WORD("dos"),
    D_INTERNAL_NTS_ES_WORD("tres"),
    D_INTERNAL_NTS_ES_WORD("cuatro"),
    D_INTERNAL_NTS_ES_WORD("cinco"),
    D_INTERNAL_NTS_ES_WORD("seis"),
    D_INTERNAL_NTS_ES_WORD("siete"),
    D_INTERNAL_NTS_ES_WORD("ocho"),
    D_INTERNAL_NTS_ES_WORD("nueve"),
    D_INTERNAL_NTS_ES_WORD("diez"),
    D_INTERNAL_NTS_ES_WORD("once"),
    D_INTERNAL_NTS_ES_WORD("doce"),
    D_INTERNAL_NTS_ES_WORD("trece"),
    D_INTERNAL_NTS_ES_WORD("catorce"),
    D_INTERNAL_NTS_ES_WORD("quince"),
    D_INTERNAL_NTS_ES_WORD("dieciséis"),
    D_INTERNAL_NTS_ES_WORD("diecisiete"),
    D_INTERNAL_NTS_ES_WORD("dieciocho"),
    D_INTERNAL_NTS_ES_WORD("diecinueve"),
    D_INTERNAL_NTS_ES_WORD("veinte"),
    D_INTERNAL_NTS_ES_WORD("veintiún"),
    D_INTERNAL_NTS_ES_WORD("veintidós"),
    D_INTERNAL_NTS_ES_WORD("veintitrés"),
    D_INTERNAL_NTS_ES_WORD("veinticuatro"),
    D_INTERNAL_NTS_ES_WORD("veinticinco"),
    D_INTERNAL_NTS_ES_WORD("veintiséis"),
    D_INTERNAL_NTS_ES_WORD("veintisiete"),
    D_INTERNAL_NTS_ES_WORD("veintiocho"),
    D_INTERNAL_NTS_ES_WORD("veintinueve")
};

static const struct dj_nts_es_word dj_internal_tens[] =
{
    D_INTERNAL_NTS_ES_WORD(""),
    D_INTERNAL_NTS_ES_WORD(""),
    D_INTERNAL_NTS_ES_WORD("veinte"),
    D_INTERNAL_NTS_ES_WORD("treinta"),
    D_INTERNAL_NTS_ES_WORD("cuarenta"),
    D_INTERNAL_NTS_ES_WORD("cincuenta"),
    D_INTERNAL_NTS_ES_WORD("sesenta"),
    D_INTERNAL_NTS_ES_WORD("setenta"),
    D_INTERNAL_NTS_ES_WORD("ochenta"),
    D_INTERNAL_NTS_ES_WORD("noventa")
};

static const struct dj_nts_es_word dj_internal_hundreds[] =
{
    D_INTERNAL_NTS_ES_WORD(""),
    D_INTERNAL_NTS_ES_WORD("ciento"),
    D_INTERNAL_NTS_ES_WORD("doscientos"),
    D_INTERNAL_NTS_ES_WORD("trescientos"),
    D_INTERNAL_NTS_ES_WORD("cuatrocientos"),
    D_INTERNAL_NTS_ES_WORD("quinientos"),
    D_INTERNAL_NTS_ES_WORD("seiscientos"),
    D_INTERNAL_NTS_ES_WORD("setecientos"),
    D_INTERNAL_NTS_ES_WORD("ochocientos"),
    D_INTERNAL_NTS_ES_WORD("novecientos")
};

static const struct dj_nts_es_word dj_internal_ord_0_29[] =
{
    D_INTERNAL_NTS_ES_WORD("cero"),
    D_INTERNAL_NTS_ES_WORD("primero"),
    D_INTERNAL_NTS_ES_WORD("segundo"),
    D_INTERNAL_NTS_ES_WORD("tercero"),
    D_INTERNAL_NTS_ES_WORD("cuarto"),
    D_INTERNAL_NTS_ES_WORD("quinto"),
    D_INTERNAL_NTS_ES_WORD("sexto"),
    D_INTERNAL_NTS_ES_WORD("séptimo"),
    D_INTERNAL_NTS_ES_WORD("octavo"),
    D_INTERNAL_NTS_ES_WORD("noveno"),
    D_INTERNAL_NTS_ES_WORD("décimo"),
    D_INTERNAL_NTS_ES_WORD("undécimo"),
    D_INTERNAL_NTS_ES_WORD("duodécimo"),
    D_INTERNAL_NTS_ES_WORD("decimotercero"),
    D_INTERNAL_NTS_ES_WORD("decimocuarto"),
    D_INTERNAL_NTS_ES_WORD("decimoquinto"),
    D_INTERNAL_NTS_ES_WORD("decimosexto"),
    D_INTERNAL_NTS_ES_WORD("decimoséptimo"),
    D_INTERNAL_NTS_ES_WORD("decimoctavo"),
    D_INTERNAL_NTS_ES_WORD("decimonoveno"),
    D_INTERNAL_NTS_ES_WORD("vigésimo"),
    D_INTERNAL_NTS_ES_WORD("vigésimo primero"),
    D_INTERNAL_NTS_ES_WORD("vigésimo segundo"),
    D_INTERNAL_NTS_ES_WORD("vigésimo tercero"),
    D_INTERNAL_NTS_ES_WORD("vigésimo cuarto"),
    D_INTERNAL_NTS_ES_WORD("vigésimo quinto"),
    D_INTERNAL_NTS_ES_WORD("vigésimo sexto"),
    D_INTERNAL_NTS_ES_WORD("vigésimo séptimo"),
    D_INTERNAL_NTS_ES_WORD("vigésimo octavo"),
    D_INTERNAL_NTS_ES_WORD("vigésimo noveno")
};

static const struct dj_nts_es_word dj_internal_tens_ordinals[] =
{
    D_INTERNAL_NTS_ES_WORD(""),
    D_INTERNAL_NTS_ES_WORD(""),
    D_INTERNAL_NTS_ES_WORD("vigésimo"),
    D_INTERNAL_NTS_ES_WORD("trigésimo"),
    D_INTERNAL_NTS_ES_WORD("cuadragésimo"),
    D_INTERNAL_NTS_ES_WORD("quincuagésimo"),
    D_INTERNAL_NTS_ES_WORD("sexagésimo"),
    D_INTERNAL_NTS_ES_WORD("septuagésimo"),
    D_INTERNAL_NTS_ES_WORD("octogésimo"),
    D_INTERNAL_NTS_ES_WORD("nonagésimo")
};

static const struct dj_nts_es_word dj_internal_hundreds_ordinals[] =
{
    D_INTERNAL_NTS_ES_WORD(""),
    D_INTERNAL_NTS_ES_WORD("centésimo"),
    D_INTERNAL_NTS_ES_WORD("ducentésimo"),
    D_INTERNAL_NTS_ES_WORD("tricentésimo"),
    D_INTERNAL_NTS_ES_WORD("cuadringentésimo"),
    D_INTERNAL_NTS_ES_WORD("quingentésimo"),
    D_INTERNAL_NTS_ES_WORD("sexcentésimo"),
    D_INTERNAL_NTS_ES_WORD("septingentésimo"),
    D_INTERNAL_NTS_ES_WORD("octingentésimo"),
    D_INTERNAL_NTS_ES_WORD("noningentésimo")
};

static const struct dj_nts_es_word dj_internal_magnitude_card_singular[] =
{
    D_INTERNAL_NTS_ES_WORD(""),
    D_INTERNAL_NTS_ES_WORD("mil"),
    D_INTERNAL_NTS_ES_WORD("millón"),
    D_INTERNAL_NTS_ES_WORD("mil millones"),
    D_INTERNAL_NTS_ES_WORD("billón"),
    D_INTERNAL_NTS_ES_WORD("mil billones"),
    D_INTERNAL_NTS_ES_WORD("trillón")
};

static const struct dj_nts_es_word dj_internal_magnitude_card_plural[] =
{
    D_INTERNAL_NTS_ES_WORD(""),
    D_INTERNAL_NTS_ES_WORD("mil"),
    D_INTERNAL_NTS_ES_WORD("millones"),
    D_INTERNAL_NTS_ES_WORD("mil millones"),
    D_INTERNAL_NTS_ES_WORD("billones"),
    D_INTERNAL_NTS_ES_WORD("mil billones"),
    D_INTERNAL_NTS_ES_WORD("trillones")
};

static const struct dj_nts_es_word dj_internal_magnitude_ordinals[] =
{
    D_INTERNAL_NTS_ES_WORD(""),
    D_INTERNAL_NTS_ES_WORD("milésimo"),
    D_INTERNAL_NTS_ES_WORD("millonésimo"),
    D_INTERNAL_NTS_ES_WORD("milmillonésimo"),
    D_INTERNAL_NTS_ES_WORD("billonésimo"),
    D_INTERNAL_NTS_ES_WORD("milbillonésimo"),
    D_INTERNAL_NTS_ES_WORD("trillonésimo")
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
    struct dj_nts_es_word _w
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
 * @brief Whether a group's cardinal is one word, as "dos" and "veintiún" are
 *        and "treinta y uno" is not.
 *
 * @param[in] _value  the group, 0 to 999.
 * @return 1 if it is one word, 0 if not, or if it is 0.
 *
 * One word up to 29, then the round tens, then the round hundreds: such a count
 * joins the big word of an ordinal, "dosmilésimo".
 */
static
int
d_internal_triplet_is_univerbal(
    unsigned _value
)
{
    if (_value == 0u)
    {
        return 0;
    }

    if (_value <= 29u)
    {
        return 1;
    }

    if (_value < 100u)
    {
        return (_value % 10u) == 0u;
    }

    return (_value % 100u) == 0u;
}

/**
 * @brief Appends the cardinal of a number under 100.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the number, 0 to 99.
 * @param[in]     _apocope  whether "uno" is cut to "un", as before a noun or a
 *                          big word.
 *
 * Up to 29 a number is one word of the table; past it, the tens, " y " and the
 * unit.
 */
static
void
d_internal_parse_sub100_cardinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    int      _apocope
)
{
    if (_value <= 29u)
    {
        d_internal_put_word(
            _dst,
            _dst_cap,
            _total,
            _apocope ? dj_internal_cardinal_0_29_apocopated[_value]
                     : dj_internal_cardinal_0_29[_value]);

        return;
    }

    unsigned tens = _value / 10u;
    unsigned ones = _value % 10u;

    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_tens[tens]);
    if (ones == 0u)
    {
        return;
    }

    d_internal_put_mem(_dst,
                       _dst_cap,
                       _total,
                       " y ",
                       3u);
    if ( (_apocope) &&
         (ones == 1u) )
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_cardinal_0_29_apocopated[1]);
    }
    else
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_cardinal_0_29[ones]);
    }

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
 * @param[in]     _apocope  whether "uno" is cut to "un".
 *
 * 100 alone is "cien"; with more after it, "ciento".
 */
static
void
d_internal_parse_triplet_cardinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    int      _apocope
)
{
    if (_value == 0u)
    {
        return;
    }

    if (_value == 100u)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "cien",
                           4u);

        return;
    }

    unsigned hundreds = _value / 100u;
    unsigned rem      = _value % 100u;

    if (hundreds != 0u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_hundreds[hundreds]);
        if (rem != 0u)
        {
            d_internal_put_space(_dst,
                                 _dst_cap,
                                 _total);
        }
    }

    if (rem != 0u)
    {
        d_internal_parse_sub100_cardinal(_dst,
                                         _dst_cap,
                                         _total,
                                         rem,
                                         _apocope);
    }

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
 */
static
void
d_internal_parse_sub100_ordinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value
)
{
    if (_value <= 29u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_ord_0_29[_value]);

        return;
    }

    unsigned tens = _value / 10u;
    unsigned ones = _value % 10u;

    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_tens_ordinals[tens]);
    if (ones == 0u)
    {
        return;
    }

    d_internal_put_space(_dst,
                         _dst_cap,
                         _total);
    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_ord_0_29[ones]);

    return;
}

/**
 * @brief Appends the ordinal of a group of three digits; nothing for 0.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the group, 0 to 999.
 */
static
void
d_internal_parse_triplet_ordinal(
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

    if (_value < 100u)
    {
        d_internal_parse_sub100_ordinal(_dst,
                                        _dst_cap,
                                        _total,
                                        _value);

        return;
    }

    unsigned hundreds = _value / 100u;
    unsigned rem      = _value % 100u;

    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_hundreds_ordinals[hundreds]);
    if (rem == 0u)
    {
        return;
    }

    d_internal_put_space(_dst,
                         _dst_cap,
                         _total);
    d_internal_parse_sub100_ordinal(_dst,
                                    _dst_cap,
                                    _total,
                                    rem);

    return;
}

/**
 * @brief Appends what comes between two groups of a cardinal: a space.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 */
static
void
d_internal_put_group_separator(
    char*   _dst,
    size_t  _dst_cap,
    size_t* _total
)
{
    d_internal_put_space(_dst,
                         _dst_cap,
                         _total);

    return;
}

/**
 * @brief Splits a magnitude into its groups of three digits, up to seven.
 *
 * @param[in]  _value   the magnitude.
 * @param[out] _groups  the groups of three digits, the units' first.
 * @return how many groups it has, 1 for any magnitude under 1000.
 */
static
unsigned
d_internal_split_groups(
    uint64_t _value,
    unsigned _groups[7]
)
{
    unsigned count = 0u;

    do
    {
        _groups[count++] = (unsigned)(_value % UINT64_C(1000));
        _value /= UINT64_C(1000);
    } while ( (_value != 0u) &&
              (count < 7u) );

    return count;
}

/**
 * @brief Appends a group of a cardinal with its big word.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _group    the group, 1 to 999.
 * @param[in]     _index    the group's place: 0 for the units, 1 for the
 *                          thousands, 2 for the millions, and so on.
 * @param[in]     _shares   whether the other group counted by the same big word
 *                          is there: the millions for their thousands, or the
 *                          other way round.
 *
 * Spanish counts in long scale with thousands between: mil, millón, mil
 * millones, billón. The big word is said once for a count of both, after the
 * lower: "mil cincuenta millones", "mil un millones". The singular big words
 * take "un" except the thousands; "uno" is cut to "un" before every big word.
 */
static
void
d_internal_put_cardinal_group(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _group,
    unsigned _index,
    bool     _shares
)
{
    if (_index > 6u)
    {
        return;
    }

    if (_index == 0u)
    {
        d_internal_parse_triplet_cardinal(_dst,
                                          _dst_cap,
                                          _total,
                                          _group,
                                          0);

        return;
    }

    // the thousands of a count that goes on are "mil", their big word to come
    const bool     thousands = ((_index % 2u) != 0u);
    const unsigned word      = ( (thousands) &&
                                 (_shares) ) ? 1u : _index;

    if (_group == 1u)
    {
        // millón, billón and trillón take "un"; the thousands do not
        if (!thousands)
        {
            d_internal_put_mem(_dst,
                               _dst_cap,
                               _total,
                               "un ",
                               3u);
        }

        // "un millón", but "mil un millones"
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            ( (_shares) &&
                              (!thousands) )
                                ? dj_internal_magnitude_card_plural[word]
                                : dj_internal_magnitude_card_singular[word]);

        return;
    }

    d_internal_parse_triplet_cardinal(_dst,
                                      _dst_cap,
                                      _total,
                                      _group,
                                      1);
    d_internal_put_space(_dst,
                         _dst_cap,
                         _total);
    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_magnitude_card_plural[word]);

    return;
}

/**
 * @brief Writes the Spanish cardinal of a value, with its flags resolved.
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
    int    first = 1;

    (void)_flags;

    if (_value < 0)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "menos ",
                           6u);
    }

    uint64_t mag = d_internal_abs_i64(_value);
    if (mag == 0u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            &total,
                            dj_internal_cardinal_0_29[0]);
        d_internal_term(_dst,
                        _dst_cap,
                        total);

        return total;
    }

    unsigned groups[7];  // filled before it is read
    unsigned count = d_internal_split_groups(mag,
                                             groups);
    for (unsigned i = count; i-- > 0u;)
    {
        unsigned group = groups[i];

        if (group == 0u)
        {
            continue;
        }

        if (!first)
        {
            d_internal_put_group_separator(_dst,
                                           _dst_cap,
                                           &total);
        }

        first = 0;

        // 2 with 3 count millions, and 4 with 5 billones; the others alone
        const unsigned other = ((i % 2u) != 0u) ? (i - 1u) : (i + 1u);

        d_internal_put_cardinal_group(_dst,
                                      _dst_cap,
                                      &total,
                                      group,
                                      i,
                                      ( (i > 1u)         &&
                                        (other < count)  &&
                                        (groups[other] != 0u) ));
    }

    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

/**
 * @brief Appends a group of an ordinal with its big word in the ordinal's form;
 *        the units' group as an ordinal in full.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _group    the group, 1 to 999.
 * @param[in]     _index    the group's place: 0 for the units, 1 for the
 *                          thousands, 2 for the millions, and so on.
 *
 * A count of one word joins the big word, "dosmilésimo"; a longer one stands
 * apart, "treinta y dos milésimo".
 */
static
void
d_internal_put_ordinal_group(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _group,
    unsigned _index
)
{
    if (_index == 0u)
    {
        d_internal_parse_triplet_ordinal(_dst,
                                         _dst_cap,
                                         _total,
                                         _group);

        return;
    }

    if (_group != 1u)
    {
        d_internal_parse_triplet_cardinal(_dst,
                                          _dst_cap,
                                          _total,
                                          _group,
                                          1);

        // a one-word count joins the ordinal: "dosmilésimo"
        if (!d_internal_triplet_is_univerbal(_group))
        {
            d_internal_put_space(_dst,
                                 _dst_cap,
                                 _total);
        }
    }

    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_magnitude_ordinals[_index]);

    return;
}

/**
 * @brief Writes the Spanish ordinal word of a value, with its flags resolved.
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
    int    first = 1;

    (void)_flags;

    if (_value < 0)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "menos ",
                           6u);
    }

    uint64_t mag = d_internal_abs_i64(_value);
    if (mag == 0u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            &total,
                            dj_internal_ord_0_29[0]);
        d_internal_term(_dst,
                        _dst_cap,
                        total);

        return total;
    }

    unsigned groups[7];  // filled before it is read
    unsigned count = d_internal_split_groups(mag,
                                             groups);
    for (unsigned i = count; i-- > 0u;)
    {
        unsigned group = groups[i];

        if (group == 0u)
        {
            continue;
        }

        if (!first)
        {
            d_internal_put_space(_dst,
                                 _dst_cap,
                                 &total);
        }

        first = 0;

        d_internal_put_ordinal_group(_dst,
                                     _dst_cap,
                                     &total,
                                     group,
                                     i);
    }

    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

/**
 * @brief Writes the abbreviated Spanish ordinal of a value, with its flags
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
    size_t   n     = 0u;
    size_t   total = 0u;
    uint64_t mag   = d_internal_abs_i64(_value);

    if (_value < 0)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "menos ",
                           6u);
    }

    char digits[32] = { 0 };
    do
    {
        digits[n++] = (char)('0' + (unsigned)(mag % 10u));
        mag /= 10u;
    } while (mag != 0u);

    while (n != 0u)
    {
        size_t idx = n - 1u;
        d_internal_put_char(_dst,
                            _dst_cap,
                            &total,
                            digits[idx]);
        n = idx;

        if ( (_flags & D_NTS_ES_FLAG_GROUP_DOTS)  &&
             (n != 0u)                            &&
             ((n % 3u) == 0u) )
        {
            d_internal_put_char(_dst,
                                _dst_cap,
                                &total,
                                '.');
        }
    }

    d_internal_put_mem(_dst,
                       _dst_cap,
                       &total,
                       ".º",
                       sizeof(".º") - 1u);
    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

// dj_internal_program
//   the program's flags, D_NTS_ES_FLAGS_PROGRAM's: the knob's until set.
static unsigned dj_internal_program = (unsigned)D_CFG_NTS_ES_FLAGS;

// D_INTERNAL_NTS_ES_FLAGS_OWN
//   constant: the module's own flags, the ones the program's flags keep.
#define D_INTERNAL_NTS_ES_FLAGS_OWN (unsigned)D_NTS_ES_FLAG_GROUP_DOTS

/**
 * @brief A call's flags, or the program's in their place when the call passes
 *        D_NTS_ES_FLAGS_PROGRAM.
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
    return (_flags & D_NTS_ES_FLAGS_PROGRAM) ? dj_internal_program : _flags;
}

/*
d_nts_es_program_flags
  Reads dj_internal_program, the file's one copy of them; nothing locks it, as
the header warns.
*/
unsigned
d_nts_es_program_flags(void)
{
    return dj_internal_program;
}

/*
d_nts_es_set_program_flags
  Keeps only the module's own flags, D_INTERNAL_NTS_ES_FLAGS_OWN, so a flag of
another module, or D_NTS_ES_FLAGS_PROGRAM itself, never reaches
dj_internal_program.
*/
void
d_nts_es_set_program_flags(
    unsigned _flags
)
{
    dj_internal_program = _flags & D_INTERNAL_NTS_ES_FLAGS_OWN;

    return;
}

/*
d_nts_es_cardinal_i64
  Resolves D_NTS_ES_FLAGS_PROGRAM, then writes with d_internal_cardinal_i64_raw.
*/
size_t
d_nts_es_cardinal_i64(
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
d_nts_es_ordinal_i64
  Resolves D_NTS_ES_FLAGS_PROGRAM, then writes with d_internal_ordinal_i64_raw.
*/
size_t
d_nts_es_ordinal_i64(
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
d_nts_es_ordinal_abbrev_i64
  Resolves D_NTS_ES_FLAGS_PROGRAM, then writes with
d_internal_ordinal_abbrev_i64_raw.
*/
size_t
d_nts_es_ordinal_abbrev_i64(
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
