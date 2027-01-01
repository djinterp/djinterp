/*******************************************************************************
* djinterp [container]                                          min_stack_desc.c
*
*   min_stack in words: the receiver. It reads logic forms (desc_logic.h; DS99
* A), not English: however a thing is said, the logic part of its pack
* (res/desc/<tag>/container.stack.logic) makes it one fact or one action, (holds
* S 5), (push S 5), and the session refuses what that says of nothing. Each
* reply is built as a term and written by desc, or is a form's one sentence; and
* its refusals' help is data (min_stack_desc_data.c, made from
* res/desc/<tag>/container.stack.*), so this file holds no sentence of any
* language. Its name is a live word: the stack's lexicon reads it from here,
* through a source, as it stands.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/stack/min_stack_desc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/stack/min_stack_desc.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy, memset, strcmp, strlen, strncmp, strstr
// djinterp
#include "../../../../../inc/djinterp/c/container/node/linked_node.h"  // dj_linked_node
#include "../../../../../inc/djinterp/c/desc/desc_logic.h"  // logic forms
#include "../../../../../inc/djinterp/c/desc/desc_pack.h"  // its pack
#include "./min_stack_desc_data.h"  // its pack in each language, its sentences
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, int64_t,
                                                          // uint64_t


//==============================================================================
// 1.  THE STACK AND ITS WORDS
//==============================================================================

// D_INTERNAL_MIN_STACK_ITEMS
//   constant: the most items an argument may have whose values the stack puts
// in; a longer one is taken as it is.
#define D_INTERNAL_MIN_STACK_ITEMS 64u

// D_INTERNAL_MIN_STACK_NAME
//   constant: the longest name the stack takes, its NUL among its bytes.
#define D_INTERNAL_MIN_STACK_NAME 64u

// dj_min_stack_desc
//   struct: a min_stack that takes commands and answers questions in words.
// Its name is a word its lexicon reads live: a name whose sense is the
// stack, so "todo" means (name stack) as "the stack" means (np stack).
struct dj_min_stack_desc
{
    struct dj_desc*           session;   // the session it hears in
    struct dj_desc_pack*      pack;      // its pack in the session's language
                                         // (desc_pack.h), which a second
                                         // stack in the session shares
    const char*               says[D_DESC_ADDRESSES]
                                  [D_INTERNAL_MIN_STACK_SAYS];
                                         // what it says, by its sentences'
                                         // constants, in each address
                                         // (DS140 B)
    struct dj_min_stack*      stack;     // the stack
    struct dj_desc_lexicon*   words;     // its live words, a lexicon of its
                                         // own: its name while it has one
    struct dj_desc_receiver   receiver;  // its receiver
    size_t                    count;     // how many the stack holds
    size_t                    then;      // how many a dry run would leave:
                                         // what a command in a sequence is
                                         // checked against
    struct dj_desc_number*    before;    // what it held before the last
                                         // command that changed it, bottom
                                         // first, which undo puts back
                                         // (DS118 A); NULL for none
    size_t                    befores;   // how many
    int                       undoable;  // 1 once a command changed it
    char                      name[D_INTERNAL_MIN_STACK_NAME];
                                         // its name, "" for none
    struct dj_desc_entry      named;     // its name as a lexicon's entry
    struct dj_desc_source     source;    // the source that gives it
};

/**
 * @brief The stack's live words, a source's entry hook: its name, while it has
 *        one.
 *
 * @param[in] _context  the stack in words.
 * @param[in] _index    the entry's index.
 * @return its name's entry at 0 while it has a name, else `NULL`.
 */
static const struct dj_desc_entry*
d_internal_min_stack_source_entry(
    void*  _context,
    size_t _index
)
{
    const struct dj_min_stack_desc* s =
        (const struct dj_min_stack_desc*)_context;

    return ( (_index == 0u) &&
             (s->name[0] != '\0') ) ? &s->named : NULL;
}

/**
 * @brief The top of a min_stack, removed from it. The binding pushes copies it
 *        allocated, never `NULL`, so `NULL` means empty.
 *
 * @param[in,out] _stack  the min_stack.
 * @return the value, the caller's to free; `NULL` when it is empty.
 */
static void*
d_internal_min_stack_take(
    struct dj_min_stack* _stack
)
{
    void* value = NULL;

    // an empty stack gives nothing
    if (d_container_failed(d_min_stack_pop(_stack,
                                           &value)))
    {
        return NULL;
    }

    return value;
}

/**
 * @brief Pushes a value onto a min_stack.
 *
 * @param[in,out] _stack  the min_stack.
 * @param[in]     _value  the value, which the stack then holds.
 * @return 0 when it is pushed, -1 when it is not.
 */
static int
d_internal_min_stack_put(
    struct dj_min_stack* _stack,
    void*                _value
)
{
    void* pushed = NULL;

    return d_container_failed(d_min_stack_push(_stack,
                                               _value,
                                               &pushed))
               ? -1 : 0;
}

// forward declarations
/**
 * @brief The stack's values, bottom first, as copies (DS118 A): each taken
 *        off, then put back.
 *
 * @param[in,out] _s       the stack in words.
 * @param[out]    _values  the copies, malloc'd, the caller's to free; `NULL`
 *                         for none.
 * @param[out]    _count   how many.
 * @return 0, or -1 for no memory, the stack as it was.
 */
static int
d_internal_min_stack_values(
    struct dj_min_stack_desc* _s,
    struct dj_desc_number**   _values,
    size_t*                   _count
)
{
    const size_t           n      = _s->count;
    void**                 taken  = NULL;
    struct dj_desc_number* copies = NULL;
    size_t                 k      = 0u;

    *_values = NULL;
    *_count  = 0u;

    // an empty stack: none
    if (n == 0u)
    {
        return 0;
    }

    taken  = (void**)malloc(sizeof(*taken) * n);
    copies = (struct dj_desc_number*)malloc(sizeof(*copies) * n);

    // each value taken off, top first, where there is room for them all
    while ( (taken != NULL)   &&
            (copies != NULL)  &&
            (k < n) )
    {
        taken[k] = d_internal_min_stack_take(_s->stack);

        // fewer than it counts: no more
        if (taken[k] == NULL)
        {
            break;
        }

        ++k;
    }

    // each put back, bottom first, its copy kept
    for (size_t i = k; i > 0u; --i)
    {
        copies[k - i] = *(const struct dj_desc_number*)taken[i - 1u];

        // one the stack would not take back is freed
        if (d_internal_min_stack_put(_s->stack,
                                     taken[i - 1u]) != 0)
        {
            free(taken[i - 1u]);
        }
    }

    free(taken);

    // no memory for them all
    if ( (copies == NULL) ||
         (k != n) )
    {
        free(copies);

        return -1;
    }

    *_values = copies;
    *_count  = n;

    return 0;
}

/**
 * @brief The stack holding these values in place of its own (DS118 A): each
 *        it holds freed, then a copy of each pushed, bottom first.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _values  the values, bottom first.
 * @param[in]     _count   how many.
 * @return 0, or -1 for no memory, the stack holding what it could.
 */
static int
d_internal_min_stack_put_back(
    struct dj_min_stack_desc*    _s,
    const struct dj_desc_number* _values,
    size_t                       _count
)
{
    // each value it holds, freed
    for (void* value = d_internal_min_stack_take(_s->stack);
         value != NULL;
         value = d_internal_min_stack_take(_s->stack))
    {
        free(value);
    }

    _s->count = 0u;

    // each value, a copy, bottom first
    for (size_t i = 0; i < _count; ++i)
    {
        struct dj_desc_number* copy =
            (struct dj_desc_number*)malloc(sizeof(*copy));

        // no memory, or a copy the stack would not take
        if (copy == NULL)
        {
            return -1;
        }

        *copy = _values[i];

        // one the stack would not take
        if (d_internal_min_stack_put(_s->stack,
                                     copy) != 0)
        {
            free(copy);

            return -1;
        }

        ++_s->count;
    }

    return 0;
}

/**
 * @brief Whether two runs of the stack's values are the same: as many, each
 *        the same number (DS118 A).
 *
 * @param[in] _a  the first, bottom first.
 * @param[in] _n  how many.
 * @param[in] _b  the second.
 * @param[in] _m  how many.
 * @return 1 when they are, else 0.
 */
static int
d_internal_min_stack_same(
    const struct dj_desc_number* _a,
    size_t                       _n,
    const struct dj_desc_number* _b,
    size_t                       _m
)
{
    // as many
    if (_n != _m)
    {
        return 0;
    }

    // each the same
    for (size_t i = 0; i < _n; ++i)
    {
        if ( (_a[i].digits != _b[i].digits) ||
             (_a[i].exponent != _b[i].exponent) )
        {
            return 0;
        }
    }

    return 1;
}

// forward declarations
/**
 * @brief The stack's receiver: a logic form (desc_logic.h) taken as a command,
 *        commands one after the other, or a question, and done, answered or
 *        refused. What its pack says of no fact and no action the session
 *        refuses, and a word no lexicon had, so that a near one can be
 *        suggested.
 *
 * @param[in,out] _context  the stack in words.
 * @param[in,out] _session  the session; it must be the stack's.
 * @param[in]     _form     the logic form.
 * @param[in]     _dry      0 to do it; else to check it against the stack as it
 *                          is.
 * @param[out]    _reply    what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, D_DESC_NOT_MINE for another session, or
 *         D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_accept(
    void*                      _context,
    struct dj_desc*            _session,
    const struct dj_desc_term* _form,
    int                        _dry,
    struct dj_desc_reply*      _reply
);

// forward declarations
/**
 * @brief What a question that asks which of several is meant calls the stack
 *        (DS92 A): its name, (name todo), while it has one.
 *
 * @param[in,out] _context  the stack in words.
 * @param[in,out] _session  the session.
 * @return its name as a term, or `NULL` for none, to be called as the session
 *         calls it ("the second stack").
 */
static const struct dj_desc_term*
d_internal_min_stack_called(
    void*           _context,
    struct dj_desc* _session
);

/**
 * @brief The stack's words in a language, by its tag, else by its primary
 *        subtag ("en-GB" speaks as "en"), as BCP 47's lookup goes.
 *
 * @param[in] _tag  the language's tag.
 * @return the language's words, or `NULL` when the stack has none in it.
 */
static const struct dj_internal_min_stack_tongue*
d_internal_min_stack_tongue(
    const char* _tag
)
{
    const struct dj_internal_min_stack_tongue* t = NULL;
    size_t                                     primary = 0u;

    // the tongues, for one tagged as asked
    for (t = dj_internal_min_stack_tongues; t->tag != NULL; ++t)
    {
        if (strcmp(t->tag,
                   _tag) == 0)
        {
            return t;
        }
    }

    // the tag's primary language, before any -
    for (primary = 0;
         (_tag[primary] != '\0') &&
         (_tag[primary] != '-');
         ++primary)
    {
    }

    // else the tongue of its primary language
    for (t = dj_internal_min_stack_tongues; t->tag != NULL; ++t)
    {
        if ( (strlen(t->tag) == primary) &&
             (strncmp(t->tag,
                      _tag,
                      primary) == 0) )
        {
            return t;
        }
    }

    return NULL;
}

