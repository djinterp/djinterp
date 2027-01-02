/*******************************************************************************
* djinterp [test]                                    test_suite_tests_fixtures.c
*
* The shared fixtures of test_suite.h's suite: quiet inner suites and their
* reports read back.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_fixtures.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.05
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // FILE, tmpfile(_s), fopen(_s), fread, snprintf
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // strstr


// D_TESTS_TEST_SUITE_PID
//   macro: the process's id where a run's tests can run in worker processes
// (test_jobs.h): forks, or the program run again, as on Windows; 0
// elsewhere.
#if D_TEST_SUITE_HAS_JOBS
    #if defined(_WIN32)
        // windows
        #include <process.h>  // _getpid

        #define D_TESTS_TEST_SUITE_PID() ((long)_getpid())
    #else
        // posix
        #include <unistd.h>  // getpid

        #define D_TESTS_TEST_SUITE_PID() ((long)getpid())
    #endif  // _WIN32
#endif  // D_TEST_SUITE_HAS_JOBS

#ifndef D_TESTS_TEST_SUITE_PID
    #define D_TESTS_TEST_SUITE_PID() 0L
#endif  // D_TESTS_TEST_SUITE_PID

// D_TESTS_TEST_SUITE_SCRATCH_DIR
//   constant: where the tests write their scratch files: the leaf's output
// directory when the build gives one, else the working directory.
#if defined(D_TEST_OUTPUT_DIR)
    #define D_TESTS_TEST_SUITE_SCRATCH_DIR D_TEST_OUTPUT_DIR
#else
    #define D_TESTS_TEST_SUITE_SCRATCH_DIR "."
#endif  // D_TEST_OUTPUT_DIR

/*
d_tests_test_suite_scratch
  The C library's own temporary file, so the suite's tests lean on nothing
else of djinterp. Microsoft's runtime is given tmpfile_s: it deprecates
tmpfile (C4996), which /sdl makes an error.
*/
FILE*
d_tests_test_suite_scratch(void)
{
#if defined(_MSC_VER)
    FILE* stream = NULL;

    // tmpfile_s answers with the reason; the stream is NULL on failure
    if (tmpfile_s(&stream) != 0)
    {
        return NULL;
    }

    return stream;
#else
    return tmpfile();
#endif  // _MSC_VER
}

#if D_TEST_SUITE_HAS_JOB_THREADS
// dj_internal_tests_test_suite_here
//   variable: a byte each thread has of its own, whose address keeps apart
// the scratch names of tests in worker threads beside each other.
static D_THREAD_LOCAL char dj_internal_tests_test_suite_here = 0;
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

/*
d_tests_test_suite_path
  Where a run's tests can run in worker processes, two tests that write a
file of the same name may run at once, one in each; led by the process's
id, the names keep apart. A worker runs its tests one at a time. Worker
threads share the process's id, so a worker thread's names take its own
mark too.
*/
int
d_tests_test_suite_path(
    char*       _path,
    size_t      _size,
    const char* _name
)
{
    const long pid = D_TESTS_TEST_SUITE_PID();

#if D_TEST_SUITE_HAS_JOB_THREADS
    // a worker thread's, apart from the threads beside it
    if (d_test_jobs_thread() != D_TEST_JOBS_NO_THREAD)
    {
        return snprintf(_path,
                        _size,
                        "%s/%ld_%p_%s",
                        D_TESTS_TEST_SUITE_SCRATCH_DIR,
                        pid,
                        (void*)&dj_internal_tests_test_suite_here,
                        _name);
    }
#endif  // D_TEST_SUITE_HAS_JOB_THREADS

    return (pid != 0) ? snprintf(_path,
                                 _size,
                                 "%s/%ld_%s",
                                 D_TESTS_TEST_SUITE_SCRATCH_DIR,
                                 pid,
                                 _name)
                      : snprintf(_path,
                                 _size,
                                 "%s/%s",
                                 D_TESTS_TEST_SUITE_SCRATCH_DIR,
                                 _name);
}

