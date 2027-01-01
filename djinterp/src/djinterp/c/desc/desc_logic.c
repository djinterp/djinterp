/*******************************************************************************
* djinterp [desc]                                                   desc_logic.c
*
*   A domain's declarations of what its sentences mean (desc_logic.h; DS99 A):
* the logic part of its pack, a line each, and each line's templates read with
* the session's own grammar. A template is said with a phrase of its slot's kind
* where each slot is, "a stack holds a number", read as any sentence is, and
* its meaning, those phrases made slots, is the pattern a sentence that means it
* fits. A fact's and an action's pattern gives its name and its arguments, in
* the order the domain declares their kinds; a define line's, the form its
* sentence has by the lines declared; a refuse line's, a message.
*
*   Nothing is read until a form is asked for (d_desc_internal_logic_make), so
* that a session that loads packs one after another builds its tables once. A
* template the session's words do not read is left out, and the rest read; a
* check says which (d_desc_logic_check).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_logic.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_logic.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, free, malloc, realloc
#include <string.h>  // memcpy, memset, strchr, strcmp, strlen, strncmp
// djinterp
#include "./desc_internal.h"  // the session, terms, arenas, section 8
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t to uintptr_t


//==============================================================================
// 1.  LINES
//==============================================================================

// dj_internal_desc_kind_names
//   constant: each class a kind line names, by D_INTERNAL_DESC_KIND_*.
static const char* const dj_internal_desc_kind_names[] =
{
    "", "own", "thing", "number", "whole", "word", "text", "any", NULL
};

// dj_internal_desc_shape_names
//   constant: each shape a refuse line names, by D_INTERNAL_DESC_SHAPE_*.
static const char* const dj_internal_desc_shape_names[] =
{
    "question", "statement", "command", "time", "more", "not", "or", "rule",
    "none", "other", NULL
};

/**
 * @brief Why a line is refused, "line N: ...", into the caller's room; one too
 *        long is cut, and ends "...".
 *
 * @param[out] _why       the reason; NULL writes none.
 * @param[in]  _capacity  its size in bytes.
 * @param[in]  _line      the line's number.
 * @param[in]  _format    the reason's format, with one %s.
 * @param[in]  _what      what fills it.
 * @return D_DESC_BAD_TEXT.
 */
static int
d_internal_desc_logic_bad(
    char*       _why,
    size_t      _capacity,
    uint32_t    _line,
    const char* _format,
    const char* _what
)
{
    char said[D_CFG_DESC_REPORT_TEXT] = { 0 };
    int  size                         = 0;

    // no room for a reason
    if ( (_why == NULL) ||
         (_capacity == 0u) )
    {
        return D_DESC_BAD_TEXT;
    }

    size = snprintf(said,
                    sizeof(said),
                    _format,
                    _what);
    (void)snprintf(_why,
                   _capacity,
                   "line %lu: %s%s",
                   (unsigned long)_line,
                   said,
                   (size >= (int)sizeof(said)) ? "..." : "");

    return D_DESC_BAD_TEXT;
}

/**
 * @brief Whether a byte is a space of a line's: a space, a tab or a carriage
 *        return.
 *
 * @param[in] _c  the byte.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_logic_space(
    char _c
)
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             (_c == '\r') ) ? 1 : 0;
}

/**
 * @brief A line cut to what it says, in place: its comment, from a # that
 *        begins it or follows a space, and the spaces at its ends gone.
 *
 * @param[in,out] _line  the line, NUL-ended.
 * @return its first byte that is not a space.
 */
static char*
d_internal_desc_logic_cut(
    char* _line
)
{
    size_t end = 0u;

    // to its comment, or its end
    for (end = 0; _line[end] != '\0'; ++end)
    {
        // a comment begins the line or follows a space
        if ( (_line[end] == '#') &&
             ( (end == 0u) ||
               (d_internal_desc_logic_space(_line[end - 1u])) ) )
        {
            break;
        }
    }

    // the spaces at its end
    while ( (end > 0u) &&
            (d_internal_desc_logic_space(_line[end - 1u])) )
    {
        --end;
    }

    _line[end] = '\0';

    // the spaces it begins with
    while (d_internal_desc_logic_space(*_line))
    {
        ++_line;
    }

    return _line;
}

/**
 * @brief A line's next word, NUL-ended in place.
 *
 * @param[in,out] _rest  what is left of the line; then what follows the word
 *                       and the spaces after it.
 * @return the word, "" at the line's end.
 */
static char*
d_internal_desc_logic_word(
    char** _rest
)
{
    char* word = *_rest;
    char* at   = word;

    // to a space or the end
    while ( (*at != '\0') &&
            (!d_internal_desc_logic_space(*at)) )
    {
        ++at;
    }

    // the word ended, the spaces after it passed
    while (d_internal_desc_logic_space(*at))
    {
        *at++ = '\0';
    }

    *_rest = at;

    return word;
}

/**
 * @brief Whether a line, or what is left of one, begins with a word: it, then a
 *        space or the end.
 *
 * @param[in] _text  the text.
 * @param[in] _word  the word.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_logic_begins(
    const char* _text,
    const char* _word
)
{
    const size_t size = strlen(_word);

    return ( (strncmp(_text,
                      _word,
                      size) == 0) &&
             ( (_text[size] == '\0') ||
               (d_internal_desc_logic_space(_text[size])) ) ) ? 1 : 0;
}

/**
 * @brief The template after a line's ":".
 *
 * @param[in,out] _rest  what is left of the line, from the ":".
 * @return the template, or NULL for no ":" there, or nothing after it.
 */
static char*
d_internal_desc_logic_said(
    char* _rest
)
{
    char* said = NULL;

    // no ":" by itself
    if (!d_internal_desc_logic_begins(_rest,
                                      ":"))
    {
        return NULL;
    }

    said = d_internal_desc_logic_cut(_rest + 1);

    return (said[0] != '\0') ? said : NULL;
}

/**
 * @brief A define line's "=", between spaces.
 *
 * @param[in] _rest  the line after "define".
 * @return where it is, or NULL for none.
 */
static char*
d_internal_desc_logic_equals(
    char* _rest
)
{
    // each "=", for one with a space on either side
    for (char* at = strchr(_rest,
                           '=');
         at != NULL;
         at = strchr(at + 1,
                     '='))
    {
        if ( (at != _rest)                          &&
             (d_internal_desc_logic_space(at[-1]))  &&
             (d_internal_desc_logic_space(at[1])) )
        {
            return at;
        }
    }

    return NULL;
}

/**
 * @brief A word's place in a list of names.
 *
 * @param[in] _names  the names, NULL after the last.
 * @param[in] _word   the word.
 * @return its place, or -1 for none.
 */
static int
d_internal_desc_logic_place(
    const char* const* _names,
    const char*        _word
)
{
    // the names, for the word
    for (int i = 0; _names[i] != NULL; ++i)
    {
        if (strcmp(_names[i],
                   _word) == 0)
        {
            return i;
        }
    }

    return -1;
}

/**
 * @brief A kind line's: "NAME CLASS : PHRASE, PHRASE ...", or "NAME CLASS of
 *        NAME : PHRASE ...", a kind of one declared above it.
 *
 * @param[in,out] _logic     the declarations: the kind added.
 * @param[in,out] _rest      the line after "kind".
 * @param[in]     _line      its number.
 * @param[out]    _why       why it is refused.
 * @param[in]     _capacity  _why's size in bytes.
 * @return D_DESC_OK or D_DESC_BAD_TEXT.
 */
