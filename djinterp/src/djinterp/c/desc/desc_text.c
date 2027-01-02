/*******************************************************************************
* djinterp [desc]                                                    desc_text.c
*
*   desc's text: what it adds to djinterp's arena (memory/arena.h), its
* characters (UTF-8 as djinterp's d_source_utf8_decode reads it) and their
* case, the tokenizer, the optimal string alignment distance suggestions are
* ranked by, FNV-1a 64, and numbers in digits, read and written exactly
* (22.692 is 22692 x 10^-3, with no double between).
*
*   A token is a word, a number in digits, a mark, a quoted text or a {{slot}}.
* A hyphen and an apostrophe's 's are marks of their own, so "twenty-one" is
* three tokens and the number reader sees the hyphen; "can't" stays one word.
* Curly quotes are quotes. Text is UTF-8, decoded by djinterp's
* d_source_utf8_decode: a letter in any script is a letter, so a word in any
* script is one word; ASCII's capitals, Latin-1's and the ligature oe are
* lower-cased; and a byte that is not UTF-8 is a mark of its own.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <string.h>  // memcpy, memmove, memset, strcspn
// djinterp
#include "../../../../inc/djinterp/modules/parse/c/source/source_reader.h"  // decoding
#include "../../../../inc/djinterp/c/text/symbol/emoji/emoji.h"  // encoding
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint16_t,
                                                       // uint32_t, uint64_t


//==============================================================================
// 1.  THE ARENA
//==============================================================================

/*
d_desc_internal_arena_get
  _size bytes from the arena, zeroed, at its default alignment; a request for
none takes one, so that `NULL` means only that the arena could not meet it.
*/
void*
d_desc_internal_arena_get(
    struct dj_arena* _arena,
    size_t           _size
)
{
    void* at = d_arena_allocate(_arena,
                                (_size != 0u) ? _size : 1u,
                                0);

    // fresh memory starts as zero
    if (at != NULL)
    {
        memset(at,
               0,
               (_size != 0u) ? _size : 1u);
    }

    return at;
}

/*
d_desc_internal_arena_text
  A copy of the _size bytes at _text, terminated, at no alignment; `NULL` when
the arena could not meet it.
*/
char*
d_desc_internal_arena_text(
    struct dj_arena* _arena,
    const char*      _text,
    size_t           _size
)
{
    char* out = (char*)d_arena_allocate(_arena,
                                        _size + 1u,
                                        1);

    // the copy, ended with a zero
    if (out != NULL)
    {
        if (_size != 0u)
        {
            memcpy(out,
                   _text,
                   _size);
        }

        out[_size] = '\0';
    }

    return out;
}


//==============================================================================
// 2.  LETTERS, DISTANCE AND HASHING
//==============================================================================

// dj_internal_desc_not_letters
//   constant: what is not a letter beyond ASCII, ranges of code points:
// controls, spaces, marks and signs. Every other code point is one, a
// combining accent included, so that an "e" and its U+0301 are one "é".
static const uint32_t dj_internal_desc_not_letters[][2] =
{
    { 0x0080u, 0x00A9u },    // controls, the no-break space, ¡ to ©
    { 0x00ABu, 0x00B4u },    // « to ´ (ª is a letter)
    { 0x00B6u, 0x00B9u },    // ¶ to ¹ (µ is)
    { 0x00BBu, 0x00BFu },    // » to ¿ (º is)
    { 0x00D7u, 0x00D7u },    // ×
    { 0x00F7u, 0x00F7u },    // ÷
    { 0x037Eu, 0x037Eu },    // the Greek question mark
    { 0x0387u, 0x0387u },    // the Greek ano teleia
    { 0x1680u, 0x1680u },    // the Ogham space
    { 0x2000u, 0x2BFFu },    // spaces, punctuation, super- and subscripts,
                             // currency, signs, arrows, mathematics, shapes
    { 0x2E00u, 0x2E7Fu },    // more punctuation
    { 0x3000u, 0x303Fu },    // CJK spaces and punctuation
    { 0xFE10u, 0xFE1Fu },    // vertical forms
    { 0xFE30u, 0xFE6Fu },    // CJK compatibility and small forms
    { 0xFEFFu, 0xFEFFu },    // the byte order mark
    { 0xFF00u, 0xFF0Fu },    // fullwidth ! to /
    { 0xFF1Au, 0xFF20u },    // fullwidth : to @
    { 0xFF3Bu, 0xFF40u },    // fullwidth [ to `
    { 0xFF5Bu, 0xFF65u },    // fullwidth { to halfwidth punctuation
    { 0xFFF0u, 0xFFFFu },    // specials
    { 0x1F000u, 0x1FAFFu }   // tiles, cards, emoji, pictographs and symbols
};

/*
d_desc_internal_char_at
  The bytes of the character at _text[_at], and its code point in *_code (when
_code is not `NULL`), as djinterp's d_source_utf8_decode reads UTF-8: a byte
that begins no well-formed sequence (a stray continuation byte, an overlong
form, a surrogate, a sequence cut short) is one character, D_DESC_NOT_UTF8, so
that every walk over a text moves; 0 past the end, *_code not written.
*/
size_t
d_desc_internal_char_at(
    const char* _text,
    size_t      _size,
    size_t      _at,
    uint32_t*   _code
)
{
    uint32_t c = D_DESC_NOT_UTF8;

    // past the end: no character
    if (_at >= _size)
    {
        return 0u;
    }

    // an ASCII byte is a character by itself, and most of what is read
    if ( (_text[_at] > 0) &&
         ((unsigned char)_text[_at] < 0x80u) )
    {
        // its code point is the byte
        if (_code != NULL)
        {
            *_code = (uint32_t)(unsigned char)_text[_at];
        }

        return 1u;
    }

    size_t n = d_source_utf8_decode(_text + _at,
                                    _size - _at,
                                    &c);

    // a byte that is no UTF-8 is one character of its own
    if (n == 0u)
    {
        n = 1u;
        c = D_DESC_NOT_UTF8;
    }

    if (_code != NULL)
    {
        *_code = c;
    }

    return n;
}

/*
d_desc_internal_char_before
  Where the character before _text[_at] begins, as d_desc_internal_char_at walks
forward: back over at most three continuation bytes to a lead whose sequence
ends at _at, or one byte back when there is none; 0 at the start.
*/
size_t
d_desc_internal_char_before(
    const char* _text,
    size_t      _at
)
{
    uint32_t c = 0u;

    // at the start: nothing before
    if (_at == 0u)
    {
        return 0u;
    }

    size_t j = _at - 1u;

    // back over continuation bytes, to the character's first
    while ( (j != 0u)       &&
            (_at - j < 4u)  &&
            (((unsigned char)_text[j] & 0xC0u) == 0x80u) )
    {
        --j;
    }

    return (d_source_utf8_decode(_text + j,
                                 _at - j,
                                 &c) == _at - j)
               ? j : _at - 1u;
}

/*
d_desc_internal_letter_at
  The length of the letter at _text[_at]: 1 for an ASCII letter or '_', its
sequence's for one beyond ASCII that dj_internal_desc_not_letters does not list;
0 for a digit, a space, a mark, a sign, and for bytes that are not UTF-8.
*/
size_t
d_desc_internal_letter_at(
    const char* _text,
    size_t      _size,
    size_t      _at
)
{
    uint32_t c = 0;
    size_t   n = d_desc_internal_char_at(_text,
                                         _size,
                                         _at,
                                         &c);

    // no character: no letter
    if (n == 0u)
    {
        return 0u;
    }

    // in ASCII, the letters and the underscore
    if (c < 0x80u)
    {
        return ( ((c >= 'a') &&
                  (c <= 'z'))  ||
                 ((c >= 'A') &&
                  (c <= 'Z'))  ||
                 (c == '_') ) ? 1u : 0u;
    }

    // past ASCII, a letter is any character not in a range of non-letters
    for (size_t i = 0;
         i < sizeof(dj_internal_desc_not_letters) /
             sizeof(dj_internal_desc_not_letters[0]);
         ++i)
    {
        if ( (c >= dj_internal_desc_not_letters[i][0]) &&
             (c <= dj_internal_desc_not_letters[i][1]) )
        {
            return 0u;
        }
    }

    return n;
}

/*
d_desc_internal_space_at
  The length of the space at _text[_at], 0 for none: ASCII's (a space, a tab, a
line's end) and Unicode's, no-break and narrow ones among them.
D_DESC_SPACE_SHOWN is set in *_kind for one that shows between two words, as a
group separator may; the zero-width space, the byte order mark and the line and
paragraph separators do not. *_kind is written only for a space, and only when
it is not `NULL`.
*/
size_t
d_desc_internal_space_at(
    const char* _text,
    size_t      _size,
    size_t      _at,
    unsigned*   _kind
)
{
    uint32_t c = 0;
    size_t   n = d_desc_internal_char_at(_text,
                                         _size,
                                         _at,
                                         &c);
    unsigned kind = 0u;

    // no character: no space
    if (n == 0u)
    {
        return 0u;
    }

    // the spaces that show; tabs, line ends and zero widths do not
    if ( (c == ' ')        ||
         (c == 0x00A0u)    ||
         (c == 0x1680u)    ||
         ((c >= 0x2000u) &&
          (c <= 0x200Au))  ||
         (c == 0x202Fu)    ||
         (c == 0x205Fu)    ||
         (c == 0x3000u) )
    {
        kind = D_DESC_SPACE_SHOWN;
    }
    else if ( (c == '\t')     ||
              (c == '\r')     ||
              (c == '\n')     ||
              (c == 0x200Bu)  ||
              (c == 0x2028u)  ||
              (c == 0x2029u)  ||
              (c == 0xFEFFu) )
    {
        kind = 0u;
    }
    else
    {
        return 0u;
    }

    if (_kind != NULL)
    {
        *_kind = kind;
    }

    return n;
}

