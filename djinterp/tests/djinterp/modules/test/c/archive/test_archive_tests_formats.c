/*******************************************************************************
* djinterp [test.archive]                           test_archive_tests_formats.c
*
* The formats block: the sniffers over containers the kernel wrote, and the
* round trip. A format the build cannot write is passed over.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/archive/test_archive_tests_formats.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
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
    struct dj_string             zip     = { 0u, NULL, 0u };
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
    D_TEST_REQUIRE(d_archive_looks_like_zip(zip.text,
                                                 zip.size));
    D_TEST_REQUIRE(d_archive_zip_find_eocd(zip.text,
                                                zip.size) ==
                   (zip.size - 22u));
    D_TEST_REQUIRE(d_archive_zip_total_entries(zip.text,
                                                    zip.size) == 3L);
    D_TEST_REQUIRE(d_archive_zip_local_methods(zip.text,
                                                    zip.size,
                                                    methods,
                                                    2u,
                                                    &count));
    D_TEST_REQUIRE(count == 3u);
    D_TEST_REQUIRE( (methods[0] == 0u) ||
                    (methods[0] == 8u) );
    D_TEST_REQUIRE(d_archive_zip_local_methods(zip.text,
                                                    zip.size,
                                                    NULL,
                                                    0u,
                                                    &count));
    D_TEST_REQUIRE(count == 3u);

    // cut before its directory's end
    D_TEST_REQUIRE(!d_archive_looks_like_zip(zip.text,
                                                  zip.size - 22u));
    D_TEST_REQUIRE(d_archive_zip_total_entries(zip.text,
                                                    zip.size - 22u) == -1L);
    D_TEST_REQUIRE(!d_archive_looks_like_gzip(zip.text,
                                                   zip.size));
    D_TEST_REQUIRE(!d_archive_looks_like_zip(NULL,
                                                  0u));

    d_string_free_contents(&zip);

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
    struct dj_string tar = { 0u, NULL, 0u };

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
    D_TEST_REQUIRE(d_archive_tar_has_ustar_magic(tar.text,
                                                      tar.size));
    D_TEST_REQUIRE(d_archive_tar_has_ustar_magic(tar.text,
                                                      300u));
    D_TEST_REQUIRE(!d_archive_tar_has_ustar_magic(tar.text,
                                                       262u));
    D_TEST_REQUIRE(d_archive_tar_is_terminated(tar.text,
                                                    tar.size));
    D_TEST_REQUIRE(!d_archive_tar_is_terminated(tar.text,
                                                     tar.size - 1024u));
    D_TEST_REQUIRE(!d_archive_tar_is_terminated(tar.text,
                                                     1000u));

    d_string_free_contents(&tar);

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
    struct dj_string gz = { 0u, NULL, 0u };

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
    D_TEST_REQUIRE(d_archive_looks_like_gzip(gz.text,
                                                  gz.size));
    D_TEST_REQUIRE(!d_archive_looks_like_zip(gz.text,
                                                  gz.size));

    d_string_free_contents(&gz);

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
