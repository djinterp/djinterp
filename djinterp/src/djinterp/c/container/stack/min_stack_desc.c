/*******************************************************************************
* djinterp [container]                                          min_stack_desc.c
*
*   min_stack in words: the receiver. It reads desc's intermediate form, not
* English: a command is (command (clause push (obj ...))), a question (question
* (clause be (subj ...) ...)), and whatever words said them. Each reply is built
* as a term and written by desc, and its refusals' help is data
* (min_stack_desc_data.c, made from res/desc/<tag>/container.stack.*), so
* this file holds no sentence of any language. Its name is a live word: the
* stack's lexicon reads it from here, through a source, as it stands. What it
* takes is made its plain form first (DS97 A): "the number 5" is 5, "the top
* element" the top, "tell me how big it is" the question, "give me its size"
* what its size is.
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
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy, memset, strcmp, strlen, strncmp, strstr
// djinterp
#include "../../../../../inc/djinterp/c/container/node/linked_node.h"  // dj_linked_node
#include "../../../../../inc/djinterp/c/desc/desc_pack.h"  // its pack
#include "./min_stack_desc_data.h"  // its pack in each language, its sentences
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, int64_t,
                                                          // uint64_t


//==============================================================================
// 1.  THE STACK AND ITS WORDS
//==============================================================================

// D_INTERNAL_MIN_STACK_PLAIN_ITEMS
//   constant: the most items a list may have that the stack makes plain
// (DS97 A); a longer one is taken as it is.
#define D_INTERNAL_MIN_STACK_PLAIN_ITEMS 32u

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
 * @brief The stack's receiver: a meaning taken as a command, a sequence of
 *        commands, the stack's naming, or a question, and answered, done or
 *        refused.
 *
 * @note A word no lexicon had is refused by name first, so that a near one can
 *       be suggested. A meaning neither command nor question is refused as one
 *       the stack cannot tell.
 *
 * @param[in,out] _context  the stack in words.
 * @param[in,out] _session  the session; it must be the stack's.
 * @param[in]     _meaning  the meaning read.
 * @param[in]     _dry      0 to do it; 1 to check it against the stack as it
 *                          is; 2 to check only that it is said as the stack
 *                          does it.
 * @param[out]    _reply    what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, D_DESC_NOT_MINE for another receiver's
 *         meaning or another session, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_accept(
    void*                      _context,
    struct dj_desc*            _session,
    const struct dj_desc_term* _meaning,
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
         ( (_tag[primary] != '\0') &&
           (_tag[primary] != '-') );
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
         ( (status == D_DESC_OK) &&
           (i < D_DESC_ADDRESSES * D_INTERNAL_MIN_STACK_SAYS) );
         ++i)
    {
        struct dj_desc_style style;  // filled before it is read

        d_desc_style_init(&style);
        style.address = (uint8_t)(i / D_INTERNAL_MIN_STACK_SAYS);
        const char* said =
            d_desc_pack_say_as(_s->pack,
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

    if (_c != NULL)
    {
        items[n++] = _c;
    }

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
 * @brief (np NOUN ...), for one of the nouns given.
 *
 * @param[in] _session  the session.
 * @param[in] _term     the term.
 * @param[in] _noun     one noun.
 * @param[in] _or       another, or `NULL`.
 * @return 1 when it is such a noun phrase, else 0.
 */
static int
d_internal_min_stack_np(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    const char*                _noun,
    const char*                _or
)
{
    return ( (d_desc_term_is(_session,
                             _term,
                             "np")) &&
             ( (d_internal_min_stack_symbol(_session,
                                            d_desc_term_item(_term,
                                                             1),
                                            _noun)) ||
               ( (_or != NULL) &&
                 (d_internal_min_stack_symbol(_session,
                                              d_desc_term_item(_term,
                                                               1),
                                              _or)) ) ) ) ? 1 : 0;
}

/**
 * @brief A role's value: (obj X) -> X.
 *
 * @param[in] _session  the session.
 * @param[in] _clause   the clause.
 * @param[in] _role     the role's name.
 * @return the value, or `NULL` when the clause has no such role.
 */
static const struct dj_desc_term*
d_internal_min_stack_role(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _clause,
    const char*                _role
)
{
    return d_desc_term_item(d_desc_term_part(_session,
                                             _clause,
                                             _role),
                            1);
}

/**
 * @brief A part's name: (obj X) is "obj", a symbol its own text; "" for any
 *        other.
 *
 * @param[in] _session  the session.
 * @param[in] _part     the part, or `NULL`.
 * @return the name.
 */
static const char*
d_internal_min_stack_part_name(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _part
)
{
    const struct dj_desc_term* head = _part;

    // a part's name is its head's
    if ( (_part != NULL) &&
         (_part->kind == D_DESC_TERM_LIST) )
    {
        head = d_desc_term_item(_part,
                                0);
    }

    return ( (head != NULL) &&
             (head->kind == D_DESC_TERM_SYMBOL) )
               ? d_desc_symbol_text(_session,
                                    head->symbol)
               : "";
}

/**
 * @brief Whether _name is one of _names.
 *
 * @param[in] _name   the name.
 * @param[in] _names  the names, `NULL` after the last.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_one_of(
    const char*        _name,
    const char* const* _names
)
{
    // the names, for the one asked
    for (size_t i = 0; _names[i] != NULL; ++i)
    {
        if (strcmp(_name,
                   _names[i]) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief M2: the first part of _term, from its item _from, whose name _names
 *        does not hold, or whose word, for (adv WORD), (det WORD) and (freq
 *        WORD), _words does not hold.
 *
 * @param[in] _session  the session.
 * @param[in] _term     the term; a list, or nothing is found.
 * @param[in] _from     the item to begin at.
 * @param[in] _names    the parts' names taken, `NULL` after the last.
 * @param[in] _words    the words such a part may say, or `NULL` when no such
 *                      part is taken.
 * @return the part, or `NULL` when there is none.
 */
static const struct dj_desc_term*
d_internal_min_stack_other(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    size_t                     _from,
    const char* const*         _names,
    const char* const*         _words
)
{
    // each part after _from, for one not among the names
    for (size_t i = _from;
         ( (_term != NULL)                    &&
           (_term->kind == D_DESC_TERM_LIST)  &&
           (i < _term->count) );
         ++i)
    {
        const struct dj_desc_term* part = _term->items[i];
        const char* name = d_internal_min_stack_part_name(_session,
                                                          part);

        // a part the command does not take
        if (!d_internal_min_stack_one_of(name,
                                         _names))
        {
            return part;
        }

        // an adverb, a determiner or a frequency the command does not take
        if ( ( (strcmp(name,
                       "adv") == 0)  ||
               (strcmp(name,
                       "det") == 0)  ||
               (strcmp(name,
                       "freq") == 0) ) &&
             ( (_words == NULL) ||
               (!d_internal_min_stack_one_of(
                     d_internal_min_stack_part_name(_session,
                                                    d_desc_term_item(part,
                                                                     1)),
                     _words)) ) )
        {
            return part;
        }
    }

    return NULL;
}

/**
 * @brief The first word a term holds that no lexicon had, depth first.
 *
 * @param[in] _term  the term, or `NULL`.
 * @return the symbol marked new, or `NULL` for none.
 */
