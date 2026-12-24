/*******************************************************************************
* djinterp [test.output]                    test_report_runner_tests_documents.c
*
* The documents block of test_report_runner_tests.h: the C suites' options
* that choose a document, the builder's calls that set them, and the
* documents finish writes, loose, compressed and in a container, each named
* on the console between the assessment and the last tally.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/output/test_report_runner_tests_documents.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.23
*******************************************************************************/

#include "./test_report_runner_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // FILE, fread, remove
#include <string.h>  // memcmp, memcpy, strcmp, strlen, strstr
// djinterp
#include "../../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_open_stream
#include "../../../../../../inc/djinterp/c/util/compress/compress_common.h"  // d_codec_is_available
#include "../../../../../../inc/djinterp/c/util/document/document_format.h"  // D_DOC_FORMAT_*
#include "../../../../../../inc/djinterp/modules/test/c/output/test_packaging.h"  // d_test_report_packaging_init


//==============================================================================
// 1.  HELPERS
//==============================================================================

/*
d_internal_tests_report_runner_doc_head
  Whether the file at `_path` starts with `_head`; at most 16 bytes.
*/
static bool
d_internal_tests_report_runner_doc_head(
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

/*
d_internal_tests_report_runner_doc_run
  Records a run of two modules, each of one passing unit, into a builder
with its console caught.
*/
static bool
d_internal_tests_report_runner_doc_run(
    struct d_tests_report_capture* _capture,
    struct dj_test_report_builder* _builder
)
{
    // the builder, its console caught
    if (!d_tests_report_capture_open(_capture,
                                     _builder))
    {
        return false;
    }

    (void)d_test_report_builder_set_title(_builder,
                                          "nightly");
    (void)d_test_report_builder_module(_builder,
                                       "alpha",
                                       NULL);
    d_test_report_builder_unit(_builder,
                               "one",
                               true);
    (void)d_test_report_builder_module(_builder,
                                       "beta",
                                       NULL);
    d_test_report_builder_unit(_builder,
                               "two",
                               true);

    return true;
}

/*
d_internal_tests_report_runner_doc_between
  Whether `_line` is in the console, after the assessment and before the
last tally.
*/
static bool
d_internal_tests_report_runner_doc_between(
    const char* _console,
    const char* _line
)
{
    const char* line       = strstr(_console,
                                    _line);
    const char* assessment = strstr(_console,
                                    "OVERALL ASSESSMENT:");
    const char* tally      = strstr(_console,
                                    "passed: ");

    return ( (line != NULL)        &&
             (assessment != NULL)  &&
             (tally != NULL)       &&
             (assessment < line)   &&
             (line < tally) );
}


//==============================================================================
// 2.  TESTS
//==============================================================================

/*
d_tests_test_report_runner_document_options
  The C suites' options start with the text document (none written), one
for the whole run and no path; --document takes each format's name, in
enum dj_doc_format's order as d_doc_format_name gives them, --split its two
words and --output-file a path; a bad word, or no path, is refused.
*/
bool
d_tests_test_report_runner_document_options(void)
{
    struct dj_test_suite_options o;
    char                         arg[64];
    char*                        argv[3];
    int32_t                      f = 0;

    d_test_suite_options_init(&o);
    D_TEST_REQUIRE(o.document == (int)D_DOC_FORMAT_TEXT);
    D_TEST_REQUIRE(o.split == D_TEST_SUITE_SPLIT_WHOLE_RUN);
    D_TEST_REQUIRE(o.output_file == NULL);

    argv[0] = (char*)"runner";
    argv[2] = NULL;

    // every format by its name
    for (f = 0; f < (int32_t)D_DOC_FORMAT_COUNT; ++f)
    {
        const char*  name = d_doc_format_name(f);
        const size_t n    = strlen(name);

        D_TEST_REQUIRE(n < 40u);
        memcpy(arg,
               "--document=",
               11u);
        memcpy(arg + 11,
               name,
               n + 1u);
        argv[1] = arg;
        D_TEST_REQUIRE(d_test_suite_options_parse(&o,
                                                  2,
                                                  argv) == 0);
        D_TEST_REQUIRE(o.document == (int)f);
    }

    // the split's words, and a path
    argv[1] = (char*)"--split=per-module";
    D_TEST_REQUIRE(d_test_suite_options_parse(&o,
                                              2,
                                              argv) == 0);
    D_TEST_REQUIRE(o.split == D_TEST_SUITE_SPLIT_PER_MODULE);
    argv[1] = (char*)"--split=whole-run";
    D_TEST_REQUIRE(d_test_suite_options_parse(&o,
                                              2,
                                              argv) == 0);
    D_TEST_REQUIRE(o.split == D_TEST_SUITE_SPLIT_WHOLE_RUN);
    argv[1] = (char*)"--output-file=out/nightly.pdf";
    D_TEST_REQUIRE(d_test_suite_options_parse(&o,
                                              2,
                                              argv) == 0);
    D_TEST_REQUIRE(strcmp(o.output_file,
                          "out/nightly.pdf") == 0);

    // refused
    argv[1] = (char*)"--document=docx";
    D_TEST_REQUIRE(d_test_suite_options_parse(&o,
                                              2,
                                              argv) == -1);
    argv[1] = (char*)"--split=module";
    D_TEST_REQUIRE(d_test_suite_options_parse(&o,
                                              2,
                                              argv) == -1);
    argv[1] = (char*)"--output-file=";
    D_TEST_REQUIRE(d_test_suite_options_parse(&o,
                                              2,
                                              argv) == -1);

    return true;
}

/*
d_tests_test_report_runner_document_setters
  Each call sets what it says: the PDF and its path, any document, the
split, the path, the pattern (copied), the packaging (copied, or DTest's
defaults); free keeps the options and the packaging and drops the
pattern. NULL builders are ignored.
*/
bool
d_tests_test_report_runner_document_setters(void)
{
    struct dj_test_report_builder b;
    struct dj_output_config       packed = d_test_report_packaging_init();
    char                          pattern[16];

    d_test_report_builder_init(&b);

    // the packaging starts as DTest's
    D_TEST_REQUIRE(b.packaging.pack == packed.pack);
    D_TEST_REQUIRE(strcmp(b.packaging.archive_name,
                          "report") == 0);

    d_test_report_builder_use_pdf(&b,
                                  "a.pdf");
    D_TEST_REQUIRE(b.options.document == (int)D_DOC_FORMAT_PDF);
    D_TEST_REQUIRE(strcmp(b.options.output_file,
                          "a.pdf") == 0);
    d_test_report_builder_use_pdf(&b,
                                  NULL);
    D_TEST_REQUIRE(strcmp(b.options.output_file,
                          "a.pdf") == 0);
    d_test_report_builder_set_document(&b,
                                       (int)D_DOC_FORMAT_HTML);
    D_TEST_REQUIRE(b.options.document == (int)D_DOC_FORMAT_HTML);
    d_test_report_builder_set_output_file(&b,
                                          NULL);
    D_TEST_REQUIRE(b.options.output_file == NULL);
    d_test_report_builder_set_split(&b,
                                    D_TEST_SUITE_SPLIT_PER_MODULE);
    D_TEST_REQUIRE(b.options.split == D_TEST_SUITE_SPLIT_PER_MODULE);

    // the pattern is copied
    memcpy(pattern,
           "{module}.{ext}",
           15u);
    D_TEST_REQUIRE(d_test_report_builder_set_file_name_pattern(&b,
                                                               pattern));
    pattern[0] = 'X';
    D_TEST_REQUIRE(strcmp(d_test_report_text(&b.file_name_pattern),
                          "{module}.{ext}") == 0);

    // the packaging is copied
    packed.pack  = (int32_t)D_PACK_MODE_ARCHIVE;
    packed.codec = D_CODEC_ID_STORE;
    d_test_report_builder_set_packaging(&b,
                                        &packed);
    D_TEST_REQUIRE(b.packaging.pack == (int32_t)D_PACK_MODE_ARCHIVE);
    D_TEST_REQUIRE(b.packaging.codec == D_CODEC_ID_STORE);

    // free keeps the options and the packaging, and drops the pattern
    d_test_report_builder_free(&b);
    D_TEST_REQUIRE(b.options.document == (int)D_DOC_FORMAT_HTML);
    D_TEST_REQUIRE(b.options.split == D_TEST_SUITE_SPLIT_PER_MODULE);
    D_TEST_REQUIRE(b.packaging.pack == (int32_t)D_PACK_MODE_ARCHIVE);
    D_TEST_REQUIRE(b.file_name_pattern.size == 0u);

    // no packaging: DTest's
    d_test_report_builder_set_packaging(&b,
                                        NULL);
    D_TEST_REQUIRE(b.packaging.pack == d_test_report_packaging_init().pack);
    D_TEST_REQUIRE(d_test_report_builder_set_file_name_pattern(&b,
                                                               NULL));

    // NULL builders
    d_test_report_builder_use_pdf(NULL,
                                  "a.pdf");
    d_test_report_builder_set_document(NULL,
                                       0);
    d_test_report_builder_set_output_file(NULL,
                                          NULL);
    d_test_report_builder_set_split(NULL,
                                    0);
    d_test_report_builder_set_packaging(NULL,
                                        NULL);
    D_TEST_REQUIRE(!d_test_report_builder_set_file_name_pattern(NULL,
                                                                "x"));

    d_test_report_builder_free(&b);

    return true;
}

/*
d_tests_test_report_runner_document_loose
  A PDF of the whole run at the chosen path; one a module, named by the
pattern; each named on the console after the assessment. A document other
than PDF writes nothing and says nothing; a PDF that cannot be written, or
a split of a run with no module, says none was.
*/
bool
d_tests_test_report_runner_document_loose(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;

    // the whole run
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_run(&cap,
                                                          &b));
    d_test_report_builder_use_pdf(&b,
                                  "dtest_rr_doc_whole.pdf");
    D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 0);
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_between(
                       d_tests_report_capture_text(&cap),
                       "\nwrote report: dtest_rr_doc_whole.pdf\n"));
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_head(
                       "dtest_rr_doc_whole.pdf",
                       "%PDF-"));
    (void)remove("dtest_rr_doc_whole.pdf");
    d_tests_report_capture_close(&cap,
                                 &b);

    // one a module, by the pattern
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_run(&cap,
                                                          &b));
    d_test_report_builder_use_pdf(&b,
                                  NULL);
    d_test_report_builder_set_split(&b,
                                    D_TEST_SUITE_SPLIT_PER_MODULE);
    D_TEST_REQUIRE(d_test_report_builder_set_file_name_pattern(
                       &b,
                       "dtest_rr_doc_{index}_{module}.{ext}"));
    D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 0);
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_between(
                       d_tests_report_capture_text(&cap),
                       "\nwrote report: dtest_rr_doc_0_alpha.pdf\n"
                       "\nwrote report: dtest_rr_doc_1_beta.pdf\n"));
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_head(
                       "dtest_rr_doc_0_alpha.pdf",
                       "%PDF-"));
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_head(
                       "dtest_rr_doc_1_beta.pdf",
                       "%PDF-"));
    (void)remove("dtest_rr_doc_0_alpha.pdf");
    (void)remove("dtest_rr_doc_1_beta.pdf");
    d_tests_report_capture_close(&cap,
                                 &b);

    // another format: nothing, and nothing said
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_run(&cap,
                                                          &b));
    d_test_report_builder_set_document(&b,
                                       (int)D_DOC_FORMAT_HTML);
    D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 0);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "report") == NULL);
    d_tests_report_capture_close(&cap,
                                 &b);

    // a path that cannot be written
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_run(&cap,
                                                          &b));
    d_test_report_builder_use_pdf(&b,
                                  "dtest_rr_no_such_dir/a.pdf");
    D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 0);
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_between(
                       d_tests_report_capture_text(&cap),
                       "\n(report document was not written)\n"));
    d_tests_report_capture_close(&cap,
                                 &b);

    // a split run with no module
    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));
    d_test_report_builder_use_pdf(&b,
                                  NULL);
    d_test_report_builder_set_split(&b,
                                    D_TEST_SUITE_SPLIT_PER_MODULE);
    (void)d_test_report_builder_finish(&b);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "\n(report document was not written)\n") != NULL);
    d_tests_report_capture_close(&cap,
                                 &b);

    return true;
}