static int
d_internal_desc_logic_kind(
    struct dj_desc_logic* _logic,
    char*                 _rest,
    uint32_t              _line,
    char*                 _why,
    size_t                _capacity
)
{
    const char* name  = d_internal_desc_logic_word(&_rest);
    const char* klass = d_internal_desc_logic_word(&_rest);
    const char* colon = d_internal_desc_logic_word(&_rest);
    const char* of    = "";
    size_t      above = 0u;
    const int   place = d_internal_desc_logic_place(dj_internal_desc_kind_names,
                                                    klass);

    // the kind it is of, and the colon after it
    if (strcmp(colon,
               "of") == 0)
    {
        of    = d_internal_desc_logic_word(&_rest);
        colon = d_internal_desc_logic_word(&_rest);
    }

    // a name, a class there is, and how a slot of it is said
    if ( (name[0] == '\0')   ||
         (place < 1)         ||
         (strcmp(colon,
                 ":") != 0)  ||
         (_rest[0] == '\0') )
    {
        return d_internal_desc_logic_bad(_why,
                                         _capacity,
                                         _line,
                                         "a kind is \"kind NAME CLASS : PHRASE"
                                         "\", its class own, thing, number, "
                                         "whole, word, text or any, not '%s'",
                                         klass);
    }

    // the kind it is of, declared above, for the one named
    while ( (of[0] != '\0')               &&
            (above < _logic->kind_count)  &&
            (strcmp(_logic->kinds[above].name,
                    of) != 0) )
    {
        ++above;
    }

    // none of the name; and only a thing is of a kind of things
    if ( (of[0] != '\0') &&
         ( (above >= _logic->kind_count)               ||
           (place != (int)D_INTERNAL_DESC_KIND_THING)  ||
           (_logic->kinds[above].klass != D_INTERNAL_DESC_KIND_THING) ) )
    {
        return d_internal_desc_logic_bad(_why,
                                         _capacity,
                                         _line,
                                         "a kind is of a kind of things "
                                         "declared above it, and a thing "
                                         "itself, not of '%s'",
                                         of);
    }

    // one of the name already
    for (size_t i = 0; i < _logic->kind_count; ++i)
    {
        if (strcmp(_logic->kinds[i].name,
                   name) == 0)
        {
            return d_internal_desc_logic_bad(_why,
                                             _capacity,
                                             _line,
                                             "a second kind %s",
                                             name);
        }
    }

    // no room for it
    if (_logic->kind_count >= (size_t)D_CFG_DESC_LOGIC_KINDS)
    {
        return d_internal_desc_logic_bad(_why,
                                         _capacity,
                                         _line,
                                         "more kinds than "
                                         "D_CFG_DESC_LOGIC_KINDS, at %s",
                                         name);
    }

    _logic->kinds[_logic->kind_count].name   = name;
    _logic->kinds[_logic->kind_count].phrase = _rest;
    _logic->kinds[_logic->kind_count].klass  = (uint8_t)place;
    _logic->kinds[_logic->kind_count].of     =
        (uint8_t)((of[0] != '\0') ? above + 1u : 0u);
    ++_logic->kind_count;

    return D_DESC_OK;
}

/*
d_desc_internal_logic_named
  Each kind, for the one of the name.
*/
size_t
d_desc_internal_logic_named(
    const struct dj_desc_logic* _logic,
    const char*                 _name
)
{
    size_t i = 0u;

    // each before it
    while ( (i < _logic->kind_count) &&
            (strcmp(_logic->kinds[i].name,
                    _name) != 0) )
    {
        ++i;
    }

    return i;
}

/*
d_desc_internal_logic_is
  The kind, what it is of, and what that is of, each declared above the one of
it, so that it ends.
*/
int
d_desc_internal_logic_is(
    const struct dj_desc_logic* _logic,
    size_t                      _kind,
    size_t                      _of
)
{
    // each it is of, to the one asked
    while ( (_kind < _logic->kind_count) &&
            (_kind != _of) )
    {
        // of no other
        if (_logic->kinds[_kind].of == 0u)
        {
            return 0;
        }

        _kind = (size_t)_logic->kinds[_kind].of - 1u;
    }

    return (_kind < _logic->kind_count) ? 1 : 0;
}

/**
 * @brief The slot that begins at a text's "<": "<number>", "<number 2>".
 *
 * @param[in]  _logic  the declarations: their kinds.
 * @param[in]  _text   the text, at the "<".
 * @param[out] _slot   the slot: its kind and its number.
 * @return its length, its brackets among it; 0 for one the domain does not
 *         declare.
 */
static size_t
d_internal_desc_logic_slot(
    const struct dj_desc_logic*   _logic,
    const char*                   _text,
    struct dj_internal_desc_slot* _slot
)
{
    const char* close = strchr(_text,
                               '>');
    size_t      size  = (close != NULL) ? (size_t)(close - _text) - 1u : 0u;
    size_t      name  = size;

    memset(_slot,
           0,
           sizeof(*_slot));
    _slot->number = 1u;

    // a number after its kind: one digit
    if ( (size > 2u)           &&
         (_text[size] >= '1')  &&
         (_text[size] <= '9')  &&
         (_text[size - 1u] == ' ') )
    {
        _slot->number = (uint8_t)(_text[size] - '0');
        name          = size - 2u;
    }

    // the kinds, for the one named
    for (size_t i = 0; i < _logic->kind_count; ++i)
    {
        if ( (strlen(_logic->kinds[i].name) == name) &&
             (memcmp(_logic->kinds[i].name,
                     _text + 1,
                     name) == 0) )
        {
            _slot->kind = (uint8_t)i;

            return size + 2u;
        }
    }

    return 0u;
}

/**
 * @brief A template's slots among a fact's or an action's arguments: each it
 *        does not have yet put in, in the order the kinds are declared.
 *
 * @param[in]     _logic     the declarations: their kinds.
 * @param[in,out] _atom      the fact or the action.
 * @param[in]     _template  the template.
 * @return D_DESC_OK; D_DESC_BAD_TEXT for a slot not declared, or more than
 *         D_CFG_DESC_SLOTS.
 */
static int
d_internal_desc_logic_args(
    const struct dj_desc_logic*   _logic,
    struct dj_internal_desc_atom* _atom,
    const char*                   _template
)
{
    struct dj_internal_desc_slot slot;  // filled before it is read

    // each slot of the template
    for (const char* at = strchr(_template,
                                 '<');
         at != NULL;
         at = strchr(at + 1,
                     '<'))
    {
        size_t k    = 0u;
        int    same = 0;

        // not one the domain declares
        if (d_internal_desc_logic_slot(_logic,
                                       at,
                                       &slot) == 0u)
        {
            return D_DESC_BAD_TEXT;
        }

        // its place: after those of kinds before it, and lower numbers
        for (k = 0;
             ( (k < _atom->count) &&
               ( (_atom->args[k].kind < slot.kind) ||
                 ( (_atom->args[k].kind == slot.kind) &&
                   (_atom->args[k].number < slot.number) ) ) );
             ++k)
        {
        }

        same = ( (k < _atom->count)                  &&
                 (_atom->args[k].kind == slot.kind)  &&
                 (_atom->args[k].number == slot.number) );

        // one it has
        if (same)
        {
            continue;
        }

        // no room for another
        if (_atom->count >= (unsigned)D_CFG_DESC_SLOTS)
        {
            return D_DESC_BAD_TEXT;
        }

        // those after it move up
        for (size_t j = _atom->count; j > k; --j)
        {
            _atom->args[j] = _atom->args[j - 1u];
        }

        _atom->args[k] = slot;
        ++_atom->count;
    }

    return D_DESC_OK;
}

/**
 * @brief A fact's or an action's name found among those declared, or added.
 *
 * @param[in,out] _logic  the declarations.
 * @param[in]     _name   the name.
 * @param[in]     _act    1 for an action, 0 for a fact.
 * @return the fact or the action; NULL where the name is the other's.
 */
static struct dj_internal_desc_atom*
d_internal_desc_logic_atom(
    struct dj_desc_logic* _logic,
    const char*           _name,
    int                   _act
)
{
    // those declared, for the name
    for (size_t i = 0; i < _logic->atom_count; ++i)
    {
        if (strcmp(_logic->atoms[i].name,
                   _name) == 0)
        {
            return (_logic->atoms[i].act == (uint8_t)_act) ? &_logic->atoms[i]
                                                           : NULL;
        }
    }

    _logic->atoms[_logic->atom_count].name = _name;
    _logic->atoms[_logic->atom_count].act  = (uint8_t)_act;

    return &_logic->atoms[_logic->atom_count++];
}

/**
 * @brief A refuse line's: "KEY : TEMPLATE", or "KEY SHAPE".
 *
 * @param[in,out] _logic     the declarations: the line, or the shape's key, put
 *                           in.
 * @param[in]     _key       the message's key.
 * @param[in]     _rest      the line after it.
 * @param[in]     _line      its number.
 * @param[out]    _why       why it is refused.
 * @param[in]     _capacity  _why's size in bytes.
 * @return D_DESC_OK or D_DESC_BAD_TEXT.
 */
static int
d_internal_desc_logic_refuse(
    struct dj_desc_logic* _logic,
    const char*           _key,
    char*                 _rest,
    uint32_t              _line,
    char*                 _why,
    size_t                _capacity
)
{
    struct dj_internal_desc_line* line  = &_logic->lines[_logic->line_count];
    char*                         said  = d_internal_desc_logic_said(_rest);
    int                           shape = 0;

    // a message the pack does not have
    if (d_desc_pack_say(_logic->pack,
                        _key) == NULL)
    {
        return d_internal_desc_logic_bad(_why,
                                         _capacity,
                                         _line,
                                         "its pack has no message %s",
                                         _key);
    }

    // a template
    if (said != NULL)
    {
        line->name   = _key;
        line->left   = said;
        line->number = _line;
        line->what   = D_INTERNAL_DESC_LINE_REFUSE;
        ++_logic->line_count;

        return D_DESC_OK;
    }

    shape = d_internal_desc_logic_place(dj_internal_desc_shape_names,
                                        _rest);

    // no shape there is, or one with a message already
    if ( (shape < 0) ||
         (_logic->shapes[shape] != NULL) )
    {
        return d_internal_desc_logic_bad(_why,
                                         _capacity,
                                         _line,
                                         "a refuse line names a template after "
                                         "\" : \", or question, statement, "
                                         "command, time, more, not, or, rule, "
                                         "none or other, once each: '%s'",
                                         _rest);
    }

    _logic->shapes[shape] = _key;

    return D_DESC_OK;
}

