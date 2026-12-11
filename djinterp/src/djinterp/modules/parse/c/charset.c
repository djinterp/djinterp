/*******************************************************************************
* djinterp [parse]                                                     charset.c
*
*   Definitions for the non-inline declarations in charset.h.
*
*
* path:      /src/djinterp/modules/parse/c/charset.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.07
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parse/c/charset.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memset, memcmp


/*
d_parse_charset_clear
  One memset of the bitmap to zero bytes.
*/
void
d_parse_charset_clear(
    struct dj_parse_charset* _set
)
{
    // nothing to clear
    if (!_set)
    {
        return;
    }

    memset(_set->bits,
           0,
           sizeof(_set->bits));

    return;
}

/*
d_parse_charset_fill
  One memset of the bitmap to 0xFF, which sets all 256 bits.
*/
void
d_parse_charset_fill(
    struct dj_parse_charset* _set
)
{
    // nothing to fill
    if (!_set)
    {
        return;
    }

    memset(_set->bits,
           0xFF,
           sizeof(_set->bits));

    return;
}

/*
d_parse_charset_add_range
  A reversed range is normalised rather than rejected, because `[z-a]` in a
grammar is a typo the frontend should diagnose, not a condition this level
should have an opinion about.
*/
void
d_parse_charset_add_range(
    struct dj_parse_charset* _set,
    unsigned char            _low,
    unsigned char            _high
)
{
    // nothing to add to
    if (!_set)
    {
        return;
    }

    const unsigned first = (_low <= _high) ? _low : _high;
    const unsigned last  = (_low <= _high) ? _high : _low;

    // walk the range inclusively; `last` may be 255, so the counter is wider
    for (unsigned value = first; value <= last; value++)
    {
        d_parse_charset_add(_set,
                            (unsigned char)value);
    }

    return;
}

/*
d_parse_charset_negate
  Complements the bitmap in place, a byte at a time.
*/
void
d_parse_charset_negate(
    struct dj_parse_charset* _set
)
{
    // nothing to negate
    if (!_set)
    {
        return;
    }

    // flip every bit
    for (uint32_t index = 0u; index < D_PARSE_CHARSET_BYTES; index++)
    {
        _set->bits[index] = (uint8_t)~_set->bits[index];
    }

    return;
}

/*
d_parse_charset_unite
  ORs `_other` into `_set` a byte at a time. Each byte of `_other` is read
before the same byte of `_set` is written, so passing one set as both is safe
and leaves it unchanged.
*/
void
d_parse_charset_unite(
    struct dj_parse_charset*       _set,
    const struct dj_parse_charset* _other
)
{
    // nothing to unite
    if ( (!_set) ||
         (!_other) )
    {
        return;
    }

    // every bit of either set
    for (uint32_t index = 0u; index < D_PARSE_CHARSET_BYTES; index++)
    {
        _set->bits[index] |= _other->bits[index];
    }

    return;
}

/*
d_parse_charset_intersect
  ANDs `_other` into `_set` a byte at a time. Each byte of `_other` is read
before the same byte of `_set` is written, so passing one set as both is safe
and leaves it unchanged.
*/
void
d_parse_charset_intersect(
    struct dj_parse_charset*       _set,
    const struct dj_parse_charset* _other
)
{
    // nothing to intersect
    if ( (!_set) ||
         (!_other) )
    {
        return;
    }

    // only the bits both sets have
    for (uint32_t index = 0u; index < D_PARSE_CHARSET_BYTES; index++)
    {
        _set->bits[index] &= _other->bits[index];
    }

    return;
}

/*
d_parse_charset_subtract
  Clears in `_set` each bit `_other` has, a byte at a time. Each byte of
`_other` is read before the same byte of `_set` is written, so passing one set
as both is safe and empties it.
*/
void
d_parse_charset_subtract(
    struct dj_parse_charset*       _set,
    const struct dj_parse_charset* _other
)
{
    // nothing to subtract
    if ( (!_set) ||
         (!_other) )
    {
        return;
    }

    // drop every bit the other set has
    for (uint32_t index = 0u; index < D_PARSE_CHARSET_BYTES; index++)
    {
        _set->bits[index] &= (uint8_t)~_other->bits[index];
    }

    return;
}

