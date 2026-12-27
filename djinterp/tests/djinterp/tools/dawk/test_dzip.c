/*******************************************************************************
* djinterp [tools]                                                   test_dzip.c
*
* Exercises `dzip.h`.
*   The archive below was written by Python's zipfile over zlib, so reading it
* is reading what another implementation wrote: a stored entry, and DEFLATE
* streams of all three block types - fixed codes, dynamic codes, and stored
* blocks - with an empty entry besides. Saving is checked by reading back
* what was saved, and by keeping every entry not replaced byte for byte.
*
*   test_dzip [directory]    the directory holds the files the test writes
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/dawk/test_dzip.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dzip.h"  // corresponding header
// std
#include <stdio.h>   // printf, fopen, fwrite, snprintf
#include <stdlib.h>  // free
#include <string.h>  // memcmp, strcmp, strlen, strstr


static int dj_internal_checks = 0;
static int dj_internal_failed = 0;

/**
 * @brief Counts one check, and names it when it fails.
 *
 * @param[in] _condition  whether the check held.
 * @param[in] _what       what is checked, as a failure names it.
 */
static
void
d_tests_check(
    bool        _condition,
    const char* _what
)
{
    dj_internal_checks++;

    // a failed check is named, so a green run says what it checked
    if (!_condition)
    {
        dj_internal_failed++;
        printf("  FAIL  %s\n",
               _what);
    }

    return;
}

