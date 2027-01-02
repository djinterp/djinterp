/*******************************************************************************
* djinterp [text]                                          number_to_string_it.c
*
* Italian number words: the word tables, and the writers behind
* number_to_string_it.h.
*   Under a million a number is one word, its parts joined with the vowel
* elisions Italian makes; an ordinal under a million is built from its cardinal
* and "-esimo".
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/numeric/number_to_string_it.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_it.h"  // corresponding header
// std
#include <string.h>  // memcpy, memcmp
// djinterp
#include "../../../../../inc/djinterp/config/c/text/numeric/cfg_number_to_string.h"  // D_CFG_NTS_IT_FLAGS
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t


// dj_nts_it_word
//   struct: a word of the tables below, and its length in bytes.
struct dj_nts_it_word
{
    const char*    s;
    unsigned short len;
};

// D_INTERNAL_NTS_IT_WORD
//   macro: a table's entry: the literal and its length.
#define D_INTERNAL_NTS_IT_WORD(lit) { lit, (unsigned short)(sizeof(lit) - 1u) }

static const struct dj_nts_it_word dj_internal_units_0_19[] =
{
    D_INTERNAL_NTS_IT_WORD("zero"),
    D_INTERNAL_NTS_IT_WORD("uno"),
    D_INTERNAL_NTS_IT_WORD("due"),
    D_INTERNAL_NTS_IT_WORD("tre"),
    D_INTERNAL_NTS_IT_WORD("quattro"),
    D_INTERNAL_NTS_IT_WORD("cinque"),
    D_INTERNAL_NTS_IT_WORD("sei"),
    D_INTERNAL_NTS_IT_WORD("sette"),
    D_INTERNAL_NTS_IT_WORD("otto"),
    D_INTERNAL_NTS_IT_WORD("nove"),
    D_INTERNAL_NTS_IT_WORD("dieci"),
    D_INTERNAL_NTS_IT_WORD("undici"),
    D_INTERNAL_NTS_IT_WORD("dodici"),
    D_INTERNAL_NTS_IT_WORD("tredici"),
    D_INTERNAL_NTS_IT_WORD("quattordici"),
    D_INTERNAL_NTS_IT_WORD("quindici"),
    D_INTERNAL_NTS_IT_WORD("sedici"),
    D_INTERNAL_NTS_IT_WORD("diciassette"),
    D_INTERNAL_NTS_IT_WORD("diciotto"),
    D_INTERNAL_NTS_IT_WORD("diciannove")
};

static const struct dj_nts_it_word dj_internal_tens[] =
{
    D_INTERNAL_NTS_IT_WORD(""),
    D_INTERNAL_NTS_IT_WORD(""),
    D_INTERNAL_NTS_IT_WORD("venti"),
    D_INTERNAL_NTS_IT_WORD("trenta"),
    D_INTERNAL_NTS_IT_WORD("quaranta"),
    D_INTERNAL_NTS_IT_WORD("cinquanta"),
    D_INTERNAL_NTS_IT_WORD("sessanta"),
    D_INTERNAL_NTS_IT_WORD("settanta"),
    D_INTERNAL_NTS_IT_WORD("ottanta"),
    D_INTERNAL_NTS_IT_WORD("novanta")
};

static const struct dj_nts_it_word dj_internal_ord_0_10[] =
{
    D_INTERNAL_NTS_IT_WORD("zero"),
    D_INTERNAL_NTS_IT_WORD("primo"),
    D_INTERNAL_NTS_IT_WORD("secondo"),
    D_INTERNAL_NTS_IT_WORD("terzo"),
    D_INTERNAL_NTS_IT_WORD("quarto"),
    D_INTERNAL_NTS_IT_WORD("quinto"),
    D_INTERNAL_NTS_IT_WORD("sesto"),
    D_INTERNAL_NTS_IT_WORD("settimo"),
    D_INTERNAL_NTS_IT_WORD("ottavo"),
    D_INTERNAL_NTS_IT_WORD("nono"),
    D_INTERNAL_NTS_IT_WORD("decimo")
};

static const struct dj_nts_it_word dj_internal_big_singular[] =
{
    D_INTERNAL_NTS_IT_WORD(""),
    D_INTERNAL_NTS_IT_WORD(""),
    D_INTERNAL_NTS_IT_WORD("milione"),
    D_INTERNAL_NTS_IT_WORD("miliardo"),
    D_INTERNAL_NTS_IT_WORD("bilione"),
    D_INTERNAL_NTS_IT_WORD("biliardo"),
    D_INTERNAL_NTS_IT_WORD("trilione")
};

static const struct dj_nts_it_word dj_internal_big_plural[] =
{
    D_INTERNAL_NTS_IT_WORD(""),
    D_INTERNAL_NTS_IT_WORD(""),
    D_INTERNAL_NTS_IT_WORD("milioni"),
    D_INTERNAL_NTS_IT_WORD("miliardi"),
    D_INTERNAL_NTS_IT_WORD("bilioni"),
    D_INTERNAL_NTS_IT_WORD("biliardi"),
    D_INTERNAL_NTS_IT_WORD("trilioni")
};

static const struct dj_nts_it_word dj_internal_big_ordinals[] =
{
    D_INTERNAL_NTS_IT_WORD(""),
    D_INTERNAL_NTS_IT_WORD("millesimo"),
    D_INTERNAL_NTS_IT_WORD("milionesimo"),
    D_INTERNAL_NTS_IT_WORD("miliardesimo"),
    D_INTERNAL_NTS_IT_WORD("bilionesimo"),
    D_INTERNAL_NTS_IT_WORD("biliardesimo"),
    D_INTERNAL_NTS_IT_WORD("trilionesimo")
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
    size_t start = _len;
    size_t need  = 1u;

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
    const unsigned lead = (unsigned char)_s[start];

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
    struct dj_nts_it_word _w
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
 * @brief Appends a unit, 3 as "tré", the form it takes at the end of a
 *        compound.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the unit, 0 to 19.
 */
