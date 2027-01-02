/*******************************************************************************
* djinterp [container]                                 byte_array_tests_jagged.c
*
*   Unit tests for byte_array.h jagged array builder macros.
*   Tests D_BYTE_ARRAY_JAGGED and D_BYTE_ARRAY_JAGGED_EX macros for building
*   jagged (variable-length rows) byte arrays.
*
*   NOTE: These tests are skipped on MSVC due to preprocessor incompatibility.
*   The JAGGED macros use a GCC/Clang-specific trick for row iteration that
*   MSVC does not support.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/array/byte_array_tests_jagged.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.04
*                                                            revised: 2026.12.30
*******************************************************************************/

// entire file is skipped on MSVC - check BEFORE includes
#if !defined(_MSC_VER)

// djinterp
#include "./byte_array_tests.h"  // d_tests_byte_array_jagged_basic
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/array/byte_array.h"  // D_BYTE_ARRAY_JAGGED
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


/*
d_tests_byte_array_jagged_basic
  Tests basic D_BYTE_ARRAY_JAGGED macro functionality.
  Tests the following:
  - Creates jagged array with row count prefix
  - Each row has its own length prefix
  - Layout: [nrows:1][row0_len:1][row0_data...][row1_len:1]...
*/
bool
d_tests_byte_array_jagged_basic(
    struct dj_test_suite* _suite
)
{
    // 2 rows: row0 has 3 elements, row1 has 2 elements
    uint8_t arr[] = D_BYTE_ARRAY_JAGGED(1,
                                        (1, 2, 3),
                                        (4, 5));

    d_test_suite_test(_suite,
                      "byte_array_jagged_basic");

    bool result = true;

    // test 1: total size = 1 (nrows) + 1 (row0_len) + 3 (row0_data) +
    //                       1 (row1_len) + 2 (row1_data) = 8
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "byte_array_jagged_basic_size",
                  sizeof(arr) == 8,
                  "D_BYTE_ARRAY_JAGGED(2 rows) should have correct size");

    // test 2: row count stored first
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_basic_nrows",
                               arr[0] == 2,
                               "D_BYTE_ARRAY_JAGGED row count should be 2");

    // test 3: first row length
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "byte_array_jagged_basic_row0_len",
                         arr[1] == 3,
                         "D_BYTE_ARRAY_JAGGED first row length should be 3");

    // test 4: first row data
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_basic_row0_data",
                               ( (arr[2] == 1)  &&
                                 (arr[3] == 2)  &&
                                 (arr[4] == 3) ),
                               "D_BYTE_ARRAY_JAGGED first row data correct");

    // test 5: second row length
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "byte_array_jagged_basic_row1_len",
                         arr[5] == 2,
                         "D_BYTE_ARRAY_JAGGED second row length should be 2");

    // test 6: second row data
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_basic_row1_data",
                               ( (arr[6] == 4) &&
                                 (arr[7] == 5) ),
                               "D_BYTE_ARRAY_JAGGED second row data correct");

    return result;
}

