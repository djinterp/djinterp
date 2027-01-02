/*******************************************************************************
* djinterp [parsegen]                                   parsegen_general_tests.c
*
* Parsegen's suite for the general products: one section or more for
* each, through the C API alone.
*   The file keeps to what C99 and C++98 share - no designated initializers,
* every conversion from void* spelled out - because the C++ runner compiles
* it too, so each section runs at every level of both ladders.
*   Grammars are built by the builders where a section is about them, and
* written in ABNF where a section only needs a grammar: the frontend is the
* shortest way to say one, and every such section tests it again.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parsegen/c/parsegen_general_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./parsegen_general_tests.h"  // corresponding header
// std
#include <stdbool.h>  // bool, true, false
#include <stddef.h>   // size_t, NULL
#include <stdio.h>    // snprintf
#include <string.h>   // memcmp, memset, strcmp, strlen, strstr
// djinterp
#include "../../../../../inc/djinterp/c/memory/arena.h"                // dj_arena
#include "../../../../../inc/djinterp/modules/parse/c/charset.h"       // dj_parse_charset
#include "../../../../../inc/djinterp/modules/parse/c/diagnostic.h"    // the sink
#include "../../../../../inc/djinterp/modules/parse/c/source/source_reader.h"  // d_source_utf8_decode
#include "../../../../../inc/djinterp/modules/parsegen/c/abnf.h"       // ABNF frontend, readers
#include "../../../../../inc/djinterp/modules/parsegen/c/analysis.h"   // analysis's codes
#include "../../../../../inc/djinterp/modules/parsegen/c/glr.h"        // generalized parser
#include "../../../../../inc/djinterp/modules/parsegen/c/grammar.h"    // tokens, handles, sources
#include "../../../../../inc/djinterp/modules/parsegen/c/lower.h"      // lowering
#include "../../../../../inc/djinterp/modules/parsegen/c/lr.h"         // LR tables
#include "../../../../../inc/djinterp/modules/parsegen/c/parsegen.h"   // the domains
#include "../../../../../inc/djinterp/modules/parsegen/c/registry.h"   // the registry
#include "../../../../../inc/djinterp/modules/parsegen/c/rulesets.h"   // FIRST, FOLLOW
#include "../../../../../inc/djinterp/modules/parsegen/c/stage.h"      // operations tables
#include "../../../../../inc/djinterp/modules/parsegen/c/termset.h"    // terminal sets
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t

// tests
#include "../../parse/c/tests_text.h"  // d_tests_parse_text_has

#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)


// D_INTERNAL_TESTS_GENERAL_ITEMS
//   macro: how many diagnostics a section's sink holds.
#define D_INTERNAL_TESTS_GENERAL_ITEMS  256u

// D_INTERNAL_TESTS_GENERAL_TEXT
//   macro: the bytes of message text a section's sink holds.
#define D_INTERNAL_TESTS_GENERAL_TEXT   32768u

// D_INTERNAL_TESTS_GENERAL_WORD
//   macro: the longest word d_internal_words reads, terminator included.
#define D_INTERNAL_TESTS_GENERAL_WORD   32u

// D_INTERNAL_TESTS_GENERAL_PARTS
//   macro: the most symbols in an alternative, and the most alternatives in a
// rule, that d_internal_words reads.
#define D_INTERNAL_TESTS_GENERAL_PARTS  16u

// D_INTERNAL_TESTS_GENERAL_WIDE
//   macro: how many terminals the wide grammar's choice has: past 256.
#define D_INTERNAL_TESTS_GENERAL_WIDE   300u

// dj_tests_general_kit
//   struct: what every section needs: an arena, and a sink over storage of
// its own.
struct dj_tests_general_kit
{
    struct dj_arena            arena;
    struct dj_parse_diag_sink  sink;
    struct dj_parse_diagnostic items[D_INTERNAL_TESTS_GENERAL_ITEMS];
    char                       text[D_INTERNAL_TESTS_GENERAL_TEXT];
};

// dj_tests_general_emitted
//   struct: what a backend written here was handed: the last plan, and how
// many times it was called.
struct dj_tests_general_emitted
{
    const void* plan;
    uint32_t    calls;
};

// dj_tests_general_spec
//   struct: an ABNF spec made into a reader: the spec's grammar, the one it
// is lowered into, and the reader.
struct dj_tests_general_spec
{
    struct dj_parsegen_grammar     grammar;
    struct dj_parsegen_grammar     lowered;
    struct dj_parsegen_abnf_reader reader;
};

/*
d_internal_kit_open
  Gives a kit its arena and its sink.
*/
static
bool d_internal_kit_open(
    struct dj_tests_general_kit* _kit
)
{
    const struct dj_arena_config config = d_arena_config_default();

    d_parse_diag_sink_init(&_kit->sink, _kit->items,
                           D_INTERNAL_TESTS_GENERAL_ITEMS, _kit->text,
                           D_INTERNAL_TESTS_GENERAL_TEXT);

    return (d_arena_init(&_kit->arena, &config) == D_MEM_OK);
}

/*
d_internal_kit_close
  Releases a kit's arena.
*/
static
void d_internal_kit_close(
    struct dj_tests_general_kit* _kit
)
{
    d_arena_release(&_kit->arena);

    return;
}

/*
d_internal_has
  Whether a kit's sink holds a diagnostic of a domain and code.
*/
static
bool d_internal_has(
    const struct dj_tests_general_kit* _kit,
    int                                _domain,
    int                                _code
)
{
    for (uint32_t at = 0u; at < _kit->sink.count; at++)
    {
        if ( (_kit->items[at].domain == (uint16_t)_domain) &&
             (_kit->items[at].code == (uint16_t)_code)     )
        {
            return true;
        }
    }

    return false;
}

/*
d_internal_spec_open
  Reads an ABNF spec, checks it, and makes a reader of it with the given
starts and reported rules.
*/
static
bool d_internal_spec_open(
    struct dj_tests_general_kit*  _kit,
    struct dj_tests_general_spec* _spec,
    const char*                   _text,
    const char* const*            _starts,
    uint32_t                      _start_count,
    const char* const*            _rules,
    uint32_t                      _rule_count
)
{
    memset(_spec, 0, sizeof(*_spec));

    if ( (d_parsegen_grammar_init_heap(&_spec->grammar, 0u, 0u) != 0) ||
         (d_parsegen_grammar_init_heap(&_spec->lowered, 0u, 0u) != 0) )
    {
        return false;
    }

    return ( (d_parsegen_abnf_read(&_spec->grammar, _text, strlen(_text),
                                   "spec", NULL, &_kit->sink) == 0)  &&
             (d_parsegen_abnf_finish(&_spec->grammar, NULL, &_kit->arena,
                                     &_kit->sink) == 0)              &&
             (d_parsegen_abnf_reader_build(&_spec->grammar, &_spec->lowered,
                                           _starts, _start_count, _rules,
                                           _rule_count, &_kit->arena,
                                           &_spec->reader,
                                           &_kit->sink) == 0)        );
}

/*
d_internal_spec_close
  Releases a spec's grammars.
*/
static
void d_internal_spec_close(
    struct dj_tests_general_spec* _spec
)
{
    d_parsegen_grammar_release(&_spec->grammar);
    d_parsegen_grammar_release(&_spec->lowered);

    return;
}

/*
d_internal_read
  Reads text with a spec's reader.
*/
static
bool d_internal_read(
    struct dj_tests_general_kit*    _kit,
    struct dj_tests_general_spec*   _spec,
    const char*                     _text,
    uint32_t                        _flags,
    struct dj_parsegen_abnf_result* _result
)
{
    return (d_parsegen_abnf_parse(&_spec->reader, _text, strlen(_text),
                                  _flags, NULL, &_kit->arena, _result,
                                  &_kit->sink) == 0);
}

/*
d_internal_read_at
  Reads text with a spec's reader at a binarize setting, quietly.
*/
static
bool d_internal_read_at(
    struct dj_tests_general_kit*    _kit,
    struct dj_tests_general_spec*   _spec,
    const char*                     _text,
    uint32_t                        _flags,
    uint32_t                        _from,
    struct dj_parsegen_abnf_result* _result
)
{
    struct dj_parsegen_parse_options options;

    memset(&options, 0, sizeof(options));
    options.binarize_from = _from;
    options.flags         = D_PARSEGEN_PARSE_QUIET;

    return (d_parsegen_abnf_parse(&_spec->reader, _text, strlen(_text),
                                  _flags, &options, &_kit->arena, _result,
                                  &_kit->sink) == 0);
}

/*
d_internal_count
  How many parses a reading holds, or 0 when it did not match.
*/
static
uint64_t d_internal_count(
    struct dj_tests_general_kit*          _kit,
    const struct dj_parsegen_abnf_result* _result
)
{
    uint64_t count    = 0u;
    int      infinite = 0;

    if (d_parsegen_forest_count(&_result->forest, &_kit->arena, &count,
                                &infinite) != 0)
    {
        return 0u;
    }

    return (infinite) ? UINT64_MAX : count;
}

/*
d_internal_parses
  How many parses a spec gives a text, or 0 when it does not match.
*/
static
uint64_t d_internal_parses(
    struct dj_tests_general_kit*  _kit,
    struct dj_tests_general_spec* _spec,
    const char*                   _text
)
{
    struct dj_parsegen_abnf_result result;

    if (!d_internal_read(_kit, _spec, _text, D_PARSEGEN_ABNF_BEST,
                         &result))
    {
        return 0u;
    }

    return d_internal_count(_kit, &result);
}

/*
d_internal_word
  Reads the next word of a grammar in words, the characters up to a space,
into `_word`. False at the end of the text, or for a word too long.
*/
static
bool d_internal_word(
    const char** _at,
    char*        _word
)
{
    size_t length = 0u;

    while (**_at == ' ')
    {
        (*_at)++;
    }

    while ( (**_at != '\0') &&
            (**_at != ' ')  )
    {
        if (length + 1u >= D_INTERNAL_TESTS_GENERAL_WORD)
        {
            return false;
        }

        _word[length++] = *(*_at)++;
    }

    _word[length] = '\0';

    return (length > 0u);
}

/*
d_internal_symbol
  One word of a body as a node: a rule when it begins with an upper-case
letter; otherwise a terminal - a token, or with `_bytes` a literal of its text.
*/
static
int32_t d_internal_symbol(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _word,
    bool                        _bytes
)
{
    if ( (_word[0] >= 'A') &&
         (_word[0] <= 'Z') )
    {
        return d_parsegen_ref(_grammar, _word);
    }

    return _bytes ? d_parsegen_literal(_grammar, _word)
                  : d_parsegen_token_named(_grammar, _word);
}

/*
d_internal_rule
  Reads one rule's body, after its name and `=`: alternatives split by `|` and
ended by `;`, with `()` for the empty one. The body, or -1.
*/
static
int32_t d_internal_rule(
    struct dj_parsegen_grammar* _grammar,
    const char**                _at,
    bool                        _bytes
)
{
    char     word[D_INTERNAL_TESTS_GENERAL_WORD];
    int32_t  parts[D_INTERNAL_TESTS_GENERAL_PARTS];
    int32_t  alternatives[D_INTERNAL_TESTS_GENERAL_PARTS];
    uint32_t count = 0u;
    uint32_t taken = 0u;

    while (d_internal_word(_at, word))
    {
        const bool bar  = (strcmp(word, "|") == 0);
        const bool stop = (strcmp(word, ";") == 0);

        if ( (!bar) && (!stop) )
        {
            if (count >= D_INTERNAL_TESTS_GENERAL_PARTS)
            {
                return -1;
            }

            if (strcmp(word, "()") != 0)
            {
                parts[count++] = d_internal_symbol(_grammar, word,
                                                   _bytes);
            }

            continue;
        }

        if (taken >= D_INTERNAL_TESTS_GENERAL_PARTS)
        {
            return -1;
        }

        alternatives[taken++] = (count == 0u)
                                ? d_parsegen_empty(_grammar)
                                : d_parsegen_sequence(_grammar, parts, count);
        count                 = 0u;

        if (stop)
        {
            return (taken == 1u)
                   ? alternatives[0]
                   : d_parsegen_unordered(_grammar, alternatives, taken);
        }
    }

    return -1;
}

/*
d_internal_words
  Builds a grammar from words: rules `Name = alternative | ... ;`, the first
the start, each word split from the next by a space.
*/
static
bool d_internal_words(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _text,
    bool                        _bytes
)
{
    const char* at = _text;
    char        name[D_INTERNAL_TESTS_GENERAL_WORD];
    char        equals[D_INTERNAL_TESTS_GENERAL_WORD];

    while (d_internal_word(&at, name))
    {
        if ( (!d_internal_word(&at, equals)) ||
             (strcmp(equals, "=") != 0)           )
        {
            return false;
        }

        const int32_t body = d_internal_rule(_grammar, &at, _bytes);

        if ( (body < 0)                                             ||
             (d_parsegen_rule_add(_grammar, name, body, 0u) != 0)   )
        {
            return false;
        }
    }

    return (d_parsegen_grammar_resolve(_grammar, NULL) == 0);
}

/*
d_internal_put
  Appends text to a buffer at `_at`, as far as it fits; the new end.
*/
static
size_t d_internal_put(
    char*       _out,
    size_t      _size,
    size_t      _at,
    const char* _text
)
{
    while ( (*_text != '\0') &&
            (_at + 1u < _size) )
    {
        _out[_at++] = *_text++;
    }

    _out[_at] = '\0';

    return _at;
}

/*
d_internal_item
  Appends an item, `lhs->a,b,.c`; a dot past the end writes the production
alone.
*/
static
size_t d_internal_item(
    const struct dj_parsegen_tables* _t,
    uint32_t                         _production,
    uint32_t                         _dot,
    char*                            _out,
    size_t                           _size,
    size_t                           _at
)
{
    const uint32_t length = d_parsegen_tables_rhs_length(_t, _production);

    _at = d_internal_put(_out, _size, _at,
                         d_parsegen_tables_symbol_name(
                             _t, _t->production_lhs[_production]));
    _at = d_internal_put(_out, _size, _at, "->");

    for (uint32_t at = 0u; at <= length; at++)
    {
        if (at == _dot)
        {
            _at = d_internal_put(_out, _size, _at, ".");
        }

        if (at < length)
        {
            _at = d_internal_put(
                      _out, _size, _at,
                      d_parsegen_tables_symbol_name(
                          _t, _t->rhs[_t->production_rhs[_production] + at]));
            _at = d_internal_put(_out, _size, _at,
                                 (at + 1u < length) ? "," : "");
        }
    }

    return _at;
}

/*
d_internal_state
  Renders a state as its kernel items, then ` ;` and each action as
`terminal:s`, `terminal:acc` or `terminal:r(production)` - a right-nulled
reduction with its dot - in the tables' order.
*/
static
void d_internal_state(
    const struct dj_parsegen_tables* _t,
    uint32_t                         _state,
    char*                            _out,
    size_t                           _size
)
{
    size_t at = d_internal_put(_out, _size, 0u, "");

    for (uint32_t k = _t->kernel_index[_state];
         k < _t->kernel_index[_state + 1u];
         k++)
    {
        at = d_internal_put(_out, _size, at,
                            (k > _t->kernel_index[_state]) ? "|" : "");
        at = d_internal_item(_t, _t->kernels[k].production,
                             _t->kernels[k].dot, _out, _size, at);
    }

    at = d_internal_put(_out, _size, at, " ;");

    for (uint32_t a = _t->action_index[_state];
         a < _t->action_index[_state + 1u];
         a++)
    {
        const struct dj_parsegen_action* const x = &_t->actions[a];
        const uint32_t full = d_parsegen_tables_rhs_length(_t, x->value);

        at = d_internal_put(_out, _size, at, " ");
        at = d_internal_put(_out, _size, at,
                            d_parsegen_tables_symbol_name(_t,
                                                          x->terminal));

        if (x->kind == (uint16_t)D_PARSEGEN_ACTION_SHIFT)
        {
            at = d_internal_put(_out, _size, at, ":s");
        }
        else if (x->kind == (uint16_t)D_PARSEGEN_ACTION_ACCEPT)
        {
            at = d_internal_put(_out, _size, at, ":acc");
        }
        else
        {
            at = d_internal_put(_out, _size, at, ":r(");
            at = d_internal_item(_t, x->value,
                                 (x->length == full) ? full + 1u
                                                     : x->length,
                                 _out, _size, at);
            at = d_internal_put(_out, _size, at, ")");
        }
    }

    return;
}

/*
d_internal_table
  Whether the tables have exactly the states given, each as
d_internal_state renders it, in any numbering.
*/
static
bool d_internal_table(
    const struct dj_parsegen_tables* _t,
    const char* const*               _states,
    uint32_t                         _count
)
{
    char text[512];

    if ( (!_t)                          ||
         (_t->state_count != _count)    )
    {
        return false;
    }

    for (uint32_t state = 0u; state < _t->state_count; state++)
    {
        uint32_t at = 0u;

        d_internal_state(_t, state, text, sizeof(text));

        while ( (at < _count) &&
                (strcmp(_states[at], text) != 0) )
        {
            at++;
        }

        if (at == _count)
        {
            return false;
        }
    }

    return true;
}

/*
d_internal_set_is
  Whether a set holds exactly the members given.
*/
static
bool d_internal_set_is(
    const struct dj_parsegen_termset* _set,
    const uint32_t*                   _ids,
    uint32_t                          _count
)
{
    if ( (!_set)                                         ||
         (d_parsegen_termset_count(_set) != _count)      )
    {
        return false;
    }

    for (uint32_t at = 0u; at < _count; at++)
    {
        if (!d_parsegen_termset_test(_set, _ids[at]))
        {
            return false;
        }
    }

    return true;
}

/*
d_internal_expression
  Builds the token grammar the LR and rule-set sections share:
    e = e `+` t @1 | t @2 ;  t = `(` e `)` @3 | `id` @4
*/
static
bool d_internal_expression(
    struct dj_parsegen_grammar* _grammar
)
{
    int32_t parts[3];
    int32_t alternatives[2];

    parts[0]        = d_parsegen_ref(_grammar, "e");
    parts[1]        = d_parsegen_token_named(_grammar, "+");
    parts[2]        = d_parsegen_ref(_grammar, "t");
    alternatives[0] = d_parsegen_handle(_grammar,
                                        d_parsegen_sequence(_grammar, parts,
                                                            3u), 1u);
    alternatives[1] = d_parsegen_handle(_grammar,
                                        d_parsegen_ref(_grammar, "t"), 2u);

    if (d_parsegen_rule_add(_grammar, "e",
                            d_parsegen_unordered(_grammar, alternatives, 2u),
                            0u) != 0)
    {
        return false;
    }

    parts[0]        = d_parsegen_token_named(_grammar, "(");
    parts[1]        = d_parsegen_ref(_grammar, "e");
    parts[2]        = d_parsegen_token_named(_grammar, ")");
    alternatives[0] = d_parsegen_handle(_grammar,
                                        d_parsegen_sequence(_grammar, parts,
                                                            3u), 3u);
    alternatives[1] = d_parsegen_handle(_grammar,
                                        d_parsegen_token_named(_grammar,
                                                               "id"), 4u);

    return ( (d_parsegen_rule_add(_grammar, "t",
                                  d_parsegen_unordered(_grammar,
                                                       alternatives, 2u),
                                  0u) == 0)                            &&
             (d_parsegen_grammar_resolve(_grammar, NULL) == 0)         );
}

/*
d_internal_tokens
  A grammar over tokens, its FIRST and FOLLOW sets by rule.
  Tests the following:
  - token terminals are their own node kind, declared once by name
  - FIRST(e) is { `(`, `id` }, and holds neither `+` nor the end
  - FOLLOW(t) holds `+`, `)` and the end, and not `(`
  - handles ride on the alternatives they tag
*/
static
bool d_internal_tokens(void)
{
    struct dj_tests_general_kit  kit;
    struct dj_parsegen_grammar   grammar;
    struct dj_parsegen_rule_sets sets;
    bool                         ok = false;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if ( (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) == 0)  &&
         (d_internal_expression(&grammar))                      &&
         (d_parsegen_rule_sets_compute(&grammar, NULL, 0u, &kit.arena,
                                       &sets, &kit.sink) == 0)  )
    {
        const int32_t plus  = d_parsegen_terminal_find(&grammar, "+");
        const int32_t open  = d_parsegen_terminal_find(&grammar, "(");
        const int32_t close = d_parsegen_terminal_find(&grammar, ")");
        const int32_t id    = d_parsegen_terminal_find(&grammar, "id");
        const struct dj_parsegen_termset* const first =
            d_parsegen_rule_first(&sets, 0u);
        const struct dj_parsegen_termset* const follow =
            d_parsegen_rule_follow(&sets, 1u);

        ok = ( (grammar.terminal_count == 4u)                           &&
               (plus >= 0) && (open >= 0) && (close >= 0) && (id >= 0)  &&
               (sets.tokens != 0u)                                      &&
               (d_parsegen_termset_test(first, (uint32_t)open))         &&
               (d_parsegen_termset_test(first, (uint32_t)id))           &&
               (d_parsegen_termset_count(first) == 2u)                  &&
               (d_parsegen_termset_test(follow, (uint32_t)plus))        &&
               (d_parsegen_termset_test(follow, (uint32_t)close))       &&
               (d_parsegen_termset_test(follow, sets.end))              &&
               (!d_parsegen_termset_test(follow, (uint32_t)open))       &&
               (!d_parsegen_rule_nullable(&sets, 0u))                   );
    }

    d_parsegen_grammar_release(&grammar);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_termset
  Sets of terminals of any width.
  Tests the following:
  - a set of 300 holds members across its words, and iterates them in order
  - union, difference, subset, disjointness and equality
  - sets of different widths are refused, with no change
*/
static
bool d_internal_termset(void)
{
    struct dj_tests_general_kit kit;
    struct dj_parsegen_termset  a;
    struct dj_parsegen_termset  b;
    struct dj_parsegen_termset  narrow;
    bool                        ok = false;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if ( (d_parsegen_termset_alloc(&a, &kit.arena, 300u) == 0)  &&
         (d_parsegen_termset_alloc(&b, &kit.arena, 300u) == 0)  &&
         (d_parsegen_termset_alloc(&narrow, &kit.arena, 10u) == 0) )
    {
        (void)d_parsegen_termset_add(&a, 0u);
        (void)d_parsegen_termset_add(&a, 63u);
        (void)d_parsegen_termset_add(&a, 64u);
        (void)d_parsegen_termset_add(&a, 299u);
        (void)d_parsegen_termset_add(&b, 64u);

        const uint32_t first  = d_parsegen_termset_next(&a, 0u);
        const uint32_t second = d_parsegen_termset_next(&a, first + 1u);
        const uint32_t third  = d_parsegen_termset_next(&a, second + 1u);
        const uint32_t fourth = d_parsegen_termset_next(&a, third + 1u);
        const uint32_t none   = d_parsegen_termset_next(&a, fourth + 1u);

        ok = ( (d_parsegen_termset_count(&a) == 4u)                   &&
               (first == 0u) && (second == 63u) && (third == 64u)     &&
               (fourth == 299u) && (none == D_PARSEGEN_TERMSET_NONE)  &&
               (d_parsegen_termset_subset(&b, &a))                    &&
               (!d_parsegen_termset_disjoint(&a, &b))                 &&
               (d_parsegen_termset_unite(&a, &narrow) == 0)           &&
               (d_parsegen_termset_count(&a) == 4u)                   );

        ok = ( ok                                          &&
               (d_parsegen_termset_subtract(&a, &b) == 1)  &&
               (d_parsegen_termset_disjoint(&a, &b))       &&
               (d_parsegen_termset_unite(&a, &b) == 1)     &&
               (d_parsegen_termset_count(&a) == 4u)        &&
               (!d_parsegen_termset_equal(&a, &b))         );
    }

    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_outside_read
  A frontend written outside parsegen: every text is the one-rule grammar
`s = "x"`.
*/
static
int d_internal_outside_read(
    void*                       _ctx,
    const char*                 _text,
    size_t                      _length,
    const char*                 _source,
    struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*  _diag
)
{
    (void)_ctx;
    (void)_text;
    (void)_length;
    (void)_source;
    (void)_diag;

    return d_parsegen_rule_add(_grammar, "s",
                               d_parsegen_literal(_grammar, "x"), 0u);
}

/*
d_internal_outside_apply
  A pass written outside parsegen: whatever it is given, it writes the
one-rule grammar `t = "y"`.
*/
static
int d_internal_outside_apply(
    void*                             _ctx,
    const struct dj_parsegen_grammar* _in,
    struct dj_parsegen_grammar*       _out,
    struct dj_parse_diag_sink*        _diag
)
{
    (void)_ctx;
    (void)_in;
    (void)_diag;

    return d_parsegen_rule_add(_out, "t",
                               d_parsegen_literal(_out, "y"), 0u);
}

/*
d_internal_stages
  Stages by operations table, selected by capability.
  Tests the following:
  - a frontend written here and the ABNF frontend register side by side
  - a grammar using case-insensitive matching, which the one written here
    rejects, selects ABNF, which then reads
  - the lowering pass runs through its table
  - a pass written here is selected for an ordered choice, which lowering
    rejects, and runs through its table
  - a table too small for its kind is refused
*/
static
bool d_internal_stages(void)
{
    static const struct dj_parsegen_frontend_ops outside_ops =
    {
        (uint32_t)sizeof(struct dj_parsegen_frontend_ops),
        d_internal_outside_read
    };
    static const struct dj_parsegen_frontend_ops short_ops =
    {
        (uint32_t)sizeof(uint32_t),
        d_internal_outside_read
    };
    static const struct dj_parsegen_pass_ops pass_ops =
    {
        (uint32_t)sizeof(struct dj_parsegen_pass_ops),
        d_internal_outside_apply
    };
    struct dj_parsegen_stage       stages[5];
    struct dj_parsegen_stage       outside = d_parsegen_abnf_stage();
    struct dj_parsegen_stage       pass    = d_parsegen_lower_stage();
    const struct dj_parsegen_stage abnf    = d_parsegen_abnf_stage();
    const struct dj_parsegen_stage lower   = d_parsegen_lower_stage();
    struct dj_parsegen_registry    registry;
    struct dj_parsegen_grammar     grammar;
    struct dj_parsegen_grammar     lowered;
    struct dj_parsegen_grammar     other;
    bool                           ok = false;

    outside.name     = "outside";
    outside.provides = D_PARSEGEN_LITERAL_STRING;
    outside.rejects  = D_PARSEGEN_CASE_INSENSITIVE;
    outside.table    = &outside_ops;
    pass.name        = "outside-pass";
    pass.rejects     = 0u;
    pass.table       = &pass_ops;
    d_parsegen_registry_init(&registry, stages, 5u);

    if ( (d_parsegen_registry_add(&registry, &outside) != 0)    ||
         (d_parsegen_registry_add(&registry, &pass) != 0)       ||
         (d_parsegen_registry_add(&registry, &abnf) != 0)       ||
         (d_parsegen_registry_add(&registry, &lower) != 0)      ||
         (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) != 0)  ||
         (d_parsegen_grammar_init_heap(&lowered, 0u, 0u) != 0)  ||
         (d_parsegen_grammar_init_heap(&other, 0u, 0u) != 0)    )
    {
        return false;
    }

    const struct dj_parsegen_stage* const chosen =
        d_parsegen_registry_select(&registry,
                                   (uint32_t)D_PARSEGEN_STAGE_FRONTEND,
                                   D_PARSEGEN_CASE_INSENSITIVE, NULL);
    const char* const text = "s = \"ab\" / %x30-39\n";

    ok = ( (chosen != NULL)                                      &&
           (strcmp(chosen->name, "abnf") == 0)                   &&
           (d_parsegen_frontend_read(chosen, text, strlen(text), "t",
                                     &grammar, NULL) == 0)       &&
           (d_parsegen_pass_apply(&lower, &grammar, &lowered,
                                  NULL) == 0)                    &&
           ((lowered.flags & D_PARSEGEN_GRAMMAR_LOWERED) != 0u)  &&
           (d_parsegen_frontend_read(&outside, "", 0u, "t", &other,
                                     NULL) == 0)                 &&
           (d_parsegen_rule_index(&other, "s") == 0)             );

    // a pass for an ordered choice, which lowering cannot mean
    const struct dj_parsegen_stage* const ordered =
        d_parsegen_registry_select(&registry,
                                   (uint32_t)D_PARSEGEN_STAGE_PASS,
                                   D_PARSEGEN_ORDERED_CHOICE, NULL);

    d_parsegen_grammar_reset(&other);
    ok = ( ok                                            &&
           (ordered != NULL)                             &&
           (strcmp(ordered->name, "outside-pass") == 0)  &&
           (d_parsegen_pass_apply(ordered, &grammar, &other,
                                  NULL) == 0)            &&
           (d_parsegen_rule_index(&other, "t") == 0)     );

    // a table that claims less than its kind's size is never called
    outside.table = &short_ops;
    ok = ( ok                                     &&
           (d_parsegen_frontend_read(&outside, "", 0u, "t", &other,
                                     NULL) != 0)  &&
           (other.rule_count == 1u)               );

    d_parsegen_grammar_release(&other);
    d_parsegen_grammar_release(&grammar);
    d_parsegen_grammar_release(&lowered);

    return ok;
}

