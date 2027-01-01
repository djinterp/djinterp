/*******************************************************************************
* djinterp [tools]                                              desc_gen_rules.c
*
*   desc_gen's reading of a language's morphology.rules, as gen_desc.py read
* it: its letter classes, lists and heads, and its rules, each line's
* conditions and actions shared by every form the line names: a form's, a
* lemma's ("lemma" first) or a form's other spelling's ("other" first, DS173
* A).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/desc_gen/desc_gen_rules.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../inc/djinterp/tools/desc_gen/desc_gen.h"  // corresponding header

// std
#include <string.h>  // memchr, strchr, strcmp, strlen, strncmp, strstr


/*
TABLE OF CONTENTS
=================
1.  PIECES
2.  CONDITIONS AND ACTIONS
3.  LINES
4.  THE FILE
*/


//==============================================================================
// 1.  PIECES
//==============================================================================

// dj_internal_desc_gen_flag
//   struct: a flag a condition may name, and its bit.
struct dj_internal_desc_gen_flag
{
    const char* name;
    long        bit;
};

// dj_internal_desc_gen_flags
//   constant: the flags (D_DESC_FLAG_*), as gen_desc.py's FLAGS.
static const struct dj_internal_desc_gen_flag dj_internal_desc_gen_flags[] =
{
    { "an",           0x0001L },
    { "a",            0x0002L },
    { "invariant",    0x0004L },
    { "plural-only",  0x0008L },
    { "mass",         0x0010L },
    { "the",          0x0020L },
    { "double",       0x0040L },
    { "function",     0x0080L },
    { "spelled",      0x0100L },
    { "aspirate",     0x0200L },
    { "ungraded",     0x0400L },
    { "more",         0x0800L },
    { "state",        0x1000L },
    { "familiar",     0x2000L },
    { "unaccusative", 0x4000L },
    { "read",         0x8000L },
    { "say",          0x10000L },
    { "clitic",       0x20000L },
    { NULL,           0L },
};

// dj_internal_desc_gen_reading
//   struct: what reading a morphology needs: the language's forms, the
// morphology so far, the line's place, and the line's forms.
struct dj_internal_desc_gen_reading
{
    const struct dj_desc_gen_lang* lang;
    struct dj_desc_gen_rules*      rules;
    const char*                    where;
    struct dj_desc_gen_array       targets;
};

// dj_internal_desc_gen_target
//   struct: a form a rule line names: its category and slot.
struct dj_internal_desc_gen_target
{
    const char* category;
    long        slot;
};

/**
 * @brief A form's slot, by its category and name ("base" for the form with
 *        none), the last form of the two named, as gen_desc.py's slots.
 *
 * @param[in]  _lang      the language.
 * @param[in]  _category  the category.
 * @param[in]  _name      the form's name.
 * @param[in]  _size      its bytes.
 * @param[out] _slot      its slot.
 * @return 1 where the category has the form, else 0.
 */
static
int
d_internal_desc_gen_slot(
    const struct dj_desc_gen_lang* _lang,
    const char*                    _category,
    const char*                    _name,
    size_t                         _size,
    long*                          _slot
)
{
    size_t i     = 0u;
    int    found = 0;

    // each form, the last of a name winning
    for (i = 0u; i < _lang->forms.count; ++i)
    {
        const struct dj_desc_gen_form* const form =
            (const struct dj_desc_gen_form*)d_desc_gen_at(&_lang->forms,
                                                          i);
        const char* const name = (form->name[0] != '\0') ? form->name
                                                         : "base";

        // the category's form of that name
        if ( (strcmp(form->category,
                     _category) == 0)  &&
             (strlen(name) == _size)   &&
             (strncmp(name,
                      _name,
                      _size) == 0) )
        {
            *_slot = form->slot;
            found  = 1;
        }
    }

    return found;
}

/**
 * @brief The place of a class, by its name, the first of that name.
 *
 * @param[in] _rules  the morphology.
 * @param[in] _name   the name.
 * @param[in] _size   its bytes.
 * @return the place, or -1.
 */
static
long
d_internal_desc_gen_class(
    const struct dj_desc_gen_rules* _rules,
    const char*                     _name,
    size_t                          _size
)
{
    size_t i = 0u;

    // each class, in order
    for (i = 0u; i < _rules->classes.count; ++i)
    {
        const struct dj_desc_gen_class* const klass =
            (const struct dj_desc_gen_class*)d_desc_gen_at(&_rules->classes,
                                                           i);

        // found
        if ( (strlen(klass->name) == _size) &&
             (strncmp(klass->name,
                      _name,
                      _size) == 0) )
        {
            return (long)i;
        }
    }

    return -1;
}

