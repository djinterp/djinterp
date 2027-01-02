/*******************************************************************************
* djinterp [parsegen]                                         parsegen_c_tests.c
*
* Parsegen's C suite: a grammar built, rendered, analysed and routed, and
* terminal sets combined, each through the C API alone and on storage the
* sections declare.
*   ONE GAP IN THE C API SHOWS HERE. Facts, pools, programs, registries,
* operator sets and sinks each have an initializer that binds caller storage; a
* grammar has none, so d_internal_c_scratch_bind binds its fields by
* hand - the same fields DFixedGrammar binds in C++. The day C gains
* d_parsegen_grammar_init_fixed, that function is one call.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parsegen/c/parsegen_c_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./parsegen_c_tests.h"  // corresponding header
// std
#include <stdbool.h>  // bool, true, false
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // qsort
#include <string.h>   // memcmp, memcpy, memset, strcmp
// djinterp
#include "../../../../../inc/djinterp/c/memory/arena.h"  // dj_arena
#include "../../../../../inc/djinterp/modules/parse/c/charset.h"  // dj_parse_charset
#include "../../../../../inc/djinterp/modules/parse/c/diagnostic.h"  // the sink
#include "../../../../../inc/djinterp/modules/parsegen/c/analysis.h"  // facts, analyze
#include "../../../../../inc/djinterp/modules/parsegen/c/grammar.h"  // the grammar
#include "../../../../../inc/djinterp/modules/parsegen/c/registry.h"  // stage selection
#include "../../../../../inc/djinterp/modules/parsegen/c/termset.h"  // terminal sets
#include "../../../../../inc/djinterp/c/util/dhash.h"  // D_HASH_FNV1A64_BASIS
#include "../../../../../src/djinterp/modules/parsegen/c/lr_internal.h"  // the generator's two orders
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, uint8_t,
                                                     // uint16_t, uint32_t,
                                                     // uint64_t

// D_INTERNAL_TESTS_C_LR_ROWS
//   macro: how many rows a section gives an order of the LR generator's.
#define D_INTERNAL_TESTS_C_LR_ROWS    5000u

// D_INTERNAL_TESTS_C_LR_VALUES
//   macro: how many values a row's numbers can have: fewer than the rows, so
// that most stand in more than one.
#define D_INTERNAL_TESTS_C_LR_VALUES  97u

// dj_tests_parsegen_c_scratch
//   struct: a grammar over storage the struct itself carries, so that a
// section needs no allocator.
struct dj_tests_parsegen_c_scratch
{
    struct dj_parsegen_node    nodes[32];
    struct dj_parsegen_rule    rules[4];
    char                      bytes[256];
    struct dj_parse_pool_entry entries[16];
    struct dj_parsegen_grammar grammar;
};

// dj_tests_parsegen_c_facts
//   struct: the facts analysis fills for a scratch grammar, over storage the
// struct itself carries.
struct dj_tests_parsegen_c_facts
{
    struct dj_parsegen_node_facts nodes[32];
    struct dj_parsegen_rule_facts rules[4];
    uint32_t                     work[8];
    uint8_t                      mark[4];
    int32_t                      stack[32];
    struct dj_parsegen_facts      facts;
};

/*
d_internal_c_scratch_bind
  Gives a scratch grammar its storage. C has no fixed-storage initializer for
a grammar, so this binds the fields DFixedGrammar binds in C++.
*/
static
void d_internal_c_scratch_bind(
    struct dj_tests_parsegen_c_scratch* _scratch
)
{
    d_parsegen_grammar_init(&_scratch->grammar);

    _scratch->grammar.nodes         = _scratch->nodes;
    _scratch->grammar.node_capacity = 32u;
    _scratch->grammar.rules         = _scratch->rules;
    _scratch->grammar.rule_capacity = 4u;

    d_parse_pool_init(&_scratch->grammar.pool,
                      _scratch->bytes,
                      (uint32_t)sizeof(_scratch->bytes),
                      _scratch->entries,
                      16u);

    return;
}

