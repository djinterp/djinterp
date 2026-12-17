/*******************************************************************************
* djinterp [parsegen]                                                abnf_utf8.c
*
*   Code points compiled to UTF-8. A range of code points becomes an
* unordered choice of sequences of byte classes, one sequence for each piece
* of the range whose code points all share a length and whose bytes each
* run over a range of their own. The split is the standard one: first at the
* surrogates, which are no scalar values; then where the encoded length
* changes (0x7F, 0x7FF, 0xFFFF); then, inside one length, at the boundaries
* of 6-bit groups, until each piece's first and last code points differ only
* in groups that run their full range. Each piece's sequences are then
* exactly its code points' encodings, so the choice matches every code point
* of the range and nothing else: no surrogate, no overlong form, nothing
* past 0x10FFFF - well-formed UTF-8 as Unicode's Table 3-7 gives it.
*
*
* path:      /src/djinterp/modules/parsegen/c/abnf_utf8.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.07
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/abnf.h"  // corresponding header
// djinterp
#include "./abnf_internal.h"  // the module's shared parts


// D_INTERNAL_UTF8_PIECES
//   macro: room for the pieces of any range; a range splits into at most a
// few dozen.
#define D_INTERNAL_UTF8_PIECES  64u

/*
d_parsegen_utf8_encode
  The four lengths of UTF-8 by the value's size; surrogates and values past
0x10FFFF have no encoding and give 0.
*/
uint32_t
d_parsegen_utf8_encode(
    uint32_t       _code_point,
    unsigned char* _out
)
{
    // one byte for ASCII
    if (_code_point <= 0x7Fu)
    {
        _out[0] = (unsigned char)_code_point;

        return 1u;
    }

    // two bytes through U+07FF
    if (_code_point <= 0x7FFu)
    {
        _out[0] = (unsigned char)(0xC0u | (_code_point >> 6));
        _out[1] = (unsigned char)(0x80u | (_code_point & 0x3Fu));

        return 2u;
    }

    // a surrogate or a value past U+10FFFF has no encoding
    if ( ( (_code_point >= 0xD800u) &&
           (_code_point <= 0xDFFFu) ) ||
         (_code_point > 0x10FFFFu) )
    {
        return 0u;
    }

    // three bytes through U+FFFF, four past it
    if (_code_point <= 0xFFFFu)
    {
        _out[0] = (unsigned char)(0xE0u | (_code_point >> 12));
        _out[1] = (unsigned char)(0x80u | ((_code_point >> 6) & 0x3Fu));
        _out[2] = (unsigned char)(0x80u | (_code_point & 0x3Fu));

        return 3u;
    }

    _out[0] = (unsigned char)(0xF0u | (_code_point >> 18));
    _out[1] = (unsigned char)(0x80u | ((_code_point >> 12) & 0x3Fu));
    _out[2] = (unsigned char)(0x80u | ((_code_point >> 6) & 0x3Fu));
    _out[3] = (unsigned char)(0x80u | (_code_point & 0x3Fu));

    return 4u;
}

/**
 * @brief Splits a piece at the first boundary it crosses, by the rules this
 *        file's header gives.
 *
 * @param[in]  _first  the piece's first code point.
 * @param[in]  _last   its last.
 * @param[out] _at     receives the last code point of the lower half.
 * @return 1 if the piece was split; 0 if it is already one sequence.
 */
static int
d_parsegen_utf8_internal_split(
    uint32_t  _first,
    uint32_t  _last,
    uint32_t* _at
)
{
    static const uint32_t lengths[3] = { 0x7Fu, 0x7FFu, 0xFFFFu };

    // a range across an encoding length splits where the length changes
    for (uint32_t at = 0u; at < 3u; at++)
    {
        if ( (_first <= lengths[at]) &&
             (_last > lengths[at]) )
        {
            *_at = lengths[at];

            return 1;
        }
    }

    // else at the first continuation group where the ends differ: below a first
    // that does not start the group, or above a last that does not end it
    for (uint32_t group = 1u; group < 4u; group++)
    {
        const uint32_t mask = (1u << (6u * group)) - 1u;

        if ((_first & ~mask) == (_last & ~mask))
        {
            continue;
        }

        if ((_first & mask) != 0u)
        {
            *_at = _first | mask;

            return 1;
        }

        if ((_last & mask) != mask)
        {
            *_at = (_last & ~mask) - 1u;

            return 1;
        }
    }

    return 0;
}