/**
 * @brief An ends= pattern: its letters, and a class as [X] made the byte
 *        that is the class's place plus 1.
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _reading  the reading.
 * @param[in]     _text     the pattern.
 * @param[out]    _out      the pattern made.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_pattern(
    struct dj_desc_gen*                        _gen,
    const struct dj_internal_desc_gen_reading* _reading,
    const char*                                _text,
    const char**                               _out
)
{
    struct dj_desc_gen_text out  = { NULL, 0u, 0u, 0u };
    const size_t            size = strlen(_text);
    size_t                  i    = 0u;
    int                     held = d_desc_gen_put(_gen,
                                                  &out,
                                                  "",
                                                  0u);

    // each character, or class
    while ( (held == 0) &&
            (i < size) )
    {
        const char* const close = (_text[i] == '[')
                                      ? strchr(_text + i,
                                               ']')
                                      : NULL;
        long              place = 0;
        char              byte  = 0;

        // a letter: kept
        if (_text[i] != '[')
        {
            held = d_desc_gen_put(_gen,
                                  &out,
                                  _text + i,
                                  1u);
            ++i;
            continue;
        }

        // no ]: said
        if (close == NULL)
        {
            return d_desc_gen_fail(_gen,
                                   "%s: an unclosed [ in %s",
                                   _reading->where,
                                   _text);
        }

        place = d_internal_desc_gen_class(_reading->rules,
                                          _text + i + 1u,
                                          (size_t)(close - _text) - i - 1u);

        // no class of that name: said
        if (place < 0)
        {
            return d_desc_gen_fail(_gen,
                                   "%s: no class %.*s",
                                   _reading->where,
                                   (int)((size_t)(close - _text) - i - 1u),
                                   _text + i + 1u);
        }

        byte = (char)(place + 1);
        held = d_desc_gen_put(_gen,
                              &out,
                              &byte,
                              1u);
        i    = (size_t)(close - _text) + 1u;
    }

    *_out = out.data;

    return held;
}

/**
 * @brief Splits a text at each of a character, as Python's str.split(c).
 *
 * @param[in,out] _gen     the run's memory.
 * @param[in]     _text    the text.
 * @param[in]     _c       the character.
 * @param[out]    _pieces  the pieces (const char*), put at its end.
 * @return 0, or -1 for no memory, said.
 */
static
int
d_internal_desc_gen_split_at(
    struct dj_desc_gen*       _gen,
    const char*               _text,
    char                      _c,
    struct dj_desc_gen_array* _pieces
)
{
    const char* at   = _text;
    int         held = 0;

    // each piece, to each character, the last to the end
    while (held == 0)
    {
        const char* const next = strchr(at,
                                        _c);
        const size_t      size = (next != NULL) ? (size_t)(next - at)
                                                : strlen(at);

        held = d_desc_gen_push_str(_gen,
                                   _pieces,
                                   d_desc_gen_copy(_gen,
                                                   at,
                                                   size));

        // the last: done
        if (next == NULL)
        {
            break;
        }

        at = next + 1;
    }

    return held;
}


//==============================================================================
// 2.  CONDITIONS AND ACTIONS
//==============================================================================

/**
 * @brief Reads an in= or listed= condition's value: a list the morphology
 *        has, or a form of the first form's category.
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _reading  the reading.
 * @param[in]     _value    the value.
 * @param[in,out] _test     the condition, its kind set.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_named_test(
    struct dj_desc_gen*                        _gen,
    const struct dj_internal_desc_gen_reading* _reading,
    const char*                                _value,
    struct dj_desc_gen_test*                   _test
)
{
    const struct dj_internal_desc_gen_target* const first =
        (const struct dj_internal_desc_gen_target*)d_desc_gen_at(
            &_reading->targets,
            0u);
    size_t i = 0u;

    // listed=FORM: a form of the first form's category
    if (strcmp(_test->kind,
               "LISTED") == 0)
    {
        return (d_internal_desc_gen_slot(_reading->lang,
                                         first->category,
                                         _value,
                                         strlen(_value),
                                         &_test->number) != 0)
                   ? 0
                   : d_desc_gen_fail(_gen,
                                     "%s: %s has no form %s",
                                     _reading->where,
                                     first->category,
                                     _value);
    }

    // in=LIST: each list, by name
    for (i = 0u; i < _reading->rules->lists.count; ++i)
    {
        const struct dj_desc_gen_named* const list =
            (const struct dj_desc_gen_named*)d_desc_gen_at(
                &_reading->rules->lists,
                i);

        // found
        if (strcmp(list->name,
                   _value) == 0)
        {
            _test->list = list->name;

            return 0;
        }
    }

    return d_desc_gen_fail(_gen,
                           "%s: no list %s",
                           _reading->where,
                           _value);
}

/**
 * @brief Reads a key=value condition's value: ends=, in=, flag=, listed=.
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _reading  the reading.
 * @param[in]     _value    the value.
 * @param[in,out] _test     the condition, its kind set.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_keyed(
    struct dj_desc_gen*                        _gen,
    const struct dj_internal_desc_gen_reading* _reading,
    const char*                                _value,
    struct dj_desc_gen_test*                   _test
)
{
    struct dj_desc_gen_array pieces;  // filled before it is read
    size_t                   i    = 0u;
    size_t                   k    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&pieces,
                          sizeof(const char*));

    // in= and listed=: a name
    if ( (strcmp(_test->kind,
                 "IN") == 0) ||
         (strcmp(_test->kind,
                 "LISTED") == 0) )
    {
        return d_internal_desc_gen_named_test(_gen,
                                              _reading,
                                              _value,
                                              _test);
    }

    held = d_internal_desc_gen_split_at(_gen,
                                        _value,
                                        '|',
                                        &pieces);

    // ends=P|P...: each pattern; flag=F|F...: each a flag
    for (i = 0u;
         ( (held == 0) &&
           (i < pieces.count) );
         ++i)
    {
        const char* const piece = d_desc_gen_str(&pieces,
                                                 i);
        const char*       made  = piece;

        // a pattern made, or a flag looked for
        if (_test->kind[0] == 'E')
        {
            held = d_internal_desc_gen_pattern(_gen,
                                               _reading,
                                               piece,
                                               &made);
        }
        else
        {
            // the flag of that name
            for (k = 0u; dj_internal_desc_gen_flags[k].name != NULL; ++k)
            {
                // found
                if (strcmp(dj_internal_desc_gen_flags[k].name,
                           piece) == 0)
                {
                    break;
                }
            }

            held = (dj_internal_desc_gen_flags[k].name != NULL)
                       ? 0
                       : d_desc_gen_fail(_gen,
                                         "%s: no flag %s",
                                         _reading->where,
                                         piece);
            _test->number |= dj_internal_desc_gen_flags[k].bit;
        }

        held = (held == 0) ? d_desc_gen_push_str(_gen,
                                                 &_test->texts,
                                                 made)
                           : -1;
    }

    return held;
}

/**
 * @brief Reads a size condition, size>=N, size>N or size<N.
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _reading  the reading.
 * @param[in]     _word     the condition, past its "!".
 * @param[out]    _test     the condition.
 * @return 0, 1 for a word that is not one, or -1, said.
 */