/*
d_internal_c_facts_bind
  Gives scratch facts their storage, sized for a scratch grammar.
*/
static
void d_internal_c_facts_bind(
    struct dj_tests_parsegen_c_facts* _facts
)
{
    d_parsegen_facts_init(&_facts->facts,
                          _facts->nodes,
                          32u,
                          _facts->rules,
                          4u,
                          _facts->work,
                          _facts->mark,
                          _facts->stack);

    return;
}

/*
d_internal_c_define_digits
  Defines `S = [0-9]+ ;` in a grammar and reports the body it built.
*/
static
int32_t d_internal_c_define_digits(
    struct dj_parsegen_grammar* _grammar
)
{
    struct dj_parse_charset digits = { 0 };

    if (d_parse_charset_parse(&digits, "0-9") != 0)
    {
        return D_PARSEGEN_NO_NODE;
    }

    const int32_t digit = d_parsegen_class(_grammar, &digits);
    const int32_t body  = d_parsegen_repeat(_grammar,
                                            digit,
                                            1u,
                                            D_PARSEGEN_UNBOUNDED);

    if ( (body == D_PARSEGEN_NO_NODE)                         ||
         (d_parsegen_rule_add(_grammar, "S", body, 0u) != 0)  )
    {
        return D_PARSEGEN_NO_NODE;
    }

    return body;
}

/*
d_internal_c_define_sum
  Defines the left-recursive `E = E '+' T / T ;` and `T = [0-9] ;` in a
grammar. Each node is built in a statement of its own, since C leaves the
order of the calls in an initializer list unspecified.
*/
static
bool d_internal_c_define_sum(
    struct dj_parsegen_grammar* _grammar
)
{
    struct dj_parse_charset digits = { 0 };

    if (d_parse_charset_parse(&digits, "0-9") != 0)
    {
        return false;
    }

    const int32_t e_ref   = d_parsegen_ref(_grammar, "E");
    const int32_t plus    = d_parsegen_literal(_grammar, "+");
    const int32_t t_ref   = d_parsegen_ref(_grammar, "T");
    const int32_t left[3] = { e_ref, plus, t_ref };
    const int32_t seq     = d_parsegen_sequence(_grammar, left, 3u);
    const int32_t t_alt   = d_parsegen_ref(_grammar, "T");
    const int32_t alts[2] = { seq, t_alt };
    const int32_t body    = d_parsegen_ordered(_grammar, alts, 2u);
    const int32_t digit   = d_parsegen_class(_grammar, &digits);

    return ( (d_parsegen_rule_add(_grammar, "E", body, 0u) == 0)   &&
             (d_parsegen_rule_add(_grammar, "T", digit, 0u) == 0)  &&
             (d_parsegen_grammar_resolve(_grammar, NULL) == 0)     );
}

/*
d_internal_c_grammar_build
  A grammar, built from C.
  Tests the following:
  - construction declares the capabilities it uses
  - `+` is a bound, not a counted repetition
  - the result resolves and verifies
*/
static
bool d_internal_c_grammar_build(void)
{
    struct dj_tests_parsegen_c_scratch scratch = { 0 };

    d_internal_c_scratch_bind(&scratch);

    if ( (d_internal_c_define_digits(&scratch.grammar) ==
          D_PARSEGEN_NO_NODE)                                       ||
         (d_parsegen_grammar_resolve(&scratch.grammar, NULL) != 0)  ||
         (d_parsegen_grammar_verify(&scratch.grammar, NULL) != 0)   )
    {
        return false;
    }

    return ( (d_parsegen_features_has(scratch.grammar.features,
                                      D_PARSEGEN_CHARACTER_CLASS))      &&
             (!d_parsegen_features_any(scratch.grammar.features,
                                       D_PARSEGEN_BOUNDED_REPEAT))      );
}

/*
d_internal_c_grammar_render
  A grammar, as canonical text.
  Tests the following:
  - `S = [0-9]+ ;` renders as exactly that, one rule to a line
*/
static
bool d_internal_c_grammar_render(void)
{
    struct dj_tests_parsegen_c_scratch scratch  = { 0 };
    char                              text[64] = { 0 };

    d_internal_c_scratch_bind(&scratch);

    if (d_internal_c_define_digits(&scratch.grammar) ==
        D_PARSEGEN_NO_NODE)
    {
        return false;
    }

    (void)d_parsegen_grammar_render(&scratch.grammar, text, sizeof(text));

    return (strcmp(text, "S = [0-9]+ ;\n") == 0);
}