/**
 * @brief A define line, "define TEMPLATE = SENTENCE", kept.
 *
 * @param[in,out] _logic     the declarations.
 * @param[in,out] _rest      the line after its first word.
 * @param[in]     _line      its number.
 * @param[out]    _why       why it is refused.
 * @param[in]     _capacity  _why's size in bytes.
 * @return D_DESC_OK, or D_DESC_BAD_TEXT for one with no "=".
 */
static int
d_internal_desc_logic_define(
    struct dj_desc_logic* _logic,
    char*                 _rest,
    uint32_t              _line,
    char*                 _why,
    size_t                _capacity
)
{
    struct dj_internal_desc_line* line  = &_logic->lines[_logic->line_count];
    char*                         equal = d_internal_desc_logic_equals(_rest);

    // no "=" between them
    if (equal == NULL)
    {
        return d_internal_desc_logic_bad(_why,
                                         _capacity,
                                         _line,
                                         "a define line is \"define TEMPLATE "
                                         "= SENTENCE\"%s",
                                         "");
    }

    *equal       = '\0';
    line->name   = "";
    line->left   = d_internal_desc_logic_cut(_rest);
    line->right  = d_internal_desc_logic_cut(equal + 1);
    line->number = _line;
    line->what   = D_INTERNAL_DESC_LINE_DEFINE;
    ++_logic->line_count;

    return D_DESC_OK;
}

/**
 * @brief A line but a kind's: a fact's, an action's, a define's or a refuse's.
 *
 * @param[in,out] _logic     the declarations.
 * @param[in]     _word      its first word.
 * @param[in,out] _rest      the line after it.
 * @param[in]     _line      its number.
 * @param[out]    _why       why it is refused.
 * @param[in]     _capacity  _why's size in bytes.
 * @return D_DESC_OK or D_DESC_BAD_TEXT.
 */
static int
d_internal_desc_logic_line(
    struct dj_desc_logic* _logic,
    const char*           _word,
    char*                 _rest,
    uint32_t              _line,
    char*                 _why,
    size_t                _capacity
)
{
    struct dj_internal_desc_line* line = &_logic->lines[_logic->line_count];
    struct dj_internal_desc_atom* atom = NULL;
    char*                         said = NULL;
    const int                     act  = (strcmp(_word,
                                                 "do") == 0);

    // a word given its meaning by a sentence
    if (strcmp(_word,
               "define") == 0)
    {
        return d_internal_desc_logic_define(_logic,
                                            _rest,
                                            _line,
                                            _why,
                                            _capacity);
    }

    const char* name = d_internal_desc_logic_word(&_rest);
    int         once = 0;

    // a message a shape or a template is refused with
    if (strcmp(_word,
               "refuse") == 0)
    {
        return d_internal_desc_logic_refuse(_logic,
                                            name,
                                            _rest,
                                            _line,
                                            _why,
                                            _capacity);
    }

    // an action done once: "once" after its name
    if ( (act) &&
         (d_internal_desc_logic_begins(_rest,
                                       "once")) )
    {
        (void)d_internal_desc_logic_word(&_rest);
        once = 1;
    }

    said = d_internal_desc_logic_said(_rest);

    // a fact or an action: its name, and its template
    if ( ( (!act) &&
           (strcmp(_word,
                   "fact") != 0) )  ||
         (name[0] == '\0')          ||
         (said == NULL) )
    {
        return d_internal_desc_logic_bad(_why,
                                         _capacity,
                                         _line,
                                         "a line begins kind, fact, do, define "
                                         "or refuse, a fact's and a do's name, "
                                         "and a do's \"once\", then \" : \": "
                                         "'%s'",
                                         _word);
    }

    atom         = d_internal_desc_logic_atom(_logic,
                                              name,
                                              act);
    line->name   = name;
    line->left   = said;
    line->number = _line;
    line->what   = act ? D_INTERNAL_DESC_LINE_DO : D_INTERNAL_DESC_LINE_FACT;
    ++_logic->line_count;

    // once, by any of its lines
    if ( (atom != NULL) &&
         (once) )
    {
        atom->once = 1u;
    }

    // a fact's name an action has
    if (atom == NULL)
    {
        return d_internal_desc_logic_bad(_why,
                                         _capacity,
                                         _line,
                                         "%s names both a fact and an action",
                                         name);
    }

    // a slot of no kind, or too many
    return (d_internal_desc_logic_args(_logic,
                                       atom,
                                       line->left) == D_DESC_OK)
               ? D_DESC_OK
               : d_internal_desc_logic_bad(_why,
                                           _capacity,
                                           _line,
                                           "'%s' has a slot of no kind "
                                           "declared, or more slots than "
                                           "D_CFG_DESC_SLOTS",
                                           line->left);
}

/**
 * @brief The declarations' lines read: the kinds' first, so that a line may
 *        name a kind declared after it, then the rest.
 *
 * @param[in,out] _logic     the declarations.
 * @param[in]     _starts    each line of their text, cut to what it says.
 * @param[in]     _count     how many.
 * @param[out]    _why       why a line is refused.
 * @param[in]     _capacity  _why's size in bytes.
 * @return D_DESC_OK or D_DESC_BAD_TEXT.
 */
static int
d_internal_desc_logic_lines(
    struct dj_desc_logic* _logic,
    char* const*          _starts,
    size_t                _count,
    char*                 _why,
    size_t                _capacity
)
{
    int status = D_DESC_OK;

    // the kinds' lines
    for (size_t i = 0;
         ( (status == D_DESC_OK) &&
           (i < _count) );
         ++i)
    {
        char* rest = _starts[i];

        // a line that begins "kind"
        if (d_internal_desc_logic_begins(rest,
                                         "kind"))
        {
            (void)d_internal_desc_logic_word(&rest);
            status = d_internal_desc_logic_kind(_logic,
                                                rest,
                                                _logic->first + (uint32_t)i,
                                                _why,
                                                _capacity);
        }
    }

    // the others'
    for (size_t i = 0;
         ( (status == D_DESC_OK) &&
           (i < _count) );
         ++i)
    {
        char*       rest = _starts[i];
        const char* word = NULL;

        // a blank line, or a kind's
        if ( (rest[0] == '\0') ||
             (d_internal_desc_logic_begins(rest,
                                           "kind")) )
        {
            continue;
        }

        word   = d_internal_desc_logic_word(&rest);
        status = d_internal_desc_logic_line(_logic,
                                            word,
                                            rest,
                                            _logic->first + (uint32_t)i,
                                            _why,
                                            _capacity);
    }

    return status;
}

/**
 * @brief The declarations' text split into its lines, each cut to what it says,
 *        and read; the lines' and the atoms' room made for as many.
 *
 * @param[in,out] _logic     the declarations: their text.
 * @param[in]     _size      its size in bytes.
 * @param[out]    _why       why a line is refused.
 * @param[in]     _capacity  _why's size in bytes.
 * @return D_DESC_OK, D_DESC_BAD_TEXT or D_DESC_NO_MEMORY.
 */
static int
d_internal_desc_logic_split(
    struct dj_desc_logic* _logic,
    size_t                _size,
    char*                 _why,
    size_t                _capacity
)
{
    char** starts = NULL;
    size_t count  = 1u;
    size_t n      = 0u;
    int    status = D_DESC_NO_MEMORY;

    // its lines, counted
    for (size_t i = 0; i < _size; ++i)
    {
        count += (_logic->text[i] == '\n') ? 1u : 0u;
    }

    starts        = (char**)malloc(sizeof(*starts) * count);
    _logic->lines = (struct dj_internal_desc_line*)calloc(
                        count,
                        sizeof(*_logic->lines));
    _logic->atoms = (struct dj_internal_desc_atom*)calloc(
                        count,
                        sizeof(*_logic->atoms));

    // room for them all
    if ( (starts != NULL)         &&
         (_logic->lines != NULL)  &&
         (_logic->atoms != NULL) )
    {
        starts[n++] = _logic->text;

        // each line's first byte, the newline before it a NUL
        for (size_t i = 0; i < _size; ++i)
        {
            if (_logic->text[i] == '\n')
            {
                _logic->text[i] = '\0';
                starts[n++]     = _logic->text + i + 1u;
            }
        }

        // each cut to what it says
        for (size_t i = 0; i < n; ++i)
        {
            starts[i] = d_internal_desc_logic_cut(starts[i]);
        }

        status = d_internal_desc_logic_lines(_logic,
                                             starts,
                                             n,
                                             _why,
                                             _capacity);
    }

    free(starts);

    // more than a domain may have
    if ( (status == D_DESC_OK) &&
         (_logic->line_count > (size_t)D_CFG_DESC_LOGIC_LINES) )
    {
        return d_internal_desc_logic_bad(_why,
                                         _capacity,
                                         _logic->first + (uint32_t)n,
                                         "more lines than "
                                         "D_CFG_DESC_LOGIC_LINES%s",
                                         "");
    }

    return status;
}