/*
d_internal_toy_emit
  A backend written here: counts its calls and keeps the plan it was handed in
its context, a dj_tests_general_emitted, and hands back the two bytes "ok".
*/
static
int d_internal_toy_emit(
    void*                      _ctx,
    const void*                _plan,
    struct dj_arena*           _arena,
    const void**               _bytes,
    size_t*                    _size,
    struct dj_parse_diag_sink* _diag
)
{
    struct dj_tests_general_emitted* const emitted =
        (struct dj_tests_general_emitted*)_ctx;

    (void)_arena;
    (void)_diag;
    emitted->plan = _plan;
    emitted->calls++;
    *_bytes       = "ok";
    *_size        = 2u;

    return 0;
}

/*
d_internal_stage_calls
  The family and backend calls, through the LR stage and a backend written
here; no test called either before.
  Tests the following:
  - the LR stage is a family that provides left recursion and rejects an
    ordered choice
  - a plan through it is the grammar's tables, with no conflict
  - a backend's emit is handed the plan and its own context, and its bytes
    come back
  - each call refuses a stage of the other kind, a table whose size does not
    reach its entry, and a NULL entry, calling nothing and reporting why
*/
static
bool d_internal_stage_calls(void)
{
    static const struct dj_parsegen_backend_ops toy_ops =
    {
        (uint32_t)sizeof(struct dj_parsegen_backend_ops),
        d_internal_toy_emit
    };
    static const struct dj_parsegen_backend_ops no_emit =
    {
        (uint32_t)sizeof(struct dj_parsegen_backend_ops),
        NULL
    };
    static const struct dj_parsegen_family_ops short_ops =
    {
        (uint32_t)sizeof(uint32_t),
        NULL
    };
    struct dj_tests_general_kit      kit;
    struct dj_tests_general_emitted  emitted = { NULL, 0u };
    struct dj_parsegen_grammar       grammar;
    struct dj_parsegen_grammar       lowered;
    const struct dj_parsegen_stage   lr      = d_parsegen_lr_stage();
    struct dj_parsegen_stage         family  = d_parsegen_lr_stage();
    struct dj_parsegen_stage         backend;
    const void*                      plan    = NULL;
    const void*                      bytes   = NULL;
    size_t                           size    = 0u;
    bool                             ok;

    memset(&grammar, 0, sizeof(grammar));
    memset(&lowered, 0, sizeof(lowered));

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    memset(&backend, 0, sizeof(backend));
    backend.name  = "toy";
    backend.kind  = (uint32_t)D_PARSEGEN_STAGE_BACKEND;
    backend.table = &toy_ops;
    backend.ctx   = &emitted;
    family.table  = &short_ops;
    ok = ( (strcmp(lr.name, "lr") == 0)                                  &&
           (lr.kind == (uint32_t)D_PARSEGEN_STAGE_FAMILY)                &&
           ((lr.provides & D_PARSEGEN_LEFT_RECURSION) != 0u)             &&
           ((lr.rejects & D_PARSEGEN_ORDERED_CHOICE) != 0u)              &&
           (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) == 0)         &&
           (d_parsegen_grammar_init_heap(&lowered, 0u, 0u) == 0)         &&
           (d_internal_words(&grammar, "S = a S | b ;", false))          &&
           (d_parsegen_lower(&grammar, &lowered, NULL, &kit.sink) == 0)  &&
           (d_parsegen_family_plan(&lr, &lowered, NULL, &kit.arena,
                                   &plan, &kit.sink) == 0)               &&
           (plan != NULL)                                                &&
           (((const struct dj_parsegen_tables*)plan)->conflict_count ==
            0u)                                                          &&
           (d_parsegen_backend_emit(&backend, plan, &kit.arena, &bytes,
                                    &size, &kit.sink) == 0)              &&
           (emitted.plan == plan) && (emitted.calls == 1u)               &&
           (size == 2u) && (memcmp(bytes, "ok", 2u) == 0)                &&
           (kit.sink.count == 0u)                                        );

    // a stage of the other kind, each way, then a short table
    ok = ( ok                                                 &&
           (d_parsegen_family_plan(&backend, &lowered, NULL, &kit.arena,
                                   &plan, &kit.sink) == -1)   &&
           (d_parsegen_backend_emit(&lr, plan, &kit.arena, &bytes,
                                    &size, &kit.sink) == -1)  &&
           (d_parsegen_family_plan(&family, &lowered, NULL, &kit.arena,
                                   &plan, &kit.sink) == -1)   );

    // a table long enough whose entry is NULL
    backend.table = &no_emit;
    ok = ( ok                                                 &&
           (d_parsegen_backend_emit(&backend, plan, &kit.arena, &bytes,
                                    &size, &kit.sink) == -1)  &&
           (emitted.calls == 1u) && (kit.sink.count == 4u)    &&
           (d_parse_diag_find(&kit.sink,
                              (uint16_t)D_PARSEGEN_DIAG_DOMAIN_REGISTRY,
                              (uint16_t)D_PARSEGEN_DIAG_REGISTRY_WRONG_KIND,
                              0u) == 0)                       &&
           (d_parse_diag_find(&kit.sink,
                              (uint16_t)D_PARSEGEN_DIAG_DOMAIN_REGISTRY,
                              (uint16_t)D_PARSEGEN_DIAG_REGISTRY_WRONG_KIND,
                              1u) == 1)                       &&
           (d_parse_diag_find(&kit.sink,
                              (uint16_t)D_PARSEGEN_DIAG_DOMAIN_REGISTRY,
                              (uint16_t)D_PARSEGEN_DIAG_REGISTRY_NO_OPERATIONS,
                              0u) == 2)                       &&
           (d_parse_diag_find(&kit.sink,
                              (uint16_t)D_PARSEGEN_DIAG_DOMAIN_REGISTRY,
                              (uint16_t)D_PARSEGEN_DIAG_REGISTRY_NO_OPERATIONS,
                              3u) == 3)                       );

    d_parsegen_grammar_release(&grammar);
    d_parsegen_grammar_release(&lowered);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_tagged
  A spec built by calls rather than read from ABNF: `s = "a" @7 / "b" @9`, its
alternatives tagged with handles, lowered and made into a reader.
*/
static
bool d_internal_tagged(
    struct dj_tests_general_kit*  _kit,
    struct dj_tests_general_spec* _spec
)
{
    int32_t alternatives[2];

    memset(_spec, 0, sizeof(*_spec));

    if ( (d_parsegen_grammar_init_heap(&_spec->grammar, 0u, 0u) != 0) ||
         (d_parsegen_grammar_init_heap(&_spec->lowered, 0u, 0u) != 0) )
    {
        return false;
    }

    alternatives[0] = d_parsegen_handle(&_spec->grammar,
                                        d_parsegen_literal(&_spec->grammar,
                                                           "a"), 7u);
    alternatives[1] = d_parsegen_handle(&_spec->grammar,
                                        d_parsegen_literal(&_spec->grammar,
                                                           "b"), 9u);

    return ( (d_parsegen_rule_add(&_spec->grammar, "s",
                                  d_parsegen_unordered(&_spec->grammar,
                                                       alternatives, 2u),
                                  0u) == 0)                            &&
             (d_parsegen_grammar_resolve(&_spec->grammar, NULL) == 0)  &&
             (d_parsegen_abnf_reader_build(&_spec->grammar,
                                           &_spec->lowered, NULL, 0u, NULL,
                                           0u, &_kit->arena, &_spec->reader,
                                           &_kit->sink) == 0)          );
}