static
int
d_internal_desc_gen_size(
    struct dj_desc_gen*                        _gen,
    const struct dj_internal_desc_gen_reading* _reading,
    const char*                                _word,
    struct dj_desc_gen_test*                   _test
)
{
    size_t at   = 4u;
    int    held = 0;

    // not "size"
    if (strncmp(_word,
                "size",
                4u) != 0)
    {
        return 1;
    }

    // >=, >, <
    if (strncmp(_word + 4u,
                ">=",
                2u) == 0)
    {
        _test->kind = "SIZE_GE";
        at          = 6u;
    }
    else if ( (_word[4] == '>') ||
              (_word[4] == '<') )
    {
        _test->kind = (_word[4] == '>') ? "SIZE_GT" : "SIZE_LT";
        at          = 5u;
    }
    else
    {
        return 1;
    }

    held = d_desc_gen_digits(_gen,
                             _word + at,
                             strlen(_word + at),
                             _reading->where,
                             &_test->number);

    return held;
}

/**
 * @brief Reads a condition: capital, size>=N, ends=, in=, flag=, listed=,
 *        groups=N, each perhaps after a "!" that negates it.
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _reading  the reading.
 * @param[in]     _word     the condition.
 * @param[out]    _test     the condition read.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_test(
    struct dj_desc_gen*                        _gen,
    const struct dj_internal_desc_gen_reading* _reading,
    const char*                                _word,
    struct dj_desc_gen_test*                   _test
)
{
    static const char* const keys[] =
    {
        "ends=",
        "in=",
        "flag=",
        "listed=",
        NULL
    };
    static const char* const kinds[] =
    {
        "ENDS",
        "IN",
        "FLAG",
        "LISTED"
    };
    const char* const w    = (_word[0] == '!') ? (_word + 1) : _word;
    size_t            i    = 0u;
    int               held = 0;

    d_desc_gen_array_init(&_test->texts,
                          sizeof(const char*));
    _test->negate = (_word[0] == '!') ? 1 : 0;

    // capital
    if (strcmp(w,
               "capital") == 0)
    {
        _test->kind = "CAPITAL";

        return 0;
    }

    held = d_internal_desc_gen_size(_gen,
                                    _reading,
                                    w,
                                    _test);

    // a size, or refused
    if (held <= 0)
    {
        return held;
    }

    // a key and its value
    for (i = 0u; keys[i] != NULL; ++i)
    {
        // this key
        if (strncmp(w,
                    keys[i],
                    strlen(keys[i])) == 0)
        {
            _test->kind = kinds[i];

            return d_internal_desc_gen_keyed(_gen,
                                             _reading,
                                             w + strlen(keys[i]),
                                             _test);
        }
    }

    // groups=N, which counts class V
    held = (strncmp(w,
                    "groups=",
                    7u) == 0) ? d_desc_gen_digits(_gen,
                                                  w + 7u,
                                                  strlen(w + 7u),
                                                  _reading->where,
                                                  &_test->number)
                              : 1;

    // not a condition, or refused: said
    if (held != 0)
    {
        return (held < 0) ? -1 : d_desc_gen_fail(_gen,
                                                 "%s: not a condition: %s",
                                                 _reading->where,
                                                 _word);
    }

    _test->kind  = "GROUPS";
    _test->klass = d_internal_desc_gen_class(_reading->rules,
                                             "V",
                                             1u) + 1;

    return (_test->klass > 0)
               ? 0
               : d_desc_gen_fail(_gen,
                                 "%s: groups= counts class V, and there is "
                                 "none",
                                 _reading->where);
}

/**
 * @brief Reads an action: keep, none, +@, -N, +TEXT, =FORM or as=FORM.
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _reading  the reading.
 * @param[in]     _word     the action.
 * @param[out]    _step     the action read.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_step(
    struct dj_desc_gen*                        _gen,
    const struct dj_internal_desc_gen_reading* _reading,
    const char*                                _word,
    struct dj_desc_gen_step*                   _step
)
{
    const struct dj_internal_desc_gen_target* const first =
        (const struct dj_internal_desc_gen_target*)d_desc_gen_at(
            &_reading->targets,
            0u);
    const char* form = NULL;
    size_t      at   = 0u;
    int         held = 1;

    // keep, none, +@
    if ( (strcmp(_word,
                 "keep") == 0)  ||
         (strcmp(_word,
                 "none") == 0)  ||
         (strcmp(_word,
                 "+@") == 0) )
    {
        _step->kind = (_word[0] == 'k') ? "KEEP"
                    : (_word[0] == 'n') ? "NONE"
                                        : "DOUBLE";

        return 0;
    }

    // -N: drops N
    held = (_word[0] == '-') ? d_desc_gen_digits(_gen,
                                                 _word + 1,
                                                 strlen(_word + 1),
                                                 _reading->where,
                                                 &_step->number)
                             : 1;

    // dropped, or refused
    if (held <= 0)
    {
        _step->kind = "DROP";

        return held;
    }

    // +TEXT: adds it
    if (_word[0] == '+')
    {
        _step->kind = "ADD";
        _step->text = _word + 1;

        return 0;
    }

    // =FORM, as=FORM: small letters after
    form = (_word[0] == '=') ? (_word + 1)
         : (strncmp(_word,
                    "as=",
                    3u) == 0) ? (_word + 3)
                              : NULL;
    at   = 0u;

    // each a small letter, one at least
    while ( (form != NULL)     &&
            (form[at] >= 'a')  &&
            (form[at] <= 'z') )
    {
        ++at;
    }

    // not an action: said
    if ( (form == NULL)  ||
         (at == 0u)      ||
         (form[at] != '\0') )
    {
        return d_desc_gen_fail(_gen,
                               "%s: not an action: %s",
                               _reading->where,
                               _word);
    }

    _step->kind = (_word[0] == '=') ? "LISTED" : "AS";

    return (d_internal_desc_gen_slot(_reading->lang,
                                     first->category,
                                     form,
                                     at,
                                     &_step->number) != 0)
               ? 0
               : d_desc_gen_fail(_gen,
                                 "%s: %s has no form %s",
                                 _reading->where,
                                 first->category,
                                 form);
}


//==============================================================================
// 3.  LINES
//==============================================================================

/**
 * @brief Passes white space.
 *
 * @param[in]     _text  the text.
 * @param[in,out] _at    the place; past the white space.
 * @return how many bytes it passed.
 */
