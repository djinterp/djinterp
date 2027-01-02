/*******************************************************************************
* djinterp [test.archive]                                   test_archive_tests.h
*
* The suite of DTest's C archive helpers, test_archive.h: making, finding and
* counting entries, their payloads, the sniffers over containers the kernel
* wrote, and the round trip.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/archive/test_archive_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Entries
    2.  Formats
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_ARCHIVE_TESTS_H
#define DJINTERP_TESTS_C_TEST_ARCHIVE_TESTS_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../../inc/djinterp/c/util/archive/archive_detect.h"        // the probes
#include "../../../../../../inc/djinterp/modules/test/c/archive/test_archive.h"  // the helpers


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Entries
//------------------------------------------------------------------------------
bool
d_tests_test_archive_making(void);

bool
d_tests_test_archive_names(void);

bool
d_tests_test_archive_finding(void);

bool
d_tests_test_archive_payloads(void);

// 1.2    Formats
//------------------------------------------------------------------------------
bool
d_tests_test_archive_zip_probes(void);

bool
d_tests_test_archive_tar_probes(void);

bool
d_tests_test_archive_gzip_probe(void);

bool
d_tests_test_archive_roundtrips(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_test_archive_entry_rows
//   constant: the entries block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_archive_entry_rows[] =
{
    { "d_tests_test_archive_making",
      "an entry with every field, and the file, text and directory forms",
      d_tests_test_archive_making, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_archive_names",
      "one trailing '/' aside, and no more",
      d_tests_test_archive_names, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_archive_finding",
      "find, has, and the counts of files and directories",
      d_tests_test_archive_finding, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_archive_payloads",
      "a file's bytes, and whether a set came back whole",
      d_tests_test_archive_payloads, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_archive_format_rows
//   constant: the formats block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_archive_format_rows[] =
{
    { "d_tests_test_archive_zip_probes",
      "a zip's directory, its count and its methods; a cut one is no zip",
      d_tests_test_archive_zip_probes, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_archive_tar_probes",
      "the ustar magic and the two zero blocks; a cut tar is not ended",
      d_tests_test_archive_tar_probes, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_archive_gzip_probe",
      "the gzip framing on a gzip the kernel wrote",
      d_tests_test_archive_gzip_probe, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_archive_roundtrips",
      "zip and tar keep every file; no record and a bad format refused",
      d_tests_test_archive_roundtrips, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_archive_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_test_archive_blocks[] =
{
    { "entries",
      "making, finding and counting entries, and their payloads",
      dj_internal_tests_test_archive_entry_rows,
      sizeof(dj_internal_tests_test_archive_entry_rows) /
          sizeof(dj_internal_tests_test_archive_entry_rows[0]) },
    { "formats",
      "the sniffers and the round trip",
      dj_internal_tests_test_archive_format_rows,
      sizeof(dj_internal_tests_test_archive_format_rows) /
          sizeof(dj_internal_tests_test_archive_format_rows[0]) }
};

// dj_internal_tests_test_archive_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_test_archive_module =
{
    "test_archive",
    "modules/test/c/archive: DTest's C archive helpers",
    dj_internal_tests_test_archive_blocks,
    sizeof(dj_internal_tests_test_archive_blocks) /
        sizeof(dj_internal_tests_test_archive_blocks[0])
};

// d_tests_test_archive_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_archive_spec(void)
{
    return &dj_internal_tests_test_archive_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_ARCHIVE_TESTS_H
