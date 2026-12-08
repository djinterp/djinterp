/*******************************************************************************
* djinterp [c][container]                                       min_stack_desc.c
*
*   min_stack in words: the receiver. It reads desc's intermediate form, not
* English: a command is (command (clause push (obj ...))), a question (question
* (clause be (subj ...) ...)), and whatever words said them. Each reply is built
* as a term and written by desc, and its refusals' help is data
* (min_stack_desc_data.c, made from res/desc/<tag>/container.stack.*), so
* this file holds no sentence of any language. Its name is a live word: the
* stack's lexicon reads it from here, through a source, as it stands.
*
*
* path:      /src/djinterp/c/container/stack/min_stack_desc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.07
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


//==============================================================================
// 1.  THE STACK AND ITS WORDS
//==============================================================================

// the longest name the stack takes
#define D_INTERNAL_MIN_STACK_NAME 64u

struct dj_min_stack_desc
{
    struct dj_desc*                            session;
    // its pack in the session's language (desc_pack.h), which a second stack
    // in the session shares, and what it says, by its sentences' constants
    struct dj_desc_pack*                       pack;
    const char*                                says[D_INTERNAL_MIN_STACK_SAYS];
    struct dj_min_stack*                       stack;
    // its live words, its name while it has one, a lexicon of its own
    struct dj_desc_lexicon*                    words;
    struct dj_desc_receiver                    receiver;
    size_t                                     count;
    // how many a dry run would leave on the stack: what a command in a
    // sequence is checked against (d_internal_min_stack_sequence)
    size_t                                     then;
    // its name, as a word its lexicon reads live: a name whose sense is
    // the stack, so "todo" means (name stack) as "the stack" means (np stack)
    char                                       name[D_INTERNAL_MIN_STACK_NAME];
    struct dj_desc_entry                       named;
    struct dj_desc_source                      source;
};

// the stack's live words: its name, while it has one
static const struct dj_desc_entry*
d_internal_min_stack_source_entry(
    void*  _context,
    size_t _index
)
{
    const struct dj_min_stack_desc* s =
        (const struct dj_min_stack_desc*)_context;

    return ( (_index == 0u) && (s->name[0] != '\0') ) ? &s->named : NULL;
}

/*
d_internal_min_stack_take
  The top of a min_stack, removed from it; NULL when it is empty. The
binding pushes copies it allocated, never NULL, so NULL means empty.
*/
static void*
d_internal_min_stack_take(
    struct dj_min_stack* _stack
)
{
    void* value = NULL;

    if (d_container_failed(d_min_stack_pop(_stack, &value)))
    {
        return NULL;
    }

    return value;
}

/*
d_internal_min_stack_put
  Pushes a value onto a min_stack; 0 when it is pushed, -1 when it is not.
*/
static int
d_internal_min_stack_put(
    struct dj_min_stack* _stack,
    void*                _value
)
{
    void* pushed = NULL;

    return d_container_failed(d_min_stack_push(_stack, _value, &pushed))
               ? -1 : 0;
}

static int d_internal_min_stack_accept(void*                        _context,
                                       struct dj_desc*              _session,
                                       const struct dj_desc_term*   _meaning,
                                       int                          _dry,
                                       struct dj_desc_reply*        _reply);

static const struct dj_internal_min_stack_tongue*
d_internal_min_stack_tongue(
    const char* _tag
)
{
    const struct dj_internal_min_stack_tongue* t;
    size_t                                     primary;

    for (t = d_internal_min_stack_tongues; t->tag != NULL; ++t)
    {
        if (strcmp(t->tag, _tag) == 0)
        {
            return t;
        }
    }

    for (primary = 0; (_tag[primary] != '\0') && (_tag[primary] != '-');
         ++primary)
    {
    }

    for (t = d_internal_min_stack_tongues; t->tag != NULL; ++t)
    {
        if ( (strlen(t->tag) == primary) &&
             (strncmp(t->tag, _tag, primary) == 0) )
        {
            return t;
        }
    }

    return NULL;
}

// lines joined, each ended by a newline, in malloc's memory: the pack's
// text; NULL with no memory
static char*
d_internal_min_stack_join(
    const char* const*   _lines,
    size_t*              _size
)
{
    char*  text;
    size_t total = 0;
    size_t n;
    size_t i;

    for (i = 0; _lines[i] != NULL; ++i)
    {
        total += strlen(_lines[i]) + 1u;
    }

    text = (char*)malloc(total + 1u);

    if (text == NULL)
    {
        return NULL;
    }

    for (total = 0, i = 0; _lines[i] != NULL; ++i)
    {
        n = strlen(_lines[i]);
        memcpy(text + total, _lines[i], n);
        total          += n;
        text[total++]   = '\n';
    }

    text[total] = '\0';
    *_size      = total;

    return text;
}

/*
d_internal_min_stack_load
  The stack's pack in its session's language, loaded as the program's own
(it is compiled in, made by scripts/gen_desc.py from the files desc's gates
hold to their specs), or shared with a stack loaded before; and each of its
sentences found by its key. 0, or -1 when its language has no pack, the
pack does not load, or it lacks a sentence.
*/
static int
d_internal_min_stack_load(
    struct dj_min_stack_desc* _s
)
{
    const struct dj_internal_min_stack_tongue*   tongue;
    char*                                        text;
    size_t                                       size = 0;
    size_t                                       i;
    int                                          status;

    // the session's language, or no words to speak with: its tag, else its
    // primary subtag's ("en-GB" speaks as "en"), as BCP 47's lookup goes
    tongue = d_internal_min_stack_tongue(d_desc_language(_s->session)->tag);
    text   = (tongue != NULL) ? d_internal_min_stack_join(tongue->pack, &size)
                              : NULL;

    if (text == NULL)
    {
        return -1;
    }

    status = d_desc_pack_load(_s->session, text, size, D_DESC_PACK_TRUSTED,
                              NULL, &_s->pack, NULL, 0u);
    free(text);

    for (i = 0; (status == D_DESC_OK) && (i < D_INTERNAL_MIN_STACK_SAYS); ++i)
    {
        _s->says[i] = d_desc_pack_say(_s->pack, d_internal_min_stack_keys[i]);
        status      = (_s->says[i] != NULL) ? D_DESC_OK : D_DESC_BAD_TEXT;
    }

    return (status == D_DESC_OK) ? 0 : -1;
}

struct dj_min_stack_desc*
d_min_stack_desc_new(
    struct dj_desc* _session
)
{
    struct dj_min_stack_desc* s;

    if ( (_session == NULL) || (d_desc_language(_session) == NULL) )
    {
        return NULL;
    }

    s = (struct dj_min_stack_desc*)malloc(sizeof(*s));

    if (s == NULL)
    {
        return NULL;
    }

    memset(s, 0, sizeof(*s));
    s->session = _session;
    s->stack   = NULL;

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

    if ( (s->stack == NULL) || (s->words == NULL) ||
         (d_internal_min_stack_load(s) != 0) ||
         (d_desc_use(_session, s->words) != D_DESC_OK) )
    {
        d_min_stack_desc_free(s);

        return NULL;
    }

    d_desc_lexicon_source(s->words, &s->source);
    s->receiver.name    = "stack";
    s->receiver.context = s;
    s->receiver.accept  = d_internal_min_stack_accept;
    s->receiver.domain  = "container.stack";

    return s;
}

