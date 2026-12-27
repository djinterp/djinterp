/*******************************************************************************
* djinterp [chart]                                           chart_tests_frame.c
*
* The charts' suite, block "frame": tables of numbers, times and names
* (chart_frame.h), and their rows in groups (chart_groups.h).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/chart/c/chart_tests_frame.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./chart_tests.h"  // corresponding header

// std
#include <math.h>    // HUGE_VAL
#include <stddef.h>  // NULL, offsetof
#include <string.h>  // strcmp, strstr
// tested
#include "../../../../../inc/djinterp/modules/chart/c/chart_groups.h"  // d_chart_groups_*


// dj_internal_tests_chart_row
//   struct: a row as a program has one, of every kind of number there is.
struct dj_internal_tests_chart_row
{
    const char* name;
    double      real;
    float       single;
    int8_t      i8;
    int16_t     i16;
    int32_t     i32;
    int64_t     i64;
    uint8_t     u8;
    uint16_t    u16;
    uint32_t    u32;
    uint64_t    u64;
    bool        truth;
};

/*
d_tests_chart_frame_from
  - each is what the member is, in every row
  - a truth is "no" or "yes", in that order whichever comes first
  - no text at all is no name, and an empty one is a name
  - the same name has one code
*/
bool
d_tests_chart_frame_from(void)
{
    static const struct dj_internal_tests_chart_row ROWS[3] =
        { { "b", 1.5, 0.25f, -8, -16, -32, -64, 8u, 16u, 32u, 64u, true },
          { NULL, -2.5, 4.0f, 127, 32767, 2147483647, 1, 255u, 65535u,
            4294967295u, 2u, false },
          { "b", 0.0, -1.0f, 0, 0, 0, 0, 0u, 0u, 0u, 0u, true } };
    static const enum dj_chart_from FROM[10] =
        { D_CHART_FROM_DOUBLE, D_CHART_FROM_FLOAT, D_CHART_FROM_INT8,
          D_CHART_FROM_INT16, D_CHART_FROM_INT32, D_CHART_FROM_INT64,
          D_CHART_FROM_UINT8, D_CHART_FROM_UINT16, D_CHART_FROM_UINT32,
          D_CHART_FROM_UINT64 };
    static const char* const NAMES[10] =
        { "real", "single", "i8", "i16", "i32",
          "i64", "u8", "u16", "u32", "u64" };
    static const double IS[10][2] =
        { { 1.5, -2.5 },    { 0.25, 4.0 },     { -8.0, 127.0 },
          { -16.0, 32767.0 }, { -32.0, 2147483647.0 }, { -64.0, 1.0 },
          { 8.0, 255.0 },   { 16.0, 65535.0 }, { 32.0, 4294967295.0 },
          { 64.0, 2.0 } };
    const void* const AT[10] =
        { &ROWS[0].real, &ROWS[0].single, &ROWS[0].i8, &ROWS[0].i16,
          &ROWS[0].i32, &ROWS[0].i64, &ROWS[0].u8, &ROWS[0].u16,
          &ROWS[0].u32, &ROWS[0].u64 };
    struct dj_chart_frame frame;  // begun before it is read

    d_chart_frame_init(&frame);

    for (uint32_t at = 0u; at < 10u; ++at)
    {
        D_TEST_EXPECT(d_chart_frame_add(&frame,
                                        NAMES[at],
                                        FROM[at],
                                        AT[at],
                                        sizeof(ROWS[0]),
                                        3u));
        D_TEST_EXPECT(d_tests_chart_number(&frame,
                                           NAMES[at],
                                           0u) == IS[at][0]);
        D_TEST_EXPECT(d_tests_chart_number(&frame,
                                           NAMES[at],
                                           1u) == IS[at][1]);
    }

    D_TEST_EXPECT(d_chart_frame_add(&frame,
                                    "name",
                                    D_CHART_FROM_TEXT,
                                    &ROWS[0].name,
                                    sizeof(ROWS[0]),
                                    3u));
    D_TEST_EXPECT(d_chart_frame_add(&frame,
                                    "truth",
                                    D_CHART_FROM_BOOL,
                                    &ROWS[0].truth,
                                    sizeof(ROWS[0]),
                                    3u));
    D_TEST_EXPECT( (frame.count == 12u)  &&
                   (frame.rows == 3u)    &&
                   (frame.fault.code == D_CHART_FAULT_NONE) );

    const struct dj_chart_column* name = d_chart_frame_find(&frame,
                                                            "name");

    D_TEST_REQUIRE(name != NULL);
    D_TEST_EXPECT( (name->type == D_CHART_NAME) &&
                   (d_chart_column_count(name) == 1u) );
    D_TEST_EXPECT( (name->codes[0] == 0u)               &&
                   (name->codes[1] == D_CHART_NO_NAME)  &&
                   (name->codes[2] == 0u) );
    D_TEST_EXPECT(d_tests_chart_same(d_chart_column_value(name,
                                                          1u),
                                     d_chart_missing()));
    D_TEST_EXPECT(strcmp(d_tests_chart_name(&frame,
                                            "truth",
                                            0u),
                         "yes") == 0);
    D_TEST_EXPECT(strcmp(d_tests_chart_name(&frame,
                                            "truth",
                                            1u),
                         "no") == 0);
    D_TEST_EXPECT(d_tests_chart_number(&frame,
                                       "truth",
                                       1u) == 0.0);
    D_TEST_EXPECT( (!d_chart_is_number(d_chart_missing()))  &&
                   (!d_chart_is_number(HUGE_VAL))           &&
                   (d_chart_is_number(-0.0)) );
    d_chart_frame_release(&frame);
    D_TEST_EXPECT( (frame.count == 0u) &&
                   (frame.columns == NULL) );

    return true;
}

