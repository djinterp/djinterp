/*******************************************************************************
* djinterp [net]                                             net_tests_support.h
*
* The doubles the net foundation tests run against.
*   A scripted in-memory connection that can cut reads and writes short, fail
* on cue, and count its lifecycle calls, and a bounded sink. Free of the test
* runtime, so the C++ tests in net_tests.cpp drive the same connection through
* the bridges of net/net.hpp.
*
*
* requires:  C17, or
*            C++98 <--> C++20
* path:      /tests/djinterp/modules/net/c/net_tests_support.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.27
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_NET_NET_TESTS_SUPPORT_H
#define DJINTERP_NET_NET_TESTS_SUPPORT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/net/c/net_common.h"  // foundation


D_EXTERN_C_BEGIN

// dj_tests_net_mock
//   struct: a scripted connection over caller memory. Reads deliver `input`,
// at most `read_limit` bytes at a time, then report `read_error` - the end of
// the stream when that is D_NET_OK. Writes land in `output`, at most
// `write_limit` bytes at a time, and report `write_error` once it is full. A
// limit of 0 means none. The counters record every lifecycle call.
struct dj_tests_net_mock
{
    struct dj_net_connection base;             // must stay first
    const unsigned char*     input;            // the bytes reads deliver
    size_t                   input_size;       // how many there are
    size_t                   input_at;         // how many were delivered
    size_t                   read_limit;       // most bytes per read
    enum dj_net_error        read_error;       // reported after the input
    unsigned char*           output;           // where writes land
    size_t                   output_capacity;  // its size
    size_t                   output_length;    // how much was written
    size_t                   write_limit;      // most bytes per write
    enum dj_net_error        write_error;      // reported once it is full
    size_t                   writes;           // writes that moved bytes
    bool                     open;             // cleared by close
    size_t                   closes;           // close calls
    size_t                   shutdowns;        // shutdown calls
    enum dj_net_shutdown     last_shutdown;    // the latest mode
    size_t                   destroys;         // destroy calls
    bool                     knows_local;      // answers its local endpoint
};

// dj_tests_net_sink_buffer
//   struct: a sink's fixed storage. The sink takes what fits and no more.
struct dj_tests_net_sink_buffer
{
    unsigned char* data;      // the storage
    size_t         capacity;  // its size
    size_t         length;    // how much was taken
};

// doubles - d_tests_net_mock_init opens a mock with no input or output. A
// full mock supplies every optional operation: shutdown, which it records; a
// remote endpoint of 192.0.2.1:80; a local endpoint of 198.51.100.7:8080
// once `knows_local` is set, and until then refused after scribbling on the
// output; destroy, which it counts; and available, the
// input not yet delivered, which once closed it refuses after scribbling on
// the count. A minimal one supplies only the four required operations.
// d_tests_net_sink wraps a buffer as a sink; d_tests_net_pattern fills
// memory with bytes that differ from one offset to the next.
/**
 * @brief Sets up a mock connection, open, its reads and writes pointed at
 *        nothing.
 *
 * @param[out] _mock  the mock.
 * @param[in]  _full  whether it has every operation, or read, write, is_open
 *                    and close alone.
 */
void
d_tests_net_mock_init(
    struct dj_tests_net_mock* _mock,
    bool                      _full
);

/**
 * @brief Points a mock's reads at caller memory, from its start.
 *
 * @param[in,out] _mock  the mock.
 * @param[in]     _data  the bytes to read.
 * @param[in]     _size  how many.
 */
void
d_tests_net_mock_input(
    struct dj_tests_net_mock* _mock,
    const void*               _data,
    size_t                    _size
);

/**
 * @brief Points a mock's writes at caller memory, empty.
 *
 * @param[in,out] _mock      the mock.
 * @param[out]    _buffer    receives what is written.
 * @param[in]     _capacity  the size of `_buffer`.
 */
void
d_tests_net_mock_output(
    struct dj_tests_net_mock* _mock,
    void*                     _buffer,
    size_t                    _capacity
);

/**
 * @brief A sink over a buffer, emptied.
 *
 * @param[in,out] _buffer  the buffer.
 * @return the sink.
 */
struct dj_pack_sink
d_tests_net_sink(
    struct dj_tests_net_sink_buffer* _buffer
);

/**
 * @brief Fills a buffer with a pattern in which every run of 256 bytes is
 *        distinct, so a slip by any offset shows.
 *
 * @param[out] _buffer  receives the pattern.
 * @param[in]  _size    how many bytes.
 * @param[in]  _seed    where the pattern starts.
 */
void
d_tests_net_pattern(
    unsigned char* _buffer,
    size_t         _size,
    unsigned int   _seed
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_NET_TESTS_SUPPORT_H
