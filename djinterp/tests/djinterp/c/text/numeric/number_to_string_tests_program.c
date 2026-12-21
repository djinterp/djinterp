/*******************************************************************************
* djinterp [text]                               number_to_string_tests_program.c
*
* The number_to_string suite's program and la_large blocks: each module's
* knob, its D_NTS_*_FLAGS_PROGRAM and the program's flags, and Latin's five
* forms past 3999, chosen by flag, by record and by the program.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/numeric/number_to_string_tests_program.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./number_to_string_tests.h"  // corresponding header
// std
#include <string.h>  // memcmp
// djinterp
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_en.h"  // d_nts_cardinal_i64
#include "../../../../../inc/djinterp/config/c/text/numeric/cfg_number_to_string.h"  // D_CFG_NTS_EN_FLAGS
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_es.h"  // d_nts_es_cardinal_i64
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_fr.h"  // d_nts_fr_cardinal_i64
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_it.h"  // d_nts_it_cardinal_i64
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_pt.h"  // d_nts_pt_cardinal_i64
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_la.h"  // d_nts_la_cardinal_i64
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // d_test_suite_check_text_at
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, INT64_MIN


// dj_tests_nts_module
//   struct: a module's three functions, its program flags' calls, its own
// flags, the knob's value and D_NTS_*_FLAGS_PROGRAM.
struct dj_tests_nts_module
{
    const char*                  name;
    dj_tests_number_to_string_fn fns[3];
    unsigned                     (*program)(void);
    void                         (*set_program)(unsigned);
    unsigned                     own;
    unsigned                     knob;
    unsigned                     program_flag;
};

// dj_internal_tests_nts_modules
//   constant: the six modules.
static const struct dj_tests_nts_module dj_internal_tests_nts_modules[] =
{
    { "en", { &d_nts_cardinal_i64, &d_nts_ordinal_i64,
              &d_nts_ordinal_abbrev_i64 },
      &d_nts_program_flags, &d_nts_set_program_flags,
      D_NTS_FLAG_HYPHENS | D_NTS_FLAG_COMMAS | D_NTS_FLAG_AND,
      (unsigned)D_CFG_NTS_EN_FLAGS, D_NTS_FLAGS_PROGRAM },
    { "es", { &d_nts_es_cardinal_i64, &d_nts_es_ordinal_i64,
              &d_nts_es_ordinal_abbrev_i64 },
      &d_nts_es_program_flags, &d_nts_es_set_program_flags,
      D_NTS_ES_FLAG_GROUP_DOTS, (unsigned)D_CFG_NTS_ES_FLAGS,
      D_NTS_ES_FLAGS_PROGRAM },
    { "fr", { &d_nts_fr_cardinal_i64, &d_nts_fr_ordinal_i64,
              &d_nts_fr_ordinal_abbrev_i64 },
      &d_nts_fr_program_flags, &d_nts_fr_set_program_flags,
      D_NTS_FR_FLAG_HYPHENS | D_NTS_FR_FLAG_COMMAS,
      (unsigned)D_CFG_NTS_FR_FLAGS, D_NTS_FR_FLAGS_PROGRAM },
    { "it", { &d_nts_it_cardinal_i64, &d_nts_it_ordinal_i64,
              &d_nts_it_ordinal_abbrev_i64 },
      &d_nts_it_program_flags, &d_nts_it_set_program_flags,
      D_NTS_IT_FLAG_GROUP_DOTS, (unsigned)D_CFG_NTS_IT_FLAGS,
      D_NTS_IT_FLAGS_PROGRAM },
    { "pt", { &d_nts_pt_cardinal_i64, &d_nts_pt_ordinal_i64,
              &d_nts_pt_ordinal_abbrev_i64 },
      &d_nts_pt_program_flags, &d_nts_pt_set_program_flags,
      D_NTS_PT_FLAG_GROUP_DOTS, (unsigned)D_CFG_NTS_PT_FLAGS,
      D_NTS_PT_FLAGS_PROGRAM },
    { "la", { &d_nts_la_cardinal_i64, &d_nts_la_ordinal_i64,
              &d_nts_la_ordinal_abbrev_i64 },
      &d_nts_la_program_flags, &d_nts_la_set_program_flags,
      D_NTS_LA_FLAG_COMMAS | D_NTS_LA_FLAG_ET, (unsigned)D_CFG_NTS_LA_FLAGS,
      D_NTS_LA_FLAGS_PROGRAM }
};

// D_TESTS_NTS_MODULES
//   constant: how many modules the table above holds.
#define D_TESTS_NTS_MODULES                                                    \
    (sizeof(dj_internal_tests_nts_modules) /                                   \
     sizeof(dj_internal_tests_nts_modules[0]))

// D_TESTS_NTS_IS
//   macro: whether the n bytes written to text are _expected.
#define D_TESTS_NTS_IS(_name, _expected)                                       \
    d_tests_number_to_string_text_is((_name),                                  \
                                     text,                                     \
                                     n,                                        \
                                     (_expected))

// dj_internal_tests_nts_values
//   constant: values whose text every flag can change.
static const int64_t dj_internal_tests_nts_values[] =
{
    21, 101, 1234, -1234567, INT64_MIN
};

/*
d_tests_number_to_string_text_is
  Checks _length bytes of _text are _expected, text and length in one
comparison, named _name.
*/
bool
d_tests_number_to_string_text_is(
    const char* _name,
    const char* _text,
    size_t      _length,
    const char* _expected
)
{
    return d_test_suite_check_text_at(NULL,
                                      _name,
                                      d_test_text_buffer(_text,
                                                         _length),
                                      d_test_text_cstr(_expected),
                                      __FILE__,
                                      __LINE__);
}