/*
d_tests_chart_frame_faults
  - what is wrong is said in the table, and the first of it stays
  - the table is as it was before
  - a name that is not there is answered with the nearest that is
  - a table that was told it is dealt with goes on
*/
bool
d_tests_chart_frame_faults(void)
{
    struct dj_chart_frame frame;  // begun before they are read
    struct dj_chart_fault fault;
    static const double   NUMBERS[9] = { 0.0 };

    d_tests_chart_sales(&frame);
    D_TEST_EXPECT(!d_chart_frame_add(&frame,
                                     "units",
                                     D_CHART_FROM_DOUBLE,
                                     NUMBERS,
                                     0u,
                                     8u));
    D_TEST_EXPECT( (frame.fault.code == D_CHART_FAULT_ASK) &&
                   (strcmp(frame.fault.text,
                           "there is a column 'units' already") == 0) );
    D_TEST_EXPECT(!d_chart_frame_add(&frame,
                                     "more",
                                     D_CHART_FROM_DOUBLE,
                                     NUMBERS,
                                     0u,
                                     9u));
    D_TEST_EXPECT(strcmp(frame.fault.text,
                         "there is a column 'units' already") == 0);
    d_chart_fault_init(&frame.fault);
    D_TEST_EXPECT(!d_chart_frame_add(&frame,
                                     "more",
                                     D_CHART_FROM_DOUBLE,
                                     NUMBERS,
                                     0u,
                                     9u));
    D_TEST_EXPECT(strcmp(frame.fault.text,
                         "column 'more' has 9 rows, and the others 8") == 0);
    d_chart_fault_init(&frame.fault);
    D_TEST_EXPECT( (!d_chart_frame_add(&frame,
                                       "",
                                       D_CHART_FROM_DOUBLE,
                                       NUMBERS,
                                       0u,
                                       8u)) &&
                   (frame.fault.code == D_CHART_FAULT_ASK) );
    d_chart_fault_init(&frame.fault);
    D_TEST_EXPECT(!d_chart_frame_add(&frame,
                                     "none",
                                     D_CHART_FROM_DOUBLE,
                                     NULL,
                                     0u,
                                     8u));
    d_chart_fault_init(&frame.fault);
    D_TEST_EXPECT( (!d_chart_frame_is_time(&frame,
                                           "region")) &&
                   (frame.fault.code == D_CHART_FAULT_TYPE) );
    D_TEST_EXPECT( (frame.count == 3u) &&
                   (frame.rows == 8u) );
    d_chart_fault_init(&fault);
    D_TEST_EXPECT(d_chart_frame_need(&frame,
                                     "Regoin",
                                     &fault) == NULL);
    D_TEST_EXPECT( (fault.code == D_CHART_FAULT_COLUMN) &&
                   (strcmp(fault.text,
                           "there is no column 'Regoin'; there is 'region'") ==
                    0) );
    d_chart_fault_init(&fault);
    D_TEST_EXPECT(d_chart_frame_need(&frame,
                                     "price",
                                     &fault) == NULL);
    D_TEST_EXPECT(strcmp(
                      fault.text,
                      "there is no column 'price'; the first of 3 is "
                      "'region'") == 0);
    D_TEST_EXPECT(d_chart_frame_need(&frame,
                                     "price",
                                     NULL) == NULL);
    D_TEST_EXPECT( (d_chart_frame_need(&frame,
                                       "units",
                                       &fault) != NULL) &&
                   (d_chart_frame_find(&frame,
                                       NULL) == NULL) );
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_frame_order
  - those that are given are first, and the rest after them as they were
  - a row has the name it had
  - some rows of a table have its names, its types and its labels
*/
bool
d_tests_chart_frame_order(void)
{
    static const char* const ORDER[3] = { "West", "Nowhere", "East" };
    static const uint32_t    ROWS[3]  = { 7u, 0u, 7u };
    struct dj_chart_frame    frame;  // begun before they are read
    struct dj_chart_frame    taken;

    d_tests_chart_sales(&frame);
    d_chart_frame_init(&taken);
    D_TEST_EXPECT(d_chart_frame_order(&frame,
                                      "region",
                                      ORDER,
                                      3u));
    D_TEST_EXPECT(d_chart_frame_label(&frame,
                                      "units",
                                      "Units, t"));
    D_TEST_EXPECT(d_chart_frame_is_time(&frame,
                                        "year"));

    const struct dj_chart_column* region = d_chart_frame_find(&frame,
                                                              "region");

    D_TEST_REQUIRE(region != NULL);
    D_TEST_EXPECT(d_chart_column_count(region) == 5u);
    D_TEST_EXPECT( (strcmp(d_chart_column_name(region,
                                               0u),
                           "West") == 0) &&
                   (strcmp(d_chart_column_name(region,
                                               1u),
                           "Nowhere") == 0) );
    D_TEST_EXPECT( (strcmp(d_chart_column_name(region,
                                               3u),
                           "North") == 0) &&
                   (strcmp(d_chart_column_name(region,
                                               4u),
                           "South") == 0) );
    D_TEST_EXPECT( (region->codes[0] == 3u)  &&
                   (region->codes[3] == 0u)  &&
                   (strcmp(d_tests_chart_name(&frame,
                                              "region",
                                              5u),
                           "South") == 0) );
    D_TEST_REQUIRE(d_chart_frame_take(&taken,
                                      &frame,
                                      ROWS,
                                      3u));
    D_TEST_EXPECT( (taken.rows == 3u) &&
                   (taken.count == 3u) );
    D_TEST_EXPECT( (d_tests_chart_number(&taken,
                                         "units",
                                         0u) == 110.0)  &&
                   (d_tests_chart_number(&taken,
                                         "units",
                                         1u) == 120.0)  &&
                   (d_tests_chart_number(&taken,
                                         "units",
                                         2u) == 110.0) );
    D_TEST_EXPECT( (d_tests_chart_number(&taken,
                                         "region",
                                         0u) == 0.0) &&
                   (d_chart_frame_find(&taken,
                                       "year")->type == D_CHART_TIME) );
    D_TEST_EXPECT(strcmp(d_chart_frame_find(&taken,
                                            "units")->label,
                         "Units, t") == 0);
    d_chart_frame_release(&taken);
    d_chart_frame_release(&frame);

    return true;
}

/*
d_tests_chart_frame_groups
  - groups are in the order of their names, numbers from the least, and what is
    missing last
  - rows of a group are in the order they had
  - a row knows its group
  - no columns are one group, and no rows none
*/
bool
d_tests_chart_frame_groups(void)
{
    static const char* const BY[2] = { "region", "year" };
    struct dj_chart_frame    frame;  // begun before they are read
    struct dj_chart_groups   groups;
    double*                  numbers;

    d_tests_chart_sales(&frame);
    d_chart_groups_init(&groups);
    D_TEST_REQUIRE(d_chart_groups_make(&groups,
                                       &frame,
                                       BY,
                                       1u,
                                       NULL));
    D_TEST_EXPECT( (groups.count == 4u) &&
                   (d_chart_groups_size(&groups,
                                        2u) == 2u) );
    D_TEST_EXPECT( (d_chart_groups_rows(&groups,
                                        2u)[0] == 2u)  &&
                   (d_chart_groups_rows(&groups,
                                        2u)[1] == 6u)  &&
                   (groups.of[6] == 2u) );
    D_TEST_REQUIRE(d_chart_groups_make(&groups,
                                       &frame,
                                       BY,
                                       2u,
                                       NULL));
    D_TEST_EXPECT( (groups.count == 8u)    &&
                   (groups.rows[1] == 4u)  &&
                   (groups.rows[2] == 1u) );
    D_TEST_REQUIRE(d_chart_groups_make(&groups,
                                       &frame,
                                       NULL,
                                       0u,
                                       NULL));
    D_TEST_EXPECT( (groups.count == 1u) &&
                   (d_chart_groups_size(&groups,
                                        0u) == 8u) );
    numbers = d_chart_frame_numbers(&frame,
                                    "some",
                                    D_CHART_NUMBER,
                                    8u);
    D_TEST_REQUIRE(numbers != NULL);
    numbers[1] = 5.0;
    numbers[3] = -5.0;
    numbers[6] = 5.0;

    static const char* const SOME[1] = { "some" };

    D_TEST_REQUIRE(d_chart_groups_make(&groups,
                                       &frame,
                                       SOME,
                                       1u,
                                       NULL));
    D_TEST_EXPECT( (groups.count == 3u) &&
                   (d_chart_groups_rows(&groups,
                                        0u)[0] == 3u) );
    D_TEST_EXPECT( (d_chart_groups_size(&groups,
                                        1u) == 2u)  &&
                   (d_chart_groups_size(&groups,
                                        2u) == 5u)  &&
                   (groups.of[7] == 2u) );

    struct dj_chart_fault fault;  // begun before it is read

    d_chart_fault_init(&fault);
    D_TEST_EXPECT(!d_chart_groups_make(&groups,
                                       &frame,
                                       BY,
                                       D_CHART_GROUPS_BY + 1u,
                                       &fault));
    D_TEST_EXPECT( (fault.code == D_CHART_FAULT_ASK) &&
                   (groups.count == 0u) );
    d_chart_frame_release(&frame);
    d_chart_groups_release(&groups);
    D_TEST_REQUIRE(d_chart_groups_make(&groups,
                                       &frame,
                                       NULL,
                                       0u,
                                       NULL));
    D_TEST_EXPECT(groups.count == 0u);
    d_chart_groups_release(&groups);

    return true;
}
