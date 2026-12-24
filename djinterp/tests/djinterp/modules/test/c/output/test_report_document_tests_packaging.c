/*******************************************************************************
* djinterp [test.output]                  test_report_document_tests_packaging.c
*
* The packaging block of test_report_document_tests.h: DTest's defaults, the
* bundle a run's documents make, and the emitters, to a buffer and to disk.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/output/test_report_document_tests_packaging.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_report_document_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // FILE, fread, remove
#include <string.h>  // memcmp, strcmp
// djinterp
#include "../../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_open_stream
#include "../../../../../../inc/djinterp/c/util/document/document_format.h"  // D_DOC_FORMAT_*
#include "../../../../../../inc/djinterp/modules/test/config/c/cfg_test_output.h"  // D_INTERNAL_TEST_OUTPUT_*


//==============================================================================
// 1.  HELPERS
//==============================================================================

/*
d_internal_tests_report_doc_produce
  A producer of a fixed text, the context's.
*/
static int32_t
d_internal_tests_report_doc_produce(
    void*             _context,
    struct dj_string* _out
)
{
    return d_string_append_cstr(_out,
                                (const char*)_context) ? 1 : 0;
}

/*
d_internal_tests_report_doc_file_is
  Whether the file at `_path` holds exactly `_text`.
*/
static bool
d_internal_tests_report_doc_file_is(
    const char* _path,
    const char* _text
)
{
    char   buffer[256];
    FILE*  file = d_file_open_stream(_path,
                                     "rb");
    size_t n    = 0;

    // no such file
    if (file == NULL)
    {
        return false;
    }

    n = fread(buffer,
              1u,
              sizeof(buffer),
              file);

    (void)d_file_close_stream(file);

    return ( (n == strlen(_text)) &&
             (memcmp(buffer,
                     _text,
                     n) == 0) );
}

/*
d_internal_tests_report_doc_file_head
  Whether the file at `_path` starts with `_head`; at most 16 bytes.
*/
static bool
d_internal_tests_report_doc_file_head(
    const char* _path,
    const char* _head
)
{
    char   buffer[16];
    FILE*  file = d_file_open_stream(_path,
                                     "rb");
    size_t n    = 0;

    // no such file
    if (file == NULL)
    {
        return false;
    }

    n = fread(buffer,
              1u,
              strlen(_head),
              file);

    (void)d_file_close_stream(file);

    return ( (n == strlen(_head)) &&
             (memcmp(buffer,
                     _head,
                     n) == 0) );
}


//==============================================================================
// 2.  TESTS
//==============================================================================

/*
d_tests_test_report_document_packaging_defaults
  DTest's packaging is the library's configuration with DTest's knobs over
it, and its container is named "report"; the knobs at their defaults leave
the archive's own tuning alone.
*/
bool
d_tests_test_report_document_packaging_defaults(void)
{
    const struct dj_output_config dtest   = d_test_report_packaging_init();
    const struct dj_output_config library = d_output_config_init();

    D_TEST_REQUIRE(dtest.pack == (int32_t)D_INTERNAL_TEST_OUTPUT_PACK);
    D_TEST_REQUIRE((int)dtest.codec == (int)D_INTERNAL_TEST_OUTPUT_CODEC);
    D_TEST_REQUIRE((int)dtest.format ==
                   (int)D_INTERNAL_TEST_OUTPUT_FORMAT_ID);
    D_TEST_REQUIRE(strcmp(dtest.archive_name,
                          "report") == 0);

    // the knobs, left alone, follow the library's
    D_TEST_REQUIRE(dtest.pack == library.pack);
    D_TEST_REQUIRE(dtest.codec == library.codec);
    D_TEST_REQUIRE(dtest.format == library.format);
    D_TEST_REQUIRE(dtest.archive_options.store_only ==
                   library.archive_options.store_only);
    D_TEST_REQUIRE(dtest.archive_options.level ==
                   library.archive_options.level);

    return true;
}

/*
d_tests_test_report_document_bundle
  Each document goes in under the documents' name and its format's
extension; an empty set makes an empty bundle; a set promised but absent,
or a document with no producer, is refused.
*/
bool
d_tests_test_report_document_bundle(void)
{
    struct dj_test_report_document_source docs[2];
    struct dj_doc_bundle                  bundle;

    docs[0].format  = (int32_t)D_DOC_FORMAT_PDF;
    docs[0].produce = &d_internal_tests_report_doc_produce;
    docs[0].context = (void*)"pdf bytes";
    docs[1].format  = (int32_t)D_DOC_FORMAT_HTML;
    docs[1].produce = &d_internal_tests_report_doc_produce;
    docs[1].context = (void*)"html bytes";

    D_TEST_REQUIRE(d_test_report_bundle("nightly",
                                        docs,
                                        2u,
                                        &bundle));
    D_TEST_REQUIRE(bundle.count == 2u);
    D_TEST_REQUIRE(strcmp(bundle.items[0].name,
                          "nightly") == 0);
    D_TEST_REQUIRE(strcmp(bundle.items[0].ext,
                          ".pdf") == 0);
    D_TEST_REQUIRE(strcmp(bundle.items[1].ext,
                          ".html") == 0);
    d_doc_bundle_free(&bundle);

    // nothing
    D_TEST_REQUIRE(d_test_report_bundle("nightly",
                                        NULL,
                                        0u,
                                        &bundle));
    D_TEST_REQUIRE(bundle.count == 0u);
    d_doc_bundle_free(&bundle);

    // refused
    D_TEST_REQUIRE(!d_test_report_bundle("nightly",
                                         NULL,
                                         1u,
                                         &bundle));
    d_doc_bundle_free(&bundle);
    docs[1].produce = NULL;
    D_TEST_REQUIRE(!d_test_report_bundle("nightly",
                                         docs,
                                         2u,
                                         &bundle));
    d_doc_bundle_free(&bundle);
    D_TEST_REQUIRE(!d_test_report_bundle("nightly",
                                         docs,
                                         1u,
                                         NULL));

    return true;
}

