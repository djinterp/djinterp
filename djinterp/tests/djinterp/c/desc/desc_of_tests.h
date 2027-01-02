/*******************************************************************************
* djinterp [desc]                                                desc_of_tests.h
*
*   What the suites of desc's describers of other modules' types share, in
* DTest's C face: what a build's prose is expected to be, a machine that
* keeps each fact a sink wanted and the finders that read them, a put into
* a buffer, and each module's layout check. desc_of_tests_common.c holds
* the functions; each module's tests (desc_of_mem_tests.c and its kin)
* include this header.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_of_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  EXPECTATIONS
    ------------
2.  THE KEEPER
    ----------
3.  THE LAYOUT
    ----------
*/

#ifndef DJINTERP_TESTS_C_DESC_OF_TESTS_H
#define DJINTERP_TESTS_C_DESC_OF_TESTS_H 1

// std
#include <stddef.h>  // size_t
#include <string.h>  // strcmp, for D_TESTS_OF_SAYS
// djinterp
#include "./desc_tests.h"                                   // the sections
#include "../../../../inc/djinterp/c/desc/desc_machines.h"  // JSON's
#include "../../../../inc/djinterp/c/desc/desc_units.h"     // the engine
#include "../../../../inc/djinterp/c/desc/of/desc_of.h"     // the layout row
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  EXPECTATIONS
//==============================================================================

// D_TESTS_OF_FULL_BUILD
//   constant: 1 when the build's prose is the default build's, whose texts
// the suite expects, with or without articles.
#define D_TESTS_OF_FULL_BUILD                                                  \
    ( (D_CFG_DESC_ENABLED)        &&                                           \
      (D_CFG_DESC_UNITS)          &&                                           \
      (D_CFG_DESC_RING_MAX == 3)  &&                                           \
      (D_CFG_DESC_LAYERS_BUILT == 0x1FF) )

// D_TESTS_OF_JSON
//   constant: 1 where the build writes an object's facts as JSON too.
#define D_TESTS_OF_JSON                                                        \
    ( (D_CFG_DESC_FACTS) &&                                                    \
      (D_DESC_MACHINE_BUILT(D_DESC_FORMAT_JSON)) )

// D_TESTS_OF_A
//   constant: the article "a " where articles are on; else nothing.
#if D_CFG_DESC_ARTICLES
    #define D_TESTS_OF_A  "a "
#else
    #define D_TESTS_OF_A  ""
#endif

// D_TESTS_OF_AN
//   constant: the article "an " where articles are on; else nothing.
#if D_CFG_DESC_ARTICLES
    #define D_TESTS_OF_AN  "an "
#else
    #define D_TESTS_OF_AN  ""
#endif

// D_TESTS_OF_FACTS
//   constant: 1 when facts are built; where they are not, d_desc_facts says
// -1.
#define D_TESTS_OF_FACTS                                                       \
    ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )

// D_TESTS_OF_FACT
//   macro: a fact's check, which holds for want of a fact where facts are not
// built.
// A macro, so that DTest's check names the line it stands on.
#define D_TESTS_OF_FACT(expr_)                                                 \
    ( (!D_TESTS_OF_FACTS) ||                                                   \
      (expr_) )

// D_TESTS_FACT
//   macro: D_TEST_CHECK of a fact, which holds where facts are not built.
// A macro, so that DTest's check names the line it stands on.
#define D_TESTS_FACT(_suite, _expr)                                            \
    D_TEST_CHECK((_suite),                                                     \
                 D_TESTS_OF_FACT(_expr))

// D_TESTS_OF_N
//   macro: a size as the suite prints it.
// A macro, so that it widens a size of any type for printing.
#define D_TESTS_OF_N(value_)  ((unsigned long long)(value_))

// D_TESTS_OF_SAYS
//   macro: a check that _text is _expected, which prints the text it got.
// A macro, so that DTest's check names the line it stands on.
#define D_TESTS_OF_SAYS(_suite, _name, _text, _expected)                       \
    D_TEST_CHECK_MSG((_suite),                                                 \
                     (_name),                                                  \
                     strcmp((_text),                                           \
                            (_expected)) == 0,                                 \
                     (_text))


//==============================================================================
// 2.  THE KEEPER
//==============================================================================
// A machine that keeps each fact the sink wanted.

// D_TESTS_OF_KEEP_MAX
//   constant: the facts a keeper keeps, at most.
#define D_TESTS_OF_KEEP_MAX  64u

// dj_tests_of_keep
//   struct: a keeper: the facts the sink wanted, as many as it holds, and
// the levels entered.
struct dj_tests_of_keep
{
    struct dj_desc_fact facts[D_TESTS_OF_KEEP_MAX];
    size_t              count;
    size_t              enters;
};