/*
d_desc_internal_logic_new
  The part copied, split into lines and read (d_internal_desc_logic_split);
nothing of its templates is read until a form is asked for.
*/
struct dj_desc_logic*
d_desc_internal_logic_new(
    const struct dj_desc_pack* _pack,
    const char*                _text,
    size_t                     _size,
    unsigned                   _line,
    char*                      _why,
    size_t                     _why_capacity,
    int*                       _status
)
{
    struct dj_arena_config config = d_arena_config_default();
    struct dj_desc_logic*  logic  = (struct dj_desc_logic*)calloc(
                                        1u,
                                        sizeof(*logic));

    *_status = D_DESC_NO_MEMORY;

    // no memory for them
    if (logic == NULL)
    {
        return NULL;
    }

    logic->pack  = _pack;
    logic->first = _line;
    d_arena_init(&logic->keep,
                 &config);
    d_arena_init(&logic->scratch,
                 &config);
    logic->text = (char*)malloc(_size + 1u);

    // the text, and its lines
    if (logic->text != NULL)
    {
        memcpy(logic->text,
               _text,
               _size);
        logic->text[_size] = '\0';
        *_status = d_internal_desc_logic_split(logic,
                                               _size,
                                               _why,
                                               _why_capacity);
    }

    // a line refused, or no memory
    if (*_status != D_DESC_OK)
    {
        d_desc_internal_logic_free(logic);

        return NULL;
    }

    return logic;
}

/*
d_desc_internal_logic_free
  Its text, lines, atoms, sayings and arenas, then itself.
*/
void
d_desc_internal_logic_free(
    struct dj_desc_logic* _logic
)
{
    // nothing to free
    if (_logic == NULL)
    {
        return;
    }

    d_arena_release(&_logic->keep);
    d_arena_release(&_logic->scratch);
    free(_logic->sayings);
    free(_logic->atoms);
    free(_logic->lines);
    free(_logic->text);
    free(_logic);

    return;
}


//==============================================================================
// 2.  A TEMPLATE'S TEXTS
//==============================================================================

// D_INTERNAL_DESC_LOGIC_CHOICES
//   constant: the most [words] and {a|b} a template has.
#define D_INTERNAL_DESC_LOGIC_CHOICES 12u

// dj_internal_desc_template
//   struct: a template, and one of the texts it is: which of its choices is
// taken, the text said so, each slot its kind's phrase, and the slots in it.
struct dj_internal_desc_template
{
    const struct dj_desc_logic*  logic;    // the declarations: their kinds
    const char*                  text;     // the template
    uint8_t                      radix[D_INTERNAL_DESC_LOGIC_CHOICES];
                                           // how many ways each choice goes
    uint8_t                      digit[D_INTERNAL_DESC_LOGIC_CHOICES];
                                           // the way it goes in this text
    size_t                       choices;  // how many choices
    size_t                       met;      // those met, as a text is made
    int                          idle;     // 1 where a choice in words left
                                           // out does not go its first way,
                                           // which says nothing new
    int                          bad;      // 1 for a slot of no kind, a text
                                           // too long, or an open bracket
    char                         said[D_CFG_DESC_LINE];
                                           // the text
    size_t                       size;     // its size in bytes
    struct dj_internal_desc_slot slots[D_CFG_DESC_SLOTS];
                                           // its slots, as they stand
    size_t                       slot_count;
                                           // how many
};

/**
 * @brief A byte of a text said, a space after a space or first left out, and
 *        one before a mark taken back.
 *
 * @param[in,out] _t  the template: its text.
 * @param[in]     _c  the byte.
 */
static void
d_internal_desc_template_put(
    struct dj_internal_desc_template* _t,
    char                              _c
)
{
    // no second space, none first
    if ( (_c == ' ') &&
         ( (_t->size == 0u) ||
           (_t->said[_t->size - 1u] == ' ') ) )
    {
        return;
    }

    // a mark follows its word
    if ( ( (_c == '?') ||
           (_c == ',') )  &&
         (_t->size > 0u)  &&
         (_t->said[_t->size - 1u] == ' ') )
    {
        --_t->size;
    }

    // no room
    if (_t->size + 2u >= sizeof(_t->said))
    {
        _t->bad = 1;

        return;
    }

    _t->said[_t->size++] = _c;
    _t->said[_t->size]   = '\0';

    return;
}

/**
 * @brief A slot of a template said: its kind's first phrase, and where that
 *        stands in the text.
 *
 * @param[in,out] _t   the template: its text and slots.
 * @param[in]     _at  where the slot begins in the template.
 * @param[in]     _on  1 to say it, 0 in words left out.
 * @return where it ends.
 */
static size_t
d_internal_desc_template_slot(
    struct dj_internal_desc_template* _t,
    size_t                            _at,
    int                               _on
)
{
    struct dj_internal_desc_slot slot;  // filled before it is read
    const size_t                 size = d_internal_desc_logic_slot(
                                            _t->logic,
                                            _t->text + _at,
                                            &slot);

    // of no kind, or one slot too many
    if ( (size == 0u) ||
         (_t->slot_count >= (size_t)D_CFG_DESC_SLOTS) )
    {
        _t->bad = 1;

        return _at + 1u;
    }

    // in words left out
    if (!_on)
    {
        return _at + size;
    }

    slot.start = (uint32_t)_t->size;

    // its kind's first phrase
    for (const char* c = _t->logic->kinds[slot.kind].phrase;
         ( (*c != '\0') &&
           (*c != ',') );
         ++c)
    {
        d_internal_desc_template_put(_t,
                                     *c);
    }

    slot.size                    = (uint32_t)_t->size - slot.start;
    _t->slots[_t->slot_count++]  = slot;

    return _at + size;
}

/**
 * @brief A template said from a place to a mark that ends it, or its end, each
 *        choice met going the way its digit says.
 *
 * @param[in,out] _t     the template.
 * @param[in]     _at    where to begin.
 * @param[in]     _ends  the marks that end it, "" for its end alone.
 * @param[in]     _on    1 to say it, 0 for words left out.
 * @return where it ended.
 */
static size_t
d_internal_desc_template_say(
    struct dj_internal_desc_template* _t,
    size_t                            _at,
    const char*                       _ends,
    int                               _on
)
{
    // to the end, or a mark that ends it
    while ( (_t->text[_at] != '\0') &&
            (strchr(_ends,
                    _t->text[_at]) == NULL) )
    {
        const char        c      = _t->text[_at];
        const char* const ends   = (c == '[') ? "|]" : "|}";
        const size_t      choice = _t->met;
        uint8_t           way    = 0u;

        // a word's byte
        if ( (c != '[') &&
             (c != '{') )
        {
            // a slot, or the byte
            if (c == '<')
            {
                _at = d_internal_desc_template_slot(_t,
                                                    _at,
                                                    _on);

                continue;
            }

            // one kept
            if (_on)
            {
                d_internal_desc_template_put(_t,
                                             c);
            }

            ++_at;

            continue;
        }

        // too many choices
        if (choice >= D_INTERNAL_DESC_LOGIC_CHOICES)
        {
            _t->bad = 1;

            return strlen(_t->text);
        }

        ++_t->met;
        _t->idle |= ( (!_on) &&
                      (_t->digit[choice] != 0u) );

        // {a|b} and [a|b]: each, the one its digit names said; for [a|b], the
        // way after them says none
        for (way = 0u, _at = d_internal_desc_template_say(
                           _t,
                           _at + 1u,
                           ends,
                           _on && (_t->digit[choice] == 0u));
             _t->text[_at] == '|';
             _at = d_internal_desc_template_say(
                       _t,
                       _at + 1u,
                       ends,
                       _on && (_t->digit[choice] == way)))
        {
            ++way;
        }

        _t->radix[choice] = (uint8_t)(way + ((c == '[') ? 2u : 1u));

        // a bracket left open
        if (_t->text[_at] == '\0')
        {
            _t->bad = 1;

            return _at;
        }

        ++_at;
    }

    return _at;
}

/**
 * @brief A template's text as its digits say it.
 *
 * @param[in,out] _t  the template: its digits; its text and slots made.
 */
static void
d_internal_desc_template_text(
    struct dj_internal_desc_template* _t
)
{
    _t->met        = 0u;
    _t->idle       = 0;
    _t->bad        = 0;
    _t->size       = 0u;
    _t->slot_count = 0u;
    _t->said[0]    = '\0';
    (void)d_internal_desc_template_say(_t,
                                       0u,
                                       "",
                                       1);
    _t->choices = _t->met;

    // the space it may end with
    while ( (_t->size > 0u) &&
            (_t->said[_t->size - 1u] == ' ') )
    {
        _t->said[--_t->size] = '\0';
    }

    return;
}

