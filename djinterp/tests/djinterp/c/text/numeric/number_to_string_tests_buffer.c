/*******************************************************************************
* djinterp [text]                                number_to_string_tests_buffer.c
*
* The number_to_string suite's buffer block, and the check every language's
* tables share. All eighteen functions take a buffer as snprintf does: they
* write what fits, always terminated, and return the length of the whole text.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/numeric/number_to_string_tests_buffer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./number_to_string_tests.h"  // corresponding header

// std
#include <string.h>  // memcmp, memset, strlen
// djinterp
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_en.h"  // d_nts_cardinal_i64
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_es.h"  // d_nts_es_cardinal_i64
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_fr.h"  // d_nts_fr_cardinal_i64
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_it.h"  // d_nts_it_cardinal_i64
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_la.h"  // d_nts_la_cardinal_i64
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_pt.h"  // d_nts_pt_cardinal_i64
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // d_test_suite_check_text_at
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, INT64_MIN


// dj_tests_number_to_string_writer
//   struct: one of the eighteen functions, and its name for a check.
struct dj_tests_number_to_string_writer
{
    const char*                  name;  // the function's name
    dj_tests_number_to_string_fn fn;    // the function
};

// dj_internal_tests_number_to_string_writers
//   constant: every function the six headers declare.
static const struct dj_tests_number_to_string_writer
dj_internal_tests_number_to_string_writers[] =
{
    { "d_nts_cardinal_i64",          &d_nts_cardinal_i64          },
    { "d_nts_ordinal_i64",           &d_nts_ordinal_i64           },
    { "d_nts_ordinal_abbrev_i64",    &d_nts_ordinal_abbrev_i64    },
    { "d_nts_es_cardinal_i64",       &d_nts_es_cardinal_i64       },
    { "d_nts_es_ordinal_i64",        &d_nts_es_ordinal_i64        },
    { "d_nts_es_ordinal_abbrev_i64", &d_nts_es_ordinal_abbrev_i64 },
    { "d_nts_fr_cardinal_i64",       &d_nts_fr_cardinal_i64       },
    { "d_nts_fr_ordinal_i64",        &d_nts_fr_ordinal_i64        },
    { "d_nts_fr_ordinal_abbrev_i64", &d_nts_fr_ordinal_abbrev_i64 },
    { "d_nts_it_cardinal_i64",       &d_nts_it_cardinal_i64       },
    { "d_nts_it_ordinal_i64",        &d_nts_it_ordinal_i64        },
    { "d_nts_it_ordinal_abbrev_i64", &d_nts_it_ordinal_abbrev_i64 },
    { "d_nts_la_cardinal_i64",       &d_nts_la_cardinal_i64       },
    { "d_nts_la_ordinal_i64",        &d_nts_la_ordinal_i64        },
    { "d_nts_la_ordinal_abbrev_i64", &d_nts_la_ordinal_abbrev_i64 },
    { "d_nts_pt_cardinal_i64",       &d_nts_pt_cardinal_i64       },
    { "d_nts_pt_ordinal_i64",        &d_nts_pt_ordinal_i64        },
    { "d_nts_pt_ordinal_abbrev_i64", &d_nts_pt_ordinal_abbrev_i64 }
};

// D_TESTS_NUMBER_TO_STRING_WRITERS
//   constant: how many functions there are.
#define D_TESTS_NUMBER_TO_STRING_WRITERS                                      \
    (sizeof(dj_internal_tests_number_to_string_writers) /                     \
         sizeof(dj_internal_tests_number_to_string_writers[0]))

/*
d_tests_number_to_string_rows
  Writes each row's value with its flags through _fn, and checks the text and
the length returned in one comparison, named by the text expected: the length
says how many bytes are compared, so a wrong length is a wrong text.
*/
bool
d_tests_number_to_string_rows(
    dj_tests_number_to_string_fn                _fn,
    const struct dj_tests_number_to_string_row* _rows,
    size_t                                      _count
)
{
    bool ok = true;

    char text[D_TESTS_NUMBER_TO_STRING_CAPACITY];  // filled before it is read
    for (size_t i = 0u; i < _count; ++i)
    {
        size_t length = _fn(text,
                            sizeof(text),
                            _rows[i].value,
                            _rows[i].flags);

        // a length past the buffer is compared as far as the buffer goes
        if (length >= sizeof(text))
        {
            length = sizeof(text) - 1u;
        }

        ok = ( (d_test_suite_check_text_at(NULL,
                                           _rows[i].expected,
                                           d_test_text_buffer(text,
                                                              length),
                                           d_test_text_cstr(_rows[i].expected),
                                           __FILE__,
                                           __LINE__)) &&
               (ok) );
    }

    return ok;
}

