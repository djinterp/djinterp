/*******************************************************************************
* djinterp [c][desc]                                                 desc_text.c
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
* path:      /src/djinterp/c/desc/desc_text.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.01
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <string.h>  // memcpy, memmove, memset, strcspn
// djinterp
#include "../../../../inc/djinterp/modules/parse/c/source/source_reader.h"
#include "../../../../inc/djinterp/c/text/symbol/emoji/emoji.h"


//==============================================================================
// 1.  THE ARENA
//==============================================================================

/*
d_desc_arena_get
  _size bytes from the arena, zeroed, at its default alignment; a request
for none takes one, so that NULL means only that the arena could not meet it.
*/
void*
d_desc_arena_get(
    struct dj_arena* _arena,
    size_t           _size
)
{
    void* at;

    at = d_arena_allocate(_arena, (_size != 0u) ? _size : 1u, 0);

    if (at != NULL)
    {
        memset(at, 0, (_size != 0u) ? _size : 1u);
    }

    return at;
}

/*
d_desc_arena_text
  A copy of the _size bytes at _text, terminated; NULL when the arena could
not meet it.
*/
char*
d_desc_arena_text(
    struct dj_arena* _arena,
    const char*      _text,
    size_t           _size
)
{
    char* out;

    out = (char*)d_arena_allocate(_arena, _size + 1u, 1);

    if (out != NULL)
    {
        if (_size != 0u)
        {
            memcpy(out, _text, _size);
        }

        out[_size] = '\0';
    }

    return out;
}


//==============================================================================
// 2.  LETTERS, DISTANCE AND HASHING
//==============================================================================

// what is not a letter beyond ASCII: controls, spaces, marks and signs; every
// other code point is one, a combining accent included, so that an "e" and
// its U+0301 are one "é"
static const uint32_t d_internal_desc_not_letters[][2] =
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
d_desc_char_at
  The bytes of the character at _text[_at], and its code point in *_code
(when _code is not NULL), as djinterp's d_source_utf8_decode reads UTF-8: a
byte that begins no well-formed sequence (a stray continuation byte, an
overlong form, a surrogate, a sequence cut short) is one character,
D_DESC_NOT_UTF8, so that every walk over a text moves; 0 past the end.
*/
size_t
d_desc_char_at(
    const char* _text,
    size_t      _size,
    size_t      _at,
    uint32_t*   _code
)
{
    uint32_t c = D_DESC_NOT_UTF8;
    size_t   n;

    if (_at >= _size)
    {
        return 0u;
    }

    n = d_source_utf8_decode(_text + _at, _size - _at, &c);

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
d_desc_char_before
  Where the character before _text[_at] begins, as d_desc_char_at walks
forward: back over at most three continuation bytes to a lead whose sequence
ends at _at, or one byte back when there is none; 0 at the start.
*/
size_t
d_desc_char_before(
    const char* _text,
    size_t      _at
)
{
    uint32_t c;
    size_t   j;

    if (_at == 0u)
    {
        return 0u;
    }

    j = _at - 1u;

    while ( (j != 0u) && (_at - j < 4u) &&
            (((unsigned char)_text[j] & 0xC0u) == 0x80u) )
    {
        --j;
    }

    return (d_source_utf8_decode(_text + j, _at - j, &c) == _at - j)
               ? j : _at - 1u;
}

/*
d_desc_letter_at
  The length of the letter at _text[_at]: 1 for an ASCII letter or '_', its
sequence's for one beyond ASCII; 0 for a digit, a space, a mark, a sign, and
for bytes that are not UTF-8.
*/
size_t
d_desc_letter_at(
    const char* _text,
    size_t      _size,
    size_t      _at
)
{
    uint32_t c = 0;
    size_t   n = d_desc_char_at(_text, _size, _at, &c);
    size_t   i;

    if (n == 0u)
    {
        return 0u;
    }

    if (c < 0x80u)
    {
        return ( ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) ||
                 (c == '_') ) ? 1u : 0u;
    }

    for (i = 0; i < sizeof(d_internal_desc_not_letters) /
                    sizeof(d_internal_desc_not_letters[0]); ++i)
    {
        if ( (c >= d_internal_desc_not_letters[i][0]) &&
             (c <= d_internal_desc_not_letters[i][1]) )
        {
            return 0u;
        }
    }

    return n;
}

