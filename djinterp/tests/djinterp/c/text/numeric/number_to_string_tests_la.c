/*******************************************************************************
* djinterp [text]                                    number_to_string_tests_la.c
*
* The number_to_string suite's Latin block: number_to_string_la.h's cardinals,
* ordinals and abbreviated ordinals, each a table of values, flags and the text
* they give, compared with what the function writes and the length it returns.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/numeric/number_to_string_tests_la.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./number_to_string_tests.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_la.h"  // D_NTS_LA_FLAGS_DEFAULT
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // INT64_MIN


/*
d_tests_number_to_string_la_cardinal
  d_nts_la_cardinal_i64.
  Tests the following:
  - nihil for zero; et between the parts, by flag
  - thousands as milia, with commas by flag; minus for a minus
*/
bool
d_tests_number_to_string_la_cardinal(void)
{
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 0, D_NTS_LA_FLAGS_DEFAULT, "nihil" },
        { 21, D_NTS_LA_FLAGS_DEFAULT, "viginti unus" },
        { 21, D_NTS_LA_FLAG_ET, "viginti et unus" },
        { 101, D_NTS_LA_FLAGS_DEFAULT, "centum unus" },
        { 101, D_NTS_LA_FLAG_ET, "centum et unus" },
        { 1234, D_NTS_LA_FLAGS_DEFAULT, "mille ducenti triginta quattuor" },
        { 1234567, D_NTS_LA_FLAGS_DEFAULT,
          "mille ducenta triginta quattuor milia quingenti sexaginta septem" },
        { 1234567, D_NTS_LA_FLAG_COMMAS,
          "mille, ducenta triginta quattuor milia, quingenti sexaginta "
          "septem" },
        { -44, D_NTS_LA_FLAGS_DEFAULT, "minus quadraginta quattuor" }
    };

    return d_tests_number_to_string_rows(&d_nts_la_cardinal_i64,
                                         rows,
                                         sizeof(rows) /
                                             sizeof(rows[0]));
}

/*
d_tests_number_to_string_la_ordinal
  d_nts_la_ordinal_i64.
  Tests the following:
  - masculine ordinals: primus, vicesimus primus
  - bis millesimus and millies millesimus
*/
bool
d_tests_number_to_string_la_ordinal(void)
{
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 1, D_NTS_LA_FLAGS_DEFAULT, "primus" },
        { 21, D_NTS_LA_FLAGS_DEFAULT, "vicesimus primus" },
        { 115, D_NTS_LA_FLAGS_DEFAULT, "centesimus quintus decimus" },
        { 1000, D_NTS_LA_FLAGS_DEFAULT, "millesimus" },
        { 2000, D_NTS_LA_FLAGS_DEFAULT, "bis millesimus" },
        { 1234, D_NTS_LA_FLAGS_DEFAULT,
          "millesimus ducentesimus tricesimus quartus" },
        { 1000000, D_NTS_LA_FLAGS_DEFAULT, "millies millesimus" },
        { -9, D_NTS_LA_FLAGS_DEFAULT, "minus nonus" }
    };

    return d_tests_number_to_string_rows(&d_nts_la_ordinal_i64,
                                         rows,
                                         sizeof(rows) /
                                             sizeof(rows[0]));
}

/*
d_tests_number_to_string_la_abbrev
  d_nts_la_ordinal_abbrev_i64.
  Tests the following:
  - Roman numerals and a period, to MMMCMXCIX.; the sign kept
  - digits and a period for 0, and past 3999, to INT64_MIN
*/
bool
d_tests_number_to_string_la_abbrev(void)
{
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 0, D_NTS_LA_FLAGS_DEFAULT, "0." },
        { 1, D_NTS_LA_FLAGS_DEFAULT, "I." },
        { 21, D_NTS_LA_FLAGS_DEFAULT, "XXI." },
        { 2026, D_NTS_LA_FLAGS_DEFAULT, "MMXXVI." },
        { -44, D_NTS_LA_FLAGS_DEFAULT, "-XLIV." },
        { 3999, D_NTS_LA_FLAGS_DEFAULT, "MMMCMXCIX." },
        { 4000, D_NTS_LA_FLAGS_DEFAULT, "4000." },
        { INT64_MIN, D_NTS_LA_FLAGS_DEFAULT, "-9223372036854775808." }
    };

    return d_tests_number_to_string_rows(&d_nts_la_ordinal_abbrev_i64,
                                         rows,
                                         sizeof(rows) /
                                             sizeof(rows[0]));
}
