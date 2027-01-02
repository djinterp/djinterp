/*******************************************************************************
* djinterp [tools]                                               desc_gen_read.c
*
*   desc_gen's reading of a language's data, as gen_desc.py read it: the
* feature dimensions (features.dims), a language (language.def), a lists
* file (.def), a messages file (.msg), the engine's messages' names
* (desc_language.h), and a grammar's constructions (.gram). Each line it
* cannot read stops the run, said with the file and line, in gen_desc.py's
* words.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/desc_gen/desc_gen_read.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../inc/djinterp/tools/desc_gen/desc_gen.h"  // corresponding header

// std
#include <string.h>  // memcmp, strchr, strcmp, strlen, strncmp


/*
TABLE OF CONTENTS
=================
1.  READING A LINE
2.  THE DIMENSIONS
3.  A LANGUAGE
4.  LISTS AND MESSAGES
5.  CONSTRUCTIONS
*/


//==============================================================================
// 1.  READING A LINE
//==============================================================================

// dj_internal_desc_gen_range
//   struct: code points from first to last, a step apart.
struct dj_internal_desc_gen_range
{
    unsigned long first;
    unsigned long last;
    unsigned      step;
};

// dj_internal_desc_gen_lower
//   constant: the code points Python's str.lower changes (Python 3.13,
// Unicode 15.1): a contraction holding one is not "in small letters".
static const struct dj_internal_desc_gen_range dj_internal_desc_gen_lower[] =
{
    { 0x00041u, 0x0005Au, 1u },
    { 0x000C0u, 0x000D6u, 1u },
    { 0x000D8u, 0x000DEu, 1u },
    { 0x00100u, 0x00136u, 2u },
    { 0x00139u, 0x00147u, 2u },
    { 0x0014Au, 0x00178u, 2u },
    { 0x00179u, 0x0017Du, 2u },
    { 0x00181u, 0x00182u, 1u },
    { 0x00184u, 0x00186u, 2u },
    { 0x00187u, 0x00189u, 2u },
    { 0x0018Au, 0x0018Bu, 1u },
    { 0x0018Eu, 0x00191u, 1u },
    { 0x00193u, 0x00194u, 1u },
    { 0x00196u, 0x00198u, 1u },
    { 0x0019Cu, 0x0019Du, 1u },
    { 0x0019Fu, 0x001A0u, 1u },
    { 0x001A2u, 0x001A6u, 2u },
    { 0x001A7u, 0x001A9u, 2u },
    { 0x001ACu, 0x001AEu, 2u },
    { 0x001AFu, 0x001B1u, 2u },
    { 0x001B2u, 0x001B3u, 1u },
    { 0x001B5u, 0x001B7u, 2u },
    { 0x001B8u, 0x001B8u, 1u },
    { 0x001BCu, 0x001BCu, 1u },
    { 0x001C4u, 0x001C5u, 1u },
    { 0x001C7u, 0x001C8u, 1u },
    { 0x001CAu, 0x001CBu, 1u },
    { 0x001CDu, 0x001DBu, 2u },
    { 0x001DEu, 0x001EEu, 2u },
    { 0x001F1u, 0x001F2u, 1u },
    { 0x001F4u, 0x001F6u, 2u },
    { 0x001F7u, 0x001F8u, 1u },
    { 0x001FAu, 0x00232u, 2u },
    { 0x0023Au, 0x0023Bu, 1u },
    { 0x0023Du, 0x0023Eu, 1u },
    { 0x00241u, 0x00243u, 2u },
    { 0x00244u, 0x00246u, 1u },
    { 0x00248u, 0x0024Eu, 2u },
    { 0x00370u, 0x00372u, 2u },
    { 0x00376u, 0x00376u, 1u },
    { 0x0037Fu, 0x0037Fu, 1u },
    { 0x00386u, 0x00388u, 2u },
    { 0x00389u, 0x0038Au, 1u },
    { 0x0038Cu, 0x0038Eu, 2u },
    { 0x0038Fu, 0x00391u, 2u },
    { 0x00392u, 0x003A1u, 1u },
    { 0x003A3u, 0x003ABu, 1u },
    { 0x003CFu, 0x003CFu, 1u },
    { 0x003D8u, 0x003EEu, 2u },
    { 0x003F4u, 0x003F4u, 1u },
    { 0x003F7u, 0x003F9u, 2u },
    { 0x003FAu, 0x003FAu, 1u },
    { 0x003FDu, 0x0042Fu, 1u },
    { 0x00460u, 0x00480u, 2u },
    { 0x0048Au, 0x004C0u, 2u },
    { 0x004C1u, 0x004CDu, 2u },
    { 0x004D0u, 0x0052Eu, 2u },
    { 0x00531u, 0x00556u, 1u },
    { 0x010A0u, 0x010C5u, 1u },
    { 0x010C7u, 0x010C7u, 1u },
    { 0x010CDu, 0x010CDu, 1u },
    { 0x013A0u, 0x013F5u, 1u },
    { 0x01C90u, 0x01CBAu, 1u },
    { 0x01CBDu, 0x01CBFu, 1u },
    { 0x01E00u, 0x01E94u, 2u },
    { 0x01E9Eu, 0x01EFEu, 2u },
    { 0x01F08u, 0x01F0Fu, 1u },
    { 0x01F18u, 0x01F1Du, 1u },
    { 0x01F28u, 0x01F2Fu, 1u },
    { 0x01F38u, 0x01F3Fu, 1u },
    { 0x01F48u, 0x01F4Du, 1u },
    { 0x01F59u, 0x01F5Fu, 2u },
    { 0x01F68u, 0x01F6Fu, 1u },
    { 0x01F88u, 0x01F8Fu, 1u },
    { 0x01F98u, 0x01F9Fu, 1u },
    { 0x01FA8u, 0x01FAFu, 1u },
    { 0x01FB8u, 0x01FBCu, 1u },
    { 0x01FC8u, 0x01FCCu, 1u },
    { 0x01FD8u, 0x01FDBu, 1u },
    { 0x01FE8u, 0x01FECu, 1u },
    { 0x01FF8u, 0x01FFCu, 1u },
    { 0x02126u, 0x02126u, 1u },
    { 0x0212Au, 0x0212Bu, 1u },
    { 0x02132u, 0x02132u, 1u },
    { 0x02160u, 0x0216Fu, 1u },
    { 0x02183u, 0x02183u, 1u },
    { 0x024B6u, 0x024CFu, 1u },
    { 0x02C00u, 0x02C2Fu, 1u },
    { 0x02C60u, 0x02C62u, 2u },
    { 0x02C63u, 0x02C64u, 1u },
    { 0x02C67u, 0x02C6Du, 2u },
    { 0x02C6Eu, 0x02C70u, 1u },
    { 0x02C72u, 0x02C72u, 1u },
    { 0x02C75u, 0x02C75u, 1u },
    { 0x02C7Eu, 0x02C80u, 1u },
    { 0x02C82u, 0x02CE2u, 2u },
    { 0x02CEBu, 0x02CEDu, 2u },
    { 0x02CF2u, 0x02CF2u, 1u },
    { 0x0A640u, 0x0A66Cu, 2u },
    { 0x0A680u, 0x0A69Au, 2u },
    { 0x0A722u, 0x0A72Eu, 2u },
    { 0x0A732u, 0x0A76Eu, 2u },
    { 0x0A779u, 0x0A77Du, 2u },
    { 0x0A77Eu, 0x0A786u, 2u },
    { 0x0A78Bu, 0x0A78Du, 2u },
    { 0x0A790u, 0x0A792u, 2u },
    { 0x0A796u, 0x0A7AAu, 2u },
    { 0x0A7ABu, 0x0A7AEu, 1u },
    { 0x0A7B0u, 0x0A7B4u, 1u },
    { 0x0A7B6u, 0x0A7C4u, 2u },
    { 0x0A7C5u, 0x0A7C7u, 1u },
    { 0x0A7C9u, 0x0A7C9u, 1u },
    { 0x0A7D0u, 0x0A7D0u, 1u },
    { 0x0A7D6u, 0x0A7D8u, 2u },
    { 0x0A7F5u, 0x0A7F5u, 1u },
    { 0x0FF21u, 0x0FF3Au, 1u },
    { 0x10400u, 0x10427u, 1u },
    { 0x104B0u, 0x104D3u, 1u },
    { 0x10570u, 0x1057Au, 1u },
    { 0x1057Cu, 0x1058Au, 1u },
    { 0x1058Cu, 0x10592u, 1u },
    { 0x10594u, 0x10595u, 1u },
    { 0x10C80u, 0x10CB2u, 1u },
    { 0x118A0u, 0x118BFu, 1u },
    { 0x16E40u, 0x16E5Fu, 1u },
    { 0x1E900u, 0x1E921u, 1u },
};

// D_INTERNAL_DESC_GEN_LOWER
//   constant: the ranges in dj_internal_desc_gen_lower.
#define D_INTERNAL_DESC_GEN_LOWER                                             \
    (sizeof(dj_internal_desc_gen_lower) / sizeof(dj_internal_desc_gen_lower[0]))

/**
 * @brief A line's place, "path:number", for a fault.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _path    the file.
 * @param[in]     _number  the line's number.
 * @return the place, or NULL for no memory, said.
 */
static
const char*
d_internal_desc_gen_where(
    struct dj_desc_gen* _gen,
    const char*         _path,
    size_t              _number
)
{
    struct dj_desc_gen_text where = { NULL, 0u, 0u, 0u };

    return (d_desc_gen_format(_gen,
                              &where,
                              "%s:%lu",
                              d_desc_gen_rel(_gen,
                                             _path),
                              (unsigned long)_number) == 0) ? where.data
                                                            : NULL;
}

/**
 * @brief Passes white space, as a pattern's \s* does.
 *
 * @param[in]     _text  the text.
 * @param[in]     _size  its bytes.
 * @param[in,out] _at    the place; past the white space.
 * @return how many bytes it passed.
 */
static
size_t
d_internal_desc_gen_spaces(
    const char* _text,
    size_t      _size,
    size_t*     _at
)
{
    const size_t start = *_at;
    size_t       step  = 0u;

    // each white space character
    while ( (*_at < _size) &&
            ( (step = d_desc_gen_space(_text,
                                       _size,
                                       *_at)) > 0u) )
    {
        *_at += step;
    }

    return *_at - start;
}

/**
 * @brief Passes a run of ASCII characters of a class, as [...]* does.
 *
 * @param[in]     _text   the text.
 * @param[in]     _size   its bytes.
 * @param[in,out] _at     the place; past the run.
 * @param[in]     _class  the characters, besides letters and digits as
 *                        _letters says.
 * @param[in]     _kinds  'a' small letters, 'A' capitals, '0' digits, each
 *                        taken.
 * @return how many bytes it passed.
 */