void
d_min_stack_desc_free(
    struct dj_min_stack_desc* _stack
)
{
    void* value;

    if (_stack == NULL)
    {
        return;
    }

    for (value = d_internal_min_stack_take(_stack->stack); value != NULL;
         value = d_internal_min_stack_take(_stack->stack))
    {
        free(value);
    }

    // its words out of the session, then its hold on the pack
    (void)d_desc_unuse(_stack->session, _stack->words);

    if (_stack->pack != NULL)
    {
        (void)d_desc_pack_unload(_stack->session, _stack->pack);
    }

    d_min_stack_free(_stack->stack);
    d_desc_lexicon_free(_stack->words);
    free(_stack);

    return;
}

const struct dj_desc_receiver*
d_min_stack_desc_receiver(
    const struct dj_min_stack_desc* _stack
)
{
    return (_stack != NULL) ? &_stack->receiver : NULL;
}

struct dj_min_stack*
d_min_stack_desc_stack(
    struct dj_min_stack_desc* _stack
)
{
    return (_stack != NULL) ? _stack->stack : NULL;
}

size_t
d_min_stack_desc_count(
    const struct dj_min_stack_desc* _stack
)
{
    return (_stack != NULL) ? _stack->count : 0u;
}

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

static const struct dj_desc_term*
d_internal_min_stack_read(
    struct dj_desc*   _session,
    const char*       _text
)
{
    return d_desc_term_read(_session, _text, strlen(_text));
}

static const struct dj_desc_term*
d_internal_min_stack_list(
    struct dj_desc*              _session,
    const struct dj_desc_term*   _a,
    const struct dj_desc_term* _b,
    const struct dj_desc_term* _c,
    const struct dj_desc_term* _d
)
{
    const struct dj_desc_term*   items[4];
    size_t                       n = 0;

    items[n++] = _a;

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

    return d_desc_term_list(_session, items, n);
}

// (head a), (head a b), ...
static const struct dj_desc_term*
d_internal_min_stack_make(
    struct dj_desc*              _session,
    const char*                  _head,
    const struct dj_desc_term*   _a,
    const struct dj_desc_term* _b,
    const struct dj_desc_term* _c
)
{
    return d_internal_min_stack_list(_session,
                                     d_desc_term_symbol(_session, _head),
                                     _a, _b, _c);
}

static int
d_internal_min_stack_symbol(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _term,
    const char*                  _name
)
{
    return ( (_term != NULL) && (_term->kind == D_DESC_TERM_SYMBOL) &&
             (strcmp(d_desc_symbol_text(_session, _term->symbol), _name) ==
              0) ) ? 1 : 0;
}

// (np NOUN ...), for one of the nouns given
static int
d_internal_min_stack_np(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _term,
    const char*                  _noun,
    const char*                  _or
)
{
    return ( d_desc_term_is(_session, _term, "np") &&
             ( d_internal_min_stack_symbol(_session,
                                           d_desc_term_item(_term, 1),
                                           _noun) ||
               ( (_or != NULL) &&
                 d_internal_min_stack_symbol(_session,
                                             d_desc_term_item(_term, 1),
                                             _or) ) ) ) ? 1 : 0;
}

// a role's value: (obj X) -> X
static const struct dj_desc_term*
d_internal_min_stack_role(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _clause,
    const char*                  _role
)
{
    return d_desc_term_item(d_desc_term_part(_session, _clause, _role), 1);
}

// a part's name: (obj X) is "obj", a symbol its own text; "" for any other
static const char*
d_internal_min_stack_part_name(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _part
)
{
    const struct dj_desc_term* head = _part;

    if ( (_part != NULL) && (_part->kind == D_DESC_TERM_LIST) )
    {
        head = d_desc_term_item(_part, 0);
    }

    return ( (head != NULL) && (head->kind == D_DESC_TERM_SYMBOL) )
               ? d_desc_symbol_text(_session, head->symbol)
               : "";
}

