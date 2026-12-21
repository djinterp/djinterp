/*******************************************************************************
* djinterp [text]                                          number_to_string_pt.c
*
* Portuguese number words: the word tables, and the writers behind
* number_to_string_pt.h.
*   Brazilian usage: short scale, milhão, bilhão, trilhão, and " e " between the
* parts as the grammar places it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/numeric/number_to_string_pt.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_pt.h"  // corresponding header
// std
#include <string.h>  // memcpy
// djinterp
#include "../../../../../inc/djinterp/config/c/text/numeric/cfg_number_to_string.h"  // D_CFG_NTS_PT_FLAGS
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t


// dj_nts_pt_word
//   struct: a word of the tables below, and its length in bytes.
struct dj_nts_pt_word
{
    const char*    s;
    unsigned short len;
};

// D_INTERNAL_NTS_PT_WORD
//   macro: a table's entry: the literal and its length.
#define D_INTERNAL_NTS_PT_WORD(lit) { lit, (unsigned short)(sizeof(lit) - 1u) }

static const struct dj_nts_pt_word dj_internal_card_0_19[] =
{
    D_INTERNAL_NTS_PT_WORD("zero"),
    D_INTERNAL_NTS_PT_WORD("um"),
    D_INTERNAL_NTS_PT_WORD("dois"),
    D_INTERNAL_NTS_PT_WORD("três"),
    D_INTERNAL_NTS_PT_WORD("quatro"),
    D_INTERNAL_NTS_PT_WORD("cinco"),
    D_INTERNAL_NTS_PT_WORD("seis"),
    D_INTERNAL_NTS_PT_WORD("sete"),
    D_INTERNAL_NTS_PT_WORD("oito"),
    D_INTERNAL_NTS_PT_WORD("nove"),
    D_INTERNAL_NTS_PT_WORD("dez"),
    D_INTERNAL_NTS_PT_WORD("onze"),
    D_INTERNAL_NTS_PT_WORD("doze"),
    D_INTERNAL_NTS_PT_WORD("treze"),
    D_INTERNAL_NTS_PT_WORD("catorze"),
    D_INTERNAL_NTS_PT_WORD("quinze"),
    D_INTERNAL_NTS_PT_WORD("dezesseis"),
    D_INTERNAL_NTS_PT_WORD("dezessete"),
    D_INTERNAL_NTS_PT_WORD("dezoito"),
    D_INTERNAL_NTS_PT_WORD("dezenove")
};

static const struct dj_nts_pt_word dj_internal_tens[] =
{
    D_INTERNAL_NTS_PT_WORD(""),
    D_INTERNAL_NTS_PT_WORD(""),
    D_INTERNAL_NTS_PT_WORD("vinte"),
    D_INTERNAL_NTS_PT_WORD("trinta"),
    D_INTERNAL_NTS_PT_WORD("quarenta"),
    D_INTERNAL_NTS_PT_WORD("cinquenta"),
    D_INTERNAL_NTS_PT_WORD("sessenta"),
    D_INTERNAL_NTS_PT_WORD("setenta"),
    D_INTERNAL_NTS_PT_WORD("oitenta"),
    D_INTERNAL_NTS_PT_WORD("noventa")
};

static const struct dj_nts_pt_word dj_internal_hundreds[] =
{
    D_INTERNAL_NTS_PT_WORD(""),
    D_INTERNAL_NTS_PT_WORD("cento"),
    D_INTERNAL_NTS_PT_WORD("duzentos"),
    D_INTERNAL_NTS_PT_WORD("trezentos"),
    D_INTERNAL_NTS_PT_WORD("quatrocentos"),
    D_INTERNAL_NTS_PT_WORD("quinhentos"),
    D_INTERNAL_NTS_PT_WORD("seiscentos"),
    D_INTERNAL_NTS_PT_WORD("setecentos"),
    D_INTERNAL_NTS_PT_WORD("oitocentos"),
    D_INTERNAL_NTS_PT_WORD("novecentos")
};

static const struct dj_nts_pt_word dj_internal_ord_0_19[] =
{
    D_INTERNAL_NTS_PT_WORD("zero"),
    D_INTERNAL_NTS_PT_WORD("primeiro"),
    D_INTERNAL_NTS_PT_WORD("segundo"),
    D_INTERNAL_NTS_PT_WORD("terceiro"),
    D_INTERNAL_NTS_PT_WORD("quarto"),
    D_INTERNAL_NTS_PT_WORD("quinto"),
    D_INTERNAL_NTS_PT_WORD("sexto"),
    D_INTERNAL_NTS_PT_WORD("sétimo"),
    D_INTERNAL_NTS_PT_WORD("oitavo"),
    D_INTERNAL_NTS_PT_WORD("nono"),
    D_INTERNAL_NTS_PT_WORD("décimo"),
    D_INTERNAL_NTS_PT_WORD("décimo primeiro"),
    D_INTERNAL_NTS_PT_WORD("décimo segundo"),
    D_INTERNAL_NTS_PT_WORD("décimo terceiro"),
    D_INTERNAL_NTS_PT_WORD("décimo quarto"),
    D_INTERNAL_NTS_PT_WORD("décimo quinto"),
    D_INTERNAL_NTS_PT_WORD("décimo sexto"),
    D_INTERNAL_NTS_PT_WORD("décimo sétimo"),
    D_INTERNAL_NTS_PT_WORD("décimo oitavo"),
    D_INTERNAL_NTS_PT_WORD("décimo nono")
};

static const struct dj_nts_pt_word dj_internal_tens_ord[] =
{
    D_INTERNAL_NTS_PT_WORD(""),
    D_INTERNAL_NTS_PT_WORD(""),
    D_INTERNAL_NTS_PT_WORD("vigésimo"),
    D_INTERNAL_NTS_PT_WORD("trigésimo"),
    D_INTERNAL_NTS_PT_WORD("quadragésimo"),
    D_INTERNAL_NTS_PT_WORD("quinquagésimo"),
    D_INTERNAL_NTS_PT_WORD("sexagésimo"),
    D_INTERNAL_NTS_PT_WORD("septuagésimo"),
    D_INTERNAL_NTS_PT_WORD("octogésimo"),
    D_INTERNAL_NTS_PT_WORD("nonagésimo")
};

static const struct dj_nts_pt_word dj_internal_hundreds_ord[] =
{
    D_INTERNAL_NTS_PT_WORD(""),
    D_INTERNAL_NTS_PT_WORD("centésimo"),
    D_INTERNAL_NTS_PT_WORD("ducentésimo"),
    D_INTERNAL_NTS_PT_WORD("trecentésimo"),
    D_INTERNAL_NTS_PT_WORD("quadringentésimo"),
    D_INTERNAL_NTS_PT_WORD("quingentésimo"),
    D_INTERNAL_NTS_PT_WORD("sexcentésimo"),
    D_INTERNAL_NTS_PT_WORD("septingentésimo"),
    D_INTERNAL_NTS_PT_WORD("octingentésimo"),
    D_INTERNAL_NTS_PT_WORD("nongentésimo")
};

static const struct dj_nts_pt_word dj_internal_mag_singular[] =
{
    D_INTERNAL_NTS_PT_WORD(""),
    D_INTERNAL_NTS_PT_WORD("mil"),
    D_INTERNAL_NTS_PT_WORD("milhão"),
    D_INTERNAL_NTS_PT_WORD("bilhão"),
    D_INTERNAL_NTS_PT_WORD("trilhão"),
    D_INTERNAL_NTS_PT_WORD("quadrilhão"),
    D_INTERNAL_NTS_PT_WORD("quintilhão")
};

static const struct dj_nts_pt_word dj_internal_mag_plural[] =
{
    D_INTERNAL_NTS_PT_WORD(""),
    D_INTERNAL_NTS_PT_WORD("mil"),
    D_INTERNAL_NTS_PT_WORD("milhões"),
    D_INTERNAL_NTS_PT_WORD("bilhões"),
    D_INTERNAL_NTS_PT_WORD("trilhões"),
    D_INTERNAL_NTS_PT_WORD("quadrilhões"),
    D_INTERNAL_NTS_PT_WORD("quintilhões")
};

static const struct dj_nts_pt_word dj_internal_mag_ord[] =
{
    D_INTERNAL_NTS_PT_WORD(""),
    D_INTERNAL_NTS_PT_WORD("milésimo"),
    D_INTERNAL_NTS_PT_WORD("milionésimo"),
    D_INTERNAL_NTS_PT_WORD("bilionésimo"),
    D_INTERNAL_NTS_PT_WORD("trilionésimo"),
    D_INTERNAL_NTS_PT_WORD("quadrilionésimo"),
    D_INTERNAL_NTS_PT_WORD("quintilionésimo")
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
    struct dj_nts_pt_word _w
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
 * @brief Appends the cardinal of a number under 100.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the number, 0 to 99.
 *
 * Past 19, the tens, " e " and the unit: "vinte e um".
 */