/**
 * @brief Lines joined, each ended by a newline, in malloc's memory: the pack's
 *        text.
 *
 * @param[in]  _lines  the lines, `NULL` after the last.
 * @param[out] _size   the text's size in bytes.
 * @return the text, the caller's to free; `NULL` with no memory.
 */
static char*
d_internal_min_stack_join(
    const char* const* _lines,
    size_t*            _size
)
{
    size_t total = 0;
    size_t i = 0u;

    // the lines' length, a newline each
    for (i = 0; _lines[i] != NULL; ++i)
    {
        total += strlen(_lines[i]) + 1u;
    }

    char* text = (char*)malloc(total + 1u);

    // no memory: no text
    if (text == NULL)
    {
        return NULL;
    }

    // each line, and its newline
    for (total = 0, i = 0; _lines[i] != NULL; ++i)
    {
        const size_t n = strlen(_lines[i]);
        memcpy(text + total,
               _lines[i],
               n);
        total          += n;
        text[total++]   = '\n';
    }

    text[total] = '\0';
    *_size      = total;

    return text;
}

/**
 * @brief The stack's pack in its session's language, loaded as the program's
 *        own (it is compiled in, made by desc_gen from the files
 *        desc's gates hold to their specs), or shared with a stack loaded
 *        before; and each of its sentences found by its key.
 *
 * @param[in,out] _s  the stack in words: its pack and its sentences are set.
 * @return 0, or -1 when its language has no pack, the pack does not load, or it
 *         lacks a sentence.
 */
static int
d_internal_min_stack_load(
    struct dj_min_stack_desc* _s
)
{
    const struct dj_internal_min_stack_tongue*   tongue = NULL;
    size_t                                       size = 0;

    // the session's language, or no words to speak with: its tag, else its
    // primary subtag's ("en-GB" speaks as "en"), as BCP 47's lookup goes
    tongue = d_internal_min_stack_tongue(d_desc_language(_s->session)->tag);
    char* text = (tongue != NULL) ? d_internal_min_stack_join(tongue->pack,
                                                              &size)
                                  : NULL;

    // no memory for the pack's text
    if (text == NULL)
    {
        return -1;
    }

    int status = d_desc_pack_load(_s->session,
                                  text,
                                  size,
                                  D_DESC_PACK_TRUSTED,
                                  NULL,
                                  &_s->pack,
                                  NULL,
                                  0u);
    free(text);

    // each of the pack's messages the stack says, in each address: its
    // line for the address, else its plain line (DS140 B)
    for (size_t i = 0;
         (status == D_DESC_OK) &&
         (i < D_DESC_ADDRESSES * D_INTERNAL_MIN_STACK_SAYS);
         ++i)
    {
        struct dj_desc_style style = { 0 };

        d_desc_style_init(&style);
        style.address = (uint8_t)(i / D_INTERNAL_MIN_STACK_SAYS);
        const char* said = d_desc_pack_say_as(
                               _s->pack,
                               dj_internal_min_stack_keys
                                   [i % D_INTERNAL_MIN_STACK_SAYS],
                               &style);
        _s->says[style.address][i % D_INTERNAL_MIN_STACK_SAYS] = said;
        status = (said != NULL) ? D_DESC_OK : D_DESC_BAD_TEXT;
    }

    return (status == D_DESC_OK) ? 0 : -1;
}

/**
 * @brief One of the stack's messages, in the address of the style its session
 *        replies in (d_desc_replying; DS140 B), else the knob's.
 *
 * @param[in] _s     the stack.
 * @param[in] _says  D_INTERNAL_MIN_STACK_SAY_*.
 * @return the message.
 */
static const char*
d_internal_min_stack_says(
    const struct dj_min_stack_desc* _s,
    unsigned                        _says
)
{
    const struct dj_desc_style* style   = d_desc_replying(_s->session);
    const unsigned              address = (style != NULL)
                                              ? style->address
                                              : (unsigned)
                                                D_CFG_DESC_STYLE_ADDRESS;

    return _s->says[(address < D_DESC_ADDRESSES) ? address : 0u][_says];
}

/*
d_min_stack_desc_new
  The stack, its lexicon of live words (its name, through a source) used in the
session, its pack loaded in the session's language and its sentences found, and
its receiver named "stack" in the domain container.stack. Anything that cannot
be made frees what was: `NULL`.
*/
struct dj_min_stack_desc*
d_min_stack_desc_new(
    struct dj_desc* _session
)
{
    struct dj_min_stack_desc* s = NULL;

    // a session of a language is needed
    if ( (_session == NULL) ||
         (d_desc_language(_session) == NULL) )
    {
        return NULL;
    }

    s = (struct dj_min_stack_desc*)malloc(sizeof(*s));

    // no memory: no stack
    if (s == NULL)
    {
        return NULL;
    }

    memset(s,
           0,
           sizeof(*s));
    s->session = _session;
    s->stack   = NULL;

    // a stack that could not be made is none
    if (d_container_failed(d_min_stack_new(&s->stack)))
    {
        s->stack = NULL;
    }

    s->words = d_desc_lexicon_new(d_desc_language(_session),
                                  "container.stack");

    s->named.lemma    = s->name;
    s->named.sense    = "stack";
    s->named.domain   = "container.stack";
    s->named.category = D_DESC_CATEGORY_NAME;
    s->source.context = s;
    s->source.entry   = d_internal_min_stack_source_entry;

    // a stack, its words, its pack, and the session using them; else nothing
    if ( (s->stack == NULL)                   ||
         (s->words == NULL)                   ||
         (d_internal_min_stack_load(s) != 0)  ||
         (d_desc_use(_session,
                     s->words) != D_DESC_OK) )
    {
        d_min_stack_desc_free(s);

        return NULL;
    }

    d_desc_lexicon_source(s->words,
                          &s->source);
    s->receiver.object.meta = &dj_desc_receiver_meta;
    s->receiver.name        = "stack";
    s->receiver.context     = s;
    s->receiver.accept      = d_internal_min_stack_accept;
    s->receiver.domain      = "container.stack";
    s->receiver.call        = d_internal_min_stack_called;
    s->receiver.logic       = d_desc_pack_logic(s->pack);

    // a pack that does not say what its sentences mean is none
    if (s->receiver.logic == NULL)
    {
        d_min_stack_desc_free(s);

        return NULL;
    }

    return s;
}

/*
d_min_stack_desc_free
  The numbers the stack holds are freed, its words taken out of the session, its
hold on the pack given up, then the stack, its lexicon and itself. `NULL` is
left alone.
*/
void
d_min_stack_desc_free(
    struct dj_min_stack_desc* _stack
)
{
    // nothing to free
    if (_stack == NULL)
    {
        return;
    }

    // each value left, freed
    for (void* value = d_internal_min_stack_take(_stack->stack);
         value != NULL;
         value = d_internal_min_stack_take(_stack->stack))
    {
        free(value);
    }

    // its words out of the session, then its hold on the pack
    (void)d_desc_unuse(_stack->session,
                       _stack->words);

    // the pack unloaded from the session, where it was loaded
    if (_stack->pack != NULL)
    {
        (void)d_desc_pack_unload(_stack->session,
                                 _stack->pack);
    }

    d_min_stack_free(_stack->stack);
    d_desc_lexicon_free(_stack->words);
    free(_stack->before);
    free(_stack);

    return;
}

/*
d_min_stack_desc_receiver
  The stack's own receiver; `NULL` with no stack.
*/
const struct dj_desc_receiver*
d_min_stack_desc_receiver(
    const struct dj_min_stack_desc* _stack
)
{
    return (_stack != NULL) ? &_stack->receiver : NULL;
}

/*
d_min_stack_desc_stack
  The min_stack itself; `NULL` with no stack.
*/
struct dj_min_stack*
d_min_stack_desc_stack(
    struct dj_min_stack_desc* _stack
)
{
    return (_stack != NULL) ? _stack->stack : NULL;
}

/*
d_min_stack_desc_count
  How many numbers it holds; 0 with no stack.
*/
size_t
d_min_stack_desc_count(
    const struct dj_min_stack_desc* _stack
)
{
    return (_stack != NULL) ? _stack->count : 0u;
}

/*
d_min_stack_desc_name
  Its name, "" for none and with no stack.
*/
const char*
d_min_stack_desc_name(
    const struct dj_min_stack_desc* _stack
)
{
    return (_stack != NULL) ? _stack->name : "";
}


//==============================================================================
// 2.  TERMS
//==============================================================================

/**
 * @brief A term read from its s-expression, in the session's scratch.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _text     the s-expression.
 * @return the term, or `NULL` when the text is not one or the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_min_stack_read(
    struct dj_desc* _session,
    const char*     _text
)
{
    return d_desc_term_read(_session,
                            _text,
                            strlen(_text));
}

/**
 * @brief A list of up to four terms; a `NULL` after the first is left out.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _a        the first item.
 * @param[in]     _b        the second, or `NULL`.
 * @param[in]     _c        the third, or `NULL`.
 * @param[in]     _d        the fourth, or `NULL`.
 * @return the list, or `NULL` when the scratch is spent or the first is `NULL`.
 */
static const struct dj_desc_term*
d_internal_min_stack_list(
    struct dj_desc*            _session,
    const struct dj_desc_term* _a,
    const struct dj_desc_term* _b,
    const struct dj_desc_term* _c,
    const struct dj_desc_term* _d
)
{
    const struct dj_desc_term*   items[4] = { 0 };
    size_t                       n = 0;

    items[n++] = _a;

    // the list's items, each given
    if (_b != NULL)
    {
        items[n++] = _b;
    }

    // the third
    if (_c != NULL)
    {
        items[n++] = _c;
    }

    // the fourth
    if (_d != NULL)
    {
        items[n++] = _d;
    }

    return d_desc_term_list(_session,
                            items,
                            n);
}

/**
 * @brief (head a), (head a b), (head a b c): a list headed by a symbol.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _head     the head's name.
 * @param[in]     _a        the first item after it.
 * @param[in]     _b        the second, or `NULL`.
 * @param[in]     _c        the third, or `NULL`.
 * @return the list, or `NULL` when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_min_stack_make(
    struct dj_desc*            _session,
    const char*                _head,
    const struct dj_desc_term* _a,
    const struct dj_desc_term* _b,
    const struct dj_desc_term* _c
)
{
    return d_internal_min_stack_list(_session,
                                     d_desc_term_symbol(_session,
                                                        _head),
                                     _a,
                                     _b,
                                     _c);
}

/**
 * @brief Whether a term is a symbol of a name.
 *
 * @param[in] _session  the session.
 * @param[in] _term     the term, or `NULL`.
 * @param[in] _name     the name.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_symbol(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    const char*                _name
)
{
    return ( (_term != NULL)                      &&
             (_term->kind == D_DESC_TERM_SYMBOL)  &&
             (strcmp(d_desc_symbol_text(_session,
                                        _term->symbol),
                     _name) == 0) ) ? 1 : 0;
}

/**
 * @brief A refusal: what it is about, then why, what _said says written before
 *        the text.
 *
 * @param[in,out] _session  the session, which writes _said.
 * @param[out]    _reply    the reply; its about and why are set.
 * @param[in]     _about    the part refused.
 * @param[in]     _said     a term to say first, or `NULL`.
 * @param[in]     _text     the text after it, or `NULL`.
 * @return D_DESC_REFUSED.
 */