/*
d_desc_internal_group_at
  The length of a group separator at _text[_at], 0 for none: the pack's own, or,
where the pack's is a space (French's U+202F), any space that shows, as "1 234",
"1 234" and "1 234" are all written. A pack with no separator groups nothing.
*/
size_t
d_desc_internal_group_at(
    const char* _text,
    size_t      _size,
    size_t      _at,
    const char* _group
)
{
    size_t   n = (_group != NULL) ? strlen(_group) : 0u;
    unsigned kind = 0u;

    // an empty group mark: none
    if (n == 0u)
    {
        return 0u;
    }

    // the group mark written as it is
    if ( (_at + n <= _size) &&
         (memcmp(_text + _at,
                 _group,
                 n) == 0) )
    {
        return n;
    }

    // else a group mark of one shown space matches any shown space
    if ( (d_desc_internal_space_at(_group,
                                   n,
                                   0,
                                   &kind) != n) ||
         (!(kind & D_DESC_SPACE_SHOWN)) )
    {
        return 0u;
    }

    kind = 0u;
    const size_t w = d_desc_internal_space_at(_text,
                                              _size,
                                              _at,
                                              &kind);

    return (kind & D_DESC_SPACE_SHOWN) ? w : 0u;
}

/*
d_desc_internal_lower_code
  A code point's lower case, for the letters desc cases: ASCII's, Latin-1's (A
grave to thorn, but for the sign U+00D7) and the ligature oe (U+0152). Any other
code point is its own; each case of these is as long in UTF-8 as the other.
*/
uint32_t
d_desc_internal_lower_code(
    uint32_t _code
)
{
    // A to Z, and the Latin-1 capitals but the times sign
    if ( ((_code >= 'A') &&
          (_code <= 'Z')) ||
         ((_code >= 0x00C0u)  &&
          (_code <= 0x00DEu)  &&
          (_code != 0x00D7u)) )
    {
        return _code + 0x20u;
    }

    return (_code == 0x0152u) ? 0x0153u : _code;
}

/*
d_desc_internal_upper_code
  A code point's upper case, for the letters d_desc_internal_lower_code cases (a
grave to thorn, but for the sign U+00F7, and oe, U+0153); any other code point
is its own.
*/
uint32_t
d_desc_internal_upper_code(
    uint32_t _code
)
{
    // a to z, and the Latin-1 small letters but the division sign
    if ( ((_code >= 'a') &&
          (_code <= 'z')) ||
         ((_code >= 0x00E0u)  &&
          (_code <= 0x00FEu)  &&
          (_code != 0x00F7u)) )
    {
        return _code - 0x20u;
    }

    return (_code == 0x0153u) ? 0x0152u : _code;
}

/*
d_desc_internal_lower
  An ASCII capital's small letter; any other byte is its own.
*/
char
d_desc_internal_lower(
    char _c
)
{
    return ( (_c >= 'A') &&
             (_c <= 'Z') ) ? (char)(_c - 'A' + 'a') : _c;
}

/*
d_desc_internal_fold
  The _size bytes at _text written to _out lower-cased, a character at a time,
as d_desc_internal_lower_code cases: each character as long as before, so _out
may be _text and is _size bytes; a byte that is not UTF-8 is kept.
*/
void
d_desc_internal_fold(
    const char* _text,
    size_t      _size,
    char*       _out
)
{
    // filled before it is read, on the reading path: not zeroed
    char     cased[4];
    uint32_t code = 0;
    size_t   i    = 0;

    // each character, lowered where its lower case takes the same bytes
    while (i < _size)
    {
        const size_t n = d_desc_internal_char_at(_text,
                                                 _size,
                                                 i,
                                                 &code);

        // an ASCII one: its lower case is a byte too
        if (code < 0x80u)
        {
            _out[i++] = (char)d_desc_internal_lower_code(code);

            continue;
        }

        if (d_text_emoji_utf8_encode(d_desc_internal_lower_code(code),
                                     cased) == n)
        {
            memcpy(_out + i,
                   cased,
                   n);
        }
        else if (_out != _text)
        {
            memcpy(_out + i,
                   _text + i,
                   n);
        }

        i += n;
    }

    return;
}

/**
 * @brief A character as a word's comparison sees it: its code point
 *        lower-cased, and a byte that is not UTF-8 past Unicode, as itself, so
 *        that two such bytes are the same only when they are.
 *
 * @param[in]  _text   the word.
 * @param[in]  _size   its size in bytes.
 * @param[in]  _at     where the character starts.
 * @param[out] _width  its bytes.
 * @return the value compared.
 */
static uint32_t
d_internal_desc_compared(
    const char* _text,
    size_t      _size,
    size_t      _at,
    size_t*     _width
)
{
    uint32_t code = 0;

    *_width = d_desc_internal_char_at(_text,
                                      _size,
                                      _at,
                                      &code);

    return ( (*_width == 1u) &&
             (code == D_DESC_NOT_UTF8) )
               ? 0x110000u + (unsigned char)_text[_at]
               : d_desc_internal_lower_code(code);
}

/*
d_desc_internal_same_word
  Whether two terminated words are one word, character by character, case
ignored as d_desc_internal_lower_code cases.
*/
int
d_desc_internal_same_word(
    const char* _a,
    const char* _b
)
{
    size_t a_size = strlen(_a);
    size_t b_size = strlen(_b);
    size_t i      = 0;
    size_t j      = 0;
    size_t n = 0u;
    size_t m = 0u;

    // both words, character by character, as compared
    while ( (i < a_size) &&
            (j < b_size) )
    {
        // two characters that differ: not the same word
        if (d_internal_desc_compared(_a,
                                     a_size,
                                     i,
                                     &n) !=
            d_internal_desc_compared(_b,
                                     b_size,
                                     j,
                                     &m))
        {
            return 0;
        }

        i += n;
        j += m;
    }

    return ( (i == a_size) &&
             (j == b_size) ) ? 1 : 0;
}

/**
 * @brief A word's characters as d_internal_desc_compared sees them, at most 64.
 *
 * @param[in]  _text  the word.
 * @param[in]  _size  its size in bytes.
 * @param[out] _out   the characters, 64 at most.
 * @return how many, or 65 when there are more.
 */
static size_t
d_internal_desc_characters(
    const char* _text,
    size_t      _size,
    uint32_t*   _out
)
{
    size_t i = 0;
    size_t n = 0;
    size_t w = 0u;

    // the characters, up to 64
    while (i < _size)
    {
        if (n == 64u)
        {
            return 65u;
        }

        _out[n++] = d_internal_desc_compared(_text,
                                             _size,
                                             i,
                                             &w);
        i        += w;
    }

    return n;
}

/*
d_desc_internal_distance
  Optimal string alignment over characters, not bytes: insertions, deletions,
substitutions and swaps of neighbours, each one edit, case ignored as
d_desc_internal_lower_code cases. Three rows of the table are kept. It stops
early, returning _most + 1, once every alignment is past _most; a word of more
than 64 characters is past it, and so are two words whose lengths differ by
more.
*/
unsigned
d_desc_internal_distance(
    const char* _a,
    size_t      _a_size,
    const char* _b,
    size_t      _b_size,
    unsigned    _most
)
{
    // filled before it is read, on the reading path: not zeroed
    uint32_t  a[64];
    uint32_t  b[64];
    unsigned  rows[3][65];
    unsigned* swap    = NULL;
    size_t    a_count = d_internal_desc_characters(_a,
                                                   _a_size,
                                                   a);
    size_t    b_count = d_internal_desc_characters(_b,
                                                   _b_size,
                                                   b);
    size_t    i       = 0u;
    size_t    j       = 0u;
    unsigned  best    = 0u;
    unsigned  cost    = 0u;
    unsigned  v       = 0u;

    // too long, or lengths further apart than allowed: too far
    if ( (a_count > 64u)  ||
         (b_count > 64u)  ||
         ( ((a_count > b_count) ? a_count - b_count : b_count - a_count) >
           _most ) )
    {
        return _most + 1u;
    }

    unsigned* two = rows[0];
    unsigned* one = rows[1];
    unsigned* now = rows[2];

    // the first row: insertions only
    for (j = 0; j <= b_count; ++j)
    {
        one[j] = (unsigned)j;
    }

    // each row, from the one before
    for (i = 1; i <= a_count; ++i)
    {
        now[0] = (unsigned)i;
        best   = now[0];

        // each cell: the cheapest of change, delete, insert and swap
        for (j = 1; j <= b_count; ++j)
        {
            cost = (a[i - 1] == b[j - 1]) ? 0u : 1u;
            v    = one[j - 1] + cost;

            if (one[j] + 1u < v)
            {
                v = one[j] + 1u;
            }

            if (now[j - 1] + 1u < v)
            {
                v = now[j - 1] + 1u;
            }

            if ( (i > 1)                 &&
                 (j > 1)                 &&
                 (a[i - 1] == b[j - 2])  &&
                 (a[i - 2] == b[j - 1])  &&
                 (two[j - 2] + 1u < v) )
            {
                v = two[j - 2] + 1u;
            }

            now[j] = v;

            // the row's best, to stop where all are too far
            if (v < best)
            {
                best = v;
            }
        }

        // too far: the most, plus one
        if (best > _most)
        {
            return _most + 1u;
        }

        swap = two;
        two  = one;
        one  = now;
        now  = swap;
    }

    return (one[b_count] > _most) ? _most + 1u : one[b_count];
}


//==============================================================================
// 3.  NUMBERS IN DIGITS
//==============================================================================

/**
 * @brief Whether a byte is an ASCII digit.
 *
 * @param[in] _c  the byte.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_digit(
    char _c
)
{
    return ( (_c >= '0') &&
             (_c <= '9') ) ? 1 : 0;
}

/**
 * @brief The length of a sign at _text[_at]: '-', or the minus sign U+2212; 0
 *        for none.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its size in bytes.
 * @param[in] _at    where to look.
 * @return the sign's bytes, or 0.
 */
