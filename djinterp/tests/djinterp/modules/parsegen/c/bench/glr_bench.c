/*******************************************************************************
* djinterp [parsegen]                                                glr_bench.c
*
*   The generalized parser's speed, measured: readers of parsegen's
* test grammars, each over inputs doubling in length. For each it prints the
* steps per byte - the parse's own count of its work, which on a grammar with
* no conflicts must stay flat as the input grows - and the time per byte, the
* best of five runs. The ambiguous grammar is the contrast: its work per byte
* grows with the input, as a forest of every parse must.
*   Whether parsegen needs a deterministic fast path is read here: the item
* says to add one only if this asks for it.
*   Build, from the repository's root (an archive, as the foundation's
* script builds one, so only what the parser uses is linked):
*     for f in src/djinterp/modules/parse/c/[a-z]*.c \
*              src/djinterp/modules/parsegen/c/[a-z]*.c \
*              src/djinterp/c/memory/arena.c \
*              src/djinterp/c/memory/mem_common.c \
*              src/djinterp/c/memory/mem_source.c \
*              src/re_std/c/cstdint/dstdint.c; do
*         cc -std=c99 -O2 -D_XOPEN_SOURCE=700 -Iinc -c "$f" \
*            -o "bench_$(basename "${f%.c}").o"; done
*     ar rcs bench.a bench_*.o
*     cc -std=c99 -O2 -D_XOPEN_SOURCE=700 -Iinc \
*        tests/djinterp/modules/parsegen/c/bench/glr_bench.c bench.a \
*        -o glr_bench
*   Built without parsegen's grammar heap, which it needs, it says so and
* exits with 3.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parsegen/c/bench/glr_bench.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.24
*******************************************************************************/
// std
#include <stdio.h>   // printf, fprintf, stderr
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy, strlen
#include <time.h>    // clock
// djinterp
#include "../../../../../../inc/djinterp/c/memory/arena.h"           // dj_arena
#include "../../../../../../inc/djinterp/modules/parsegen/c/abnf.h"  // readers
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t

// the program, which needs parsegen's grammar heap
#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)


// BENCH_RUNS
//   constant: how many times each input is parsed; the best time is kept.
#define BENCH_RUNS  5

// dj_bench_case
//   struct: one grammar, the unit its inputs repeat, and the most repeats.
struct dj_bench_case
{
    const char* name;
    const char* spec;
    const char* prefix;
    const char* unit;
    const char* suffix;
    uint32_t    largest;
};

// dj_internal_cases
//   constant: the grammars measured.
static const struct dj_bench_case dj_internal_cases[] =
{
    { "expression",
      "e = e \"+\" t / t\nt = t \"*\" f / f\n"
      "f = \"(\" e \")\" / 1*DIGIT\n",
      "1", "+23*(4+5)", "", 65536u },
    { "nesting",
      "s = *item\nitem = \"(\" *item \")\" / \"x\"\n",
      "", "x(x(x)x)", "", 65536u },
    { "uri path",
      "uri = \"http://\" host *( \"/\" segment )\n"
      "host = 1*( ALPHA / DIGIT / \".\" / \"-\" )\n"
      "segment = *( ALPHA / DIGIT / \"%\" HEXDIG HEXDIG )\n",
      "http://example.com", "/ab%20c", "", 65536u },
    { "ambiguous",
      "e = e \"+\" e / \"n\"\n",
      "n", "+n", "", 64u }
};

/*
bench_input
  An input of a case's unit repeated, between its prefix and suffix.
*/
static
char* bench_input(
    const struct dj_bench_case* _case,
    uint32_t                    _repeats,
    size_t*                     _length
)
{
    const size_t prefix = strlen(_case->prefix);
    const size_t unit   = strlen(_case->unit);
    const size_t suffix = strlen(_case->suffix);
    char* const  input  = (char*)malloc(prefix + (unit * _repeats) +
                                        suffix + 1u);

    if (!input)
    {
        return NULL;
    }

    memcpy(input, _case->prefix, prefix);

    for (uint32_t at = 0u; at < _repeats; at++)
    {
        memcpy(input + prefix + (unit * at), _case->unit, unit);
    }

    memcpy(input + prefix + (unit * _repeats), _case->suffix, suffix + 1u);
    *_length = prefix + (unit * _repeats) + suffix;

    return input;
}