// the archive, as Python wrote it: stored.txt, fixed.xml, dynamic.xml,
// level0.bin and empty, in that order
static const unsigned char dj_internal_archive[] =
{
    0x50, 0x4b, 0x03, 0x04, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60,
    0x50, 0x5d, 0x3c, 0x42, 0x55, 0x0f, 0x10, 0x00, 0x00, 0x00, 0x10, 0x00,
    0x00, 0x00, 0x0a, 0x00, 0x00, 0x00, 0x73, 0x74, 0x6f, 0x72, 0x65, 0x64,
    0x2e, 0x74, 0x78, 0x74, 0x73, 0x74, 0x6f, 0x72, 0x65, 0x64, 0x20, 0x61,
    0x73, 0x20, 0x69, 0x74, 0x20, 0x69, 0x73, 0x0a, 0x50, 0x4b, 0x03, 0x04,
    0x14, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x60, 0x50, 0x5d, 0x08, 0x03,
    0x5c, 0xef, 0x16, 0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x09, 0x00,
    0x00, 0x00, 0x66, 0x69, 0x78, 0x65, 0x64, 0x2e, 0x78, 0x6d, 0x6c, 0xb3,
    0x29, 0xce, 0x49, 0x51, 0xc8, 0x4b, 0xcc, 0x4d, 0xb5, 0x55, 0x72, 0xcb,
    0xac, 0x48, 0x4d, 0x51, 0xd2, 0xb7, 0xe3, 0x02, 0x00, 0x50, 0x4b, 0x03,
    0x04, 0x14, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x60, 0x50, 0x5d, 0x71,
    0xad, 0x62, 0xa6, 0x6e, 0x00, 0x00, 0x00, 0x9e, 0x02, 0x00, 0x00, 0x0b,
    0x00, 0x00, 0x00, 0x64, 0x79, 0x6e, 0x61, 0x6d, 0x69, 0x63, 0x2e, 0x78,
    0x6d, 0x6c, 0x65, 0xd1, 0xbb, 0x09, 0x80, 0x50, 0x00, 0x43, 0xd1, 0xde,
    0x29, 0xc4, 0x05, 0x34, 0x89, 0x5f, 0x50, 0x77, 0x11, 0xb4, 0xb0, 0x70,
    0xff, 0x56, 0xb0, 0x11, 0xee, 0x2b, 0x6f, 0x77, 0x48, 0xd6, 0xe7, 0x3a,
    0xef, 0xa3, 0xbe, 0xcf, 0xad, 0xe9, 0x9a, 0x76, 0xaf, 0xd6, 0xbf, 0x85,
    0x36, 0x3a, 0xe8, 0x1e, 0x3d, 0xa0, 0x47, 0xf4, 0x84, 0x9e, 0xd1, 0x0b,
    0x3d, 0x05, 0x90, 0x42, 0x91, 0x28, 0x1a, 0x45, 0xa4, 0xa8, 0x14, 0x99,
    0xa2, 0x53, 0x84, 0x8a, 0x52, 0x53, 0xea, 0x62, 0x4b, 0x4a, 0x4d, 0xa9,
    0x29, 0x35, 0xa5, 0xa6, 0xd4, 0x94, 0x9a, 0x52, 0x53, 0x1a, 0x4a, 0x43,
    0x69, 0x8a, 0xdb, 0x29, 0x0d, 0xa5, 0xa1, 0x34, 0x94, 0x86, 0xd2, 0x50,
    0x9a, 0x4f, 0xfa, 0x02, 0x50, 0x4b, 0x03, 0x04, 0x14, 0x00, 0x00, 0x00,
    0x08, 0x00, 0x00, 0x60, 0x50, 0x5d, 0x76, 0x35, 0x61, 0x1c, 0x05, 0x02,
    0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x0a, 0x00, 0x00, 0x00, 0x6c, 0x65,
    0x76, 0x65, 0x6c, 0x30, 0x2e, 0x62, 0x69, 0x6e, 0x01, 0x00, 0x02, 0xff,
    0xfd, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a,
    0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16,
    0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22,
    0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e,
    0x2f, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a,
    0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46,
    0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f, 0x50, 0x51, 0x52,
    0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e,
    0x5f, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a,
    0x6b, 0x6c, 0x6d, 0x6e, 0x6f, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76,
    0x77, 0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f, 0x80, 0x81, 0x82,
    0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e,
    0x8f, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a,
    0x9b, 0x9c, 0x9d, 0x9e, 0x9f, 0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6,
    0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf, 0xb0, 0xb1, 0xb2,
    0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xbb, 0xbc, 0xbd, 0xbe,
    0xbf, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca,
    0xcb, 0xcc, 0xcd, 0xce, 0xcf, 0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6,
    0xd7, 0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd, 0xde, 0xdf, 0xe0, 0xe1, 0xe2,
    0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xeb, 0xec, 0xed, 0xee,
    0xef, 0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa,
    0xfb, 0xfc, 0xfd, 0xfe, 0xff, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06,
    0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12,
    0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e,
    0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a,
    0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36,
    0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41, 0x42,
    0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e,
    0x4f, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a,
    0x5b, 0x5c, 0x5d, 0x5e, 0x5f, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66,
    0x67, 0x68, 0x69, 0x6a, 0x6b, 0x6c, 0x6d, 0x6e, 0x6f, 0x70, 0x71, 0x72,
    0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d, 0x7e,
    0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a,
    0x8b, 0x8c, 0x8d, 0x8e, 0x8f, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96,
    0x97, 0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e, 0x9f, 0xa0, 0xa1, 0xa2,
    0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae,
    0xaf, 0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba,
    0xbb, 0xbc, 0xbd, 0xbe, 0xbf, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6,
    0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf, 0xd0, 0xd1, 0xd2,
    0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd, 0xde,
    0xdf, 0xe0, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea,
    0xeb, 0xec, 0xed, 0xee, 0xef, 0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6,
    0xf7, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff, 0x50, 0x4b, 0x03,
    0x04, 0x14, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x60, 0x50, 0x5d, 0x00,
    0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05,
    0x00, 0x00, 0x00, 0x65, 0x6d, 0x70, 0x74, 0x79, 0x03, 0x00, 0x50, 0x4b,
    0x01, 0x02, 0x14, 0x03, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60,
    0x50, 0x5d, 0x3c, 0x42, 0x55, 0x0f, 0x10, 0x00, 0x00, 0x00, 0x10, 0x00,
    0x00, 0x00, 0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x73, 0x74, 0x6f, 0x72,
    0x65, 0x64, 0x2e, 0x74, 0x78, 0x74, 0x50, 0x4b, 0x01, 0x02, 0x14, 0x03,
    0x14, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x60, 0x50, 0x5d, 0x08, 0x03,
    0x5c, 0xef, 0x16, 0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x09, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01,
    0x38, 0x00, 0x00, 0x00, 0x66, 0x69, 0x78, 0x65, 0x64, 0x2e, 0x78, 0x6d,
    0x6c, 0x50, 0x4b, 0x01, 0x02, 0x14, 0x03, 0x14, 0x00, 0x00, 0x00, 0x08,
    0x00, 0x00, 0x60, 0x50, 0x5d, 0x71, 0xad, 0x62, 0xa6, 0x6e, 0x00, 0x00,
    0x00, 0x9e, 0x02, 0x00, 0x00, 0x0b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x75, 0x00, 0x00, 0x00, 0x64,
    0x79, 0x6e, 0x61, 0x6d, 0x69, 0x63, 0x2e, 0x78, 0x6d, 0x6c, 0x50, 0x4b,
    0x01, 0x02, 0x14, 0x03, 0x14, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x60,
    0x50, 0x5d, 0x76, 0x35, 0x61, 0x1c, 0x05, 0x02, 0x00, 0x00, 0x00, 0x02,
    0x00, 0x00, 0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x80, 0x01, 0x0c, 0x01, 0x00, 0x00, 0x6c, 0x65, 0x76, 0x65,
    0x6c, 0x30, 0x2e, 0x62, 0x69, 0x6e, 0x50, 0x4b, 0x01, 0x02, 0x14, 0x03,
    0x14, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x60, 0x50, 0x5d, 0x00, 0x00,
    0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01,
    0x39, 0x03, 0x00, 0x00, 0x65, 0x6d, 0x70, 0x74, 0x79, 0x50, 0x4b, 0x05,
    0x06, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0x05, 0x00, 0x13, 0x01, 0x00,
    0x00, 0x5e, 0x03, 0x00, 0x00, 0x00, 0x00,
};