/*
d_tests_test_suite_read_file
  The C library's own fopen, as the scratch file is the C library's own.
Microsoft's runtime is given fopen_s: it deprecates fopen (C4996), which
/sdl makes an error.
*/
char*
d_tests_test_suite_read_file(
    const char* _path
)
{
    FILE* file = NULL;

#if defined(_MSC_VER)
    // fopen_s answers with the reason; the stream is NULL on failure
    if (fopen_s(&file,
                _path,
                "rb") != 0)
    {
        file = NULL;
    }
#else
    file = fopen(_path,
                 "rb");
#endif  // _MSC_VER

    // a file that cannot be opened
    if (!file)
    {
        return NULL;
    }

    char*  text     = NULL;
    size_t length   = 0;
    size_t capacity = 0;
    size_t got      = 0;

    // read until a read gives nothing, doubling the buffer as it fills
    do
    {
        // a full buffer grows
        if (length + 1 >= capacity)
        {
            const size_t grown_capacity = (capacity) ? (capacity * 2) : 4096;
            char* const  grown          = (char*)realloc(text,
                                                         grown_capacity);

            // out of memory: the text is lost
            if (!grown)
            {
                free(text);
                fclose(file);

                return NULL;
            }

            text     = grown;
            capacity = grown_capacity;
        }

        got     = fread(text + length,
                        1,
                        capacity - length - 1,
                        file);
        length += got;
    }
    while (got > 0);

    fclose(file);
    text[length] = '\0';

    return text;
}

/*
d_tests_test_suite_quiet
  The temporary file is the suite's stream; the caller keeps the handle and
passes it to d_tests_test_suite_report, which reads and closes it.
*/
struct dj_test_suite*
d_tests_test_suite_quiet(
    int    _show,
    FILE** _stream
)
{
    *_stream = NULL;

    struct dj_test_suite* const suite = d_test_suite_new();

    // check if memory allocation was successful
    if (!suite)
    {
        return NULL;
    }

    struct dj_test_suite_options options = {0};

    d_test_suite_options_init(&options);
    options.show   = _show;
    options.stream = d_tests_test_suite_scratch();

    // no temporary file: the suite goes too
    if (!options.stream)
    {
        d_test_suite_free(suite);

        return NULL;
    }

    d_test_suite_set_options(suite,
                             &options);
    *_stream = options.stream;

    return suite;
}

/*
d_tests_test_suite_report
  Runs the suite, reads its stream back from the start, closes the stream and
frees the suite: a caller holds only the text afterwards.
*/
char*
d_tests_test_suite_report(
    struct dj_test_suite*   _suite,
    FILE*                   _stream,
    int*                    _code,
    struct dj_test_summary* _summary
)
{
    // parameter validation; the stream is closed and the suite freed anyway
    if ( (!_suite) ||
         (!_stream) )
    {
        // close the stream, when there is one
        if (_stream)
        {
            fclose(_stream);
        }

        d_test_suite_free(_suite);

        return NULL;
    }

    struct dj_test_summary summary = {0};

    const int code = d_test_suite_run(_suite,
                                      &summary);

    d_test_suite_free(_suite);

    char* text   = NULL;
    long  length = ftell(_stream);

    // the stream's length, and the stream rewound to read it
    if ( (length >= 0) &&
         (fseek(_stream,
                0L,
                SEEK_SET) == 0) )
    {
        text = (char*)malloc((size_t)length + 1);

        // read it, when the buffer was allocated
        if (text)
        {
            length       = (long)fread(text,
                                       1,
                                       (size_t)length,
                                       _stream);
            text[length] = '\0';
        }
    }

    fclose(_stream);

    // the exit code, when it is wanted
    if (_code)
    {
        *_code = code;
    }

    // the summary, when it is wanted
    if (_summary)
    {
        *_summary = summary;
    }

    return text;
}

/*
d_tests_test_suite_contains
  NULL-safe strstr.
*/
bool
d_tests_test_suite_contains(
    const char* _report,
    const char* _text
)
{
    // parameter validation
    if ( (!_report) ||
         (!_text) )
    {
        return false;
    }

    return (strstr(_report,
                   _text) != NULL);
}

/*
d_tests_test_suite_run_row
  Runs one row as a one-block module in a quiet inner suite; the report is
the caller's to free.
*/
char*
d_tests_test_suite_run_row(
    const struct dj_test_case_spec* _row,
    const char*                     _filter,
    struct dj_test_summary*         _summary,
    int*                            _code
)
{
    struct dj_test_block_spec block = {0};

    block.name        = "inner_block";
    block.descriptor  = "the inner block";
    block.tests       = _row;
    block.count       = 1;

    struct dj_test_module_spec module = {0};

    module.name       = "inner";
    module.descriptor = "the inner module";
    module.blocks     = &block;
    module.count      = 1;

    FILE* stream = NULL;

    struct dj_test_suite* suite =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_TESTS,
                                 &stream);

    // check if memory allocation was successful
    if (!suite)
    {
        return NULL;
    }

    struct dj_test_suite_options options = {0};

    d_test_suite_options_init(&options);
    options.stream = stream;
    options.filter = _filter;
    d_test_suite_set_options(suite,
                             &options);
    d_test_suite_add_module(suite,
                            &module);

    return d_tests_test_suite_report(suite,
                                     stream,
                                     _code,
                                     _summary);
}
