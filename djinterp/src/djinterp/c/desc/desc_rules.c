/*******************************************************************************
* djinterp [c][desc]                                                desc_rules.c
*
*   desc's rules of form: a language's morphology, as gen_desc.py makes it
* tables from res/desc/<tag>/morphology.rules, applied to a word. A form's
* rules are tried in order and the first whose tests all hold is applied, its
* steps in turn; a lemma of more than one word inflects its head ("goal boxes",
* "points of view"). The same tables say, the other way, which lemma an unknown
* form would come from. Letters are UTF-8 code points, and an ASCII letter's
* case is ignored.
*
*   The engine asks here through d_desc_inflect and d_desc_lemma, which
* call a pack's hook instead where it has one: a language whose forms no table
* can say keeps them in code.
*
*
* path:      /src/djinterp/c/desc/desc_rules.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.01
*******************************************************************************/
#include "./desc_internal.h"  // the engine's parts
// std
#include <string.h>  // memcmp, memcpy, memmove, strlen, strstr


//==============================================================================
// 1.  WRITING OUT
//==============================================================================

// the longest word the rules make: a head word, and what they add to it
#define D_INTERNAL_DESC_RULES_WORD 256u

// how deep as=FORM may go: a form's rules may use another's, not forever
#define D_INTERNAL_DESC_RULES_DEPTH 4

struct dj_internal_desc_rules_out
{
    char*  out;
    size_t capacity;
    size_t at;
};

static void
d_internal_desc_rules_put(
    struct dj_internal_desc_rules_out*   _o,
    const char*                          _text,
    size_t                               _size
)
{
    size_t i;

    for (i = 0; i < _size; ++i)
    {
        if (_o->at + 1u < _o->capacity)
        {
            _o->out[_o->at] = _text[i];
        }

        ++_o->at;
    }

    return;
}

static size_t
d_internal_desc_rules_end(
    struct dj_internal_desc_rules_out* _o
)
{
    if (_o->capacity != 0u)
    {
        _o->out[(_o->at < _o->capacity) ? _o->at : _o->capacity - 1u] = '\0';
    }

    return _o->at;
}

static size_t
d_internal_desc_rules_none(
    char*  _out,
    size_t _capacity
)
{
    if (_capacity != 0u)
    {
        _out[0] = '\0';
    }

    return 0;
}


//==============================================================================
// 2.  LETTERS
//==============================================================================

// how many letters (code points) a word has
static size_t
d_internal_desc_rules_letters(
    const char* _word,
    size_t      _size
)
{
    size_t n = 0;
    size_t i;

    for (i = 0; i < _size; i += d_desc_char_at(_word, _size, i, NULL))
    {
        ++n;
    }

    return n;
}

// whether the letter at _word[_at, _end) is of the class; a capital desc
// cases compared as its small letter
static int
d_internal_desc_rules_of(
    const struct dj_desc_letter_class*   _class,
    const char*                          _word,
    size_t                               _at,
    size_t                               _end
)
{
    const char* l     = _class->letters;
    size_t      left  = strlen(l);
    size_t      k;
    uint32_t    have  = 0;
    uint32_t    want  = 0;
    int         found = 0;

    if (d_desc_char_at(_word, _end, _at, &have) == _end - _at)
    {
        have = d_desc_lower_code(have);

        while ( (left != 0u) && !found )
        {
            k      = d_desc_char_at(l, left, 0, &want);
            found  = (want == have);
            l     += k;
            left  -= k;
        }
    }

    return (found != (_class->complement != 0u)) ? 1 : 0;
}

/*
d_internal_desc_rules_ends
  Whether a word ends with a pattern: its letters (case ignored for ASCII)
and its classes (a byte k below 32, one letter of class k), matched from the
end.
*/
static int
d_internal_desc_rules_ends(
    const struct dj_desc_morphology*   _rules,
    const char*                        _word,
    size_t                             _size,
    const char*                        _pattern
)
{
    size_t        at = _size;
    size_t        i  = strlen(_pattern);
    size_t        start;
    unsigned char c;

    while (i > 0u)
    {
        c = (unsigned char)_pattern[i - 1u];

        if (at == 0u)
        {
            return 0;
        }

        if (c < 32u)
        {
            start = d_desc_char_before(_word, at);

            if (!d_internal_desc_rules_of(&_rules->classes[c - 1u], _word,
                                          start, at))
            {
                return 0;
            }

            at = start;
        }
        else
        {
            if ((unsigned char)d_desc_lower(_word[at - 1u]) != c)
            {
                return 0;
            }

            --at;
        }

        --i;
    }

    return 1;
}