/**
 * @brief The sequence of byte classes a piece that needs no split is.
 *
 * @param[in,out] _grammar  the grammar.
 * @param[in]     _first    the piece's first code point.
 * @param[in]     _last     its last.
 * @return The node, or D_PARSEGEN_NO_NODE when the grammar could not grow.
 */
static int32_t
d_parsegen_utf8_internal_piece(
    struct dj_parsegen_grammar* _grammar,
    uint32_t                    _first,
    uint32_t                    _last
)
{
    unsigned char  low[4]     = {0};
    unsigned char  high[4]    = {0};
    int32_t        classes[4] = {0};
    const uint32_t count = d_parsegen_utf8_encode(_first,
                                                  low);

    (void)d_parsegen_utf8_encode(_last,
                                 high);

    // one class a byte of the piece, each over the byte's range
    for (uint32_t at = 0u; at < count; at++)
    {
        struct dj_parse_charset set = {0};

        d_parse_charset_clear(&set);
        d_parse_charset_add_range(&set,
                                  low[at],
                                  high[at]);
        classes[at] = d_parsegen_class(_grammar,
                                       &set);

        if (classes[at] == D_PARSEGEN_NO_NODE)
        {
            return D_PARSEGEN_NO_NODE;
        }
    }

    return (count == 1u) ? classes[0]
                         : d_parsegen_sequence(_grammar,
                                               classes,
                                               count);
}

/*
d_parsegen_utf8_range
  The surrogates are taken out first; then pieces come off a stack, lowest
first, split where the encoded length changes and then at 6-bit group
boundaries, until each piece's bytes each run over a range of their own. Each
piece becomes a sequence of byte classes.
*/
int32_t
d_parsegen_utf8_range(
    struct dj_parsegen_grammar* _grammar,
    uint32_t                    _first,
    uint32_t                    _last
)
{
    if ( (!_grammar)       ||
         (_first > _last)  ||
         (_last > 0x10FFFFu) )
    {
        return D_PARSEGEN_NO_NODE;
    }

    uint32_t firsts[D_INTERNAL_UTF8_PIECES] = {0};
    uint32_t lasts[D_INTERNAL_UTF8_PIECES]  = {0};
    int32_t  pieces[D_INTERNAL_UTF8_PIECES] = {0};
    uint32_t depth                          = 0u;
    uint32_t count                          = 0u;

    // the surrogates out first; then pieces, lowest first off the stack
    if ( (_last >= 0xE000u) &&
         (_first <= 0xDFFFu) )
    {
        firsts[depth]  = 0xE000u;
        lasts[depth++] = _last;
        _last          = 0xD7FFu;
    }

    // the surrogates are skipped: a range starting in them starts after them
    if ( (_first >= 0xD800u) &&
         (_first <= 0xDFFFu) )
    {
        _first = 0xE000u;
    }

    // and a range ending in them ends before them
    if ( (_last >= 0xD800u) &&
         (_last <= 0xDFFFu) )
    {
        _last = 0xD7FFu;
    }

    if (_first <= _last)
    {
        firsts[depth]  = _first;
        lasts[depth++] = _last;
    }

    // split ranges until each one encodes as a fixed sequence of byte classes
    while (depth > 0u)
    {
        const uint32_t first = firsts[--depth];
        const uint32_t last  = lasts[depth];
        uint32_t       at    = 0u;

        if ( (first > last) ||
             (count >= D_INTERNAL_UTF8_PIECES) )
        {
            continue;
        }

        // a range that must split goes back as its two halves
        if ( (d_parsegen_utf8_internal_split(first,
                                             last,
                                             &at))  &&
             (depth + 2u <= D_INTERNAL_UTF8_PIECES) )
        {
            firsts[depth]  = at + 1u;
            lasts[depth++] = last;
            firsts[depth]  = first;
            lasts[depth++] = at;

            continue;
        }

        pieces[count] = d_parsegen_utf8_internal_piece(_grammar,
                                                       first,
                                                       last);

        if (pieces[count++] == D_PARSEGEN_NO_NODE)
        {
            return D_PARSEGEN_NO_NODE;
        }
    }

    // a range of surrogates alone matches nothing
    if (count == 0u)
    {
        return D_PARSEGEN_NO_NODE;
    }

    return (count == 1u) ? pieces[0]
                         : d_parsegen_unordered(_grammar,
                                                pieces,
                                                count);
}
