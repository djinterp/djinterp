/*******************************************************************************
* djinterp [net]                                                    sftp_tests.c
*
* SFTP tests: the codec on its own; the client against an in-process server,
* which can answer out of order, read short, and break the protocol on
* purpose, over tcp.c's connection on a socket pair and over a channel of the
* toy SSH engine relaying to one; the client over connections that fail as
* told; and, when SFTP_TEST_PORT is set, the client over the SSH module
* against a real server.
*   Integration variables: SFTP_TEST_PORT (on 127.0.0.1), SFTP_TEST_USER,
* SFTP_TEST_KEY (a private key file), SFTP_TEST_DIR (a scratch directory the
* user may write), and SFTP_TEST_KNOWN_HOSTS (a file to record the host in).
* scripts/ci/sshd_up.sh starts OpenSSH's sshd and prints them.
*   The suite's section, d_tests_sftp, opens module sftp and runs each
* scenario as a test of its own; without the variables, the integration is
* a skipped test.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/sftp/sftp_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.29
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./sftp_tests.h"  // corresponding header
// std
#include <errno.h>    // errno, EINTR
#include <signal.h>   // signal, SIGPIPE
#include <stdbool.h>  // bool, true, false
#include <stddef.h>   // size_t
#include <stdio.h>    // snprintf
#include <stdlib.h>   // atoi, malloc, free
#include <string.h>   // memcmp, memcpy, memset, strlen
// POSIX
#include <arpa/inet.h>   // htonl
#include <netinet/in.h>  // struct sockaddr_in
#include <poll.h>        // poll, POLLIN
#include <pthread.h>     // pthread_create, pthread_join
#include <sys/socket.h>  // socketpair
#include <unistd.h>      // read, write, close
// djinterp
#include "../../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_copy
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // dj_net_connection
#include "../../../../../../inc/djinterp/modules/net/c/sftp/sftp.h"  // d_sftp_*
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh.h"    // d_ssh_*
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"  // dj_tcp_connection
#include "../net_tests_ssh_toy.h"  // the toy SSH engine
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t,
                                                             // uint8_t,
                                                             // uint64_t,
                                                             // uint16_t


// dj_internal_suite
//   variable: the suite d_tests_sftp records into; the tests' checks reach it
// through D_TESTS_SFTP_CHECK.
static struct dj_test_suite* dj_internal_suite = NULL;

// dj_internal_failed
//   variable: how many of this file's checks have failed, so its section can
// say whether its tests passed.
static size_t dj_internal_failed = 0u;

/**
 * @brief Counts a check that failed, and gives back whether it held.
 *
 * @param[in] _held  whether the check held.
 * @return `_held`.
 */
static
bool
d_tests_sftp_held(
    bool _held
)
{
    // a failure counts toward the section's result
    if (!_held)
    {
        ++dj_internal_failed;
    }

    return _held;
}

// D_TESTS_SFTP_CHECK
//   macro: one check of the open test, recorded with its condition's text,
// file and line.  A macro, so that the text and the line are the caller's.
#define D_TESTS_SFTP_CHECK(c)                                                  \
    d_tests_sftp_held(d_test_suite_check(dj_internal_suite,                    \
                                         ((c) ? true : false),                 \
                                         #c,                                   \
                                         __FILE__,                             \
                                         __LINE__))

/**
 * @brief The codec.
 *
 * Tests the following: - attributes written and read back the same, a regular
 * file's; permissions telling a directory, but not without their flag -
 * undefined flag bits refused, the record left empty; extended pairs skipped,
 * their flag dropped; attributes with extended pairs not written - a packet
 * begun and ended; framed whole, short, empty and too large; parsed, and a
 * short one refused - a status with its message and without, and statuses to
 * errors - a handle of 256 bytes read, and one of 257 refused - extensions:
 * known names set their bits, unknown ones skipped, and a cut list refused -
 * every error's string, and MESSAGE_TOO_LARGE's
 */
static
void
t_codec(void)
{
    struct dj_ssh_writer      w    = { 0 };
    struct dj_ssh_reader      r    = { 0 };
    struct dj_sftp_attributes a    = { 0 };
    struct dj_sftp_attributes b    = { 0 };
    size_t                    mark = 0;
    size_t                    size = 0;
    struct dj_sftp_packet     p    = { 0 };
    struct dj_sftp_handle     h    = { 0 };
    struct dj_pack_text       msg  = { 0 };
    uint32_t                  code = 0;
    uint32_t                  ext  = 0;
    d_ssh_writer_init(&w);
    d_sftp_attributes_init(&a);
    a.flags = D_SFTP_ATTR_SIZE | D_SFTP_ATTR_UIDGID | D_SFTP_ATTR_PERMISSIONS |
              D_SFTP_ATTR_ACMODTIME;
    a.size        = 0x123456789ull;
    a.uid         = 1000;
    a.gid         = 100;
    a.permissions = 0100644;
    a.atime       = 11;
    a.mtime       = 22;
    D_TESTS_SFTP_CHECK(d_sftp_write_attributes(&w,
                                               &a));
    d_ssh_reader_init(&r,
                      w.data,
                      w.size);
    D_TESTS_SFTP_CHECK( (d_sftp_read_attributes(&r,
                                                &b)) &&
                        (d_ssh_reader_done(&r)) );

    // member by member: the bytes between them are anyone's
    D_TESTS_SFTP_CHECK( (a.flags == b.flags)              &&
                        (a.size == b.size)                &&
                        (a.uid == b.uid)                  &&
                        (a.gid == b.gid)                  &&
                        (a.permissions == b.permissions)  &&
                        (a.atime == b.atime)              &&
                        (a.mtime == b.mtime) );
    D_TESTS_SFTP_CHECK( (d_sftp_attributes_is_regular(&b))     &&
                        (!d_sftp_attributes_is_directory(&b))  &&
                        (!d_sftp_attributes_is_symlink(&b)) );
    b.permissions = 0040755;
    D_TESTS_SFTP_CHECK(d_sftp_attributes_is_directory(&b));
    b.flags = 0;
    D_TESTS_SFTP_CHECK(!d_sftp_attributes_is_directory(&b));
    // undefined flag bits cannot be skipped, so the record is refused
    {
        static const unsigned char bad[] = { 0, 0, 0, 0x40, 1, 2, 3, 4 };
        d_ssh_reader_init(&r,
                          bad,
                          sizeof bad);
        D_TESTS_SFTP_CHECK( (!d_sftp_read_attributes(&r,
                                                     &b))  &&
                            (r.failed)                     &&
                            (b.flags == 0) );
    }
    // extended pairs are skipped, and the flag dropped
    {
        static const unsigned char ex[] = { 0x80, 0, 0,   0x01, 0, 0, 0, 0,  0,
                                            0,    0, 9,   0,    0, 0, 1, 0,  0,
                                            0,    1, 'k', 0,    0, 0, 1, 'v' };
        d_ssh_reader_init(&r,
                          ex,
                          sizeof ex);
        D_TESTS_SFTP_CHECK( (d_sftp_read_attributes(&r,
                                                    &b))   &&
                            (d_ssh_reader_done(&r))        &&
                            (b.flags == D_SFTP_ATTR_SIZE)  &&
                            (b.size == 9) );
    }
    a.flags |= D_SFTP_ATTR_EXTENDED;
    w.size   = 0;
    w.failed = false;
    D_TESTS_SFTP_CHECK(!d_sftp_write_attributes(&w,
                                                &a));
    // packets: begin/end, frame, parse
    w.size   = 0;
    w.failed = false;
    D_TESTS_SFTP_CHECK( (d_sftp_packet_begin(&w,
                                             D_SFTP_FXP_STAT,
                                             77,
                                             &mark))  &&
                        (d_ssh_write_cstring(&w,
                                             "/x"))   &&
                        (d_sftp_packet_end(&w,
                                           mark)) );
    D_TESTS_SFTP_CHECK( (d_sftp_packet_frame(w.data,
                                             w.size,
                                             &size) == D_SFTP_FRAME_COMPLETE) &&
                        (size == w.size) );
    D_TESTS_SFTP_CHECK( (d_sftp_packet_frame(w.data,
                                             w.size - 1,
                                             &size) ==
                         D_SFTP_FRAME_INCOMPLETE) &&
                        (d_sftp_packet_frame(w.data,
                                             3,
                                             &size) ==
                         D_SFTP_FRAME_INCOMPLETE) );
    {
        static const unsigned char zero[] = { 0, 0, 0, 0 },
                                   huge[] = { 0, 0x04, 0, 1 };
        D_TESTS_SFTP_CHECK( (d_sftp_packet_frame(zero,
                                                 4,
                                                 &size) ==
                             D_SFTP_FRAME_MALFORMED) &&
                            (d_sftp_packet_frame(huge,
                                                 4,
                                                 &size) ==
                             D_SFTP_FRAME_MALFORMED) );
    }
    D_TESTS_SFTP_CHECK( (d_sftp_packet_parse(w.data + 4,
                                             w.size - 4,
                                             &p) == D_SFTP_OK)  &&
                        (p.type == D_SFTP_FXP_STAT)             &&
                        (p.id == 77)                            &&
                        (d_ssh_reader_remaining(&p.body) == 6) );
    D_TESTS_SFTP_CHECK(d_sftp_packet_parse(w.data + 4,
                                           3,
                                           &p) ==
                       D_SFTP_ERROR_PROTOCOL);
    // status with and without its message
    {
        static const unsigned char st[]   = { 0,   0,   0,   2,   0, 0, 0, 4,
                                              'g', 'o', 'n', 'e', 0, 0, 0, 0 },
                                   bare[] = { 0, 0, 0, 1 };
        d_ssh_reader_init(&r,
                          st,
                          sizeof st);
        D_TESTS_SFTP_CHECK( (d_sftp_read_status(&r,
                                                &code,
                                                &msg) == D_SFTP_OK)  &&
                            (code == 2)                              &&
                            (msg.length == 4)                        &&
                            (!memcmp(msg.data,
                                     "gone",
                                     4)) );
        d_ssh_reader_init(&r,
                          bare,
                          sizeof bare);
        D_TESTS_SFTP_CHECK( (d_sftp_read_status(&r,
                                                &code,
                                                &msg) == D_SFTP_OK)  &&
                            (code == 1)                              &&
                            (msg.length == 0) );
    }
    D_TESTS_SFTP_CHECK( (d_sftp_error_from_status(3) ==
                         D_SFTP_ERROR_PERMISSION_DENIED) &&
                        (d_sftp_error_from_status(11) ==
                         D_SFTP_ERROR_FAILURE) );
    // a handle longer than 256 bytes is malformed
    w.size   = 0;
    w.failed = false;
    {
        unsigned char big[300];  // filled before it is read
        memset(big,
               'h',
               sizeof big);
        D_TESTS_SFTP_CHECK(d_ssh_write_string(&w,
                                              big,
                                              256));
        d_ssh_reader_init(&r,
                          w.data,
                          w.size);
        D_TESTS_SFTP_CHECK( (d_sftp_read_handle(&r,
                                                &h) == D_SFTP_OK) &&
                            (h.length == 256) );
        w.size = 0;
        D_TESTS_SFTP_CHECK(d_ssh_write_string(&w,
                                              big,
                                              257));
        d_ssh_reader_init(&r,
                          w.data,
                          w.size);
        D_TESTS_SFTP_CHECK(d_sftp_read_handle(&r,
                                              &h) == D_SFTP_ERROR_PROTOCOL);
    }
    // extensions: known names set bits, unknown ones are skipped
    w.size   = 0;
    w.failed = false;
    D_TESTS_SFTP_CHECK( (d_ssh_write_cstring(&w,
                                             "posix-rename@openssh.com"))  &&
                        (d_ssh_write_cstring(&w,
                                             "1"))                         &&
                        (d_ssh_write_cstring(&w,
                                             "x@y"))                       &&
                        (d_ssh_write_cstring(&w,
                                             ""))                          &&
                        (d_ssh_write_cstring(&w,
                                             "limits@openssh.com"))        &&
                        (d_ssh_write_cstring(&w,
                                             "1")) );
    d_ssh_reader_init(&r,
                      w.data,
                      w.size);
    D_TESTS_SFTP_CHECK( (d_sftp_read_extensions(&r,
                                                &ext) == D_SFTP_OK) &&
                        (ext == (D_SFTP_EXT_POSIX_RENAME |
                                 D_SFTP_EXT_LIMITS)) );
    d_ssh_reader_init(&r,
                      w.data,
                      w.size - 1);
    D_TESTS_SFTP_CHECK(d_sftp_read_extensions(&r,
                                              &ext) ==
                       D_SFTP_ERROR_PROTOCOL);

    // every error up to the last has a phrase
    for (int e = 0; e <= 8; e++)
    {
        D_TESTS_SFTP_CHECK(d_sftp_error_string((enum dj_sftp_error)e)[0] !=
                           '\0');
    }

    D_TESTS_SFTP_CHECK(
        strcmp(d_sftp_error_string(D_SFTP_ERROR_MESSAGE_TOO_LARGE),
               "too large") == 0);
    d_ssh_writer_free(&w);

    return;
}

// dj_tests_sftp_file
//   struct: a file or directory the in-process server holds: its name, contents
// and permissions, and whether its slot is in use.
struct dj_tests_sftp_file
{
    char           name[128];
    unsigned char* data;
    size_t         size;
    size_t         cap;
    uint32_t       perm;
    int            used;
    int            dir;
};

// dj_tests_sftp_fake
//   struct: the in-process server: its end of the socket pair and its thread,
// how it is told to behave, its files, and the replies it holds back to
// reorder; it counts its reads and writes, and how often it reordered or
// shortened one.
struct dj_tests_sftp_fake
{
    int       fd;
    pthread_t thread;

    struct
    {
        uint32_t version;
        uint32_t read_limit;
        uint32_t short_read;
        int      limits;
        int      reorder;
        int      bad_id;
        int      huge;
        int      bad_attrs;
    } cfg;
    struct dj_tests_sftp_file files[16];
    int                       listed;
    unsigned char*            queue[64];
    size_t                    queue_size[64];
    size_t                    queued;
    int                       reads;
    int                       writes;
    int                       reordered;
    int                       shortened;
};

