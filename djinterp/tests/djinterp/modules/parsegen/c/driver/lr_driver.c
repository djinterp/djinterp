/*******************************************************************************
* djinterp [parsegen]                                                lr_driver.c
*
*   A grammar in, each kind of LR table out, as text: a program for checking
* parsegen's tables from outside it, by comparing the kinds with each other
* or with a reference. It reads an ABNF spec as parsegen reads one (RFC 5234,
* with RFC 7405's %s and %i), lowers it, builds the tables of each kind asked
* for, and writes each kind's count of states and its conflicts. Nothing in
* it is a check: it reports, and whatever reads its output decides.
*
* USAGE
* -----
*   lr_driver [option]... < SPEC
*     the spec, or specs, come on standard input
*     --kind K        lr0, slr, lalr, ielr or all; more than once for several,
*                     written in the order given (default: all, that is lr0,
*                     slr, lalr, ielr)
*     --start NAME    a start rule; more than once for several (default: the
*                     spec's first rule)
*     --bytes         the spec's values are octets, not code points
*     --grammar       also write the grammar the tables are built from
*     --tables        also write each kind's states: kernels, actions, gotos
*     --report        also write each conflict as parsegen reports it: the
*                     sentence, and a counterexample for the grammar's own
*     --budget N      the pairs each counterexample's unifying search may
*                     try (default: parsegen's)
*     --diagnostics   also write the spec's warnings and notes
*     --batch         read specs each ended by a NUL byte, and write each
*                     one's output ended by a NUL byte
*     --help          this, and nothing else
*   Exit status: 0 when every kind was built; 1 when the spec was refused or
* a kind was not built; 2 for a usage error, or when the output could not be
* made or written. With --batch, 0 unless 2: each output says how its spec
* went. Built without parsegen's grammar heap, which it needs, it says so
* and exits with 3.
*
* OUTPUT
* ------
*   Lines of words separated by single spaces, in an order that depends only
* on the spec and the options; the same bytes on every platform. A name is
* written as the tables hold it, each byte below 0x21 or above 0x7E as \xHH,
* so a name is always one word (the class of a space is [\x20]). States and
* productions are numbered as the tables number them: canonically, so the
* numbers are the same for every kind, IELR(1)'s split states apart.
*     spec ok                   or: spec refused, then its errors
*     error|warning|note D:C L:C MESSAGE
*                               a diagnostic: its domain and code, its line
*                               and column (or -), its text on one line
*   With --grammar, from the first tables built:
*     terminal T NAME           0 is $end
*     nonterminal N NAME [nullable] [generated] [capture]
*     production P LHS -> SYMBOL...
*                               0 to (starts - 1) are $accept -> START
*     start I NAME
*   Then, for each kind asked for:
*     kind K states N conflicts C own O tables T
*                               or: kind K refused, then its errors
*     conflict S core R TERMINAL reduce:P OTHER own|tables [declared:D]
*                               OTHER is reduce:Q, shift or accept. R is the
*                               state of the LR(0) automaton S was made from:
*                               S itself for lr0, slr and lalr; for ielr, the
*                               state it was split from. own: canonical LR(1)
*                               has the conflict; tables: only this kind's
*                               lookaheads make it
*   With --tables, after the kind's line:
*     entry I S                 start I begins in state S
*     state S core R kernel P.D...
*                               each kernel item: production P, dot at D
*     action S TERMINAL shift:T | reduce:P:L | accept:I
*                               L symbols are on the stack; L less than the
*                               production's length is a right-nulled
*                               reduction, which never takes part in a
*                               conflict
*     goto S NONTERMINAL T
*   With --report, after each conflict line, its sentence and its example,
* each line indented by two spaces.
*
* BUILD
* -----
*   From the repository's root, with an archive as the foundation's script
* builds one (glr_bench.c's banner shows the loop):
*     export CPATH="$(python3 scripts/ci/re_std_root.py --include)"
*     cc -std=c99 -O2 -Iinc tests/djinterp/modules/parsegen/c/driver/lr_driver.c
*        parsegen.a -o lr_driver
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parsegen/c/driver/lr_driver.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.24
*******************************************************************************/
// std
#include <stdarg.h>  // va_list, va_start, va_end
#include <stdio.h>   // FILE, fgetc, fwrite, fprintf, vsnprintf
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memset, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/c/memory/arena.h"  // dj_arena
#include "../../../../../../inc/djinterp/modules/parsegen/c/abnf.h"   // specs
#include "../../../../../../inc/djinterp/modules/parsegen/c/lower.h"  // lower
#include "../../../../../../inc/djinterp/modules/parsegen/c/lr.h"     // tables
// re_std
#include <re_std/c/cstdint/dstdint.h>  // uint32_t

// the program, which needs parsegen's grammar heap
#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)


// LR_DRIVER_KINDS
//   constant: the most kinds one run may ask for.
#define LR_DRIVER_KINDS         16

// LR_DRIVER_STARTS
//   constant: the most start rules one run may name.
#define LR_DRIVER_STARTS        64

// LR_DRIVER_DIAG_ITEMS, LR_DRIVER_DIAG_TEXT
//   constant: the diagnostics a stage's sink holds, and their text's bytes.
#define LR_DRIVER_DIAG_ITEMS    1024u
#define LR_DRIVER_DIAG_TEXT     262144u

// LR_DRIVER_NO_CORE
//   constant: a state no state of the LR(0) automaton matches.
#define LR_DRIVER_NO_CORE       0xFFFFFFFFu

// lr_driver_options
//   struct: what the command line asked for.
struct lr_driver_options
{
    uint32_t    kinds[LR_DRIVER_KINDS];
    uint32_t    kind_count;
    const char* starts[LR_DRIVER_STARTS];
    uint32_t    start_count;
    uint32_t    abnf_flags;
    uint32_t    budget;
    int         grammar;
    int         tables;
    int         report;
    int         diagnostics;
    int         batch;
};