static
void
d_internal_write_sub100_cardinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value
)
{
    if (_value < 20u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_card_0_19[_value]);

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
                       " e ",
                       3u);
    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_card_0_19[ones]);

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
 *
 * 100 alone is "cem"; with more after it, "cento", and " e " before the rest.
 */
static
void
d_internal_write_triplet_cardinal(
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

    if (_value == 100u)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "cem",
                           3u);

        return;
    }

    if (_value < 100u)
    {
        d_internal_write_sub100_cardinal(_dst,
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
                        dj_internal_hundreds[hundreds]);
    if (rem != 0u)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           " e ",
                           3u);
        d_internal_write_sub100_cardinal(_dst,
                                         _dst_cap,
                                         _total,
                                         rem);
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
d_internal_write_sub100_ordinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value
)
{
    if (_value < 20u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_ord_0_19[_value]);

        return;
    }

    unsigned tens = _value / 10u;
    unsigned ones = _value % 10u;

    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_tens_ord[tens]);
    if (ones != 0u)
    {
        d_internal_put_space(_dst,
                             _dst_cap,
                             _total);
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_ord_0_19[ones]);
    }

    return;
}

/**
 * @brief Appends the ordinal of a group of three digits, each part in the
 *        ordinal's form; nothing for 0.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the group, 0 to 999.
 */