/**
 * @brief Reads a big-endian 32-bit integer from four octets.
 *
 * @param[in] _p  the four octets.
 * @return the integer.
 */
static
uint32_t
be32(
    const unsigned char* _p
)
{
    return ((uint32_t)_p[0] << 24) | ((uint32_t)_p[1] << 16) |
           ((uint32_t)_p[2] << 8) | _p[3];
}

/**
 * @brief Reads exactly the octets asked for from a descriptor, across short
 *        reads; false at the end of the stream or on an error.
 *
 * @param[in]  _fd  the descriptor.
 * @param[out] _b   receives the octets.
 * @param[in]  _n   how many.
 * @return 1 when every octet arrived; 0 at the end of the stream or on an
 *         error.
 */
static
int
read_exact(
    int    _fd,
    void*  _b,
    size_t _n
)
{
    size_t got = 0;

    // until every byte has come
    while (got < _n)
    {
        const ssize_t r = read(_fd,
                               (char*)_b + got,
                               _n - got);

        // a signal is no failure: read again
        if ( (r < 0) &&
             (errno == EINTR) )
        {
            continue;
        }

        // the end, or a failure, before the bytes came
        if (r <= 0)
        {
            return 0;
        }

        got += (size_t)r;
    }

    return 1;
}

/**
 * @brief Writes every octet to a descriptor, across short writes; false on an
 *        error.
 *
 * @param[in] _fd  the descriptor.
 * @param[in] _b   the octets.
 * @param[in] _n   how many.
 * @return 1 when every octet was written; 0 on an error.
 */
static
int
write_all(
    int         _fd,
    const void* _b,
    size_t      _n
)
{
    size_t done = 0;

    // until every byte has gone
    while (done < _n)
    {
        const ssize_t r = write(_fd,
                                (const char*)_b + done,
                                _n - done);

        // a signal is no failure: write again
        if ( (r < 0) &&
             (errno == EINTR) )
        {
            continue;
        }

        // nothing written, or a failure
        if (r <= 0)
        {
            return 0;
        }

        done += (size_t)r;
    }

    return 1;
}

/**
 * @brief Starts a packet in the writer: a length to fill in later, the type,
 *        and the request id.
 *
 * @param[in,out] _w     the writer the packet is built in.
 * @param[in]     _type  the packet's type.
 * @param[in]     _id    the request's id.
 */
static
void
fs_begin(
    struct dj_ssh_writer* _w,
    uint8_t               _type,
    uint32_t              _id
)
{
    _w->size   = 0;
    _w->failed = false;
    (void)d_ssh_write_uint32(_w,
                             0);
    (void)d_ssh_write_byte(_w,
                           _type);
    (void)d_ssh_write_uint32(_w,
                             _id);

    return;
}

/**
 * @brief Sends the replies held back, newest first, so the client sees them out
 *        of order.
 *
 * @param[in,out] _f  the in-process server.
 */
static
void
fs_flush(
    struct dj_tests_sftp_fake* _f
)
{
    // newest first, so the client sees them out of order
    for (size_t i = _f->queued; i > 0; i--)
    {
        write_all(_f->fd,
                  _f->queue[i - 1],
                  _f->queue_size[i - 1]);
        free(_f->queue[i - 1]);
    }

    _f->reordered += (_f->queued > 1);
    _f->queued = 0;

    return;
}

/**
 * @brief Fills in the packet's length and sends it; with reordering on, a reply
 *        that may be reordered is held back instead, up to 64 of them.
 *
 * @param[in,out] _f            the in-process server.
 * @param[in,out] _w            the writer the packet is built in.
 * @param[in]     _reorderable  whether the reply may be held back and
 *                              reordered.
 */
static
void
fs_send(
    struct dj_tests_sftp_fake* _f,
    struct dj_ssh_writer*      _w,
    int                        _reorderable
)
{
    const size_t n = _w->size - 4;
    _w->data[0] = (unsigned char)(n >> 24);
    _w->data[1] = (unsigned char)(n >> 16);
    _w->data[2] = (unsigned char)(n >> 8);
    _w->data[3] = (unsigned char)n;

    // held back, when reordering and room allow
    if ( (_f->cfg.reorder)  &&
         (_reorderable)     &&
         (_f->queued < 64) )
    {
        _f->queue[_f->queued] = malloc(_w->size);
        memcpy(_f->queue[_f->queued],
               _w->data,
               _w->size);
        _f->queue_size[_f->queued++] = _w->size;

        return;
    }

    fs_flush(_f);
    write_all(_f->fd,
              _w->data,
              _w->size);

    return;
}

/**
 * @brief Sends a STATUS reply with its code and message.
 *
 * @param[in,out] _f            the in-process server.
 * @param[in,out] _w            the writer the packet is built in.
 * @param[in]     _id           the request's id.
 * @param[in]     _code         the status code.
 * @param[in]     _text         the message.
 * @param[in]     _reorderable  whether the reply may be held back and
 *                              reordered.
 */
static
void
fs_status(
    struct dj_tests_sftp_fake* _f,
    struct dj_ssh_writer*      _w,
    uint32_t                   _id,
    uint32_t                   _code,
    const char*                _text,
    int                        _reorderable
)
{
    fs_begin(_w,
             D_SFTP_FXP_STATUS,
             _id);
    (void)d_ssh_write_uint32(_w,
                             _code);
    (void)d_ssh_write_cstring(_w,
                              _text);
    (void)d_ssh_write_cstring(_w,
                              "");
    fs_send(_f,
            _w,
            _reorderable);

    return;
}

/**
 * @brief The open file of a name, among the 16 slots.
 *
 * @param[in,out] _f     the in-process server.
 * @param[in]     _name  the name's octets.
 * @param[in]     _len   how many.
 * @return the file; NULL for none.
 */
static
struct dj_tests_sftp_file*
fs_find(
    struct dj_tests_sftp_fake* _f,
    const unsigned char*       _name,
    size_t                     _len
)
{
    // each of the sixteen slots
    for (int i = 0; i < 16; i++)
    {
        // a file in use, named exactly so
        if ( (_f->files[i].used)                  &&
             (strlen(_f->files[i].name) == _len)  &&
             (!memcmp(_f->files[i].name,
                      _name,
                      _len)) )
        {
            return &_f->files[i];
        }
    }

    return NULL;
}

/**
 * @brief A file in the first free slot of 16.
 *
 * @param[in,out] _f     the in-process server.
 * @param[in]     _name  the name's octets.
 * @param[in]     _len   how many.
 * @param[in]     _dir   whether it is a directory.
 * @return the file; NULL when every slot is taken.
 */
static
struct dj_tests_sftp_file*
fs_create(
    struct dj_tests_sftp_fake* _f,
    const unsigned char*       _name,
    size_t                     _len,
    int                        _dir
)
{
    // the first free slot
    for (int i = 0; i < 16; i++)
    {
        // a free slot, and a name that fits it
        if ( (!_f->files[i].used) &&
             (_len < 128) )
        {
            struct dj_tests_sftp_file* x = &_f->files[i];
            memset(x,
                   0,
                   sizeof *x);
            memcpy(x->name,
                   _name,
                   _len);
            x->used = 1;
            x->dir  = _dir;
            x->perm = _dir ? 0040755 : 0100644;

            return x;
        }
    }

    return NULL;
}

/**
 * @brief Writes a file's attributes as the version spoken lays them out.
 *
 * @param[in,out] _w    the writer the packet is built in.
 * @param[in]     _x    the file.
 * @param[in]     _bad  whether to write a flag no version knows, in place of
 *                      the size and permissions.
 */
static
void
fs_attrs(
    struct dj_ssh_writer*            _w,
    const struct dj_tests_sftp_file* _x,
    int                              _bad
)
{
    (void)d_ssh_write_uint32(
              _w,
              _bad ? 0x40u : (D_SFTP_ATTR_SIZE | D_SFTP_ATTR_PERMISSIONS));
    (void)d_ssh_write_uint64(_w,
                             _x->size);
    (void)d_ssh_write_uint32(_w,
                             _x->perm);

    return;
}

/**
 * @brief The file a handle names - "F" and a slot below 16 that is in use - or
 *        NULL.
 *
 * @param[in,out] _f  the in-process server.
 * @param[in]     _h  the handle's octets.
 * @param[in]     _n  how many.
 * @return the file; NULL for a handle that names none.
 */
static
struct dj_tests_sftp_file*
fs_handle(
    struct dj_tests_sftp_fake* _f,
    const unsigned char*       _h,
    size_t                     _n
)
{
    return ( (_h)            &&
             (_n == 2)       &&
             (_h[0] == 'F')  &&
             (_h[1] < 16)    &&
             (_f->files[_h[1]].used) )
               ? &_f->files[_h[1]]
               : NULL;
}

/**
 * @brief Whether input waits on a descriptor within 30 milliseconds.
 *
 * @param[in] _fd  the descriptor.
 * @return 1 when input waits; 0 otherwise.
 */
static
int
input_pending(
    int _fd
)
{
    struct pollfd p = { _fd, POLLIN, 0 };

    return poll(&p,
                1,
                30) > 0;
}

/**
 * @brief The in-process server, on its own thread: the version exchange, then
 *        one request after another until the client goes, each answered as the
 *        configuration says - out of order, short, or broken on purpose.
 *
 * @param[in,out] _arg  the server, as the thread was given it.
 * @return NULL, always.
 *
 * Its dispatch has one branch for each kind of request; those that read and
 * write a file nest past four levels there.
 */