/*
bench_one
  Parses one input BENCH_RUNS times, printing its best time and its work.
*/
static
void bench_one(
    const struct dj_parsegen_abnf_reader* _reader,
    const char*                           _input,
    size_t                                _length
)
{
    const struct dj_arena_config config = d_arena_config_default();
    struct dj_parsegen_forest    forest;
    struct dj_arena              arena;
    double                       best   = -1.0;

    if (d_arena_init(&arena, &config) != D_MEM_OK)
    {
        return;
    }

    for (int run = 0; run < BENCH_RUNS; run++)
    {
        const clock_t start = clock();

        if (d_parsegen_parse_bytes(_reader->tables, _input, _length, NULL,
                                   &arena, &forest, NULL) != 0)
        {
            break;
        }

        const double seconds = (double)(clock() - start) /
                               (double)CLOCKS_PER_SEC;

        best = ( (best < 0.0) || (seconds < best) ) ? seconds : best;
        d_arena_reset(&arena);
    }

    printf("  %9lu bytes  %-6s  steps/byte %8.3f  stack/byte %6.3f  "
           "ns/byte %8.1f\n",
           (unsigned long)_length,
           (forest.status == (uint32_t)D_PARSEGEN_PARSE_OK) ? "ok" : "FAIL",
           (double)forest.steps / (double)_length,
           (double)forest.stack_nodes / (double)_length,
           (best * 1e9) / (double)_length);
    d_arena_release(&arena);

    return;
}

/*
bench_case
  Builds a case's reader, and measures it over inputs doubling in length.
*/
static
int bench_case(
    const struct dj_bench_case* _case
)
{
    const struct dj_arena_config   config = d_arena_config_default();
    struct dj_parsegen_grammar     spec;
    struct dj_parsegen_grammar     lowered;
    struct dj_parsegen_abnf_reader reader;
    struct dj_arena                arena;
    int                            ok     = 0;

    if ( (d_arena_init(&arena, &config) != D_MEM_OK)            ||
         (d_parsegen_grammar_init_heap(&spec, 0u, 0u) != 0)     ||
         (d_parsegen_grammar_init_heap(&lowered, 0u, 0u) != 0)  )
    {
        return 0;
    }

    if ( (d_parsegen_abnf_read(&spec, _case->spec, strlen(_case->spec),
                               _case->name, NULL, NULL) == 0)            &&
         (d_parsegen_abnf_finish(&spec, NULL, &arena, NULL) == 0)        &&
         (d_parsegen_abnf_reader_build(&spec, &lowered, NULL, 0u, NULL,
                                       0u, &arena, &reader, NULL) == 0)  )
    {
        printf("%s: %u states\n", _case->name,
               (unsigned)reader.tables->state_count);

        for (uint32_t repeats = 8u; repeats <= _case->largest; repeats *= 2u)
        {
            size_t      length = 0u;
            char* const input  = bench_input(_case, repeats, &length);

            if (input != NULL)
            {
                bench_one(&reader, input, length);
                free(input);
            }
        }

        ok = 1;
    }

    d_parsegen_grammar_release(&spec);
    d_parsegen_grammar_release(&lowered);
    d_arena_release(&arena);

    return ok;
}

/*
main
  Measures every case.
*/
int main(void)
{
    int failed = 0;

    printf("djinterp parsegen: the generalized parser, measured\n");

    for (size_t at = 0u; at < (D_ARRAY_COUNT(dj_internal_cases)); at++)
    {
        failed += bench_case(&dj_internal_cases[at]) ? 0 : 1;
    }

    return (failed == 0) ? 0 : 1;
}

#else  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

/*
main
  The bench builds its grammars on the heap, which this build of
parsegen leaves out (D_CFG_PARSEGEN_GRAMMAR_HEAP): it says so, and stops
with 3.
*/
int
main(void)
{
    fprintf(stderr,
            "glr_bench: needs parsegen's grammar heap "
            "(D_CFG_PARSEGEN_GRAMMAR_HEAP)\n");

    return 3;
}


#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