static
void
d_internal_append_units_with_tre_accent(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value
)
{
    if (_value == 3u)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "tré",
                           sizeof("tré") - 1u);
    }
    else
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_units_0_19[_value]);
    }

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
 * @param[in]     _tre      nonzero when a final 3 ends a compound word, and is
 *                          "tré".
 *
 * The tens lose their last vowel before "uno" and "otto": "ventuno",
 * "ventotto"; 3 at the end of a word is "tré", "ventitré", but not before
 * "mila", "ventitremila".
 */
static
void
d_internal_write_sub100_cardinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    int      _tre
)
{
    if (_value < 20u)
    {
        if (_tre)
        {
            d_internal_append_units_with_tre_accent(_dst,
                                                    _dst_cap,
                                                    _total,
                                                    _value);
        }
        else
        {
            d_internal_put_word(_dst,
                                _dst_cap,
                                _total,
                                dj_internal_units_0_19[_value]);
        }

        return;
    }

    unsigned              tens = _value / 10u;
    unsigned              ones = _value % 10u;
    struct dj_nts_it_word t    = dj_internal_tens[tens];

    if ( (ones == 1u) ||
         (ones == 8u) )
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           t.s,
                           t.len - 1u);
    }
    else
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            t);
    }

    if ( (ones != 0u) &&
         (_tre) )
    {
        d_internal_append_units_with_tre_accent(_dst,
                                                _dst_cap,
                                                _total,
                                                ones);
    }
    else if (ones != 0u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_units_0_19[ones]);
    }

    return;
}

/**
 * @brief Appends the cardinal of a group of three digits, as one word; nothing
 *        for 0.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the group, 0 to 999.
 * @param[in]     _joined   nonzero when the group follows other text in the
 *                          same word, as after "mille".
 * @param[in]     _at_end   nonzero when the group ends the word, so that a
 *                          final 3 in a compound is "tré": "centotré",
 *                          "milletré".
 */
static
void
d_internal_write_triplet_cardinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    int      _joined,
    int      _at_end
)
{
    if (_value == 0u)
    {
        return;
    }

    if (_value < 100u)
    {
        // a 3 alone is "tre"; at the end of a compound, "tré"
        int tre = ( (_at_end) &&
                    ( (_joined) ||
                      (_value >= 20u) ) );

        d_internal_write_sub100_cardinal(_dst,
                                         _dst_cap,
                                         _total,
                                         _value,
                                         tre);

        return;
    }

    unsigned hundreds = _value / 100u;
    unsigned rem      = _value % 100u;

    if (hundreds == 1u)
    {
        if ( (rem >= 80u) &&
             (rem < 90u) )
        {
            d_internal_put_mem(_dst,
                               _dst_cap,
                               _total,
                               "cent",
                               4u);
        }
        else
        {
            d_internal_put_mem(_dst,
                               _dst_cap,
                               _total,
                               "cento",
                               5u);
        }
    }
    else
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_units_0_19[hundreds]);
        if ( (rem >= 80u) &&
             (rem < 90u) )
        {
            d_internal_put_mem(_dst,
                               _dst_cap,
                               _total,
                               "cent",
                               4u);
        }
        else
        {
            d_internal_put_mem(_dst,
                               _dst_cap,
                               _total,
                               "cento",
                               5u);
        }
    }

    if (rem != 0u)
    {
        d_internal_write_sub100_cardinal(_dst,
                                         _dst_cap,
                                         _total,
                                         rem,
                                         _at_end);
    }

    return;
}

