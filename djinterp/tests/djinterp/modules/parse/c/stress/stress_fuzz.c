/*******************************************************************************
* djinterp [parse]                                                 stress_fuzz.c
*
* Expression core v2's libFuzzer harness: each input is scanned and parsed
* by dawk's signature, through the same path as the stress suite's random
* bytes (d_tests_stress_fuzz_one), and an input that leaves the parse out of
* its bounds aborts, so the fuzzer keeps it.
*   Built with -fsanitize=fuzzer where the compiler offers it. Built with
* D_TESTS_PARSE_STRESS_REPLAY instead, the same file is a program that runs
* the harness over the files it is given: the corpus, replayed as a test on
* every compiler, each find kept there as a case.
*
*
* requires:  C99
* path:      /tests/djinterp/modules/parse/c/stress/stress_fuzz.c
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./stress_tests.h"  // corresponding header
// std
#include <stdlib.h>  // abort, malloc, free

#ifdef D_TESTS_PARSE_STRESS_REPLAY


/**
 * @brief Runs the harness over one file's bytes: 0 where it held, 1 where it
 *        did not or the file could not be read.
 *
 * @param[in] _path  the file's path.
 * @return 0 where the harness held, 1 otherwise.
 */
static int
d_internal_replay_file(
    const char* _path
)
{
    FILE*          file = fopen(_path,
                                "rb");
    unsigned char* data = NULL;
    long           size = -1;

    // the file's size, then room for its bytes
    if (file)
    {
        // the size, from its end
        if (fseek(file,
                  0L,
                  SEEK_END) == 0)
        {
            size = ftell(file);
        }

        // back to the start, and room for what is there
        if ( (size >= 0) &&
             (fseek(file,
                    0L,
                    SEEK_SET) == 0) )
        {
            data = (unsigned char*)malloc((size > 0) ? (size_t)size : 1u);
        }
    }

    const int failed = ( (!data)                        ||
                         (fread(data,
                                1u,
                                (size_t)size,
                                file) != (size_t)size)  ||
                         (!d_tests_stress_fuzz_one(data,
                                                   (size_t)size)) );

    // a file that did not hold is named
    if (failed)
    {
        fprintf(stderr,
                "replay: %s did not hold\n",
                _path);
    }

    free(data);

    // the file closed, where it was opened
    if (file)
    {
        (void)fclose(file);
    }

    return failed;
}

/**
 * @brief The replay: each file named, through the harness.
 *
 * @param[in] _argc  the count of arguments.
 * @param[in] _argv  the program's name, then the files.
 * @return 0 when every one held, 1 otherwise.
 *
 * It says how many it ran, and how many did not hold.
 */
int
main(
    int   _argc,
    char* _argv[]
)
{
    int failed = 0;

    // each file named on the command line
    for (int i = 1; i < _argc; ++i)
    {
        failed += d_internal_replay_file(_argv[i]);
    }

    printf("replay: %d inputs, %d did not hold\n",
           _argc - 1,
           failed);

    return (failed == 0) ? 0 : 1;
}

#else

/**
 * @brief libFuzzer's entry: one input through the harness.
 *
 * @note It aborts where the parse left its bounds, which libFuzzer reports
 *       as a crash.
 *
 * @param[in] _data  the input's bytes.
 * @param[in] _size  how many.
 * @return 0, libFuzzer's value for an input taken.
 */
int
LLVMFuzzerTestOneInput(
    const uint8_t* _data,
    size_t         _size
);

/*
LLVMFuzzerTestOneInput
  An input that does not hold aborts the run.
*/
int
LLVMFuzzerTestOneInput(
    const uint8_t* _data,
    size_t         _size
)
{
    // an input that does not hold stops the fuzzer
    if (!d_tests_stress_fuzz_one(_data,
                                 _size))
    {
        abort();
    }

    return 0;
}


#endif  // D_TESTS_PARSE_STRESS_REPLAY