/**
 * @brief A template's first text: every [words] in it, the first of each {a|b}
 *        and [a|b].
 *
 * @param[out] _t      the template.
 * @param[in]  _logic  the declarations.
 * @param[in]  _text   the template's text.
 */
static void
d_internal_desc_template_first(
    struct dj_internal_desc_template* _t,
    const struct dj_desc_logic*       _logic,
    const char*                       _text
)
{
    memset(_t,
           0,
           sizeof(*_t));
    _t->logic = _logic;
    _t->text  = _text;
    d_internal_desc_template_text(_t);

    return;
}

/**
 * @brief A template's next text, its last choice going the way after, and the
 *        one before it where that has gone each way; one that differs only in
 *        words left out is passed over.
 *
 * @param[in,out] _t  the template.
 * @return 1, or 0 when it has no other.
 */
static int
d_internal_desc_template_next(
    struct dj_internal_desc_template* _t
)
{
    // until a text not made yet
    do
    {
        size_t k = _t->choices;

        // the last choice that has another way
        while ( (k > 0u) &&
                (_t->digit[k - 1u] + 1u >= _t->radix[k - 1u]) )
        {
            _t->digit[--k] = 0u;
        }

        // none has
        if (k == 0u)
        {
            return 0;
        }

        ++_t->digit[k - 1u];
        d_internal_desc_template_text(_t);
    }
    while (_t->idle);

    return 1;
}


//==============================================================================
// 3.  A TEMPLATE'S MEANING
//==============================================================================

// dj_internal_desc_making
//   struct: a domain's templates being read: whose, with what, and the slots of
// the template read now, each put where its phrase was.
struct dj_internal_desc_making
{
    struct dj_desc*                     session;  // the session
    struct dj_desc_logic*               logic;    // the declarations
    struct dj_desc_report*              report;   // room for a reading
    const struct dj_internal_desc_slot* slots;    // the template's slots
    size_t                              count;    // how many
    uint8_t                             as[D_CFG_DESC_SLOTS];
                                                  // the slot each is, from 0;
                                                  // D_CFG_DESC_SLOTS the
                                                  // domain's own, (the K)
    uint8_t                             put[D_CFG_DESC_SLOTS];
                                                  // 1 once it is put
    char                                why[D_CFG_DESC_REPORT_TEXT];
                                                  // why the last does not read
};

/**
 * @brief Whether a term is what a kind's phrase means: a name for a kind of
 *        words, else the phrase's own meaning.
 *
 * @param[in] _m     the making.
 * @param[in] _kind  the kind, by its place.
 * @param[in] _term  the term.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_logic_marks(
    const struct dj_internal_desc_making* _m,
    unsigned                              _kind,
    const struct dj_desc_term*            _term
)
{
    const struct dj_internal_desc_type* kind = &_m->logic->kinds[_kind];
    const struct dj_desc_term*          word = d_desc_term_item(_term,
                                                                1);

    // a word's: the name that is its phrase
    if (kind->klass == D_INTERNAL_DESC_KIND_WORD)
    {
        return ( d_desc_term_is(_m->session,
                                _term,
                                "name")              &&
                 (word != NULL)                      &&
                 (word->kind == D_DESC_TERM_SYMBOL)  &&
                 (strcmp(d_desc_symbol_text(_m->session,
                                            word->symbol),
                         kind->phrase) == 0) ) ? 1 : 0;
    }

    return (kind->said != NULL) ? d_desc_term_equal(kind->said,
                                                    _term)
                                : 0;
}

/**
 * @brief An argument a template does not have: the domain's own, (the K); in a
 *        fact asked, what is asked, (what K); in an action told, the thing that
 *        is told to do it, (you K); NULL for one it must have.
 *
 * @param[in,out] _m      the making.
 * @param[in]     _kind   its kind, by its place.
 * @param[in]     _asked  1 where the template asks a fact.
 * @param[in]     _told   1 where it tells an action, a command.
 * @return the argument, or NULL.
 */
static const struct dj_desc_term*
d_internal_desc_logic_missing(
    struct dj_internal_desc_making* _m,
    unsigned                        _kind,
    int                             _asked,
    int                             _told
)
{
    const struct dj_internal_desc_type* kind = &_m->logic->kinds[_kind];
    const struct dj_desc_term*          items[2] = { NULL };

    // none of them
    if ( (kind->klass != D_INTERNAL_DESC_KIND_OWN)  &&
         (!_asked)                                  &&
         ( (!_told) ||
           (kind->klass != D_INTERNAL_DESC_KIND_THING) ) )
    {
        return NULL;
    }

    items[0] = d_desc_term_symbol(
        _m->session,
        (kind->klass == D_INTERNAL_DESC_KIND_OWN) ? "the"
        : _asked                                  ? "what"
                                                  : "you");
    items[1] = d_desc_term_symbol(_m->session,
                                  kind->name);

    return d_desc_term_list(_m->session,
                            items,
                            2u);
}

/**
 * @brief A template's meaning with its slots put where their phrases are: the
 *        slot whose phrase stands where the term was read, else the first not
 *        put yet, a term a fold made having no place.
 *
 * @param[in,out] _m     the making: the slots, and those put.
 * @param[in]     _term  the meaning, or a part of it.
 * @return the pattern, or NULL when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_logic_holes(
    struct dj_internal_desc_making* _m,
    const struct dj_desc_term*      _term
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    struct dj_desc_term*       slot = NULL;
    size_t                     k    = _m->count;

    // the slots not put yet, for one whose phrase it is
    for (size_t i = 0; i < _m->count; ++i)
    {
        const int here = ( (_term->start == _m->slots[i].start) &&
                           (_term->size == _m->slots[i].size) );

        // the one that stands there, else the first
        if ( (!_m->put[i])  &&
             ( (k == _m->count) ||
               (here) )     &&
             (d_internal_desc_logic_marks(_m,
                                          _m->slots[i].kind,
                                          _term)) )
        {
            k = i;
        }
    }

    // the domain's own, which a define line's template left out
    if ( (k < _m->count) &&
         (_m->as[k] >= (unsigned)D_CFG_DESC_SLOTS) )
    {
        _m->put[k] = 1u;

        return d_internal_desc_logic_missing(_m,
                                             _m->slots[k].kind,
                                             0,
                                             0);
    }

    // a slot
    if (k < _m->count)
    {
        struct dj_internal_desc_type* kind =
            &_m->logic->kinds[_m->slots[k].kind];

        // a name, as it is read, kept to check with
        kind->said = (kind->said != NULL)
                         ? kind->said
                         : d_desc_internal_term_copy(&_m->logic->keep,
                                                     _term);
        slot       = d_desc_internal_term_new(_m->session->scratch,
                                              D_DESC_TERM_SLOT);

        // no memory
        if ( (slot == NULL) ||
             (kind->said == NULL) )
        {
            return NULL;
        }

        slot->symbol = _m->as[k];
        _m->put[k]   = 1u;

        return slot;
    }

    // a word, a number or a text, or a list too long
    if ( (_term->kind != D_DESC_TERM_LIST) ||
         (_term->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return _term;
    }

    // each item
    for (size_t i = 0; i < _term->count; ++i)
    {
        items[i] = d_internal_desc_logic_holes(_m,
                                               _term->items[i]);

        // no memory
        if (items[i] == NULL)
        {
            return NULL;
        }
    }

    return d_desc_term_list(_m->session,
                            items,
                            _term->count);
}

/**
 * @brief A meaning as the domain's sentences are compared by: its words in the
 *        domain's senses (L21 A), and plain (d_desc_internal_logic_plain).
 *
 * @param[in,out] _session  the session.
 * @param[in]     _logic    the declarations: their domain, the pack's name.
 * @param[in]     _meaning  the meaning.
 * @return the meaning, or NULL when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_logic_compared(
    struct dj_desc*             _session,
    const struct dj_desc_logic* _logic,
    const struct dj_desc_term*  _meaning
)
{
    const struct dj_desc_term* scoped = d_desc_scope_meaning(
        _session,
        _meaning,
        d_desc_pack_name(_logic->pack));

    return (scoped != NULL) ? d_desc_internal_logic_plain(_session,
                                                          scoped)
                            : NULL;
}

/**
 * @brief A template's meaning as a pattern: compared
 *        (d_internal_desc_logic_compared), each of its slots put.
 *
 * @param[in,out] _m        the making: each slot's number.
 * @param[in]     _t        the template: its slots.
 * @param[in]     _meaning  the meaning.
 * @param[out]    _mood     what its sentence is, D_INTERNAL_DESC_MOOD_*.
 * @return the pattern, the whole sentence's; NULL where a slot has no place, or
 *         the meaning is no sentence's.
 */
