/*******************************************************************************
* djinterp [c][test.archive]                        test_archive_tests_formats.c
*
* The formats block: the sniffers over containers the kernel wrote, and the
* round trip. A format the build cannot write is passed over.
*
*
* path:      /tests/djinterp/modules/test/c/archive/test_archive_tests_formats.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.11
*******************************************************************************/

#include "./test_archive_tests.h"  // corresponding header
// std
#include <stdlib.h>  // malloc, free


/*
d_tests_test_archive_zip_probes
  A zip of three members: a zip, its directory found, three claimed and
three local headers walked (counted past a small array); cut before its
directory, it is no zip and claims nothing.
*/
bool
d_tests_test_archive_zip_probes(void)
{
    struct dj_archive_entry      items[3];
    struct dj_test_archive_bytes zip     = D_TEST_ARCHIVE_BYTES_INIT;
    unsigned int                 methods[2];
    size_t                       count   = 0;

    // no zip in this build
    if (d_format_is_writable(D_FORMAT_ID_ZIP) == 0)
    {
        return true;
    }

    items[0] = d_test_archive_text_entry("a.txt",
                                         "alpha alpha alpha alpha");
    items[1] = d_test_archive_dir_entry("sub");
    items[2] = d_test_archive_text_entry("sub/b.txt",
                                         "beta");

    D_TEST_REQUIRE(d_test_archive_write(D_FORMAT_ID_ZIP,
                                        items,
                                        3u,
                                        NULL,
                                        &zip) == D_PACK_STATUS_OK);
    D_TEST_REQUIRE(d_test_archive_looks_like_zip(zip.data,
                                                 zip.size));
    D_TEST_REQUIRE(d_test_archive_zip_find_eocd(zip.data,
                                                zip.size) ==
                   (zip.size - 22u));
    D_TEST_REQUIRE(d_test_archive_zip_total_entries(zip.data,
                                                    zip.size) == 3L);
    D_TEST_REQUIRE(d_test_archive_zip_local_methods(zip.data,
                                                    zip.size,
                                                    methods,
                                                    2u,
                                                    &count));
    D_TEST_REQUIRE(count == 3u);
    D_TEST_REQUIRE( (methods[0] == 0u) ||
                    (methods[0] == 8u) );
    D_TEST_REQUIRE(d_test_archive_zip_local_methods(zip.data,
                                                    zip.size,
                                                    NULL,
                                                    0u,
                                                    &count));
    D_TEST_REQUIRE(count == 3u);

    // cut before its directory's end
    D_TEST_REQUIRE(!d_test_archive_looks_like_zip(zip.data,
                                                  zip.size - 22u));
    D_TEST_REQUIRE(d_test_archive_zip_total_entries(zip.data,
                                                    zip.size - 22u) == -1L);
    D_TEST_REQUIRE(!d_test_archive_looks_like_gzip(zip.data,
                                                   zip.size));
    D_TEST_REQUIRE(!d_test_archive_looks_like_zip(NULL,
                                                  0u));

    free(zip.data);

    return true;
}

/*
d_tests_test_archive_tar_probes
  A tar the kernel wrote carries the ustar magic and ends with two zero
blocks; cut by a block, it does not end so.
*/
bool
d_tests_test_archive_tar_probes(void)
{
    struct dj_archive_entry      item;
    struct dj_test_archive_bytes tar = D_TEST_ARCHIVE_BYTES_INIT;

    // no tar in this build
    if (d_format_is_writable(D_FORMAT_ID_TAR) == 0)
    {
        return true;
    }

    item = d_test_archive_text_entry("a.txt",
                                     "alpha");
    D_TEST_REQUIRE(d_test_archive_write(D_FORMAT_ID_TAR,
                                        &item,
                                        1u,
                                        NULL,
                                        &tar) == D_PACK_STATUS_OK);
    D_TEST_REQUIRE(d_test_archive_tar_has_ustar_magic(tar.data,
                                                      tar.size));
    D_TEST_REQUIRE(d_test_archive_tar_has_ustar_magic(tar.data,
                                                      300u));
    D_TEST_REQUIRE(!d_test_archive_tar_has_ustar_magic(tar.data,
                                                       262u));
    D_TEST_REQUIRE(d_test_archive_tar_is_terminated(tar.data,
                                                    tar.size));
    D_TEST_REQUIRE(!d_test_archive_tar_is_terminated(tar.data,
                                                     tar.size - 1024u));
    D_TEST_REQUIRE(!d_test_archive_tar_is_terminated(tar.data,
                                                     1000u));

    free(tar.data);

    return true;
}

