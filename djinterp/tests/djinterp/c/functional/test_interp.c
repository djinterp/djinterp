/*******************************************************************************
* djinterp [functional]                                            test_interp.c
*
*   Conformance for interpolation and extraction: brace and sigil templates
* through resolver chains, first-hit chaining and its associativity, malformed
* input, and extractors and contramaps feeding the reducers and transducers. A
* standalone program.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/functional/test_interp.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <stdio.h>   // printf
#include <string.h>  // strlen, memcmp, strcmp
// djinterp
#include "../../../../inc/djinterp/c/functional/interpolate.h"  // bool
#include "../../../../inc/djinterp/c/functional/extractor.h"  // dj_contramap_comparator
#include "../../../../inc/djinterp/c/functional/reducer.h"      // bool
#include "../../../../inc/djinterp/c/functional/sequence.h"  // size_t, d_sorted
#include "../../../../inc/djinterp/c/functional/transducer.h"  // dj_transducer_stage
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // intmax_t


static size_t dj_internal_ck = 0;
static size_t dj_internal_ok = 0;

/**
 * @brief Records one check: counts it, and names it when it fails.
 *
 * @param[in] _condition  the check's outcome.
 * @param[in] _label      what was checked.
 */
static
void
ck(
    bool        _condition,
    const char* _label
)
{
    dj_internal_ck++;
    if (_condition)
    {
        dj_internal_ok++;
    }
    else
    {
        printf("    FAIL  %s\n",
               _label);
    }

    return;
}

// dj_test_kv
//   struct: one binding of a frame: a key and its value.
struct dj_test_kv
{
    const char* k;
    const char* v;
};

// dj_test_frame
//   struct: a frame's bindings, the context of `lookup`.
struct dj_test_frame
{
    const struct dj_test_kv* rows;
    size_t                   n;
};

/**
 * @brief A resolver over a dj_test_frame: the value of the row whose key
 *        matches.
 *
 * @param[in]  _key         the key; not NUL-terminated.
 * @param[in]  _key_length  its length.
 * @param[out] _out_value   receives the row's value.
 * @param[out] _out_length  receives its length.
 * @param[in]  _context     the frame, a dj_test_frame.
 * @return true if a row holds the key, false otherwise.
 */
static
bool
lookup(
    const char*  _key,
    size_t       _key_length,
    const char** _out_value,
    size_t*      _out_length,
    void*        _context
)
{
    struct dj_test_frame* f = (struct dj_test_frame*)_context;
    for (size_t i = 0; i < f->n; i++)
    {
        if ( (strlen(f->rows[i].k) == _key_length) &&
             (memcmp(f->rows[i].k,
                     _key,
                     _key_length) == 0) )
        {
            *_out_value = f->rows[i].v;
            *_out_length = strlen(f->rows[i].v);

            return true;
        }
    }

    return false;
}

/**
 * @brief Whether two strings are equal.
 *
 * @param[in] _a  the first string.
 * @param[in] _b  the second string.
 * @return true if they are equal.
 */
static
bool
eq(
    const char* _a,
    const char* _b
)
{
    return strcmp(_a,
                  _b) == 0;
}

// dj_test_rec
//   struct: a record the extractor tests sort and filter by its rank.
struct dj_test_rec
{
    intmax_t id;
    intmax_t rank;
};

/**
 * @brief An extractor projecting a dj_test_rec onto its rank.
 *
 * @param[in]  _source   the record.
 * @param[out] _target   receives its rank, an intmax_t.
 * @param[in]  _context  unused.
 * @return true.
 */
static
bool
proj_rank(
    const void* _source,
    void*       _target,
    void*       _context
)
{
    (void)_context;
    *(intmax_t*)_target = ((const struct dj_test_rec*)_source)->rank;

    return true;
}

/**
 * @brief A comparator: whether one intmax_t is below another.
 *
 * @param[in] _a        the first value.
 * @param[in] _b        the second value.
 * @param[in] _context  unused.
 * @return true if *_a < *_b.
 */
static
bool
lt(
    const void* _a,
    const void* _b,
    void*       _context
)
{
    (void)_context;

    return *(const intmax_t*)_a < *(const intmax_t*)_b;
}

/**
 * @brief A predicate admitting intmax_t values above 3.
 *
 * @param[in] _element  the value.
 * @param[in] _context  unused.
 * @return true if the value is above 3.
 */
static
bool
gt3(
    const void* _element,
    void*       _context
)
{
    (void)_context;

    return *(const intmax_t*)_element > 3;
}