static int
d_internal_min_stack_refuse(
    struct dj_desc*            _session,
    struct dj_desc_reply*      _reply,
    const struct dj_desc_term* _about,
    const struct dj_desc_term* _said,
    const char*                _text
)
{
    size_t n = 0;

    _reply->about = _about;

    // what was said, in words, before why
    if (_said != NULL)
    {
        n = d_desc_say(_session,
                       _said,
                       NULL,
                       _reply->why,
                       sizeof(_reply->why));
    }

    // and why, where it fits
    if ( (_text != NULL) &&
         (n + 1u < sizeof(_reply->why)) )
    {
        snprintf(_reply->why + n,
                 sizeof(_reply->why) - n,
                 "%s%s",
                 (n != 0u) ? " " : "",
                 _text);
    }

    return D_DESC_REFUSED;
}

/**
 * @brief A refusal in the stack's tongue, after what _said says.
 *
 * @param[in]  _s      the stack in words: its sentences.
 * @param[out] _reply  the reply.
 * @param[in]  _about  the part refused.
 * @param[in]  _said   a term to say first, or `NULL`.
 * @param[in]  _says   which of its sentences, D_INTERNAL_MIN_STACK_SAY_*.
 * @return D_DESC_REFUSED.
 */
static int
d_internal_min_stack_no(
    const struct dj_min_stack_desc* _s,
    struct dj_desc_reply*           _reply,
    const struct dj_desc_term*      _about,
    const struct dj_desc_term*      _said,
    unsigned                        _says
)
{
    return d_internal_min_stack_refuse(_s->session,
                                       _reply,
                                       _about,
                                       _said,
                                       d_internal_min_stack_says(_s,
                                                                 _says));
}

/**
 * @brief A sentence of the stack's with its %s filled by a word.
 *
 * @param[in]  _text      the sentence; one "%s" at most.
 * @param[in]  _word      the word.
 * @param[out] _out       the sentence filled, cut to fit.
 * @param[in]  _capacity  its size in bytes.
 */
static void
d_internal_min_stack_fill(
    const char* _text,
    const char* _word,
    char*       _out,
    size_t      _capacity
)
{
    const char* at = strstr(_text,
                            "%s");

    // a message with no place for the word: the message as it is
    if (at == NULL)
    {
        snprintf(_out,
                 _capacity,
                 "%s",
                 _text);

        return;
    }

    snprintf(_out,
             _capacity,
             "%.*s%s%s",
             (int)(at - _text),
             _text,
             _word,
             at + 2);

    return;
}

/**
 * @brief A term for the reply to say, while it has room.
 *
 * @param[in,out] _reply  the reply.
 * @param[in]     _term   the term; `NULL` says nothing.
 */
static void
d_internal_min_stack_say(
    struct dj_desc_reply*      _reply,
    const struct dj_desc_term* _term
)
{
    // a term to say, while the reply has room
    if ( (_term != NULL) &&
         (_reply->count < D_DESC_REPLY_TERMS) )
    {
        _reply->say[_reply->count++] = _term;
    }

    return;
}


//==============================================================================
// 3.  WHAT THE STACK HOLDS, IN TERMS
//==============================================================================

/**
 * @brief A number the stack holds, as a term.
 *
 * @param[in,out] _s     the stack in words, for its session.
 * @param[in]     _node  the node that holds it.
 * @return the number term, or `NULL` when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_min_stack_value(
    struct dj_min_stack_desc*    _s,
    const struct dj_linked_node* _node
)
{
    return d_desc_term_number(_s->session,
                              (const struct dj_desc_number*)_node->value);
}

/**
 * @brief (clause be (subj TOP) (on (np top))), or the stack is empty.
 *
 * @param[in,out] _s  the stack in words.
 * @return the clause.
 */
static const struct dj_desc_term*
d_internal_min_stack_top(
    struct dj_min_stack_desc* _s
)
{
    // an empty stack says so
    if (_s->count == 0u)
    {
        return d_internal_min_stack_read(_s->session,
                                         "(clause be (subj (np stack (det "
                                         "the))) (comp (adj empty)))");
    }

    return d_internal_min_stack_list(_s->session,
                                     d_desc_term_symbol(_s->session,
                                                        "clause"),
                                     d_desc_term_symbol(_s->session,
                                                        "be"),
                                     d_internal_min_stack_make(
                                         _s->session,
                                         "subj",
                                         d_internal_min_stack_value(
                                             _s,
                                             _s->stack->top),
                                         NULL,
                                         NULL),
                                     d_internal_min_stack_read(
                                         _s->session,
                                         "(on (np top))"));
}

/**
 * @brief (num N): the count.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _count  the count.
 * @return the term.
 */
static const struct dj_desc_term*
d_internal_min_stack_counted(
    struct dj_min_stack_desc* _s,
    size_t                    _count
)
{
    return d_internal_min_stack_make(_s->session,
                                     "num",
                                     d_desc_term_integer(_s->session,
                                                         (int64_t)_count),
                                     NULL,
                                     NULL);
}

/*
d_min_stack_desc_describe
  The stack in a statement: empty; or that it holds N numbers, the values listed
top first (past 64 the rest counted, not listed), and, when there are two or
more, which is on top.
*/
const struct dj_desc_term*
d_min_stack_desc_describe(
    struct dj_min_stack_desc* _stack
)
{
    const struct dj_desc_term*    values[65] = { 0 };
    const struct dj_desc_term*    shown = NULL;
    const struct dj_desc_term*    holds = NULL;
    size_t                        n = 1;

    // no stack: nothing to describe
    if (_stack == NULL)
    {
        return NULL;
    }

    struct dj_desc* session = _stack->session;

    // an empty stack
    if (_stack->count == 0u)
    {
        return d_internal_min_stack_make(session,
                                         "statement",
                                         d_internal_min_stack_top(_stack),
                                         NULL,
                                         NULL);
    }

    // (and VALUES...), top first; past 64 the rest are counted, not listed
    values[0] = d_desc_term_symbol(session,
                                   "and");

    // the values from the top, as many as a description says
    for (const struct dj_linked_node* node = _stack->stack->top;
         (node != NULL) &&
         (n < 65u);
         node = node->next)
    {
        values[n++] = d_internal_min_stack_value(_stack,
                                                 node);
    }

    shown = (n == 2u) ? values[1] : d_desc_term_list(session,
                                                     values,
                                                     n);

    // (clause hold (subj (np stack (det the))) (obj (np number (num N)
    //     (apposition VALUES))))
    holds = d_internal_min_stack_list(session,
                                      d_desc_term_symbol(session,
                                                         "clause"),
                                      d_desc_term_symbol(session,
                                                         "hold"),
                                      d_internal_min_stack_read(
                                          session,
                                          "(subj (np stack (det the)))"),
                                      d_internal_min_stack_make(
                                          session,
                                          "obj",
                                          d_internal_min_stack_list(
                                              session,
                                              d_desc_term_symbol(session,
                                                                 "np"),
                                              d_desc_term_symbol(session,
                                                                 "number"),
                                              d_internal_min_stack_counted(
                                                  _stack,
                                                  _stack->count),
                                              d_internal_min_stack_make(
                                                  session,
                                                  "apposition",
                                                  shown,
                                                  NULL,
                                                  NULL)),
                                          NULL,
                                          NULL));

    // one value
    if (_stack->count == 1u)
    {
        return d_internal_min_stack_make(session,
                                         "statement",
                                         holds,
                                         NULL,
                                         NULL);
    }

    return d_internal_min_stack_make(session,
                                     "statement",
                                     d_internal_min_stack_make(
                                         session,
                                         "and",
                                         holds,
                                         d_internal_min_stack_top(_stack),
                                         NULL),
                                     NULL,
                                     NULL);
}

/**
 * @brief How many numbers are on the stack, said: "The stack holds three
 *        numbers.", "The stack is empty.", the facts "there are three numbers
 *        on the stack" and "there are no numbers on it" fold into (DS138 C),
 *        which a style may leave out.
 *
 * @param[in,out] _s  the stack in words.
 * @return the statement.
 */
static const struct dj_desc_term*
d_internal_min_stack_how_many(
    struct dj_min_stack_desc* _s
)
{
    struct dj_desc* session = _s->session;

    return d_internal_min_stack_make(
        session,
        "statement",
        d_internal_min_stack_list(session,
                                  d_desc_term_symbol(session,
                                                     "clause"),
                                  d_desc_term_symbol(session,
                                                     "exist"),
                                  d_internal_min_stack_make(
                                      session,
                                      "subj",
                                      (_s->count == 0u)
                                          ? d_internal_min_stack_read(
                                              session,
                                              "(np number (det no) (plural))")
                                          : d_internal_min_stack_list(
                                              session,
                                              d_desc_term_symbol(session,
                                                                 "np"),
                                              d_desc_term_symbol(session,
                                                                 "number"),
                                              d_internal_min_stack_counted(
                                                  _s,
                                                  _s->count),
                                              NULL),
                                      NULL,
                                      NULL),
                                  d_internal_min_stack_read(
                                      session,
                                      "(on (np stack (det the)))")),
        NULL,
        NULL);
}


//==============================================================================
// 4.  WHAT A FORM SAYS
//==============================================================================
//   what the stack is given is a logic form (desc_logic.h; DS99 A): its facts
// are (holds S X), (size S N) and (top S X), its actions (push S X), (pop S N),
// (clear S), (call S (name X)) and (undo), S the stack, as the logic part of
// its pack declares them (res/desc/<tag>/container.stack.logic).

/**
 * @brief Whether a name said is the stack's own (DS92 A): a name read from
 *        the sentence is a word of the stack's own lexicon, whose one word is
 *        its name, case ignored as the lexicon ignores it; one not read from
 *        it (made, not heard) is taken as its own.
 *
 * @param[in] _s     the stack in words.
 * @param[in] _word  the name's word.
 * @return 1 when it is the stack's name, else 0.
 */
static int
d_internal_min_stack_own_name(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _word
)
{
    struct dj_desc_analysis ways[2] = { 0 };
    char                    said[D_INTERNAL_MIN_STACK_NAME] = { 0 };

    const size_t size = d_desc_source(_s->session,
                                      _word,
                                      said,
                                      sizeof(said));

    // made, not heard: its own
    if (size == 0u)
    {
        return 1;
    }

    // a word of its own lexicon: its name
    return ( (size < sizeof(said)) &&
             (d_desc_lexicon_analyse(_s->words,
                                     said,
                                     size,
                                     ways,
                                     2u) != 0u) ) ? 1 : 0;
}

/**
 * @brief Whether what a fact or an action is of is the stack: (the stack), or
 *        its own name, not another stack's (DS92 A).
 *
 * @param[in] _s     the stack in words.
 * @param[in] _form  the fact or the action, its first argument the stack.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_own(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _form
)
{
    const struct dj_desc_term* of = d_desc_term_item(_form,
                                                     1);

    return ( (d_desc_term_is(_s->session,
                             of,
                             "the")) ||
             ( (d_desc_term_is(_s->session,
                               of,
                               "name")) &&
               (d_internal_min_stack_own_name(_s,
                                              d_desc_term_item(of,
                                                               1))) ) ) ? 1 : 0;
}

/**
 * @brief A fact of the stack's as it is said back, of (the stack), whatever it
 *        was called: "is todo empty?", "No, the stack is not empty."; a group's
 *        reply names it as it is called (DS139 C).
 *
 * @param[in,out] _s     the stack in words.
 * @param[in]     _fact  the fact, that it is not so, or several joined.
 * @return the fact.
 */