static
size_t
d_internal_desc_gen_skip(
    const char* _text,
    size_t*     _at
)
{
    const size_t size  = strlen(_text);
    const size_t start = *_at;
    size_t       step  = 0u;

    // each white space character
    while ( (*_at < size) &&
            ( (step = d_desc_gen_space(_text,
                                       size,
                                       *_at)) > 0u) )
    {
        *_at += step;
    }

    return *_at - start;
}

/**
 * @brief A class's letters: its words' letters, a word "!Y" adding plain
 *        class Y's and making the class their complement.
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _reading  the reading.
 * @param[in]     _text     the words.
 * @param[out]    _letters  the letters.
 * @param[out]    _comp     1 for a complement.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_letters(
    struct dj_desc_gen*                        _gen,
    const struct dj_internal_desc_gen_reading* _reading,
    const char*                                _text,
    struct dj_desc_gen_text*                   _letters,
    int*                                       _comp
)
{
    struct dj_desc_gen_array words;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&words,
                          sizeof(const char*));
    held = d_desc_gen_split(_gen,
                            _text,
                            &words);
    held = (held == 0) ? d_desc_gen_put(_gen,
                                        _letters,
                                        "",
                                        0u)
                       : -1;

    // each word: letters, or a plain class's
    for (i = 0u;
         ( (held == 0) &&
           (i < words.count) );
         ++i)
    {
        const char* const               word = d_desc_gen_str(&words,
                                                              i);
        const long                      base =
            (word[0] == '!') ? d_internal_desc_gen_class(_reading->rules,
                                                         word + 1,
                                                         strlen(word + 1))
                             : -1;
        const struct dj_desc_gen_class* plain =
            (base >= 0) ? (const struct dj_desc_gen_class*)d_desc_gen_at(
                &_reading->rules->classes,
                (size_t)base)
                        : NULL;

        // letters
        if (word[0] != '!')
        {
            held = d_desc_gen_put(_gen,
                                  _letters,
                                  word,
                                  strlen(word));
            continue;
        }

        *_comp = 1;

        // no plain class of that name: said
        if ( (plain == NULL) ||
             (plain->complement != 0) )
        {
            return d_desc_gen_fail(_gen,
                                   "%s: !%s names no plain class",
                                   _reading->where,
                                   word + 1);
        }

        held = d_desc_gen_put(_gen,
                              _letters,
                              plain->letters,
                              strlen(plain->letters));
    }

    return held;
}

/**
 * @brief Reads a class line: "class X = letters", a word "!Y" adding a
 *        plain class's letters and making the class their complement.
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _reading  the reading.
 * @param[in]     _line     the line, which starts "class ".
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_class_line(
    struct dj_desc_gen*                        _gen,
    const struct dj_internal_desc_gen_reading* _reading,
    const char*                                _line
)
{
    struct dj_desc_gen_text   letters = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_class* slot    = NULL;
    size_t                    at      = 5u;
    size_t                    name    = 0u;
    int                       comp    = 0;
    int                       held    = 0;

    (void)d_internal_desc_gen_skip(_line,
                                   &at);
    name = at;

    // a capital, then white space, "=", and the letters
    if ( (_line[at] >= 'A') &&
         (_line[at] <= 'Z') )
    {
        ++at;
        (void)d_internal_desc_gen_skip(_line,
                                       &at);
    }

    // not "class X = letters": said
    if ( (at == name) ||
         (_line[at] != '=') )
    {
        return d_desc_gen_fail(_gen,
                               "%s: class X = letters",
                               _reading->where);
    }

    held = d_internal_desc_gen_letters(_gen,
                                       _reading,
                                       _line + at + 1u,
                                       &letters,
                                       &comp);
    slot = (held == 0) ? (struct dj_desc_gen_class*)d_desc_gen_push(
        _gen,
        &_reading->rules->classes)
                       : NULL;

    // kept
    if (slot != NULL)
    {
        slot->name       = d_desc_gen_copy(_gen,
                                           _line + name,
                                           1u);
        slot->letters    = letters.data;
        slot->complement = comp;
    }

    return (slot != NULL) ? 0 : -1;
}

/**
 * @brief A named entry of the morphology, a list or a head: the one of the
 *        name, or a new one at the end, as a Python dict keeps a key's
 *        first place.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _array  the lists (dj_desc_gen_named) or heads
 *                        (dj_desc_gen_head).
 * @param[in]     _name   the name.
 * @return the entry, or NULL for no memory, said.
 */