/*
d_tests_number_to_string_measure
  Measuring.
  Tests the following:
  - each function given NULL and 0 returns the length it writes in full, for
    a short value and for INT64_MIN, the longest
  - a buffer given with a capacity of 0 is not written
  - NULL given with a capacity measures too, and writes nothing
*/
bool
d_tests_number_to_string_measure(void)
{
    static const int64_t values[] = { 1234, INT64_MIN };
    bool                 ok       = true;

    char text[D_TESTS_NUMBER_TO_STRING_CAPACITY];  // filled before it is read
    for (size_t i = 0u; i < D_TESTS_NUMBER_TO_STRING_WRITERS; ++i)
    {
        const struct dj_tests_number_to_string_writer* w =
            &dj_internal_tests_number_to_string_writers[i];

        for (size_t j = 0u; j < (sizeof(values) / sizeof(values[0])); ++j)
        {
            const size_t full = w->fn(text,
                                      sizeof(text),
                                      values[j],
                                      0u);
            char         untouched[1] = { 'x' };

            ok = ( (d_test_suite_require(( (w->fn(NULL,
                                                  0u,
                                                  values[j],
                                                  0u) == full)    &&
                                           (w->fn(NULL,
                                                  sizeof(text),
                                                  values[j],
                                                  0u) == full)    &&
                                           (w->fn(untouched,
                                                  0u,
                                                  values[j],
                                                  0u) == full)    &&
                                           (untouched[0] == 'x')  &&
                                           (full > 0u)            &&
                                           (full < sizeof(text)) ),
                                         w->name,
                                         __FILE__,
                                         __LINE__)) &&
                   (ok) );
        }
    }

    return ok;
}

/*
d_tests_number_to_string_cut
  A buffer too short.
  Tests the following:
  - six bytes get the text's first five and a terminator, or fewer where the
    fifth would split a character, and the length of the whole text is
    returned
  - one byte gets the terminator alone
*/
bool
d_tests_number_to_string_cut(void)
{
    bool ok = true;

    char text[D_TESTS_NUMBER_TO_STRING_CAPACITY];  // filled before it is read
    for (size_t i = 0u; i < D_TESTS_NUMBER_TO_STRING_WRITERS; ++i)
    {
        const struct dj_tests_number_to_string_writer* w =
            &dj_internal_tests_number_to_string_writers[i];
        const size_t full = w->fn(text,
                                  sizeof(text),
                                  1234,
                                  0u);

        char six[6];  // filled before it is read
        memset(six,
               'x',
               sizeof(six));
        char   one[1]  = { 'x' };
        size_t cut_six = w->fn(six,
                               sizeof(six),
                               1234,
                               0u);
        size_t cut_one = w->fn(one,
                               sizeof(one),
                               1234,
                               0u);
        size_t kept    = strlen(six);

        // every value here is at least five bytes in every language; a
        // character the fifth byte would split is dropped whole
        ok = ( (d_test_suite_require(( (full >= 5u)            &&
                                       (cut_six == full)       &&
                                       (kept <= 5u)            &&
                                       ((kept + 4u) > 5u)      &&
                                       (memcmp(six,
                                               text,
                                               kept) == 0)     &&
                                       ( (kept == 5u) ||
                                         (((unsigned char)text[kept] &
                                           0xC0u) == 0xC0u) )  &&
                                       (cut_one == full)       &&
                                       (one[0] == '\0') ),
                                     w->name,
                                     __FILE__,
                                     __LINE__)) &&
               (ok) );
    }

    return ok;
}

/*
d_tests_number_to_string_cut_utf8
  A buffer that ends inside a character.
  Tests the following:
  - the character that does not fit whole is dropped, all of its bytes
  - one that fits whole is kept
  - the length of the whole text is still returned
*/
bool
d_tests_number_to_string_cut_utf8(void)
{
    // zéro, ventitré and dieciséis, each cut where its é would be split
    static const struct
    {
        size_t      (*fn)(char*, size_t, int64_t, unsigned);
        int64_t     value;
        size_t      cap;
        const char* expected;
        size_t      full;
    } rows[] =
    {
        { &d_nts_fr_cardinal_i64, 0, 3u, "z", 5u },
        { &d_nts_fr_cardinal_i64, 0, 4u, "z\xC3\xA9", 5u },
        { &d_nts_it_cardinal_i64, 23, 9u, "ventitr", 9u },
        { &d_nts_es_cardinal_i64, 16, 8u, "diecis", 10u }
    };
    bool ok = true;

    char text[16];  // filled before it is read
    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        size_t length = 0u;

        memset(text,
               'x',
               sizeof(text));
        length = rows[i].fn(text,
                            rows[i].cap,
                            rows[i].value,
                            0u);
        ok = ( (d_test_suite_check_text_at(NULL,
                                           rows[i].expected,
                                           d_test_text_cstr(text),
                                           d_test_text_cstr(rows[i].expected),
                                           __FILE__,
                                           __LINE__)) &&
               (ok) );
        ok = ( (d_test_suite_require((length == rows[i].full),
                                     rows[i].expected,
                                     __FILE__,
                                     __LINE__)) &&
               (ok) );
    }

    return ok;
}
