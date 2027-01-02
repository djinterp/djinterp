/*******************************************************************************
* djinterp [net]                                                      net_fuzz.h
*
* What net's fuzz harnesses share.
*   A harness gives a reader what the other end of a protocol could send. Each
* is a source beside its protocol's suite, NAME_fuzz_WHAT.c, and defines
* libFuzzer's entry point and a table of seeds: inputs in the protocol's own
* words, from which a run starts. An input's first two bytes choose the
* options and the room that the reader is given; the rest is what it reads,
* in a block of its exact size, so that the address sanitizer sees a byte read
* past its end.
*   A harness aborts where a reader contradicts itself: what it writes does
* not read back, a length passes the input, a view leaves it, a loop does not
* end. The sanitizers catch the rest.
*
* HOW TO USE
* ----------
*   With net_fuzz_replay.c a harness is a test: its seeds, and the same
* changed copies of them every time, on any compiler. CTest runs each so
* (build/cmake/config/testing/djinterp/modules/net/c/fuzz).
*   With clang's -fsanitize=fuzzer in that file's place it is a fuzzer. The
* leaf builds one of each where it is configured with
* -DDJINTERP_NET_FUZZERS=ON. The replay writes its seeds into a folder, which
* is the fuzzer's first corpus:
*     c_net_fuzz_url CORPUS && c_net_fuzz_url_fuzzer CORPUS
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/net_fuzz.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A HARNESS DEFINES
    ----------------------
    1.  Seeds
         1.  dj_fuzz_net_seed
         2.  D_FUZZ_NET_SEED
         3.  dj_fuzz_net_seeds
             dj_fuzz_net_seed_count
    2.  The entry point
2.  WHAT IT USES
    ------------
    1.  Checks and blocks
    2.  The input
         1.  dj_fuzz_net_input
    3.  A sink
         1.  D_FUZZ_NET_KEPT
         2.  dj_fuzz_net_sink
    4.  A connection
         1.  dj_fuzz_net_peer
*/

#ifndef DJINTERP_NET_NET_FUZZ_H
#define DJINTERP_NET_NET_FUZZ_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/util/sink_common.h"  // spans, dj_pack_sink
#include "../../../../../inc/djinterp/modules/net/c/net_common.h"  // dj_net_connection
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  WHAT A HARNESS DEFINES
//==============================================================================

// 1.1    Seeds
//------------------------------------------------------------------------------
// 1.1.1
// dj_fuzz_net_seed
//   struct: an input to start from.
struct dj_fuzz_net_seed
{
    const char* bytes;
    size_t      size;
};

// 1.1.2
// D_FUZZ_NET_SEED
//   macro: a seed from a literal, which may hold NULs: the two bytes that
// choose, as a literal of their own, and beside it what the reader is given.
#define D_FUZZ_NET_SEED(_literal)                                             \
    {                                                                         \
        (_literal),                                                           \
        sizeof(_literal) - 1u                                                 \
    }

// 1.1.3
// dj_fuzz_net_seeds, dj_fuzz_net_seed_count
//   table: the harness's seeds, and how many there are.
extern const struct dj_fuzz_net_seed dj_fuzz_net_seeds[];
extern const size_t                  dj_fuzz_net_seed_count;

// 1.2    The entry point
//------------------------------------------------------------------------------
// named by libFuzzer: one input, read from its first byte to its last; always
// 0, as libFuzzer asks
int
LLVMFuzzerTestOneInput(
    const uint8_t* _data,
    size_t         _size
);


//==============================================================================
// 2.  WHAT IT USES
//==============================================================================

// 2.1    Checks and blocks
//------------------------------------------------------------------------------
/**
 * @brief Aborts, saying what did not hold, where something does not.
 *
 * @param[in] _held  whether it held.
 * @param[in] _what  what should have.
 */
void
d_fuzz_net_expect(
    bool        _held,
    const char* _what
);

// a block of `_size` bytes exactly, and of one where that is 0; `copy` fills
// it, and `string` ends it in a NUL and writes an `x` for each NUL inside.
// Each is released with free, and none is ever NULL: they abort
/**
 * @brief A block of a size exactly.
 *
 * @param[in] _size  the size.
 * @return the block, to be freed.
 */
void*
d_fuzz_net_room(
    size_t _size
);

