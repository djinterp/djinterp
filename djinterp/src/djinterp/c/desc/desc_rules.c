/*******************************************************************************
* djinterp [desc]                                                   desc_rules.c
*
*   desc's rules of form: a language's morphology, as desc_gen makes it
* tables from res/desc/<tag>/morphology.rules, applied to a word. A form's
* rules are tried in order and the first whose tests all hold is applied, its
* steps in turn; a lemma of more than one word inflects its head ("goal boxes",
* "points of view"). The same tables say, the other way, which lemma an unknown
* form would come from; and, where a language spells a form two ways, its other
* spelling: French's "je paye", where its own is "je paie" (DS173 A). Letters
* are UTF-8 code points, and an ASCII letter's case is ignored.
*
*   The engine asks here through d_desc_inflect and d_desc_lemma, which
* call a language's hook instead where it has one: a language whose forms no
* table can say keeps them in code.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_rules.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./desc_internal.h"  // the engine's parts
// std
#include <stddef.h>  // NULL, size_t
#include <string.h>  // memcmp, memcpy, memmove, strlen, strstr
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  WRITING OUT
//==============================================================================

// D_INTERNAL_DESC_RULES_WORD
//   constant: the longest word the rules make, in bytes: a head word, and
// what they add to it.
#define D_INTERNAL_DESC_RULES_WORD 256u

// D_INTERNAL_DESC_RULES_DEPTH
//   constant: how deep as=FORM may go: a form's rules may use another's, not
// forever.
#define D_INTERNAL_DESC_RULES_DEPTH 4

// dj_internal_desc_rules_out
//   struct: an answer being written, counted as snprintf counts it.
struct dj_internal_desc_rules_out
{
    char*  out;       // the caller's buffer
    size_t capacity;  // its size in bytes
    size_t at;        // the bytes asked for so far, those that did not fit too
};

/**
 * @brief Appends bytes to an answer, counting those that do not fit.
 *
 * @note The count goes on past the buffer, as snprintf's does, so the size the
 *       answer ends with says how much was wanted; the buffer's last byte is
 *       kept for the NUL.
 *
 * @param[in,out] _o     the answer.
 * @param[in]     _text  the bytes.
 * @param[in]     _size  how many.
 */
static void
d_internal_desc_rules_put(
    struct dj_internal_desc_rules_out* _o,
    const char*                        _text,
    size_t                             _size
)
{
    // each byte that fits, the last kept for the NUL
    for (size_t i = 0; i < _size; ++i)
    {
        if (_o->at + 1u < _o->capacity)
        {
            _o->out[_o->at] = _text[i];
        }

        ++_o->at;
    }

    return;
}

/**
 * @brief Ends an answer with its NUL: after its last byte, or in the buffer's
 *        last when it ran over.
 *
 * @param[in,out] _o  the answer; a buffer of 0 bytes is not written.
 * @return how many bytes were wanted, the NUL aside.
 */
static size_t
d_internal_desc_rules_end(
    struct dj_internal_desc_rules_out* _o
)
{
    // the text ends, where the buffer has room for it
    if (_o->capacity != 0u)
    {
        _o->out[(_o->at < _o->capacity) ? _o->at : _o->capacity - 1u] = '\0';
    }

    return _o->at;
}

/**
 * @brief An empty answer: the buffer's first byte its NUL.
 *
 * @param[out] _out       the buffer; not written when _capacity is 0.
 * @param[in]  _capacity  its size in bytes.
 * @return 0.
 */
static size_t
d_internal_desc_rules_none(
    char*  _out,
    size_t _capacity
)
{
    // an empty text, where the buffer has room
    if (_capacity != 0u)
    {
        _out[0] = '\0';
    }

    return 0;
}


//==============================================================================
// 2.  LETTERS
//==============================================================================

/**
 * @brief How many letters (code points) a word has.
 *
 * @param[in] _word  the word, UTF-8.
 * @param[in] _size  its size in bytes.
 * @return the count.
 */
static size_t
d_internal_desc_rules_letters(
    const char* _word,
    size_t      _size
)
{
    size_t n = 0;

    // a letter at a time, whatever its bytes
    for (size_t i = 0;
         i < _size;
         i += d_desc_internal_char_at(_word,
                                      _size,
                                      i,
                                      NULL))
    {
        ++n;
    }

    return n;
}

/**
 * @brief Whether the letter at _word[_at, _end) is of a class; a capital desc
 *        knows the case of is compared as its small letter.
 *
 * @note A class may be its letters' complement: then a letter is of it when it
 *       is not one of them. Bytes that are not one whole letter are of a
 *       complement and of no other class.
 *
 * @param[in] _class  the class: its letters, UTF-8, and whether it is their
 *                    complement.
 * @param[in] _word   the word.
 * @param[in] _at     where the letter starts, in bytes.
 * @param[in] _end    where it ends.
 * @return 1 when it is of the class, else 0.
 */
