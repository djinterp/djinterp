/*******************************************************************************
* djinterp [text]                                    number_to_string_tests_es.c
*
* The number_to_string suite's Spanish block: number_to_string_es.h's cardinals,
* ordinals and abbreviated ordinals, each a table of values, flags and the text
* they give, compared with what the function writes and the length it returns.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/numeric/number_to_string_tests_es.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./number_to_string_tests.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_es.h"  // D_NTS_ES_FLAGS_DEFAULT
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // INT64_MIN


/*
d_tests_number_to_string_es_cardinal
  d_nts_es_cardinal_i64.
  Tests the following:
  - veintiuno, and veintiún before mil
  - mil uno, cien mil, dos mil millones: the long scale
  - millions, and billones, counted once and in the plural past the first:
    mil cincuenta millones, mil un millones
  - INT64_MIN, in trillones and billones
*/
bool
d_tests_number_to_string_es_cardinal(void)
{
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 0, D_NTS_ES_FLAGS_DEFAULT, "cero" },
        { 21, D_NTS_ES_FLAGS_DEFAULT, "veintiuno" },
        { 31, D_NTS_ES_FLAGS_DEFAULT, "treinta y uno" },
        { 121, D_NTS_ES_FLAGS_DEFAULT, "ciento veintiuno" },
        { 1000, D_NTS_ES_FLAGS_DEFAULT, "mil" },
        { 1001, D_NTS_ES_FLAGS_DEFAULT, "mil uno" },
        { 21000, D_NTS_ES_FLAGS_DEFAULT, "veintiún mil" },
        { 100000, D_NTS_ES_FLAGS_DEFAULT, "cien mil" },
        { 1000000, D_NTS_ES_FLAGS_DEFAULT, "un millón" },
        { 2000000000, D_NTS_ES_FLAGS_DEFAULT, "dos mil millones" },
        { 1050265288, D_NTS_ES_FLAGS_DEFAULT,
          "mil cincuenta millones doscientos sesenta y cinco mil doscientos "
          "ochenta y ocho" },
        { 1001000000, D_NTS_ES_FLAGS_DEFAULT, "mil un millones" },
        { 21001000001, D_NTS_ES_FLAGS_DEFAULT,
          "veintiún mil un millones uno" },
        { 1000001000000, D_NTS_ES_FLAGS_DEFAULT, "un billón un millón" },
        { 1050000000000000, D_NTS_ES_FLAGS_DEFAULT,
          "mil cincuenta billones" },
        { 1000001000000000, D_NTS_ES_FLAGS_DEFAULT,
          "mil billones mil millones" },
        { INT64_MIN, D_NTS_ES_FLAGS_DEFAULT,
          "menos nueve trillones doscientos veintitrés mil trescientos setenta "
          "y dos billones treinta y seis mil ochocientos cincuenta y cuatro "
          "millones setecientos setenta y cinco mil ochocientos ocho" }
    };

    return d_tests_number_to_string_rows(&d_nts_es_cardinal_i64,
                                         rows,
                                         sizeof(rows) /
                                             sizeof(rows[0]));
}

/*
d_tests_number_to_string_es_ordinal
  d_nts_es_ordinal_i64.
  Tests the following:
  - primero and undécimo; tens and units as two words
  - one word for a thousand's multiple: dosmilésimo, cienmilésimo
*/
bool
d_tests_number_to_string_es_ordinal(void)
{
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 1, D_NTS_ES_FLAGS_DEFAULT, "primero" },
        { 11, D_NTS_ES_FLAGS_DEFAULT, "undécimo" },
        { 21, D_NTS_ES_FLAGS_DEFAULT, "vigésimo primero" },
        { 31, D_NTS_ES_FLAGS_DEFAULT, "trigésimo primero" },
        { 101, D_NTS_ES_FLAGS_DEFAULT, "centésimo primero" },
        { 1248, D_NTS_ES_FLAGS_DEFAULT,
          "milésimo ducentésimo cuadragésimo octavo" },
        { 2000, D_NTS_ES_FLAGS_DEFAULT, "dosmilésimo" },
        { 100000, D_NTS_ES_FLAGS_DEFAULT, "cienmilésimo" },
        { 100001, D_NTS_ES_FLAGS_DEFAULT, "cienmilésimo primero" },
        { 1000000, D_NTS_ES_FLAGS_DEFAULT, "millonésimo" },
        { 1000001, D_NTS_ES_FLAGS_DEFAULT, "millonésimo primero" }
    };

    return d_tests_number_to_string_rows(&d_nts_es_ordinal_i64,
                                         rows,
                                         sizeof(rows) /
                                             sizeof(rows[0]));
}

/*
d_tests_number_to_string_es_abbrev
  d_nts_es_ordinal_abbrev_i64.
  Tests the following:
  - the masculine ordinal indicator after a period
  - grouping by dots, by flag
*/
bool
d_tests_number_to_string_es_abbrev(void)
{
    static const struct dj_tests_number_to_string_row rows[] =
    {
        { 1, D_NTS_ES_FLAGS_DEFAULT, "1.º" },
        { 21, D_NTS_ES_FLAGS_DEFAULT, "21.º" },
        { 1234, D_NTS_ES_FLAGS_DEFAULT, "1234.º" },
        { 1234, D_NTS_ES_FLAG_GROUP_DOTS, "1.234.º" }
    };

    return d_tests_number_to_string_rows(&d_nts_es_ordinal_abbrev_i64,
                                         rows,
                                         sizeof(rows) /
                                             sizeof(rows[0]));
}