/*
d_parse_charset_equal
  Because a set is its bits and nothing else, this is the equality the intern
pool uses - which is what makes two spellings of one class share an entry.
*/
int
d_parse_charset_equal(
    const struct dj_parse_charset* _set,
    const struct dj_parse_charset* _other
)
{
    // a set equals itself, NULL included
    if (_set == _other)
    {
        return 1;
    }

    // a set never equals a missing one
    if ( (!_set) ||
         (!_other) )
    {
        return 0;
    }

    return (memcmp(_set->bits,
                   _other->bits,
                   D_PARSE_CHARSET_BYTES) == 0)
           ? 1
           : 0;
}

/*
d_parse_charset_disjoint
  This is the first-set test an ordered choice needs before its alternatives may
be compiled as a dispatch rather than as a cascade, so it is the cheap
sufficient condition for that transform.
*/
int
d_parse_charset_disjoint(
    const struct dj_parse_charset* _set,
    const struct dj_parse_charset* _other
)
{
    // a missing set shares nothing
    if ( (!_set) ||
         (!_other) )
    {
        return 1;
    }

    // any byte with a bit in both is an overlap
    for (uint32_t index = 0u; index < D_PARSE_CHARSET_BYTES; index++)
    {
        // a shared member: not disjoint
        if ((_set->bits[index] & _other->bits[index]) != 0u)
        {
            return 0;
        }
    }

    return 1;
}

/*
d_parse_charset_count
  Density decides an encoding: a handful of members compiles to compares, a
crowd to a table. This is that measurement.
*/
uint32_t
d_parse_charset_count(
    const struct dj_parse_charset* _set
)
{
    // a missing set has no members
    if (!_set)
    {
        return 0u;
    }

    uint32_t total = 0u;

    // count bits a byte at a time; the table is small enough to stay hot and
    // avoids depending on a popcount builtin this framework does not require
    static const uint8_t nibble[16] =
    {
        0u, 1u, 1u, 2u, 1u, 2u, 2u, 3u, 1u, 2u, 2u, 3u, 2u, 3u, 3u, 4u
    };

    // sum the members' bits, a nibble at a time
    for (uint32_t index = 0u; index < D_PARSE_CHARSET_BYTES; index++)
    {
        const uint8_t byte = _set->bits[index];

        total += nibble[byte & 0x0Fu];
        total += nibble[(byte >> 4) & 0x0Fu];
    }

    return total;
}

/*
d_parse_charset_range
  A set that passes this compiles to two compares - `c - low <= high - low`
after the usual trick - instead of a table load, which is the single biggest
per-class win available to a code generator. The empty set is not a range.
*/
int
d_parse_charset_range(
    const struct dj_parse_charset* _set,
    unsigned char*                 _low,
    unsigned char*                 _high
)
{
    // a missing set is no range
    if (!_set)
    {
        return 0;
    }

    int first = -1;
    int last  = -1;

    // find the extent of the members, and reject the moment a gap appears
    // inside it
    for (unsigned value = 0u; value < D_PARSE_CHARSET_VALUES; value++)
    {
        // each member extends the run, or breaks it
        if (d_parse_charset_test(_set,
                                 (unsigned char)value))
        {
            // a member after a gap means more than one run
            if ( (last >= 0) &&
                 ((int)value != (last + 1)) )
            {
                return 0;
            }

            // the first member found starts the run
            if (first < 0)
            {
                first = (int)value;
            }

            last = (int)value;
        }
    }

    // the empty set is not a range, and has no bounds to report
    if (first < 0)
    {
        return 0;
    }

    // the low bound, where the caller asked for it
    if (_low)
    {
        *_low = (unsigned char)first;
    }

    // the high bound, where the caller asked for it
    if (_high)
    {
        *_high = (unsigned char)last;
    }

    return 1;
}