static int
d_internal_desc_rules_of(
    const struct dj_desc_letter_class* _class,
    const char*                        _word,
    size_t                             _at,
    size_t                             _end
)
{
    const char* l     = _class->letters;
    size_t      left  = strlen(l);
    uint32_t    have  = 0;
    uint32_t    want  = 0;
    int         found = 0;

    // one whole letter, small, sought in the class's letters
    if (d_desc_internal_char_at(_word,
                                _end,
                                _at,
                                &have) == _end - _at)
    {
        have = d_desc_internal_lower_code(have);

        // the class's letters, one at a time, until it is found
        while ( (left != 0u) &&
                (!found) )
        {
            const size_t k = d_desc_internal_char_at(l,
                                                     left,
                                                     0,
                                                     &want);
            found  = (want == have);
            l     += k;
            left  -= k;
        }
    }

    return (found != (_class->complement != 0u)) ? 1 : 0;
}

/**
 * @brief Whether a word ends with a pattern: its letters (case ignored for
 *        ASCII) and its classes (a byte k below 32, one letter of class k),
 *        matched from the end.
 *
 * @param[in] _rules    the morphology, for its classes.
 * @param[in] _word     the word.
 * @param[in] _size     its size in bytes.
 * @param[in] _pattern  the pattern, its letters small.
 * @return 1 when the word ends with it, else 0.
 */
static int
d_internal_desc_rules_ends(
    const struct dj_desc_morphology* _rules,
    const char*                      _word,
    size_t                           _size,
    const char*                      _pattern
)
{
    size_t        at = _size;
    size_t        i  = strlen(_pattern);

    // the pattern, matched from its end back
    while (i > 0u)
    {
        const unsigned char c = (unsigned char)_pattern[i - 1u];

        // a word shorter than the pattern does not end with it
        if (at == 0u)
        {
            return 0;
        }

        // a byte below 32 stands for a letter of that class
        if (c < 32u)
        {
            const size_t start = d_desc_internal_char_before(_word,
                                                             at);

            if (!d_internal_desc_rules_of(&_rules->classes[c - 1u],
                                          _word,
                                          start,
                                          at))
            {
                return 0;
            }

            at = start;
        }
        else
        {
            // any other byte is a letter, case ignored
            if ((unsigned char)d_desc_internal_lower(_word[at - 1u]) != c)
            {
                return 0;
            }

            --at;
        }

        --i;
    }

    return 1;
}

/**
 * @brief Whether a word is one of a list's, whole, an ASCII letter's case
 *        ignored.
 *
 * @param[in] _word  the word.
 * @param[in] _size  its size in bytes.
 * @param[in] _list  the list, in small letters, `NULL` after its last.
 * @return 1 when it is listed, else 0.
 */