/**
 * @brief Appends the cardinal of a number under a million, as one word; nothing
 *        for 0.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _value    the number, 0 to 999,999.
 * @param[in]     _at_end   nonzero when the number ends the word, so that a
 *                          final 3 in a compound is "tré"; zero before a
 *                          suffix such as "millesimo".
 *
 * One thousand is "mille", more are "mila" after their count: "duemila".
 */
static
void
d_internal_write_under_million_cardinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _value,
    int      _at_end
)
{
    if (_value == 0u)
    {
        return;
    }

    if (_value < 1000u)
    {
        d_internal_write_triplet_cardinal(_dst,
                                          _dst_cap,
                                          _total,
                                          _value,
                                          0,
                                          _at_end);

        return;
    }

    unsigned thousands = _value / 1000u;
    unsigned rem       = _value % 1000u;

    if (thousands == 1u)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "mille",
                           5u);
    }
    else
    {
        d_internal_write_triplet_cardinal(_dst,
                                          _dst_cap,
                                          _total,
                                          thousands,
                                          0,
                                          0);
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "mila",
                           4u);
    }

    if (rem != 0u)
    {
        d_internal_write_triplet_cardinal(_dst,
                                          _dst_cap,
                                          _total,
                                          rem,
                                          1,
                                          _at_end);
    }

    return;
}

/**
 * @brief Writes the cardinal of a number under a million into a buffer of its
 *        own.
 *
 * @param[out] _buf     the buffer.
 * @param[in]  _cap     its size in bytes.
 * @param[in]  _value   the number, 0 to 999,999.
 * @param[in]  _at_end  nonzero when the number ends the word; zero before a
 *                      suffix such as "millesimo".
 * @return the cardinal's length, its '\0' not counted.
 */
static
size_t
d_internal_build_under_million_cardinal(
    char*    _buf,
    size_t   _cap,
    unsigned _value,
    int      _at_end
)
{
    size_t total = 0u;

    d_internal_write_under_million_cardinal(_buf,
                                            _cap,
                                            &total,
                                            _value,
                                            _at_end);
    d_internal_term(_buf,
                    _cap,
                    total);

    return total;
}

/**
 * @brief How much of a cardinal stays before "-esimo": all but its last vowel,
 *        or all but the "é" of a final "tré".
 *
 * @param[in] _s  the cardinal.
 * @param[in] _n  its length in bytes.
 * @return the length to keep.
 */
static
size_t
d_internal_trim_final_vowel_bytes(
    const char* _s,
    size_t      _n
)
{
    if ( (_n >= 2u)                             &&
         ((unsigned char)_s[_n - 2u] == 0xC3u)  &&
         ((unsigned char)_s[_n - 1u] == 0xA9u) )
    {
        return _n - 2u;
    }

    if (_n != 0u)
    {
        char c = _s[_n - 1u];
        if ( (c == 'a')  ||
             (c == 'e')  ||
             (c == 'i')  ||
             (c == 'o')  ||
             (c == 'u') )
        {
            return _n - 1u;
        }
    }

    return _n;
}

/**
 * @brief Writes the ordinal of a cardinal that ends in a unit, ten or hundred:
 *        the cardinal less its last vowel, then "esimo".
 *
 * @param[out] _dst           the buffer, or NULL to measure only.
 * @param[in]  _dst_cap       its size in bytes.
 * @param[in]  _cardinal      the cardinal.
 * @param[in]  _cardinal_len  its length in bytes.
 * @return the ordinal's length, its '\0' not counted.
 *
 * "tré" keeps its "e" when it ends a compound, "ventitreesimo".
 */