static size_t
d_internal_desc_minus(
    const char* _text,
    size_t      _size,
    size_t      _at
)
{
    uint32_t c = 0;
    size_t   n = d_desc_internal_char_at(_text,
                                         _size,
                                         _at,
                                         &c);

    return ( (c == '-') ||
             (c == 0x2212u) ) ? n : 0u;
}

/**
 * @brief The length of a separator at _text[_at], or 0 when it is not there.
 *
 * @param[in] _text       the text.
 * @param[in] _size       its size in bytes.
 * @param[in] _at         where to look.
 * @param[in] _separator  the separator; `NULL` or "" is never there.
 * @return the separator's bytes, or 0.
 */
static size_t
d_internal_desc_at(
    const char* _text,
    size_t      _size,
    size_t      _at,
    const char* _separator
)
{
    size_t n = (_separator != NULL) ? strlen(_separator) : 0u;

    return ( (n != 0u)           &&
             (_at + n <= _size)  &&
             (memcmp(_text + _at,
                     _separator,
                     n) == 0) ) ? n : 0u;
}

/*
d_desc_internal_number_digits
  Reads "28", "1,234", "22.692", "-3" or "0.5" whole into an exact number; a
group separator only between groups of three, and a decimal point only before a
digit. 0 when read, -1 when the text is not such a number or has more than 18
digits; _out is written only when it is read.
*/
int
d_desc_internal_number_digits(
    const char*            _text,
    size_t                 _size,
    const char*            _group,
    const char*            _decimal,
    struct dj_desc_number* _out
)
{
    size_t  i        = 0;
    int     negative = 0;
    int     count    = 0;
    int     run      = 0;
    int     grouped  = 0;
    int     fraction = 0;
    int     places   = 0;
    int64_t digits   = 0;

    // a sign: '-', or the minus sign U+2212
    if (d_internal_desc_minus(_text,
                              _size,
                              i) != 0u)
    {
        negative = 1;
        i       += d_internal_desc_minus(_text,
                                         _size,
                                         i);
    }

    if ( (i >= _size) ||
         (!d_internal_desc_digit(_text[i])) )
    {
        return -1;
    }

    for (; i < _size; ++i)
    {
        if (d_internal_desc_digit(_text[i]))
        {
            if (++count > 18)
            {
                return -1;
            }

            digits = digits * 10 + (_text[i] - '0');

            if (fraction)
            {
                ++places;
            }
            else
            {
                ++run;
            }

            continue;
        }

        const size_t at_group = d_desc_internal_group_at(_text,
                                                         _size,
                                                         i,
                                                         _group);
        const size_t at_decimal = d_internal_desc_at(_text,
                                                     _size,
                                                     i,
                                                     _decimal);

        if ( (at_group != 0u)  &&
             (!fraction)       &&
             ((grouped == 0) ? (run <= 3) : (run == 3)) )
        {
            grouped = 1;
            run     = 0;
            i      += at_group - 1u;

            continue;
        }

        if ( (at_decimal != 0u)                              &&
             (!fraction)                                     &&
             (i + at_decimal < _size)                        &&
             (d_internal_desc_digit(_text[i + at_decimal]))  &&
             ((grouped == 0) ||
              (run == 3)) )
        {
            fraction = 1;
            i       += at_decimal - 1u;

            continue;
        }

        return -1;
    }

    if ( (grouped)    &&
         (!fraction)  &&
         (run != 3) )
    {
        return -1;
    }

    _out->digits   = negative ? -digits : digits;
    _out->exponent = (int16_t)-places;
    _out->ordinal  = 0;
    _out->form     = D_DESC_NUMBER_DIGITS;

    return 0;
}

/*
d_desc_internal_number_integer
  The number as an integer, when it is one: its digits with the zeros its
exponent drops or adds. 0, else -1 for a fraction or an integer past 64 bits,
_out not written.
*/
int
d_desc_internal_number_integer(
    const struct dj_desc_number* _value,
    int64_t*                     _out
)
{
    int64_t v = _value->digits;
    int     e = _value->exponent;

    // a fraction must be zeros to make an integer
    for (; e < 0; ++e)
    {
        if ((v % 10) != 0)
        {
            return -1;
        }

        v /= 10;
    }

    // each power of ten, if it fits
    for (; e > 0; --e)
    {
        if ( (v > INT64_MAX / 10) ||
             (v < INT64_MIN / 10) )
        {
            return -1;
        }

        v *= 10;
    }

    *_out = v;

    return 0;
}

/**
 * @brief Appends a byte to a buffer, counting it when it does not fit, as
 *        snprintf counts.
 *
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes; its last is kept for the NUL.
 * @param[in,out] _at        the bytes counted so far.
 * @param[in]     _c         the byte.
 */
static void
d_internal_desc_put(
    char*   _out,
    size_t  _capacity,
    size_t* _at,
    char    _c
)
{
    // a byte, where there is room; the count goes on
    if (*_at + 1u < _capacity)
    {
        _out[*_at] = _c;
    }

    ++*_at;

    return;
}

/**
 * @brief Appends a text to a buffer, by d_internal_desc_put.
 *
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes counted so far.
 * @param[in]     _text      the text; `NULL` writes nothing.
 */
static void
d_internal_desc_put_all(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text
)
{
    // each byte of the text
    for (;
         ( (_text != NULL) &&
           (*_text != '\0') );
         ++_text)
    {
        d_internal_desc_put(_out,
                            _capacity,
                            _at,
                            *_text);
    }

    return;
}

/**
 * @brief Whether a word after digits is one of the language's ordinal suffixes,
 *        an ASCII letter's case ignored.
 *
 * @param[in] _language  the language: its orthography's ordinals.
 * @param[in] _text      the word.
 * @param[in] _size      its size in bytes.
 * @return 1 when it is one, else 0.
 */
static int
d_internal_desc_is_ordinal(
    const struct dj_desc_language* _language,
    const char*                    _text,
    size_t                         _size
)
{
    size_t             i = 0u;

    // the language's ordinal suffixes, for the one written
    for (const char* const* suffix = _language->orthography.ordinals;
         ( (suffix != NULL) &&
           (*suffix != NULL) );
         ++suffix)
    {
        if (strlen(*suffix) != _size)
        {
            continue;
        }

        // the suffix's letters, case ignored
        for (i = 0;
             ( (i < _size) &&
               (d_desc_internal_lower(_text[i]) == (*suffix)[i]) );
             ++i)
        {
        }

        // the whole suffix
        if (i == _size)
        {
            return 1;
        }
    }

    return 0;
}

/*
d_desc_internal_ordinal_suffix
  The length of the language's ordinal suffix a number's token ends with: "21st"
2, French's "2e" 1; 0 for none. The token's last letters are walked back over, a
character at a time, and the run is the suffix when the language lists it.
*/
size_t
d_desc_internal_ordinal_suffix(
    const struct dj_desc_language* _language,
    const char*                    _text,
    size_t                         _size
)
{
    size_t k = _size;

    // back over the letters the token ends with, a character at a time
    while (k != 0u)
    {
        const size_t j = d_desc_internal_char_before(_text,
                                                     k);

        // letters only, after the digits
        if (d_desc_internal_letter_at(_text,
                                      _size,
                                      j) != k - j)
        {
            break;
        }

        k = j;
    }

    return d_internal_desc_is_ordinal(_language,
                                      _text + k,
                                      _size - k)
               ? _size - k : 0u;
}

/**
 * @brief An exact number's digits laid out: its whole part's, with the zeros
 *        its exponent adds, up to 90; and its fraction's, up to 60 places,
 *        with the zeros before its first digit.
 *
 * @param[in]  _value    the number.
 * @param[out] _whole    the whole part's digits; it holds 96.
 * @param[out] _n_whole  how many: 1 at least.
 * @param[out] _part     the fraction's digits; it holds 64.
 * @param[out] _n_part   how many: 0 for a whole number.
 */
static void
d_internal_desc_digits_laid(
    const struct dj_desc_number* _value,
    char*                        _whole,
    size_t*                      _n_whole,
    char*                        _part,
    size_t*                      _n_part
)
{
    char       all[24] = { 0 };
    size_t     n_all = 0;

    uint64_t magnitude = (_value->digits < 0)
                             ? (uint64_t)0 - (uint64_t)_value->digits
                             : (uint64_t)_value->digits;
    *_n_whole = 0;
    *_n_part  = 0;

    // the digits, least first
    do
    {
        all[n_all++] = (char)('0' + (int)(magnitude % 10u));
        magnitude   /= 10u;
    } while (magnitude != 0u);

    // all[] is backwards; whole and part are written forwards
    if (_value->exponent >= 0)
    {
        // a whole number: the digits, then the exponent's zeros
        for (size_t i = 0; i < n_all; ++i)
        {
            _whole[(*_n_whole)++] = all[n_all - 1u - i];
        }

        for (size_t i = 0;
             ( (i < (size_t)_value->exponent) &&
               (*_n_whole < 90u) );
             ++i)
        {
            _whole[(*_n_whole)++] = '0';
        }

        return;
    }

    size_t places = (size_t)(-(int)_value->exponent);
    places = (places > 60u) ? 60u : places;

    // all fraction: a 0, the zeros after the decimal mark, then the digits
    if (n_all <= places)
    {
        _whole[(*_n_whole)++] = '0';

        for (size_t i = n_all; i < places; ++i)
        {
            _part[(*_n_part)++] = '0';
        }

        for (size_t i = 0; i < n_all; ++i)
        {
            _part[(*_n_part)++] = all[n_all - 1u - i];
        }

        return;
    }

    // else the whole part's digits, then the fraction's
    for (size_t i = 0; i < n_all - places; ++i)
    {
        _whole[(*_n_whole)++] = all[n_all - 1u - i];
    }

    for (size_t i = n_all - places; i < n_all; ++i)
    {
        _part[(*_n_part)++] = all[n_all - 1u - i];
    }

    return;
}

