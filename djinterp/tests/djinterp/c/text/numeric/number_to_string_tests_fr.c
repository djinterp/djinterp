/*******************************************************************************
* djinterp [text]                                    number_to_string_tests_fr.c
*
* The number_to_string suite's French block: number_to_string_fr.h's cardinals,
* ordinals and abbreviated ordinals, each a table of values, flags and the text
* they give, compared with what the function writes and the length it returns.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/numeric/number_to_string_tests_fr.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./number_to_string_tests.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_fr.h"  // D_NTS_FR_FLAGS_DEFAULT
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // INT64_MIN


/*
d_tests_number_to_string_fr_cardinal
  d_nts_fr_cardinal_i64.
  Tests the following:
  - et un in the tens to soixante-dix; quatre-vingts and its s
  - cents and its s; mille, never pluralised
  - cent and quatre-vingt without their s before mille, with it before
millions
  - commas by flag; the long scale to INT64_MIN
*/
bool
d_tests_number_to_string_fr_cardinal(void)
{
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 0, D_NTS_FR_FLAGS_DEFAULT, "zéro" },
        { 1, D_NTS_FR_FLAGS_DEFAULT, "un" },
        { 2, D_NTS_FR_FLAGS_DEFAULT, "deux" },
        { 21, D_NTS_FR_FLAGS_DEFAULT, "vingt et un" },
        { 31, D_NTS_FR_FLAGS_DEFAULT, "trente et un" },
        { 71, D_NTS_FR_FLAGS_DEFAULT, "soixante et onze" },
        { 80, D_NTS_FR_FLAGS_DEFAULT, "quatre-vingts" },
        { 81, D_NTS_FR_FLAGS_DEFAULT, "quatre-vingt-un" },
        { 91, D_NTS_FR_FLAGS_DEFAULT, "quatre-vingt-onze" },
        { 100, D_NTS_FR_FLAGS_DEFAULT, "cent" },
        { 200, D_NTS_FR_FLAGS_DEFAULT, "deux cents" },
        { 201, D_NTS_FR_FLAGS_DEFAULT, "deux cent un" },
        { 1000, D_NTS_FR_FLAGS_DEFAULT, "mille" },
        { 1001, D_NTS_FR_FLAGS_DEFAULT, "mille un" },
        { 1234, D_NTS_FR_FLAG_COMMAS, "mille, deux cent trente quatre" },
        { 2000, D_NTS_FR_FLAGS_DEFAULT, "deux mille" },
        { 80000, D_NTS_FR_FLAGS_DEFAULT, "quatre-vingt mille" },
        { 200000, D_NTS_FR_FLAGS_DEFAULT, "deux cent mille" },
        { 280000, D_NTS_FR_FLAGS_DEFAULT, "deux cent quatre-vingt mille" },
        { 1000000, D_NTS_FR_FLAGS_DEFAULT, "un million" },
        { 1000001, D_NTS_FR_FLAGS_DEFAULT, "un million un" },
        { 80000000, D_NTS_FR_FLAGS_DEFAULT, "quatre-vingts millions" },
        { 200000000, D_NTS_FR_FLAGS_DEFAULT, "deux cents millions" },
        { -1, D_NTS_FR_FLAGS_DEFAULT, "moins un" },
        { INT64_MIN, D_NTS_FR_FLAGS_DEFAULT,
          "moins neuf trillions deux cent vingt-trois billiards trois cent "
          "soixante-douze billions trente-six milliards huit cent "
          "cinquante-quatre millions sept cent soixante-quinze mille huit cent "
          "huit" }
    };

    return d_tests_number_to_string_rows(&d_nts_fr_cardinal_i64,
                                         rows,
                                         sizeof(rows) /
                                             sizeof(rows[0]));
}