static
size_t
d_internal_make_simple_ordinal_from_cardinal(
    char*       _dst,
    size_t      _dst_cap,
    const char* _cardinal,
    size_t      _cardinal_len
)
{
    size_t total = 0u;

    if (_cardinal_len == 0u)
    {
        d_internal_term(_dst,
                        _dst_cap,
                        total);

        return total;
    }

    if ( (_cardinal_len >= 2u)                                    &&
         ((unsigned char)_cardinal[_cardinal_len - 2u] == 0xC3u)  &&
         ((unsigned char)_cardinal[_cardinal_len - 1u] == 0xA9u) )
    {
        const size_t base_len = _cardinal_len - 2u;
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           _cardinal,
                           base_len);
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "eesimo",
                           6u);
        d_internal_term(_dst,
                        _dst_cap,
                        total);

        return total;
    }

    if ( (_cardinal_len >= 3u) &&
         (memcmp(_cardinal + (_cardinal_len - 3u),
                 "sei",
                 3u) == 0) )
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           _cardinal,
                           _cardinal_len);
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "esimo",
                           5u);
        d_internal_term(_dst,
                        _dst_cap,
                        total);

        return total;
    }

    const size_t base_len = d_internal_trim_final_vowel_bytes(_cardinal,
                                                              _cardinal_len);
    d_internal_put_mem(_dst,
                       _dst_cap,
                       &total,
                       _cardinal,
                       base_len);
    d_internal_put_mem(_dst,
                       _dst_cap,
                       &total,
                       "esimo",
                       5u);
    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

/**
 * @brief Writes the ordinal of a number under a million into a buffer of its
 *        own.
 *
 * @param[out] _buf    the buffer.
 * @param[in]  _cap    its size in bytes.
 * @param[in]  _value  the number, 0 to 999,999.
 * @return the ordinal's length, its '\0' not counted.
 *
 * Up to 10 the ordinal is its own word, "primo" to "decimo"; a round thousand
 * is its count and "millesimo"; anything else is built from its cardinal.
 */
static
size_t
d_internal_build_under_million_ordinal(
    char*    _buf,
    size_t   _cap,
    unsigned _value
)
{
    if (_value <= 10u)
    {
        size_t total = 0u;
        d_internal_put_word(_buf,
                            _cap,
                            &total,
                            dj_internal_ord_0_10[_value]);
        d_internal_term(_buf,
                        _cap,
                        total);

        return total;
    }

    char   cardinal[512];  // filled before it is read
    size_t n = 0u;
    if ((_value % 1000u) == 0u)
    {
        unsigned q = _value / 1000u;
        size_t total = 0u;

        if (q == 1u)
        {
            d_internal_put_word(_buf,
                                _cap,
                                &total,
                                dj_internal_big_ordinals[1]);
        }
        else
        {
            n = d_internal_build_under_million_cardinal(cardinal,
                                                        sizeof(cardinal),
                                                        q,
                                                        0);
            d_internal_put_mem(_buf,
                               _cap,
                               &total,
                               cardinal,
                               n);
            d_internal_put_word(_buf,
                                _cap,
                                &total,
                                dj_internal_big_ordinals[1]);
        }

        d_internal_term(_buf,
                        _cap,
                        total);

        return total;
    }

    n = d_internal_build_under_million_cardinal(cardinal,
                                                sizeof(cardinal),
                                                _value,
                                                1);

    return d_internal_make_simple_ordinal_from_cardinal(_buf,
                                                        _cap,
                                                        cardinal,
                                                        n);
}

/**
 * @brief Appends a group of a cardinal from the millions up, with its big word:
 *        "un milione", "due milioni".
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _group    the group, 1 to 999.
 * @param[in]     _index    the group's place: 0 for the units, 1 for the
 *                          thousands, 2 for the millions, and so on.
 */
static
void
d_internal_put_big_group(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _group,
    unsigned _index
)
{
    if (_group == 1u)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "un ",
                           3u);
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_big_singular[_index]);

        return;
    }

    d_internal_write_triplet_cardinal(_dst,
                                      _dst_cap,
                                      _total,
                                      _group,
                                      0,
                                      1);
    d_internal_put_space(_dst,
                         _dst_cap,
                         _total);
    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_big_plural[_index]);

    return;
}

/**
 * @brief Appends the thousands of an Italian cardinal: "mille" for one, else
 *        the group's cardinal joined to "mila": "duemila".
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _group    the thousands, 1 to 999.
 */