/*
d_internal_bnf_text
  A production's canonical text, and a family's handle; no test read either
before.
  Tests the following:
  - each production of `e = e "-" e / d` and `d = %x30-39` writes as a
    declared conflict names it, its rule's name first
  - a short buffer is cut and terminated, and the whole length still comes
    back, as it does for no buffer; no grammar writes nothing
  - a parse's family carries the handle its alternative was given, and the
    top family, a family past the end and no forest carry none
*/
static
bool d_internal_bnf_text(void)
{
    struct dj_tests_general_kit  kit;
    struct dj_tests_general_spec spec;
    struct dj_tests_general_spec tagged;
    struct dj_parsegen_forest    forest;
    char                         text[64];
    char                         cut[4];
    bool                         ok = false;

    memset(&tagged, 0, sizeof(tagged));

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if (d_internal_spec_open(&kit, &spec,
                             "e = e \"-\" e / d\nd = %x30-39\n",
                             NULL, 0u, NULL, 0u))
    {
        const struct dj_parsegen_grammar* const low = &spec.lowered;
        const int32_t first  = d_parsegen_bnf_production(low, 0u, 0u);
        const int32_t second = d_parsegen_bnf_production(low, 0u, 1u);
        const int32_t digit  = d_parsegen_bnf_production(low, 1u, 0u);
        const size_t  length = d_parsegen_bnf_production_text(low, 0u, first,
                                                              text,
                                                              sizeof(text));

        ok = ( (length == 14u)                                        &&
               (strcmp(text, "e = e `[\\-]` e") == 0)                 &&
               (d_parsegen_bnf_production_text(low, 0u, first, cut,
                                               sizeof(cut)) == 14u)   &&
               (strcmp(cut, "e =") == 0)                              &&
               (d_parsegen_bnf_production_text(low, 0u, first, NULL,
                                               0u) == 14u)            &&
               (d_parsegen_bnf_production_text(low, 0u, second, text,
                                               sizeof(text)) == 5u)   &&
               (strcmp(text, "e = d") == 0)                           &&
               (d_parsegen_bnf_production_text(low, 1u, digit, text,
                                               sizeof(text)) == 11u)  &&
               (strcmp(text, "d = `[0-9]`") == 0)                     &&
               (d_parsegen_bnf_production_text(NULL, 0u, first, text,
                                               sizeof(text)) == 0u)   &&
               (text[0] == '\0')                                      );
    }

    d_internal_spec_close(&spec);

    // the tagged grammar, parsed once by each alternative
    ok = ( ok                                                            &&
           (d_internal_tagged(&kit, &tagged))                            &&
           (d_parsegen_parse_bytes(tagged.reader.tables, "b", 1u, NULL,
                                   &kit.arena, &forest, NULL) == 0)      &&
           (forest.family_count == 2u)                                   &&
           (d_parsegen_forest_handle(&forest, 0u) == 9u)                 &&
           (d_parsegen_forest_handle(&forest,
                                     forest.nodes[forest.top]
                                         .first_family) ==
            D_PARSEGEN_NO_HANDLE)                                        &&
           (d_parsegen_forest_handle(&forest, forest.family_count) ==
            D_PARSEGEN_NO_HANDLE)                                        &&
           (d_parsegen_forest_handle(NULL, 0u) == D_PARSEGEN_NO_HANDLE)  &&
           (d_parsegen_parse_bytes(tagged.reader.tables, "a", 1u, NULL,
                                   &kit.arena, &forest, NULL) == 0)      &&
           (d_parsegen_forest_handle(&forest, 0u) == 7u)                 );

    d_internal_spec_close(&tagged);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_lower
  EBNF lowered to BNF, the language kept, each production's origin.
  Tests the following:
  - every production is a handle node whose symbols are references and tokens
  - generated helpers are marked, and their names carry their kind
  - a bounded repeat keeps its bounds: aa and aaa match, a and aaaa do not
  - an optional and a group are kept: b is optional, c or d required
  - the rendering names each production's origin
*/
static
bool d_internal_lower(void)
{
    struct dj_tests_general_kit  kit;
    struct dj_tests_general_spec spec;
    char                         rendered[4096];
    int32_t                      symbols[8];
    bool                         ok       = false;
    uint32_t                     helpers  = 0u;
    uint32_t                     produced = 0u;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if (d_internal_spec_open(&kit, &spec,
                             "s = 2*3\"a\" [\"b\"] (\"c\" / \"d\")\n",
                             NULL, 0u, NULL, 0u))
    {
        const struct dj_parsegen_grammar* const low = &spec.lowered;

        for (uint32_t rule = 0u; rule < low->rule_count; rule++)
        {
            int32_t production = d_parsegen_bnf_production(low, rule, 0u);

            helpers += ((low->rules[rule].flags &
                         D_PARSEGEN_RULE_GENERATED) != 0u) ? 1u : 0u;

            for (uint32_t index = 1u; production != D_PARSEGEN_NO_NODE;
                 index++)
            {
                const uint32_t count = d_parsegen_bnf_symbols(low,
                                                              production,
                                                              symbols, 8u);

                for (uint32_t at = 0u; (at < count) && (at < 8u); at++)
                {
                    const uint16_t kind = low->nodes[symbols[at]].kind;

                    produced += ( (kind == (uint16_t)D_PARSEGEN_NODE_REF)   ||
                                  (kind == (uint16_t)D_PARSEGEN_NODE_TOKEN) )
                                ? 0u : 1000u;
                }

                produced  += (low->nodes[production].kind ==
                              (uint16_t)D_PARSEGEN_NODE_HANDLE) ? 1u : 1000u;
                production = d_parsegen_bnf_production(low, rule, index);
            }
        }

        (void)d_parsegen_bnf_render(low, &spec.grammar, rendered,
                                    sizeof(rendered));

        ok = ( (helpers > 0u) && (produced > 0u) && (produced < 1000u)  &&
               (strstr(rendered, "rng.") != NULL)                       &&
               (strstr(rendered, "opt.") != NULL)                       &&
               (strstr(rendered, "<- repeat") != NULL)                  &&
               (d_internal_parses(&kit, &spec, "aac") == 1u)            &&
               (d_internal_parses(&kit, &spec, "aaabd") == 1u)          &&
               (d_internal_parses(&kit, &spec, "ac") == 0u)             &&
               (d_internal_parses(&kit, &spec, "aaaac") == 0u)          &&
               (d_internal_parses(&kit, &spec, "aab") == 0u)       );
    }

    d_internal_spec_close(&spec);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_compose
  Specs composed by name, and a hash blind to their order.
  Tests the following:
  - the same rules from the same source, read in another order and with the
    same start, hash the same
  - a rule two sources define the same way is one rule
  - a rule two sources define differently is an error
  - another source may extend a rule only when it is open
*/
static
bool d_internal_compose(void)
{
    static const char* const one   = "a = \"x\" / b\nb = \"y\"\n";
    static const char* const two   = "b = \"y\"\na = b / \"x\"\n";
    static const char* const same  = "b = \"y\"\n";
    static const char* const other = "b = \"z\"\n";
    static const char* const more  = "a =/ \"w\"\n";
    struct dj_tests_general_kit     kit;
    struct dj_parsegen_grammar      first;
    struct dj_parsegen_grammar      second;
    struct dj_parsegen_abnf_options open;
    bool                            ok = false;

    memset(&open, 0, sizeof(open));
    open.flags = D_PARSEGEN_ABNF_OPEN;

    if ( (!d_internal_kit_open(&kit))                         ||
         (d_parsegen_grammar_init_heap(&first, 0u, 0u) != 0)  ||
         (d_parsegen_grammar_init_heap(&second, 0u, 0u) != 0)  )
    {
        return false;
    }

    ok = ( (d_parsegen_abnf_read(&first, one, strlen(one), "one", NULL,
                                 &kit.sink) == 0)               &&
           (d_parsegen_abnf_read(&second, two, strlen(two), "one", NULL,
                                 &kit.sink) == 0)               &&
           (d_parsegen_grammar_set_start(&second, "a") == 0)    &&
           (d_parsegen_grammar_hash(&first) ==
            d_parsegen_grammar_hash(&second))                   &&
           (d_parsegen_abnf_read(&first, same, strlen(same), "three",
                                 NULL, &kit.sink) == 0)         &&
           (first.rule_count == 2u)                             &&
           (d_parsegen_abnf_read(&first, other, strlen(other), "four",
                                 NULL, &kit.sink) != 0)         &&
           (d_internal_has(&kit, D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                           D_PARSEGEN_DIAG_GRAMMAR_REDEFINED))  &&
           (d_parsegen_abnf_read(&first, more, strlen(more), "five", NULL,
                                 &kit.sink) != 0)               &&
           (d_internal_has(&kit, D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                           D_PARSEGEN_DIAG_GRAMMAR_NOT_OPEN))   );

    // the same, with the rules open to every source
    d_parsegen_grammar_release(&second);
    ok = ( ok                                                    &&
           (d_parsegen_grammar_init_heap(&second, 0u, 0u) == 0)  &&
           (d_parsegen_abnf_read(&second, one, strlen(one), "one", &open,
                                 &kit.sink) == 0)                &&
           (d_parsegen_abnf_read(&second, more, strlen(more), "five",
                                 NULL, &kit.sink) == 0)          &&
           (d_parsegen_abnf_finish(&second, NULL, &kit.arena,
                                   &kit.sink) == 0)              );

    d_parsegen_grammar_release(&first);
    d_parsegen_grammar_release(&second);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_dangling
  Builds the dangling-else grammar over tokens:
    s = `if` `c` `then` s @1 | `if` `c` `then` s `else` s @2 | `x` @3
*/
static
bool d_internal_dangling(
    struct dj_parsegen_grammar* _grammar
)
{
    int32_t short_form[4];
    int32_t long_form[6];
    int32_t alternatives[3];

    short_form[0] = d_parsegen_token_named(_grammar, "if");
    short_form[1] = d_parsegen_token_named(_grammar, "c");
    short_form[2] = d_parsegen_token_named(_grammar, "then");
    short_form[3] = d_parsegen_ref(_grammar, "s");
    long_form[0]  = d_parsegen_token_named(_grammar, "if");
    long_form[1]  = d_parsegen_token_named(_grammar, "c");
    long_form[2]  = d_parsegen_token_named(_grammar, "then");
    long_form[3]  = d_parsegen_ref(_grammar, "s");
    long_form[4]  = d_parsegen_token_named(_grammar, "else");
    long_form[5]  = d_parsegen_ref(_grammar, "s");
    alternatives[0] =
        d_parsegen_handle(_grammar, d_parsegen_sequence(_grammar, short_form,
                                                        4u), 1u);
    alternatives[1] =
        d_parsegen_handle(_grammar, d_parsegen_sequence(_grammar, long_form,
                                                        6u), 2u);
    alternatives[2] =
        d_parsegen_handle(_grammar, d_parsegen_token_named(_grammar, "x"),
                          3u);

    return ( (d_parsegen_rule_add(_grammar, "s",
                                  d_parsegen_unordered(_grammar,
                                                       alternatives, 3u),
                                  0u) == 0)                            &&
             (d_parsegen_grammar_resolve(_grammar, NULL) == 0)         );
}

/*
d_internal_build
  Lowers a grammar and builds its tables.
*/
static
int d_internal_build(
    struct dj_tests_general_kit*       _kit,
    const struct dj_parsegen_grammar*  _grammar,
    struct dj_parsegen_grammar*        _lowered,
    uint32_t                           _kind,
    uint32_t                           _flags,
    const struct dj_parsegen_tables**  _tables
)
{
    struct dj_parsegen_lr_options options;

    memset(&options, 0, sizeof(options));
    options.kind  = _kind;
    options.flags = _flags;
    *_tables      = NULL;

    if (d_parsegen_lower(_grammar, _lowered, NULL, &_kit->sink) != 0)
    {
        return -2;
    }

    return d_parsegen_lr_build(_lowered, &options, &_kit->arena, NULL,
                               _tables, &_kit->sink);
}

/*
d_internal_mysterious
  Builds the grammar LALR merges into a conflict that LR(1) does not have:
    s = `a` p `d` | `a` q `e` | `b` p `e` | `b` q `d` ;  p = `c` ;  q = `c`
*/
static
bool d_internal_mysterious(
    struct dj_parsegen_grammar* _grammar
)
{
    static const char* const firsts[4] = { "a", "a", "b", "b" };
    static const char* const middle[4] = { "p", "q", "p", "q" };
    static const char* const lasts[4]  = { "d", "e", "e", "d" };
    int32_t alternatives[4];

    for (uint32_t at = 0u; at < 4u; at++)
    {
        int32_t parts[3];

        parts[0]         = d_parsegen_token_named(_grammar, firsts[at]);
        parts[1]         = d_parsegen_ref(_grammar, middle[at]);
        parts[2]         = d_parsegen_token_named(_grammar, lasts[at]);
        alternatives[at] = d_parsegen_sequence(_grammar, parts, 3u);
    }

    return ( (d_parsegen_rule_add(_grammar, "s",
                                  d_parsegen_unordered(_grammar,
                                                       alternatives, 4u),
                                  0u) == 0)                     &&
             (d_parsegen_rule_add(_grammar, "p",
                                  d_parsegen_token_named(_grammar, "c"),
                                  0u) == 0)                     &&
             (d_parsegen_rule_add(_grammar, "q",
                                  d_parsegen_token_named(_grammar, "c"),
                                  0u) == 0)                     &&
             (d_parsegen_grammar_resolve(_grammar, NULL) == 0)  );
}

/*
d_internal_lr_ielr
  LALR's merged conflict, which IELR's split states do not have.
  Tests the following:
  - LALR reports a conflict on the grammar
  - IELR reports none, with more states than LALR
*/
static
bool d_internal_lr_ielr(void)
{
    struct dj_tests_general_kit      kit;
    struct dj_parsegen_grammar       grammar;
    struct dj_parsegen_grammar       lowered;
    const struct dj_parsegen_tables* lalr = NULL;
    const struct dj_parsegen_tables* ielr = NULL;
    bool                             ok   = false;

    memset(&lowered, 0, sizeof(lowered));

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if ( (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) == 0)  &&
         (d_parsegen_grammar_init_heap(&lowered, 0u, 0u) == 0)  &&
         (d_internal_mysterious(&grammar))                 )
    {
        (void)d_internal_build(&kit, &grammar, &lowered,
                               D_PARSEGEN_LR_LALR,
                               D_PARSEGEN_LR_NO_EXAMPLES, &lalr);
        (void)d_internal_build(&kit, &grammar, &lowered,
                               D_PARSEGEN_LR_IELR,
                               D_PARSEGEN_LR_NO_EXAMPLES, &ielr);

        ok = ( (lalr != NULL) && (ielr != NULL)         &&
               (lalr->conflict_count > 0u)              &&
               (ielr->conflict_count == 0u)             &&
               (ielr->state_count > lalr->state_count)  );
    }

    d_parsegen_grammar_release(&grammar);
    d_parsegen_grammar_release(&lowered);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_lr_conflicts
  A conflict reported with a counterexample, declared, and
dumped.
  Tests the following:
  - the dangling else is one shift-reduce conflict on `else`, undeclared
  - its counterexample unifies, and renders with the dot
  - declared by its handle, it is no longer an error
  - the dump names the states
*/
static
bool d_internal_lr_conflicts(void)
{
    struct dj_tests_general_kit       kit;
    struct dj_parsegen_grammar        grammar;
    struct dj_parsegen_grammar        lowered;
    struct dj_parsegen_counterexample example;
    const struct dj_parsegen_tables*  tables = NULL;
    char                              text[2048];
    bool                              ok     = false;

    memset(&lowered, 0, sizeof(lowered));

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if ( (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) == 0)     &&
         (d_parsegen_grammar_init_heap(&lowered, 0u, 0u) == 0)     &&
         (d_internal_dangling(&grammar))                           &&
         (d_internal_build(&kit, &grammar, &lowered,
                           D_PARSEGEN_LR_IELR, 0u, &tables) != 0)  &&
         (tables != NULL)                                          )
    {
        ok = ( (tables->conflict_count == 1u)                             &&
               (tables->undeclared_count == 1u)                           &&
               (tables->conflicts[0].second == D_PARSEGEN_LR_NONE)        &&
               (strcmp(d_parsegen_tables_symbol_name(
                           tables, tables->conflicts[0].terminal),
                       "else") == 0)                                      &&
               (d_parsegen_lr_counterexample(tables, 0u, 0u, &kit.arena,
                                             &example) == 0)              &&
               (example.unifying != 0u)                                   &&
               (d_parsegen_counterexample_render(tables, &example, NULL,
                                                 NULL, text,
                                                 sizeof(text)) > 0u)      &&
               (strstr(text, "\xe2\x80\xa2") != NULL)                     &&
               (d_parsegen_tables_dump(tables, text, sizeof(text)) > 0u)  &&
               (strstr(text, "state") != NULL)                            );

        ok = ( ok                                        &&
               (d_parsegen_grammar_expect(&grammar, "@1", NULL,
                                          "else") == 0)  &&
               (d_internal_build(&kit, &grammar, &lowered,
                                 D_PARSEGEN_LR_IELR,
                                 D_PARSEGEN_LR_NO_EXAMPLES,
                                 &tables) == 0)          &&
               (tables != NULL)                          &&
               (tables->conflict_count == 1u)            &&
               (tables->undeclared_count == 0u)          );
    }

    d_parsegen_grammar_release(&grammar);
    d_parsegen_grammar_release(&lowered);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_sets_428
  Whether grammar 4.28's nullable flags, FIRST and FOLLOW sets are the
textbook's, given the ids of `+`, `*`, `(`, `)` and `x`, in that order, in the
sets' domain.
*/
static
bool d_internal_sets_428(
    const struct dj_parsegen_grammar*   _grammar,
    const struct dj_parsegen_rule_sets* _sets,
    const uint32_t*                     _id
)
{
    static const char* const names[5] = { "E", "E2", "T", "T2", "F" };
    static const uint32_t    first_count[5]  = { 2u, 1u, 2u, 1u, 2u };
    static const uint32_t    follow_count[5] = { 2u, 2u, 3u, 3u, 4u };
    static const bool        nullable[5] = { false, true, false, true, false };
    const uint32_t end = _sets->end;
    const uint32_t first[5][2] = { { _id[2], _id[4] }, { _id[0], 0u },
                                   { _id[2], _id[4] }, { _id[1], 0u },
                                   { _id[2], _id[4] } };
    const uint32_t follow[5][4] = { { _id[3], end, 0u, 0u },
                                    { _id[3], end, 0u, 0u },
                                    { _id[0], _id[3], end, 0u },
                                    { _id[0], _id[3], end, 0u },
                                    { _id[0], _id[1], _id[3], end } };

    for (uint32_t at = 0u; at < 5u; at++)
    {
        const int32_t rule = d_parsegen_rule_index(_grammar, names[at]);

        if ( (rule < 0)                           ||
             ((d_parsegen_rule_nullable(_sets, (uint32_t)rule) != 0) !=
              nullable[at])                       ||
             (!d_internal_set_is(
                  d_parsegen_rule_first(_sets, (uint32_t)rule),
                  first[at], first_count[at]))    ||
             (!d_internal_set_is(
                  d_parsegen_rule_follow(_sets, (uint32_t)rule),
                  follow[at], follow_count[at]))  )
        {
            return false;
        }
    }

    return true;
}

/*
d_internal_follow_428
  Grammar 4.28's sets, over tokens and over bytes.
*/
static
bool d_internal_follow_428(
    struct dj_tests_general_kit* _kit
)
{
    static const char* const text =
        "E = T E2 ; E2 = + T E2 | () ; T = F T2 ; T2 = * F T2 | () ; "
        "F = ( E ) | x ;";
    static const char* const marks[5] = { "+", "*", "(", ")", "x" };
    struct dj_parsegen_grammar   tokens;
    struct dj_parsegen_grammar   bytes;
    struct dj_parsegen_rule_sets token_sets;
    struct dj_parsegen_rule_sets byte_sets;
    uint32_t                     token_ids[5];
    uint32_t                     byte_ids[5];
    bool                         ok   = false;

    memset(&bytes, 0, sizeof(bytes));

    for (uint32_t at = 0u; at < 5u; at++)
    {
        byte_ids[at] = (uint32_t)(unsigned char)marks[at][0];
    }

    if ( (d_parsegen_grammar_init_heap(&tokens, 0u, 0u) == 0)           &&
         (d_parsegen_grammar_init_heap(&bytes, 0u, 0u) == 0)            &&
         (d_internal_words(&tokens, text, false))                       &&
         (d_internal_words(&bytes, text, true))                         &&
         (d_parsegen_rule_sets_compute(&tokens, NULL, 0u, &_kit->arena,
                                       &token_sets, &_kit->sink) == 0)  &&
         (d_parsegen_rule_sets_compute(&bytes, NULL, 0u, &_kit->arena,
                                       &byte_sets, &_kit->sink) == 0)   )
    {
        ok = true;

        for (uint32_t at = 0u; at < 5u; at++)
        {
            const int32_t id = d_parsegen_terminal_find(&tokens, marks[at]);

            ok          = ok && (id >= 0);
            token_ids[at] = (uint32_t)id;
        }

        ok = ( ok                                &&
               (token_sets.tokens != 0u)         &&
               (byte_sets.tokens == 0u)          &&
               (byte_sets.end == 256u)           &&
               (d_internal_sets_428(&tokens, &token_sets,
                                    token_ids))  &&
               (d_internal_sets_428(&bytes, &byte_sets,
                                    byte_ids))   );
    }

    d_parsegen_grammar_release(&tokens);
    d_parsegen_grammar_release(&bytes);

    return ok;
}

/*
d_internal_tables_of
  Lowers a grammar in words, of tokens, and builds its tables of a kind, with no
counterexamples; the tables, or NULL.
*/
static
const struct dj_parsegen_tables* d_internal_tables_of(
    struct dj_tests_general_kit* _kit,
    const char*                  _text,
    uint32_t                     _kind
)
{
    struct dj_parsegen_grammar       grammar;
    struct dj_parsegen_grammar       lowered;
    const struct dj_parsegen_tables* tables = NULL;

    memset(&lowered, 0, sizeof(lowered));

    if ( (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) == 0)  &&
         (d_parsegen_grammar_init_heap(&lowered, 0u, 0u) == 0)  &&
         (d_internal_words(&grammar, _text, false))        )
    {
        (void)d_internal_build(_kit, &grammar, &lowered, _kind,
                               D_PARSEGEN_LR_NO_EXAMPLES, &tables);
    }

    d_parsegen_grammar_release(&grammar);
    d_parsegen_grammar_release(&lowered);

    return tables;
}

/*
d_internal_textbook
  The textbook grammars' sets and tables - Aho, Lam, Sethi and Ullman, second
edition - in any numbering of states.
  Tests the following:
  - FIRST and FOLLOW of grammar 4.28, over tokens and over bytes
  - the SLR(1) table of grammar 4.1, figure 4.37
  - the LALR(1) table of grammar 4.55, figure 4.43, and IELR(1) splitting none
    of its 7 states
  - grammar 4.49's 10 states: LALR(1)'s lookaheads, and the conflict on `=`
    that SLR(1) and LR(0) have and the grammar does not
*/
static
bool d_internal_textbook(void)
{
    static const char* const slr_41[12] = {
        "$accept->.E ; (:s id:s",
        "F->(,.E,) ; (:s id:s",
        "F->id. ; $end:r(F->id) ):r(F->id) *:r(F->id) +:r(F->id)",
        "$accept->E.|E->E,.+,T ; $end:acc +:s",
        "T->F. ; $end:r(T->F) ):r(T->F) *:r(T->F) +:r(T->F)",
        "E->T.|T->T,.*,F ; $end:r(E->T) ):r(E->T) *:s +:r(E->T)",
        "E->E,.+,T|F->(,E,.) ; ):s +:s",
        "E->E,+,.T ; (:s id:s",
        "T->T,*,.F ; (:s id:s",
        "F->(,E,). ; $end:r(F->(,E,)) ):r(F->(,E,)) *:r(F->(,E,)) "
            "+:r(F->(,E,))",
        "E->E,+,T.|T->T,.*,F ; $end:r(E->E,+,T) ):r(E->E,+,T) *:s "
            "+:r(E->E,+,T)",
        "T->T,*,F. ; $end:r(T->T,*,F) ):r(T->T,*,F) *:r(T->T,*,F) "
            "+:r(T->T,*,F)" };
    static const char* const lalr_455[7] = {
        "$accept->.S ; c:s d:s",
        "C->c,.C ; c:s d:s",
        "C->d. ; $end:r(C->d) c:r(C->d) d:r(C->d)",
        "S->C,.C ; c:s d:s",
        "$accept->S. ; $end:acc",
        "C->c,C. ; $end:r(C->c,C) c:r(C->c,C) d:r(C->c,C)",
        "S->C,C. ; $end:r(S->C,C)" };
    static const char* const lalr_449[10] = {
        "$accept->.S ; *:s id:s",
        "L->*,.R ; *:s id:s",
        "L->id. ; $end:r(L->id) =:r(L->id)",
        "R->L.|S->L,.=,R ; $end:r(R->L) =:s",
        "S->R. ; $end:r(S->R)",
        "$accept->S. ; $end:acc",
        "R->L. ; $end:r(R->L) =:r(R->L)",
        "L->*,R. ; $end:r(L->*,R) =:r(L->*,R)",
        "S->L,=,.R ; *:s id:s",
        "S->L,=,R. ; $end:r(S->L,=,R)" };
    static const char* const g41  =
        "E = E + T | T ; T = T * F | F ; F = ( E ) | id ;";
    static const char* const g449 = "S = L = R | R ; L = * R | id ; R = L ;";
    static const char* const g455 = "S = C C ; C = c C | d ;";
    struct dj_tests_general_kit kit;
    bool                        ok;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    const struct dj_parsegen_tables* const slr41 =
        d_internal_tables_of(&kit, g41, D_PARSEGEN_LR_SLR);
    const struct dj_parsegen_tables* const lalr455 =
        d_internal_tables_of(&kit, g455, D_PARSEGEN_LR_LALR);
    const struct dj_parsegen_tables* const ielr455 =
        d_internal_tables_of(&kit, g455, D_PARSEGEN_LR_IELR);
    const struct dj_parsegen_tables* const lalr449 =
        d_internal_tables_of(&kit, g449, D_PARSEGEN_LR_LALR);
    const struct dj_parsegen_tables* const ielr449 =
        d_internal_tables_of(&kit, g449, D_PARSEGEN_LR_IELR);
    const struct dj_parsegen_tables* const slr449 =
        d_internal_tables_of(&kit, g449, D_PARSEGEN_LR_SLR);
    const struct dj_parsegen_tables* const lr0449 =
        d_internal_tables_of(&kit, g449, D_PARSEGEN_LR_LR0);

    ok = ( (d_internal_follow_428(&kit))                      &&
           (d_internal_table(slr41, slr_41, 12u))             &&
           (slr41->conflict_count == 0u)                      &&
           (d_internal_table(lalr455, lalr_455, 7u))          &&
           (ielr455 != NULL) && (ielr455->state_count == 7u)  &&
           (d_internal_table(lalr449, lalr_449, 10u))         &&
           (lalr449->conflict_count == 0u)                    &&
           (ielr449 != NULL) && (ielr449->conflict_count == 0u)  );

    // SLR(1) and LR(0) reduce R = L on `=` too, where the shift is
    for (uint32_t at = 0u; ok && (at < 2u); at++)
    {
        const struct dj_parsegen_tables* const weak = (at == 0u) ? slr449
                                                                 : lr0449;

        ok = ( (weak != NULL)                                     &&
               (weak->state_count == 10u)                         &&
               (weak->conflict_count == 1u)                       &&
               (weak->undeclared_count == 0u)                     &&
               (weak->conflicts[0].own == 0u)                     &&
               (weak->conflicts[0].second == D_PARSEGEN_LR_NONE)  &&
               (strcmp(d_parsegen_tables_symbol_name(
                           weak, weak->conflicts[0].terminal),
                       "=") == 0)                                 );
    }

    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_example
  An example hook: each terminal as its name in angle brackets, in the
64-byte buffer `_ctx` points to.
*/
static
const char* d_internal_example(
    void*       _ctx,
    uint32_t    _terminal,
    const char* _name
)
{
    char* const out = (char*)_ctx;
    size_t      at  = d_internal_put(out, 64u, 0u, "<");

    (void)_terminal;
    at = d_internal_put(out, 64u, at, _name);
    (void)d_internal_put(out, 64u, at, ">");

    return out;
}

/*
d_internal_capped
  Whether generation under a cap - the options', or an arena's of `_bytes`
when that is not 0 - fails cleanly: no tables, and `_code` reported.
*/
static
bool d_internal_capped(
    struct dj_tests_general_kit*         _kit,
    const struct dj_parsegen_grammar*    _lowered,
    const struct dj_parsegen_lr_options* _options,
    size_t                               _bytes,
    int                                  _code
)
{
    struct dj_arena                  arena;
    struct dj_arena_config           config = d_arena_config_default();
    const struct dj_parsegen_tables* t      = NULL;

    config.max_bytes = (dj_mem_size)_bytes;
    d_parse_diag_sink_reset(&_kit->sink);

    if (d_arena_init(&arena, &config) != D_MEM_OK)
    {
        return false;
    }

    const int result = d_parsegen_lr_build(_lowered, _options,
                                           (_bytes > 0u) ? &arena
                                                         : &_kit->arena,
                                           NULL, &t, &_kit->sink);

    d_arena_release(&arena);

    return ( (result == -1)  &&
             (t == NULL)     &&
             (d_internal_has(_kit, D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                             _code))  );
}

/*
d_internal_lr_reports
  A non-unifying counterexample, read through a caller's hook, and generation
under its caps.
  Tests the following:
  - an LR(2) grammar's conflict is the grammar's own, and its counterexample
    is non-unifying: two strings agreeing up to the dot and the terminal
  - the generation report's example renders each terminal through the hook
  - caps on states, on items and on the arena's bytes each stop generation
    cleanly, with no tables and a diagnostic
*/
static
bool d_internal_lr_reports(void)
{
    struct dj_tests_general_kit       kit;
    struct dj_parsegen_grammar        grammar;
    struct dj_parsegen_grammar        lowered;
    struct dj_parsegen_lr_options     options;
    struct dj_parsegen_counterexample example;
    const struct dj_parsegen_tables*  t     = NULL;
    char                              buffer[64];
    bool                              ok;
    bool                              shown = false;

    memset(&lowered, 0, sizeof(lowered));

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    memset(&options, 0, sizeof(options));
    options.example     = d_internal_example;
    options.example_ctx = buffer;
    ok = ( (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) == 0)         &&
           (d_parsegen_grammar_init_heap(&lowered, 0u, 0u) == 0)         &&
           (d_internal_words(&grammar, "S = A b c | B b d ; A = a ; "
                                       "B = a ;", false))                &&
           (d_parsegen_lower(&grammar, &lowered, NULL, &kit.sink) == 0)  &&
           (d_parsegen_lr_build(&lowered, &options, &kit.arena, NULL, &t,
                                &kit.sink) == -1)                        &&
           (t != NULL) && (t->conflict_count == 1u)                      &&
           (t->conflicts[0].own == 1u)                                   &&
           (d_parsegen_lr_counterexample(t, 0u, 0u, &kit.arena,
                                         &example) == 0)                 &&
           (example.found != 0u) && (example.unifying == 0u)             );

    for (uint32_t at = 0u; ok && (at < kit.sink.count); at++)
    {
        const char* const text = d_parse_diag_message(&kit.sink,
                                                      &kit.items[at]);

        if (kit.items[at].code == (uint16_t)D_PARSEGEN_DIAG_FAMILY_EXAMPLE)
        {
            shown = ( (d_tests_parse_text_has(text, "would decide"))  &&
                      (d_tests_parse_text_has(text, "<b> <c>"))       &&
                      (d_tests_parse_text_has(text, "<b> <d>"))       );
        }
    }

    ok = ok && shown;

    memset(&options, 0, sizeof(options));
    options.max_states = 2u;
    ok = ok && d_internal_capped(&kit, &lowered, &options, 0u,
                                 D_PARSEGEN_DIAG_FAMILY_LIMIT);

    memset(&options, 0, sizeof(options));
    options.max_items = 4u;
    ok = ok && d_internal_capped(&kit, &lowered, &options, 0u,
                                 D_PARSEGEN_DIAG_FAMILY_LIMIT);

    memset(&options, 0, sizeof(options));
    ok = ok && d_internal_capped(&kit, &lowered, &options, 4096u,
                                 D_PARSEGEN_DIAG_FAMILY_NO_MEMORY);

    d_parsegen_grammar_release(&grammar);
    d_parsegen_grammar_release(&lowered);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_carried
  The tables carried as bytes, read back as hostile.
  Tests the following:
  - written and read back, the tables keep their key, and a parse runs on them
  - a stale key is refused
  - every truncation is refused, and so is a flipped byte past the header
  - the tables, built or read back, check against their grammar, and not
    against another grammar's
*/
static
bool d_internal_carried(void)
{
    struct dj_tests_general_kit      kit;
    struct dj_parsegen_grammar       grammar;
    struct dj_parsegen_grammar       lowered;
    struct dj_parsegen_grammar       other;
    struct dj_parsegen_grammar       other_lowered;
    const struct dj_parsegen_tables* tables = NULL;
    const struct dj_parsegen_tables* others = NULL;
    const struct dj_parsegen_tables* back   = NULL;
    const void*                      bytes  = NULL;
    size_t                           size   = 0u;
    bool                             ok     = false;

    memset(&lowered, 0, sizeof(lowered));
    memset(&other, 0, sizeof(other));
    memset(&other_lowered, 0, sizeof(other_lowered));

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if ( (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) == 0)        &&
         (d_parsegen_grammar_init_heap(&lowered, 0u, 0u) == 0)        &&
         (d_parsegen_grammar_init_heap(&other, 0u, 0u) == 0)          &&
         (d_parsegen_grammar_init_heap(&other_lowered, 0u, 0u) == 0)  &&
         (d_internal_expression(&grammar))                            &&
         (d_internal_mysterious(&other))                              &&
         (d_internal_build(&kit, &grammar, &lowered,
                           D_PARSEGEN_LR_IELR, 0u, &tables) == 0)     &&
         (d_internal_build(&kit, &other, &other_lowered,
                           D_PARSEGEN_LR_IELR, 0u, &others) == 0)     &&
         (d_parsegen_tables_write(tables, &kit.arena, &bytes,
                                  &size) == 0)                        )
    {
        unsigned char* const copy =
            (unsigned char*)d_arena_allocate_array(&kit.arena, size, 1u, 8u);

        ok = ( (copy != NULL)                                          &&
               (d_parsegen_tables_read(bytes, size, tables->key,
                                       &kit.arena, &back, NULL) == 0)  &&
               (back->key == tables->key)                              &&
               (back->state_count == tables->state_count)              &&
               (d_parsegen_tables_check(back, &lowered, &kit.arena,
                                        NULL) == 1)                    &&
               (d_parsegen_tables_check(tables, &lowered, &kit.arena,
                                        NULL) == 1)                    &&
               (d_parsegen_tables_check(others, &lowered, &kit.arena,
                                        NULL) == 0)                    &&
               (d_parsegen_tables_check(tables, &other_lowered,
                                        &kit.arena, NULL) == 0)        &&
               (d_parsegen_tables_check(NULL, &lowered, &kit.arena,
                                        NULL) == -1)                   &&
               (d_parsegen_tables_read(bytes, size, tables->key + 1u,
                                       &kit.arena, &back, NULL) != 0)  );

        for (size_t cut = 0u; ok && (cut < size); cut += 7u)
        {
            ok = (d_parsegen_tables_read(bytes, cut, 0u, &kit.arena, &back,
                                         NULL) != 0);
        }

        if (ok)
        {
            memcpy(copy, bytes, size);
            copy[size / 2u] ^= 0x5Au;
            copy[size - 1u] ^= 0xFFu;
            ok = (d_parsegen_tables_read(copy, size, tables->key,
                                         &kit.arena, &back, NULL) != 0);
        }
    }

    d_parsegen_grammar_release(&grammar);
    d_parsegen_grammar_release(&lowered);
    d_parsegen_grammar_release(&other);
    d_parsegen_grammar_release(&other_lowered);
    d_internal_kit_close(&kit);

    return ok;
}

// COUNTING_ZERO, COUNTING_ONE
//   constant: the counting semiring's zero and one, 8-byte values.
static const uint64_t COUNTING_ZERO = 0u;
static const uint64_t COUNTING_ONE  = 1u;

/*
d_internal_add
  The counting semiring's sum.
*/
static
void d_internal_add(
    void*       _ctx,
    const void* _a,
    const void* _b,
    void*       _out
)
{
    uint64_t a = 0u;
    uint64_t b = 0u;

    (void)_ctx;
    memcpy(&a, _a, 8u);
    memcpy(&b, _b, 8u);
    a += b;
    memcpy(_out, &a, 8u);

    return;
}

/*
d_internal_multiply
  The counting semiring's product.
*/
static
void d_internal_multiply(
    void*       _ctx,
    const void* _a,
    const void* _b,
    void*       _out
)
{
    uint64_t a = 0u;
    uint64_t b = 0u;

    (void)_ctx;
    memcpy(&a, _a, 8u);
    memcpy(&b, _b, 8u);
    a *= b;
    memcpy(_out, &a, 8u);

    return;
}

/*
d_internal_ambiguity
  An ambiguous grammar's forest, counted three ways.
  Tests the following:
  - n+n+n+n has the Catalan number of parses, 5, packed in one forest
  - a caller's counting semiring agrees with the built-in count
  - lazy k-best finds exactly 5 readings, in order, and no sixth
  - a reading refuses the input by default, where the readings part, and
    takes the best derivation when asked
*/
static
bool d_internal_ambiguity(void)
{
    struct dj_tests_general_kit    kit;
    struct dj_tests_general_spec   spec;
    struct dj_parsegen_abnf_result result;
    struct dj_parsegen_semiring    counting;
    struct dj_parsegen_kbest       kbest;
    uint64_t                       counted = 0u;
    bool                           ok      = false;

    memset(&counting, 0, sizeof(counting));
    counting.size    = 8u;
    counting.zero    = &COUNTING_ZERO;
    counting.one     = &COUNTING_ONE;
    counting.sum     = d_internal_add;
    counting.product = d_internal_multiply;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if ( (d_internal_spec_open(&kit, &spec,
                               "e = e \"+\" e / \"n\"\n", NULL, 0u,
                               NULL, 0u))                  &&
         (d_internal_read(&kit, &spec, "n+n+n+n",
                          D_PARSEGEN_ABNF_BEST, &result))  &&
         (d_parsegen_forest_recognized(&result.forest))    &&
         (d_parsegen_kbest_init(&kbest, &result.forest,
                                &kit.arena) == 0)               )
    {
        uint64_t last  = 0u;
        uint32_t ranks = 0u;
        uint64_t cost  = 0u;

        while (d_parsegen_kbest_get(&kbest, result.forest.top, ranks,
                                    &cost) == 1)
        {
            ok    = (ranks == 0u) || (cost >= last);
            last  = cost;
            ranks++;
        }

        ok = ( (ranks == 5u)                                            &&
               (d_internal_count(&kit, &result) == 5u)                  &&
               (d_parsegen_forest_evaluate(&result.forest, &counting,
                                           &kit.arena, &counted) == 0)  &&
               (counted == 5u)                                          &&
               (!d_parsegen_forest_cyclic(&result.forest))              &&
               (d_internal_read(&kit, &spec, "n+n+n", 0u,
                                &result))                               &&
               (result.status ==
                (uint32_t)D_PARSEGEN_ABNF_AMBIGUOUS)                    &&
               (result.at == 0u) && (result.length == 5u)               &&
               (d_internal_read(&kit, &spec, "n+n+n",
                                D_PARSEGEN_ABNF_BEST, &result))         &&
               (result.status == (uint32_t)D_PARSEGEN_ABNF_MATCHED)     &&
               (result.match_count > 0u)                                );
    }

    d_internal_spec_close(&spec);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_empty
  Empty derivations, hidden left recursion and right-nulled reductions.
  Tests the following:
  - a rule left-recursive through an empty one parses xbb once
  - two nullable symbols before x give a x two parses, and x and aax one
  - a start that derives only the empty string matches the empty input
  - a rule that derives itself has infinitely many parses, said so
*/
static
bool d_internal_empty(void)
{
    struct dj_tests_general_kit  kit;
    struct dj_tests_general_spec hidden;
    struct dj_tests_general_spec pair;
    struct dj_tests_general_spec nothing;
    struct dj_tests_general_spec cycle;
    bool                         ok = false;

    memset(&pair, 0, sizeof(pair));
    memset(&nothing, 0, sizeof(nothing));
    memset(&cycle, 0, sizeof(cycle));

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    ok = ( (d_internal_spec_open(&kit, &hidden,
                                 "s = a s \"b\" / \"x\"\na = \"\"\n",
                                 NULL, 0u, NULL, 0u))            &&
           (d_internal_parses(&kit, &hidden, "xbb") == 1u)       &&
           (d_internal_parses(&kit, &hidden, "bx") == 0u)        &&
           (d_internal_spec_open(&kit, &pair,
                                 "s = a a \"x\"\na = \"\" / \"a\"\n",
                                 NULL, 0u, NULL, 0u))            &&
           (d_internal_parses(&kit, &pair, "ax") == 2u)          &&
           (d_internal_parses(&kit, &pair, "x") == 1u)           &&
           (d_internal_parses(&kit, &pair, "aax") == 1u)         &&
           (d_internal_spec_open(&kit, &nothing,
                                 "s = *a\na = \"\"\n", NULL, 0u,
                                 NULL, 0u))                      &&
           (d_internal_parses(&kit, &nothing, "") > 0u)          &&
           (d_internal_spec_open(&kit, &cycle,
                                 "s = t / \"x\"\nt = s\n", NULL, 0u,
                                 NULL, 0u))                      &&
           (d_internal_parses(&kit, &cycle, "x") == UINT64_MAX)  );

    d_internal_spec_close(&hidden);
    d_internal_spec_close(&pair);
    d_internal_spec_close(&nothing);
    d_internal_spec_close(&cycle);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_edge
  Sets a lattice edge.
*/
static
void d_internal_edge(
    struct dj_parsegen_edge* _edge,
    uint32_t                 _from,
    uint32_t                 _to,
    uint32_t                 _terminal,
    uint64_t                 _cost
)
{
    memset(_edge, 0, sizeof(*_edge));
    _edge->from     = _from;
    _edge->to       = _to;
    _edge->terminal = _terminal;
    _edge->cost     = _cost;

    return;
}

/*
d_internal_lattice
  A lattice with alternatives, costs and skips, under two
starts.
  Tests the following:
  - two terminals at one position, each a start's reading, both parsed
  - the cheaper reading is the best, and belongs to its own start
  - a skip edge is crossed at its cost, charged to the next terminal
*/
static
bool d_internal_lattice(void)
{
    static const char* const starts[2] = { "s", "t" };
    struct dj_tests_general_kit  kit;
    struct dj_tests_general_spec spec;
    struct dj_parsegen_edge      edges[4];
    struct dj_parsegen_lattice   lattice;
    struct dj_parsegen_forest    forest;
    struct dj_parsegen_kbest     kbest;
    uint64_t                     cost = 0u;
    bool                         ok   = false;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if (d_internal_spec_open(&kit, &spec,
                             "s = \"a\" \"b\"\nt = \"a\" \"c\"\n",
                             starts, 2u, NULL, 0u))
    {
        const struct dj_parsegen_tables* const t = spec.reader.tables;
        const uint32_t a = d_parsegen_tables_terminal_of_byte(t, 'a');
        const uint32_t b = d_parsegen_tables_terminal_of_byte(t, 'b');
        const uint32_t c = d_parsegen_tables_terminal_of_byte(t, 'c');

        d_internal_edge(&edges[0], 0u, 1u, a, 0u);
        d_internal_edge(&edges[1], 1u, 2u, b, 2u);
        d_internal_edge(&edges[2], 1u, 2u, c, 1u);
        lattice.edges      = edges;
        lattice.edge_count = 3u;
        lattice.positions  = 3u;

        ok = ( (d_parsegen_parse(t, &lattice, NULL, &kit.arena, &forest,
                                 &kit.sink) == 0)                          &&
               (forest.nodes[forest.top].family_count == 2u)               &&
               (d_parsegen_kbest_init(&kbest, &forest, &kit.arena) == 0)   &&
               (d_parsegen_kbest_get(&kbest, forest.top, 0u, &cost) == 1)  &&
               (cost == 1u)                                                &&
               (forest.families[d_parsegen_kbest_family(
                    &kbest, forest.top, 0u)].production == 1u)             );

        // a, then a skip worth 4, then b: s alone, at the skip's cost
        d_internal_edge(&edges[0], 0u, 1u, a, 0u);
        d_internal_edge(&edges[1], 1u, 2u, D_PARSEGEN_SKIP, 4u);
        d_internal_edge(&edges[2], 2u, 3u, b, 0u);
        lattice.positions = 4u;

        ok = ( ok                                                          &&
               (d_parsegen_parse(t, &lattice, NULL, &kit.arena, &forest,
                                 &kit.sink) == 0)                          &&
               (d_parsegen_forest_recognized(&forest))                     &&
               (d_parsegen_kbest_init(&kbest, &forest, &kit.arena) == 0)   &&
               (d_parsegen_kbest_get(&kbest, forest.top, 0u, &cost) == 1)  &&
               (cost == 4u)                                                );
    }

    d_internal_spec_close(&spec);
    d_internal_kit_close(&kit);

    return ok;
}

// dj_tests_general_arithmetic
//   struct: what the subtraction hook reads: the tables, the input, and a
// value it refuses to make.
struct dj_tests_general_arithmetic
{
    const struct dj_parsegen_tables* tables;
    const char*                      input;
    int64_t                          refused;
};

/*
d_internal_subtract
  A reduce hook over `e = e "-" e / d`: digits are their values, and a
subtraction its difference, costing its right operand; a value equal to the
refused one is rejected.
*/
static
int d_internal_subtract(
    void*              _ctx,
    uint32_t           _production,
    uint32_t           _handle,
    const void* const* _children,
    uint32_t           _count,
    uint32_t           _start,
    uint32_t           _end,
    void*              _value,
    uint64_t*          _cost
)
{
    const struct dj_tests_general_arithmetic* const arithmetic =
        (const struct dj_tests_general_arithmetic*)_ctx;
    const char* const lhs =
        d_parsegen_tables_symbol_name(arithmetic->tables,
                                      arithmetic->tables->production_lhs[
                                          _production]);
    int64_t           value = 0;

    (void)_handle;
    (void)_end;

    if (strcmp(lhs, "d") == 0)
    {
        value = (int64_t)(arithmetic->input[_start] - '0');
    }
    else if (_count == 3u)
    {
        int64_t left  = 0;
        int64_t right = 0;

        memcpy(&left, _children[0], 8u);
        memcpy(&right, _children[2], 8u);
        value = left - right;
        *_cost = (uint64_t)right;
    }
    else
    {
        memcpy(&value, _children[0], 8u);
    }

    memcpy(_value, &value, 8u);

    return (value != arithmetic->refused) ? 1 : 0;
}

/*
d_internal_hook
  Values computed at each reduction, keying the forest, with costs and
rejection.
  Tests the following:
  - 5-2-1 reads as 2 and as 4, two nodes for two values
  - the cheaper reading, by the hook's costs, is 5-(2-1)
  - a hook that refuses 4 leaves one reading, 2
*/
static
bool d_internal_hook(void)
{
    struct dj_tests_general_kit        kit;
    struct dj_tests_general_spec       spec;
    struct dj_tests_general_arithmetic arithmetic;
    struct dj_parsegen_parse_options   options;
    struct dj_parsegen_forest          forest;
    struct dj_parsegen_kbest           kbest;
    int64_t                            value = 0;
    bool                               ok    = false;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if (d_internal_spec_open(&kit, &spec,
                             "e = e \"-\" e / d\nd = %x30-39\n", NULL,
                             0u, NULL, 0u))
    {
        arithmetic.tables  = spec.reader.tables;
        arithmetic.input   = "5-2-1";
        arithmetic.refused = 1000;
        memset(&options, 0, sizeof(options));
        options.value_size = 8u;
        options.reduce     = d_internal_subtract;
        options.reduce_ctx = &arithmetic;

        ok = ( (d_parsegen_parse_bytes(arithmetic.tables, "5-2-1", 5u,
                                       &options, &kit.arena, &forest,
                                       &kit.sink) == 0)                   &&
               (forest.nodes[forest.top].family_count == 2u)              &&
               (d_parsegen_kbest_init(&kbest, &forest, &kit.arena) == 0)  &&
               (d_parsegen_kbest_get(&kbest, forest.top, 0u, NULL) == 1) );

        if (ok)
        {
            const uint32_t family = d_parsegen_kbest_family(&kbest,
                                                            forest.top, 0u);

            memcpy(&value,
                   d_parsegen_forest_value(
                       &forest, d_parsegen_forest_child(&forest, family,
                                                        0u)),
                   8u);
            ok = (value == 4);
        }

        arithmetic.refused = 4;
        ok = ( ok                                             &&
               (d_parsegen_parse_bytes(arithmetic.tables, "5-2-1", 5u,
                                       &options, &kit.arena, &forest,
                                       &kit.sink) == 0)       &&
               (forest.nodes[forest.top].family_count == 1u)  );
    }

    d_internal_spec_close(&spec);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_extremes_count
  How many warnings of an extreme option a sink holds.
*/
static
uint32_t d_internal_extremes_count(
    const struct dj_parse_diag_sink* _sink
)
{
    const uint16_t code  = (uint16_t)D_PARSEGEN_DIAG_FAMILY_EXTREME_OPTION;
    uint32_t       count = 0u;
    int32_t        at    = -1;

    // each warning, from just past the one before
    do
    {
        at     = d_parse_diag_find(_sink,
                                   (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                                   code,
                                   (uint32_t)(at + 1));
        count += (at >= 0) ? 1u : 0u;
    } while (at >= 0);

    return count;
}

/*
d_internal_extreme_caps
  Caps set far from their stock values: warned of, and honoured.
  Tests the following:
  - a cap below its stock value divided by D_PARSEGEN_PARSE_EXTREME_FACTOR,
    and one above that many times it, each make one warning as the parse
    starts, and the parse runs as asked: a stack cap of 8 still stops it
  - a cap at either edge of its band, and caps left 0, make none
  - D_PARSEGEN_PARSE_QUIET silences every one
  - a hooked parse's value size above D_PARSEGEN_PARSE_VALUE_SIZE_EXTREME
    makes one, and a warning is no failure
*/
static
bool d_internal_extreme_caps(void)
{
    static const char* const input = "n+n+n+n+n+n+n+n+n+n+n+n";
    const uint64_t factor = (uint64_t)D_PARSEGEN_PARSE_EXTREME_FACTOR;
    struct dj_tests_general_kit        kit;
    struct dj_tests_general_spec       spec;
    struct dj_tests_general_arithmetic arithmetic;
    struct dj_parsegen_parse_options   options;
    struct dj_parsegen_forest          forest;
    bool                               ok = false;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if (d_internal_spec_open(&kit, &spec, "e = e \"+\" e / \"n\"\n",
                             NULL, 0u, NULL, 0u))
    {
        const struct dj_parsegen_tables* const t = spec.reader.tables;

        d_parse_diag_sink_reset(&kit.sink);
        memset(&options, 0, sizeof(options));
        options.max_stack_nodes  = 8u;
        options.max_forest_nodes = (uint32_t)(D_PARSEGEN_PARSE_STOCK_FOREST *
                                              factor) + 1u;
        options.max_empty_values = (uint32_t)
                                       (D_PARSEGEN_PARSE_STOCK_EMPTY_VALUES *
                                        factor);
        ok = ( (d_parsegen_parse_bytes(t, input, strlen(input), &options,
                                       &kit.arena, &forest,
                                       &kit.sink) == 0)             &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_LIMIT)  &&
               (d_internal_extremes_count(&kit.sink) == 2u)            );

        // the edges of the band, then nothing set
        d_parse_diag_sink_reset(&kit.sink);
        options.max_stack_nodes  = (uint32_t)(D_PARSEGEN_PARSE_STOCK_NODES /
                                              factor);
        options.max_forest_nodes = (uint32_t)(D_PARSEGEN_PARSE_STOCK_FOREST *
                                              factor);
        ok = ( ok                                                &&
               (d_parsegen_parse_bytes(t, input, strlen(input), &options,
                                       &kit.arena, &forest,
                                       &kit.sink) == 0)          &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK)  &&
               (d_parsegen_parse_bytes(t, input, strlen(input), NULL,
                                       &kit.arena, &forest,
                                       &kit.sink) == 0)          &&
               (d_internal_extremes_count(&kit.sink) == 0u)            );

        // every cap extreme, under quiet
        options.max_stack_nodes  = 8u;
        options.max_forest_nodes = 0xFFFFFFFFu;
        options.max_empty_values = 0xFFFFFFFFu;
        options.flags            = D_PARSEGEN_PARSE_QUIET;
        ok = ( ok                                                   &&
               (d_parsegen_parse_bytes(t, input, strlen(input), &options,
                                       &kit.arena, &forest,
                                       &kit.sink) == 0)             &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_LIMIT)  &&
               (d_internal_extremes_count(&kit.sink) == 0u)            );

        // a hooked parse's value size
        d_parse_diag_sink_reset(&kit.sink);
        memset(&options, 0, sizeof(options));
        arithmetic.tables  = t;
        arithmetic.input   = input;
        arithmetic.refused = 1000;
        options.value_size = D_PARSEGEN_PARSE_VALUE_SIZE_EXTREME + 8u;
        options.reduce     = d_internal_subtract;
        options.reduce_ctx = &arithmetic;
        ok = ( ok                                                 &&
               (d_parsegen_parse_bytes(t, "n", 1u, &options, &kit.arena,
                                       &forest, &kit.sink) == 0)  &&
               (d_internal_extremes_count(&kit.sink) == 1u)       &&
               (!d_parse_diag_failed(&kit.sink))                  );
    }

    d_internal_spec_close(&spec);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_expects
  Whether a failed reading expects exactly the bytes given, and the end of
the input when `_end` says so.
*/
static
bool d_internal_expects(
    const struct dj_tests_general_spec*   _spec,
    const struct dj_parsegen_abnf_result* _result,
    const char*                           _bytes,
    bool                                  _end
)
{
    const struct dj_parsegen_tables* const t = _spec->reader.tables;
    bool ok = (d_parsegen_termset_test(&_result->expected,
                                       D_PARSEGEN_LR_END) != 0) == _end;

    for (uint32_t byte = 1u; ok && (byte < 256u); byte++)
    {
        const uint32_t terminal =
            d_parsegen_tables_terminal_of_byte(t, (unsigned char)byte);
        const bool     want     = (strchr(_bytes, (int)byte) != NULL);
        const bool     got      = (terminal != D_PARSEGEN_LR_NONE)      &&
                                  (d_parsegen_termset_test(
                                       &_result->expected, terminal) != 0);

        ok = (want == got);
    }

    return ok;
}

/*
d_internal_failure
  A failure's furthest position and exactly what was expected
there, with its line and column.
  Tests the following:
  - after "a", b or c and nothing else; after "ab", d alone
  - after the whole match, only the end of the input
  - the line and column of a failure on a later line
*/
static
bool d_internal_failure(void)
{
    struct dj_tests_general_kit    kit;
    struct dj_tests_general_spec   spec;
    struct dj_tests_general_spec   lines;
    struct dj_parsegen_abnf_result result;
    bool                           ok = false;

    memset(&lines, 0, sizeof(lines));

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    ok = ( (d_internal_spec_open(&kit, &spec,
                                 "s = \"a\" (\"b\" / \"c\") \"d\"\n",
                                 NULL, 0u, NULL, 0u))             &&
           (d_internal_read(&kit, &spec, "ax", 0u, &result))      &&
           (result.status == (uint32_t)D_PARSEGEN_ABNF_NO_MATCH)  &&
           (result.at == 1u)                                      &&
           (d_internal_expects(&spec, &result, "bcBC", false))    &&
           (d_internal_read(&kit, &spec, "ab", 0u, &result))      &&
           (result.at == 2u)                                      &&
           (d_internal_expects(&spec, &result, "dD", false))      &&
           (d_internal_read(&kit, &spec, "abdx", 0u, &result))    &&
           (result.at == 3u)                                      &&
           (d_internal_expects(&spec, &result, "", true))         &&
           (d_internal_has(&kit, D_PARSEGEN_DIAG_DOMAIN_FRONTEND,
                           D_PARSEGEN_DIAG_ABNF_NO_MATCH))        );

    ok = ( ok                                                     &&
           (d_internal_spec_open(&kit, &lines,
                                 "doc = *line\nline = *ALPHA LF\n",
                                 NULL, 0u, NULL, 0u))             &&
           (d_internal_read(&kit, &lines, "abc\nde1f\n", 0u,
                            &result))                             &&
           (result.status == (uint32_t)D_PARSEGEN_ABNF_NO_MATCH)  &&
           (result.at == 6u) && (result.line == 2u)               &&
           (result.column == 3u)                                  );

    d_internal_spec_close(&spec);
    d_internal_spec_close(&lines);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_ways
  A reduce hook whose values say how a rule was read: `Sub` takes how many
symbols it read, `X` 1 and `Y` 2, `Who` its child's value, and any other rule
0. The context is the tables.
*/
static
int d_internal_ways(
    void*              _ctx,
    uint32_t           _production,
    uint32_t           _handle,
    const void* const* _children,
    uint32_t           _count,
    uint32_t           _start,
    uint32_t           _end,
    void*              _value,
    uint64_t*          _cost
)
{
    const struct dj_parsegen_tables* const t =
        (const struct dj_parsegen_tables*)_ctx;
    const char* const lhs =
        d_parsegen_tables_symbol_name(t, t->production_lhs[_production]);
    int64_t           value = 0;

    (void)_handle;
    (void)_start;
    (void)_end;
    (void)_cost;

    if (strcmp(lhs, "Sub") == 0)
    {
        value = (int64_t)_count;
    }
    else if ( (strcmp(lhs, "X") == 0) || (strcmp(lhs, "Y") == 0) )
    {
        value = (lhs[0] == 'X') ? 1 : 2;
    }
    else if ( (strcmp(lhs, "Who") == 0) && (_count == 1u) )
    {
        memcpy(&value, _children[0], 8u);
    }

    memcpy(_value, &value, 8u);

    return 1;
}

/*
d_internal_ways_parse
  Parses words, each a terminal's name, with the `ways` hook and the caps
given; false when a word names no terminal or the parse is refused.
*/
static
bool d_internal_ways_parse(
    struct dj_tests_general_kit*     _kit,
    const struct dj_parsegen_tables* _t,
    const char* const*               _words,
    uint32_t                         _count,
    uint32_t                         _max_nodes,
    struct dj_parsegen_edge*         _edges,
    struct dj_parsegen_lattice*      _lattice,
    struct dj_parsegen_forest*       _forest
)
{
    struct dj_parsegen_parse_options options;

    for (uint32_t at = 0u; at < _count; at++)
    {
        const uint32_t terminal = d_parsegen_tables_symbol(_t, _words[at]);

        if ( (terminal == D_PARSEGEN_LR_NONE)   ||
             (terminal >= _t->terminal_count)   )
        {
            return false;
        }

        d_internal_edge(&_edges[at], at, at + 1u, terminal, 0u);
    }

    memset(&options, 0, sizeof(options));
    options.value_size      = 8u;
    options.max_stack_nodes = _max_nodes;
    options.reduce          = d_internal_ways;
    options.reduce_ctx      = (void*)_t;
    _lattice->edges         = _edges;
    _lattice->edge_count    = _count;
    _lattice->positions     = _count + 1u;

    return (d_parsegen_parse(_t, _lattice, &options, &_kit->arena, _forest,
                             &_kit->sink) == 0);
}

/*
d_internal_shifter
  The stacks' top whose state shifts a terminal, or D_PARSEGEN_LR_NONE.
*/
static
uint32_t d_internal_shifter(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _terminal
)
{
    const struct dj_parsegen_tables* const t = _forest->tables;

    for (uint32_t top = 0u; top < _forest->stacks.top_count; top++)
    {
        const uint32_t state = _forest->stacks.nodes[top].state;

        for (uint32_t at = t->action_index[state];
             at < t->action_index[state + 1u];
             at++)
        {
            if ( (t->actions[at].terminal == _terminal)                    &&
                 (t->actions[at].kind ==
                  (uint16_t)D_PARSEGEN_ACTION_SHIFT)                       )
            {
                return top;
            }
        }
    }

    return D_PARSEGEN_LR_NONE;
}

/*
d_internal_label_is
  Whether a stack edge's label is a symbol's node over a span, with a value.
*/
static
bool d_internal_label_is(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _label,
    const char*                      _symbol,
    uint32_t                         _start,
    uint32_t                         _end,
    int64_t                          _value
)
{
    const void* const bytes = d_parsegen_forest_value(_forest, _label);
    int64_t           value = -1;

    if ( (_label >= _forest->node_count) || (!bytes) )
    {
        return false;
    }

    memcpy(&value, bytes, 8u);

    return ( (_forest->nodes[_label].symbol ==
              d_parsegen_tables_symbol(_forest->tables, _symbol))  &&
             (_forest->nodes[_label].start == _start)              &&
             (_forest->nodes[_label].end == _end)                  &&
             (value == _value)                                     );
}

/*
d_internal_stacks_tops
  Whether every one of a failed parse's tops is at its furthest position, in
order of state.
*/
static
bool d_internal_stacks_tops(
    const struct dj_parsegen_forest* _forest
)
{
    bool ok = (_forest->stacks.top_count > 0u);

    for (uint32_t top = 0u; ok && (top < _forest->stacks.top_count); top++)
    {
        ok = ( (_forest->stacks.nodes[top].position == _forest->furthest) &&
               ( (top == 0u)                                              ||
                 (_forest->stacks.nodes[top - 1u].state <
                  _forest->stacks.nodes[top].state)                       ) );
    }

    return ok;
}

/*
d_internal_stacks_subject
  "d n a" against `S = Sub v a`: the parse stops at 2, expecting v. The top
that shifts v has one edge back, labelled with Sub over 0 to 2 and its value
2, to the start's node; the other top, the one that read n, leads back to the
node that read d, and that one to the start's.
*/
static
bool d_internal_stacks_subject(
    const struct dj_parsegen_forest* _forest
)
{
    const struct dj_parsegen_tables* const t   = _forest->tables;
    const uint32_t                         top =
        d_internal_shifter(_forest,
                           d_parsegen_tables_symbol(
                               t, "v"));
    const uint32_t other = (top == 0u) ? 1u : 0u;
    uint32_t       label = D_PARSEGEN_LR_NONE;
    uint32_t       start = D_PARSEGEN_LR_NONE;
    uint32_t       mid   = D_PARSEGEN_LR_NONE;
    uint32_t       leaf  = D_PARSEGEN_LR_NONE;

    if ( (top == D_PARSEGEN_LR_NONE)                    ||
         (_forest->stacks.node_count != 4u)             ||
         (_forest->stacks.edge_count != 3u)             ||
         (_forest->stacks.top_count != 2u)              ||
         (_forest->stacks.nodes[top].edge_count != 1u)  )
    {
        return false;
    }

    start = d_parsegen_forest_stack_edge(_forest, top, 0u, &label);
    mid   = d_parsegen_forest_stack_edge(_forest, other, 0u, &leaf);

    return ( (d_internal_label_is(_forest, label, "Sub", 0u, 2u, 2))    &&
             (start < _forest->stacks.node_count)                       &&
             (_forest->stacks.nodes[start].position == 0u)              &&
             (_forest->stacks.nodes[start].state == t->start_state[0])  &&
             (_forest->stacks.nodes[start].edge_count == 0u)            &&
             (d_parsegen_forest_stack_edge(_forest, top, 1u, NULL) ==
              D_PARSEGEN_LR_NONE)                                       &&
             (mid < _forest->stacks.node_count)                         &&
             (_forest->nodes[leaf].flags & D_PARSEGEN_FOREST_LEAF)      &&
             (_forest->nodes[leaf].start == 1u)                         &&
             (_forest->stacks.nodes[mid].position == 1u)                &&
             (d_parsegen_forest_stack_edge(_forest, mid, 0u, NULL) ==
              start)                                                    );
}

/*
d_internal_stacks_ways
  "n n" against `T = Who v`, Who read as X or as Y: the top that shifts v
has two edges back to the start's node, one for each way, labelled with Who's
two nodes, valued 1 and 2.
*/
static
bool d_internal_stacks_ways(
    const struct dj_parsegen_forest* _forest
)
{
    const uint32_t top =
        d_internal_shifter(_forest,
                           d_parsegen_tables_symbol(_forest->tables,
                                                    "v"));
    uint32_t       first  = D_PARSEGEN_LR_NONE;
    uint32_t       second = D_PARSEGEN_LR_NONE;
    uint32_t       to     = D_PARSEGEN_LR_NONE;

    if ( (top == D_PARSEGEN_LR_NONE)                                   ||
         (_forest->stacks.nodes[top].edge_count != 2u)                 )
    {
        return false;
    }

    to = d_parsegen_forest_stack_edge(_forest, top, 0u, &first);

    return ( (d_parsegen_forest_stack_edge(_forest, top, 1u, &second) ==
              to)                                        &&
             (to < _forest->stacks.node_count)           &&
             (_forest->stacks.nodes[to].position == 0u)  &&
             ( ( (d_internal_label_is(_forest, first, "Who", 0u, 1u,
                                      1))                            &&
                 (d_internal_label_is(_forest, second, "Who", 0u, 1u,
                                      2)) )                          ||
               ( (d_internal_label_is(_forest, first, "Who", 0u, 1u,
                                      2))                            &&
                 (d_internal_label_is(_forest, second, "Who", 0u, 1u,
                                      1)) ) )       );
}

/*
d_internal_stacks_distinct
  "n + n + n + n +" against `E = E + E | n`, which reaches the same node many
ways: some node has more than one edge back, and no two edges back from one
node lead to the same node with the same label.
*/
static
bool d_internal_stacks_distinct(
    const struct dj_parsegen_forest* _forest
)
{
    bool many = false;
    bool ok   = (_forest->stacks.node_count > 0u);

    // each node's edges, each against those after it
    for (uint32_t node = 0u;
         ok && (node < _forest->stacks.node_count);
         node++)
    {
        const uint32_t count = _forest->stacks.nodes[node].edge_count;

        many = many || (count > 1u);

        // each edge, and the node and label it has
        for (uint32_t one = 0u; ok && (one < count); one++)
        {
            uint32_t       first = D_PARSEGEN_LR_NONE;
            const uint32_t to    = d_parsegen_forest_stack_edge(_forest,
                                                                node,
                                                                one,
                                                                &first);

            // a later edge to the same node with the same label is a twin
            for (uint32_t other = one + 1u; ok && (other < count); other++)
            {
                uint32_t second = D_PARSEGEN_LR_NONE;

                ok = ( (d_parsegen_forest_stack_edge(_forest,
                                                     node,
                                                     other,
                                                     &second) != to)  ||
                       (second != first) );
            }
        }
    }

    return ( (ok) &&
             (many) );
}

/*
d_internal_stacks
  The stacks a failed parse leaves, on every kind of table: what was read
before it stopped, with the hook's values.
  Tests the following:
  - the tops are at the furthest position, in order of state
  - an edge back is labelled with what was read, and its value
  - each way of reading what came before is an edge of its own
  - an ambiguous grammar's many ways to a node make no twin edges
  - a parse that reads, and one that reaches a cap, leave none
*/
static
bool d_internal_stacks(void)
{
    static const char* const stops[3] = { "d", "n", "a" };
    static const char* const reads[4] = { "d", "n", "v", "a" };
    static const char* const which[2] = { "n", "n" };
    static const char* const sums[8]  = { "n", "+", "n", "+",
                                          "n", "+", "n", "+" };
    struct dj_tests_general_kit kit;
    struct dj_parsegen_edge     edges[8];
    struct dj_parsegen_lattice  lattice;
    struct dj_parsegen_forest   forest;
    bool                        ok = false;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    ok = true;

    for (uint32_t kind = D_PARSEGEN_LR_IELR;
         ok && (kind <= D_PARSEGEN_LR_LR0);
         kind++)
    {
        const struct dj_parsegen_tables* const s =
            d_internal_tables_of(&kit, "S = Sub v a ; Sub = n | d n ;",
                                 kind);
        const struct dj_parsegen_tables* const w =
            d_internal_tables_of(&kit, "T = Who v ; Who = X | Y ; "
                                       "X = n ; Y = n ;", kind);
        const struct dj_parsegen_tables* const e =
            d_internal_tables_of(&kit, "E = E + E | n ;", kind);

        ok = ( (s != NULL) && (w != NULL) && (e != NULL)             &&
               (d_internal_ways_parse(&kit, s, stops, 3u, 0u, edges,
                                      &lattice, &forest))            &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_FAILED)  &&
               (forest.furthest == 2u)                               &&
               (d_parsegen_termset_count(&forest.expected) == 1u)    &&
               (d_internal_stacks_tops(&forest))                     &&
               (d_internal_stacks_subject(&forest))                  &&
               (d_internal_ways_parse(&kit, w, which, 2u, 0u, edges,
                                      &lattice, &forest))            &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_FAILED)  &&
               (forest.furthest == 1u)                               &&
               (d_internal_stacks_tops(&forest))                     &&
               (d_internal_stacks_ways(&forest))                     &&
               (d_internal_ways_parse(&kit, e, sums, 8u, 0u, edges,
                                      &lattice, &forest))            &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_FAILED)  &&
               (forest.furthest == 8u)                               &&
               (d_internal_stacks_distinct(&forest))                 &&
               (d_internal_ways_parse(&kit, s, reads, 4u, 0u, edges,
                                      &lattice, &forest))            &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK)      &&
               (forest.stacks.node_count == 0u)                      &&
               (forest.stacks.nodes == NULL)                         &&
               (d_internal_ways_parse(&kit, s, stops, 3u, 2u, edges,
                                      &lattice, &forest))            &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_LIMIT)   &&
               (forest.stacks.node_count == 0u)                      );
    }

    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_limits
  Every cap a parameter, and reaching one a status of its own.
  Tests the following:
  - a stack cap reached is LIMIT, neither a failure nor a partial result
  - so is a forest cap
  - the same input parses with the default caps
*/
static
bool d_internal_limits(void)
{
    static const char* const input = "n+n+n+n+n+n+n+n+n+n+n+n";
    struct dj_tests_general_kit      kit;
    struct dj_tests_general_spec     spec;
    struct dj_parsegen_parse_options options;
    struct dj_parsegen_forest        forest;
    bool                             ok = false;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if (d_internal_spec_open(&kit, &spec, "e = e \"+\" e / \"n\"\n",
                             NULL, 0u, NULL, 0u))
    {
        const struct dj_parsegen_tables* const t = spec.reader.tables;

        memset(&options, 0, sizeof(options));
        options.max_stack_nodes = 8u;
        ok = ( (d_parsegen_parse_bytes(t, input, strlen(input), &options,
                                       &kit.arena, &forest, NULL) == 0)  &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_LIMIT)       &&
               (!d_parsegen_forest_recognized(&forest))                  );

        options.max_stack_nodes  = 0u;
        options.max_forest_nodes = 16u;
        ok = ( ok                                                        &&
               (d_parsegen_parse_bytes(t, input, strlen(input), &options,
                                       &kit.arena, &forest, NULL) == 0)  &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_LIMIT)       &&
               (d_parsegen_parse_bytes(t, input, strlen(input), NULL,
                                       &kit.arena, &forest, NULL) == 0)  &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK)          );
    }

    d_internal_spec_close(&spec);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_steps
  The work a parse of `_count` repetitions of a pattern takes, or 0.