static
size_t
d_internal_desc_gen_run(
    const char* _text,
    size_t      _size,
    size_t*     _at,
    const char* _class,
    const char* _kinds
)
{
    const size_t start = *_at;

    // each character of the class
    while (*_at < _size)
    {
        const char c = _text[*_at];

        // a small letter, a capital, a digit, or one named
        if ( ( (c >= 'a')  &&
               (c <= 'z')  &&
               (strchr(_kinds,
                       'a') != NULL) )  ||
             ( (c >= 'A')  &&
               (c <= 'Z')  &&
               (strchr(_kinds,
                       'A') != NULL) )  ||
             ( (c >= '0')  &&
               (c <= '9')  &&
               (strchr(_kinds,
                       '0') != NULL) )  ||
             ( (c != '\0') &&
               (strchr(_class,
                       c) != NULL) ) )
        {
            *_at += 1u;
        }
        else
        {
            break;
        }
    }

    return *_at - start;
}

/**
 * @brief Reads a number where a pattern has \d+: ASCII digits; one that a
 *        character outside ASCII, not white space, follows is refused, since
 *        Python's \d takes every script's digits.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _text    the text.
 * @param[in]     _size    its bytes.
 * @param[in,out] _at      the place; past the digits.
 * @param[in]     _where   the line's place, for a fault.
 * @param[out]    _number  the number.
 * @return 0, 1 for no digits, or -1 refused, said.
 */
static
int
d_internal_desc_gen_number(
    struct dj_desc_gen* _gen,
    const char*         _text,
    size_t              _size,
    size_t*             _at,
    const char*         _where,
    long*               _number
)
{
    size_t end = *_at;

    (void)d_internal_desc_gen_run(_text,
                                  _size,
                                  &end,
                                  "",
                                  "0");

    // a character outside ASCII after the digits: refused
    if ( (end < _size)                         &&
         ((unsigned char)_text[end] >= 0x80u)  &&
         (d_desc_gen_space(_text,
                           _size,
                           end) == 0u) )
    {
        return d_desc_gen_fail(_gen,
                               "%s: a number in characters outside ASCII, "
                               "which desc_gen does not read",
                               _where);
    }

    // none: not a number
    if (end == *_at)
    {
        return 1;
    }

    // its value
    if (d_desc_gen_digits(_gen,
                          _text + *_at,
                          end - *_at,
                          _where,
                          _number) != 0)
    {
        return -1;
    }

    *_at = end;

    return 0;
}

/**
 * @brief Whether a text starts with a word at a place.
 *
 * @param[in]     _text  the text.
 * @param[in,out] _at    the place; past the word, where it is there.
 * @param[in]     _word  the word.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_word(
    const char* _text,
    size_t*     _at,
    const char* _word
)
{
    const size_t size = strlen(_word);

    // there: passed
    if (strncmp(_text + *_at,
                _word,
                size) == 0)
    {
        *_at += size;

        return 1;
    }

    return 0;
}

/**
 * @brief Whether a text is one of a NULL-ended list's.
 *
 * @param[in] _text  the text.
 * @param[in] _list  the list.
 * @return its place in the list, or -1.
 */
static
long
d_internal_desc_gen_among(
    const char*        _text,
    const char* const* _list
)
{
    long i = 0;

    // each of the list's
    for (i = 0; _list[i] != NULL; ++i)
    {
        // found
        if (strcmp(_text,
                   _list[i]) == 0)
        {
            return i;
        }
    }

    return -1;
}

/**
 * @brief Words joined by one space, as Python's " ".join.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in]     _words  the words (const char*).
 * @param[in]     _first  the first to join.
 * @return the text, or NULL for no memory, said.
 */
static
const char*
d_internal_desc_gen_join(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _words,
    size_t                          _first
)
{
    struct dj_desc_gen_text text = { NULL, 0u, 0u, 0u };
    size_t                  i    = 0u;
    int                     held = d_desc_gen_put(_gen,
                                                  &text,
                                                  "",
                                                  0u);

    // each word, a space before all but the first
    for (i = _first;
         ( (held == 0) &&
           (i < _words->count) );
         ++i)
    {
        held = d_desc_gen_format(_gen,
                                 &text,
                                 (i > _first) ? " %s" : "%s",
                                 d_desc_gen_str(_words,
                                                i));
    }

    return (held == 0) ? text.data : NULL;
}

/**
 * @brief A line's words' texts, quoted or not.
 *
 * @param[in,out] _gen     the run's memory.
 * @param[in]     _tokens  the words (dj_desc_gen_token).
 * @param[out]    _texts   their texts (const char*), put at its end.
 * @return 0, or -1 for no memory, said.
 */
static
int
d_internal_desc_gen_texts(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _tokens,
    struct dj_desc_gen_array*       _texts
)
{
    size_t i    = 0u;
    int    held = 0;

    // each word's text
    for (i = 0u;
         ( (held == 0) &&
           (i < _tokens->count) );
         ++i)
    {
        const struct dj_desc_gen_token* const token =
            (const struct dj_desc_gen_token*)d_desc_gen_at(_tokens,
                                                           i);

        held = d_desc_gen_push_str(_gen,
                                   _texts,
                                   token->text);
    }

    return held;
}


//==============================================================================
// 2.  THE DIMENSIONS
//==============================================================================

/**
 * @brief Reads a dimension's value, "CODE=NAME" or "CODE=NAME/IDENT".
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _field  the value's text.
 * @param[in]     _where  the line's place, for a fault.
 * @param[out]    _value  the value.
 * @return 0, or -1 for a value not read, said.
 */
static
int
d_internal_desc_gen_value(
    struct dj_desc_gen*       _gen,
    const char*               _field,
    const char*               _where,
    struct dj_desc_gen_value* _value
)
{
    const size_t size  = strlen(_field);
    size_t       at    = 0u;
    size_t       name  = 0u;
    size_t       slash = 0u;
    int          held  = d_internal_desc_gen_number(_gen,
                                                    _field,
                                                    size,
                                                    &at,
                                                    _where,
                                                    &_value->code);

    // refused: said
    if (held < 0)
    {
        return -1;
    }

    // CODE=NAME, then /IDENT or the end
    if ( (held == 0) &&
         (_field[at] == '=') )
    {
        name  = ++at;
        held  = (d_internal_desc_gen_run(_field,
                                         size,
                                         &at,
                                         "",
                                         "a0") > 0u) ? 0 : 1;
        slash = at;

        // a constant's name of its own
        if ( (held == 0) &&
             (_field[at] == '/') )
        {
            ++at;
            held = (d_internal_desc_gen_run(_field,
                                            size,
                                            &at,
                                            "",
                                            "a") > 0u) ? 0 : 1;
        }

        held = ( (held == 0) &&
                 (at == size) ) ? 0 : 1;
    }
    else
    {
        held = 1;
    }

    // not a value: said
    if (held != 0)
    {
        return d_desc_gen_fail(_gen,
                               "%s: not a value: %s",
                               _where,
                               _field);
    }

    _value->name  = d_desc_gen_copy(_gen,
                                    _field + name,
                                    slash - name);
    _value->ident = (slash < size)
                        ? d_desc_gen_upper(_gen,
                                           _field + slash + 1u,
                                           _where)
                        : d_desc_gen_upper(_gen,
                                           _value->name,
                                           _where);

    return ( (_value->name != NULL) &&
             (_value->ident != NULL) ) ? 0 : -1;
}

