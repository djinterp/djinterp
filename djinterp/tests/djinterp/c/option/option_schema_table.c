/*******************************************************************************
* djinterp [option]                                        option_schema_table.c
*
*   What C makes of the schema C and C++ share: its set, and a static table of
* cells.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/option/option_schema_table.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./option_schema_table.h"  // corresponding header

// std
#include <string.h>  // memset


const char dj_tests_schema_title[] = "untitled";

const struct dj_option dj_tests_schema_cells[D_TESTS_SCHEMA_CELLS] =
{
    D_OPTION_CELL(D_TESTS_SCHEMA_KEY_WIDTH,
                  enum dj_tests_schema_key,
                  int32_t,
                  8u),
    D_OPTION_CELL(D_TESTS_SCHEMA_KEY_SCALE,
                  enum dj_tests_schema_key,
                  double,
                  16u),
    D_OPTION_CELL_UNARY(D_TESTS_SCHEMA_KEY_VISIBLE,
                        enum dj_tests_schema_key)
};

/*
d_tests_schema_c_set
  A view over the storage, then the schema's rows.
*/
struct dj_option_set
d_tests_schema_c_set(
    struct dj_tests_schema_storage* _storage
)
{
    memset(_storage,
           0,
           sizeof(*_storage));

    struct dj_option_set set = D_OPTION_SET_VIEW(*_storage);

    D_OPTION_SET_INIT_SCHEMA(&set,
                             D_TESTS_SCHEMA);

    return set;
}