/*
d_desc_internal_number_write_digits
  Writes an exact number in digits (d_internal_desc_digits_laid), its integer
part grouped when _groups is 1 (from 1,000) or 2 (from 10,000), and every digit
its exponent keeps: 22692 x 10^-3 is "22.692". A whole part's zeros stop at 90
digits, and a fraction's places at 60. It answers the bytes the text needs, the
NUL aside, as snprintf counts them.
*/
size_t
d_desc_internal_number_write_digits(
    const struct dj_desc_number* _value,
    const char*                  _group,
    const char*                  _decimal,
    unsigned                     _groups,
    char*                        _out,
    size_t                       _capacity
)
{
    char     whole[96] = { 0 };
    char     part[64] = { 0 };
    size_t   n_whole = 0u;
    size_t   n_part = 0u;
    size_t   at = 0;

    d_internal_desc_digits_laid(_value,
                                whole,
                                &n_whole,
                                part,
                                &n_part);

    // a sign for a value below zero
    if (_value->digits < 0)
    {
        d_internal_desc_put(_out,
                            _capacity,
                            &at,
                            '-');
    }

    // each digit of the whole part, grouped by threes
    for (size_t i = 0; i < n_whole; ++i)
    {
        if ( (i != 0u)                                 &&
             (_groups != 0u)                           &&
             (n_whole >= ((_groups == 1u) ? 4u : 5u))  &&
             ((n_whole - i) % 3u == 0u) )
        {
            d_internal_desc_put_all(_out,
                                    _capacity,
                                    &at,
                                    _group);
        }

        d_internal_desc_put(_out,
                            _capacity,
                            &at,
                            whole[i]);
    }

    // a fraction, after the decimal mark
    if (n_part != 0u)
    {
        d_internal_desc_put_all(_out,
                                _capacity,
                                &at,
                                _decimal);
    }

    for (size_t i = 0; i < n_part; ++i)
    {
        d_internal_desc_put(_out,
                            _capacity,
                            &at,
                            part[i]);
    }

    // the text ended, cut where the buffer is short
    if (_capacity != 0u)
    {
        _out[(at < _capacity) ? at : _capacity - 1u] = '\0';
    }

    return at;
}


//==============================================================================
// 4.  THE TOKENIZER
//==============================================================================

/**
 * @brief Whether a quote mark is at _text[_at], and its length in *_width: '"',
 *        or the curly quotation marks U+201C and U+201D.
 *
 * @param[in]  _text   the text.
 * @param[in]  _size   its size in bytes.
 * @param[in]  _at     where to look.
 * @param[out] _width  the mark's bytes; written only for a mark.
 * @return 1 when one is there, else 0.
 */
static int
d_internal_desc_open_quote(
    const char* _text,
    size_t      _size,
    size_t      _at,
    size_t*     _width
)
{
    uint32_t c = 0;
    size_t   n = d_desc_internal_char_at(_text,
                                         _size,
                                         _at,
                                         &c);

    // a straight or a curly double quote
    if ( (c == '"')      ||
         (c == 0x201Cu)  ||
         (c == 0x201Du) )
    {
        *_width = n;

        return 1;
    }

    return 0;
}

/**
 * @brief Whether an apostrophe is at _text[_at], and its length in *_width:
 *        '\'', or the right single quotation mark U+2019, which is how most
 *        text writes one.
 *
 * @param[in]  _text   the text.
 * @param[in]  _size   its size in bytes.
 * @param[in]  _at     where to look.
 * @param[out] _width  the mark's bytes; written only for a mark.
 * @return 1 when one is there, else 0.
 */
static int
d_internal_desc_apostrophe(
    const char* _text,
    size_t      _size,
    size_t      _at,
    size_t*     _width
)
{
    uint32_t c = 0;
    size_t   n = d_desc_internal_char_at(_text,
                                         _size,
                                         _at,
                                         &c);

    // a straight or a curly apostrophe
    if ( (c == '\'') ||
         (c == 0x2019u) )
    {
        *_width = n;

        return 1;
    }

    return 0;
}

/**
 * @brief Whether the character before _text[_at] is a letter's or a digit's
 *        last byte: what a sign would be glued to.
 *
 * @param[in] _text  the text.
 * @param[in] _at    where the sign is; above 0.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_glued(
    const char* _text,
    size_t      _at
)
{
    size_t j = d_desc_internal_char_before(_text,
                                           _at);

    // a digit before it: glued to a number
    if ( (_text[_at - 1u] >= '0') &&
         (_text[_at - 1u] <= '9') )
    {
        return 1;
    }

    return (d_desc_internal_letter_at(_text,
                                      _at,
                                      j) == _at - j) ? 1 : 0;
}

/**
 * @brief Whether three digits, and no fourth, start at _text[_at].
 *
 * @param[in] _text  the text.
 * @param[in] _size  its size in bytes.
 * @param[in] _at    where to look.
 * @return 1 when they do, else 0.
 */
static int
d_internal_desc_three_digits(
    const char* _text,
    size_t      _size,
    size_t      _at
)
{
    size_t i = 0u;

    // three digits, no fewer
    for (i = _at; i < _at + 3u; ++i)
    {
        if ( (i >= _size)      ||
             (_text[i] < '0')  ||
             (_text[i] > '9') )
        {
            return 0;
        }
    }

    return ( (i >= _size)      ||
             (_text[i] < '0')  ||
             (_text[i] > '9') ) ? 1 : 0;
}

/**
 * @brief The size of a quoted text that starts at _text[_at], to its closing
 *        quote or the end.
 *
 * @param[in]  _text        the text.
 * @param[in]  _size        its size in bytes.
 * @param[in]  _at          where its opening quote starts.
 * @param[in]  _w           the opening quote's size in bytes.
 * @param[out] _inner       where its inside starts.
 * @param[out] _inner_size  its inside's size in bytes.
 * @return the token's size in bytes.
 */
static size_t
d_internal_desc_scan_quoted(
    const char* _text,
    size_t      _size,
    size_t      _at,
    size_t      _w,
    size_t*     _inner,
    size_t*     _inner_size
)
{
    size_t   w = 0u;

    *_inner = _at + _w;

    // the closing quote
    for (size_t k = _at + _w; k < _size; ++k)
    {
        if (d_internal_desc_open_quote(_text,
                                       _size,
                                       k,
                                       &w))
        {
            *_inner_size = k - *_inner;

            return k + w - _at;
        }
    }

    *_inner_size = _size - *_inner;

    return _size - _at;
}

/**
 * @brief The size of a {{slot}} that starts at _text[_at], braces of any
 *        depth.
 *
 * @param[in]  _text        the text.
 * @param[in]  _size        its size in bytes.
 * @param[in]  _at          where its first brace is.
 * @param[out] _inner       where its inside starts.
 * @param[out] _inner_size  its inside's size in bytes.
 * @return the token's size in bytes.
 */
static size_t
d_internal_desc_scan_slot(
    const char* _text,
    size_t      _size,
    size_t      _at,
    size_t*     _inner,
    size_t*     _inner_size
)
{
    size_t i = _at;

    // a slot: the braces, its name, and the braces after
    while ( (i < _size) &&
            (_text[i] == '{') )
    {
        ++i;
    }

    *_inner = i;

    while ( (i < _size) &&
            (_text[i] != '}') )
    {
        ++i;
    }

    *_inner_size = i - *_inner;

    while ( (i < _size) &&
            (_text[i] == '}') )
    {
        ++i;
    }

    return i - _at;
}

/**
 * @brief Where a number's digits end: digits, with groups between them (a ','
 *        or '.', or the language's own separator) and a point.
 *
 * @note A space between digits groups them only as groups are written: three
 *       after it, at most three before the first ("3 45" is two numbers,
 *       "12 345" one).
 *
 * @param[in] _language  the language: its group separator.
 * @param[in] _text      the text.
 * @param[in] _size      its size in bytes.
 * @param[in] _at        its first digit.
 * @return the byte past its last digit.
 */
static size_t
d_internal_desc_scan_digits(
    const struct dj_desc_language* _language,
    const char*                    _text,
    size_t                         _size,
    size_t                         _at
)
{
    size_t   i      = _at;
    size_t   run    = 0;
    int      spaced = 0;

    // the digits, and the marks between them
    while (i < _size)
    {
        if ( (_text[i] >= '0') &&
             (_text[i] <= '9') )
        {
            ++i;
            ++run;

            continue;
        }

        const size_t w =
            ( (_text[i] == ',') ||
              (_text[i] == '.') )
                ? 1u
                : d_desc_internal_group_at(_text,
                                           _size,
                                           i,
                                           _language->profile.group);

        // a mark not followed by a digit ends the number
        if ( (w == 0u)             ||
             (i + w >= _size)      ||
             (_text[i + w] < '0')  ||
             (_text[i + w] > '9') )
        {
            break;
        }

        const int space = (d_desc_internal_space_at(_text,
                                                    _size,
                                                    i,
                                                    NULL) != 0u);

        // a space between groups only where the groups are three digits
        if ( (space) &&
             ( (spaced ? (run != 3u) : (run > 3u)) ||
               (!d_internal_desc_three_digits(_text,
                                              _size,
                                              i + w)) ) )
        {
            break;
        }

        spaced = spaced ||
                 space;
        run    = 0;
        i     += w;
    }

    return i;
}

/**
 * @brief The size of a number that starts at _text[_at]: its sign, its
 *        digits (d_internal_desc_scan_digits), then an ordinal's suffix, the
 *        language's; digits that run into letters no ordinal suffix names
 *        make a word.
 *
 * @param[in]     _language  the language: its ordinal suffixes.
 * @param[in]     _text      the text.
 * @param[in]     _size      its size in bytes.
 * @param[in]     _at        where the token starts.
 * @param[in]     _digits    its first digit.
 * @param[out]    _kind      D_DESC_TOKEN_NUMBER, or D_DESC_TOKEN_WORD.
 * @param[in,out] _flags     D_DESC_TOKEN_ORDINAL added for an ordinal.
 * @return the token's size in bytes.
 */