/**
 * @brief Writes bytes to a file.
 *
 * @param[in] _path    the path.
 * @param[in] _bytes   the bytes.
 * @param[in] _length  the length of `_bytes`, in bytes.
 * @return true when written; false otherwise.
 */
static
bool
d_tests_write(
    const char*          _path,
    const unsigned char* _bytes,
    size_t               _length
)
{
    FILE* const out = fopen(_path,
                            "wb");
    bool        ok  = (out != NULL);

    ok = ( (ok)                     &&
           (fwrite(_bytes,
                   1u,
                   _length,
                   out) == _length) );

    // a stream that fails to close has not written what it held
    if ( (out) &&
         (fclose(out) != 0) )
    {
        ok = false;
    }

    return ok;
}

/**
 * @brief Whether an entry reads as the bytes expected.
 *
 * @param[in,out] _zip     the archive.
 * @param[in]     _name    the name.
 * @param[in]     _bytes   the bytes.
 * @param[in]     _length  the length of `_bytes`, in bytes.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_entry_is(
    struct dj_zip*       _zip,
    const char*          _name,
    const unsigned char* _bytes,
    size_t               _length
)
{
    unsigned char* got    = NULL;
    size_t         length = 0;
    const bool     read   = d_zip_read(_zip,
                                       d_zip_find(_zip,
                                                  _name),
                                       &got,
                                       &length,
                                       NULL,
                                       0);
    const bool     same   = ( (read)               &&
                              (length == _length)  &&
                              ( (_length == 0)         ||
                                (memcmp(got,
                                        _bytes,
                                        _length) == 0) ) );

    free(got);

    return same;
}

/**
 * @brief Writes four bytes as an archive has them, the least first.
 *
 * @param[out] _out    receives the bytes.
 * @param[in]  _value  the value.
 */
static
void
d_tests_put32(
    unsigned char* _out,
    unsigned long  _value
)
{
    // each byte
    for (size_t at = 0; at < 4u; ++at)
    {
        _out[at] = (unsigned char)((_value >> (8u * at)) & 0xFFu);
    }

    return;
}

/**
 * @brief Whether dynamic.xml is refused once the directory claims other sizes
 *        for it.
 *
 * @param[in] _work        a directory to write in.
 * @param[in] _compressed  the compressed size to claim; 0 for its own.
 * @param[in] _size        the size to claim.
 * @return true when the entry is refused as damaged; false otherwise.
 */
