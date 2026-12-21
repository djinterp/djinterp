/*******************************************************************************
* djinterp [test.archive]                           test_archive_tests_entries.c
*
* The entries block: making entries, the names a trailing '/' aside, finding
* and counting, a file's bytes, and whether a set came back whole.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/archive/test_archive_tests_entries.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_archive_tests.h"  // corresponding header
// std
#include <string.h>  // memcmp


/*
d_tests_test_archive_making
  Every field as given, the text form's length without its NUL, and a
directory with no bytes whatever it was given.
*/
bool
d_tests_test_archive_making(void)
{
    static const unsigned char bytes[3] = { 0x00u, 0x01u, 0x02u };
    struct dj_archive_entry    e;

    e = d_test_archive_entry("x/y.bin",
                             bytes,
                             3u,
                             false,
                             0600u,
                             42);
    D_TEST_REQUIRE(e.name.length == 7u);
    D_TEST_REQUIRE(memcmp(e.name.data,
                          "x/y.bin",
                          7u) == 0);
    D_TEST_REQUIRE(e.data.data == bytes);
    D_TEST_REQUIRE(e.data.size == 3u);
    D_TEST_REQUIRE(e.is_directory == 0);
    D_TEST_REQUIRE(e.mode == 0600u);
    D_TEST_REQUIRE(e.mtime == 42);

    // a file, with the writer's mode and time
    e = d_test_archive_file_entry("f",
                                  bytes,
                                  2u);
    D_TEST_REQUIRE(e.data.size == 2u);
    D_TEST_REQUIRE(e.mode == 0u);
    D_TEST_REQUIRE(e.mtime == 0);

    // text, its NUL left out
    e = d_test_archive_text_entry("t.txt",
                                  "alpha");
    D_TEST_REQUIRE(e.data.size == 5u);
    D_TEST_REQUIRE(e.is_directory == 0);

    // a directory carries no bytes
    e = d_test_archive_dir_entry("d");
    D_TEST_REQUIRE(e.is_directory != 0);
    D_TEST_REQUIRE(e.data.data == NULL);
    D_TEST_REQUIRE(e.data.size == 0u);
    e = d_test_archive_entry("d2",
                             bytes,
                             3u,
                             true,
                             0u,
                             0);
    D_TEST_REQUIRE(e.data.size == 0u);

    return true;
}

/*
d_tests_test_archive_names
  One trailing '/' is dropped, and one only; "dir/" matches "dir" either way
round, and other names do not match.
*/
bool
d_tests_test_archive_names(void)
{
    D_TEST_REQUIRE(d_test_archive_name_length("dir/",
                                              4u) == 3u);
    D_TEST_REQUIRE(d_test_archive_name_length("dir",
                                              3u) == 3u);
    D_TEST_REQUIRE(d_test_archive_name_length("dir//",
                                              5u) == 4u);
    D_TEST_REQUIRE(d_test_archive_name_length("/",
                                              1u) == 0u);
    D_TEST_REQUIRE(d_test_archive_name_length(NULL,
                                              0u) == 0u);

    D_TEST_REQUIRE(d_test_archive_names_match("dir/",
                                              4u,
                                              "dir",
                                              3u));
    D_TEST_REQUIRE(d_test_archive_names_match("dir",
                                              3u,
                                              "dir/",
                                              4u));
    D_TEST_REQUIRE(!d_test_archive_names_match("dir",
                                               3u,
                                               "dim",
                                               3u));
    D_TEST_REQUIRE(!d_test_archive_names_match("dir",
                                               3u,
                                               "dir2",
                                               4u));
    D_TEST_REQUIRE(d_test_archive_names_match("",
                                              0u,
                                              "/",
                                              1u));

    return true;
}