static const struct dj_desc_term*
d_internal_desc_logic_pattern(
    struct dj_internal_desc_making*         _m,
    const struct dj_internal_desc_template* _t,
    const struct dj_desc_term*              _meaning,
    uint8_t*                                _mood
)
{
    static const char* const   heads[] = { "statement", "question", "command",
                                           NULL };
    const struct dj_desc_term* found   = d_internal_desc_logic_compared(
        _m->session,
        _m->logic,
        _meaning);
    size_t                     puts    = 0u;

    memset(_m->put,
           0,
           sizeof(_m->put));
    _m->slots = _t->slots;
    _m->count = _t->slot_count;
    found     = (found != NULL) ? d_internal_desc_logic_holes(_m,
                                                              found)
                                : NULL;
    *_mood    = 0u;

    // the slots put
    for (size_t k = 0; k < _m->count; ++k)
    {
        puts += _m->put[k];
    }

    // what it is: (statement C), (question C) or (command C)
    for (unsigned k = 0; heads[k] != NULL; ++k)
    {
        *_mood |= ( (d_desc_term_is(_m->session,
                                    found,
                                    heads[k])) &&
                    (found->count == 2u) ) ? (uint8_t)(1u << k) : 0u;
    }

    return ( (puts == _m->count) &&
             (*_mood != 0u) ) ? found : NULL;
}

/**
 * @brief A template's text read, its slots put in its meaning: the first
 *        reading that is a sentence and has a place for each.
 *
 * @note A fact said another way folds into its one sentence (DS137 C), and what
 *       stands in a slot may be what a fold does not take: "a stack contains a
 *       number" folds, "the stack contains 8" does not. So a template has two
 *       patterns where they differ, its fact's and its own.
 *
 * @param[in,out] _m     the making: each slot's number.
 * @param[in]     _t     the template: its text and slots.
 * @param[out]    _mood  what its sentence is, D_INTERNAL_DESC_MOOD_*.
 * @param[out]    _own   its own pattern, where a fold takes it to another; NULL
 *                       where none does; may be NULL.
 * @return its fact's pattern; NULL when no reading is a sentence.
 */
static const struct dj_desc_term*
d_internal_desc_logic_read(
    struct dj_internal_desc_making*         _m,
    const struct dj_internal_desc_template* _t,
    uint8_t*                                _mood,
    const struct dj_desc_term**             _own
)
{
    struct dj_desc_report*     report = _m->report;
    const struct dj_desc_term* found  = NULL;

    // read apart
    if (d_desc_internal_read_apart(_m->session,
                                   &_m->logic->scratch,
                                   _t->said,
                                   _t->size,
                                   report) != D_DESC_OK)
    {
        report->count = 0u;
    }

    // each reading, best first, until one is a sentence with each slot
    for (size_t i = 0;
         ( (found == NULL) &&
           (i < report->count) );
         ++i)
    {
        const struct dj_desc_reading* r = &report->readings[i];

        found = d_internal_desc_logic_pattern(_m,
                                              _t,
                                              d_desc_fact(_m->session,
                                                          r->meaning),
                                              _mood);

        // its own, where that is another
        if ( (found != NULL) &&
             (_own != NULL) )
        {
            const struct dj_desc_term* own = d_internal_desc_logic_pattern(
                _m,
                _t,
                (r->said != NULL) ? r->said : r->meaning,
                _mood);

            *_own = ( (own != NULL) &&
                      (!d_desc_term_equal(own,
                                          found)) ) ? own : NULL;
        }
    }

    return found;
}

/**
 * @brief A kind's phrases read: what a slot of it reads as, the first's
 *        meaning, and its nouns, each phrase's.
 *
 * @param[in,out] _m     the making.
 * @param[in]     _kind  the kind, by its place.
 * @return D_DESC_OK, or D_DESC_BAD_TEXT for a phrase that is no thing, or that
 *         has a word no lexicon has.
 */
static int
d_internal_desc_logic_phrases(
    struct dj_internal_desc_making* _m,
    size_t                          _kind
)
{
    struct dj_internal_desc_type* kind   = &_m->logic->kinds[_kind];
    struct dj_desc_report*        report = _m->report;
    const char*                   at     = kind->phrase;
    int                           ok     = 1;

    kind->said       = NULL;
    kind->noun_count = 0u;

    // each phrase, to a comma, while each is a thing; a word's is itself
    while ( (ok)           &&
            (*at != '\0')  &&
            (kind->klass != D_INTERNAL_DESC_KIND_WORD) )
    {
        const char*                comma = strchr(at,
                                                  ',');
        const size_t               size  = (comma != NULL)
                                               ? (size_t)(comma - at)
                                               : strlen(at);
        const struct dj_desc_term* thing = NULL;
        const struct dj_desc_term* noun  = NULL;
        const struct dj_desc_term* word  = NULL;

        d_arena_reset(&_m->logic->scratch);
        (void)d_desc_internal_read_apart(_m->session,
                                         &_m->logic->scratch,
                                         at,
                                         size,
                                         report);

        // the first reading that answers with a thing
        for (size_t i = 0;
             ( (thing == NULL) &&
               (i < report->count) );
             ++i)
        {
            const struct dj_desc_term* meaning = d_internal_desc_logic_compared(
                _m->session,
                _m->logic,
                report->readings[i].meaning);

            thing = d_desc_term_is(_m->session,
                                   meaning,
                                   "answer") ? d_desc_term_item(meaning,
                                                                1)
                                             : NULL;
        }

        ok = ( (thing != NULL) &&
               (d_desc_internal_logic_unknown(thing,
                                              &word) == 0u) );

        // the first: what a slot reads as
        if ( (ok) &&
             (kind->said == NULL) )
        {
            kind->said = d_desc_internal_term_copy(&_m->logic->keep,
                                                   thing);
            ok         = (kind->said != NULL);
        }

        noun = d_desc_term_is(_m->session,
                              thing,
                              "np") ? d_desc_term_item(thing,
                                                       1)
                                    : NULL;

        // its noun
        if ( (noun != NULL)                      &&
             (noun->kind == D_DESC_TERM_SYMBOL)  &&
             (kind->noun_count < (unsigned)D_CFG_DESC_LOGIC_NOUNS) )
        {
            kind->nouns[kind->noun_count++] = noun->symbol;
        }

        // past the comma and the spaces after it
        for (at += size + ((comma != NULL) ? 1u : 0u); *at == ' '; ++at)
        {
        }
    }

    return ok ? D_DESC_OK : D_DESC_BAD_TEXT;
}


//==============================================================================
// 4.  THE SAYINGS
//==============================================================================

/**
 * @brief A saying added, its terms kept, in its line's place among the rest;
 *        one its line has already, as two of its texts that read the same do,
 *        left out.
 *
 * @param[in,out] _logic   the declarations.
 * @param[in]     _saying  the saying.
 * @return D_DESC_OK, D_DESC_NO_MEMORY, or D_DESC_TOO_LONG past
 *         D_CFG_DESC_LOGIC_SAYINGS.
 */
static int
d_internal_desc_logic_add(
    struct dj_desc_logic*                 _logic,
    const struct dj_internal_desc_saying* _saying
)
{
    size_t k = 0u;

    // those its line has
    for (size_t i = 0; i < _logic->said; ++i)
    {
        const struct dj_internal_desc_saying* s = &_logic->sayings[i];

        // the same: nothing to add
        if ( (s->line == _saying->line)             &&
             (s->mood == _saying->mood)             &&
             (d_desc_term_equal(s->pattern,
                                _saying->pattern))  &&
             (d_desc_term_equal(s->means,
                                _saying->means)) )
        {
            return D_DESC_OK;
        }
    }

    // as many as a domain may have
    if (_logic->said >= (size_t)D_CFG_DESC_LOGIC_SAYINGS)
    {
        return D_DESC_TOO_LONG;
    }

    // room for more
    if (_logic->said == _logic->room)
    {
        const size_t room = (_logic->room != 0u) ? _logic->room * 2u : 64u;
        struct dj_internal_desc_saying* grown =
            (struct dj_internal_desc_saying*)realloc(
                _logic->sayings,
                sizeof(*grown) * room);

        // no memory: as it was
        if (grown == NULL)
        {
            return D_DESC_NO_MEMORY;
        }

        _logic->sayings = grown;
        _logic->room    = room;
    }

    // after those of its line and the lines before it
    for (k = _logic->said;
         ( (k > 0u) &&
           (_logic->sayings[k - 1u].line > _saying->line) );
         --k)
    {
        _logic->sayings[k] = _logic->sayings[k - 1u];
    }

    _logic->sayings[k]         = *_saying;
    _logic->sayings[k].pattern = d_desc_internal_term_copy(&_logic->keep,
                                                           _saying->pattern);
    _logic->sayings[k].means   = (_saying->means != NULL)
        ? d_desc_internal_term_copy(&_logic->keep,
                                    _saying->means)
        : NULL;
    ++_logic->said;

    return ( (_logic->sayings[k].pattern != NULL) &&
             ( (_saying->means == NULL) ||
               (_logic->sayings[k].means != NULL) ) ) ? D_DESC_OK
                                                      : D_DESC_NO_MEMORY;
}

