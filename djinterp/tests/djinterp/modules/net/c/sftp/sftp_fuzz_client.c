/*******************************************************************************
* djinterp [net]                                              sftp_fuzz_client.c
*
* A fuzz harness for the SFTP client, over a server whose replies the input
* holds.
*   Random bytes would fail at the first length, so the server frames its
* replies: each is a type, a length of two bytes and a body, and is sent with
* the id of a request that waits, the oldest or, where the room's top bit is
* set, the newest, since a server may answer in any order. With the options'
* top bit set the input is the stream itself, unframed. The client then does
* three things of nine, which the room chooses.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/sftp/sftp_fuzz_client.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <stdlib.h>  // free
#include <string.h>  // memchr, memcpy, memmove, memset
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/sftp/sftp_client.h"  // under test
#include "../net_fuzz.h"  // the input, the checks
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


// D_FUZZ_SFTP_FRAME
//   constant: room for the largest reply: its length, type and id, and a body
// of 65,535 bytes.
#define D_FUZZ_SFTP_FRAME 65544u

// D_FUZZ_SFTP_HEAD
//   constant: a request's length, type and id.
#define D_FUZZ_SFTP_HEAD 9u

// D_FUZZ_SFTP_WAITING
//   constant: the most requests that wait for an answer; the client has fewer
// under way at once.
#define D_FUZZ_SFTP_WAITING 128u

// D_FUZZ_SFTP_MOST
//   constant: the most bytes, or names, that a callback takes before it stops
// the client.
#define D_FUZZ_SFTP_MOST 200000u

// D_FUZZ_SFTP_BEGINNING
//   constant: a server's version with what it adds, and its limits.
#define D_FUZZ_SFTP_BEGINNING                                                 \
    "\x02\0\x5A\0\0\0\x03\0\0\0\x18posix-rename@openssh.com\0\0\0\x01" "1"    \
    "\0\0\0\x11" "fsync@openssh.com\0\0\0\x01" "1"                            \
    "\0\0\0\x12limits@openssh.com\0\0\0\x01" "1"                              \
    "\xC9\0\x20\0\0\0\0\0\x04\0\0\0\0\0\0\0\x03\xFC\0"                        \
    "\0\0\0\0\0\x03\xFC\0\0\0\0\0\0\0\0\0"

// D_FUZZ_SFTP_FINE, D_FUZZ_SFTP_EOF, D_FUZZ_SFTP_HANDLE, D_FUZZ_SFTP_STATED,
// D_FUZZ_SFTP_NAMES, D_FUZZ_SFTP_SOME
//   constant: a reply of each kind: a status that is fine, the end of a file, a
// handle, attributes, two names, and data.

// D_FUZZ_SFTP_FINE
#define D_FUZZ_SFTP_FINE "\x65\0\x0E\0\0\0\0\0\0\0\x02ok\0\0\0\0"

// D_FUZZ_SFTP_EOF
#define D_FUZZ_SFTP_EOF "\x65\0\x0C\0\0\0\x01\0\0\0\0\0\0\0\0"

// D_FUZZ_SFTP_HANDLE
#define D_FUZZ_SFTP_HANDLE "\x66\0\x08\0\0\0\x04hand"

// D_FUZZ_SFTP_STATED
#define D_FUZZ_SFTP_STATED                                                    \
    "\x69\0\x20\0\0\0\x0F\0\0\0\0\0\0\0\x05\0\0\0\x01\0\0\0\x02"              \
    "\0\0\x81\xA4\0\0\0\x03\0\0\0\x04"

// D_FUZZ_SFTP_NAMES
#define D_FUZZ_SFTP_NAMES                                                     \
    "\x68\0\x1E\0\0\0\x02\0\0\0\x01" "a\0\0\0\x05-rw a\0\0\0\0"               \
    "\0\0\0\x01.\0\0\0\0\0\0\0\0"

// D_FUZZ_SFTP_SOME
#define D_FUZZ_SFTP_SOME "\x67\0\x0F\0\0\0\x0Bhello world"

const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    // a path resolved, and what is next to it in the three
    D_FUZZ_NET_SEED("\x28\0" D_FUZZ_SFTP_BEGINNING
                    "\x68\0\x17\0\0\0\x01\0\0\0\x07/home/u\0\0\0\0\0\0\0\0"
                    D_FUZZ_SFTP_HANDLE D_FUZZ_SFTP_FINE D_FUZZ_SFTP_FINE
                    D_FUZZ_SFTP_STATED D_FUZZ_SFTP_FINE),
    // a path's attributes
    D_FUZZ_NET_SEED("\x28\x01" D_FUZZ_SFTP_BEGINNING D_FUZZ_SFTP_STATED
                    D_FUZZ_SFTP_HANDLE D_FUZZ_SFTP_SOME D_FUZZ_SFTP_STATED
                    D_FUZZ_SFTP_FINE D_FUZZ_SFTP_FINE),
    // a folder's names
    D_FUZZ_NET_SEED("\x28\x02" D_FUZZ_SFTP_BEGINNING D_FUZZ_SFTP_HANDLE
                    D_FUZZ_SFTP_NAMES D_FUZZ_SFTP_EOF D_FUZZ_SFTP_FINE
                    D_FUZZ_SFTP_FINE D_FUZZ_SFTP_FINE),
    // a file's data
    D_FUZZ_NET_SEED("\x28\x04" D_FUZZ_SFTP_BEGINNING D_FUZZ_SFTP_HANDLE
                    D_FUZZ_SFTP_STATED D_FUZZ_SFTP_SOME D_FUZZ_SFTP_SOME
                    D_FUZZ_SFTP_EOF D_FUZZ_SFTP_FINE D_FUZZ_SFTP_FINE),
    // the same, its newest request answered first
    D_FUZZ_NET_SEED("\x28\x84" D_FUZZ_SFTP_BEGINNING D_FUZZ_SFTP_HANDLE
                    D_FUZZ_SFTP_STATED D_FUZZ_SFTP_SOME D_FUZZ_SFTP_SOME
                    D_FUZZ_SFTP_SOME D_FUZZ_SFTP_EOF D_FUZZ_SFTP_FINE),
    // a file put there
    D_FUZZ_NET_SEED("\x28\x05" D_FUZZ_SFTP_BEGINNING D_FUZZ_SFTP_HANDLE
                    D_FUZZ_SFTP_FINE D_FUZZ_SFTP_FINE D_FUZZ_SFTP_FINE),
    // a file opened, read, and closed
    D_FUZZ_NET_SEED("\x28\x06" D_FUZZ_SFTP_BEGINNING D_FUZZ_SFTP_HANDLE
                    D_FUZZ_SFTP_SOME D_FUZZ_SFTP_STATED D_FUZZ_SFTP_FINE
                    D_FUZZ_SFTP_FINE),
    // the stream itself
    D_FUZZ_NET_SEED("\x80\x01" "\0\0\0\x05\x02\0\0\0\x03"
                    "\0\0\0\x18\x65\0\0\0\x01\0\0\0\0\0\0\0\x02ok\0\0\0\0")
};

const size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

// dj_fuzz_sftp_server
//   struct: a connection whose other end is the server: the input, the reply
// being sent, the requests that wait for one, and what has come of the next.
struct dj_fuzz_sftp_server
{
    struct dj_net_connection base;       // must stay first
    struct dj_pack_text      says;       // the replies
    size_t                   at;         // how much of them is framed
    size_t                   piece;      // the most a read gives
    bool                     raw;        // the input is the stream
    bool                     open;       // until closed
    bool                     answers;    // past the version, which has no id
    bool                     newest;     // the last request is answered first
    uint32_t                 waiting[D_FUZZ_SFTP_WAITING];
    size_t                   count;      // how many wait
    uint8_t                  head[D_FUZZ_SFTP_HEAD];
    size_t                   head_size;  // how much of a head has come
    size_t                   skip;       // the rest of its request
    size_t                   frame_size;
    size_t                   frame_at;   // how much of the frame is read
    uint8_t                  frame[D_FUZZ_SFTP_FRAME];
};

/**
 * @brief Takes a request that waits, to answer it.
 *
 * @param[in,out] _server  the server.
 * @return its id; 0 where none waits.
 */