static
void*
fs_main(
    void* _arg
)
{
    struct dj_tests_sftp_fake* f = _arg;
    struct dj_ssh_writer       w = { 0 };
    d_ssh_writer_init(&w);

    // a packet at a time, until the client's end closes
    for (;;)
    {
        unsigned char head[4];  // filled before it is read

        // the client's end closed: the server stops
        if (!read_exact(f->fd,
                        head,
                        4))
        {
            break;
        }

        const size_t   n   = be32(head);
        unsigned char* pkt = malloc(n);

        // no room for the packet, or the packet cut short
        if ( (!pkt) ||
             (!read_exact(f->fd,
                          pkt,
                          n)) )
        {
            free(pkt);
            break;
        }

        struct dj_ssh_reader r    = { 0 };
        uint8_t              type = 0;
        uint32_t             id   = 0;
        d_ssh_reader_init(&r,
                          pkt,
                          n);
        (void)d_ssh_read_byte(&r,
                              &type);
        (void)d_ssh_read_uint32(&r,
                                &id);
        const unsigned char *      s1 = NULL, *s2 = NULL;
        size_t                     l1 = 0;
        size_t                     l2 = 0;
        struct dj_tests_sftp_file* x  = NULL;

        // INIT gets the version and the extensions this fake offers
        if (type == D_SFTP_FXP_INIT)
        {
            fs_begin(&w,
                     D_SFTP_FXP_VERSION,
                     f->cfg.version);
            (void)d_ssh_write_cstring(&w,
                                      "posix-rename@openssh.com");
            (void)d_ssh_write_cstring(&w,
                                      "1");
            (void)d_ssh_write_cstring(&w,
                                      "fsync@openssh.com");
            (void)d_ssh_write_cstring(&w,
                                      "1");

            // limits@openssh.com only in the rounds that test it
            if (f->cfg.limits)
            {
                (void)d_ssh_write_cstring(&w,
                                          "limits@openssh.com");
                (void)d_ssh_write_cstring(&w,
                                          "1");
            }

            fs_send(f,
                    &w,
                    0);
        }
        else if (f->cfg.huge)
        {
            static const unsigned char h[4] = { 0x7f, 0xff, 0xff, 0xff };
            write_all(f->fd,
                      h,
                      4);
        }
        else if (type == D_SFTP_FXP_EXTENDED)
        {
            (void)d_ssh_read_string(&r,
                                    &s1,
                                    &l1);

            // the one extension request it answers
            if ( (l1 == 18) &&
                 (!memcmp(s1,
                          "limits@openssh.com",
                          18)) )
            {
                fs_begin(&w,
                         D_SFTP_FXP_EXTENDED_REPLY,
                         id);
                (void)d_ssh_write_uint64(&w,
                                         34000);
                (void)d_ssh_write_uint64(&w,
                                         f->cfg.read_limit);
                (void)d_ssh_write_uint64(&w,
                                         30000);
                (void)d_ssh_write_uint64(&w,
                                         64);
                fs_send(f,
                        &w,
                        0);
            }
            else if ( (l1 == 24) &&
                      (!memcmp(s1,
                               "posix-rename@openssh.com",
                               24)) )
            {
                (void)d_ssh_read_string(&r,
                                        &s1,
                                        &l1);
                (void)d_ssh_read_string(&r,
                                        &s2,
                                        &l2);
                struct dj_tests_sftp_file* from = fs_find(f,
                                                          s1,
                                                          l1);
                struct dj_tests_sftp_file* to   = fs_find(f,
                                                          s2,
                                                          l2);

                // a rename over another file replaces it
                if ( (from)  &&
                     (to)    &&
                     (to != from) )
                {
                    free(to->data);
                    to->used = 0;
                }

                if (!from)
                {
                    fs_status(f,
                              &w,
                              id,
                              2,
                              "no such file",
                              0);
                }
                else
                {
                    memset(from->name,
                           0,
                           128);
                    memcpy(from->name,
                           s2,
                           l2);
                    fs_status(f,
                              &w,
                              id,
                              0,
                              "ok",
                              0);
                }
            }
            else
            {
                fs_status(f,
                          &w,
                          id,
                          0,
                          "ok",
                          0);  // fsync
            }
        }
        else if (type == D_SFTP_FXP_OPEN)
        {
            uint32_t                  pflags = 0;
            struct dj_sftp_attributes a      = { 0 };
            (void)d_ssh_read_string(&r,
                                    &s1,
                                    &l1);
            (void)d_ssh_read_uint32(&r,
                                    &pflags);
            (void)d_sftp_read_attributes(&r,
                                         &a);
            x = fs_find(f,
                        s1,
                        l1);

            // a missing file is made when CREATE asks
            if ( (!x) &&
                 (pflags & D_SFTP_OPEN_CREATE) )
            {
                x = fs_create(f,
                              s1,
                              l1,
                              0);

                // with the permissions the client sent, as a regular file
                if ( (x) &&
                     (a.flags & D_SFTP_ATTR_PERMISSIONS) )
                {
                    x->perm = 0100000u | (a.permissions & 07777u);
                }
            }

            // no such file: status 2
            if (!x)
            {
                fs_status(f,
                          &w,
                          id,
                          2,
                          "no such file",
                          0);
                goto next;
            }

            // TRUNCATE empties what is there
            if (pflags & D_SFTP_OPEN_TRUNCATE)
            {
                x->size = 0;
            }

            fs_begin(&w,
                     D_SFTP_FXP_HANDLE,
                     id);
            {
                unsigned char hd[2] = { 'F', (unsigned char)(x - f->files) };
                (void)d_ssh_write_string(&w,
                                         hd,
                                         2);
            }
            fs_send(f,
                    &w,
                    0);
        }
        else if (type == D_SFTP_FXP_READ)
        {
            uint64_t off = 0;
            uint32_t len = 0;
            (void)d_ssh_read_string(&r,
                                    &s1,
                                    &l1);
            (void)d_ssh_read_uint64(&r,
                                    &off);
            (void)d_ssh_read_uint32(&r,
                                    &len);
            x = fs_handle(f,
                          s1,
                          l1);
            f->reads++;

            // a handle the server never gave: status 4
            if (!x)
            {
                fs_status(f,
                          &w,
                          id,
                          4,
                          "bad handle",
                          0);
                goto next;
            }

            // a read at or past the end: status 1, EOF
            if (off >= x->size)
            {
                fs_status(f,
                          &w,
                          id,
                          1,
                          "eof",
                          1);
                goto next;
            }

            size_t give = x->size - (size_t)off;

            // no more than the client asked for
            if (give > len)
            {
                give = len;  // off < size, so the cast is exact
            }

            if ( (f->cfg.short_read) &&
                 (give > f->cfg.short_read) )
            {
                give = f->cfg.short_read;  // the round asked for short reads
                f->shortened++;
            }

            fs_begin(&w,
                     D_SFTP_FXP_DATA,
                     id);
            (void)d_ssh_write_string(&w,
                                     x->data + off,
                                     give);
            fs_send(f,
                    &w,
                    1);
        }
        else if (type == D_SFTP_FXP_WRITE)
        {
            uint64_t off = 0;
            (void)d_ssh_read_string(&r,
                                    &s1,
                                    &l1);
            (void)d_ssh_read_uint64(&r,
                                    &off);
            (void)d_ssh_read_string(&r,
                                    &s2,
                                    &l2);
            x = fs_handle(f,
                          s1,
                          l1);
            f->writes++;

            // a handle the server never gave: status 4
            if (!x)
            {
                fs_status(f,
                          &w,
                          id,
                          4,
                          "bad handle",
                          0);
                goto next;
            }

            // a write past the room grows the file's buffer
            if (off + l2 > x->cap)
            {
                x->cap  = (size_t)(off + l2) * 2;
                x->data = realloc(x->data,
                                  x->cap);
            }

            memcpy(x->data + off,
                   s2,
                   l2);

            // and a write past the end, the file
            if (off + l2 > x->size)
            {
                x->size = (size_t)(off + l2);
            }

            fs_status(f,
                      &w,
                      id,
                      0,
                      "ok",
                      1);
        }
        else if ( (type == D_SFTP_FXP_CLOSE)    ||
                  (type == D_SFTP_FXP_SETSTAT)  ||
                  (type == D_SFTP_FXP_SYMLINK) )
        {
            fs_status(f,
                      &w,
                      id,
                      0,
                      "ok",
                      0);
        }
        else if ( (type == D_SFTP_FXP_STAT)   ||
                  (type == D_SFTP_FXP_LSTAT)  ||
                  (type == D_SFTP_FXP_FSTAT) )
        {
            (void)d_ssh_read_string(&r,
                                    &s1,
                                    &l1);
            x = (type == D_SFTP_FXP_FSTAT) ? fs_handle(f,
                                                       s1,
                                                       l1)
                                           : fs_find(f,
                                                     s1,
                                                     l1);

            // no such file: status 2
            if (!x)
            {
                fs_status(f,
                          &w,
                          id,
                          2,
                          "No such file",
                          0);
                goto next;
            }

            fs_begin(&w,
                     D_SFTP_FXP_ATTRS,
                     f->cfg.bad_id ? id + 1000 : id);
            fs_attrs(&w,
                     x,
                     f->cfg.bad_attrs);
            fs_send(f,
                    &w,
                    0);
        }
        else if (type == D_SFTP_FXP_OPENDIR)
        {
            f->listed = 0;
            fs_begin(&w,
                     D_SFTP_FXP_HANDLE,
                     id);
            (void)d_ssh_write_cstring(&w,
                                      "D");
            fs_send(f,
                    &w,
                    0);
        }
        else if (type == D_SFTP_FXP_READDIR)
        {
            // one listing, then EOF
            if (f->listed)
            {
                fs_status(f,
                          &w,
                          id,
                          1,
                          "eof",
                          0);
                goto next;
            }

            uint32_t count = 0;

            // how many names the listing holds
            for (int i = 0; i < 16; i++)
            {
                count += (uint32_t)f->files[i].used;
            }

            fs_begin(&w,
                     D_SFTP_FXP_NAME,
                     id);
            (void)d_ssh_write_uint32(&w,
                                     count);
            for (int i = 0; i < 16; i++)
            {
                if (f->files[i].used)
                {
                    (void)d_ssh_write_cstring(&w,
                                              f->files[i].name);
                    (void)d_ssh_write_cstring(&w,
                                              "-rw-r--r-- long");
                    fs_attrs(&w,
                             &f->files[i],
                             0);
                }
            }

            f->listed = 1;
            fs_send(f,
                    &w,
                    0);
        }
        else if (type == D_SFTP_FXP_MKDIR)
        {
            (void)d_ssh_read_string(&r,
                                    &s1,
                                    &l1);

            // MKDIR on a name in use: status 4
            if (fs_find(f,
                        s1,
                        l1))
            {
                fs_status(f,
                          &w,
                          id,
                          4,
                          "exists",
                          0);
            }
            else
            {
                fs_create(f,
                          s1,
                          l1,
                          1);
                fs_status(f,
                          &w,
                          id,
                          0,
                          "ok",
                          0);
            }
        }
        else if ( (type == D_SFTP_FXP_REMOVE) ||
                  (type == D_SFTP_FXP_RMDIR) )
        {
            (void)d_ssh_read_string(&r,
                                    &s1,
                                    &l1);
            x = fs_find(f,
                        s1,
                        l1);

            // no such file: status 2
            if (!x)
            {
                fs_status(f,
                          &w,
                          id,
                          2,
                          "no such file",
                          0);
            }
            else
            {
                free(x->data);
                x->used = 0;
                fs_status(f,
                          &w,
                          id,
                          0,
                          "ok",
                          0);
            }
        }
        else if (type == D_SFTP_FXP_RENAME)
        {
            (void)d_ssh_read_string(&r,
                                    &s1,
                                    &l1);
            (void)d_ssh_read_string(&r,
                                    &s2,
                                    &l2);
            x = fs_find(f,
                        s1,
                        l1);
            if (!x)
            {
                fs_status(f,
                          &w,
                          id,
                          2,
                          "no such file",
                          0);
            }
            else if (fs_find(f,
                             s2,
                             l2))
            {
                fs_status(f,
                          &w,
                          id,
                          4,
                          "target exists",
                          0);
            }
            else
            {
                memset(x->name,
                       0,
                       128);
                memcpy(x->name,
                       s2,
                       l2);
                fs_status(f,
                          &w,
                          id,
                          0,
                          "ok",
                          0);
            }
        }
        else if ( (type == D_SFTP_FXP_REALPATH) ||
                  (type == D_SFTP_FXP_READLINK) )
        {
            (void)d_ssh_read_string(&r,
                                    &s1,
                                    &l1);
            fs_begin(&w,
                     D_SFTP_FXP_NAME,
                     id);
            (void)d_ssh_write_uint32(&w,
                                     1);
            (void)d_ssh_write_cstring(
                &w,
                type == D_SFTP_FXP_REALPATH ? "/home/test" : "target.txt");
            (void)d_ssh_write_cstring(&w,
                                      "");
            (void)d_ssh_write_uint32(&w,
                                     0);
            fs_send(f,
                    &w,
                    0);
        }
        else
        {
            fs_status(f,
                      &w,
                      id,
                      8,
                      "unsupported",
                      0);
        }

        next:
        free(pkt);

        // held replies go once the client has nothing more to send
        if ( (f->queued) &&
             (!input_pending(f->fd)) )
        {
            fs_flush(f);
        }
    }

    fs_flush(f);
    d_ssh_writer_free(&w);

    return NULL;
}

// the client's end of the pair: tcp.c's connection over it, once fake_open
// has adopted it; otherwise a toy SSH channel may relay to it
static struct dj_tests_sftp_fake dj_internal_fake;
static int                       dj_internal_client_fd;
static struct dj_tcp_connection  dj_internal_conn;
static int                       dj_internal_adopted;
static struct dj_sftp_client     dj_internal_client;

/**
 * @brief Starts the in-process server on one end of a socket pair, speaking the
 *        version given, with its limits, reordering and short reads as asked.
 *
 * @param[in] _version     the version it speaks.
 * @param[in] _limits      whether it offers limits@openssh.com.
 * @param[in] _reorder     whether it reorders the replies it may.
 * @param[in] _short_read  how short its reads are; 0 for whole.
 * @return 1 when started; 0 otherwise.
 */
static
int
fake_start(
    uint32_t _version,
    int      _limits,
    int      _reorder,
    uint32_t _short_read
)
{
    int sv[2];  // filled before it is read
    memset(&dj_internal_fake,
           0,
           sizeof dj_internal_fake);
    dj_internal_adopted = 0;

    // no pair, no server
    if (socketpair(AF_UNIX,
                   SOCK_STREAM,
                   0,
                   sv))
    {
        return 0;
    }

    dj_internal_fake.fd             = sv[1];
    dj_internal_client_fd           = sv[0];
    dj_internal_fake.cfg.version    = _version;
    dj_internal_fake.cfg.limits     = _limits;
    dj_internal_fake.cfg.reorder    = _reorder;
    dj_internal_fake.cfg.short_read = _short_read;
    dj_internal_fake.cfg.read_limit = 20000;
    if (pthread_create(&dj_internal_fake.thread,
                       NULL,
                       fs_main,
                       &dj_internal_fake))
    {
        return 0;
    }

    d_sftp_client_init(&dj_internal_client);

    return 1;
}

/**
 * @brief Opens the client over the socket pair's other end, adopted as a TCP
 *        connection.
 *
 * @return the client's open; D_SFTP_ERROR_TRANSPORT when the socket cannot be
 *         adopted.
 */
static
enum dj_sftp_error
fake_open(void)
{
    dj_internal_adopted = 1;
    if (d_tcp_connection_adopt(&dj_internal_conn,
                               dj_internal_client_fd,
                               D_NET_PROTOCOL_UNIX) !=
        D_NET_OK)
    {
        return D_SFTP_ERROR_TRANSPORT;
    }

    return d_sftp_client_open_connection(&dj_internal_client,
                                         &dj_internal_conn.base);
}

/**
 * @brief Ends the session: the client leaves a caller's connection open, so
 *        closing its end ends the server's loop, and the thread is joined.
 */
static
void
fake_stop(void)
{
    // the client leaves a caller's connection open; closing its end ends the
    // server
    d_sftp_client_close(&dj_internal_client);

    // the client must leave an adopted connection open
    if (dj_internal_adopted)
    {
        D_TESTS_SFTP_CHECK(d_net_connection_is_open(&dj_internal_conn.base));
        d_tcp_connection_close(&dj_internal_conn);
    }
    else
    {
        close(dj_internal_client_fd);
    }

    pthread_join(dj_internal_fake.thread,
                 NULL);
    close(dj_internal_fake.fd);

    // every file the round made
    for (int i = 0; i < 16; i++)
    {
        if (dj_internal_fake.files[i].used)
        {
            free(dj_internal_fake.files[i].data);
        }
    }

    return;
}

// dj_tests_sftp_failing
//   struct: a connection that fails as told: reads serve `data`, then end
// (`read_error` D_NET_OK) or fail with it; writes fail with `write_error` once
// `budget` bytes have gone; closes count.
struct dj_tests_sftp_failing
{
    struct dj_net_connection base;
    const unsigned char*     data;
    size_t                   size;
    size_t                   at;
    size_t                   budget;
    size_t                   written;
    enum dj_net_error        read_error;
    enum dj_net_error        write_error;
    int                      closes;
};

/**
 * @brief A read of the failing connection: data from its script, then the
 *        failure it was told to give.
 *
 * @param[in,out] _c  the failing connection.
 * @param[out]    _b  receives the data.
 * @param[in]     _n  how many octets, at most.
 * @return the read's result.
 */
static
struct dj_net_io_result
fc_read(
    struct dj_net_connection* _c,
    void*                     _b,
    size_t                    _n
)
{
    struct dj_tests_sftp_failing* f    = (struct dj_tests_sftp_failing*)_c;
    const size_t                  left = f->size - f->at;

    // the script used up: nothing, and its read error
    if (left == 0)
    {
        return d_net_io_result_make(0,
                                    f->read_error);
    }

    if (_n > left)
    {
        _n = left;
    }

    memcpy(_b,
           f->data + f->at,
           _n);
    f->at += _n;

    return d_net_io_result_make(_n,
                                D_NET_OK);
}

/**
 * @brief A write of the failing connection: accepted until the failure it was
 *        told to give.
 *
 * @param[in,out] _c  the failing connection.
 * @param[in]     _d  the octets.
 * @param[in]     _n  how many.
 * @return the write's result.
 */
static
struct dj_net_io_result
fc_write(
    struct dj_net_connection* _c,
    const void*               _d,
    size_t                    _n
)
{
    struct dj_tests_sftp_failing* f = (struct dj_tests_sftp_failing*)_c;
    (void)_d;

    // past the write budget: nothing taken, and its error
    if (f->written + _n > f->budget)
    {
        return d_net_io_result_make(0,
                                    f->write_error);
    }

    f->written += _n;

    return d_net_io_result_make(_n,
                                D_NET_OK);
}