*/
static
uint64_t d_internal_steps(
    const struct dj_tests_general_spec* _spec,
    struct dj_arena*                    _arena,
    const char*                         _pattern,
    uint32_t                            _count
)
{
    const size_t   width  = strlen(_pattern);
    char* const    input  = (char*)d_arena_allocate_array(
                                _arena, (width * _count) + 1u, 1u, 1u);
    struct dj_parsegen_forest forest;

    if (!input)
    {
        return 0u;
    }

    for (uint32_t at = 0u; at < _count; at++)
    {
        memcpy(input + (at * width), _pattern, width);
    }

    if ( (d_parsegen_parse_bytes(_spec->reader.tables, input,
                                 width * _count, NULL, _arena, &forest,
                                 NULL) != 0)                             ||
         (forest.status != (uint32_t)D_PARSEGEN_PARSE_OK)                )
    {
        return 0u;
    }

    return forest.steps;
}

/*
d_internal_linear
  On a grammar with no conflicts, the work grows linearly.
  Tests the following:
  - eight times the input takes eight times the steps, to within a few
*/
static
bool d_internal_linear(void)
{
    struct dj_tests_general_kit  kit;
    struct dj_tests_general_spec spec;
    bool                         ok = false;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if (d_internal_spec_open(&kit, &spec,
                             "s = *item\nitem = \"(\" *item \")\" / "
                             "\"x\"\n", NULL, 0u, NULL, 0u))
    {
        const uint64_t shorter = d_internal_steps(&spec, &kit.arena,
                                                  "x(x(x)x)", 500u);
        const uint64_t longer  = d_internal_steps(&spec, &kit.arena,
                                                  "x(x(x)x)", 4000u);

        ok = ( (shorter > 0u) && (longer > 0u)   &&
               (longer <= (shorter * 8u) + 64u)  &&
               (longer + 64u >= shorter * 8u)    );
    }

    d_internal_spec_close(&spec);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_family_rank
  How two families of one node compare in the forest's order: by production,
then child count, then each child in turn by where it ends and then by its
index. -1, 0 or 1.
*/
static
int d_internal_family_rank(
    const struct dj_parsegen_forest*        _forest,
    const struct dj_parsegen_forest_family* _a,
    const struct dj_parsegen_forest_family* _b
)
{
    // the production, then the child count
    if ( (_a->production != _b->production)    ||
         (_a->child_count != _b->child_count)  )
    {
        return ( (_a->production < _b->production)  ||
                 ( (_a->production == _b->production) &&
                   (_a->child_count < _b->child_count) ) ) ? -1 : 1;
    }

    // each child, by where it ends, then by its index
    for (uint32_t at = 0u; at < _a->child_count; at++)
    {
        const uint32_t x = _forest->children[_a->first_child + at];
        const uint32_t y = _forest->children[_b->first_child + at];

        // a child that ends sooner, or has the lower index, comes first
        if ( (_forest->nodes[x].end != _forest->nodes[y].end)  ||
             (x != y)                                          )
        {
            return ( (_forest->nodes[x].end < _forest->nodes[y].end)  ||
                     ( (_forest->nodes[x].end == _forest->nodes[y].end) &&
                       (x < y) ) ) ? -1 : 1;
        }
    }

    return 0;
}

/*
d_internal_families_rise
  Whether every node's families rise in the forest's order, two never equal;
`_shared` receives how many neighbours share their production and first child,
so that a later child decides.
*/
static
bool d_internal_families_rise(
    const struct dj_parsegen_forest* _forest,
    uint32_t*                        _shared
)
{
    *_shared = 0u;

    // each node's neighbouring families
    for (uint32_t node = 0u; node < _forest->node_count; node++)
    {
        const struct dj_parsegen_forest_node* const n = &_forest->nodes[node];

        // each family after the first, against the one before it
        for (uint32_t at = 1u; at < n->family_count; at++)
        {
            const struct dj_parsegen_forest_family* const a =
                &_forest->families[n->first_family + at - 1u];
            const struct dj_parsegen_forest_family* const b =
                &_forest->families[n->first_family + at];

            // out of order, or two the same
            if (d_internal_family_rank(_forest, a, b) >= 0)
            {
                return false;
            }

            // the same production and first child: a later child decided
            if ( (a->production == b->production)     &&
                 (a->child_count > 1u)                &&
                 (_forest->children[a->first_child] ==
                  _forest->children[b->first_child])  )
            {
                (*_shared)++;
            }
        }
    }

    return true;
}

/*
d_internal_seal_order
  Each node's families come in the forest's order, child by child.
  Tests the following:
  - in `s = a a a a` with `a = "x" / "x" "x" / "x" "x" "x"`, over eight
    "x", every node's families rise by production, child count, and each
    child's end and index in turn
  - s's families split the eight four ways, so many share their first child
    and some their second as well: a later child decides their order
  - every production kept whole, whatever the build's slider says
*/
static
bool d_internal_seal_order(void)
{
    struct dj_tests_general_kit      kit;
    struct dj_tests_general_spec     spec;
    struct dj_parsegen_parse_options options;
    struct dj_parsegen_forest        forest;
    uint32_t                         shared = 0u;
    bool                             ok     = false;

    memset(&options, 0, sizeof(options));
    options.binarize_from = D_PARSEGEN_BINARIZE_NEVER;

    // the kit the spec and the parse live in
    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    // the spec read, and eight x parsed by it
    if ( (d_internal_spec_open(&kit, &spec,
                               "s = a a a a\n"
                               "a = \"x\" / \"x\" \"x\" / \"x\" \"x\" \"x\"\n",
                               NULL, 0u, NULL, 0u))                         &&
         (d_parsegen_parse_bytes(spec.reader.tables, "xxxxxxxx", 8u,
                                 &options, &kit.arena, &forest,
                                 NULL) == 0)                                )
    {
        ok = ( (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK)  &&
               (d_internal_families_rise(&forest, &shared))      &&
               (shared >= 8u)                                    );
    }

    d_internal_spec_close(&spec);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_sentence
  Parses words, each a terminal's name, with tables. `_edges` holds the
lattice, which outlives the forest. False when a word names no terminal or the
parse is refused.
*/
static
bool d_internal_sentence(
    struct dj_tests_general_kit*     _kit,
    const struct dj_parsegen_tables* _t,
    const char* const*               _words,
    uint32_t                         _count,
    struct dj_parsegen_edge*         _edges,
    struct dj_parsegen_lattice*      _lattice,
    struct dj_parsegen_forest*       _forest
)
{
    for (uint32_t at = 0u; at < _count; at++)
    {
        const uint32_t terminal = d_parsegen_tables_symbol(_t, _words[at]);

        if ( (terminal == D_PARSEGEN_LR_NONE)   ||
             (terminal >= _t->terminal_count)   )
        {
            return false;
        }

        d_internal_edge(&_edges[at], at, at + 1u, terminal, 0u);
    }

    _lattice->edges      = _edges;
    _lattice->edge_count = _count;
    _lattice->positions  = _count + 1u;

    return (d_parsegen_parse(_t, _lattice, NULL, &_kit->arena, _forest,
                             &_kit->sink) == 0);
}

/*
d_internal_kinds_parse
  The same parses on every kind of table, for an ambiguous grammar: n+n+n read
twice, and n++n failing after its second token, expecting n alone.
*/
static
bool d_internal_kinds_parse(
    struct dj_tests_general_kit* _kit
)
{
    static const char* const both[5]  = { "n", "+", "n", "+", "n" };
    static const char* const wrong[4] = { "n", "+", "+", "n" };
    struct dj_parsegen_edge    edges[5];
    struct dj_parsegen_lattice lattice;
    struct dj_parsegen_forest  forest;
    bool                       ok = true;

    for (uint32_t kind = D_PARSEGEN_LR_IELR;
         ok && (kind <= D_PARSEGEN_LR_LR0);
         kind++)
    {
        const struct dj_parsegen_tables* const t =
            d_internal_tables_of(_kit, "E = E + E | n ;", kind);
        uint64_t count    = 0u;
        int      infinite = 0;

        ok = ( (t != NULL)                                           &&
               (t->kind == kind)                                     &&
               (d_internal_sentence(_kit, t, both, 5u, edges,
                                    &lattice, &forest))              &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK)      &&
               (d_parsegen_forest_count(&forest, &_kit->arena, &count,
                                        &infinite) == 0)             &&
               (count == 2u) && (!infinite)                          &&
               (d_internal_sentence(_kit, t, wrong, 4u, edges,
                                    &lattice, &forest))              &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_FAILED)  &&
               (forest.furthest == 2u)                               &&
               (d_parsegen_termset_count(&forest.expected) == 1u)    &&
               (d_parsegen_termset_test(&forest.expected,
                                        d_parsegen_tables_symbol(t,
                                                                 "n")))  );
    }

    return ok;
}

