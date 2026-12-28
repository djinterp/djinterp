/*******************************************************************************
* djinterp [desc]                                                  t_desc_of.cpp
*
*   The harness of the C++ faces of desc's describers of filesys's and
* DTest's types (cpp/desc/of/filesys_desc.hpp and test_desc.hpp), at every
* level from C++98: each type's units are its C description and its name
* is its noun; describe() writes what d_desc_units_say writes; facts() reaches
* the field list, a spec's contents included; and the describers' units
* lay the types out as this program does. filesys's headers reach
* memory's, whose variadic macros C++98 has only as an extension: build at
* C++98 with -Wno-variadic-macros beside -pedantic-errors. A standalone
* program, as the other tests not yet in DTest are: it prints a line per
* group and one per failed check, ends with "N checks, M failed", and
* exits 0 only when nothing failed.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/cpp/desc/t_desc_of.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <cstddef>  // NULL
#include <cstdio>   // std::printf
#include <cstring>  // std::strcmp
#include <string>   // std::string
// djinterp
#include "../../../../inc/djinterp/cpp/desc/of/filesys_desc.hpp"  // a face
#include "../../../../inc/djinterp/cpp/desc/of/test_desc.hpp"     // a face
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // uint32_t


unsigned long g_checks   = 0;
unsigned long g_failures = 0;

/**
 * @brief Counts one check, and prints it when it failed.
 *
 * @param[in] _passed      the check's outcome.
 * @param[in] _line        its line.
 * @param[in] _expression  the expression checked, as written.
 */
static
void
d_tests_check(
    bool        _passed,
    int         _line,
    const char* _expression
)
{
    ++g_checks;

    // a check that fails: counted
    if (!_passed)
    {
        ++g_failures;
        std::printf("    FAILED line %d: %s\n",
                    _line,
                    _expression);
    }

    return;
}

// D_TESTS_CHECK
//   macro: one check: counts it, and prints the expression and line on
// failure.
#define D_TESTS_CHECK(e)                                                       \
    d_tests_check((e),                                                         \
                  __LINE__,                                                    \
                  #e)

/**
 * @brief A machine's fact operation that counts the facts.
 *
 * @param[in,out] _context  the count, an unsigned long.
 * @param[in]     _fact     the fact, unread.
 * @return 0, always: go on.
 */
extern "C"
int
d_tests_count_fact(
    void*                      _context,
    const struct dj_desc_fact* _fact
)
{
    (void)_fact;
    ++*static_cast<unsigned long*>(_context);

    return 0;
}

/**
 * @brief What d_desc_units_say writes of an object at a ring, in every
 *        layer, as a string: what describe() is checked against.
 *
 * @param[in] _type    the object's description.
 * @param[in] _object  the object.
 * @param[in] _ring    the ring.
 * @return the words, cut at 320 bytes.
 */
static
std::string
d_tests_said(
    const struct dj_desc_type* _type,
    const void*                _object,
    uint32_t                   _ring
)
{
    char                  room[320] = {};
    struct dj_desc_buffer buffer = {};

    d_desc_buffer_init(&buffer,
                       room,
                       sizeof(room));
    (void)d_desc_units_say(_type,
                           _object,
                           _ring,
                           D_DESC_LAYERS_ALL,
                           0u,
                           d_desc_put_buffer,
                           &buffer);

    return std::string(room);
}

/**
 * @brief A spec's one test, which passes.
 *
 * @return true, always.
 */
static
bool
d_tests_pass()
{
    return true;
}

#if D_INTERNAL_DESC_OF_FILESYS
/*
d_tests_filesys
  filesys's face.
  Tests the following:
  - each type's units are its C description, and its name its noun
  - describe() writes what d_desc_units_say writes, in every ring
  - a regular file's line
  - the describers' units lay the types out as this program does
*/
static
void
d_tests_filesys()
{
    using djinterp::desc::describe;
    using djinterp::desc::type_name;
    using djinterp::desc::units;

    struct dj_stat32_t    status = {};
    struct dj_file_notice notice = {};

    std::printf("  filesys: units, names and describe()\n");
    status.st_size  = 64u;
    status.st_mode  = 0100640u;
    status.st_nlink = 1u;
    notice.level    = D_FILE_NOTIFY_WARN;
    notice.error    = 0;
    notice.function = "d_file_open_stream";
    notice.path     = NULL;
    notice.message  = "setvbuf declined";
    D_TESTS_CHECK(&units<dj_stat32_t>::type() == &dj_desc_type_dj_stat32_t);
    D_TESTS_CHECK(&units<dj_file_notice>::type() ==
                  D_DESC_OF(dj_file_notice));
    D_TESTS_CHECK(std::strcmp(type_name<dj_dirent32_t>::text(),
                              "directory entry") == 0);
    // each ring
    for (uint32_t ring = D_DESC_RING_NAME;
         ring <= D_DESC_RING_DETAILED;
         ++ring)
    {
        D_TESTS_CHECK(describe(status,
                               ring,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_stat32_t),
                                   &status,
                                   ring));
        D_TESTS_CHECK(describe(notice,
                               ring,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_file_notice),
                                   &notice,
                                   ring));
    }