/**
 * @brief Reads a dimension's values: each name new, the codes 1 to their
 *        count.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _text    the line past its colon.
 * @param[in]     _where   the line's place, for a fault.
 * @param[in]     _dims    the dimensions read before it.
 * @param[in,out] _dim     the dimension.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_values(
    struct dj_desc_gen*             _gen,
    const char*                     _text,
    const char*                     _where,
    const struct dj_desc_gen_array* _dims,
    struct dj_desc_gen_dim*         _dim
)
{
    struct dj_desc_gen_array fields;  // filled before it is read
    size_t                   i    = 0u;
    size_t                   k    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&fields,
                          sizeof(const char*));
    held = d_desc_gen_split(_gen,
                            _text,
                            &fields);

    // each value
    for (i = 0u;
         ( (held == 0) &&
           (i < fields.count) );
         ++i)
    {
        struct dj_desc_gen_value value = { 0, NULL, NULL };
        const char*              owner = NULL;
        struct dj_desc_gen_value* slot = NULL;

        held = d_internal_desc_gen_value(_gen,
                                         d_desc_gen_str(&fields,
                                                        i),
                                         _where,
                                         &value);

        // a name another dimension's, or this one's, has: said
        for (k = 0u;
             ( (held == 0) &&
               (k <= _dims->count) );
             ++k)
        {
            const struct dj_desc_gen_dim* const d =
                (k < _dims->count)
                    ? (const struct dj_desc_gen_dim*)d_desc_gen_at(_dims,
                                                                   k)
                    : _dim;
            size_t v = 0u;

            // each of its values
            for (v = 0u;
                 ( (owner == NULL) &&
                   (v < d->values.count) );
                 ++v)
            {
                const struct dj_desc_gen_value* const other =
                    (const struct dj_desc_gen_value*)d_desc_gen_at(&d->values,
                                                                   v);

                owner = (strcmp(other->name,
                                value.name) == 0) ? d->name : NULL;
            }
        }

        // a name taken: said
        if ( (held == 0) &&
             (owner != NULL) )
        {
            held = d_desc_gen_fail(_gen,
                                   "%s: %s is %s's already",
                                   _where,
                                   value.name,
                                   owner);
        }

        slot = (held == 0) ? (struct dj_desc_gen_value*)d_desc_gen_push(
                                                            _gen,
                                                            &_dim->values)
                           : NULL;
        held = (slot != NULL) ? 0 : -1;

        // kept
        if (held == 0)
        {
            *slot = value;
        }
    }

    return held;
}

/**
 * @brief Whether a dimension's codes run 1, 2, 3 ... to their count, in
 *        any order.
 *
 * @param[in] _dim  the dimension.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_codes(
    const struct dj_desc_gen_dim* _dim
)
{
    size_t i = 0u;
    size_t k = 0u;

    // each code, 1 to the count, there once
    for (i = 1u; i <= _dim->values.count; ++i)
    {
        size_t seen = 0u;

        // how many values have it
        for (k = 0u; k < _dim->values.count; ++k)
        {
            const struct dj_desc_gen_value* const value =
                (const struct dj_desc_gen_value*)d_desc_gen_at(&_dim->values,
                                                               k);

            seen += (value->code == (long)i) ? 1u : 0u;
        }

        // none, or more than one
        if (seen != 1u)
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Reads a dimension line: "dimension NAME rank=N: VALUES".
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _line   the line.
 * @param[in]     _where  its place, for a fault.
 * @param[in,out] _dims   the dimensions; the new one put at its end.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_dim_line(
    struct dj_desc_gen*       _gen,
    const char*               _line,
    const char*               _where,
    struct dj_desc_gen_array* _dims
)
{
    const size_t           size = strlen(_line);
    size_t                 at   = 0u;
    size_t                 name = 0u;
    size_t                 end  = 0u;
    struct dj_desc_gen_dim dim;  // filled before it is read
    struct dj_desc_gen_dim* slot = NULL;
    int                    held = 1;

    d_desc_gen_array_init(&dim.values,
                          sizeof(struct dj_desc_gen_value));

    // "dimension", white space, its name, white space, "rank=", a number,
    // a colon
    if ( (d_internal_desc_gen_word(_line,
                                   &at,
                                   "dimension") != 0)  &&
         (d_internal_desc_gen_spaces(_line,
                                     size,
                                     &at) > 0u)        &&
         ( (name = at,
            d_internal_desc_gen_run(_line,
                                    size,
                                    &at,
                                    "",
                                    "a")) > 0u)        &&
         ( (end = at,
            d_internal_desc_gen_spaces(_line,
                                       size,
                                       &at)) > 0u)     &&
         (d_internal_desc_gen_word(_line,
                                   &at,
                                   "rank=") != 0) )
    {
        held = d_internal_desc_gen_number(_gen,
                                          _line,
                                          size,
                                          &at,
                                          _where,
                                          &dim.rank);
        (void)d_internal_desc_gen_spaces(_line,
                                         size,
                                         &at);
        held = ( (held == 0) &&
                 (_line[at] == ':') ) ? 0 : held;
        held = ( (held == 0) &&
                 (_line[at] != ':') ) ? 1 : held;
    }

    // refused, or not a dimension line: said
    if (held != 0)
    {
        return (held < 0) ? -1 : d_desc_gen_fail(_gen,
                                                 "%s: not a dimension line",
                                                 _where);
    }

    ++at;
    (void)d_internal_desc_gen_spaces(_line,
                                     size,
                                     &at);
    dim.name = d_desc_gen_copy(_gen,
                               _line + name,
                               end - name);
    held     = (dim.name != NULL) ? d_internal_desc_gen_values(_gen,
                                                               _line + at,
                                                               _where,
                                                               _dims,
                                                               &dim)
                                  : -1;

    // codes that do not run 1, 2, 3 ...: said
    if ( (held == 0) &&
         (d_internal_desc_gen_codes(&dim) == 0) )
    {
        held = d_desc_gen_fail(_gen,
                               "%s: codes run 1, 2, 3 ...",
                               _where);
    }

    slot = (held == 0) ? (struct dj_desc_gen_dim*)d_desc_gen_push(_gen,
                                                                  _dims)
                       : NULL;

    // kept
    if (slot != NULL)
    {
        *slot = dim;
    }

    return (slot != NULL) ? 0 : -1;
}

/*
d_desc_gen_read_dims
  Reads features.dims: each dimension, its rank and values.
*/
int
d_desc_gen_read_dims(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _dims
)
{
    struct dj_desc_gen_array lines;  // filled before it is read
    size_t                   i    = 0u;
    size_t                   k    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&lines,
                          sizeof(struct dj_desc_gen_line));
    held = d_desc_gen_logical(_gen,
                              _path,
                              &lines);

    // each line, a dimension
    for (i = 0u;
         ( (held == 0) &&
           (i < lines.count) );
         ++i)
    {
        const struct dj_desc_gen_line* const line =
            (const struct dj_desc_gen_line*)d_desc_gen_at(&lines,
                                                          i);
        const char* const where = d_internal_desc_gen_where(_gen,
                                                            _path,
                                                            line->number);

        held = (where != NULL) ? d_internal_desc_gen_dim_line(_gen,
                                                              line->text,
                                                              where,
                                                              _dims)
                               : -1;

        // a name the dimensions before it have: refused
        for (k = 0u;
             ( (held == 0) &&
               (k + 1u < _dims->count) );
             ++k)
        {
            const struct dj_desc_gen_dim* const a =
                (const struct dj_desc_gen_dim*)d_desc_gen_at(_dims,
                                                             k);
            const struct dj_desc_gen_dim* const b =
                (const struct dj_desc_gen_dim*)d_desc_gen_at(_dims,
                                                             _dims->count - 1u);

            held = (strcmp(a->name,
                           b->name) == 0)
                       ? d_desc_gen_fail(_gen,
                                         "%s: %s is a dimension already",
                                         where,
                                         b->name)
                       : 0;
        }
    }

    return held;
}


//==============================================================================
// 3.  A LANGUAGE
//==============================================================================

// dj_internal_desc_gen_categories
//   constant: the categories a form, a rule and a head may name, in the
// engine's order (D_DESC_CATEGORY_*).
static const char* const dj_internal_desc_gen_categories[] =
{
    "noun",
    "name",
    "pronoun",
    "verb",
    "aux",
    "adj",
    "adv",
    "det",
    "prep",
    "conj",
    "wh",
    "filler",
    "unit",
    "particle",
    "modal",
    "op",
    NULL
};

// dj_internal_desc_gen_profile
//   constant: a profile's one-word keys, in dj_desc_gen_lang's order.
static const char* const dj_internal_desc_gen_profile[] =
{
    "order",
    "adjectives",
    "adpositions",
    "articles",
    "serial-comma",
    "group",
    "decimal",
    NULL
};

// dj_internal_desc_gen_hooks
//   constant: the hooks a language may name, in dj_desc_gen_lang's order.
static const char* const dj_internal_desc_gen_hooks[] =
{
    "inflect",
    "lemma",
    "article",
    "number-read",
    "number-write",
    NULL
};

// dj_internal_desc_gen_orders, dj_internal_desc_gen_sides,
// dj_internal_desc_gen_yes
//   constants: the words a profile's key may have, where the engine has a
// name for them.
static const char* const dj_internal_desc_gen_orders[] =
{
    "svo",
    "sov",
    "vso",
    "vos",
    "ovs",
    "osv",
    NULL
};

static const char* const dj_internal_desc_gen_sides[] =
{
    "before",
    "after",
    NULL
};

static const char* const dj_internal_desc_gen_yes[] =
{
    "yes",
    "no",
    NULL
};

/*
d_desc_gen_categories
  The categories' list, for the other units.
*/
const char* const*
d_desc_gen_categories(
    void
)
{
    return dj_internal_desc_gen_categories;
}

/**
 * @brief Reads a profile line's value: number-flags' words, or the one word
 *        of any other, one the engine has a name for where it has names.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _key    the key's place (dj_internal_desc_gen_profile),
 *                        or -1 for number-flags.
 * @param[in]     _texts  the line's words' texts, the key's first.
 * @param[in]     _where  the line's place, for a fault.
 * @param[in,out] _lang   the language.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_profile(
    struct dj_desc_gen*             _gen,
    long                            _key,
    const struct dj_desc_gen_array* _texts,
    const char*                     _where,
    struct dj_desc_gen_lang*        _lang
)
{
    const char* const* const names[D_DESC_GEN_PROFILE] =
    {
        dj_internal_desc_gen_orders,
        dj_internal_desc_gen_sides,
        dj_internal_desc_gen_sides,
        dj_internal_desc_gen_yes,
        dj_internal_desc_gen_yes,
        NULL,
        NULL
    };
    struct dj_desc_gen_text  list = { NULL, 0u, 0u, 0u };
    size_t                   i    = 0u;

    // number-flags: its words
    if (_key < 0)
    {
        d_desc_gen_array_init(&_lang->number_flags,
                              sizeof(const char*));

        // each word after the key
        for (i = 1u; i < _texts->count; ++i)
        {
            // no memory: said
            if (d_desc_gen_push_str(_gen,
                                    &_lang->number_flags,
                                    d_desc_gen_str(_texts,
                                                   i)) != 0)
            {
                return -1;
            }
        }

        return 0;
    }

    // more than one word: said
    if (_texts->count != 2u)
    {
        return d_desc_gen_fail(_gen,
                               "%s: %s takes one word",
                               _where,
                               dj_internal_desc_gen_profile[_key]);
    }

    // a word the engine has no name for: said, with those it has
    if ( (names[_key] != NULL) &&
         (d_internal_desc_gen_among(d_desc_gen_str(_texts,
                                                   1u),
                                    names[_key]) < 0) )
    {
        // the names, joined by ", "
        for (i = 0u; names[_key][i] != NULL; ++i)
        {
            (void)d_desc_gen_format(_gen,
                                    &list,
                                    (i > 0u) ? ", %s" : "%s",
                                    names[_key][i]);
        }

        return d_desc_gen_fail(_gen,
                               "%s: %s is one of %s",
                               _where,
                               dj_internal_desc_gen_profile[_key],
                               (list.data != NULL) ? list.data : "");
    }

    _lang->profile[_key] = d_desc_gen_str(_texts,
                                          1u);

    return 0;
}

/**
 * @brief The place of a dimension, by its name.
 *
 * @param[in] _data  the dimensions.
 * @param[in] _name  the name.
 * @param[in] _size  its bytes.
 * @return the place, or the dimensions' count where none has it.
 */
static
size_t
d_internal_desc_gen_dim_named(
    const struct dj_desc_gen_data* _data,
    const char*                    _name,
    size_t                         _size
)
{
    size_t d = 0u;

    // each dimension
    for (d = 0u; d < _data->dims.count; ++d)
    {
        const struct dj_desc_gen_dim* const dim = d_desc_gen_dim(_data,
                                                                 d);

        // found
        if ( (strlen(dim->name) == _size) &&
             (strncmp(dim->name,
                      _name,
                      _size) == 0) )
        {
            break;
        }
    }

    return d;
}

