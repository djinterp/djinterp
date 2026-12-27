/*******************************************************************************
* djinterp [render]                                                     text2d.c
*
*   Widths by a table of thousandths of an em (text2d.h). They are added as
* whole numbers, so a text is as wide as its parts together, whatever order they
* are added in.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/text2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // its header
// std
#include <math.h>  // fmax, fmin
// djinterp
#include "../../../../../inc/djinterp/c/text/unicode/utf.h"  // d_utf8_decode_ex
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  WIDTHS
//==============================================================================

// ADVANCES
//   constant: how far apart the letters of ASCII from 32 to 126 are, in
// thousandths of an em.
static const short ADVANCES[95] =
{
    // space ! " # $ % & ' ( ) * + , - . /
    248, 258, 320, 616, 562, 733, 622, 174, 342, 348, 431, 567, 196, 276,
    263, 412,
    // 0 to 9
    562, 562, 562, 562, 562, 562, 562, 562, 562, 562,
    // : ; < = > ? @
    242, 212, 508, 549, 522, 473, 898,
    // A to Z
    652, 623, 651, 656, 568, 553, 681, 713, 272, 552, 627, 538, 873, 713,
    688, 631, 688, 616, 593, 597, 648, 636, 887, 627, 601, 599,
    // [ \ ] ^ _ `
    265, 410, 265, 418, 451, 309,
    // a to z
    544, 561, 523, 564, 530, 347, 561, 551, 243, 239, 507, 243, 876, 552,
    570, 561, 568, 338, 516, 327, 551, 484, 751, 496, 473, 496,
    // { | } ~
    338, 243, 338, 680
};

// ELLIPSIS
//   constant: the code point a text that is cut ends in.
#define ELLIPSIS 0x2026u

/**
 * @brief Reads one letter.
 *
 * @param[in]     _text  the text, UTF-8.
 * @param[in]     _size  its length.
 * @param[in,out] _at    where the letter is, before the end; receives where the
 *                       next is.
 * @return its code point; one of no meaning for bytes that are no letter.
 */
static
uint32_t
d_internal_text2d_letter(
    const char* _text,
    size_t      _size,
    size_t*     _at
)
{
    uint32_t     letter = 0u;
    const size_t taken  = d_utf8_decode_ex(_text + *_at,
                                           _size - *_at,
                                           D_UTF_REPLACE,
                                           &letter);

    *_at += (taken > 0u) ? taken : 1u;

    return letter;
}

/**
 * @brief How far the next letter is from one.
 *
 * @param[in] _letter  the letter.
 * @return the distance, in thousandths of an em.
 */
static
long
d_internal_text2d_advance(
    uint32_t _letter
)
{
    if ( (_letter >= 32u) &&
         (_letter <= 126u) )
    {
        return ADVANCES[_letter - 32u];
    }

    if (_letter == ELLIPSIS)
    {
        return 760;
    }

    if ( (_letter >= 0x2E80u) &&
         (_letter <= 0xFFEFu) )
    {
        return 1000;
    }

    // a Latin capital with a mark, and the rest: a letter's width
    return ( (_letter >= 0xC0u) &&
             (_letter <= 0xDEu) ) ? 650 : 552;
}

/**
 * @brief Thousandths of an em as a width.
 *
 * @param[in] _thousandths  how many.
 * @param[in] _em           an em, in the unit asked for.
 * @param[in] _weight       the weight.
 * @return the width.
 */
static
double
d_internal_text2d_width(
    long   _thousandths,
    double _em,
    int    _weight
)
{
    const int weight = (_weight < 100) ? 100 : (_weight > 900) ? 900 : _weight;

    return ((double)_thousandths / 1000.0) * _em *
           (1.0 + ((double)(weight - 400) * 0.00012));
}

/*
d_text2d_width
  Its letters' distances added.
*/
double
d_text2d_width(
    const char* _text,
    size_t      _size,
    double      _em,
    int         _weight
)
{
    long total = 0;

    for (size_t at = 0u; at < _size; )
    {
        total += d_internal_text2d_advance(d_internal_text2d_letter(_text,
                                                                    _size,
                                                                    &at));
    }

    return d_internal_text2d_width(total,
                                   _em,
                                   _weight);
}

/*
d_text2d_fit
  Letter by letter until one does not.
*/
size_t
d_text2d_fit(
    const char* _text,
    size_t      _size,
    double      _em,
    double      _width,
    int         _weight,
    bool*       _cut
)
{
    *_cut = !(d_text2d_width(_text,
                             _size,
                             _em,
                             _weight) <= _width);

    if (!*_cut)
    {
        return _size;
    }

    const double room  = _width - d_internal_text2d_width(
                                      d_internal_text2d_advance(ELLIPSIS),
                                      _em,
                                      _weight);
    long         total = 0;
    size_t       kept  = 0u;

    for (size_t at = 0u; at < _size; kept = at)
    {
        total += d_internal_text2d_advance(d_internal_text2d_letter(_text,
                                                                    _size,
                                                                    &at));

        if (d_internal_text2d_width(total,
                                    _em,
                                    _weight) > room)
        {
            break;
        }
    }

    // no space before the ellipsis
    while ( (kept > 0u) &&
            (_text[kept - 1u] == ' ') )
    {
        kept -= 1u;
    }

    return kept;
}

/*
d_text2d_break
  Every space tried.
*/
size_t
d_text2d_break(
    const char* _text,
    size_t      _size,
    double      _em,
    int         _weight,
    double*     _width
)
{
    size_t best = _size;

    *_width = d_text2d_width(_text,
                             _size,
                             _em,
                             _weight);

    for (size_t at = 1u; (at + 1u) < _size; ++at)
    {
        if (_text[at] == ' ')
        {
            const double wide = fmax(d_text2d_width(_text,
                                                    at,
                                                    _em,
                                                    _weight),
                                     d_text2d_width(_text + at + 1u,
                                                    (_size - at) - 1u,
                                                    _em,
                                                    _weight));

            best    = (wide < *_width) ? at : best;
            *_width = fmin(*_width,
                           wide);
        }
    }

    return best;
}