// whether _name is one of _names (NULL-ended)
static int
d_internal_min_stack_one_of(
    const char*        _name,
    const char* const* _names
)
{
    size_t i;

    for (i = 0; _names[i] != NULL; ++i)
    {
        if (strcmp(_name, _names[i]) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/*
d_internal_min_stack_other
  M2: the first part of _term, from its item _from, whose name _names does
not hold, or whose word, for (adv WORD), (det WORD) and (freq WORD), _words
does not hold (NULL: no such part is taken); NULL when there is none.
*/
static const struct dj_desc_term*
d_internal_min_stack_other(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _term,
    size_t                       _from,
    const char* const*           _names,
    const char* const*           _words
)
{
    const struct dj_desc_term*   part;
    const char*                  name;
    size_t                       i;

    for (i = _from; (_term != NULL) && (_term->kind == D_DESC_TERM_LIST) &&
                    (i < _term->count); ++i)
    {
        part = _term->items[i];
        name = d_internal_min_stack_part_name(_session, part);

        if (!d_internal_min_stack_one_of(name, _names))
        {
            return part;
        }

        if ( ( (strcmp(name, "adv") == 0) || (strcmp(name, "det") == 0) ||
               (strcmp(name, "freq") == 0) ) &&
             ( (_words == NULL) ||
               !d_internal_min_stack_one_of(
                   d_internal_min_stack_part_name(
                       _session, d_desc_term_item(part, 1)),
                   _words) ) )
        {
            return part;
        }
    }

    return NULL;
}

static const struct dj_desc_term*
d_internal_min_stack_new_word(
    const struct dj_desc_term* _term
)
{
    const struct dj_desc_term*   found;
    size_t                       i;

    if ( (_term != NULL) && (_term->kind == D_DESC_TERM_SYMBOL) &&
         (_term->flags & D_DESC_TERM_FLAG_NEW) )
    {
        return _term;
    }

    for (i = 0; (_term != NULL) && (_term->kind == D_DESC_TERM_LIST) &&
                (i < _term->count); ++i)
    {
        found = d_internal_min_stack_new_word(_term->items[i]);

        if (found != NULL)
        {
            return found;
        }
    }

    return NULL;
}

static int
d_internal_min_stack_refuse(
    struct dj_desc*              _session,
    struct dj_desc_reply*        _reply,
    const struct dj_desc_term*   _about,
    const struct dj_desc_term*   _said,
    const char*                  _text
)
{
    size_t n = 0;

    _reply->about = _about;

    if (_said != NULL)
    {
        n = d_desc_say(_session, _said, NULL, _reply->why,
                       sizeof(_reply->why));
    }

    if ( (_text != NULL) && (n + 1u < sizeof(_reply->why)) )
    {
        snprintf(_reply->why + n, sizeof(_reply->why) - n, "%s%s",
                 (n != 0u) ? " " : "", _text);
    }

    return D_DESC_REFUSED;
}

// d_internal_min_stack_no
//   function: a refusal in the stack's tongue, after what _said says.
static int
d_internal_min_stack_no(
    const struct dj_min_stack_desc*   _s,
    struct dj_desc_reply*             _reply,
    const struct dj_desc_term*        _about,
    const struct dj_desc_term*        _said,
    unsigned                          _says
)
{
    return d_internal_min_stack_refuse(_s->session, _reply, _about, _said,
                                       _s->says[_says]);
}

static void
d_internal_min_stack_say(
    struct dj_desc_reply*        _reply,
    const struct dj_desc_term*   _term
)
{
    if ( (_term != NULL) && (_reply->count < D_DESC_REPLY_TERMS) )
    {
        _reply->say[_reply->count++] = _term;
    }

    return;
}


//==============================================================================
// 3.  WHAT THE STACK HOLDS, IN TERMS
//==============================================================================

static const struct dj_desc_term*
d_internal_min_stack_value(
    struct dj_min_stack_desc*    _s,
    const struct dj_linked_node* _node
)
{
    return d_desc_term_number(_s->session,
                              (const struct dj_desc_number*)_node->value);
}

// (clause be (subj TOP) (on (np top))), or the stack is empty
static const struct dj_desc_term*
d_internal_min_stack_top(
    struct dj_min_stack_desc* _s
)
{
    if (_s->count == 0u)
    {
        return d_internal_min_stack_read(_s->session,
                                         "(clause be (subj (np stack (det "
                                         "the))) (comp (adj empty)))");
    }

    return d_internal_min_stack_list(
               _s->session, d_desc_term_symbol(_s->session, "clause"),
               d_desc_term_symbol(_s->session, "be"),
               d_internal_min_stack_make(_s->session, "subj",
                                         d_internal_min_stack_value(
                                             _s, _s->stack->top),
                                         NULL, NULL),
               d_internal_min_stack_read(_s->session, "(on (np top))"));
}

// (num N): the count
static const struct dj_desc_term*
d_internal_min_stack_counted(
    struct dj_min_stack_desc*   _s,
    size_t                      _count
)
{
    return d_internal_min_stack_make(
               _s->session, "num",
               d_desc_term_integer(_s->session, (int64_t)_count), NULL,
               NULL);
}

const struct dj_desc_term*
d_min_stack_desc_describe(
    struct dj_min_stack_desc* _stack
)
{
    struct dj_desc*               session;
    const struct dj_desc_term*    values[65];
    const struct dj_desc_term*    shown;
    const struct dj_desc_term*    holds;
    const struct dj_linked_node*  node;
    size_t                        n = 1;

    if (_stack == NULL)
    {
        return NULL;
    }

    session = _stack->session;

    if (_stack->count == 0u)
    {
        return d_internal_min_stack_make(session, "statement",
                                         d_internal_min_stack_top(_stack),
                                         NULL, NULL);
    }

    // (and VALUES...), top first; past 64 the rest are counted, not listed
    values[0] = d_desc_term_symbol(session, "and");

    for (node = _stack->stack->top; (node != NULL) && (n < 65u);
         node = node->next)
    {
        values[n++] = d_internal_min_stack_value(_stack, node);
    }

    shown = (n == 2u) ? values[1] : d_desc_term_list(session, values, n);

    // (clause hold (subj (np stack (det the))) (obj (np number (num N)
    //     (apposition VALUES))))
    holds = d_internal_min_stack_list(
                session, d_desc_term_symbol(session, "clause"),
                d_desc_term_symbol(session, "hold"),
                d_internal_min_stack_read(session,
                                          "(subj (np stack (det the)))"),
                d_internal_min_stack_make(
                    session, "obj",
                    d_internal_min_stack_list(
                        session, d_desc_term_symbol(session, "np"),
                        d_desc_term_symbol(session, "number"),
                        d_internal_min_stack_counted(_stack, _stack->count),
                        d_internal_min_stack_make(session, "apposition", shown,
                                                  NULL, NULL)),
                    NULL, NULL));

    if (_stack->count == 1u)
    {
        return d_internal_min_stack_make(session, "statement", holds, NULL,
                                         NULL);
    }

    return d_internal_min_stack_make(
               session, "statement",
               d_internal_min_stack_make(session, "and", holds,
                                         d_internal_min_stack_top(_stack),
                                         NULL),
               NULL, NULL);
}


//==============================================================================
// 4.  COMMANDS
//==============================================================================

// the stack named: the stack, this stack, that stack, it, or the name it has
// ((name stack): its live word's sense); a stack said with more than a
// determiner (the big stack, my stack) is not it (M9)
static int
d_internal_min_stack_is_it(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _term
)
{
    static const char* const     parts[] = { "det", NULL };
    static const char* const     dets[]  = { "the", "this", "that", NULL };
    const struct dj_desc_term*   named   = d_desc_term_item(_term, 1);

    return ( ( d_internal_min_stack_np(_session, _term, "stack", NULL) &&
               (d_internal_min_stack_other(_session, _term, 2, parts, dets) ==
                NULL) ) ||
             ( d_desc_term_is(_session, _term, "pronoun") &&
               d_internal_min_stack_symbol(_session, named, "it") ) ||
             ( d_desc_term_is(_session, _term, "name") &&
               d_internal_min_stack_symbol(_session, named, "stack") &&
               !(named->flags & D_DESC_TERM_FLAG_NEW) ) ) ? 1 : 0;
}

// the stack's top: top, the top, the top of the stack
static int
d_internal_min_stack_is_top(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _term
)
{
    static const char* const     parts[] = { "det", "of", NULL };
    static const char* const     dets[]  = { "the", NULL };
    const struct dj_desc_term*   of;

    of = d_desc_term_part(_session, _term, "of");

    return ( d_internal_min_stack_np(_session, _term, "top", NULL) &&
             (d_internal_min_stack_other(_session, _term, 2, parts, dets) ==
              NULL) &&
             ( (of == NULL) ||
               d_internal_min_stack_is_it(_session,
                                          d_desc_term_item(of, 1)) ) )
               ? 1 : 0;
}

// a sentence of the stack's with its %s filled by a word
static void
d_internal_min_stack_fill(
    const char* _text,
    const char* _word,
    char*       _out,
    size_t      _capacity
)
{
    const char* at = strstr(_text, "%s");

    if (at == NULL)
    {
        snprintf(_out, _capacity, "%s", _text);

        return;
    }

    snprintf(_out, _capacity, "%.*s%s%s", (int)(at - _text), _text, _word,
             at + 2);

    return;
}

/*
d_internal_min_stack_as_said
  M2 for a command: its first part that _parts does not name, or an adverb
but "now", refused naming the part's word; 0 when there is none.
*/
static int
d_internal_min_stack_as_said(
    struct dj_min_stack_desc*    _s,
    const struct dj_desc_term*   _clause,
    const char* const*           _parts,
    struct dj_desc_reply*        _reply
)
{
    static const char* const     now[]   = { "now", NULL };
    static const char* const     words[] = { "adv", "freq", NULL };
    const struct dj_desc_term*   other;
    const char*                  word;
    char                         why[160];

    other = d_internal_min_stack_other(_s->session, _clause, 2, _parts, now);

    if (other == NULL)
    {
        return 0;
    }

    // (adv twice), (freq always): its word; (with X): with
    word = d_internal_min_stack_part_name(_s->session,
                                          d_desc_term_item(other, 1));

    if ( (word[0] == '\0') ||
         !d_internal_min_stack_one_of(
             d_internal_min_stack_part_name(_s->session, other), words) )
    {
        word = d_internal_min_stack_part_name(_s->session, other);
    }

    d_internal_min_stack_fill(
        _s->says[D_INTERNAL_MIN_STACK_SAY_ONCE_NOW], word, why,
        sizeof(why));

    return d_internal_min_stack_refuse(_s->session, _reply, other, NULL, why);
}

// where a push goes: nowhere said, or onto, on or to the stack
static int
d_internal_min_stack_onto_it(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _clause,
    size_t                       _from
)
{
    const struct dj_desc_term*   role;
    size_t                       i;

    for (i = _from; i < _clause->count; ++i)
    {
        role = _clause->items[i];

        if (d_desc_term_is(_session, role, "adv"))
        {
            continue;
        }

        if ( !( d_desc_term_is(_session, role, "onto") ||
                d_desc_term_is(_session, role, "on") ||
                d_desc_term_is(_session, role, "to") ) ||
             !d_internal_min_stack_is_it(_session,
                                         d_desc_term_item(role, 1)) )
        {
            return 0;
        }
    }

    return 1;
}

static const struct dj_desc_term*
d_internal_min_stack_did(
    struct dj_desc*              _session,
    const char*                  _verb,
    const struct dj_desc_term*   _what
)
{
    // (clause VERB (subj (pronoun I)) (obj WHAT) (tense past))
    const struct dj_desc_term* items[6];

    items[0] = d_desc_term_symbol(_session, "clause");
    items[1] = d_desc_term_symbol(_session, _verb);
    items[2] = d_internal_min_stack_read(_session, "(subj (pronoun I))");
    items[3] = d_internal_min_stack_make(_session, "obj", _what, NULL, NULL);
    items[4] = d_internal_min_stack_read(_session, "(tense past)");

    return d_desc_term_list(_session, items, 5);
}

// whether a number, or a sum's value (desc_calc.h), is a whole number of
// numbers to pop, at least one: into _out
static int
d_internal_min_stack_many(
    struct dj_desc*              _session,
    const struct dj_desc_term*   _term,
    int64_t*                     _out
)
{
    struct dj_desc_number value;

    return (d_desc_calc_value(_session, _term, &value) ==
            D_DESC_CALC_EXACT) &&
           (d_desc_term_integer_of(d_desc_term_number(_session, &value),
                                   _out) == 0) &&
           (*_out >= 1);
}

// why a sum cannot be pushed, by what working its value out gave
// (desc_calc.h); anything else is not a number
static unsigned
d_internal_min_stack_no_value(
    int _status
)
{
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

static int
d_internal_min_stack_push(
    struct dj_min_stack_desc*    _s,
    const struct dj_desc_term*   _clause,
    int                          _dry,
    struct dj_desc_reply*        _reply
)
{
    struct dj_desc*              session = _s->session;
    const struct dj_desc_term*   what;
    const struct dj_desc_term*   number;
    struct dj_desc_number*       copy;
    struct dj_desc_number        value;
    size_t                       first;
    size_t                       count;
    size_t                       i;
    int                          status;
    static const char* const     parts[] = { "obj", "onto", "on", "to", "adv",
                                             NULL };

    if (d_internal_min_stack_as_said(_s, _clause, parts, _reply) != 0)
    {
        return D_DESC_REFUSED;
    }

    what = d_internal_min_stack_role(session, _clause, "obj");

    if (what == NULL)
    {
        return d_internal_min_stack_no(_s, _reply, _clause, NULL,
                                       D_INTERNAL_MIN_STACK_SAY_PUSH_WHAT);
    }

    // a number, or numbers joined: (and 3 8 13); a sum is pushed as its
    // value, which it must have exactly (desc_calc.h)
    first = d_desc_term_is(session, what, "and") ? 1u : 0u;
    count = first ? what->count - 1u : 1u;

    for (i = 0; i < count; ++i)
    {
        number = first ? what->items[i + 1u] : what;
        status = d_desc_calc_value(session, number, &value);

        if (status != D_DESC_CALC_EXACT)
        {
            return d_internal_min_stack_no(
                       _s, _reply, number,
                       (status == D_DESC_CALC_NOT_A_SUM) ? NULL : number,
                       d_internal_min_stack_no_value(status));
        }
    }

    if (!d_internal_min_stack_onto_it(session, _clause, 3))
    {
        return d_internal_min_stack_no(_s, _reply, _clause, NULL,
                                       D_INTERNAL_MIN_STACK_SAY_ONTO_ONLY);
    }

    if (_dry)
    {
        _s->then = _s->count + count;

        return D_DESC_OK;
    }

    for (i = 0; i < count; ++i)
    {
        number = first ? what->items[i + 1u] : what;
        copy   = (struct dj_desc_number*)malloc(sizeof(*copy));

        if (copy == NULL)
        {
            return D_DESC_NO_MEMORY;
        }

        (void)d_desc_calc_value(session, number, copy);
        copy->form = 0;

        if (d_internal_min_stack_put(_s->stack, copy) != 0)
        {
            free(copy);

            return D_DESC_NO_MEMORY;
        }

        ++_s->count;
    }

    // "I pushed 3, 8 and 13; 13 is on top."
    d_internal_min_stack_say(
        _reply, d_internal_min_stack_make(
                    session, "statement",
                    d_internal_min_stack_make(
                        session, "and",
                        d_internal_min_stack_did(session, "push", what),
                        d_internal_min_stack_top(_s), NULL),
                    NULL, NULL));

    return D_DESC_OK;
}

// "The stack holds two numbers.": what a pop of more than it holds is told
static const struct dj_desc_term*
d_internal_min_stack_holds(
    struct dj_min_stack_desc* _s
)
{
    struct dj_desc* session = _s->session;

    return d_internal_min_stack_make(
               session, "statement",
               d_internal_min_stack_list(
                   session, d_desc_term_symbol(session, "clause"),
                   d_desc_term_symbol(session, "hold"),
                   d_internal_min_stack_read(session,
                                             "(subj (np stack (det the)))"),
                   d_internal_min_stack_make(
                       session, "obj",
                       d_internal_min_stack_list(
                           session, d_desc_term_symbol(session, "np"),
                           d_desc_term_symbol(session, "number"),
                           d_internal_min_stack_counted(_s, _s->count), NULL),
                       NULL, NULL)),
               NULL, NULL);
}

// what a thing popped may say besides its noun: how many, and a or an
static const char* const d_internal_min_stack_counts[] =
{
    "num", "plural", "det", NULL
};
static const char* const d_internal_min_stack_one[] = { "a", "an", NULL };

// M2 for pop: its parts but the thing, now, and from or off the stack or its
// top; 0 when it says nothing else
static int
d_internal_min_stack_popped_as_said(
    struct dj_min_stack_desc*    _s,
    const struct dj_desc_term*   _clause,
    struct dj_desc_reply*        _reply
)
{
    static const char* const     parts[] = { "obj", "from", "off", "adv",
                                             NULL };
    const struct dj_desc_term*   from;
    size_t                       i;

    if (d_internal_min_stack_as_said(_s, _clause, parts, _reply) != 0)
    {
        return 1;
    }

    for (i = 2; i < _clause->count; ++i)
    {
        from = d_desc_term_item(_clause->items[i], 1);

        if ( ( d_desc_term_is(_s->session, _clause->items[i], "from") ||
               d_desc_term_is(_s->session, _clause->items[i], "off") ) &&
             !d_internal_min_stack_is_it(_s->session, from) &&
             !d_internal_min_stack_is_top(_s->session, from) )
        {
            (void)d_internal_min_stack_no(_s, _reply, from, NULL,
                                          D_INTERNAL_MIN_STACK_SAY_ONE_STACK);

            return 1;
        }
    }

    return 0;
}

static int
d_internal_min_stack_pop(
    struct dj_min_stack_desc*    _s,
    const struct dj_desc_term*   _clause,
    int                          _dry,
    struct dj_desc_reply*        _reply
)
{
    struct dj_desc*              session = _s->session;
    const struct dj_desc_term*   what;
    const struct dj_desc_term* num;
    const struct dj_desc_term* gone;
    const struct dj_desc_term*   popped[65];
    struct dj_desc_number*       value;
    int64_t                      many = 1;
    size_t                       i;

    if (d_internal_min_stack_popped_as_said(_s, _clause, _reply) != 0)
    {
        return D_DESC_REFUSED;
    }

    what = d_internal_min_stack_role(session, _clause, "obj");

    if ( (what != NULL) && (what->kind == D_DESC_TERM_NUMBER) )
    {
        return d_internal_min_stack_no(_s, _reply, what, NULL,
                                       D_INTERNAL_MIN_STACK_SAY_FROM_TOP);
    }

    if ( (what != NULL) && !d_internal_min_stack_is_it(session, what) )
    {
        if ( !d_internal_min_stack_np(session, what, "number", "item") ||
             (d_internal_min_stack_other(session, what, 2,
                                         d_internal_min_stack_counts,
                                         d_internal_min_stack_one) != NULL) )
        {
            return d_internal_min_stack_no(
                       _s, _reply, what, NULL,
                       D_INTERNAL_MIN_STACK_SAY_POP_NUMBERS);
        }

        num = d_desc_term_item(d_desc_term_part(session, what, "num"), 1);

        if ( (num != NULL) && !d_internal_min_stack_many(session, num, &many) )
        {
            return d_internal_min_stack_no(_s, _reply, num, NULL,
                                           D_INTERNAL_MIN_STACK_SAY_POP_WHOLE);
        }
    }

    // _dry 2 asks only whether it is said as the stack does it
    if ( (_dry != 2) && (_s->count == 0u) )
    {
        return d_internal_min_stack_no(
                   _s, _reply, _clause,
                   d_internal_min_stack_make(session, "statement",
                                             d_internal_min_stack_top(_s),
                                             NULL, NULL),
                   D_INTERNAL_MIN_STACK_SAY_NOTHING);
    }

    if ( (_dry != 2) && ((size_t)many > _s->count) )
    {
        return d_internal_min_stack_refuse(session, _reply, what,
                                           d_internal_min_stack_holds(_s),
                                           NULL);
    }

    if (many > 64)
    {
        return d_internal_min_stack_no(_s, _reply, what, NULL,
                                       D_INTERNAL_MIN_STACK_SAY_AT_MOST);
    }

    if (_dry)
    {
        _s->then = ((size_t)many <= _s->count) ? _s->count - (size_t)many
                                                : 0u;

        return D_DESC_OK;
    }

    popped[0] = d_desc_term_symbol(session, "and");

    for (i = 0; i < (size_t)many; ++i)
    {
        value          = (struct dj_desc_number*)
                         d_internal_min_stack_take(_s->stack);
        popped[i + 1u] = d_desc_term_number(session, value);
        free(value);
        --_s->count;
    }

    // "I popped 13 and 8; 3 is on top."
    gone = (many == 1) ? popped[1]
                       : d_desc_term_list(session, popped, (size_t)many + 1u);
    d_internal_min_stack_say(
        _reply, d_internal_min_stack_make(
                    session, "statement",
                    d_internal_min_stack_make(
                        session, "and",
                        d_internal_min_stack_did(session, "pop", gone),
                        d_internal_min_stack_top(_s), NULL),
                    NULL, NULL));

    return D_DESC_OK;
}

// a word no lexicon had, refused as unknown: what the receiver says of one
static int
d_internal_min_stack_unknown(
    struct dj_desc*              _session,
    struct dj_desc_reply*        _reply,
    const struct dj_desc_term*   _unknown
)
{
    char what[128];
    char word[64];

    if (d_desc_source(_session, _unknown, word, sizeof(word)) == 0u)
    {
        snprintf(word, sizeof(word), "%s",
                 d_desc_symbol_text(_session, _unknown->symbol));
    }

    d_desc_message_fill(_session, D_DESC_MESSAGE_UNKNOWN_WORD, word,
                        strlen(word), what, sizeof(what));

    return d_internal_min_stack_refuse(_session, _reply, _unknown, NULL, what);
}

/*
d_internal_min_stack_call
  (clause call (obj THE-STACK) (as (name WORD))): the stack named, so that
WORD is a word of its lexicon's while it is called so. A name is a word no
lexicon has; the name it has already is said again.
*/
static int
d_internal_min_stack_call(
    struct dj_min_stack_desc*    _s,
    const struct dj_desc_term*   _clause,
    int                          _dry,
    struct dj_desc_reply*        _reply
)
{
    struct dj_desc*              session = _s->session;
    const struct dj_desc_term*   what;
    const struct dj_desc_term* name;
    const struct dj_desc_term* word;
    const struct dj_desc_term*   unknown;
    char                         written[D_INTERNAL_MIN_STACK_NAME];
    char                         why[160];
    size_t                       n;

    what    = d_internal_min_stack_role(session, _clause, "obj");
    name    = d_internal_min_stack_role(session, _clause, "as");
    unknown = d_internal_min_stack_new_word(what);

    if (unknown != NULL)
    {
        return d_internal_min_stack_unknown(session, _reply, unknown);
    }

    if ( (what == NULL) || !d_internal_min_stack_is_it(session, what) )
    {
        return d_internal_min_stack_no(_s, _reply, _clause, NULL,
                                       D_INTERNAL_MIN_STACK_SAY_ONE_STACK);
    }

    word = d_desc_term_item(name, 1);

    if ( !d_desc_term_is(session, name, "name") || (word == NULL) ||
         (word->kind != D_DESC_TERM_SYMBOL) )
    {
        return d_internal_min_stack_no(_s, _reply, _clause, NULL,
                                       D_INTERNAL_MIN_STACK_SAY_CALL_WHAT);
    }

    // a new word, as it was written ("ToDo"); not one the session knows
    if (word->flags & D_DESC_TERM_FLAG_NEW)
    {
        n = d_desc_source(session, word, written, sizeof(written));

        if (n == 0u)
        {
            n = (size_t)snprintf(written, sizeof(written), "%s",
                                 d_desc_symbol_text(session, word->symbol));
        }

        if (n >= sizeof(written))
        {
            return d_internal_min_stack_no(_s, _reply, word, NULL,
                                           D_INTERNAL_MIN_STACK_SAY_CALL_WHAT);
        }

        if (d_desc_known(session, written, n))
        {
            d_internal_min_stack_fill(
                _s->says[D_INTERNAL_MIN_STACK_SAY_KNOWN_WORD], written,
                why, sizeof(why));

            return d_internal_min_stack_refuse(session, _reply, word, NULL,
                                               why);
        }

        if (!_dry)
        {
            memcpy(_s->name, written, n + 1u);
        }
    }
    else if (!d_internal_min_stack_symbol(session, word, "stack"))
    {
        return d_internal_min_stack_no(_s, _reply, word, NULL,
                                       D_INTERNAL_MIN_STACK_SAY_CALL_WHAT);
    }
    // its own name again: kept, as it is written now ("todo" for "ToDo")
    else if (!_dry)
    {
        n = d_desc_source(session, word, written, sizeof(written));

        if ( (n != 0u) && (n < sizeof(written)) )
        {
            memcpy(_s->name, written, n + 1u);
        }
    }

    if (_dry)
    {
        return D_DESC_OK;
    }

    // "I called the stack todo.": its name, the live word's sense
    d_internal_min_stack_say(
        _reply, d_internal_min_stack_read(
                    session, "(statement (clause call (subj (pronoun I)) (obj "
                             "(np stack (det the))) (as (name stack)) (tense "
                             "past)))"));

    return D_DESC_OK;
}

static int
d_internal_min_stack_command(
    struct dj_min_stack_desc*    _s,
    const struct dj_desc_term*   _clause,
    int                          _dry,
    struct dj_desc_reply*        _reply
)
{
    static const char* const     parts[] = { "obj", "adv", NULL };
    struct dj_desc*              session = _s->session;
    const struct dj_desc_term*   verb    = d_desc_term_item(_clause, 1);
    const struct dj_desc_term* what;

    if (d_internal_min_stack_symbol(session, verb, "push"))
    {
        return d_internal_min_stack_push(_s, _clause, _dry, _reply);
    }

    if (d_internal_min_stack_symbol(session, verb, "pop"))
    {
        return d_internal_min_stack_pop(_s, _clause, _dry, _reply);
    }

    if ( !d_internal_min_stack_symbol(session, verb, "clear") &&
         !d_internal_min_stack_symbol(session, verb, "describe") &&
         !d_internal_min_stack_symbol(session, verb, "show") )
    {
        return D_DESC_NOT_MINE;
    }

    if (d_internal_min_stack_as_said(_s, _clause, parts, _reply) != 0)
    {
        return D_DESC_REFUSED;
    }

    what = d_internal_min_stack_role(session, _clause, "obj");

    if ( (what != NULL) && !d_internal_min_stack_is_it(session, what) )
    {
        return d_internal_min_stack_no(_s, _reply, what, NULL,
                                       D_INTERNAL_MIN_STACK_SAY_ONE_STACK);
    }

    if (d_internal_min_stack_symbol(session, verb, "clear"))
    {
        _s->then = 0u;

        if (!_dry)
        {
            while (_s->count != 0u)
            {
                free(d_internal_min_stack_take(_s->stack));
                --_s->count;
            }

            // "I cleared the stack; it is empty."
            d_internal_min_stack_say(
                _reply, d_internal_min_stack_read(
                            session, "(statement (and (clause clear (subj "
                            "(pronoun I)) (obj (np stack (det the))) (tense "
                            "past)) (clause be (subj (pronoun it)) (comp (adj "
                            "empty)))))"));
        }

        return D_DESC_OK;
    }

    // describe, show
    if (!_dry)
    {
        d_internal_min_stack_say(_reply, d_min_stack_desc_describe(_s));
    }

    return D_DESC_OK;
}


// a refusal of one command of a sequence, from its own (_trial), and that
// none of the sequence was done
static int
d_internal_min_stack_none(
    const struct dj_min_stack_desc*   _s,
    struct dj_desc_reply*             _reply,
    const struct dj_desc_reply*       _trial
)
{
    size_t n = strlen(_trial->why);

    *_reply = *_trial;
    snprintf(_reply->why + n, sizeof(_reply->why) - n, "%s%s",
             (n != 0u) ? " " : "",
             _s->says[D_INTERNAL_MIN_STACK_SAY_NONE_DONE]);

    return D_DESC_REFUSED;
}

/*
d_internal_min_stack_order
  What a sequence's commands say, before any is done: D_DESC_OK when every
one is the stack's and said as it does it (_dry 2: whatever the stack holds);
D_DESC_NOT_MINE when none is the stack's; otherwise refused, naming the
first that is not the stack's or why it is refused, and that none was done.
*/
static int
d_internal_min_stack_order(
    struct dj_min_stack_desc*    _s,
    const struct dj_desc_term*   _and,
    struct dj_desc_reply*        _reply
)
{
    struct dj_desc*              session = _s->session;
    struct dj_desc_reply         trial;
    const struct dj_desc_term*   part;
    const struct dj_desc_term*   other  = NULL;
    size_t                       mine   = 0;
    size_t                       i;
    int                          r;

    for (i = 1; i < _and->count; ++i)
    {
        part = _and->items[i];
        memset(&trial, 0, sizeof(trial));

        // naming the stack makes a word, which the rest can't be read with
        if ( d_desc_term_is(session, part, "clause") &&
             d_internal_min_stack_symbol(session, d_desc_term_item(part, 1),
                                         "call") )
        {
            return d_internal_min_stack_no(
                       _s, _reply, part,
                       d_internal_min_stack_make(session, "command", part,
                                                 NULL, NULL),
                       D_INTERNAL_MIN_STACK_SAY_NAME_ALONE);
        }

        // a word no lexicon had: say which, so a near one can be suggested
        if (d_internal_min_stack_new_word(part) != NULL)
        {
            return d_internal_min_stack_unknown(
                       session, _reply, d_internal_min_stack_new_word(part));
        }

        r = d_desc_term_is(session, part, "clause")
                ? d_internal_min_stack_command(_s, part, 2, &trial)
                : D_DESC_NOT_MINE;

        if (r == D_DESC_REFUSED)
        {
            return d_internal_min_stack_none(_s, _reply, &trial);
        }

        mine  += (r == D_DESC_OK);
        other  = ( (r != D_DESC_OK) && (other == NULL) ) ? part : other;
    }

    if (mine == 0u)
    {
        return D_DESC_NOT_MINE;
    }

    if (other != NULL)
    {
        return d_internal_min_stack_no(
                   _s, _reply, other,
                   d_internal_min_stack_make(session, "command", other, NULL,
                                             NULL),
                   D_INTERNAL_MIN_STACK_SAY_NOT_STACK);
    }

    return D_DESC_OK;
}

/*
d_internal_min_stack_sequence
  Commands one after the other, (command (and C1 C2 ...)) (L28 A): all of
them, in order, or none. What each says is checked first
(d_internal_min_stack_order); then each against the stack as the ones before
it would leave it, which only pop can fail; and only then is each done. The
first that fails refuses the whole: by its own why if it is the first, which
the stack as it is answers, or as one the stack would by then hold too few
for.
*/
static int
d_internal_min_stack_sequence(
    struct dj_min_stack_desc*    _s,
    const struct dj_desc_term*   _and,
    int                          _dry,
    struct dj_desc_reply*        _reply
)
{
    struct dj_desc_reply   trial;
    char                   most[24];
    char                   why[160];
    size_t                 saved = _s->count;
    size_t                 i;
    int                    r;

    if (_and->count - 1u > D_DESC_REPLY_TERMS)
    {
        snprintf(most, sizeof(most), "%u", (unsigned)D_DESC_REPLY_TERMS);
        d_internal_min_stack_fill(
            _s->says[D_INTERNAL_MIN_STACK_SAY_AT_MOST_DO], most, why,
            sizeof(why));

        return d_internal_min_stack_refuse(_s->session, _reply, _and, NULL,
                                           why);
    }

    r = d_internal_min_stack_order(_s, _and, _reply);

    if (r != D_DESC_OK)
    {
        return r;
    }

    for (i = 1; i < _and->count; ++i)
    {
        memset(&trial, 0, sizeof(trial));
        _s->then = _s->count;
        r        = d_internal_min_stack_command(_s, _and->items[i], 1, &trial);

        if (r != D_DESC_OK)
        {
            break;
        }

        _s->count = _s->then;
    }

    _s->count = saved;

    if (i < _and->count)
    {
        return (i == 1u)
                   ? d_internal_min_stack_none(_s, _reply, &trial)
                   : d_internal_min_stack_no(
                         _s, _reply, _and->items[i],
                         d_internal_min_stack_make(_s->session, "command",
                                                   _and->items[i], NULL, NULL),
                         D_INTERNAL_MIN_STACK_SAY_TOO_FEW_THEN);
    }

    for (i = 1; (i < _and->count) && !_dry; ++i)
    {
        r = d_internal_min_stack_command(_s, _and->items[i], 0, _reply);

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

// "There are three numbers on the stack.", "There are no numbers on the
// stack."
static const struct dj_desc_term*
d_internal_min_stack_how_many(
    struct dj_min_stack_desc* _s
)
{
    struct dj_desc* session = _s->session;

    return d_internal_min_stack_make(
               session, "statement",
               d_internal_min_stack_list(
                   session, d_desc_term_symbol(session, "clause"),
                   d_desc_term_symbol(session, "exist"),
                   d_internal_min_stack_make(
                       session, "subj",
                       (_s->count == 0u)
                           ? d_internal_min_stack_read(
                                 session, "(np number (det no) (plural))")
                           : d_internal_min_stack_list(
                                 session, d_desc_term_symbol(session, "np"),
                                 d_desc_term_symbol(session, "number"),
                                 d_internal_min_stack_counted(_s, _s->count),
                                 NULL),
                       NULL, NULL),
                   d_internal_min_stack_read(session,
                                             "(on (np stack (det the)))")),
               NULL, NULL);
}

// is 4 on the stack? is 4 on top? "Yes, 4 is on the stack.", "No, 9 is not
// on the stack."; NULL when where it asks is not the stack or its top
static const struct dj_desc_term*
d_internal_min_stack_is_on(
    struct dj_min_stack_desc*    _s,
    const struct dj_desc_term*   _clause,
    const struct dj_desc_term* _subj,
    const struct dj_desc_term* _on
)
{
    struct dj_desc*               session = _s->session;
    const struct dj_desc_term*    said[5];
    const struct dj_desc_term*    asked = NULL;
    const struct dj_linked_node*  node;
    struct dj_desc_number         value;
    int                           found = 0;

    // a number, or a sum's value; a sum with none is on no stack
    if (d_desc_calc_value(session, _subj, &value) == D_DESC_CALC_EXACT)
    {
        asked = d_desc_term_number(session, &value);
    }

    if (d_internal_min_stack_is_top(session, _on))
    {
        found = (asked != NULL) && (_s->stack->top != NULL) &&
                d_desc_term_equal(d_internal_min_stack_value(
                                        _s, _s->stack->top), asked);
    }
    else if (d_internal_min_stack_is_it(session, _on))
    {
        for (node = _s->stack->top;
             (asked != NULL) && (node != NULL) && !found;
             node = node->next)
        {
            found = d_desc_term_equal(d_internal_min_stack_value(_s, node),
                                      asked);
        }
    }
    else
    {
        return NULL;
    }

    said[0] = d_desc_term_symbol(session, "clause");
    said[1] = d_desc_term_symbol(session, "be");
    said[2] = d_internal_min_stack_make(session, "subj", _subj, NULL, NULL);
    said[3] = d_desc_term_part(session, _clause, "on");
    said[4] = d_internal_min_stack_read(session, "(not)");

    return d_internal_min_stack_make(
               session, "statement",
               d_desc_term_list(session, said, found ? 4u : 5u),
               d_internal_min_stack_read(session, found ? "(yes)" : "(no)"),
               NULL);
}

/*
d_internal_min_stack_asked
  M2 for a question: what it asks about is now, with be or exist, and says
nothing but its subject, where (on), what (comp), "not" and "now", which the
question handler answers or refuses (d_internal_min_stack_question). The first
part
it says besides is refused: a time (past, will, an aspect, the passive, how
often) as now-only, any other as can-say; 0 when there is none.
*/
static int
d_internal_min_stack_asked(
    struct dj_min_stack_desc*    _s,
    const struct dj_desc_term*   _clause,
    struct dj_desc_reply*        _reply
)
{
    static const char* const     parts[] = { "subj", "on", "comp", "adv",
                                             "not", NULL };
    static const char* const     now[]   = { "now", NULL };
    static const char* const     times[] = { "tense", "modal", "aspect",
                                             "voice", "freq", NULL };
    const struct dj_desc_term* verb = d_desc_term_item(_clause, 1);
    const struct dj_desc_term* other;

    if ( !d_internal_min_stack_symbol(_s->session, verb, "be") &&
         !d_internal_min_stack_symbol(_s->session, verb, "exist") )
    {
        (void)d_internal_min_stack_no(_s, _reply, verb, NULL,
                                      D_INTERNAL_MIN_STACK_SAY_CAN_SAY);

        return 1;
    }

    other = d_internal_min_stack_other(_s->session, _clause, 2, parts, now);

    if (other == NULL)
    {
        return 0;
    }

    (void)d_internal_min_stack_no(
        _s, _reply, other, NULL,
        d_internal_min_stack_one_of(
            d_internal_min_stack_part_name(_s->session, other), times)
            ? D_INTERNAL_MIN_STACK_SAY_NOW_ONLY
            : D_INTERNAL_MIN_STACK_SAY_CAN_SAY);

    return 1;
}

static int
d_internal_min_stack_question(
    struct dj_min_stack_desc*    _s,
    const struct dj_desc_term*   _clause,
    int                          _dry,
    struct dj_desc_reply*        _reply
)
{
    static const char* const     counted[] = { "det", "plural", NULL };
    static const char* const     how[]     = { "how-many", NULL };
    struct dj_desc*              session   = _s->session;
    const struct dj_desc_term*   subj;
    const struct dj_desc_term* on;
    const struct dj_desc_term* comp;
    const struct dj_desc_term*   answer = NULL;
    int                          negated;
    int                          empty;

    if (d_internal_min_stack_asked(_s, _clause, _reply) != 0)
    {
        return D_DESC_REFUSED;
    }

    subj    = d_internal_min_stack_role(session, _clause, "subj");
    on      = d_internal_min_stack_role(session, _clause, "on");
    comp    = d_internal_min_stack_role(session, _clause, "comp");
    negated = (d_desc_term_part(session, _clause, "not") != NULL);
    empty   = (_s->count == 0u);

    // is the stack empty? is it not empty? (comp (adj empty)), and nothing
    // more said of it: "No, the stack is empty." answers the second (L47 B)
    if ( d_internal_min_stack_is_it(session, subj) &&
         d_desc_term_is(session, comp, "adj") && (comp->count == 2u) &&
         d_internal_min_stack_symbol(session, d_desc_term_item(comp, 1),
                                     "empty") )
    {
        answer = d_internal_min_stack_make(
                     session, "statement",
                     d_internal_min_stack_read(
                         session, empty ? "(clause be (subj (np stack (det "
                                          "the))) (comp (adj empty)))"
                                        : "(clause be (subj (np stack (det "
                                          "the))) (comp (adj empty)) (not))"),
                     d_internal_min_stack_read(session, (empty != negated)
                                                            ? "(yes)"
                                                            : "(no)"),
                     NULL);
    }
    // the rest asks nothing with "not": refused below, as can-say
    else if (negated)
    {
        answer = NULL;
    }
    // how many numbers are on the stack? how many numbers are there?
    else if ( d_internal_min_stack_np(session, subj, "number", "item") &&
         d_internal_min_stack_symbol(
             session,
             d_desc_term_item(d_desc_term_part(session, subj, "det"), 1),
             "how-many") &&
         (d_internal_min_stack_other(session, subj, 2, counted, how) ==
          NULL) &&
         ((on == NULL) || d_internal_min_stack_is_it(session, on)) )
    {
        answer = d_internal_min_stack_how_many(_s);
    }
    // what is on top? what is on the stack? (subj (wh what))
    else if ( d_desc_term_is(session, subj, "wh") && (subj->count == 2u) &&
              d_internal_min_stack_symbol(session, d_desc_term_item(subj, 1),
                                          "what") &&
              (on != NULL) )
    {
        if (d_internal_min_stack_is_top(session, on))
        {
            answer = d_internal_min_stack_make(session, "statement",
                                               d_internal_min_stack_top(_s),
                                               NULL, NULL);
        }
        else if (d_internal_min_stack_is_it(session, on))
        {
            answer = d_min_stack_desc_describe(_s);
        }
    }
    // is 4 on the stack? is 4 on top? is 2 plus 2 on top?
    else if ( (subj != NULL) &&
              ( (subj->kind == D_DESC_TERM_NUMBER) ||
                d_desc_calc_is(session, subj) ) &&
              (on != NULL) )
    {
        answer = d_internal_min_stack_is_on(_s, _clause, subj, on);
    }

    if (answer == NULL)
    {
        return d_internal_min_stack_no(_s, _reply, _clause, NULL,
                                       D_INTERNAL_MIN_STACK_SAY_CAN_SAY);
    }

    if (!_dry)
    {
        d_internal_min_stack_say(_reply, answer);
    }

    return D_DESC_OK;
}


//==============================================================================
// 6.  THE RECEIVER
//==============================================================================

static int
d_internal_min_stack_accept(
    void*                        _context,
    struct dj_desc*              _session,
    const struct dj_desc_term*   _meaning,
    int                          _dry,
    struct dj_desc_reply*        _reply
)
{
    struct dj_min_stack_desc*    s = (struct dj_min_stack_desc*)_context;
    const struct dj_desc_term*   clause = d_desc_term_item(_meaning, 1);
    const struct dj_desc_term* unknown;

    if ( (s == NULL) || (_session != s->session) )
    {
        return D_DESC_NOT_MINE;
    }

    // commands one after the other: (command (and C1 C2 ...))
    if ( d_desc_term_is(_session, _meaning, "command") &&
         d_desc_term_is(_session, clause, "and") )
    {
        return d_internal_min_stack_sequence(s, clause, _dry, _reply);
    }

    if (!d_desc_term_is(_session, clause, "clause"))
    {
        return D_DESC_NOT_MINE;
    }

    // naming the stack, whose name is a word no lexicon has yet
    if ( d_desc_term_is(_session, _meaning, "command") &&
         d_internal_min_stack_symbol(_session, d_desc_term_item(clause, 1),
                                     "call") )
    {
        return d_internal_min_stack_call(s, clause, _dry, _reply);
    }

    // a word no lexicon had: say which, so a near one can be suggested
    unknown = d_internal_min_stack_new_word(_meaning);

    if (unknown != NULL)
    {
        return d_internal_min_stack_unknown(_session, _reply, unknown);
    }

    if (d_desc_term_is(_session, _meaning, "command"))
    {
        return d_internal_min_stack_command(s, clause, _dry, _reply);
    }

    if (d_desc_term_is(_session, _meaning, "question"))
    {
        return d_internal_min_stack_question(s, clause, _dry, _reply);
    }

    return d_internal_min_stack_no(s, _reply, _meaning, NULL,
                                   D_INTERNAL_MIN_STACK_SAY_TELL_ME);
}