/*
d_tests_byte_array_jagged_layout
  Tests D_BYTE_ARRAY_JAGGED layout with various configurations.
  Tests the following:
  - Multiple rows with different lengths
  - 1-byte elements
*/
bool
d_tests_byte_array_jagged_layout(
    struct dj_test_suite* _suite
)
{
    // 2 rows with 2 elements each
    uint8_t arr1[] = D_BYTE_ARRAY_JAGGED(1,
                                         (0xAA, 0xBB),
                                         (0xCC, 0xDD));
    // 3 rows with varying lengths (at least 2 elements each)
    uint8_t arr2[] = D_BYTE_ARRAY_JAGGED(1,
                                         (1, 2),
                                         (3, 4, 5),
                                         (6, 7, 8, 9));
    // 2 rows with 1-byte elements
    uint8_t arr3[] = D_BYTE_ARRAY_JAGGED(1,
                                         (0x12, 0x34, 0x56),
                                         (0xAB, 0xCD));

    d_test_suite_test(_suite,
                      "byte_array_jagged_layout");

    bool result = true;

    // test 1: two row jagged
    // size = 1 (nrows) + (1 + 2) + (1 + 2) = 7
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_two_row_size",
                               sizeof(arr1) == 7,
                               "D_BYTE_ARRAY_JAGGED two row size correct");

    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_two_row_nrows",
                               arr1[0] == 2,
                               "D_BYTE_ARRAY_JAGGED two rows: nrows=2");

    result &=
        D_TEST_CHECK_MSG(_suite,
                         "byte_array_jagged_two_row_row0",
                         ( (arr1[1] == 2)     &&
                           (arr1[2] == 0xAA)  &&
                           (arr1[3] == 0xBB) ),
                         "D_BYTE_ARRAY_JAGGED row0: len=2, data={0xAA,0xBB}");

    result &=
        D_TEST_CHECK_MSG(_suite,
                         "byte_array_jagged_two_row_row1",
                         ( (arr1[4] == 2)     &&
                           (arr1[5] == 0xCC)  &&
                           (arr1[6] == 0xDD) ),
                         "D_BYTE_ARRAY_JAGGED row1: len=2, data={0xCC,0xDD}");

    // test 2: three rows with varying lengths
    // size = 1 + (1+2) + (1+3) + (1+4) = 13
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_three_size",
                               sizeof(arr2) == 13,
                               "D_BYTE_ARRAY_JAGGED 3 rows size correct");

    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_three_nrows",
                               arr2[0] == 3,
                               "D_BYTE_ARRAY_JAGGED 3 rows: nrows=3");

    // row 0: len=2, data={1, 2}
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_three_row0",
                               ( (arr2[1] == 2)  &&
                                 (arr2[2] == 1)  &&
                                 (arr2[3] == 2) ),
                               "D_BYTE_ARRAY_JAGGED row0: len=2, data={1,2}");

    // row 1: len=3, data={3, 4, 5}
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_three_row1",
                               ( (arr2[4] == 3)  &&
                                 (arr2[5] == 3)  &&
                                 (arr2[6] == 4)  &&
                                 (arr2[7] == 5) ),
                               "D_BYTE_ARRAY_JAGGED row1: len=3, data={3,4,5}");

    // row 2: len=4, data={6, 7, 8, 9}
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "byte_array_jagged_three_row2",
                         ( (arr2[8] == 4)   &&
                           (arr2[9] == 6)   &&
                           (arr2[10] == 7)  &&
                           (arr2[11] == 8)  &&
                           (arr2[12] == 9) ),
                         "D_BYTE_ARRAY_JAGGED row2: len=4, data={6,7,8,9}");

    // test 3: 1-byte elements
    // size = 1 + (1 + 3) + (1 + 2) = 8
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "byte_array_jagged_1byte_size",
                         sizeof(arr3) == 8,
                         "D_BYTE_ARRAY_JAGGED 1-byte elements size correct");

    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_1byte_nrows",
                               arr3[0] == 2,
                               "D_BYTE_ARRAY_JAGGED 1-byte: nrows=2");

    // row 0: len=3
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_1byte_row0_len",
                               arr3[1] == 3,
                               "D_BYTE_ARRAY_JAGGED 1-byte row0: len=3");

    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_1byte_row0_data",
                               ( (arr3[2] == 0x12)  &&
                                 (arr3[3] == 0x34)  &&
                                 (arr3[4] == 0x56) ),
                               "D_BYTE_ARRAY_JAGGED 1-byte row0 data correct");

    // row 1: len=2
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_1byte_row1",
                               ( (arr3[5] == 2)     &&
                                 (arr3[6] == 0xAB)  &&
                                 (arr3[7] == 0xCD) ),
                               "D_BYTE_ARRAY_JAGGED 1-byte row1 correct");

    return result;
}