static const struct dj_desc_term*
d_internal_min_stack_said(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _fact
)
{
    static const char* const   round[] = { "not", "and", "or", NULL };
    const struct dj_desc_term* items[D_INTERNAL_MIN_STACK_ITEMS] = { NULL };
    int                        inside  = 0;

    // one too long
    if (_fact->count > D_INTERNAL_MIN_STACK_ITEMS)
    {
        return _fact;
    }

    // that it is not so, or several: each inside
    for (size_t i = 0; round[i] != NULL; ++i)
    {
        inside |= d_desc_term_is(_s->session,
                                 _fact,
                                 round[i]);
    }

    // its first argument (the stack)
    for (size_t i = 0; i < _fact->count; ++i)
    {
        items[i] = ( (inside) &&
                     (i != 0u) )  ? d_internal_min_stack_said(_s,
                                                              _fact->items[i])
                   : (i == 1u)    ? d_internal_min_stack_read(_s->session,
                                                              "(the stack)")
                                  : _fact->items[i];
    }

    return d_desc_term_list(_s->session,
                            items,
                            _fact->count);
}

/**
 * @brief Whether an argument is the stack's top, (top S), which only a stack
 *        that is not empty has.
 *
 * @param[in] _s    the stack in words.
 * @param[in] _arg  the argument.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_is_top(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _arg
)
{
    return ( (d_desc_term_is(_s->session,
                             _arg,
                             "top")) &&
             (d_internal_min_stack_own(_s,
                                       _arg)) ) ? 1 : 0;
}

/**
 * @brief An argument with each value it says of the stack as the number that
 *        is now: "the top of the stack", (top S), and its size, (size S).
 *
 * @param[in,out] _s    the stack in words.
 * @param[in]     _arg  the argument, or a part of it.
 * @return the argument; an empty stack's top stays as it is, and so does the
 *         top of one that a command checked before would have filled.
 */
static const struct dj_desc_term*
d_internal_min_stack_settled(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _arg
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* items[D_INTERNAL_MIN_STACK_ITEMS] = { NULL };
    const int                  top     = d_desc_term_is(session,
                                                        _arg,
                                                        "top");
    const int                  size    = d_desc_term_is(session,
                                                        _arg,
                                                        "size");

    // a value of the stack's: the number it is
    if ( (size) ||
         ( (top)              &&
           (_s->count != 0u)  &&
           (_s->stack->top != NULL) ) )
    {
        return !d_internal_min_stack_own(_s,
                                         _arg) ? _arg
            : size ? d_desc_term_integer(session,
                                         (int64_t)_s->count)
                   : d_internal_min_stack_value(_s,
                                                _s->stack->top);
    }

    // a number, a sum, or a list too long
    if ( (_arg == NULL)                              ||
         (_arg->kind != D_DESC_TERM_LIST)            ||
         (_arg->count > D_INTERNAL_MIN_STACK_ITEMS)  ||
         (d_desc_calc_is(session,
                         _arg)) )
    {
        return _arg;
    }

    // each of several
    for (size_t i = 0; i < _arg->count; ++i)
    {
        items[i] = d_internal_min_stack_settled(_s,
                                                _arg->items[i]);
    }

    return d_desc_term_list(session,
                            items,
                            _arg->count);
}

/**
 * @brief Why a sum has no value to push or to compare, by what working its
 *        value out gave (desc_calc.h); anything else is not a number.
 *
 * @param[in] _status  d_desc_calc_value's answer.
 * @return the sentence that says why, D_INTERNAL_MIN_STACK_SAY_*.
 */
static unsigned
d_internal_min_stack_no_value(
    int _status
)
{
    // why there is no exact value
    switch (_status)
    {
        case D_DESC_CALC_NOT_EXACT:
            return D_INTERNAL_MIN_STACK_SAY_NOT_EXACT;

        case D_DESC_CALC_UNDEFINED:
            return D_INTERNAL_MIN_STACK_SAY_NO_VALUE;

        case D_DESC_CALC_TOO_BIG:
            return D_INTERNAL_MIN_STACK_SAY_TOO_BIG;

        default:
            return D_INTERNAL_MIN_STACK_SAY_NUMBERS_ONLY;
    }
}

/**
 * @brief (clause VERB (subj (pronoun I)) (obj WHAT) (tense past)): what the
 *        stack did, and how many times: "I pushed 5 three times", "twice"
 *        (DS118 A).
 *
 * @param[in,out] _session  the session.
 * @param[in]     _verb     the verb's name.
 * @param[in]     _what     its object.
 * @param[in]     _times    how many times.
 * @return the clause.
 */
static const struct dj_desc_term*
d_internal_min_stack_did(
    struct dj_desc*            _session,
    const char*                _verb,
    const struct dj_desc_term* _what,
    size_t                     _times
)
{
    const struct dj_desc_term* items[6] = { 0 };

    items[0] = d_desc_term_symbol(_session,
                                  "clause");
    items[1] = d_desc_term_symbol(_session,
                                  _verb);
    items[2] = d_internal_min_stack_read(_session,
                                         "(subj (pronoun I))");
    items[3] = d_internal_min_stack_make(_session,
                                         "obj",
                                         _what,
                                         NULL,
                                         NULL);
    items[4] = d_internal_min_stack_read(_session,
                                         "(tense past)");
    items[5] = (_times == 2u)
        ? d_internal_min_stack_read(_session,
                                    "(adv twice)")
        : d_internal_min_stack_make(
              _session,
              "times",
              d_internal_min_stack_make(_session,
                                        "num",
                                        d_desc_term_integer(_session,
                                                            (int64_t)_times),
                                        NULL,
                                        NULL),
              NULL,
              NULL);

    return d_desc_term_list(_session,
                            items,
                            (_times > 1u) ? 6u : 5u);
}

/**
 * @brief Says what the stack did, and what is then on top: "I pushed 5; 5 is on
 *        top."
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _did    what it did, a clause.
 * @param[out]    _reply  the reply.
 */
static void
d_internal_min_stack_say_did(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _did,
    struct dj_desc_reply*      _reply
)
{
    d_internal_min_stack_say(_reply,
                             d_internal_min_stack_make(
                                 _s->session,
                                 "statement",
                                 d_internal_min_stack_make(
                                     _s->session,
                                     "and",
                                     _did,
                                     d_internal_min_stack_top(_s),
                                     NULL),
                                 NULL,
                                 NULL));

    return;
}


//==============================================================================
// 5.  COMMANDS
//==============================================================================

// D_INTERNAL_MIN_STACK_DO
//   constant: a command done.
#define D_INTERNAL_MIN_STACK_DO      0

// D_INTERNAL_MIN_STACK_CHECK
//   constant: checked against the stack as it is, setting how many it would
// then hold.
#define D_INTERNAL_MIN_STACK_CHECK   1

// D_INTERNAL_MIN_STACK_TOLD
//   constant: checked only that it is told as the stack does it, whatever the
// stack holds.
#define D_INTERNAL_MIN_STACK_TOLD    2

// D_INTERNAL_MIN_STACK_MOST
//   constant: the most numbers one command pushes or pops.
#define D_INTERNAL_MIN_STACK_MOST    64

