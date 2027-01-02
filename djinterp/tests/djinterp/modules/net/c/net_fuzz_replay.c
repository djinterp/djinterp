/*******************************************************************************
* djinterp [net]                                               net_fuzz_replay.c
*
* Runs a fuzz harness as a test, in libFuzzer's place.
*   Each seed is run as it stands, and then as many changed copies of it, the
* same ones every time: the changes come from a generator of fixed seed, so
* that what fails once fails again. It finds less than a fuzzer, which learns
* from what an input reaches; what it does is keep the harness building, on
* every compiler, and run it wherever the suites run, the sanitizers and the
* 32-bit programs with them.
*   Given a folder, it writes the seeds there instead, a file to each, for a
* fuzzer to start from.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/net_fuzz_replay.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <stdio.h>   // printf, fprintf, snprintf
#include <stdlib.h>  // free
#include <string.h>  // memcpy, memmove
// djinterp
#include "../../../../../inc/djinterp/c/filesys/file_io.h"  // d_file_write_all
#include "./net_fuzz.h"  // the harness
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint64_t


// D_FUZZ_NET_COPIES
//   constant: how many changed copies of each seed are run.
#define D_FUZZ_NET_COPIES 5000u

// D_FUZZ_NET_GROWTH
//   constant: how many bytes a copy may have more than its seed.
#define D_FUZZ_NET_GROWTH 256u

/**
 * @brief The generator: splitmix64's next number, below a bound.
 *
 * @param[in,out] _state  its state.
 * @param[in]     _below  the bound; 0 gives 0.
 * @return the number.
 */
static
size_t
d_fuzz_net_next(
    uint64_t* _state,
    size_t    _below
)
{
    uint64_t next = (*_state += UINT64_C(0x9E3779B97F4A7C15));

    next = (next ^ (next >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    next = (next ^ (next >> 27)) * UINT64_C(0x94D049BB133111EB);
    next = next ^ (next >> 31);

    return (_below > 0u) ? (size_t)(next % _below) : 0u;
}

/**
 * @brief One change to an input: a byte set, a bit turned, a run taken out, a
 *        run said twice, a byte put in, or the end cut off.
 *
 * @param[in,out] _state  the generator.
 * @param[in,out] _bytes  the input, with room for the most it may grow to.
 * @param[in]     _size   its size.
 * @param[in]     _most   the most it may grow to.
 * @return its size after.
 */
static
size_t
d_fuzz_net_change(
    uint64_t* _state,
    uint8_t*  _bytes,
    size_t    _size,
    size_t    _most
)
{
    // the bytes that part one thing from another in net's protocols, and a few
    // that are at the edge of something
    static const uint8_t telling[] =
    {
        '\0', '\t', '\n', '\r', ' ',  '"',  '%',  '(',  ')',  '*',  '+',
        ',',  '-',  '.',  '/',  '0',  '9',  ':',  ';',  '<',  '=',  '>',
        '@',  '[',  '\\', ']',  '{',  '|',  '}',  '~',  0x7Fu, 0x80u, 0xFFu
    };

    const size_t  at   = d_fuzz_net_next(_state,
                                         _size);
    const size_t  run  = 1u + d_fuzz_net_next(_state,
                                              16u);
    const uint8_t byte = telling[d_fuzz_net_next(_state,
                                                 sizeof(telling))];

    // nothing left to change but by putting a byte in
    switch ((_size > 0u) ? d_fuzz_net_next(_state,
                                           6u) : 4u)
    {
        case 0u:
            _bytes[at] = byte;

            return _size;

        case 1u:
            _bytes[at] = (uint8_t)(_bytes[at] ^ (1u << d_fuzz_net_next(_state,
                                                                       8u)));

            return _size;

        case 2u:
        {
            const size_t out = (run < _size - at) ? run : _size - at;

            memmove(_bytes + at,
                    _bytes + at + out,
                    _size - at - out);

            return _size - out;
        }

        case 3u:
        {
            const size_t left  = _size - at;
            const size_t twice = (run < left) ? run : left;

            if (_size + twice > _most)
            {
                return _size;
            }

            memmove(_bytes + at + twice,
                    _bytes + at,
                    left);

            return _size + twice;
        }

        case 4u:
            if (_size == _most)
            {
                return _size;
            }

            memmove(_bytes + at + 1u,
                    _bytes + at,
                    _size - at);
            _bytes[at] = byte;

            return _size + 1u;

        default:
            return at;
    }
}

/**
 * @brief Runs a seed, and then its changed copies, each of one to four
 *        changes.
 *
 * @param[in] _which  the seed's place.
 * @return how many inputs were run.
 */
static
size_t
d_fuzz_net_replay(
    size_t _which
)
{
    const struct dj_fuzz_net_seed* const seed  = &dj_fuzz_net_seeds[_which];
    const size_t                         most  = seed->size + D_FUZZ_NET_GROWTH;
    uint8_t* const                       bytes = d_fuzz_net_room(most);
    uint64_t                             state = (uint64_t)_which;

    (void)LLVMFuzzerTestOneInput((const uint8_t*)seed->bytes,
                                 seed->size);

    for (size_t copy = 0u; copy < D_FUZZ_NET_COPIES; ++copy)
    {
        const size_t changes = 1u + d_fuzz_net_next(&state,
                                                    4u);
        size_t       now     = seed->size;

        memcpy(bytes,
               seed->bytes,
               seed->size);

        // what is chosen changes more often than one byte of many would
        bytes[copy % 2u] = (uint8_t)d_fuzz_net_next(&state,
                                                    256u);

        for (size_t change = 0u; change < changes; ++change)
        {
            now = d_fuzz_net_change(&state,
                                    bytes,
                                    now,
                                    most);
        }

        (void)LLVMFuzzerTestOneInput(bytes,
                                     now);
    }

    free(bytes);

    return 1u + D_FUZZ_NET_COPIES;
}

/**
 * @brief Writes a seed into a folder, as a file a fuzzer reads.
 *
 * @param[in] _folder  the folder, which is there.
 * @param[in] _which   the seed's place.
 * @return true when written; false otherwise.
 */
static
bool
d_fuzz_net_write(
    const char* _folder,
    size_t      _which
)
{
    const struct dj_fuzz_net_seed* const seed       =
        &dj_fuzz_net_seeds[_which];
    char                                 path[4096] = {0};
    const int                            length     =
        snprintf(path,
                 sizeof(path),
                 "%s/seed%02u",
                 _folder,
                 (unsigned)_which);

    return ( (length >= 0)                    &&
             ((size_t)length < sizeof(path))  &&
             (d_file_write_all(path,
                               seed->bytes,
                               seed->size) == 0) );
}

/*
main
  With a folder, writes the seeds into it; without, runs them and their changed
copies. A check that does not hold aborts, so to come to the end is to pass.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    size_t runs = 0u;

    // each seed, written or run
    for (size_t which = 0u; which < dj_fuzz_net_seed_count; ++which)
    {
        if (_argc < 2)
        {
            runs += d_fuzz_net_replay(which);
        }
        else if (!d_fuzz_net_write(_argv[1],
                                   which))
        {
            fprintf(stderr,
                    "net_fuzz: a seed could not be written into %s\n",
                    _argv[1]);

            return 1;
        }
    }

    if (_argc < 2)
    {
        printf("net_fuzz: %u seeds, %lu inputs, each read\n",
               (unsigned)dj_fuzz_net_seed_count,
               (unsigned long)runs);
    }

    return 0;
}