/*
d_internal_c_grammar_unresolved
  A reference to a rule nobody defined.
  Tests the following:
  - resolution fails
  - the failure is found by the grammar's domain and its own code
*/
static
bool d_internal_c_grammar_unresolved(void)
{
    struct dj_tests_parsegen_c_scratch scratch   = { 0 };
    struct dj_parse_diagnostic         items[4]  = { 0 };
    char                              text[256] = { 0 };
    struct dj_parse_diag_sink          sink      = { 0 };

    d_internal_c_scratch_bind(&scratch);
    d_parse_diag_sink_init(&sink, items, 4u, text, (uint32_t)sizeof(text));

    const int32_t missing = d_parsegen_ref(&scratch.grammar, "Missing");

    return ( (missing != D_PARSEGEN_NO_NODE)                             &&
             (d_parsegen_rule_add(&scratch.grammar,
                                  "R",
                                  missing,
                                  0u) == 0)                              &&
             (d_parsegen_grammar_resolve(&scratch.grammar, &sink) != 0)  &&
             (d_parse_diag_find(
                  &sink,
                  (uint16_t)D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                  (uint16_t)D_PARSEGEN_DIAG_GRAMMAR_UNRESOLVED_REF,
                  0u) >= 0)                                              );
}

/*
d_internal_c_analysis
  What analysis derives that construction cannot see.
  Tests the following:
  - building and resolving a left-recursive grammar declares no left recursion
  - analysis succeeds on it, and finds its first rule left-recursive
  - analysis folds what it derived into the grammar's capability mask
*/
static
bool d_internal_c_analysis(void)
{
    struct dj_tests_parsegen_c_scratch scratch = { 0 };
    struct dj_tests_parsegen_c_facts   facts   = { 0 };

    d_internal_c_scratch_bind(&scratch);
    d_internal_c_facts_bind(&facts);

    if ( (!d_internal_c_define_sum(&scratch.grammar))            ||
         (d_parsegen_features_any(scratch.grammar.features,
                                  D_PARSEGEN_LEFT_RECURSION))          )
    {
        return false;
    }

    return ( (d_parsegen_analyze(&scratch.grammar,
                                 &facts.facts,
                                 NULL) == 0)                       &&
             (d_parsegen_left_recursive(&facts.facts, 0))          &&
             (d_parsegen_features_any(scratch.grammar.features,
                                      D_PARSEGEN_LEFT_RECURSION))  );
}

/*
d_internal_c_head_set
  What a choice can begin with, read from analysis; no test read it before.
  Tests the following:
  - an analysed choice's head set is the union of its alternatives' first
    sets: `E = E '+' T / T` begins with a digit, never with `+`
  - a node that is no choice, or facts it has none in, is refused
  - no output, or no grammar, is refused
*/
static
bool d_internal_c_head_set(void)
{
    struct dj_tests_parsegen_c_scratch scratch = { 0 };
    struct dj_tests_parsegen_c_facts   facts   = { 0 };
    struct dj_parse_charset            head    = { 0 };

    d_internal_c_scratch_bind(&scratch);
    d_internal_c_facts_bind(&facts);

    // the sum grammar, analysed
    if ( (!d_internal_c_define_sum(&scratch.grammar))  ||
         (d_parsegen_analyze(&scratch.grammar,
                             &facts.facts,
                             NULL) != 0)              )
    {
        return false;
    }

    const int32_t choice = scratch.grammar.rules[0].body;
    const int     read   = d_parsegen_choice_head_set(&scratch.grammar,
                                                      &facts.facts,
                                                      choice,
                                                      &head);
    const bool    digits = ( (d_parse_charset_test(&head,
                                                   (unsigned char)'0') != 0)  &&
                             (d_parse_charset_test(&head,
                                                   (unsigned char)'9') != 0)  &&
                             (d_parse_charset_test(&head,
                                                   (unsigned char)'+') == 0) );

    return ( (read == 0)                                &&
             (digits)                                   &&
             (d_parsegen_choice_head_set(&scratch.grammar,
                                         NULL,
                                         choice,
                                         &head) == -1)  &&
             (d_parsegen_choice_head_set(NULL,
                                         &facts.facts,
                                         choice,
                                         &head) == -1)  &&
             (d_parsegen_choice_head_set(&scratch.grammar,
                                         &facts.facts,
                                         choice,
                                         NULL) == -1)   &&
             (d_parsegen_choice_head_set(&scratch.grammar,
                                         &facts.facts,
                                         -1,
                                         &head) == -1)  );
}