static
void*
d_internal_desc_gen_entry(
    struct dj_desc_gen*       _gen,
    struct dj_desc_gen_array* _array,
    const char*               _name
)
{
    size_t i = 0u;

    // each entry: a name is the first member of both
    for (i = 0u; i < _array->count; ++i)
    {
        const char* const* const name =
            (const char* const*)d_desc_gen_at(_array,
                                              i);

        // found
        if (strcmp(*name,
                   _name) == 0)
        {
            return d_desc_gen_at(_array,
                                 i);
        }
    }

    return d_desc_gen_push(_gen,
                           _array);
}

/**
 * @brief Reads a head line's value: before "TEXT" | last.
 *
 * @param[in]     _line   the line.
 * @param[in,out] _at     the value's place; the text's start.
 * @param[out]    _size   the text's bytes.
 * @return 0, or 1 where it is not that.
 */
static
int
d_internal_desc_gen_head_value(
    const char* _line,
    size_t*     _at,
    size_t*     _size
)
{
    size_t            at    = *_at + 6u;
    const char*       close = NULL;
    size_t            text  = 0u;

    // "before", white space, a quote
    if ( (strncmp(_line + *_at,
                  "before",
                  6u) != 0)                     ||
         (d_internal_desc_gen_skip(_line,
                                   &at) == 0u)  ||
         (_line[at] != '"') )
    {
        return 1;
    }

    text  = at + 1u;
    close = strchr(_line + text,
                   '"');

    // no closing quote: not that
    if (close == NULL)
    {
        return 1;
    }

    at = (size_t)(close - _line) + 1u;
    (void)d_internal_desc_gen_skip(_line,
                                   &at);

    // "|", white space, "last", the end
    if (_line[at] != '|')
    {
        return 1;
    }

    ++at;
    (void)d_internal_desc_gen_skip(_line,
                                   &at);

    // "last" and nothing after
    if (strcmp(_line + at,
               "last") != 0)
    {
        return 1;
    }

    *_at   = text;
    *_size = (size_t)(close - _line) - text;

    return 0;
}