/*
d_parse_charset_parse
  A leading `^` negates. `a-z` is a range; a `-` first, last, or after a range
is a literal. A backslash escapes the next character and understands the usual
\n \r \t \0 \\ spellings. Anything else stands for itself, so this level makes
no judgement about what a grammar may write.
*/
int
d_parse_charset_parse(
    struct dj_parse_charset* _set,
    const char*              _spec
)
{
    // refuse a missing set or specification
    if ( (!_set) ||
         (!_spec) )
    {
        return -1;
    }

    d_parse_charset_clear(_set);

    const char* cursor = _spec;
    int         negate = 0;

    // a leading caret negates the whole set, as in every class notation
    if (*cursor == '^')
    {
        negate = 1;
        cursor++;
    }

    // read each character, or range, of the specification
    while (*cursor != '\0')
    {
        unsigned char low = (unsigned char)*cursor;

        // an escape stands for the character it names, never for notation
        if (*cursor == '\\')
        {
            cursor++;

            // a backslash at the end escapes nothing
            if (*cursor == '\0')
            {
                return -1;
            }

            // the escapes the notation knows, and any other character as itself
            switch (*cursor)
            {
                case 'n': low = (unsigned char)'\n'; break;
                case 'r': low = (unsigned char)'\r'; break;
                case 't': low = (unsigned char)'\t'; break;
                case '0': low = (unsigned char)'\0'; break;
                default:  low = (unsigned char)*cursor; break;
            }
        }

        cursor++;

        // a hyphen forms a range only when a character follows it
        if ( (*cursor == '-') &&
             (*(cursor + 1) != '\0') )
        {
            cursor++;

            unsigned char high = (unsigned char)*cursor;

            // a range's high end may be escaped too
            if (*cursor == '\\')
            {
                cursor++;

                // a backslash at the end escapes nothing
                if (*cursor == '\0')
                {
                    return -1;
                }

                // the escapes the notation knows, and any other character as
                // itself
                switch (*cursor)
                {
                    case 'n': high = (unsigned char)'\n'; break;
                    case 'r': high = (unsigned char)'\r'; break;
                    case 't': high = (unsigned char)'\t'; break;
                    case '0': high = (unsigned char)'\0'; break;
                    default:  high = (unsigned char)*cursor; break;
                }
            }

            cursor++;

            d_parse_charset_add_range(_set,
                                      low,
                                      high);
        }
        else
        {
            d_parse_charset_add(_set,
                                low);
        }
    }

    // the caret's negation, applied last
    if (negate)
    {
        d_parse_charset_negate(_set);
    }

    return 0;
}

/**
 * @brief Writes one byte value in the class notation, escaping what would
 *        otherwise read as syntax.
 *
 * @param[in]  _value  the value to write.
 * @param[out] _out    the buffer to write into; may be NULL when _size is 0.
 * @param[in]  _size   the size of _out in bytes, including the terminator.
 * @return the number of characters the value would occupy, as snprintf reports
 *         it.
 */
static size_t
d_parse_charset_internal_escape(
    unsigned char _value,
    char*         _out,
    size_t        _size
)
{
    int written = 0;

    // a backslash before the characters with a name or a meaning in the
    // notation; the rest below
    switch (_value)
    {
        case '\n': written = snprintf(_out,
                                      _size,
                                      "\\n");  break;
        case '\r': written = snprintf(_out,
                                      _size,
                                      "\\r");  break;
        case '\t': written = snprintf(_out,
                                      _size,
                                      "\\t");  break;
        case '\\': written = snprintf(_out,
                                      _size,
                                      "\\\\"); break;
        case '-':  written = snprintf(_out,
                                      _size,
                                      "\\-");  break;
        case ']':  written = snprintf(_out,
                                      _size,
                                      "\\]");  break;
        case '^':  written = snprintf(_out,
                                      _size,
                                      "\\^");  break;
        default:
            // printable ASCII stands for itself; anything else is numeric, so
            // a rendering never depends on the reader's encoding
            if ( (_value >= 0x20u) &&
                 (_value < 0x7Fu) )
            {
                written = snprintf(_out,
                                   _size,
                                   "%c",
                                   (char)_value);
            }
            else
            {
                written = snprintf(_out,
                                   _size,
                                   "\\x%02X",
                                   (unsigned)_value);
            }

            break;
    }

    return (written < 0) ? 0u : (size_t)written;
}