static
void
d_internal_put_thousands(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _group
)
{
    if (_group == 1u)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "mille",
                           5u);

        return;
    }

    d_internal_write_triplet_cardinal(_dst,
                                      _dst_cap,
                                      _total,
                                      _group,
                                      0,
                                      0);
    d_internal_put_mem(_dst,
                       _dst_cap,
                       _total,
                       "mila",
                       4u);

    return;
}

/**
 * @brief Appends the cardinal of a magnitude.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _mag      the magnitude.
 *
 * The millions and up are separate words, each group with its big word; the
 * thousands and units join into one word, "milleduecentotrentaquattro".
 */
static
void
d_internal_write_positive_cardinal(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    uint64_t _mag
)
{
    int first = 1;

    if (_mag == 0u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_units_0_19[0]);

        return;
    }

    unsigned groups[7];  // filled before it is read
    unsigned count = d_internal_split_groups(_mag,
                                             groups);

    for (unsigned i = count; i-- > 2u;)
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
                                 _total);
        }

        first = 0;
        d_internal_put_big_group(_dst,
                                 _dst_cap,
                                 _total,
                                 group,
                                 i);
    }

    if ( (count > 1u) &&
         (groups[1] != 0u) )
    {
        if (!first)
        {
            d_internal_put_space(_dst,
                                 _dst_cap,
                                 _total);
        }

        first = 0;
        d_internal_put_thousands(_dst,
                                 _dst_cap,
                                 _total,
                                 groups[1]);
    }

    if ( (groups[0] != 0u) ||
         (first) )
    {
        if ( (!first)           &&
             (groups[0] != 0u)  &&
             (groups[1] == 0u) )
        {
            d_internal_put_space(_dst,
                                 _dst_cap,
                                 _total);
        }

        d_internal_write_triplet_cardinal(_dst,
                                          _dst_cap,
                                          _total,
                                          groups[0],
                                          ( (count > 1u) &&
                                            (groups[1] != 0u) ),
                                          1);
    }

    return;
}

/**
 * @brief Appends the highest group of an ordinal from the millions up, when
 *        groups follow it: "un milione", "due milioni".
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _count    the group, 1 to 999.
 * @param[in]     _index    the group's place: 0 for the units, 1 for the
 *                          thousands, 2 for the millions, and so on.
 */
static
void
d_internal_put_big_count(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    unsigned _count,
    unsigned _index
)
{
    if (_count == 1u)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           "un ",
                           3u);
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_big_singular[_index]);

        return;
    }

    char         tmp[512];  // filled before it is read
    const size_t n = d_internal_build_under_million_cardinal(tmp,
                                                             sizeof(tmp),
                                                             _count,
                                                             1);
    d_internal_put_mem(_dst,
                       _dst_cap,
                       _total,
                       tmp,
                       n);
    d_internal_put_space(_dst,
                         _dst_cap,
                         _total);
    d_internal_put_word(_dst,
                        _dst_cap,
                        _total,
                        dj_internal_big_plural[_index]);

    return;
}

/**
 * @brief Appends the ordinal of a magnitude.
 *
 * @param[out]    _dst      the buffer, or NULL to measure only.
 * @param[in]     _dst_cap  its size in bytes.
 * @param[in,out] _total    the text's length so far, advanced by every byte
 *                          appended, whether it fit or not.
 * @param[in]     _mag      the magnitude.
 *
 * Under a million the ordinal is one word. From the millions, the highest group
 * stays cardinal, with its big word, and the rest is the ordinal, written again
 * from here; a round number ends on its big word in the ordinal's form,
 * "duemilionesimo".
 */