/**
 * @brief An object's facts, every layer and level, into a fresh keeper.
 *
 * @param[in]  _type    the type's description.
 * @param[in]  _object  the object.
 * @param[out] _keep    the keeper, emptied first.
 * @return what d_desc_run_facts says.
 */
int
d_tests_of_facts(
    const struct dj_desc_type* _type,
    const void*                _object,
    struct dj_tests_of_keep*   _keep
);

/**
 * @brief As d_tests_of_facts, to a sink that lets a describer enter so many
 *        levels and no more.
 *
 * @param[in]  _type    the type's description.
 * @param[in]  _object  the object.
 * @param[in]  _levels  the levels; 0 for the sink's default.
 * @param[out] _keep    the keeper, emptied first.
 * @return what d_desc_facts says.
 */
int
d_tests_of_facts_within(
    const struct dj_desc_type* _type,
    const void*                _object,
    uint32_t                   _levels,
    struct dj_tests_of_keep*   _keep
);

/**
 * @brief The first kept fact of a key at a depth.
 *
 * @param[in] _keep   the keeper.
 * @param[in] _key    the key.
 * @param[in] _depth  the depth.
 * @return the fact; null when none was kept.
 */
const struct dj_desc_fact*
d_tests_of_find(
    const struct dj_tests_of_keep* _keep,
    const char*                    _key,
    uint32_t                       _depth
);

/**
 * @brief Whether the kept fact of a key at a depth is the whole number given.
 *
 * @param[in] _keep   the keeper.
 * @param[in] _key    the key.
 * @param[in] _depth  the depth.
 * @param[in] _value  the number.
 * @return 1 when it is; else 0.
 */
int
d_tests_of_is(
    const struct dj_tests_of_keep* _keep,
    const char*                    _key,
    uint32_t                       _depth,
    unsigned long long             _value
);

/**
 * @brief Whether the kept fact of a key, at depth 0, is the truth given.
 *
 * @param[in] _keep   the keeper.
 * @param[in] _key    the key.
 * @param[in] _value  the truth, 0 or 1.
 * @return 1 when it is; else 0.
 */
int
d_tests_of_flag(
    const struct dj_tests_of_keep* _keep,
    const char*                    _key,
    uint32_t                       _value
);

/**
 * @brief Whether the kept fact of a key, at depth 0, is the text given.
 *
 * @param[in] _keep   the keeper.
 * @param[in] _key    the key.
 * @param[in] _value  the text; null asks for none.
 * @return 1 when it is; else 0.
 */
int
d_tests_of_text(
    const struct dj_tests_of_keep* _keep,
    const char*                    _key,
    const char*                    _value
);

/**
 * @brief An object's prose at a ring, every layer, into a buffer.
 *
 * @param[in]  _type      the type's description.
 * @param[in]  _object    the object.
 * @param[in]  _ring      the ring.
 * @param[out] _text      the buffer.
 * @param[in]  _capacity  the buffer's size.
 * @return what d_desc_units_say says.
 */
int
d_tests_of_say(
    const struct dj_desc_type* _type,
    const void*                _object,
    uint32_t                   _ring,
    char*                      _text,
    size_t                     _capacity
);

/**
 * @brief An object's facts as JSON, every layer, into a buffer.
 *
 * @param[in]  _type      the type's description.
 * @param[in]  _object    the object.
 * @param[out] _text      the buffer.
 * @param[in]  _capacity  the buffer's size.
 * @return what d_desc_run_facts returns.
 */
int
d_tests_of_json(
    const struct dj_desc_type* _type,
    const void*                _object,
    char*                      _text,
    size_t                     _capacity
);


//==============================================================================
// 3.  THE LAYOUT
//==============================================================================

/**
 * @brief A module's layout check, as a test of its own.
 *
 * @param[in,out] _suite   the suite.
 * @param[in]     _module  the module's name.
 * @param[in]     _built   nonzero when the module's describers are built.
 * @param[in]     _rows    the module's rows, as this program is built.
 * @param[in]     _count   the rows.
 * @param[in]     _agree   what d_desc_of_<module>_agrees says.
 * @param[in]     _index   the row it names when it disagrees.
 */
void
d_tests_of_layout(
    struct dj_test_suite*           _suite,
    const char*                     _module,
    int                             _built,
    const struct dj_desc_of_layout* _rows,
    size_t                          _count,
    int                             _agree,
    size_t                          _index
);


#endif  // DJINTERP_TESTS_C_DESC_OF_TESTS_H