static size_t
d_internal_desc_scan_number(
    const struct dj_desc_language* _language,
    const char*                    _text,
    size_t                         _size,
    size_t                         _at,
    size_t                         _digits,
    uint16_t*                      _kind,
    uint16_t*                      _flags
)
{
    size_t   i = d_internal_desc_scan_digits(_language,
                                             _text,
                                             _size,
                                             _digits);
    size_t   k = i;
    size_t   w = 0u;

    *_kind = D_DESC_TOKEN_NUMBER;

    // the letters after the digits
    while ((w = d_desc_internal_letter_at(_text,
                                          _size,
                                          k)) != 0u)
    {
        k += w;
    }

    // none: the number alone
    if (k == i)
    {
        return i - _at;
    }

    // an ordinal suffix marks the number as one
    if (d_internal_desc_is_ordinal(_language,
                                   _text + i,
                                   k - i))
    {
        *_flags |= D_DESC_TOKEN_ORDINAL;
    }
    else
    {
        *_kind = D_DESC_TOKEN_WORD;
    }

    return k - _at;
}

/**
 * @brief Where a word that starts at _text[_at] ends: letters, digits after
 *        the first, an apostrophe inside; 's ends it, a token of its own, and
 *        so does an opening quote.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its size in bytes.
 * @param[in] _at    its first letter.
 * @return the byte past its last.
 */
static size_t
d_internal_desc_scan_word(
    const char* _text,
    size_t      _size,
    size_t      _at
)
{
    size_t   i = _at;
    size_t   w = 0u;

    // letters, digits, and marks inside a word, up to a quote
    while ( (i < _size) &&
            (!d_internal_desc_open_quote(_text,
                                         _size,
                                         i,
                                         &w)) )
    {
        if (d_internal_desc_apostrophe(_text,
                                       _size,
                                       i,
                                       &w))
        {
            // 's ends the word and is a token of its own
            if ( ( (i + w < _size)                               &&
                   (d_desc_internal_lower(_text[i + w]) == 's')  &&
                   (d_desc_internal_letter_at(_text,
                                              _size,
                                              i + w + 1u) == 0u) ) ||
                 (d_desc_internal_letter_at(_text,
                                            _size,
                                            i + w) == 0u) )
            {
                break;
            }

            i += w;

            continue;
        }

        w = d_desc_internal_letter_at(_text,
                                      _size,
                                      i);

        // neither a letter nor a digit ends the word
        if ( (w == 0u) &&
             ( (_text[i] < '0') ||
               (_text[i] > '9') ) )
        {
            break;
        }

        i += (w != 0u) ? w : 1u;
    }

    return i;
}

/**
 * @brief The size of a sign that is a number's: one before a digit, not
 *        after a word or a number ("-3", but not "a-t-il" or "3-4").
 *
 * @param[in] _text  the text.
 * @param[in] _size  its size in bytes.
 * @param[in] _at    where it would start.
 * @return its size in bytes, or 0 for none.
 */
static size_t
d_internal_desc_sign(
    const char* _text,
    size_t      _size,
    size_t      _at
)
{
    const size_t w = d_internal_desc_minus(_text,
                                           _size,
                                           _at);

    return ( (w != 0u)                &&
             (_at + w < _size)        &&
             (_text[_at + w] >= '0')  &&
             (_text[_at + w] <= '9')  &&
             ( (_at == 0u) ||
               (!d_internal_desc_glued(_text,
                                       _at)) ) ) ? w : 0u;
}

/**
 * @brief The token that starts at _text[_at]: a quoted text, a {{slot}}, a
 *        number (its sign, its groups, its point, an ordinal's suffix), a
 *        word, 's, or a mark.
 *
 * @note A sign before a digit is the number's unless it is glued to a word or
 *       a number before it ("a-t-il", "3-4").
 *
 * @param[in]     _language    the language: its group separator and ordinal
 *                             suffixes.
 * @param[in]     _text        the text.
 * @param[in]     _size        its size in bytes.
 * @param[in]     _at          where the token starts; not a space.
 * @param[out]    _kind        its kind, D_DESC_TOKEN_*.
 * @param[in,out] _flags       its flags; D_DESC_TOKEN_ORDINAL is added for an
 *                             ordinal.
 * @param[out]    _inner       where a quoted text's or a slot's inside starts.
 * @param[out]    _inner_size  its size in bytes; 0 for any other token.
 * @return the token's size in bytes.
 */
static size_t
d_internal_desc_scan(
    const struct dj_desc_language* _language,
    const char*                    _text,
    size_t                         _size,
    size_t                         _at,
    uint16_t*                      _kind,
    uint16_t*                      _flags,
    size_t*                        _inner,
    size_t*                        _inner_size
)
{
    size_t   i = _at;
    size_t   w = 0;

    *_inner      = _at;
    *_inner_size = 0;

    // a quoted text, to its closing quote or the end
    if (d_internal_desc_open_quote(_text,
                                   _size,
                                   i,
                                   &w))
    {
        *_kind = D_DESC_TOKEN_TEXT;

        return d_internal_desc_scan_quoted(_text,
                                           _size,
                                           i,
                                           w,
                                           _inner,
                                           _inner_size);
    }

    // a {{slot}}, braces of any depth
    if ( (i + 1u < _size)   &&
         (_text[i] == '{')  &&
         (_text[i + 1] == '{') )
    {
        *_kind = D_DESC_TOKEN_SLOT;

        return d_internal_desc_scan_slot(_text,
                                         _size,
                                         i,
                                         _inner,
                                         _inner_size);
    }

    i += d_internal_desc_sign(_text,
                              _size,
                              i);

    // a digit starts a number
    if ( (_text[i] >= '0') &&
         (_text[i] <= '9') )
    {
        return d_internal_desc_scan_number(_language,
                                           _text,
                                           _size,
                                           _at,
                                           i,
                                           _kind,
                                           _flags);
    }

    // a word: letters, digits after the first, an apostrophe inside
    if ( (d_desc_internal_letter_at(_text,
                                    _size,
                                    i) != 0u)  &&
         (!d_internal_desc_open_quote(_text,
                                      _size,
                                      i,
                                      &w))     &&
         (!d_internal_desc_apostrophe(_text,
                                      _size,
                                      i,
                                      &w)))
    {
        *_kind = D_DESC_TOKEN_WORD;

        return d_internal_desc_scan_word(_text,
                                         _size,
                                         i) - _at;
    }

    // 's, as a mark of its own
    if ((d_internal_desc_apostrophe(_text,
                                    _size,
                                    i,
                                    &w))  &&
        (i + w < _size)                   &&
        (d_desc_internal_lower(_text[i + w]) == 's'))
    {
        *_kind = D_DESC_TOKEN_WORD;

        return w + 1u;
    }

    *_kind = D_DESC_TOKEN_PUNCT;

    // a character of more than one byte is one mark; a byte that is not
    // UTF-8 is one of its own
    return d_desc_internal_char_at(_text,
                                   _size,
                                   i,
                                   NULL);
}

/**
 * @brief Whether a word is in any of the session's lexicons.
 *
 * @param[in] _session  the session.
 * @param[in] _text     the word.
 * @param[in] _size     its size in bytes.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_known(
    const struct dj_desc* _session,
    const char*           _text,
    size_t                _size
)
{
    struct dj_desc_analysis   found = { 0 };

    // each lexicon, for the word
    for (size_t l = 0; l < _session->layer_count; ++l)
    {
        if (d_desc_lexicon_analyse(_session->layers[l],
                                   _text,
                                   _size,
                                   &found,
                                   1) != 0u)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief A token of a word, its text the session's own.
 *
 * @param[in,out] _session  the session: its scratch and its symbols.
 * @param[out]    _out      the token.
 * @param[in]     _text     the word.
 * @param[in]     _size     its size in bytes.
 * @param[in]     _start    where it stands in the sentence.
 * @param[in]     _span     the bytes of the sentence it spans; 0 for a word
 *                          that spans none.
 * @param[in]     _flags    its flags.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_word_token(
    struct dj_desc*       _session,
    struct dj_desc_token* _out,
    const char*           _text,
    size_t                _size,
    uint32_t              _start,
    uint32_t              _span,
    uint16_t              _flags
)
{
    char* text = d_desc_internal_arena_text(_session->scratch,
                                            _text,
                                            _size);

    // no memory for the word's text
    if (text == NULL)
    {
        return -1;
    }

    _out->start  = _start;
    _out->size   = _span;
    _out->text   = text;
    _out->length = (uint32_t)_size;
    _out->symbol = d_desc_symbol(_session,
                                 text,
                                 _size);
    _out->kind   = D_DESC_TOKEN_WORD;
    _out->flags  = _flags;

    return 0;
}

/**
 * @brief Writes the words of a reading of a contraction as tokens, from
 *        _out[_at]: the first spans the contraction, and each after it spans
 *        none, after a space.
 *
 * @param[in,out] _session   the session: its scratch and its symbols.
 * @param[out]    _out       the tokens.
 * @param[in]     _at        where the first goes.
 * @param[in]     _capacity  how many _out holds.
 * @param[in]     _words     the words, a space between each two.
 * @param[in]     _start     where the contraction starts in the sentence.
 * @param[in]     _end       where it ends.
 * @param[in]     _flags     the first token's flags.
 * @return the count of tokens after them, _capacity + 1 when there is no
 *         room, 0 for no memory.
 */
static size_t
d_internal_desc_words_out(
    struct dj_desc*       _session,
    struct dj_desc_token* _out,
    size_t                _at,
    size_t                _capacity,
    const char*           _words,
    uint32_t              _start,
    uint32_t              _end,
    uint16_t              _flags
)
{
    const char*   word = _words;
    size_t        k    = 0;

    // each word of the expansion, its own token
    while (*word != '\0')
    {
        const size_t n = strcspn(word,
                                 " ");

        // no room for it
        if (_at + k >= _capacity)
        {
            return _capacity + 1u;
        }

        if (d_internal_desc_word_token(_session,
                                       &_out[_at + k],
                                       word,
                                       n,
                                       (k == 0u) ? _start : _end,
                                       (k == 0u) ? _end - _start : 0u,
                                       (k == 0u) ? _flags
                                                 : D_DESC_TOKEN_SPACE) != 0)
        {
            return 0;
        }

        ++k;
        word += n;

        // the spaces between words
        while (*word == ' ')
        {
            ++word;
        }
    }

    return _at + k;
}