/*
d_internal_c_bound_tables
  Side tables a caller gives a grammar with no heap; no test bound them before.
  Tests the following:
  - terminals declared into a bound table take its slots in order, and a name
    declared again is the terminal it already is
  - a bound table is never grown: a name past its capacity is refused
  - binding again empties the tables
*/
static
bool d_internal_c_bound_tables(void)
{
    struct dj_tests_parsegen_c_scratch scratch      = { 0 };
    uint32_t                           terminals[2] = { 0u, 0u };

    d_internal_c_scratch_bind(&scratch);
    d_parsegen_grammar_bind_tables(&scratch.grammar,
                                   terminals,
                                   2u,
                                   NULL,
                                   0u,
                                   NULL,
                                   0u);

    const int32_t x     = d_parsegen_terminal_declare(&scratch.grammar,
                                                      "x");
    const int32_t y     = d_parsegen_terminal_declare(&scratch.grammar,
                                                      "y");
    const int32_t z     = d_parsegen_terminal_declare(&scratch.grammar,
                                                      "z");
    const int32_t again = d_parsegen_terminal_declare(&scratch.grammar,
                                                      "x");
    const bool    full  = ( (x == 0)                                  &&
                            (y == 1)                                  &&
                            (z == -1)                                 &&
                            (again == 0)                              &&
                            (scratch.grammar.terminal_count == 2u)    &&
                            (scratch.grammar.terminals == terminals)  &&
                            (d_parsegen_terminal_find(&scratch.grammar,
                                                      "y") == 1) );

    d_parsegen_grammar_bind_tables(&scratch.grammar,
                                   terminals,
                                   2u,
                                   NULL,
                                   0u,
                                   NULL,
                                   0u);
    d_parsegen_grammar_bind_tables(NULL,
                                   terminals,
                                   2u,
                                   NULL,
                                   0u,
                                   NULL,
                                   0u);

    return ( (full)                                  &&
             (scratch.grammar.terminal_count == 0u)  &&
             (d_parsegen_terminal_find(&scratch.grammar,
                                       "y") == -1) );
}

/*
d_internal_c_routing
  A derived capability, routed on.
  Tests the following:
  - a stage is a plain declaration: designated initializers spell it in C
  - once analysed, a left-recursive grammar is passed over by the family that
    rejects left recursion and selects the one that provides it
*/
static
bool d_internal_c_routing(void)
{
    struct dj_tests_parsegen_c_scratch scratch   = { 0 };
    struct dj_tests_parsegen_c_facts   facts     = { 0 };
    struct dj_parsegen_stage           stages[2] = { 0 };
    struct dj_parsegen_registry        registry  = { 0 };

    const struct dj_parsegen_stage peg =
    {
        .name    = "peg",
        .kind    = D_PARSEGEN_STAGE_FAMILY,
        .rejects = D_PARSEGEN_LEFT_RECURSION | D_PARSEGEN_UNORDERED_CHOICE
    };

    const struct dj_parsegen_stage lr =
    {
        .name     = "lr",
        .kind     = D_PARSEGEN_STAGE_FAMILY,
        .provides = D_PARSEGEN_LEFT_RECURSION,
        .rejects  = D_PARSEGEN_SYNTACTIC_PREDICATE
    };

    d_internal_c_scratch_bind(&scratch);
    d_internal_c_facts_bind(&facts);
    d_parsegen_registry_init(&registry, stages, 2u);

    if ( (d_parsegen_registry_add(&registry, &peg) != 0)  ||
         (d_parsegen_registry_add(&registry, &lr) != 0)   ||
         (!d_internal_c_define_sum(&scratch.grammar))     ||
         (d_parsegen_analyze(&scratch.grammar,
                             &facts.facts,
                             NULL) != 0)                  )
    {
        return false;
    }

    const struct dj_parsegen_stage* const chosen =
        d_parsegen_registry_select(&registry,
                                   D_PARSEGEN_STAGE_FAMILY,
                                   scratch.grammar.features,
                                   NULL);

    return ( (chosen != NULL)                   &&
             (strcmp(chosen->name, "lr") == 0)  );
}