/**
 * @brief Whether the failing connection is open: until it is closed.
 *
 * @param[in] _c  the failing connection.
 * @return true if so; false otherwise.
 */
static
bool
fc_is_open(
    const struct dj_net_connection* _c
)
{
    return ((const struct dj_tests_sftp_failing*)_c)->closes == 0;
}

/**
 * @brief Counts the close.
 *
 * @param[in,out] _c  the failing connection.
 */
static
void
fc_close(
    struct dj_net_connection* _c
)
{
    ((struct dj_tests_sftp_failing*)_c)->closes++;

    return;
}

static const struct dj_net_connection_vtable FC_TABLE = {
    fc_read, fc_write, fc_is_open, fc_close, NULL, NULL, NULL, NULL, NULL
};
// a server's VERSION 3, with no extensions
static const unsigned char dj_internal_version3[] =
    { 0, 0, 0, 5, D_SFTP_FXP_VERSION, 0, 0, 0, 3 };

/**
 * @brief A failing connection: its operations, and how and when they fail.
 *
 * @param[out] _f            the failing connection.
 * @param[in]  _data         what it gives to read.
 * @param[in]  _size         how many octets.
 * @param[in]  _read_error   the error a read gives once the data is spent.
 * @param[in]  _budget       how many octets it accepts before writes fail.
 * @param[in]  _write_error  the error a write gives past `_budget`.
 */
static
void
fc_make(
    struct dj_tests_sftp_failing* _f,
    const unsigned char*          _data,
    size_t                        _size,
    enum dj_net_error             _read_error,
    size_t                        _budget,
    enum dj_net_error             _write_error
)
{
    memset(_f,
           0,
           sizeof *_f);
    D_TESTS_SFTP_CHECK(d_net_connection_init(&_f->base,
                                             &FC_TABLE));
    _f->data        = _data;
    _f->size        = _size;
    _f->read_error  = _read_error;
    _f->budget      = _budget;
    _f->write_error = _write_error;

    return;
}

/**
 * @brief Opening over a connection that fails: the error, its two causes, and
 *        the connection still the caller's.
 *
 * @param[in] _read_error   the error a read gives once the data is spent.
 * @param[in] _budget       how many octets it accepts before writes fail.
 * @param[in] _write_error  the error a write gives past `_budget`.
 * @param[in] _expected     the open's error expected.
 * @param[in] _cause        the network error expected as its cause.
 */
static
void
fc_open_fails(
    enum dj_net_error  _read_error,
    size_t             _budget,
    enum dj_net_error  _write_error,
    enum dj_sftp_error _expected,
    enum dj_net_error  _cause
)
{
    struct dj_tests_sftp_failing f = { 0 };
    fc_make(&f,
            NULL,
            0,
            _read_error,
            _budget,
            _write_error);
    d_sftp_client_init(&dj_internal_client);
    D_TESTS_SFTP_CHECK(d_sftp_client_open_connection(&dj_internal_client,
                                                     &f.base) ==
                       _expected);
    D_TESTS_SFTP_CHECK( (dj_internal_client.net_error == _cause)     &&
                        (dj_internal_client.ssh_status == D_SSH_OK)  &&
                        (d_sftp_error_from_net(_cause) == _expected) );
    D_TESTS_SFTP_CHECK( (!dj_internal_client.open)        &&
                        (!dj_internal_client.buffer)      &&
                        (!dj_internal_client.connection)  &&
                        (f.closes == 0)                   &&
                        (dj_internal_client.extensions == 0) );
    d_sftp_client_close(&dj_internal_client);
    D_TESTS_SFTP_CHECK( (f.closes == 0) &&
                        (dj_internal_client.net_error == _cause) );

    return;
}

/**
 * @brief A reply big enough that the buffer fills and empties many times:
 *        VERSION, then `count` STATUS replies to requests 1 on, each with a
 *        long message.
 *
 * @param[in]  _count  how many STATUS replies.
 * @param[out] _size   receives the reply's size.
 * @return the reply, for the caller to free; NULL when memory runs out.
 */
static
unsigned char*
fc_replies(
    size_t  _count,
    size_t* _size
)
{
    const size_t   each = 4 + 1 + 4 + 4 + 4 + 2000 + 4;
    unsigned char* data = malloc(sizeof dj_internal_version3 + _count * each);
    size_t         at   = sizeof dj_internal_version3;
    if (!data)
    {
        return NULL;
    }

    memcpy(data,
           dj_internal_version3,
           sizeof dj_internal_version3);

    // each a STATUS OK of its own id, padded by a 2,000-byte message
    for (size_t i = 0; i < _count; i++, at += each)
    {
        const uint32_t      n      = (uint32_t)(each - 4);
        const uint32_t      id     = (uint32_t)(i + 1);
        const unsigned char head[] = { (unsigned char)(n >> 24),
                                       (unsigned char)(n >> 16),
                                       (unsigned char)(n >> 8),
                                       (unsigned char)n,
                                       D_SFTP_FXP_STATUS,
                                       (unsigned char)(id >> 24),
                                       (unsigned char)(id >> 16),
                                       (unsigned char)(id >> 8),
                                       (unsigned char)id,
                                       0,
                                       0,
                                       0,
                                       0,
                                       0,
                                       0,
                                       0x07,
                                       0xd0 };
        memcpy(data + at,
               head,
               sizeof head);
        memset(data + at + sizeof head,
               'm',
               2000);
        memset(data + at + sizeof head + 2000,
               0,
               4);
    }

    *_size = at;

    return data;
}

/**
 * @brief Failing connections: opening over a connection that fails.
 *
 * Tests the following: - a read that times out TRANSPORT; a stream that ends
 * too soon or is reset CONNECTION_LOST; no memory OUT_OF_MEMORY; a protocol
 * failure TRANSPORT - a write aborted CONNECTION_LOST, and one denied TRANSPORT
 * - each with its net error, and the connection still the caller's
 */
static
void
t_failing(void)
{
    fc_open_fails(D_NET_ERROR_TIMED_OUT,
                  1000,
                  D_NET_OK,
                  D_SFTP_ERROR_TRANSPORT,
                  D_NET_ERROR_TIMED_OUT);
    fc_open_fails(D_NET_OK,
                  1000,
                  D_NET_OK,
                  D_SFTP_ERROR_CONNECTION_LOST,
                  D_NET_ERROR_CLOSED);  // ended too soon
    fc_open_fails(D_NET_ERROR_CONNECTION_RESET,
                  1000,
                  D_NET_OK,
                  D_SFTP_ERROR_CONNECTION_LOST,
                  D_NET_ERROR_CONNECTION_RESET);
    fc_open_fails(D_NET_ERROR_OUT_OF_MEMORY,
                  1000,
                  D_NET_OK,
                  D_SFTP_ERROR_OUT_OF_MEMORY,
                  D_NET_ERROR_OUT_OF_MEMORY);
    fc_open_fails(D_NET_ERROR_PROTOCOL,
                  1000,
                  D_NET_OK,
                  D_SFTP_ERROR_TRANSPORT,
                  D_NET_ERROR_PROTOCOL);
    fc_open_fails(D_NET_OK,
                  0,
                  D_NET_ERROR_CONNECTION_ABORTED,
                  D_SFTP_ERROR_CONNECTION_LOST,
                  D_NET_ERROR_CONNECTION_ABORTED);
    fc_open_fails(D_NET_OK,
                  0,
                  D_NET_ERROR_ACCESS_DENIED,
                  D_SFTP_ERROR_TRANSPORT,
                  D_NET_ERROR_ACCESS_DENIED);

    return;
}

/**
 * @brief Failing connections, continued: an open client's stream.
 *
 * Tests the following: - a stream failing beneath a request: TRANSPORT and its
 * net error, which close keeps, the connection left open - a new open forgets
 * the cause; a second open STATE; a stream that ends CONNECTION_LOST - the
 * version and extensions are the session's, gone when it closes; its last
 * status stays until a new session starts - a client open over a connection
 * opens no channel besides - a buffer filled and emptied many times over, a
 * partial packet moved to its front, each read held to the room left, a status
 * message cut to fit - initialization makes any client a closed one, its
 * diagnostics clear, and a null client is ignored
 */
static
void
t_failing_2(void)
{
    struct dj_tests_sftp_failing f = { 0 };
    struct dj_sftp_attributes    a = { 0 };

    // open, then the stream fails beneath a request; a new open forgets the
    // causes
    fc_make(&f,
            dj_internal_version3,
            sizeof dj_internal_version3,
            D_NET_ERROR_TIMED_OUT,
            1000,
            D_NET_OK);
    d_sftp_client_init(&dj_internal_client);

    const enum dj_sftp_error opened =
        d_sftp_client_open_connection(&dj_internal_client,
                                      &f.base);

    D_TESTS_SFTP_CHECK( (opened == D_SFTP_OK)      &&
                        (dj_internal_client.open)  &&
                        (dj_internal_client.version == 3) );
    D_TESTS_SFTP_CHECK( (dj_internal_client.connection == &f.base) &&
                        (dj_internal_client.net_error == D_NET_OK) );
    D_TESTS_SFTP_CHECK( (d_sftp_client_stat(&dj_internal_client,
                                            "x",
                                            &a) == D_SFTP_ERROR_TRANSPORT)  &&
                        (dj_internal_client.net_error ==
                         D_NET_ERROR_TIMED_OUT)                             &&
                        (dj_internal_client.ssh_status == D_SSH_OK) );
    d_sftp_client_close(&dj_internal_client);
    D_TESTS_SFTP_CHECK( (f.closes == 0)             &&
                        (!dj_internal_client.open)  &&
                        (dj_internal_client.net_error ==
                         D_NET_ERROR_TIMED_OUT) );
    fc_make(&f,
            dj_internal_version3,
            sizeof dj_internal_version3,
            D_NET_OK,
            1000,
            D_NET_OK);
    D_TESTS_SFTP_CHECK( (d_sftp_client_open_connection(&dj_internal_client,
                                                       &f.base) == D_SFTP_OK) &&
                        (dj_internal_client.net_error == D_NET_OK) );
    D_TESTS_SFTP_CHECK(d_sftp_client_open_connection(&dj_internal_client,
                                                     &f.base) ==
                       D_SFTP_ERROR_STATE);
    D_TESTS_SFTP_CHECK( (d_sftp_client_stat(&dj_internal_client,
                                            "x",
                                            &a) ==
                         D_SFTP_ERROR_CONNECTION_LOST) &&
                        (dj_internal_client.net_error == D_NET_ERROR_CLOSED) );
    d_sftp_client_close(&dj_internal_client);
    // a server's last status and its extensions belong to its session: a
    // closed client has neither, and a new session starts without them
    {
        static const unsigned char REPLIES[] = {
            0,   0,   0,   31,  D_SFTP_FXP_VERSION,
            0,   0,   0,   3,   0,
            0,   0,   17,  'f', 's',
            'y', 'n', 'c', '@', 'o',
            'p', 'e', 'n', 's', 's',
            'h', '.', 'c', 'o', 'm',
            0,   0,   0,   1,   '1',
            0,   0,   0,   21,  D_SFTP_FXP_STATUS,
            0,   0,   0,   1,   0,
            0,   0,   2,   0,   0,
            0,   4,   'g', 'o', 'n',
            'e', 0,   0,   0,   0
        };
        fc_make(&f,
                REPLIES,
                sizeof REPLIES,
                D_NET_OK,
                1000,
                D_NET_OK);
        D_TESTS_SFTP_CHECK( (d_sftp_client_open_connection(&dj_internal_client,
                                                           &f.base) ==
                             D_SFTP_OK)                        &&
                            (dj_internal_client.version == 3)  &&
                            (dj_internal_client.extensions ==
                             D_SFTP_EXT_FSYNC) );
        D_TESTS_SFTP_CHECK( (d_sftp_client_stat(&dj_internal_client,
                                                "x",
                                                &a) ==
                             D_SFTP_ERROR_NO_SUCH_FILE)            &&
                            (dj_internal_client.status_code == 2)  &&
                            (!strcmp(dj_internal_client.status_message,
                                     "gone")) );
        // a client open over a connection opens no channel besides
        {
            struct dj_ssh_session never = { 0 };
            memset(&never,
                   0,
                   sizeof never);
            D_TESTS_SFTP_CHECK( (d_sftp_client_open(&dj_internal_client,
                                                    &never) ==
                                 D_SFTP_ERROR_STATE)       &&
                                (dj_internal_client.open)  &&
                                (dj_internal_client.connection == &f.base) );
        }
        d_sftp_client_close(&dj_internal_client);
        D_TESTS_SFTP_CHECK( (dj_internal_client.version == 0)     &&
                            (dj_internal_client.extensions == 0)  &&
                            (dj_internal_client.status_code == 2) );
        fc_make(&f,
                dj_internal_version3,
                sizeof dj_internal_version3,
                D_NET_OK,
                1000,
                D_NET_OK);
        D_TESTS_SFTP_CHECK( (d_sftp_client_open_connection(&dj_internal_client,
                                                           &f.base) ==
                             D_SFTP_OK)                            &&
                            (dj_internal_client.status_code == 0)  &&
                            (dj_internal_client.status_message[0] == '\0') );
        d_sftp_client_close(&dj_internal_client);
    }
    // a buffer filled and emptied many times over, a partial packet moving to
    // its front each time, each read held to the room left
    {
        size_t         size  = 0;
        const size_t   count = (2 * D_SFTP_CLIENT_BUFFER_SIZE) / 2021 + 8;
        unsigned char* data  = fc_replies(count,
                                          &size);
        size_t         i     = 0;
        D_TESTS_SFTP_CHECK(data != NULL);
        if (data)
        {
            fc_make(&f,
                    data,
                    size,
                    D_NET_OK,
                    (size_t)-1,
                    D_NET_OK);
            D_TESTS_SFTP_CHECK(
                d_sftp_client_open_connection(&dj_internal_client,
                                              &f.base) == D_SFTP_OK);
            for (i = 0;
                 ( (i < count) &&
                   (d_sftp_client_mkdir(&dj_internal_client,
                                        "d",
                                        NULL) == D_SFTP_OK) );
                 i++)
            {
            }
            D_TESTS_SFTP_CHECK( (i == count)    &&
                                (f.at == size)  &&
                                (strlen(dj_internal_client.status_message) ==
                                 D_SFTP_MESSAGE_SIZE - 1) );
            d_sftp_client_close(&dj_internal_client);
            free(data);
        }
    }
    // initialization makes any client a closed one, its diagnostics clear
    {
        struct dj_sftp_client dirty = { 0 };
        memset(&dirty,
               0xA5,
               sizeof dirty);
        d_sftp_client_init(&dirty);
        D_TESTS_SFTP_CHECK( (!dirty.open)            &&
                            (!dirty.owns_channel)    &&
                            (!dirty.buffer)          &&
                            (!dirty.connection)      &&
                            (dirty.extensions == 0)  &&
                            (dirty.version == 0) );
        D_TESTS_SFTP_CHECK( (dirty.read_size == D_SFTP_CHUNK_SIZE)   &&
                            (dirty.write_size == D_SFTP_CHUNK_SIZE)  &&
                            (dirty.net_error == D_NET_OK)            &&
                            (dirty.ssh_status == D_SSH_OK) );
        D_TESTS_SFTP_CHECK( (dirty.status_code == 0) &&
                            (dirty.status_message[0] == '\0') );
        d_sftp_client_close(&dirty);
        d_sftp_client_init(NULL);
    }

    return;
}