/*
d_internal_kinds_exact
  The mysterious grammar's two LALR(1) conflicts on each weaker kind: the
tables' alone, so warnings that need no declaration, and a declaration of one
is gone as it is for IELR(1). The dangling else's conflict, the grammar's own,
is declared the same way on every kind.
*/
static
bool d_internal_kinds_exact(
    struct dj_tests_general_kit* _kit
)
{
    static const uint32_t            conflicts[4] = { 0u, 2u, 2u, 6u };
    struct dj_parsegen_grammar       grammar;
    struct dj_parsegen_grammar       lowered;
    const struct dj_parsegen_tables* t            = NULL;
    char                             text[1024];
    bool                             ok           = true;

    memset(&lowered, 0, sizeof(lowered));

    for (uint32_t kind = D_PARSEGEN_LR_IELR;
         ok && (kind <= D_PARSEGEN_LR_LR0);
         kind++)
    {
        uint32_t declared = 0u;

        d_parse_diag_sink_reset(&_kit->sink);
        ok = ( (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) == 0)  &&
               (d_parsegen_grammar_init_heap(&lowered, 0u, 0u) == 0)  &&
               (d_internal_mysterious(&grammar))                      &&
               (d_parsegen_grammar_expect(&grammar, "p = `c`", "q = `c`",
                                          "d") == 0)                  &&
               (d_internal_build(_kit, &grammar, &lowered, kind, 0u,
                                 &t) == 0)                            &&
               (t != NULL)                                            &&
               (t->undeclared_count == 0u)                            &&
               (t->conflict_count == conflicts[kind])                 &&
               (d_internal_has(_kit, D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                    D_PARSEGEN_DIAG_FAMILY_EXPECTED_GONE))            &&
               (!d_internal_has(_kit, D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                    D_PARSEGEN_DIAG_FAMILY_CONFLICT))                 &&
               (d_internal_has(_kit, D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                    D_PARSEGEN_DIAG_FAMILY_TABLE_CONFLICT) ==
                (kind != D_PARSEGEN_LR_IELR))                         );

        for (uint32_t c = 0u; ok && (c < t->conflict_count); c++)
        {
            ok = (t->conflicts[c].own == 0u)                       &&
                 (t->conflicts[c].declared == D_PARSEGEN_LR_NONE)  &&
                 (d_parsegen_conflict_render(t, c, text,
                                             sizeof(text)) > 0u)   &&
                 (strstr(text, "'p = `c`'") != NULL)               &&
                 (strstr(text, "does not have this conflict") != NULL);
        }

        d_parsegen_grammar_release(&grammar);
        d_parsegen_grammar_release(&lowered);

        ok = ( ok                                                     &&
               (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) == 0)  &&
               (d_parsegen_grammar_init_heap(&lowered, 0u, 0u) == 0)  &&
               (d_internal_dangling(&grammar))                        &&
               (d_parsegen_grammar_expect(&grammar, "@1", NULL,
                                          "else") == 0)               &&
               (d_internal_build(_kit, &grammar, &lowered, kind,
                                 D_PARSEGEN_LR_NO_EXAMPLES,
                                 &t) == 0)                            &&
               (t != NULL) && (t->undeclared_count == 0u)             );

        // every conflict of the grammar's own is the one declared
        for (uint32_t c = 0u; ok && (c < t->conflict_count); c++)
        {
            ok        = ( (t->conflicts[c].own == 0u) ||
                          (t->conflicts[c].declared != D_PARSEGEN_LR_NONE) );
            declared += (t->conflicts[c].own != 0u) ? 1u : 0u;
        }

        ok = ok && (declared == 1u);

        d_parsegen_grammar_release(&grammar);
        d_parsegen_grammar_release(&lowered);
    }

    return ok;
}

/*
d_internal_kinds_index
  An ambiguous rule beside the mysterious ones: four conflicts of the grammar's
own, in two states on two terminals, which IELR(1) keeps, and two that LALR(1)
and SLR(1) make alone. Each weaker kind marks the four as the grammar's own and
the two as not, however its conflicts sort against IELR(1)'s.
*/
static
bool d_internal_kinds_index(
    struct dj_tests_general_kit* _kit
)
{
    static const char* const text =
        "S = E | X ; E = E + E | E * E | n ; "
        "X = a P d | a Q f | b P f | b Q d ; P = c ; Q = c ;";
    bool ok = true;

    for (uint32_t kind = D_PARSEGEN_LR_IELR;
         ok && (kind <= D_PARSEGEN_LR_SLR);
         kind++)
    {
        const struct dj_parsegen_tables* const t =
            d_internal_tables_of(_kit, text, kind);
        const uint32_t                         want =
            (kind == D_PARSEGEN_LR_IELR) ? 4u : 6u;
        uint32_t                               own    = 0u;
        uint32_t                               first  = D_PARSEGEN_LR_NONE;
        bool                                   spread = false;

        ok = ( (t != NULL)                   &&
               (t->conflict_count == want)  );

        // a shift's conflict is the grammar's own; a reduction's is not
        for (uint32_t c = 0u; ok && (c < t->conflict_count); c++)
        {
            const struct dj_parsegen_conflict* const conflict =
                &t->conflicts[c];

            ok = ( (conflict->own == 0u) ==
                   (conflict->second != D_PARSEGEN_LR_NONE) );

            // the first state of the grammar's own, then any other
            if ( (ok)                    &&
                 (conflict->own != 0u) )
            {
                spread = spread                                      ||
                         ( (first != D_PARSEGEN_LR_NONE)  &&
                           (conflict->state != first)    );
                first  = (first == D_PARSEGEN_LR_NONE)
                         ? conflict->state
                         : first;
            }

            own += conflict->own;
        }

        ok = ok && (own == 4u) && (spread);
    }

    return ok;
}

/*
d_internal_lr_kinds
  The four kinds of table, run alike, their conflict reports exact.
  Tests the following:
  - each kind parses an ambiguous grammar the same: the same count, the same
    furthest position and the same expected set
  - LALR(1), SLR(1) and LR(0) conflicts the grammar does not have are the
    tables' alone: warnings, needing and taking no declaration
  - a conflict of the grammar's own is declared the same way on every kind
  - with several conflicts of the grammar's own in several states, each weaker
    kind marks every one of them, and only them, as the grammar's own
  - the kind is in the key, the dump and the carried form
  - a kind that is none of the four is refused
*/
static
bool d_internal_lr_kinds(void)
{
    struct dj_tests_general_kit      kit;
    struct dj_parsegen_lr_options    options;
    struct dj_parsegen_grammar       grammar;
    struct dj_parsegen_grammar       lowered;
    const struct dj_parsegen_tables* t     = NULL;
    const struct dj_parsegen_tables* back  = NULL;
    const void*                      bytes = NULL;
    size_t                           size  = 0u;
    char                             text[256];
    bool                             ok;

    memset(&grammar, 0, sizeof(grammar));
    memset(&lowered, 0, sizeof(lowered));

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    memset(&options, 0, sizeof(options));
    t  = d_internal_tables_of(&kit, "S = L = R | R ; L = * R | id ; "
                                    "R = L ;", D_PARSEGEN_LR_SLR);
    ok = ( (d_internal_kinds_parse(&kit))                                &&
           (d_internal_kinds_exact(&kit))                                &&
           (d_internal_kinds_index(&kit))                                &&
           (t != NULL)                                                   &&
           (d_parsegen_tables_dump(t, text, sizeof(text)) > 0u)          &&
           (strncmp(text, "SLR(1) tables", 13u) == 0)                    &&
           (d_parsegen_tables_write(t, &kit.arena, &bytes, &size) == 0)  &&
           (d_parsegen_tables_read(bytes, size, t->key, &kit.arena, &back,
                                   &kit.sink) == 0)                      &&
           (back->kind == D_PARSEGEN_LR_SLR)                             &&
           (back->conflicts[0].own == 0u)                                );

    for (uint32_t kind = D_PARSEGEN_LR_LALR;
         ok && (kind <= D_PARSEGEN_LR_LR0);
         kind++)
    {
        struct dj_parsegen_lr_options other;

        memset(&other, 0, sizeof(other));
        other.kind = kind;
        ok         = (d_parsegen_tables_key(t->grammar_hash, &options) !=
                      d_parsegen_tables_key(t->grammar_hash, &other));
        options    = other;
    }

    d_parse_diag_sink_reset(&kit.sink);
    options.kind   = D_PARSEGEN_LR_LR0 + 1u;
    ok = ( ok                                                            &&
           (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) == 0)         &&
           (d_parsegen_grammar_init_heap(&lowered, 0u, 0u) == 0)         &&
           (d_internal_dangling(&grammar))                               &&
           (d_parsegen_lower(&grammar, &lowered, NULL, &kit.sink) == 0)  &&
           (d_parsegen_lr_build(&lowered, &options, &kit.arena, NULL,
                                &back, &kit.sink) == -1)                 &&
           (back == NULL)                                                &&
           (d_internal_has(&kit, D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                           D_PARSEGEN_DIAG_FAMILY_BAD_OPTION))      );

    d_parsegen_grammar_release(&grammar);
    d_parsegen_grammar_release(&lowered);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_wide_grammar
  Builds `s = x stop ; x = t000 | ... | t299`, its rules and alternatives in
the order given or reversed.
*/
static
bool d_internal_wide_grammar(
    struct dj_parsegen_grammar* _grammar,
    bool                        _reversed
)
{
    int32_t alternatives[D_INTERNAL_TESTS_GENERAL_WIDE];
    int32_t parts[2];
    char    name[8];

    for (uint32_t at = 0u; at < D_INTERNAL_TESTS_GENERAL_WIDE; at++)
    {
        const uint32_t n = _reversed ? D_INTERNAL_TESTS_GENERAL_WIDE - 1u - at
                                     : at;

        name[0]          = 't';
        name[1]          = (char)('0' + (n / 100u));
        name[2]          = (char)('0' + ((n / 10u) % 10u));
        name[3]          = (char)('0' + (n % 10u));
        name[4]          = '\0';
        alternatives[at] = d_parsegen_token_named(_grammar, name);
    }

    parts[0] = d_parsegen_ref(_grammar, "x");
    parts[1] = d_parsegen_token_named(_grammar, "stop");

    const int32_t s = d_parsegen_sequence(_grammar, parts, 2u);
    const int32_t x = d_parsegen_unordered(_grammar, alternatives,
                                           D_INTERNAL_TESTS_GENERAL_WIDE);

    if (_reversed)
    {
        return ( (d_parsegen_rule_add(_grammar, "x", x, 0u) == 0)    &&
                 (d_parsegen_rule_add(_grammar, "s", s, 0u) == 0)    &&
                 (d_parsegen_grammar_set_start(_grammar, "s") == 0)  &&
                 (d_parsegen_grammar_resolve(_grammar, NULL) == 0)   );
    }

    return ( (d_parsegen_rule_add(_grammar, "s", s, 0u) == 0)   &&
             (d_parsegen_rule_add(_grammar, "x", x, 0u) == 0)   &&
             (d_parsegen_grammar_resolve(_grammar, NULL) == 0)  );
}

/*
d_internal_wide_sets
  The wide grammar's sets, checked by hand: FIRST(s) is the 300 terminals of
the choice, FOLLOW(x) is stop alone, FOLLOW(s) the end alone.
*/
static
bool d_internal_wide_sets(
    struct dj_tests_general_kit*      _kit,
    const struct dj_parsegen_grammar* _grammar
)
{
    struct dj_parsegen_rule_sets sets;
    const int32_t stop = d_parsegen_terminal_find(_grammar, "stop");

    if ( (stop < 0)                                                     ||
         (d_parsegen_rule_sets_compute(_grammar, NULL, 0u, &_kit->arena,
                                       &sets, &_kit->sink) != 0)        )
    {
        return false;
    }

    const struct dj_parsegen_termset* const first =
        d_parsegen_rule_first(&sets, 0u);
    const uint32_t only_stop[1] = { (uint32_t)stop };
    const uint32_t only_end[1]  = { sets.end };
    bool           ok           = ( (sets.width > 256u)              &&
                                    (d_parsegen_termset_count(first) ==
                                     D_INTERNAL_TESTS_GENERAL_WIDE)  &&
                                    (!d_parsegen_termset_test(
                                         first, (uint32_t)stop))     );

    for (uint32_t at = 0u; ok && (at < _grammar->terminal_count); at++)
    {
        ok = ( (at == (uint32_t)stop) ||
               (d_parsegen_termset_test(first, at)) );
    }

    return ( ok                                  &&
             (d_internal_set_is(d_parsegen_rule_follow(&sets, 1u),
                                only_stop, 1u))  &&
             (d_internal_set_is(d_parsegen_rule_follow(&sets, 0u),
                                only_end, 1u))   );
}

/*
d_internal_wide
  A grammar of more than 256 terminals, end to end.
  Tests the following:
  - 301 token terminals build, and its sets agree with a hand check
  - its tables parse a sentence ending in the 300th terminal
  - a failure at the start expects all 300 terminals of the choice
  - the same rules in the other order, with the alternatives reversed, give
    the same hash and the same tables, byte for byte
*/
static
bool d_internal_wide(void)
{
    static const char* const last[2]  = { "t299", "stop" };
    static const char* const early[1] = { "stop" };
    struct dj_tests_general_kit      kit;
    struct dj_parsegen_grammar       grammar[2];
    struct dj_parsegen_grammar       lowered[2];
    const struct dj_parsegen_tables* t[2]     = { NULL, NULL };
    const void*                      bytes[2] = { NULL, NULL };
    size_t                           size[2]  = { 0u, 0u };
    struct dj_parsegen_edge          edges[2];
    struct dj_parsegen_lattice       lattice;
    struct dj_parsegen_forest        forest;
    bool                             ok = true;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    for (uint32_t at = 0u; ok && (at < 2u); at++)
    {
        ok = ( (d_parsegen_grammar_init_heap(&grammar[at], 0u, 0u) == 0)  &&
               (d_parsegen_grammar_init_heap(&lowered[at], 0u, 0u) == 0)  &&
               (d_internal_wide_grammar(&grammar[at], at == 1u))          &&
               (d_internal_build(&kit, &grammar[at], &lowered[at],
                                 D_PARSEGEN_LR_IELR, 0u,
                                 &t[at]) == 0)                            &&
               (d_parsegen_tables_write(t[at], &kit.arena, &bytes[at],
                                        &size[at]) == 0)                  );
    }

    ok = ( ok                                                                 &&
           (grammar[0].terminal_count == D_INTERNAL_TESTS_GENERAL_WIDE + 1u)  &&
           (d_internal_wide_sets(&kit, &grammar[0]))                          &&
           (d_parsegen_grammar_hash(&grammar[0]) ==
            d_parsegen_grammar_hash(&grammar[1]))                             &&
           (size[0] == size[1])                                               &&
           (memcmp(bytes[0], bytes[1], size[0]) == 0)                         &&
           (d_internal_sentence(&kit, t[0], last, 2u, edges,
                                &lattice, &forest))                           &&
           (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK)                   &&
           (d_internal_sentence(&kit, t[0], early, 1u, edges,
                                &lattice, &forest))                           &&
           (forest.status == (uint32_t)D_PARSEGEN_PARSE_FAILED)               &&
           (forest.furthest == 0u)                                            &&
           (d_parsegen_termset_count(&forest.expected) ==
            D_INTERNAL_TESTS_GENERAL_WIDE)                                    );

    for (uint32_t at = 0u; at < 2u; at++)
    {
        d_parsegen_grammar_release(&grammar[at]);
        d_parsegen_grammar_release(&lowered[at]);
    }

    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_pack_core
  The core source of the packs section: `core:sentence = core:cmd`, the
start; `core:cmd = go`, open; and `core:num = n`, sealed.
*/
static
bool d_internal_pack_core(
    struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*  _diag
)
{
    return ( (d_parsegen_grammar_source(_grammar, "core", 0) > 0)  &&
             (d_parsegen_rule_define(_grammar, "core:sentence",
                                     d_parsegen_ref(_grammar, "core:cmd"),
                                     0u, _diag) == 0)              &&
             (d_parsegen_rule_define(_grammar, "core:cmd",
                                     d_parsegen_token_named(_grammar,
                                                            "go"),
                                     (uint16_t)D_PARSEGEN_RULE_OPEN,
                                     _diag) == 0)                  &&
             (d_parsegen_rule_define(_grammar, "core:num",
                                     d_parsegen_token_named(_grammar, "n"),
                                     (uint16_t)D_PARSEGEN_RULE_SEALED,
                                     _diag) == 0)                  );
}

/*
d_internal_pack_extra
  The pack of the packs section, at a priority: `core:cmd =/ pack:word`, with
`pack:word = go`, which reads `go` a second way, and that conflict declared.
*/
static
bool d_internal_pack_extra(
    struct dj_parsegen_grammar* _grammar,
    int32_t                     _priority,
    struct dj_parse_diag_sink*  _diag
)
{
    return ( (d_parsegen_grammar_source(_grammar, "pack", _priority) > 0)  &&
             (d_parsegen_rule_extend(_grammar, "core:cmd",
                                     d_parsegen_ref(_grammar, "pack:word"),
                                     _diag) == 0)                          &&
             (d_parsegen_rule_define(_grammar, "pack:word",
                                     d_parsegen_token_named(_grammar,
                                                            "go"),
                                     0u, _diag) == 0)                      &&
             (d_parsegen_grammar_expect(_grammar, "core:cmd = `go`",
                                        "pack:word = `go`",
                                        "$end") == 0)                      );
}

/*
d_internal_pack_reading
  Builds the packs section's grammar, the pack read first or last, and
reports which source's production the best reading of `go` takes, and the
grammar's hash. False on any failure.
*/
static
bool d_internal_pack_reading(
    struct dj_tests_general_kit* _kit,
    bool                         _pack_first,
    int32_t                      _priority,
    const char**                 _winner,
    uint64_t*                    _hash
)
{
    static const char* const words[1] = { "go" };
    struct dj_parsegen_grammar       grammar;
    struct dj_parsegen_grammar       lowered;
    const struct dj_parsegen_tables* t = NULL;
    struct dj_parsegen_edge          edges[1];
    struct dj_parsegen_lattice       lattice;
    struct dj_parsegen_forest        forest;
    struct dj_parsegen_kbest         kbest;
    bool                             ok;

    memset(&lowered, 0, sizeof(lowered));

    ok = ( (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) == 0)           &&
           (d_parsegen_grammar_init_heap(&lowered, 0u, 0u) == 0)           &&
           ( (!_pack_first) ||
             (d_internal_pack_extra(&grammar, _priority,
                                    &_kit->sink)) )                        &&
           (d_internal_pack_core(&grammar, &_kit->sink))                   &&
           ( (_pack_first) ||
             (d_internal_pack_extra(&grammar, _priority,
                                    &_kit->sink)) )                        &&
           (d_parsegen_grammar_compose_check(&grammar, &_kit->sink) == 0)  &&
           (d_parsegen_grammar_set_start(&grammar, "core:sentence") == 0)  &&
           (d_parsegen_grammar_resolve(&grammar, &_kit->sink) == 0)        &&
           (d_internal_build(_kit, &grammar, &lowered,
                             D_PARSEGEN_LR_IELR, 0u, &t) == 0)             &&
           (t->conflict_count == 1u) && (t->undeclared_count == 0u)        &&
           (d_internal_sentence(_kit, t, words, 1u, edges, &lattice,
                                &forest))                                  &&
           (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK)                &&
           (d_parsegen_kbest_init(&kbest, &forest, &_kit->arena) == 0)     );

    *_hash = d_parsegen_grammar_hash(&grammar);

    // the node of core:cmd, read two ways: the best family's source
    for (uint32_t node = 0u; ok && (node < forest.node_count); node++)
    {
        if ( (forest.nodes[node].family_count == 2u)                    &&
             (strcmp(d_parsegen_tables_symbol_name(
                         t, forest.nodes[node].symbol),
                     "core:cmd") == 0)                                  )
        {
            ok = (d_parsegen_kbest_get(&kbest, node, 0u, NULL) == 1);

            const uint32_t family = d_parsegen_kbest_family(&kbest, node,
                                                            0u);

            *_winner = ok ? t->names + t->production_source[
                                forest.families[family].production]
                          : "";
        }
    }

    d_parsegen_grammar_release(&grammar);
    d_parsegen_grammar_release(&lowered);

    return ok;
}