/**
 * @brief Whether a term is a whole number, at least one: a number's, or a
 *        sum's exact value.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _term     the number or sum.
 * @param[out]    _out      the whole number.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_whole(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term,
    int64_t*                   _out
)
{
    struct dj_desc_number value = { 0 };

    return ( (d_desc_calc_value(_session,
                                _term,
                                &value) == D_DESC_CALC_EXACT)  &&
             (d_desc_term_integer_of(d_desc_term_number(_session,
                                                        &value),
                                     _out) == 0)               &&
             (*_out >= 1) ) ? 1 : 0;
}

/**
 * @brief Pushes a number onto the stack, its own copy.
 *
 * @param[in,out] _s      the stack in words: the stack, and how many it holds.
 * @param[in]     _value  the number.
 * @return D_DESC_OK, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_push_one(
    struct dj_min_stack_desc*    _s,
    const struct dj_desc_number* _value
)
{
    struct dj_desc_number* copy =
        (struct dj_desc_number*)malloc(sizeof(*copy));

    // no memory: refused
    if (copy == NULL)
    {
        return D_DESC_NO_MEMORY;
    }

    *copy      = *_value;
    copy->form = 0;

    // a copy the stack would not take is freed
    if (d_internal_min_stack_put(_s->stack,
                                 copy) != 0)
    {
        free(copy);

        return D_DESC_NO_MEMORY;
    }

    ++_s->count;

    return D_DESC_OK;
}

/**
 * @brief The numbers from one whole number to another, (range 1 5), checked, or
 *        pushed: each, up or down, from the first to the last (DS118 A).
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _what   the range.
 * @param[in]     _push   1 to push them, else to check them.
 * @param[out]    _count  how many, those before it added.
 * @param[out]    _reply  why it is refused.
 * @return D_DESC_OK; D_DESC_REFUSED for numbers not whole; or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_push_range(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _what,
    int                        _push,
    size_t*                    _count,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc_number value  = { 0, 0, 0u, 0u };
    int64_t               from   = 0;
    int64_t               to     = 0;
    int                   status = D_DESC_OK;

    // whole numbers
    if ( (d_desc_term_integer_of(d_desc_term_item(_what,
                                                  1),
                                 &from) != 0) ||
         (d_desc_term_integer_of(d_desc_term_item(_what,
                                                  2),
                                 &to) != 0) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _what,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_RANGE_WHOLE);
    }

    *_count += (size_t)( (to >= from) ? (to - from) : (from - to) ) + 1u;

    // each, either way
    for (int64_t k = from;
         ( (_push > 0) &&
           (status == D_DESC_OK) );
         k += (to >= from) ? 1 : -1)
    {
        value.digits = k;
        status       = d_internal_min_stack_push_one(_s,
                                                     &value);

        // the last, before the number after it, which may be none
        if (k == to)
        {
            break;
        }
    }

    return status;
}

/**
 * @brief The numbers a push names, counted, checked and pushed: a number, a
 *        sum's exact value, numbers joined ((and 3 8 13)), and numbers from one
 *        whole number to another ((range 1 5), DS118 A).
 *
 * @note The top of a stack that a command before would fill is a number, not
 *       known until it is: "push 5, then push the top".
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _what   what is pushed, settled.
 * @param[in]     _push   1 to push them, 0 to check them, -1 to check them only
 *                        as they are told, whatever the stack holds.
 * @param[out]    _count  how many, those before it added.
 * @param[out]    _reply  why one is refused.
 * @return D_DESC_OK; D_DESC_REFUSED for one that is not exactly a number, or a
 *         range of numbers not whole; or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_push_each(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _what,
    int                        _push,
    size_t*                    _count,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*       session = _s->session;
    struct dj_desc_number value   = { 0, 0, 0u, 0u };
    int                   status  = D_DESC_OK;

    // numbers joined: each
    if (d_desc_term_is(session,
                       _what,
                       "and"))
    {
        for (size_t i = 1;
             ( (status == D_DESC_OK) &&
               (i < _what->count) );
             ++i)
        {
            status = d_internal_min_stack_push_each(_s,
                                                    _what->items[i],
                                                    _push,
                                                    _count,
                                                    _reply);
        }

        return status;
    }

    // the top, of a stack that is empty, or that will not be by then
    if (d_internal_min_stack_is_top(_s,
                                    _what))
    {
        ++*_count;

        return ( (_push < 0) ||
                 (_s->count != 0u) )
                   ? D_DESC_OK
                   : d_internal_min_stack_refuse(
                         session,
                         _reply,
                         _what,
                         d_internal_min_stack_how_many(_s),
                         NULL);
    }

    // from one to another
    if (d_desc_term_is(session,
                       _what,
                       "range"))
    {
        return d_internal_min_stack_push_range(_s,
                                               _what,
                                               _push,
                                               _count,
                                               _reply);
    }

    // a number, or a sum's value, which it must have exactly
    status = d_desc_calc_value(session,
                               _what,
                               &value);

    // no exact value: why, after the sum
    if (status != D_DESC_CALC_EXACT)
    {
        return d_internal_min_stack_no(
            _s,
            _reply,
            _what,
            (status == D_DESC_CALC_NOT_A_SUM) ? NULL : _what,
            d_internal_min_stack_no_value(status));
    }

    ++*_count;

    return (_push > 0) ? d_internal_min_stack_push_one(_s,
                                                       &value)
                       : D_DESC_OK;
}

/**
 * @brief push: numbers onto the stack, each its own copy, as many times as it
 *        says ("three times", "twice"), said as "I pushed 3, 8 and 13; 13 is on
 *        top.", "I pushed 1 to 5; 5 is on top.", "I pushed 5 three times; 5 is
 *        on top."
 *
 * @note Every number is checked before any is pushed
 *       (d_internal_min_stack_push_each): one that is not exactly a number
 *       refuses them all; so do more than 64 in all.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _act    the action, (push S X).
 * @param[in]     _times  how many times.
 * @param[in]     _mode   D_INTERNAL_MIN_STACK_*: done, checked, or checked as
 *                        told.
 * @param[out]    _reply  what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_push(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _act,
    size_t                     _times,
    int                        _mode,
    struct dj_desc_reply*      _reply
)
{
    const struct dj_desc_term* what   = d_internal_min_stack_settled(
        _s,
        d_desc_term_item(_act,
                         2));
    size_t                     count  = 0u;
    int                        status = D_DESC_OK;

    // some number, or every one: which is not said
    if ( (d_desc_term_is(_s->session,
                         what,
                         "some")) ||
         (d_desc_term_is(_s->session,
                         what,
                         "every")) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       what,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_PUSH_WHAT);
    }

    status = d_internal_min_stack_push_each(
        _s,
        what,
        (_mode == D_INTERNAL_MIN_STACK_TOLD) ? -1 : 0,
        &count,
        _reply);

    // one that is no number, or too many
    if (status != D_DESC_OK)
    {
        return status;
    }

    // more than 64 in all
    if ( (count > D_INTERNAL_MIN_STACK_MOST) ||
         (count * _times > D_INTERNAL_MIN_STACK_MOST) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _act,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_PUSH_AT_MOST);
    }

    // checked: the count it would come to
    if (_mode != D_INTERNAL_MIN_STACK_DO)
    {
        _s->then = _s->count + count * _times;

        return D_DESC_OK;
    }

    // each time
    for (size_t t = 0;
         ( (status == D_DESC_OK) &&
           (t < _times) );
         ++t)
    {
        status = d_internal_min_stack_push_each(_s,
                                                what,
                                                1,
                                                &count,
                                                _reply);
    }

    // done, or to be: what it did
    if (status == D_DESC_OK)
    {
        d_internal_min_stack_say_did(_s,
                                     d_internal_min_stack_did(_s->session,
                                                              "push",
                                                              what,
                                                              _times),
                                     _reply);
    }

    return status;
}

/**
 * @brief Pops numbers off the stack, and says so: "I popped 13 and 8; 3 is
 *        on top."
 *
 * @param[in,out] _s      the stack in words: the stack, and how many it
 *                        holds.
 * @param[in]     _many   how many: 1 to 64, no more than it holds.
 * @param[out]    _reply  what is said back.
 */
static void
d_internal_min_stack_pop_off(
    struct dj_min_stack_desc* _s,
    size_t                    _many,
    struct dj_desc_reply*     _reply
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* popped[D_INTERNAL_MIN_STACK_MOST + 1] = { 0 };

    popped[0] = d_desc_term_symbol(session,
                                   "and");

    // each value popped, freed
    for (size_t i = 0; i < _many; ++i)
    {
        struct dj_desc_number* value = (struct dj_desc_number*)
                                       d_internal_min_stack_take(_s->stack);

        popped[i + 1u] = d_desc_term_number(session,
                                            value);
        free(value);
        --_s->count;
    }

    d_internal_min_stack_say_did(_s,
                                 d_internal_min_stack_did(
                                     session,
                                     "pop",
                                     (_many == 1u)
                                         ? popped[1]
                                         : d_desc_term_list(session,
                                                            popped,
                                                            _many + 1u),
                                     1u),
                                 _reply);

    return;
}

/**
 * @brief pop: as many numbers as it says off the stack, as many times: "pop 2
 *        numbers twice", four (DS118 A).
 *
 * @note How many is a whole number, at least one, a sum's exact value too. An
 *       empty stack has nothing to pop; one that holds fewer says what it
 *       holds; more than 64 at once is refused.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _act    the action, (pop S N).
 * @param[in]     _times  how many times.
 * @param[in]     _mode   D_INTERNAL_MIN_STACK_*: done, checked, or checked as
 *                        told.
 * @param[out]    _reply  what is said back, or why it is refused.
 * @return D_DESC_OK or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_pop(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _act,
    size_t                     _times,
    int                        _mode,
    struct dj_desc_reply*      _reply
)
{
    const struct dj_desc_term* how  = d_internal_min_stack_settled(
        _s,
        d_desc_term_item(_act,
                         2));
    int64_t                    many = 0;

    // not a whole number of them
    if (!d_internal_min_stack_whole(_s->session,
                                    how,
                                    &many))
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       how,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_POP_WHOLE);
    }

    // nothing to pop
    if ( (_mode != D_INTERNAL_MIN_STACK_TOLD) &&
         (_s->count == 0u) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _act,
                                       d_internal_min_stack_how_many(_s),
                                       D_INTERNAL_MIN_STACK_SAY_NOTHING);
    }

    many = (many > INT64_MAX / (int64_t)_times) ? INT64_MAX
                                                : many * (int64_t)_times;

    // more than it holds: what it holds
    if ( (_mode != D_INTERNAL_MIN_STACK_TOLD) &&
         ((uint64_t)many > (uint64_t)_s->count) )
    {
        return d_internal_min_stack_refuse(_s->session,
                                           _reply,
                                           how,
                                           d_internal_min_stack_how_many(_s),
                                           NULL);
    }

    // more than 64 at once
    if (many > D_INTERNAL_MIN_STACK_MOST)
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       how,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_AT_MOST);
    }

    // checked: the count it would come to
    if (_mode != D_INTERNAL_MIN_STACK_DO)
    {
        _s->then = ((size_t)many <= _s->count) ? _s->count - (size_t)many
                                               : 0u;

        return D_DESC_OK;
    }

    d_internal_min_stack_pop_off(_s,
                                 (size_t)many,
                                 _reply);

    return D_DESC_OK;
}

/**
 * @brief Clears the stack, and says so: "I cleared the stack; it is empty."
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _mode   D_INTERNAL_MIN_STACK_DO to clear it, else to check it.
 * @param[out]    _reply  what is said back.
 * @return D_DESC_OK.
 */
static int
d_internal_min_stack_clear(
    struct dj_min_stack_desc* _s,
    int                       _mode,
    struct dj_desc_reply*     _reply
)
{
    _s->then = 0u;

    // checked only
    if (_mode != D_INTERNAL_MIN_STACK_DO)
    {
        return D_DESC_OK;
    }

    // each value, freed
    while (_s->count != 0u)
    {
        free(d_internal_min_stack_take(_s->stack));
        --_s->count;
    }

    // "I cleared the stack; it is empty."
    d_internal_min_stack_say(
        _reply,
        d_internal_min_stack_read(
            _s->session,
            "(statement (and (clause clear (subj (pronoun I)) (obj (np stack "
            "(det the))) (tense past)) (clause be (subj (pronoun it)) (comp "
            "(adj empty)))))"));

    return D_DESC_OK;
}