// whether a word is one of a list's, whole, case ignored
static int
d_internal_desc_rules_listed(
    const char*        _word,
    size_t             _size,
    const char* const* _list
)
{
    size_t i;
    size_t k;

    for (i = 0; _list[i] != NULL; ++i)
    {
        if (strlen(_list[i]) != _size)
        {
            continue;
        }

        for (k = 0; (k < _size) && (d_desc_lower(_word[k]) == _list[i][k]);
             ++k)
        {
        }

        if (k == _size)
        {
            return 1;
        }
    }

    return 0;
}

// the runs of a class's letters a word holds: one, for one syllable
static size_t
d_internal_desc_rules_groups(
    const struct dj_desc_letter_class*   _class,
    const char*                          _word,
    size_t                               _size
)
{
    size_t groups = 0;
    size_t at     = 0;
    size_t end;
    int    in     = 0;

    while (at < _size)
    {
        end = at + d_desc_char_at(_word, _size, at, NULL);

        if (d_internal_desc_rules_of(_class, _word, at, end))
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

static int
d_internal_desc_rules_test(
    const struct dj_desc_morphology*   _rules,
    const struct dj_desc_rule_test*    _test,
    const struct dj_desc_entry*        _entry,
    const char*                        _word,
    size_t                             _size
)
{
    size_t letters = d_internal_desc_rules_letters(_word, _size);
    size_t i;
    int    holds   = 0;

    switch (_test->kind)
    {
        case D_DESC_TEST_ENDS:
            for (i = 0; (_test->texts[i] != NULL) && !holds; ++i)
            {
                holds = d_internal_desc_rules_ends(_rules, _word, _size,
                                                   _test->texts[i]);
            }

            break;

        case D_DESC_TEST_IN:
            holds = d_internal_desc_rules_listed(_word, _size, _test->texts);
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
            holds = (_entry != NULL) && ((_entry->flags & _test->number) != 0u);
            break;

        case D_DESC_TEST_LISTED:
            holds = (_entry != NULL) && (_test->number < D_DESC_FORMS) &&
                    (_entry->forms[_test->number] != NULL);
            break;

        case D_DESC_TEST_CAPITAL:
            holds = (_size != 0u) && (_word[0] >= 'A') && (_word[0] <= 'Z');
            break;

        case D_DESC_TEST_GROUPS:
            holds = (_test->klass != 0u) &&
                    (d_internal_desc_rules_groups(
                         &_rules->classes[_test->klass - 1u], _word,
                         _size) == _test->number);
            break;

        default:
            return 0;
    }

    return (holds != (_test->negate != 0u)) ? 1 : 0;
}

static const struct dj_desc_rule_set*
d_internal_desc_rules_set(
    const struct dj_desc_morphology*   _rules,
    unsigned                           _category,
    unsigned                           _form,
    unsigned                           _reverse
)
{
    const struct dj_desc_rule_set* set;

    for (set = _rules->sets; set->category != 0u; ++set)
    {
        if ( (set->category == _category) && (set->form == _form) &&
             (set->reverse == _reverse) )
        {
            return set;
        }
    }

    return NULL;
}

static long d_internal_desc_rules_apply(
    const struct dj_desc_morphology*   _rules,
    const struct dj_desc_rule_set*     _set,
    const struct dj_desc_entry*        _entry,
    const char*                        _word,
    size_t                             _size,
    char*                              _work,
    int*                               _whole,
    int                                _depth);

/*
d_internal_desc_rules_step
  One step of a rule, on the word in _work (*_size bytes of it): 0 when made,
-1 when the form is not to be had (NONE, a form not listed, too long).
*/
static int
d_internal_desc_rules_step(
    const struct dj_desc_morphology*   _rules,
    const struct dj_desc_rule_set*     _set,
    const struct dj_desc_entry*        _entry,
    const struct dj_desc_rule_step*    _step,
    char*                              _work,
    size_t*                            _size,
    int*                               _whole,
    int                                _depth
)
{
    char        again[D_INTERNAL_DESC_RULES_WORD];
    const char* listed;
    size_t      n;
    long        got;

    switch (_step->kind)
    {
        case D_DESC_STEP_KEEP:
            return 0;

        case D_DESC_STEP_DROP:
            for (n = 0; (n < _step->number) && (*_size > 0u); ++n)
            {
                *_size = d_desc_char_before(_work, *_size);
            }

            return 0;

        case D_DESC_STEP_ADD:
            n = strlen(_step->text);

            if (*_size + n >= D_INTERNAL_DESC_RULES_WORD)
            {
                return -1;
            }

            memcpy(_work + *_size, _step->text, n);
            *_size += n;

            return 0;

        // the last letter again: a whole letter, of however many bytes
        case D_DESC_STEP_DOUBLE:
            n = *_size - d_desc_char_before(_work, *_size);

            if ( (n == 0u) || (*_size + n >= D_INTERNAL_DESC_RULES_WORD) )
            {
                return -1;
            }

            memmove(_work + *_size, _work + *_size - n, n);
            *_size += n;

            return 0;

        // the entry's listed form, which stands for the whole lemma
        case D_DESC_STEP_LISTED:
            listed = ( (_entry != NULL) && (_step->number < D_DESC_FORMS) )
                         ? _entry->forms[_step->number] : NULL;

            if ( (listed == NULL) ||
                 (strlen(listed) >= D_INTERNAL_DESC_RULES_WORD) )
            {
                return -1;
            }

            *_size = strlen(listed);
            memcpy(_work, listed, *_size);
            *_whole = 1;

            return 0;

        // another form's rules, on the word as it is
        case D_DESC_STEP_AS:
            if (_depth >= D_INTERNAL_DESC_RULES_DEPTH)
            {
                return -1;
            }

            memcpy(again, _work, *_size);
            got = d_internal_desc_rules_apply(
                      _rules,
                      d_internal_desc_rules_set(_rules, _set->category,
                                                _step->number,
                                                _set->reverse),
                      _entry, again, *_size, _work, _whole, _depth + 1);

            if (got < 0)
            {
                return -1;
            }

            *_size = (size_t)got;

            return 0;

        default:
            return -1;
    }
}

/*
d_internal_desc_rules_apply
  A form's rules on a word, into _work (D_INTERNAL_DESC_RULES_WORD bytes):
the first rule whose tests all hold, its steps made in turn. Returns the
word's new size, or -1 for no such form. *_whole is set when the form is an
entry's listed one, which stands for the whole lemma.
*/
static long
d_internal_desc_rules_apply(
    const struct dj_desc_morphology*   _rules,
    const struct dj_desc_rule_set*     _set,
    const struct dj_desc_entry*        _entry,
    const char*                        _word,
    size_t                             _size,
    char*                              _work,
    int*                               _whole,
    int                                _depth
)
{
    const struct dj_desc_rule*   rule = NULL;
    size_t                       size;
    size_t                       r;
    size_t                       k;

    if ( (_set == NULL) || (_size == 0u) ||
         (_size >= D_INTERNAL_DESC_RULES_WORD) )
    {
        return -1;
    }

    for (r = 0; r < _set->count; ++r)
    {
        rule = &_rules->rules[_set->first + r];

        for (k = 0; (k < rule->tests) &&
                    d_internal_desc_rules_test(
                        _rules, &_rules->tests[rule->first_test + k], _entry,
                        _word, _size);
             ++k)
        {
        }

        if (k == rule->tests)
        {
            break;
        }
    }

    if ( (r == _set->count) || (rule == NULL) )
    {
        return -1;
    }

    memcpy(_work, _word, _size);
    size = _size;

    for (k = 0; k < rule->steps; ++k)
    {
        if (_rules->steps[rule->first_step + k].kind == D_DESC_STEP_NONE)
        {
            return -1;
        }

        if (d_internal_desc_rules_step(_rules, _set, _entry,
                                       &_rules->steps[rule->first_step + k],
                                       _work, &size, _whole, _depth) != 0)
        {
            return -1;
        }
    }

    return (long)size;
}


//==============================================================================
// 4.  FORMS AND LEMMAS
//==============================================================================

/*
d_desc_rules_form
  An entry's form by the rules: its lemma for form 0; otherwise its head's
form, between what comes before the head and what after.
*/
size_t
d_desc_rules_form(
    const struct dj_desc_morphology*   _rules,
    const struct dj_desc_entry*        _entry,
    unsigned                           _form,
    char*                              _out,
    size_t                             _capacity
)
{
    struct dj_internal_desc_rules_out   o;
    const struct dj_desc_head*          head;
    const char*                         lemma;
    const char*                         of = NULL;
    char                                work[D_INTERNAL_DESC_RULES_WORD];
    size_t                              size;
    size_t                              start = 0;
    size_t                              end;
    long                                got;
    int                                 whole = 0;

    if ( (_entry == NULL) || (_entry->lemma == NULL) )
    {
        return d_internal_desc_rules_none(_out, _capacity);
    }

    o.out      = _out;
    o.capacity = _capacity;
    o.at       = 0;
    lemma      = _entry->lemma;
    size       = strlen(lemma);
    end        = size;

    if (_form == D_DESC_WORD_FORM_BASE)
    {
        d_internal_desc_rules_put(&o, lemma, size);

        return d_internal_desc_rules_end(&o);
    }

    if (_rules == NULL)
    {
        return d_internal_desc_rules_none(_out, _capacity);
    }

    // the head: the word before " of ", else the last
    for (head = _rules->heads; (head != NULL) && (head->category != 0u);
         ++head)
    {
        if (head->category == _entry->category)
        {
            of = ( (head->before != NULL) && (head->before[0] != '\0') )
                     ? strstr(lemma, head->before) : NULL;
            end = (of != NULL) ? (size_t)(of - lemma) : size;

            for (start = end; (start > 0u) && (lemma[start - 1u] != ' ');
                 --start)
            {
            }

            break;
        }
    }

    // an empty head has nothing to inflect: what is around it, as it is
    if (start == end)
    {
        d_internal_desc_rules_put(&o, lemma, size);

        return d_internal_desc_rules_end(&o);
    }

    got = d_internal_desc_rules_apply(
              _rules,
              d_internal_desc_rules_set(_rules, _entry->category, _form, 0u),
              _entry, lemma + start, end - start, work, &whole, 0);

    if (got < 0)
    {
        return d_internal_desc_rules_none(_out, _capacity);
    }

    if (!whole)
    {
        d_internal_desc_rules_put(&o, lemma, start);
    }

    d_internal_desc_rules_put(&o, work, (size_t)got);

    if (!whole)
    {
        d_internal_desc_rules_put(&o, lemma + end, size - end);
    }

    return d_internal_desc_rules_end(&o);
}

/*
d_desc_rules_lemma
  The lemma a word would have as a form of a word of the category: the
form's rules taken back ("keepers", a noun's plural: keeper).
*/
size_t
d_desc_rules_lemma(
    const struct dj_desc_morphology*   _rules,
    const char*                        _word,
    size_t                             _size,
    unsigned                           _category,
    unsigned                           _form,
    char*                              _out,
    size_t                             _capacity
)
{
    struct dj_internal_desc_rules_out   o;
    char                                work[D_INTERNAL_DESC_RULES_WORD];
    long                                got;
    int                                 whole = 0;

    if ( (_rules == NULL) || (_word == NULL) )
    {
        return d_internal_desc_rules_none(_out, _capacity);
    }

    got = d_internal_desc_rules_apply(
              _rules, d_internal_desc_rules_set(_rules, _category, _form, 1u),
              NULL, _word, _size, work, &whole, 0);

    if (got < 0)
    {
        return d_internal_desc_rules_none(_out, _capacity);
    }

    o.out      = _out;
    o.capacity = _capacity;
    o.at       = 0;
    d_internal_desc_rules_put(&o, work, (size_t)got);

    return d_internal_desc_rules_end(&o);
}

size_t
d_desc_inflect(
    const struct dj_desc_language*   _language,
    const struct dj_desc_entry*      _entry,
    unsigned                         _form,
    char*                            _out,
    size_t                           _capacity
)
{
    if (_language == NULL)
    {
        return d_internal_desc_rules_none(_out, _capacity);
    }

    if (_language->inflect != NULL)
    {
        return _language->inflect(_language, _entry, _form, _out, _capacity);
    }

    return d_desc_rules_form(_language->morphology, _entry, _form, _out,
                             _capacity);
}

size_t
d_desc_lemma(
    const struct dj_desc_language*   _language,
    const char*                      _word,
    size_t                           _size,
    unsigned                         _category,
    unsigned                         _form,
    char*                            _out,
    size_t                           _capacity
)
{
    if (_language == NULL)
    {
        return d_internal_desc_rules_none(_out, _capacity);
    }

    if (_language->lemma != NULL)
    {
        return _language->lemma(_language, _word, _size, _category, _form,
                                _out, _capacity);
    }

    return d_desc_rules_lemma(_language->morphology, _word, _size,
                              _category, _form, _out, _capacity);
}