// sinks and sources
static struct
{
    unsigned char* data;
    size_t         len;
    size_t         cap;
    size_t         fail_after;
} dj_internal_sink;

/**
 * @brief Collects a download in dj_internal_sink, failing once it holds as
 *        much as told to.
 *
 * @param[in] _c  the sink's context, unused.
 * @param[in] _d  the octets.
 * @param[in] _n  how many.
 * @return D_SFTP_OK; a failure once it holds as much as told to.
 */
static
enum dj_sftp_error
sink_mem(
    void*       _c,
    const void* _d,
    size_t      _n
)
{
    (void)_c;

    // a sink told to fail does so, with an error of the caller's
    if ( (dj_internal_sink.fail_after) &&
         (dj_internal_sink.len >= dj_internal_sink.fail_after) )
    {
        return D_SFTP_ERROR_FAILURE + 0x200;  // a caller's own error code
    }

    if (dj_internal_sink.len + _n > dj_internal_sink.cap)
    {
        dj_internal_sink.cap  = (dj_internal_sink.len + _n) * 2;
        dj_internal_sink.data = realloc(dj_internal_sink.data,
                                        dj_internal_sink.cap);
    }

    memcpy(dj_internal_sink.data + dj_internal_sink.len,
           _d,
           _n);
    dj_internal_sink.len += _n;

    return D_SFTP_OK;
}

// dj_tests_sftp_source
//   struct: an upload's octets, where it has got to, and the most a block may
// give, or 0 for no limit.
struct dj_tests_sftp_source
{
    const unsigned char* data;
    size_t               len;
    size_t               pos;
    size_t               step;
};

/**
 * @brief Gives an upload's octets from a source, a block at a time.
 *
 * @param[in,out] _c    the source.
 * @param[out]    _b    receives the octets.
 * @param[in]     _cap  the size of `_b`.
 * @param[out]    _out  receives how many were given.
 * @return D_SFTP_OK, always.
 */
static
enum dj_sftp_error
source_mem(
    void*   _c,
    void*   _b,
    size_t  _cap,
    size_t* _out
)
{
    struct dj_tests_sftp_source* s = _c;
    size_t                       n = s->len - s->pos;
    if (n > _cap)
    {
        n = _cap;
    }

    // a source that gives a step at a time
    if ( (s->step) &&
         (n > s->step) )
    {
        n = s->step;
    }

    memcpy(_b,
           s->data + s->pos,
           n);
    s->pos += n;
    *_out = n;

    return D_SFTP_OK;
}

static int dj_internal_entries;
static int dj_internal_saw_blob;

/**
 * @brief Counts a listing's entries, in dj_internal_entries.
 *
 * @param[in] _c  unused.
 * @param[in] _e  the entry.
 * @return D_SFTP_OK, always.
 */
static
enum dj_sftp_error
on_entry(
    void*                      _c,
    const struct dj_sftp_name* _e
)
{
    (void)_c;
    dj_internal_entries++;
    dj_internal_saw_blob |=
        ( (_e->filename.length == 4)  &&
          (!memcmp(_e->filename.data,
                   "blob",
                   4))                &&
          (_e->attributes.size == 300000) );

    return D_SFTP_OK;
}

static unsigned char dj_internal_blob[300000];

/**
 * @brief One round against the in-process server: an upload, its attributes, a
 *        download compared with it, a listing, and the file removed.
 *
 * @param[in] _reorder     whether the server reorders replies.
 * @param[in] _short_read  how short its reads are; 0 for whole.
 */
static
void
fake_transfer_round(
    int      _reorder,
    uint32_t _short_read
)
{
    struct dj_sftp_attributes   a          = { 0 };
    struct dj_tests_sftp_source s          =
        { dj_internal_blob, sizeof dj_internal_blob, 0, 0 };
    char                        path[64];  // filled before it is read
    struct dj_sftp_handle       h          = { 0 };
    size_t                      got        = 0;
    unsigned char               small[100];  // filled before it is read
    if (!fake_start(3,
                    1,
                    _reorder,
                    _short_read))
    {
        D_TESTS_SFTP_CHECK(0);

        return;
    }

    D_TESTS_SFTP_CHECK( (fake_open() == D_SFTP_OK) &&
                        (dj_internal_client.version == 3) );
    D_TESTS_SFTP_CHECK(
        dj_internal_client.extensions ==
        (D_SFTP_EXT_POSIX_RENAME | D_SFTP_EXT_FSYNC | D_SFTP_EXT_LIMITS));
    D_TESTS_SFTP_CHECK( (dj_internal_client.read_size == 20000) &&
                        (dj_internal_client.write_size == 30000) );
    D_TESTS_SFTP_CHECK(d_sftp_client_put(&dj_internal_client,
                                         "blob",
                                         NULL,
                                         source_mem,
                                         &s) ==
                       D_SFTP_OK);
    D_TESTS_SFTP_CHECK( (dj_internal_fake.files[0].size ==
                         sizeof dj_internal_blob) &&
                        (!memcmp(dj_internal_fake.files[0].data,
                                 dj_internal_blob,
                                 sizeof dj_internal_blob)) );
    dj_internal_sink.len = 0;
    D_TESTS_SFTP_CHECK( (d_sftp_client_get(&dj_internal_client,
                                           "blob",
                                           sink_mem,
                                           NULL) == D_SFTP_OK)             &&
                        (dj_internal_sink.len == sizeof dj_internal_blob)  &&
                        (!memcmp(dj_internal_sink.data,
                                 dj_internal_blob,
                                 sizeof dj_internal_blob)) );
    D_TESTS_SFTP_CHECK( (d_sftp_client_stat(&dj_internal_client,
                                            "blob",
                                            &a) == D_SFTP_OK)  &&
                        (a.size == sizeof dj_internal_blob)    &&
                        (d_sftp_attributes_is_regular(&a)) );

    const enum dj_sftp_error missing = d_sftp_client_stat(&dj_internal_client,
                                                          "missing",
                                                          &a);

    D_TESTS_SFTP_CHECK( (missing == D_SFTP_ERROR_NO_SUCH_FILE)  &&
                        (dj_internal_client.status_code == 2)   &&
                        (!strcmp(dj_internal_client.status_message,
                                 "No such file")) );
    D_TESTS_SFTP_CHECK( (d_sftp_client_mkdir(&dj_internal_client,
                                             "dir",
                                             NULL) == D_SFTP_OK) &&
                        (d_sftp_client_mkdir(&dj_internal_client,
                                             "dir",
                                             NULL) == D_SFTP_ERROR_FAILURE) );
    dj_internal_entries  = 0;
    dj_internal_saw_blob = 0;
    D_TESTS_SFTP_CHECK( (d_sftp_client_list(&dj_internal_client,
                                            ".",
                                            on_entry,
                                            NULL) == D_SFTP_OK)  &&
                        (dj_internal_entries == 2)               &&
                        (dj_internal_saw_blob) );
    D_TESTS_SFTP_CHECK( (d_sftp_client_realpath(&dj_internal_client,
                                                ".",
                                                path,
                                                sizeof path) == D_SFTP_OK) &&
                        (!strcmp(path,
                                 "/home/test")) );
    D_TESTS_SFTP_CHECK(d_sftp_client_realpath(&dj_internal_client,
                                              ".",
                                              path,
                                              5) ==
                       D_SFTP_ERROR_MESSAGE_TOO_LARGE);
    D_TESTS_SFTP_CHECK( (d_sftp_client_readlink(&dj_internal_client,
                                                "l",
                                                path,
                                                sizeof path) == D_SFTP_OK) &&
                        (!strcmp(path,
                                 "target.txt")) );
    D_TESTS_SFTP_CHECK(d_sftp_client_symlink(&dj_internal_client,
                                             "blob",
                                             "l") ==
                       D_SFTP_OK);
    D_TESTS_SFTP_CHECK(d_sftp_client_rename(&dj_internal_client,
                                            "blob",
                                            "dir",
                                            false) ==
                       D_SFTP_ERROR_FAILURE);
    D_TESTS_SFTP_CHECK( (d_sftp_client_rename(&dj_internal_client,
                                              "blob",
                                              "dir",
                                              true) == D_SFTP_OK)  &&
                        (d_sftp_client_stat(&dj_internal_client,
                                            "dir",
                                            &a) == D_SFTP_OK)      &&
                        (a.size == sizeof dj_internal_blob) );
    D_TESTS_SFTP_CHECK(d_sftp_client_open_file(&dj_internal_client,
                                               "dir",
                                               D_SFTP_OPEN_READ,
                                               NULL,
                                               &h) ==
                       D_SFTP_OK);
    D_TESTS_SFTP_CHECK( (d_sftp_client_read(&dj_internal_client,
                                            &h,
                                            1000,
                                            small,
                                            sizeof small,
                                            &got) == D_SFTP_OK)  &&
                        (got > 0)                                &&
                        (!memcmp(small,
                                 dj_internal_blob + 1000,
                                 got)) );
    D_TESTS_SFTP_CHECK( (d_sftp_client_read(&dj_internal_client,
                                            &h,
                                            sizeof dj_internal_blob,
                                            small,
                                            sizeof small,
                                            &got) == D_SFTP_ERROR_EOF) &&
                        (got == 0) );
    D_TESTS_SFTP_CHECK( (d_sftp_client_write(&dj_internal_client,
                                             &h,
                                             5,
                                             "XYZ",
                                             3) == D_SFTP_OK) &&
                        (!memcmp(dj_internal_fake.files[0].data + 5,
                                 "XYZ",
                                 3)) );
    D_TESTS_SFTP_CHECK( (d_sftp_client_fstat(&dj_internal_client,
                                             &h,
                                             &a) == D_SFTP_OK) &&
                        (a.size == sizeof dj_internal_blob) );
    D_TESTS_SFTP_CHECK( (d_sftp_client_fsync(&dj_internal_client,
                                             &h) == D_SFTP_OK) &&
                        (d_sftp_client_close_file(&dj_internal_client,
                                                  &h) == D_SFTP_OK) );
    // a sink that gives up: its own error, and the stream still in step
    dj_internal_sink.len        = 0;
    dj_internal_sink.fail_after = 50000;
    D_TESTS_SFTP_CHECK(d_sftp_client_get(&dj_internal_client,
                                         "dir",
                                         sink_mem,
                                         NULL) ==
                       D_SFTP_ERROR_FAILURE + 0x200);
    dj_internal_sink.fail_after = 0;
    D_TESTS_SFTP_CHECK( (d_sftp_client_stat(&dj_internal_client,
                                            "dir",
                                            &a) == D_SFTP_OK) &&
                        (a.size == sizeof dj_internal_blob) );
    D_TESTS_SFTP_CHECK( (d_sftp_client_remove(&dj_internal_client,
                                              "dir") == D_SFTP_OK) &&
                        (d_sftp_client_remove(&dj_internal_client,
                                              "dir") ==
                         D_SFTP_ERROR_NO_SUCH_FILE) );
    D_TESTS_SFTP_CHECK(
        d_sftp_client_put(&dj_internal_client,
                          "empty",
                          NULL,
                          source_mem,
                          &(struct dj_tests_sftp_source){ dj_internal_blob,
                                                          0, 0, 0 }) ==
        D_SFTP_OK);
    dj_internal_sink.len = 0;
    D_TESTS_SFTP_CHECK( (d_sftp_client_get(&dj_internal_client,
                                           "empty",
                                           sink_mem,
                                           NULL) == D_SFTP_OK) &&
                        (dj_internal_sink.len == 0) );
    fake_stop();
    D_TESTS_SFTP_CHECK(
        (dj_internal_fake.shortened > 0) ==
        (_short_read != 0));  // short reads exactly when asked for

    // a reordering round must have reordered
    if (_reorder)
    {
        D_TESTS_SFTP_CHECK(dj_internal_fake.reordered > 0);
    }

    // a short-read round must have read in more pieces
    if (_short_read)
    {
        D_TESTS_SFTP_CHECK(dj_internal_fake.reads >
                           (int)(sizeof dj_internal_blob / _short_read));
    }

    return;
}

/**
 * @brief The in-process server.
 *
 * Tests the following: - fake_transfer_round's four rounds: replies in order
 * and in reverse batches, reads whole and short - a server without the limits
 * extension leaves the default chunk sizes
 */