static
void
d_internal_write_triplet_ordinal(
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
        d_internal_write_sub100_ordinal(_dst,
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
                        dj_internal_hundreds_ord[hundreds]);
    if (rem != 0u)
    {
        d_internal_put_space(_dst,
                             _dst_cap,
                             _total);
        d_internal_write_sub100_ordinal(_dst,
                                        _dst_cap,
                                        _total,
                                        rem);
    }

    return;
}

/**
 * @brief Whether any group below a place is not 0.
 *
 * @param[out] _groups  the groups, the units' first.
 * @param[in]  _idx     the place.
 * @return 1 if one is, else 0.
 */
static
int
d_internal_has_lower_nonzero(
    const unsigned _groups[7],
    unsigned       _idx
)
{
    for (unsigned i = 0u; i < _idx; ++i)
    {
        if (_groups[i] != 0u)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether " e " comes before a group rather than a space.
 *
 * @param[out] _groups  the groups, the units' first.
 * @param[in]  _idx     the group's place.
 * @return 1 for " e ", 0 for a space.
 *
 * The last group that is not 0 takes " e " when it is under 100 or a round
 * hundred: "mil e um", "mil e duzentos", but "mil duzentos e um".
 */
static
int
d_internal_use_e_connector(
    const unsigned _groups[7],
    unsigned       _idx
)
{
    unsigned value = _groups[_idx];

    if (value == 0u)
    {
        return 0;
    }

    if (_idx == 0u)
    {
        return ( (value < 100u) ||
                 ((value % 100u) == 0u) );
    }

    if (!d_internal_has_lower_nonzero(_groups,
                                      _idx))
    {
        return ( (value < 100u) ||
                 ((value % 100u) == 0u) );
    }

    return 0;
}

/**
 * @brief Appends a group of a cardinal with its big word.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the group, 1 to 999.
 * @param[in]     _idx      the group's place: 0 for the units, 1 for the
 *                          thousands, and so on.
 *
 * One thousand is "mil", without "um"; the big words above take the plural from
 * two: "um milhão", "dois milhões".
 */
static
void
d_internal_write_group_cardinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    unsigned _idx
)
{
    if (_idx == 0u)
    {
        d_internal_write_triplet_cardinal(_dst,
                                          _dst_cap,
                                          _total,
                                          _value);

        return;
    }

    if (_idx == 1u)
    {
        if (_value == 1u)
        {
            d_internal_put_mem(_dst,
                               _dst_cap,
                               _total,
                               "mil",
                               3u);
        }
        else
        {
            d_internal_write_triplet_cardinal(_dst,
                                              _dst_cap,
                                              _total,
                                              _value);
            d_internal_put_mem(_dst,
                               _dst_cap,
                               _total,
                               " mil",
                               4u);
        }

        return;
    }

    if (_value == 1u)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "um ",
                           3u);
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_mag_singular[_idx]);
    }
    else
    {
        d_internal_write_triplet_cardinal(_dst,
                                          _dst_cap,
                                          _total,
                                          _value);
        d_internal_put_space(_dst,
                             _dst_cap,
                             _total);
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_mag_plural[_idx]);
    }

    return;
}