static
uint32_t
d_fuzz_sftp_take(
    struct dj_fuzz_sftp_server* _server
)
{
    if (_server->count == 0u)
    {
        return 0u;
    }

    const size_t   which = (_server->newest) ? _server->count - 1u : 0u;
    const uint32_t id    = _server->waiting[which];

    --_server->count;
    memmove(_server->waiting + which,
            _server->waiting + which + 1,
            (_server->count - which) * sizeof(id));

    return id;
}

/**
 * @brief Frames the next reply, where there is one.
 *
 * @param[in,out] _server  the server.
 */
static
void
d_fuzz_sftp_answer(
    struct dj_fuzz_sftp_server* _server
)
{
    const uint8_t* const from =
        (const uint8_t*)_server->says.data + _server->at;
    const size_t         left = _server->says.length - _server->at;

    _server->frame_size = 0u;
    _server->frame_at   = 0u;

    // a type and a length, at least
    if (left < 3u)
    {
        return;
    }

    const size_t   said = ((size_t)from[1] << 8) | from[2];
    const size_t   size = (said < left - 3u) ? said : left - 3u;
    const uint32_t id   = d_fuzz_sftp_take(_server);
    const size_t   ids  = (_server->answers) ? sizeof(id) : 0u;
    const size_t   body = 1u + ids + size;
    uint8_t* const into = _server->frame;

    into[0] = 0u;
    into[1] = (uint8_t)(body >> 16);
    into[2] = (uint8_t)(body >> 8);
    into[3] = (uint8_t)body;
    into[4] = from[0];

    // the first is the version, and has none
    if (_server->answers)
    {
        into[5] = (uint8_t)(id >> 24);
        into[6] = (uint8_t)(id >> 16);
        into[7] = (uint8_t)(id >> 8);
        into[8] = (uint8_t)id;
    }

    memcpy(into + 5 + ids,
           from + 3,
           size);
    _server->frame_size = 4u + body;
    _server->at         += 3u + size;
    _server->answers    = true;

    return;
}