static
void
t_fake(void)
{
    // neighbouring bytes differ, and so does each 2 KiB block
    for (size_t i = 0; i < sizeof dj_internal_blob; i++)
    {
        dj_internal_blob[i] = (unsigned char)(i * 131u + (i >> 11));
    }

    fake_transfer_round(0,
                        0);     // in order, whole chunks
    fake_transfer_round(1,
                        0);     // replies in reverse batches
    fake_transfer_round(0,
                        7000);  // short reads
    fake_transfer_round(1,
                        7000);  // both
    // no limits extension: default chunks
    if (fake_start(3,
                   0,
                   0,
                   0))
    {
        D_TESTS_SFTP_CHECK( (fake_open() == D_SFTP_OK)  &&
                            (dj_internal_client.read_size ==
                             D_SFTP_CHUNK_SIZE)         &&
                            (dj_internal_client.write_size ==
                             D_SFTP_CHUNK_SIZE) );
        fake_stop();
    }

    return;
}

/**
 * @brief The in-process server, continued: refusals.
 *
 * Tests the following: - a version-2 server refused, the client left closed
 * without a buffer - a reply to another request, attributes that cannot be
 * read, and a length past the limit, each PROTOCOL - a client not open refused
 * as STATE, and a null one as an argument
 */
static
void
t_fake_2(void)
{
    struct dj_sftp_attributes a = { 0 };

    // a version-2 server is refused, and the client left closed
    if (fake_start(2,
                   0,
                   0,
                   0))
    {
        D_TESTS_SFTP_CHECK( (fake_open() == D_SFTP_ERROR_VERSION)  &&
                            (!dj_internal_client.open)             &&
                            (!dj_internal_client.buffer) );
        fake_stop();
    }

    // a reply to another request, attributes that cannot be read, a length past
    // the limit
    if (fake_start(3,
                   0,
                   0,
                   0))
    {
        dj_internal_fake.cfg.bad_id = 1;
        D_TESTS_SFTP_CHECK(fake_open() == D_SFTP_OK);
        {
            struct dj_tests_sftp_source s = { dj_internal_blob, 10, 0, 0 };
            D_TESTS_SFTP_CHECK(d_sftp_client_put(&dj_internal_client,
                                                 "f",
                                                 NULL,
                                                 source_mem,
                                                 &s) ==
                               D_SFTP_OK);
        }
        D_TESTS_SFTP_CHECK(d_sftp_client_stat(&dj_internal_client,
                                              "f",
                                              &a) ==
                           D_SFTP_ERROR_PROTOCOL);
        fake_stop();
    }

    if (fake_start(3,
                   0,
                   0,
                   0))
    {
        dj_internal_fake.cfg.bad_attrs = 1;
        D_TESTS_SFTP_CHECK(fake_open() == D_SFTP_OK);
        {
            struct dj_tests_sftp_source s = { dj_internal_blob, 10, 0, 0 };
            D_TESTS_SFTP_CHECK(d_sftp_client_put(&dj_internal_client,
                                                 "f",
                                                 NULL,
                                                 source_mem,
                                                 &s) ==
                               D_SFTP_OK);
        }
        D_TESTS_SFTP_CHECK(d_sftp_client_stat(&dj_internal_client,
                                              "f",
                                              &a) ==
                           D_SFTP_ERROR_PROTOCOL);
        fake_stop();
    }

    if (fake_start(3,
                   0,
                   0,
                   0))
    {
        D_TESTS_SFTP_CHECK(fake_open() == D_SFTP_OK);
        dj_internal_fake.cfg.huge = 1;
        D_TESTS_SFTP_CHECK(d_sftp_client_stat(&dj_internal_client,
                                              "f",
                                              &a) ==
                           D_SFTP_ERROR_PROTOCOL);
        fake_stop();
    }

    // arguments and sequence
    d_sftp_client_init(&dj_internal_client);
    D_TESTS_SFTP_CHECK( (d_sftp_client_stat(&dj_internal_client,
                                            "x",
                                            &a) == D_SFTP_ERROR_STATE) &&
                        (d_sftp_client_stat(NULL,
                                            "x",
                                            &a) ==
                         D_SFTP_ERROR_INVALID_ARGUMENT) );

    return;
}

/**
 * @brief The in-process server, continued: arguments.
 *
 * Tests the following: - a get without a sink refused - opening over no
 * connection, a bare one, or one that cannot close refused, as is a null
 * client, the client left closed - a closed client closed twice
 */
static
void
t_fake_3(void)
{
    D_TESTS_SFTP_CHECK(d_sftp_client_get(&dj_internal_client,
                                         "x",
                                         NULL,
                                         NULL) ==
                       D_SFTP_ERROR_INVALID_ARGUMENT);
    {
        struct dj_net_connection                     bare     = { NULL };
        static const struct dj_net_connection_vtable no_close = {
            fc_read, fc_write, fc_is_open, NULL, NULL, NULL, NULL, NULL, NULL
        };
        struct dj_net_connection                     half     = { &no_close };
        D_TESTS_SFTP_CHECK(d_sftp_client_open_connection(&dj_internal_client,
                                                         NULL) ==
                           D_SFTP_ERROR_INVALID_ARGUMENT);
        D_TESTS_SFTP_CHECK(d_sftp_client_open_connection(&dj_internal_client,
                                                         &bare) ==
                           D_SFTP_ERROR_INVALID_ARGUMENT);
        D_TESTS_SFTP_CHECK(d_sftp_client_open_connection(&dj_internal_client,
                                                         &half) ==
                           D_SFTP_ERROR_INVALID_ARGUMENT);
        D_TESTS_SFTP_CHECK( (d_sftp_client_open_connection(NULL,
                                                           &half) ==
                             D_SFTP_ERROR_INVALID_ARGUMENT) &&
                            (!dj_internal_client.open) );
    }
    d_sftp_client_close(&dj_internal_client);
    d_sftp_client_close(&dj_internal_client);

    return;
}

// over a channel of the toy SSH engine, relaying to the in-process server
static struct dj_tests_ssh_toy dj_internal_toy;
static struct dj_ssh_session   dj_internal_session;

/**
 * @brief Starts the in-process server behind the toy SSH engine, and opens an
 *        SSH session and an SFTP channel to it.
 *
 * @return 1 when started; 0 otherwise.
 */
static
int
toy_start(void)
{
    if (!fake_start(3,
                    1,
                    0,
                    0))
    {
        return 0;
    }

    d_tests_ssh_toy_init(&dj_internal_toy);
    dj_internal_toy.channels[0].relay = dj_internal_client_fd;

    return d_tests_ssh_toy_connect(&dj_internal_toy,
                                   &dj_internal_session);
}

/**
 * @brief Stops the in-process server and disconnects the SSH session.
 */
static
void
toy_stop(void)
{
    fake_stop();
    (void)d_ssh_disconnect(&dj_internal_session,
                           NULL);
    d_ssh_destroy(&dj_internal_session);

    return;
}

/**
 * @brief Over SSH: SFTP on a channel of the toy SSH server.
 *
 * Tests the following: - a whole session: the sftp subsystem asked for, the
 * extensions and read size taken, 100,000 bytes up and back the same, a second
 * open refused, and a close that sends EOF, closes and frees the channel - the
 * stream failing beneath a request: TRANSPORT, the channel's status beneath the
 * connection's error, the same on every later request, the session failed;
 * close frees the channel without closing it - the channel's output ending:
 * CONNECTION_LOST, the session still authenticated - a write the server timed
 * out on: TRANSPORT with TIMED_OUT - the session ending under the client:
 * CONNECTION_LOST, the channel gone with the session
 */
static
void
t_over_ssh(void)
{
    struct dj_sftp_attributes   a = { 0 };
    struct dj_tests_sftp_source s = { dj_internal_blob, 100000, 0, 0 };
    // a whole session: the subsystem asked for, data both ways, and a close
    // that sends EOF and closes and frees the channel
    if (toy_start())
    {
        D_TESTS_SFTP_CHECK( (d_sftp_client_open(&dj_internal_client,
                                                &dj_internal_session) ==
                             D_SFTP_OK)                        &&
                            (dj_internal_client.owns_channel)  &&
                            (dj_internal_client.connection ==
                             &dj_internal_client.channel.base) );
        D_TESTS_SFTP_CHECK( (!strcmp(dj_internal_toy.channels[0].request,
                                     "subsystem")) &&
                            (!strcmp(dj_internal_toy.channels[0].value,
                                     "sftp")) );
        D_TESTS_SFTP_CHECK( (dj_internal_client.extensions ==
                             (D_SFTP_EXT_POSIX_RENAME |
                              D_SFTP_EXT_FSYNC        |
                              D_SFTP_EXT_LIMITS)) &&
                            (dj_internal_client.read_size == 20000) );
        D_TESTS_SFTP_CHECK(d_sftp_client_put(&dj_internal_client,
                                             "blob",
                                             NULL,
                                             source_mem,
                                             &s) ==
                           D_SFTP_OK);
        dj_internal_sink.len = 0;
        D_TESTS_SFTP_CHECK( (d_sftp_client_get(&dj_internal_client,
                                               "blob",
                                               sink_mem,
                                               NULL) == D_SFTP_OK)  &&
                            (dj_internal_sink.len == 100000)        &&
                            (!memcmp(dj_internal_sink.data,
                                     dj_internal_blob,
                                     100000)) );
        D_TESTS_SFTP_CHECK(d_sftp_client_open(&dj_internal_client,
                                              &dj_internal_session) ==
                           D_SFTP_ERROR_STATE);
        d_sftp_client_close(&dj_internal_client);
        D_TESTS_SFTP_CHECK( (!dj_internal_client.owns_channel)  &&
                            (!dj_internal_client.open)          &&
                            (!dj_internal_client.connection) );
        D_TESTS_SFTP_CHECK( (dj_internal_toy.channels[0].eofs == 1)    &&
                            (dj_internal_toy.channels[0].closes == 1)  &&
                            (dj_internal_toy.channels[0].freed) );
    }
    else
    {
        D_TESTS_SFTP_CHECK(0);
    }

    toy_stop();
    // the stream failing beneath a request: the channel's status beneath the
    // connection's error, the same on every later request
    if (toy_start())
    {
        D_TESTS_SFTP_CHECK(d_sftp_client_open(&dj_internal_client,
                                              &dj_internal_session) ==
                           D_SFTP_OK);
        dj_internal_toy.channels[0].read_fails = D_SSH_ERROR_TRANSPORT;
        D_TESTS_SFTP_CHECK( (d_sftp_client_stat(&dj_internal_client,
                                                "blob",
                                                &a) ==
                             D_SFTP_ERROR_TRANSPORT)  &&
                            (dj_internal_client.net_error ==
                             D_NET_ERROR_UNKNOWN)     &&
                            (dj_internal_client.ssh_status ==
                             D_SSH_ERROR_TRANSPORT) );
        D_TESTS_SFTP_CHECK( (d_sftp_client_stat(&dj_internal_client,
                                                "blob",
                                                &a) ==
                             D_SFTP_ERROR_TRANSPORT)  &&
                            (dj_internal_client.net_error ==
                             D_NET_ERROR_UNKNOWN)     &&
                            (dj_internal_client.ssh_status ==
                             D_SSH_ERROR_TRANSPORT) );
        D_TESTS_SFTP_CHECK(d_ssh_get_state(&dj_internal_session) ==
                           D_SSH_STATE_FAILED);
        d_sftp_client_close(&dj_internal_client);
        D_TESTS_SFTP_CHECK( (dj_internal_toy.channels[0].closes == 0)  &&
                            (dj_internal_toy.channels[0].freed)        &&
                            (dj_internal_client.ssh_status ==
                             D_SSH_ERROR_TRANSPORT) );
    }
    else
    {
        D_TESTS_SFTP_CHECK(0);
    }

    toy_stop();
    // the channel's output ending, and a channel the server timed out on
    if (toy_start())
    {
        D_TESTS_SFTP_CHECK(d_sftp_client_open(&dj_internal_client,
                                              &dj_internal_session) ==
                           D_SFTP_OK);
        dj_internal_toy.channels[0].read_fails = D_SSH_ERROR_CLOSED;
        D_TESTS_SFTP_CHECK( (d_sftp_client_stat(&dj_internal_client,
                                                "blob",
                                                &a) ==
                             D_SFTP_ERROR_CONNECTION_LOST)  &&
                            (dj_internal_client.net_error ==
                             D_NET_ERROR_CLOSED)            &&
                            (dj_internal_client.ssh_status ==
                             D_SSH_ERROR_CLOSED) );
        D_TESTS_SFTP_CHECK(d_ssh_get_state(&dj_internal_session) ==
                           D_SSH_STATE_AUTHENTICATED);
        d_sftp_client_close(&dj_internal_client);
    }
    else
    {
        D_TESTS_SFTP_CHECK(0);
    }

    toy_stop();
    if (toy_start())
    {
        D_TESTS_SFTP_CHECK(d_sftp_client_open(&dj_internal_client,
                                              &dj_internal_session) ==
                           D_SFTP_OK);
        dj_internal_toy.channels[0].write_fails = D_SSH_ERROR_TIMED_OUT;
        D_TESTS_SFTP_CHECK( (d_sftp_client_mkdir(&dj_internal_client,
                                                 "d",
                                                 NULL) ==
                             D_SFTP_ERROR_TRANSPORT)  &&
                            (dj_internal_client.net_error ==
                             D_NET_ERROR_TIMED_OUT)   &&
                            (dj_internal_client.ssh_status ==
                             D_SSH_ERROR_TIMED_OUT) );
        d_sftp_client_close(&dj_internal_client);
    }
    else
    {
        D_TESTS_SFTP_CHECK(0);
    }

    toy_stop();
    // the session ending under the client: a closed connection, its channel
    // gone with the session
    if (toy_start())
    {
        D_TESTS_SFTP_CHECK(d_sftp_client_open(&dj_internal_client,
                                              &dj_internal_session) ==
                           D_SFTP_OK);
        D_TESTS_SFTP_CHECK(d_ssh_disconnect(&dj_internal_session,
                                            "going") == D_SSH_OK);
        D_TESTS_SFTP_CHECK( (d_sftp_client_stat(&dj_internal_client,
                                                "blob",
                                                &a) ==
                             D_SFTP_ERROR_CONNECTION_LOST)  &&
                            (dj_internal_client.net_error ==
                             D_NET_ERROR_CLOSED)            &&
                            (dj_internal_client.ssh_status ==
                             D_SSH_ERROR_STATE) );
        d_sftp_client_close(&dj_internal_client);
        D_TESTS_SFTP_CHECK( (!dj_internal_client.owns_channel) &&
                            (dj_internal_toy.channels[0].closes == 0) );
    }
    else
    {
        D_TESTS_SFTP_CHECK(0);
    }

    return;
}

