/*******************************************************************************
* djinterp [net]                                                      net_fuzz.c
*
* What net's fuzz harnesses share: definitions for net_fuzz.h.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/net_fuzz.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./net_fuzz.h"  // corresponding header
// std
#include <stdio.h>   // fprintf, stderr
#include <stdlib.h>  // abort, free, malloc
#include <string.h>  // memcmp, memcpy, memset


//==============================================================================
// 1.  CHECKS AND BLOCKS
//==============================================================================

/*
d_fuzz_net_expect
  abort is what libFuzzer keeps an input for, and what fails a test.
*/
void
d_fuzz_net_expect(
    bool        _held,
    const char* _what
)
{
    if (!_held)
    {
        fprintf(stderr,
                "net_fuzz: this should have held: %s\n",
                _what);
        abort();
    }

    return;
}

/*
d_fuzz_net_room
  malloc(0) may give NULL, so nothing is one byte.
*/
void*
d_fuzz_net_room(
    size_t _size
)
{
    void* const room = malloc((_size > 0u) ? _size : 1u);

    d_fuzz_net_expect((room != NULL),
                      "there is memory for a block");

    return room;
}

/*
d_fuzz_net_copy
  The block is the bytes' size and no more, which is what the address sanitizer
needs to see a read past them.
*/
uint8_t*
d_fuzz_net_copy(
    const void* _bytes,
    size_t      _size
)
{
    uint8_t* const copy = d_fuzz_net_room(_size);

    if (_size > 0u)
    {
        memcpy(copy,
               _bytes,
               _size);
    }

    return copy;
}

/*
d_fuzz_net_string
  A reader that takes a string stops at its first NUL, so one inside the input
would hide what follows it.
*/
char*
d_fuzz_net_string(
    const void* _bytes,
    size_t      _size
)
{
    const char* const bytes  = _bytes;
    char* const       string = d_fuzz_net_room(_size + 1u);

    // each byte, an x for a NUL
    for (size_t at = 0u; at < _size; ++at)
    {
        string[at] = (bytes[at] != '\0') ? bytes[at] : 'x';
    }

    string[_size] = '\0';

    return string;
}

/*
d_fuzz_net_text
  Any bytes, taken for text.
*/
struct dj_pack_text
d_fuzz_net_text(
    const void* _bytes,
    size_t      _size
)
{
    const struct dj_pack_text text = { _bytes, _size };

    return text;
}

/*
d_fuzz_net_same
  Two empty spans are the same, whatever they point to.
*/
bool
d_fuzz_net_same(
    struct dj_pack_text _a,
    struct dj_pack_text _b
)
{
    return ( (_a.length == _b.length) &&
             ( (_a.length == 0u) ||
               (memcmp(_a.data,
                       _b.data,
                       _a.length) == 0) ) );
}

/*
d_fuzz_net_within
  Compared as numbers: two pointers into different blocks have no order.
*/
bool
d_fuzz_net_within(
    struct dj_pack_text _inner,
    struct dj_pack_text _outer
)
{
    const uintptr_t inner = (uintptr_t)_inner.data;
    const uintptr_t outer = (uintptr_t)_outer.data;

    return ( (_inner.length == 0u) ||
             ( (_inner.length <= _outer.length)  &&
               (inner >= outer)                  &&
               (inner - outer <= _outer.length - _inner.length) ) );
}

/*
d_fuzz_net_read
  The sum is volatile so that the reads are made.
*/
void
d_fuzz_net_read(
    const void* _bytes,
    size_t      _size
)
{
    const uint8_t* const bytes = _bytes;
    volatile uint8_t     sum   = 0u;

    // each byte, once
    for (size_t at = 0u; at < _size; ++at)
    {
        sum = (uint8_t)(sum + bytes[at]);
    }

    return;
}


//==============================================================================
// 2.  THE INPUT
//==============================================================================

/*
d_fuzz_net_input_init
  The two bytes that choose come first, so that a change to either keeps the
rest as it is.
*/
bool
d_fuzz_net_input_init(
    struct dj_fuzz_net_input* _input,
    const uint8_t*            _data,
    size_t                    _size,
    size_t                    _most
)
{
    if (_size < 2u)
    {
        return false;
    }

    const size_t left = _size - 2u;

    _input->options = _data[0];
    _input->room    = _data[1];
    _input->size    = (left < _most) ? left : _most;
    _input->bytes   = d_fuzz_net_copy(_data + 2,
                                      _input->size);
    _input->text    = d_fuzz_net_text(_input->bytes,
                                      _input->size);

    return true;
}

/*
d_fuzz_net_input_free
  Leaves it empty.
*/
void
d_fuzz_net_input_free(
    struct dj_fuzz_net_input* _input
)
{
    free(_input->bytes);
    memset(_input,
           0,
           sizeof(*_input));

    return;
}


//==============================================================================
// 3.  A SINK
//==============================================================================

/**
 * @brief The sink's write: what there is room for.
 *
 * @param[in,out] _context  the sink.
 * @param[in]     _data     the bytes.
 * @param[in]     _size     how many.
 * @return how many it took.
 */