/**
 * @brief Whether the word after a 's is a noun and nothing that "is" goes
 *        before: no adjective, adverb or preposition, and no verb's participle
 *        or gerund (DS211 A).
 *
 * @param[in] _session  the session: the text it reads and its lexicons.
 * @param[in] _at       where the 's ends in the text.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_noun_next(
    const struct dj_desc* _session,
    size_t                _at
)
{
    struct dj_desc_analysis found[16] = { 0 };
    const dj_desc_features  verbform  = D_DESC_DIM(_session->language,
                                                   VERBFORM);
    size_t                  from      = _at;
    size_t                  width     = 0u;
    int                     noun      = 0;

    // the spaces before it
    while ( (width = d_desc_internal_space_at(_session->text,
                                              _session->size,
                                              from,
                                              NULL)) != 0u )
    {
        from += width;
    }

    const size_t to = d_internal_desc_scan_word(_session->text,
                                                _session->size,
                                                from);

    // each lexicon's analyses of it
    for (size_t l = 0; l < _session->layer_count; ++l)
    {
        const size_t n = d_desc_lexicon_analyse(_session->layers[l],
                                                _session->text + from,
                                                to - from,
                                                found,
                                                16u);

        // each, for a noun, or a word "is" goes before
        for (size_t i = 0;
             ( (i < n) &&
               (i < 16u) );
             ++i)
        {
            const unsigned category = found[i].entry->category;

            if ( (category == D_DESC_CATEGORY_ADJ)   ||
                 (category == D_DESC_CATEGORY_ADV)   ||
                 (category == D_DESC_CATEGORY_PREP)  ||
                 ( (category == D_DESC_CATEGORY_VERB) &&
                   ((d_desc_internal_form_features(_session->language,
                                                   found[i].entry,
                                                   found[i].form) &
                     verbform) != 0u) ) )
            {
                return 0;
            }

            noun |= (category == D_DESC_CATEGORY_NOUN);
        }
    }

    return noun;
}

/**
 * @brief A word's 's read as "is" as well as the possessive (DS149 A), the
 *        last of _count tokens, the grammar choosing: "is" the first way, so
 *        where "is" reads, as in "the board's open", it is the better
 *        reading, and where it does not, as in "the board's size is 3", the
 *        possessive is the only one; but before a noun and no more
 *        (d_internal_desc_noun_next), as in "tell me the board's numbers", the
 *        possessive is the first (DS211 A).
 *
 * @param[in,out] _session   the session: its contractions of more than one
 *                           way.
 * @param[in,out] _out       the tokens.
 * @param[in]     _count     how many.
 * @param[in]     _capacity  how many _out holds.
 * @param[out]    _done      1 when the 's was read as "is".
 * @return the count of tokens after it, _capacity + 1 when there is no room, 0
 *         for no memory.
 */
static size_t
d_internal_desc_noun_is(
    struct dj_desc*       _session,
    struct dj_desc_token* _out,
    size_t                _count,
    size_t                _capacity,
    int*                  _done
)
{
    const struct dj_desc_token token = _out[_count - 1u];
    size_t                     pick  = 0u;
    const size_t               k     = _session->ambiguous++;
    // the possessive's place among the two ways
    const size_t               own   =
        d_internal_desc_noun_next(_session,
                                  (size_t)token.start + token.size) ? 0u : 1u;

    // the way the session picked
    if (k < (size_t)D_CFG_DESC_CONTRACTIONS)
    {
        _session->ways[k] = 2u;
        pick              = (_session->way[k] < 2u) ? _session->way[k] : 0u;
    }

    // the possessive
    if (pick == own)
    {
        return _count;
    }

    *_done = 1;

    return d_internal_desc_words_out(_session,
                                     _out,
                                     _count - 1u,
                                     _capacity,
                                     "is",
                                     token.start,
                                     token.start + token.size,
                                     token.flags);
}

/**
 * @brief A contraction read and never written (L30 B), the last of _count
 *        tokens: a word ("don't"), or a word and the 's written onto it ("it"
 *        and "'s"); the language's orthography lists each with the runs of
 *        words it is read as. The contraction becomes the words of one of
 *        them, the first spanning it (d_internal_desc_words_out): the first
 *        way, or, for one with more, the way the session takes for it
 *        (_session->way), whose ways it records.
 *
 * @param[in,out] _session   the session: its contractions of more than one
 *                           way.
 * @param[in,out] _out       the tokens.
 * @param[in]     _count     how many.
 * @param[in]     _capacity  how many _out holds.
 * @param[out]    _done      1 when it was one, else 0.
 * @return the count of tokens after it, _capacity + 1 when there is no room, 0
 *         for no memory.
 */
static size_t
d_internal_desc_reading(
    struct dj_desc*       _session,
    struct dj_desc_token* _out,
    size_t                _count,
    size_t                _capacity,
    int*                  _done
)
{
    const char* const*     r     = _session->language->orthography.readings;
    struct dj_desc_token   token = _out[_count - 1u];
    char                   form[64] = { 0 };
    size_t                 at    = _count - 1u;
    size_t                 size  = token.length;
    size_t                 ways = 0u;

    *_done = 0;

    // no reading list, or a word longer than any form
    if ( (r == NULL) ||
         (token.length >= sizeof(form)) )
    {
        return _count;
    }

    memcpy(form,
           token.text,
           token.length);

    // the 's written onto the word before it, with no space between
    if ( (token.length == 2u)                           &&
         (memcmp(token.text,
                 "'s",
                 2u) == 0)                              &&
         (_count >= 2u)                                 &&
         (!(token.flags & D_DESC_TOKEN_SPACE))          &&
         (_out[_count - 2u].kind == D_DESC_TOKEN_WORD)  &&
         (_out[_count - 2u].length + 2u < sizeof(form)) )
    {
        at   = _count - 2u;
        size = _out[at].length + 2u;
        memcpy(form,
               _out[at].text,
               _out[at].length);
        memcpy(form + _out[at].length,
               "'s",
               2u);
    }

    // each form the language reads more than one way
    for (; *r != NULL; r += ways + 2u)
    {
        for (ways = 0; r[ways + 1u] != NULL; ++ways)
        {
        }

        // not the form written
        if ( (strlen(*r) != size) ||
             (memcmp(*r,
                     form,
                     size) != 0) )
        {
            continue;
        }

        size_t pick = 0;
        const size_t k = (ways > 1u) ? _session->ambiguous++ : (size_t)-1;

        // a form read more ways than one: the one the session picked
        if (k < (size_t)D_CFG_DESC_CONTRACTIONS)
        {
            _session->ways[k] = (uint8_t)ways;
            pick              = (_session->way[k] < ways) ? _session->way[k]
                                                          : 0u;
        }

        *_done = 1;

        return d_internal_desc_words_out(_session,
                                         _out,
                                         at,
                                         _capacity,
                                         r[1u + pick],
                                         _out[at].start,
                                         token.start + token.size,
                                         _out[at].flags);
    }

    // any other word's 's, where the session reads it as "is" too
    return ( (at + 2u == _count) &&
             (_session->noun_is != 0u) )
               ? d_internal_desc_noun_is(_session,
                                         _out,
                                         _count,
                                         _capacity,
                                         _done)
               : _count;
}

/**
 * @brief An elision on the last of _count tokens: the elided form, then the
 *        rest ("j'ai": "j'" and "ai").
 *
 * @param[in,out] _session   the session.
 * @param[in,out] _out       the tokens.
 * @param[in]     _count     how many.
 * @param[in]     _capacity  how many _out holds.
 * @param[out]    _done      1 when it was one, else 0.
 * @return the count of tokens after it, _capacity + 1 when there is no room,
 *         or 0 for no memory.
 */
static size_t
d_internal_desc_elision(
    struct dj_desc*       _session,
    struct dj_desc_token* _out,
    size_t                _count,
    size_t                _capacity,
    int*                  _done
)
{
    const struct dj_desc_token   token = _out[_count - 1u];

    // each elision, an apostrophe's start
    for (const char* const* pair = _session->language->orthography.elisions;
         ( (pair != NULL) &&
           (pair[0] != NULL) );
         pair += 2)
    {
        const size_t n = strlen(pair[0]);

        // not the start of this word, or a form that ends in no apostrophe,
        // a word of its own ("cet": desc_say.c)
        if ( (n >= token.length)        ||
             (pair[0][n - 1u] != '\'')  ||
             (memcmp(token.text,
                     pair[0],
                     n) != 0) )
        {
            continue;
        }

        *_done = 1;

        // no room for the second token
        if (_count + 1u > _capacity)
        {
            return _capacity + 1u;
        }

        return ( (d_internal_desc_word_token(_session,
                                             &_out[_count - 1u],
                                             token.text,
                                             n,
                                             token.start,
                                             (uint32_t)n,
                                             token.flags) != 0) ||
                 (d_internal_desc_word_token(_session,
                                             &_out[_count],
                                             token.text + n,
                                             token.length - n,
                                             token.start + (uint32_t)n,
                                             token.size - (uint32_t)n,
                                             0u) != 0) )
                   ? 0u : _count + 1u;
    }

    return _count;
}

/**
 * @brief A contraction on the last of _count tokens: the words it stands for,
 *        the first spanning it ("au": "à" and "le").
 *
 * @param[in,out] _session   the session.
 * @param[in,out] _out       the tokens.
 * @param[in]     _count     how many.
 * @param[in]     _capacity  how many _out holds.
 * @param[out]    _done      1 when it was one, else 0.
 * @return the count of tokens after it, _capacity + 1 when there is no room,
 *         or 0 for no memory.
 */