/*
d_desc_space_at
  The length of the space at _text[_at], 0 for none: ASCII's (a space, a tab,
a line's end) and Unicode's, no-break and narrow ones among them.
D_DESC_SPACE_SHOWN is set in *_kind for one that shows between two
words, as a group separator may; the zero-width space, the byte order mark
and the line and paragraph separators do not.
*/
size_t
d_desc_space_at(
    const char* _text,
    size_t      _size,
    size_t      _at,
    unsigned*   _kind
)
{
    uint32_t c = 0;
    size_t   n = d_desc_char_at(_text, _size, _at, &c);
    unsigned kind;

    if (n == 0u)
    {
        return 0u;
    }

    if ( (c == ' ') || (c == 0x00A0u) || (c == 0x1680u) ||
         ((c >= 0x2000u) && (c <= 0x200Au)) || (c == 0x202Fu) ||
         (c == 0x205Fu) || (c == 0x3000u) )
    {
        kind = D_DESC_SPACE_SHOWN;
    }
    else if ( (c == '\t') || (c == '\r') || (c == '\n') || (c == 0x200Bu) ||
              (c == 0x2028u) || (c == 0x2029u) || (c == 0xFEFFu) )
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
d_desc_group_at
  The length of a group separator at _text[_at], 0 for none: the pack's own,
or, where the pack's is a space (French's U+202F), any space that shows, as
"1 234", "1\u00A0234" and "1\u202F234" are all written.
*/
size_t
d_desc_group_at(
    const char* _text,
    size_t      _size,
    size_t      _at,
    const char* _group
)
{
    size_t   n = (_group != NULL) ? strlen(_group) : 0u;
    size_t   w;
    unsigned kind = 0u;

    if (n == 0u)
    {
        return 0u;
    }

    if ( (_at + n <= _size) && (memcmp(_text + _at, _group, n) == 0) )
    {
        return n;
    }

    if ( (d_desc_space_at(_group, n, 0, &kind) != n) ||
         !(kind & D_DESC_SPACE_SHOWN) )
    {
        return 0u;
    }

    kind = 0u;
    w    = d_desc_space_at(_text, _size, _at, &kind);

    return (kind & D_DESC_SPACE_SHOWN) ? w : 0u;
}

/*
d_desc_lower_code, d_desc_upper_code
  A code point's lower and upper case, for the letters desc cases: ASCII's,
Latin-1's (A grave to thorn and a grave to thorn, but for the signs U+00D7
and U+00F7) and the ligature oe (U+0152, U+0153). Any other code point is its
own; each case of these is as long in UTF-8 as the other.
*/
uint32_t
d_desc_lower_code(
    uint32_t _code
)
{
    if ( ((_code >= 'A') && (_code <= 'Z')) ||
         ((_code >= 0x00C0u) && (_code <= 0x00DEu) && (_code != 0x00D7u)) )
    {
        return _code + 0x20u;
    }

    return (_code == 0x0152u) ? 0x0153u : _code;
}

uint32_t
d_desc_upper_code(
    uint32_t _code
)
{
    if ( ((_code >= 'a') && (_code <= 'z')) ||
         ((_code >= 0x00E0u) && (_code <= 0x00FEu) && (_code != 0x00F7u)) )
    {
        return _code - 0x20u;
    }

    return (_code == 0x0153u) ? 0x0152u : _code;
}

char
d_desc_lower(
    char _c
)
{
    return ( (_c >= 'A') && (_c <= 'Z') ) ? (char)(_c - 'A' + 'a') : _c;
}

/*
d_desc_fold
  The _size bytes at _text written to _out lower-cased, a character at a
time, as d_desc_lower_code cases: each character as long as before, so
_out may be _text and is _size bytes; a byte that is not UTF-8 is kept.
*/
void
d_desc_fold(
    const char* _text,
    size_t      _size,
    char*       _out
)
{
    char     cased[4];
    uint32_t code = 0;
    size_t   i    = 0;
    size_t   n;

    while (i < _size)
    {
        n = d_desc_char_at(_text, _size, i, &code);

        if (d_text_emoji_utf8_encode(d_desc_lower_code(code), cased) == n)
        {
            memcpy(_out + i, cased, n);
        }
        else if (_out != _text)
        {
            memcpy(_out + i, _text + i, n);
        }

        i += n;
    }

    return;
}

// a character as a word's comparison sees it: its code point lower-cased,
// and a byte that is not UTF-8 past Unicode, as itself, so that two such
// bytes are the same only when they are
static uint32_t
d_internal_desc_compared(
    const char* _text,
    size_t      _size,
    size_t      _at,
    size_t*     _width
)
{
    uint32_t code = 0;

    *_width = d_desc_char_at(_text, _size, _at, &code);

    return ( (*_width == 1u) && (code == D_DESC_NOT_UTF8) )
               ? 0x110000u + (unsigned char)_text[_at]
               : d_desc_lower_code(code);
}

/*
d_desc_same_word
  Whether two terminated words are one word, case ignored as
d_desc_lower_code cases.
*/
int
d_desc_same_word(
    const char* _a,
    const char* _b
)
{
    size_t a_size = strlen(_a);
    size_t b_size = strlen(_b);
    size_t i      = 0;
    size_t j      = 0;
    size_t n;
    size_t m;

    while ( (i < a_size) && (j < b_size) )
    {
        if (d_internal_desc_compared(_a, a_size, i, &n) !=
            d_internal_desc_compared(_b, b_size, j, &m))
        {
            return 0;
        }

        i += n;
        j += m;
    }

    return ( (i == a_size) && (j == b_size) ) ? 1 : 0;
}

// a word's characters as d_internal_desc_compared sees them, at most 64;
// how many, or 65 when there are more
static size_t
d_internal_desc_characters(
    const char* _text,
    size_t      _size,
    uint32_t*   _out
)
{
    size_t i = 0;
    size_t n = 0;
    size_t w;

    while (i < _size)
    {
        if (n == 64u)
        {
            return 65u;
        }

        _out[n++] = d_internal_desc_compared(_text, _size, i, &w);
        i        += w;
    }

    return n;
}