/*
d_tests_test_archive_finding
  The first entry of a name, a trailing '/' aside; none for a name not there
or no entries; the files and directories counted apart.
*/
bool
d_tests_test_archive_finding(void)
{
    struct dj_archive_entry items[4];

    items[0] = d_test_archive_text_entry("a.txt",
                                         "alpha");
    items[1] = d_test_archive_dir_entry("sub/");
    items[2] = d_test_archive_text_entry("sub/b.txt",
                                         "beta");
    items[3] = d_test_archive_text_entry("a.txt",
                                         "second");

    D_TEST_REQUIRE(d_test_archive_find_entry(items,
                                             4u,
                                             "a.txt") == &items[0]);
    D_TEST_REQUIRE(d_test_archive_find_entry(items,
                                             4u,
                                             "sub") == &items[1]);
    D_TEST_REQUIRE(d_test_archive_has_entry(items,
                                            4u,
                                            "sub/b.txt"));
    D_TEST_REQUIRE(!d_test_archive_has_entry(items,
                                             4u,
                                             "c.txt"));
    D_TEST_REQUIRE(d_test_archive_find_entry(NULL,
                                             0u,
                                             "a.txt") == NULL);
    D_TEST_REQUIRE(d_test_archive_find_entry(items,
                                             4u,
                                             NULL) == NULL);

    D_TEST_REQUIRE(d_test_archive_count_files(items,
                                              4u) == 3u);
    D_TEST_REQUIRE(d_test_archive_count_dirs(items,
                                             4u) == 1u);
    D_TEST_REQUIRE(d_test_archive_count_files(NULL,
                                              0u) == 0u);
    D_TEST_REQUIRE(d_test_archive_count_dirs(NULL,
                                             9u) == 0u);

    return true;
}

/*
d_tests_test_archive_payloads
  A file's bytes, borrowed; none for a directory or a name not there. A set
is kept whole when each file has its namesake with the same bytes, order and
directories aside.
*/
bool
d_tests_test_archive_payloads(void)
{
    struct dj_archive_entry original[3];
    struct dj_archive_entry restored[3];
    const void*             data = NULL;
    size_t                  size = 0;

    original[0] = d_test_archive_text_entry("a.txt",
                                            "alpha");
    original[1] = d_test_archive_dir_entry("sub");
    original[2] = d_test_archive_text_entry("sub/b.txt",
                                            "beta");

    D_TEST_REQUIRE(d_test_archive_file_data(original,
                                            3u,
                                            "sub/b.txt",
                                            &data,
                                            &size));
    D_TEST_REQUIRE(size == 4u);
    D_TEST_REQUIRE(memcmp(data,
                          "beta",
                          4u) == 0);
    D_TEST_REQUIRE(!d_test_archive_file_data(original,
                                             3u,
                                             "sub",
                                             &data,
                                             &size));
    D_TEST_REQUIRE(!d_test_archive_file_data(original,
                                             3u,
                                             "none",
                                             NULL,
                                             NULL));

    // the same files, another order, the directory as zip writes it
    restored[0] = d_test_archive_text_entry("sub/b.txt",
                                            "beta");
    restored[1] = d_test_archive_text_entry("a.txt",
                                            "alpha");
    restored[2] = d_test_archive_dir_entry("sub/");
    D_TEST_REQUIRE(d_test_archive_files_preserved(original,
                                                  3u,
                                                  restored,
                                                  3u));

    // one byte other
    restored[1] = d_test_archive_text_entry("a.txt",
                                            "alphA");
    D_TEST_REQUIRE(!d_test_archive_files_preserved(original,
                                                   3u,
                                                   restored,
                                                   3u));

    // one missing
    D_TEST_REQUIRE(!d_test_archive_files_preserved(original,
                                                   3u,
                                                   restored,
                                                   1u));

    // a file come back as a directory
    restored[1] = d_test_archive_dir_entry("a.txt");
    D_TEST_REQUIRE(!d_test_archive_files_preserved(original,
                                                   3u,
                                                   restored,
                                                   3u));

    // nothing given back
    D_TEST_REQUIRE(!d_test_archive_files_preserved(original,
                                                   3u,
                                                   NULL,
                                                   3u));

    return true;
}