/**
 * @brief Names terminal 5 "five", and leaves every other to its number.
 *
 * @param[in] _ctx  unused.
 * @param[in] _id   the terminal.
 * @return the name, or NULL.
 */
static const char*
d_internal_c_termset_name(
    void*    _ctx,
    uint32_t _id
)
{
    (void)_ctx;

    return (_id == 5u) ? "five" : NULL;
}

/*
d_internal_c_termset_sets
  Terminal sets over caller storage: removed from, intersected, hashed and
rendered.
  Tests the following:
  - a member removed, and an id past the width ignored
  - intersecting keeps what both sets hold and says whether a member went; a
    set of another width is left alone
  - equal sets hash alike, sets of other widths do not, and none hashes to
    the basis
  - a set rendered by name and by number; an empty one as `{ }`; a buffer
    too small cut short and terminated, the length the whole needs returned
*/
static bool
d_internal_c_termset_sets(void)
{
    uint64_t                   words_a[2] = { 0u, 0u };
    uint64_t                   words_b[2] = { 0u, 0u };
    uint64_t                   words_c[1] = { 0u };
    struct dj_parsegen_termset a;
    struct dj_parsegen_termset b;
    struct dj_parsegen_termset c;
    char                       text[32]   = { 0 };
    char                       small[6]   = { 0 };

    d_parsegen_termset_bind(&a,
                            words_a,
                            70u);
    d_parsegen_termset_bind(&b,
                            words_b,
                            70u);
    d_parsegen_termset_bind(&c,
                            words_c,
                            10u);
    d_parsegen_termset_add(&a,
                           1u);
    d_parsegen_termset_add(&a,
                           5u);
    d_parsegen_termset_add(&a,
                           65u);
    d_parsegen_termset_add(&b,
                           5u);
    d_parsegen_termset_add(&b,
                           65u);
    d_parsegen_termset_add(&b,
                           69u);
    d_parsegen_termset_remove(&a,
                              1u);
    d_parsegen_termset_remove(&a,
                              99u);

    const bool removed   = ( (!d_parsegen_termset_test(&a,
                                                       1u))         &&
                             (d_parsegen_termset_count(&a) == 2u) );
    const bool narrowed  = ( (d_parsegen_termset_intersect(&a,
                                                           &b) == 0)  &&
                             (d_parsegen_termset_intersect(&b,
                                                           &a) == 1)  &&
                             (d_parsegen_termset_equal(&a,
                                                       &b))           &&
                             (d_parsegen_termset_intersect(&a,
                                                           &c) == 0)  &&
                             (d_parsegen_termset_count(&a) == 2u) );
    const bool hashed    = ( (d_parsegen_termset_hash(&a) ==
                              d_parsegen_termset_hash(&b))  &&
                             (d_parsegen_termset_hash(&a) !=
                              d_parsegen_termset_hash(&c))  &&
                             (d_parsegen_termset_hash(NULL) ==
                              D_HASH_FNV1A64_BASIS) );
    const size_t named   = d_parsegen_termset_render(&a,
                                                     d_internal_c_termset_name,
                                                     NULL,
                                                     text,
                                                     sizeof(text));
    const bool   by_name = ( (named == 11u)  &&
                             (strcmp(text,
                                     "{ five 65 }") == 0) );
    const size_t whole   = d_parsegen_termset_render(&a,
                                                     NULL,
                                                     NULL,
                                                     small,
                                                     sizeof(small));
    const bool   cut     = ( (whole == 8u)  &&
                             (strcmp(small,
                                     "{ 5 6") == 0) );
    const size_t none    = d_parsegen_termset_render(&c,
                                                     NULL,
                                                     NULL,
                                                     text,
                                                     sizeof(text));

    return ( (removed)     &&
             (narrowed)    &&
             (hashed)      &&
             (by_name)     &&
             (cut)         &&
             (none == 3u)  &&
             (strcmp(text,
                     "{ }") == 0) );
}