/*
d_desc_distance
  Optimal string alignment over characters, not bytes: insertions,
deletions, substitutions and swaps of neighbours, each one edit, case ignored
as d_desc_lower_code cases. Stops early, returning _most + 1, once every
alignment is past _most; a word of more than 64 characters is past it.
*/
unsigned
d_desc_distance(
    const char* _a,
    size_t      _a_size,
    const char* _b,
    size_t      _b_size,
    unsigned    _most
)
{
    uint32_t  a[64];
    uint32_t  b[64];
    unsigned  rows[3][65];
    unsigned* two;
    unsigned* one;
    unsigned* now;
    unsigned* swap;
    size_t    a_count = d_internal_desc_characters(_a, _a_size, a);
    size_t    b_count = d_internal_desc_characters(_b, _b_size, b);
    size_t    i;
    size_t    j;
    unsigned  best;
    unsigned  cost;
    unsigned  v;

    if ( (a_count > 64u) || (b_count > 64u) ||
         ( ((a_count > b_count) ? a_count - b_count : b_count - a_count) >
           _most ) )
    {
        return _most + 1u;
    }

    two = rows[0];
    one = rows[1];
    now = rows[2];

    for (j = 0; j <= b_count; ++j)
    {
        one[j] = (unsigned)j;
    }

    for (i = 1; i <= a_count; ++i)
    {
        now[0] = (unsigned)i;
        best   = now[0];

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

            if ( (i > 1) && (j > 1) && (a[i - 1] == b[j - 2]) &&
                 (a[i - 2] == b[j - 1]) && (two[j - 2] + 1u < v) )
            {
                v = two[j - 2] + 1u;
            }

            now[j] = v;

            if (v < best)
            {
                best = v;
            }
        }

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

uint64_t
d_desc_fnv(
    const char* _text,
    size_t      _size,
    uint64_t    _hash
)
{
    size_t i;

    for (i = 0; i < _size; ++i)
    {
        _hash ^= (unsigned char)_text[i];
        _hash *= 0x100000001B3ull;
    }

    return _hash;
}


//==============================================================================
// 3.  NUMBERS IN DIGITS
//==============================================================================

static int
d_internal_desc_digit(
    char _c
)
{
    return ( (_c >= '0') && (_c <= '9') ) ? 1 : 0;
}

// the length of a sign at _text[_at]: '-', or the minus sign U+2212; 0 for
// none
static size_t
d_internal_desc_minus(
    const char* _text,
    size_t      _size,
    size_t      _at
)
{
    uint32_t c = 0;
    size_t   n = d_desc_char_at(_text, _size, _at, &c);

    return ( (c == '-') || (c == 0x2212u) ) ? n : 0u;
}

// the length of a separator at _text[_at], or 0 when it is not there
static size_t
d_internal_desc_at(
    const char* _text,
    size_t      _size,
    size_t      _at,
    const char* _separator
)
{
    size_t n = (_separator != NULL) ? strlen(_separator) : 0u;

    return ( (n != 0u) && (_at + n <= _size) &&
             (memcmp(_text + _at, _separator, n) == 0) ) ? n : 0u;
}

/*
d_desc_number_digits
  Reads "28", "1,234", "22.692", "-3" or "0.5" whole into an exact number;
a group separator only between groups of three. 0 when read, -1 when the
text is not such a number or has more than 18 digits.
*/
int
d_desc_number_digits(
    const char*              _text,
    size_t                   _size,
    const char*              _group,
    const char*              _decimal,
    struct dj_desc_number*   _out
)
{
    size_t  i        = 0;
    size_t  at_group;
    size_t  at_decimal;
    int     negative = 0;
    int     count    = 0;
    int     run      = 0;
    int     grouped  = 0;
    int     fraction = 0;
    int     places   = 0;
    int64_t digits   = 0;

    // a sign: '-', or the minus sign U+2212
    if (d_internal_desc_minus(_text, _size, i) != 0u)
    {
        negative = 1;
        i       += d_internal_desc_minus(_text, _size, i);
    }

    if ( (i >= _size) || !d_internal_desc_digit(_text[i]) )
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

        at_group   = d_desc_group_at(_text, _size, i, _group);
        at_decimal = d_internal_desc_at(_text, _size, i, _decimal);

        if ( (at_group != 0u) && !fraction &&
             ((grouped == 0) ? (run <= 3) : (run == 3)) )
        {
            grouped = 1;
            run     = 0;
            i      += at_group - 1u;

            continue;
        }

        if ( (at_decimal != 0u) && !fraction &&
             (i + at_decimal < _size) &&
             d_internal_desc_digit(_text[i + at_decimal]) &&
             ((grouped == 0) || (run == 3)) )
        {
            fraction = 1;
            i       += at_decimal - 1u;

            continue;
        }

        return -1;
    }

    if ( grouped && !fraction && (run != 3) )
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
d_desc_number_integer
  The number as an integer, when it is one: 0, else -1.
*/
int
d_desc_number_integer(
    const struct dj_desc_number*   _value,
    int64_t*                       _out
)
{
    int64_t v = _value->digits;
    int     e = _value->exponent;

    for (; e < 0; ++e)
    {
        if ((v % 10) != 0)
        {
            return -1;
        }

        v /= 10;
    }

    for (; e > 0; --e)
    {
        if ( (v > INT64_MAX / 10) || (v < INT64_MIN / 10) )
        {
            return -1;
        }

        v *= 10;
    }

    *_out = v;

    return 0;
}

static void
d_internal_desc_put(
    char*   _out,
    size_t  _capacity,
    size_t* _at,
    char    _c
)
{
    if (*_at + 1u < _capacity)
    {
        _out[*_at] = _c;
    }

    ++*_at;

    return;
}

static void
d_internal_desc_put_all(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text
)
{
    for (; (_text != NULL) && (*_text != '\0'); ++_text)
    {
        d_internal_desc_put(_out, _capacity, _at, *_text);
    }

    return;
}

// whether a word after digits is one of the language's ordinal suffixes
static int
d_internal_desc_is_ordinal(
    const struct dj_desc_language*   _language,
    const char*                      _text,
    size_t                           _size
)
{
    const char* const* suffix;
    size_t             i;

    for (suffix = _language->orthography.ordinals;
         (suffix != NULL) && (*suffix != NULL); ++suffix)
    {
        if (strlen(*suffix) != _size)
        {
            continue;
        }

        for (i = 0; (i < _size) && (d_desc_lower(_text[i]) == (*suffix)[i]);
             ++i)
        {
        }

        if (i == _size)
        {
            return 1;
        }
    }

    return 0;
}

/*
d_desc_ordinal_suffix
  The length of the language's ordinal suffix a number's token ends with:
"21st" 2, French's "2e" 1; 0 for none.
*/
size_t
d_desc_ordinal_suffix(
    const struct dj_desc_language*   _language,
    const char*                      _text,
    size_t                           _size
)
{
    size_t k = _size;
    size_t j;

    // back over the letters the token ends with, a character at a time
    while (k != 0u)
    {
        j = d_desc_char_before(_text, k);

        if (d_desc_letter_at(_text, _size, j) != k - j)
        {
            break;
        }

        k = j;
    }

    return d_internal_desc_is_ordinal(_language, _text + k, _size - k)
               ? _size - k : 0u;
}

/*
d_desc_number_write_digits
  Writes an exact number in digits, its integer part grouped when _groups is
1 (from 1,000) or 2 (from 10,000), and every digit its exponent keeps:
22692 x 10^-3 is "22.692".
*/
size_t
d_desc_number_write_digits(
    const struct dj_desc_number*   _value,
    const char*                    _group,
    const char*                    _decimal,
    unsigned                       _groups,
    char*                          _out,
    size_t                         _capacity
)
{
    char     all[24];
    char     whole[96];
    char     part[64];
    size_t   n_all   = 0;
    size_t   n_whole = 0;
    size_t   n_part  = 0;
    size_t   at      = 0;
    size_t   i;
    size_t   places;
    uint64_t magnitude;

    magnitude = (_value->digits < 0)
                    ? (uint64_t)0 - (uint64_t)_value->digits
                    : (uint64_t)_value->digits;

    do
    {
        all[n_all++] = (char)('0' + (int)(magnitude % 10u));
        magnitude /= 10u;
    } while (magnitude != 0u);

    // all[] is backwards; whole and part are written forwards
    if (_value->exponent >= 0)
    {
        for (i = 0; i < n_all; ++i)
        {
            whole[n_whole++] = all[n_all - 1u - i];
        }

        for (i = 0; (i < (size_t)_value->exponent) && (n_whole < 90u); ++i)
        {
            whole[n_whole++] = '0';
        }
    }
    else
    {
        places = (size_t)(-(int)_value->exponent);

        if (places > 60u)
        {
            places = 60u;
        }

        if (n_all <= places)
        {
            whole[n_whole++] = '0';

            for (i = n_all; i < places; ++i)
            {
                part[n_part++] = '0';
            }

            for (i = 0; i < n_all; ++i)
            {
                part[n_part++] = all[n_all - 1u - i];
            }
        }
        else
        {
            for (i = 0; i < n_all - places; ++i)
            {
                whole[n_whole++] = all[n_all - 1u - i];
            }

            for (i = n_all - places; i < n_all; ++i)
            {
                part[n_part++] = all[n_all - 1u - i];
            }
        }
    }

    if (_value->digits < 0)
    {
        d_internal_desc_put(_out, _capacity, &at, '-');
    }

    for (i = 0; i < n_whole; ++i)
    {
        if ( (i != 0u) && (_groups != 0u) &&
             (n_whole >= ((_groups == 1u) ? 4u : 5u)) &&
             ((n_whole - i) % 3u == 0u) )
        {
            d_internal_desc_put_all(_out, _capacity, &at, _group);
        }

        d_internal_desc_put(_out, _capacity, &at, whole[i]);
    }

    if (n_part != 0u)
    {
        d_internal_desc_put_all(_out, _capacity, &at, _decimal);

        for (i = 0; i < n_part; ++i)
        {
            d_internal_desc_put(_out, _capacity, &at, part[i]);
        }
    }

    if (_capacity != 0u)
    {
        _out[(at < _capacity) ? at : _capacity - 1u] = '\0';
    }

    return at;
}


//==============================================================================
// 4.  THE TOKENIZER
//==============================================================================

// whether a quote mark is at _text[_at], and its length in *_width: '"', or
// the curly quotation marks U+201C and U+201D
static int
d_internal_desc_open_quote(
    const char* _text,
    size_t      _size,
    size_t      _at,
    size_t*     _width
)
{
    uint32_t c = 0;
    size_t   n = d_desc_char_at(_text, _size, _at, &c);

    if ( (c == '"') || (c == 0x201Cu) || (c == 0x201Du) )
    {
        *_width = n;

        return 1;
    }

    return 0;
}

// whether an apostrophe is at _text[_at], and its length in *_width: '\'', or
// the right single quotation mark U+2019, which is how most text writes one
static int
d_internal_desc_apostrophe(
    const char* _text,
    size_t      _size,
    size_t      _at,
    size_t*     _width
)
{
    uint32_t c = 0;
    size_t   n = d_desc_char_at(_text, _size, _at, &c);

    if ( (c == '\'') || (c == 0x2019u) )
    {
        *_width = n;

        return 1;
    }

    return 0;
}

// whether the character before _text[_at] is a letter's or a digit's last
// byte: what a sign would be glued to
static int
d_internal_desc_glued(
    const char* _text,
    size_t      _at
)
{
    size_t j = d_desc_char_before(_text, _at);

    if ( (_text[_at - 1u] >= '0') && (_text[_at - 1u] <= '9') )
    {
        return 1;
    }

    return (d_desc_letter_at(_text, _at, j) == _at - j) ? 1 : 0;
}

// whether three digits, and no fourth, start at _text[_at]
static int
d_internal_desc_three_digits(
    const char* _text,
    size_t      _size,
    size_t      _at
)
{
    size_t i;

    for (i = _at; i < _at + 3u; ++i)
    {
        if ( (i >= _size) || (_text[i] < '0') || (_text[i] > '9') )
        {
            return 0;
        }
    }

    return ( (i >= _size) || (_text[i] < '0') || (_text[i] > '9') ) ? 1 : 0;
}

static size_t
d_internal_desc_scan(
    const struct dj_desc_language*   _language,
    const char*                      _text,
    size_t                           _size,
    size_t                           _at,
    uint16_t*                        _kind,
    uint16_t*                        _flags,
    size_t*                          _inner,
    size_t*                          _inner_size
)
{
    size_t i      = _at;
    size_t w      = 0;
    size_t run    = 0;
    int    spaced = 0;
    size_t k;

    *_inner      = _at;
    *_inner_size = 0;

    // a quoted text, to its closing quote or the end
    if (d_internal_desc_open_quote(_text, _size, i, &w))
    {
        *_kind  = D_DESC_TOKEN_TEXT;
        *_inner = i + w;

        for (k = i + w; k < _size; ++k)
        {
            if (d_internal_desc_open_quote(_text, _size, k, &w))
            {
                *_inner_size = k - *_inner;

                return k + w - _at;
            }
        }

        *_inner_size = _size - *_inner;

        return _size - _at;
    }

    // a {{slot}}, braces of any depth
    if ( (i + 1u < _size) && (_text[i] == '{') && (_text[i + 1] == '{') )
    {
        while ( (i < _size) && (_text[i] == '{') )
        {
            ++i;
        }

        *_inner = i;

        while ( (i < _size) && (_text[i] != '}') )
        {
            ++i;
        }

        *_inner_size = i - *_inner;

        while ( (i < _size) && (_text[i] == '}') )
        {
            ++i;
        }

        *_kind = D_DESC_TOKEN_SLOT;

        return i - _at;
    }

    // a sign before a digit, not after a word or a number ("-3", but not
    // "a-t-il" or "3-4"), is the number's
    w = d_internal_desc_minus(_text, _size, i);

    if ( (w != 0u) && (i + w < _size) &&
         (_text[i + w] >= '0') && (_text[i + w] <= '9') &&
         ( (i == 0u) || !d_internal_desc_glued(_text, i) ) )
    {
        i += w;
    }

    // digits, groups (a ',' or '.', or the language's own separator), a
    // point; then an ordinal's suffix (the language's), or a word
    if ( (_text[i] >= '0') && (_text[i] <= '9') )
    {
        while (i < _size)
        {
            if ( (_text[i] >= '0') && (_text[i] <= '9') )
            {
                ++i;
                ++run;

                continue;
            }

            w = ( (_text[i] == ',') || (_text[i] == '.') )
                    ? 1u
                    : d_desc_group_at(_text, _size, i,
                                      _language->profile.group);

            if ( (w == 0u) || (i + w >= _size) ||
                 (_text[i + w] < '0') || (_text[i + w] > '9') )
            {
                break;
            }

            // a space between digits groups them only as groups are written:
            // three after it, at most three before the first ("3 45" is two
            // numbers, "12 345" one)
            if ( (d_desc_space_at(_text, _size, i, NULL) != 0u) &&
                 ( (spaced ? (run != 3u) : (run > 3u)) ||
                   !d_internal_desc_three_digits(_text, _size, i + w) ) )
            {
                break;
            }

            spaced = spaced || (d_desc_space_at(_text, _size, i, NULL) != 0u);
            run    = 0;
            i     += w;
        }

        *_kind = D_DESC_TOKEN_NUMBER;

        if (d_desc_letter_at(_text, _size, i) != 0u)
        {
            k = i;

            while ((w = d_desc_letter_at(_text, _size, k)) != 0u)
            {
                k += w;
            }

            if (d_internal_desc_is_ordinal(_language, _text + i, k - i))
            {
                *_flags |= D_DESC_TOKEN_ORDINAL;
            }
            else
            {
                *_kind = D_DESC_TOKEN_WORD;
            }

            i = k;
        }

        return i - _at;
    }

    // a word: letters, digits after the first, an apostrophe inside
    if ( (d_desc_letter_at(_text, _size, i) != 0u) &&
        !d_internal_desc_open_quote(_text, _size, i, &w) &&
        !d_internal_desc_apostrophe(_text, _size, i, &w))
    {
        while (i < _size)
        {
            if (d_internal_desc_open_quote(_text, _size, i, &w))
            {
                break;
            }

            if (d_internal_desc_apostrophe(_text, _size, i, &w))
            {
                // 's ends the word and is a token of its own
                if ( (i + w < _size) &&
                     (d_desc_lower(_text[i + w]) == 's') &&
                     (d_desc_letter_at(_text, _size, i + w + 1u) == 0u) )
                {
                    break;
                }

                if (d_desc_letter_at(_text, _size, i + w) != 0u)
                {
                    i += w;

                    continue;
                }

                break;
            }

            w = d_desc_letter_at(_text, _size, i);

            if ( (w != 0u) || ((_text[i] >= '0') && (_text[i] <= '9')) )
            {
                i += (w != 0u) ? w : 1u;

                continue;
            }

            break;
        }

        *_kind = D_DESC_TOKEN_WORD;

        return i - _at;
    }

    // 's, as a mark of its own
    if (d_internal_desc_apostrophe(_text, _size, i, &w) &&
        (i + w < _size) && (d_desc_lower(_text[i + w]) == 's'))
    {
        *_kind = D_DESC_TOKEN_WORD;

        return w + 1u;
    }

    *_kind = D_DESC_TOKEN_PUNCT;

    // a character of more than one byte is one mark; a byte that is not
    // UTF-8 is one of its own
    return d_desc_char_at(_text, _size, i, NULL);
}

// whether a word is in any of the session's lexicons
static int
d_internal_desc_known(
    const struct dj_desc*   _session,
    const char*             _text,
    size_t                  _size
)
{
    struct dj_desc_analysis   found;
    size_t                    l;

    for (l = 0; l < _session->layer_count; ++l)
    {
        if (d_desc_lexicon_analyse(_session->layers[l], _text, _size,
                                   &found, 1) != 0u)
        {
            return 1;
        }
    }

    return 0;
}

// a token of a word, its text the session's own
static int
d_internal_desc_word_token(
    struct dj_desc*         _session,
    struct dj_desc_token*   _out,
    const char*             _text,
    size_t                  _size,
    uint32_t                _start,
    uint32_t                _span,
    uint16_t                _flags
)
{
    char* text = d_desc_arena_text(_session->scratch, _text, _size);

    if (text == NULL)
    {
        return -1;
    }

    _out->start  = _start;
    _out->size   = _span;
    _out->text   = text;
    _out->length = (uint32_t)_size;
    _out->symbol = d_desc_symbol(_session, text, _size);
    _out->kind   = D_DESC_TOKEN_WORD;
    _out->flags  = _flags;

    return 0;
}

/*
d_internal_desc_reading
  A contraction read and never written (L30 B), the last of _count tokens:
a word ("don't"), or a word and the 's written onto it ("it" and "'s"); the
language's orthography lists each with the runs of words it is read as. The
contraction becomes the words of one of them, the first spanning it: the
first way, or, for one with more, the way the session takes for it
(_session->way), whose ways it records. Returns the count of tokens after
it, _capacity + 1 when there is no room, 0 for no memory; *_done is 1 when
it was one.
*/
static size_t
d_internal_desc_reading(
    struct dj_desc*         _session,
    struct dj_desc_token*   _out,
    size_t                  _count,
    size_t                  _capacity,
    int*                    _done
)
{
    const char* const*     r     = _session->language->orthography.readings;
    struct dj_desc_token   token = _out[_count - 1u];
    struct dj_desc_token   first;
    const char*            word;
    char                   form[64];
    size_t                 at    = _count - 1u;
    size_t                 size  = token.length;
    size_t                 n;
    size_t                 k;
    size_t                 ways;
    size_t                 pick;

    *_done = 0;

    if ( (r == NULL) || (token.length >= sizeof(form)) )
    {
        return _count;
    }

    memcpy(form, token.text, token.length);

    // the 's written onto the word before it, with no space between
    if ( (token.length == 2u) && (memcmp(token.text, "'s", 2u) == 0) &&
         (_count >= 2u) && !(token.flags & D_DESC_TOKEN_SPACE) &&
         (_out[_count - 2u].kind == D_DESC_TOKEN_WORD) &&
         (_out[_count - 2u].length + 2u < sizeof(form)) )
    {
        at   = _count - 2u;
        size = _out[at].length + 2u;
        memcpy(form, _out[at].text, _out[at].length);
        memcpy(form + _out[at].length, "'s", 2u);
    }

    for (; *r != NULL; r += ways + 2u)
    {
        for (ways = 0; r[ways + 1u] != NULL; ++ways)
        {
        }

        if ( (strlen(*r) != size) || (memcmp(*r, form, size) != 0) )
        {
            continue;
        }

        pick = 0;

        if (ways > 1u)
        {
            k = _session->ambiguous++;

            if (k < (size_t)D_CFG_DESC_CONTRACTIONS)
            {
                _session->ways[k] = (uint8_t)ways;
                pick = (_session->way[k] < ways) ? _session->way[k] : 0u;
            }
        }

        first  = _out[at];
        word   = r[1u + pick];
        k      = 0;
        *_done = 1;

        while (*word != '\0')
        {
            n = strcspn(word, " ");

            if (at + k >= _capacity)
            {
                return _capacity + 1u;
            }

            if (d_internal_desc_word_token(
                    _session, &_out[at + k], word, n,
                    (k == 0u) ? first.start : token.start + token.size,
                    (k == 0u) ? token.start + token.size - first.start : 0u,
                    (k == 0u) ? first.flags : D_DESC_TOKEN_SPACE) != 0)
            {
                return 0;
            }

            ++k;
            word += n;
            word += (*word == ' ') ? 1u : 0u;
        }

        return at + k;
    }

    return _count;
}

/*
d_internal_desc_undo
  Undoes the language's orthography on a word just read, which is the last
of _count tokens: an elided word and the one it leans on are two ("j'ai":
"j'" and "ai"); a contraction is the words it stands for ("au": "à" and
"le"); and a word no lexicon has whole that ends in an enclitic whose stem
one has is the stem and the enclitic ("estne": "est" and "-ne"). Returns
the count of tokens after it, or _capacity + 1 when there is no room.
*/
static size_t
d_internal_desc_undo(
    struct dj_desc*         _session,
    struct dj_desc_token*   _out,
    size_t                  _count,
    size_t                  _capacity
)
{
    const struct dj_desc_orthography*   o;
    struct dj_desc_token                token = _out[_count - 1u];
    const char* const*                  pair;
    const char*                         text  = token.text;
    const char*                         word;
    const char*                         space;
    size_t                              size  = token.length;
    size_t                              n;
    size_t                              k;
    uint32_t                            end;
    int                                 done;

    if (token.kind != D_DESC_TOKEN_WORD)
    {
        return _count;
    }

    // a contraction read and never written: the words it is read as
    n = d_internal_desc_reading(_session, _out, _count, _capacity, &done);

    if (done)
    {
        return n;
    }

    o = &_session->language->orthography;

    // an elision: the elided form, then the rest
    for (pair = o->elisions; (pair != NULL) && (pair[0] != NULL); pair += 2)
    {
        n = strlen(pair[0]);

        if ( (n < size) && (memcmp(text, pair[0], n) == 0) )
        {
            if (_count + 1u > _capacity)
            {
                return _capacity + 1u;
            }

            if ( (d_internal_desc_word_token(_session, &_out[_count - 1u],
                                             text, n, token.start,
                                             (uint32_t)n,
                                             token.flags) != 0) ||
                 (d_internal_desc_word_token(_session, &_out[_count],
                                             text + n, size - n,
                                             token.start + (uint32_t)n,
                                             token.size - (uint32_t)n, 0u)
                  != 0) )
            {
                return 0;
            }

            return _count + 1u;
        }
    }

    // a contraction: the words it stands for, the first spanning it
    for (pair = o->contractions; (pair != NULL) && (pair[0] != NULL);
         pair += 2)
    {
        if ( (strlen(pair[0]) != size) || (memcmp(text, pair[0], size) != 0) )
        {
            continue;
        }

        word  = pair[1];
        k     = 0;
        end   = token.start + token.size;

        while (*word != '\0')
        {
            space = strchr(word, ' ');
            n     = (space != NULL) ? (size_t)(space - word) : strlen(word);

            if (_count - 1u + k >= _capacity)
            {
                return _capacity + 1u;
            }

            if (d_internal_desc_word_token(
                    _session, &_out[_count - 1u + k], word, n,
                    (k == 0u) ? token.start : end,
                    (k == 0u) ? token.size : 0u,
                    (k == 0u) ? token.flags : D_DESC_TOKEN_SPACE) != 0)
            {
                return 0;
            }

            ++k;
            word += n;

            while (*word == ' ')
            {
                ++word;
            }
        }

        return _count - 1u + k;
    }

    // an enclitic on a word unknown whole, its stem known
    for (pair = o->enclitics; (pair != NULL) && (*pair != NULL); ++pair)
    {
        n = strlen(*pair);

        if ( (n >= size) || (memcmp(text + size - n, *pair, n) != 0) ||
             d_internal_desc_known(_session, text, size) ||
             !d_internal_desc_known(_session, text, size - n) )
        {
            continue;
        }

        if (_count + 1u > _capacity)
        {
            return _capacity + 1u;
        }

        {
            char enclitic[32];

            if (n + 2u > sizeof(enclitic))
            {
                continue;
            }

            enclitic[0] = '-';
            memcpy(enclitic + 1, *pair, n);
            enclitic[n + 1u] = '\0';

            if ( (d_internal_desc_word_token(_session, &_out[_count - 1u],
                                             text, size - n, token.start,
                                             token.size - (uint32_t)n,
                                             token.flags) != 0) ||
                 (d_internal_desc_word_token(_session, &_out[_count],
                                             enclitic, n + 1u,
                                             token.start + token.size -
                                             (uint32_t)n, (uint32_t)n, 0u)
                  != 0) )
            {
                return 0;
            }
        }

        return _count + 1u;
    }

    return _count;
}

/*
d_internal_desc_fold
  Makes a token's copy small in place, a character at a time: each capital
desc cases (d_desc_lower_code) becomes its small letter, as long in
UTF-8; and in a word, a curly apostrophe becomes a straight one. Returns the
flags its case gives the token: D_DESC_TOKEN_CAPITAL when it begins with a
capital, D_DESC_TOKEN_UPPER when it has two letters or more and every one
is a capital. _lower is terminated at _size.
*/
static uint16_t
d_internal_desc_fold(
    char*  _lower,
    size_t _size,
    int    _word
)
{
    char     cased[4];
    uint32_t code     = 0;
    uint32_t small;
    size_t   letters  = 0;
    size_t   capitals = 0;
    size_t   step;
    size_t   i;
    uint16_t flags    = 0;

    for (i = 0; i < _size; i += step)
    {
        step  = d_desc_char_at(_lower, _size, i, &code);
        small = d_desc_lower_code(code);

        // a letter a character, not a byte: an accented capital is one
        if (d_desc_letter_at(_lower, _size, i) != 0u)
        {
            ++letters;
        }

        if ( (small != code) &&
             (d_text_emoji_utf8_encode(small, cased) == step) )
        {
            ++capitals;
            memcpy(_lower + i, cased, step);

            if (i == 0u)
            {
                flags |= D_DESC_TOKEN_CAPITAL;
            }
        }

        if ( _word && (code == 0x2019u) )
        {
            _lower[i] = '\'';
            memmove(_lower + i + 1, _lower + i + step, _size - i - step + 1u);
            _size -= step - 1u;
            step   = 1u;
        }
    }

    if ( (letters >= 2u) && (capitals == letters) )
    {
        flags |= D_DESC_TOKEN_UPPER;
    }

    return flags;
}

/*
d_desc_tokenize
  Words, numbers, marks, quoted texts and {{slots}}, each lower-cased (ASCII
and the accented capitals of Latin-1 and Œ), with whether a space came
before it and how it was capitalised; then the language's orthography
undone (d_internal_desc_undo). Returns the count, _capacity + 1 when
there are more, or 0 for no memory.
*/
size_t
d_desc_tokenize(
    struct dj_desc*         _session,
    const char*             _text,
    size_t                  _size,
    struct dj_desc_token*   _out,
    size_t                  _capacity
)
{
    size_t   at    = 0;
    size_t   count = 0;
    size_t   width;
    size_t   inner;
    size_t   inner_size;
    uint16_t kind;
    uint16_t flags = 0;
    char*    lower;

    // which contractions read more than one way: counted afresh
    _session->ambiguous = 0;

    while (at < _size)
    {
        width = d_desc_space_at(_text, _size, at, NULL);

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
        width = d_internal_desc_scan(_session->language, _text, _size, at,
                                     &kind, &flags, &inner, &inner_size);

        if ( (kind == D_DESC_TOKEN_TEXT) || (kind == D_DESC_TOKEN_SLOT) )
        {
            lower = d_desc_arena_text(_session->scratch, _text + inner,
                                      inner_size);
        }
        else
        {
            lower = d_desc_arena_text(_session->scratch, _text + at, width);

            if (lower != NULL)
            {
                flags |= d_internal_desc_fold(lower, width,
                                              kind == D_DESC_TOKEN_WORD);
            }
        }

        if (lower == NULL)
        {
            return 0;
        }

        _out[count].start  = (uint32_t)at;
        _out[count].size   = (uint32_t)width;
        _out[count].text   = lower;
        _out[count].length = (uint32_t)strlen(lower);
        _out[count].symbol = d_desc_symbol(_session, lower,
                                           _out[count].length);
        _out[count].kind   = kind;
        _out[count].flags  = flags;
        ++count;

        count = d_internal_desc_undo(_session, _out, count, _capacity);

        if ( (count == 0u) || (count > _capacity) )
        {
            return count;
        }

        at   += width;
        flags = 0;
    }

    return count;
}