/*
d_tests_number_to_string_knobs
  Each module's knob.
  Tests the following:
  - NTS_*_FLAGS_DEFAULT is its knob, and the knob is what the module wrote by
    default before it had one: English hyphens, commas and "and"; French
    hyphens; the rest none
  - the program's flags start as the knob's
  - Latin's forms past 3999 start as theirs: digits, digits, 4
*/
bool
d_tests_number_to_string_knobs(void)
{
    struct dj_nts_la_large large;  // filled before it is read
    d_nts_la_program_large(&large);

    bool ok =
        d_test_suite_require(
            ( (D_NTS_FLAGS_DEFAULT ==
               (D_NTS_FLAG_HYPHENS | D_NTS_FLAG_COMMAS | D_NTS_FLAG_AND))  &&
              (D_NTS_ES_FLAGS_DEFAULT == 0)                                &&
              (D_NTS_FR_FLAGS_DEFAULT == D_NTS_FR_FLAG_HYPHENS)            &&
              (D_NTS_IT_FLAGS_DEFAULT == 0)                                &&
              (D_NTS_PT_FLAGS_DEFAULT == 0)                                &&
              (D_NTS_LA_FLAGS_DEFAULT == 0) ),
            "each default is today's",
            __FILE__,
            __LINE__);
    ok = ( (d_test_suite_require(
        ( (d_nts_program_flags() == D_NTS_FLAGS_DEFAULT)                  &&
          (d_nts_es_program_flags() == (unsigned)D_NTS_ES_FLAGS_DEFAULT)  &&
          (d_nts_fr_program_flags() == (unsigned)D_NTS_FR_FLAGS_DEFAULT)  &&
          (d_nts_it_program_flags() == (unsigned)D_NTS_IT_FLAGS_DEFAULT)  &&
          (d_nts_pt_program_flags() == (unsigned)D_NTS_PT_FLAGS_DEFAULT)  &&
          (d_nts_la_program_flags() == (unsigned)D_NTS_LA_FLAGS_DEFAULT) ),
        "the program's flags start as the knobs'",
        __FILE__,
        __LINE__)) &&
           (ok) );
    ok = ( (d_test_suite_require(( (large.form == D_NTS_LA_LARGE_DIGITS)      &&
                                   (large.fallback == D_NTS_LA_LARGE_DIGITS)  &&
                                   (large.m_limit == 4u) ),
                                 "Latin's forms start as the knobs'",
                                 __FILE__,
                                 __LINE__)) &&
           (ok) );

    return ok;
}