static int
d_internal_desc_rules_listed(
    const char*        _word,
    size_t             _size,
    const char* const* _list
)
{
    size_t k = 0u;

    // each listed word of the same size, compared whole
    for (size_t i = 0; _list[i] != NULL; ++i)
    {
        if (strlen(_list[i]) != _size)
        {
            continue;
        }

        // the letters alike, as far as they go
        for (k = 0;
             ( (k < _size) &&
               (d_desc_internal_lower(_word[k]) == _list[i][k]) );
             ++k)
        {
        }

        // every letter alike: listed
        if (k == _size)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief The runs of a class's letters a word holds: one, for one syllable.
 *
 * @param[in] _class  the class.
 * @param[in] _word   the word.
 * @param[in] _size   its size in bytes.
 * @return how many runs.
 */
static size_t
d_internal_desc_rules_groups(
    const struct dj_desc_letter_class* _class,
    const char*                        _word,
    size_t                             _size
)
{
    size_t groups = 0;
    size_t at     = 0;
    int    in     = 0;

    // a letter at a time: each run of the class's letters counts once
    while (at < _size)
    {
        const size_t end = at + d_desc_internal_char_at(_word,
                                                        _size,
                                                        at,
                                                        NULL);

        if (d_internal_desc_rules_of(_class,
                                     _word,
                                     at,
                                     end))
        {
            groups += in ? 0u : 1u;
            in      = 1;
        }
        else
        {
            in = 0;
        }

        at = end;
    }

    return groups;
}


//==============================================================================
// 3.  A RULE
//==============================================================================

/**
 * @brief Whether one of a rule's tests holds of a word.
 *
 * @note A lemma being found has no entry, so a test of an entry's flags or
 *       listed forms does not hold for it. A test of a kind not known does not
 *       hold, negated or not.
 *
 * @param[in] _rules  the morphology, for its classes.
 * @param[in] _test   the test: its kind, its texts or number, its class, and
 *                    whether it is negated.
 * @param[in] _entry  the word's entry, or `NULL` for a lemma being found.
 * @param[in] _word   the word.
 * @param[in] _size   its size in bytes.
 * @return 1 when it holds, else 0.
 */
static int
d_internal_desc_rules_test(
    const struct dj_desc_morphology* _rules,
    const struct dj_desc_rule_test*  _test,
    const struct dj_desc_entry*      _entry,
    const char*                      _word,
    size_t                           _size
)
{
    size_t letters = d_internal_desc_rules_letters(_word,
                                                   _size);
    int    holds   = 0;

    // what the test asks of the word
    switch (_test->kind)
    {
        case D_DESC_TEST_ENDS:
            // the word ends with any of the test's patterns
            for (size_t i = 0;
                 ( (_test->texts[i] != NULL) &&
                   (!holds) );
                 ++i)
            {
                holds = d_internal_desc_rules_ends(_rules,
                                                   _word,
                                                   _size,
                                                   _test->texts[i]);
            }

            break;

        case D_DESC_TEST_IN:
            holds = d_internal_desc_rules_listed(_word,
                                                 _size,
                                                 _test->texts);
            break;

        case D_DESC_TEST_SIZE_GT:
            holds = (letters > _test->number);
            break;

        case D_DESC_TEST_SIZE_GE:
            holds = (letters >= _test->number);
            break;

        case D_DESC_TEST_SIZE_LT:
            holds = (letters < _test->number);
            break;

        // a lemma's rules have no entry: its flags and forms are not known
        case D_DESC_TEST_FLAG:
            holds = ( (_entry != NULL) &&
                      ((_entry->flags & _test->number) != 0u) );
            break;

        case D_DESC_TEST_LISTED:
            holds = ( (_entry != NULL)                &&
                      (_test->number < D_DESC_FORMS)  &&
                      (_entry->forms[_test->number] != NULL) );
            break;

        case D_DESC_TEST_CAPITAL:
            holds = ( (_size != 0u)      &&
                      (_word[0] >= 'A')  &&
                      (_word[0] <= 'Z') );
            break;

        case D_DESC_TEST_GROUPS:
            holds = ( (_test->klass != 0u) &&
                      (d_internal_desc_rules_groups(
                          &_rules->classes[_test->klass - 1u],
                          _word,
                          _size) == _test->number) );
            break;

        default:
            return 0;
    }

    return (holds != (_test->negate != 0u)) ? 1 : 0;
}

/**
 * @brief The rules that make a category's form, or take it back.
 *
 * @param[in] _rules     the morphology; its sets end with one whose category is
 *                       0.
 * @param[in] _category  the category.
 * @param[in] _form      the form.
 * @param[in] _way       the way they go, D_DESC_RULES_TO_*: to the form, back
 *                       to its lemma, or to its other spelling.
 * @return the set, or `NULL` when the morphology has none.
 */
static const struct dj_desc_rule_set*
d_internal_desc_rules_set(
    const struct dj_desc_morphology* _rules,
    unsigned                         _category,
    unsigned                         _form,
    unsigned                         _way
)
{
    // the set of rules for the category, the form and the way
    for (const struct dj_desc_rule_set* set = _rules->sets;
         set->category != 0u;
         ++set)
    {
        if ( (set->category == _category)  &&
             (set->form == _form)          &&
             (set->reverse == _way) )
        {
            return set;
        }
    }

    return NULL;
}

/**
 * @brief A form's rules on a word, into _work: the first rule whose tests all
 *        hold, its steps made in turn.
 *
 * @note A step that uses another form's rules (as=FORM) calls this again,
 *       D_INTERNAL_DESC_RULES_DEPTH deep at most.
 *
 * @param[in]     _rules  the morphology.
 * @param[in]     _set    the form's rules; `NULL` is no such form.
 * @param[in]     _way    the way the rules go, D_DESC_RULES_TO_*: as=FORM
 *                        finds its form's set by it.
 * @param[in]     _entry  the word's entry, or `NULL` for a lemma being found.
 * @param[in]     _word   the word.
 * @param[in]     _size   its size in bytes; 0, or D_INTERNAL_DESC_RULES_WORD or
 *                        more, has no form.
 * @param[out]    _work   the form, in D_INTERNAL_DESC_RULES_WORD bytes, with no
 *                        NUL.
 * @param[in,out] _whole  set to 1 when the form is an entry's listed one, which
 *                        stands for the whole lemma; left as it was otherwise.
 * @param[in]     _depth  how many as=FORM steps deep this is, from 0.
 * @return the form's size in bytes, or -1 when there is no such form: no rule's
 *         tests hold, a step is NONE, or a step cannot be made.
 */
static long
d_internal_desc_rules_apply(
    const struct dj_desc_morphology* _rules,
    const struct dj_desc_rule_set*   _set,
    unsigned                         _way,
    const struct dj_desc_entry*      _entry,
    const char*                      _word,
    size_t                           _size,
    char*                            _work,
    int*                             _whole,
    int                              _depth
);

/**
 * @brief A category's form made by its rules the way they go: its set of that
 *        way; for its other spelling (D_DESC_RULES_TO_OTHER, DS173 A), the
 *        form's other set where it has one whose rules hold, else its own
 *        set, as=FORM finding the other's first in either.
 *
 * @param[in]     _rules     the morphology.
 * @param[in]     _category  the category.
 * @param[in]     _form      the form.
 * @param[in]     _way       D_DESC_RULES_TO_*.
 * @param[in]     _entry     the word's entry, or `NULL` for a lemma being
 *                           found.
 * @param[in]     _word      the word.
 * @param[in]     _size      its size in bytes.
 * @param[out]    _work      the form, in D_INTERNAL_DESC_RULES_WORD bytes, with
 *                           no NUL.
 * @param[in,out] _whole     set to 1 when the form is an entry's listed one.
 * @param[in]     _depth     how many as=FORM steps deep this is, from 0.
 * @return the form's size in bytes, or -1 when there is no such form.
 */
static long
d_internal_desc_rules_make(
    const struct dj_desc_morphology* _rules,
    unsigned                         _category,
    unsigned                         _form,
    unsigned                         _way,
    const struct dj_desc_entry*      _entry,
    const char*                      _word,
    size_t                           _size,
    char*                            _work,
    int*                             _whole,
    int                              _depth
)
{
    const int whole = *_whole;

    // the form's other set first, where it has one whose rules hold
    if (_way == D_DESC_RULES_TO_OTHER)
    {
        const long got = d_internal_desc_rules_apply(
                             _rules,
                             d_internal_desc_rules_set(_rules,
                                                       _category,
                                                       _form,
                                                       D_DESC_RULES_TO_OTHER),
                             _way,
                             _entry,
                             _word,
                             _size,
                             _work,
                             _whole,
                             _depth);

        // made: the other spelling
        if (got >= 0)
        {
            return got;
        }

        // not made: as it was, for the form's own set
        *_whole = whole;
    }

    return d_internal_desc_rules_apply(
               _rules,
               d_internal_desc_rules_set(_rules,
                                         _category,
                                         _form,
                                         (_way == D_DESC_RULES_TO_OTHER)
                                             ? D_DESC_RULES_TO_FORM
                                             : _way),
               _way,
               _entry,
               _word,
               _size,
               _work,
               _whole,
               _depth);
}

/**
 * @brief A LISTED step: the entry's listed form in the word's place, which
 *        stands for the whole lemma.
 *
 * @param[in]     _entry  the word's entry, or `NULL`.
 * @param[in]     _step   the step: the form listed.
 * @param[out]    _work   the word, in D_INTERNAL_DESC_RULES_WORD bytes.
 * @param[out]    _size   its size in bytes.
 * @param[out]    _whole  set to 1.
 * @return 0 when made; -1 for a form not listed, or too long.
 */
static int
d_internal_desc_rules_listed_form(
    const struct dj_desc_entry*     _entry,
    const struct dj_desc_rule_step* _step,
    char*                           _work,
    size_t*                         _size,
    int*                            _whole
)
{
    const char* listed = ( (_entry != NULL) &&
                           (_step->number < D_DESC_FORMS) )
                             ? _entry->forms[_step->number] : NULL;

    // a form the entry does not list, or one too long, is not made
    if ( (listed == NULL) ||
         (strlen(listed) >= D_INTERNAL_DESC_RULES_WORD) )
    {
        return -1;
    }

    *_size = strlen(listed);
    memcpy(_work,
           listed,
           *_size);
    *_whole = 1;

    return 0;
}

/**
 * @brief An AS step: another form's rules, on the word as it is.
 *
 * @param[in]     _rules  the morphology.
 * @param[in]     _set    the rules the step is one of: their category.
 * @param[in]     _way    the way they go, D_DESC_RULES_TO_*.
 * @param[in]     _entry  the word's entry, or `NULL` for a lemma being found.
 * @param[in]     _step   the step: the other form.
 * @param[in,out] _work   the word, in D_INTERNAL_DESC_RULES_WORD bytes.
 * @param[in,out] _size   its size in bytes.
 * @param[in,out] _whole  set to 1 by a LISTED step of the other form's.
 * @param[in]     _depth  how many as=FORM steps deep this is.
 * @return 0 when made; -1 when the other form is not to be had, or as=FORM
 *         is too deep.
 */
static int
d_internal_desc_rules_as(
    const struct dj_desc_morphology* _rules,
    const struct dj_desc_rule_set*   _set,
    unsigned                         _way,
    const struct dj_desc_entry*      _entry,
    const struct dj_desc_rule_step*  _step,
    char*                            _work,
    size_t*                          _size,
    int*                             _whole,
    int                              _depth
)
{
    char   again[D_INTERNAL_DESC_RULES_WORD] = { 0 };

    // a form made of a form made of ... stops at the depth allowed
    if (_depth >= D_INTERNAL_DESC_RULES_DEPTH)
    {
        return -1;
    }

    memcpy(again,
           _work,
           *_size);
    const long got = d_internal_desc_rules_make(_rules,
                                                _set->category,
                                                _step->number,
                                                _way,
                                                _entry,
                                                again,
                                                *_size,
                                                _work,
                                                _whole,
                                                _depth + 1);

    // a form the other set cannot make is not made
    if (got < 0)
    {
        return -1;
    }

    *_size = (size_t)got;

    return 0;
}

/**
 * @brief One step of a rule, on the word in _work.
 *
 * @note KEEP leaves the word; DROP takes letters off its end; ADD puts text
 *       after it; DOUBLE writes its last letter again, however many bytes it
 *       is; LISTED puts the entry's listed form in its place
 *       (d_internal_desc_rules_listed_form); AS makes another form's rules
 *       on it (d_internal_desc_rules_as).
 *
 * @param[in]     _rules  the morphology.
 * @param[in]     _set    the rules the step is one of: their category, for
 *                        AS.
 * @param[in]     _way    the way they go, D_DESC_RULES_TO_*, for AS.
 * @param[in]     _entry  the word's entry, or `NULL` for a lemma being found.
 * @param[in]     _step   the step.
 * @param[in,out] _work   the word, in D_INTERNAL_DESC_RULES_WORD bytes.
 * @param[in,out] _size   its size in bytes.
 * @param[in,out] _whole  set to 1 by a LISTED step.
 * @param[in]     _depth  how many as=FORM steps deep this is.
 * @return 0 when made; -1 when the form is not to be had: a NONE step, a form
 *         not listed, a word too long, or as=FORM too deep.
 */
static int
d_internal_desc_rules_step(
    const struct dj_desc_morphology* _rules,
    const struct dj_desc_rule_set*   _set,
    unsigned                         _way,
    const struct dj_desc_entry*      _entry,
    const struct dj_desc_rule_step*  _step,
    char*                            _work,
    size_t*                          _size,
    int*                             _whole,
    int                              _depth
)
{
    size_t n = 0u;

    // what the step does to the word
    switch (_step->kind)
    {
        case D_DESC_STEP_KEEP:
            return 0;

        case D_DESC_STEP_DROP:
            // drop the last letters, whole letters, as many as it says
            for (n = 0;
                 ( (n < _step->number) &&
                   (*_size > 0u) );
                 ++n)
            {
                *_size = d_desc_internal_char_before(_work,
                                                     *_size);
            }

            return 0;

        case D_DESC_STEP_ADD:
            n = strlen(_step->text);

            // an ending that would not fit is not added
            if (*_size + n >= D_INTERNAL_DESC_RULES_WORD)
            {
                return -1;
            }

            memcpy(_work + *_size,
                   _step->text,
                   n);
            *_size += n;

            return 0;

        // the last letter again: a whole letter, of however many bytes
        case D_DESC_STEP_DOUBLE:
            n = *_size - d_desc_internal_char_before(_work,
                                                     *_size);

            // a word with no last letter, or no room for it again, is not
            // doubled
            if ( (n == 0u) ||
                 (*_size + n >= D_INTERNAL_DESC_RULES_WORD) )
            {
                return -1;
            }

            memmove(_work + *_size,
                    _work + *_size - n,
                    n);
            *_size += n;

            return 0;

        case D_DESC_STEP_LISTED:
            return d_internal_desc_rules_listed_form(_entry,
                                                     _step,
                                                     _work,
                                                     _size,
                                                     _whole);

        case D_DESC_STEP_AS:
            return d_internal_desc_rules_as(_rules,
                                            _set,
                                            _way,
                                            _entry,
                                            _step,
                                            _work,
                                            _size,
                                            _whole,
                                            _depth);

        default:
            return -1;
    }
}

/*
d_internal_desc_rules_apply
  Each rule's tests are tried in order, and the first rule whose tests all hold
is made, step by step, on a copy of the word in _work. A NONE step, or one
d_internal_desc_rules_step cannot make, means there is no such form.
*/
static long
d_internal_desc_rules_apply(
    const struct dj_desc_morphology* _rules,
    const struct dj_desc_rule_set*   _set,
    unsigned                         _way,
    const struct dj_desc_entry*      _entry,
    const char*                      _word,
    size_t                           _size,
    char*                            _work,
    int*                             _whole,
    int                              _depth
)
{
    const struct dj_desc_rule*   rule = NULL;
    size_t                       r = 0u;
    size_t                       k = 0u;

    // no set, or an empty or overlong word: nothing to make
    if ( (_set == NULL)  ||
         (_size == 0u)   ||
         (_size >= D_INTERNAL_DESC_RULES_WORD) )
    {
        return -1;
    }

    // the first rule whose tests all hold
    for (r = 0; r < _set->count; ++r)
    {
        rule = &_rules->rules[_set->first + r];

        for (k = 0;
             ( (k < rule->tests) &&
               (d_internal_desc_rules_test(_rules,
                                           &_rules->tests[rule->first_test + k],
                                           _entry,
                                           _word,
                                           _size)) );
             ++k)
        {
        }

        if (k == rule->tests)
        {
            break;
        }
    }

    // no rule holds: nothing to make
    if ( (r == _set->count) ||
         (rule == NULL) )
    {
        return -1;
    }

    memcpy(_work,
           _word,
           _size);
    size_t size = _size;

    // each of the rule's steps, in order
    for (k = 0; k < rule->steps; ++k)
    {
        // a step that says no form is made
        if (_rules->steps[rule->first_step + k].kind == D_DESC_STEP_NONE)
        {
            return -1;
        }

        if (d_internal_desc_rules_step(_rules,
                                       _set,
                                       _way,
                                       _entry,
                                       &_rules->steps[rule->first_step + k],
                                       _work,
                                       &size,
                                       _whole,
                                       _depth) != 0)
        {
            return -1;
        }
    }

    return (long)size;
}


//==============================================================================
// 4.  FORMS AND LEMMAS
//==============================================================================

/**
 * @brief Where an entry's head is in its lemma: the word before the head
 *        pattern's text (" of "), else the last word.
 *
 * @param[in]  _rules  the morphology: its head patterns.
 * @param[in]  _entry  the entry.
 * @param[out] _start  the head's first byte.
 * @param[out] _end    the byte past its last.
 */
static void
d_internal_desc_rules_head(
    const struct dj_desc_morphology* _rules,
    const struct dj_desc_entry*      _entry,
    size_t*                          _start,
    size_t*                          _end
)
{
    const char*                  lemma = _entry->lemma;
    const size_t                 size  = strlen(lemma);

    *_start = 0;
    *_end   = size;

    // the head of the category's lemmas: the word before its marker
    for (const struct dj_desc_head* head = _rules->heads;
         ( (head != NULL) &&
           (head->category != 0u) );
         ++head)
    {
        if (head->category != _entry->category)
        {
            continue;
        }

        const char* of = ( (head->before != NULL) &&
                           (head->before[0] != '\0') )
                             ? strstr(lemma,
                                      head->before) : NULL;
        *_end = (of != NULL) ? (size_t)(of - lemma) : size;

        // back from the end to the space before the head
        for (*_start = *_end;
             ( (*_start > 0u) &&
               (lemma[*_start - 1u] != ' ') );
             --*_start)
        {
        }

        return;
    }

    return;
}

/**
 * @brief An entry's form by the rules the way they go: its lemma for form 0;
 *        otherwise its head's form, between what comes before the head and
 *        what after.
 *
 * @note The head is the word before the head pattern's text (" of "), else
 *       the last word (d_internal_desc_rules_head); a lemma with an empty
 *       head is given as it is. An entry's listed form stands for the whole
 *       lemma.
 *
 * @param[in]  _rules     the morphology, or `NULL`.
 * @param[in]  _entry     the entry.
 * @param[in]  _form      the form.
 * @param[in]  _way       D_DESC_RULES_TO_FORM, or D_DESC_RULES_TO_OTHER for
 *                        its other spelling (DS173 A).
 * @param[out] _out       where to write.
 * @param[in]  _capacity  its size in bytes.
 * @return the length the whole form has; 0, an empty text, for no such form.
 */
static size_t
d_internal_desc_rules_form_way(
    const struct dj_desc_morphology* _rules,
    const struct dj_desc_entry*      _entry,
    unsigned                         _form,
    unsigned                         _way,
    char*                            _out,
    size_t                           _capacity
)
{
    struct dj_internal_desc_rules_out   o = { 0 };
    // work: filled before it is read
    char                                work[D_INTERNAL_DESC_RULES_WORD] =
        { 0 };
    size_t                              start = 0u;
    size_t                              end = 0u;
    int                                 whole = 0;

    if ( (_entry == NULL) ||
         (_entry->lemma == NULL) )
    {
        return d_internal_desc_rules_none(_out,
                                          _capacity);
    }

    o.out      = _out;
    o.capacity = _capacity;
    o.at       = 0;
    const char* lemma = _entry->lemma;
    const size_t size = strlen(lemma);

    // the base form is the lemma
    if (_form == D_DESC_WORD_FORM_BASE)
    {
        d_internal_desc_rules_put(&o,
                                  lemma,
                                  size);

        return d_internal_desc_rules_end(&o);
    }

    // no rules: no other form
    if (_rules == NULL)
    {
        return d_internal_desc_rules_none(_out,
                                          _capacity);
    }

    d_internal_desc_rules_head(_rules,
                               _entry,
                               &start,
                               &end);

    // an empty head has nothing to inflect: what is around it, as it is
    if (start == end)
    {
        d_internal_desc_rules_put(&o,
                                  lemma,
                                  size);

        return d_internal_desc_rules_end(&o);
    }

    const long got = d_internal_desc_rules_make(_rules,
                                                _entry->category,
                                                _form,
                                                _way,
                                                _entry,
                                                lemma + start,
                                                end - start,
                                                work,
                                                &whole,
                                                0);

    // a form the rules cannot make is none
    if (got < 0)
    {
        return d_internal_desc_rules_none(_out,
                                          _capacity);
    }

    // the head's form alone: what comes before the head, as it is
    if (!whole)
    {
        d_internal_desc_rules_put(&o,
                                  lemma,
                                  start);
    }

    d_internal_desc_rules_put(&o,
                              work,
                              (size_t)got);

    if (!whole)
    {
        d_internal_desc_rules_put(&o,
                                  lemma + end,
                                  size - end);
    }

    return d_internal_desc_rules_end(&o);
}

/*
d_desc_rules_form
  An entry's form by the rules, d_internal_desc_rules_form_way's to the form. No
such form gives an empty text and 0.
*/
size_t
d_desc_rules_form(
    const struct dj_desc_morphology* _rules,
    const struct dj_desc_entry*      _entry,
    unsigned                         _form,
    char*                            _out,
    size_t                           _capacity
)
{
    return d_internal_desc_rules_form_way(_rules,
                                          _entry,
                                          _form,
                                          D_DESC_RULES_TO_FORM,
                                          _out,
                                          _capacity);
}

/*
d_desc_rules_form_other
  Both spellings made, d_internal_desc_rules_form_way's each way, and the other
given where it is not the own: none for form 0, for a form with no other
spelling, and for one too long to tell apart, longer than two of the rules'
words.
*/
size_t
d_desc_rules_form_other(
    const struct dj_desc_morphology* _rules,
    const struct dj_desc_entry*      _entry,
    unsigned                         _form,
    char*                            _out,
    size_t                           _capacity
)
{
    struct dj_internal_desc_rules_out   o = { 0 };
    // own, other: filled before they are read
    char                                own[2u * D_INTERNAL_DESC_RULES_WORD] =
        { 0 };
    char                                other[2u * D_INTERNAL_DESC_RULES_WORD] =
        { 0 };

    const size_t m = d_internal_desc_rules_form_way(_rules,
                                                    _entry,
                                                    _form,
                                                    D_DESC_RULES_TO_FORM,
                                                    own,
                                                    sizeof(own));
    const size_t n = (_form == D_DESC_WORD_FORM_BASE)
                         ? 0u
                         : d_internal_desc_rules_form_way(_rules,
                                                          _entry,
                                                          _form,
                                                          D_DESC_RULES_TO_OTHER,
                                                          other,
                                                          sizeof(other));

    // no other form, one too long to tell, or the own spelling: none
    if ( (n == 0u)             ||
         (n >= sizeof(other))  ||
         (m >= sizeof(own))    ||
         ( (n == m) &&
           (memcmp(own,
                   other,
                   n) == 0) ) )
    {
        return d_internal_desc_rules_none(_out,
                                          _capacity);
    }

    o.out      = _out;
    o.capacity = _capacity;
    o.at       = 0;
    d_internal_desc_rules_put(&o,
                              other,
                              n);

    return d_internal_desc_rules_end(&o);
}

/*
d_desc_rules_lemma
  The lemma a word would have as a form of a word of the category: the form's
rules taken back ("keepers", a noun's plural: keeper). The reverse rules run
with no entry, so a test of an entry's flags or forms does not hold. No such
lemma gives an empty text and 0.
*/
size_t
d_desc_rules_lemma(
    const struct dj_desc_morphology* _rules,
    const char*                      _word,
    size_t                           _size,
    unsigned                         _category,
    unsigned                         _form,
    char*                            _out,
    size_t                           _capacity
)
{
    struct dj_internal_desc_rules_out   o = { 0 };
    // work: filled before it is read
    char                                work[D_INTERNAL_DESC_RULES_WORD] =
        { 0 };
    int                                 whole = 0;

    if ( (_rules == NULL) ||
         (_word == NULL) )
    {
        return d_internal_desc_rules_none(_out,
                                          _capacity);
    }

    long got = d_internal_desc_rules_apply(_rules,
                                           d_internal_desc_rules_set(
                                               _rules,
                                               _category,
                                               _form,
                                               D_DESC_RULES_TO_LEMMA),
                                           D_DESC_RULES_TO_LEMMA,
                                           NULL,
                                           _word,
                                           _size,
                                           work,
                                           &whole,
                                           0);

    if (got < 0)
    {
        return d_internal_desc_rules_none(_out,
                                          _capacity);
    }

    o.out      = _out;
    o.capacity = _capacity;
    o.at       = 0;
    d_internal_desc_rules_put(&o,
                              work,
                              (size_t)got);

    return d_internal_desc_rules_end(&o);
}

/*
d_desc_inflect
  The language's own inflect hook, where it has one; else its morphology's
rules, by d_desc_rules_form. A null language gives an empty text and 0.
*/
size_t
d_desc_inflect(
    const struct dj_desc_language* _language,
    const struct dj_desc_entry*    _entry,
    unsigned                       _form,
    char*                          _out,
    size_t                         _capacity
)
{
    // no language, no form
    if (_language == NULL)
    {
        return d_internal_desc_rules_none(_out,
                                          _capacity);
    }

    // the language's own hook first; else its rules
    if (_language->inflect != NULL)
    {
        return _language->inflect(_language,
                                  _entry,
                                  _form,
                                  _out,
                                  _capacity);
    }

    return d_desc_rules_form(_language->morphology,
                             _entry,
                             _form,
                             _out,
                             _capacity);
}

/*
d_desc_inflect_other
  Its morphology's other spelling, by d_desc_rules_form_other; for a language
with its own inflect hook, only where the hook writes the form as the rules do
(a C++ DLanguage's does, by default), for the other spelling is the rules'. A
null language gives an empty text and 0.
*/
size_t
d_desc_inflect_other(
    const struct dj_desc_language* _language,
    const struct dj_desc_entry*    _entry,
    unsigned                       _form,
    char*                          _out,
    size_t                         _capacity
)
{
    // hooked, ruled: filled before they are read
    char hooked[2u * D_INTERNAL_DESC_RULES_WORD] = { 0 };
    char ruled[2u * D_INTERNAL_DESC_RULES_WORD] = { 0 };

    // no language: no other spelling
    if (_language == NULL)
    {
        return d_internal_desc_rules_none(_out,
                                          _capacity);
    }

    // a hook's form: the rules' other spelling only where it is the rules'
    if (_language->inflect != NULL)
    {
        const size_t m = _language->inflect(_language,
                                            _entry,
                                            _form,
                                            hooked,
                                            sizeof(hooked));
        const size_t n = d_desc_rules_form(_language->morphology,
                                           _entry,
                                           _form,
                                           ruled,
                                           sizeof(ruled));

        // none, too long to tell, or the hook's own: no other spelling
        if ( (m == 0u)              ||
             (m >= sizeof(hooked))  ||
             (m != n)               ||
             (memcmp(hooked,
                     ruled,
                     m) != 0) )
        {
            return d_internal_desc_rules_none(_out,
                                              _capacity);
        }
    }

    return d_desc_rules_form_other(_language->morphology,
                                   _entry,
                                   _form,
                                   _out,
                                   _capacity);
}

/*
d_desc_lemma
  The language's own lemma hook, where it has one; else its morphology's rules
taken back, by d_desc_rules_lemma. A null language gives an empty text and 0.
*/
size_t
d_desc_lemma(
    const struct dj_desc_language* _language,
    const char*                    _word,
    size_t                         _size,
    unsigned                       _category,
    unsigned                       _form,
    char*                          _out,
    size_t                         _capacity
)
{
    // no language, no lemma
    if (_language == NULL)
    {
        return d_internal_desc_rules_none(_out,
                                          _capacity);
    }

    // the language's own hook first; else its rules
    if (_language->lemma != NULL)
    {
        return _language->lemma(_language,
                                _word,
                                _size,
                                _category,
                                _form,
                                _out,
                                _capacity);
    }

    return d_desc_rules_lemma(_language->morphology,
                              _word,
                              _size,
                              _category,
                              _form,
                              _out,
                              _capacity);
}