/**
 * @brief Reads a list line, "list name = words", or a head line,
 *        'head category = before "TEXT" | last', into the morphology's
 *        lists or heads, a name read again replacing its value in its place.
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _reading  the reading.
 * @param[in]     _line     the line, which starts "list " or "head ".
 * @param[in]     _head     1 for a head line.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_named_line(
    struct dj_desc_gen*                        _gen,
    const struct dj_internal_desc_gen_reading* _reading,
    const char*                                _line,
    int                                        _head
)
{
    size_t      at   = 5u;
    size_t      name = 0u;
    size_t      end  = 0u;
    size_t      size = 0u;
    const char* key  = NULL;
    int         held = 1;

    (void)d_internal_desc_gen_skip(_line,
                                   &at);
    name = at;

    // the name's small letters
    while ( (_line[at] >= 'a') &&
            (_line[at] <= 'z') )
    {
        ++at;
    }

    end = at;
    (void)d_internal_desc_gen_skip(_line,
                                   &at);

    // a name and "=": the value after the white space after it
    if ( (end > name) &&
         (_line[at] == '=') )
    {
        ++at;
        (void)d_internal_desc_gen_skip(_line,
                                       &at);
        held = (_head != 0) ? d_internal_desc_gen_head_value(_line,
                                                             &at,
                                                             &size)
                            : 0;
    }

    // not such a line: said
    if (held != 0)
    {
        return d_desc_gen_fail(_gen,
                               (_head != 0)
                                   ? "%s: head CATEGORY = before \"TEXT\" "
                                     "| last"
                                   : "%s: list name = words",
                               _reading->where);
    }

    key = d_desc_gen_copy(_gen,
                          _line + name,
                          end - name);

    // a head: its text
    if (_head != 0)
    {
        struct dj_desc_gen_head* const head =
            (key != NULL)
                ? (struct dj_desc_gen_head*)d_internal_desc_gen_entry(
                                                _gen,
                                                &_reading->rules->heads,
                                                key)
                : NULL;

        // kept
        if (head != NULL)
        {
            head->category = key;
            head->text     = d_desc_gen_copy(_gen,
                                             _line + at,
                                             size);
        }

        return (head != NULL) ? 0 : -1;
    }

    // a list: its words
    {
        struct dj_desc_gen_named* const list =
            (key != NULL)
                ? (struct dj_desc_gen_named*)d_internal_desc_gen_entry(
                                                 _gen,
                                                 &_reading->rules->lists,
                                                 key)
                : NULL;

        // no memory: said
        if (list == NULL)
        {
            return -1;
        }

        list->name = key;
        d_desc_gen_array_init(&list->words,
                              sizeof(const char*));

        return d_desc_gen_split(_gen,
                                _line + at,
                                &list->words);
    }
}

/**
 * @brief Reads a rule line's forms: "CATEGORY FORM, CATEGORY FORM, ...",
 *        each split at its first space.
 *
 * @param[in,out] _gen      the run.
 * @param[in,out] _reading  the reading; its targets made.
 * @param[in]     _text     the forms.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_targets(
    struct dj_desc_gen*                  _gen,
    struct dj_internal_desc_gen_reading* _reading,
    const char*                          _text
)
{
    struct dj_desc_gen_array pieces;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&pieces,
                          sizeof(const char*));
    d_desc_gen_array_init(&_reading->targets,
                          sizeof(struct dj_internal_desc_gen_target));
    held = d_internal_desc_gen_split_at(_gen,
                                        _text,
                                        ',',
                                        &pieces);

    // each form named
    for (i = 0u;
         ( (held == 0) &&
           (i < pieces.count) );
         ++i)
    {
        const char* const target = d_desc_gen_strip(_gen,
                                                    d_desc_gen_str(&pieces,
                                                                   i),
                                                    1,
                                                    1);
        const char* const space  = (target != NULL) ? strchr(target,
                                                             ' ')
                                                    : NULL;
        const char* const form   = (space != NULL) ? (space + 1) : "";
        const char* const cat    = (target != NULL)
                                       ? d_desc_gen_copy(
                                             _gen,
                                             target,
                                             (space != NULL)
                                                 ? (size_t)(space - target)
                                                 : strlen(target))
                                       : NULL;
        struct dj_internal_desc_gen_target* slot = NULL;
        long                                 at   = 0;

        // no memory: said
        if (cat == NULL)
        {
            return -1;
        }

        // no such form: said
        if (d_internal_desc_gen_slot(_reading->lang,
                                     cat,
                                     form,
                                     strlen(form),
                                     &at) == 0)
        {
            return d_desc_gen_fail(_gen,
                                   "%s: %s has no form %s",
                                   _reading->where,
                                   cat,
                                   form);
        }

        slot = (struct dj_internal_desc_gen_target*)d_desc_gen_push(
            _gen,
            &_reading->targets);
        held = (slot != NULL) ? 0 : -1;

        // kept
        if (slot != NULL)
        {
            slot->category = cat;
            slot->slot     = at;
        }
    }

    return held;
}

/**
 * @brief Splits a rule line as gen_desc.py's pattern
 *        ^(lemma\s+)?(.*?)\s*:\s*(.*?)\s*=>\s*(.*)$ did: its forms to the
 *        first ":", its conditions to the first "=>" after it, its actions
 *        after that; and "other" first, as "lemma" is, for a form's other
 *        spelling (DS173 A).
 *
 * @param[in,out] _gen      the run's memory.
 * @param[in]     _line     the line.
 * @param[out]    _reverse  its way, D_DESC_RULES_TO_*: 1 for a lemma rule, 2
 *                          for an other spelling's, else 0.
 * @param[out]    _parts    the forms, conditions and actions.
 * @return 0, 1 where it is not a rule, or -1 for no memory, said.
 */