// dj_internal_charset_writer
//   struct: a bounded writer that keeps counting past its end, so a rendering
// reports the size it needed however small the buffer was.
struct dj_internal_charset_writer
{
    char*  cursor;
    size_t remaining;
    size_t needed;
};

/**
 * @brief Appends text to a writer.
 *
 * @param[in,out] _w     the writer; once full, it only counts.
 * @param[in]     _text  the text to append.
 */
static void
d_internal_charset_put(
    struct dj_internal_charset_writer* _w,
    const char*                        _text
)
{
    const int    put  = snprintf(_w->cursor,
                                 _w->remaining,
                                 "%s",
                                 _text);
    const size_t grew = (put < 0) ? 0u : (size_t)put;

    _w->needed += grew;

    // a write that fit moves on; one that did not fills the buffer for good
    if (grew < _w->remaining)
    {
        _w->cursor    += grew;
        _w->remaining -= grew;
    }
    else
    {
        _w->cursor    = NULL;
        _w->remaining = 0u;
    }

    return;
}

/**
 * @brief Appends one byte value, escaped as the class notation needs.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _value  the value.
 */
static void
d_internal_charset_put_value(
    struct dj_internal_charset_writer* _w,
    unsigned                           _value
)
{
    char piece[16] = {0};

    (void)d_parse_charset_internal_escape((unsigned char)_value,
                                          piece,
                                          sizeof(piece));
    d_internal_charset_put(_w,
                           piece);

    return;
}

/*
d_parse_charset_render
  The rendering folds runs back into ranges and is therefore canonical: two
spellings that mean one set render identically, which is what makes a
disassembly comparable across builds. A set with more than half the values is
rendered negated, so `[^\n]` does not come out as 255 characters.
*/
size_t
d_parse_charset_render(
    const struct dj_parse_charset* _set,
    char*                          _out,
    size_t                         _size
)
{
    struct dj_parse_charset local = {0};

    d_parse_charset_clear(&local);

    // a missing set renders as the empty one
    if (_set)
    {
        local = *_set;
    }

    const int negated = (d_parse_charset_count(&local) >
                         (D_PARSE_CHARSET_VALUES / 2u));

    // more than half the values: the complement, negated, is shorter
    if (negated)
    {
        d_parse_charset_negate(&local);
    }

    struct dj_internal_charset_writer w = { _out, _size, 0u };

    d_internal_charset_put(&w,
                           negated ? "[^" : "[");

    unsigned value = 0u;

    // fold each run of members into a single range, so the output is canonical
    while (value < D_PARSE_CHARSET_VALUES)
    {
        // a value outside the set starts no run
        if (!d_parse_charset_test(&local,
                                  (unsigned char)value))
        {
            value++;

            continue;
        }

        const unsigned start = value;

        // the run's end: the first value past it outside the set
        while ( (value < D_PARSE_CHARSET_VALUES) &&
                (d_parse_charset_test(&local,
                                      (unsigned char)value)) )
        {
            value++;
        }

        const unsigned last = value - 1u;

        d_internal_charset_put_value(&w,
                                     start);

        // a run of three or more is worth a range; two is not
        if (last > (start + 1u))
        {
            d_internal_charset_put(&w,
                                   "-");
        }

        // a run of two or more ends with its last value
        if (last > start)
        {
            d_internal_charset_put_value(&w,
                                         last);
        }
    }

    d_internal_charset_put(&w,
                           "]");

    return w.needed;
}