/*
d_internal_packs
  Sources composed as a core and a pack are: names with namespaces, open and
sealed rules, the pack's own declared conflict, and ties broken by declared
priority, never by the order sources were read.
  Tests the following:
  - names like core:cmd and pack:word build, lower, and name the tables'
    symbols
  - a pack extends the core's open rule, and the conflict it brings is its
    declaration's, so generation succeeds
  - a pack may not extend the core's sealed rule
  - the best of two readings of equal cost is the higher priority source's:
    the pack's at 5, the core's at -5, whichever was read first
  - the hash is the same whichever source was read first
*/
static
bool d_internal_packs(void)
{
    struct dj_tests_general_kit kit;
    struct dj_parsegen_grammar  grammar;
    const char*                 winner[4] = { "", "", "", "" };
    uint64_t                    hash[4]   = { 0u, 0u, 0u, 0u };
    bool                        ok        = true;

    memset(&grammar, 0, sizeof(grammar));

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    for (uint32_t at = 0u; ok && (at < 4u); at++)
    {
        ok = d_internal_pack_reading(&kit, (at % 2u) == 1u,
                                     (at < 2u) ? 5 : -5,
                                     &winner[at], &hash[at]);
    }

    ok = ( ok                                            &&
           (strcmp(winner[0], "pack") == 0)              &&
           (strcmp(winner[1], "pack") == 0)              &&
           (strcmp(winner[2], "core") == 0)              &&
           (strcmp(winner[3], "core") == 0)              &&
           (hash[0] == hash[1]) && (hash[2] == hash[3])  );

    d_parse_diag_sink_reset(&kit.sink);
    ok = ( ok                                                     &&
           (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) == 0)  &&
           (d_internal_pack_core(&grammar, &kit.sink))            &&
           (d_parsegen_grammar_source(&grammar, "pack", 0) > 0)   &&
           (d_parsegen_rule_extend(&grammar, "core:num",
                                   d_parsegen_token_named(&grammar, "m"),
                                   &kit.sink) != 0)               &&
           (d_internal_has(&kit, D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                           D_PARSEGEN_DIAG_GRAMMAR_SEALED))  );

    d_parsegen_grammar_release(&grammar);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_abnf_read
  What the frontend reads, and what it sets.
  Tests the following:
  - every construct: =/, alternation, concatenation, bounded and optional
    repetition, groups, strings either way, values, ranges, dotted values,
    comments and continuation lines
  - rule names without regard to case; the core rules predefined
  - alternation unordered: ABC is both of Name's alternatives
  - the capabilities the spec uses are set on the grammar
  - a prose value is refused where it is written