static
size_t
d_fuzz_net_sink_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_fuzz_net_sink* const sink = _context;
    const size_t                   left = sink->most - sink->length;
    const size_t                   take = (_size < left) ? _size : left;

    if (take > 0u)
    {
        memcpy(sink->bytes + sink->length,
               _data,
               take);
        sink->length += take;
    }

    return take;
}

/*
d_fuzz_net_sink_open
  A sink may be opened again; it starts empty each time.
*/
struct dj_pack_sink
d_fuzz_net_sink_open(
    struct dj_fuzz_net_sink* _sink,
    size_t                   _most
)
{
    struct dj_pack_sink sink = {0};

    _sink->length = 0u;
    _sink->most   = (_most < D_FUZZ_NET_KEPT) ? _most : D_FUZZ_NET_KEPT;
    sink.write    = d_fuzz_net_sink_write;
    sink.context  = _sink;

    return sink;
}

/*
d_fuzz_net_sink_text
  Good until the sink is opened again.
*/
struct dj_pack_text
d_fuzz_net_sink_text(
    const struct dj_fuzz_net_sink* _sink
)
{
    return d_fuzz_net_text(_sink->bytes,
                           _sink->length);
}


//==============================================================================
// 4.  A CONNECTION
//==============================================================================

/**
 * @brief The peer's read: a piece of what is left, then the end.
 *
 * @param[in,out] _connection  the peer.
 * @param[out]    _buffer      receives the bytes.
 * @param[in]     _size        its size.
 * @return the count, and D_NET_OK; D_NET_ERROR_CLOSED once it is closed.
 */
static
struct dj_net_io_result
d_fuzz_net_peer_read(
    struct dj_net_connection* _connection,
    void*                     _buffer,
    size_t                    _size
)
{
    struct dj_fuzz_net_peer* const peer = (struct dj_fuzz_net_peer*)_connection;

    if (!peer->open)
    {
        return d_net_io_result_make(0u,
                                    D_NET_ERROR_CLOSED);
    }

    size_t take = peer->says.length - peer->at;

    take = (take < _size) ? take : _size;
    take = (take < peer->piece) ? take : peer->piece;

    if (take > 0u)
    {
        memcpy(_buffer,
               peer->says.data + peer->at,
               take);
        peer->at += take;
    }

    return d_net_io_result_make(take,
                                D_NET_OK);
}

/**
 * @brief The peer's write: a piece of it, each byte read, until the peer
 *        breaks.
 *
 * @param[in,out] _connection  the peer.
 * @param[in]     _data        the bytes.
 * @param[in]     _size        how many.
 * @return the count, and D_NET_OK; D_NET_ERROR_CONNECTION_RESET once it has
 *         broken.
 */
static
struct dj_net_io_result
d_fuzz_net_peer_write(
    struct dj_net_connection* _connection,
    const void*               _data,
    size_t                    _size
)
{
    struct dj_fuzz_net_peer* const peer = (struct dj_fuzz_net_peer*)_connection;
    const size_t                   take = (_size < peer->piece) ? _size
                                                                : peer->piece;

    d_fuzz_net_read(_data,
                    take);

    if ( (peer->breaks > 0u) &&
         (peer->sent >= peer->breaks) )
    {
        return d_net_io_result_make(0u,
                                    D_NET_ERROR_CONNECTION_RESET);
    }

    peer->sent += take;

    return d_net_io_result_make(take,
                                D_NET_OK);
}

/**
 * @brief Whether the peer is open.
 *
 * @param[in] _connection  the peer.
 * @return true until it is closed; false after.
 */
static
bool
d_fuzz_net_peer_is_open(
    const struct dj_net_connection* _connection
)
{
    return ((const struct dj_fuzz_net_peer*)_connection)->open;
}

/**
 * @brief Closes the peer.
 *
 * @param[in,out] _connection  the peer.
 */
static
void
d_fuzz_net_peer_close(
    struct dj_net_connection* _connection
)
{
    ((struct dj_fuzz_net_peer*)_connection)->open = false;

    return;
}

/*
d_fuzz_net_peer_init
  It has what a connection must have, and none of what it may.
*/
void
d_fuzz_net_peer_init(
    struct dj_fuzz_net_peer* _peer,
    struct dj_pack_text      _says,
    size_t                   _piece,
    size_t                   _breaks
)
{
    static const struct dj_net_connection_vtable vtable =
    {
        .read    = d_fuzz_net_peer_read,
        .write   = d_fuzz_net_peer_write,
        .is_open = d_fuzz_net_peer_is_open,
        .close   = d_fuzz_net_peer_close
    };

    memset(_peer,
           0,
           sizeof(*_peer));
    d_fuzz_net_expect(d_net_connection_init(&_peer->base,
                                            &vtable),
                      "a connection takes its table");
    _peer->says   = _says;
    _peer->piece  = (_piece > 0u) ? _piece : SIZE_MAX;
    _peer->breaks = _breaks;
    _peer->open   = true;

    return;
}