static
bool
d_tests_claim_refused(
    const char*   _work,
    unsigned long _compressed,
    unsigned long _size
)
{
    char           path[512]                           = {0};
    char           why[256]                            = {0};
    unsigned char  claims[sizeof(dj_internal_archive)] = {0};
    unsigned char* got                                 = NULL;
    size_t         length                              = 0;

    memcpy(claims,
           dj_internal_archive,
           sizeof(claims));

    // the last of its names is the directory's, its sizes ahead of it
    for (size_t at = sizeof(claims) - 11u; at >= 46u; --at)
    {
        if (memcmp(&claims[at],
                   "dynamic.xml",
                   11u) == 0)
        {
            d_tests_put32(&claims[at - 22u],
                          _size);

            // its own compressed size, or another
            if (_compressed != 0ul)
            {
                d_tests_put32(&claims[at - 26u],
                              _compressed);
            }

            break;
        }
    }

    (void)snprintf(path,
                   sizeof(path),
                   "%s/claims.zip",
                   _work);

    struct dj_zip* const zip = (d_tests_write(path,
                                              claims,
                                              sizeof(claims)))
                             ? d_zip_open(path,
                                          why,
                                          sizeof(why))
                             : NULL;
    const bool refused = ( (zip)                       &&
                           (!d_zip_read(zip,
                                        d_zip_find(zip,
                                                   "dynamic.xml"),
                                        &got,
                                        &length,
                                        why,
                                        sizeof(why)))  &&
                           (strstr(why,
                                   "damaged") != NULL) );

    d_zip_free(zip);

    return refused;
}

/*
d_tests_claims
  Tests the following:
  - an entry of ZIP64's size, of more data than its file has, or of more
    than DEFLATE could make of its data, is refused with no room asked for it
  - so is a directory longer than its file
*/
static
void
d_tests_claims(
    const char* _work
)
{
    char          path[512]                           = {0};
    char          why[256]                            = {0};
    unsigned char claims[sizeof(dj_internal_archive)] = {0};

    printf("claims\n");

    d_tests_check(d_tests_claim_refused(_work,
                                        0xFFFFFFFFul,
                                        0xFFFFFFFFul),
                  "an entry of ZIP64's sizes is refused");
    d_tests_check(d_tests_claim_refused(_work,
                                        0ul,
                                        0xFFFFFFFFul),
                  "...and one of its own data and ZIP64's size");
    d_tests_check(d_tests_claim_refused(_work,
                                        0x7FFFFFFFul,
                                        1024ul),
                  "an entry of more data than its file has is refused");
    d_tests_check(d_tests_claim_refused(_work,
                                        0ul,
                                        0x7FFFFFFFul),
                  "an entry of more than DEFLATE could make is refused");

    memcpy(claims,
           dj_internal_archive,
           sizeof(claims));

    // the end record is the last 22 bytes, the directory's size 12 into it
    d_tests_put32(&claims[sizeof(claims) - 10u],
                  0x7FFFFFFFul);
    (void)snprintf(path,
                   sizeof(path),
                   "%s/claims.zip",
                   _work);
    d_tests_check( (d_tests_write(path,
                                  claims,
                                  sizeof(claims)))  &&
                   (!d_zip_open(path,
                                why,
                                sizeof(why)))       &&
                   (strstr(why,
                           "directory cannot be read") != NULL),
                  "a directory longer than its file is refused");

    return;
}