/*
d_internal_c_lr_next
  The next of a fixed run of numbers, below a bound: xorshift's, so that every
compiler's run is the same.
*/
static
uint32_t d_internal_c_lr_next(
    uint32_t* _seed,
    uint32_t  _bound
)
{
    *_seed ^= *_seed << 13;
    *_seed ^= *_seed >> 17;
    *_seed ^= *_seed << 5;

    return *_seed % _bound;
}

/*
d_internal_c_lr_compare_pairs
  Orders (from, to) pairs packed into 64 bits, for qsort.
*/
static
int d_internal_c_lr_compare_pairs(
    const void* _left,
    const void* _right
)
{
    const uint64_t a = *(const uint64_t*)_left;
    const uint64_t b = *(const uint64_t*)_right;

    return (a < b) ? -1 : ((a > b) ? 1 : 0);
}

/*
d_internal_c_lr_compare_lookback
  Orders lookback entries by state, item, then goto, for qsort.
*/
static
int d_internal_c_lr_compare_lookback(
    const void* _left,
    const void* _right
)
{
    const struct dj_parsegen_lr_lookback* const a =
        (const struct dj_parsegen_lr_lookback*)_left;
    const struct dj_parsegen_lr_lookback* const b =
        (const struct dj_parsegen_lr_lookback*)_right;

    // by state, then by item
    if (a->state != b->state)
    {
        return (a->state < b->state) ? -1 : 1;
    }

    if (a->item != b->item)
    {
        return (a->item < b->item) ? -1 : 1;
    }

    return (a->goto_index < b->goto_index)
           ? -1
           : ((a->goto_index > b->goto_index) ? 1 : 0);
}

/*
d_internal_c_lr_csr
  A relation's pairs, made target by target as the generator makes them, come
out of the CSR form in the order qsort gives them, each node's run where the
index says; with no pair, every run is empty.
*/
static
bool d_internal_c_lr_csr(void)
{
    static uint64_t              pairs[D_INTERNAL_TESTS_C_LR_ROWS];
    const struct dj_arena_config config = d_arena_config_default();
    struct dj_arena              arena;
    struct dj_parsegen_lr_build  build;
    struct dj_parsegen_lr_vec    vec    = {0};
    uint32_t*                    index  = NULL;
    uint32_t*                    edges  = NULL;
    uint32_t                     seed   = 2463534242u;
    uint32_t                     at     = 0u;
    bool                         same   = true;

    memset(&build,
           0,
           sizeof(build));

    if (d_arena_init(&arena,
                     &config) != D_MEM_OK)
    {
        return false;
    }

    build.scratch = &arena;
    vec.data      = pairs;
    vec.count     = D_INTERNAL_TESTS_C_LR_ROWS;

    // a pair from any node, its target the greater the later it is made
    for (at = 0u; at < vec.count; at++)
    {
        pairs[at] = ((uint64_t)d_internal_c_lr_next(
                         &seed,
                         D_INTERNAL_TESTS_C_LR_VALUES) << 32) |
                    (uint64_t)(at / 3u);
    }

    same = (d_parsegen_lr_internal_csr(&build,
                                       &vec,
                                       D_INTERNAL_TESTS_C_LR_VALUES,
                                       &index,
                                       &edges) == 0);

    qsort(pairs,
          vec.count,
          sizeof(uint64_t),
          d_internal_c_lr_compare_pairs);

    // each pair where qsort has it, in its own node's run
    for (at = 0u;
         ( (same) &&
           (at < vec.count) );
         at++)
    {
        const uint32_t from = (uint32_t)(pairs[at] >> 32);

        same = ( (edges[at] == (uint32_t)pairs[at])  &&
                 (index[from] <= at)                 &&
                 (at < index[from + 1u]) );
    }

    same      = ( (same)            &&
                  (index[0] == 0u)  &&
                  (index[D_INTERNAL_TESTS_C_LR_VALUES] == vec.count) );
    vec.count = 0u;
    same      = ( (same)                                     &&
                  (d_parsegen_lr_internal_csr(&build,
                                              &vec,
                                              2u,
                                              &index,
                                              &edges) == 0)  &&
                  (index[0] == 0u)                           &&
                  (index[1] == 0u)                           &&
                  (index[2] == 0u) );

    d_arena_release(&arena);

    return same;
}