/**
 * @brief A fact's or an action's form by a template: (NAME ARG ...), each
 *        argument the template's slot of its kind and number, or what it is
 *        where the template has none.
 *
 * @param[in,out] _m      the making.
 * @param[in]     _atom   the fact or the action.
 * @param[in]     _t      the template: its slots.
 * @param[in]     _asked  1 where the template asks a fact.
 * @param[in]     _told   1 where it tells an action, a command.
 * @return the form, or NULL for an argument it must have.
 */
static const struct dj_desc_term*
d_internal_desc_logic_atomic(
    struct dj_internal_desc_making*         _m,
    const struct dj_internal_desc_atom*     _atom,
    const struct dj_internal_desc_template* _t,
    int                                     _asked,
    int                                     _told
)
{
    const struct dj_desc_term* items[D_CFG_DESC_SLOTS + 1] = { 0 };

    items[0] = d_desc_term_symbol(_m->session,
                                  _atom->name);

    // each argument
    for (size_t i = 0; i < _atom->count; ++i)
    {
        struct dj_desc_term* slot = NULL;

        // the template's slot of its kind and number
        for (size_t k = 0;
             ( (slot == NULL) &&
               (k < _t->slot_count) );
             ++k)
        {
            if ( (_t->slots[k].kind == _atom->args[i].kind) &&
                 (_t->slots[k].number == _atom->args[i].number) )
            {
                slot = d_desc_internal_term_new(_m->session->scratch,
                                                D_DESC_TERM_SLOT);

                // no memory
                if (slot == NULL)
                {
                    return NULL;
                }

                slot->symbol = (uint32_t)k;
            }
        }

        items[i + 1u] = (slot != NULL) ? slot
            : d_internal_desc_logic_missing(_m,
                                            _atom->args[i].kind,
                                            _asked,
                                            _told);

        // one it must have
        if (items[i + 1u] == NULL)
        {
            return NULL;
        }
    }

    return d_desc_term_list(_m->session,
                            items,
                            (size_t)_atom->count + 1u);
}

/**
 * @brief The slot a pattern's value is: "the top of $1 is $2", (clause be (subj
 *        (np V ...)) (comp $2)), 2; so that "the top of the stack" may stand
 *        for the number it is.
 *
 * @param[in] _session  the session.
 * @param[in] _clause   the pattern's clause.
 * @return the slot, from 1, or 0 for no such pattern.
 */
static uint8_t
d_internal_desc_logic_value(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _clause
)
{
    const struct dj_desc_term* verb = d_desc_term_item(_clause,
                                                       1);
    const struct dj_desc_term* subj = d_desc_term_item(_clause,
                                                       2);
    const struct dj_desc_term* comp = d_desc_term_item(_clause,
                                                       3);
    const struct dj_desc_term* what = d_desc_term_item(comp,
                                                       1);

    return ( (_clause->count == 4u)              &&
             (verb->kind == D_DESC_TERM_SYMBOL)  &&
             (strcmp(d_desc_symbol_text(_session,
                                        verb->symbol),
                     "be") == 0)                 &&
             (d_desc_term_is(_session,
                             subj,
                             "subj"))            &&
             (d_desc_term_is(_session,
                             d_desc_term_item(subj,
                                              1),
                             "np"))              &&
             (d_desc_term_is(_session,
                             comp,
                             "comp"))            &&
             (what != NULL)                      &&
             (what->kind == D_DESC_TERM_SLOT) )
               ? (uint8_t)(what->symbol + 1u) : 0u;
}

/**
 * @brief A define line's form: its sentence read, each of its slots the
 *        template's of its kind and number, or, for one it leaves out, the
 *        domain's own, and formed by the lines declared.
 *
 * @param[in,out] _m      the making.
 * @param[in]     _line   the line: its sentence.
 * @param[in]     _t      its template: the slots.
 * @param[out]    _gives  what the form is, D_INTERNAL_DESC_GIVES_*.
 * @return the form, or NULL where it does not read, has a slot the template
 *         does not, or says nothing the lines declare.
 */
static const struct dj_desc_term*
d_internal_desc_logic_defines(
    struct dj_internal_desc_making*         _m,
    const struct dj_internal_desc_line*     _line,
    const struct dj_internal_desc_template* _t,
    uint8_t*                                _gives
)
{
    struct dj_internal_desc_template* right =
        (struct dj_internal_desc_template*)malloc(sizeof(*right));
    const struct dj_desc_term*        plain = NULL;
    uint8_t                           mood  = 0u;
    int                               ok    = (right != NULL);

    // its sentence said
    if (ok)
    {
        d_internal_desc_template_first(right,
                                       _m->logic,
                                       _line->right);
        ok = (right->bad == 0);
    }

    // each of its slots, one of the template's, or the domain's own
    for (size_t i = 0;
         ( (ok) &&
           (i < right->slot_count) );
         ++i)
    {
        const int own = (_m->logic->kinds[right->slots[i].kind].klass ==
                         D_INTERNAL_DESC_KIND_OWN);
        size_t    k   = 0u;

        // the template's, for the same kind and number
        for (k = 0;
             ( (k < _t->slot_count) &&
               ( (_t->slots[k].kind != right->slots[i].kind) ||
                 (_t->slots[k].number != right->slots[i].number) ) );
             ++k)
        {
        }

        ok        = ( (k < _t->slot_count) ||
                      (own) );
        _m->as[i] = (k < _t->slot_count) ? (uint8_t)k
                                         : (uint8_t)D_CFG_DESC_SLOTS;
    }

    // read, and formed
    if (ok)
    {
        plain = d_internal_desc_logic_read(_m,
                                           right,
                                           &mood,
                                           NULL);
    }

    free(right);

    return (plain != NULL) ? d_desc_internal_logic_defined(_m->session,
                                                           _m->logic,
                                                           plain,
                                                           _gives)
                           : NULL;
}

/**
 * @brief What a template read says: a refusal; the form a define line's
 *        sentence has; or a fact or an action, a fact's that is no statement
 *        one that asks.
 *
 * @param[in,out] _m     the making.
 * @param[in]     _line  the template's line.
 * @param[in]     _t     the template's text.
 * @param[in,out] _made  its saying, its pattern and mood made: its form, NULL
 *                       for none, what that is, and the slot that is a value.
 */
static void
d_internal_desc_logic_meant(
    struct dj_internal_desc_making*         _m,
    const struct dj_internal_desc_line*     _line,
    const struct dj_internal_desc_template* _t,
    struct dj_internal_desc_saying*         _made
)
{
    const int act  = (_line->what == D_INTERNAL_DESC_LINE_DO);
    const int asks = ( (!act) &&
                       (_made->mood != D_INTERNAL_DESC_MOOD_STATEMENT) );

    // a refusal: no form
    if (_line->what == D_INTERNAL_DESC_LINE_REFUSE)
    {
        _made->gives = D_INTERNAL_DESC_GIVES_REFUSAL;

        return;
    }

    // what its sentence means
    if (_line->what == D_INTERNAL_DESC_LINE_DEFINE)
    {
        _made->means = d_internal_desc_logic_defines(_m,
                                                     _line,
                                                     _t,
                                                     &_made->gives);

        return;
    }

    _made->gives = (uint8_t)( act ? D_INTERNAL_DESC_GIVES_ACT
                              : asks ? D_INTERNAL_DESC_GIVES_ASKED
                                     : D_INTERNAL_DESC_GIVES_FACT );
    _made->means = d_internal_desc_logic_atomic(
        _m,
        d_internal_desc_logic_atom(_m->logic,
                                   _line->name,
                                   act),
        _t,
        asks,
        ( (act) &&
          (_made->mood == D_INTERNAL_DESC_MOOD_COMMAND) ));
    _made->value = ( (!act) &&
                     (!asks) ) ? d_internal_desc_logic_value(_m->session,
                                                             _made->pattern)
                               : 0u;

    return;
}

/**
 * @brief One text of a line's template read, and its saying added.
 *
 * @param[in,out] _m     the making: why it does not read.
 * @param[in]     _line  the line, by its place.
 * @param[in]     _t     the template's text.
 * @return D_DESC_OK, D_DESC_NO_MEMORY, or D_DESC_BAD_TEXT with why.
 */