/**
 * @brief The server's read: a piece of a reply, or of the stream.
 *
 * @param[in,out] _connection  the server.
 * @param[out]    _buffer      receives the bytes.
 * @param[in]     _size        its size.
 * @return the count, and D_NET_OK; D_NET_ERROR_CLOSED once it is closed.
 */
static
struct dj_net_io_result
d_fuzz_sftp_read(
    struct dj_net_connection* _connection,
    void*                     _buffer,
    size_t                    _size
)
{
    struct dj_fuzz_sftp_server* const server =
        (struct dj_fuzz_sftp_server*)_connection;

    if (!server->open)
    {
        return d_net_io_result_make(0u,
                                    D_NET_ERROR_CLOSED);
    }

    // a reply that is read is followed by the next
    if ( (!server->raw) &&
         (server->frame_at == server->frame_size) )
    {
        d_fuzz_sftp_answer(server);
    }

    const uint8_t* const from = (server->raw)
                                ? (const uint8_t*)server->says.data + server->at
                                : server->frame + server->frame_at;
    size_t               take = (server->raw)
                                ? server->says.length - server->at
                                : server->frame_size - server->frame_at;

    take = (take < _size) ? take : _size;
    take = (take < server->piece) ? take : server->piece;

    if (take > 0u)
    {
        memcpy(_buffer,
               from,
               take);
    }

    if (server->raw)
    {
        server->at += take;
    }
    else
    {
        server->frame_at += take;
    }

    return d_net_io_result_make(take,
                                D_NET_OK);
}

/**
 * @brief Four bytes as a number, the first of them the largest.
 *
 * @param[in] _bytes  the bytes.
 * @return the number.
 */
static
uint32_t
d_fuzz_sftp_number(
    const uint8_t* _bytes
)
{
    return ((uint32_t)_bytes[0] << 24) |
           ((uint32_t)_bytes[1] << 16) |
           ((uint32_t)_bytes[2] << 8) |
           _bytes[3];
}

/**
 * @brief The server's write: takes it all, and the id of each request in it.
 *
 * @param[in,out] _connection  the server.
 * @param[in]     _data        the bytes.
 * @param[in]     _size        how many.
 * @return all of them, and D_NET_OK.
 */