/*
d_tests_number_to_string_fr_ordinal
  d_nts_fr_ordinal_i64.
  Tests the following:
  - premier, then unième in a compound
  - the ordinal suffix on the last word, its e dropped
  - cent and quatre-vingt without their s before millième
*/
bool
d_tests_number_to_string_fr_ordinal(void)
{
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 0, D_NTS_FR_FLAGS_DEFAULT, "zéroième" },
        { 1, D_NTS_FR_FLAGS_DEFAULT, "premier" },
        { 2, D_NTS_FR_FLAGS_DEFAULT, "deuxième" },
        { 21, D_NTS_FR_FLAGS_DEFAULT, "vingt et unième" },
        { 31, D_NTS_FR_FLAGS_DEFAULT, "trente et unième" },
        { 71, D_NTS_FR_FLAGS_DEFAULT, "soixante et onzième" },
        { 80, D_NTS_FR_FLAGS_DEFAULT, "quatre-vingtième" },
        { 81, D_NTS_FR_FLAGS_DEFAULT, "quatre-vingt-unième" },
        { 91, D_NTS_FR_FLAGS_DEFAULT, "quatre-vingt-onzième" },
        { 100, D_NTS_FR_FLAGS_DEFAULT, "centième" },
        { 200, D_NTS_FR_FLAGS_DEFAULT, "deux centième" },
        { 201, D_NTS_FR_FLAGS_DEFAULT, "deux cent unième" },
        { 1000, D_NTS_FR_FLAGS_DEFAULT, "millième" },
        { 1001, D_NTS_FR_FLAGS_DEFAULT, "mille unième" },
        { 1234, D_NTS_FR_FLAG_COMMAS, "mille, deux cent trente quatrième" },
        { 2000, D_NTS_FR_FLAGS_DEFAULT, "deux millième" },
        { 80000, D_NTS_FR_FLAGS_DEFAULT, "quatre-vingt millième" },
        { 200000, D_NTS_FR_FLAGS_DEFAULT, "deux cent millième" },
        { 1000000, D_NTS_FR_FLAGS_DEFAULT, "millionième" },
        { 1000001, D_NTS_FR_FLAGS_DEFAULT, "un million unième" },
        { -1, D_NTS_FR_FLAGS_DEFAULT, "moins premier" },
        { INT64_MIN, D_NTS_FR_FLAGS_DEFAULT,
          "moins neuf trillions deux cent vingt-trois billiards trois cent "
          "soixante-douze billions trente-six milliards huit cent "
          "cinquante-quatre millions sept cent soixante-quinze mille huit cent "
          "huitième" }
    };

    return d_tests_number_to_string_rows(&d_nts_fr_ordinal_i64,
                                         rows,
                                         sizeof(rows) /
                                             sizeof(rows[0]));
}

/*
d_tests_number_to_string_fr_abbrev
  d_nts_fr_ordinal_abbrev_i64.
  Tests the following:
  - 1er and every other value with e; the sign kept
  - commas by flag
*/
bool
d_tests_number_to_string_fr_abbrev(void)
{
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 0, D_NTS_FR_FLAGS_DEFAULT, "0e" },
        { 1, D_NTS_FR_FLAGS_DEFAULT, "1er" },
        { 2, D_NTS_FR_FLAGS_DEFAULT, "2e" },
        { 21, D_NTS_FR_FLAGS_DEFAULT, "21e" },
        { 31, D_NTS_FR_FLAGS_DEFAULT, "31e" },
        { 71, D_NTS_FR_FLAGS_DEFAULT, "71e" },
        { 80, D_NTS_FR_FLAGS_DEFAULT, "80e" },
        { 81, D_NTS_FR_FLAGS_DEFAULT, "81e" },
        { 91, D_NTS_FR_FLAGS_DEFAULT, "91e" },
        { 100, D_NTS_FR_FLAGS_DEFAULT, "100e" },
        { 200, D_NTS_FR_FLAGS_DEFAULT, "200e" },
        { 201, D_NTS_FR_FLAGS_DEFAULT, "201e" },
        { 1000, D_NTS_FR_FLAGS_DEFAULT, "1000e" },
        { 1001, D_NTS_FR_FLAGS_DEFAULT, "1001e" },
        { 1234, D_NTS_FR_FLAG_COMMAS, "1,234e" },
        { 2000, D_NTS_FR_FLAGS_DEFAULT, "2000e" },
        { 1000000, D_NTS_FR_FLAGS_DEFAULT, "1000000e" },
        { 1000001, D_NTS_FR_FLAGS_DEFAULT, "1000001e" },
        { -1, D_NTS_FR_FLAGS_DEFAULT, "-1er" },
        { INT64_MIN, D_NTS_FR_FLAGS_DEFAULT, "-9223372036854775808e" }
    };

    return d_tests_number_to_string_rows(&d_nts_fr_ordinal_abbrev_i64,
                                         rows,
                                         sizeof(rows) /
                                             sizeof(rows[0]));
}