/*
d_tests_test_archive_gzip_probe
  A gzip the kernel wrote carries the gzip framing, and is no zip.
*/
bool
d_tests_test_archive_gzip_probe(void)
{
    struct dj_archive_entry      item;
    struct dj_test_archive_bytes gz = D_TEST_ARCHIVE_BYTES_INIT;

    // no gzip in this build
    if (d_format_is_writable(D_FORMAT_ID_GZ) == 0)
    {
        return true;
    }

    item = d_test_archive_text_entry("a.txt",
                                     "alpha");
    D_TEST_REQUIRE(d_test_archive_write(D_FORMAT_ID_GZ,
                                        &item,
                                        1u,
                                        NULL,
                                        &gz) == D_PACK_STATUS_OK);
    D_TEST_REQUIRE(d_test_archive_looks_like_gzip(gz.data,
                                                  gz.size));
    D_TEST_REQUIRE(!d_test_archive_looks_like_zip(gz.data,
                                                  gz.size));

    free(gz.data);

    return true;
}

/*
d_tests_test_archive_roundtrips
  Zip and tar each keep every file of a set holding a directory and a file
with NULs; the extraction is given back; no record, and a format that cannot
be written, are refused.
*/
bool
d_tests_test_archive_roundtrips(void)
{
    static const unsigned char       nuls[5] = { 0x00u, 0x41u, 0x00u, 0x42u,
                                                 0x00u };
    struct dj_archive_entry          items[3];
    struct dj_test_archive_extracted out     = D_TEST_ARCHIVE_EXTRACTED_INIT;
    static const enum dj_format_id   formats[2] = { D_FORMAT_ID_ZIP,
                                                    D_FORMAT_ID_TAR };
    size_t                           i       = 0;

    items[0] = d_test_archive_text_entry("a.txt",
                                         "alpha");
    items[1] = d_test_archive_dir_entry("sub");
    items[2] = d_test_archive_file_entry("sub/n.bin",
                                         nuls,
                                         sizeof(nuls));

    // each format that carries names
    for (i = 0; i < 2u; ++i)
    {
        // not in this build
        if (d_format_is_writable(formats[i]) == 0)
        {
            continue;
        }

        D_TEST_REQUIRE(d_test_archive_roundtrip(formats[i],
                                                items,
                                                3u,
                                                NULL,
                                                &out) == D_PACK_STATUS_OK);
        D_TEST_REQUIRE(d_test_archive_count_files(out.entries,
                                                  out.count) == 2u);
        D_TEST_REQUIRE(d_test_archive_has_entry(out.entries,
                                                out.count,
                                                "sub"));
        D_TEST_REQUIRE(d_test_archive_files_preserved(items,
                                                      3u,
                                                      out.entries,
                                                      out.count));
        d_test_archive_extracted_free(&out);
        D_TEST_REQUIRE(out.entries == NULL);
        D_TEST_REQUIRE(out.count == 0u);
        D_TEST_REQUIRE(d_test_archive_roundtrip_preserves_files(formats[i],
                                                                items,
                                                                3u,
                                                                NULL));
    }

    // no record; a rar, which nothing writes
    D_TEST_REQUIRE(d_test_archive_roundtrip(D_FORMAT_ID_ZIP,
                                            items,
                                            3u,
                                            NULL,
                                            NULL) ==
                   D_PACK_STATUS_INVALID_ARGUMENT);
    D_TEST_REQUIRE(!d_test_archive_roundtrip_preserves_files(D_FORMAT_ID_RAR,
                                                             items,
                                                             3u,
                                                             NULL));
    d_test_archive_extracted_free(NULL);

    return true;
}