static
struct dj_net_io_result
d_fuzz_sftp_write(
    struct dj_net_connection* _connection,
    const void*               _data,
    size_t                    _size
)
{
    struct dj_fuzz_sftp_server* const server =
        (struct dj_fuzz_sftp_server*)_connection;
    const uint8_t* const              data   = _data;

    // each byte: of a head, or of the rest of a request
    for (size_t at = 0u; at < _size; ++at)
    {
        if (server->skip > 0u)
        {
            --server->skip;

            continue;
        }

        server->head[server->head_size] = data[at];
        ++server->head_size;

        // a head that is whole: its length counts the type and the id
        if (server->head_size == D_FUZZ_SFTP_HEAD)
        {
            const uint32_t length = d_fuzz_sftp_number(server->head);

            d_fuzz_net_expect((server->count < D_FUZZ_SFTP_WAITING),
                              "the client does not ask without end");
            server->waiting[server->count] =
                d_fuzz_sftp_number(server->head + 5);
            ++server->count;
            server->skip      = (length > 5u) ? length - 5u : 0u;
            server->head_size = 0u;
        }
    }

    return d_net_io_result_make(_size,
                                D_NET_OK);
}

/**
 * @brief Whether the server is open.
 *
 * @param[in] _connection  the server.
 * @return true until it is closed; false after.
 */
static
bool
d_fuzz_sftp_is_open(
    const struct dj_net_connection* _connection
)
{
    return ((const struct dj_fuzz_sftp_server*)_connection)->open;
}

/**
 * @brief Closes the server.
 *
 * @param[in,out] _connection  the server.
 */
static
void
d_fuzz_sftp_close(
    struct dj_net_connection* _connection
)
{
    ((struct dj_fuzz_sftp_server*)_connection)->open = false;

    return;
}

/**
 * @brief Takes what is downloaded.
 *
 * @param[in,out] _context  how much so far.
 * @param[in]     _data     the bytes.
 * @param[in]     _size     how many.
 * @return D_SFTP_OK, until there has been enough.
 */
static
enum dj_sftp_error
d_fuzz_sftp_sink(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    size_t* const total = _context;

    d_fuzz_net_read(_data,
                    _size);
    *total += _size;

    return (*total > D_FUZZ_SFTP_MOST) ? D_SFTP_ERROR_FAILURE : D_SFTP_OK;
}

/**
 * @brief Gives what is uploaded.
 *
 * @param[in,out] _context   how much is left.
 * @param[out]    _buffer    receives it.
 * @param[in]     _capacity  its size.
 * @param[out]    _out_size  receives how much there is.
 * @return D_SFTP_OK.
 */
static
enum dj_sftp_error
d_fuzz_sftp_source(
    void*   _context,
    void*   _buffer,
    size_t  _capacity,
    size_t* _out_size
)
{
    size_t* const left = _context;
    const size_t  give = (*left < _capacity) ? *left : _capacity;

    memset(_buffer,
           'y',
           give);
    *left     -= give;
    *_out_size = give;

    return D_SFTP_OK;
}

/**
 * @brief Takes a folder's name.
 *
 * @param[in,out] _context  how many so far.
 * @param[in]     _entry    the name.
 * @return D_SFTP_OK, until there have been enough.
 */
static
enum dj_sftp_error
d_fuzz_sftp_entry(
    void*                      _context,
    const struct dj_sftp_name* _entry
)
{
    size_t* const total = _context;

    d_fuzz_net_read(_entry->filename.data,
                    _entry->filename.length);
    d_fuzz_net_read(_entry->longname.data,
                    _entry->longname.length);
    ++*total;

    return (*total > D_FUZZ_SFTP_MOST) ? D_SFTP_ERROR_FAILURE : D_SFTP_OK;
}

/**
 * @brief A file opened, read, looked at, flushed and closed.
 *
 * @param[in,out] _client  the client.
 */
static
void
d_fuzz_sftp_file(
    struct dj_sftp_client* _client
)
{
    struct dj_sftp_handle     handle      = {0};
    struct dj_sftp_attributes attributes  = {0};
    uint8_t                   buffer[300] = {0};
    size_t                    got         = 0u;

    if (d_sftp_client_open_file(_client,
                                "/f",
                                D_SFTP_OPEN_READ,
                                NULL,
                                &handle) != D_SFTP_OK)
    {
        return;
    }

    if (d_sftp_client_read(_client,
                           &handle,
                           0u,
                           buffer,
                           sizeof(buffer),
                           &got) == D_SFTP_OK)
    {
        d_fuzz_net_expect((got <= sizeof(buffer)),
                          "no more is read than there is room for");
    }

    (void)d_sftp_client_fstat(_client,
                              &handle,
                              &attributes);
    (void)d_sftp_client_fsync(_client,
                              &handle);
    (void)d_sftp_client_close_file(_client,
                                   &handle);

    return;
}