/**
 * @brief Reads a features line's field, "DIMENSION=V1,V2,...".
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _data   the dimensions.
 * @param[in]     _field  the field.
 * @param[in]     _where  the line's place, for a fault.
 * @param[in,out] _lang   the language; the dimension's values replaced.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_feature(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_data* _data,
    const char*              _field,
    const char*              _where,
    struct dj_desc_gen_lang* _lang
)
{
    const char* const        equals = strchr(_field,
                                             '=');
    const size_t             size   = (equals != NULL)
                                          ? (size_t)(equals - _field)
                                          : strlen(_field);
    const char* const        values = (equals != NULL) ? (equals + 1)
                                                       : "";
    const char*              at     = values;
    struct dj_desc_gen_array list;  // filled before it is read
    size_t                   d      = 0u;
    int                      held   = 0;

    d_desc_gen_array_init(&list,
                          sizeof(const char*));

    d = d_internal_desc_gen_dim_named(_data,
                                      _field,
                                      size);

    // none: said
    if (d == _data->dims.count)
    {
        return d_desc_gen_fail(_gen,
                               "%s: no dimension %.*s",
                               _where,
                               (int)size,
                               _field);
    }

    // each value, to each comma
    while (held == 0)
    {
        const char* const comma = strchr(at,
                                         ',');
        const size_t      piece = (comma != NULL) ? (size_t)(comma - at)
                                                  : strlen(at);
        const char* const value = d_desc_gen_copy(_gen,
                                                  at,
                                                  piece);
        const struct dj_desc_gen_dim* const dim = d_desc_gen_dim(_data,
                                                                 d);
        size_t v = 0u;

        // the dimension's value of that name
        for (v = 0u;
             ( (value != NULL) &&
               (v < dim->values.count) );
             ++v)
        {
            const struct dj_desc_gen_value* const known =
                (const struct dj_desc_gen_value*)d_desc_gen_at(&dim->values,
                                                               v);

            // found
            if (strcmp(known->name,
                       value) == 0)
            {
                break;
            }
        }

        // none: said
        held = (value == NULL) ? -1
             : (v == dim->values.count)
                 ? d_desc_gen_fail(_gen,
                                   "%s: %s has no value %s",
                                   _where,
                                   dim->name,
                                   value)
                 : d_desc_gen_push_str(_gen,
                                       &list,
                                       value);

        // the last value: done
        if (comma == NULL)
        {
            break;
        }

        at = comma + 1;
    }

    // the dimension's values, replaced
    if (held == 0)
    {
        _lang->features[d] = list;
        _lang->has[d]      = 1u;
    }

    return held;
}

/**
 * @brief Whether a text has a character Python's str.lower changes.
 *
 * @param[in] _text  the text.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_has_upper(
    const char* _text
)
{
    const size_t size = strlen(_text);
    size_t       at   = 0u;

    // each character
    while (at < size)
    {
        const unsigned char c    = (unsigned char)_text[at];
        unsigned long       code = c;
        const size_t        step = d_desc_gen_char_size(_text,
                                                        size,
                                                        at);
        size_t              r    = 0u;

        // a character outside ASCII: its code point
        if (step > 1u)
        {
            code = c & ((step == 2u) ? 0x1Fu : (step == 3u) ? 0x0Fu : 0x07u);

            // its continuation bytes
            for (r = 1u; r < step; ++r)
            {
                code = (code << 6) | ((unsigned char)_text[at + r] & 0x3Fu);
            }
        }

        // in a range Python's lower changes
        for (r = 0u; r < D_INTERNAL_DESC_GEN_LOWER; ++r)
        {
            const struct dj_internal_desc_gen_range* const range =
                &dj_internal_desc_gen_lower[r];

            // in it, on its step
            if ( (code >= range->first)  &&
                 (code <= range->last)   &&
                 ( (code - range->first) % range->step == 0u) )
            {
                return 1;
            }
        }

        at += step;
    }

    return 0;
}

/**
 * @brief Whether a text is a run of words: Python's
 *        w.strip() and w == " ".join(w.split()).
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _text  the text.
 * @param[out]    _run   1 or 0.
 * @return 0, or -1 for no memory, said.
 */
static
int
d_internal_desc_gen_is_run(
    struct dj_desc_gen* _gen,
    const char*         _text,
    int*                _run
)
{
    struct dj_desc_gen_array words;  // filled before it is read
    const char*              joined = NULL;

    d_desc_gen_array_init(&words,
                          sizeof(const char*));

    // no memory: said
    if (d_desc_gen_split(_gen,
                         _text,
                         &words) != 0)
    {
        return -1;
    }

    joined = d_internal_desc_gen_join(_gen,
                                      &words,
                                      0u);
    *_run  = ( (joined != NULL)    &&
               (words.count > 0u)  &&
               (strcmp(joined,
                       _text) == 0) ) ? 1 : 0;

    return (joined != NULL) ? 0 : -1;
}

/**
 * @brief Reads a contraction's ways: each a run of words, none twice.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _tokens  the line's words, the key's first.
 * @param[in]     _where   the line's place, for a fault.
 * @param[in,out] _slot    the contraction; its ways read.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_ways(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _tokens,
    const char*                     _where,
    struct dj_desc_gen_contraction* _slot
)
{
    size_t i   = 0u;
    size_t k   = 0u;
    int    run = 0;

    // each way, a run of words
    for (i = 2u; i < _tokens->count; ++i)
    {
        const char* const way =
            ((const struct dj_desc_gen_token*)d_desc_gen_at(_tokens,
                                                            i))->text;

        // no memory: said
        if (d_internal_desc_gen_is_run(_gen,
                                       way,
                                       &run) != 0)
        {
            return -1;
        }

        // not a run of words: said
        if (run == 0)
        {
            return d_desc_gen_fail(_gen,
                                   "%s: not a run of words: \"%s\"",
                                   _where,
                                   way);
        }

        // no memory: said
        if (d_desc_gen_push_str(_gen,
                                &_slot->ways,
                                way) != 0)
        {
            return -1;
        }
    }

    // a way twice: said
    for (i = 0u; i < _slot->ways.count; ++i)
    {
        // each way after it
        for (k = i + 1u; k < _slot->ways.count; ++k)
        {
            // the same
            if (strcmp(d_desc_gen_str(&_slot->ways,
                                      i),
                       d_desc_gen_str(&_slot->ways,
                                      k)) == 0)
            {
                return d_desc_gen_fail(_gen,
                                       "%s: %s is read the same way twice",
                                       _where,
                                       _slot->form);
            }
        }
    }

    return 0;
}

/**
 * @brief Reads an orthography line: "ordinals" WORD ..., the endings an
 *        ordinal in digits takes; and what a language writes as well as
 *        reads: "fuse" FORM WORDS, a contraction ("au", "à le"); "elision"
 *        FORM WORD, the form a word takes before a vowel ("l'", "le");
 *        "enclitic" WORD ..., written onto the word before; "vowels" LETTER
 *        ..., what a word elides before besides a e i o u y; "link" TEXT WORD
 *        ..., a hyphen between a vowel and one of the words ("-t-", "il").
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _texts  the line's words, the key's first.
 * @param[in]     _where  the line's place, for a fault.
 * @param[in,out] _lang   the language.
 * @return 0, -1 said, or 1 for a key that is none of these.
 */