static
int
d_internal_desc_gen_rule_parts(
    struct dj_desc_gen* _gen,
    const char*         _line,
    int*                _reverse,
    const char**        _parts
)
{
    size_t            at    = 0u;
    size_t            start = 0u;
    const char*       colon = NULL;
    const char*       arrow = NULL;

    // lemma and white space: a lemma rule; other and white space, an other
    // spelling's
    *_reverse = 0;

    if (strncmp(_line,
                "lemma",
                5u) == 0)
    {
        at = 5u;
        *_reverse = (d_internal_desc_gen_skip(_line,
                                              &at) > 0u) ? 1 : 0;
        start     = (*_reverse != 0) ? at : 0u;
    }
    else if (strncmp(_line,
                     "other",
                     5u) == 0)
    {
        at = 5u;
        *_reverse = (d_internal_desc_gen_skip(_line,
                                              &at) > 0u) ? 2 : 0;
        start     = (*_reverse != 0) ? at : 0u;
    }

    colon = strchr(_line + start,
                   ':');
    arrow = (colon != NULL) ? strstr(colon + 1,
                                     "=>")
                            : NULL;

    // no ":" with "=>" after it: not a rule
    if (arrow == NULL)
    {
        *_reverse = 0;

        return 1;
    }

    _parts[0] = d_desc_gen_strip(_gen,
                                 d_desc_gen_copy(_gen,
                                                 _line + start,
                                                 (size_t)(colon - _line) -
                                                     start),
                                 0,
                                 1);
    _parts[1] = d_desc_gen_strip(_gen,
                                 d_desc_gen_copy(_gen,
                                                 colon + 1,
                                                 (size_t)(arrow - colon) -
                                                     1u),
                                 1,
                                 1);
    _parts[2] = d_desc_gen_strip(_gen,
                                 arrow + 2,
                                 1,
                                 0);

    return ( (_parts[0] != NULL)  &&
             (_parts[1] != NULL)  &&
             (_parts[2] != NULL) ) ? 0 : -1;
}