/*
d_tests_test_report_runner_document_packed
  In a container, one file at the chosen path, or "report" and the format's
extension, each entry a document, and none for no document; compressed,
each document beside where it would have gone, with the codec's suffix;
each named on the console.
*/
bool
d_tests_test_report_runner_document_packed(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;
    struct dj_output_config       packed = d_test_report_packaging_init();

    // a container at the chosen path
    packed.pack   = (int32_t)D_PACK_MODE_ARCHIVE;
    packed.format = D_FORMAT_ID_ZIP;
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_run(&cap,
                                                          &b));
    d_test_report_builder_set_packaging(&b,
                                        &packed);
    d_test_report_builder_use_pdf(&b,
                                  "dtest_rr_doc_box.zip");
    D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 0);
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_between(
                       d_tests_report_capture_text(&cap),
                       "\nwrote report: dtest_rr_doc_box.zip\n"));
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_head(
                       "dtest_rr_doc_box.zip",
                       "PK"));
    (void)remove("dtest_rr_doc_box.zip");
    d_tests_report_capture_close(&cap,
                                 &b);

    // a container named for the report, of one document a module
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_run(&cap,
                                                          &b));
    d_test_report_builder_set_packaging(&b,
                                        &packed);
    d_test_report_builder_use_pdf(&b,
                                  NULL);
    d_test_report_builder_set_split(&b,
                                    D_TEST_SUITE_SPLIT_PER_MODULE);
    D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 0);
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_between(
                       d_tests_report_capture_text(&cap),
                       "\nwrote report: report.zip\n"));
    D_TEST_REQUIRE(d_internal_tests_report_runner_doc_head("report.zip",
                                                           "PK"));
    (void)remove("report.zip");
    d_tests_report_capture_close(&cap,
                                 &b);

    // a container of nothing is not written: a split run with no module
    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));
    d_test_report_builder_set_packaging(&b,
                                        &packed);
    d_test_report_builder_use_pdf(&b,
                                  NULL);
    d_test_report_builder_set_split(&b,
                                    D_TEST_SUITE_SPLIT_PER_MODULE);
    (void)d_test_report_builder_finish(&b);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "\n(report document was not written)\n") != NULL);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "wrote report") == NULL);
    d_tests_report_capture_close(&cap,
                                 &b);

    // compressed, each with the codec's suffix, where the build has the codec
    if (d_codec_is_available(D_CODEC_ID_GZIP))
    {
        packed.pack  = (int32_t)D_PACK_MODE_COMPRESS;
        packed.codec = D_CODEC_ID_GZIP;
        D_TEST_REQUIRE(d_internal_tests_report_runner_doc_run(&cap,
                                                              &b));
        d_test_report_builder_set_packaging(&b,
                                            &packed);
        d_test_report_builder_use_pdf(&b,
                                      "dtest_rr_doc_squeezed.pdf");
        D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 0);
        D_TEST_REQUIRE(d_internal_tests_report_runner_doc_between(
                           d_tests_report_capture_text(&cap),
                           "\nwrote report: dtest_rr_doc_squeezed.pdf.gz\n"));
        D_TEST_REQUIRE(d_internal_tests_report_runner_doc_head(
                           "dtest_rr_doc_squeezed.pdf.gz",
                           "\x1f\x8b"));
        (void)remove("dtest_rr_doc_squeezed.pdf.gz");
        d_tests_report_capture_close(&cap,
                                     &b);
    }

    return true;
}