/*
d_tests_number_to_string_program_flags
  D_NTS_*_FLAGS_PROGRAM.
  Tests the following:
  - for every module and every set of its flags, set as the program's, each
    function given D_NTS_*_FLAGS_PROGRAM writes what it writes given that set
  - the setter keeps the module's own flags and drops the rest
  - an anchor: English 1234 with the program's flags none
*/
bool
d_tests_number_to_string_program_flags(void)
{
    bool ok = true;

    char   a[D_TESTS_NUMBER_TO_STRING_CAPACITY];  // filled before it is read
    char   b[D_TESTS_NUMBER_TO_STRING_CAPACITY];  // filled before it is read
    size_t n = 0u;
    for (size_t m = 0u; m < D_TESTS_NTS_MODULES; ++m)
    {
        const struct dj_tests_nts_module* const mod =
            &dj_internal_tests_nts_modules[m];

        for (unsigned flags = 0u; flags <= mod->own; ++flags)
        {
            if ((flags & ~mod->own) != 0u)
            {
                continue;
            }

            mod->set_program(flags);

            for (n = 0u; n < 3u; ++n)
            {
                for (size_t v = 0u;
                     v < (sizeof(dj_internal_tests_nts_values) /
                          sizeof(dj_internal_tests_nts_values[0]));
                     ++v)
                {
                    const size_t got  =
                        mod->fns[n](a, sizeof(a),
                                    dj_internal_tests_nts_values[v],
                                    mod->program_flag);
                    const size_t want =
                        mod->fns[n](b, sizeof(b),
                                    dj_internal_tests_nts_values[v],
                                    flags);

                    ok = ( (d_test_suite_require(( (got == want) &&
                                                   (memcmp(a,
                                                           b,
                                                           got) == 0) ),
                                                 mod->name,
                                                 __FILE__,
                                                 __LINE__)) &&
                           (ok) );
                }
            }
        }

        mod->set_program(0xFFFFFFFFu);
        ok = ( (d_test_suite_require(mod->program() == mod->own,
                                     "the setter keeps the module's flags",
                                     __FILE__,
                                     __LINE__)) &&
               (ok) );
        mod->set_program(mod->knob);
    }

    d_nts_set_program_flags(D_NTS_FLAG_NONE);
    n  = d_nts_cardinal_i64(a,
                            sizeof(a),
                            1234,
                            D_NTS_FLAGS_PROGRAM);
    ok = ( (d_tests_number_to_string_text_is(
                "program: none",
                a,
                n,
                "one thousand two hundred thirty four")) &&
           (ok) );
    d_nts_set_program_flags(D_NTS_FLAGS_DEFAULT);

    return ok;
}

/*
d_tests_number_to_string_la_large_forms
  The five forms past 3999, chosen by flag.
  Tests the following:
  - digits; the vinculum, a bar after each letter of the thousands; the
    apostrophus's signs; one M a thousand; refuse, which writes nothing
  - every form leaves 0 and every value to 3999 as it was; the sign kept
*/
bool
d_tests_number_to_string_la_large_forms(void)
{
// D_TESTS_NTS_BAR
//   macro: a letter with a bar over it, U+0305 after it.
#define D_TESTS_NTS_BAR(c)  c "\xCC\x85"
// D_TESTS_NTS_FORM
//   macro: a form past 3999 as a call's flags, by its name.
#define D_TESTS_NTS_FORM(f) D_NTS_LA_FLAG_LARGE(D_NTS_LA_LARGE_##f)
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 4000, D_TESTS_NTS_FORM(DIGITS), "4000." },
        { -4000, D_TESTS_NTS_FORM(DIGITS), "-4000." },
        { 4000, D_TESTS_NTS_FORM(VINCULUM),
          D_TESTS_NTS_BAR("I") D_TESTS_NTS_BAR("V") "." },
        { 4999, D_TESTS_NTS_FORM(VINCULUM),
          D_TESTS_NTS_BAR("I") D_TESTS_NTS_BAR("V") "CMXCIX." },
        { 1000000, D_TESTS_NTS_FORM(VINCULUM), D_TESTS_NTS_BAR("M") "." },
        { -5021, D_TESTS_NTS_FORM(VINCULUM), "-" D_TESTS_NTS_BAR("V") "XXI." },
        { 3999999, D_TESTS_NTS_FORM(VINCULUM),
          D_TESTS_NTS_BAR("M") D_TESTS_NTS_BAR("M") D_TESTS_NTS_BAR("M")
          D_TESTS_NTS_BAR("C") D_TESTS_NTS_BAR("M") D_TESTS_NTS_BAR("X")
          D_TESTS_NTS_BAR("C") D_TESTS_NTS_BAR("I") D_TESTS_NTS_BAR("X")
          "CMXCIX." },
        { 4000, D_TESTS_NTS_FORM(APOSTROPHUS), "\xE2\x86\x80\xE2\x86\x81." },
        { 5000, D_TESTS_NTS_FORM(APOSTROPHUS), "\xE2\x86\x81." },
        { 49000, D_TESTS_NTS_FORM(APOSTROPHUS),
          "\xE2\x86\x82\xE2\x86\x87\xE2\x86\x80\xE2\x86\x82." },
        { 399999, D_TESTS_NTS_FORM(APOSTROPHUS),
          "\xE2\x86\x88\xE2\x86\x88\xE2\x86\x88\xE2\x86\x82\xE2\x86\x88"
          "\xE2\x86\x80\xE2\x86\x82" "CMXCIX." },
        { 4000, D_TESTS_NTS_FORM(REPEAT), "MMMM." },
        { 4999, D_TESTS_NTS_FORM(REPEAT), "MMMMCMXCIX." },
        { -4001, D_TESTS_NTS_FORM(REPEAT), "-MMMMI." },
        { 4000, D_TESTS_NTS_FORM(REFUSE), "" },
        { INT64_MIN, D_TESTS_NTS_FORM(REFUSE), "" },
        { 0, D_TESTS_NTS_FORM(REFUSE), "0." },
        { 3999, D_TESTS_NTS_FORM(REFUSE), "MMMCMXCIX." },
        { 3999, D_TESTS_NTS_FORM(VINCULUM), "MMMCMXCIX." },
        { -44, D_TESTS_NTS_FORM(APOSTROPHUS), "-XLIV." },
        { 0, D_TESTS_NTS_FORM(REPEAT), "0." }
    };