/*
d_tests_reading
  Tests the following:
  - the CRC-32 of the check string is the standard's
  - every entry of another implementation's archive reads, in its order
  - a stored entry, and fixed, dynamic and stored DEFLATE blocks, inflate
  - a damaged stream is refused, not misread
  - a file that is no archive is refused with a reason
*/
static
void
d_tests_reading(
    const char* _work
)
{
    char           path[512]     = {0};
    char           why[256]      = {0};
    unsigned char  level0[512]   = {0};
    char           dynamic[1024] = {0};
    size_t         used          = 0;

    printf("reading\n");

    d_tests_check(d_zip_crc32(0ul,
                              (const unsigned char*)"123456789",
                              9u)
                  == 0xCBF43926ul,
                  "the CRC-32 check value");

    // a stored entry's bytes count up
    for (size_t at = 0; at < sizeof(level0); ++at)
    {
        level0[at] = (unsigned char)(at & 0xFFu);
    }

    for (int at = 0; at < 40; ++at)
    {
        used += (size_t)snprintf(&dynamic[used],
                                 sizeof(dynamic) - used,
                                 "<media id=\"%d\"/>\n",
                                 at);
    }

    (void)snprintf(path,
                   sizeof(path),
                   "%s/python.zip",
                   _work);
    d_tests_check(d_tests_write(path,
                                dj_internal_archive,
                                sizeof(dj_internal_archive)),
                  "the archive is written");

    struct dj_zip* const zip = d_zip_open(path,
                                          why,
                                          sizeof(why));

    d_tests_check(zip != NULL,
                  "it opens");
    d_tests_check(d_zip_count(zip) == 5u,
                  "five entries");
    d_tests_check((d_zip_count(zip) > 2u) &&
                  (strcmp(d_zip_name(zip,
                                     2),
                          "dynamic.xml") == 0),
                  "in the order written");
    d_tests_check(d_tests_entry_is(zip,
                                   "stored.txt",
                                   (const unsigned char*)"stored as it is\n",
                                   16u),
                  "a stored entry");
    d_tests_check(d_tests_entry_is(zip,
                                   "fixed.xml",
                                   (const unsigned char*)
                                   "<sld name=\"Fixed\"/>\n",
                                   20u),
                  "fixed Huffman codes");
    d_tests_check(d_tests_entry_is(zip,
                                   "dynamic.xml",
                                   (const unsigned char*)dynamic,
                                   used),
                  "dynamic Huffman codes");
    d_tests_check(d_tests_entry_is(zip,
                                   "level0.bin",
                                   level0,
                                   sizeof(level0)),
                  "stored DEFLATE blocks");
    d_tests_check(d_tests_entry_is(zip,
                                   "empty",
                                   NULL,
                                   0),
                  "an empty entry");
    d_tests_check(d_zip_find(zip,
                             "absent") == D_ZIP_NONE,
                  "an absent name is found nowhere");
    d_zip_free(zip);

    unsigned char damaged[sizeof(dj_internal_archive)] = {0};

    memcpy(damaged,
           dj_internal_archive,
           sizeof(dj_internal_archive));

    // a byte in the middle of the dynamic stream's data is changed
    for (size_t at = 0; at + 11u < sizeof(damaged); ++at)
    {
        if (memcmp(&damaged[at],
                   "dynamic.xml",
                   11u) == 0)
        {
            damaged[at + 11u + 40u] ^= 0x5Au;
            break;
        }
    }

    (void)snprintf(path,
                   sizeof(path),
                   "%s/damaged.zip",
                   _work);

    struct dj_zip* const bad    = (d_tests_write(path,
                                                 damaged,
                                                 sizeof(damaged)))
                                ? d_zip_open(path,
                                             why,
                                             sizeof(why))
                                : NULL;
    unsigned char*       got    = NULL;
    size_t               length = 0;

    d_tests_check((bad)                       &&
                  (!d_zip_read(bad,
                               d_zip_find(bad,
                                          "dynamic.xml"),
                               &got,
                               &length,
                               why,
                               sizeof(why)))  &&
                  (strstr(why,
                          "damaged") != NULL),
                  "a damaged stream is refused");
    d_tests_check(( (bad)                   &&
                    (d_tests_entry_is(bad,
                                      "fixed.xml",
                                      (const unsigned char*)
                                      "<sld name=\"Fixed\"/>\n",
                                      20u)) ),
                  "...and the entries around it still read");
    d_zip_free(bad);

    (void)snprintf(path,
                   sizeof(path),
                   "%s/not.zip",
                   _work);
    d_tests_check(d_tests_write(path,
                                (const unsigned char*)"not a zip",
                                9u)           &&
                  (!d_zip_open(path,
                               why,
                               sizeof(why)))  &&
                  (strstr(why,
                          "not a ZIP archive") != NULL),
                  "a file that is no archive is refused");

    return;
}