/**
 * @brief A new name for the stack, a word no lexicon has, as it was written
 *        ("ToDo"): refused when it does not fit, or when the session knows
 *        it; kept, unless only checked.
 *
 * @param[in,out] _s      the stack in words: its name.
 * @param[in]     _word   the word.
 * @param[in]     _mode   D_INTERNAL_MIN_STACK_DO to keep it, else to check it.
 * @param[out]    _reply  why it is refused.
 * @return D_DESC_OK, or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_new_name(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _word,
    int                        _mode,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc* session = _s->session;
    char            written[D_INTERNAL_MIN_STACK_NAME] = { 0 };
    char            why[160] = { 0 };
    size_t          n = d_desc_source(session,
                                      _word,
                                      written,
                                      sizeof(written));

    // no source to say it as written: the word as the reader has it
    if (n == 0u)
    {
        n = (size_t)snprintf(written,
                             sizeof(written),
                             "%s",
                             d_desc_symbol_text(session,
                                                _word->symbol));
    }

    // a name too long is refused
    if (n >= sizeof(written))
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _word,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_CALL_WHAT);
    }

    // a word the lexicons have is no name
    if (d_desc_known(session,
                     written,
                     n))
    {
        d_internal_min_stack_fill(d_internal_min_stack_says(
                                      _s,
                                      D_INTERNAL_MIN_STACK_SAY_KNOWN_WORD),
                                  written,
                                  why,
                                  sizeof(why));

        return d_internal_min_stack_refuse(session,
                                           _reply,
                                           _word,
                                           NULL,
                                           why);
    }

    // told to: the name is kept
    if (_mode == D_INTERNAL_MIN_STACK_DO)
    {
        memcpy(_s->name,
               written,
               n + 1u);
    }

    return D_DESC_OK;
}

/**
 * @brief (call S (name WORD)): the stack named, so that WORD is a word of its
 *        lexicon's while it is called so. A name is a word no lexicon has
 *        (d_internal_min_stack_new_name); its own name said again is kept as it
 *        is written now ("todo" for "ToDo").
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _act    the action.
 * @param[in]     _mode   D_INTERNAL_MIN_STACK_DO to do it, else to check it.
 * @param[out]    _reply  what is said back, or why it is refused.
 * @return D_DESC_OK or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_call(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _act,
    int                        _mode,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* word    = d_desc_term_item(
        d_desc_term_item(_act,
                         2),
        1);
    char                       written[D_INTERNAL_MIN_STACK_NAME] = { 0 };
    size_t                     n       = 0u;

    // a new word, as it was written ("ToDo"); not one the session knows
    if ( (word != NULL) &&
         ((word->flags & D_DESC_TERM_FLAG_NEW) != 0u) )
    {
        const int status = d_internal_min_stack_new_name(_s,
                                                         word,
                                                         _mode,
                                                         _reply);

        // one it may not have
        if (status != D_DESC_OK)
        {
            return status;
        }
    }
    else if (!d_internal_min_stack_symbol(session,
                                          word,
                                          "stack"))
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       word,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_CALL_WHAT);
    }

    // checked only
    if (_mode != D_INTERNAL_MIN_STACK_DO)
    {
        return D_DESC_OK;
    }

    // its own name again: kept, as it is written now, where it fits
    n = d_desc_source(session,
                      word,
                      written,
                      sizeof(written));

    // one that fits
    if ( (n != 0u) &&
         (n < sizeof(written)) )
    {
        memcpy(_s->name,
               written,
               n + 1u);
    }

    // "I called the stack todo.": its name, the live word's sense
    d_internal_min_stack_say(
        _reply,
        d_internal_min_stack_read(
            session,
            "(statement (clause call (subj (pronoun I)) (obj "
            "(np stack (det the))) (as (name stack)) (tense "
            "past)))"));

    return D_DESC_OK;
}

/**
 * @brief undo: the stack put back as the last command that changed it found
 *        it (DS118 A), said as "I undid that; 5 is on top." Undo is such a
 *        command too, so undo again does again what it undid
 *        (d_internal_min_stack_accept).
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _act    the action, (undo).
 * @param[in]     _mode   D_INTERNAL_MIN_STACK_DO to do it, else to check it; a
 *                        check sets how many the stack would then hold.
 * @param[out]    _reply  what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_undo(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _act,
    int                        _mode,
    struct dj_desc_reply*      _reply
)
{
    // nothing done yet
    if (!_s->undoable)
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _act,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_NOTHING_UNDO);
    }

    // checked: the count it would come to
    if (_mode != D_INTERNAL_MIN_STACK_DO)
    {
        _s->then = _s->befores;

        return D_DESC_OK;
    }

    // no memory
    if (d_internal_min_stack_put_back(_s,
                                      _s->before,
                                      _s->befores) != 0)
    {
        return D_DESC_NO_MEMORY;
    }

    // "I undid that; 5 is on top."
    d_internal_min_stack_say_did(_s,
                                 d_internal_min_stack_did(
                                     _s->session,
                                     "undo",
                                     d_internal_min_stack_read(
                                         _s->session,
                                         "(pronoun that)"),
                                     1u),
                                 _reply);

    return D_DESC_OK;
}

// D_INTERNAL_MIN_STACK_NEITHER
//   constant: an answer that is neither yes nor no: what is on top.
#define D_INTERNAL_MIN_STACK_NEITHER (-1)

/**
 * @brief Whether a fact is so, and what is said of it (DS114 A).
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _fact   the fact asked.
 * @param[out]    _holds  1 when it is so, 0 when not, or
 *                        D_INTERNAL_MIN_STACK_NEITHER for what is asked what it
 *                        is, and for the top of an empty stack.
 * @param[in,out] _reply  the answer, put after what it says already; or why it
 *                        is refused.
 * @return D_DESC_OK or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_asked(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _fact,
    int*                       _holds,
    struct dj_desc_reply*      _reply
);

/**
 * @brief How many numbers the stack holds, counted: while a sequence is
 *        checked, its count is what the commands before would leave.
 *
 * @param[in] _s  the stack in words.
 * @return how many.
 */
static size_t
d_internal_min_stack_held(
    const struct dj_min_stack_desc* _s
)
{
    size_t held = 0u;

    // each node, from the top
    for (const struct dj_linked_node* node = _s->stack->top;
         node != NULL;
         node = node->next)
    {
        ++held;
    }

    return held;
}

/**
 * @brief What a command asks, (question P), answered after what the commands
 *        before it do: "push 5, then tell me what is on top", "peek".
 *
 * @note A check asks it of the stack as it is, for whether it has an answer.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _what   what it asks.
 * @param[in]     _mode   D_INTERNAL_MIN_STACK_*: done, checked, or checked as
 *                        told.
 * @param[out]    _reply  the answer, where it is done; or why it is refused.
 * @return D_DESC_OK or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_tell(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _what,
    int                        _mode,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc_reply answer = { 0 };
    const int            done   = (_mode == D_INTERNAL_MIN_STACK_DO);
    const size_t         count  = _s->count;
    int                  holds  = 0;
    int                  status = D_DESC_OK;

    _s->count = done ? count : d_internal_min_stack_held(_s);
    status    = d_internal_min_stack_asked(_s,
                                           d_desc_term_item(_what,
                                                            1),
                                           &holds,
                                           done ? _reply : &answer);
    _s->count = count;
    _s->then  = count;

    // one with no answer: why
    if ( (status != D_DESC_OK) &&
         (!done) )
    {
        *_reply = answer;
    }

    return status;
}

/**
 * @brief An action by its name: push, pop, clear, call or undo, as many times
 *        as (times N A) says, a whole number, at least one; or what a command
 *        asks.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _act    the action.
 * @param[in]     _mode   D_INTERNAL_MIN_STACK_*: done, checked, or checked as
 *                        told.
 * @param[out]    _reply  what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_act(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _act,
    int                        _mode,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*            session = _s->session;
    const int                  again   = d_desc_term_is(session,
                                                        _act,
                                                        "times");
    const struct dj_desc_term* act     = again ? d_desc_term_item(_act,
                                                                  2)
                                               : _act;
    int64_t                    times   = 1;

    // how many times: a whole number of them
    if ( (again) &&
         ( (!d_internal_min_stack_whole(session,
                                        d_desc_term_item(_act,
                                                         1),
                                        &times)) ||
           (times > D_INTERNAL_MIN_STACK_MOST) ) )
    {
        return d_desc_logic_more(session,
                                 _s->receiver.logic,
                                 "times",
                                 0u,
                                 _reply);
    }

    // what it asks
    if (d_desc_term_is(session,
                       act,
                       "question"))
    {
        return d_internal_min_stack_tell(_s,
                                         act,
                                         _mode,
                                         _reply);
    }

    // what puts it back as it was, which is of no stack by name
    if (d_desc_term_is(session,
                       act,
                       "undo"))
    {
        return d_internal_min_stack_undo(_s,
                                         act,
                                         _mode,
                                         _reply);
    }

    // another stack's
    if (!d_internal_min_stack_own(_s,
                                  act))
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       d_desc_term_item(act,
                                                        1),
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_ONE_STACK);
    }

    // push
    if (d_desc_term_is(session,
                       act,
                       "push"))
    {
        return d_internal_min_stack_push(_s,
                                         act,
                                         (size_t)times,
                                         _mode,
                                         _reply);
    }

    // pop
    if (d_desc_term_is(session,
                       act,
                       "pop"))
    {
        return d_internal_min_stack_pop(_s,
                                        act,
                                        (size_t)times,
                                        _mode,
                                        _reply);
    }

    // call
    if (d_desc_term_is(session,
                       act,
                       "call"))
    {
        return d_internal_min_stack_call(_s,
                                         act,
                                         _mode,
                                         _reply);
    }

    return d_internal_min_stack_clear(_s,
                                      _mode,
                                      _reply);
}

/**
 * @brief A refusal of one command of a sequence: the command said, as its one
 *        sentence, and why it refuses them all.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _act    the command.
 * @param[in]     _says   why, D_INTERNAL_MIN_STACK_SAY_*.
 * @param[out]    _reply  the refusal.
 * @return D_DESC_REFUSED.
 */
static int
d_internal_min_stack_not_so(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _act,
    unsigned                   _says,
    struct dj_desc_reply*      _reply
)
{
    return d_internal_min_stack_no(
        _s,
        _reply,
        _act,
        d_desc_logic_meaning(_s->session,
                             _s->receiver.logic,
                             d_internal_min_stack_make(_s->session,
                                                       "command",
                                                       _act,
                                                       NULL,
                                                       NULL)),
        _says);
}

/**
 * @brief Commands one after the other as they are told, before any is checked
 *        against the stack: no more than a reply can say, none that names the
 *        stack, whose name makes a word the rest cannot be read with, and no
 *        undo, which undoes a whole sentence (DS118 A).
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _and    the commands, (and A ...).
 * @param[out]    _reply  why one is refused, and that none is done.
 * @return D_DESC_OK or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_order(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _and,
    struct dj_desc_reply*      _reply
)
{
    char most[24] = { 0 };
    char why[160] = { 0 };

    // a sequence longer than a reply can say
    if (_and->count - 1u > D_DESC_REPLY_TERMS)
    {
        (void)snprintf(most,
                       sizeof(most),
                       "%u",
                       (unsigned)D_DESC_REPLY_TERMS);
        d_internal_min_stack_fill(d_internal_min_stack_says(
                                      _s,
                                      D_INTERNAL_MIN_STACK_SAY_AT_MOST_DO),
                                  most,
                                  why,
                                  sizeof(why));

        return d_internal_min_stack_refuse(_s->session,
                                           _reply,
                                           _and,
                                           NULL,
                                           why);
    }

    // each command, as it is told
    for (size_t i = 1; i < _and->count; ++i)
    {
        const struct dj_desc_term* act   = _and->items[i];
        const int                  named = d_desc_term_is(_s->session,
                                                          act,
                                                          "call");
        size_t                     n     = 0u;

        // what is never in a sequence
        if ( (named) ||
             (d_desc_term_is(_s->session,
                             act,
                             "undo")) )
        {
            return d_internal_min_stack_not_so(
                _s,
                act,
                named ? D_INTERNAL_MIN_STACK_SAY_NAME_ALONE
                      : D_INTERNAL_MIN_STACK_SAY_UNDO_ALONE,
                _reply);
        }

        // one refused: why, and that none is done
        if (d_internal_min_stack_act(_s,
                                     act,
                                     D_INTERNAL_MIN_STACK_TOLD,
                                     _reply) != D_DESC_OK)
        {
            n = strlen(_reply->why);
            (void)snprintf(_reply->why + n,
                           sizeof(_reply->why) - n,
                           " %s",
                           d_internal_min_stack_says(
                               _s,
                               D_INTERNAL_MIN_STACK_SAY_NONE_DONE));

            return D_DESC_REFUSED;
        }
    }

    return D_DESC_OK;
}

/**
 * @brief Commands one after the other, (and A ...) (L28 A): all of them, in
 *        order, or none.
 *
 * @note What each tells is checked first (d_internal_min_stack_order); then
 *       each against the stack as the ones before it would leave it, which only
 *       pop can fail; and only then is each done. The first that fails refuses
 *       the whole: by its own why if it is the first, which the stack as it is
 *       answers, or as one the stack would by then hold too few for.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _and    the commands.
 * @param[in]     _mode   D_INTERNAL_MIN_STACK_*: done, checked, or checked as
 *                        told.
 * @param[out]    _reply  what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_sequence(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _and,
    int                        _mode,
    struct dj_desc_reply*      _reply
)
{
    const size_t saved  = _s->count;
    size_t       i      = 0u;
    size_t       n      = 0u;
    int          status = d_internal_min_stack_order(_s,
                                                     _and,
                                                     _reply);

    // refused as told, or only that is asked
    if ( (status != D_DESC_OK) ||
         (_mode == D_INTERNAL_MIN_STACK_TOLD) )
    {
        return status;
    }

    // each command, tried in turn on the count it would leave
    for (i = 1;
         ( (status == D_DESC_OK) &&
           (i < _and->count) );
         ++i)
    {
        status    = d_internal_min_stack_act(_s,
                                             _and->items[i],
                                             D_INTERNAL_MIN_STACK_CHECK,
                                             _reply);
        _s->count = (status == D_DESC_OK) ? _s->then : _s->count;
    }

    _s->then  = _s->count;
    _s->count = saved;

    // one would be refused: none is done
    if (status != D_DESC_OK)
    {
        // past the first: too few by then
        if (i > 2u)
        {
            return d_internal_min_stack_not_so(
                _s,
                _and->items[i - 1u],
                D_INTERNAL_MIN_STACK_SAY_TOO_FEW_THEN,
                _reply);
        }

        n = strlen(_reply->why);
        (void)snprintf(_reply->why + n,
                       sizeof(_reply->why) - n,
                       " %s",
                       d_internal_min_stack_says(
                           _s,
                           D_INTERNAL_MIN_STACK_SAY_NONE_DONE));

        return status;
    }

    // told to: each command done
    for (i = 1;
         ( (status == D_DESC_OK)               &&
           (_mode == D_INTERNAL_MIN_STACK_DO)  &&
           (i < _and->count) );
         ++i)
    {
        status = d_internal_min_stack_act(_s,
                                          _and->items[i],
                                          D_INTERNAL_MIN_STACK_DO,
                                          _reply);
    }

    return status;
}


//==============================================================================
// 6.  QUESTIONS
//==============================================================================

/**
 * @brief The answer yes or no, then the fact as it is: its one sentence
 *        (d_desc_logic_answer), or what the stack says of it.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _fact   the fact asked.
 * @param[in]     _said   the statement that says how it is, or `NULL` for the
 *                        fact's one sentence.
 * @param[in]     _holds  1 when it is so, else 0.
 * @param[in,out] _reply  the reply.
 */