/*
d_tests_test_report_document_emit
  Loose, the buffer holds each document's bytes in turn, and disk a file a
document, each numbered by the packaging's own naming; stored by the store
codec, the bytes are the same; in a ZIP container, one payload of a ZIP,
and on disk one file named for the documents. NULL is refused.
*/
bool
d_tests_test_report_document_emit(void)
{
    struct dj_test_report_document_source docs[2];
    struct dj_string                      out = { 0u, NULL, 0u };

    docs[0].format  = (int32_t)D_DOC_FORMAT_PDF;
    docs[0].produce = &d_internal_tests_report_doc_produce;
    docs[0].context = (void*)"one";
    docs[1].format  = (int32_t)D_DOC_FORMAT_TEXT;
    docs[1].produce = &d_internal_tests_report_doc_produce;
    docs[1].context = (void*)"two";

    // loose
    D_TEST_REQUIRE(d_test_report_emit_to_buffer("dtest_doc_emit",
                                                docs,
                                                2u,
                                                (int32_t)D_PACK_MODE_NONE,
                                                D_CODEC_ID_GZIP,
                                                D_FORMAT_ID_ZIP,
                                                &out));
    D_TEST_REQUIRE(strcmp(d_test_report_text(&out),
                          "onetwo") == 0);

    // compressed by the codec that stores
    d_string_clear(&out);
    D_TEST_REQUIRE(d_test_report_emit_to_buffer("dtest_doc_emit",
                                                docs,
                                                1u,
                                                (int32_t)D_PACK_MODE_COMPRESS,
                                                D_CODEC_ID_STORE,
                                                D_FORMAT_ID_ZIP,
                                                &out));
    D_TEST_REQUIRE(strcmp(d_test_report_text(&out),
                          "one") == 0);

    // in a container
    d_string_clear(&out);
    D_TEST_REQUIRE(d_test_report_emit_to_buffer("dtest_doc_emit",
                                                docs,
                                                2u,
                                                (int32_t)D_PACK_MODE_ARCHIVE,
                                                D_CODEC_ID_GZIP,
                                                D_FORMAT_ID_ZIP,
                                                &out));
    D_TEST_REQUIRE(out.size > 4u);
    D_TEST_REQUIRE(memcmp(out.text,
                          "PK",
                          2u) == 0);

    // to disk, a file a document
    D_TEST_REQUIRE(d_test_report_emit_to_disk("dtest_doc_emit",
                                              docs,
                                              2u,
                                              (int32_t)D_PACK_MODE_NONE,
                                              D_CODEC_ID_GZIP,
                                              D_FORMAT_ID_ZIP,
                                              NULL,
                                              NULL));
    D_TEST_REQUIRE(d_internal_tests_report_doc_file_is("dtest_doc_emit_0.pdf",
                                                       "one"));
    D_TEST_REQUIRE(d_internal_tests_report_doc_file_is("dtest_doc_emit_1.txt",
                                                       "two"));
    (void)remove("dtest_doc_emit_0.pdf");
    (void)remove("dtest_doc_emit_1.txt");

    // to disk, one container named for the documents
    D_TEST_REQUIRE(d_test_report_emit_to_disk("dtest_doc_box",
                                              docs,
                                              2u,
                                              (int32_t)D_PACK_MODE_ARCHIVE,
                                              D_CODEC_ID_GZIP,
                                              D_FORMAT_ID_ZIP,
                                              NULL,
                                              NULL));
    D_TEST_REQUIRE(d_internal_tests_report_doc_file_head("dtest_doc_box.zip",
                                                         "PK"));
    (void)remove("dtest_doc_box.zip");

    // NULL
    D_TEST_REQUIRE(!d_test_report_emit_to_buffer("dtest_doc_emit",
                                                 docs,
                                                 2u,
                                                 (int32_t)D_PACK_MODE_NONE,
                                                 D_CODEC_ID_GZIP,
                                                 D_FORMAT_ID_ZIP,
                                                 NULL));

    d_string_free_contents(&out);

    return true;
}