// lr_driver_out
//   struct: text written as it is made, and written out whole once a spec is
// done.
struct lr_driver_out
{
    char*  data;
    size_t length;
    size_t capacity;
    int    failed;
};

// lr_driver_kind
//   struct: one kind's tables, or why there are none, and its text.
struct lr_driver_kind
{
    uint32_t                         kind;
    const struct dj_parsegen_tables* tables;
    uint32_t*                        core;
    struct lr_driver_out             text;
};

// lr_driver_spec_run
//   struct: everything one spec's run holds.
struct lr_driver_spec_run
{
    struct dj_parsegen_grammar spec;
    struct dj_parsegen_grammar lowered;
    struct dj_arena            arena;
    struct dj_arena            scratch;
    struct dj_parse_diag_sink  sink;
};

// dj_internal_kind_names
//   constant: each kind's name, by its constant.
static const char* const dj_internal_kind_names[4] =
    { "ielr", "lalr", "slr", "lr0" };

// dj_internal_severity_names
//   constant: each severity's name, by its value.
static const char* const dj_internal_severity_names[4] =
{
    "note", "warning", "error", "fatal"
};

// dj_internal_sink_items, dj_internal_sink_text
//   variable: the sink's storage; one spec is run at a time.
static struct dj_parse_diagnostic dj_internal_sink_items[LR_DRIVER_DIAG_ITEMS];
static char                       dj_internal_sink_text[LR_DRIVER_DIAG_TEXT];

/**
 * @brief Appends formatted text to an output; on running out of memory, marks
 *        it failed and leaves it as it was.
 *
 * @param[in,out] _out     the output.
 * @param[in]     _format  a printf format, and its arguments after it.
 */
static
void lr_driver_put(
    struct lr_driver_out* _out,
    const char*           _format,
    ...
)
{
    va_list arguments;
    int     needed = 0;

    va_start(arguments, _format);
    needed = vsnprintf(NULL, 0u, _format, arguments);
    va_end(arguments);

    if ( (needed < 0) || (_out->failed) )
    {
        _out->failed = 1;

        return;
    }

    if (_out->length + (size_t)needed + 1u > _out->capacity)
    {
        size_t capacity = (_out->capacity > 0u) ? _out->capacity : 4096u;
        char*  grown    = NULL;

        while (_out->length + (size_t)needed + 1u > capacity)
        {
            capacity *= 2u;
        }

        grown = (char*)realloc(_out->data, capacity);

        if (!grown)
        {
            _out->failed = 1;

            return;
        }

        _out->data     = grown;
        _out->capacity = capacity;
    }

    va_start(arguments, _format);
    (void)vsnprintf(_out->data + _out->length, (size_t)needed + 1u, _format,
                    arguments);
    va_end(arguments);
    _out->length += (size_t)needed;

    return;
}

/**
 * @brief Appends one output to another, and empties the first.
 *
 * @param[in,out] _out   the output appended to.
 * @param[in,out] _from  the output appended; freed.
 */
static
void lr_driver_take(
    struct lr_driver_out* _out,
    struct lr_driver_out* _from
)
{
    if ( (_from->data != NULL) && (_from->length > 0u) )
    {
        lr_driver_put(_out, "%s", _from->data);
    }

    _out->failed |= _from->failed;
    free(_from->data);
    memset(_from, 0, sizeof(*_from));

    return;
}

/**
 * @brief Appends a name as one word: each byte below 0x21 or above 0x7E as
 *        \xHH, every other byte as it is.
 *
 * @param[in,out] _out   the output.
 * @param[in]     _name  the name.
 */
static
void lr_driver_name(
    struct lr_driver_out* _out,
    const char*           _name
)
{
    const unsigned char* plain = (const unsigned char*)_name;

    while ( (*plain >= 0x21u) && (*plain <= 0x7Eu) )
    {
        plain++;
    }

    if (*plain == 0u)
    {
        lr_driver_put(_out, "%s", _name);

        return;
    }

    for (const unsigned char* at = (const unsigned char*)_name; *at != 0u;
         at++)
    {
        if ( (*at < 0x21u) || (*at > 0x7Eu) )
        {
            lr_driver_put(_out, "\\x%02X", (unsigned)*at);
        }
        else
        {
            lr_driver_put(_out, "%c", (char)*at);
        }
    }

    return;
}

/**
 * @brief Appends a space and a symbol's name.
 *
 * @param[in,out] _out     the output.
 * @param[in]     _tables  the tables.
 * @param[in]     _symbol  the symbol.
 */
static
void lr_driver_symbol(
    struct lr_driver_out*            _out,
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _symbol
)
{
    lr_driver_put(_out, " ");
    lr_driver_name(_out, d_parsegen_tables_symbol_name(_tables, _symbol));

    return;
}

/**
 * @brief Appends text on one line: each byte below 0x20 as a space.
 *
 * @param[in,out] _out   the output.
 * @param[in]     _text  the text.
 */
static
void lr_driver_line(
    struct lr_driver_out* _out,
    const char*           _text
)
{
    const unsigned char* plain = (const unsigned char*)_text;

    while (*plain >= 0x20u)
    {
        plain++;
    }

    if (*plain == 0u)
    {
        lr_driver_put(_out, "%s", _text);

        return;
    }

    for (const unsigned char* at = (const unsigned char*)_text; *at != 0u;
         at++)
    {
        lr_driver_put(_out, "%c", (*at < 0x20u) ? ' ' : (char)*at);
    }

    return;
}

/**
 * @brief Whether a diagnostic is one a build reports for each conflict, which
 *        the conflict lines already say.
 *
 * @param[in] _diag  the diagnostic.
 * @return 1 if it is; 0 otherwise.
 */