/*
d_tests_byte_array_jagged_ex
  Tests the D_BYTE_ARRAY_JAGGED_EX macro with explicit sizes.
  Tests the following:
  - Custom row count size
  - Custom row length size
  - Custom element size
*/
bool
d_tests_byte_array_jagged_ex(
    struct dj_test_suite* _suite
)
{
    // row_count_size=2, len_count_size=2, element_size=1
    uint8_t arr1[] = D_BYTE_ARRAY_JAGGED_EX(2,
                                            2,
                                            1,
                                            (1, 2, 3),
                                            (4, 5));
    // row_count_size=1, len_count_size=2, element_size=1
    uint8_t arr2[] = D_BYTE_ARRAY_JAGGED_EX(1,
                                            2,
                                            1,
                                            (0x12, 0x34),
                                            (0xAB, 0xCD, 0xEF));
    // row_count_size=4, len_count_size=1, element_size=1
    uint8_t arr3[] = D_BYTE_ARRAY_JAGGED_EX(4,
                                            1,
                                            1,
                                            (0xAA, 0xBB),
                                            (0xCC, 0xDD));

    d_test_suite_test(_suite,
                      "byte_array_jagged_ex");

    bool result = true;

    // test 1: 2-byte row count, 2-byte row lengths
    // size = 2 (nrows) + (2 + 3*1) + (2 + 2*1) = 2 + 5 + 4 = 11
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_2_2_1_size",
                               sizeof(arr1) == 11,
                               "D_BYTE_ARRAY_JAGGED_EX(2,2,1) size correct");

    // row count = 2 as 2-byte: {0x02, 0x00}
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_2byte_nrows",
                               ( (arr1[0] == D_TESTS_LE_BE(0x02,
                                                           0x00)) &&
                                 (arr1[1] == D_TESTS_LE_BE(0x00,
                                                           0x02)) ),
                               "D_BYTE_ARRAY_JAGGED_EX row count as 2-byte");

    // row 0 length = 3 as 2-byte: {0x03, 0x00}
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_2byte_row0_len",
                               ( (arr1[2] == D_TESTS_LE_BE(0x03,
                                                           0x00)) &&
                                 (arr1[3] == D_TESTS_LE_BE(0x00,
                                                           0x03)) ),
                               "D_BYTE_ARRAY_JAGGED_EX row0 length as 2-byte");

    // row 0 data at offset 4
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_row0_data",
                               ( (arr1[4] == 1)  &&
                                 (arr1[5] == 2)  &&
                                 (arr1[6] == 3) ),
                               "D_BYTE_ARRAY_JAGGED_EX row0 data correct");

    // row 1 length = 2 as 2-byte: {0x02, 0x00} at offset 7
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_2byte_row1_len",
                               ( (arr1[7] == D_TESTS_LE_BE(0x02,
                                                           0x00)) &&
                                 (arr1[8] == D_TESTS_LE_BE(0x00,
                                                           0x02)) ),
                               "D_BYTE_ARRAY_JAGGED_EX row1 length as 2-byte");

    // row 1 data at offset 9
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_row1_data",
                               ( (arr1[9] == 4) &&
                                 (arr1[10] == 5) ),
                               "D_BYTE_ARRAY_JAGGED_EX row1 data correct");

    // test 2: 1-byte row count, 2-byte row lengths, 1-byte elements
    // size = 1 + (2 + 2*1) + (2 + 3*1) = 1 + 4 + 5 = 10
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_1_2_1_size",
                               sizeof(arr2) == 10,
                               "D_BYTE_ARRAY_JAGGED_EX(1,2,1) size correct");

    // row count = 2 as 1-byte
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_1byte_nrows",
                               arr2[0] == 0x02,
                               "D_BYTE_ARRAY_JAGGED_EX row count as 1-byte");

    // row 0 length = 2 as 2-byte: {0x02, 0x00} at offset 1
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_row0_len_2byte",
                               ( (arr2[1] == D_TESTS_LE_BE(0x02,
                                                           0x00)) &&
                                 (arr2[2] == D_TESTS_LE_BE(0x00,
                                                           0x02)) ),
                               "D_BYTE_ARRAY_JAGGED_EX row0 length as 2-byte");

    // row 0 elements: {0x12, 0x34} at offset 3
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_row0_1byte_elem",
                               ( (arr2[3] == 0x12) &&
                                 (arr2[4] == 0x34) ),
                               "D_BYTE_ARRAY_JAGGED_EX row0 1-byte elements");

    // row 1 length = 3 as 2-byte: {0x03, 0x00} at offset 5
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_row1_len_2byte",
                               ( (arr2[5] == D_TESTS_LE_BE(0x03,
                                                           0x00)) &&
                                 (arr2[6] == D_TESTS_LE_BE(0x00,
                                                           0x03)) ),
                               "D_BYTE_ARRAY_JAGGED_EX row1 length as 2-byte");

    // test 3: 4-byte row count
    // size = 4 + (1 + 2) + (1 + 2) = 10
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_4_1_1_size",
                               sizeof(arr3) == 10,
                               "D_BYTE_ARRAY_JAGGED_EX(4,1,1) size correct");

    // row count = 2 as 4-byte: {0x02, 0x00, 0x00, 0x00}
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_4byte_nrows",
                               ( (arr3[0] == D_TESTS_LE_BE(0x02,
                                                           0x00))  &&
                                 (arr3[1] == 0x00)                 &&
                                 (arr3[2] == 0x00)                 &&
                                 (arr3[3] == D_TESTS_LE_BE(0x00,
                                                           0x02)) ),
                               "D_BYTE_ARRAY_JAGGED_EX row count as 4-byte");

    // row 0 length = 2 as 1-byte at offset 4
    result &=
        D_TEST_CHECK_MSG(_suite,
                         "byte_array_jagged_ex_1byte_len_offset",
                         arr3[4] == 0x02,
                         "D_BYTE_ARRAY_JAGGED_EX row length at correct offset");

    // row 0 data at offset 5
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_row0_data",
                               ( (arr3[5] == 0xAA) &&
                                 (arr3[6] == 0xBB) ),
                               "D_BYTE_ARRAY_JAGGED_EX row0 data correct");

    // row 1 length = 2 as 1-byte at offset 7
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_row1_len",
                               arr3[7] == 0x02,
                               "D_BYTE_ARRAY_JAGGED_EX row1 length correct");

    // row 1 data at offset 8
    result &= D_TEST_CHECK_MSG(_suite,
                               "byte_array_jagged_ex_row1_data",
                               ( (arr3[8] == 0xCC) &&
                                 (arr3[9] == 0xDD) ),
                               "D_BYTE_ARRAY_JAGGED_EX row1 data correct");

    return result;
}

/*
d_tests_byte_array_jagged_all
  Aggregation function that runs all jagged array builder tests.
*/
bool
d_tests_byte_array_jagged_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "byte_array_jagged_all");

    bool result = true;

    result &= d_tests_byte_array_jagged_basic(_suite);
    result &= d_tests_byte_array_jagged_layout(_suite);
    result &= d_tests_byte_array_jagged_ex(_suite);

    return result;
}


#endif  // !_MSC_VER