#undef D_TESTS_NTS_FORM
#undef D_TESTS_NTS_BAR

    return d_tests_number_to_string_rows(&d_nts_la_ordinal_abbrev_i64,
                                         rows,
                                         sizeof(rows) /
                                             sizeof(rows[0]));
}

/*
d_tests_number_to_string_la_large_reach
  Past a numeral form's reach.
  Tests the following:
  - the vinculum past 3,999,999, the apostrophus past 399,999 and the
    repeating Ms past their limit fall back: to digits, or to nothing
  - INT64_MIN falls back from every numeral form
  - a record's limit of Ms moves the repeating form's reach
*/
bool
d_tests_number_to_string_la_large_reach(void)
{
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 4000000, D_NTS_LA_FLAG_LARGE(D_NTS_LA_LARGE_VINCULUM), "4000000." },
        { 400000, D_NTS_LA_FLAG_LARGE(D_NTS_LA_LARGE_APOSTROPHUS), "400000." },
        { 5000, D_NTS_LA_FLAG_LARGE(D_NTS_LA_LARGE_REPEAT), "5000." },
        { INT64_MIN, D_NTS_LA_FLAG_LARGE(D_NTS_LA_LARGE_VINCULUM),
          "-9223372036854775808." },
        { 4000000, D_NTS_LA_FLAG_LARGE(D_NTS_LA_LARGE_VINCULUM) |
                   D_NTS_LA_FLAG_FALLBACK(D_NTS_LA_LARGE_REFUSE), "" },
        { 400000, D_NTS_LA_FLAG_LARGE(D_NTS_LA_LARGE_APOSTROPHUS) |
                  D_NTS_LA_FLAG_FALLBACK(D_NTS_LA_LARGE_REFUSE), "" },
        { INT64_MIN, D_NTS_LA_FLAG_LARGE(D_NTS_LA_LARGE_REPEAT) |
                     D_NTS_LA_FLAG_FALLBACK(D_NTS_LA_LARGE_REFUSE), "" }
    };
    struct dj_nts_la_large ten = { D_NTS_LA_LARGE_REPEAT,
                                   D_NTS_LA_LARGE_PROGRAM,
                                   10u };

    bool ok = d_tests_number_to_string_rows(&d_nts_la_ordinal_abbrev_i64,
                                            rows,
                                            sizeof(rows) / sizeof(rows[0]));

    char   text[D_TESTS_NUMBER_TO_STRING_CAPACITY];  // filled before it is read
    size_t n = d_nts_la_ordinal_abbrev_i64_with(text,
                                                sizeof(text),
                                                10999,
                                                0u,
                                                &ten);
    ok = ( (D_TESTS_NTS_IS("ten Ms",
                           "MMMMMMMMMMCMXCIX.")) &&
           (ok) );
    n  = d_nts_la_ordinal_abbrev_i64_with(text,
                                          sizeof(text),
                                          11000,
                                          0u,
                                          &ten);
    ok = ( (D_TESTS_NTS_IS("past ten Ms",
                           "11000.")) &&
           (ok) );
    ten.fallback = D_NTS_LA_LARGE_REFUSE;
    n  = d_nts_la_ordinal_abbrev_i64_with(text,
                                          sizeof(text),
                                          11000,
                                          0u,
                                          &ten);
    ok = ( (d_test_suite_require(( (n == 0u) &&
                                   (text[0] == '\0') ),
                                 "past ten Ms, refused",
                                 __FILE__,
                                 __LINE__)) &&
           (ok) );

    return ok;
}