#if ( (D_CFG_DESC_UNITS)     &&                                                \
      (D_CFG_DESC_ARTICLES)  &&                                                \
      (D_CFG_DESC_RING_MAX >= 1) )
    D_TESTS_CHECK(describe(status,
                           D_DESC_RING_LINE,
                           D_DESC_LAYERS_ALL) ==
                  "a regular file with 64 bytes");
#endif
    D_TESTS_CHECK(d_desc_of_filesys_agrees(NULL) == 1);

    return;
}
#endif  // D_INTERNAL_DESC_OF_FILESYS

#if D_INTERNAL_DESC_OF_TEST
/*
d_tests_dtest
  DTest's face.
  Tests the following:
  - each type's units are its C description, and its name its noun
  - describe() writes what d_desc_units_say writes, in every ring
  - a summary's line
  - facts() reaches the field list, a spec's contents included
  - the describers' units lay the types out as this program does
*/
static
void
d_tests_dtest()
{
    using djinterp::desc::describe;
    using djinterp::desc::type_name;
    using djinterp::desc::units;

    // every field given, the hooks none and the time limit the run's
    static const struct dj_test_case_spec   cases[] =
        { { "d_tests_pass", "#1: it passes", d_tests_pass, 0ul, NULL, NULL,
        __FILE__, __LINE__ } };
    static const struct dj_test_block_spec  blocks[] =
        { { "only", "the one block", cases, 1u, NULL, NULL, NULL, NULL,
        NULL } };
    static const struct dj_test_module_spec module =
        { "harness", "the harness's spec", blocks, 1u, NULL, NULL, NULL };
    struct dj_test_summary summary = {};

    std::printf("  DTest: units, names, describe() and facts()\n");
    summary.modules = 1u;
    summary.tests   = 2u;
    summary.checks  = 9u;
    D_TESTS_CHECK(&units<dj_test_summary>::type() ==
                  &dj_desc_type_dj_test_summary);
    D_TESTS_CHECK(std::strcmp(type_name<dj_test_case_spec>::text(),
                              "test") == 0);
    // each ring
    for (uint32_t ring = D_DESC_RING_NAME;
         ring <= D_DESC_RING_DETAILED;
         ++ring)
    {
        D_TESTS_CHECK(describe(summary,
                               ring,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_test_summary),
                                   &summary,
                                   ring));
        D_TESTS_CHECK(describe(module,
                               ring,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_test_module_spec),
                                   &module,
                                   ring));
    }
#if ( (D_CFG_DESC_UNITS)     &&                                                \
      (D_CFG_DESC_ARTICLES)  &&                                                \
      (D_CFG_DESC_RING_MAX >= 1) )
    D_TESTS_CHECK(describe(summary,
                           D_DESC_RING_LINE,
                           D_DESC_LAYERS_ALL) ==
                  "a passing test summary with 2 tests and 9 checks");
#endif
#if D_CFG_DESC_FACTS
    {
        static const struct dj_desc_machine machine =
            { NULL, d_tests_count_fact, NULL, NULL, NULL, NULL };
        unsigned long       count = 0u;
        struct dj_desc_sink sink = {};

        // the module's type and four fields; the block's type and three
        // fields, a level down; the block's one test, a level further
        d_desc_sink_init(&sink,
                         &machine,
                         &count);
        D_TESTS_CHECK(djinterp::desc::facts(module,
                                            &sink) == 0);
        D_TESTS_CHECK(count == 10u);
    }
#endif
    D_TESTS_CHECK(d_desc_of_test_agrees(NULL) == 1);

    return;
}
#endif  // D_INTERNAL_DESC_OF_TEST

/*
main
  Every group, then the count.
*/
int
main()
{
    std::printf("t_desc_of (C++%ld)\n",
                static_cast<long>(__cplusplus));

#if D_INTERNAL_DESC_OF_FILESYS
    d_tests_filesys();
#endif
#if D_INTERNAL_DESC_OF_TEST
    d_tests_dtest();
#endif
    (void)d_tests_said;
    (void)d_tests_pass;
    (void)d_tests_count_fact;

    std::printf("%lu checks, %lu failed\n",
                g_checks,
                g_failures);

    return (g_failures == 0u) ? 0 : 1;
}