static void
d_internal_min_stack_yes(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _fact,
    const struct dj_desc_term* _said,
    int                        _holds,
    struct dj_desc_reply*      _reply
)
{
    d_internal_min_stack_say(
        _reply,
        (_said == NULL)
            ? d_desc_logic_answer(_s->session,
                                  _s->receiver.logic,
                                  _fact,
                                  _holds)
            : d_internal_min_stack_make(_s->session,
                                        "statement",
                                        d_desc_term_item(_said,
                                                         1),
                                        d_internal_min_stack_read(
                                            _s->session,
                                            _holds ? "(yes)" : "(no)"),
                                        NULL));

    return;
}

/**
 * @brief (holds S X): what the stack holds, where X is asked; whether it holds
 *        any number; or whether it holds a number, a sum's value, or one that
 *        stands so to another.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _fact   the fact, or that it is not so.
 * @param[in]     _what   X, settled.
 * @param[in]     _not    1 where it is asked whether it is not so.
 * @param[out]    _holds  as d_internal_min_stack_asked says.
 * @param[in,out] _reply  the answer.
 * @return D_DESC_OK, or D_DESC_REFUSED for what the stack cannot say.
 */
static int
d_internal_min_stack_asks_holds(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _fact,
    const struct dj_desc_term* _what,
    int                        _not,
    int*                       _holds,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*              session = _s->session;
    const struct dj_linked_node* node    = NULL;
    const struct dj_desc_number  none    = { 0, 0, 0u, 0u };
    int                          stands  = 0;

    // what does it hold?
    if (d_desc_term_is(session,
                       _what,
                       "what"))
    {
        *_holds = D_INTERNAL_MIN_STACK_NEITHER;
        d_internal_min_stack_say(_reply,
                                 d_min_stack_desc_describe(_s));

        return D_DESC_OK;
    }

    // its own top: none where it is empty
    if (d_internal_min_stack_is_top(_s,
                                    _what))
    {
        *_holds = D_INTERNAL_MIN_STACK_NEITHER;
        d_internal_min_stack_say(_reply,
                                 d_internal_min_stack_how_many(_s));

        return D_DESC_OK;
    }

    // no number: every number
    if (d_desc_logic_stands(session,
                            _what,
                            &none,
                            NULL) == -D_DESC_CALC_NOT_A_SUM)
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _what,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_CAN_SAY);
    }

    // each number it holds, for one that is; a sum with no exact value is on no
    // stack
    for (node = (_s->count != 0u) ? _s->stack->top : NULL;
         ( (stands != 1) &&
           (node != NULL) );
         node = node->next)
    {
        stands = d_desc_logic_stands(session,
                                     _what,
                                     (const struct dj_desc_number*)node->value,
                                     NULL);
    }

    *_holds = ((stands == 1) != _not) ? 1 : 0;
    d_internal_min_stack_yes(_s,
                             _fact,
                             NULL,
                             *_holds,
                             _reply);

    return D_DESC_OK;
}

/**
 * @brief (size S N): how many it holds, where N is asked; or whether it holds
 *        as many, or more or fewer than so many, "Yes, the stack holds three
 *        numbers." (DS114 A).
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _what   N, settled.
 * @param[in]     _not    1 where it is asked whether it is not so.
 * @param[out]    _holds  as d_internal_min_stack_asked says.
 * @param[in,out] _reply  the answer.
 * @return D_DESC_OK, or D_DESC_REFUSED for a count with no exact value.
 */
static int
d_internal_min_stack_asks_size(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _what,
    int                        _not,
    int*                       _holds,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc_number      count  = { 0, 0, 0u, 0u };
    const struct dj_desc_term* said   = d_internal_min_stack_how_many(_s);
    int                        stands = 0;

    // how many does it hold?
    if (d_desc_term_is(_s->session,
                       _what,
                       "what"))
    {
        *_holds = D_INTERNAL_MIN_STACK_NEITHER;
        d_internal_min_stack_say(_reply,
                                 said);

        return D_DESC_OK;
    }

    count.digits = (int64_t)_s->count;
    stands       = d_desc_logic_stands(_s->session,
                                       _what,
                                       &count,
                                       NULL);

    // no number, or a sum with no exact value
    if (stands < 0)
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _what,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_CAN_SAY);
    }

    *_holds = (stands != _not) ? 1 : 0;
    d_internal_min_stack_yes(_s,
                             NULL,
                             said,
                             *_holds,
                             _reply);

    return D_DESC_OK;
}

/**
 * @brief (top S X): what is on top, where X is asked; or whether the top is a
 *        number, or stands so to one: "Yes, 13 is on top.", "No, the top is not
 *        between 1 and 9." (DS64 A). An empty stack has no top, and says so.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _fact   the fact, or that it is not so.
 * @param[in]     _what   X, settled.
 * @param[in]     _not    1 where it is asked whether it is not so.
 * @param[out]    _holds  as d_internal_min_stack_asked says.
 * @param[in,out] _reply  the answer, or why it is refused.
 * @return D_DESC_OK, or D_DESC_REFUSED for what is no number, or stands to a
 *         sum with no exact value.
 */
static int
d_internal_min_stack_asks_top(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _fact,
    const struct dj_desc_term* _what,
    int                        _not,
    int*                       _holds,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*             session = _s->session;
    const struct dj_desc_number none    = { 0, 0, 0u, 0u };
    const struct dj_desc_term*  about   = NULL;
    const struct dj_desc_term*  said    = d_internal_min_stack_make(
        session,
        "statement",
        d_internal_min_stack_top(_s),
        NULL,
        NULL);
    int                         stands  = 0;

    // what is on top?
    if (d_desc_term_is(session,
                       _what,
                       "what"))
    {
        *_holds = D_INTERNAL_MIN_STACK_NEITHER;
        d_internal_min_stack_say(_reply,
                                 said);

        return D_DESC_OK;
    }

    stands = d_desc_logic_stands(session,
                                 _what,
                                 (_s->count != 0u)
                                     ? (const struct dj_desc_number*)
                                       _s->stack->top->value
                                     : &none,
                                 &about);

    // no number; or how it stands to a sum with no exact value: why
    if ( (stands == -D_DESC_CALC_NOT_A_SUM) ||
         ( (stands < 0) &&
           (d_desc_term_is(session,
                           _what,
                           "rel")) ) )
    {
        return d_internal_min_stack_no(
            _s,
            _reply,
            about,
            (stands == -D_DESC_CALC_NOT_A_SUM) ? NULL : about,
            (stands == -D_DESC_CALC_NOT_A_SUM)
                ? D_INTERNAL_MIN_STACK_SAY_CAN_SAY
                : d_internal_min_stack_no_value(-stands));
    }

    // an empty stack has no top; asked whether anything is, no
    if (_s->count == 0u)
    {
        *_holds = d_desc_term_is(session,
                                 _what,
                                 "some") ? _not
                                         : D_INTERNAL_MIN_STACK_NEITHER;
    }
    else
    {
        *_holds = ((stands == 1) != _not) ? 1 : 0;
    }

    // what is on top, where any will do; else the fact as it is
    if (*_holds == D_INTERNAL_MIN_STACK_NEITHER)
    {
        d_internal_min_stack_say(_reply,
                                 said);
    }
    else
    {
        d_internal_min_stack_yes(_s,
                                 _fact,
                                 d_desc_term_is(session,
                                                _what,
                                                "some") ? said : NULL,
                                 *_holds,
                                 _reply);
    }

    return D_DESC_OK;
}

/**
 * @brief Whether each of several facts is so, or any of them (DS114 A): "is 5
 *        or 6 on top?", yes by the first that is, else each one's no; "are 3
 *        and 5 on the stack?", no by the first that is not, else yes of them
 *        all.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _facts  the facts, (and P ...) or (or P ...).
 * @param[in]     _all    what all of them being so is said as.
 * @param[out]    _holds  as d_internal_min_stack_asked says.
 * @param[in,out] _reply  the answer.
 * @return D_DESC_OK or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_asks_each(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _facts,
    const struct dj_desc_term* _all,
    int*                       _holds,
    struct dj_desc_reply*      _reply
)
{
    const int            any  = d_desc_term_is(_s->session,
                                               _facts,
                                               "or");
    struct dj_desc_reply all  = { 0 };
    struct dj_desc_reply each;  // filled before it is read
    int                  status = D_DESC_OK;

    // each fact, in turn
    for (size_t i = 1; i < _facts->count; ++i)
    {
        memset(&each,
               0,
               sizeof(each));
        status = d_internal_min_stack_asked(_s,
                                            _facts->items[i],
                                            _holds,
                                            &each);

        // refused, neither yes nor no, or the one that tells: its answer
        if ( (status != D_DESC_OK) ||
             (*_holds != ( any ? 0 : 1 )) )
        {
            *_reply = each;

            return status;
        }

        // its answer, kept, but one that says what the last did: "no, the stack
        // holds three numbers", asked of 5 or 6
        for (size_t k = 0; k < each.count; ++k)
        {
            if ( (all.count == 0u) ||
                 (!d_desc_term_equal(all.say[all.count - 1u],
                                     each.say[k])) )
            {
                d_internal_min_stack_say(&all,
                                         each.say[k]);
            }
        }
    }

    // none of them is: each one's no
    if (any)
    {
        *_reply = all;

        return D_DESC_OK;
    }

    // all of them are: yes, as one fact where they are one's
    d_internal_min_stack_yes(_s,
                             d_internal_min_stack_said(_s,
                                                       _all),
                             NULL,
                             1,
                             _reply);

    return D_DESC_OK;
}

/**
 * @brief Several facts not so, as each of them not so: neither of two is none
 *        of both, (not (or P Q)), (and (not P) (not Q)); and not both, either
 *        not.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _facts  the facts, (and P ...) or (or P ...).
 * @return them so joined, or NULL for too many.
 */