/**
 * @brief Appends a group of an ordinal above the last one that is not 0: its
 *        count and its big word both in the ordinal's form.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the group, 1 to 999.
 * @param[in]     _idx      the group's place.
 */
static
void
d_internal_write_group_ordinal_mixed(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    unsigned _idx
)
{
    if (_idx == 0u)
    {
        d_internal_write_triplet_ordinal(_dst,
                                         _dst_cap,
                                         _total,
                                         _value);

        return;
    }

    if (_value == 1u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_mag_ord[_idx]);

        return;
    }

    d_internal_write_triplet_ordinal(_dst,
                                     _dst_cap,
                                     _total,
                                     _value);
    d_internal_put_space(_dst,
                         _dst_cap,
                         _total);
    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_mag_ord[_idx]);

    return;
}

/**
 * @brief Appends the last group of an ordinal that is not 0: its count cardinal
 *        and its big word in the ordinal's form, or in the units the group's
 *        own ordinal.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the group, 1 to 999.
 * @param[in]     _idx      the group's place.
 */
static
void
d_internal_write_group_ordinal_exact(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    unsigned _idx
)
{
    if (_idx == 0u)
    {
        d_internal_write_triplet_ordinal(_dst,
                                         _dst_cap,
                                         _total,
                                         _value);

        return;
    }

    if (_value == 1u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_mag_ord[_idx]);

        return;
    }

    d_internal_write_triplet_cardinal(_dst,
                                      _dst_cap,
                                      _total,
                                      _value);
    d_internal_put_space(_dst,
                         _dst_cap,
                         _total);
    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_mag_ord[_idx]);

    return;
}

/**
 * @brief Writes a magnitude's digits, with '.' between the groups of thousands
 *        when asked.
 *
 * @param[out] _dst         the buffer, or NULL to measure only.
 * @param[in]  _dst_cap     its size in bytes.
 * @param[in]  _value       the magnitude.
 * @param[in]  _group_dots  whether to put the dots.
 * @return the digits' length, dots included, its '\0' not counted.
 */