static const struct dj_desc_term*
d_internal_min_stack_new_word(
    const struct dj_desc_term* _term
)
{
    const struct dj_desc_term*   found = NULL;

    // a word no lexicon had
    if ( (_term != NULL)                      &&
         (_term->kind == D_DESC_TERM_SYMBOL)  &&
         (_term->flags & D_DESC_TERM_FLAG_NEW) )
    {
        return _term;
    }

    // or one inside it, the first found
    for (size_t i = 0;
         ( (_term != NULL)                    &&
           (_term->kind == D_DESC_TERM_LIST)  &&
           (i < _term->count) );
         ++i)
    {
        found = d_internal_min_stack_new_word(_term->items[i]);

        if (found != NULL)
        {
            return found;
        }
    }

    return NULL;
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

    return d_internal_min_stack_list(
        _s->session,
        d_desc_term_symbol(_s->session,
                           "clause"),
        d_desc_term_symbol(_s->session,
                           "be"),
        d_internal_min_stack_make(_s->session,
                                  "subj",
                                  d_internal_min_stack_value(_s,
                                                             _s->stack->top),
                                  NULL,
                                  NULL),
        d_internal_min_stack_read(_s->session,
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
         ( (node != NULL) &&
           (n < 65u) );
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

    return d_internal_min_stack_make(
               session,
               "statement",
               d_internal_min_stack_make(session,
                                         "and",
                                         holds,
                                         d_internal_min_stack_top(_stack),
                                         NULL),
               NULL,
               NULL);
}


//==============================================================================
// 4.  COMMANDS
//==============================================================================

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
    struct dj_desc_analysis ways[2];  // filled before it is read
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
 * @brief The stack named: the stack, this stack, that stack, it, this or
 *        that, or the name it has ((name stack): its live word's sense, said
 *        as its own name, not another stack's; DS92 A); or among those
 *        named, these stacks, those stacks, they, these or those (DS95 A). A
 *        stack said with more than a determiner (the big stack, my stack) is
 *        not it (M9).
 *
 * @param[in] _s     the stack in words.
 * @param[in] _term  the term, or `NULL`.
 * @return 1 when it names the stack, or names it among others, else 0.
 */
static int
d_internal_min_stack_is_it(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _term
)
{
    static const char* const     parts[]    = { "det", "plural", NULL };
    static const char* const     dets[]     = { "the", "this", "that",
                                                "these", "those", NULL };
    static const char* const     pronouns[] = { "it", "this", "that",
                                                "they", "these", "those",
                                                NULL };
    const struct dj_desc*        session = _s->session;
    const struct dj_desc_term*   named   = d_desc_term_item(_term,
                                                            1);

    return ( ( (d_internal_min_stack_np(session,
                                        _term,
                                        "stack",
                                        NULL)) &&
               (d_internal_min_stack_other(session,
                                           _term,
                                           2,
                                           parts,
                                           dets) == NULL) )  ||
             ( (d_desc_term_is(session,
                               _term,
                               "pronoun"))          &&
               (named != NULL)                      &&
               (named->kind == D_DESC_TERM_SYMBOL)  &&
               (d_internal_min_stack_one_of(d_desc_symbol_text(session,
                                                               named->symbol),
                                            pronouns)) )     ||
             ( (d_desc_term_is(session,
                               _term,
                               "name"))                  &&
               (d_internal_min_stack_symbol(session,
                                            named,
                                            "stack"))    &&
               (!(named->flags & D_DESC_TERM_FLAG_NEW))  &&
               (d_internal_min_stack_own_name(_s,
                                              named)) ) ) ? 1 : 0;
}

/**
 * @brief Whether a noun phrase is the stack's, by its possessive: its (poss
 *        it), or the stack's, todo's (poss THE-STACK) (DS91 A).
 *
 * @param[in] _s        the stack in words.
 * @param[in] _term     the noun phrase, or `NULL`.
 * @return 1 when its determiner is the stack's possessive, else 0.
 */
static int
d_internal_min_stack_owned(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _term
)
{
    const struct dj_desc* session = _s->session;
    const struct dj_desc_term* det = d_desc_term_item(d_desc_term_part(session,
                                                                       _term,
                                                                       "det"),
                                                      1);
    const struct dj_desc_term* owner = d_desc_term_item(det,
                                                        1);

    return ( (d_desc_term_is(session,
                             det,
                             "poss")) &&
             ( (d_internal_min_stack_symbol(session,
                                            owner,
                                            "it")) ||
               (d_internal_min_stack_is_it(_s,
                                           owner)) ) ) ? 1 : 0;
}

/**
 * @brief The stack's top: top, the top, the top of the stack.
 *
 * @param[in] _s        the stack in words.
 * @param[in] _term     the term.
 * @return 1 when it names the top, else 0.
 */
static int
d_internal_min_stack_is_top(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _term
)
{
    const struct dj_desc* session = _s->session;
    static const char* const     parts[] = { "det", "of", NULL };
    static const char* const     dets[]  = { "the", "poss", NULL };
    const struct dj_desc_term*   of = NULL;
    const int                    owned = d_internal_min_stack_owned(_s,
                                                                    _term);

    of = d_desc_term_part(session,
                          _term,
                          "of");

    // the top, the top of the stack, or the stack's top, its top (DS91 A);
    // another's top is not the stack's
    return ( (d_internal_min_stack_np(session,
                                      _term,
                                      "top",
                                      NULL))             &&
             (d_internal_min_stack_other(session,
                                         _term,
                                         2,
                                         parts,
                                         dets) == NULL)  &&
             ( (owned) ||
               (!d_desc_term_is(session,
                                d_desc_term_item(d_desc_term_part(session,
                                                                  _term,
                                                                  "det"),
                                                 1),
                                "poss")) )               &&
             ( (of == NULL) ||
               ( (!owned) &&
                 (d_internal_min_stack_is_it(_s,
                                             d_desc_term_item(of,
                                                              1))) ) ) )
               ? 1 : 0;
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
 * @brief M2 for a command: its first part that _parts does not name, or an
 *        adverb but those passed by, refused naming the part's word.
 *
 * @param[in]  _s       the stack in words.
 * @param[in]  _clause  the command's clause.
 * @param[in]  _parts   the parts it may have, `NULL` after the last.
 * @param[in]  _passed  the adverbs passed by, `NULL` after the last.
 * @param[out] _reply   the refusal, where there is one.
 * @return D_DESC_REFUSED when a part is refused, else 0.
 */
static int
d_internal_min_stack_as_said_with(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    const char* const*         _parts,
    const char* const*         _passed,
    struct dj_desc_reply*      _reply
)
{
    static const char* const     words[] = { "adv", "freq", NULL };
    const struct dj_desc_term*   other = NULL;
    const char*                  word = NULL;
    unsigned                     category = D_DESC_CATEGORY_ADV;
    char                         why[160];  // filled before it is read

    other = d_internal_min_stack_other(_s->session,
                                       _clause,
                                       2,
                                       _parts,
                                       _passed);

    // nothing more than the command takes
    if (other == NULL)
    {
        return 0;
    }

    // (adv twice), (freq always): its word; (with X): with
    word = d_internal_min_stack_part_name(_s->session,
                                          d_desc_term_item(other,
                                                           1));

    // the part's word, or its name where its word is no adverb's
    if ( (word[0] == '\0') ||
         (!d_internal_min_stack_one_of(
               d_internal_min_stack_part_name(_s->session,
                                              other),
               words)) )
    {
        word     = d_internal_min_stack_part_name(_s->session,
                                                  other);
        category = D_DESC_CATEGORY_PREP;
    }

    d_internal_min_stack_fill(
        d_internal_min_stack_says(_s,
                                  D_INTERNAL_MIN_STACK_SAY_ONCE_NOW),
        d_desc_word_of(_s->session,
                       word,
                       category),
        why,
        sizeof(why));

    return d_internal_min_stack_refuse(_s->session,
                                       _reply,
                                       other,
                                       NULL,
                                       why);
}

/**
 * @brief d_internal_min_stack_as_said_with, "now", "also" and "too" the
 *        adverbs passed by: what is done is done now, and with the rest
 *        (DS114 A).
 *
 * @param[in]  _s       the stack in words.
 * @param[in]  _clause  the command's clause.
 * @param[in]  _parts   the parts it may have, `NULL` after the last.
 * @param[out] _reply   the refusal, where there is one.
 * @return D_DESC_REFUSED when a part is refused, else 0.
 */
static int
d_internal_min_stack_as_said(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    const char* const*         _parts,
    struct dj_desc_reply*      _reply
)
{
    static const char* const now[] = { "now", "also", "too", NULL };

    return d_internal_min_stack_as_said_with(_s,
                                             _clause,
                                             _parts,
                                             now,
                                             _reply);
}

/**
 * @brief Where a push goes: nowhere said, or onto, on, to or into the stack
 *        or its top ("on top", "on top of the stack": DS98 A); an adverb, and
 *        how many times (DS118 A), are passed by.
 *
 * @param[in] _s        the stack in words.
 * @param[in] _clause   the push's clause.
 * @param[in] _from     its item to begin at, past its object.
 * @return 1 when it goes onto the stack, else 0.
 */
static int
d_internal_min_stack_onto_it(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _clause,
    size_t                          _from
)
{
    const struct dj_desc* session = _s->session;
    // each part after _from: an adverb, or where the values go
    for (size_t i = _from; i < _clause->count; ++i)
    {
        const struct dj_desc_term* role = _clause->items[i];

        // an adverb, and how many times (DS118 A), are passed over
        if ( (d_desc_term_is(session,
                             role,
                             "adv")) ||
             (d_desc_term_is(session,
                             role,
                             "times")) )
        {
            continue;
        }

        const struct dj_desc_term* place = d_desc_term_item(role,
                                                            1);

        // a part that is not onto, on, to or into the stack or its top: not
        // onto it
        if ( (!( (d_desc_term_is(session,
                                 role,
                                 "onto"))  ||
                 (d_desc_term_is(session,
                                 role,
                                 "on"))    ||
                 (d_desc_term_is(session,
                                 role,
                                 "to"))    ||
                 (d_desc_term_is(session,
                                 role,
                                 "into")) )) ||
             (!( (d_internal_min_stack_is_it(_s,
                                             place)) ||
                 (d_internal_min_stack_is_top(_s,
                                              place)) )) )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief What the stack did, as d_internal_min_stack_did says it, and how
 *        many times, as it was told (DS118 A): "I pushed 5 three times".
 *
 * @param[in,out] _session  the session.
 * @param[in]     _verb     the verb's symbol text.
 * @param[in]     _what     its object.
 * @param[in]     _again    (times (num 3)), (adv twice), or `NULL`.
 * @return the clause.
 */
static const struct dj_desc_term*
d_internal_min_stack_did_as(
    struct dj_desc*            _session,
    const char*                _verb,
    const struct dj_desc_term* _what,
    const struct dj_desc_term* _again
)
{
    // (clause VERB (subj (pronoun I)) (obj WHAT) (tense past) AGAIN)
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
    items[5] = _again;

    return d_desc_term_list(_session,
                            items,
                            (_again != NULL) ? 6u : 5u);
}

/**
 * @brief (clause VERB (subj (pronoun I)) (obj WHAT) (tense past)): what the
 *        stack did.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _verb     the verb's name.
 * @param[in]     _what     the object.
 * @return the clause.
 */
static const struct dj_desc_term*
d_internal_min_stack_did(
    struct dj_desc*            _session,
    const char*                _verb,
    const struct dj_desc_term* _what
)
{
    return d_internal_min_stack_did_as(_session,
                                       _verb,
                                       _what,
                                       NULL);
}

/**
 * @brief Whether a number, or a sum's value (desc_calc.h), is a whole number of
 *        numbers to pop, at least one.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _term     the number or sum.
 * @param[out]    _out      how many.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_many(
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
             (*_out >= 1) );
}

/**
 * @brief Why a sum cannot be pushed, by what working its value out gave
 *        (desc_calc.h); anything else is not a number.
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
 * @brief Whether every number a push names is exactly a number: a number, or
 *        a sum's exact value.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _what   what is pushed: a number, or numbers joined.
 * @param[in]     _first  1 for numbers joined, (and 3 8 13); else 0.
 * @param[in]     _count  how many numbers.
 * @param[out]    _reply  why one is refused.
 * @return D_DESC_OK, or D_DESC_REFUSED for the first that is not.
 */
static int
d_internal_min_stack_exact(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _what,
    size_t                     _first,
    size_t                     _count,
    struct dj_desc_reply*      _reply
)
{
    const struct dj_desc_term*   number = NULL;
    struct dj_desc_number        value = { 0 };

    // each number, worked out exactly
    for (size_t i = 0; i < _count; ++i)
    {
        number = _first ? _what->items[i + 1u] : _what;
        const int status = d_desc_calc_value(_s->session,
                                             number,
                                             &value);

        // a sum with no exact value is refused
        if (status != D_DESC_CALC_EXACT)
        {
            return d_internal_min_stack_no(
                       _s,
                       _reply,
                       number,
                       (status == D_DESC_CALC_NOT_A_SUM) ? NULL : number,
                       d_internal_min_stack_no_value(status));
        }
    }

    return D_DESC_OK;
}

/**
 * @brief Pushes the numbers a push names onto the stack, each its own copy,
 *        in turn.
 *
 * @param[in,out] _s      the stack in words: the stack, and how many it
 *                        holds.
 * @param[in]     _what   what is pushed: a number, or numbers joined.
 * @param[in]     _first  1 for numbers joined, (and 3 8 13); else 0.
 * @param[in]     _count  how many numbers.
 * @return D_DESC_OK, or D_DESC_NO_MEMORY with those before it pushed.
 */
static int
d_internal_min_stack_push_each(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _what,
    size_t                     _first,
    size_t                     _count
)
{
    struct dj_desc_number*   copy = NULL;

    // each value, copied onto the stack
    for (size_t i = 0; i < _count; ++i)
    {
        copy = (struct dj_desc_number*)malloc(sizeof(*copy));

        // no memory: refused
        if (copy == NULL)
        {
            return D_DESC_NO_MEMORY;
        }

        (void)d_desc_calc_value(_s->session,
                                _first ? _what->items[i + 1u] : _what,
                                copy);
        copy->form = 0;

        // a copy the stack would not take is freed
        if (d_internal_min_stack_put(_s->stack,
                                     copy) != 0)
        {
            free(copy);

            return D_DESC_NO_MEMORY;
        }

        ++_s->count;
    }

    return D_DESC_OK;
}

/**
 * @brief How many times a command is told to be done (DS118 A): (times (num
 *        3)), or "once" and "twice", (adv once), (adv twice).
 *
 * @param[in]  _session  the session.
 * @param[in]  _clause   the command's clause.
 * @param[out] _times    how many, 1 where it says none.
 * @param[out] _part     the part that says it, or `NULL`.
 * @return 1 for a whole number of times, at least one; 0 for none said; -1
 *         for a part that says another.
 */
static int
d_internal_min_stack_times(
    struct dj_desc*             _session,
    const struct dj_desc_term*  _clause,
    size_t*                     _times,
    const struct dj_desc_term** _part
)
{
    const struct dj_desc_term* times = NULL;
    const struct dj_desc_term* count = NULL;

    // its (times (num N)) part
    for (size_t i = 2;
         ( (_clause != NULL) &&
           (i < _clause->count) );
         ++i)
    {
        if (d_desc_term_is(_session,
                           _clause->items[i],
                           "times"))
        {
            times = _clause->items[i];
            count = d_desc_term_item(d_desc_term_item(times,
                                                      1),
                                     1);
        }
    }

    *_times = 1u;
    *_part  = times;

    // (times (num N)): N, a whole number from 1 to 64
    if (times != NULL)
    {
        const int whole = ( (count != NULL)                      &&
                            (count->kind == D_DESC_TERM_NUMBER)  &&
                            (count->number.exponent == 0)        &&
                            (count->number.digits >= 1)          &&
                            (count->number.digits <= 64) );

        *_times = whole ? (size_t)count->number.digits : 1u;

        return whole ? 1 : -1;
    }

    // "once", "twice"
    for (size_t i = 2;
         ( (_clause != NULL) &&
           (i < _clause->count) );
         ++i)
    {
        const struct dj_desc_term* part = _clause->items[i];
        const int                  once =
            d_internal_min_stack_symbol(_session,
                                        d_desc_term_item(part,
                                                         1),
                                        "once");

        if ( (d_desc_term_is(_session,
                             part,
                             "adv")) &&
             ( (once) ||
               (d_internal_min_stack_symbol(_session,
                                            d_desc_term_item(part,
                                                             1),
                                            "twice")) ) )
        {
            *_times = once ? 1u : 2u;
            *_part  = part;

            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a push's object is numbers from one to another, (range 1
 *        5) (DS118 A), and which.
 *
 * @param[in]  _session  the session.
 * @param[in]  _what     the object.
 * @param[out] _from     the first.
 * @param[out] _to       the last.
 * @return 1 for a range of whole numbers; 0 for no range; -1 for a range of
 *         another kind.
 */
static int
d_internal_min_stack_range(
    struct dj_desc*            _session,
    const struct dj_desc_term* _what,
    int64_t*                   _from,
    int64_t*                   _to
)
{
    const struct dj_desc_term* from = d_desc_term_item(_what,
                                                       1);
    const struct dj_desc_term* to   = d_desc_term_item(_what,
                                                       2);

    // no range
    if (!d_desc_term_is(_session,
                        _what,
                        "range"))
    {
        return 0;
    }

    // its ends, each a whole number
    if ( (from == NULL)                      ||
         (to == NULL)                        ||
         (from->kind != D_DESC_TERM_NUMBER)  ||
         (to->kind != D_DESC_TERM_NUMBER)    ||
         (from->number.exponent != 0)        ||
         (to->number.exponent != 0) )
    {
        return -1;
    }

    *_from = from->number.digits;
    *_to   = to->number.digits;

    return 1;
}

// dj_internal_min_stack_push
//   struct: a push as it was told (DS118 A): its object, how many values one
// push of it has, whether they are a range and its ends, and how many times.
struct dj_internal_min_stack_push
{
    const struct dj_desc_term* what;   // its object
    const struct dj_desc_term* again;  // its times, or NULL
    size_t                     first;  // 1 for numbers joined
    size_t                     count;  // values in one push of it
    size_t                     times;  // how many times
    int                        range;  // 1 for (range FROM TO)
    int64_t                    from;   // its first
    int64_t                    to;     // its last
};

/**
 * @brief A push checked as it was told (DS118 A): what it says, its object, a
 *        range's ends, how many times, at most 64 values in all, each exact,
 *        and onto the stack.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the command's clause.
 * @param[out]    _p       the push.
 * @param[out]    _reply   why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_push_told(
    struct dj_min_stack_desc*          _s,
    const struct dj_desc_term*         _clause,
    struct dj_internal_min_stack_push* _p,
    struct dj_desc_reply*              _reply
)
{
    static const char* const     parts[] = { "obj", "onto", "on", "to", "into",
                                             "adv", "times", NULL };
    static const char* const     once[] = { "obj", "onto", "on", "to", "into",
                                            "adv", NULL };
    static const char* const     passed[] = { "now", "also", "too", "once",
                                              "twice", NULL };
    struct dj_desc*              session = _s->session;
    const int                    told = d_internal_min_stack_times(session,
                                                                   _clause,
                                                                   &_p->times,
                                                                   &_p->again);

    // a push that says more than it does is refused; times that are not a
    // whole number among them
    if (d_internal_min_stack_as_said_with(_s,
                                          _clause,
                                          (told < 0) ? once : parts,
                                          passed,
                                          _reply) != 0)
    {
        return D_DESC_REFUSED;
    }

    _p->what  = d_internal_min_stack_role(session,
                                          _clause,
                                          "obj");
    _p->range = (_p->what == NULL) ? 0
        : d_internal_min_stack_range(session,
                                     _p->what,
                                     &_p->from,
                                     &_p->to);

    // nothing to push, one of two (DS114 A), or a range of numbers not
    // whole: refused, saying why
    if ( (_p->what == NULL)      ||
         (d_desc_term_is(session,
                         _p->what,
                         "or"))  ||
         (_p->range < 0) )
    {
        return d_internal_min_stack_no(
                   _s,
                   _reply,
                   _clause,
                   NULL,
                   (_p->what == NULL) ? D_INTERNAL_MIN_STACK_SAY_PUSH_WHAT
                   : (_p->range < 0)  ? D_INTERNAL_MIN_STACK_SAY_RANGE_WHOLE
                                      : D_INTERNAL_MIN_STACK_SAY_OR_WHICH);
    }

    // a number, numbers joined, (and 3 8 13), or a range: how many
    _p->first = d_desc_term_is(session,
                               _p->what,
                               "and") ? 1u : 0u;
    _p->count = (_p->range > 0)
        ? (size_t)( (_p->to >= _p->from) ? (_p->to - _p->from)
                                          : (_p->from - _p->to) ) + 1u
        : (_p->first ? _p->what->count - 1u : 1u);

    // more than 64 in all
    if ( (_p->count > 64u) ||
         (_p->count * _p->times > 64u) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _clause,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_PUSH_AT_MOST);
    }

    // a sum is pushed as its value, which it must have exactly
    // (desc_calc.h); a range's ends are whole numbers
    const int status = (_p->range > 0) ? D_DESC_OK
        : d_internal_min_stack_exact(_s,
                                     _p->what,
                                     _p->first,
                                     _p->count,
                                     _reply);

    // a push to somewhere other than the stack is refused
    if ( (status == D_DESC_OK) &&
         (!d_internal_min_stack_onto_it(_s,
                                        _clause,
                                        3)) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _clause,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_ONTO_ONLY);
    }

    return status;
}

/**
 * @brief A push done as it was told (DS118 A): its values, each its own
 *        copy, as many times as it says; a range's from its first to its
 *        last.
 *
 * @param[in,out] _s  the stack in words.
 * @param[in]     _p  the push, checked.
 * @return D_DESC_OK, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_push_done(
    struct dj_min_stack_desc*                _s,
    const struct dj_internal_min_stack_push* _p
)
{
    int status = D_DESC_OK;

    // each time
    for (size_t t = 0;
         ( (status == D_DESC_OK) &&
           (t < _p->times) );
         ++t)
    {
        // its values, or its range's
        if (_p->range == 0)
        {
            status = d_internal_min_stack_push_each(_s,
                                                    _p->what,
                                                    _p->first,
                                                    _p->count);

            continue;
        }

        // each number of the range, a copy
        for (size_t k = 0;
             ( (status == D_DESC_OK) &&
               (k < _p->count) );
             ++k)
        {
            struct dj_desc_number* copy =
                (struct dj_desc_number*)calloc(1u,
                                               sizeof(*copy));

            // no memory, or a copy the stack would not take
            if (copy == NULL)
            {
                return D_DESC_NO_MEMORY;
            }

            copy->digits = (_p->to >= _p->from) ? _p->from + (int64_t)k
                                                : _p->from - (int64_t)k;

            if (d_internal_min_stack_put(_s->stack,
                                         copy) != 0)
            {
                free(copy);

                return D_DESC_NO_MEMORY;
            }

            ++_s->count;
        }
    }

    return status;
}

/**
 * @brief push: a number, a sum's exact value, numbers joined ((and 3 8 13)),
 *        or numbers from one to another ((range 1 5), DS118 A), onto the
 *        stack, each its own copy, as many times as it says ("three times",
 *        "twice"): d_internal_min_stack_push_told and _done; said as "I
 *        pushed 3, 8 and 13; 13 is on top.", "I pushed 1 to 5; 5 is on
 *        top.", "I pushed 5 three times; 5 is on top."
 *
 * @note Every number is checked before any is pushed
 *       (d_internal_min_stack_exact): one that is not exactly a number refuses
 *       them all; so do more than 64 in all.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the command's clause.
 * @param[in]     _dry     0 to do it, else to check it; a check sets how many
 *                         the stack would then hold.
 * @param[out]    _reply   what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_push(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*                   session = _s->session;
    struct dj_internal_min_stack_push p;  // filled before it is read
    int                               status = 0;

    memset(&p,
           0,
           sizeof(p));
    status = d_internal_min_stack_push_told(_s,
                                            _clause,
                                            &p,
                                            _reply);

    // refused: as it was
    if (status != D_DESC_OK)
    {
        return status;
    }

    // asked only: the count it would come to
    if (_dry)
    {
        _s->then = _s->count + p.count * p.times;

        return D_DESC_OK;
    }

    status = d_internal_min_stack_push_done(_s,
                                            &p);

    // no memory
    if (status != D_DESC_OK)
    {
        return status;
    }

    // "I pushed 3, 8 and 13; 13 is on top.", as many times as it was told
    d_internal_min_stack_say(_reply,
                             d_internal_min_stack_make(
                                 session,
                                 "statement",
                                 d_internal_min_stack_make(
                                     session,
                                     "and",
                                     d_internal_min_stack_did_as(
                                         session,
                                         "push",
                                         p.what,
                                         (p.times > 1u) ? p.again : NULL),
                                     d_internal_min_stack_top(_s),
                                     NULL),
                                 NULL,
                                 NULL));

    return D_DESC_OK;
}

/**
 * @brief "The stack holds two numbers.": what a pop of more than it holds is
 *        told.
 *
 * @param[in,out] _s  the stack in words.
 * @return the statement.
 */
static const struct dj_desc_term*
d_internal_min_stack_holds(
    struct dj_min_stack_desc* _s
)
{
    struct dj_desc* session = _s->session;

    return d_internal_min_stack_make(session,
                                     "statement",
                                     d_internal_min_stack_list(
                                         session,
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
                                                     _s,
                                                     _s->count),
                                                 NULL),
                                             NULL,
                                             NULL)),
                                     NULL,
                                     NULL);
}

// dj_internal_min_stack_counts
//   constant: what a thing popped may say besides its noun: how many.
static const char* const dj_internal_min_stack_counts[] =
{
    "num", "plural", "det", NULL
};

// dj_internal_min_stack_one
//   constant: the determiners a thing popped may take: a or an.
static const char* const dj_internal_min_stack_one[] = { "a", "an", NULL };

/**
 * @brief M2 for pop: its parts but the thing, now, and from or off the stack or
 *        its top.
 *
 * @param[in]  _s       the stack in words.
 * @param[in]  _clause  the pop's clause.
 * @param[out] _reply   the refusal, where there is one.
 * @return 1 when a part is refused, 0 when it says nothing else.
 */
static int
d_internal_min_stack_popped_as_said(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    struct dj_desc_reply*      _reply
)
{
    static const char* const     parts[] = { "obj", "from", "off", "adv",
                                             NULL };
    static const char* const     passed[] = { "now", "also", "too", "away",
                                              "out", NULL };
    const struct dj_desc_term*   from = NULL;
    size_t                       i = 0u;

    // a pop that says more than it does is refused; "away" and "out" are
    // the way a pop goes (DS112 A)
    if (d_internal_min_stack_as_said_with(_s,
                                          _clause,
                                          parts,
                                          passed,
                                          _reply) != 0)
    {
        return 1;
    }

    // each part after the verb, for where it pops from
    for (i = 2; i < _clause->count; ++i)
    {
        from = d_desc_term_item(_clause->items[i],
                                1);

        if ( ( (d_desc_term_is(_s->session,
                               _clause->items[i],
                               "from")) ||
               (d_desc_term_is(_s->session,
                               _clause->items[i],
                               "off")) )          &&
             (!d_internal_min_stack_is_it(_s,
                                          from))  &&
             (!d_internal_min_stack_is_top(_s,
                                           from)) )
        {
            (void)d_internal_min_stack_no(_s,
                                          _reply,
                                          from,
                                          NULL,
                                          D_INTERNAL_MIN_STACK_SAY_ONE_STACK);

            return 1;
        }
    }

    return 0;
}

/**
 * @brief Clears the stack, and says so: "I cleared the stack; it is empty."
 *        Clear, empty the stack, and remove everything from it (DS98 A).
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _dry    0 to clear it, else to check it.
 * @param[out]    _reply  what is said back.
 * @return D_DESC_OK.
 */
static int
d_internal_min_stack_clear(
    struct dj_min_stack_desc* _s,
    int                       _dry,
    struct dj_desc_reply*     _reply
)
{
    _s->then = 0u;

    // checked only
    if (_dry)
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
 * @brief Whether a term is "everything" or "all": (pronoun everything), as
 *        "remove everything from the stack" says (DS98 A).
 *
 * @param[in] _session  the session.
 * @param[in] _term     the term, or `NULL`.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_all(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term
)
{
    return ( (d_desc_term_is(_session,
                             _term,
                             "pronoun"))  &&
             (_term->count == 2u)         &&
             ( (d_internal_min_stack_symbol(_session,
                                            d_desc_term_item(_term,
                                                             1),
                                            "everything")) ||
               (d_internal_min_stack_symbol(_session,
                                            d_desc_term_item(_term,
                                                             1),
                                            "all")) ) ) ? 1 : 0;
}

/**
 * @brief How many a pop takes: one for the stack, its top or nothing named;
 *        else the numbers or items named, as many as their (num N) says, a
 *        whole number.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _what   what is popped, or `NULL`.
 * @param[out]    _many   how many.
 * @param[out]    _reply  why it is refused.
 * @return D_DESC_OK, or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_pop_many(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _what,
    int64_t*                   _many,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*              session = _s->session;

    *_many = 1;

    // a number popped is refused: pop takes how many
    if ( (_what != NULL) &&
         (_what->kind == D_DESC_TERM_NUMBER) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _what,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_FROM_TOP);
    }

    // pop it, pop the top (DS98 A), or pop alone: one value
    if ( (_what == NULL)                      ||
         (d_internal_min_stack_is_it(_s,
                                     _what))  ||
         (d_internal_min_stack_is_top(_s,
                                      _what)) )
    {
        return D_DESC_OK;
    }

    // only numbers or items are popped, with nothing more
    if ( (!d_internal_min_stack_np(session,
                                   _what,
                                   "number",
                                   "item")) ||
         (d_internal_min_stack_other(session,
                                     _what,
                                     2,
                                     dj_internal_min_stack_counts,
                                     dj_internal_min_stack_one) != NULL) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _what,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_POP_NUMBERS);
    }

    const struct dj_desc_term* num = d_desc_term_item(d_desc_term_part(session,
                                                                       _what,
                                                                       "num"),
                                                      1);

    // more than the stack holds is refused
    if ( (num != NULL) &&
         (!d_internal_min_stack_many(session,
                                     num,
                                     _many)) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       num,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_POP_WHOLE);
    }

    return D_DESC_OK;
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
    int64_t                   _many,
    struct dj_desc_reply*     _reply
)
{
    struct dj_desc*              session = _s->session;
    const struct dj_desc_term*   popped[65] = { 0 };
    const struct dj_desc_term*   gone = NULL;

    popped[0] = d_desc_term_symbol(session,
                                   "and");

    // each value popped, freed
    for (size_t i = 0; i < (size_t)_many; ++i)
    {
        struct dj_desc_number* value = (struct dj_desc_number*)
                                       d_internal_min_stack_take(_s->stack);
        popped[i + 1u] = d_desc_term_number(session,
                                            value);
        free(value);
        --_s->count;
    }

    gone = (_many == 1) ? popped[1]
                        : d_desc_term_list(session,
                                           popped,
                                           (size_t)_many + 1u);
    d_internal_min_stack_say(_reply,
                             d_internal_min_stack_make(
                                 session,
                                 "statement",
                                 d_internal_min_stack_make(
                                     session,
                                     "and",
                                     d_internal_min_stack_did(session,
                                                              "pop",
                                                              gone),
                                     d_internal_min_stack_top(_s),
                                     NULL),
                                 NULL,
                                 NULL));

    return;
}

/**
 * @brief pop: the top, or a number of them (pop 2 numbers), off the stack
 *        (d_internal_min_stack_pop_many); said as "I popped 13 and 8; 3 is on
 *        top." (d_internal_min_stack_pop_off).
 *
 * @note A number named as the thing popped is refused: a pop takes from the
 *       top. More than the stack holds is refused with what it holds; more
 *       than 64 at once is refused.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the command's clause.
 * @param[in]     _dry     0 to do it; 1 to check it, setting how many the
 *                         stack would then hold; 2 to check only how it is
 *                         said.
 * @param[out]    _reply   what is said back, or why it is refused.
 * @return D_DESC_OK or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_pop(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*              session = _s->session;
    int64_t                      many = 0;

    // a pop that says more than it does is refused
    if (d_internal_min_stack_popped_as_said(_s,
                                            _clause,
                                            _reply) != 0)
    {
        return D_DESC_REFUSED;
    }

    const struct dj_desc_term* what = d_internal_min_stack_role(session,
                                                                _clause,
                                                                "obj");

    // everything popped: cleared (DS98 A)
    if (d_internal_min_stack_all(session,
                                 what))
    {
        return d_internal_min_stack_clear(_s,
                                          _dry,
                                          _reply);
    }

    const int status = d_internal_min_stack_pop_many(_s,
                                                     what,
                                                     &many,
                                                     _reply);

    if (status != D_DESC_OK)
    {
        return status;
    }

    // _dry 2 asks only whether it is said as the stack does it
    if ( (_dry != 2) &&
         (_s->count == 0u) )
    {
        return d_internal_min_stack_no(
                   _s,
                   _reply,
                   _clause,
                   d_internal_min_stack_make(session,
                                             "statement",
                                             d_internal_min_stack_top(_s),
                                             NULL,
                                             NULL),
                   D_INTERNAL_MIN_STACK_SAY_NOTHING);
    }

    if ( (_dry != 2) &&
         ((size_t)many > _s->count) )
    {
        return d_internal_min_stack_refuse(session,
                                           _reply,
                                           what,
                                           d_internal_min_stack_holds(_s),
                                           NULL);
    }

    if (many > 64)
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       what,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_AT_MOST);
    }

    if (_dry)
    {
        _s->then = ((size_t)many <= _s->count) ? _s->count - (size_t)many
                                                : 0u;

        return D_DESC_OK;
    }

    d_internal_min_stack_pop_off(_s,
                                 many,
                                 _reply);

    return D_DESC_OK;
}

/**
 * @brief A word no lexicon had, refused as unknown: what the receiver says of
 *        one, the word as it was written.
 *
 * @param[in,out] _session  the session: its message for an unknown word.
 * @param[out]    _reply    the refusal.
 * @param[in]     _unknown  the word.
 * @return D_DESC_REFUSED.
 */
static int
d_internal_min_stack_unknown(
    struct dj_desc*            _session,
    struct dj_desc_reply*      _reply,
    const struct dj_desc_term* _unknown
)
{
    char what[128] = { 0 };
    char word[64] = { 0 };

    if (d_desc_source(_session,
                      _unknown,
                      word,
                      sizeof(word)) == 0u)
    {
        snprintf(word,
                 sizeof(word),
                 "%s",
                 d_desc_symbol_text(_session,
                                    _unknown->symbol));
    }

    d_desc_message_fill(_session,
                        D_DESC_MESSAGE_UNKNOWN_WORD,
                        word,
                        strlen(word),
                        what,
                        sizeof(what));

    return d_internal_min_stack_refuse(_session,
                                       _reply,
                                       _unknown,
                                       NULL,
                                       what);
}

/**
 * @brief A new name for the stack, a word no lexicon has, as it was written
 *        ("ToDo"): refused when it does not fit, or when the session knows
 *        it; kept, unless only checked.
 *
 * @param[in,out] _s      the stack in words: its name.
 * @param[in]     _word   the word.
 * @param[in]     _dry    0 to keep it, else to check it.
 * @param[out]    _reply  why it is refused.
 * @return D_DESC_OK, or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_new_name(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _word,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*   session = _s->session;
    char              written[D_INTERNAL_MIN_STACK_NAME] = { 0 };
    char              why[160] = { 0 };

    size_t n = d_desc_source(session,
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
        d_internal_min_stack_fill(
            d_internal_min_stack_says(_s,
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
    if (!_dry)
    {
        memcpy(_s->name,
               written,
               n + 1u);
    }

    return D_DESC_OK;
}

/**
 * @brief The stack's own name said again: kept as it is written now ("todo"
 *        for "ToDo"), where it fits.
 *
 * @param[in,out] _s     the stack in words: its name.
 * @param[in]     _word  the name said.
 */
static void
d_internal_min_stack_same_name(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _word
)
{
    char     written[D_INTERNAL_MIN_STACK_NAME] = { 0 };

    const size_t n = d_desc_source(_s->session,
                                   _word,
                                   written,
                                   sizeof(written));

    if ( (n != 0u) &&
         (n < sizeof(written)) )
    {
        memcpy(_s->name,
               written,
               n + 1u);
    }

    return;
}

/**
 * @brief (clause call (obj THE-STACK) (as (name WORD))): the stack named, so
 *        that WORD is a word of its lexicon's while it is called so. A name is
 *        a word no lexicon has (d_internal_min_stack_new_name); the name it
 *        has already is said again.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the command's clause.
 * @param[in]     _dry     0 to do it, else to check it.
 * @param[out]    _reply   what is said back, or why it is refused.
 * @return D_DESC_OK or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_call(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*              session = _s->session;

    const struct dj_desc_term* what = d_internal_min_stack_role(session,
                                                                _clause,
                                                                "obj");
    const struct dj_desc_term* name = d_internal_min_stack_role(session,
                                                                _clause,
                                                                "as");
    const struct dj_desc_term* unknown = d_internal_min_stack_new_word(what);

    // a word no lexicon had is asked about
    if (unknown != NULL)
    {
        return d_internal_min_stack_unknown(session,
                                            _reply,
                                            unknown);
    }

    // only the stack is called
    if ( (what == NULL) ||
         (!d_internal_min_stack_is_it(_s,
                                      what)) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _clause,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_ONE_STACK);
    }

    const struct dj_desc_term* word = d_desc_term_item(name,
                                                       1);

    // it is called a name, a word
    if ( (!d_desc_term_is(session,
                          name,
                          "name"))  ||
         (word == NULL)             ||
         (word->kind != D_DESC_TERM_SYMBOL) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _clause,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_CALL_WHAT);
    }

    // a new word, as it was written ("ToDo"); not one the session knows
    if (word->flags & D_DESC_TERM_FLAG_NEW)
    {
        const int status = d_internal_min_stack_new_name(_s,
                                                         word,
                                                         _dry,
                                                         _reply);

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
    // its own name again: kept, as it is written now ("todo" for "ToDo")
    else if (!_dry)
    {
        d_internal_min_stack_same_name(_s,
                                       word);
    }

    if (_dry)
    {
        return D_DESC_OK;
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
 * @brief Whether a noun phrase's noun is one of several, and it says nothing
 *        more than _parts, each determiner one of _dets.
 *
 * @param[in] _session  the session.
 * @param[in] _term     the noun phrase, or `NULL`.
 * @param[in] _nouns    the nouns, `NULL` after the last.
 * @param[in] _parts    the parts it may say, `NULL` after the last.
 * @param[in] _dets     the determiners it may take, `NULL` after the last.
 * @return 1 when it is such a noun phrase, else 0.
 */
static int
d_internal_min_stack_np_of(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    const char* const*         _nouns,
    const char* const*         _parts,
    const char* const*         _dets
)
{
    const struct dj_desc_term* head = d_desc_term_item(_term,
                                                       1);

    return ( (d_desc_term_is(_session,
                             _term,
                             "np"))                 &&
             (head != NULL)                         &&
             (head->kind == D_DESC_TERM_SYMBOL)     &&
             (d_internal_min_stack_one_of(d_desc_symbol_text(_session,
                                                             head->symbol),
                                          _nouns))  &&
             (d_internal_min_stack_other(_session,
                                         _term,
                                         2,
                                         _parts,
                                         _dets) == NULL) );
}

// forward declarations
/**
 * @brief How many numbers are on the stack, said: "There are two numbers on
 *        the stack." (defined in section 5).
 *
 * @param[in,out] _s  the stack in words.
 * @return the statement.
 */
static const struct dj_desc_term*
d_internal_min_stack_how_many(
    struct dj_min_stack_desc* _s
);

/**
 * @brief Count them: how many numbers the stack holds (DS98 A). It counts the
 *        stack, or its numbers, items or things (the numbers, the numbers of
 *        the stack, its numbers), or nothing named.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the count's clause.
 * @param[in]     _dry     0 to answer, else to check it.
 * @param[out]    _reply   the answer, or why it is refused.
 * @return D_DESC_OK, or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_count(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    static const char* const     parts[]  = { "obj", "adv", NULL };
    static const char* const     nouns[]  = { "number", "item", "thing",
                                              NULL };
    static const char* const     counts[] = { "det", "plural", "of", NULL };
    static const char* const     dets[]   = { "the", "poss", NULL };
    struct dj_desc*              session  = _s->session;

    // a count that says more than it does is refused
    if (d_internal_min_stack_as_said(_s,
                                     _clause,
                                     parts,
                                     _reply) != 0)
    {
        return D_DESC_REFUSED;
    }

    const struct dj_desc_term* what = d_internal_min_stack_role(session,
                                                                _clause,
                                                                "obj");
    const struct dj_desc_term* of = d_desc_term_part(session,
                                                     what,
                                                     "of");

    // the stack, or its numbers, or nothing named; else not the stack's
    if ( (what != NULL)                       &&
         (!d_internal_min_stack_is_it(_s,
                                      what))  &&
         (!( (d_internal_min_stack_np_of(session,
                                         what,
                                         nouns,
                                         counts,
                                         dets)) &&
             ( (of == NULL) ||
               (d_internal_min_stack_is_it(_s,
                                           d_desc_term_item(of,
                                                            1))) ) )) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       what,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_ONE_STACK);
    }

    if (!_dry)
    {
        d_internal_min_stack_say(_reply,
                                 d_internal_min_stack_how_many(_s));
    }

    return D_DESC_OK;
}

/**
 * @brief Peek at the top: what is on top (DS98 A). It peeks at the top, at
 *        the stack, or at nothing named.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the peek's clause: "at" is read as (to X).
 * @param[in]     _dry     0 to answer, else to check it.
 * @param[out]    _reply   the answer, or why it is refused.
 * @return D_DESC_OK, or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_peek(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    static const char* const     parts[] = { "to", "adv", NULL };
    struct dj_desc*              session = _s->session;

    // a peek that says more than it does is refused
    if (d_internal_min_stack_as_said(_s,
                                     _clause,
                                     parts,
                                     _reply) != 0)
    {
        return D_DESC_REFUSED;
    }

    const struct dj_desc_term* at = d_desc_term_item(d_desc_term_part(session,
                                                                      _clause,
                                                                      "to"),
                                                     1);

    // at the top or the stack, or at nothing named; else not the stack's
    if ( (at != NULL)                        &&
         (!d_internal_min_stack_is_top(_s,
                                       at))  &&
         (!d_internal_min_stack_is_it(_s,
                                      at)) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       at,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_ONE_STACK);
    }

    if (!_dry)
    {
        d_internal_min_stack_say(
            _reply,
            d_internal_min_stack_make(session,
                                      "statement",
                                      d_internal_min_stack_top(_s),
                                      NULL,
                                      NULL));
    }

    return D_DESC_OK;
}

/**
 * @brief Clear, describe or show the stack, or nothing said of another:
 *        the rest of a command's verbs.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the clause.
 * @param[in]     _dry     0 to do it, else to check it.
 * @param[out]    _reply   what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NOT_MINE for a verb the stack
 *         does not have.
 */
static int
d_internal_min_stack_shown(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    static const char* const     parts[] = { "obj", "adv", NULL };
    struct dj_desc*              session = _s->session;
    const struct dj_desc_term*   verb    = d_desc_term_item(_clause,
                                                            1);
    const struct dj_desc_term*   what    = NULL;

    if ( (!d_internal_min_stack_symbol(session,
                                       verb,
                                       "clear"))     &&
         (!d_internal_min_stack_symbol(session,
                                       verb,
                                       "describe"))  &&
         (!d_internal_min_stack_symbol(session,
                                       verb,
                                       "show")) )
    {
        return D_DESC_NOT_MINE;
    }

    if (d_internal_min_stack_as_said(_s,
                                     _clause,
                                     parts,
                                     _reply) != 0)
    {
        return D_DESC_REFUSED;
    }

    what = d_internal_min_stack_role(session,
                                     _clause,
                                     "obj");

    if ( (what != NULL) &&
         (!d_internal_min_stack_is_it(_s,
                                      what)) )
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       what,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_ONE_STACK);
    }

    if (d_internal_min_stack_symbol(session,
                                    verb,
                                    "clear"))
    {
        return d_internal_min_stack_clear(_s,
                                          _dry,
                                          _reply);
    }

    // describe, show
    if (!_dry)
    {
        d_internal_min_stack_say(_reply,
                                 d_min_stack_desc_describe(_s));
    }

    return D_DESC_OK;
}

/**
 * @brief Whether what undo is told to undo is what it undoes (DS118 A): it,
 *        that or this; or the last command, change, thing or one.
 *
 * @param[in] _session  the session.
 * @param[in] _what     undo's object.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_undone(
    struct dj_desc*            _session,
    const struct dj_desc_term* _what
)
{
    static const char* const pronouns[] = { "it", "that", "this", NULL };
    static const char* const nouns[]    = { "command", "change", "thing",
                                            "one", NULL };
    const struct dj_desc_term* word = d_desc_term_item(_what,
                                                       1);

    // it, that, this
    if (d_desc_term_is(_session,
                       _what,
                       "pronoun"))
    {
        return ( (word != NULL)                      &&
                 (word->kind == D_DESC_TERM_SYMBOL)  &&
                 (d_internal_min_stack_one_of(d_desc_symbol_text(_session,
                                                                 word->symbol),
                                              pronouns)) );
    }

    // the last command, change, thing or one
    return ( (d_desc_term_is(_session,
                             _what,
                             "np"))                &&
             (word != NULL)                        &&
             (word->kind == D_DESC_TERM_SYMBOL)    &&
             (d_internal_min_stack_one_of(d_desc_symbol_text(_session,
                                                             word->symbol),
                                          nouns))  &&
             (d_desc_term_equal(d_desc_term_part(_session,
                                                 _what,
                                                 "adj"),
                                d_internal_min_stack_read(_session,
                                                          "(adj last)"))) );
}

/**
 * @brief undo: the stack put back as the last command that changed it found
 *        it (DS118 A), said as "I undid that; 5 is on top."; "undo", "undo
 *        it", "undo that", "undo the last command". Undo is such a command
 *        too, so undo again does again what it undid
 *        (d_internal_min_stack_accept).
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the command's clause.
 * @param[in]     _dry     0 to do it, else to check it; a check sets how many
 *                         the stack would then hold.
 * @param[out]    _reply   what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_undo(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    static const char* const   parts[] = { "obj", "adv", NULL };
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* what = d_internal_min_stack_role(session,
                                                                _clause,
                                                                "obj");

    // an undo that says more than it does is refused
    if (d_internal_min_stack_as_said(_s,
                                     _clause,
                                     parts,
                                     _reply) != 0)
    {
        return D_DESC_REFUSED;
    }

    // what it undoes, or nothing done yet
    if ( ( (what != NULL) &&
           (!d_internal_min_stack_undone(session,
                                         what)) ) ||
         (!_s->undoable) )
    {
        return d_internal_min_stack_no(
                   _s,
                   _reply,
                   _clause,
                   NULL,
                   _s->undoable ? D_INTERNAL_MIN_STACK_SAY_TELL_ME
                                : D_INTERNAL_MIN_STACK_SAY_NOTHING_UNDO);
    }

    // asked only: the count it would come to
    if (_dry)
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
    d_internal_min_stack_say(_reply,
                             d_internal_min_stack_make(
                                 session,
                                 "statement",
                                 d_internal_min_stack_make(
                                     session,
                                     "and",
                                     d_internal_min_stack_did(
                                         session,
                                         "undo",
                                         d_internal_min_stack_read(
                                             session,
                                             "(pronoun that)")),
                                     d_internal_min_stack_top(_s),
                                     NULL),
                                 NULL,
                                 NULL));

    return D_DESC_OK;
}

/**
 * @brief A command's clause by its verb: push, pop, count, peek, or clear,
 *        describe and show, here.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the clause.
 * @param[in]     _dry     0 to do it, else to check it, as
 *                         d_internal_min_stack_accept says.
 * @param[out]    _reply   what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, D_DESC_NOT_MINE for a verb the stack does
 *         not have, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_command(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*              session = _s->session;
    const struct dj_desc_term*   verb    = d_desc_term_item(_clause,
                                                            1);

    if (d_internal_min_stack_symbol(session,
                                    verb,
                                    "push"))
    {
        return d_internal_min_stack_push(_s,
                                         _clause,
                                         _dry,
                                         _reply);
    }

    if (d_internal_min_stack_symbol(session,
                                    verb,
                                    "pop"))
    {
        return d_internal_min_stack_pop(_s,
                                        _clause,
                                        _dry,
                                        _reply);
    }

    // count them (DS98 A)
    if (d_internal_min_stack_symbol(session,
                                    verb,
                                    "count"))
    {
        return d_internal_min_stack_count(_s,
                                          _clause,
                                          _dry,
                                          _reply);
    }

    // peek at the top (DS98 A)
    if (d_internal_min_stack_symbol(session,
                                    verb,
                                    "peek"))
    {
        return d_internal_min_stack_peek(_s,
                                         _clause,
                                         _dry,
                                         _reply);
    }

    // undo what the last command did (DS118 A)
    if (d_internal_min_stack_symbol(session,
                                    verb,
                                    "undo"))
    {
        return d_internal_min_stack_undo(_s,
                                         _clause,
                                         _dry,
                                         _reply);
    }

    return d_internal_min_stack_shown(_s,
                                      _clause,
                                      _dry,
                                      _reply);
}

/**
 * @brief A refusal of one command of a sequence, from its own (_trial), and
 *        that none of the sequence was done.
 *
 * @param[in]  _s      the stack in words: its sentences.
 * @param[out] _reply  the refusal.
 * @param[in]  _trial  the command's own refusal.
 * @return D_DESC_REFUSED.
 */
static int
d_internal_min_stack_none(
    const struct dj_min_stack_desc* _s,
    struct dj_desc_reply*           _reply,
    const struct dj_desc_reply*     _trial
)
{
    size_t n = strlen(_trial->why);

    *_reply = *_trial;
    snprintf(_reply->why + n,
             sizeof(_reply->why) - n,
             "%s%s",
             (n != 0u) ? " " : "",
             d_internal_min_stack_says(_s,
                                       D_INTERNAL_MIN_STACK_SAY_NONE_DONE));

    return D_DESC_REFUSED;
}

/**
 * @brief What a sequence's commands say, before any is done: each checked as
 *        said, whatever the stack holds (_dry 2).
 *
 * @note Naming the stack in a sequence is refused: its name makes a word the
 *       rest cannot be read with.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _and    the sequence: (and C1 C2 ...).
 * @param[out]    _reply  the refusal, where there is one.
 * @return D_DESC_OK when every one is the stack's and said as it does it;
 *         D_DESC_NOT_MINE when none is the stack's; otherwise D_DESC_REFUSED,
 *         naming the first that is not the stack's or why it is refused, and
 *         that none was done.
 */
static int
d_internal_min_stack_order(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _and,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*              session = _s->session;
    struct dj_desc_reply         trial = { 0 };
    const struct dj_desc_term*   other  = NULL;
    size_t                       mine   = 0;

    // each command of the sequence, in order
    for (size_t i = 1; i < _and->count; ++i)
    {
        const struct dj_desc_term* part = _and->items[i];
        memset(&trial,
               0,
               sizeof(trial));

        const int named = d_internal_min_stack_symbol(session,
                                                      d_desc_term_item(part,
                                                                       1),
                                                      "call");

        // naming the stack makes a word, which the rest can't be read with;
        // undo undoes a whole sentence, so it is said alone (DS118 A)
        if ( (d_desc_term_is(session,
                             part,
                             "clause")) &&
             ( (named) ||
               (d_internal_min_stack_symbol(session,
                                            d_desc_term_item(part,
                                                             1),
                                            "undo")) ) )
        {
            return d_internal_min_stack_no(
                       _s,
                       _reply,
                       part,
                       d_internal_min_stack_make(session,
                                                 "command",
                                                 part,
                                                 NULL,
                                                 NULL),
                       named ? D_INTERNAL_MIN_STACK_SAY_NAME_ALONE
                             : D_INTERNAL_MIN_STACK_SAY_UNDO_ALONE);
        }

        // a word no lexicon had: say which, so a near one can be suggested
        if (d_internal_min_stack_new_word(part) != NULL)
        {
            return d_internal_min_stack_unknown(
                       session,
                       _reply,
                       d_internal_min_stack_new_word(part));
        }

        const int r = d_desc_term_is(session,
                                     part,
                                     "clause")
                          ? d_internal_min_stack_command(_s,
                                                         part,
                                                         2,
                                                         &trial)
                          : D_DESC_NOT_MINE;

        // one refused: the sequence is refused
        if (r == D_DESC_REFUSED)
        {
            return d_internal_min_stack_none(_s,
                                             _reply,
                                             &trial);
        }

        mine  += (r == D_DESC_OK);
        other  = ( (r != D_DESC_OK) &&
                   (other == NULL) ) ? part : other;
    }

    if (mine == 0u)
    {
        return D_DESC_NOT_MINE;
    }

    if (other != NULL)
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       other,
                                       d_internal_min_stack_make(session,
                                                                 "command",
                                                                 other,
                                                                 NULL,
                                                                 NULL),
                                       D_INTERNAL_MIN_STACK_SAY_NOT_STACK);
    }

    return D_DESC_OK;
}

/**
 * @brief Commands one after the other, (command (and C1 C2 ...)) (L28 A): all
 *        of them, in order, or none.
 *
 * @note What each says is checked first (d_internal_min_stack_order); then each
 *       against the stack as the ones before it would leave it, which only pop
 *       can fail; and only then is each done. The first that fails refuses the
 *       whole: by its own why if it is the first, which the stack as it is
 *       answers, or as one the stack would by then hold too few for.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _and    the sequence.
 * @param[in]     _dry    0 to do them, else to check them.
 * @param[out]    _reply  what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED, D_DESC_NOT_MINE, or D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_sequence(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _and,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc_reply   trial = { 0 };
    char                   most[24] = { 0 };
    char                   why[160] = { 0 };
    size_t                 saved = _s->count;
    size_t                 i = 0u;

    // a sequence longer than a reply can say is refused
    if (_and->count - 1u > D_DESC_REPLY_TERMS)
    {
        snprintf(most,
                 sizeof(most),
                 "%u",
                 (unsigned)D_DESC_REPLY_TERMS);
        d_internal_min_stack_fill(
            d_internal_min_stack_says(_s,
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

    int r = d_internal_min_stack_order(_s,
                                       _and,
                                       _reply);

    if (r != D_DESC_OK)
    {
        return r;
    }

    // each command, tried in turn on the count it would leave
    for (i = 1; i < _and->count; ++i)
    {
        memset(&trial,
               0,
               sizeof(trial));
        _s->then = _s->count;
        r        = d_internal_min_stack_command(_s,
                                                _and->items[i],
                                                1,
                                                &trial);

        // the first that would be refused stops the trial
        if (r != D_DESC_OK)
        {
            break;
        }

        _s->count = _s->then;
    }

    _s->count = saved;

    // one would be refused: none is done
    if (i < _and->count)
    {
        return (i == 1u)
                   ? d_internal_min_stack_none(_s,
                                               _reply,
                                               &trial)
                   : d_internal_min_stack_no(
                         _s,
                         _reply,
                         _and->items[i],
                         d_internal_min_stack_make(_s->session,
                                                   "command",
                                                   _and->items[i],
                                                   NULL,
                                                   NULL),
                         D_INTERNAL_MIN_STACK_SAY_TOO_FEW_THEN);
    }

    // told to: each command done
    for (i = 1;
         ( (i < _and->count) &&
           (!_dry) );
         ++i)
    {
        r = d_internal_min_stack_command(_s,
                                         _and->items[i],
                                         0,
                                         _reply);

        if (r != D_DESC_OK)
        {
            return r;
        }
    }

    return D_DESC_OK;
}


//==============================================================================
// 5.  QUESTIONS
//==============================================================================

/**
 * @brief "There are three numbers on the stack.", "There are no numbers on the
 *        stack."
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
               d_internal_min_stack_list(
                   session,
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
                                 d_internal_min_stack_counted(_s,
                                                              _s->count),
                                 NULL),
                       NULL,
                       NULL),
                   d_internal_min_stack_read(session,
                                             "(on (np stack (det the)))")),
               NULL,
               NULL);
}

/**
 * @brief Whether a number, or a sum's exact value, is on the stack, or on its
 *        top; a sum with none is on no stack.
 *
 * @param[in,out] _s     the stack in words.
 * @param[in]     _what  the number or sum.
 * @param[in]     _top   nonzero for its top only, else anywhere on it.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_found(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _what,
    int                        _top
)
{
    const struct dj_desc_term* asked = NULL;
    struct dj_desc_number      value = { 0 };
    int                        found = 0;

    // a number, or a sum's value; a sum with none is on no stack
    if (d_desc_calc_value(_s->session,
                          _what,
                          &value) == D_DESC_CALC_EXACT)
    {
        asked = d_desc_term_number(_s->session,
                                   &value);
    }

    // the values from the top, for the one asked about: the top's alone,
    // when the top is asked about
    for (const struct dj_linked_node* node = _s->stack->top;
         ( (asked != NULL)  &&
           (node != NULL)   &&
           (!found) );
         node = _top ? NULL : node->next)
    {
        found = d_desc_term_equal(d_internal_min_stack_value(_s,
                                                             node),
                                  asked);
    }

    return found;
}

/**
 * @brief Is 4 on the stack? Is 4 in it? Is 4 on top? "Yes, 4 is on the
 *        stack.", "No, 9 is not in the stack."
 *
 * @note The subject may be a sum: its exact value is looked for; a sum with
 *       none is on no stack.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the question's clause, for where it asks: on, or in
 *                         (DS90 A).
 * @param[in]     _subj    the number or sum asked about.
 * @param[in]     _on      where it asks.
 * @return the statement, or `NULL` when where it asks is not the stack or its
 *         top.
 */
static const struct dj_desc_term*
d_internal_min_stack_is_on(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    const struct dj_desc_term* _subj,
    const struct dj_desc_term* _on
)
{
    struct dj_desc*               session = _s->session;
    const struct dj_desc_term*    said[5] = { 0 };
    int                           found = 0;

    if (d_internal_min_stack_is_top(_s,
                                    _on))
    {
        found = d_internal_min_stack_found(_s,
                                           _subj,
                                           1);
    }
    else if (d_internal_min_stack_is_it(_s,
                                        _on))
    {
        found = d_internal_min_stack_found(_s,
                                           _subj,
                                           0);
    }
    else
    {
        return NULL;
    }

    said[0] = d_desc_term_symbol(session,
                                 "clause");
    said[1] = d_desc_term_symbol(session,
                                 "be");
    said[2] = d_internal_min_stack_make(session,
                                        "subj",
                                        _subj,
                                        NULL,
                                        NULL);
    said[3] = d_desc_term_part(session,
                               _clause,
                               "on");

    // where it was asked, said as it was asked: on, or in
    if (said[3] == NULL)
    {
        said[3] = d_desc_term_part(session,
                                   _clause,
                                   "in");
    }

    said[4] = d_internal_min_stack_read(session,
                                        "(not)");

    return d_internal_min_stack_make(
               session,
               "statement",
               d_desc_term_list(session,
                                said,
                                found ? 4u : 5u),
               d_internal_min_stack_read(session,
                                         found ? "(yes)" : "(no)"),
               NULL);
}

/**
 * @brief Does the stack hold 4? Does it contain 2 plus 2? "Yes, the stack
 *        holds 4.", "No, it does not contain 9." (DS90 A)
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the question's clause: its verb and subject are
 *                         said again as they were asked.
 * @param[in]     _obj     the number or sum asked about.
 * @return the statement.
 */
static const struct dj_desc_term*
d_internal_min_stack_holds_it(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    const struct dj_desc_term* _obj
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* said[5] = { 0 };
    const int                  found = d_internal_min_stack_found(_s,
                                                                  _obj,
                                                                  0);

    said[0] = d_desc_term_symbol(session,
                                 "clause");
    said[1] = d_desc_term_item(_clause,
                               1);
    said[2] = d_desc_term_part(session,
                               _clause,
                               "subj");
    said[3] = d_internal_min_stack_make(session,
                                        "obj",
                                        _obj,
                                        NULL,
                                        NULL);
    said[4] = d_internal_min_stack_read(session,
                                        "(not)");

    return d_internal_min_stack_make(
               session,
               "statement",
               d_desc_term_list(session,
                                said,
                                found ? 4u : 5u),
               d_internal_min_stack_read(session,
                                         found ? "(yes)" : "(no)"),
               NULL);
}

/**
 * @brief Whether a clause's verb is one that says what the stack holds:
 *        hold, have or contain (DS90 A).
 *
 * @param[in] _session  the session.
 * @param[in] _clause   the clause.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_holding(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _clause
)
{
    const struct dj_desc_term* verb = d_desc_term_item(_clause,
                                                       1);

    return ( (d_internal_min_stack_symbol(_session,
                                          verb,
                                          "hold"))  ||
             (d_internal_min_stack_symbol(_session,
                                          verb,
                                          "have"))  ||
             (d_internal_min_stack_symbol(_session,
                                          verb,
                                          "contain")) ) ? 1 : 0;
}

/**
 * @brief M2 for a question: what it asks about is now, with be or exist, or
 *        hold, have or contain (DS90 A), and says nothing but its subject, what
 *        is held (obj), where (on, or in: DS90 A), what (comp), "not" and
 *        "now" (or "yet", "still", "already": DS114 A), which the question
 *        handler answers or refuses
 *        (d_internal_min_stack_question).
 *
 * @note The first part it says besides is refused: a time (past, will, an
 *       aspect, the passive, how often) as now-only, any other as can-say.
 *
 * @param[in]  _s       the stack in words.
 * @param[in]  _clause  the question's clause.
 * @param[out] _reply   the refusal, where there is one.
 * @return 1 when it is refused, 0 when there is nothing to refuse.
 */
static int
d_internal_min_stack_asked(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    struct dj_desc_reply*      _reply
)
{
    static const char* const     parts[] = { "subj", "obj", "on", "in", "at",
                                             "comp", "adv", "not", NULL };
    static const char* const     now[]   = { "now", "yet", "still",
                                             "already", NULL };
    static const char* const     times[] = { "tense", "modal", "aspect",
                                             "voice", "freq", NULL };
    const struct dj_desc_term* verb = d_desc_term_item(_clause,
                                                       1);
    const struct dj_desc_term* other = NULL;

    // only "be" and "exist", and hold, have and contain (DS90 A), ask about
    // the stack
    if ( (!d_internal_min_stack_symbol(_s->session,
                                       verb,
                                       "be"))     &&
         (!d_internal_min_stack_symbol(_s->session,
                                       verb,
                                       "exist"))  &&
         (!d_internal_min_stack_holding(_s->session,
                                        _clause)) )
    {
        (void)d_internal_min_stack_no(_s,
                                      _reply,
                                      verb,
                                      NULL,
                                      D_INTERNAL_MIN_STACK_SAY_CAN_SAY);

        return 1;
    }

    other = d_internal_min_stack_other(_s->session,
                                       _clause,
                                       2,
                                       parts,
                                       now);

    // nothing more than the question takes
    if (other == NULL)
    {
        return 0;
    }

    (void)d_internal_min_stack_no(
        _s,
        _reply,
        other,
        NULL,
        d_internal_min_stack_one_of(d_internal_min_stack_part_name(_s->session,
                                                                   other),
                                    times)
            ? D_INTERNAL_MIN_STACK_SAY_NOW_ONLY
            : D_INTERNAL_MIN_STACK_SAY_CAN_SAY);

    return 1;
}

/**
 * @brief Whether a question asks whether the stack is empty, or non-empty:
 *        (comp (adj empty)) or (comp (adj empty non)) of the stack, and
 *        nothing more said of it.
 *
 * @param[in] _s        the stack in words.
 * @param[in] _subj     the clause's subject, or `NULL`.
 * @param[in] _comp     its complement, or `NULL`.
 * @return 1 when it does, else 0.
 */
static int
d_internal_min_stack_asks_empty(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _subj,
    const struct dj_desc_term*      _comp
)
{
    struct dj_desc* session = _s->session;

    return ( (d_internal_min_stack_is_it(_s,
                                         _subj))           &&
             (d_desc_term_is(session,
                             _comp,
                             "adj"))                       &&
             ( (_comp->count == 2u) ||
               ( (_comp->count == 3u) &&
                 (d_internal_min_stack_symbol(session,
                                              d_desc_term_item(_comp,
                                                               2),
                                              "non")) ) )  &&
             (d_internal_min_stack_symbol(session,
                                          d_desc_term_item(_comp,
                                                           1),
                                          "empty")) );
}

/**
 * @brief Whether a noun phrase asks how many: how many numbers (or items,
 *        or elements: DS88 A; or things: DS98 A), or how many alone (DS89
 *        A).
 *
 * @param[in] _session  the session.
 * @param[in] _term     the noun phrase, or `NULL`.
 * @return 1 when it does, else 0.
 */
static int
d_internal_min_stack_asks_count(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term
)
{
    static const char* const   counted[] = { "det", "plural", NULL };
    static const char* const   how[]     = { "how-many", NULL };
    const struct dj_desc_term* head = d_desc_term_item(_term,
                                                       1);

    // (np number (det how-many) (plural)), or (np (det how-many) (plural))
    // with no noun
    const size_t from = ( (head != NULL) &&
                          (head->kind == D_DESC_TERM_SYMBOL) ) ? 2u : 1u;

    return ( (d_desc_term_is(_session,
                             _term,
                             "np"))               &&
             ( (from == 1u)                       ||
               (d_internal_min_stack_np(_session,
                                        _term,
                                        "number",
                                        "item"))  ||
               (d_internal_min_stack_np(_session,
                                        _term,
                                        "thing",
                                        NULL)) )  &&
             (d_internal_min_stack_symbol(
                  _session,
                  d_desc_term_item(d_desc_term_part(_session,
                                                    _term,
                                                    "det"),
                                   1),
                  "how-many"))                    &&
             (d_internal_min_stack_other(_session,
                                         _term,
                                         from,
                                         counted,
                                         how) == NULL) );
}

/**
 * @brief Whether a complement asks how big: (adj big how), its adjective one
 *        of the stack's sizes.
 *
 * @param[in] _session  the session.
 * @param[in] _comp     the complement, or `NULL`.
 * @return 1 when it does, else 0.
 */
static int
d_internal_min_stack_how_big(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _comp
)
{
    static const char* const   hows[] = { "big", "large", "long", "short",
                                          "small", "high", "tall", "deep",
                                          "full", NULL };
    const struct dj_desc_term* word = d_desc_term_item(_comp,
                                                       1);

    return ( (d_desc_term_is(_session,
                             _comp,
                             "adj"))              &&
             (_comp->count == 3u)                 &&
             (word != NULL)                       &&
             (word->kind == D_DESC_TERM_SYMBOL)   &&
             (d_internal_min_stack_one_of(d_desc_symbol_text(_session,
                                                             word->symbol),
                                          hows))  &&
             (d_internal_min_stack_symbol(_session,
                                          d_desc_term_item(_comp,
                                                           2),
                                          "how")) );
}

/**
 * @brief Whether a thing is the stack's size: (np size (det the) (of
 *        THE-STACK)), or its own, (np size (det (poss THE-STACK))) (DS91 A);
 *        its length, depth or height likewise.
 *
 * @param[in] _s     the stack in words.
 * @param[in] _subj  the thing, or `NULL`.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_size_of_it(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _subj
)
{
    const struct dj_desc* session = _s->session;
    static const char* const   sizes[] = { "size", "length", "depth",
                                           "height", NULL };
    static const char* const   ofs[]   = { "det", "of", NULL };
    static const char* const   thes[]  = { "the", "poss", NULL };
    const struct dj_desc_term* of = d_desc_term_part(session,
                                                     _subj,
                                                     "of");
    const struct dj_desc_term* det = d_desc_term_item(d_desc_term_part(session,
                                                                       _subj,
                                                                       "det"),
                                                      1);

    return ( (d_internal_min_stack_np_of(session,
                                         _subj,
                                         sizes,
                                         ofs,
                                         thes)) &&
             ( ( (d_internal_min_stack_symbol(session,
                                              det,
                                              "the"))  &&
                 (of != NULL)                          &&
                 (d_internal_min_stack_is_it(_s,
                                             d_desc_term_item(of,
                                                              1))) ) ||
               ( (d_internal_min_stack_owned(_s,
                                             _subj)) &&
                 (of == NULL) ) ) );
}

/**
 * @brief Whether a question asks the stack's size: what size it is, what its
 *        size is, how big it is, or how big its size is (DS90 A, DS91 A, DS97
 *        A).
 *
 * @param[in] _s     the stack in words.
 * @param[in] _subj  the subject, or `NULL`.
 * @param[in] _comp  the complement, or `NULL`.
 * @return 1 when it does, else 0.
 */
static int
d_internal_min_stack_asks_size(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _subj,
    const struct dj_desc_term*      _comp
)
{
    const struct dj_desc* session = _s->session;
    static const char* const   sizes[]  = { "size", "length", "depth",
                                            "height", NULL };
    static const char* const   dets[]   = { "det", NULL };
    static const char* const   whats[]  = { "what", NULL };
    const struct dj_desc_term* word = d_desc_term_item(_comp,
                                                       1);

    // what size is the stack? (subj (np size (det what))) (comp THE-STACK)
    if ( (d_internal_min_stack_np_of(session,
                                     _subj,
                                     sizes,
                                     dets,
                                     whats))  &&
         (d_desc_term_part(session,
                           _subj,
                           "det") != NULL)    &&
         (d_internal_min_stack_is_it(_s,
                                     _comp)) )
    {
        return 1;
    }

    // what is the size of the stack? what is its size, the stack's size?
    // (comp (wh what)); and how big is its size, the stack's size is how
    // big? (comp (adj big how)) (DS97 A)
    if ( (d_internal_min_stack_size_of_it(_s,
                                          _subj)) &&
         ( ( (d_desc_term_is(session,
                             _comp,
                             "wh"))  &&
             (_comp->count == 2u)    &&
             (d_internal_min_stack_symbol(session,
                                          word,
                                          "what")) ) ||
           (d_internal_min_stack_how_big(session,
                                         _comp)) ) )
    {
        return 1;
    }

    // how big is the stack? (subj THE-STACK) (comp (adj big how))
    return ( (d_internal_min_stack_is_it(_s,
                                         _subj)) &&
             (d_internal_min_stack_how_big(session,
                                           _comp)) );
}

/**
 * @brief Whether a subject asks what: (wh what), as "what is on top?" asks;
 *        or what or which number or item, as "what number is on top?" and
 *        "which numbers are on the stack?" ask (DS90 A).
 *
 * @param[in] _session  the session.
 * @param[in] _subj     the subject, or `NULL`.
 * @return 1 when it does, else 0.
 */
static int
d_internal_min_stack_asks_what(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _subj
)
{
    static const char* const numbers[] = { "number", "item", NULL };
    static const char* const which[]   = { "det", "plural", NULL };
    static const char* const whats[]   = { "what", "which", NULL };

    return ( ( (d_desc_term_is(_session,
                               _subj,
                               "wh"))  &&
               (_subj->count == 2u)    &&
               (d_internal_min_stack_symbol(_session,
                                            d_desc_term_item(_subj,
                                                             1),
                                            "what")) ) ||
             ( (d_internal_min_stack_np_of(_session,
                                           _subj,
                                           numbers,
                                           which,
                                           whats)) &&
               (d_desc_term_part(_session,
                                 _subj,
                                 "det") != NULL) ) );
}

/**
 * @brief Whether a term asks whether there is anything: (pronoun anything),
 *        (pronoun something), or numbers, items or things with "any",
 *        "some" or no determiner (DS98 A): is anything on the stack? are
 *        there numbers on it? does it have any elements?
 *
 * @param[in] _session  the session.
 * @param[in] _term     the term, or `NULL`.
 * @return 1 when it does, else 0.
 */
static int
d_internal_min_stack_asks_any(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term
)
{
    static const char* const   nouns[] = { "number", "item", "thing", NULL };
    static const char* const   parts[] = { "det", "plural", NULL };
    static const char* const   dets[]  = { "any", "some", NULL };
    const struct dj_desc_term* word    = d_desc_term_item(_term,
                                                          1);

    // anything, something
    if ( (d_desc_term_is(_session,
                         _term,
                         "pronoun")) &&
         (_term->count == 2u) )
    {
        return ( (d_internal_min_stack_symbol(_session,
                                              word,
                                              "anything")) ||
                 (d_internal_min_stack_symbol(_session,
                                              word,
                                              "something")) ) ? 1 : 0;
    }

    // any numbers, some items, things
    return ( (d_internal_min_stack_np_of(_session,
                                         _term,
                                         nouns,
                                         parts,
                                         dets)) &&
             (d_desc_term_part(_session,
                               _term,
                               "plural") != NULL) ) ? 1 : 0;
}

/**
 * @brief Whether a complement is one of the stack's numbers: (np one (of
 *        NUMBERS)), the numbers, items or elements, of the stack or its own
 *        (DS98 A): is 5 one of the numbers?
 *
 * @param[in] _s     the stack in words.
 * @param[in] _comp  the complement, or `NULL`.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_asks_one_of(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _comp
)
{
    static const char* const   ones[]  = { "one", NULL };
    static const char* const   ofs[]   = { "of", NULL };
    static const char* const   nouns[] = { "number", "item", NULL };
    static const char* const   parts[] = { "det", "plural", "of", NULL };
    static const char* const   dets[]  = { "the", "poss", NULL };
    const struct dj_desc*      session = _s->session;
    const struct dj_desc_term* them    =
        d_desc_term_item(d_desc_term_part(session,
                                          _comp,
                                          "of"),
                         1);
    const struct dj_desc_term* of      = d_desc_term_part(session,
                                                          them,
                                                          "of");

    return ( (d_internal_min_stack_np_of(session,
                                         _comp,
                                         ones,
                                         ofs,
                                         dets))    &&
             (d_internal_min_stack_np_of(session,
                                         them,
                                         nouns,
                                         parts,
                                         dets))    &&
             (d_desc_term_part(session,
                               them,
                               "plural") != NULL)  &&
             (d_desc_term_part(session,
                               them,
                               "det") != NULL)     &&
             ( (of == NULL) ||
               (d_internal_min_stack_is_it(_s,
                                           d_desc_term_item(of,
                                                            1))) ) ) ? 1 : 0;
}

/**
 * @brief Whether a number or a sum is one of the stack's numbers, said as
 *        being on the stack: "Yes, 5 is on the stack.", "No, 9 is not on the
 *        stack." (DS98 A)
 *
 * @param[in,out] _s     the stack in words.
 * @param[in]     _subj  the number or sum.
 * @return the statement.
 */
static const struct dj_desc_term*
d_internal_min_stack_one_of_them(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _subj
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* said[5] = { 0 };
    const int                  found   = d_internal_min_stack_found(_s,
                                                                    _subj,
                                                                    0);

    said[0] = d_desc_term_symbol(session,
                                 "clause");
    said[1] = d_desc_term_symbol(session,
                                 "be");
    said[2] = d_internal_min_stack_make(session,
                                        "subj",
                                        _subj,
                                        NULL,
                                        NULL);
    said[3] = d_internal_min_stack_read(session,
                                        "(on (np stack (det the)))");
    said[4] = d_internal_min_stack_read(session,
                                        "(not)");

    return d_internal_min_stack_make(
               session,
               "statement",
               d_desc_term_list(session,
                                said,
                                found ? 4u : 5u),
               d_internal_min_stack_read(session,
                                         found ? "(yes)" : "(no)"),
               NULL);
}

/**
 * @brief The answer to a question with hold, have or contain (DS90 A): how
 *        many numbers the stack holds, and whether it holds a number or a
 *        sum's value.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the clause.
 * @param[in]     _subj    its subject, or `NULL`.
 * @param[in]     _on      what it asks about being on or in, or `NULL`.
 * @param[in]     _comp    its complement, or `NULL`.
 * @return the answer, or `NULL` for a question the stack does not answer.
 */
static const struct dj_desc_term*
d_internal_min_stack_answer_held(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    const struct dj_desc_term* _subj,
    const struct dj_desc_term* _on,
    const struct dj_desc_term* _comp
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* obj = d_internal_min_stack_role(session,
                                                               _clause,
                                                               "obj");

    // the stack holds, and is held nowhere but in itself ("does the stack
    // have 5 in it?": DS98 A) and is nothing
    if ( (!d_internal_min_stack_is_it(_s,
                                      _subj))    ||
         ( (_on != NULL) &&
           (!d_internal_min_stack_is_it(_s,
                                        _on)) )  ||
         (_comp != NULL) )
    {
        return NULL;
    }

    // what does the stack hold? (DS98 A)
    if ( (d_desc_term_is(session,
                         obj,
                         "wh"))  &&
         (obj->count == 2u)      &&
         (d_internal_min_stack_symbol(session,
                                      d_desc_term_item(obj,
                                                       1),
                                      "what")) )
    {
        return d_min_stack_desc_describe(_s);
    }

    return ( (d_internal_min_stack_asks_count(session,
                                              obj)) ||
             (d_internal_min_stack_asks_any(session,
                                            obj)) )
               ? d_internal_min_stack_how_many(_s)
           : ( (obj != NULL) &&
               ( (obj->kind == D_DESC_TERM_NUMBER) ||
                 (d_desc_calc_is(session,
                                 obj)) ) )
               ? d_internal_min_stack_holds_it(_s,
                                               _clause,
                                               obj)
               : NULL;
}

/**
 * @brief The answer to whether a number or a sum is one of the stack's
 *        numbers, or whether anything is on it, in it or on top (DS98 A).
 *
 * @param[in,out] _s     the stack in words.
 * @param[in]     _subj  the clause's subject, or `NULL`.
 * @param[in]     _on    what it asks about being on, in or at, or `NULL`.
 * @param[in]     _comp  its complement, or `NULL`.
 * @return the answer, or `NULL` for a question the stack does not answer.
 */
static const struct dj_desc_term*
d_internal_min_stack_answer_more(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _subj,
    const struct dj_desc_term* _on,
    const struct dj_desc_term* _comp
)
{
    struct dj_desc* session = _s->session;

    // is 5 one of the numbers? (DS98 A)
    if ( (_subj != NULL)              &&
         ( (_subj->kind == D_DESC_TERM_NUMBER) ||
           (d_desc_calc_is(session,
                           _subj)) )  &&
         (_on == NULL)                &&
         (d_internal_min_stack_asks_one_of(_s,
                                           _comp)) )
    {
        return d_internal_min_stack_one_of_them(_s,
                                                _subj);
    }

    // is anything on the stack, or on top? are there numbers on it? is
    // there anything in it? (DS98 A)
    if ( (d_internal_min_stack_asks_any(session,
                                        _subj)) &&
         (_comp == NULL) )
    {
        return ( (_on == NULL) ||
                 (d_internal_min_stack_is_it(_s,
                                             _on)) )
                   ? d_internal_min_stack_how_many(_s)
               : d_internal_min_stack_is_top(_s,
                                             _on)
                   ? d_internal_min_stack_make(session,
                                               "statement",
                                               d_internal_min_stack_top(_s),
                                               NULL,
                                               NULL)
                   : NULL;
    }

    return NULL;
}

/**
 * @brief The answer to a question that is not whether the stack is empty,
 *        asked without "not": how many numbers are on it (or in it, or
 *        there), or it holds; how big it is; what is on it or on top; and
 *        whether a number or a sum's value is on it, in it, on top or held
 *        by it.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the clause.
 * @param[in]     _subj    its subject, or `NULL`.
 * @param[in]     _on      what it asks about being on or in, or `NULL`.
 * @param[in]     _comp    its complement, or `NULL`.
 * @return the answer, or `NULL` for a question the stack does not answer.
 */
static const struct dj_desc_term*
d_internal_min_stack_answer(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    const struct dj_desc_term* _subj,
    const struct dj_desc_term* _on,
    const struct dj_desc_term* _comp
)
{
    struct dj_desc* session = _s->session;

    // how many numbers does the stack hold? does it contain 4? (DS90 A)
    if (d_internal_min_stack_holding(session,
                                     _clause))
    {
        return d_internal_min_stack_answer_held(_s,
                                                _clause,
                                                _subj,
                                                _on,
                                                _comp);
    }

    // how many numbers are on the stack? how many are there? how many
    // numbers? how many? (DS89 A)
    if ( (d_internal_min_stack_asks_count(session,
                                          _subj))  &&
         (_comp == NULL)                           &&
         ( (_on == NULL) ||
           (d_internal_min_stack_is_it(_s,
                                       _on)) ) )
    {
        return d_internal_min_stack_how_many(_s);
    }

    // how big is the stack? what size is the stack? what is its length?
    // (DS90 A)
    if ( (_on == NULL) &&
         (d_internal_min_stack_asks_size(_s,
                                         _subj,
                                         _comp)) )
    {
        return d_internal_min_stack_how_many(_s);
    }

    // what is the top? what is the top of the stack? (DS90 A)
    if ( (_on == NULL)                         &&
         (d_internal_min_stack_is_top(_s,
                                      _subj))  &&
         (d_desc_term_is(session,
                         _comp,
                         "wh"))                &&
         (_comp->count == 2u)                  &&
         (d_internal_min_stack_symbol(session,
                                      d_desc_term_item(_comp,
                                                       1),
                                      "what")) )
    {
        return d_internal_min_stack_make(session,
                                         "statement",
                                         d_internal_min_stack_top(_s),
                                         NULL,
                                         NULL);
    }

    // what is on top? what is on the stack? what number is on top? which
    // numbers are on the stack?
    if ( (d_internal_min_stack_asks_what(session,
                                         _subj))  &&
         (_comp == NULL)                          &&
         (_on != NULL) )
    {
        return d_internal_min_stack_is_top(_s,
                                           _on)
                   ? d_internal_min_stack_make(session,
                                               "statement",
                                               d_internal_min_stack_top(_s),
                                               NULL,
                                               NULL)
               : d_internal_min_stack_is_it(_s,
                                            _on)
                   ? d_min_stack_desc_describe(_s)
                   : NULL;
    }

    // is 4 on the stack? is 4 in it? is 4 on top? is 2 plus 2 on top?
    if ( (_subj != NULL)              &&
         ( (_subj->kind == D_DESC_TERM_NUMBER) ||
           (d_desc_calc_is(session,
                           _subj)) )  &&
         (_on != NULL) )
    {
        return d_internal_min_stack_is_on(_s,
                                          _clause,
                                          _subj,
                                          _on);
    }

    // one of the numbers, anything on it (DS98 A)
    return d_internal_min_stack_answer_more(_s,
                                            _subj,
                                            _on,
                                            _comp);
}

/**
 * @brief How many decimal digits a magnitude has.
 *
 * @param[in] _m  the magnitude, above 0.
 * @return its digits.
 */
static int
d_internal_min_stack_places(
    uint64_t _m
)
{
    int places = 0;

    // a digit at a time
    for (; _m != 0u; _m /= 10u)
    {
        ++places;
    }

    return places;
}

/**
 * @brief Compares two exact numbers, each its digits times a power of ten,
 *        exactly: by sign, then by order of magnitude, then digit for digit,
 *        written to the same power of ten (in 19 digits at most, which 64
 *        bits hold).
 *
 * @param[in] _a  one number.
 * @param[in] _b  the other.
 * @return below 0 when _a is less, 0 when they are equal, above 0 when it is
 *         greater.
 */
static int
d_internal_min_stack_compare(
    const struct dj_desc_number* _a,
    const struct dj_desc_number* _b
)
{
    const int sa    = (_a->digits > 0) - (_a->digits < 0);
    const int sb    = (_b->digits > 0) - (_b->digits < 0);
    uint64_t  ma    = (_a->digits < 0)
                          ? (uint64_t)(-(_a->digits + 1)) + 1u
                          : (uint64_t)_a->digits;
    uint64_t  mb    = (_b->digits < 0)
                          ? (uint64_t)(-(_b->digits + 1)) + 1u
                          : (uint64_t)_b->digits;
    int       ea    = _a->exponent;
    int       eb    = _b->exponent;
    int       order = 0;

    // signs that differ, or both zero
    if ( (sa != sb) ||
         (sa == 0) )
    {
        return (sa > sb) - (sa < sb);
    }

    order = (d_internal_min_stack_places(ma) + ea) -
            (d_internal_min_stack_places(mb) + eb);

    // of one order: digit for digit, at the same power of ten
    if (order == 0)
    {
        // the one with more places after its point, given as many
        for (; ea > eb; --ea)
        {
            ma *= 10u;
        }

        // or the other
        for (; eb > ea; --eb)
        {
            mb *= 10u;
        }

        order = (ma > mb) - (ma < mb);
    }

    return (sa > 0) ? ( (order > 0) - (order < 0) )
                    : ( (order < 0) - (order > 0) );
}

/**
 * @brief Whether a question asks how the top stands to a number or a sum:
 *        (comp (rel OP X)), or (comp (rel between X Y)), of the top.
 *
 * @param[in] _s        the stack in words.
 * @param[in] _subj     the clause's subject, or `NULL`.
 * @param[in] _comp     its complement, or `NULL`.
 * @return 1 when it does, else 0.
 */
static int
d_internal_min_stack_asks_relation(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _subj,
    const struct dj_desc_term*      _comp
)
{
    struct dj_desc* session = _s->session;
    const struct dj_desc_term* op = d_desc_term_item(_comp,
                                                     1);

    return ( (d_internal_min_stack_is_top(_s,
                                          _subj))  &&
             (d_desc_term_is(session,
                             _comp,
                             "rel"))               &&
             (op != NULL)                          &&
             (op->kind == D_DESC_TERM_SYMBOL)      &&
             ( _comp->count ==
               ( d_internal_min_stack_symbol(session,
                                             op,
                                             "between") ? 4u : 3u ) ) );
}

/**
 * @brief Whether the top stands so to the values asked: less than (<), at
 *        most (<=), equal to (=), at least (>=) or greater than (>) the first,
 *        or between the two, either way round and each end with it.
 *
 * @param[in] _op      the relation's index: <, <=, =, >=, >, between.
 * @param[in] _first   the top compared with the first value.
 * @param[in] _second  with the second, for between.
 * @return 1 when it does, else 0.
 */
static int
d_internal_min_stack_stands(
    size_t _op,
    int    _first,
    int    _second
)
{
    // each relation, by its index
    switch (_op)
    {
        case 0u:
            return _first < 0;

        case 1u:
            return _first <= 0;

        case 2u:
            return _first == 0;

        case 3u:
            return _first >= 0;

        case 4u:
            return _first > 0;

        default:
            return ( ( (_first >= 0) &&
                       (_second <= 0) ) ||
                     ( (_first <= 0) &&
                       (_second >= 0) ) );
    }
}

/**
 * @brief The answer to how the top stands: "The stack is empty." where it is;
 *        else "Yes, the top is greater than 5.", or "No, the top is not
 *        between 1 and 9.", in the words it was asked in.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _subj   the top, as asked.
 * @param[in]     _comp   the relation, as asked.
 * @param[in]     _holds  1 when the top stands so.
 * @return the statement.
 */
static const struct dj_desc_term*
d_internal_min_stack_compared(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _subj,
    const struct dj_desc_term* _comp,
    int                        _holds
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* said[5] = { NULL, NULL, NULL, NULL, NULL };

    // an empty stack has no top: it says so
    if (_s->count == 0u)
    {
        return d_internal_min_stack_make(session,
                                         "statement",
                                         d_internal_min_stack_top(_s),
                                         NULL,
                                         NULL);
    }

    said[0] = d_desc_term_symbol(session,
                                 "clause");
    said[1] = d_desc_term_symbol(session,
                                 "be");
    said[2] = d_internal_min_stack_make(session,
                                        "subj",
                                        _subj,
                                        NULL,
                                        NULL);
    said[3] = d_internal_min_stack_make(session,
                                        "comp",
                                        _comp,
                                        NULL,
                                        NULL);
    said[4] = d_internal_min_stack_read(session,
                                        "(not)");

    return d_internal_min_stack_make(
               session,
               "statement",
               d_desc_term_list(session,
                                said,
                                _holds ? 4u : 5u),
               d_internal_min_stack_read(session,
                                         _holds ? "(yes)" : "(no)"),
               NULL);
}

/**
 * @brief Is the top greater than 5? at least 2 plus 3? between 1 and 9?
 *        "Yes, the top is greater than 5.", "No, the top is not between 1
 *        and 9." (DS64 A).
 *
 * @note An empty stack has no top, and says so: "The stack is empty.". A
 *       value that is no number nor sum is refused as can-say, and a sum with
 *       no exact value with why.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _subj   the top, as asked.
 * @param[in]     _comp   the relation, (rel OP X) or (rel between X Y).
 * @param[in]     _dry    0 to answer, else to check it.
 * @param[out]    _reply  the answer, or why it is refused.
 * @return D_DESC_OK or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_relation(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _subj,
    const struct dj_desc_term* _comp,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    static const char* const   ops[]    = { "<", "<=", "=", ">=", ">",
                                            "between", NULL };
    struct dj_desc*            session  = _s->session;
    struct dj_desc_number      value[2] = { { 0, 0, 0u, 0u },
                                            { 0, 0, 0u, 0u } };
    int                        cmp[2]   = { 0, 0 };
    size_t                     k        = 0u;

    // the relation, by its index; one the stack does not know is refused
    while ( (ops[k] != NULL) &&
            (!d_internal_min_stack_symbol(session,
                                          d_desc_term_item(_comp,
                                                           1),
                                          ops[k])) )
    {
        ++k;
    }

    // none known
    if (ops[k] == NULL)
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _comp,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_CAN_SAY);
    }

    // each value, a number or a sum worked out exactly
    for (size_t i = 0; i + 2u < _comp->count; ++i)
    {
        const struct dj_desc_term* x      = _comp->items[i + 2u];
        const int                  status = d_desc_calc_value(session,
                                                              x,
                                                              &value[i]);

        // no number, or a sum with no exact value: refused, with why
        if (status != D_DESC_CALC_EXACT)
        {
            return d_internal_min_stack_no(
                       _s,
                       _reply,
                       x,
                       (status == D_DESC_CALC_NOT_A_SUM) ? NULL : x,
                       (status == D_DESC_CALC_NOT_A_SUM)
                           ? D_INTERNAL_MIN_STACK_SAY_CAN_SAY
                           : d_internal_min_stack_no_value(status));
        }

        // the top, compared with it
        if (_s->count != 0u)
        {
            cmp[i] = d_internal_min_stack_compare(
                         (const struct dj_desc_number*)_s->stack->top->value,
                         &value[i]);
        }
    }

    // answered, unless only checked
    if (!_dry)
    {
        d_internal_min_stack_say(
            _reply,
            d_internal_min_stack_compared(_s,
                                          _subj,
                                          _comp,
                                          d_internal_min_stack_stands(k,
                                                                      cmp[0],
                                                                      cmp[1])));
    }

    return D_DESC_OK;
}

/**
 * @brief The count a question asks whether the stack holds: (np number (num
 *        X)) with X a number or a sum, or a bound, (rel OP X) or (rel
 *        between X Y) (DS114 A); of numbers, items or things, and nothing
 *        more.
 *
 * @param[in] _session  the session.
 * @param[in] _np       the noun phrase, or `NULL`.
 * @return its (num X)'s X, or `NULL` where it asks no count.
 */
static const struct dj_desc_term*
d_internal_min_stack_count_asked(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _np
)
{
    static const char* const   counted[] = { "num", "plural", NULL };
    const struct dj_desc_term* num = d_desc_term_part(_session,
                                                      _np,
                                                      "num");

    // numbers, items or things, counted, and said with nothing more
    if ( (num == NULL)                           ||
         (num->count != 2u)                      ||
         (!( (d_internal_min_stack_np(_session,
                                      _np,
                                      "number",
                                      "item")) ||
             (d_internal_min_stack_np(_session,
                                      _np,
                                      "thing",
                                      NULL)) ))  ||
         (d_internal_min_stack_other(_session,
                                     _np,
                                     2u,
                                     counted,
                                     NULL) != NULL) )
    {
        return NULL;
    }

    return num->items[1];
}

/**
 * @brief Whether the stack holds as many as a count asks: a number or a
 *        sum's value, or a bound's, worked out exactly (DS114 A).
 *
 * @param[in]  _s      the stack in words.
 * @param[in]  _count  the count: X, or (rel OP X), or (rel between X Y).
 * @param[out] _holds  1 when it holds as many, else 0.
 * @return 0, or -1 where the count has no exact value or no relation the
 *         stack knows.
 */
static int
d_internal_min_stack_count_holds(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _count,
    int*                            _holds
)
{
    static const char* const   ops[]    = { "<", "<=", "=", ">=", ">",
                                            "between", NULL };
    struct dj_desc*            session  = _s->session;
    struct dj_desc_number      held     = { 0, 0, 0u, 0u };
    struct dj_desc_number      value    = { 0, 0, 0u, 0u };
    int                        cmp[2]   = { 0, 0 };
    const int                  bound    = d_desc_term_is(session,
                                                         _count,
                                                         "rel");
    size_t                     k        = bound ? 0u : 2u;
    const size_t               first    = bound ? 2u : 0u;
    const size_t               last     = bound ? _count->count : 1u;

    // a bound's relation, by its index; a count alone is equal to
    while ( (bound)           &&
            (ops[k] != NULL)  &&
            (!d_internal_min_stack_symbol(session,
                                          d_desc_term_item(_count,
                                                           1),
                                          ops[k])) )
    {
        ++k;
    }

    // none known, or a bound with too few or too many values
    if ( (ops[k] == NULL) ||
         ( (bound) &&
           (_count->count != ( (k == 5u) ? 4u : 3u )) ) )
    {
        return -1;
    }

    held.digits = (int64_t)_s->count;

    // each value, a number or a sum worked out exactly, compared with the
    // count held
    for (size_t i = first; i < last; ++i)
    {
        const struct dj_desc_term* x = bound ? _count->items[i] : _count;

        // no number, or a sum with no exact value
        if (d_desc_calc_value(session,
                              x,
                              &value) != D_DESC_CALC_EXACT)
        {
            return -1;
        }

        cmp[i - first] = d_internal_min_stack_compare(&held,
                                                      &value);
    }

    *_holds = d_internal_min_stack_stands(k,
                                          cmp[0],
                                          cmp[1]);

    return 0;
}

/**
 * @brief Does the stack hold 3 numbers? more than 3? at least 2? are there
 *        fewer than 4 numbers on it? "Yes, there are three numbers on the
 *        stack.", "No, there are two numbers on the stack." (DS114 A)
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the question's clause.
 * @param[in]     _subj    its subject, or `NULL`.
 * @param[in]     _on      what it asks about being on or in, or `NULL`.
 * @param[in]     _comp    its complement, or `NULL`.
 * @return the answer, or `NULL` for a question that asks no count.
 */
static const struct dj_desc_term*
d_internal_min_stack_counts(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    const struct dj_desc_term* _subj,
    const struct dj_desc_term* _on,
    const struct dj_desc_term* _comp
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* count = NULL;
    const struct dj_desc_term* said = NULL;
    int                        holds = 0;

    // nothing but on or in the stack, and nothing that it is
    if ( (_comp != NULL) ||
         ( (_on != NULL) &&
           (!d_internal_min_stack_is_it(_s,
                                        _on)) ) )
    {
        return NULL;
    }

    // what is held, by the stack: does it hold 3 numbers?
    if (d_internal_min_stack_holding(session,
                                     _clause))
    {
        count = d_internal_min_stack_is_it(_s,
                                           _subj)
                    ? d_internal_min_stack_count_asked(
                          session,
                          d_internal_min_stack_role(session,
                                                    _clause,
                                                    "obj"))
                    : NULL;
    }
    // what is there, or is on it: are there 3 numbers on the stack?
    else if ( (d_internal_min_stack_symbol(session,
                                           d_desc_term_item(_clause,
                                                            1),
                                           "exist")) ||
              ( (d_internal_min_stack_symbol(session,
                                             d_desc_term_item(_clause,
                                                              1),
                                             "be")) &&
                (_on != NULL) ) )
    {
        count = d_internal_min_stack_count_asked(session,
                                                 _subj);
    }

    // no count, or one with no exact value
    if ( (count == NULL) ||
         (d_internal_min_stack_count_holds(_s,
                                           count,
                                           &holds) != 0) )
    {
        return NULL;
    }

    // how many there are, with yes or no before it
    said = d_internal_min_stack_how_many(_s);

    return d_internal_min_stack_make(
               session,
               "statement",
               d_desc_term_item(said,
                                1),
               d_internal_min_stack_read(session,
                                         holds ? "(yes)" : "(no)"),
               NULL);
}

/**
 * @brief The answer to a question asked without "not" that is not whether
 *        the stack is empty nor how its top stands: a count first (DS114 A),
 *        else the rest (d_internal_min_stack_answer).
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the clause.
 * @param[in]     _subj    its subject, or `NULL`.
 * @param[in]     _on      what it asks about being on or in, or `NULL`.
 * @param[in]     _comp    its complement, or `NULL`.
 * @return the answer, or `NULL` for a question the stack does not answer.
 */
static const struct dj_desc_term*
d_internal_min_stack_answer_counted(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    const struct dj_desc_term* _subj,
    const struct dj_desc_term* _on,
    const struct dj_desc_term* _comp
)
{
    const struct dj_desc_term* answer = d_internal_min_stack_counts(_s,
                                                                    _clause,
                                                                    _subj,
                                                                    _on,
                                                                    _comp);

    return (answer != NULL) ? answer
                            : d_internal_min_stack_answer(_s,
                                                          _clause,
                                                          _subj,
                                                          _on,
                                                          _comp);
}

/**
 * @brief Is the stack empty? Is it not empty? "No, the stack is empty."
 *        answers the second (L47 B). Is it non-empty? asks the second, and
 *        "Yes, the stack is non-empty." answers it (DS90 A).
 *
 * @param[in,out] _s        the stack in words.
 * @param[in]     _comp     the complement asked: (adj empty), or (adj empty
 *                          non).
 * @param[in]     _negated  nonzero for a question with "not".
 * @return the statement.
 */
static const struct dj_desc_term*
d_internal_min_stack_emptiness(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _comp,
    int                        _negated
)
{
    const int empty = (_s->count == 0u);
    const int non   = (_comp->count == 3u);

    return d_internal_min_stack_make(
        _s->session,
        "statement",
        d_internal_min_stack_read(_s->session,
                                  empty ? "(clause be (subj (np stack (det "
                                          "the))) (comp (adj empty)))"
                                  : non ? "(clause be (subj (np stack (det "
                                          "the))) (comp (adj empty non)))"
                                        : "(clause be (subj (np stack (det "
                                          "the))) (comp (adj empty)) "
                                          "(not))"),
        d_internal_min_stack_read(_s->session,
                                  (empty != (_negated != non)) ? "(yes)"
                                                               : "(no)"),
        NULL);
}

/**
 * @brief A thing the stack holds named by its value, as that value (DS97 A):
 *        (np number (det the) (apposition 5)), "the number 5", or (np (det a)
 *        (apposition 5)), "a 5", is 5; an item or a thing likewise; and "the
 *        numbers 5 and 6", (np number (det the) (plural) (apposition (and 5
 *        6))), is (and 5 6) (DS131 C).
 *
 * @param[in] _session  the session.
 * @param[in] _np       the term.
 * @return the value, or `NULL` when the term is none such.
 */
static const struct dj_desc_term*
d_internal_min_stack_named_value(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _np
)
{
    static const char* const   nouns[] = { "number", "item", "thing", NULL };
    static const char* const   dets[]  = { "the", "a", "an", NULL };
    const struct dj_desc_term* head = d_desc_term_item(_np,
                                                       1);
    const int                  named = ( (head != NULL) &&
                                         (head->kind == D_DESC_TERM_SYMBOL) );
    const int                  plural = ( (named) &&
                                          (d_desc_term_is(_session,
                                                          d_desc_term_item(_np,
                                                                           3),
                                                          "plural")) );
    const size_t               at = named ? (plural ? 4u : 3u) : 2u;
    const struct dj_desc_term* det = d_desc_term_item(_np,
                                                      named ? 2u : 1u);
    const struct dj_desc_term* value = d_desc_term_item(d_desc_term_item(_np,
                                                                         at),
                                                        1);
    const struct dj_desc_term* word = d_desc_term_item(det,
                                                       1);

    // an np of a noun the stack holds, or of none, a determiner the or a, and
    // its value, a number or a sum, or values, numbers joined, after a plural
    // (DS131 C); nothing more
    if ( (!d_desc_term_is(_session,
                          _np,
                          "np"))                    ||
         (_np->count != at + 1u)                    ||
         ( (named) &&
           (!d_internal_min_stack_one_of(d_desc_symbol_text(_session,
                                                            head->symbol),
                                         nouns)) )  ||
         (!d_desc_term_is(_session,
                          det,
                          "det"))                   ||
         (word == NULL)                             ||
         (word->kind != D_DESC_TERM_SYMBOL)         ||
         (!d_internal_min_stack_one_of(d_desc_symbol_text(_session,
                                                          word->symbol),
                                       dets))       ||
         (!d_desc_term_is(_session,
                          d_desc_term_item(_np,
                                           at),
                          "apposition"))            ||
         (value == NULL)                            ||
         ( (value->kind != D_DESC_TERM_NUMBER)  &&
           (!d_desc_term_is(_session,
                            value,
                            "calc"))            &&
           ( (!plural) ||
             (!d_desc_term_is(_session,
                              value,
                              "and")) ) ) )
    {
        return NULL;
    }

    return value;
}

/**
 * @brief The top, where a noun before another says it (DS97 A): (np number
 *        (det the) (noun top)), "the top number", is (np top (det the)), and
 *        with (of X) after it, (np top (det the) (of X)); an item, a thing or
 *        an element likewise. (np top (det the) (noun stack)), "the stack
 *        top", is the top of the stack.
 *
 * @param[in,out] _s   the stack in words, for its session.
 * @param[in]     _np  the term.
 * @return the top, or `NULL` when the term is none such or the scratch is
 *         spent.
 */
static const struct dj_desc_term*
d_internal_min_stack_named_top(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _np
)
{
    struct dj_desc*            session = _s->session;
    static const char* const   nouns[] = { "number", "item", "thing", NULL };
    const struct dj_desc_term* head = d_desc_term_item(_np,
                                                       1);
    const struct dj_desc_term* noun = d_desc_term_item(_np,
                                                       3);
    const struct dj_desc_term* word = d_desc_term_item(noun,
                                                       1);

    // an np: a noun, a determiner, and a noun before it; perhaps (of X)
    if ( (!d_desc_term_is(session,
                          _np,
                          "np"))             ||
         (_np->count < 4u)                   ||
         (_np->count > 5u)                   ||
         (head == NULL)                      ||
         (head->kind != D_DESC_TERM_SYMBOL)  ||
         (!d_desc_term_is(session,
                          d_desc_term_item(_np,
                                           2),
                          "det"))            ||
         (!d_desc_term_is(session,
                          noun,
                          "noun"))           ||
         ( (_np->count == 5u) &&
           (!d_desc_term_is(session,
                            d_desc_term_item(_np,
                                             4),
                            "of")) ) )
    {
        return NULL;
    }

    // the stack top: the top of the stack
    if ( (d_internal_min_stack_symbol(session,
                                      head,
                                      "top"))    &&
         (d_internal_min_stack_symbol(session,
                                      word,
                                      "stack"))  &&
         (_np->count == 4u) )
    {
        return d_internal_min_stack_list(
                   session,
                   d_desc_term_item(_np,
                                    0),
                   head,
                   d_desc_term_item(_np,
                                    2),
                   d_internal_min_stack_read(session,
                                             "(of (np stack (det the)))"));
    }

    // the top number, item or thing: the top
    if ( (!d_internal_min_stack_one_of(d_desc_symbol_text(session,
                                                          head->symbol),
                                       nouns)) ||
         (!d_internal_min_stack_symbol(session,
                                       word,
                                       "top")) )
    {
        return NULL;
    }

    return d_internal_min_stack_list(session,
                                     d_desc_term_item(_np,
                                                      0),
                                     word,
                                     d_desc_term_item(_np,
                                                      2),
                                     (_np->count == 5u)
                                         ? d_desc_term_item(_np,
                                                            4)
                                         : NULL);
}

/**
 * @brief Whether a noun phrase is all the stack holds, as a thing to show or
 *        ask of (DS112 A): (np number (det the) (plural)), "the numbers", an
 *        item, an element or "all" likewise; nothing more said of it.
 *
 * @param[in] _session  the session.
 * @param[in] _np       the term, or `NULL`.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_the_numbers(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _np
)
{
    static const char* const   nouns[] = { "number", "item", "element",
                                           NULL };
    static const char* const   dets[]  = { "the", "all", NULL };
    const struct dj_desc_term* head = d_desc_term_item(_np,
                                                       1);
    const struct dj_desc_term* word = d_desc_term_item(d_desc_term_item(_np,
                                                                        2),
                                                       1);

    return ( (d_desc_term_is(_session,
                             _np,
                             "np"))                &&
             (_np->count == 4u)                    &&
             (head != NULL)                        &&
             (head->kind == D_DESC_TERM_SYMBOL)    &&
             (d_internal_min_stack_one_of(d_desc_symbol_text(_session,
                                                             head->symbol),
                                          nouns))  &&
             (d_desc_term_is(_session,
                             d_desc_term_item(_np,
                                              2),
                             "det"))               &&
             (word != NULL)                        &&
             (word->kind == D_DESC_TERM_SYMBOL)    &&
             (d_internal_min_stack_one_of(d_desc_symbol_text(_session,
                                                             word->symbol),
                                          dets))   &&
             (d_desc_term_is(_session,
                             d_desc_term_item(_np,
                                              3),
                             "plural")) ) ? 1 : 0;
}

/**
 * @brief What is left, or remains, as what is on the stack (DS112 A): "how
 *        many numbers are left?", (clause leave (obj X) (voice passive)), and
 *        "what remains?", (clause remain (subj X)), each perhaps with (on S),
 *        are (clause be (subj X) (on S)), on the stack where nothing says.
 *
 * @param[in,out] _s       the stack in words, for its session.
 * @param[in]     _clause  the clause, its parts plain.
 * @return the clause it is, or `NULL` when it is none such or the scratch is
 *         spent.
 */
static const struct dj_desc_term*
d_internal_min_stack_plain_left(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* verb = d_desc_term_item(_clause,
                                                       1);
    const int                  left = d_internal_min_stack_symbol(session,
                                                                  verb,
                                                                  "leave");
    const struct dj_desc_term* what =
        d_internal_min_stack_role(session,
                                  _clause,
                                  left ? "obj" : "subj");
    const struct dj_desc_term* on = d_desc_term_part(session,
                                                     _clause,
                                                     "on");
    const size_t               parts = (left ? 4u : 3u) +
                                       ((on != NULL) ? 1u : 0u);

    // leave, passive, or remain, its thing, and where, perhaps; no more
    if ( (!d_desc_term_is(session,
                          _clause,
                          "clause"))              ||
         (what == NULL)                           ||
         (_clause->count != parts)                ||
         ( (left) &&
           (d_desc_term_part(session,
                             _clause,
                             "voice") == NULL) )  ||
         ( (!left) &&
           (!d_internal_min_stack_symbol(session,
                                         verb,
                                         "remain")) ) )
    {
        return NULL;
    }

    return d_internal_min_stack_make(
               session,
               "clause",
               d_desc_term_symbol(session,
                                  "be"),
               d_internal_min_stack_make(session,
                                         "subj",
                                         what,
                                         NULL,
                                         NULL),
               (on != NULL) ? on
                   : d_internal_min_stack_read(session,
                                               "(on (np stack (det the)))"));
}

/**
 * @brief What is asked of what the stack holds, said plainly (DS112 A):
 *        "what are the numbers?" as "what is on the stack?", and "what is the
 *        size?", the size alone, as the stack's size.
 *
 * @param[in,out] _s       the stack in words, for its session.
 * @param[in]     _clause  the clause, its parts plain.
 * @return the clause it is, or `NULL` when it is none such or the scratch is
 *         spent.
 */
static const struct dj_desc_term*
d_internal_min_stack_plain_asked(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* subj = d_internal_min_stack_role(session,
                                                                _clause,
                                                                "subj");
    const struct dj_desc_term* comp = d_internal_min_stack_role(session,
                                                                _clause,
                                                                "comp");

    // be, its subject, and what: no more
    if ( (!d_desc_term_is(session,
                          _clause,
                          "clause"))           ||
         (_clause->count != 4u)                ||
         (!d_internal_min_stack_symbol(session,
                                       d_desc_term_item(_clause,
                                                        1),
                                       "be"))  ||
         (subj == NULL)                        ||
         (!d_desc_term_equal(comp,
                             d_internal_min_stack_read(session,
                                                       "(wh what)"))) )
    {
        return NULL;
    }

    // what are the numbers: what is on the stack
    if (d_internal_min_stack_the_numbers(session,
                                         subj))
    {
        return d_internal_min_stack_read(
                   session,
                   "(clause be (subj (wh what)) (on (np stack (det the))))");
    }

    // what is the size: the stack's size
    if (d_desc_term_equal(subj,
                          d_internal_min_stack_read(session,
                                                    "(np size (det the))")))
    {
        return d_internal_min_stack_read(
            session,
            "(clause be (subj (np size (det the) (of (np stack (det the)))))"
            " (comp (wh what)))");
    }

    return NULL;
}

/**
 * @brief What is told or shown of all the stack holds, said plainly (DS112
 *        A): "list the numbers", the numbers shown as the stack; "describe
 *        the stack to me", to the one who asks, as "describe the stack"; and
 *        "tell me about the stack" as "describe the stack".
 *
 * @param[in,out] _s       the stack in words, for its session.
 * @param[in]     _clause  the clause, its parts plain.
 * @return the clause it is, or `NULL` when it is none such or the scratch is
 *         spent.
 */
static const struct dj_desc_term*
d_internal_min_stack_plain_told(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause
)
{
    static const char* const   shows[] = { "show", "describe", "list",
                                           "print", "display", NULL };
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* verb = d_desc_term_item(_clause,
                                                       1);
    const struct dj_desc_term* obj = d_internal_min_stack_role(session,
                                                               _clause,
                                                               "obj");
    const struct dj_desc_term* about = d_internal_min_stack_role(session,
                                                                 _clause,
                                                                 "about");
    const struct dj_desc_term* to = d_internal_min_stack_role(session,
                                                              _clause,
                                                              "to");
    const struct dj_desc_term* me = d_internal_min_stack_read(session,
                                                              "(pronoun I)");
    const struct dj_desc_term* stack =
        d_internal_min_stack_read(session,
                                  "(np stack (det the))");

    // a clause with a verb and its object
    if ( (!d_desc_term_is(session,
                          _clause,
                          "clause"))         ||
         (verb == NULL)                      ||
         (verb->kind != D_DESC_TERM_SYMBOL)  ||
         (obj == NULL) )
    {
        return NULL;
    }

    // tell me about the stack: describe it
    if ( (d_internal_min_stack_symbol(session,
                                      verb,
                                      "tell"))  &&
         (_clause->count == 4u)                 &&
         (d_desc_term_equal(obj,
                            me))                &&
         (d_internal_min_stack_is_it(_s,
                                     about)) )
    {
        return d_internal_min_stack_make(session,
                                         "clause",
                                         d_desc_term_symbol(session,
                                                            "describe"),
                                         d_internal_min_stack_make(session,
                                                                   "obj",
                                                                   about,
                                                                   NULL,
                                                                   NULL),
                                         NULL);
    }

    // a verb that shows, the numbers or the stack shown, to me perhaps
    if ( (!d_internal_min_stack_one_of(d_desc_symbol_text(session,
                                                          verb->symbol),
                                       shows))               ||
         (_clause->count != ((to != NULL) ? 4u : 3u))        ||
         ( (to != NULL) &&
           ( (!d_desc_term_equal(to,
                                 me)) ||
             (!d_internal_min_stack_symbol(session,
                                           verb,
                                           "describe")) ) )  ||
         ( (!d_internal_min_stack_the_numbers(session,
                                              obj)) &&
           (to == NULL) ) )
    {
        return NULL;
    }

    return d_internal_min_stack_make(
        session,
        "clause",
        verb,
        d_internal_min_stack_make(session,
                                  "obj",
                                  d_internal_min_stack_the_numbers(session,
                                                                   obj)
                                      ? stack : obj,
                                  NULL,
                                  NULL),
        NULL);
}

/**
 * @brief A clause the stack takes as another, said plainly (DS112 A): what
 *        is left or remains (d_internal_min_stack_plain_left), what is asked
 *        of what it holds (d_internal_min_stack_plain_asked), and what is
 *        told or shown of it (d_internal_min_stack_plain_told).
 *
 * @param[in,out] _s       the stack in words, for its session.
 * @param[in]     _clause  the clause, its parts plain.
 * @return the clause it is, or `NULL` when it is none such.
 */
static const struct dj_desc_term*
d_internal_min_stack_plain_said(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause
)
{
    const struct dj_desc_term* said = d_internal_min_stack_plain_left(_s,
                                                                      _clause);

    // the first that takes it
    if (said == NULL)
    {
        said = d_internal_min_stack_plain_asked(_s,
                                                _clause);
    }

    return (said != NULL) ? said
                          : d_internal_min_stack_plain_told(_s,
                                                            _clause);
}

/**
 * @brief A pop told how many times, said as how many it pops (DS118 A): "pop
 *        3 times", "pop twice", "pop it twice", (obj (np number (num 3))); and
 *        "pop 2 numbers twice" four. A pop of something else told so is left
 *        as it was, for pop to refuse.
 *
 * @param[in,out] _s      the stack in words, for its session.
 * @param[in,out] _items  the clause's items, to be written over.
 * @param[in,out] _count  how many.
 * @return 1 when it changed, else 0.
 */
static int
d_internal_min_stack_plain_times(
    struct dj_min_stack_desc*   _s,
    const struct dj_desc_term** _items,
    size_t*                     _count
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* again = NULL;
    const struct dj_desc_term* clause = d_desc_term_list(session,
                                                         _items,
                                                         *_count);
    const struct dj_desc_term* what = d_internal_min_stack_role(session,
                                                                clause,
                                                                "obj");
    const struct dj_desc_term* num = d_desc_term_item(d_desc_term_part(session,
                                                                       what,
                                                                       "num"),
                                                      1);
    size_t                     times = 1u;
    size_t                     at = 0u;
    char                       text[64] = { 0 };

    // told no times, or no whole number of them; or a pop of a count not
    // whole, or of what is neither it nor the top
    if ( (d_internal_min_stack_times(session,
                                     clause,
                                     &times,
                                     &again) != 1) ||
         ( (what != NULL) &&
           ( (num != NULL) ? ( (num->kind != D_DESC_TERM_NUMBER)  ||
                               (num->number.exponent != 0)        ||
                               (num->number.digits < 1)           ||
                               (num->number.digits > 64) )
                           : ( (!d_internal_min_stack_is_top(_s,
                                                             what)) &&
                               (!d_desc_term_equal(what,
                                                   d_internal_min_stack_read(
                                                       session,
                                                       "(pronoun it)"))) ) ) ) )
    {
        return 0;
    }

    (void)snprintf(text,
                   sizeof(text),
                   "(obj (np number (num %lu)))",
                   (unsigned long)(times * ( (num != NULL)
                                                 ? (size_t)num->number.digits
                                                 : 1u )));

    // the count in place of the times, its object dropped
    for (size_t i = 2u; i < *_count; ++i)
    {
        if ( (_items[i] == again) ||
             (d_desc_term_is(session,
                             _items[i],
                             "obj")) )
        {
            continue;
        }

        _items[2u + at++] = _items[i];
    }

    _items[2u + at] = d_internal_min_stack_read(session,
                                                text);
    *_count         = 3u + at;

    return (_items[2u + at] != NULL);
}

/**
 * @brief A clause in its plain form (DS97 A): a pop's "off" alone dropped,
 *        and its "out" (DS112 A), "take the top off" a pop of the top; and
 *        "there is" a number asked as where the number is, "is there a 5 on
 *        the stack?" as "is 5 on the stack?".
 *
 * @param[in,out] _s       the stack in words, for its session.
 * @param[in]     _clause  the clause, its parts plain.
 * @param[in]     _items   its items, to be written over.
 * @param[in,out] _count   how many.
 * @return 1 when it changed, else 0.
 */
static int
d_internal_min_stack_plain_clause(
    struct dj_min_stack_desc*   _s,
    const struct dj_desc_term*  _clause,
    const struct dj_desc_term** _items,
    size_t*                     _count
)
{
    struct dj_desc* session = _s->session;
    const struct dj_desc_term* verb = d_desc_term_item(_clause,
                                                       1);
    size_t          kept = 2u;
    int             changed = 0;

    // only a clause
    if ( (!d_desc_term_is(session,
                          _clause,
                          "clause")) ||
         (*_count < 3u) )
    {
        return 0;
    }

    // "there is" a number: where it is
    if ( (d_internal_min_stack_symbol(session,
                                      verb,
                                      "exist"))  &&
         (d_desc_term_is(session,
                         _items[2],
                         "subj"))                &&
         (d_desc_term_item(_items[2],
                           1) != NULL)           &&
         ( (d_desc_term_item(_items[2],
                             1)->kind == D_DESC_TERM_NUMBER) ||
           (d_desc_term_is(session,
                           d_desc_term_item(_items[2],
                                            1),
                           "calc")) ) )
    {
        _items[1] = d_desc_term_symbol(session,
                                       "be");
        changed   = (_items[1] != NULL);
    }

    // a pop's "off" or "out" alone, the way a pop goes: dropped (DS112 A)
    for (size_t i = 2u;
         ( (d_internal_min_stack_symbol(session,
                                        verb,
                                        "pop")) &&
           (i < *_count) );
         ++i)
    {
        if ( ( (d_desc_term_is(session,
                               _items[i],
                               "off")) ||
               (d_desc_term_is(session,
                               _items[i],
                               "out")) ) &&
             (_items[i]->count == 1u) )
        {
            changed = 1;

            continue;
        }

        _items[kept++] = _items[i];
    }

    if (d_internal_min_stack_symbol(session,
                                    verb,
                                    "pop"))
    {
        *_count = kept;
    }

    // a pop told how many times: how many it pops (DS118 A)
    if ( (d_internal_min_stack_symbol(session,
                                      verb,
                                      "pop")) &&
         (d_internal_min_stack_plain_times(_s,
                                           _items,
                                           _count)) )
    {
        changed = 1;
    }

    return changed;
}

/**
 * @brief A term in the stack's plain form (DS97 A): its parts first, then a
 *        thing named by its value its value, the top a noun before another
 *        says the top, and a clause plain (d_internal_min_stack_plain_clause);
 *        a term too long to make again, as it is.
 *
 * @param[in,out] _s     the stack in words, for its session.
 * @param[in]     _term  the term, or `NULL`.
 * @return the plain term: the term itself where nothing changed, `NULL` only
 *         for `NULL`.
 */
static const struct dj_desc_term*
d_internal_min_stack_plain(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _term
)
{
    // filled before it is read
    const struct dj_desc_term* items[D_INTERNAL_MIN_STACK_PLAIN_ITEMS];
    const struct dj_desc_term* named = NULL;
    size_t                     count = 0u;
    int                        changed = 0;

    // a symbol, a number, or a list too long: as it is
    if ( (_term == NULL)                    ||
         (_term->kind != D_DESC_TERM_LIST)  ||
         (_term->count > D_INTERNAL_MIN_STACK_PLAIN_ITEMS) )
    {
        return _term;
    }

    // each item made plain
    for (count = 0u; count < _term->count; ++count)
    {
        items[count] = d_internal_min_stack_plain(_s,
                                                  _term->items[count]);
        changed     |= (items[count] != _term->items[count]);
    }

    const struct dj_desc_term* made = (!changed) ? _term
        : d_desc_term_list(_s->session,
                           items,
                           count);

    // a spent scratch: as it was
    if (made == NULL)
    {
        return _term;
    }

    named = d_internal_min_stack_named_value(_s->session,
                                             made);
    named = (named != NULL) ? named
        : d_internal_min_stack_named_top(_s,
                                         made);

    if (named != NULL)
    {
        return named;
    }

    // a clause's own
    if (d_internal_min_stack_plain_clause(_s,
                                          made,
                                          items,
                                          &count))
    {
        named = d_desc_term_list(_s->session,
                                 items,
                                 count);
    }

    const struct dj_desc_term* clause = (named != NULL) ? named : made;
    const struct dj_desc_term* said = d_internal_min_stack_plain_said(_s,
                                                                      clause);

    return (said != NULL) ? said : clause;
}

/**
 * @brief A command to tell, show or give the speaker something, or get or
 *        find it for them, as the stack takes it (DS97 A, DS117 A): "tell me
 *        X", "give me X", "show me X", "get me X", "find me X" what X is,
 *        said plainly as "what is X?" is ("tell me the size", the stack's
 *        size); "show me the stack" the stack shown. "tell me Q", a
 *        question, comes as the question Q, which the session hands on
 *        (DS110 C).
 *
 * @param[in,out] _s      the stack in words, for its session.
 * @param[in]     _plain  the command, in its plain form.
 * @param[in]     _verb   its verb: tell, show, give, get or find.
 * @param[in]     _obj    its object: (obj X).
 * @param[in]     _last   its last part: (to X), or (for X).
 * @return what the stack takes it as; the command itself where it is no such
 *         request or the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_min_stack_asked_me(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _plain,
    const struct dj_desc_term* _verb,
    const struct dj_desc_term* _obj,
    const struct dj_desc_term* _last
)
{
    struct dj_desc*              session = _s->session;
    const struct dj_desc_term*   me = NULL;

    me = d_internal_min_stack_read(session,
                                   "(pronoun I)");

    // tell me X, give me X, show me X, and get me X and find me X (DS117
    // A): what X is; the stack shown, shown
    if ( ( (!d_desc_term_is(session,
                            _last,
                            "to")) &&
           (!d_desc_term_is(session,
                            _last,
                            "for")) ) ||
         (!d_desc_term_equal(d_desc_term_item(_last,
                                              1),
                             me)) )
    {
        return _plain;
    }

    if ( (d_internal_min_stack_symbol(session,
                                      _verb,
                                      "show")) &&
         (d_internal_min_stack_is_it(_s,
                                     d_desc_term_item(_obj,
                                                      1))) )
    {
        return d_internal_min_stack_make(session,
                                         "command",
                                         d_internal_min_stack_make(session,
                                                                   "clause",
                                                                   _verb,
                                                                   _obj,
                                                                   NULL),
                                         NULL,
                                         NULL);
    }

    const struct dj_desc_term* what = d_internal_min_stack_make(
        session,
        "clause",
        d_desc_term_symbol(session,
                           "be"),
        d_internal_min_stack_make(session,
                                  "subj",
                                  d_desc_term_item(_obj,
                                                   1),
                                  NULL,
                                  NULL),
        d_internal_min_stack_read(session,
                                  "(comp (wh what))"));
    const struct dj_desc_term* said = (what == NULL) ? NULL
        : d_internal_min_stack_plain_said(_s,
                                          what);

    // what X is, said plainly as the stack takes it: "tell me the size",
    // the stack's size, as "what is the size?" is
    if (said != NULL)
    {
        what = said;
    }

    return (what == NULL) ? _plain
        : d_internal_min_stack_make(session,
                                    "question",
                                    what,
                                    NULL,
                                    NULL);
}

/**
 * @brief A meaning in the stack's plain form (DS97 A), its terms plain
 *        (d_internal_min_stack_plain); and a request to be told or shown a
 *        thing a question of what it is: "tell me the size of the stack",
 *        "give me its size", "show me the top", (obj X) (to (pronoun I)), is
 *        (question (clause be (subj X) (comp (wh what)))); "show me the stack"
 *        is "show the stack". "tell me how big the stack is" comes as the
 *        question it asks, which the session hands on (DS110 C).
 *
 * @param[in,out] _s        the stack in words, for its session.
 * @param[in]     _meaning  the meaning.
 * @return the plain meaning; the meaning itself where nothing changed or the
 *         scratch is spent.
 */
static const struct dj_desc_term*
d_internal_min_stack_plain_meaning(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _meaning
)
{
    struct dj_desc*              session = _s->session;
    static const char* const     verbs[] = { "tell", "show", "give", "get",
                                             "find", NULL };
    const struct dj_desc_term*   plain = d_internal_min_stack_plain(_s,
                                                                    _meaning);
    const struct dj_desc_term*   clause = d_desc_term_item(plain,
                                                           1);
    const struct dj_desc_term*   verb = d_desc_term_item(clause,
                                                         1);
    const struct dj_desc_term*   obj = d_desc_term_item(clause,
                                                        2);
    const struct dj_desc_term*   last = d_desc_term_item(clause,
                                                         3);

    // a command, told, shown or given, of two parts
    if ( (!d_desc_term_is(session,
                          plain,
                          "command"))           ||
         (plain->count != 2u)                   ||
         (!d_desc_term_is(session,
                          clause,
                          "clause"))            ||
         (clause->count != 4u)                  ||
         (verb == NULL)                         ||
         (verb->kind != D_DESC_TERM_SYMBOL)     ||
         (!d_internal_min_stack_one_of(d_desc_symbol_text(session,
                                                          verb->symbol),
                                       verbs))  ||
         (!d_desc_term_is(session,
                          obj,
                          "obj"))               ||
         (obj->count != 2u)                     ||
         (last == NULL)                         ||
         (last->kind != D_DESC_TERM_LIST)       ||
         (last->count != 2u) )
    {
        return plain;
    }

    return d_internal_min_stack_asked_me(_s,
                                         plain,
                                         verb,
                                         obj,
                                         last);
}

/**
 * @brief A complement asked of the top as the stack answers it (DS114 A): a
 *        number or a sum, "is the top 5?", as equal to it, (rel = 5), as "is
 *        the top equal to 5?" asks; any other as it is.
 *
 * @param[in,out] _s     the stack in words.
 * @param[in]     _subj  the question's subject, or `NULL`.
 * @param[in]     _comp  its complement, or `NULL`.
 * @return the complement.
 */
static const struct dj_desc_term*
d_internal_min_stack_equal(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _subj,
    const struct dj_desc_term* _comp
)
{
    const struct dj_desc_term* equal = NULL;

    // the top, and a number or a sum
    if ( (_subj == NULL)                        ||
         (_comp == NULL)                        ||
         (!d_internal_min_stack_is_top(_s,
                                       _subj))  ||
         ( (_comp->kind != D_DESC_TERM_NUMBER) &&
           (!d_desc_calc_is(_s->session,
                            _comp)) ) )
    {
        return _comp;
    }

    equal = d_internal_min_stack_make(_s->session,
                                      "rel",
                                      d_desc_term_symbol(_s->session,
                                                         "="),
                                      _comp,
                                      NULL);

    return (equal != NULL) ? equal : _comp;
}

/**
 * @brief A question's clause answered: is the stack empty (or not); else, as
 *        d_internal_min_stack_answer answers it.
 *
 * @note "not" is asked only of emptiness; any other question with it, and
 *       any question the stack does not answer, is refused as can-say.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the clause.
 * @param[in]     _dry     0 to answer, else to check it.
 * @param[out]    _reply   the answer, or why it is refused.
 * @return D_DESC_OK or D_DESC_REFUSED.
 */
static int
d_internal_min_stack_question(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*              session = _s->session;
    const struct dj_desc_term*   answer = NULL;

    // a question that says more than it asks is refused
    if (d_internal_min_stack_asked(_s,
                                   _clause,
                                   _reply) != 0)
    {
        return D_DESC_REFUSED;
    }

    const struct dj_desc_term* subj = d_internal_min_stack_role(session,
                                                                _clause,
                                                                "subj");
    const struct dj_desc_term* on = d_internal_min_stack_role(session,
                                                              _clause,
                                                              "on");
    const struct dj_desc_term* in = d_internal_min_stack_role(session,
                                                              _clause,
                                                              "in");
    const struct dj_desc_term* at = d_internal_min_stack_role(session,
                                                              _clause,
                                                              "at");
    const struct dj_desc_term* comp =
        d_internal_min_stack_equal(_s,
                                   subj,
                                   d_internal_min_stack_role(session,
                                                             _clause,
                                                             "comp"));
    const int negated = (d_desc_term_part(session,
                                          _clause,
                                          "not") != NULL);

    // where it asks: on, or in the stack and nothing else (DS90 A), or at
    // the top (DS98 A); in anything else, at anything but the top, or two of
    // them, is refused below, as can-say
    const struct dj_desc_term* where = (on != NULL) ? on
                                     : (in != NULL) ? in
                                                    : at;
    const int placed = !( ( (in != NULL) &&
                            ( (on != NULL) ||
                              (!d_internal_min_stack_is_it(_s,
                                                           in)) ) ) ||
                          ( (at != NULL) &&
                            ( (on != NULL)  ||
                              (in != NULL)  ||
                              (!d_internal_min_stack_is_top(_s,
                                                            at)) ) ) );

    // is the stack empty? is it not empty? is it non-empty?
    if (d_internal_min_stack_asks_empty(_s,
                                        subj,
                                        comp))
    {
        answer = d_internal_min_stack_emptiness(_s,
                                                comp,
                                                negated);
    }
    // is the top greater than 5? between 1 and 9? (DS64 A)
    else if ( (!negated)       &&
              (where == NULL)  &&
              (d_internal_min_stack_asks_relation(_s,
                                                  subj,
                                                  comp)) )
    {
        return d_internal_min_stack_relation(_s,
                                             subj,
                                             comp,
                                             _dry,
                                             _reply);
    }
    // the rest asks nothing with "not": refused below, as can-say. A count
    // first: does it hold more than 3 numbers? (DS114 A)
    else if ( (!negated) &&
              (placed) )
    {
        answer = d_internal_min_stack_answer_counted(_s,
                                                     _clause,
                                                     subj,
                                                     where,
                                                     comp);
    }

    if (answer == NULL)
    {
        return d_internal_min_stack_no(_s,
                                       _reply,
                                       _clause,
                                       NULL,
                                       D_INTERNAL_MIN_STACK_SAY_CAN_SAY);
    }

    if (!_dry)
    {
        d_internal_min_stack_say(_reply,
                                 answer);
    }

    return D_DESC_OK;
}

/**
 * @brief The answer said in a reply, yes or no (DS114 A): (statement CLAUSE
 *        (yes)), (statement CLAUSE (no)).
 *
 * @param[in] _session  the session.
 * @param[in] _answer   the answer, or `NULL`.
 * @return 1 for yes, 0 for no, -1 for neither.
 */
static int
d_internal_min_stack_yes(
    struct dj_desc*            _session,
    const struct dj_desc_term* _answer
)
{
    // each part of the statement, for its yes or its no
    for (size_t i = 1;
         ( (_answer != NULL)                    &&
           (_answer->kind == D_DESC_TERM_LIST)  &&
           (i < _answer->count) );
         ++i)
    {
        if (d_desc_term_is(_session,
                           _answer->items[i],
                           "yes"))
        {
            return 1;
        }

        if (d_desc_term_is(_session,
                           _answer->items[i],
                           "no"))
        {
            return 0;
        }
    }

    return -1;
}

/**
 * @brief The place of a question's subject or complement that is one of
 *        several.
 *
 * @param[in] _session  the session of the stack in words.
 * @param[in] _clause   the question's clause.
 * @return its place among the clause's items; 0 when neither is.
 */
static
size_t
d_internal_min_stack_or_place(
    struct dj_desc*            _session,
    const struct dj_desc_term* _clause
)
{
    for (size_t i = 2u; i < _clause->count; ++i)
    {
        if ( ( (d_desc_term_is(_session,
                               _clause->items[i],
                               "subj")) ||
               (d_desc_term_is(_session,
                               _clause->items[i],
                               "comp")) ) &&
             (d_desc_term_is(_session,
                             d_desc_term_item(_clause->items[i],
                                              1),
                             "or")) )
        {
            return i;
        }
    }

    return 0u;
}

/**
 * @brief A question that asks of one of several (DS114 A): "is the top 5 or
 *        6?", "is 5 or 6 on the stack?", its subject or its complement (or 5
 *        6); asked of each in turn, yes where one holds, said as that one's
 *        answer, else each one's answer; any other question as
 *        d_internal_min_stack_question answers it.
 *
 * @param[in,out] _s       the stack in words.
 * @param[in]     _clause  the question's clause.
 * @param[in]     _dry     0 to answer it, else to check it.
 * @param[out]    _reply   the answer, or why it is refused.
 * @return as d_internal_min_stack_question.
 */
static int
d_internal_min_stack_question_or(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _clause,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*            session = _s->session;
    // filled before it is read
    const struct dj_desc_term* items[D_INTERNAL_MIN_STACK_PLAIN_ITEMS];
    struct dj_desc_reply       each;  // filled before it is read
    struct dj_desc_reply       noes;  // filled before it is read
    // its subject or complement of one of several
    const size_t               at = d_internal_min_stack_or_place(session,
                                                                  _clause);

    // none, or one too long to ask of each: as any question is answered
    if ( (at == 0u) ||
         (_clause->count > D_INTERNAL_MIN_STACK_PLAIN_ITEMS) )
    {
        return d_internal_min_stack_question(_s,
                                             _clause,
                                             _dry,
                                             _reply);
    }

    const struct dj_desc_term* part = _clause->items[at];
    const struct dj_desc_term* ones = d_desc_term_item(part,
                                                       1);

    memset(&noes,
           0,
           sizeof(noes));
    // the clause's items; the one with "or" is changed for each choice
    for (size_t k = 0u; k < _clause->count; ++k)
    {
        items[k] = _clause->items[k];
    }

    // each one: the question asked of it
    for (size_t k = 1; k < ones->count; ++k)
    {
        memset(&each,
               0,
               sizeof(each));
        items[at] = d_internal_min_stack_make(
                        session,
                        d_desc_symbol_text(session,
                                           part->items[0]->symbol),
                        ones->items[k],
                        NULL,
                        NULL);

        const int r = (items[at] == NULL) ? D_DESC_NO_MEMORY
            : d_internal_min_stack_question(_s,
                                            d_desc_term_list(session,
                                                             items,
                                                             _clause->count),
                                            0,
                                            &each);

        // refused, or no yes or no: as the stack says
        if ( (r != D_DESC_OK)    ||
             (each.count == 0u)  ||
             (d_internal_min_stack_yes(session,
                                       each.say[0]) < 0) )
        {
            *_reply = each;

            return r;
        }

        // one holds: its answer
        if (d_internal_min_stack_yes(session,
                                     each.say[0]) == 1)
        {
            *_reply = (_dry) ? *_reply : each;

            return D_DESC_OK;
        }

        d_internal_min_stack_say(&noes,
                                 each.say[0]);
    }

    // none holds: each one's answer
    if (!_dry)
    {
        *_reply = noes;
    }

    return D_DESC_OK;
}

/**
 * @brief A command said with a condition (DS114 A): "if the stack is empty,
 *        push 1", (if C X); "unless the stack is empty, pop", (unless C X);
 *        and "when ...", (when C X), taken as "if", now, as the stack keeps
 *        no rules. C is asked as the question it is; X, a command or a
 *        sequence, is done where it holds, or for unless where it does not;
 *        else its answer is said, and "I did nothing.", as for an answer
 *        that is neither yes nor no ("The stack is empty.").
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _what   the condition and its command.
 * @param[in]     _dry    0 to do it, else to check it.
 * @param[out]    _reply  what is said back, or why it is refused.
 * @return D_DESC_OK, D_DESC_REFUSED where the stack cannot tell whether C
 *         holds or will not do X, D_DESC_NOT_MINE where X is not its own, or
 *         D_DESC_NO_MEMORY.
 */
static int
d_internal_min_stack_condition(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _what,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* given = d_desc_term_item(_what,
                                                        1);
    const struct dj_desc_term* then = d_desc_term_item(_what,
                                                       2);
    const int                  unless = d_desc_term_is(session,
                                                       _what,
                                                       "unless");
    struct dj_desc_reply       asked;  // filled before it is read

    // a condition and what to do, no more
    if ( (_what->count != 3u)         ||
         (!d_desc_term_is(session,
                          given,
                          "clause"))  ||
         ( (!d_desc_term_is(session,
                            then,
                            "clause")) &&
           (!d_desc_term_is(session,
                            then,
                            "and")) ) )
    {
        return D_DESC_NOT_MINE;
    }

    memset(&asked,
           0,
           sizeof(asked));
    memset(_reply,
           0,
           sizeof(*_reply));

    // what it says to do, said as the stack does it, or not its own
    const int mine  = d_desc_term_is(session,
                                     then,
                                     "and")
        ? d_internal_min_stack_order(_s,
                                     then,
                                     _reply)
        : d_internal_min_stack_command(_s,
                                       then,
                                       2,
                                       _reply);
    const int r     = (mine != D_DESC_OK) ? mine
        : d_internal_min_stack_question_or(_s,
                                           given,
                                           0,
                                           &asked);
    const int holds = (r == D_DESC_OK)
        ? d_internal_min_stack_yes(session,
                                   (asked.count != 0u) ? asked.say[0] : NULL)
        : -1;

    // its command not the stack's, or whether it holds the stack cannot
    // tell: why
    if (r != D_DESC_OK)
    {
        *_reply = (mine != D_DESC_OK) ? *_reply : asked;

        return r;
    }

    // it holds, or for unless it does not: done; an answer neither yes nor
    // no ("The stack is empty."), as one that does not hold
    if ( (holds >= 0) &&
         (holds != unless) )
    {
        return d_desc_term_is(session,
                              then,
                              "and")
                   ? d_internal_min_stack_sequence(_s,
                                                   then,
                                                   _dry,
                                                   _reply)
                   : d_internal_min_stack_command(_s,
                                                  then,
                                                  _dry,
                                                  _reply);
    }

    // asked only: the count as it is
    if (_dry)
    {
        _s->then = _s->count;

        return D_DESC_OK;
    }

    // its answer, and "I did nothing."
    *_reply = asked;
    d_internal_min_stack_say(
        _reply,
        d_internal_min_stack_read(session,
                                  "(statement (clause do (subj (pronoun I)) "
                                  "(obj (pronoun nothing)) (tense past)))"));

    return D_DESC_OK;
}

/**
 * @brief A command not to do a thing (DS114 A): "do not pop", "never push
 *        5", (not X), where X is the stack's: refused, as the stack keeps no
 *        rules and does what it is told; another's is not its own.
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _not    the command's (not X).
 * @param[out]    _reply  why it is refused.
 * @return D_DESC_REFUSED, or D_DESC_NOT_MINE.
 */
static int
d_internal_min_stack_not_told(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _not,
    struct dj_desc_reply*      _reply
)
{
    struct dj_desc_reply       trial;  // filled before it is read
    const struct dj_desc_term* what = d_desc_term_item(_not,
                                                       1);

    memset(&trial,
           0,
           sizeof(trial));

    // another's command, or none: not the stack's
    if ( (!d_desc_term_is(_s->session,
                          what,
                          "clause")) ||
         (d_internal_min_stack_command(_s,
                                       what,
                                       2,
                                       &trial) == D_DESC_NOT_MINE) )
    {
        return D_DESC_NOT_MINE;
    }

    return d_internal_min_stack_no(_s,
                                   _reply,
                                   _not,
                                   NULL,
                                   D_INTERNAL_MIN_STACK_SAY_NO_RULE);
}


//==============================================================================
// 6.  THE RECEIVER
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
 * @brief Whether a command is more than one clause: commands one after the
 *        other, (and C1 C2 ...); one with a condition, (if C X), (unless C
 *        X), (when C X); or one not to do a thing, (not X) (DS114 A).
 *
 * @param[in] _s     the stack in words.
 * @param[in] _what  the command's term.
 * @return 1 when it is, else 0.
 */
static int
d_internal_min_stack_whole(
    const struct dj_min_stack_desc* _s,
    const struct dj_desc_term*      _what
)
{
    static const char* const heads[] = { "and", "if", "unless", "when", "not",
                                         NULL };
    const struct dj_desc_term* head = d_desc_term_item(_what,
                                                       0);

    return ( (_what != NULL)                     &&
             (_what->kind == D_DESC_TERM_LIST)   &&
             (head != NULL)                      &&
             (head->kind == D_DESC_TERM_SYMBOL)  &&
             (d_internal_min_stack_one_of(d_desc_symbol_text(_s->session,
                                                             head->symbol),
                                          heads)) );
}

/**
 * @brief A command of more than one clause done (d_internal_min_stack_whole):
 *        a sequence (d_internal_min_stack_sequence), a condition
 *        (d_internal_min_stack_condition), or one not to do a thing
 *        (d_internal_min_stack_not_told).
 *
 * @param[in,out] _s      the stack in words.
 * @param[in]     _what   the command's term.
 * @param[in]     _dry    0 to do it, else to check it.
 * @param[out]    _reply  what is said back, or why it is refused.
 * @return as each does.
 */
static int
d_internal_min_stack_told(
    struct dj_min_stack_desc*  _s,
    const struct dj_desc_term* _what,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    // commands one after the other: (command (and C1 C2 ...))
    if (d_desc_term_is(_s->session,
                       _what,
                       "and"))
    {
        return d_internal_min_stack_sequence(_s,
                                             _what,
                                             _dry,
                                             _reply);
    }

    // not to do a thing
    if (d_desc_term_is(_s->session,
                       _what,
                       "not"))
    {
        return d_internal_min_stack_not_told(_s,
                                             _what,
                                             _reply);
    }

    return d_internal_min_stack_condition(_s,
                                          _what,
                                          _dry,
                                          _reply);
}

/**
 * @brief What the stack hears, as its receiver takes it
 *        (d_internal_min_stack_accept): a sequence of commands first; then a
 *        meaning that is no clause is another receiver's. Naming the stack
 *        comes before the check for unknown words, as its name is one; then a
 *        command or a question.
 *
 * @param[in,out] _context  the stack in words.
 * @param[in,out] _session  the session.
 * @param[in]     _meaning  the meaning read.
 * @param[in]     _dry      as the receiver's.
 * @param[out]    _reply    what is said back, or why it is refused.
 * @return as the receiver's.
 */
static int
d_internal_min_stack_heard(
    void*                      _context,
    struct dj_desc*            _session,
    const struct dj_desc_term* _meaning,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_min_stack_desc*    s = (struct dj_min_stack_desc*)_context;
    const struct dj_desc_term*   clause = NULL;
    const struct dj_desc_term* unknown = NULL;

    // another session's reading is not the stack's
    if ( (s == NULL) ||
         (_session != s->session) )
    {
        return D_DESC_NOT_MINE;
    }

    // in the stack's plain form (DS97 A)
    _meaning = d_internal_min_stack_plain_meaning(s,
                                                  _meaning);
    clause   = d_desc_term_item(_meaning,
                                1);

    // commands one after the other, a command with a condition, or one
    // not to do a thing (DS114 A)
    if ( (d_desc_term_is(_session,
                         _meaning,
                         "command")) &&
         (d_internal_min_stack_whole(s,
                                     clause)) )
    {
        return d_internal_min_stack_told(s,
                                         clause,
                                         _dry,
                                         _reply);
    }

    if (!d_desc_term_is(_session,
                        clause,
                        "clause"))
    {
        return D_DESC_NOT_MINE;
    }

    // naming the stack, whose name is a word no lexicon has yet
    if ( (d_desc_term_is(_session,
                         _meaning,
                         "command")) &&
         (d_internal_min_stack_symbol(_session,
                                      d_desc_term_item(clause,
                                                       1),
                                      "call")) )
    {
        return d_internal_min_stack_call(s,
                                         clause,
                                         _dry,
                                         _reply);
    }

    // a word no lexicon had: say which, so a near one can be suggested
    unknown = d_internal_min_stack_new_word(_meaning);

    // a word no lexicon had is asked about
    if (unknown != NULL)
    {
        return d_internal_min_stack_unknown(_session,
                                            _reply,
                                            unknown);
    }

    // a command
    if (d_desc_term_is(_session,
                       _meaning,
                       "command"))
    {
        return d_internal_min_stack_command(s,
                                            clause,
                                            _dry,
                                            _reply);
    }

    // a question, of one of several too (DS114 A)
    if (d_desc_term_is(_session,
                       _meaning,
                       "question"))
    {
        return d_internal_min_stack_question_or(s,
                                                clause,
                                                _dry,
                                                _reply);
    }

    return d_internal_min_stack_no(s,
                                   _reply,
                                   _meaning,
                                   NULL,
                                   D_INTERNAL_MIN_STACK_SAY_TELL_ME);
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
    const struct dj_desc_term* _meaning,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_min_stack_desc* s   = (struct dj_min_stack_desc*)_context;
    struct dj_desc_number*    was = NULL;
    struct dj_desc_number*    now = NULL;
    size_t                    had = 0u;
    size_t                    has = 0u;

    // a check, what is no command, or another session's: as it is heard
    if ( (s == NULL)               ||
         (_session != s->session)  ||
         (_dry != 0)               ||
         (!d_desc_term_is(_session,
                          _meaning,
                          "command")) )
    {
        return d_internal_min_stack_heard(_context,
                                          _session,
                                          _meaning,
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

    const int heard = d_internal_min_stack_heard(_context,
                                                 _session,
                                                 _meaning,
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