static const struct dj_desc_term*
d_internal_min_stack_none_of(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _facts
)
{
    const struct dj_desc_term* items[D_INTERNAL_MIN_STACK_ITEMS] = { NULL };
    const struct dj_desc_term* one[2] = { NULL };

    // too many
    if (_facts->count > D_INTERNAL_MIN_STACK_ITEMS)
    {
        return NULL;
    }

    items[0] = d_desc_term_symbol(_s->session,
                                  d_desc_term_is(_s->session,
                                                 _facts,
                                                 "or") ? "and" : "or");
    one[0]   = d_desc_term_symbol(_s->session,
                                  "not");

    // each, not so
    for (size_t i = 1; i < _facts->count; ++i)
    {
        one[1]   = _facts->items[i];
        items[i] = d_desc_term_list(_s->session,
                                    one,
                                    2u);
    }

    return d_desc_term_list(_s->session,
                            items,
                            _facts->count);
}

/*
d_internal_min_stack_asked
  Several facts, each in turn (d_internal_min_stack_asks_each); else one, or
that one is not so, by its name; one of another stack, or of no fact of the
stack's, refused as can-say.
*/
static int
d_internal_min_stack_asked(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _fact,
    int*                       _holds,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*            session = _s->session;
    const int                  no      = d_desc_term_is(session,
                                                        _fact,
                                                        "not");
    const struct dj_desc_term* fact    = no ? d_desc_term_item(_fact,
                                                               1)
                                            : _fact;
    const struct dj_desc_term* what    = d_internal_min_stack_settled(
        _s,
        d_desc_term_item(fact,
                         2));
    const struct dj_desc_term* said    = NULL;

    *_holds = D_INTERNAL_MIN_STACK_NEITHER;

    // several, or none of them
    if ( (d_desc_term_is(session,
                         fact,
                         "and")) ||
         (d_desc_term_is(session,
                         fact,
                         "or")) )
    {
        const struct dj_desc_term* const each =
            no ? d_internal_min_stack_none_of(_s,
                                              fact)
               : fact;

        return (each != NULL) ? d_internal_min_stack_asks_each(_s,
                                                               each,
                                                               _fact,
                                                               _holds,
                                                               _reply)
                              : D_DESC_NO_MEMORY;
    }

    // one of the stack's
    if (d_internal_min_stack_own(_s,
                                 fact))
    {
        said = d_internal_min_stack_said(_s,
                                         _fact);

        // whether it holds, or what
        if (d_desc_term_is(session,
                           fact,
                           "holds"))
        {
            return d_internal_min_stack_asks_holds(_s,
                                                   said,
                                                   what,
                                                   no,
                                                   _holds,
                                                   _reply);
        }

        // how many
        if (d_desc_term_is(session,
                           fact,
                           "size"))
        {
            return d_internal_min_stack_asks_size(_s,
                                                  what,
                                                  no,
                                                  _holds,
                                                  _reply);
        }

        // what is on top
        if (d_desc_term_is(session,
                           fact,
                           "top"))
        {
            return d_internal_min_stack_asks_top(_s,
                                                 said,
                                                 what,
                                                 no,
                                                 _holds,
                                                 _reply);
        }
    }

    return d_internal_min_stack_no(_s,
                                   _reply,
                                   _fact,
                                   NULL,
                                   D_INTERNAL_MIN_STACK_SAY_CAN_SAY);
}

/**
 * @brief A command said with a condition (DS114 A): "if the stack is empty,
 *        push 1", (if P A); "unless the stack is empty, pop", (unless P A); and
 *        "when ...", (when P A), taken as "if", now, as the stack keeps no
 *        rules. A is done where P is so, or for unless where it is not; else
 *        P's answer is said, and "I did nothing.", as for an answer that is
 *        neither yes nor no ("The stack is empty.").
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _what   the condition and its command.
 * @param[in]     _mode   D_INTERNAL_MIN_STACK_DO to do it, else to check it.
 * @param[out]    _reply  what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_condition(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _what,
    int                        _mode,
    struct dj_desc_reply*      _reply
);

/**
 * @brief A command done: one, several one after the other, or one with a
 *        condition.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _act    the command.
 * @param[in]     _mode   D_INTERNAL_MIN_STACK_*: done, checked, or checked as
 *                        told.
 * @param[out]    _reply  what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_told(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _act,
    int                        _mode,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc* session = _s->session;

    // several
    if (d_desc_term_is(session,
                       _act,
                       "and"))
    {
        return d_internal_min_stack_sequence(_s,
                                             _act,
                                             _mode,
                                             _reply);
    }

    // one with a condition
    if ( (d_desc_term_is(session,
                         _act,
                         "if"))      ||
         (d_desc_term_is(session,
                         _act,
                         "unless"))  ||
         (d_desc_term_is(session,
                         _act,
                         "when")) )
    {
        return d_internal_min_stack_condition(_s,
                                              _act,
                                              _mode,
                                              _reply);
    }

    return d_internal_min_stack_act(_s,
                                    _act,
                                    _mode,
                                    _reply);
}

/*
d_internal_min_stack_condition
  What it says to do, told as the stack does it; whether its condition is so;
then done, or not.
*/
static int
d_internal_min_stack_condition(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _what,
    int                        _mode,
    struct dj_desc_reply*      _reply
)
{
    const struct dj_desc_term* then   = d_desc_term_item(_what,
                                                         2);
    const int                  unless = d_desc_term_is(_s->session,
                                                       _what,
                                                       "unless");
    struct dj_desc_reply       asked  = { 0 };
    int                        holds  = D_INTERNAL_MIN_STACK_NEITHER;
    int                        status = d_internal_min_stack_told(
                                            _s,
                                            then,
                                            D_INTERNAL_MIN_STACK_TOLD,
                                            _reply);

    // its command refused, or only told
    if ( (status != D_DESC_OK) ||
         (_mode == D_INTERNAL_MIN_STACK_TOLD) )
    {
        return status;
    }

    status = d_internal_min_stack_asked(_s,
                                        d_desc_term_item(_what,
                                                         1),
                                        &holds,
                                        &asked);

    // whether it is so the stack cannot say: why
    if (status != D_DESC_OK)
    {
        *_reply = asked;

        return status;
    }

    // it is so, or for unless it is not: done
    if ( (holds != D_INTERNAL_MIN_STACK_NEITHER) &&
         (holds != unless) )
    {
        return d_internal_min_stack_told(_s,
                                         then,
                                         _mode,
                                         _reply);
    }

    // not done: its answer, and "I did nothing."
    _s->then = _s->count;

    // said, where it is not only checked
    if (_mode == D_INTERNAL_MIN_STACK_DO)
    {
        *_reply = asked;
        d_internal_min_stack_say(_reply,
                                 d_internal_min_stack_read(
                                     _s->session,
                                     "(statement (clause do (subj (pronoun I)) "
                                     "(obj (pronoun nothing)) (tense "
                                     "past)))"));
    }

    return D_DESC_OK;
}


//==============================================================================
// 7.  THE RECEIVER
//==============================================================================

/*
d_internal_min_stack_called
  Its name's word as a symbol, so that it is written as its own and not as the
live word for a stack, which is the last named.
*/
static const struct dj_desc_term*
d_internal_min_stack_called(
    void*           _context,
    struct dj_desc* _session
)
{
    const struct dj_min_stack_desc* s =
        (const struct dj_min_stack_desc*)_context;
    const struct dj_desc_term*      said[2] = { 0 };

    // no name: called as the session calls it
    if ( (s == NULL) ||
         (s->name[0] == '\0') )
    {
        return NULL;
    }

    said[0] = d_desc_term_symbol(_session,
                                 "name");
    said[1] = d_desc_term_symbol(_session,
                                 s->name);

    return ( (said[0] != NULL) &&
             (said[1] != NULL) ) ? d_desc_term_list(_session,
                                                    said,
                                                    2u)
                                 : NULL;
}

/**
 * @brief What the stack hears, as its receiver takes it
 *        (d_internal_min_stack_accept): a command, done or checked; a question,
 *        answered; or a statement, which tells it nothing to do.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _form   the logic form.
 * @param[in]     _dry    as the receiver's.
 * @param[out]    _reply  what is said back, or why it is refused.
 * @return as the receiver's.
 */
static int
d_internal_min_stack_heard(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _form,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc_reply answer = { 0 };
    int                  holds  = 0;
    int                  status = D_DESC_OK;

    // a command
    if (d_desc_term_is(_s->session,
                       _form,
                       "command"))
    {
        return d_internal_min_stack_told(_s,
                                         d_desc_term_item(_form,
                                                          1),
                                         _dry ? D_INTERNAL_MIN_STACK_CHECK
                                              : D_INTERNAL_MIN_STACK_DO,
                                         _reply);
    }

    // a statement, or a rule
    if (!d_desc_term_is(_s->session,
                        _form,
                        "question"))
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _form,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_TELL_ME);
    }

    // a question: its answer, where it is not only checked
    status = d_internal_min_stack_asked(_s,
                                        d_desc_term_item(_form,
                                                         1),
                                        &holds,
                                        &answer);

    // refused, or to be said
    if ( (status != D_DESC_OK) ||
         (!_dry) )
    {
        *_reply = answer;
    }

    return status;
}

/*
d_internal_min_stack_accept
  As the stack hears it (d_internal_min_stack_heard); a command done, not
checked, that changed what the stack holds keeps what it held before, which
undo puts back (DS118 A): an undo too, so that undo again does again what it
undid.
*/
static int
d_internal_min_stack_accept(
    void*                      _context,
    struct dj_desc*            _session,
    const struct dj_desc_term* _form,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_min_stack_desc* s     = (struct dj_min_stack_desc*)_context;
    struct dj_desc_number*    was   = NULL;
    struct dj_desc_number*    now   = NULL;
    size_t                    had   = 0u;
    size_t                    has   = 0u;
    int                       heard = D_DESC_OK;

    // another session's reading is not the stack's
    if ( (s == NULL) ||
         (_session != s->session) )
    {
        return D_DESC_NOT_MINE;
    }

    // a check, or what is no command: as it is heard
    if ( (_dry != 0) ||
         (!d_desc_term_is(_session,
                          _form,
                          "command")) )
    {
        return d_internal_min_stack_heard(s,
                                          _form,
                                          _dry,
                                          _reply);
    }

    // what it holds, kept first
    if (d_internal_min_stack_values(s,
                                    &was,
                                    &had) != 0)
    {
        return D_DESC_NO_MEMORY;
    }

    heard = d_internal_min_stack_heard(s,
                                       _form,
                                       _dry,
                                       _reply);

    // done, and what it holds changed: what it held is what undo puts back
    if ( (heard == D_DESC_OK)                      &&
         (d_internal_min_stack_values(s,
                                      &now,
                                      &has) == 0)  &&
         (!d_internal_min_stack_same(was,
                                     had,
                                     now,
                                     has)) )
    {
        free(s->before);
        s->before   = was;
        s->befores  = had;
        s->undoable = 1;
        was         = NULL;
    }

    free(now);
    free(was);

    return heard;
}