/*
main
  Runs the interpolation and extractor conformance checks and reports the
tally.

Parameter(s):
  none.
Return:
  0 if every check passed, or 1 otherwise.
*/
int
main(void)
{
    char                    out[256] = {0};
    struct dj_interp_report rep      = {0};
    struct dj_interp_chain  ch       = {0};
    printf("djinterp [functional] interpolate + extractor conformance\n");
    {
        static const struct dj_test_kv r1[] =
            { { "name", "world" }, { "n", "42" } };
        struct dj_test_frame   f1    = { r1, 2 };
        struct dj_interp_frame fr[3] = {0};
        fr[0] = d_interp_frame_make(lookup,
                                    &f1);
        d_interp_chain_init(&ch,
                            fr,
                            1);
        d_interpolate_text("hello {name}!",
                           13,
                           &ch,
                           out,
                           sizeof(out),
                           &rep);
        out[rep.written] = 0;
        ck(eq(out,
              "hello world!"),
           "brace substitution");
        ck(( (rep.resolved == 1) &&
             (rep.missed == 0) ),
           "report counts a hit");
        d_interpolate_text("{name} has {n} and {gone}",
                           25,
                           &ch,
                           out,
                           sizeof(out),
                           &rep);
        out[rep.written] = 0;
        ck(eq(out,
              "world has 42 and {gone}"),
           "a miss leaves the placeholder untouched");
        ck(( (rep.resolved == 2) &&
             (rep.missed == 1) ),
           "report counts hits and misses separately");
        // the output of a partial pass is still a valid template
        {
            static const struct dj_test_kv r2[] = { { "gone", "found" } };
            struct dj_test_frame    f2        = { r2, 1 };
            char                    out2[256] = {0};
            struct dj_interp_report r         = {0};
            struct dj_interp_frame  g[1]      = {0};
            size_t                  len       = rep.written;
            g[0] = d_interp_frame_make(lookup,
                                       &f2);
            d_interp_chain_init(&ch,
                                g,
                                1);
            d_interpolate_text(out,
                               len,
                               &ch,
                               out2,
                               sizeof(out2),
                               &r);
            out2[r.written] = 0;
            ck(eq(out2,
                  "world has 42 and found"),
               "a partial pass round-trips");
        }
        // chaining: first hit wins, and is associative
        {
            static const struct dj_test_kv a[] = { { "x", "A" } };
            static const struct dj_test_kv b[] =
                { { "x", "B" }, { "y", "B2" } };
            struct dj_test_frame   fa     = { a, 1 };
            struct dj_test_frame   fb     = { b, 2 };
            struct dj_interp_frame two[2] = {0};
            two[0] = d_interp_frame_make(lookup,
                                         &fa);
            two[1] = d_interp_frame_make(lookup,
                                         &fb);
            d_interp_chain_init(&ch,
                                two,
                                2);
            d_interpolate_text("{x}{y}",
                               6,
                               &ch,
                               out,
                               sizeof(out),
                               &rep);
            out[rep.written] = 0;
            ck(eq(out,
                  "AB2"),
               "chain: the first frame to answer wins");
            two[0] = d_interp_frame_make(lookup,
                                         &fb);
            two[1] = d_interp_frame_make(lookup,
                                         &fa);
            d_interp_chain_init(&ch,
                                two,
                                2);
            d_interpolate_text("{x}",
                               3,
                               &ch,
                               out,
                               sizeof(out),
                               &rep);
            out[rep.written] = 0;
            ck(eq(out,
                  "B"),
               "chain order is observable");
            // associativity: ((a,b),c) == (a,(b,c)) over the same key set
            {
                static const struct dj_test_kv c[] = { { "z", "C" } };
                struct dj_test_frame   fc     = { c, 1 };
                struct dj_interp_frame t3[3]  = {0};
                char                   o1[64] = {0};
                char                   o2[64] = {0};
                t3[0] = d_interp_frame_make(lookup,
                                            &fa);
                t3[1] = d_interp_frame_make(lookup,
                                            &fb);
                t3[2] = d_interp_frame_make(lookup,
                                            &fc);
                d_interp_chain_init(&ch,
                                    t3,
                                    3);

                struct dj_interp_report r1 = {0};

                d_interpolate_text("{x}{y}{z}",
                                   9,
                                   &ch,
                                   o1,
                                   sizeof(o1),
                                   &r1);
                o1[r1.written] = 0;
                // the same frames, in the same order, split differently: still
                // one pass
                d_interp_chain_init(&ch,
                                    t3,
                                    3);

                struct dj_interp_report r2 = {0};

                d_interpolate_text("{x}{y}{z}",
                                   9,
                                   &ch,
                                   o2,
                                   sizeof(o2),
                                   &r2);
                o2[r2.written] = 0;
                ck(( (eq(o1,
                         o2)) &&
                     (eq(o1,
                         "AB2C")) ),
                   "chain composition is associative");
                ck(r1.pieces == r2.pieces,
                   "an N-frame chain still makes one pass");
            }
        }
        // sigil syntax
        {
            struct dj_interp_frame g[1] = {0};
            g[0] = d_interp_frame_make(lookup,
                                       &f1);
            d_interp_chain_init(&ch,
                                g,
                                1);

            struct dj_interp_sink sk = {0};

            d_interp_sink_init(&sk,
                               out,
                               sizeof(out));

            struct dj_interp_scanner sc = {0};

            struct dj_producer p = d_interp_sigil_scanner(&sc,
                                                          "hi $name and $gone.",
                                                          19,
                                                          '$');
            d_interpolate(&p,
                          &ch,
                          &sk,
                          &rep);
            out[sk.written] = 0;
            ck(eq(out,
                  "hi world and $gone."),
               "sigil syntax, miss restored without a brace");
        }
        // malformed and edge cases
        {
            struct dj_interp_frame g[1] = {0};
            g[0] = d_interp_frame_make(lookup,
                                       &f1);
            d_interp_chain_init(&ch,
                                g,
                                1);
            d_interpolate_text("unterminated {name",
                               18,
                               &ch,
                               out,
                               sizeof(out),
                               &rep);
            out[rep.written] = 0;
            ck(eq(out,
                  "unterminated {name"),
               "an unterminated brace degrades to literal");
            d_interpolate_text("",
                               0,
                               &ch,
                               out,
                               sizeof(out),
                               &rep);
            ck(( (rep.written == 0) &&
                 (rep.pieces == 0) ),
               "empty text yields nothing");
            d_interpolate_text("{}",
                               2,
                               &ch,
                               out,
                               sizeof(out),
                               &rep);
            out[rep.written] = 0;
            ck(eq(out,
                  "{}"),
               "an empty key misses and is restored");
            ck(!d_interpolate_text("{name} is long",
                                   14,
                                   &ch,
                                   out,
                                   4,
                                   &rep),
               "a full sink reports overflow");
            ck(rep.overflow > 0,
               "overflow is counted, not written");
        }
    }
    // extractor + contramap
    {
        struct dj_test_rec             rs[4] =
            { { 1, 7 }, { 2, 3 }, { 3, 9 }, { 4, 1 } };
        struct dj_contramap_comparator cc    = {0};
        intmax_t                       l     = 0;
        intmax_t                       r     = 0;
        d_contramap_comparator_init(&cc,
                                    d_extractor_make(proj_rank,
                                                     NULL),
                                    lt,
                                    NULL,
                                    &l,
                                    &r);
        d_sorted(rs,
                 4,
                 sizeof(struct dj_test_rec),
                 d_contramap_precedes,
                 &cc);
        ck(( (rs[0].rank == 1) &&
             (rs[3].rank == 9) ),
           "sort_by_key via contramap");
        ck(( (rs[0].id == 4) &&
             (rs[3].id == 3) ),
           "contramap sorts the whole record, not the key");

        struct dj_contramap_predicate cp = {0};
        intmax_t                      s  = 0;

        d_contramap_predicate_init(&cp,
                                   d_extractor_make(proj_rank,
                                                    NULL),
                                   gt3,
                                   NULL,
                                   &s);
        size_t n = d_reducer_count_if(rs,
                                      4,
                                      sizeof(struct dj_test_rec),
                                      d_contramap_test,
                                      &cp);
        ck(n == 2,
           "filter_by_key via contramap");
        // a contramapped predicate IS an fn_predicate: it drops into a
        // transducer
        {
            struct dj_transducer_stage st[1]   = {0};
            struct dj_test_rec         outr[4] = {0};
            st[0] = d_transducer_filter(d_contramap_test,
                                        &cp);

            size_t w = 0;

            d_transduce_into_array(st,
                                   1,
                                   rs,
                                   4,
                                   sizeof(struct dj_test_rec),
                                   outr,
                                   4,
                                   &w);
            ck(w == 2,
               "a contramapped predicate drops into a transducer chain");
        }
    }
    printf("\n  %lu / %lu assertions passed\n",
           (unsigned long)dj_internal_ok,
           (unsigned long)dj_internal_ck);

    return (dj_internal_ok == dj_internal_ck) ? 0 : 1;
}