static
size_t
d_internal_write_grouped_uint(
    char*    _dst,
    size_t   _dst_cap,
    uint64_t _value,
    int      _group_dots
)
{
    size_t   n               = 0u;
    size_t   total           = 0u;
    unsigned digits_in_group = 0u;

    if (_value == 0u)
    {
        if ( (_dst != NULL) &&
             (_dst_cap != 0u) )
        {
            _dst[0] = '0';
        }

        d_internal_term(_dst,
                        _dst_cap,
                        1u);

        return 1u;
    }

    char rev[32] = { 0 };
    while (_value != 0u)
    {
        if ( (_group_dots) &&
             (digits_in_group == 3u) )
        {
            rev[n++] = '.';
            digits_in_group = 0u;
        }

        rev[n++] = (char)('0' + (_value % UINT64_C(10)));
        _value /= UINT64_C(10);
        ++digits_in_group;
    }

    while (n != 0u)
    {
        d_internal_put_char(_dst,
                            _dst_cap,
                            &total,
                            rev[--n]);
    }

    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

/**
 * @brief Writes the Portuguese cardinal of a value, with its flags resolved.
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
    unsigned groups[7] = { 0u, 0u, 0u, 0u, 0u, 0u, 0u };
    size_t   total     = 0u;
    int      first     = 1;

    (void)_flags;

    if (_value < 0)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "menos ",
                           6u);
    }

    unsigned count = d_internal_split_groups(d_internal_abs_i64(_value),
                                             groups);

    if ( (count == 1u) &&
         (groups[0] == 0u) )
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            &total,
                            dj_internal_card_0_19[0]);
        d_internal_term(_dst,
                        _dst_cap,
                        total);

        return total;
    }

    for (unsigned idx = count; idx-- != 0u;)
    {
        if (groups[idx] == 0u)
        {
            continue;
        }

        if (!first)
        {
            if (d_internal_use_e_connector(groups,
                                           idx))
            {
                d_internal_put_mem(_dst,
                                   _dst_cap,
                                   &total,
                                   " e ",
                                   3u);
            }
            else
            {
                d_internal_put_space(_dst,
                                     _dst_cap,
                                     &total);
            }
        }

        d_internal_write_group_cardinal(_dst,
                                        _dst_cap,
                                        &total,
                                        groups[idx],
                                        idx);
        first = 0;
    }

    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

/**
 * @brief Writes the Portuguese ordinal word of a value, with its flags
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
d_internal_ordinal_i64_raw(
    char*    _dst,
    size_t   _dst_cap,
    int64_t  _value,
    unsigned _flags
)
{
    unsigned groups[7] = { 0u, 0u, 0u, 0u, 0u, 0u, 0u };
    unsigned nonzero   = 0u;
    unsigned top_idx   = 0u;
    size_t   total     = 0u;
    int      first     = 1;

    (void)_flags;

    if (_value < 0)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "menos ",
                           6u);
    }

    unsigned count = d_internal_split_groups(d_internal_abs_i64(_value),
                                             groups);

    if ( (count == 1u) &&
         (groups[0] == 0u) )
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            &total,
                            dj_internal_ord_0_19[0]);
        d_internal_term(_dst,
                        _dst_cap,
                        total);

        return total;
    }

    for (unsigned idx = count; idx-- != 0u;)
    {
        if (groups[idx] != 0u)
        {
            ++nonzero;
            if (idx > top_idx)
            {
                top_idx = idx;
            }
        }
    }

    if (nonzero == 1u)
    {
        d_internal_write_group_ordinal_exact(_dst,
                                             _dst_cap,
                                             &total,
                                             groups[top_idx],
                                             top_idx);
        d_internal_term(_dst,
                        _dst_cap,
                        total);

        return total;
    }

    for (unsigned idx = top_idx + 1u; idx-- != 0u;)
    {
        if (groups[idx] == 0u)
        {
            continue;
        }

        if (!first)
        {
            d_internal_put_space(_dst,
                                 _dst_cap,
                                 &total);
        }

        d_internal_write_group_ordinal_mixed(_dst,
                                             _dst_cap,
                                             &total,
                                             groups[idx],
                                             idx);
        first = 0;
    }

    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

/**
 * @brief Writes the abbreviated Portuguese ordinal of a value, with its flags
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
    size_t total = 0u;

    if (_value < 0)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "menos ",
                           6u);
    }

    total += d_internal_write_grouped_uint(
                 (_dst != NULL) ? (_dst + total) : NULL,
                 (_dst_cap > total) ? (_dst_cap - total) : 0u,
                 d_internal_abs_i64(_value),
                 (_flags & D_NTS_PT_FLAG_GROUP_DOTS) != 0u);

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
//   the program's flags, D_NTS_PT_FLAGS_PROGRAM's: the knob's until set.
static unsigned dj_internal_program = (unsigned)D_CFG_NTS_PT_FLAGS;

// D_INTERNAL_NTS_PT_FLAGS_OWN
//   constant: the module's own flags, the ones the program's flags keep.
#define D_INTERNAL_NTS_PT_FLAGS_OWN (unsigned)D_NTS_PT_FLAG_GROUP_DOTS

/**
 * @brief A call's flags, or the program's in their place when the call passes
 *        D_NTS_PT_FLAGS_PROGRAM.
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
    return (_flags & D_NTS_PT_FLAGS_PROGRAM) ? dj_internal_program : _flags;
}

/*
d_nts_pt_program_flags
  Reads dj_internal_program, the file's one copy of them; nothing locks it, as
the header warns.
*/
unsigned
d_nts_pt_program_flags(void)
{
    return dj_internal_program;
}

/*
d_nts_pt_set_program_flags
  Keeps only the module's own flags, D_INTERNAL_NTS_PT_FLAGS_OWN, so a flag of
another module, or D_NTS_PT_FLAGS_PROGRAM itself, never reaches
dj_internal_program.
*/
void
d_nts_pt_set_program_flags(
    unsigned _flags
)
{
    dj_internal_program = _flags & D_INTERNAL_NTS_PT_FLAGS_OWN;

    return;
}

/*
d_nts_pt_cardinal_i64
  Resolves D_NTS_PT_FLAGS_PROGRAM, then writes with d_internal_cardinal_i64_raw.
*/
size_t
d_nts_pt_cardinal_i64(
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
d_nts_pt_ordinal_i64
  Resolves D_NTS_PT_FLAGS_PROGRAM, then writes with d_internal_ordinal_i64_raw.
*/
size_t
d_nts_pt_ordinal_i64(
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
d_nts_pt_ordinal_abbrev_i64
  Resolves D_NTS_PT_FLAGS_PROGRAM, then writes with
d_internal_ordinal_abbrev_i64_raw.
*/
size_t
d_nts_pt_ordinal_abbrev_i64(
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