static size_t
d_internal_desc_contraction(
    struct dj_desc*       _session,
    struct dj_desc_token* _out,
    size_t                _count,
    size_t                _capacity,
    int*                  _done
)
{
    const struct dj_desc_token   token = _out[_count - 1u];

    // each contraction, for this word whole
    for (const char* const* pair = _session->language->orthography.contractions;
         ( (pair != NULL) &&
           (pair[0] != NULL) );
         pair += 2)
    {
        if ( (strlen(pair[0]) == token.length) &&
             (memcmp(token.text,
                     pair[0],
                     token.length) == 0) )
        {
            *_done = 1;

            return d_internal_desc_words_out(_session,
                                             _out,
                                             _count - 1u,
                                             _capacity,
                                             pair[1],
                                             token.start,
                                             token.start + token.size,
                                             token.flags);
        }
    }

    return _count;
}

/**
 * @brief An enclitic on the last of _count tokens, a word no lexicon has
 *        whole whose stem one has: the stem and the enclitic ("estne": "est"
 *        and "-ne").
 *
 * @param[in,out] _session   the session.
 * @param[in,out] _out       the tokens.
 * @param[in]     _count     how many.
 * @param[in]     _capacity  how many _out holds.
 * @return the count of tokens after it, _capacity + 1 when there is no room,
 *         or 0 for no memory; _count for none.
 */
static size_t
d_internal_desc_enclitic(
    struct dj_desc*       _session,
    struct dj_desc_token* _out,
    size_t                _count,
    size_t                _capacity
)
{
    const struct dj_desc_token   token = _out[_count - 1u];
    char                         enclitic[32] = { 0 };

    // each enclitic, an ending the word can lose
    for (const char* const* pair = _session->language->orthography.enclitics;
         ( (pair != NULL) &&
           (*pair != NULL) );
         ++pair)
    {
        const size_t n = strlen(*pair);

        // not this word's ending, or a word known as written
        if ( (n >= token.length)                    ||
             (memcmp(token.text + token.length - n,
                     *pair,
                     n) != 0)                       ||
             (d_internal_desc_known(_session,
                                    token.text,
                                    token.length))  ||
             (!d_internal_desc_known(_session,
                                     token.text,
                                     token.length - n)) )
        {
            continue;
        }

        // no room for the second token
        if (_count + 1u > _capacity)
        {
            return _capacity + 1u;
        }

        // an enclitic too long to write
        if (n + 2u > sizeof(enclitic))
        {
            continue;
        }

        enclitic[0] = '-';
        memcpy(enclitic + 1,
               *pair,
               n);
        enclitic[n + 1u] = '\0';

        return ( (d_internal_desc_word_token(_session,
                                             &_out[_count - 1u],
                                             token.text,
                                             token.length - n,
                                             token.start,
                                             token.size - (uint32_t)n,
                                             token.flags) != 0) ||
                 (d_internal_desc_word_token(_session,
                                             &_out[_count],
                                             enclitic,
                                             n + 1u,
                                             token.start + token.size -
                                                 (uint32_t)n,
                                             (uint32_t)n,
                                             0u) != 0) )
                   ? 0u : _count + 1u;
    }

    return _count;
}

/**
 * @brief A link before the last of _count tokens, one of the words it joins:
 *        one hyphen in its place ("empile-t-il": "empile", "-" and "il", DS189
 *        A).
 *
 * @param[in]     _session  the session: its language's links.
 * @param[in,out] _out      the tokens.
 * @param[in]     _count    how many.
 * @return the count of tokens after it, or _count for none.
 */
static size_t
d_internal_desc_link(
    const struct dj_desc* _session,
    struct dj_desc_token* _out,
    size_t                _count
)
{
    const char* const* links = _session->language->orthography.links;
    size_t             left  = (links != NULL) ? strlen(links[0]) : 0u;
    size_t             at    = _count - 1u;
    size_t             k     = 1u;

    // the words it joins, for this one
    while ( (left != 0u)        &&
            (links[k] != NULL)  &&
            (strcmp(links[k],
                    _out[_count - 1u].text) != 0) )
    {
        ++k;
    }

    // a language with none, or another word
    if ( (left == 0u) ||
         (links[k] == NULL) )
    {
        return _count;
    }

    // back over the words and marks that spell it
    while ( (left != 0u)                                    &&
            (at != 0u)                                      &&
            ( (_out[at - 1u].kind == D_DESC_TOKEN_WORD) ||
              (_out[at - 1u].kind == D_DESC_TOKEN_PUNCT) )  &&
            (_out[at - 1u].length <= left)                  &&
            (memcmp(links[0] + left - _out[at - 1u].length,
                    _out[at - 1u].text,
                    _out[at - 1u].length) == 0) )
    {
        --at;
        left -= _out[at].length;
    }

    // spelt otherwise
    if (left != 0u)
    {
        return _count;
    }

    // its hyphen, over the whole of it, then the word
    _out[at].size    = _out[_count - 2u].start + _out[_count - 2u].size -
                       _out[at].start;
    _out[at + 1u] = _out[_count - 1u];

    return at + 2u;
}

/**
 * @brief Undoes the language's orthography on a word just read, which is the
 *        last of _count tokens: the link before it (d_internal_desc_link); and
 *        a contraction read and never written (d_internal_desc_reading), an
 *        elision (d_internal_desc_elision) and a contraction of what follows
 *        it, a contraction (d_internal_desc_contraction), or an enclitic
 *        (d_internal_desc_enclitic), the first that is one.
 *
 * @param[in,out] _session   the session.
 * @param[in,out] _out       the tokens.
 * @param[in]     _count     how many.
 * @param[in]     _capacity  how many _out holds.
 * @return the count of tokens after it, _capacity + 1 when there is no room, or
 *         0 for no memory.
 */
static size_t
d_internal_desc_undo(
    struct dj_desc*       _session,
    struct dj_desc_token* _out,
    size_t                _count,
    size_t                _capacity
)
{
    int      done  = 0;
    int      again = 0;
    size_t   count = _count;

    // only words come undone
    if (_out[_count - 1u].kind != D_DESC_TOKEN_WORD)
    {
        return _count;
    }

    count = d_internal_desc_link(_session,
                                 _out,
                                 _count);

    size_t n = d_internal_desc_reading(_session,
                                       _out,
                                       count,
                                       _capacity,
                                       &done);

    // no reading: an elision
    if (!done)
    {
        n = d_internal_desc_elision(_session,
                                    _out,
                                    count,
                                    _capacity,
                                    &done);
        again = ( (done)     &&
                  (n != 0u)  &&
                  (n <= _capacity) );
    }

    // what follows the elided form, a contraction of its own: "jusqu'au"
    // (DS221 A)
    if (again)
    {
        n = d_internal_desc_contraction(_session,
                                        _out,
                                        n,
                                        _capacity,
                                        &again);
    }

    // neither: a contraction
    if (!done)
    {
        n = d_internal_desc_contraction(_session,
                                        _out,
                                        count,
                                        _capacity,
                                        &done);
    }

    return done ? n
                : d_internal_desc_enclitic(_session,
                                           _out,
                                           count,
                                           _capacity);
}

/**
 * @brief Makes a token's copy small in place, a character at a time: each
 *        capital desc cases (d_desc_internal_lower_code) becomes its small
 *        letter, as long in UTF-8; and in a word, a curly apostrophe becomes a
 *        straight one.
 *
 * @param[in,out] _lower  the copy, terminated at _size; a word's may shrink.
 * @param[in]     _size   its size in bytes.
 * @param[in]     _word   1 when the token is a word, else 0.
 * @return the flags its case gives the token: D_DESC_TOKEN_CAPITAL when it
 *         begins with a capital, D_DESC_TOKEN_UPPER when it has two letters or
 *         more and every one is a capital.
 */
static uint16_t
d_internal_desc_fold(
    char*  _lower,
    size_t _size,
    int    _word
)
{
    // filled before it is read, on the reading path: not zeroed
    char     cased[4];
    uint32_t code     = 0;
    size_t   letters  = 0;
    size_t   capitals = 0;
    size_t   step = 0u;
    uint16_t flags    = 0;

    // each character: letters and capitals counted
    for (size_t i = 0; i < _size; i += step)
    {
        step  = d_desc_internal_char_at(_lower,
                                        _size,
                                        i,
                                        &code);
        const uint32_t small = d_desc_internal_lower_code(code);

        // a letter a character, not a byte: an accented capital is one
        if (d_desc_internal_letter_at(_lower,
                                      _size,
                                      i) != 0u)
        {
            ++letters;
        }

        if ( (small != code) &&
             (d_text_emoji_utf8_encode(small,
                                       cased) == step) )
        {
            ++capitals;
            memcpy(_lower + i,
                   cased,
                   step);

            // the first character a capital
            if (i == 0u)
            {
                flags |= D_DESC_TOKEN_CAPITAL;
            }
        }

        if ( (_word) &&
             (code == 0x2019u) )
        {
            _lower[i] = '\'';
            memmove(_lower + i + 1,
                    _lower + i + step,
                    _size - i - step + 1u);
            _size -= step - 1u;
            step   = 1u;
        }
    }

    // two letters or more, all capitals
    if ( (letters >= 2u) &&
         (capitals == letters) )
    {
        flags |= D_DESC_TOKEN_UPPER;
    }

    return flags;
}