/*
d_tests_number_to_string_la_large_layers
  Which layer chooses.
  Tests the following:
  - the program's form when the call gives none, and when it passes
    D_NTS_LA_FLAGS_PROGRAM; the flags' over the program's; the record's over
    the flags'
  - a value out of range counts as not given, in a record and in the flags
  - the setter refuses a field out of range and changes nothing; a field
    left 0 keeps the program's
*/
bool
d_tests_number_to_string_la_large_layers(void)
{
    struct dj_nts_la_large       program = { D_NTS_LA_LARGE_REPEAT,
                                             D_NTS_LA_LARGE_PROGRAM, 0u };
    const struct dj_nts_la_large bad     = { 9, 3, 2u };
    const struct dj_nts_la_large vinc    = { D_NTS_LA_LARGE_VINCULUM,
                                             D_NTS_LA_LARGE_PROGRAM, 0u };

    bool ok = d_test_suite_require(d_nts_la_set_program_large(&program) == 1,
                                   "the program takes the repeating form",
                                   __FILE__,
                                   __LINE__);

    char   text[D_TESTS_NUMBER_TO_STRING_CAPACITY];  // filled before it is read
    size_t n = d_nts_la_ordinal_abbrev_i64(text,
                                           sizeof(text),
                                           4000,
                                           0u);
    ok = ( (D_TESTS_NTS_IS("the program's",
                           "MMMM.")) &&
           (ok) );
    n  = d_nts_la_ordinal_abbrev_i64(
             text,
             sizeof(text),
             4000,
             D_NTS_LA_FLAGS_PROGRAM |
                 D_NTS_LA_FLAG_LARGE(D_NTS_LA_LARGE_DIGITS));
    ok = ( (D_TESTS_NTS_IS("FLAGS_PROGRAM takes the program's",
                           "MMMM.")) &&
           (ok) );
    n  =
        d_nts_la_ordinal_abbrev_i64(text,
                                    sizeof(text),
                                    4000,
                                    D_NTS_LA_FLAG_LARGE(D_NTS_LA_LARGE_DIGITS));
    ok = ( (D_TESTS_NTS_IS("the flags' over the program's",
                           "4000.")) &&
           (ok) );
    n  = d_nts_la_ordinal_abbrev_i64_with(
             text,
             sizeof(text),
             4000,
             D_NTS_LA_FLAG_LARGE(D_NTS_LA_LARGE_DIGITS),
             &vinc);
    ok = ( (D_TESTS_NTS_IS("the record's over the flags'",
                           "I\xCC\x85V\xCC\x85.")) &&
           (ok) );
    n  = d_nts_la_ordinal_abbrev_i64_with(text,
                                          sizeof(text),
                                          4000,
                                          D_NTS_LA_FLAG_LARGE(7),
                                          &bad);
    ok = ( (D_TESTS_NTS_IS("out of range is not given",
                           "MMMM.")) &&
           (ok) );

    ok = ( (d_test_suite_require(d_nts_la_set_program_large(&bad) == 0,
                                 "the setter refuses a field out of range",
                                 __FILE__,
                                 __LINE__)) &&
           (ok) );
    ok = ( (d_test_suite_require(d_nts_la_set_program_large(NULL) == 0,
                                 "the setter refuses NULL",
                                 __FILE__,
                                 __LINE__)) &&
           (ok) );
    struct dj_nts_la_large now;  // filled before it is read
    d_nts_la_program_large(&now);
    ok = ( (d_test_suite_require(( (now.form == D_NTS_LA_LARGE_REPEAT)      &&
                                   (now.fallback == D_NTS_LA_LARGE_DIGITS)  &&
                                   (now.m_limit == 4u) ),
                                 "a refused call changes nothing; 0 keeps",
                                 __FILE__,
                                 __LINE__)) &&
           (ok) );

    program.form     = D_NTS_LA_LARGE_DIGITS;
    program.fallback = D_NTS_LA_LARGE_DIGITS;
    program.m_limit  = 4u;
    ok = ( (d_test_suite_require(d_nts_la_set_program_large(&program) == 1,
                                 "the program's back to the knobs'",
                                 __FILE__,
                                 __LINE__)) &&
           (ok) );

    return ok;
}