/**
 * @brief One thing of nine that a client does.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _which   which.
 * @param[in]     _room    the room for a path that comes back.
 */
static
void
d_fuzz_sftp_do(
    struct dj_sftp_client* _client,
    size_t                 _which,
    size_t                 _room
)
{
    char* const               path       = d_fuzz_net_room(_room);
    struct dj_sftp_attributes attributes = {0};
    size_t                    total      = 0u;

    switch (_which)
    {
        case 0u:
            if (d_sftp_client_realpath(_client,
                                       ".",
                                       path,
                                       _room) == D_SFTP_OK)
            {
                d_fuzz_net_expect((memchr(path,
                                          '\0',
                                          _room) != NULL),
                                  "a path ends in a NUL");
            }

            break;

        case 1u:
            (void)d_sftp_client_stat(_client,
                                     "/a",
                                     &attributes);
            break;

        case 2u:
            (void)d_sftp_client_list(_client,
                                     "/d",
                                     d_fuzz_sftp_entry,
                                     &total);
            break;

        case 3u:
            if (d_sftp_client_readlink(_client,
                                       "/l",
                                       path,
                                       _room) == D_SFTP_OK)
            {
                d_fuzz_net_expect((memchr(path,
                                          '\0',
                                          _room) != NULL),
                                  "a link's target ends in a NUL");
            }

            break;

        case 4u:
            (void)d_sftp_client_get(_client,
                                    "/f",
                                    d_fuzz_sftp_sink,
                                    &total);
            break;

        case 5u:
            total = 5000u;
            (void)d_sftp_client_put(_client,
                                    "/g",
                                    NULL,
                                    d_fuzz_sftp_source,
                                    &total);
            break;

        case 6u:
            d_fuzz_sftp_file(_client);
            break;

        case 7u:
            (void)d_sftp_client_rename(_client,
                                       "/a",
                                       "/b",
                                       ((_room & 1u) != 0u));
            break;

        default:
            (void)d_sftp_client_mkdir(_client,
                                      "/m",
                                      NULL);
            (void)d_sftp_client_symlink(_client,
                                        "/t",
                                        "/l");
            break;
    }

    free(path);

    return;
}

/*
LLVMFuzzerTestOneInput
  The server is in a block of its own: with its frame it is more than a
function should put on the stack.
*/
int
LLVMFuzzerTestOneInput(
    const uint8_t* _data,
    size_t         _size
)
{
    static const struct dj_net_connection_vtable vtable =
    {
        .read    = d_fuzz_sftp_read,
        .write   = d_fuzz_sftp_write,
        .is_open = d_fuzz_sftp_is_open,
        .close   = d_fuzz_sftp_close
    };

    struct dj_fuzz_net_input input  = {0};
    struct dj_sftp_client    client = {0};

    if (!d_fuzz_net_input_init(&input,
                               _data,
                               _size,
                               SIZE_MAX))
    {
        return 0;
    }

    struct dj_fuzz_sftp_server* const server = d_fuzz_net_room(sizeof(*server));

    memset(server,
           0,
           sizeof(*server));
    d_fuzz_net_expect(d_net_connection_init(&server->base,
                                            &vtable),
                      "a connection takes its table");
    server->says   = input.text;
    server->raw    = ((input.options & 0x80u) != 0u);
    server->piece  = ((input.options & 0x40u) != 0u) ? 3u : SIZE_MAX;
    server->newest = ((input.room & 0x80u) != 0u);
    server->open   = true;
    d_sftp_client_init(&client);

    if (d_sftp_client_open_connection(&client,
                                      &server->base) == D_SFTP_OK)
    {
        // three things, the later ones over what the earlier left
        for (size_t at = 0u; at < 3u; ++at)
        {
            d_fuzz_sftp_do(&client,
                           ((input.room & 0x7Fu) + (5u * at)) % 9u,
                           (input.options & 0x3Fu) + 1u);
        }
    }

    d_sftp_client_close(&client);
    free(server);
    d_fuzz_net_input_free(&input);

    return 0;
}