*/
static
bool d_internal_abnf_read(void)
{
    static const char* const text =
        "Greeting = %s\"Hi\" SP Name [ \"!\" ]   ; a comment\n"
        "Name     = 1*8ALPHA\n"
        "         / %x41.42.43\n"
        "greeting =/ \"hey\" *2( %x30-39 ) %xE9\n"
        "\n"
        "; a line with a comment alone\n";
    static const char* const prose = "a = <anything at all>\n";
    struct dj_tests_general_kit  kit;
    struct dj_tests_general_spec spec;
    struct dj_parsegen_grammar   refused;
    bool                         ok = false;

    if ( (!d_internal_kit_open(&kit))                         ||
         (d_parsegen_grammar_init_heap(&refused, 0u, 0u) != 0)     )
    {
        return false;
    }

    if (d_internal_spec_open(&kit, &spec, text, NULL, 0u, NULL, 0u))
    {
        const uint64_t features = (uint64_t)spec.grammar.features;
        const uint64_t wanted   = (uint64_t)(D_PARSEGEN_UNORDERED_CHOICE |
                                             D_PARSEGEN_BOUNDED_REPEAT   |
                                             D_PARSEGEN_CASE_INSENSITIVE |
                                             D_PARSEGEN_LITERAL_STRING   |
                                             D_PARSEGEN_CHARACTER_CLASS  |
                                             D_PARSEGEN_UNICODE);

        ok = ( ((features & wanted) == wanted)                          &&
               (d_parsegen_rule_index(&spec.grammar, "greeting") == 0)  &&
               (d_parsegen_rule_index(&spec.grammar, "alpha") >= 0)     &&
               (d_internal_parses(&kit, &spec, "Hi Bob!") == 1u)        &&
               (d_internal_parses(&kit, &spec, "hi Bob") == 0u)         &&
               (d_internal_parses(&kit, &spec, "Hi ABC") == 2u)         &&
               (d_internal_parses(&kit, &spec, "HEY12\xc3\xa9") == 1u)  &&
               (d_internal_parses(&kit, &spec, "hey123\xc3\xa9") == 0u) );
    }

    ok = ( ok                                      &&
           (d_parsegen_abnf_read(&refused, prose, strlen(prose), "p", NULL,
                                 &kit.sink) != 0)  &&
           (d_internal_has(&kit, D_PARSEGEN_DIAG_DOMAIN_FRONTEND,
                           D_PARSEGEN_DIAG_ABNF_PROSE))  );

    d_parsegen_grammar_release(&refused);
    d_internal_spec_close(&spec);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_utf8_one
  Whether a reader of the non-ASCII scalar values matches a byte sequence
exactly when the reference decoder reads it as one such value.
*/
static
bool d_internal_utf8_one(
    const struct dj_tests_general_spec* _spec,
    struct dj_arena*                    _scratch,
    const unsigned char*                _bytes,
    size_t                              _length
)
{
    struct dj_parsegen_forest forest;
    uint32_t                  code_point = 0u;
    const size_t              width      =
        d_source_utf8_decode((const char*)_bytes, _length,
                             &code_point);
    const bool                want       = (width == _length)          &&
                                           (code_point >= 0x80u);
    bool                      got        = false;

    if (d_parsegen_parse_bytes(_spec->reader.tables, _bytes, _length, NULL,
                               _scratch, &forest, NULL) == 0)
    {
        got = (d_parsegen_forest_recognized(&forest) != 0);
    }

    d_arena_reset(_scratch);

    return (want == got);
}

/*
d_internal_utf8
  Code point ranges compiled to well-formed UTF-8, and nothing else.
  Tests the following:
  - every two-byte sequence matches exactly when it is a scalar value's
  - every three-byte sequence led by E0, ED or EF, where overlong forms and
    surrogates lie, the same
  - four-byte sequences across F0 to F4 and past, the same
  - every code point at an edge of a range or an encoded length
*/
static
bool d_internal_utf8(void)
{
    static const unsigned char leads[3] = { 0xE0u, 0xEDu, 0xEFu };
    struct dj_tests_general_kit  kit;
    struct dj_tests_general_spec spec;
    struct dj_arena              scratch;
    const struct dj_arena_config config = d_arena_config_default();
    unsigned char                bytes[4];
    bool                         ok = false;

    if ( (!d_internal_kit_open(&kit))                         ||
         (d_arena_init(&scratch, &config) != D_MEM_OK)             )
    {
        return false;
    }

    ok = d_internal_spec_open(&kit, &spec,
                              "s = %x80-D7FF / %xE000-10FFFF\n", NULL,
                              0u, NULL, 0u);

    for (uint32_t pair = 0u; ok && (pair < 0x10000u); pair++)
    {
        bytes[0] = (unsigned char)(pair >> 8);
        bytes[1] = (unsigned char)pair;
        ok       = d_internal_utf8_one(&spec, &scratch, bytes, 2u);
    }

    for (uint32_t at = 0u; ok && (at < 3u * 0x10000u); at++)
    {
        bytes[0] = leads[at >> 16];
        bytes[1] = (unsigned char)(at >> 8);
        bytes[2] = (unsigned char)at;
        ok       = d_internal_utf8_one(&spec, &scratch, bytes, 3u);
    }

    // four bytes: every lead from F0 to F7 against every second byte, and
    // continuation bytes at their edges
    for (uint32_t at = 0u; ok && (at < 8u * 256u * 4u); at++)
    {
        static const unsigned char tails[4] = { 0x7Fu, 0x80u, 0xBFu, 0xC0u };

        bytes[0] = (unsigned char)(0xF0u + (at >> 10));
        bytes[1] = (unsigned char)(at >> 2);
        bytes[2] = tails[at & 3u];
        bytes[3] = 0x80u;
        ok       = d_internal_utf8_one(&spec, &scratch, bytes, 4u);
    }

    // the edges, each encoded: the ASCII one must not match
    for (uint32_t at = 0u; ok && (at < 9u); at++)
    {
        static const uint32_t edges[9] =
        {
            0x7Fu, 0x80u, 0x7FFu, 0x800u, 0xD7FFu, 0xE000u, 0xFFFFu,
            0x10000u, 0x10FFFFu
        };
        const uint32_t length = d_parsegen_utf8_encode(edges[at], bytes);

        ok = (length > 0u)                                              &&
             (d_internal_utf8_one(&spec, &scratch, bytes, length));
    }

    d_arena_release(&scratch);
    d_internal_spec_close(&spec);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_abnf_core_moves
  Whether each core rule a spec names and does not define is added, under its
own name (a rule's name is kept in lower case), in specs of 0 to 96 rules of
their own besides: as a core rule's text is read, the grammar's pool grows,
and so may move, at some of them.
*/
static
bool d_internal_abnf_core_moves(
    struct dj_tests_general_kit* _kit
)
{
    static char text[96u * 40u + 64u];
    bool        ok = true;

    for (uint32_t count = 0u; (count <= 96u) && ok; count++)
    {
        struct dj_parsegen_grammar grammar;
        size_t                     at = 0u;

        for (uint32_t k = 0u; k < count; k++)
        {
            at += (size_t)snprintf(text + at, sizeof(text) - at,
                                   "rule-with-a-long-name-%u = %%x30\n",
                                   (unsigned)k);
        }

        at += (size_t)snprintf(text + at, sizeof(text) - at,
                               "last = WSP DIGIT ALPHA\n");
        d_parse_diag_sink_reset(&_kit->sink);

        if (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) != 0)
        {
            return false;
        }

        ok = ( (d_parsegen_abnf_read(&grammar, text, at, "core", NULL,
                                     &_kit->sink) == 0)         &&
               (d_parsegen_abnf_finish(&grammar, NULL, &_kit->arena,
                                       &_kit->sink) == 0)       &&
               (d_parsegen_rule_index(&grammar, "wsp") >= 0)    &&
               (d_parsegen_rule_index(&grammar, "digit") >= 0)  &&
               (d_parsegen_rule_index(&grammar, "alpha") >= 0)  );

        d_parsegen_grammar_release(&grammar);
    }

    return ok;
}

/*
d_internal_abnf_checks
  A spec's checks.
  Tests the following:
  - a rule named and never defined is an error, where it is named
  - a rule the first does not reach is a warning
  - a rule that reaches itself before reading anything is reported
  - a rule that derives itself outright is a warning
  - a rule two specs define differently is an error
  - a core rule a spec names is added under its own name, while the spec's
    pool grows as the rule is read
*/
static
bool d_internal_abnf_checks(void)
{
    static const char* const missing = "a = b \"x\"\n";
    static const char* const loose   = "a = \"x\" / a \"y\"\nc = \"z\"\n"
                                       "d = e / \"w\"\ne = d\n";
    static const char* const left    = "a = \"q\"\n";
    struct dj_tests_general_kit kit;
    struct dj_parsegen_grammar  first;
    struct dj_parsegen_grammar  second;
    bool                        ok = false;

    if ( (!d_internal_kit_open(&kit))                         ||
         (d_parsegen_grammar_init_heap(&first, 0u, 0u) != 0)  ||
         (d_parsegen_grammar_init_heap(&second, 0u, 0u) != 0)  )
    {
        return false;
    }

    ok = ( (d_parsegen_abnf_read(&first, missing, strlen(missing), "m",
                                 NULL, &kit.sink) == 0)        &&
           (d_parsegen_abnf_finish(&first, NULL, &kit.arena,
                                   &kit.sink) != 0)            &&
           (d_internal_has(&kit, D_PARSEGEN_DIAG_DOMAIN_FRONTEND,
                           D_PARSEGEN_DIAG_ABNF_UNDEFINED))    &&
           (kit.items[kit.sink.count - 1u].span.offset == 4u)  );

    d_parse_diag_sink_reset(&kit.sink);
    ok = ( ok                                                         &&
           (d_parsegen_abnf_read(&second, loose, strlen(loose), "l", NULL,
                                 &kit.sink) == 0)                     &&
           (d_parsegen_abnf_finish(&second, NULL, &kit.arena,
                                   &kit.sink) == 0)                   &&
           (d_internal_has(&kit, D_PARSEGEN_DIAG_DOMAIN_ANALYSIS,
                           D_PARSEGEN_DIAG_ANALYSIS_UNREACHABLE))     &&
           (d_internal_has(&kit, D_PARSEGEN_DIAG_DOMAIN_ANALYSIS,
                           D_PARSEGEN_DIAG_ANALYSIS_LEFT_RECURSIVE))  &&
           (d_internal_has(&kit, D_PARSEGEN_DIAG_DOMAIN_FRONTEND,
                           D_PARSEGEN_DIAG_ABNF_CYCLE))               &&
           (d_parsegen_abnf_read(&second, left, strlen(left), "r", NULL,
                                 &kit.sink) != 0)                     &&
           (d_internal_has(&kit, D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                           D_PARSEGEN_DIAG_GRAMMAR_REDEFINED))        &&
           (d_internal_abnf_core_moves(&kit))                         );

    d_parsegen_grammar_release(&first);
    d_parsegen_grammar_release(&second);
    d_internal_kit_close(&kit);

    return ok;
}

// URI
//   constant: RFC 3986's grammar, the part a URI with an authority needs.
static const char* const URI =
    "URI          = scheme \":\" hier-part [ \"?\" query ] [ \"#\" fragment ]\n"
    "hier-part    = \"//\" authority path-abempty / path-rootless\n"
    "scheme       = ALPHA *( ALPHA / DIGIT / \"+\" / \"-\" / \".\" )\n"
    "authority    = [ userinfo \"@\" ] host [ \":\" port ]\n"
    "userinfo     = *( unreserved / pct-encoded / sub-delims / \":\" )\n"
    "host         = IPv4address / reg-name\n"
    "port         = *DIGIT\n"
    "IPv4address  = dec-octet \".\" dec-octet \".\" dec-octet \".\" dec-octet\n"
    "dec-octet    = DIGIT / %x31-39 DIGIT / \"1\" 2DIGIT\n"
    "             / \"2\" %x30-34 DIGIT / \"25\" %x30-35\n"
    "reg-name     = *( unreserved / pct-encoded / sub-delims )\n"
    "path-abempty = *( \"/\" segment )\n"
    "path-rootless = segment-nz *( \"/\" segment )\n"
    "segment      = *pchar\n"
    "segment-nz   = 1*pchar\n"
    "pchar        = unreserved / pct-encoded / sub-delims / \":\" / \"@\"\n"
    "query        = *( pchar / \"/\" / \"?\" )\n"
    "fragment     = *( pchar / \"/\" / \"?\" )\n"
    "pct-encoded  = \"%\" HEXDIG HEXDIG\n"
    "unreserved   = ALPHA / DIGIT / \"-\" / \".\" / \"_\" / \"~\"\n"
    "sub-delims   = \"!\" / \"$\" / \"&\" / \"'\" / \"(\" / \")\"\n"
    "             / \"*\" / \"+\" / \",\" / \";\" / \"=\"\n";

/*
d_internal_match
  Whether a reading has a match of a rule over a span.
*/
static
bool d_internal_match(
    const struct dj_tests_general_spec*   _spec,
    const struct dj_parsegen_abnf_result* _result,
    const char*                           _rule,
    uint32_t                              _start,
    uint32_t                              _end
)
{
    for (uint32_t at = 0u; at < _result->match_count; at++)
    {
        const struct dj_parsegen_abnf_match* const match =
            &_result->matches[at];

        if ( (strcmp(d_parsegen_abnf_match_name(&_spec->reader, match),
                     _rule) == 0)                                       &&
             (match->start == _start) && (match->end == _end)          )
        {
            return true;
        }
    }

    return false;
}

/*
d_internal_abnf_reader
  A real spec run over bytes, and what its readings give.
  Tests the following:
  - a URI read, every part of it a match over its span
  - only the rules asked for are reported, under the root
  - an IPv4 address is also a registered name, so a reading refuses it,
    over the host's span, unless asked for the best derivation
  - a URI with a bad escape fails at the escape, expecting a hex digit
*/
static
bool d_internal_abnf_reader(void)
{
    static const char* const rules[6] =
    {
        "URI", "scheme", "host", "port", "path-abempty", "query"
    };
    static const char* const uri = "http://user@example.com:8080/a/b?x=1";
    struct dj_tests_general_kit    kit;
    struct dj_tests_general_spec   spec;
    struct dj_parsegen_abnf_result result;
    bool                           ok = false;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    if ( (d_internal_spec_open(&kit, &spec, URI, NULL, 0u, rules,
                               6u))                                &&
         (d_internal_read(&kit, &spec, uri, 0u, &result))         )
    {
        ok = ( (result.status == (uint32_t)D_PARSEGEN_ABNF_MATCHED)  &&
               (result.match_count == 6u)                            &&
               (result.matches[0].parent == D_PARSEGEN_LR_NONE)      &&
               (result.matches[1].parent == 0u)                      &&
               (d_internal_match(&spec, &result, "uri", 0u, 36u))    &&
               (d_internal_match(&spec, &result, "scheme", 0u, 4u))  &&
               (d_internal_match(&spec, &result, "host", 12u, 23u))  &&
               (d_internal_match(&spec, &result, "port", 24u, 28u))  &&
               (d_internal_match(&spec, &result, "path-abempty", 28u,
                                 32u))                               &&
               (d_internal_match(&spec, &result, "query", 33u,
                                 36u))                               );

        ok = ( ok                                                      &&
               (d_internal_read(&kit, &spec, "http://1.2.3.4/", 0u,
                                &result))                              &&
               (result.status == (uint32_t)D_PARSEGEN_ABNF_AMBIGUOUS)  &&
               (result.at == 7u) && (result.length == 7u)              &&
               (d_internal_read(&kit, &spec, "http://1.2.3.4/",
                                D_PARSEGEN_ABNF_BEST, &result))        &&
               (result.status == (uint32_t)D_PARSEGEN_ABNF_MATCHED)    &&
               (d_internal_read(&kit, &spec, "http://a/%zz", 0u,
                                &result))                              &&
               (result.status == (uint32_t)D_PARSEGEN_ABNF_NO_MATCH)   &&
               (result.at == 10u)                                      &&
               (d_internal_expects(&spec, &result,
                                   "0123456789abcdefABCDEF",
                                   false))                        );
    }

    d_internal_spec_close(&spec);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_abnf_conflicts
  Ambiguity found when a spec is written.
  Tests the following:
  - an ambiguous spec reports its conflicts, with counterexamples
  - a spec read one way reports none
*/
static
bool d_internal_abnf_conflicts(void)
{
    static const char* const ambiguous = "e = e \"+\" e / \"n\"\n";
    static const char* const single    = "e = e \"+\" t / t\nt = \"n\"\n";
    struct dj_tests_general_kit kit;
    struct dj_parsegen_grammar  first;
    struct dj_parsegen_grammar  second;
    struct dj_parsegen_grammar  scratch;
    bool                        ok = false;

    if ( (!d_internal_kit_open(&kit))                           ||
         (d_parsegen_grammar_init_heap(&first, 0u, 0u) != 0)    ||
         (d_parsegen_grammar_init_heap(&second, 0u, 0u) != 0)   ||
         (d_parsegen_grammar_init_heap(&scratch, 0u, 0u) != 0)  )
    {
        return false;
    }

    ok = ( (d_parsegen_abnf_read(&first, ambiguous, strlen(ambiguous), "a",
                                 NULL, &kit.sink) == 0)             &&
           (d_parsegen_abnf_finish(&first, NULL, &kit.arena,
                                   &kit.sink) == 0)                 &&
           (d_parsegen_abnf_conflicts(&first, &scratch, NULL, 0u,
                                      &kit.arena, &kit.sink) > 0)   &&
           (d_internal_has(&kit, D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                           D_PARSEGEN_DIAG_FAMILY_CONFLICT))        &&
           (d_parsegen_abnf_read(&second, single, strlen(single), "s",
                                 NULL, &kit.sink) == 0)             &&
           (d_parsegen_abnf_finish(&second, NULL, &kit.arena,
                                   &kit.sink) == 0)                 &&
           (d_parsegen_abnf_conflicts(&second, &scratch, NULL, 0u,
                                      &kit.arena, &kit.sink) == 0)  );

    d_parsegen_grammar_release(&first);
    d_parsegen_grammar_release(&second);
    d_parsegen_grammar_release(&scratch);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_abnf_cyclic
  An input a spec derives infinitely many ways is read as its least
derivation.
  Tests the following:
  - `s = s s s / "x" / ""` derives five "x" infinitely many ways; read with
    D_PARSEGEN_ABNF_BEST, every production whole and, where the build has
    the walk, binarized, it matches as the derivation of fewest nodes whose
    children end earliest, child by child: two s of one "x", then an s of
    three under it
  - without the flag the reading is refused as ambiguous, over the input
*/
static
bool d_internal_abnf_cyclic(void)
{
    static const uint32_t spans[7][3] =
    {
        { 0u, 5u, D_PARSEGEN_LR_NONE }, { 0u, 1u, 0u }, { 1u, 2u, 0u },
        { 2u, 5u, 0u }, { 2u, 3u, 3u }, { 3u, 4u, 3u }, { 4u, 5u, 3u }
    };
    static const uint32_t froms[2] =
    {
        D_PARSEGEN_BINARIZE_NEVER, D_PARSEGEN_BINARIZE_ALL
    };
    struct dj_tests_general_kit    kit;
    struct dj_tests_general_spec   spec;
    struct dj_parsegen_abnf_result result;
    bool                           ok = false;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    ok = d_internal_spec_open(&kit, &spec, "s = s s s / \"x\" / \"\"\n", NULL,
                              0u, NULL, 0u);

    // whole, and at all where the build has the walk
    for (uint32_t j = 0u;
         ( (ok) && (j < (uint32_t)D_INTERNAL_PARSEGEN_GLR_BINARIZED + 1u) );
         j++)
    {
        ok = ( (d_internal_read_at(&kit, &spec, "xxxxx",
                                   D_PARSEGEN_ABNF_BEST, froms[j],
                                   &result))                         &&
               (result.forest.cyclic != 0u)                          &&
               (result.status == (uint32_t)D_PARSEGEN_ABNF_MATCHED)  &&
               (result.match_count == 7u)                            );

        // each match over its span, under its parent
        for (uint32_t at = 0u; ( (ok) && (at < 7u) ); at++)
        {
            ok = ( (result.matches[at].start == spans[at][0])   &&
                   (result.matches[at].end == spans[at][1])     &&
                   (result.matches[at].parent == spans[at][2])  );
        }

        ok = ( ok                                                      &&
               (d_internal_read_at(&kit, &spec, "xxxxx", 0u, froms[j],
                                   &result))                           &&
               (result.status == (uint32_t)D_PARSEGEN_ABNF_AMBIGUOUS)  &&
               (result.at == 0u)                                       &&
               (result.length == 5u)                                   );
    }

    d_internal_spec_close(&spec);
    d_internal_kit_close(&kit);

    return ok;
}

#if (D_INTERNAL_PARSEGEN_GLR_BINARIZED == 1)

// D_INTERNAL_TESTS_GENERAL_RUNS
//   macro: the most runs of children d_internal_runs_of keeps.
#define D_INTERNAL_TESTS_GENERAL_RUNS   8192u

// dj_tests_general_runs
//   struct: the runs of children a forest's nodes stand for, each a digest of
// its node's key, its family's production and cost, and its children's keys.
struct dj_tests_general_runs
{
    const struct dj_parsegen_forest* forest;
    uint64_t                         owner;
    uint32_t                         production;
    uint32_t                         count;
    uint64_t                         cost;
    uint64_t                         digests[D_INTERNAL_TESTS_GENERAL_RUNS];
};

/*
d_internal_mix
  Mixes a value into a digest.
*/
static
uint64_t d_internal_mix(
    uint64_t _digest,
    uint64_t _value
)
{
    uint64_t h = _digest ^ (_value + 0x9E3779B97F4A7C15ull +
                            (_digest << 6) + (_digest >> 2));

    h *= 0xFF51AFD7ED558CCDull;
    h ^= h >> 33;

    return h;
}

/*
d_internal_node_key
  A forest node's key, the same in any forest of the same input: its symbol,
span and kind, a leaf's lattice edge, and its value where the parse has values.
*/
static
uint64_t d_internal_node_key(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _node
)
{
    const struct dj_parsegen_forest_node* const node = &_forest->nodes[_node];
    uint64_t key = d_internal_mix(d_internal_mix(d_internal_mix(1u,
                                                                node->symbol),
                                                 node->start),
                                  node->end);

    uint32_t at  = 0u;

    key = d_internal_mix(key, node->flags);

    // a valued parse's node is its value too
    for (at = 0u; ( (_forest->values != NULL) && (at < _forest->value_size) );
         at++)
    {
        key = d_internal_mix(key, _forest->values[node->value + at]);
    }

    return ((node->flags & D_PARSEGEN_FOREST_LEAF) != 0u)
           ? d_internal_mix(key, node->edge) : key;
}

/*
d_internal_run_seen
  A run visitor that keeps the run's digest.
*/
static
int d_internal_run_seen(
    void*           _ctx,
    uint32_t        _family,
    const uint32_t* _children,
    uint32_t        _count
)
{
    struct dj_tests_general_runs* const runs =
        (struct dj_tests_general_runs*)_ctx;
    uint64_t digest = d_internal_mix(d_internal_mix(runs->owner,
                                                    runs->production),
                                     runs->cost);
    uint32_t at     = 0u;

    (void)_family;

    for (at = 0u; at < _count; at++)
    {
        digest = d_internal_mix(digest,
                                d_internal_node_key(runs->forest,
                                                    _children[at]));
    }

    if (runs->count >= D_INTERNAL_TESTS_GENERAL_RUNS)
    {
        return 1;
    }

    runs->digests[runs->count++] = digest;

    return 0;
}

/*
d_internal_runs_of
  Every run of children the nodes a parsed forest's top reaches stand for,
intermediate nodes unpacked, in order of digest. False when the walk failed
or the runs overflowed.
*/
static
bool d_internal_runs_of(
    struct dj_tests_general_kit*     _kit,
    const struct dj_parsegen_forest* _forest,
    struct dj_tests_general_runs*    _runs
)
{
    unsigned char* const seen  =
        (unsigned char*)d_arena_allocate_zeroed_array(&_kit->arena,
                                                      _forest->node_count,
                                                      1u, 1u);
    uint32_t* const      stack =
        (uint32_t*)d_arena_allocate_array(&_kit->arena,
                                          _forest->node_count, 4u, 4u);
    uint32_t             top   = 0u;
    uint32_t             at    = 0u;

    _runs->forest = _forest;
    _runs->count  = 0u;

    if ( (!seen) || (!stack) || (_forest->top >= _forest->node_count) )
    {
        return false;
    }

    // each node the top reaches, once
    stack[top++]       = _forest->top;
    seen[_forest->top] = 1u;

    while (top > 0u)
    {
        const uint32_t                        node = stack[--top];
        const struct dj_parsegen_forest_node* n    = &_forest->nodes[node];
        uint32_t                              f    = 0u;

        for (f = 0u; f < n->family_count; f++)
        {
            const uint32_t family = n->first_family + f;
            const struct dj_parsegen_forest_family* const fam =
                &_forest->families[family];
            uint32_t c = 0u;

            // its children, to be reached in turn
            for (c = 0u; c < fam->child_count; c++)
            {
                const uint32_t child = _forest->children[fam->first_child + c];

                if (!seen[child])
                {
                    seen[child]  = 1u;
                    stack[top++] = child;
                }
            }

            // an intermediate node's runs are its owner's
            if ((n->flags & D_PARSEGEN_FOREST_INTERMEDIATE) != 0u)
            {
                continue;
            }

            _runs->owner      = d_internal_node_key(_forest, node);
            _runs->production = fam->production;
            _runs->cost       = fam->cost;

            if (d_parsegen_forest_runs(_forest, family, &_kit->arena,
                                       d_internal_run_seen, _runs) != 0)
            {
                return false;
            }
        }
    }

    // in order of digest: insertion sort, the runs being few
    for (at = 1u; at < _runs->count; at++)
    {
        const uint64_t digest = _runs->digests[at];
        uint32_t       to     = at;

        while ( (to > 0u) && (_runs->digests[to - 1u] > digest) )
        {
            _runs->digests[to] = _runs->digests[to - 1u];
            to--;
        }

        _runs->digests[to] = digest;
    }

    return true;
}

/*
d_internal_same_parse
  Whether two parses of one input agree: the status, the counts and the
stacks' sizes, the furthest position and the expected set of a failure, and,
where they parsed, the runs the top reaches, intermediate nodes unpacked.
*/
static
bool d_internal_same_parse(
    struct dj_tests_general_kit*     _kit,
    const struct dj_parsegen_forest* _whole,
    const struct dj_parsegen_forest* _binarized,
    struct dj_tests_general_runs*    _first,
    struct dj_tests_general_runs*    _second
)
{
    uint64_t whole     = 0u;
    uint64_t binarized = 0u;
    int      infinite  = 0;
    uint32_t at        = 0u;
    const uint32_t words = (_whole->expected.width + 63u) / 64u;

    if ( (_whole->status != _binarized->status)            ||
         (_whole->stack_nodes != _binarized->stack_nodes)  ||
         (_whole->stack_edges != _binarized->stack_edges)  ||
         (_whole->cyclic != _binarized->cyclic)            )
    {
        return false;
    }

    // a failure: where it stopped, what was expected, and the stacks there
    if (_whole->status != (uint32_t)D_PARSEGEN_PARSE_OK)
    {
        for (at = 0u; at < words; at++)
        {
            if (_whole->expected.words[at] != _binarized->expected.words[at])
            {
                return false;
            }
        }

        return ( (_whole->furthest == _binarized->furthest)  &&
                 (_whole->stacks.node_count ==
                  _binarized->stacks.node_count)             &&
                 (_whole->stacks.edge_count ==
                  _binarized->stacks.edge_count)             &&
                 (_whole->stacks.top_count == _binarized->stacks.top_count) );
    }

    if ( (d_parsegen_forest_count(_whole, &_kit->arena, &whole,
                                  &infinite) != 0)         ||
         (d_parsegen_forest_count(_binarized, &_kit->arena, &binarized,
                                  &infinite) != 0)         ||
         (whole != binarized)                              ||
         (!d_internal_runs_of(_kit, _whole, _first))       ||
         (!d_internal_runs_of(_kit, _binarized, _second))  ||
         (_first->count != _second->count)                 )
    {
        return false;
    }

    for (at = 0u; at < _first->count; at++)
    {
        if (_first->digests[at] != _second->digests[at])
        {
            return false;
        }
    }

    return true;
}

/*
d_internal_parse_at
  Parses bytes with a spec's tables at a binarize setting, quietly.
*/
static
bool d_internal_parse_at(
    struct dj_tests_general_kit*        _kit,
    const struct dj_tests_general_spec* _spec,
    const char*                         _text,
    uint32_t                            _from,
    struct dj_parsegen_forest*          _forest
)
{
    struct dj_parsegen_parse_options options;

    memset(&options, 0, sizeof(options));
    options.binarize_from = _from;
    options.flags         = D_PARSEGEN_PARSE_QUIET;

    return (d_parsegen_parse_bytes(_spec->reader.tables, _text,
                                   strlen(_text), &options, &_kit->arena,
                                   _forest, &_kit->sink) == 0);
}

// dj_tests_general_binarized_case
//   struct: a grammar, and inputs it is parsed with at every setting.
struct dj_tests_general_binarized_case
{
    const char* grammar;
    const char* inputs[4];
};

/*
d_internal_binarized_one
  One grammar's inputs, each parsed with every production whole and at each
setting the slider has, the two compared.
*/
static
bool d_internal_binarized_one(
    struct dj_tests_general_kit*                  _kit,
    const struct dj_tests_general_binarized_case* _case,
    struct dj_tests_general_runs*                 _first,
    struct dj_tests_general_runs*                 _second
)
{
    static const uint32_t froms[6] =
    {
        1u, 3u, 4u, 5u, D_PARSEGEN_BINARIZE_AUTO, 4294967293u
    };
    struct dj_tests_general_spec spec;
    struct dj_parsegen_forest    whole;
    struct dj_parsegen_forest    binarized;
    bool                         ok = false;
    uint32_t                     i  = 0u;
    uint32_t                     j  = 0u;

    if (!d_internal_spec_open(_kit, &spec, _case->grammar, NULL, 0u, NULL,
                              0u))
    {
        d_internal_spec_close(&spec);

        return false;
    }

    ok = true;

    for (i = 0u; ( (ok) && (i < 4u) && (_case->inputs[i] != NULL) ); i++)
    {
        ok = d_internal_parse_at(_kit, &spec, _case->inputs[i],
                                 D_PARSEGEN_BINARIZE_NEVER, &whole);

        for (j = 0u; ( (ok) && (j < 6u) ); j++)
        {
            ok = ( (d_internal_parse_at(_kit, &spec, _case->inputs[i],
                                        froms[j], &binarized))          &&
                   (d_internal_same_parse(_kit, &whole, &binarized,
                                          _first, _second))             );
        }
    }

    d_internal_spec_close(&spec);

    return ok;
}

/*
d_internal_binarized_same
  The binarized forest holds the derivations the whole one does.
  Tests the following:
  - on grammars with conflicts, rules of two to five symbols, empty rules
    and right-nulled reductions, each input parses at every setting of the
    slider - 1, 3, 4, 5, auto and the largest number - as with every
    production whole: the same status, count of parses and stacks, and,
    intermediate nodes unpacked, the same runs of children under every node
    the top reaches
  - a failure stops at the same position, expecting the same terminals,
    with stacks of the same size
*/
static
bool d_internal_binarized_same(void)
{
    static const struct dj_tests_general_binarized_case cases[6] =
    {
        { "s = s s / \"x\"\n",
          { "xxxxxxx", "x", "", NULL } },
        { "s = s s s / \"x\"\n",
          { "xxxxxxxxx", "xxxxxxxx", "xxy", NULL } },
        { "s = s s s s / s s s / \"x\"\n",
          { "xxxxxxxxxx", "xxxxx", NULL, NULL } },
        { "s = s \"+\" s o o / \"n\"\no = \"o\" / \"\"\n",
          { "n+no+n+no", "n+n+n", "n+o", NULL } },
        { "s = a a a \"x\" / s s s\na = \"a\" / \"\"\n",
          { "xxx", "axaaxx", "aaa", NULL } },
        { "e = e \"+\" e e / e \"*\" / \"n\" / \"(\" e \")\"\n",
          { "n+nn+nn*", "(n+nn)*+nn", "n+", NULL } }
    };
    struct dj_tests_general_kit kit;
    struct dj_tests_general_runs* first  = NULL;
    struct dj_tests_general_runs* second = NULL;
    bool                          ok     = true;
    uint32_t                      at     = 0u;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    first  = (struct dj_tests_general_runs*)
             d_arena_allocate_zeroed_array(&kit.arena, 1u,
                                           sizeof(*first), 8u);
    second = (struct dj_tests_general_runs*)
             d_arena_allocate_zeroed_array(&kit.arena, 1u,
                                           sizeof(*second), 8u);
    ok     = ( (first != NULL) && (second != NULL) );

    for (at = 0u; ( (ok) && (at < 6u) ); at++)
    {
        ok = d_internal_binarized_one(&kit, &cases[at], first, second);
    }

    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_runs_count
  A run visitor that counts runs, and stops the walk at a count of 3.
*/
static
int d_internal_runs_count(
    void*           _ctx,
    uint32_t        _family,
    const uint32_t* _children,
    uint32_t        _count
)
{
    uint32_t* const seen = (uint32_t*)_ctx;

    (void)_family;
    (void)_children;
    (void)_count;
    (*seen)++;

    return (*seen == 3u) ? 7 : 0;
}

/*
d_internal_binarized_families
  Whether every family of a forest is in the form the slider sets: a
production of `_from` symbols or more in twos, its second child an
intermediate node for the symbols after the first, and a shorter one whole;
an intermediate node's own families in twos, costing nothing.
*/
static
bool d_internal_binarized_families(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _from
)
{
    uint32_t node = 0u;
    uint32_t f    = 0u;

    for (node = 0u; node < _forest->node_count; node++)
    {
        const struct dj_parsegen_forest_node* const n = &_forest->nodes[node];

        for (f = 0u; f < n->family_count; f++)
        {
            const struct dj_parsegen_forest_family* const fam =
                &_forest->families[n->first_family + f];
            const uint32_t length = ((n->flags & D_PARSEGEN_FOREST_TOP) != 0u)
                                    ? 1u
                                    : d_parsegen_tables_rhs_length(
                                          _forest->tables, fam->production);
            const uint32_t second = (fam->child_count == 2u)
                                    ? _forest->children[fam->first_child + 1u]
                                    : 0u;
            const bool     split  =
                (fam->child_count == 2u) &&
                ((_forest->nodes[second].flags &
                  D_PARSEGEN_FOREST_INTERMEDIATE) != 0u);

            if ((n->flags & D_PARSEGEN_FOREST_INTERMEDIATE) != 0u)
            {
                if ( (fam->child_count != 2u)        ||
                     (fam->production != n->symbol)  ||
                     (fam->cost != 0u)               ||
                     (length - n->edge < 2u)         )
                {
                    return false;
                }

                continue;
            }

            if ( (length >= _from) && (length >= 3u) )
            {
                if ( (!split)                                            ||
                     (_forest->nodes[second].symbol != fam->production)  ||
                     (_forest->nodes[second].edge != 1u)                 )
                {
                    return false;
                }
            }
            else if ( (split) || (fam->child_count != length) )
            {
                return false;
            }
        }
    }

    return true;
}

/*
d_internal_binarized_form
  The binarized forest's form, and what the slider resolves to.
  Tests the following:
  - the forest says the slider it ran with: 1 and 2 as 3, a number as
    itself, never as never; auto as all on tables with a conflict and a rule
    of three symbols, and as never on tables with no conflict, or with none
    longer than two
  - at all, every family of a rule of three symbols or more has two
    children, the second an intermediate node for the rule's symbols after
    its first, flagged, its symbol the rule and its edge the dot; every
    intermediate node's families have two children and cost nothing, and
    every node's families rise in the seal's order; at 4, a rule of three
    symbols is kept whole
  - an empty tail is an intermediate node flagged empty too, spanning no
    position, and a family over it is one run
  - d_parsegen_forest_runs gives a whole family's children once, returns the
    value a visitor stops it with, and refuses bad arguments
*/
static
bool d_internal_binarized_form(void)
{
    struct dj_tests_general_kit  kit;
    struct dj_tests_general_spec three;
    struct dj_tests_general_spec mixed;
    struct dj_tests_general_spec plain;
    struct dj_tests_general_spec pairs;
    struct dj_tests_general_spec tail;
    struct dj_parsegen_forest    forest;
    uint32_t                     seen = 0u;
    bool                         ok   = false;

    memset(&mixed, 0, sizeof(mixed));
    memset(&plain, 0, sizeof(plain));
    memset(&pairs, 0, sizeof(pairs));
    memset(&tail, 0, sizeof(tail));

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    ok = ( (d_internal_spec_open(&kit, &three, "s = s s s / \"x\"\n", NULL,
                                 0u, NULL, 0u))        &&
           (d_internal_spec_open(&kit, &mixed,
                                 "s = s s s / s s s s / \"x\"\n", NULL,
                                 0u, NULL, 0u))        &&
           (d_internal_spec_open(&kit, &plain, "s = \"a\" \"b\" \"c\"\n",
                                 NULL, 0u, NULL, 0u))  &&
           (d_internal_spec_open(&kit, &pairs, "s = s s / \"x\"\n", NULL,
                                 0u, NULL, 0u))        &&
           (d_internal_spec_open(&kit, &tail,
                                 "s = \"a\" o o o\no = \"o\" / \"\"\n",
                                 NULL, 0u, NULL, 0u))  );

    // what the slider resolves to
    ok = ( ok                                                         &&
           (d_internal_parse_at(&kit, &three, "xxxxx", 1u, &forest))  &&
           (forest.binarize_from == 3u)                               &&
           (d_internal_parse_at(&kit, &three, "xxxxx", 2u, &forest))  &&
           (forest.binarize_from == 3u)                               &&
           (d_internal_parse_at(&kit, &three, "xxxxx", 7u, &forest))  &&
           (forest.binarize_from == 7u)                               &&
           (d_internal_parse_at(&kit, &three, "xxxxx",
                                D_PARSEGEN_BINARIZE_NEVER, &forest))  &&
           (forest.binarize_from == D_PARSEGEN_BINARIZE_NEVER)        &&
           (d_internal_parse_at(&kit, &three, "xxxxx",
                                D_PARSEGEN_BINARIZE_AUTO, &forest))   &&
           (forest.binarize_from == D_PARSEGEN_BINARIZE_ALL)          &&
           (d_internal_parse_at(&kit, &plain, "abc",
                                D_PARSEGEN_BINARIZE_AUTO, &forest))   &&
           (forest.binarize_from == D_PARSEGEN_BINARIZE_NEVER)        &&
           (d_internal_parse_at(&kit, &pairs, "xxx",
                                D_PARSEGEN_BINARIZE_AUTO, &forest))   &&
           (forest.binarize_from == D_PARSEGEN_BINARIZE_NEVER)        );

    // the families' form
    ok = ( ok                                                           &&
           (d_internal_parse_at(&kit, &three, "xxxxxxx",
                                D_PARSEGEN_BINARIZE_ALL, &forest))      &&
           (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK)             &&
           (d_internal_binarized_families(&forest, 3u))                 &&
           (d_internal_families_rise(&forest, &seen))                   &&
           (d_internal_parse_at(&kit, &mixed, "xxxxxxx", 4u, &forest))  &&
           (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK)             &&
           (d_internal_binarized_families(&forest, 4u))                 &&
           (d_internal_parse_at(&kit, &mixed, "xxxxxxx",
                                D_PARSEGEN_BINARIZE_NEVER, &forest))    &&
           (d_internal_binarized_families(&forest, 0xFFFFFFFFu))        );

    // an empty tail
    seen = 0u;

    if ( (ok)                            &&
         (d_internal_parse_at(&kit, &tail, "a", D_PARSEGEN_BINARIZE_ALL,
                              &forest))  &&
         (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK) )
    {
        const struct dj_parsegen_forest_node* const top =
            &forest.nodes[forest.top];
        const uint32_t s = forest.children[forest.families[
                               top->first_family].first_child];
        const uint32_t family = forest.nodes[s].first_family;
        const uint32_t empty  =
            forest.children[forest.families[family].first_child + 1u];

        ok = ( (forest.nodes[s].family_count == 1u)                   &&
               (forest.families[family].child_count == 2u)            &&
               (forest.nodes[empty].flags ==
                (D_PARSEGEN_FOREST_INTERMEDIATE |
                 D_PARSEGEN_FOREST_EMPTY))                            &&
               (forest.nodes[empty].start == D_PARSEGEN_NO_POSITION)  &&
               (forest.nodes[empty].edge == 1u)                       &&
               (d_parsegen_forest_runs(&forest, family, &kit.arena,
                                       d_internal_runs_count,
                                       &seen) == 0)                   &&
               (seen == 1u)                                           &&
               (d_internal_binarized_families(&forest, 3u))           );
    }
    else
    {
        ok = false;
    }

    // a whole family's one run, a visitor's stop, and bad arguments
    seen = 0u;
    ok   = ( ok                                                           &&
             (d_internal_parse_at(&kit, &pairs, "xxxxx",
                                  D_PARSEGEN_BINARIZE_ALL, &forest))      &&
             (forest.family_count >= 3u)                                  &&
             (d_parsegen_forest_runs(&forest, 0u, &kit.arena,
                                     d_internal_runs_count, &seen) == 0)  &&
             (seen == 1u)                                                 &&
             (d_parsegen_forest_runs(&forest, 1u, &kit.arena,
                                     d_internal_runs_count, &seen) == 0)  &&
             (d_parsegen_forest_runs(&forest, 2u, &kit.arena,
                                     d_internal_runs_count, &seen) == 7)  &&
             (d_parsegen_forest_runs(NULL, 0u, &kit.arena,
                                     d_internal_runs_count,
                                     &seen) == -1)                        &&
             (d_parsegen_forest_runs(&forest, forest.family_count,
                                     &kit.arena, d_internal_runs_count,
                                     &seen) == -1)                        &&
             (d_parsegen_forest_runs(&forest, 0u, &kit.arena, NULL,
                                     &seen) == -1)                        );

    d_internal_spec_close(&three);
    d_internal_spec_close(&mixed);
    d_internal_spec_close(&plain);
    d_internal_spec_close(&pairs);
    d_internal_spec_close(&tail);
    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_families_at
  How many families a parse of `_count` copies of x makes at a setting, or 0
when it does not parse.
*/
static
uint32_t d_internal_families_at(
    struct dj_tests_general_kit*        _kit,
    const struct dj_tests_general_spec* _spec,
    uint32_t                            _count,
    uint32_t                            _from
)
{
    char                      text[80];
    struct dj_parsegen_forest forest;

    if (_count >= sizeof(text))
    {
        return 0u;
    }

    memset(text, 'x', _count);
    text[_count] = '\0';

    return ( (d_internal_parse_at(_kit, _spec, text, _from, &forest))    &&
             (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK) )
           ? forest.family_count : 0u;
}

/*
d_internal_binarized_cubic
  A binarized parse grows as the cube of its input.
  Tests the following:
  - s = s s s / "x" parsed whole grows about 15 times as its input doubles,
    from 17 copies of x to 33 and from 33 to 65, and binarized under 9
    times: as n cubed, not n to the fourth
  - s = s s s s / "x" parsed whole grows more than 20 times from 22 to 43,
    and binarized under 9 times
*/
static
bool d_internal_binarized_cubic(void)
{
    struct dj_tests_general_kit  kit;
    struct dj_tests_general_spec three;
    struct dj_tests_general_spec four;
    uint32_t                     whole[3];
    uint32_t                     binarized[3];
    uint32_t                     at = 0u;
    bool                         ok = false;

    memset(&four, 0, sizeof(four));

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    ok = ( (d_internal_spec_open(&kit, &three, "s = s s s / \"x\"\n", NULL,
                                 0u, NULL, 0u))                         &&
           (d_internal_spec_open(&kit, &four, "s = s s s s / \"x\"\n",
                                 NULL, 0u, NULL, 0u))                   );

    for (at = 0u; ( (ok) && (at < 3u) ); at++)
    {
        const uint32_t count = (16u << at) + 1u;

        whole[at]     = d_internal_families_at(&kit, &three, count,
                                               D_PARSEGEN_BINARIZE_NEVER);
        binarized[at] = d_internal_families_at(&kit, &three, count,
                                               D_PARSEGEN_BINARIZE_ALL);
        ok            = ( (whole[at] > 0u) && (binarized[at] > 0u) );
    }

    for (at = 1u; ( (ok) && (at < 3u) ); at++)
    {
        ok = ( ((uint64_t)whole[at] > (uint64_t)whole[at - 1u] * 12u)      &&
               ((uint64_t)binarized[at] < (uint64_t)binarized[at - 1u] * 9u) );
    }

    for (at = 0u; ( (ok) && (at < 2u) ); at++)
    {
        const uint32_t count = (at == 0u) ? 22u : 43u;

        whole[at]     = d_internal_families_at(&kit, &four, count,
                                               D_PARSEGEN_BINARIZE_NEVER);
        binarized[at] = d_internal_families_at(&kit, &four, count,
                                               D_PARSEGEN_BINARIZE_ALL);
        ok            = ( (whole[at] > 0u) && (binarized[at] > 0u) );
    }

    ok = ( ok                                                      &&
           ((uint64_t)whole[1] > (uint64_t)whole[0] * 20u)         &&
           ((uint64_t)binarized[1] < (uint64_t)binarized[0] * 9u)  );

    d_internal_spec_close(&three);
    d_internal_spec_close(&four);
    d_internal_kit_close(&kit);

    return ok;
}

// D_INTERNAL_TESTS_GENERAL_COSTS
//   macro: how many derivations d_internal_binarized_evaluate reads by k-best.
#define D_INTERNAL_TESTS_GENERAL_COSTS  96u

/*
d_internal_doubled
  A family weight of two, for a counting semiring.
*/
static
void d_internal_doubled(
    void*                            _ctx,
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _family,
    void*                            _out
)
{
    const uint64_t two = 2u;

    (void)_ctx;
    (void)_forest;
    (void)_family;
    memcpy(_out, &two, 8u);

    return;
}

/*
d_internal_costs_of
  The costs of a forest's first `_count` derivations by k-best, in order.
*/
static
bool d_internal_costs_of(
    struct dj_tests_general_kit*     _kit,
    const struct dj_parsegen_forest* _forest,
    uint64_t*                        _costs,
    uint32_t                         _count
)
{
    struct dj_parsegen_kbest kbest;
    uint32_t                 rank = 0u;

    if (d_parsegen_kbest_init(&kbest, _forest, &_kit->arena) != 0)
    {
        return false;
    }

    for (rank = 0u; rank < _count; rank++)
    {
        if (d_parsegen_kbest_get(&kbest, _forest->top, rank,
                                 &_costs[rank]) != 1)
        {
            return false;
        }
    }

    return (d_parsegen_kbest_get(&kbest, _forest->top, _count,
                                 &_costs[0]) == 0);
}

/*
d_internal_binarized_evaluate
  Evaluation reads a binarized forest as it reads one kept whole.
  Tests the following:
  - over a lattice of five positions, each with two x edges of different
    costs, s = s s s / x has 96 parses at either setting
  - a caller's semiring that weighs every family two gives the same value at
    either setting: an intermediate node's families weigh one
  - k-best gives the 96 derivations' costs in the same order at either
    setting, and no 97th
*/
static
bool d_internal_binarized_evaluate(void)
{
    struct dj_tests_general_kit      kit;
    struct dj_tests_general_spec     three;
    struct dj_parsegen_edge          edges[10];
    struct dj_parsegen_lattice       lattice;
    struct dj_parsegen_parse_options options;
    struct dj_parsegen_forest        whole;
    struct dj_parsegen_forest        binarized;
    struct dj_parsegen_semiring      weighed;
    uint64_t                         first[D_INTERNAL_TESTS_GENERAL_COSTS];
    uint64_t                         second[D_INTERNAL_TESTS_GENERAL_COSTS];
    uint64_t                         a  = 0u;
    uint64_t                         b  = 0u;
    uint32_t                         at = 0u;
    bool                             ok = false;

    memset(&weighed, 0, sizeof(weighed));
    weighed.size    = 8u;
    weighed.zero    = &COUNTING_ZERO;
    weighed.one     = &COUNTING_ONE;
    weighed.sum     = d_internal_add;
    weighed.product = d_internal_multiply;
    weighed.family  = d_internal_doubled;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    ok = d_internal_spec_open(&kit, &three, "s = s s s / \"x\"\n", NULL, 0u,
                              NULL, 0u);

    if (ok)
    {
        const uint32_t x = three.reader.tables->bytemap[(unsigned char)'x'];

        for (at = 0u; at < 5u; at++)
        {
            d_internal_edge(&edges[2u * at], at, at + 1u, x, 1u + at);
            d_internal_edge(&edges[(2u * at) + 1u], at, at + 1u, x,
                            10u * (at + 1u));
        }

        lattice.edges      = edges;
        lattice.edge_count = 10u;
        lattice.positions  = 6u;
        memset(&options, 0, sizeof(options));
        options.binarize_from = D_PARSEGEN_BINARIZE_NEVER;
        ok = ( (d_parsegen_parse(three.reader.tables, &lattice, &options,
                                 &kit.arena, &whole, &kit.sink) == 0) );
        options.binarize_from = D_PARSEGEN_BINARIZE_ALL;
        ok = ( ok                                                     &&
               (d_parsegen_parse(three.reader.tables, &lattice, &options,
                                 &kit.arena, &binarized,
                                 &kit.sink) == 0)                     &&
               (binarized.binarize_from == D_PARSEGEN_BINARIZE_ALL)   &&
               (d_parsegen_forest_count(&whole, &kit.arena, &a,
                                        NULL) == 0)                   &&
               (d_parsegen_forest_count(&binarized, &kit.arena, &b,
                                        NULL) == 0)                   &&
               (a == 96u) && (b == 96u)                               &&
               (d_parsegen_forest_evaluate(&whole, &weighed, &kit.arena,
                                           &a) == 0)                  &&
               (d_parsegen_forest_evaluate(&binarized, &weighed,
                                           &kit.arena, &b) == 0)      &&
               (a == b) && (a > 96u)                                  &&
               (d_internal_costs_of(&kit, &whole, first,
                                    D_INTERNAL_TESTS_GENERAL_COSTS))  &&
               (d_internal_costs_of(&kit, &binarized, second,
                                    D_INTERNAL_TESTS_GENERAL_COSTS))  );
    }

    for (at = 0u; ( (ok) && (at < D_INTERNAL_TESTS_GENERAL_COSTS) ); at++)
    {
        ok = ( (first[at] == second[at])                    &&
               ( (at == 0u) || (first[at] >= first[at - 1u]) ) );
    }

    d_internal_spec_close(&three);
    d_internal_kit_close(&kit);

    return ok;
}

// dj_tests_general_valued
//   struct: a value hook's state: how many runs it was offered.
struct dj_tests_general_valued
{
    uint32_t offered;
    uint32_t reserved;
};

/*
d_internal_valued
  A reduce hook that gives a node its production, span and children's values
summed, modulo 3, costs that sum modulo 5, and refuses a sum of 4 modulo 7;
it counts the runs it is offered.
*/
static
int d_internal_valued(
    void*              _ctx,
    uint32_t           _production,
    uint32_t           _handle,
    const void* const* _children,
    uint32_t           _count,
    uint32_t           _start,
    uint32_t           _end,
    void*              _value,
    uint64_t*          _cost
)
{
    struct dj_tests_general_valued* const valued =
        (struct dj_tests_general_valued*)_ctx;
    uint64_t sum = (uint64_t)_production + ((uint64_t)_start * 3u) + _end;
    uint64_t one = 0u;
    uint32_t at  = 0u;

    (void)_handle;
    valued->offered++;

    for (at = 0u; at < _count; at++)
    {
        memcpy(&one, _children[at], 8u);
        sum += one;
    }

    if ((sum % 7u) == 4u)
    {
        return 0;
    }

    one    = sum % 3u;
    *_cost = sum % 5u;
    memcpy(_value, &one, 8u);

    return 1;
}

/*
d_internal_valued_parse
  Parses bytes with the valued hook at a binarize setting, counting the runs
it is offered.
*/
static
bool d_internal_valued_parse(
    struct dj_tests_general_kit*        _kit,
    const struct dj_tests_general_spec* _spec,
    const char*                         _text,
    uint32_t                            _from,
    struct dj_tests_general_valued*     _valued,
    struct dj_parsegen_forest*          _forest
)
{
    struct dj_parsegen_parse_options options;

    memset(&options, 0, sizeof(options));
    options.binarize_from = _from;
    options.value_size    = 8u;
    options.reduce        = d_internal_valued;
    options.reduce_ctx    = _valued;
    _valued->offered      = 0u;

    return (d_parsegen_parse_bytes(_spec->reader.tables, _text,
                                   strlen(_text), &options, &_kit->arena,
                                   _forest, &_kit->sink) == 0);
}

/*
d_internal_runs_valued
  Whether every intermediate node of a forest carries the values of the
symbols it stands for: each family's first child's value, then the values of
its second, intermediate or not.
*/
static
bool d_internal_runs_valued(
    const struct dj_parsegen_forest* _forest
)
{
    uint32_t node = 0u;
    uint32_t f    = 0u;

    for (node = 0u; node < _forest->node_count; node++)
    {
        const struct dj_parsegen_forest_node* const n = &_forest->nodes[node];
        const unsigned char* const run =
            (const unsigned char*)d_parsegen_forest_value(_forest, node);
        const uint32_t count =
            ((n->flags & D_PARSEGEN_FOREST_INTERMEDIATE) != 0u)
            ? d_parsegen_tables_rhs_length(_forest->tables, n->symbol) -
              n->edge
            : 0u;

        for (f = 0u; ( (count > 0u) && (f < n->family_count) ); f++)
        {
            const struct dj_parsegen_forest_family* const fam =
                &_forest->families[n->first_family + f];
            const uint32_t left  = _forest->children[fam->first_child];
            const uint32_t right = _forest->children[fam->first_child + 1u];

            if ( (run == NULL)                     ||
                 (memcmp(run, d_parsegen_forest_value(_forest, left),
                         8u) != 0)                 ||
                 (memcmp(run + 8u, d_parsegen_forest_value(_forest, right),
                         8u * (count - 1u)) != 0)  )
            {
                return false;
            }
        }
    }

    return true;
}

/*
d_internal_binarized_hook
  A hooked parse binarized holds the derivations, and values, of one kept
whole, and offers its hook no more runs.
  Tests the following:
  - with a hook that splits nodes by value, costs and refuses, each input of
    three grammars, rules of two to four symbols and empty ones among them,
    parses at all and at auto as with every production whole: the same
    status, count, stacks and, intermediate nodes unpacked, the same runs of
    children, values included, under every node the top reaches
  - the hook is offered no more runs binarized than whole
  - every intermediate node carries the values of the symbols it stands
    for, in order, from its own value on
*/
static
bool d_internal_binarized_hook(void)
{
    static const struct dj_tests_general_binarized_case cases[3] =
    {
        { "s = s s s / \"x\"\n",
          { "xxxxxxx", "xxxx", "", NULL } },
        { "s = s s s s / s s / \"x\"\n",
          { "xxxxxx", "xxx", NULL, NULL } },
        { "s = a a a \"x\" / s s s\na = \"a\" / \"\"\n",
          { "xxx", "axaaxx", "aaa", NULL } }
    };
    struct dj_tests_general_kit    kit;
    struct dj_tests_general_spec   spec;
    struct dj_tests_general_valued whole;
    struct dj_tests_general_valued binarized;
    struct dj_parsegen_forest      first;
    struct dj_parsegen_forest      second;
    struct dj_tests_general_runs*  runs_a = NULL;
    struct dj_tests_general_runs*  runs_b = NULL;
    bool                           ok     = false;
    uint32_t                       at     = 0u;
    uint32_t                       i      = 0u;
    uint32_t                       j      = 0u;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    runs_a = (struct dj_tests_general_runs*)
             d_arena_allocate_zeroed_array(&kit.arena, 1u,
                                           sizeof(*runs_a), 8u);
    runs_b = (struct dj_tests_general_runs*)
             d_arena_allocate_zeroed_array(&kit.arena, 1u,
                                           sizeof(*runs_b), 8u);
    ok     = ( (runs_a != NULL) && (runs_b != NULL) );

    for (at = 0u; ( (ok) && (at < 3u) ); at++)
    {
        ok = d_internal_spec_open(&kit, &spec, cases[at].grammar, NULL, 0u,
                                  NULL, 0u);

        for (i = 0u;
             ( (ok) && (i < 4u) && (cases[at].inputs[i] != NULL) );
             i++)
        {
            ok = d_internal_valued_parse(&kit, &spec, cases[at].inputs[i],
                                         D_PARSEGEN_BINARIZE_NEVER, &whole,
                                         &first);

            for (j = 0u; ( (ok) && (j < 2u) ); j++)
            {
                ok = ( (d_internal_valued_parse(
                            &kit, &spec, cases[at].inputs[i],
                            (j == 0u) ? D_PARSEGEN_BINARIZE_ALL
                                      : D_PARSEGEN_BINARIZE_AUTO,
                            &binarized, &second))                         &&
                       (second.binarize_from == D_PARSEGEN_BINARIZE_ALL)  &&
                       (binarized.offered <= whole.offered)               &&
                       (d_internal_runs_valued(&second))                  &&
                       (d_internal_same_parse(&kit, &first, &second,
                                              runs_a, runs_b))            );
            }
        }

        d_internal_spec_close(&spec);
    }

    d_internal_kit_close(&kit);

    return ok;
}

/*
d_internal_same_reading
  Whether two readings of one input agree: their status, where they stopped
or parted, and every match.
*/
static
bool d_internal_same_reading(
    const struct dj_parsegen_abnf_result* _whole,
    const struct dj_parsegen_abnf_result* _binarized
)
{
    // the status, and the span, line and column it names
    if ( (_whole->status != _binarized->status)  ||
         (_whole->at != _binarized->at)          ||
         (_whole->length != _binarized->length)  ||
         (_whole->line != _binarized->line)      ||
         (_whole->column != _binarized->column)  )
    {
        return false;
    }

    // the same matches, in the same order, each linked the same way
    if (_whole->match_count != _binarized->match_count)
    {
        return false;
    }

    for (uint32_t at = 0u; at < _whole->match_count; at++)
    {
        const struct dj_parsegen_abnf_match* const a = &_whole->matches[at];
        const struct dj_parsegen_abnf_match* const b =
            &_binarized->matches[at];

        // a match that differs in any field
        if ( (a->symbol != b->symbol)            ||
             (a->start != b->start)              ||
             (a->end != b->end)                  ||
             (a->parent != b->parent)            ||
             (a->first_child != b->first_child)  ||
             (a->next != b->next)                )
        {
            return false;
        }
    }

    return true;
}

/*
d_internal_reading_one
  One spec's inputs, each read with every production whole and at each
setting asked for, with and without D_PARSEGEN_ABNF_BEST, the readings
compared.
*/
static
bool d_internal_reading_one(
    struct dj_tests_general_kit*                  _kit,
    struct dj_tests_general_spec*                 _spec,
    const struct dj_tests_general_binarized_case* _case
)
{
    static const uint32_t froms[4] =
    {
        D_PARSEGEN_BINARIZE_ALL, 4u, D_PARSEGEN_BINARIZE_AUTO,
        D_PARSEGEN_BINARIZE_NEVER
    };
    bool ok = true;

    for (uint32_t i = 0u;
         ( (ok) && (i < 4u) && (_case->inputs[i] != NULL) );
         i++)
    {
        for (uint32_t flags = 0u;
             ( (ok) && (flags <= D_PARSEGEN_ABNF_BEST) );
             flags += D_PARSEGEN_ABNF_BEST)
        {
            struct dj_parsegen_abnf_result whole;

            ok = d_internal_read_at(_kit, _spec, _case->inputs[i], flags,
                                    D_PARSEGEN_BINARIZE_NEVER, &whole);

            // each setting, read again and compared
            for (uint32_t j = 0u; ( (ok) && (j < 4u) ); j++)
            {
                struct dj_parsegen_abnf_result binarized;

                ok = ( (d_internal_read_at(_kit, _spec, _case->inputs[i],
                                           flags, froms[j], &binarized))  &&
                       (d_internal_same_reading(&whole, &binarized))      );
            }
        }
    }

    return ok;
}

/*
d_internal_intermediates
  How many intermediate nodes a forest holds.
*/
static
uint32_t d_internal_intermediates(
    const struct dj_parsegen_forest* _forest
)
{
    uint32_t count = 0u;

    for (uint32_t at = 0u; at < _forest->node_count; at++)
    {
        // a node of a binarized production's run
        if ((_forest->nodes[at].flags & D_PARSEGEN_FOREST_INTERMEDIATE) != 0u)
        {
            count++;
        }
    }

    return count;
}

/*
d_internal_binarized_reader
  The ABNF reader reads a binarized forest as it reads one kept whole.
  Tests the following:
  - a URI spec's reader, its rules of up to seven symbols binarized, reads
    a URI and an IPv4 address at all, at 4 and at auto as with every
    production whole: the same matches, and the same refusal of the
    address, over the host's span, unless asked for the best derivation
  - specs of three and four symbols, empty items among them, a date of
    five, and one whose readings part inside a run, so its node has one
    family binarized, read the same at each setting, matched, ambiguous,
    empty or not matched, with D_PARSEGEN_ABNF_BEST and without; the last
    refuses its input over the whole span, as whole
  - the reader parses at the setting asked for: its forest says so, and
    holds intermediate nodes, none of them a match
  - specs that derive an input infinitely many ways read it at each
    setting the same, tree and all, and part its readings at the same span
*/
static
bool d_internal_binarized_reader(void)
{
    static const char* const rules[6] =
    {
        "URI", "scheme", "host", "port", "path-abempty", "query"
    };
    static const struct dj_tests_general_binarized_case cases[7] =
    {
        { NULL,
          { "http://user@example.com:8080/a/b?x=1", "http://1.2.3.4/",
            "http://a/%zz", NULL } },
        { "s = s s s / \"x\"\n",
          { "xxxxxxx", "xxx", "x", "xx" } },
        { "list = item item item item\nitem = \"x\" / \"\"\n",
          { "xx", "xxxx", "", "xxxxx" } },
        { "date = year \"-\" month \"-\" day\nyear = 4DIGIT\n"
          "month = 2DIGIT\nday = 2DIGIT\n",
          { "2026-12-27", "2026-1-27", NULL, NULL } },
        { "top = \"<\" x x \">\"\nx = \"a\" / \"aa\"\n",
          { "<aaa>", "<aa>", "<aaaa>", "<a>" } },
        { "s = s s s s / \"x\" / \"\"\n",
          { "xx", "x", "xxxxxx", NULL } },
        { "s = s s s / \"x\" / \"\"\n",
          { "xxxxx", "xxxxxxx", NULL, NULL } }
    };
    struct dj_tests_general_kit  kit;
    struct dj_tests_general_spec spec;
    bool                         ok = false;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    ok = true;

    // each spec, its inputs read at every setting
    for (uint32_t at = 0u; ( (ok) && (at < 7u) ); at++)
    {
        ok = (at == 0u)
             ? d_internal_spec_open(&kit, &spec, URI, NULL, 0u, rules, 6u)
             : d_internal_spec_open(&kit, &spec, cases[at].grammar, NULL,
                                    0u, NULL, 0u);
        ok = ( (ok)                                                  &&
               (d_internal_reading_one(&kit, &spec, &cases[at]))     );

        // the first: its forest at all holds intermediate nodes
        if ( (ok) && (at == 0u) )
        {
            struct dj_parsegen_abnf_result result;

            ok = ( (d_internal_read_at(&kit, &spec, cases[0].inputs[0], 0u,
                                       D_PARSEGEN_BINARIZE_ALL, &result))  &&
                   (result.status ==
                    (uint32_t)D_PARSEGEN_ABNF_MATCHED)                     &&
                   (result.match_count > 0u)                               &&
                   (result.forest.binarize_from ==
                    D_PARSEGEN_BINARIZE_ALL)                               &&
                   (d_internal_intermediates(&result.forest) > 0u)         );
        }

        // the fifth: two readings that part inside one family's run
        if ( (ok) && (at == 4u) )
        {
            struct dj_parsegen_abnf_result result;

            ok = ( (d_internal_read_at(&kit, &spec, cases[4].inputs[0], 0u,
                                       D_PARSEGEN_BINARIZE_ALL, &result))  &&
                   (result.status ==
                    (uint32_t)D_PARSEGEN_ABNF_AMBIGUOUS)                   &&
                   (result.at == 0u)                                       &&
                   (result.length == 5u)                                   );
        }

        // the sixth: a cyclic forest, ambiguous without the best derivation
        if ( (ok) && (at == 5u) )
        {
            struct dj_parsegen_abnf_result result;

            ok = ( (d_internal_read_at(&kit, &spec, cases[5].inputs[0], 0u,
                                       D_PARSEGEN_BINARIZE_ALL, &result))  &&
                   (result.forest.cyclic != 0u)                            &&
                   (result.status ==
                    (uint32_t)D_PARSEGEN_ABNF_AMBIGUOUS)                   );
        }

        d_internal_spec_close(&spec);
    }

    d_internal_kit_close(&kit);

    return ok;
}

#endif  // D_INTERNAL_PARSEGEN_GLR_BINARIZED

/*
d_internal_options_find
  How many warnings of a family code a sink holds.
*/
static
uint32_t d_internal_options_find(
    const struct dj_parse_diag_sink* _sink,
    uint16_t                         _code
)
{
    uint32_t count = 0u;
    int32_t  at    = -1;

    do
    {
        at     = d_parse_diag_find(_sink,
                                   (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                                   _code, (uint32_t)(at + 1));
        count += (at >= 0) ? 1u : 0u;
    } while (at >= 0);

    return count;
}

/*
d_internal_binarized_options
  The slider's cap and what a parse says of it.
  Tests the following:
  - a parse that leaves the slider 0 runs with the build's default
  - a cap of one partial reduction stops a binarized parse of an ambiguous
    input at the cap, and a parse kept whole never reaches it
  - max_partials below its band, or above it, is one warning each, and none
    under D_PARSEGEN_PARSE_QUIET; the parse runs as asked
  - a parse with a reduce hook is binarized as any parse is: asked for all,
    or for auto on tables with a conflict, it runs at all and says nothing
  - a build without the binarized walk keeps every production whole: asked
    for all, it says so once, as a warning
*/
static
bool d_internal_binarized_options(void)
{
    static const char* const input  = "xxxxxxx";
    const uint16_t           bad    =
        (uint16_t)D_PARSEGEN_DIAG_FAMILY_BAD_OPTION;
    const uint32_t           hooked =
        (D_INTERNAL_PARSEGEN_GLR_BINARIZED == 1) ? D_PARSEGEN_BINARIZE_ALL
                                                 : D_PARSEGEN_BINARIZE_NEVER;
    struct dj_tests_general_kit        kit;
    struct dj_tests_general_spec       spec;
    struct dj_tests_general_arithmetic arithmetic;
    struct dj_parsegen_parse_options   options;
    struct dj_parsegen_forest          forest;
    bool                               ok = false;

    if (!d_internal_kit_open(&kit))
    {
        return false;
    }

    ok = d_internal_spec_open(&kit, &spec, "s = s s s / \"x\"\n", NULL, 0u,
                              NULL, 0u);

    if (ok)
    {
        const struct dj_parsegen_tables* const t = spec.reader.tables;

        // the build's default: 1 and 2 as all, auto as all on these tables
        const uint32_t knob     = (uint32_t)D_CFG_PARSEGEN_GLR_BINARIZE_FROM;
        const uint32_t resolved = ( (knob < D_PARSEGEN_BINARIZE_ALL)  ||
                                    (knob == D_PARSEGEN_BINARIZE_AUTO) )
                                  ? D_PARSEGEN_BINARIZE_ALL : knob;

        memset(&options, 0, sizeof(options));
        ok = ( (d_parsegen_parse_bytes(t, input, 7u, &options, &kit.arena,
                                       &forest, &kit.sink) == 0)        &&
               (forest.binarize_from == resolved)                       );

#if (D_INTERNAL_PARSEGEN_GLR_BINARIZED == 1)
        // the cap on partial reductions, and its band
        const uint64_t factor = (uint64_t)D_PARSEGEN_PARSE_EXTREME_FACTOR;
        const uint16_t far    =
            (uint16_t)D_PARSEGEN_DIAG_FAMILY_EXTREME_OPTION;

        d_parse_diag_sink_reset(&kit.sink);
        options.binarize_from = D_PARSEGEN_BINARIZE_ALL;
        options.max_partials  = 1u;
        ok = ( ok                                                   &&
               (d_parsegen_parse_bytes(t, input, 7u, &options,
                                       &kit.arena, &forest,
                                       &kit.sink) == 0)             &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_LIMIT)  &&
               (d_internal_options_find(&kit.sink, far) == 1u)      );
        options.binarize_from = D_PARSEGEN_BINARIZE_NEVER;
        ok = ( ok                                                &&
               (d_parsegen_parse_bytes(t, input, 7u, &options,
                                       &kit.arena, &forest,
                                       &kit.sink) == 0)          &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK)  );
        d_parse_diag_sink_reset(&kit.sink);
        options.binarize_from = D_PARSEGEN_BINARIZE_ALL;
        options.max_partials  = (uint32_t)(D_PARSEGEN_PARSE_STOCK_PARTIALS *
                                           factor) + 1u;
        ok = ( ok                                                &&
               (d_parsegen_parse_bytes(t, input, 7u, &options,
                                       &kit.arena, &forest,
                                       &kit.sink) == 0)          &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK)  &&
               (d_internal_options_find(&kit.sink, far) == 1u)   );
        d_parse_diag_sink_reset(&kit.sink);
        options.max_partials = 1u;
        options.flags        = D_PARSEGEN_PARSE_QUIET;
        ok = ( ok                                               &&
               (d_parsegen_parse_bytes(t, input, 7u, &options,
                                       &kit.arena, &forest,
                                       &kit.sink) == 0)         &&
               (d_internal_options_find(&kit.sink, far) == 0u)  );
#endif  // D_INTERNAL_PARSEGEN_GLR_BINARIZED

        // a hooked parse, asked for all and for auto
        d_parse_diag_sink_reset(&kit.sink);
        memset(&options, 0, sizeof(options));
        arithmetic.tables     = t;
        arithmetic.input      = input;
        arithmetic.refused    = 1000;
        options.value_size    = 8u;
        options.reduce        = d_internal_subtract;
        options.reduce_ctx    = &arithmetic;
        options.binarize_from = D_PARSEGEN_BINARIZE_ALL;
        ok = ( ok                                                 &&
               (d_parsegen_parse_bytes(t, input, 7u, &options, &kit.arena,
                                       &forest, &kit.sink) == 0)  &&
               (forest.binarize_from == hooked)                   &&
               (d_internal_options_find(&kit.sink, bad) ==
                ((hooked == D_PARSEGEN_BINARIZE_ALL) ? 0u : 1u))  &&
               (!d_parse_diag_failed(&kit.sink))                  );
        d_parse_diag_sink_reset(&kit.sink);
        options.binarize_from = D_PARSEGEN_BINARIZE_AUTO;
        ok = ( ok                                                 &&
               (d_parsegen_parse_bytes(t, input, 7u, &options, &kit.arena,
                                       &forest, &kit.sink) == 0)  &&
               (forest.binarize_from == hooked)                   &&
               (d_internal_options_find(&kit.sink, bad) == 0u)    );

#if (D_INTERNAL_PARSEGEN_GLR_BINARIZED == 0)
        // a build without the binarized walk
        d_parse_diag_sink_reset(&kit.sink);
        memset(&options, 0, sizeof(options));
        options.binarize_from = D_PARSEGEN_BINARIZE_ALL;
        ok = ( ok                                                   &&
               (d_parsegen_parse_bytes(t, input, 7u, &options, &kit.arena,
                                       &forest, &kit.sink) == 0)    &&
               (forest.binarize_from == D_PARSEGEN_BINARIZE_NEVER)  &&
               (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK)     &&
               (d_internal_options_find(&kit.sink, bad) == 1u)      );
#endif  // D_INTERNAL_PARSEGEN_GLR_BINARIZED
    }

    d_internal_spec_close(&spec);
    d_internal_kit_close(&kit);

    return ok;
}

#else

/*
d_internal_nothing
  Stands in for the suite in a build without a heap, whose grammars cannot
grow: it holds, and runs nothing.
*/
static
bool d_internal_nothing(void)
{
    return true;
}

#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

// d_tests_parsegen_general
//   constant: the suite - each item's sections, in the order the items are
// numbered.
const struct dj_tests_section d_tests_parsegen_general[] =
{
#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
    { "parsegen_general_tokens",             d_internal_tokens             },
    { "parsegen_general_termset",            d_internal_termset            },
    { "parsegen_general_stages",             d_internal_stages             },
    { "parsegen_general_stage_calls",        d_internal_stage_calls        },
    { "parsegen_general_bnf_text",           d_internal_bnf_text           },
    { "parsegen_general_lower",              d_internal_lower              },
    { "parsegen_general_compose",            d_internal_compose            },
    { "parsegen_general_packs",              d_internal_packs              },
    { "parsegen_general_lr_ielr",            d_internal_lr_ielr            },
    { "parsegen_general_lr_conflicts",       d_internal_lr_conflicts       },
    { "parsegen_general_textbook",           d_internal_textbook           },
    { "parsegen_general_lr_kinds",           d_internal_lr_kinds           },
    { "parsegen_general_lr_reports",         d_internal_lr_reports         },
    { "parsegen_general_wide",               d_internal_wide               },
    { "parsegen_general_carried",            d_internal_carried            },
    { "parsegen_general_ambiguity",          d_internal_ambiguity          },
    { "parsegen_general_empty",              d_internal_empty              },
    { "parsegen_general_lattice",            d_internal_lattice            },
    { "parsegen_general_hook",               d_internal_hook               },
    { "parsegen_general_failure",            d_internal_failure            },
    { "parsegen_general_stacks",             d_internal_stacks             },
    { "parsegen_general_limits",             d_internal_limits             },
    { "parsegen_general_extremes",           d_internal_extreme_caps       },
    { "parsegen_general_linear",             d_internal_linear             },
    { "parsegen_general_seal_order",         d_internal_seal_order         },
#if (D_INTERNAL_PARSEGEN_GLR_BINARIZED == 1)
    { "parsegen_general_binarized",          d_internal_binarized_same     },
    { "parsegen_general_binarized_form",     d_internal_binarized_form     },
    { "parsegen_general_binarized_cubic",    d_internal_binarized_cubic    },
    { "parsegen_general_binarized_evaluate", d_internal_binarized_evaluate },
    { "parsegen_general_binarized_hook",     d_internal_binarized_hook     },
    { "parsegen_general_binarized_reader",   d_internal_binarized_reader   },
#endif  // D_INTERNAL_PARSEGEN_GLR_BINARIZED
    { "parsegen_general_binarized_options",  d_internal_binarized_options  },
    { "parsegen_general_abnf_read",          d_internal_abnf_read          },
    { "parsegen_general_utf8",               d_internal_utf8               },
    { "parsegen_general_abnf_checks",        d_internal_abnf_checks        },
    { "parsegen_general_abnf_reader",        d_internal_abnf_reader        },
    { "parsegen_general_abnf_cyclic",        d_internal_abnf_cyclic        },
    { "parsegen_general_abnf_conflicts",     d_internal_abnf_conflicts     }
#else
    { "parsegen_general_nothing",            d_internal_nothing            }
#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
};

// d_tests_parsegen_general_count
//   constant: how many sections the table above holds in this build.
const size_t d_tests_parsegen_general_count =
    sizeof(d_tests_parsegen_general) / sizeof(d_tests_parsegen_general[0]);