/**
 * @brief A copy of some bytes, in a block of their size exactly.
 *
 * @param[in] _bytes  the bytes.
 * @param[in] _size   how many.
 * @return the copy, to be freed.
 */
uint8_t*
d_fuzz_net_copy(
    const void* _bytes,
    size_t      _size
);

/**
 * @brief Some bytes as a string: a NUL after them, and an `x` for each among
 *        them.
 *
 * @param[in] _bytes  the bytes.
 * @param[in] _size   how many.
 * @return the string, to be freed.
 */
char*
d_fuzz_net_string(
    const void* _bytes,
    size_t      _size
);

// a span over bytes, whether two hold the same, whether one lies within
// another (an empty one does anywhere), and each byte of some read once, for
// a sanitizer to watch
struct dj_pack_text
d_fuzz_net_text(
    const void* _bytes,
    size_t      _size
);

bool
d_fuzz_net_same(
    struct dj_pack_text _a,
    struct dj_pack_text _b
);

bool
d_fuzz_net_within(
    struct dj_pack_text _inner,
    struct dj_pack_text _outer
);

void
d_fuzz_net_read(
    const void* _bytes,
    size_t      _size
);

// 2.2    The input
//------------------------------------------------------------------------------
// 2.2.1
// dj_fuzz_net_input
//   struct: an input taken apart: the two bytes that choose, and the rest in a
// block of its own.
struct dj_fuzz_net_input
{
    unsigned            options;
    size_t              room;
    uint8_t*            bytes;
    size_t              size;
    struct dj_pack_text text;   // the same bytes
};

/**
 * @brief Takes an input apart.
 *
 * @param[out] _input  receives it; released by d_fuzz_net_input_free.
 * @param[in]  _data   the fuzzer's bytes.
 * @param[in]  _size   how many.
 * @param[in]  _most   the most the reader is given; the rest is left.
 * @return true if there was one; false for fewer than two bytes, and then
 *         there is nothing to release.
 */
bool
d_fuzz_net_input_init(
    struct dj_fuzz_net_input* _input,
    const uint8_t*            _data,
    size_t                    _size,
    size_t                    _most
);

void
d_fuzz_net_input_free(
    struct dj_fuzz_net_input* _input
);

// 2.3    A sink
//------------------------------------------------------------------------------
// 2.3.1
// D_FUZZ_NET_KEPT
//   constant: the most a sink here keeps.
#define D_FUZZ_NET_KEPT 8192u

// 2.3.2
// dj_fuzz_net_sink
//   struct: a sink that keeps what it is given, and refuses more than `most`.
struct dj_fuzz_net_sink
{
    char   bytes[D_FUZZ_NET_KEPT];
    size_t length;
    size_t most;
};

// empties it and gives the sink to write through, which takes `_most` bytes,
// D_FUZZ_NET_KEPT where that is more; and what it has kept
struct dj_pack_sink
d_fuzz_net_sink_open(
    struct dj_fuzz_net_sink* _sink,
    size_t                   _most
);

struct dj_pack_text
d_fuzz_net_sink_text(
    const struct dj_fuzz_net_sink* _sink
);

// 2.4    A connection
//------------------------------------------------------------------------------
// 2.4.1
// dj_fuzz_net_peer
//   struct: a connection whose other end says the input, a piece to a read,
// and then ends; it takes what it is sent, until `breaks` bytes of it.
struct dj_fuzz_net_peer
{
    struct dj_net_connection base;    // must stay first
    struct dj_pack_text      says;    // what it says
    size_t                   at;      // how much of that is read
    size_t                   piece;   // the most a read or a write takes
    size_t                   sent;    // bytes written to it
    size_t                   breaks;  // as many reset it; 0: none do
    bool                     open;    // until closed
};

/**
 * @brief Makes a connection whose other end says some bytes.
 *
 * @param[out] _peer    the connection; its bytes must outlive it.
 * @param[in]  _says    what it says.
 * @param[in]  _piece   the most a read or a write takes; 0: any number.
 * @param[in]  _breaks  how many bytes written to it reset it; 0: none do.
 */
void
d_fuzz_net_peer_init(
    struct dj_fuzz_net_peer* _peer,
    struct dj_pack_text      _says,
    size_t                   _piece,
    size_t                   _breaks
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_NET_FUZZ_H