/*
d_internal_c_lr_lookback
  The lookback entries, made goto by goto as the generator makes them, are put
in the order qsort gives them, whether the states or the items are the more;
with no entry, nothing is done.
*/
static
bool d_internal_c_lr_lookback(void)
{
    static struct dj_parsegen_lr_lookback own[D_INTERNAL_TESTS_C_LR_ROWS];
    static struct dj_parsegen_lr_lookback meant[D_INTERNAL_TESTS_C_LR_ROWS];
    const struct dj_arena_config          config = d_arena_config_default();
    struct dj_arena                       arena;
    struct dj_parsegen_lr_build           build;
    struct dj_parsegen_lr_vec             vec    = {0};
    uint32_t                              seed   = 88675123u;
    uint32_t                              turn   = 0u;
    bool                                  same   = true;

    memset(&build,
           0,
           sizeof(build));

    if (d_arena_init(&arena,
                     &config) != D_MEM_OK)
    {
        return false;
    }

    build.scratch = &arena;
    vec.data      = own;
    vec.count     = D_INTERNAL_TESTS_C_LR_ROWS;

    // more items than states, then more states than items
    for (turn = 0u; turn < 2u; turn++)
    {
        const uint32_t states = (turn == 0u) ? 11u
                                             : D_INTERNAL_TESTS_C_LR_VALUES;
        const uint32_t items  = (turn == 0u) ? D_INTERNAL_TESTS_C_LR_VALUES
                                             : 11u;
        uint32_t       at     = 0u;

        build.g.items = items;

        // an entry of any state and item, its goto the greater the later
        for (at = 0u; at < vec.count; at++)
        {
            own[at].state      = d_internal_c_lr_next(&seed,
                                                      states);
            own[at].item       = d_internal_c_lr_next(&seed,
                                                      items);
            own[at].goto_index = at / 4u;
        }

        memcpy(meant,
               own,
               sizeof(own));
        qsort(meant,
              vec.count,
              sizeof(meant[0]),
              d_internal_c_lr_compare_lookback);

        same = ( (same)                                               &&
                 (d_parsegen_lr_internal_lookback_sort(&build,
                                                       &vec,
                                                       states) == 0)  &&
                 (memcmp(own,
                         meant,
                         sizeof(own)) == 0) );
    }

    vec.count = 0u;
    same      = ( (same)                                           &&
                  (d_parsegen_lr_internal_lookback_sort(&build,
                                                        &vec,
                                                        1u) == 0)  &&
                  (memcmp(own,
                          meant,
                          sizeof(own)) == 0) );

    d_arena_release(&arena);

    return same;
}

// d_tests_parsegen_c
//   constant: the suite - every section this build has, the grammar before
// the analysis of it, and the analysis before what is routed on it.
const struct dj_tests_section d_tests_parsegen_c[] =
{
    { "parsegen_c_grammar_build",      d_internal_c_grammar_build      },
    { "parsegen_c_grammar_render",     d_internal_c_grammar_render     },
    { "parsegen_c_grammar_unresolved", d_internal_c_grammar_unresolved },
    { "parsegen_c_analysis",           d_internal_c_analysis           },
    { "parsegen_c_head_set",           d_internal_c_head_set           },
    { "parsegen_c_bound_tables",       d_internal_c_bound_tables       },
    { "parsegen_c_routing",            d_internal_c_routing            },
    { "parsegen_c_termset_sets",       d_internal_c_termset_sets       },
    { "parsegen_c_lr_csr",             d_internal_c_lr_csr             },
    { "parsegen_c_lr_lookback",        d_internal_c_lr_lookback        }
};

// d_tests_parsegen_c_count
//   constant: how many sections the table above holds in this build.
const size_t d_tests_parsegen_c_count =
    sizeof(d_tests_parsegen_c) / sizeof(d_tests_parsegen_c[0]);