/*
d_desc_internal_tokenize
  Words, numbers, marks, quoted texts and {{slots}}, each lower-cased (ASCII and
the accented capitals of Latin-1 and Œ), with whether a space came before it and
how it was capitalised; then the language's orthography undone
(d_internal_desc_undo). The session's count of contractions read more than one
way starts again at 0. Returns the count, _capacity + 1 when there are more, or
0 for no memory.
*/
size_t
d_desc_internal_tokenize(
    struct dj_desc*       _session,
    const char*           _text,
    size_t                _size,
    struct dj_desc_token* _out,
    size_t                _capacity
)
{
    size_t   at    = 0;
    size_t   count = 0;
    size_t   inner = 0u;
    size_t   inner_size = 0u;
    uint16_t kind = 0u;
    uint16_t flags = 0;
    char*    lower = NULL;

    // which contractions read more than one way: counted afresh
    _session->ambiguous = 0;

    // each token, and the spaces between them
    while (at < _size)
    {
        size_t width = d_desc_internal_space_at(_text,
                                                _size,
                                                at,
                                                NULL);

        // a space before the next token
        if (width != 0u)
        {
            flags |= D_DESC_TOKEN_SPACE;
            at    += width;

            continue;
        }

        if (count >= _capacity)
        {
            return _capacity + 1u;
        }

        kind  = 0;
        width = d_internal_desc_scan(_session->language,
                                     _text,
                                     _size,
                                     at,
                                     &kind,
                                     &flags,
                                     &inner,
                                     &inner_size);

        // quoted text and slots keep what is inside the marks, as written
        if ( (kind == D_DESC_TOKEN_TEXT) ||
             (kind == D_DESC_TOKEN_SLOT) )
        {
            lower = d_desc_internal_arena_text(_session->scratch,
                                               _text + inner,
                                               inner_size);
        }
        else
        {
            lower = d_desc_internal_arena_text(_session->scratch,
                                               _text + at,
                                               width);

            if (lower != NULL)
            {
                flags |= d_internal_desc_fold(lower,
                                              width,
                                              kind == D_DESC_TOKEN_WORD);
            }
        }

        // no memory for the token's text
        if (lower == NULL)
        {
            return 0;
        }

        _out[count].start  = (uint32_t)at;
        _out[count].size   = (uint32_t)width;
        _out[count].text   = lower;
        _out[count].length = (uint32_t)strlen(lower);
        _out[count].symbol = d_desc_symbol(_session,
                                           lower,
                                           _out[count].length);
        _out[count].kind   = kind;
        _out[count].flags  = flags;
        ++count;

        count = d_internal_desc_undo(_session,
                                     _out,
                                     count,
                                     _capacity);

        if ( (count == 0u) ||
             (count > _capacity) )
        {
            return count;
        }

        at   += width;
        flags = 0;
    }

    return count;
}

/*
d_desc_internal_clitic
  The first of its lexemes that is such a pronoun, layer by layer: a form of the
nominative is a subject's, any other an object's or the subject's own.
*/
dj_desc_features
d_desc_internal_clitic(
    const struct dj_desc* _session,
    const char*           _text,
    size_t                _size,
    int                   _subject
)
{
    const struct dj_desc_language* language = _session->language;
    struct dj_desc_analysis        found[8] = { { 0 } };
    size_t                         n        = 0u;

    // each lexicon, for the word
    for (size_t l = 0u; l < _session->layer_count; ++l)
    {
        n = d_desc_lexicon_analyse(_session->layers[l],
                                   _text,
                                   _size,
                                   found,
                                   8u);

        // each word it is, for such a pronoun
        for (size_t i = 0u;
             ( (i < n) &&
               (i < 8u) );
             ++i)
        {
            const dj_desc_features have =
                d_desc_internal_form_features(language,
                                              found[i].entry,
                                              found[i].form);
            const int              nominative = D_DESC_IS(language,
                                                          have,
                                                          CASE,
                                                          NOM) ? 1 : 0;

            if ( (found[i].entry->category == D_DESC_CATEGORY_PRONOUN)  &&
                 ((found[i].entry->flags & D_DESC_FLAG_CLITIC) != 0u)   &&
                 (nominative == _subject) )
            {
                return have;
            }
        }
    }

    return 0u;
}

/**
 * @brief Whether a word stays before a verb a pronoun is put after: one of the
 *        language's ("ne", "y"), or an object's pronoun.
 *
 * @param[in] _session  the session: its language's inversion.
 * @param[in] _token    the word.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_stays_before(
    const struct dj_desc*       _session,
    const struct dj_desc_token* _token
)
{
    // each word the language says
    for (const char* const* word =
             _session->language->orthography.inversion->before;
         *word != NULL;
         ++word)
    {
        if ( (_token->kind == D_DESC_TOKEN_WORD) &&
             (strcmp(*word,
                     _token->text) == 0) )
        {
            return 1;
        }
    }

    return ( (_token->kind == D_DESC_TOKEN_WORD) &&
             (d_desc_internal_clitic(_session,
                                     _token->text,
                                     _token->length,
                                     0) != 0u) );
}

/**
 * @brief A verb's word as it is before a pronoun, taken back to what it is
 *        elsewhere: "puis" of "puis-je" to "peux" (dj_desc_inversion's
 *        turned).
 *
 * @param[in,out] _session  the session: its language, and its scratch.
 * @param[in]     _pronoun  the pronoun after it.
 * @param[in,out] _verb     the verb's word.
 * @return 0, or -1 for no memory.
 */
static int
d_internal_desc_unturn(
    struct dj_desc*             _session,
    const struct dj_desc_token* _pronoun,
    struct dj_desc_token*       _verb
)
{
    // each word written otherwise before a pronoun
    for (const char* const* turned =
             _session->language->orthography.inversion->turned;
         ( (turned != NULL) &&
           (turned[0] != NULL) );
         turned += 3)
    {
        if ( (strcmp(turned[0],
                     _verb->text) == 0) &&
             (strcmp(turned[2],
                     _pronoun->text) == 0) )
        {
            return d_internal_desc_word_token(_session,
                                              _verb,
                                              turned[1],
                                              strlen(turned[1]),
                                              _verb->start,
                                              _verb->size,
                                              _verb->flags);
        }
    }

    return 0;
}

/**
 * @brief Where a question's inversion is: the first hyphen between a word and a
 *        subject's pronoun.
 *
 * @param[in]  _session  the session.
 * @param[in]  _tokens   the tokens.
 * @param[in]  _count    how many.
 * @param[out] _pronoun  the pronoun's features; 0 for a sentence with none.
 * @return the hyphen.
 */
static size_t
d_internal_desc_inversion_at(
    const struct dj_desc*       _session,
    const struct dj_desc_token* _tokens,
    size_t                      _count,
    dj_desc_features*           _pronoun
)
{
    size_t at = 1u;

    *_pronoun = 0u;

    // each hyphen, for one a subject's pronoun is after
    while ( (_session->language->orthography.inversion != NULL)  &&
            (at + 1u < _count)                                   &&
            (*_pronoun == 0u) )
    {
        *_pronoun = ( (_tokens[at].kind == D_DESC_TOKEN_PUNCT)      &&
                      (strcmp(_tokens[at].text,
                              "-") == 0)                            &&
                      (_tokens[at - 1u].kind == D_DESC_TOKEN_WORD)  &&
                      (_tokens[at + 1u].kind == D_DESC_TOKEN_WORD) )
                        ? d_desc_internal_clitic(_session,
                                                 _tokens[at + 1u].text,
                                                 _tokens[at + 1u].length,
                                                 1)
                        : 0u;
        at       += (*_pronoun == 0u) ? 1u : 0u;
    }

    return at;
}

/*
d_desc_internal_uninvert
  The first hyphen between a word and a subject's pronoun is the question's
(d_internal_desc_inversion_at). A noun's own pronoun is a third person's.
*/
size_t
d_desc_internal_uninvert(
    struct dj_desc*             _session,
    const struct dj_desc_token* _tokens,
    size_t                      _count,
    int                         _without,
    struct dj_desc_token*       _out
)
{
    dj_desc_features pronoun = 0u;
    const size_t     at      = d_internal_desc_inversion_at(_session,
                                                            _tokens,
                                                            _count,
                                                            &pronoun);
    size_t           before  = 0u;
    size_t           n       = 0u;

    // none, or no noun's
    if ( (pronoun == 0u) ||
         ( (_without) &&
           (!D_DESC_IS(_session->language,
                       pronoun,
                       PERSON,
                       THIRD)) ) )
    {
        return 0u;
    }

    // back to the first word that stays before the verb
    before = at - 1u;

    while ( (before > 0u) &&
            (d_internal_desc_stays_before(_session,
                                          &_tokens[before - 1u])) )
    {
        --before;
    }

    // the mark first, for the hyphen, then the rest
    if (d_internal_desc_word_token(_session,
                                   &_out[n],
                                   D_INTERNAL_DESC_ASKED,
                                   sizeof(D_INTERNAL_DESC_ASKED) - 1u,
                                   _tokens[0].start,
                                   0u,
                                   _tokens[0].flags) != 0)
    {
        return 0u;
    }

    _out[n].kind = D_DESC_TOKEN_PUNCT;
    ++n;

    // each token as it was, but the hyphen and the pronoun
    for (size_t i = 0u; i < _count; ++i)
    {
        // the pronoun, before what stays before its verb
        if ( (i == before) &&
             (!_without) )
        {
            _out[n]        = _tokens[at + 1u];
            _out[n].start  = _tokens[before].start;
            _out[n].size   = 0u;
            _out[n].flags |= D_DESC_TOKEN_SUBJECT;
            ++n;
        }

        // the hyphen and the pronoun, where they were
        if ( (i == at) ||
             (i == at + 1u) )
        {
            continue;
        }

        _out[n] = _tokens[i];

        // the verb's word as it is elsewhere; the sentence's last, it spans
        // the hyphen and the pronoun it ended with
        if ( (i + 1u == at) &&
             (d_internal_desc_unturn(_session,
                                     &_tokens[at + 1u],
                                     &_out[n]) != 0) )
        {
            return 0u;
        }

        _out[n].size = ( (i + 1u == at) &&
                         (at + 2u == _count) )
                           ? _tokens[at + 1u].start + _tokens[at + 1u].size -
                                 _out[n].start
                           : _out[n].size;
        ++n;
    }

    return n;
}