/**
 * @brief Over SSH, continued.
 *
 * Tests the following: - the last scenario's server stopped
 */
static
void
t_over_ssh_2(void)
{
    toy_stop();

    return;
}

/**
 * @brief Refusals before any SFTP is spoken: the channel released, the client
 *        closed.
 *
 * @param[in] _open_fails     the error the channel's open gives.
 * @param[in] _request_fails  the error the subsystem request gives.
 * @param[in] _expected       the open's error expected.
 */
static
void
toy_refused(
    enum dj_ssh_error  _open_fails,
    enum dj_ssh_error  _request_fails,
    enum dj_sftp_error _expected
)
{
    struct dj_tests_ssh_toy toy     = { 0 };
    struct dj_ssh_session   session = { 0 };
    d_tests_ssh_toy_init(&toy);
    toy.open_fails                = _open_fails;
    toy.channels[0].request_fails = _request_fails;
    // the causes of a session that failed before, which a new open forgets
    {
        struct dj_tests_sftp_failing f = { 0 };
        fc_make(&f,
                NULL,
                0,
                D_NET_ERROR_TIMED_OUT,
                1000,
                D_NET_OK);
        d_sftp_client_init(&dj_internal_client);
        D_TESTS_SFTP_CHECK(d_sftp_client_open_connection(&dj_internal_client,
                                                         &f.base) ==
                           D_SFTP_ERROR_TRANSPORT);
        d_sftp_client_close(&dj_internal_client);
        D_TESTS_SFTP_CHECK(dj_internal_client.net_error ==
                           D_NET_ERROR_TIMED_OUT);
    }
    D_TESTS_SFTP_CHECK(d_tests_ssh_toy_connect(&toy,
                                               &session));
    D_TESTS_SFTP_CHECK(d_sftp_client_open(&dj_internal_client,
                                          &session) == _expected);
    D_TESTS_SFTP_CHECK( (dj_internal_client.ssh_status ==
                         ((_open_fails != D_SSH_OK) ?
                          _open_fails :
                          _request_fails)) &&
                        (dj_internal_client.net_error == D_NET_OK) );
    D_TESTS_SFTP_CHECK( (!dj_internal_client.open)          &&
                        (!dj_internal_client.owns_channel)  &&
                        (!dj_internal_client.buffer)        &&
                        (!dj_internal_client.connection) );
    D_TESTS_SFTP_CHECK((_open_fails != D_SSH_OK)
                           ? toy.opened == 0
                           : ( (toy.channels[0].freed) &&
                               (toy.channels[0].requests == 1) ));
    d_sftp_client_close(&dj_internal_client);
    (void)d_ssh_disconnect(&session,
                           NULL);
    d_ssh_destroy(&session);

    return;
}

/**
 * @brief SSH refusals: refusals before any SFTP is spoken.
 *
 * Tests the following: - no sftp subsystem UNSUPPORTED, a transport failure on
 * its request TRANSPORT - no channel UNSUPPORTED, a channel that timed out
 * TRANSPORT - each releasing the channel and leaving the client closed - a
 * session not authenticated: TRANSPORT, its SSH status STATE, no channel owned
 * - a null client or session refused as an argument
 */
static
void
t_ssh_refusals(void)
{
    toy_refused(D_SSH_OK,
                D_SSH_ERROR_CHANNEL,
                D_SFTP_ERROR_UNSUPPORTED);  // no sftp subsystem
    toy_refused(D_SSH_OK,
                D_SSH_ERROR_TRANSPORT,
                D_SFTP_ERROR_TRANSPORT);
    toy_refused(D_SSH_ERROR_CHANNEL,
                D_SSH_OK,
                D_SFTP_ERROR_UNSUPPORTED);  // no channel
    toy_refused(D_SSH_ERROR_TIMED_OUT,
                D_SSH_OK,
                D_SFTP_ERROR_TRANSPORT);
    // a session not authenticated, and arguments
    {
        struct dj_ssh_session never = { 0 };
        memset(&never,
               0,
               sizeof never);
        d_sftp_client_init(&dj_internal_client);
        D_TESTS_SFTP_CHECK( (d_sftp_client_open(&dj_internal_client,
                                                &never) ==
                             D_SFTP_ERROR_TRANSPORT)  &&
                            (dj_internal_client.ssh_status ==
                             D_SSH_ERROR_STATE)       &&
                            (!dj_internal_client.owns_channel) );
        D_TESTS_SFTP_CHECK( (d_sftp_client_open(NULL,
                                                &never) ==
                             D_SFTP_ERROR_INVALID_ARGUMENT) &&
                            (d_sftp_client_open(&dj_internal_client,
                                                NULL) ==
                             D_SFTP_ERROR_INVALID_ARGUMENT) );
    }

    return;
}

/**
 * @brief Marks the entries a real server lists that the test looks for.
 *
 * @param[in,out] _c  the marks.
 * @param[in]     _e  the entry.
 * @return D_SFTP_OK, always.
 */
static
enum dj_sftp_error
on_real_entry(
    void*                      _c,
    const struct dj_sftp_name* _e
)
{
    int* found = _c;
    *found |=
        ( (_e->filename.length == 8) &&
          (!memcmp(_e->filename.data,
                   "blob.bin",
                   8)) );

    return D_SFTP_OK;
}

/**
 * @brief A variable's value, copied into `_out`; false when it is not set, is
 *        empty, or does not fit.
 *
 * @param[in]  _name      the variable's name.
 * @param[out] _out       receives the value, terminated.
 * @param[in]  _capacity  the size of `_out`.
 * @return true when set; false when it is not set, is empty, or does not fit.
 */
static
bool
t_setting(
    const char* _name,
    char*       _out,
    size_t      _capacity
)
{
    size_t length = 0u;

    return ( (d_getenv_copy(_name,
                            _out,
                            _capacity,
                            &length) == 0) &&
             (length != 0u) );
}

/**
 * @brief A real server: a whole session over the default SSH engine.
 *
 * Tests the following: - skipped unless SFTP_TEST_PORT, _USER, _KEY, _DIR and
 * _KNOWN_HOSTS are set - connect, the host key's type and fingerprint, and
 * authentication by key - a directory made, and a second make refused - 1 MiB
 * up with mode 0600, its attributes, and back the same; the directory's listing
 * finds it - realpath absolute; a symlink read back, lstat seeing a link and
 * stat a file - setstat's mode; a rename onto a file refused unless told to
 * overwrite - a file opened to read and write: a write at an offset read back,
 * fsync, EOF past the end, and close - the link, the file and the directory
 * removed; a missing file NO_SUCH_FILE - close releasing the channel, and
 * disconnect
 */
static
void
t_real(void)
{
    char port[16];  // filled before it is read
    char user[128];  // filled before it is read
    char key[512];  // filled before it is read
    char dir[200];  // filled before it is read
    char kh[512];  // filled before it is read
    if ( (!t_setting("SFTP_TEST_PORT",
                     port,
                     sizeof port))  ||
         (!t_setting("SFTP_TEST_USER",
                     user,
                     sizeof user))  ||
         (!t_setting("SFTP_TEST_KEY",
                     key,
                     sizeof key))   ||
         (!t_setting("SFTP_TEST_DIR",
                     dir,
                     sizeof dir))   ||
         (!t_setting("SFTP_TEST_KNOWN_HOSTS",
                     kh,
                     sizeof kh)) )
    {
        (void)d_test_suite_skip(dj_internal_suite,
                                "SFTP_TEST_PORT, _USER, _KEY, _DIR and "
                                "_KNOWN_HOSTS not all set, or one too long");

        return;
    }

    static struct dj_ssh_session s     = { 0 };
    struct dj_ssh_options        o     = d_ssh_options_default();
    struct dj_ssh_credentials    c     = d_ssh_credentials_default();
    struct sockaddr_in           addr  = { 0 };
    char                         base[256];  // filled before it is read
    char                         p1[300];  // filled before it is read
    char                         p2[300];  // filled before it is read
    char                         link[300];  // filled before it is read
    char                         out[512];  // filled before it is read
    struct dj_sftp_attributes    a     = { 0 };
    int                          found = 0;
    const int                    fd    = socket(AF_INET,
                                                SOCK_STREAM,
                                                0);
    memset(&addr,
           0,
           sizeof addr);
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons((uint16_t)atoi(port));
    addr.sin_addr.s_addr = htonl(0x7f000001);

    // no socket, or nothing on the port: noted, and a failure
    if ( (fd < 0) ||
         (connect(fd,
                  (struct sockaddr*)&addr,
                  sizeof addr)) )
    {
        (void)d_test_suite_note(dj_internal_suite,
                                "cannot connect to 127.0.0.1:%s",
                                port);
        D_TESTS_SFTP_CHECK(0);

        return;
    }

    D_TESTS_SFTP_CHECK(d_ssh_library_init() == D_SSH_OK);
    o.engine          = d_ssh_engine_default();
    o.host            = "127.0.0.1";
    o.port            = (unsigned)atoi(port);
    o.host_key_policy = D_SSH_HOST_KEY_ACCEPT_NEW;
    o.known_hosts     = kh;
    o.timeout_ms      = 10000;
    D_TESTS_SFTP_CHECK(d_ssh_init(&s,
                                  &o,
                                  fd,
                                  true) == D_SSH_OK);
    D_TESTS_SFTP_CHECK(d_ssh_connect(&s) == D_SSH_OK);
    D_TESTS_SFTP_CHECK( (d_ssh_host_key_type(&s) != NULL) &&
                        (d_ssh_host_key_fingerprint(&s) != NULL) );
    c.user        = user;
    c.use_agent   = false;
    c.private_key = key;
    D_TESTS_SFTP_CHECK(d_ssh_authenticate(&s,
                                          &c) == D_SSH_OK);
    d_sftp_client_init(&dj_internal_client);
    D_TESTS_SFTP_CHECK( (d_sftp_client_open(&dj_internal_client,
                                            &s) == D_SFTP_OK) &&
                        (dj_internal_client.owns_channel) );
    (void)d_test_suite_note(dj_internal_suite,
                            "version %u, extensions 0x%x, read %u, write %u",
                            dj_internal_client.version,
                            dj_internal_client.extensions,
                            dj_internal_client.read_size,
                            dj_internal_client.write_size);
    snprintf(base,
             sizeof base,
             "%s/sftp_it_%d",
             dir,
             (int)getpid());
    snprintf(p1,
             sizeof p1,
             "%s/blob.bin",
             base);
    snprintf(p2,
             sizeof p2,
             "%s/moved.bin",
             base);
    snprintf(link,
             sizeof link,
             "%s/link",
             base);
    D_TESTS_SFTP_CHECK(d_sftp_client_mkdir(&dj_internal_client,
                                           base,
                                           NULL) == D_SFTP_OK);
    D_TESTS_SFTP_CHECK(d_sftp_client_mkdir(&dj_internal_client,
                                           base,
                                           NULL) ==
                       D_SFTP_ERROR_FAILURE);
    {
        static unsigned char        big[1 << 20];  // filled before it is read
        struct dj_tests_sftp_source src          = { big, sizeof big, 0, 0 };
        for (size_t i = 0; i < sizeof big; i++)
        {
            big[i] = (unsigned char)(i * 7u + (i >> 9));
        }

        struct dj_sftp_attributes perm = {
            D_SFTP_ATTR_PERMISSIONS, 0, 0, 0, 0600, 0, 0
        };
        D_TESTS_SFTP_CHECK(d_sftp_client_put(&dj_internal_client,
                                             p1,
                                             &perm,
                                             source_mem,
                                             &src) ==
                           D_SFTP_OK);
        D_TESTS_SFTP_CHECK( (d_sftp_client_stat(&dj_internal_client,
                                                p1,
                                                &a) == D_SFTP_OK)  &&
                            (a.size == sizeof big)                 &&
                            ((a.permissions & 0777) == 0600)       &&
                            (d_sftp_attributes_is_regular(&a)) );
        dj_internal_sink.len = 0;
        D_TESTS_SFTP_CHECK( (d_sftp_client_get(&dj_internal_client,
                                               p1,
                                               sink_mem,
                                               NULL) == D_SFTP_OK)  &&
                            (dj_internal_sink.len == sizeof big)    &&
                            (!memcmp(dj_internal_sink.data,
                                     big,
                                     sizeof big)) );
    }
    D_TESTS_SFTP_CHECK( (d_sftp_client_list(&dj_internal_client,
                                            base,
                                            on_real_entry,
                                            &found) == D_SFTP_OK) &&
                        (found) );
    D_TESTS_SFTP_CHECK( (d_sftp_client_realpath(&dj_internal_client,
                                                base,
                                                out,
                                                sizeof out) == D_SFTP_OK) &&
                        (out[0] == '/') );
    D_TESTS_SFTP_CHECK(d_sftp_client_symlink(&dj_internal_client,
                                             p1,
                                             link) == D_SFTP_OK);
    D_TESTS_SFTP_CHECK( (d_sftp_client_readlink(&dj_internal_client,
                                                link,
                                                out,
                                                sizeof out) == D_SFTP_OK) &&
                        (!strcmp(out,
                                 p1)) );
    D_TESTS_SFTP_CHECK( (d_sftp_client_lstat(&dj_internal_client,
                                             link,
                                             &a) == D_SFTP_OK) &&
                        (d_sftp_attributes_is_symlink(&a)) );
    D_TESTS_SFTP_CHECK( (d_sftp_client_stat(&dj_internal_client,
                                            link,
                                            &a) == D_SFTP_OK) &&
                        (d_sftp_attributes_is_regular(&a)) );
    {
        struct dj_sftp_attributes perm = {
            D_SFTP_ATTR_PERMISSIONS, 0, 0, 0, 0640, 0, 0
        };
        D_TESTS_SFTP_CHECK( (d_sftp_client_setstat(&dj_internal_client,
                                                   p1,
                                                   &perm) == D_SFTP_OK)  &&
                            (d_sftp_client_stat(&dj_internal_client,
                                                p1,
                                                &a) == D_SFTP_OK)        &&
                            ((a.permissions & 0777) == 0640) );
    }
    {
        struct dj_tests_sftp_source src = { (const unsigned char*)"second",
                                           6,
                                           0,
                                           0 };
        D_TESTS_SFTP_CHECK(d_sftp_client_put(&dj_internal_client,
                                             p2,
                                             NULL,
                                             source_mem,
                                             &src) ==
                           D_SFTP_OK);
    }
    D_TESTS_SFTP_CHECK(d_sftp_client_rename(&dj_internal_client,
                                            p1,
                                            p2,
                                            false) ==
                       D_SFTP_ERROR_FAILURE);
    D_TESTS_SFTP_CHECK( (d_sftp_client_rename(&dj_internal_client,
                                              p1,
                                              p2,
                                              true) == D_SFTP_OK)  &&
                        (d_sftp_client_stat(&dj_internal_client,
                                            p2,
                                            &a) == D_SFTP_OK)      &&
                        (a.size == (1u << 20)) );
    D_TESTS_SFTP_CHECK(d_sftp_client_stat(&dj_internal_client,
                                          p1,
                                          &a) ==
                       D_SFTP_ERROR_NO_SUCH_FILE);
    {
        struct dj_sftp_handle h     = { 0 };
        size_t                got   = 0;
        unsigned char         b[64];  // filled before it is read
        D_TESTS_SFTP_CHECK(
            d_sftp_client_open_file(&dj_internal_client,
                                    p2,
                                    D_SFTP_OPEN_READ | D_SFTP_OPEN_WRITE,
                                    NULL,
                                    &h) == D_SFTP_OK);
        D_TESTS_SFTP_CHECK(d_sftp_client_write(&dj_internal_client,
                                               &h,
                                               100,
                                               "patched",
                                               7) == D_SFTP_OK);
        D_TESTS_SFTP_CHECK( (d_sftp_client_read(&dj_internal_client,
                                                &h,
                                                100,
                                                b,
                                                sizeof b,
                                                &got) == D_SFTP_OK)  &&
                            (got == sizeof b)                        &&
                            (!memcmp(b,
                                     "patched",
                                     7)) );
        D_TESTS_SFTP_CHECK(d_sftp_client_fsync(&dj_internal_client,
                                               &h) == D_SFTP_OK);
        D_TESTS_SFTP_CHECK(d_sftp_client_read(&dj_internal_client,
                                              &h,
                                              1u << 21,
                                              b,
                                              sizeof b,
                                              &got) ==
                           D_SFTP_ERROR_EOF);
        D_TESTS_SFTP_CHECK(d_sftp_client_close_file(&dj_internal_client,
                                                    &h) ==
                           D_SFTP_OK);
    }
    D_TESTS_SFTP_CHECK( (d_sftp_client_remove(&dj_internal_client,
                                              link) == D_SFTP_OK) &&
                        (d_sftp_client_remove(&dj_internal_client,
                                              p2) == D_SFTP_OK) );
    D_TESTS_SFTP_CHECK( (d_sftp_client_rmdir(&dj_internal_client,
                                             base) == D_SFTP_OK) &&
                        (d_sftp_client_stat(&dj_internal_client,
                                            base,
                                            &a) == D_SFTP_ERROR_NO_SUCH_FILE) );
    D_TESTS_SFTP_CHECK(d_sftp_client_open_file(&dj_internal_client,
                                               "/nonexistent/x",
                                               D_SFTP_OPEN_READ,
                                               NULL,
                                               &(struct dj_sftp_handle){ 0 }) ==
                       D_SFTP_ERROR_NO_SUCH_FILE);
    d_sftp_client_close(&dj_internal_client);
    D_TESTS_SFTP_CHECK( (!dj_internal_client.owns_channel) &&
                        (!dj_internal_client.open) );
    D_TESTS_SFTP_CHECK(d_ssh_disconnect(&s,
                                        "done") == D_SSH_OK);

    return;
}

