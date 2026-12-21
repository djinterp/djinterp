/*******************************************************************************
* djinterp [text]                                    number_to_string_tests_it.c
*
* The number_to_string suite's Italian block: number_to_string_it.h's cardinals,
* ordinals and abbreviated ordinals, each a table of values, flags and the text
* they give, compared with what the function writes and the length it returns.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/numeric/number_to_string_tests_it.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./number_to_string_tests.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_it.h"  // D_NTS_IT_FLAGS_DEFAULT


/*
d_tests_number_to_string_it_cardinal
  d_nts_it_cardinal_i64.
  Tests the following:
  - a vowel elided before uno and otto: ventuno, ventotto
  - tré where a 3 ends a compound word, tre elsewhere: centotré, milletré,
ventitremila, un milione tre
  - one word below a million; un milione, due milioni
*/
bool
d_tests_number_to_string_it_cardinal(void)
{
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 0, D_NTS_IT_FLAGS_DEFAULT, "zero" },
        { 21, D_NTS_IT_FLAGS_DEFAULT, "ventuno" },
        { 3, D_NTS_IT_FLAGS_DEFAULT, "tre" },
        { 23, D_NTS_IT_FLAGS_DEFAULT, "ventitré" },
        { 28, D_NTS_IT_FLAGS_DEFAULT, "ventotto" },
        { 103, D_NTS_IT_FLAGS_DEFAULT, "centotré" },
        { 108, D_NTS_IT_FLAGS_DEFAULT, "centootto" },
        { 180, D_NTS_IT_FLAGS_DEFAULT, "centottanta" },
        { 1234, D_NTS_IT_FLAGS_DEFAULT, "milleduecentotrentaquattro" },
        { 1003, D_NTS_IT_FLAGS_DEFAULT, "milletré" },
        { 12345, D_NTS_IT_FLAGS_DEFAULT, "dodicimilatrecentoquarantacinque" },
        { 23000, D_NTS_IT_FLAGS_DEFAULT, "ventitremila" },
        { 33033, D_NTS_IT_FLAGS_DEFAULT, "trentatremilatrentatré" },
        { 1000000, D_NTS_IT_FLAGS_DEFAULT, "un milione" },
        { 2000000, D_NTS_IT_FLAGS_DEFAULT, "due milioni" },
        { 1000001, D_NTS_IT_FLAGS_DEFAULT, "un milione uno" },
        { 1000003, D_NTS_IT_FLAGS_DEFAULT, "un milione tre" },
        { 103000000, D_NTS_IT_FLAGS_DEFAULT, "centotré milioni" }
    };

    return d_tests_number_to_string_rows(&d_nts_it_cardinal_i64,
                                         rows,
                                         sizeof(rows) /
                                             sizeof(rows[0]));
}

/*
d_tests_number_to_string_it_ordinal
  d_nts_it_ordinal_i64.
  Tests the following:
  - primo to decimo, then -esimo on the last word
  - the stress mark dropped and the vowel kept: ventitreesimo, centotreesimo,
milletreesimo; none inside a word: ventitremillesimo
*/
bool
d_tests_number_to_string_it_ordinal(void)
{
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 1, D_NTS_IT_FLAGS_DEFAULT, "primo" },
        { 10, D_NTS_IT_FLAGS_DEFAULT, "decimo" },
        { 21, D_NTS_IT_FLAGS_DEFAULT, "ventunesimo" },
        { 23, D_NTS_IT_FLAGS_DEFAULT, "ventitreesimo" },
        { 26, D_NTS_IT_FLAGS_DEFAULT, "ventiseiesimo" },
        { 103, D_NTS_IT_FLAGS_DEFAULT, "centotreesimo" },
        { 108, D_NTS_IT_FLAGS_DEFAULT, "centoottesimo" },
        { 180, D_NTS_IT_FLAGS_DEFAULT, "centottantesimo" },
        { 200, D_NTS_IT_FLAGS_DEFAULT, "duecentesimo" },
        { 1000, D_NTS_IT_FLAGS_DEFAULT, "millesimo" },
        { 1003, D_NTS_IT_FLAGS_DEFAULT, "milletreesimo" },
        { 2000, D_NTS_IT_FLAGS_DEFAULT, "duemillesimo" },
        { 23000, D_NTS_IT_FLAGS_DEFAULT, "ventitremillesimo" },
        { 1234, D_NTS_IT_FLAGS_DEFAULT, "milleduecentotrentaquattresimo" },
        { 1000000, D_NTS_IT_FLAGS_DEFAULT, "milionesimo" },
        { 2000000, D_NTS_IT_FLAGS_DEFAULT, "duemilionesimo" },
        { 1000001, D_NTS_IT_FLAGS_DEFAULT, "un milione primo" },
        { 1234567, D_NTS_IT_FLAGS_DEFAULT,
          "un milione duecentotrentaquattromilacinquecentosessantasettesimo" }
    };

    return d_tests_number_to_string_rows(&d_nts_it_ordinal_i64,
                                         rows,
                                         sizeof(rows) /
                                             sizeof(rows[0]));
}

/*
d_tests_number_to_string_it_abbrev
  d_nts_it_ordinal_abbrev_i64.
  Tests the following:
  - the degree sign; grouping by dots, by flag; meno for a minus
*/
bool
d_tests_number_to_string_it_abbrev(void)
{
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 1, D_NTS_IT_FLAGS_DEFAULT, "1°" },
        { 1234, D_NTS_IT_FLAGS_DEFAULT, "1234°" },
        { 1234, D_NTS_IT_FLAG_GROUP_DOTS, "1.234°" },
        { -1234, D_NTS_IT_FLAG_GROUP_DOTS, "meno 1.234°" }
    };

    return d_tests_number_to_string_rows(&d_nts_it_ordinal_abbrev_i64,
                                         rows,
                                         sizeof(rows) /
                                             sizeof(rows[0]));
}