static int
d_internal_desc_logic_saying(
    struct dj_internal_desc_making*   _m,
    size_t                            _line,
    struct dj_internal_desc_template* _t
)
{
    const struct dj_internal_desc_line* line = &_m->logic->lines[_line];
    struct dj_internal_desc_saying      made = { 0 };
    const struct dj_desc_term*          read = NULL;
    const struct dj_desc_term*          own  = NULL;
    const struct dj_desc_term*          word = NULL;
    int                                 status = D_DESC_OK;

    d_arena_reset(&_m->logic->scratch);

    // each slot its own number, and its kind
    for (size_t i = 0; i < _t->slot_count; ++i)
    {
        _m->as[i]     = (uint8_t)i;
        made.kinds[i] = _t->slots[i].kind;
    }

    // the template read
    read = (_t->bad == 0) ? d_internal_desc_logic_read(_m,
                                                       _t,
                                                       &made.mood,
                                                       &own)
                          : NULL;

    // one that does not
    if (read == NULL)
    {
        return d_internal_desc_logic_bad(_m->why,
                                         sizeof(_m->why),
                                         line->number,
                                         "'%s' does not read as a sentence "
                                         "with each of its slots",
                                         _t->said);
    }

    // a word of its own that no sentence's could be
    if (d_desc_internal_logic_unknown(read,
                                      &word) != 0u)
    {
        return d_internal_desc_logic_bad(_m->why,
                                         sizeof(_m->why),
                                         line->number,
                                         "no lexicon has its word '%s'",
                                         d_desc_symbol_text(_m->session,
                                                            word->symbol));
    }

    made.pattern = d_desc_term_item(read,
                                    1);
    made.line    = (uint32_t)_line;
    made.count   = (uint8_t)_t->slot_count;
    d_internal_desc_logic_meant(_m,
                                line,
                                _t,
                                &made);

    // nothing it means
    if ( (made.means == NULL) &&
         (made.gives != D_INTERNAL_DESC_GIVES_REFUSAL) )
    {
        return d_internal_desc_logic_bad(
            _m->why,
            sizeof(_m->why),
            line->number,
            (line->what == D_INTERNAL_DESC_LINE_DEFINE)
                ? "the sentence that defines '%s' does not read, has a slot "
                  "it does not, or says nothing declared"
                : "'%s' lacks a slot its other templates have, which only a "
                  "question may ask for, and only a command leave to the one "
                  "told",
            _t->said);
    }

    // its fact's pattern first, by which it is said, then its own
    status = d_internal_desc_logic_add(_m->logic,
                                       &made);

    // its own, where a fold makes them two
    if ( (status == D_DESC_OK) &&
         (own != NULL) )
    {
        made.pattern = d_desc_term_item(own,
                                        1);
        status       = d_internal_desc_logic_add(_m->logic,
                                                 &made);
    }

    return (status != D_DESC_TOO_LONG)
               ? status
               : d_internal_desc_logic_bad(_m->why,
                                           sizeof(_m->why),
                                           line->number,
                                           "'%s' is one template more than "
                                           "D_CFG_DESC_LOGIC_SAYINGS",
                                           _t->said);
}

/**
 * @brief A declaration that does not read left out: counted, and, the first,
 *        why kept for a check to say.
 *
 * @param[in,out] _m  the making: why it does not.
 */
static void
d_internal_desc_logic_leave(
    struct dj_internal_desc_making* _m
)
{
    // the first
    if (_m->logic->bad == 0u)
    {
        (void)snprintf(_m->logic->why,
                       sizeof(_m->logic->why),
                       "%s",
                       _m->why);
    }

    ++_m->logic->bad;

    return;
}

/**
 * @brief Each text of each line of one kind of line read; one that does not
 *        read, left out.
 *
 * @param[in,out] _m     the making.
 * @param[in]     _what  the lines' kinds, as d_internal_desc_logic_all asks:
 *                       a bit each, 1 << D_INTERNAL_DESC_LINE_*.
 * @return D_DESC_OK, or D_DESC_NO_MEMORY.
 */
static int
d_internal_desc_logic_pass(
    struct dj_internal_desc_making* _m,
    unsigned                        _what
)
{
    struct dj_internal_desc_template* t =
        (struct dj_internal_desc_template*)malloc(sizeof(*t));
    int                               status = (t != NULL) ? D_DESC_OK
                                                           : D_DESC_NO_MEMORY;

    // each line of them
    for (size_t i = 0;
         ( (status == D_DESC_OK) &&
           (i < _m->logic->line_count) );
         ++i)
    {
        if ((_what & (1u << _m->logic->lines[i].what)) == 0u)
        {
            continue;
        }

        d_internal_desc_template_first(t,
                                       _m->logic,
                                       _m->logic->lines[i].left);

        // each of its texts
        do
        {
            status = d_internal_desc_logic_saying(_m,
                                                  i,
                                                  t);

            // one that does not read
            if (status == D_DESC_BAD_TEXT)
            {
                d_internal_desc_logic_leave(_m);
                status = D_DESC_OK;
            }
        }
        while ( (status == D_DESC_OK) &&
                (d_internal_desc_template_next(t)) );
    }

    free(t);

    return status;
}

/**
 * @brief The session's words: each lexicon it reads with, and how many words it
 *        has, as one number.
 *
 * @param[in] _session  the session.
 * @return the number, another once a lexicon is used, left or added to.
 */
static uint64_t
d_internal_desc_logic_words(
    const struct dj_desc* _session
)
{
    uint64_t words = 14695981039346656037u;

    // each lexicon
    for (size_t i = 0; i < _session->layer_count; ++i)
    {
        words ^= (uint64_t)(uintptr_t)_session->layers[i];
        words *= 1099511628211u;
        words ^= (uint64_t)d_desc_lexicon_count(_session->layers[i]);
        words *= 1099511628211u;
    }

    return words;
}

/**
 * @brief The declarations read: each kind's phrases, then the facts' and
 *        actions' templates, then the define lines', which are of those, and
 *        then the refuse lines', which may be of any; each that does not read
 *        left out.
 *
 * @param[in,out] _m  the making.
 * @return D_DESC_OK, or D_DESC_NO_MEMORY.
 */
static int
d_internal_desc_logic_all(
    struct dj_internal_desc_making* _m
)
{
    static const unsigned passes[] = {
        (1u << D_INTERNAL_DESC_LINE_FACT) | (1u << D_INTERNAL_DESC_LINE_DO),
        1u << D_INTERNAL_DESC_LINE_DEFINE,
        1u << D_INTERNAL_DESC_LINE_REFUSE
    };
    int                   status   = D_DESC_OK;

    // each kind's phrases
    for (size_t i = 0; i < _m->logic->kind_count; ++i)
    {
        // one that is no thing
        if (d_internal_desc_logic_phrases(_m,
                                          i) != D_DESC_OK)
        {
            (void)snprintf(_m->why,
                           sizeof(_m->why),
                           "kind %s: '%s' is not said as things are, in words "
                           "a lexicon has, with commas between",
                           _m->logic->kinds[i].name,
                           _m->logic->kinds[i].phrase);
            d_internal_desc_logic_leave(_m);
        }
    }

    // each kind of line
    for (size_t i = 0;
         ( (status == D_DESC_OK) &&
           (i < sizeof(passes) / sizeof(passes[0])) );
         ++i)
    {
        status = d_internal_desc_logic_pass(_m,
                                            passes[i]);
    }

    return status;
}

/*
d_desc_internal_logic_make
  All of it (d_internal_desc_logic_all) in the declarations' own scratch, so
that a reading the session holds is as it was.
*/
int
d_desc_internal_logic_make(
    struct dj_desc*       _session,
    struct dj_desc_logic* _logic
)
{
    struct dj_internal_desc_making* m       = NULL;
    const uint64_t                  digest  = d_desc_digest(_session);
    const uint64_t                  words   = d_internal_desc_logic_words(
                                                  _session);
    struct dj_arena*                scratch = _session->scratch;
    int                             status  = D_DESC_NO_MEMORY;

    // made in this set already, with these words where some do not read
    if ( (_logic->digest != 0u)      &&
         (_logic->digest == digest)  &&
         ( (_logic->bad == 0u) ||
           (_logic->words == words) ) )
    {
        return D_DESC_OK;
    }

    m              = (struct dj_internal_desc_making*)calloc(1u,
                                                             sizeof(*m));
    _logic->said   = 0u;
    _logic->bad    = 0u;
    _logic->why[0] = '\0';
    d_arena_reset(&_logic->keep);
    d_arena_reset(&_logic->scratch);

    // read, where there is room for a reading
    if (m != NULL)
    {
        m->session        = _session;
        m->logic          = _logic;
        m->report         = (struct dj_desc_report*)calloc(1u,
                                                           sizeof(*m->report));
        _session->scratch = &_logic->scratch;
        status            = (m->report != NULL) ? d_internal_desc_logic_all(m)
                                                : D_DESC_NO_MEMORY;
        _session->scratch = scratch;
        free(m->report);
    }

    free(m);
    d_arena_trim(&_logic->scratch);

    // made in this set; again next time where there was no memory for it
    _logic->digest = (status == D_DESC_OK) ? digest : 0u;
    _logic->words  = words;

    return status;
}

/*
d_desc_internal_logic_says
  The pack's message for the key, in the reply's address (DS140 B).
*/
const char*
d_desc_internal_logic_says(
    const struct dj_desc*       _session,
    const struct dj_desc_logic* _logic,
    const char*                 _key
)
{
    const char* said = (_key != NULL)
        ? d_desc_pack_say_as(_logic->pack,
                             _key,
                             d_desc_replying(_session))
        : NULL;

    return (said != NULL) ? said : "";
}