/**
 * @brief A real server, continued.
 *
 * Tests the following: - the SSH library cleaned up
 */
static
void
t_real_2(void)
{
    d_ssh_library_cleanup();

    return;
}

/**
 * @brief SFTP errors to net: d_sftp_error_to_net.
 *
 * Tests the following: - each SFTP error in MAP to its net error - an unknown
 * value to UNKNOWN
 */
static
void
t_sftp_errors_to_net(void)
{
    static const struct
    {
        enum dj_sftp_error from;
        enum dj_net_error  to;
    } MAP[] = { { D_SFTP_OK, D_NET_OK },
                { D_SFTP_ERROR_EOF, D_NET_ERROR_CLOSED },
                { D_SFTP_ERROR_NO_SUCH_FILE, D_NET_ERROR_UNKNOWN },
                { D_SFTP_ERROR_PERMISSION_DENIED, D_NET_ERROR_ACCESS_DENIED },
                { D_SFTP_ERROR_FAILURE, D_NET_ERROR_UNKNOWN },
                { D_SFTP_ERROR_BAD_MESSAGE, D_NET_ERROR_PROTOCOL },
                { D_SFTP_ERROR_NO_CONNECTION, D_NET_ERROR_CLOSED },
                { D_SFTP_ERROR_CONNECTION_LOST, D_NET_ERROR_CONNECTION_RESET },
                { D_SFTP_ERROR_UNSUPPORTED, D_NET_ERROR_UNKNOWN },
                { D_SFTP_ERROR_INVALID_ARGUMENT, D_NET_ERROR_INVALID_ARGUMENT },
                { D_SFTP_ERROR_OUT_OF_MEMORY, D_NET_ERROR_OUT_OF_MEMORY },
                { D_SFTP_ERROR_PROTOCOL, D_NET_ERROR_PROTOCOL },
                { D_SFTP_ERROR_VERSION, D_NET_ERROR_PROTOCOL },
                { D_SFTP_ERROR_TRANSPORT, D_NET_ERROR_UNKNOWN },
                { D_SFTP_ERROR_STATE, D_NET_ERROR_INVALID_ARGUMENT },
                { D_SFTP_ERROR_MESSAGE_TOO_LARGE,
                  D_NET_ERROR_MESSAGE_TOO_LARGE } };

    for (size_t i = 0; i < sizeof MAP / sizeof MAP[0]; i++)
    {
        D_TESTS_SFTP_CHECK(d_sftp_error_to_net(MAP[i].from) == MAP[i].to);
    }

    D_TESTS_SFTP_CHECK(d_sftp_error_to_net((enum dj_sftp_error)99) ==
                       D_NET_ERROR_UNKNOWN);

    return;
}

/**
 * @brief SFTP errors from net: d_sftp_error_from_net.
 *
 * Tests the following: - each net error in MAP to its SFTP error - an unknown
 * value to TRANSPORT
 */
static
void
t_sftp_errors_from_net(void)
{
    static const struct
    {
        enum dj_net_error  from;
        enum dj_sftp_error to;
    } MAP[] = { { D_NET_OK, D_SFTP_OK },
                { D_NET_ERROR_CLOSED, D_SFTP_ERROR_CONNECTION_LOST },
                { D_NET_ERROR_WOULD_BLOCK, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_TIMED_OUT, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_INTERRUPTED, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_CONNECTION_RESET, D_SFTP_ERROR_CONNECTION_LOST },
                { D_NET_ERROR_CONNECTION_REFUSED, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_CONNECTION_ABORTED,
                  D_SFTP_ERROR_CONNECTION_LOST },
                { D_NET_ERROR_ADDRESS_IN_USE, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_ADDRESS_INVALID, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_ADDRESS_UNAVAILABLE, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_HOST_UNREACHABLE, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_HOST_NOT_FOUND, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_NETWORK_DOWN, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_ACCESS_DENIED, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_INVALID_ARGUMENT, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_MESSAGE_TOO_LARGE, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_TOO_MANY_OPEN_FILES, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_OUT_OF_MEMORY, D_SFTP_ERROR_OUT_OF_MEMORY },
                { D_NET_ERROR_UNKNOWN, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_PROTOCOL, D_SFTP_ERROR_TRANSPORT },
                { D_NET_ERROR_UNSUPPORTED, D_SFTP_ERROR_TRANSPORT } };

    for (size_t i = 0; i < sizeof MAP / sizeof MAP[0]; i++)
    {
        D_TESTS_SFTP_CHECK(d_sftp_error_from_net(MAP[i].from) == MAP[i].to);
    }

    D_TESTS_SFTP_CHECK(d_sftp_error_from_net((enum dj_net_error)99) ==
                       D_SFTP_ERROR_TRANSPORT);

    return;
}

/**
 * @brief SSH errors to net: d_ssh_error_to_net.
 *
 * Tests the following: - each SSH error in MAP to its net error - an unknown
 * value to UNKNOWN
 */
static
void
t_ssh_errors_to_net(void)
{
    static const struct
    {
        enum dj_ssh_error from;
        enum dj_net_error to;
    } MAP[] = { { D_SSH_OK, D_NET_OK },
                { D_SSH_ERROR_INVALID_ARGUMENT, D_NET_ERROR_INVALID_ARGUMENT },
                { D_SSH_ERROR_STATE, D_NET_ERROR_INVALID_ARGUMENT },
                { D_SSH_ERROR_OUT_OF_MEMORY, D_NET_ERROR_OUT_OF_MEMORY },
                { D_SSH_ERROR_TRANSPORT, D_NET_ERROR_UNKNOWN },
                { D_SSH_ERROR_CLOSED, D_NET_ERROR_CLOSED },
                { D_SSH_ERROR_TIMED_OUT, D_NET_ERROR_TIMED_OUT },
                { D_SSH_ERROR_PROTOCOL, D_NET_ERROR_PROTOCOL },
                { D_SSH_ERROR_MALFORMED, D_NET_ERROR_INVALID_ARGUMENT },
                { D_SSH_ERROR_NO_BACKEND, D_NET_ERROR_UNKNOWN },
                { D_SSH_ERROR_UNSUPPORTED, D_NET_ERROR_UNKNOWN },
                { D_SSH_ERROR_HANDSHAKE, D_NET_ERROR_PROTOCOL },
                { D_SSH_ERROR_HOST_UNKNOWN, D_NET_ERROR_ACCESS_DENIED },
                { D_SSH_ERROR_HOST_CHANGED, D_NET_ERROR_ACCESS_DENIED },
                { D_SSH_ERROR_HOST_REVOKED, D_NET_ERROR_ACCESS_DENIED },
                { D_SSH_ERROR_KNOWN_HOSTS, D_NET_ERROR_INVALID_ARGUMENT },
                { D_SSH_ERROR_AUTH, D_NET_ERROR_ACCESS_DENIED },
                { D_SSH_ERROR_NO_AUTH_METHOD, D_NET_ERROR_ACCESS_DENIED },
                { D_SSH_ERROR_KEY, D_NET_ERROR_INVALID_ARGUMENT },
                { D_SSH_ERROR_CHANNEL, D_NET_ERROR_UNKNOWN } };

    for (size_t i = 0; i < sizeof MAP / sizeof MAP[0]; i++)
    {
        D_TESTS_SFTP_CHECK(d_ssh_error_to_net(MAP[i].from) == MAP[i].to);
    }

    D_TESTS_SFTP_CHECK(d_ssh_error_to_net((enum dj_ssh_error)99) ==
                       D_NET_ERROR_UNKNOWN);

    return;
}

// dj_tests_sftp_case
//   struct: a row of dj_internal_tests_sftp_cases: a test's name, or NULL
// to go on in the test above, and the function that makes its checks.
struct dj_tests_sftp_case
{
    const char* name;
    void        (*run)(void);
};

// dj_internal_tests_sftp_cases
//   constant: the suite's tests, in the order run. A row with no name runs in
// the test above it: it continues a scenario cut where it ran past 75 lines.
static const struct dj_tests_sftp_case dj_internal_tests_sftp_cases[] =
{
    { "codec",                t_codec },
    { "SFTP errors to net",   t_sftp_errors_to_net },
    { "SFTP errors from net", t_sftp_errors_from_net },
    { "SSH errors to net",    t_ssh_errors_to_net },
    { "in-process server",    t_fake },
    { NULL,                   t_fake_2 },
    { NULL,                   t_fake_3 },
    { "failing connections",  t_failing },
    { NULL,                   t_failing_2 },
    { "over SSH",             t_over_ssh },
    { NULL,                   t_over_ssh_2 },
    { "SSH refusals",         t_ssh_refusals },
    { "a real server",        t_real },
    { NULL,                   t_real_2 }
};

/*
d_tests_sftp
  The suite's section: opens module sftp, then a test per named row of
  dj_internal_tests_sftp_cases. A peer that vanishes is a failed check, not a
  dead run, so SIGPIPE is ignored. True if every check passed.
  Tests the following:
  - every row of dj_internal_tests_sftp_cases, in order, each a test of its own
  - the integration test, skipped where SFTP_TEST_* do not name a server
*/
bool
d_tests_sftp(
    struct dj_test_suite* _suite
)
{
    const size_t COUNT  = sizeof(dj_internal_tests_sftp_cases) /
                          sizeof(dj_internal_tests_sftp_cases[0]);
    const size_t before = dj_internal_failed;

    dj_internal_suite = _suite;
    signal(SIGPIPE,
           SIG_IGN);
    (void)d_test_suite_module(_suite,
                              "sftp");
    (void)d_test_suite_describe(_suite,
                                "SFTP: the codec, the client against an "
                                "in-process server, over the toy SSH engine "
                                "and over failing connections, and a real "
                                "server where one is named");

    // each row in order, a named row opening a test of its own
    for (size_t i = 0u; i < COUNT; ++i)
    {
        // a named row opens a test; the rows after it belong to it
        if (dj_internal_tests_sftp_cases[i].name)
        {
            (void)d_test_suite_test(_suite,
                                    dj_internal_tests_sftp_cases[i].name);
        }

        dj_internal_tests_sftp_cases[i].run();
    }

    // the download buffer goes with the run, so another run starts empty
    free(dj_internal_sink.data);
    memset(&dj_internal_sink,
           0,
           sizeof dj_internal_sink);

    return (dj_internal_failed == before);
}
