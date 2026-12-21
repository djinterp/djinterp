/*******************************************************************************
* djinterp [utility]                                      archive_kernel_tests.h
*
* The archive kernel's suite in DTest's C face (modules/test/c/test_suite.h).
*   One entry point builds the module "archive_kernel": the staged create
* (tar.gz and ZIP through a caller's stage), tar.gz read with nothing staged,
* the pax extended headers, the tar reader's extensions and damage, the ZIP
* reader's checks, and gzip's header (a name and a time) in .gz and .tar.gz.
* The section files share the helpers declared here.
*
* TABLE OF CONTENTS
* =================
* 1.  ENTRY POINT
* 2.  SHARED HELPERS
* 3.  SECTIONS
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/archive/archive_kernel_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ENTRY POINT
    -----------
2.  SHARED HELPERS
    --------------
3.  SECTIONS
    --------
*/

#ifndef DJINTERP_TESTS_C_UTIL_ARCHIVE_KERNEL_TESTS_H
#define DJINTERP_TESTS_C_UTIL_ARCHIVE_KERNEL_TESTS_H 1
// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../../../../../inc/djinterp/c/util/archive/archive.h"  // dj_format_id


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ENTRY POINT
//==============================================================================

/**
 * @brief Builds and runs the module "archive_kernel" in a suite.
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void
d_tests_archive_kernel_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 2.  SHARED HELPERS
//==============================================================================

// D_TESTS_AK_CHECK
//   macro: one check: counts it, and prints the expression, file and line on
// failure.
#define D_TESTS_AK_CHECK(expr)                                                 \
    d_tests_ak_check(((expr) ? 1 : 0),                                         \
                     #expr,                                                    \
                     __FILE__,                                                 \
                     __LINE__)

/**
 * @brief Records one check against the open test.
 *
 * @param[in] _passed      non-zero when the check passed.
 * @param[in] _expression  the check's text, as the macro wrote it.
 * @param[in] _file        the file the macro is in.
 * @param[in] _line        its line.
 */
void
d_tests_ak_check(
    int         _passed,
    const char* _expression,
    const char* _file,
    int         _line
);

/**
 * @brief Opens a group's test, with its descriptor.
 *
 * @param[in] _name        the test's name.
 * @param[in] _descriptor  what the test covers.
 */
void
d_tests_ak_open(
    const char* _name,
    const char* _descriptor
);

/**
 * @brief A span over a NUL-terminated string.
 *
 * @param[in] _s  the string.
 * @return the span.
 */
struct dj_pack_text
d_tests_ak_text(
    const char* _s
);

/**
 * @brief A file member with a fixed timestamp, so archives are comparable.
 *
 * @param[in] _name  its name, NUL-terminated.
 * @param[in] _data  its bytes.
 * @param[in] _size  how many.
 * @return the member, borrowing its name and bytes.
 */
struct dj_archive_entry
d_tests_ak_file(
    const char* _name,
    const void* _data,
    size_t      _size
);

/**
 * @brief Writes a valid ustar header by hand, for archives the kernel's writer
 *        would not make: GNU long names, global headers, damage.
 *
 * @note Mode 0644, owner 0, mtime 0; the checksum is the unsigned sum with its
 *       field as spaces.
 *
 * @param[out] _block  the 512-byte block.
 * @param[in]  _name   the member's name.
 * @param[in]  _size   its size.
 * @param[in]  _type   the type flag.
 */
void
d_tests_ak_tar_header(
    unsigned char* _block,
    const char*    _name,
    size_t         _size,
    char           _type
);

/**
 * @brief Creates a container through the staged call, with a stage of the size
 *        d_archive_stage_size reports: measure, then write.
 *
 * @param[in]  _format      the format.
 * @param[in]  _entries     the members.
 * @param[in]  _count       how many.
 * @param[in]  _options     the tuning; NULL for the defaults.
 * @param[out] _out_size    receives the container's size.
 * @param[out] _out_status  receives the status.
 * @return the container, which the caller frees; NULL on failure.
 */
unsigned char*
d_tests_ak_create(
    enum dj_format_id                _format,
    const struct dj_archive_entry*   _entries,
    size_t                           _count,
    const struct dj_archive_options* _options,
    size_t*                          _out_size,
    enum dj_pack_status*             _out_status
);

/**
 * @brief Measures and extracts a container.
 *
 * @param[in]  _format       the format.
 * @param[in]  _in           the container's bytes.
 * @param[in]  _in_size      how many.
 * @param[out] _out_entries  receives the entries, one block with the arena they
 *                           point into, freed by freeing it.
 * @param[out] _out_layout   receives the layout.
 * @param[out] _out_status   receives the status.
 * @return 1 when the extraction succeeded, else 0.
 */
int
d_tests_ak_read(
    enum dj_format_id         _format,
    const void*               _in,
    size_t                    _in_size,
    struct dj_archive_entry** _out_entries,
    struct dj_archive_layout* _out_layout,
    enum dj_pack_status*      _out_status
);

/**
 * @brief Whether a member of a name holds exactly some bytes.
 *
 * @param[in] _entries   the members.
 * @param[in] _count     how many.
 * @param[in] _name      the name.
 * @param[in] _name_len  its length.
 * @param[in] _data      the bytes.
 * @param[in] _size      how many.
 * @return 1 if one does, else 0.
 */
int
d_tests_ak_has(
    const struct dj_archive_entry* _entries,
    size_t                         _count,
    const char*                    _name,
    size_t                         _name_len,
    const void*                    _data,
    size_t                         _size
);

/**
 * @brief Whether this build has the gzip codec both ways, as gz and tar.gz
 *        need.
 *
 * @return 1 if it has, else 0.
 */
int
d_tests_ak_has_gzip(void);

/**
 * @brief Whether the gzip codec is here for the checks that follow.
 *
 * @param[in] _part  the part to note as not run without it; NULL skips the open
 *                   test.
 * @return 1 if it is, else 0.
 */
int
d_tests_ak_need_gzip(
    const char* _part
);


//==============================================================================
// 3.  SECTIONS
//==============================================================================

/**
 * @brief Tests the section: the staged create, and tar.gz's read path.
 */
void
d_tests_ak_staged(void);

/**
 * @brief Tests the section: pax extended headers in the writer.
 */
void
d_tests_ak_pax(void);

/**
 * @brief Tests the section: the tar reader on hand-built archives.
 */
void
d_tests_ak_reader(void);

/**
 * @brief Tests the section: the ZIP reader's checks and the writer's limits.
 */
void
d_tests_ak_zip(void);

/**
 * @brief Tests the section: gzip's header, in the codec and in the archive
 *        kernel.
 */
void
d_tests_ak_gzip(void);

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_UTIL_ARCHIVE_KERNEL_TESTS_H