/**
 * @brief Reads a rule line's conditions and actions, shared by its forms.
 *
 * @param[in,out] _gen      the run.
 * @param[in]     _reading  the reading.
 * @param[in]     _parts    the conditions' and actions' texts.
 * @param[out]    _tests    the conditions.
 * @param[out]    _steps    the actions.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_rule_words(
    struct dj_desc_gen*                        _gen,
    const struct dj_internal_desc_gen_reading* _reading,
    const char* const*                         _parts,
    struct dj_desc_gen_array*                  _tests,
    struct dj_desc_gen_array*                  _steps
)
{
    struct dj_desc_gen_array words;  // filled before it is read
    struct dj_desc_gen_array actions;  // filled before it is read
    size_t                   i    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&words,
                          sizeof(const char*));
    d_desc_gen_array_init(&actions,
                          sizeof(const char*));
    held = ( (d_desc_gen_split(_gen,
                               _parts[1],
                               &words) == 0) &&
             (d_desc_gen_split(_gen,
                               _parts[2],
                               &actions) == 0) ) ? 0 : -1;

    // each condition
    for (i = 0u;
         ( (held == 0) &&
           (i < words.count) );
         ++i)
    {
        struct dj_desc_gen_test* const test =
            (struct dj_desc_gen_test*)d_desc_gen_push(_gen,
                                                      _tests);

        held = (test != NULL) ? d_internal_desc_gen_test(_gen,
                                                         _reading,
                                                         d_desc_gen_str(&words,
                                                                        i),
                                                         test)
                              : -1;
    }

    // each action
    for (i = 0u;
         ( (held == 0) &&
           (i < actions.count) );
         ++i)
    {
        struct dj_desc_gen_step* const step =
            (struct dj_desc_gen_step*)d_desc_gen_push(_gen,
                                                      _steps);

        held = (step != NULL) ? d_internal_desc_gen_step(_gen,
                                                         _reading,
                                                         d_desc_gen_str(
                                                             &actions,
                                                             i),
                                                         step)
                              : -1;
    }

    // none: said
    if ( (held == 0) &&
         (_steps->count == 0u) )
    {
        held = d_desc_gen_fail(_gen,
                               "%s: a rule with nothing to do",
                               _reading->where);
    }

    return held;
}

/**
 * @brief Reads a rule line: its forms, conditions and actions, a rule for
 *        each form, all sharing the line's conditions and actions.
 *
 * @param[in,out] _gen      the run.
 * @param[in,out] _reading  the reading.
 * @param[in]     _line     the line.
 * @param[in]     _number   its number.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_rule_line(
    struct dj_desc_gen*                  _gen,
    struct dj_internal_desc_gen_reading* _reading,
    const char*                          _line,
    size_t                               _number
)
{
    const char*               parts[3] = { NULL, NULL, NULL };
    struct dj_desc_gen_array* tests    = NULL;
    struct dj_desc_gen_array* steps    = NULL;
    int                       reverse  = 0;
    size_t                    i        = 0u;
    int                       held     = d_internal_desc_gen_rule_parts(
        _gen,
        _line,
        &reverse,
        parts);

    // not a rule, or no memory: said
    if (held != 0)
    {
        return (held < 0) ? -1 : d_desc_gen_fail(_gen,
                                                 "%s: not a rule",
                                                 _reading->where);
    }

    tests = (struct dj_desc_gen_array*)d_desc_gen_alloc(_gen,
                                                        sizeof(*tests));
    steps = (struct dj_desc_gen_array*)d_desc_gen_alloc(_gen,
                                                        sizeof(*steps));

    // no memory: said
    if ( (tests == NULL) ||
         (steps == NULL) )
    {
        return -1;
    }

    d_desc_gen_array_init(tests,
                          sizeof(struct dj_desc_gen_test));
    d_desc_gen_array_init(steps,
                          sizeof(struct dj_desc_gen_step));
    held = d_internal_desc_gen_targets(_gen,
                                       _reading,
                                       parts[0]);
    held = (held == 0) ? d_internal_desc_gen_rule_words(_gen,
                                                        _reading,
                                                        parts,
                                                        tests,
                                                        steps)
                       : -1;

    // a rule for each form
    for (i = 0u;
         ( (held == 0) &&
           (i < _reading->targets.count) );
         ++i)
    {
        const struct dj_internal_desc_gen_target* const target =
            (const struct dj_internal_desc_gen_target*)d_desc_gen_at(
                &_reading->targets,
                i);
        struct dj_desc_gen_rule* const rule =
            (struct dj_desc_gen_rule*)d_desc_gen_push(_gen,
                                                      &_reading->rules->rules);

        held = (rule != NULL) ? 0 : -1;

        // its form, the line's conditions and actions
        if (rule != NULL)
        {
            rule->category = target->category;
            rule->form     = target->slot;
            rule->reverse  = reverse;
            rule->line     = _number;
            rule->source   = _reading->rules->sources;
            rule->tests    = tests;
            rule->steps    = steps;
        }
    }

    _reading->rules->sources += 1u;

    return held;
}


//==============================================================================
// 4.  THE FILE
//==============================================================================

/*
d_desc_gen_read_rules
  Reads a language's morphology.rules: its classes, lists, heads and rules, into
the language.
*/
int
d_desc_gen_read_rules(
    struct dj_desc_gen*      _gen,
    const char*              _path,
    struct dj_desc_gen_lang* _lang
)
{
    struct dj_internal_desc_gen_reading reading;  // filled before it is read
    struct dj_desc_gen_array            lines;  // filled before it is read
    size_t                              i    = 0u;
    int                                 held = 0;

    reading.lang  = _lang;
    reading.rules = &_lang->rules;
    reading.where = NULL;
    d_desc_gen_array_init(&reading.targets,
                          sizeof(struct dj_internal_desc_gen_target));
    d_desc_gen_array_init(&_lang->rules.classes,
                          sizeof(struct dj_desc_gen_class));
    d_desc_gen_array_init(&_lang->rules.lists,
                          sizeof(struct dj_desc_gen_named));
    d_desc_gen_array_init(&_lang->rules.heads,
                          sizeof(struct dj_desc_gen_head));
    d_desc_gen_array_init(&_lang->rules.rules,
                          sizeof(struct dj_desc_gen_rule));
    d_desc_gen_array_init(&lines,
                          sizeof(struct dj_desc_gen_line));
    _lang->rules.sources = 0u;
    held = d_desc_gen_logical(_gen,
                              _path,
                              &lines);

    // each line, by its first word
    for (i = 0u;
         ( (held == 0) &&
           (i < lines.count) );
         ++i)
    {
        const struct dj_desc_gen_line* const line =
            (const struct dj_desc_gen_line*)d_desc_gen_at(&lines,
                                                          i);
        struct dj_desc_gen_text where = { NULL, 0u, 0u, 0u };

        held          = d_desc_gen_format(_gen,
                                          &where,
                                          "%s:%lu",
                                          d_desc_gen_rel(_gen,
                                                         _path),
                                          (unsigned long)line->number);
        reading.where = where.data;

        // a class, a list, a head, or a rule
        if (held != 0)
        {
            break;
        }
        else if (strncmp(line->text,
                         "class ",
                         6u) == 0)
        {
            held = d_internal_desc_gen_class_line(_gen,
                                                  &reading,
                                                  line->text);
        }
        else if ( (strncmp(line->text,
                           "list ",
                           5u) == 0) ||
                  (strncmp(line->text,
                           "head ",
                           5u) == 0) )
        {
            held = d_internal_desc_gen_named_line(_gen,
                                                  &reading,
                                                  line->text,
                                                  (line->text[0] == 'h'));
        }
        else
        {
            held = d_internal_desc_gen_rule_line(_gen,
                                                 &reading,
                                                 line->text,
                                                 line->number);
        }
    }

    return held;
}