static
int lr_driver_is_conflict(
    const struct dj_parse_diagnostic* _diag
)
{
    if (_diag->domain != (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY)
    {
        return 0;
    }

    return ( (_diag->code == (uint16_t)D_PARSEGEN_DIAG_FAMILY_CONFLICT)       ||
             (_diag->code == (uint16_t)D_PARSEGEN_DIAG_FAMILY_TABLE_CONFLICT) ||
             (_diag->code == (uint16_t)D_PARSEGEN_DIAG_FAMILY_DECLARED)       ||
             (_diag->code == (uint16_t)D_PARSEGEN_DIAG_FAMILY_EXAMPLE) )
           ? 1
           : 0;
}

/**
 * @brief Appends a sink's diagnostics of a severity or above, a line each;
 *        each conflict's own report is left out.
 *
 * @param[in,out] _out      the output.
 * @param[in]     _sink     the sink.
 * @param[in]     _minimum  the least severity written.
 */
static
void lr_driver_diagnostics(
    struct lr_driver_out*            _out,
    const struct dj_parse_diag_sink* _sink,
    int                              _minimum
)
{
    for (uint32_t at = 0u; at < _sink->count; at++)
    {
        const struct dj_parse_diagnostic* const diag =
            d_parse_diag_at(_sink, at);

        if ( (!diag)                                          ||
             ((int)diag->severity < _minimum)                 ||
             ((int)diag->severity >= D_PARSE_SEVERITY_COUNT)  ||
             (lr_driver_is_conflict(diag))                    )
        {
            continue;
        }

        lr_driver_put(_out,
                      "%s %u:%u ",
                      dj_internal_severity_names[diag->severity],
                      (unsigned)diag->domain,
                      (unsigned)diag->code);

        if (diag->span.line > 0u)
        {
            lr_driver_put(_out, "%u:%u ", (unsigned)diag->span.line,
                          (unsigned)diag->span.column);
        }
        else
        {
            lr_driver_put(_out, "- ");
        }

        lr_driver_line(_out, d_parse_diag_message(_sink, diag));
        lr_driver_put(_out, "\n");
    }

    return;
}

/**
 * @brief Appends the grammar the tables were built from: its terminals,
 *        nonterminals, productions and starts.
 *
 * @param[in,out] _out     the output.
 * @param[in]     _tables  the tables.
 */
static
void lr_driver_grammar(
    struct lr_driver_out*            _out,
    const struct dj_parsegen_tables* _tables
)
{
    for (uint32_t s = 0u; s < _tables->symbol_count; s++)
    {
        const uint8_t flags = _tables->symbol_flags[s];

        lr_driver_put(_out, "%s %u", (s < _tables->terminal_count)
                                     ? "terminal" : "nonterminal",
                      (unsigned)s);
        lr_driver_symbol(_out, _tables, s);
        lr_driver_put(_out, "%s%s%s\n",
                      ((flags & D_PARSEGEN_SYMBOL_NULLABLE) != 0u)
                      ? " nullable" : "",
                      ((flags & D_PARSEGEN_SYMBOL_GENERATED) != 0u)
                      ? " generated" : "",
                      ((flags & D_PARSEGEN_SYMBOL_CAPTURE) != 0u)
                      ? " capture" : "");
    }

    for (uint32_t p = 0u; p < _tables->production_count; p++)
    {
        const uint32_t first  = _tables->production_rhs[p];
        const uint32_t length = d_parsegen_tables_rhs_length(_tables, p);

        lr_driver_put(_out, "production %u", (unsigned)p);
        lr_driver_symbol(_out, _tables, _tables->production_lhs[p]);
        lr_driver_put(_out, " ->");

        for (uint32_t at = 0u; at < length; at++)
        {
            lr_driver_symbol(_out, _tables, _tables->rhs[first + at]);
        }

        lr_driver_put(_out, "\n");
    }

    for (uint32_t i = 0u; i < _tables->start_count; i++)
    {
        lr_driver_put(_out, "start %u", (unsigned)i);
        lr_driver_symbol(_out, _tables, _tables->start_symbol[i]);
        lr_driver_put(_out, "\n");
    }

    return;
}

/**
 * @brief A kernel's hash, the same whatever the order of its items.
 *
 * @param[in] _tables  the tables.
 * @param[in] _state   the state.
 * @return The hash.
 */
static
uint32_t lr_driver_kernel_hash(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _state
)
{
    uint32_t hash = 0u;

    for (uint32_t k = _tables->kernel_index[_state];
         k < _tables->kernel_index[_state + 1u]; k++)
    {
        uint32_t item = (_tables->kernels[k].production * 0x9E3779B1u) ^
                        (_tables->kernels[k].dot + 0x7F4A7C15u);

        item ^= item >> 15;
        item *= 0x2C1B3C6Du;
        item ^= item >> 12;
        hash += item;
    }

    return hash;
}

/**
 * @brief Whether one kernel item is among a state's.
 *
 * @param[in] _tables  the tables.
 * @param[in] _state   the state.
 * @param[in] _item    the item.
 * @return 1 if it is; 0 otherwise.
 */
static
int lr_driver_kernel_has(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _state,
    const struct dj_parsegen_item*   _item
)
{
    for (uint32_t k = _tables->kernel_index[_state];
         k < _tables->kernel_index[_state + 1u]; k++)
    {
        if ( (_tables->kernels[k].production == _item->production) &&
             (_tables->kernels[k].dot == _item->dot)               )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether two states, of two sets of tables, have the same kernel.
 *
 * Kernel items are distinct within a state, so the same count and each item
 * of one among the other's is the same set.
 *
 * @param[in] _a        the first tables.
 * @param[in] _state_a  a state of them.
 * @param[in] _b        the second tables.
 * @param[in] _state_b  a state of them.
 * @return 1 if they have; 0 otherwise.
 */
static
int lr_driver_same_kernel(
    const struct dj_parsegen_tables* _a,
    uint32_t                         _state_a,
    const struct dj_parsegen_tables* _b,
    uint32_t                         _state_b
)
{
    const uint32_t from = _a->kernel_index[_state_a];
    const uint32_t to   = _a->kernel_index[_state_a + 1u];

    if ( (to - from) != (_b->kernel_index[_state_b + 1u] -
                         _b->kernel_index[_state_b])        )
    {
        return 0;
    }

    for (uint32_t k = from; k < to; k++)
    {
        if (!lr_driver_kernel_has(_b, _state_b, &_a->kernels[k]))
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Maps each state of some tables to the state of the LR(0) automaton
 *        with its kernel, through an open-addressed table of the automaton's
 *        states by kernel.
 *
 * @param[in] _base    tables built on the LR(0) automaton: lr0, slr or lalr;
 *                     NULL when none could be, and no state has a core.
 * @param[in] _tables  the tables mapped.
 * @return Each state's core, LR_DRIVER_NO_CORE where none matches, freed by
 *         the caller; NULL when out of memory.
 */
static
uint32_t* lr_driver_cores(
    const struct dj_parsegen_tables* _base,
    const struct dj_parsegen_tables* _tables
)
{
    const uint32_t base_states = (_base != NULL) ? _base->state_count : 0u;
    uint32_t       size        = 16u;
    uint32_t*      slots       = NULL;
    uint32_t*      core        = (uint32_t*)malloc(
                                     ((size_t)_tables->state_count + 1u) *
                                     sizeof(uint32_t));

    while (size < (base_states * 2u) + 1u)
    {
        size *= 2u;
    }

    slots = (uint32_t*)malloc((size_t)size * sizeof(uint32_t));

    if ( (!core) || (!slots) )
    {
        free(core);
        free(slots);

        return NULL;
    }

    memset(slots, 0xFF, (size_t)size * sizeof(uint32_t));

    for (uint32_t s = 0u; s < base_states; s++)
    {
        uint32_t at = lr_driver_kernel_hash(_base, s) & (size - 1u);

        while (slots[at] != LR_DRIVER_NO_CORE)
        {
            at = (at + 1u) & (size - 1u);
        }

        slots[at] = s;
    }

    for (uint32_t s = 0u; s < _tables->state_count; s++)
    {
        uint32_t at = lr_driver_kernel_hash(_tables, s) & (size - 1u);

        core[s] = LR_DRIVER_NO_CORE;

        while ( (slots[at] != LR_DRIVER_NO_CORE) &&
                (core[s] == LR_DRIVER_NO_CORE)   )
        {
            if (lr_driver_same_kernel(_tables, s, _base, slots[at]))
            {
                core[s] = slots[at];
            }

            at = (at + 1u) & (size - 1u);
        }
    }

    free(slots);

    return core;
}

/**
 * @brief Appends a state's core, or "-" when it has none.
 *
 * @param[in,out] _out   the output.
 * @param[in]     _core  the core.
 */
static
void lr_driver_core(
    struct lr_driver_out* _out,
    uint32_t              _core
)
{
    if (_core == LR_DRIVER_NO_CORE)
    {
        lr_driver_put(_out, " core -");
    }
    else
    {
        lr_driver_put(_out, " core %u", (unsigned)_core);
    }

    return;
}

/**
 * @brief Appends one state of a kind's tables: its kernel, its actions and its
 *        gotos.
 *
 * @param[in,out] _out    the output.
 * @param[in]     _kind   the kind.
 * @param[in]     _state  the state.
 */
static
void lr_driver_state(
    struct lr_driver_out*        _out,
    const struct lr_driver_kind* _kind,
    uint32_t                     _state
)
{
    const struct dj_parsegen_tables* const t = _kind->tables;

    lr_driver_put(_out, "state %u", (unsigned)_state);
    lr_driver_core(_out, _kind->core[_state]);
    lr_driver_put(_out, " kernel");

    for (uint32_t k = t->kernel_index[_state];
         k < t->kernel_index[_state + 1u]; k++)
    {
        lr_driver_put(_out, " %u.%u", (unsigned)t->kernels[k].production,
                      (unsigned)t->kernels[k].dot);
    }

    lr_driver_put(_out, "\n");

    for (uint32_t a = t->action_index[_state];
         a < t->action_index[_state + 1u]; a++)
    {
        const struct dj_parsegen_action* const action = &t->actions[a];

        lr_driver_put(_out, "action %u", (unsigned)_state);
        lr_driver_symbol(_out, t, action->terminal);

        if (action->kind == (uint16_t)D_PARSEGEN_ACTION_SHIFT)
        {
            lr_driver_put(_out, " shift:%u\n", (unsigned)action->value);
        }
        else if (action->kind == (uint16_t)D_PARSEGEN_ACTION_REDUCE)
        {
            lr_driver_put(_out, " reduce:%u:%u\n", (unsigned)action->value,
                          (unsigned)action->length);
        }
        else
        {
            lr_driver_put(_out, " accept:%u\n", (unsigned)action->value);
        }
    }

    for (uint32_t g = t->goto_index[_state]; g < t->goto_index[_state + 1u];
         g++)
    {
        lr_driver_put(_out, "goto %u", (unsigned)_state);
        lr_driver_symbol(_out, t, t->gotos[g].symbol);
        lr_driver_put(_out, " %u\n", (unsigned)t->gotos[g].state);
    }

    return;
}

/**
 * @brief Names the action a conflict's reduction meets when it meets no other
 *        reduction: the state's shift or accept on the terminal.
 *
 * @param[in] _tables    the tables.
 * @param[in] _conflict  the conflict.
 * @return "shift" or "accept".
 */
static
const char* lr_driver_other(
    const struct dj_parsegen_tables*   _tables,
    const struct dj_parsegen_conflict* _conflict
)
{
    for (uint32_t a = _tables->action_index[_conflict->state];
         a < _tables->action_index[_conflict->state + 1u]; a++)
    {
        const struct dj_parsegen_action* const action = &_tables->actions[a];

        if ( (action->terminal == _conflict->terminal) &&
             (action->kind == (uint16_t)D_PARSEGEN_ACTION_ACCEPT) )
        {
            return "accept";
        }
    }

    return "shift";
}

/**
 * @brief Ends a line: drops the spaces it ends with, and writes a newline.
 *
 * @param[in,out] _out  the output.
 */
static
void lr_driver_end_line(
    struct lr_driver_out* _out
)
{
    while ( (_out->length > 0u) && (_out->data[_out->length - 1u] == ' ') )
    {
        _out->length--;
    }

    lr_driver_put(_out, "\n");

    return;
}

/**
 * @brief Appends text a line at a time, each line indented by two spaces and
 *        without the spaces it ends with.
 *
 * @param[in,out] _out   the output.
 * @param[in]     _text  the text.
 */
static
void lr_driver_indented(
    struct lr_driver_out* _out,
    const char*           _text
)
{
    int start = 1;

    for (const unsigned char* at = (const unsigned char*)_text; *at != 0u;
         at++)
    {
        if (start)
        {
            lr_driver_put(_out, "  ");
            start = 0;
        }

        if (*at == '\n')
        {
            lr_driver_end_line(_out);
            start = 1;
        }
        else
        {
            lr_driver_put(_out, "%c", (*at < 0x20u) ? ' ' : (char)*at);
        }
    }

    if (!start)
    {
        lr_driver_end_line(_out);
    }

    return;
}

/**
 * @brief Gives an arena's storage back to the heap and makes it again, empty:
 *        each build and each example starts from nothing, and what one took
 *        is never held through the next.
 *
 * @param[in,out] _arena  the arena; zeroed if it cannot be made again.
 * @return 0 on success; -1 when the arena could not be made again.
 */
static
int lr_driver_renew(
    struct dj_arena* _arena
)
{
    const struct dj_arena_config config = d_arena_config_default();

    d_arena_release(_arena);

    if (d_arena_init(_arena, &config) != D_MEM_OK)
    {
        memset(_arena, 0, sizeof(*_arena));

        return -1;
    }

    return 0;
}

/**
 * @brief Appends a conflict as parsegen reports it: its sentence, and, when
 *        the grammar has it, a counterexample, drawn from scratch that is
 *        made again after.
 *
 * @param[in,out] _out       the output.
 * @param[in]     _tables    the tables.
 * @param[in]     _conflict  the conflict's index.
 * @param[in]     _budget    the search's budget; 0 for the default.
 * @param[in,out] _scratch   where the example is drawn from.
 */
static
void lr_driver_report(
    struct lr_driver_out*            _out,
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _conflict,
    uint32_t                         _budget,
    struct dj_arena*                 _scratch
)
{
    struct dj_parsegen_counterexample example;
    size_t needed = d_parsegen_conflict_render(_tables, _conflict, NULL, 0u);
    char*  text   = (char*)malloc(needed + 1u);

    if (!text)
    {
        _out->failed = 1;

        return;
    }

    (void)d_parsegen_conflict_render(_tables, _conflict, text, needed + 1u);
    lr_driver_indented(_out, text);
    free(text);

    if ( (_tables->conflicts[_conflict].own == 0u)                ||
         (d_parsegen_lr_counterexample(_tables, _conflict, _budget,
                                       _scratch, &example) != 0)  ||
         (!example.found)                                         )
    {
        _out->failed |= (lr_driver_renew(_scratch) != 0);

        return;
    }

    needed = d_parsegen_counterexample_render(_tables, &example, NULL, NULL,
                                              NULL, 0u);
    text   = (char*)malloc(needed + 1u);

    if (text != NULL)
    {
        (void)d_parsegen_counterexample_render(_tables, &example, NULL, NULL,
                                               text, needed + 1u);
        lr_driver_indented(_out, text);
        free(text);
    }
    else
    {
        _out->failed = 1;
    }

    _out->failed |= (lr_driver_renew(_scratch) != 0);

    return;
}

/**
 * @brief Appends a kind's conflicts, a line each, and each one's report when
 *        asked for.
 *
 * @param[in,out] _out      the output.
 * @param[in]     _kind     the kind, built.
 * @param[in]     _options  the options.
 * @param[in,out] _scratch  where examples are drawn from.
 */
static
void lr_driver_conflicts(
    struct lr_driver_out*           _out,
    const struct lr_driver_kind*    _kind,
    const struct lr_driver_options* _options,
    struct dj_arena*                _scratch
)
{
    const struct dj_parsegen_tables* const t = _kind->tables;

    for (uint32_t c = 0u; c < t->conflict_count; c++)
    {
        const struct dj_parsegen_conflict* const conflict = &t->conflicts[c];

        lr_driver_put(_out, "conflict %u", (unsigned)conflict->state);
        lr_driver_core(_out, _kind->core[conflict->state]);
        lr_driver_symbol(_out, t, conflict->terminal);
        lr_driver_put(_out, " reduce:%u", (unsigned)conflict->first);

        if (conflict->second != D_PARSEGEN_LR_NONE)
        {
            lr_driver_put(_out, " reduce:%u", (unsigned)conflict->second);
        }
        else
        {
            lr_driver_put(_out, " %s", lr_driver_other(t, conflict));
        }

        lr_driver_put(_out, " %s", (conflict->own != 0u) ? "own" : "tables");

        if (conflict->declared != D_PARSEGEN_LR_NONE)
        {
            lr_driver_put(_out, " declared:%u", (unsigned)conflict->declared);
        }

        lr_driver_put(_out, "\n");

        if (_options->report)
        {
            lr_driver_report(_out, t, c, _options->budget, _scratch);
        }
    }

    return;
}

/**
 * @brief Appends a kind built: its line, its states when asked for, and its
 *        conflicts.
 *
 * @param[in,out] _out      the output.
 * @param[in]     _kind     the kind, built.
 * @param[in]     _options  the options.
 * @param[in,out] _scratch  where examples are drawn from.
 */
static
void lr_driver_kind_text(
    struct lr_driver_out*           _out,
    const struct lr_driver_kind*    _kind,
    const struct lr_driver_options* _options,
    struct dj_arena*                _scratch
)
{
    const struct dj_parsegen_tables* const t = _kind->tables;
    uint32_t                               own = 0u;

    for (uint32_t c = 0u; c < t->conflict_count; c++)
    {
        own += (t->conflicts[c].own != 0u) ? 1u : 0u;
    }

    lr_driver_put(_out, "kind %s states %u conflicts %u own %u tables %u\n",
                  dj_internal_kind_names[_kind->kind], (unsigned)t->state_count,
                  (unsigned)t->conflict_count, (unsigned)own,
                  (unsigned)(t->conflict_count - own));

    if (_options->tables)
    {
        for (uint32_t i = 0u; i < t->start_count; i++)
        {
            lr_driver_put(_out, "entry %u %u\n", (unsigned)i,
                          (unsigned)t->start_state[i]);
        }

        for (uint32_t s = 0u; s < t->state_count; s++)
        {
            lr_driver_state(_out, _kind, s);
        }
    }

    lr_driver_conflicts(_out, _kind, _options, _scratch);

    return;
}

/**
 * @brief Builds one kind's tables, without counterexamples; on failure, its
 *        text says why.
 *
 * @param[in,out] _run      the spec's run, its grammar lowered.
 * @param[in]     _options  the options.
 * @param[in,out] _kind     the kind; its tables, or its text.
 */
static
void lr_driver_build(
    struct lr_driver_spec_run*      _run,
    const struct lr_driver_options* _options,
    struct lr_driver_kind*          _kind
)
{
    struct dj_parsegen_lr_options options;

    memset(&options, 0, sizeof(options));
    options.kind        = _kind->kind;
    options.flags       = D_PARSEGEN_LR_NO_EXAMPLES;
    options.starts      = (_options->start_count > 0u) ? _options->starts
                                                       : NULL;
    options.start_count = _options->start_count;
    d_parse_diag_sink_reset(&_run->sink);
    (void)d_parsegen_lr_build(&_run->lowered, &options, &_run->arena,
                              &_run->scratch, &_kind->tables, &_run->sink);
    _kind->text.failed |= (lr_driver_renew(&_run->scratch) != 0);

    if (!_kind->tables)
    {
        lr_driver_put(&_kind->text, "kind %s refused\n",
                      dj_internal_kind_names[_kind->kind]);
        lr_driver_diagnostics(&_kind->text, &_run->sink,
                              (int)D_PARSE_SEVERITY_NOTE);
    }

    return;
}

/**
 * @brief Builds every kind asked for, finds each state's core, and writes each
 *        kind's text; the tables of the LR(0) automaton are built quietly when
 *        no kind asked for is one.
 *
 * @param[in,out] _out      the output; the grammar first, when asked for.
 * @param[in,out] _run      the spec's run, its grammar lowered.
 * @param[in]     _options  the options.
 * @return 0 when every kind was built; 1 otherwise.
 */
static
int lr_driver_kinds(
    struct lr_driver_out*           _out,
    struct lr_driver_spec_run*      _run,
    const struct lr_driver_options* _options
)
{
    struct lr_driver_kind            kinds[LR_DRIVER_KINDS];
    struct lr_driver_kind            quiet;
    const struct dj_parsegen_tables* base   = NULL;
    const struct dj_parsegen_tables* first  = NULL;
    int                              result = 0;

    memset(kinds, 0, sizeof(kinds));
    memset(&quiet, 0, sizeof(quiet));

    for (uint32_t k = 0u; k < _options->kind_count; k++)
    {
        kinds[k].kind = _options->kinds[k];
        lr_driver_build(_run, _options, &kinds[k]);
        first  = (first != NULL) ? first : kinds[k].tables;
        base   = ( (base == NULL) && (kinds[k].kind != D_PARSEGEN_LR_IELR) )
                 ? kinds[k].tables : base;
        result = (kinds[k].tables != NULL) ? result : 1;
    }

    if ( (base == NULL) && (first != NULL) )
    {
        quiet.kind = D_PARSEGEN_LR_LALR;
        lr_driver_build(_run, _options, &quiet);
        base = quiet.tables;
    }

    if ( (_options->grammar) && (first != NULL) )
    {
        lr_driver_grammar(_out, first);
    }

    for (uint32_t k = 0u; k < _options->kind_count; k++)
    {
        if (kinds[k].tables != NULL)
        {
            kinds[k].core = lr_driver_cores(base, kinds[k].tables);

            if (!kinds[k].core)
            {
                _out->failed = 1;
                break;
            }

            lr_driver_kind_text(&kinds[k].text, &kinds[k], _options,
                                &_run->scratch);
        }

        lr_driver_take(_out, &kinds[k].text);
    }

    for (uint32_t k = 0u; k < _options->kind_count; k++)
    {
        free(kinds[k].core);
        free(kinds[k].text.data);
    }

    free(quiet.text.data);

    return result;
}

/**
 * @brief Reads, checks and lowers a spec, writing "spec ok" or "spec refused"
 *        and what the spec's diagnostics say.
 *
 * @param[in,out] _out      the output.
 * @param[in,out] _run      the spec's run.
 * @param[in]     _text     the spec.
 * @param[in]     _length   its length.
 * @param[in]     _options  the options.
 * @return 1 when the spec was lowered; 0 when it was refused.
 */
static
int lr_driver_read(
    struct lr_driver_out*           _out,
    struct lr_driver_spec_run*      _run,
    const char*                     _text,
    size_t                          _length,
    const struct lr_driver_options* _options
)
{
    struct dj_parsegen_abnf_options abnf;
    int                             read = 0;

    memset(&abnf, 0, sizeof(abnf));
    abnf.flags = _options->abnf_flags;
    read = (d_parsegen_abnf_read(&_run->spec, _text, _length, "spec", &abnf,
                                 &_run->sink) == 0)    &&
           (d_parsegen_abnf_finish(&_run->spec, &abnf, &_run->scratch,
                                   &_run->sink) == 0)  &&
           (d_parsegen_lower(&_run->spec, &_run->lowered, NULL,
                             &_run->sink) == 0);
    _out->failed |= (lr_driver_renew(&_run->scratch) != 0);

    lr_driver_put(_out, "spec %s\n", read ? "ok" : "refused");
    lr_driver_diagnostics(_out, &_run->sink,
                          _options->diagnostics
                          ? (int)D_PARSE_SEVERITY_NOTE
                          : (int)D_PARSE_SEVERITY_ERROR);

    if (d_parse_diag_truncated(&_run->sink))
    {
        lr_driver_put(_out, "truncated\n");
    }

    return read;
}

/**
 * @brief Runs one spec: reads it, builds each kind, and writes the output.
 *
 * @param[in]  _text     the spec.
 * @param[in]  _length   its length.
 * @param[in]  _options  the options.
 * @param[out] _out      receives the output.
 * @return 0 when every kind was built; 1 otherwise.
 */
static
int lr_driver_spec(
    const char*                     _text,
    size_t                          _length,
    const struct lr_driver_options* _options,
    struct lr_driver_out*           _out
)
{
    const struct dj_arena_config config = d_arena_config_default();
    struct lr_driver_spec_run    run;
    int                          result = 1;

    memset(&run, 0, sizeof(run));
    d_parse_diag_sink_init(&run.sink,
                           dj_internal_sink_items,
                           LR_DRIVER_DIAG_ITEMS,
                           dj_internal_sink_text,
                           LR_DRIVER_DIAG_TEXT);

    if ( (d_parsegen_grammar_init_heap(&run.spec, 0u, 0u) != 0)     ||
         (d_parsegen_grammar_init_heap(&run.lowered, 0u, 0u) != 0)  ||
         (d_arena_init(&run.arena, &config) != D_MEM_OK)            ||
         (d_arena_init(&run.scratch, &config) != D_MEM_OK)          )
    {
        _out->failed = 1;
    }
    else if (lr_driver_read(_out, &run, _text, _length, _options))
    {
        result = lr_driver_kinds(_out, &run, _options);
    }

    d_parsegen_grammar_release(&run.spec);
    d_parsegen_grammar_release(&run.lowered);
    d_arena_release(&run.arena);
    d_arena_release(&run.scratch);

    return result;
}

/**
 * @brief Writes one spec's output, or says it could not be made.
 *
 * @param[in,out] _out    the output; freed.
 * @param[in]     _batch  whether a NUL byte ends it.
 * @return 0 when it was written whole; -1 otherwise.
 */
static
int lr_driver_emit(
    struct lr_driver_out* _out,
    int                   _batch
)
{
    int result = 0;

    if (_out->failed)
    {
        fprintf(stderr, "lr_driver: out of memory\n");
        result = -1;
    }
    else if ( (_out->length > 0u) &&
              (fwrite(_out->data, 1u, _out->length, stdout) != _out->length) )
    {
        result = -1;
    }

    if ( (_batch) && (fputc(0, stdout) == EOF) )
    {
        result = -1;
    }

    result = (fflush(stdout) != 0) ? -1 : result;
    free(_out->data);
    memset(_out, 0, sizeof(*_out));

    return result;
}

/**
 * @brief Reads input up to a NUL byte, when one ends it, or to its end.
 *
 * @param[in]     _in     the input.
 * @param[in]     _batch  whether a NUL byte ends a spec.
 * @param[in,out] _text   the buffer, grown as needed; freed by the caller.
 * @param[out]    _length receives how many bytes were read.
 * @return 1 with a spec read; 0 at the input's end with nothing read, which
 *         without _batch is an empty spec; -1 when out of memory.
 */
static
int lr_driver_input(
    FILE*   _in,
    int     _batch,
    char**  _text,
    size_t* _length
)
{
    size_t capacity = 0u;
    int    c        = EOF;
    int    any      = 0;

    *_length = 0u;

    while ((c = fgetc(_in)) != EOF)
    {
        if ( (_batch) && (c == 0) )
        {
            return 1;
        }

        if (*_length + 1u >= capacity)
        {
            char* grown = NULL;

            capacity = (capacity > 0u) ? (capacity * 2u) : 4096u;
            grown    = (char*)realloc(*_text, capacity);

            if (!grown)
            {
                return -1;
            }

            *_text = grown;
        }

        (*_text)[(*_length)++] = (char)c;
        any = 1;
    }

    return any;
}

/**
 * @brief Names a kind: lr0, slr, lalr or ielr.
 *
 * @param[in]  _name  the name.
 * @param[out] _kind  receives the kind.
 * @return 1 for a kind's name; 0 otherwise.
 */
static
int lr_driver_kind_named(
    const char* _name,
    uint32_t*   _kind
)
{
    for (uint32_t k = 0u; k < 4u; k++)
    {
        if (strcmp(_name, dj_internal_kind_names[k]) == 0)
        {
            *_kind = k;

            return 1;
        }
    }

    return 0;
}

/**
 * @brief Writes the usage.
 *
 * @param[in] _to  where.
 */
static
void lr_driver_usage(
    FILE* _to
)
{
    fprintf(_to,
            "usage: lr_driver [option]... < SPEC\n"
            "  --kind K       lr0, slr, lalr, ielr or all; more than once for "
            "several\n"
            "  --start NAME   a start rule; more than once for several\n"
            "  --bytes        the spec's values are octets\n"
            "  --grammar      also write the grammar the tables are built "
            "from\n"
            "  --tables       also write each kind's states\n"
            "  --report       also write each conflict's sentence and "
            "example\n"
            "  --budget N     the pairs each example's search may try\n"
            "  --diagnostics  also write the spec's warnings and notes\n"
            "  --batch        specs and outputs each ended by a NUL byte\n");

    return;
}

/**
 * @brief Adds a --kind's kinds: one, or all four for "all".
 *
 * @param[in,out] _options  the options.
 * @param[in]     _name     the kind's name.
 * @return 1 on success; 0 for an unknown name or too many kinds.
 */
static
int lr_driver_add_kind(
    struct lr_driver_options* _options,
    const char*               _name
)
{
    static const uint32_t ALL[4] =
    {
        D_PARSEGEN_LR_LR0, D_PARSEGEN_LR_SLR, D_PARSEGEN_LR_LALR,
        D_PARSEGEN_LR_IELR
    };
    uint32_t kind = 0u;

    if (strcmp(_name, "all") == 0)
    {
        for (uint32_t k = 0u; k < 4u; k++)
        {
            if (!lr_driver_add_kind(_options, dj_internal_kind_names[ALL[k]]))
            {
                return 0;
            }
        }

        return 1;
    }

    if ( (!lr_driver_kind_named(_name, &kind))           ||
         (_options->kind_count >= LR_DRIVER_KINDS)       )
    {
        return 0;
    }

    _options->kinds[_options->kind_count++] = kind;

    return 1;
}

/**
 * @brief Reads the command line; a start rule's name is lower-cased in place,
 *        as ABNF's names are case-insensitive.
 *
 * @param[in]  _argc     the count of arguments.
 * @param[in]  _argv     the arguments.
 * @param[out] _options  receives the options.
 * @return 1 to run; 0 after --help; -1 on a usage error, said on stderr.
 */
static
int lr_driver_arguments(
    int                       _argc,
    char**                    _argv,
    struct lr_driver_options* _options
)
{
    memset(_options, 0, sizeof(*_options));

    for (int at = 1; at < _argc; at++)
    {
        const char* const a    = _argv[at];
        const int         more = (at + 1 < _argc);

        if (strcmp(a, "--help") == 0)
        {
            lr_driver_usage(stdout);

            return 0;
        }
        else if ( (strcmp(a, "--kind") == 0) && (more) )
        {
            if (!lr_driver_add_kind(_options, _argv[++at]))
            {
                fprintf(stderr, "lr_driver: no kind `%s`\n", _argv[at]);

                return -1;
            }
        }
        else if ( (strcmp(a, "--start") == 0) && (more) &&
                  (_options->start_count < LR_DRIVER_STARTS) )
        {
            for (char* c = _argv[++at]; *c != '\0'; c++)
            {
                *c = ( (*c >= 'A') && (*c <= 'Z') ) ? (char)(*c - 'A' + 'a')
                                                    : *c;
            }

            _options->starts[_options->start_count++] = _argv[at];
        }
        else if ( (strcmp(a, "--budget") == 0) && (more) )
        {
            _options->budget = (uint32_t)strtoul(_argv[++at], NULL, 10);
        }
        else if (strcmp(a, "--bytes") == 0)
        {
            _options->abnf_flags |= D_PARSEGEN_ABNF_BYTES;
        }
        else if (strcmp(a, "--grammar") == 0)
        {
            _options->grammar = 1;
        }
        else if (strcmp(a, "--tables") == 0)
        {
            _options->tables = 1;
        }
        else if (strcmp(a, "--report") == 0)
        {
            _options->report = 1;
        }
        else if (strcmp(a, "--diagnostics") == 0)
        {
            _options->diagnostics = 1;
        }
        else if (strcmp(a, "--batch") == 0)
        {
            _options->batch = 1;
        }
        else
        {
            fprintf(stderr, "lr_driver: cannot use `%s`\n", a);
            lr_driver_usage(stderr);

            return -1;
        }
    }

    return (_options->kind_count > 0u) ? 1 : lr_driver_add_kind(_options,
                                                                "all");
}

/*
main
  Reads the command line, then each spec in turn, writing each one's output as
it is done.
*/
int main(
    int    _argc,
    char** _argv
)
{
    struct lr_driver_options options;
    struct lr_driver_out     out;
    char*                    text   = NULL;
    size_t                   length = 0u;
    int                      status = 0;
    int                      got    = 0;
    const int                given  = lr_driver_arguments(_argc, _argv,
                                                          &options);

    if (given <= 0)
    {
        return (given == 0) ? 0 : 2;
    }

    memset(&out, 0, sizeof(out));

    for (;;)
    {
        int ran = 0;

        got = lr_driver_input(stdin, options.batch, &text, &length);

        if ( (got == 0) && (options.batch) )
        {
            break;
        }

        if (got < 0)
        {
            fprintf(stderr, "lr_driver: out of memory\n");
            status = 2;
            break;
        }

        ran    = lr_driver_spec((text != NULL) ? text : "", length, &options,
                                &out);
        status = (lr_driver_emit(&out, options.batch) != 0) ? 2
               : (options.batch)                            ? status
                                                            : ran;

        if (!options.batch)
        {
            break;
        }
    }

    free(text);

    return status;
}

#else  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

/*
main
  The driver builds its grammars on the heap, which this build of
parsegen leaves out (D_CFG_PARSEGEN_GRAMMAR_HEAP): it says so, and stops
with 3.
*/
int
main(void)
{
    fprintf(stderr,
            "lr_driver: needs parsegen's grammar heap "
            "(D_CFG_PARSEGEN_GRAMMAR_HEAP)\n");

    return 3;
}


#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