static
void
d_internal_write_positive_ordinal_rec(
    char*    _dst,
    size_t   _dst_cap,
    size_t*  _total,
    uint64_t _mag
)
{
    uint64_t base = 1u;

    if (_mag == 0u)
    {
        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_ord_0_10[0]);

        return;
    }

    char   tmp[512];  // filled before it is read
    size_t n = 0u;
    if (_mag < UINT64_C(1000000))
    {
        n = d_internal_build_under_million_ordinal(tmp,
                                                   sizeof(tmp),
                                                   (unsigned)_mag);
        d_internal_put_mem(_dst,
                           _dst_cap,
                           _total,
                           tmp,
                           n);

        return;
    }

    unsigned groups[7];  // filled before it is read
    // a million or more: the highest group that is not 0, at least the
    // millions', with its big word, then the rest
    unsigned count = d_internal_split_groups(_mag,
                                             groups);
    unsigned top   = count - 1u;

    while ( (top > 0u) &&
            (groups[top] == 0u) )
    {
        --top;
    }

    for (unsigned k = 0u; k < top; ++k)
    {
        base *= UINT64_C(1000);
    }

    uint64_t high_value = _mag / base;
    uint64_t low_value  = _mag % base;

    // nothing below it: the big word is the ordinal, "duemilionesimo"
    if (low_value == 0u)
    {
        if (high_value != 1u)
        {
            n = d_internal_build_under_million_cardinal(tmp,
                                                        sizeof(tmp),
                                                        (unsigned)high_value,
                                                        0);
            d_internal_put_mem(_dst,
                               _dst_cap,
                               _total,
                               tmp,
                               n);
        }

        d_internal_put_word(_dst,
                            _dst_cap,
                            _total,
                            dj_internal_big_ordinals[top]);

        return;
    }

    d_internal_put_big_count(_dst,
                             _dst_cap,
                             _total,
                             (unsigned)high_value,
                             top);
    d_internal_put_space(_dst,
                         _dst_cap,
                         _total);
    d_internal_write_positive_ordinal_rec(_dst,
                                          _dst_cap,
                                          _total,
                                          low_value);

    return;
}

/**
 * @brief Writes the Italian cardinal of a value, with its flags resolved.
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

    (void)_flags;

    if (_value < 0)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "meno ",
                           5u);
    }

    uint64_t mag = d_internal_abs_i64(_value);
    d_internal_write_positive_cardinal(_dst,
                                       _dst_cap,
                                       &total,
                                       mag);

    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

/**
 * @brief Writes the Italian ordinal word of a value, with its flags resolved.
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

    (void)_flags;

    if (_value < 0)
    {
        d_internal_put_mem(_dst,
                           _dst_cap,
                           &total,
                           "meno ",
                           5u);
    }

    uint64_t mag = d_internal_abs_i64(_value);
    d_internal_write_positive_ordinal_rec(_dst,
                                          _dst_cap,
                                          &total,
                                          mag);

    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

/**
 * @brief Writes the abbreviated Italian ordinal of a value, with its flags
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
                           "meno ",
                           5u);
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

        if ( (_flags & D_NTS_IT_FLAG_GROUP_DOTS)  &&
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
                       "°",
                       sizeof("°") - 1u);
    d_internal_term(_dst,
                    _dst_cap,
                    total);

    return total;
}

// dj_internal_program
//   the program's flags, D_NTS_IT_FLAGS_PROGRAM's: the knob's until set.
static unsigned dj_internal_program = (unsigned)D_CFG_NTS_IT_FLAGS;

// D_INTERNAL_NTS_IT_FLAGS_OWN
//   constant: the module's own flags, the ones the program's flags keep.
#define D_INTERNAL_NTS_IT_FLAGS_OWN (unsigned)D_NTS_IT_FLAG_GROUP_DOTS

/**
 * @brief A call's flags, or the program's in their place when the call passes
 *        D_NTS_IT_FLAGS_PROGRAM.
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
    return (_flags & D_NTS_IT_FLAGS_PROGRAM) ? dj_internal_program : _flags;
}

/*
d_nts_it_program_flags
  Reads dj_internal_program, the file's one copy of them; nothing locks it, as
the header warns.
*/
unsigned
d_nts_it_program_flags(void)
{
    return dj_internal_program;
}

/*
d_nts_it_set_program_flags
  Keeps only the module's own flags, D_INTERNAL_NTS_IT_FLAGS_OWN, so a flag of
another module, or D_NTS_IT_FLAGS_PROGRAM itself, never reaches
dj_internal_program.
*/
void
d_nts_it_set_program_flags(
    unsigned _flags
)
{
    dj_internal_program = _flags & D_INTERNAL_NTS_IT_FLAGS_OWN;

    return;
}

/*
d_nts_it_cardinal_i64
  Resolves D_NTS_IT_FLAGS_PROGRAM, then writes with d_internal_cardinal_i64_raw.
*/
size_t
d_nts_it_cardinal_i64(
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
d_nts_it_ordinal_i64
  Resolves D_NTS_IT_FLAGS_PROGRAM, then writes with d_internal_ordinal_i64_raw.
*/
size_t
d_nts_it_ordinal_i64(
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
d_nts_it_ordinal_abbrev_i64
  Resolves D_NTS_IT_FLAGS_PROGRAM, then writes with
d_internal_ordinal_abbrev_i64_raw.
*/
size_t
d_nts_it_ordinal_abbrev_i64(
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