static
int
d_internal_desc_gen_orthography(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _texts,
    const char*                     _where,
    struct dj_desc_gen_lang*        _lang
)
{
    const char* const         key  = d_desc_gen_str(_texts,
                                                    0u);
    const int                 fuse = (strcmp(key,
                                             "fuse") == 0);
    const int                 elision = (strcmp(key,
                                                "elision") == 0);
    const int                 ordinals = (strcmp(key,
                                                 "ordinals") == 0);
    const int                 pair = (fuse || elision);
    struct dj_desc_gen_array* into = fuse      ? &_lang->fuses
                                   : elision   ? &_lang->elisions
                                   : ordinals  ? &_lang->ordinals
                                   : (strcmp(key,
                                             "enclitic") == 0)
                                               ? &_lang->enclitics
                                   : (strcmp(key,
                                             "vowels") == 0)
                                               ? &_lang->vowels
                                   : (strcmp(key,
                                             "link") == 0)
                                               ? &_lang->links
                                               : NULL;
    size_t                    i    = 0u;

    // another key
    if (into == NULL)
    {
        return 1;
    }

    // ordinals: this line's alone
    if (ordinals)
    {
        d_desc_gen_array_init(&_lang->ordinals,
                              sizeof(const char*));
    }

    // a pair is two words; a list one or more
    if ( ( pair &&
           (_texts->count != 3u) ) ||
         (_texts->count < 2u) )
    {
        return d_desc_gen_fail(_gen,
                               "%s: %s",
                               _where,
                               pair ? "fuse or elision \"FORM\" \"WORDS\""
                                    : "enclitic, vowels or link WORD ...");
    }

    // a link: a hyphen and more, and a word it joins
    if ( (into == &_lang->links) &&
         ( (_texts->count < 3u)             ||
           (d_desc_gen_str(_texts,
                           1u)[0] != '-')   ||
           (d_desc_gen_str(_texts,
                           1u)[1] == '\0')  ||
           (_lang->links.count > 0u) ) )
    {
        return d_desc_gen_fail(_gen,
                               "%s: link \"-TEXT\" WORD ..., once",
                               _where);
    }

    // each word, in order
    for (i = 1u; i < _texts->count; ++i)
    {
        // an empty one: said
        if (d_desc_gen_str(_texts,
                           i)[0] == '\0')
        {
            return d_desc_gen_fail(_gen,
                                   "%s: %s with an empty word",
                                   _where,
                                   key);
        }

        // no memory: said
        if (d_desc_gen_push_str(_gen,
                                into,
                                d_desc_gen_str(_texts,
                                               i)) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Reads an invert line, of a question that puts its subject's pronoun
 *        after its verb and a hyphen (DS193 A): "invert before" WORD ..., the
 *        words that stay before the verb; "invert form" FORM WORD PRONOUN,
 *        what a verb's word is written before a pronoun put so; or "invert
 *        never" FEATURES, once, a verb's form no pronoun is put after.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _texts  the line's words, the key's first.
 * @param[in]     _where  the line's place, for a fault.
 * @param[in,out] _lang   the language.
 * @return 0, -1 said, or 1 for another key.
 */
static
int
d_internal_desc_gen_invert(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _texts,
    const char*                     _where,
    struct dj_desc_gen_lang*        _lang
)
{
    const char* const         what   = d_desc_gen_str(_texts,
                                                      1u);
    const int                 before = (strcmp(what,
                                               "before") == 0);
    const int                 form   = (strcmp(what,
                                               "form") == 0);
    struct dj_desc_gen_array* into   = before ? &_lang->before
                                              : &_lang->turned;
    size_t                    i      = 0u;

    // another key
    if (strcmp(d_desc_gen_str(_texts,
                              0u),
               "invert") != 0)
    {
        return 1;
    }

    // the form no pronoun is put after
    if ( (strcmp(what,
                 "never") == 0)  &&
         (_texts->count == 3u)   &&
         (_lang->never == NULL) )
    {
        _lang->never = d_desc_gen_str(_texts,
                                      2u);

        return 0;
    }

    // words, or a form, its word and its pronoun
    if ( (!( before &&
             (_texts->count > 2u) )) &&
         (!( form &&
             (_texts->count == 5u) )) )
    {
        return d_desc_gen_fail(_gen,
                               "%s: invert before WORD ..., form FORM WORD "
                               "PRONOUN, or never FEATURES, once",
                               _where);
    }

    // each word, in order
    for (i = 2u; i < _texts->count; ++i)
    {
        // no memory: said
        if (d_desc_gen_push_str(_gen,
                                into,
                                d_desc_gen_str(_texts,
                                               i)) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Reads a contraction line: "contraction" "FORM" "WORDS" ...: the
 *        form one word in small letters, new; each way a run of words,
 *        none twice.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _tokens  the line's words, the key's first.
 * @param[in]     _where   the line's place, for a fault.
 * @param[in,out] _lang    the language.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_contraction(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _tokens,
    const char*                     _where,
    struct dj_desc_gen_lang*        _lang
)
{
    struct dj_desc_gen_contraction* slot = NULL;
    const char*                     form = NULL;
    size_t                          i    = 0u;
    size_t                          k    = 0u;

    // a form and a way, each quoted
    for (i = 1u; i < _tokens->count; ++i)
    {
        // not quoted: said
        if (((const struct dj_desc_gen_token*)d_desc_gen_at(_tokens,
                                                            i))->quoted == 0)
        {
            break;
        }
    }

    // too few, or one not quoted: said
    if ( (_tokens->count < 3u) ||
         (i < _tokens->count) )
    {
        return d_desc_gen_fail(_gen,
                               "%s: contraction \"FORM\" \"WORDS\" ...",
                               _where);
    }

    form = ((const struct dj_desc_gen_token*)d_desc_gen_at(_tokens,
                                                           1u))->text;

    // not one word in small letters: said
    if ( (d_internal_desc_gen_has_upper(form) != 0)  ||
         (strchr(form,
                 ' ') != NULL)                       ||
         (form[0] == '\0') )
    {
        return d_desc_gen_fail(_gen,
                               "%s: a contraction is one word in small "
                               "letters: %s",
                               _where,
                               form);
    }

    // a contraction already: said
    for (k = 0u; k < _lang->contractions.count; ++k)
    {
        // the same form
        if (strcmp(((const struct dj_desc_gen_contraction*)d_desc_gen_at(
            &_lang->contractions,
            k))->form,
                   form) == 0)
        {
            return d_desc_gen_fail(_gen,
                                   "%s: %s is a contraction already",
                                   _where,
                                   form);
        }
    }

    slot = (struct dj_desc_gen_contraction*)d_desc_gen_push(
        _gen,
        &_lang->contractions);

    // no memory: said
    if (slot == NULL)
    {
        return -1;
    }

    slot->form = form;
    d_desc_gen_array_init(&slot->ways,
                          sizeof(const char*));

    return d_internal_desc_gen_ways(_gen,
                                    _tokens,
                                    _where,
                                    slot);
}

/**
 * @brief Reads a form line: "form CATEGORY SLOT NAME FEATURES", "-" for
 *        no name or no features.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _texts  the line's words' texts, the key's first.
 * @param[in]     _where  the line's place, for a fault.
 * @param[in,out] _lang   the language.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_form(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _texts,
    const char*                     _where,
    struct dj_desc_gen_lang*        _lang
)
{
    struct dj_desc_gen_form* slot = NULL;
    long                     slot_number = 0;
    int                      held = 1;

    // four words, a category and a slot's number among them
    if ( (_texts->count == 5u) &&
         (d_internal_desc_gen_among(d_desc_gen_str(_texts,
                                                   1u),
                                    dj_internal_desc_gen_categories) >= 0) )
    {
        const char* const number = d_desc_gen_str(_texts,
                                                  2u);

        held = d_desc_gen_digits(_gen,
                                 number,
                                 strlen(number),
                                 _where,
                                 &slot_number);
    }

    // refused, or not a form line: said
    if (held != 0)
    {
        return (held < 0)
                   ? -1
                   : d_desc_gen_fail(_gen,
                                     "%s: form CATEGORY SLOT NAME FEATURES",
                                     _where);
    }

    slot = (struct dj_desc_gen_form*)d_desc_gen_push(_gen,
                                                     &_lang->forms);

    // no memory: said
    if (slot == NULL)
    {
        return -1;
    }

    slot->category = d_desc_gen_str(_texts,
                                    1u);
    slot->slot     = slot_number;
    slot->name     = (strcmp(d_desc_gen_str(_texts,
                                            3u),
                             "-") == 0) ? "" : d_desc_gen_str(_texts,
                                                              3u);
    slot->spec     = (strcmp(d_desc_gen_str(_texts,
                                            4u),
                             "-") == 0) ? "" : d_desc_gen_str(_texts,
                                                              4u);

    return 0;
}

/**
 * @brief Whether a text is a C name: [A-Za-z_][A-Za-z0-9_]*.
 *
 * @param[in] _text  the text.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_is_c_name(
    const char* _text
)
{
    const size_t size = strlen(_text);
    size_t       at   = 0u;

    // a letter or _ first, then letters, digits and _
    return ( (size > 0u)           &&
             ( (_text[0] < '0') ||
               (_text[0] > '9') )  &&
             (d_internal_desc_gen_run(_text,
                                      size,
                                      &at,
                                      "_",
                                      "aA0") == size) ) ? 1 : 0;
}

/**
 * @brief Reads a hook line: "hook NAME FUNCTION".
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _texts  the line's words' texts, the key's first.
 * @param[in]     _where  the line's place, for a fault.
 * @param[in,out] _lang   the language.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_hook(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _texts,
    const char*                     _where,
    struct dj_desc_gen_lang*        _lang
)
{
    const long hook = (_texts->count == 3u)
                          ? d_internal_desc_gen_among(
                                d_desc_gen_str(_texts,
                                               1u),
                                dj_internal_desc_gen_hooks)
                          : -1;

    // not a hook: said, with what followed the key
    if (hook < 0)
    {
        const char* const rest = d_internal_desc_gen_join(_gen,
                                                          _texts,
                                                          1u);

        return (rest != NULL) ? d_desc_gen_fail(_gen,
                                                "%s: no hook %s",
                                                _where,
                                                rest)
                              : -1;
    }

    // not a C name: said
    if (d_internal_desc_gen_is_c_name(d_desc_gen_str(_texts,
                                                     2u)) == 0)
    {
        return d_desc_gen_fail(_gen,
                               "%s: not a C name: %s",
                               _where,
                               d_desc_gen_str(_texts,
                                              2u));
    }

    _lang->hooks[hook] = d_desc_gen_str(_texts,
                                        2u);

    return 0;
}

/**
 * @brief Reads a variant's first line (L34 B): "variant" TAG NAME, its tag
 *        the language's and a subtag.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _texts  the line's words' texts, the key's first.
 * @param[in]     _where  the line's place, for a fault.
 * @param[in,out] _lang   the language, the variant put among its own.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_variant_new(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _texts,
    const char*                     _where,
    struct dj_desc_gen_lang*        _lang
)
{
    const char* const           tag     = (_texts->count > 1u)
                                              ? d_desc_gen_str(_texts,
                                                               1u)
                                              : "";
    struct dj_desc_gen_variant* variant = NULL;

    // too few words, or a tag not the language's: said
    if ( (_texts->count < 3u)                ||
         (strncmp(tag,
                  _lang->tag,
                  strlen(_lang->tag)) != 0)  ||
         (tag[strlen(_lang->tag)] != '-') )
    {
        return d_desc_gen_fail(_gen,
                               "%s: variant TAG NAME, TAG the language's and "
                               "a subtag",
                               _where);
    }

    variant = (struct dj_desc_gen_variant*)d_desc_gen_push(_gen,
                                                           &_lang->variants);

    // no memory: said
    if (variant == NULL)
    {
        return -1;
    }

    variant->tag  = tag;
    variant->name = d_internal_desc_gen_join(_gen,
                                             _texts,
                                             2u);
    d_desc_gen_array_init(&variant->spellings,
                          sizeof(const char*));
    d_desc_gen_array_init(&variant->ize,
                          sizeof(const char*));
    d_desc_gen_array_init(&variant->flags,
                          sizeof(const char*));
    d_desc_gen_array_init(&variant->number_flags,
                          sizeof(const char*));

    return (variant->name != NULL) ? 0 : -1;
}

/**
 * @brief Whether a variant's line has the count of words its key takes:
 *        variant-flags TAG FLAG ...; spell TAG WORD WORD, and "ise" after
 *        them for an -ise (DS115 C); flag TAG LEMMA FLAG.
 *
 * @param[in] _key    the line's key, not "variant".
 * @param[in] _texts  the line's words' texts, the key's first.
 * @return 1 when it has, else 0.
 */
static
int
d_internal_desc_gen_variant_counted(
    const char*                     _key,
    const struct dj_desc_gen_array* _texts
)
{
    // its number flags: one or more
    if (strcmp(_key,
               "variant-flags") == 0)
    {
        return (_texts->count >= 3u);
    }

    // a spelling marked as an -ise
    if ( (_texts->count == 5u) &&
         (strcmp(_key,
                 "spell") == 0) )
    {
        return (strcmp(d_desc_gen_str(_texts,
                                      4u),
                       "ise") == 0);
    }

    return (_texts->count == 4u);
}

/**
 * @brief Keeps a variant's spelling or flag: its two words, in pairs; and,
 *        for a spelling marked "ise", the pair the other way among the words
 *        -ize writes as the language does (DS115 C).
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _key      the line's key: spell or flag.
 * @param[in]     _texts    the line's words' texts, the key's first.
 * @param[in,out] _variant  the variant.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_variant_pair(
    struct dj_desc_gen*             _gen,
    const char*                     _key,
    const struct dj_desc_gen_array* _texts,
    struct dj_desc_gen_variant*     _variant
)
{
    int held = 0;

    // an -ise, which -ize writes as the language does: the pair the other
    // way (DS115 C)
    if (_texts->count == 5u)
    {
        held = d_desc_gen_push_str(_gen,
                                   &_variant->ize,
                                   d_desc_gen_str(_texts,
                                                  3u));
        held = (held == 0) ? d_desc_gen_push_str(_gen,
                                                 &_variant->ize,
                                                 d_desc_gen_str(_texts,
                                                                2u))
                           : -1;
    }

    // a spelling, or a flag: two words
    held = (held == 0) ? d_desc_gen_push_str(_gen,
                                             (_key[0] == 's')
                                                 ? &_variant->spellings
                                                 : &_variant->flags,
                                             d_desc_gen_str(_texts,
                                                            2u))
                       : -1;

    return (held == 0) ? d_desc_gen_push_str(_gen,
                                             (_key[0] == 's')
                                                 ? &_variant->spellings
                                                 : &_variant->flags,
                                             d_desc_gen_str(_texts,
                                                            3u))
                       : -1;
}

/**
 * @brief Reads a variant's line (L34 B): "variant" TAG NAME, which comes
 *        first; "spell" TAG WORD WORD, a word the variant spells otherwise,
 *        and "ise" after them where it is an -ise that a style asking for
 *        -ize writes as the language does (DS115 C); "flag" TAG LEMMA FLAG,
 *        a flag its lexicon adds to the lemma's entry; or "variant-flags"
 *        TAG FLAG ..., its number flags.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _texts  the line's words' texts, the key's first.
 * @param[in]     _where  the line's place, for a fault.
 * @param[in,out] _lang   the language.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_variant(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _texts,
    const char*                     _where,
    struct dj_desc_gen_lang*        _lang
)
{
    const char* const           key     = d_desc_gen_str(_texts,
                                                         0u);
    const char* const           tag     = (_texts->count > 1u)
                                              ? d_desc_gen_str(_texts,
                                                               1u)
                                              : "";
    struct dj_desc_gen_variant* variant = NULL;
    size_t                      i       = 0u;
    int                         held    = 0;

    // variant TAG NAME: a new one
    if (strcmp(key,
               "variant") == 0)
    {
        return d_internal_desc_gen_variant_new(_gen,
                                               _texts,
                                               _where,
                                               _lang);
    }

    // the variant the line names
    for (i = 0u; i < _lang->variants.count; ++i)
    {
        struct dj_desc_gen_variant* const v =
            (struct dj_desc_gen_variant*)d_desc_gen_at(&_lang->variants,
                                                       i);

        if (strcmp(v->tag,
                   tag) == 0)
        {
            variant = v;
        }
    }

    // none, or the wrong count of words: said
    if ( (variant == NULL) ||
         (!d_internal_desc_gen_variant_counted(key,
                                               _texts)) )
    {
        return d_desc_gen_fail(_gen,
                               "%s: %s takes a variant's tag, declared "
                               "before it, and %s",
                               _where,
                               key,
                               (strcmp(key,
                                       "variant-flags") == 0)
                                   ? "its flags"
                                   : (strcmp(key,
                                             "spell") == 0)
                                       ? "two words, and ise after them "
                                         "for an -ise"
                                       : "two words");
    }

    // its number flags
    if (strcmp(key,
               "variant-flags") == 0)
    {
        variant->own_flags = 1;

        for (i = 2u;
             ( (held == 0) &&
               (i < _texts->count) );
             ++i)
        {
            held = d_desc_gen_push_str(_gen,
                                       &variant->number_flags,
                                       d_desc_gen_str(_texts,
                                                      i));
        }

        return held;
    }

    return d_internal_desc_gen_variant_pair(_gen,
                                            key,
                                            _texts,
                                            variant);
}

/**
 * @brief Reads one of language.def's lines but its contractions', by its
 *        key.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _data   the dimensions.
 * @param[in]     _texts  the line's words' texts, the key's first.
 * @param[in]     _where  the line's place, for a fault.
 * @param[in,out] _lang   the language.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_key(
    struct dj_desc_gen*             _gen,
    struct dj_desc_gen_data*        _data,
    const struct dj_desc_gen_array* _texts,
    const char*                     _where,
    struct dj_desc_gen_lang*        _lang
)
{
    const char* const key     = d_desc_gen_str(_texts,
                                               0u);
    const long        profile = d_internal_desc_gen_among(
        key,
        dj_internal_desc_gen_profile);
    size_t            i       = 0u;
    int               held    = 0;

    // language TAG NAME
    if (strcmp(key,
               "language") == 0)
    {
        // too few words: said
        if (_texts->count < 3u)
        {
            return d_desc_gen_fail(_gen,
                                   "%s: language TAG NAME",
                                   _where);
        }

        _lang->tag  = d_desc_gen_str(_texts,
                                     1u);
        _lang->name = d_internal_desc_gen_join(_gen,
                                               _texts,
                                               2u);

        return (_lang->name != NULL) ? 0 : -1;
    }

    // variant TAG NAME, spell TAG WORD WORD, flag TAG LEMMA FLAG,
    // variant-flags TAG FLAG ... (L34 B)
    if ( (strcmp(key,
                 "variant") == 0)  ||
         (strcmp(key,
                 "spell") == 0)    ||
         (strcmp(key,
                 "flag") == 0)     ||
         (strcmp(key,
                 "variant-flags") == 0) )
    {
        return d_internal_desc_gen_variant(_gen,
                                           _texts,
                                           _where,
                                           _lang);
    }

    // a profile's key
    if ( (profile >= 0) ||
         (strcmp(key,
                 "number-flags") == 0) )
    {
        return d_internal_desc_gen_profile(_gen,
                                           profile,
                                           _texts,
                                           _where,
                                           _lang);
    }

    // features DIMENSION=VALUES ...
    if (strcmp(key,
               "features") == 0)
    {
        // each field
        for (i = 1u;
             ( (held == 0) &&
               (i < _texts->count) );
             ++i)
        {
            held = d_internal_desc_gen_feature(_gen,
                                               _data,
                                               d_desc_gen_str(_texts,
                                                              i),
                                               _where,
                                               _lang);
        }

        return held;
    }

    // form, hook
    if (strcmp(key,
               "form") == 0)
    {
        return d_internal_desc_gen_form(_gen,
                                        _texts,
                                        _where,
                                        _lang);
    }

    if (strcmp(key,
               "hook") == 0)
    {
        return d_internal_desc_gen_hook(_gen,
                                        _texts,
                                        _where,
                                        _lang);
    }

    return 1;
}

/**
 * @brief Reads one of language.def's lines: by its key, or ordinals,
 *        contraction, space-before and space.
 *        Long as it reads each key in turn.
 *
 * @param[in,out] _gen     the run.
 * @param[in]     _data    the dimensions.
 * @param[in]     _tokens  the line's words.
 * @param[in]     _where   the line's place, for a fault.
 * @param[in,out] _lang    the language.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_language_line(
    struct dj_desc_gen*             _gen,
    struct dj_desc_gen_data*        _data,
    const struct dj_desc_gen_array* _tokens,
    const char*                     _where,
    struct dj_desc_gen_lang*        _lang
)
{
    struct dj_desc_gen_array texts;  // filled before it is read
    const char*              key  = NULL;
    int                      held = 0;

    d_desc_gen_array_init(&texts,
                          sizeof(const char*));

    // no memory: said
    if (d_internal_desc_gen_texts(_gen,
                                  _tokens,
                                  &texts) != 0)
    {
        return -1;
    }

    key = d_desc_gen_str(&texts,
                         0u);

    // nothing after the key: said
    if (texts.count < 2u)
    {
        return d_desc_gen_fail(_gen,
                               "%s: %s with nothing after it",
                               _where,
                               key);
    }

    held = d_internal_desc_gen_key(_gen,
                                   _data,
                                   &texts,
                                   _where,
                                   _lang);

    // read by its key, or refused
    if (held != 1)
    {
        return held;
    }

    held = d_internal_desc_gen_orthography(_gen,
                                           &texts,
                                           _where,
                                           _lang);

    // read as the orthography's (ordinals, fuse, elision, enclitic,
    // vowels, link), or refused
    if (held != 1)
    {
        return held;
    }

    held = d_internal_desc_gen_invert(_gen,
                                      &texts,
                                      _where,
                                      _lang);

    // read as an inversion's, or refused
    if (held != 1)
    {
        return held;
    }

    // contraction "FORM" "WORDS" ...
    if (strcmp(key,
               "contraction") == 0)
    {
        return d_internal_desc_gen_contraction(_gen,
                                               _tokens,
                                               _where,
                                               _lang);
    }

    // space-before, space: one word
    if ( (strcmp(key,
                 "space-before") == 0) ||
         (strcmp(key,
                 "space") == 0) )
    {
        // more than one: said
        if (texts.count != 2u)
        {
            return d_desc_gen_fail(_gen,
                                   "%s: %s takes one word",
                                   _where,
                                   key);
        }

        *((key[5] == '\0') ? &_lang->space
                           : &_lang->space_before) = d_desc_gen_str(&texts,
                                                                    1u);

        return 0;
    }

    return d_desc_gen_fail(_gen,
                           "%s: not a key: %s",
                           _where,
                           key);
}

/**
 * @brief Makes a language empty, its profile gen_desc.py's defaults.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _data  the dimensions.
 * @param[out]    _lang  the language.
 * @return 0, or -1 for no memory, said.
 */
static
int
d_internal_desc_gen_lang_init(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    struct dj_desc_gen_lang*       _lang
)
{
    static const char* const defaults[D_DESC_GEN_PROFILE] =
    {
        "svo",
        "before",
        "before",
        "yes",
        "no",
        ",",
        "."
    };
    size_t i = 0u;

    memset(_lang,
           0,
           sizeof(*_lang));

    // the profile's defaults
    for (i = 0u; i < D_DESC_GEN_PROFILE; ++i)
    {
        _lang->profile[i] = defaults[i];
    }

    d_desc_gen_array_init(&_lang->number_flags,
                          sizeof(const char*));
    d_desc_gen_array_init(&_lang->forms,
                          sizeof(struct dj_desc_gen_form));
    d_desc_gen_array_init(&_lang->ordinals,
                          sizeof(const char*));
    d_desc_gen_array_init(&_lang->contractions,
                          sizeof(struct dj_desc_gen_contraction));
    d_desc_gen_array_init(&_lang->fuses,
                          sizeof(const char*));
    d_desc_gen_array_init(&_lang->elisions,
                          sizeof(const char*));
    d_desc_gen_array_init(&_lang->enclitics,
                          sizeof(const char*));
    d_desc_gen_array_init(&_lang->vowels,
                          sizeof(const char*));
    d_desc_gen_array_init(&_lang->links,
                          sizeof(const char*));
    d_desc_gen_array_init(&_lang->before,
                          sizeof(const char*));
    d_desc_gen_array_init(&_lang->turned,
                          sizeof(const char*));
    d_desc_gen_array_init(&_lang->variants,
                          sizeof(struct dj_desc_gen_variant));
    _lang->space_before = "";
    _lang->space        = " ";
    _lang->features     = (struct dj_desc_gen_array*)d_desc_gen_alloc(
        _gen,
        (_data->dims.count + 1u) * sizeof(struct dj_desc_gen_array));
    _lang->has          = (unsigned char*)d_desc_gen_alloc(
        _gen,
        _data->dims.count + 1u);

    return ( (_lang->features != NULL) &&
             (_lang->has != NULL) ) ? 0 : -1;
}

/*
d_desc_gen_read_language
  Reads a language's language.def: its tag, name, profile, features, forms,
ordinals, contractions, spaces and hooks.
*/
int
d_desc_gen_read_language(
    struct dj_desc_gen*      _gen,
    const char*              _folder,
    struct dj_desc_gen_data* _data,
    struct dj_desc_gen_lang* _lang
)
{
    char                     path[D_DESC_GEN_PATH];  // filled before it is read
    struct dj_desc_gen_array lines;  // filled before it is read
    const char*              base = strrchr(_folder,
                                            '/');
    size_t                   i    = 0u;
    int                      held = d_desc_gen_path(_gen,
                                                    path,
                                                    _folder,
                                                    "language.def");

    d_desc_gen_array_init(&lines,
                          sizeof(struct dj_desc_gen_line));
    held = (held == 0) ? d_internal_desc_gen_lang_init(_gen,
                                                       _data,
                                                       _lang)
                       : -1;
    held = (held == 0) ? d_desc_gen_logical(_gen,
                                            path,
                                            &lines)
                       : -1;

    // each line
    for (i = 0u;
         ( (held == 0) &&
           (i < lines.count) );
         ++i)
    {
        const struct dj_desc_gen_line* const line =
            (const struct dj_desc_gen_line*)d_desc_gen_at(&lines,
                                                          i);
        const char* const where  = d_internal_desc_gen_where(_gen,
                                                             path,
                                                             line->number);
        struct dj_desc_gen_array tokens;  // filled before it is read

        d_desc_gen_array_init(&tokens,
                              sizeof(struct dj_desc_gen_token));
        held = ( (where != NULL) &&
                 (d_desc_gen_tokens(_gen,
                                    line->text,
                                    where,
                                    &tokens) == 0) )
                   ? d_internal_desc_gen_language_line(_gen,
                                                       _data,
                                                       &tokens,
                                                       where,
                                                       _lang)
                   : -1;
    }

    // no language line, or a tag not its folder's: said
    if ( (held == 0) &&
         (_lang->tag == NULL) )
    {
        held = d_desc_gen_fail(_gen,
                               "%s: no language line",
                               path);
    }

    if ( (held == 0) &&
         (strcmp(_lang->tag,
                 (base != NULL) ? (base + 1) : _folder) != 0) )
    {
        held = d_desc_gen_fail(_gen,
                               "%s: its tag is not its folder's",
                               path);
    }

    return held;
}


//==============================================================================
// 4.  LISTS AND MESSAGES
//==============================================================================

/*
d_desc_gen_read_lists
  Reads a lists file (.def): each line a name and its words.
*/
int
d_desc_gen_read_lists(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _lines
)
{
    struct dj_desc_gen_array lines;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&lines,
                          sizeof(struct dj_desc_gen_line));
    held = d_desc_gen_logical(_gen,
                              _path,
                              &lines);

    // each line
    for (i = 0u;
         ( (held == 0) &&
           (i < lines.count) );
         ++i)
    {
        const struct dj_desc_gen_line* const line =
            (const struct dj_desc_gen_line*)d_desc_gen_at(&lines,
                                                          i);
        const char* const where = d_internal_desc_gen_where(_gen,
                                                            _path,
                                                            line->number);
        struct dj_desc_gen_array  tokens;  // filled before it is read
        struct dj_desc_gen_array  texts;  // filled before it is read
        struct dj_desc_gen_named* slot = NULL;

        d_desc_gen_array_init(&tokens,
                              sizeof(struct dj_desc_gen_token));
        d_desc_gen_array_init(&texts,
                              sizeof(const char*));
        held = ( (where != NULL)                    &&
                 (d_desc_gen_tokens(_gen,
                                    line->text,
                                    where,
                                    &tokens) == 0)  &&
                 (d_internal_desc_gen_texts(_gen,
                                            &tokens,
                                            &texts) == 0) ) ? 0 : -1;
        slot = (held == 0) ? (struct dj_desc_gen_named*)d_desc_gen_push(_gen,
                                                                        _lines)
                           : NULL;
        held = (slot != NULL) ? 0 : -1;

        // its name, and the words after it
        if (held == 0)
        {
            size_t k = 0u;

            slot->name = d_desc_gen_str(&texts,
                                        0u);
            d_desc_gen_array_init(&slot->words,
                                  sizeof(const char*));

            // each word after the name
            for (k = 1u;
                 ( (held == 0) &&
                   (k < texts.count) );
                 ++k)
            {
                held = d_desc_gen_push_str(_gen,
                                           &slot->words,
                                           d_desc_gen_str(&texts,
                                                          k));
            }
        }
    }

    return held;
}

// dj_internal_desc_gen_ways
//   constant: each address's name, by its D_DESC_ADDRESS_*, as a message's
// line for it is keyed (DS140 B).
static const char* const dj_internal_desc_gen_ways[3] =
{
    "formal", "familiar", "infinitive"
};

/**
 * @brief Reads the address of a message's line for one: ".formal",
 *        ".familiar" or ".infinitive" after its key (DS140 B).
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _line     the line.
 * @param[in]     _size     its bytes.
 * @param[in]     _where    its place, for a fault.
 * @param[in,out] _at       at the ".", then past the address.
 * @param[out]    _message  the message: its way.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_message_way(
    struct dj_desc_gen*         _gen,
    const char*                 _line,
    size_t                      _size,
    const char*                 _where,
    size_t*                     _at,
    struct dj_desc_gen_message* _message
)
{
    size_t       way  = 0u;
    const size_t from = ++*_at;

    (void)d_internal_desc_gen_run(_line,
                                  _size,
                                  _at,
                                  "",
                                  "a");

    // the address's name
    for (way = 0u; way < 3u; ++way)
    {
        // this one
        if ( (strlen(dj_internal_desc_gen_ways[way]) == *_at - from) &&
             (strncmp(_line + from,
                      dj_internal_desc_gen_ways[way],
                      *_at - from) == 0) )
        {
            _message->way = (unsigned)way + 1u;

            return 0;
        }
    }

    return d_desc_gen_fail(_gen,
                           "%s: a message's line for an address is "
                           "key.formal, key.familiar or key.infinitive",
                           _where);
}

/**
 * @brief Reads a messages line: "key = text", the text quoted or not; or
 *        "key.familiar = text", a line for an address (DS140 B).
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _line     the line.
 * @param[in]     _where    its place, for a fault.
 * @param[out]    _message  the message.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_message(
    struct dj_desc_gen*         _gen,
    const char*                 _line,
    const char*                 _where,
    struct dj_desc_gen_message* _message
)
{
    const size_t             size = strlen(_line);
    size_t                   at   = 0u;
    size_t                   key  = 0u;
    const char*              text = NULL;
    struct dj_desc_gen_array tokens;  // filled before it is read

    d_desc_gen_array_init(&tokens,
                          sizeof(struct dj_desc_gen_token));

    // a key: a small letter, then small letters, digits and hyphens
    if ( (_line[0] >= 'a') &&
         (_line[0] <= 'z') )
    {
        at = 1u;
        (void)d_internal_desc_gen_run(_line,
                                      size,
                                      &at,
                                      "-",
                                      "a0");
        key = at;
    }

    // a line for an address after the key (DS140 B)
    if ( (key != 0u)         &&
         (_line[at] == '.')  &&
         (d_internal_desc_gen_message_way(_gen,
                                          _line,
                                          size,
                                          _where,
                                          &at,
                                          _message) != 0) )
    {
        return -1;
    }

    (void)d_internal_desc_gen_spaces(_line,
                                     size,
                                     &at);

    // no key, or no "=" after it: said
    if ( (key == 0u) ||
         (_line[at] != '=') )
    {
        return d_desc_gen_fail(_gen,
                               "%s: key = text",
                               _where);
    }

    _message->key = d_desc_gen_copy(_gen,
                                    _line,
                                    key);
    text          = d_desc_gen_strip(_gen,
                                     _line + at + 1u,
                                     1,
                                     1);

    // a quoted value: alone, its text
    if ( (text != NULL) &&
         (text[0] == '"') )
    {
        // not alone, or not quoted: said
        if (d_desc_gen_tokens(_gen,
                              text,
                              _where,
                              &tokens) != 0)
        {
            return -1;
        }

        if ( (tokens.count != 1u) ||
             (((const struct dj_desc_gen_token*)d_desc_gen_at(&tokens,
                                                              0u))->quoted
              == 0) )
        {
            return d_desc_gen_fail(_gen,
                                   "%s: a quoted value, alone",
                                   _where);
        }

        text = ((const struct dj_desc_gen_token*)d_desc_gen_at(&tokens,
                                                               0u))->text;
    }

    _message->text = text;

    return ( (_message->key != NULL) &&
             (text != NULL) ) ? 0 : -1;
}

/**
 * @brief Whether messages have a key.
 *
 * @param[in] _messages  the messages (dj_desc_gen_message).
 * @param[in] _key       the key.
 * @return 1 when one has it, else 0.
 */
static
int
d_internal_desc_gen_has_key(
    const struct dj_desc_gen_array* _messages,
    const char*                     _key
)
{
    size_t k = 0u;

    // each message
    for (k = 0u; k < _messages->count; ++k)
    {
        // this one
        if (strcmp(((const struct dj_desc_gen_message*)d_desc_gen_at(
                                                           _messages,
                                                           k))->key,
                   _key) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/*
d_desc_gen_read_messages
  Reads a messages file (.msg): each line a key and its text, each key once, in
order; its lines for an address checked and not kept.
*/
int
d_desc_gen_read_messages(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _messages
)
{
    return d_desc_gen_read_message_ways(_gen,
                                        _path,
                                        _messages,
                                        NULL);
}

/*
d_desc_gen_read_message_ways
  Each line a key and its text, each key once, in order; a line for an address
after its key's plain line, once for each address, kept in _ways where given.
*/
int
d_desc_gen_read_message_ways(
    struct dj_desc_gen*       _gen,
    const char*               _path,
    struct dj_desc_gen_array* _messages,
    struct dj_desc_gen_array* _ways
)
{
    struct dj_desc_gen_array  none;  // the lines for an address, where
                                     // _ways is NULL
    struct dj_desc_gen_array  lines;  // filled before it is read
    struct dj_desc_gen_array* ways = (_ways != NULL) ? _ways : &none;
    size_t                    i    = 0u;
    size_t                    k    = 0u;
    int                       held = 0;

    d_desc_gen_array_init(&none,
                          sizeof(struct dj_desc_gen_message));
    d_desc_gen_array_init(&lines,
                          sizeof(struct dj_desc_gen_line));
    held = d_desc_gen_logical(_gen,
                              _path,
                              &lines);

    // each line
    for (i = 0u;
         ( (held == 0) &&
           (i < lines.count) );
         ++i)
    {
        const struct dj_desc_gen_line* const line =
            (const struct dj_desc_gen_line*)d_desc_gen_at(&lines,
                                                          i);
        const char* const where = d_internal_desc_gen_where(_gen,
                                                            _path,
                                                            line->number);
        struct dj_desc_gen_message  message = { NULL, NULL, 0u };
        struct dj_desc_gen_message* slot    = NULL;
        struct dj_desc_gen_array*   into    = NULL;

        held = (where != NULL) ? d_internal_desc_gen_message(_gen,
                                                             line->text,
                                                             where,
                                                             &message)
                               : -1;

        into = (message.way == 0u) ? _messages : ways;

        // a key twice, or for an address twice: said
        for (k = 0u;
             ( (held == 0) &&
               (k < into->count) );
             ++k)
        {
            const struct dj_desc_gen_message* const other =
                (const struct dj_desc_gen_message*)d_desc_gen_at(into,
                                                                 k);

            held = ( (strcmp(other->key,
                             message.key) == 0) &&
                     (other->way == message.way) )
                       ? d_desc_gen_fail(_gen,
                                         "%s: %s twice",
                                         where,
                                         message.key)
                       : 0;
        }

        // a line for an address: after its key's plain line
        held = ( (held == 0)          &&
                 (message.way != 0u)  &&
                 (!d_internal_desc_gen_has_key(_messages,
                                               message.key)) )
                   ? d_desc_gen_fail(_gen,
                                     "%s: %s's line for an address before "
                                     "its plain line, or with none",
                                     where,
                                     message.key)
                   : held;
        slot = (held == 0) ? (struct dj_desc_gen_message*)d_desc_gen_push(
                                                              _gen,
                                                              into)
                           : NULL;
        held = (slot != NULL) ? 0 : -1;

        // kept
        if (held == 0)
        {
            *slot = message;
        }
    }

    return held;
}

// dj_internal_desc_gen_index
//   struct: an engine message's name, and its index.
struct dj_internal_desc_gen_index
{
    const char* key;
    long        index;
};

/**
 * @brief Reads one "#define D_DESC_MESSAGE_NAME N" at a mark, as the pattern
 *        D_DESC_MESSAGE_([A-Z_]+)\s+(\d+)u reads it.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _text   desc_language.h's text.
 * @param[in]     _size   its bytes.
 * @param[in]     _start  the place past the mark.
 * @param[out]    _found  the name, in small letters, each _ a -, and N.
 * @return 0, 1 where the mark starts none, or -1, said.
 */
static
int
d_internal_desc_gen_engine_message(
    struct dj_desc_gen*                _gen,
    const char*                        _text,
    size_t                             _size,
    size_t                             _start,
    struct dj_internal_desc_gen_index* _found
)
{
    size_t      at    = _start;
    size_t      name  = d_internal_desc_gen_run(_text,
                                                _size,
                                                &at,
                                                "_",
                                                "A");
    int         held  = 1;
    char*       key   = NULL;
    size_t      i     = 0u;

    // NAME, white space, N, "u"
    if ( (name > 0u) &&
         (d_internal_desc_gen_spaces(_text,
                                     _size,
                                     &at) > 0u) )
    {
        held = d_internal_desc_gen_number(_gen,
                                          _text,
                                          _size,
                                          &at,
                                          "inc/djinterp/c/desc/"
                                          "desc_language.h",
                                          &_found->index);
        held = ( (held == 0) &&
                 (_text[at] != 'u') ) ? 1 : held;
    }

    // not one, or refused
    if (held != 0)
    {
        return held;
    }

    key = d_desc_gen_copy(_gen,
                          _text + _start,
                          name);

    // small letters, each _ a -
    for (i = 0u;
         ( (key != NULL) &&
           (i < name) );
         ++i)
    {
        key[i] = (key[i] == '_') ? '-' : (char)(key[i] - 'A' + 'a');
    }

    _found->key = key;

    return (key != NULL) ? 0 : -1;
}

/*
d_desc_gen_engine_messages
  The engine's messages' names, in order: each "#define D_DESC_MESSAGE_NAME Nu"
of desc_language.h, sorted by its N and, for the same N, kept in the file's
order, its NAME in small letters, each _ a -.
*/
int
d_desc_gen_engine_messages(
    struct dj_desc_gen*       _gen,
    struct dj_desc_gen_array* _keys
)
{
    static const char        mark[] = "#define D_DESC_MESSAGE_";
    char                     path[D_DESC_GEN_PATH];  // filled before it is read
    struct dj_desc_gen_array found;  // filled before it is read
    char*                    text   = NULL;
    size_t                   size   = 0u;
    const char*              at     = NULL;
    size_t                   i      = 0u;
    size_t                   k      = 0u;
    int                      held   = d_desc_gen_path(_gen,
                                                      path,
                                                      _gen->root,
                                                      "inc/djinterp/c/desc/"
                                                      "desc_language.h");

    d_desc_gen_array_init(&found,
                          sizeof(struct dj_internal_desc_gen_index));
    held = (held == 0) ? d_desc_gen_read(_gen,
                                         path,
                                         &text,
                                         &size)
                       : -1;
    at   = text;

    // each mark, in the file's order
    while ( (held == 0) &&
            ( (at = strstr(at,
                           mark)) != NULL) )
    {
        struct dj_internal_desc_gen_index one = { NULL, 0 };

        held = d_internal_desc_gen_engine_message(
            _gen,
            text,
            size,
            (size_t)(at - text) + sizeof(mark) - 1u,
            &one);
        at  += 1;

        // one: kept, in order by its index, after those of the same
        if (held == 0)
        {
            struct dj_internal_desc_gen_index* const slot =
                (struct dj_internal_desc_gen_index*)d_desc_gen_push(_gen,
                                                                    &found);

            held = (slot != NULL) ? 0 : -1;

            // moved up past those of a greater index
            for (k = found.count - 1u;
                 ( (held == 0) &&
                   (k > 0u) );
                 --k)
            {
                struct dj_internal_desc_gen_index* const before =
                    (struct dj_internal_desc_gen_index*)d_desc_gen_at(&found,
                                                                      k - 1u);

                // a greater index before it: moved past
                if (before->index <= one.index)
                {
                    break;
                }

                *(struct dj_internal_desc_gen_index*)d_desc_gen_at(&found,
                                                                   k) = *before;
            }

            // in its place
            if (held == 0)
            {
                *(struct dj_internal_desc_gen_index*)d_desc_gen_at(&found,
                                                                   k) = one;
            }
        }

        held = (held == 1) ? 0 : held;
    }

    // the names, in that order
    for (i = 0u;
         ( (held == 0) &&
           (i < found.count) );
         ++i)
    {
        held = d_desc_gen_push_str(
                   _gen,
                   _keys,
                   ((const struct dj_internal_desc_gen_index*)d_desc_gen_at(
                                                                  &found,
                                                                  i))->key);
    }

    return held;
}


//==============================================================================
// 5.  CONSTRUCTIONS
//==============================================================================

/**
 * @brief A .gram line without the comment after it: from a # after a space
 *        or tab and outside quotes, as desc_grammar.c reads it; in the
 *        meaning, after "=>", a backslash in a quote takes the character
 *        after it.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _line  the line.
 * @return the line, or NULL for no memory, said.
 */
static
const char*
d_internal_desc_gen_gram_uncomment(
    struct dj_desc_gen* _gen,
    const char*         _line
)
{
    const size_t size    = strlen(_line);
    int          quoted  = 0;
    int          meaning = 0;
    size_t       i       = 0u;

    // each byte: the marks are ASCII
    for (i = 0u; i < size; ++i)
    {
        const char c = _line[i];

        // in a quote: its end, or a backslash's next byte passed
        if (quoted != 0)
        {
            // a backslash in the meaning: the next byte passed
            if ( (c == '\\')     &&
                 (meaning != 0)  &&
                 (i + 1u < size) )
            {
                ++i;
            }
            else if (c == '"')
            {
                quoted = 0;
            }
        }
        else if (c == '"')
        {
            quoted = 1;
        }
        else if ( (c == '=') &&
                  (_line[i + 1u] == '>') )
        {
            meaning = 1;
        }
        else if ( (c == '#')  &&
                  (i > 0u)    &&
                  ( (_line[i - 1u] == ' ') ||
                    (_line[i - 1u] == '\t') ) )
        {
            size_t end = i;

            // back over spaces and tabs
            while ( (end > 0u) &&
                    ( (_line[end - 1u] == ' ') ||
                      (_line[end - 1u] == '\t') ) )
            {
                --end;
            }

            return d_desc_gen_copy(_gen,
                                   _line,
                                   end);
        }
    }

    return _line;
}

/**
 * @brief Whether an ASCII character is a word's for a pattern's \b.
 *
 * @param[in] _c  the character.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_is_word(
    char _c
)
{
    return ( ( (_c >= 'a') &&
               (_c <= 'z') )  ||
             ( (_c >= 'A') &&
               (_c <= 'Z') )  ||
             ( (_c >= '0') &&
               (_c <= '9') )  ||
             (_c == '_') ) ? 1 : 0;
}

/**
 * @brief Reads a construction line as gen_desc.py's pattern
 *        ^([A-Z][A-Z0-9]*)\s+([a-z][a-z0-9.\-]*)\b(.*)$ read it: the name the
 *        longest that a word's edge ends.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _line   the line.
 * @param[in]     _where  the file, for a fault.
 * @param[out]    _gram   the construction, where the line is one.
 * @return 0, 1 for a line that is not one, or -1, said.
 */
static
int
d_internal_desc_gen_gram_line(
    struct dj_desc_gen*      _gen,
    const char*              _line,
    const char*              _where,
    struct dj_desc_gen_gram* _gram
)
{
    const size_t size = strlen(_line);
    size_t       at   = 0u;
    size_t       cat  = 0u;
    size_t       name = 0u;
    size_t       k    = 0u;

    // a capital, then capitals and digits, then white space
    if ( (_line[0] < 'A') ||
         (_line[0] > 'Z') )
    {
        return 1;
    }

    at  = 1u;
    (void)d_internal_desc_gen_run(_line,
                                  size,
                                  &at,
                                  "",
                                  "A0");
    cat = at;

    // no white space, or no small letter after it: not one
    if ( (d_internal_desc_gen_spaces(_line,
                                     size,
                                     &at) == 0u)  ||
         (_line[at] < 'a')                        ||
         (_line[at] > 'z') )
    {
        return 1;
    }

    name = at++;
    (void)d_internal_desc_gen_run(_line,
                                  size,
                                  &at,
                                  ".-",
                                  "a0");

    // a character outside ASCII after the name: refused (\b's \w)
    if ( (at < size) &&
         ((unsigned char)_line[at] >= 0x80u) )
    {
        return d_desc_gen_fail(_gen,
                               "%s: a construction's name followed by a "
                               "character outside ASCII, which desc_gen "
                               "does not read",
                               _where);
    }

    // the longest name a word's edge ends
    for (k = at; k > name; --k)
    {
        const int left  = d_internal_desc_gen_is_word(_line[k - 1u]);
        const int right = (k < size) ? d_internal_desc_gen_is_word(_line[k])
                                     : 0;

        // an edge
        if (left != right)
        {
            break;
        }
    }

    // none: not one
    if (k == name)
    {
        return 1;
    }

    _gram->category = d_desc_gen_copy(_gen,
                                      _line,
                                      cat);
    _gram->name     = d_desc_gen_copy(_gen,
                                      _line + name,
                                      k - name);
    _gram->line     = d_internal_desc_gen_gram_uncomment(_gen,
                                                         _line);
    _gram->line     = (_gram->line != NULL) ? d_desc_gen_strip(_gen,
                                                               _gram->line,
                                                               1,
                                                               1)
                                            : NULL;

    return ( (_gram->category != NULL)  &&
             (_gram->name != NULL)      &&
             (_gram->line != NULL) ) ? 0 : -1;
}

/*
d_desc_gen_constructions
  A .gram's constructions: each line that is one, but expect and open lines,
which go into the pack with the others.
*/
int
d_desc_gen_constructions(
    struct dj_desc_gen*             _gen,
    const struct dj_desc_gen_array* _lines,
    const char*                     _where,
    struct dj_desc_gen_array*       _out
)
{
    size_t i    = 0u;
    int    held = 0;

    // each line
    for (i = 0u;
         ( (held >= 0) &&
           (i < _lines->count) );
         ++i)
    {
        const char* const       line = d_desc_gen_str(_lines,
                                                      i);
        struct dj_desc_gen_gram gram = { NULL, NULL, NULL };

        // expect and open lines: none
        if ( ( (strncmp(line,
                        "expect",
                        6u) == 0) &&
               ( (line[6] == ' ') ||
                 (line[6] == '\t') ) ) ||
             ( (strncmp(line,
                        "open",
                        4u) == 0) &&
               ( (line[4] == ' ') ||
                 (line[4] == '\t') ) ) )
        {
            continue;
        }

        held = d_internal_desc_gen_gram_line(_gen,
                                             line,
                                             _where,
                                             &gram);

        // one: kept
        if (held == 0)
        {
            struct dj_desc_gen_gram* const slot =
                (struct dj_desc_gen_gram*)d_desc_gen_push(_gen,
                                                          _out);

            held = (slot != NULL) ? 0 : -1;

            // kept
            if (slot != NULL)
            {
                *slot = gram;
            }
        }
    }

    return (held < 0) ? -1 : 0;
}