/*
d_tests_saving
  Tests the following:
  - a replaced entry, and an added one, read back as given
  - every other entry reads back as it was
  - the archive's own file is not saved over
  - a new archive refuses a duplicate or empty name
*/
static
void
d_tests_saving(
    const char* _work
)
{
    char path[512]  = {0};
    char saved[512] = {0};
    char why[256]   = {0};

    printf("saving\n");

    (void)snprintf(path,
                   sizeof(path),
                   "%s/python.zip",
                   _work);
    (void)snprintf(saved,
                   sizeof(saved),
                   "%s/saved.zip",
                   _work);

    struct dj_zip* const zip = d_zip_open(path,
                                          why,
                                          sizeof(why));

    d_tests_check((zip) &&
                  (d_zip_replace(zip,
                                 d_zip_find(zip,
                                            "fixed.xml"),
                                 (const unsigned char*)"new",
                                 3u)),
                  "an entry is replaced");
    d_tests_check((zip) &&
                  (d_zip_add(zip,
                             "added.txt",
                             (const unsigned char*)"added",
                             5u)),
                  "an entry is added");
    d_tests_check((zip) &&
                  (!d_zip_add(zip,
                              "added.txt",
                              (const unsigned char*)"x",
                              1u)),
                  "a name taken is refused");
    d_tests_check(( (zip)                      &&
                    (!d_zip_save(zip,
                                 path,
                                 why,
                                 sizeof(why))) ),
                  "the archive is not saved over itself");
    d_tests_check(( (zip)                     &&
                    (d_zip_save(zip,
                                saved,
                                why,
                                sizeof(why))) ),
                  "the archive is saved elsewhere");
    d_zip_free(zip);

    struct dj_zip* const back = d_zip_open(saved,
                                           why,
                                           sizeof(why));
    struct dj_zip* const was  = d_zip_open(path,
                                           why,
                                           sizeof(why));

    d_tests_check(( (back)                    &&
                    (d_zip_count(back) == 6u) ),
                  "six entries");
    d_tests_check(d_tests_entry_is(back,
                                   "fixed.xml",
                                   (const unsigned char*)"new",
                                   3u),
                  "the replaced entry holds the new bytes");
    d_tests_check(d_tests_entry_is(back,
                                   "added.txt",
                                   (const unsigned char*)"added",
                                   5u),
                  "the added entry holds its bytes");

    bool same = ( (back) &&
                  (was) );

    // every entry not replaced reads as it did
    for (size_t at = 0;
         ( (same)                  &&
           (at < d_zip_count(was)) );
         ++at)
    {
        const char* const name   = d_zip_name(was,
                                              at);
        unsigned char*    bytes  = NULL;
        size_t            length = 0;

        if (strcmp(name,
                   "fixed.xml") != 0)
        {
            same = ( (d_zip_read(was,
                                 at,
                                 &bytes,
                                 &length,
                                 NULL,
                                 0))            &&
                     (d_tests_entry_is(back,
                                       name,
                                       bytes,
                                       length)) );
            free(bytes);
        }
    }

    d_tests_check(same,
                  "every other entry is as it was");
    d_zip_free(back);
    d_zip_free(was);

    struct dj_zip* const made = d_zip_new();

    d_tests_check((made) &&
                  (!d_zip_add(made,
                              "",
                              (const unsigned char*)"x",
                              1u)),
                  "an empty name is refused");
    d_tests_check(( (made)         &&
                    (d_zip_add(made,
                               "a/b.txt",
                               NULL,
                               0)) ),
                  "an empty entry is added");
    (void)snprintf(saved,
                   sizeof(saved),
                   "%s/made.zip",
                   _work);
    d_tests_check(( (made)                    &&
                    (d_zip_save(made,
                                saved,
                                why,
                                sizeof(why))) ),
                  "a new archive is saved");
    d_zip_free(made);

    struct dj_zip* const reread = d_zip_open(saved,
                                             why,
                                             sizeof(why));

    d_tests_check(d_tests_entry_is(reread,
                                   "a/b.txt",
                                   NULL,
                                   0),
                  "...and reads back");
    d_zip_free(reread);

    return;
}

/*
main
  Runs the checks, writing into the directory given or the current one.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    const char* const work = (_argc > 1) ? _argv[1] : ".";

    d_tests_reading(work);
    d_tests_claims(work);
    d_tests_saving(work);

    printf("\n%d checks, %d failed\n",
           dj_internal_checks,
           dj_internal_failed);

    return (dj_internal_failed == 0) ? 0 : 1;
}
