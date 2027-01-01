/*******************************************************************************
* djinterp [net]                                                           tcp.c
*
* The TCP transport over BSD sockets or Winsock 2.
*   Implements tcp.h in parts the preprocessor chooses whole: a BSD layer and
* a Winsock layer, each defining the same static d_tcp_os_* functions; the
* socket code the two backends share, written against those functions; and
* stubs for a build without a backend. What needs no socket - initializers,
* queries, and the dj_net_connection table - is common to every build.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/net/c/tcp/tcp.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"  // corresponding header
// std
#include <errno.h>   // errno, EINTR, EAGAIN, and the codes mapped below
#include <limits.h>  // INT_MAX
#include <stddef.h>  // offsetof
#include <string.h>  // memchr, memcpy, memset, strlen
#include <time.h>    // time_t
// platform
#if (D_INTERNAL_TCP_BACKEND == D_ENV_TCP_BACKEND_BSD)
// posix
    #include <arpa/inet.h>    // inet_ntop, ntohs
    #include <fcntl.h>        // fcntl, FD_CLOEXEC, O_NONBLOCK
    #include <netdb.h>        // getaddrinfo, freeaddrinfo, EAI_*
    #include <netinet/in.h>   // sockaddr_in, sockaddr_in6, IPPROTO_TCP
    #include <poll.h>         // poll, struct pollfd
    #include <sys/socket.h>   // socket, bind, listen, accept, connect
    #include <sys/time.h>     // struct timeval
    #include <sys/un.h>       // sockaddr_un
    #include <unistd.h>       // close, pipe, write, unlink, gethostname
    #if D_ENV_TCP_HAS_NODELAY
        #include <netinet/tcp.h>  // TCP_NODELAY
    #endif  // D_ENV_TCP_HAS_NODELAY
    #if D_ENV_TCP_HAS_SYS_IOCTL_H
        #include <sys/ioctl.h>    // ioctl, FIONREAD
    #endif  // D_ENV_TCP_HAS_SYS_IOCTL_H
    #if D_ENV_TCP_HAS_SYS_FILIO_H
        #include <sys/filio.h>    // FIONREAD on Solaris and illumos
    #endif  // D_ENV_TCP_HAS_SYS_FILIO_H
#elif (D_INTERNAL_TCP_BACKEND == D_ENV_TCP_BACKEND_WINSOCK)
    #include <winsock2.h>     // SOCKET, WSAStartup, WSAPoll, closesocket
    #include <ws2tcpip.h>     // getaddrinfo, inet_ntop, socklen_t
#endif  // D_INTERNAL_TCP_BACKEND


// the three below keep one order for every thread: closing marks the socket
// and then reads the count of accepts, and an accept counts itself and then
// reads the socket, so that one of the two sees the other

// D_INTERNAL_TCP_LOAD
//   macro (internal): reads a listener's field that another thread may be
// writing. A macro, so that it reads a field of any type the builtin takes:
// the socket and the count of accepts are two.
#if ( defined(__GNUC__) || defined(__clang__) )
    #define D_INTERNAL_TCP_LOAD(field)                                        \
        __atomic_load_n(&(field), __ATOMIC_SEQ_CST)
#else
    #define D_INTERNAL_TCP_LOAD(field) (field)
#endif

// D_INTERNAL_TCP_STORE
//   macro (internal): writes a listener's field that another thread may be
// reading. A macro, so that it writes a field of any type the builtin takes.
#if ( defined(__GNUC__) || defined(__clang__) )
    #define D_INTERNAL_TCP_STORE(field, value)                                \
        __atomic_store_n(&(field), (value), __ATOMIC_SEQ_CST)
#else
    #define D_INTERNAL_TCP_STORE(field, value) ((void)((field) = (value)))
#endif

// D_INTERNAL_TCP_ADD
//   macro (internal): adds to a listener's field that other threads add to.
// A macro, so that it adds to a field of any type the builtin takes.
#if ( defined(__GNUC__) || defined(__clang__) )
    #define D_INTERNAL_TCP_ADD(field, value)                                  \
        ((void)__atomic_add_fetch(&(field), (value), __ATOMIC_SEQ_CST))
#else
    #define D_INTERNAL_TCP_ADD(field, value) ((void)((field) += (value)))
#endif

#if (D_INTERNAL_TCP_BACKEND == D_ENV_TCP_BACKEND_BSD)

// dj_tcp_native
//   type: the BSD sockets handle, a descriptor.
typedef int dj_tcp_native;

// D_INTERNAL_TCP_SEND_FLAGS
//   macro: MSG_NOSIGNAL where the system has it, so a send to a departed
// peer reports EPIPE rather than raising SIGPIPE. SO_NOSIGPIPE covers the
// systems without it.
#ifdef MSG_NOSIGNAL
    #define D_INTERNAL_TCP_SEND_FLAGS MSG_NOSIGNAL
#else
    #define D_INTERNAL_TCP_SEND_FLAGS 0
#endif  // MSG_NOSIGNAL

/**
 * @brief Narrows a dj_tcp_socket to the descriptor it holds.
 *
 * @param[in] _socket  the socket.
 * @return the descriptor.
 */
static
dj_tcp_native
d_internal_os_handle(
    dj_tcp_socket _socket
)
{
    return (dj_tcp_native)_socket;
}

/**
 * @brief Maps an errno value onto dj_net_error, as tcp.hpp did.
 *
 * @param[in] _code  the errno value.
 * @return the error; D_NET_ERROR_UNKNOWN for one not mapped.
 *
 * EWOULDBLOCK is tested ahead of the switch: it equals EAGAIN on most systems,
 * and a duplicate case label would not compile.
 */
static
enum dj_net_error
d_internal_os_map(
    int _code
)
{
    // EWOULDBLOCK may be EAGAIN, so it cannot have a case of its own
    if ( (_code == EAGAIN) ||
         (_code == EWOULDBLOCK) )
    {
        return D_NET_ERROR_WOULD_BLOCK;
    }

    switch (_code)
    {
        case 0:
            return D_NET_OK;
        case EINTR:
            return D_NET_ERROR_INTERRUPTED;
        case ECONNRESET:
        case EPIPE:
            return D_NET_ERROR_CONNECTION_RESET;
        case ECONNREFUSED:
            return D_NET_ERROR_CONNECTION_REFUSED;
        case ECONNABORTED:
            return D_NET_ERROR_CONNECTION_ABORTED;
        case ETIMEDOUT:
            return D_NET_ERROR_TIMED_OUT;
        case EADDRINUSE:
            return D_NET_ERROR_ADDRESS_IN_USE;
        case EADDRNOTAVAIL:
            return D_NET_ERROR_ADDRESS_UNAVAILABLE;
        case EAFNOSUPPORT:
            return D_NET_ERROR_UNSUPPORTED;
        case EHOSTUNREACH:
            return D_NET_ERROR_HOST_UNREACHABLE;
        case ENETUNREACH:
        case ENETDOWN:
            return D_NET_ERROR_NETWORK_DOWN;
        case EACCES:
        case EPERM:
            return D_NET_ERROR_ACCESS_DENIED;
        case EINVAL:
        case EFAULT:
            return D_NET_ERROR_INVALID_ARGUMENT;
        case EMFILE:
        case ENFILE:
            return D_NET_ERROR_TOO_MANY_OPEN_FILES;
        case ENOMEM:
        case ENOBUFS:
            return D_NET_ERROR_OUT_OF_MEMORY;
        default:
            return D_NET_ERROR_UNKNOWN;
    }
}

/**
 * @brief The last socket call's error.
 *
 * @return the error, as net names it.
 */
static
enum dj_net_error
d_internal_os_error(void)
{
    return d_internal_os_map(errno);
}

/**
 * @brief Whether the last socket call was interrupted by a signal.
 *
 * @return true if so; false otherwise.
 */
static
bool
d_internal_os_interrupted(void)
{
    return (errno == EINTR);
}

/**
 * @brief Whether the last connect is still completing, as a non-blocking one
 *        does.
 *
 * @return true if so; false otherwise.
 */
static
bool
d_internal_os_in_progress(void)
{
    return (errno == EINPROGRESS);
}

/**
 * @brief Whether a getaddrinfo failure is EAI_SYSTEM, whose cause is left in
 *        errno.
 *
 * @param[in] _code  the failure.
 * @return true if it is; false otherwise.
 */
static
bool
d_internal_os_resolver_system(
    int _code
)
{
    return (_code == EAI_SYSTEM);
}

/**
 * @brief Starts the socket library: BSD sockets need no starting.
 *
 * @return true, always.
 */
static
bool
d_internal_os_startup(void)
{
    return true;
}

/**
 * @brief Marks a descriptor close-on-exec; a failure leaves it as it was.
 *
 * @param[in] _handle  the descriptor.
 */
static
void
d_internal_os_cloexec(
    dj_tcp_native _handle
)
{
    const int flags = fcntl(_handle,
                            F_GETFD,
                            0);

    // an unreadable flag set is left alone
    if (flags >= 0)
    {
        (void)fcntl(_handle,
                    F_SETFD,
                    flags | FD_CLOEXEC);
    }

    return;
}

/**
 * @brief Sets SO_NOSIGPIPE where the system has it, as macOS and the BSDs do.
 *
 * @param[in] _handle  the descriptor.
 *
 * Elsewhere each send passes MSG_NOSIGNAL instead.
 */
static
void
d_internal_os_no_sigpipe(
    dj_tcp_native _handle
)
{
#ifdef SO_NOSIGPIPE
    const int value = 1;

    (void)setsockopt(_handle,
                     SOL_SOCKET,
                     SO_NOSIGPIPE,
                     &value,
                     (socklen_t)sizeof(value));
#else
    (void)_handle;
#endif  // SO_NOSIGPIPE

    return;
}

/**
 * @brief Readies a new socket: close-on-exec, and without SIGPIPE where the
 *        socket can say so.
 *
 * @param[in] _handle  the descriptor.
 */
static
void
d_internal_os_prepare(
    dj_tcp_native _handle
)
{
    d_internal_os_cloexec(_handle);
    d_internal_os_no_sigpipe(_handle);

    return;
}

/**
 * @brief Opens a new, prepared stream socket.
 *
 * @param[in] _family  the address family.
 * @return the socket; D_TCP_SOCKET_INVALID on failure, the cause in errno.
 */
static
dj_tcp_socket
d_internal_os_open(
    int _family
)
{
    const dj_tcp_native handle = socket(_family,
                                        SOCK_STREAM,
                                        0);

    // a failure leaves errno for the caller
    if (handle < 0)
    {
        return D_TCP_SOCKET_INVALID;
    }

    d_internal_os_prepare(handle);

    return (dj_tcp_socket)handle;
}

/**
 * @brief Accepts one waiting connection, prepared as a new socket is.
 *
 * @param[in] _listening  the listening socket.
 * @return the new socket; D_TCP_SOCKET_INVALID on failure, the cause in errno.
 */
static
dj_tcp_socket
d_internal_os_accept(
    dj_tcp_socket _listening
)
{
    const dj_tcp_native accepted = accept(d_internal_os_handle(_listening),
                                          NULL,
                                          NULL);

    // a failure leaves errno for the caller
    if (accepted < 0)
    {
        return D_TCP_SOCKET_INVALID;
    }

    d_internal_os_prepare(accepted);

    return (dj_tcp_socket)accepted;
}

/**
 * @brief Closes a socket, EINTR not retried, the descriptor released anyway.
 *
 * @param[in] _socket  the socket.
 *
 * Closes a socket. EINTR is not retried: the descriptor is released anyway.
 */
static
void
d_internal_os_close(
    dj_tcp_socket _socket
)
{
    (void)close(d_internal_os_handle(_socket));

    return;
}

/**
 * @brief Receives once, retried while signals interrupt it.
 *
 * @param[in]  _socket  the socket.
 * @param[out] _buffer  where the bytes go.
 * @param[in]  _size    the most to read.
 * @return the count received and D_NET_OK, none at the stream's end; or none,
 *         with the system's error.
 *
 * One recv, retried while signals interrupt it.
 */
static
struct dj_net_io_result
d_internal_os_receive(
    dj_tcp_socket _socket,
    void*         _buffer,
    size_t        _size
)
{
    // retry what a signal interrupted
    for (;;)
    {
        const ssize_t received = recv(d_internal_os_handle(_socket),
                                      _buffer,
                                      _size,
                                      0);

        // bytes, or the end of the stream
        if (received >= 0)
        {
            return d_net_io_result_make((size_t)received,
                                        D_NET_OK);
        }

        // anything but an interruption is the answer
        if (!d_internal_os_interrupted())
        {
            return d_net_io_result_make(0u,
                                        d_internal_os_error());
        }
    }
}

/**
 * @brief Sends once, retried while signals interrupt it.
 *
 * @param[in] _socket  the socket.
 * @param[in] _data    the bytes.
 * @param[in] _size    how many.
 * @return the count sent and D_NET_OK, or none with the system's error.
 *
 * One send, retried while signals interrupt it.
 */
static
struct dj_net_io_result
d_internal_os_send(
    dj_tcp_socket _socket,
    const void*   _data,
    size_t        _size
)
{
    // retry what a signal interrupted
    for (;;)
    {
        const ssize_t sent = send(d_internal_os_handle(_socket),
                                  _data,
                                  _size,
                                  D_INTERNAL_TCP_SEND_FLAGS);

        // what the system took
        if (sent >= 0)
        {
            return d_net_io_result_make((size_t)sent,
                                        D_NET_OK);
        }

        // anything but an interruption is the answer
        if (!d_internal_os_interrupted())
        {
            return d_net_io_result_make(0u,
                                        d_internal_os_error());
        }
    }
}

/**
 * @brief Switches a socket between blocking and non-blocking.
 *
 * @param[in] _socket    the socket.
 * @param[in] _blocking  whether it blocks.
 * @return true if switched; false otherwise.
 */
static
bool
d_internal_os_set_blocking(
    dj_tcp_socket _socket,
    bool          _blocking
)
{
    const dj_tcp_native handle = d_internal_os_handle(_socket);
    const int           flags  = fcntl(handle,
                                       F_GETFL,
                                       0);

    // changing one flag needs the others
    if (flags < 0)
    {
        return false;
    }

    return (fcntl(handle,
                  F_SETFL,
                  (_blocking) ? (flags & ~O_NONBLOCK)
                              : (flags | O_NONBLOCK)) == 0);
}

/**
 * @brief Waits on sockets: poll, which BSD sockets and Winsock share but for
 *        its name.
 *
 * @param[in,out] _watched     the sockets and what each waits for; their
 *                             answers are set.
 * @param[in]     _count       how many.
 * @param[in]     _timeout_ms  the most to wait; -1 for no limit.
 * @return how many are ready; 0 on a timeout; -1 on failure, the cause in
 *         errno.
 */
static
int
d_internal_os_poll(
    struct pollfd* _watched,
    unsigned int   _count,
    int            _timeout_ms
)
{
    return poll(_watched,
                (nfds_t)_count,
                _timeout_ms);
}

/**
 * @brief Gives a listener its wake pipe, both ends close-on-exec.
 *
 * @param[in,out] _listener  the listener.
 * @return true if made; false otherwise.
 *
 * d_tcp_listener_close() writes to it, so an accept blocked in poll wakes.
 */
static
bool
d_internal_os_wake_open(
    struct dj_tcp_listener* _listener
)
{
    // the pipe's read and write ends
    int ends[2] = { -1, -1 };

    // without the pipe, closing could not wake a blocked accept
    if (pipe(ends) != 0)
    {
        return false;
    }

    d_internal_os_cloexec(ends[0]);
    d_internal_os_cloexec(ends[1]);
    _listener->wake_read  = (dj_tcp_socket)ends[0];
    _listener->wake_write = (dj_tcp_socket)ends[1];

    return true;
}

/**
 * @brief Writes the wake pipe's one byte.
 *
 * @param[in,out] _listener  the listener.
 */
static
void
d_internal_os_wake_signal(
    struct dj_tcp_listener* _listener
)
{
    const unsigned char byte = 1u;

    // a listener without a pipe has no one to wake
    if (_listener->wake_write != D_TCP_SOCKET_INVALID)
    {
        const ssize_t written =
            write(d_internal_os_handle(_listener->wake_write),
                  &byte,
                  1u);

        (void)written;
    }

    return;
}

/**
 * @brief Waits until no accept is under way on a listener that is closing.
 *
 * @param[in,out] _listener  the listener, marked closed and its waits woken.
 *
 *   An accept still between reading the listener and waiting on it holds a
 * descriptor's number; closed under it, the number could be another file's by
 * the time it waits. It leaves at once, having been woken. The limit is for an
 * accept that cannot: one this thread itself is in, below a signal's handler.
 */
static
void
d_internal_os_wake_wait(
    struct dj_tcp_listener* _listener
)
{
    // the rounds of a millisecond before the wait is given up
    enum
    {
        ROUNDS = 1000
    };

    for (int round = 0;
         ( (round < ROUNDS) &&
           (D_INTERNAL_TCP_LOAD(_listener->accepting) != 0) );
         ++round)
    {
        // no descriptors: a sleep
        (void)poll(NULL,
                   0u,
                   1);
    }

    return;
}

/**
 * @brief Closes both ends of a listener's wake pipe.
 *
 * @param[in,out] _listener  the listener.
 *
 * Closes both ends of a listener's wake pipe.
 */
static
void
d_internal_os_wake_close(
    struct dj_tcp_listener* _listener
)
{
    // each end is closed only if it was opened
    if (_listener->wake_read != D_TCP_SOCKET_INVALID)
    {
        d_internal_os_close(_listener->wake_read);
    }

    // likewise the write end
    if (_listener->wake_write != D_TCP_SOCKET_INVALID)
    {
        d_internal_os_close(_listener->wake_write);
    }

    _listener->wake_read  = D_TCP_SOCKET_INVALID;
    _listener->wake_write = D_TCP_SOCKET_INVALID;

    return;
}

/**
 * @brief Waits until the listener has a connection, its wake pipe is written,
 *        or the wait runs out.
 *
 * @param[in,out] _listener  the listener.
 * @param[in]     _wait_ms   the longest wait; negative is unlimited.
 * @return D_NET_OK with a connection waiting; D_NET_ERROR_CLOSED for a wake,
 *         which always wins; D_NET_ERROR_TIMED_OUT; or poll's error.
 *
 * Waits until the listener has a connection to accept or its wake pipe is
 * written, or until the wait runs out; a negative wait is unlimited. The pipe
 * is examined first, so a close always wins; any event on it, a hang-up
 * included, counts as a wake. A signal restarts the wait with its whole limit,
 * which can stretch it.
 */
static
enum dj_net_error
d_internal_os_await_accept(
    struct dj_tcp_listener* _listener,
    int                     _wait_ms
)
{
    struct pollfd watched[2] =
    {
        { .fd      = d_internal_os_handle(
                         D_INTERNAL_TCP_LOAD(_listener->socket)),
          .events  = POLLIN,
          .revents = 0 },
        { .fd      = d_internal_os_handle(_listener->wake_read),
          .events  = POLLIN,
          .revents = 0 }
    };

    // wait, retrying what a signal interrupts
    for (;;)
    {
        const int ready = d_internal_os_poll(watched,
                                             2u,
                                             _wait_ms);

        // a failed wait is the system's error, unless a signal caused it
        if (ready < 0)
        {
            // an interrupted wait is resumed
            if (d_internal_os_interrupted())
            {
                continue;
            }

            return d_internal_os_error();
        }

        // nothing arrived in time
        if (ready == 0)
        {
            return D_NET_ERROR_TIMED_OUT;
        }

        // the listener is closing
        if (watched[1].revents != 0)
        {
            return D_NET_ERROR_CLOSED;
        }

        // a connection is waiting, or the socket has failed
        if (watched[0].revents != 0)
        {
            return ((watched[0].revents & POLLIN) != 0)
                       ? D_NET_OK
                       : D_NET_ERROR_UNKNOWN;
        }
    }
}

/**
 * @brief Waits until a connect under way finishes, or the wait runs out.
 *
 * @param[in] _socket   the socket.
 * @param[in] _wait_ms  the longest wait; negative is unlimited.
 * @return D_NET_OK once it has finished, either way; D_NET_ERROR_TIMED_OUT; or
 *         poll's error.
 *
 * Waits until a connect under way finishes, one way or the other, which poll
 * reports as writable, or until the wait runs out; a negative wait is
 * unlimited. A signal restarts the wait with its whole limit, which can stretch
 * it.
 */
static
enum dj_net_error
d_internal_os_await_connect(
    dj_tcp_socket _socket,
    int           _wait_ms
)
{
    struct pollfd watched = { .fd      = d_internal_os_handle(_socket),
                              .events  = POLLOUT,
                              .revents = 0 };

    // wait, retrying what a signal interrupts
    for (;;)
    {
        const int ready = d_internal_os_poll(&watched,
                                             1u,
                                             _wait_ms);

        // finished, one way or the other
        if (ready > 0)
        {
            return D_NET_OK;
        }

        // out of time
        if (ready == 0)
        {
            return D_NET_ERROR_TIMED_OUT;
        }

        // anything but an interruption is the answer
        if (!d_internal_os_interrupted())
        {
            return d_internal_os_error();
        }
    }
}

/**
 * @brief Builds a sockaddr_un from a unix-domain endpoint's path.
 *
 * @param[in]  _endpoint  the endpoint.
 * @param[out] _address   the address.
 * @param[out] _length    its length.
 * @return D_NET_OK, or D_NET_ERROR_ADDRESS_INVALID for a path empty or too long
 *         for sun_path.
 *
 * Builds a sockaddr_un from a unix-domain endpoint's path, refusing a path
 * empty or too long for sun_path with its terminator.
 */
static
enum dj_net_error
d_internal_os_unix_address(
    const struct dj_net_endpoint* _endpoint,
    struct sockaddr_storage*      _address,
    socklen_t*                    _length
)
{
    const struct dj_pack_text path  = d_net_endpoint_host(_endpoint);
    struct sockaddr_un*       local = (struct sockaddr_un*)_address;

    // the path and its terminator must fit
    if ( (path.length == 0u) ||
         (path.length >= sizeof(local->sun_path)) )
    {
        return D_NET_ERROR_ADDRESS_INVALID;
    }

    memset(_address,
           0,
           sizeof(*_address));
    local->sun_family = AF_UNIX;
    memcpy(local->sun_path,
           path.data,
           path.length);
    *_length = (socklen_t)sizeof(*local);

    return D_NET_OK;
}

/**
 * @brief Records an address that is neither IPv4 nor IPv6: a named unix-domain
 *        socket's path.
 *
 * @param[in]  _address  the address.
 * @param[in]  _length   its length.
 * @param[out] _out      the endpoint.
 * @return true if recorded; false for an unnamed socket, as a unix-domain
 *         client usually is, and any other family.
 */
static
bool
d_internal_os_endpoint_other(
    const struct sockaddr_storage* _address,
    socklen_t                      _length,
    struct dj_net_endpoint*        _out
)
{
    const struct sockaddr_un* local = (const struct sockaddr_un*)_address;
    const size_t              start = offsetof(struct sockaddr_un,
                                               sun_path);

    // only a named unix-domain socket is recorded here
    if ( (_address->ss_family != AF_UNIX)  ||
         ((size_t)_length <= start)        ||
         (local->sun_path[0] == '\0') )
    {
        return false;
    }

    // the path ends at its terminator, or where the address ends
    const size_t              room = (size_t)_length - start;
    const char*               end  = memchr(local->sun_path,
                                            '\0',
                                            room);
    const struct dj_pack_text path = { local->sun_path,
                                      (end) ? (size_t)(end - local->sun_path)
                                            : room };

    return (d_net_endpoint_set_local(_out,
                                     path) == D_NET_OK);
}

/**
 * @brief Removes the file at a unix-domain endpoint's path, if there is one.
 *
 * @param[in] _endpoint  the endpoint.
 */
static
void
d_internal_os_remove_path(
    const struct dj_net_endpoint* _endpoint
)
{
    (void)unlink(_endpoint->host);

    return;
}

/**
 * @brief Gives the shutdown() direction for a mode.
 *
 * @param[in] _mode  the mode.
 * @return SHUT_RD, SHUT_WR or SHUT_RDWR; -1 for no mode.
 */
static
int
d_internal_os_shutdown_how(
    enum dj_net_shutdown _mode
)
{
    switch (_mode)
    {
        case D_NET_SHUTDOWN_READ:
            return SHUT_RD;
        case D_NET_SHUTDOWN_WRITE:
            return SHUT_WR;
        case D_NET_SHUTDOWN_BOTH:
            return SHUT_RDWR;
        default:
            return -1;
    }
}

/**
 * @brief Makes a listening socket non-blocking.
 *
 * @param[in] _socket  the socket.
 *
 * So a connection that leaves between the wait and the accept fails the accept
 * rather than stalling it.
 */
static
void
d_internal_os_listening(
    dj_tcp_socket _socket
)
{
    (void)d_internal_os_set_blocking(_socket,
                                     false);

    return;
}

/**
 * @brief Sets SO_RCVTIMEO and SO_SNDTIMEO, a struct timeval apiece.
 *
 * @param[in] _socket      the socket.
 * @param[in] _timeout_ms  the timeout; 0 lifts both.
 * @return true if both were set; false otherwise.
 */
static
bool
d_internal_os_set_timeout(
    dj_tcp_socket _socket,
    long          _timeout_ms
)
{
    const dj_tcp_native  handle = d_internal_os_handle(_socket);
    const struct timeval limit  =
    {
        .tv_sec  = (time_t)(_timeout_ms / 1000),
        .tv_usec = (suseconds_t)((_timeout_ms % 1000) * 1000)
    };

    return ( (setsockopt(handle,
                         SOL_SOCKET,
                         SO_RCVTIMEO,
                         &limit,
                         (socklen_t)sizeof(limit)) == 0) &&
             (setsockopt(handle,
                         SOL_SOCKET,
                         SO_SNDTIMEO,
                         &limit,
                         (socklen_t)sizeof(limit)) == 0) );
}

/**
 * @brief Tells an expired socket timeout from a socket with nothing yet.
 *
 * @param[in] _socket  the socket.
 * @param[in] _error   the call's error.
 * @return D_NET_ERROR_TIMED_OUT for WOULD_BLOCK on a blocking socket; else
 *         `_error`.
 *
 * An expired SO_RCVTIMEO or SO_SNDTIMEO surfaces as EAGAIN, which a
 * non-blocking socket also reports when it simply has nothing; on a blocking
 * socket it can only be the limit.
 */
static
enum dj_net_error
d_internal_os_expired(
    dj_tcp_socket     _socket,
    enum dj_net_error _error
)
{
    // only "would block" can be a limit in disguise
    if (_error != D_NET_ERROR_WOULD_BLOCK)
    {
        return _error;
    }

    const int flags = fcntl(d_internal_os_handle(_socket),
                            F_GETFL,
                            0);

    return ( (flags >= 0) &&
             ((flags & O_NONBLOCK) == 0) ) ? D_NET_ERROR_TIMED_OUT
                                           : _error;
}

#if ( (D_ENV_TCP_CAN_COUNT) &&                                                 \
      defined(FIONREAD) )

/**
 * @brief Counts what recv could return now, taking none of it, by FIONREAD.
 *
 * @param[in]  _socket     the socket.
 * @param[out] _out_count  the count.
 * @return true if counted; false otherwise.
 */
static
bool
d_internal_tcp_os_count(
    dj_tcp_socket _socket,
    size_t*       _out_count
)
{
    int count = 0;

    // a refused request leaves the count unknown
    if (ioctl(d_internal_os_handle(_socket),
              FIONREAD,
              &count) != 0)
    {
        return false;
    }

    *_out_count = (count > 0) ? (size_t)count
                              : 0u;

    return true;
}

#else

/**
 * @brief Counts what recv could return now: without FIONREAD, no count.
 *
 * @param[in]  _socket     the socket.
 * @param[out] _out_count  not written.
 * @return false, always.
 */
static
bool
d_internal_tcp_os_count(
    dj_tcp_socket _socket,
    size_t*       _out_count
)
{
    (void)_socket;
    (void)_out_count;

    return false;
}

#endif  // D_ENV_TCP_CAN_COUNT

/**
 * @brief Gets this host's name by gethostname.
 *
 * @param[out] _name  the storage, whose last byte the caller has zeroed and
 *                    does not offer, so a truncated name is still terminated.
 * @param[in]  _size  the room offered.
 * @return true if got; false otherwise.
 */
static
bool
d_internal_tcp_os_host_name(
    char*  _name,
    size_t _size
)
{
    return (gethostname(_name,
                        _size) == 0);
}

#elif (D_INTERNAL_TCP_BACKEND == D_ENV_TCP_BACKEND_WINSOCK)

// dj_tcp_native
//   type: the Winsock handle, a SOCKET.
typedef SOCKET dj_tcp_native;

// dj_internal_winsock_once, dj_internal_winsock_started
//   state: Winsock is started once, on first use, and never stopped; the
// process's exit releases it.
static INIT_ONCE dj_internal_winsock_once    = INIT_ONCE_STATIC_INIT;
static bool      dj_internal_winsock_started = false;

/**
 * @brief Narrows a dj_tcp_socket to the SOCKET it holds.
 *
 * @param[in] _socket  the socket.
 * @return the SOCKET.
 */
static
dj_tcp_native
d_internal_os_handle(
    dj_tcp_socket _socket
)
{
    return (dj_tcp_native)_socket;
}

/**
 * @brief Maps a Winsock error onto dj_net_error, code for code as the BSD layer
 *        maps errno.
 *
 * @param[in] _code  the Winsock error.
 * @return the error; D_NET_ERROR_UNKNOWN for one not mapped.
 */
static
enum dj_net_error
d_internal_os_map(
    int _code
)
{
    switch (_code)
    {
        case 0:
            return D_NET_OK;
        case WSAEINTR:
            return D_NET_ERROR_INTERRUPTED;
        case WSAEWOULDBLOCK:
            return D_NET_ERROR_WOULD_BLOCK;
        case WSAECONNRESET:
        case WSAESHUTDOWN:
            return D_NET_ERROR_CONNECTION_RESET;
        case WSAECONNREFUSED:
            return D_NET_ERROR_CONNECTION_REFUSED;
        case WSAECONNABORTED:
            return D_NET_ERROR_CONNECTION_ABORTED;
        case WSAETIMEDOUT:
            return D_NET_ERROR_TIMED_OUT;
        case WSAEADDRINUSE:
            return D_NET_ERROR_ADDRESS_IN_USE;
        case WSAEADDRNOTAVAIL:
            return D_NET_ERROR_ADDRESS_UNAVAILABLE;
        case WSAEAFNOSUPPORT:
            return D_NET_ERROR_UNSUPPORTED;
        case WSAEHOSTUNREACH:
            return D_NET_ERROR_HOST_UNREACHABLE;
        case WSAENETUNREACH:
        case WSAENETDOWN:
        case WSANOTINITIALISED:
            return D_NET_ERROR_NETWORK_DOWN;
        case WSAEACCES:
            return D_NET_ERROR_ACCESS_DENIED;
        case WSAEINVAL:
        case WSAEFAULT:
            return D_NET_ERROR_INVALID_ARGUMENT;
        case WSAEMFILE:
            return D_NET_ERROR_TOO_MANY_OPEN_FILES;
        case WSAENOBUFS:
        case WSA_NOT_ENOUGH_MEMORY:
            return D_NET_ERROR_OUT_OF_MEMORY;
        default:
            return D_NET_ERROR_UNKNOWN;
    }
}

/**
 * @brief The last socket call's error, as WSAGetLastError gives it.
 *
 * @return the error, as net names it.
 */
static
enum dj_net_error
d_internal_os_error(void)
{
    return d_internal_os_map(WSAGetLastError());
}

/**
 * @brief Whether the last socket call was interrupted, as closesocket
 *        interrupts a call blocked on the same socket.
 *
 * @return true if so; false otherwise.
 */
static
bool
d_internal_os_interrupted(void)
{
    return (WSAGetLastError() == WSAEINTR);
}

/**
 * @brief Whether the last connect is still completing: Winsock reports a
 *        non-blocking connect under way as WSAEWOULDBLOCK.
 *
 * @return true if so; false otherwise.
 */
static
bool
d_internal_os_in_progress(void)
{
    return (WSAGetLastError() == WSAEWOULDBLOCK);
}

/**
 * @brief Whether a resolver failure defers to another code: under Winsock,
 *        never.
 *
 * @param[in] _code  the failure.
 * @return false, always: Winsock reports resolver failures directly.
 */
static
bool
d_internal_os_resolver_system(
    int _code
)
{
    (void)_code;

    return false;
}

/**
 * @brief Starts Winsock 2.2, once: the initializer InitOnceExecuteOnce runs.
 *
 * @param[in,out] _once       the once-only record.
 * @param[in]     _parameter  unused.
 * @param[out]    _context    unused.
 * @return TRUE, always; whether Winsock started is recorded apart.
 */
static
BOOL CALLBACK
d_internal_tcp_winsock_start(
    PINIT_ONCE _once,
    PVOID      _parameter,
    PVOID*     _context
)
{
    WSADATA data = {0};

    (void)_once;
    (void)_parameter;
    (void)_context;
    dj_internal_winsock_started = (WSAStartup(WINSOCK_VERSION,
                                              &data) == 0);

    return TRUE;
}

/**
 * @brief Starts the socket library: Winsock, on first use.
 *
 * @return true when Winsock started; false otherwise.
 *
 * InitOnceExecuteOnce makes the start thread-safe.
 */
static
bool
d_internal_os_startup(void)
{
    (void)InitOnceExecuteOnce(&dj_internal_winsock_once,
                              d_internal_tcp_winsock_start,
                              NULL,
                              NULL);

    return dj_internal_winsock_started;
}

/**
 * @brief Keeps a socket from being inherited by child processes, Winsock's
 *        close-on-exec.
 *
 * @param[in] _handle  the SOCKET.
 */
static
void
d_internal_os_cloexec(
    dj_tcp_native _handle
)
{
    (void)SetHandleInformation((HANDLE)_handle,
                               HANDLE_FLAG_INHERIT,
                               0);

    return;
}

/**
 * @brief Does nothing: Winsock never raises SIGPIPE.
 *
 * @param[in] _handle  the SOCKET, unused.
 */
static
void
d_internal_os_no_sigpipe(
    dj_tcp_native _handle
)
{
    (void)_handle;

    return;
}

/**
 * @brief Readies a new socket: not inherited by child processes.
 *
 * @param[in] _handle  the SOCKET.
 */
static
void
d_internal_os_prepare(
    dj_tcp_native _handle
)
{
    d_internal_os_cloexec(_handle);
    d_internal_os_no_sigpipe(_handle);

    return;
}

/**
 * @brief Opens a new, prepared stream socket.
 *
 * @param[in] _family  the address family.
 * @return the socket; D_TCP_SOCKET_INVALID on failure, the cause in
 *         WSAGetLastError().
 */
static
dj_tcp_socket
d_internal_os_open(
    int _family
)
{
    const dj_tcp_native handle = socket(_family,
                                        SOCK_STREAM,
                                        0);

    // a failure leaves its code for WSAGetLastError
    if (handle == INVALID_SOCKET)
    {
        return D_TCP_SOCKET_INVALID;
    }

    d_internal_os_prepare(handle);

    return (dj_tcp_socket)handle;
}

/**
 * @brief Accepts one waiting connection, prepared as a new socket is.
 *
 * @param[in] _listening  the listening socket.
 * @return the new socket; D_TCP_SOCKET_INVALID on failure, the cause in
 *         WSAGetLastError().
 */
static
dj_tcp_socket
d_internal_os_accept(
    dj_tcp_socket _listening
)
{
    const dj_tcp_native accepted = accept(d_internal_os_handle(_listening),
                                          NULL,
                                          NULL);

    // a failure leaves its code for WSAGetLastError
    if (accepted == INVALID_SOCKET)
    {
        return D_TCP_SOCKET_INVALID;
    }

    d_internal_os_prepare(accepted);

    return (dj_tcp_socket)accepted;
}

/**
 * @brief Closes a socket, with closesocket.
 *
 * @param[in] _socket  the socket.
 *
 * Closes a socket.
 */
static
void
d_internal_os_close(
    dj_tcp_socket _socket
)
{
    (void)closesocket(d_internal_os_handle(_socket));

    return;
}

/**
 * @brief Receives once, at most INT_MAX bytes, Winsock's limit.
 *
 * @param[in]  _socket  the socket.
 * @param[out] _buffer  where the bytes go.
 * @param[in]  _size    the most to read.
 * @return the count received and D_NET_OK, none at the stream's end; or none,
 *         with the system's error.
 *
 * One recv of at most INT_MAX bytes, Winsock's limit.
 */
static
struct dj_net_io_result
d_internal_os_receive(
    dj_tcp_socket _socket,
    void*         _buffer,
    size_t        _size
)
{
    const int want     = (_size > (size_t)INT_MAX) ? INT_MAX
                                                   : (int)_size;
    const int received = recv(d_internal_os_handle(_socket),
                              (char*)_buffer,
                              want,
                              0);

    // a failure's code is the answer
    if (received == SOCKET_ERROR)
    {
        return d_net_io_result_make(0u,
                                    d_internal_os_error());
    }

    return d_net_io_result_make((size_t)received,
                                D_NET_OK);
}

/**
 * @brief Sends once, at most INT_MAX bytes, Winsock's limit.
 *
 * @param[in] _socket  the socket.
 * @param[in] _data    the bytes.
 * @param[in] _size    how many.
 * @return the count sent and D_NET_OK, or none with the system's error.
 *
 * One send of at most INT_MAX bytes, Winsock's limit.
 */
static
struct dj_net_io_result
d_internal_os_send(
    dj_tcp_socket _socket,
    const void*   _data,
    size_t        _size
)
{
    const int want = (_size > (size_t)INT_MAX) ? INT_MAX
                                               : (int)_size;
    const int sent = send(d_internal_os_handle(_socket),
                          (const char*)_data,
                          want,
                          0);

    // a failure's code is the answer
    if (sent == SOCKET_ERROR)
    {
        return d_net_io_result_make(0u,
                                    d_internal_os_error());
    }

    return d_net_io_result_make((size_t)sent,
                                D_NET_OK);
}

/**
 * @brief Switches a socket between blocking and non-blocking.
 *
 * @param[in] _socket    the socket.
 * @param[in] _blocking  whether it blocks.
 * @return true if switched; false otherwise.
 */
static
bool
d_internal_os_set_blocking(
    dj_tcp_socket _socket,
    bool          _blocking
)
{
    // FIONBIO is unsigned in the headers, while the parameter is a long
    const long request = (long)FIONBIO;
    u_long     mode    = (_blocking) ? 0u
                                     : 1u;

    return (ioctlsocket(d_internal_os_handle(_socket),
                        request,
                        &mode) == 0);
}

/**
 * @brief Waits on sockets: WSAPoll, Winsock's poll.
 *
 * @param[in,out] _watched     the sockets and what each waits for; their
 *                             answers are set.
 * @param[in]     _count       how many.
 * @param[in]     _timeout_ms  the most to wait; -1 for no limit.
 * @return how many are ready; 0 on a timeout; SOCKET_ERROR on failure.
 */
static
int
d_internal_os_poll(
    struct pollfd* _watched,
    unsigned int   _count,
    int            _timeout_ms
)
{
    return WSAPoll(_watched,
                   (ULONG)_count,
                   _timeout_ms);
}

/**
 * @brief Gives a listener no wake pipe: Winsock needs none.
 *
 * @param[in,out] _listener  the listener; its pipe's ends stay invalid.
 * @return true, always.
 *
 * closesocket cancels an accept blocked on the socket.
 */
static
bool
d_internal_os_wake_open(
    struct dj_tcp_listener* _listener
)
{
    (void)_listener;

    return true;
}

/**
 * @brief Does nothing: there is no wake pipe to write under Winsock.
 *
 * @param[in,out] _listener  the listener, unused.
 */
static
void
d_internal_os_wake_signal(
    struct dj_tcp_listener* _listener
)
{
    (void)_listener;

    return;
}

/**
 * @brief Waits for nothing: under Winsock it is closing the socket that ends
 *        an accept on it.
 *
 * @param[in,out] _listener  the listener, unused.
 */
static
void
d_internal_os_wake_wait(
    struct dj_tcp_listener* _listener
)
{
    (void)_listener;

    return;
}

/**
 * @brief Closes nothing: Winsock's listener has no wake pipe.
 *
 * @param[in,out] _listener  the listener.
 *
 * Nothing to close; see d_internal_os_wake_open.
 */
static
void
d_internal_os_wake_close(
    struct dj_tcp_listener* _listener
)
{
    (void)_listener;

    return;
}

/**
 * @brief Waits, when there is a limit, until the listening socket has a
 *        connection.
 *
 * @param[in,out] _listener  the listener.
 * @param[in]     _wait_ms   the longest wait; negative is unlimited.
 * @return D_NET_OK, at once without a limit; D_NET_ERROR_TIMED_OUT; or
 *         WSAPoll's error.
 *
 * Without a limit there is nothing to await: accept itself blocks, and
 * closesocket interrupts it. With one, WSAPoll waits on the listening socket,
 * and a close from another thread is seen when the wait ends.
 */
static
enum dj_net_error
d_internal_os_await_accept(
    struct dj_tcp_listener* _listener,
    int                     _wait_ms
)
{
    // an unlimited wait is accept's own
    if (_wait_ms < 0)
    {
        return D_NET_OK;
    }

    struct pollfd watched = { .fd      =
        d_internal_os_handle(_listener->socket),
                              .events  = POLLIN,
                              .revents = 0 };
    const int     ready   = d_internal_os_poll(&watched,
                                               1u,
                                               _wait_ms);

    // a failed wait is the system's error
    if (ready < 0)
    {
        return d_internal_os_error();
    }

    return (ready == 0) ? D_NET_ERROR_TIMED_OUT
                        : D_NET_OK;
}

/**
 * @brief Waits until a connect under way finishes, or the wait runs out, select
 *        watching both outcomes.
 *
 * @param[in] _socket   the socket.
 * @param[in] _wait_ms  the longest wait; negative is unlimited.
 * @return D_NET_OK once it has finished, either way; D_NET_ERROR_TIMED_OUT; or
 *         select's error.
 *
 * Waits until a connect under way finishes, one way or the other, or until the
 * wait runs out; a negative wait is unlimited. Winsock reports a connect that
 * succeeded as writable and one that failed in select's exceptfds, its
 * documented contract; WSAPoll has not always reported a failed one, so select
 * watches both.
 */
static
enum dj_net_error
d_internal_os_await_connect(
    dj_tcp_socket _socket,
    int           _wait_ms
)
{
    const SOCKET   handle   = d_internal_os_handle(_socket);
    struct timeval limit    =
    {
        .tv_sec  = (long)(_wait_ms / 1000),
        .tv_usec = (long)((_wait_ms % 1000) * 1000)
    };
    fd_set         writable = {0};
    fd_set         failed   = {0};

    FD_ZERO(&writable);
    FD_ZERO(&failed);
    FD_SET(handle,
           &writable);
    FD_SET(handle,
           &failed);

    // Winsock's select takes no count, and is not interrupted by signals
    const int ready = select(0,
                             NULL,
                             &writable,
                             &failed,
                             (_wait_ms < 0) ? NULL : &limit);

    // finished, one way or the other
    if (ready > 0)
    {
        return D_NET_OK;
    }

    return (ready == 0) ? D_NET_ERROR_TIMED_OUT
                        : d_internal_os_error();
}

/**
 * @brief Refuses a unix-domain endpoint, which Winsock does not serve.
 *
 * @param[in]  _endpoint  the endpoint.
 * @param[out] _address   the address.
 * @param[out] _length    its length.
 * @return D_NET_ERROR_UNSUPPORTED.
 *
 * Unix-domain sockets are not served under Winsock: a facility the platform
 * does not have, which no retry helps.
 */
static
enum dj_net_error
d_internal_os_unix_address(
    const struct dj_net_endpoint* _endpoint,
    struct sockaddr_storage*      _address,
    socklen_t*                    _length
)
{
    (void)_endpoint;
    (void)_address;
    (void)_length;

    return D_NET_ERROR_UNSUPPORTED;
}

/**
 * @brief Records no endpoint: only IPv4 and IPv6 addresses have them under
 *        Winsock.
 *
 * @param[in]  _address  the address, unused.
 * @param[in]  _length   its length, unused.
 * @param[out] _out      not written.
 * @return false, always.
 */
static
bool
d_internal_os_endpoint_other(
    const struct sockaddr_storage* _address,
    socklen_t                      _length,
    struct dj_net_endpoint*        _out
)
{
    (void)_address;
    (void)_length;
    (void)_out;

    return false;
}

/**
 * @brief Does nothing: no unix-domain path is created under Winsock.
 *
 * @param[in] _endpoint  the endpoint, unused.
 */
static
void
d_internal_os_remove_path(
    const struct dj_net_endpoint* _endpoint
)
{
    (void)_endpoint;

    return;
}

/**
 * @brief Gives the shutdown() direction for a mode.
 *
 * @param[in] _mode  the mode.
 * @return SD_RECEIVE, SD_SEND or SD_BOTH; -1 for no mode.
 */
static
int
d_internal_os_shutdown_how(
    enum dj_net_shutdown _mode
)
{
    switch (_mode)
    {
        case D_NET_SHUTDOWN_READ:
            return SD_RECEIVE;
        case D_NET_SHUTDOWN_WRITE:
            return SD_SEND;
        case D_NET_SHUTDOWN_BOTH:
            return SD_BOTH;
        default:
            return -1;
    }
}

/**
 * @brief Leaves a listening socket blocking.
 *
 * @param[in] _socket  the socket, unused.
 *
 * closesocket wakes an accept blocked on it, and that is how an unlimited wait
 * ends.
 */
static
void
d_internal_os_listening(
    dj_tcp_socket _socket
)
{
    (void)_socket;

    return;
}

/**
 * @brief Sets SO_RCVTIMEO and SO_SNDTIMEO, a DWORD of milliseconds apiece.
 *
 * @param[in] _socket      the socket.
 * @param[in] _timeout_ms  the timeout; 0 lifts both.
 * @return true if both were set; false otherwise.
 */
static
bool
d_internal_os_set_timeout(
    dj_tcp_socket _socket,
    long          _timeout_ms
)
{
    const dj_tcp_native handle = d_internal_os_handle(_socket);
    const DWORD         limit  = (DWORD)_timeout_ms;

    return ( (setsockopt(handle,
                         SOL_SOCKET,
                         SO_RCVTIMEO,
                         (const char*)&limit,
                         (int)sizeof(limit)) == 0) &&
             (setsockopt(handle,
                         SOL_SOCKET,
                         SO_SNDTIMEO,
                         (const char*)&limit,
                         (int)sizeof(limit)) == 0) );
}

/**
 * @brief Passes an error on: Winsock reports an expired limit as TIMED_OUT
 *        already.
 *
 * @param[in] _socket  the socket.
 * @param[in] _error   the call's error.
 * @return `_error`.
 *
 * Winsock reports an expired limit as WSAETIMEDOUT, which maps to
 * D_NET_ERROR_TIMED_OUT already.
 */
static
enum dj_net_error
d_internal_os_expired(
    dj_tcp_socket     _socket,
    enum dj_net_error _error
)
{
    (void)_socket;

    return _error;
}

/**
 * @brief Counts what recv could return now, by ioctlsocket with FIONREAD.
 *
 * @param[in]  _socket     the socket.
 * @param[out] _out_count  the count.
 * @return true if counted; false otherwise.
 */
static
bool
d_internal_tcp_os_count(
    dj_tcp_socket _socket,
    size_t*       _out_count
)
{
    // FIONREAD is unsigned in the headers, while the parameter is a long
    const long request = (long)FIONREAD;
    u_long     count   = 0u;

    // a refused request leaves the count unknown
    if (ioctlsocket(d_internal_os_handle(_socket),
                    request,
                    &count) != 0)
    {
        return false;
    }

    *_out_count = (size_t)count;

    return true;
}

/**
 * @brief Gets this host's name by Winsock's gethostname, which takes its size
 *        as an int.
 *
 * @param[out] _name  the storage, whose last byte the caller has zeroed and
 *                    does not offer.
 * @param[in]  _size  the room offered.
 * @return true if got; false otherwise.
 */
static
bool
d_internal_tcp_os_host_name(
    char*  _name,
    size_t _size
)
{
    return (gethostname(_name,
                        (int)_size) == 0);
}

#endif  // D_INTERNAL_TCP_BACKEND

#if (D_INTERNAL_TCP_BACKEND != D_ENV_TCP_BACKEND_NONE)

/**
 * @brief Maps a getaddrinfo failure onto dj_net_error (net's decision 50).
 *
 * @param[in] _code  the failure.
 * @return HOST_NOT_FOUND for a name that does not resolve or has no address;
 *         TIMED_OUT for a temporary failure; HOST_UNREACHABLE for a resolver
 *         that failed for good; UNSUPPORTED for a family the platform lacks;
 *         INVALID_ARGUMENT for bad flags; OUT_OF_MEMORY for memory; the
 *         system's error behind EAI_SYSTEM; UNKNOWN for the rest.
 */
static
enum dj_net_error
d_internal_tcp_resolver_error(
    int _code
)
{
    // the platform's catch-all defers to the system's own error
    if (d_internal_os_resolver_system(_code))
    {
        return d_internal_os_error();
    }

    switch (_code)
    {
        case EAI_AGAIN:
            return D_NET_ERROR_TIMED_OUT;
        case EAI_MEMORY:
            return D_NET_ERROR_OUT_OF_MEMORY;
        case EAI_NONAME:
#if defined(EAI_NODATA) && (EAI_NODATA != EAI_NONAME)
        case EAI_NODATA:
#endif

            return D_NET_ERROR_HOST_NOT_FOUND;
        case EAI_FAIL:
            return D_NET_ERROR_HOST_UNREACHABLE;
        case EAI_FAMILY:
            return D_NET_ERROR_UNSUPPORTED;
        case EAI_BADFLAGS:
            return D_NET_ERROR_INVALID_ARGUMENT;
        default:
            return D_NET_ERROR_UNKNOWN;
    }
}

/**
 * @brief Sets an int socket option to 0 or 1.
 *
 * @param[in] _socket  the socket.
 * @param[in] _level   the option's level.
 * @param[in] _name    the option.
 * @param[in] _on      whether 1.
 *
 * A failure is ignored, as tcp.hpp ignored it: the options only tune a working
 * socket.
 */
static
void
d_internal_tcp_set_option(
    dj_tcp_socket _socket,
    int           _level,
    int           _name,
    bool          _on
)
{
    const int value = (_on) ? 1
                            : 0;

    (void)setsockopt(d_internal_os_handle(_socket),
                     _level,
                     _name,
                     (const char*)&value,
                     (socklen_t)sizeof(value));

    return;
}

/**
 * @brief Sets TCP_NODELAY where the platform has it.
 *
 * @param[in] _socket  the socket.
 */
static
void
d_internal_tcp_set_no_delay(
    dj_tcp_socket _socket
)
{
#if D_ENV_TCP_HAS_NODELAY
    d_internal_tcp_set_option(_socket,
                              IPPROTO_TCP,
                              TCP_NODELAY,
                              true);
#else
    (void)_socket;
#endif  // D_ENV_TCP_HAS_NODELAY

    return;
}

/**
 * @brief Sets SO_REUSEPORT where the platform has it.
 *
 * @param[in] _socket  the socket.
 */
static
void
d_internal_tcp_set_reuse_port(
    dj_tcp_socket _socket
)
{
#ifdef SO_REUSEPORT
    d_internal_tcp_set_option(_socket,
                              SOL_SOCKET,
                              SO_REUSEPORT,
                              true);
#else
    (void)_socket;
#endif  // SO_REUSEPORT

    return;
}

/**
 * @brief Records an IP address as numeric text, a port and a protocol.
 *
 * @param[in]  _family    AF_INET or AF_INET6.
 * @param[in]  _address   the in_addr or in6_addr.
 * @param[in]  _port      the port.
 * @param[in]  _protocol  the protocol.
 * @param[out] _out       the endpoint.
 * @return true if recorded; false otherwise.
 */
static
bool
d_internal_tcp_endpoint_numeric(
    int                     _family,
    const void*             _address,
    dj_net_port             _port,
    enum dj_net_protocol    _protocol,
    struct dj_net_endpoint* _out
)
{
    // room for the longest numeric address, IPv6's, and its terminator
    char text[INET6_ADDRSTRLEN] = { 0 };

    // a family inet_ntop cannot print has no endpoint
    if (!inet_ntop(_family,
                   _address,
                   text,
                   (socklen_t)sizeof(text)))
    {
        return false;
    }

    const struct dj_pack_text host = { text,
                                      strlen(text) };

    return (d_net_endpoint_set(_out,
                               host,
                               _port,
                               _protocol) == D_NET_OK);
}

/**
 * @brief Records an address as an endpoint.
 *
 * @param[in]  _address   the address.
 * @param[in]  _length    its length.
 * @param[in]  _protocol  D_NET_PROTOCOL_UDP for a datagram socket, TCP
 *                        otherwise.
 * @param[out] _out       the endpoint; empty for an address it cannot express.
 * @return true if recorded; false otherwise.
 *
 * IPv4 and IPv6 here, anything else by the platform layer.
 */
static
bool
d_internal_tcp_endpoint_from(
    const struct sockaddr_storage* _address,
    socklen_t                      _length,
    enum dj_net_protocol           _protocol,
    struct dj_net_endpoint*        _out
)
{
    const enum dj_net_protocol ip = (_protocol == D_NET_PROTOCOL_UDP)
                                       ? D_NET_PROTOCOL_UDP
                                       : D_NET_PROTOCOL_TCP;

    d_net_endpoint_init(_out);

    // IPv4: the address and port of a sockaddr_in
    if (_address->ss_family == AF_INET)
    {
        const struct sockaddr_in* ip4 = (const struct sockaddr_in*)_address;

        return d_internal_tcp_endpoint_numeric(AF_INET,
                                               &ip4->sin_addr,
                                               ntohs(ip4->sin_port),
                                               ip,
                                               _out);
    }

    // IPv6 likewise
    if (_address->ss_family == AF_INET6)
    {
        const struct sockaddr_in6* ip6 = (const struct sockaddr_in6*)_address;

        return d_internal_tcp_endpoint_numeric(AF_INET6,
                                               &ip6->sin6_addr,
                                               ntohs(ip6->sin6_port),
                                               ip,
                                               _out);
    }

    return d_internal_os_endpoint_other(_address,
                                        _length,
                                        _out);
}

/**
 * @brief Records both ends of a connection's socket, leaving empty any the
 *        system cannot name.
 *
 * @param[in,out] _connection  the connection.
 *
 * A unix-domain client is usually unnamed.
 */
static
void
d_internal_tcp_record_endpoints(
    struct dj_tcp_connection* _connection
)
{
    const dj_tcp_native     handle  = d_internal_os_handle(_connection->socket);
    struct sockaddr_storage address = { 0 };
    socklen_t               length  = (socklen_t)sizeof(address);

    d_net_endpoint_init(&_connection->remote);
    d_net_endpoint_init(&_connection->local);

    // the peer, where it has a name
    if (getpeername(handle,
                    (struct sockaddr*)&address,
                    &length) == 0)
    {
        (void)d_internal_tcp_endpoint_from(&address,
                                           length,
                                           _connection->protocol,
                                           &_connection->remote);
    }

    length = (socklen_t)sizeof(address);

    // this end, likewise
    if (getsockname(handle,
                    (struct sockaddr*)&address,
                    &length) == 0)
    {
        (void)d_internal_tcp_endpoint_from(&address,
                                           length,
                                           _connection->protocol,
                                           &_connection->local);
    }

    return;
}

/**
 * @brief Makes a closed connection the owner of a connected socket.
 *
 * @param[out] _connection  the connection; owns the socket after.
 * @param[in]  _socket      the socket.
 * @param[in]  _protocol    TCP or unix-domain.
 * @return D_NET_OK.
 *
 * Makes a closed connection the owner of a connected socket.
 */
static
enum dj_net_error
d_internal_tcp_take(
    struct dj_tcp_connection* _connection,
    dj_tcp_socket             _socket,
    enum dj_net_protocol      _protocol
)
{
    _connection->socket   = _socket;
    _connection->protocol = _protocol;
    d_internal_tcp_record_endpoints(_connection);

    return D_NET_OK;
}

/**
 * @brief Gives a finished connect's outcome: the socket's pending error,
 *        SO_ERROR.
 *
 * @param[in] _socket  the socket.
 * @return D_NET_OK, or the error.
 */
static
enum dj_net_error
d_internal_tcp_pending_error(
    dj_tcp_socket _socket
)
{
    int       code   = 0;
    socklen_t length = (socklen_t)sizeof(code);

    // an unreadable outcome is the system's error
    if (getsockopt(d_internal_os_handle(_socket),
                   SOL_SOCKET,
                   SO_ERROR,
                   (char*)&code,
                   &length) != 0)
    {
        return d_internal_os_error();
    }

    return d_internal_os_map(code);
}

/**
 * @brief Connects once, finishing one that is under way by waiting for the
 *        socket.
 *
 * @param[in] _socket   the socket.
 * @param[in] _address  the address.
 * @param[in] _length   its length.
 * @param[in] _wait_ms  the longest wait; negative is unlimited.
 * @return D_NET_OK; the connect's pending error; D_NET_ERROR_TIMED_OUT; or the
 *         system's error.
 *
 * One connect. One that has not finished at once - under way on a non-blocking
 * socket, or interrupted by a signal, after which it continues in the
 * background - is finished by waiting for the socket to become writable and
 * reading its pending error; calling connect again would not report the
 * outcome.
 */
static
enum dj_net_error
d_internal_tcp_connect_once(
    dj_tcp_socket          _socket,
    const struct sockaddr* _address,
    socklen_t              _length,
    int                    _wait_ms
)
{
    // connected at once
    if (connect(d_internal_os_handle(_socket),
                _address,
                _length) == 0)
    {
        return D_NET_OK;
    }

    // under way: wait for the outcome
    if ( (d_internal_os_in_progress()) ||
         (d_internal_os_interrupted()) )
    {
        const enum dj_net_error ready = d_internal_os_await_connect(_socket,
                                                                    _wait_ms);

        return (ready == D_NET_OK) ? d_internal_tcp_pending_error(_socket)
                                           : ready;
    }

    return d_internal_os_error();
}

/**
 * @brief Connects a socket to one address, non-blocking for the connect when
 *        there is a timeout.
 *
 * @param[in] _socket      the socket.
 * @param[in] _address     the address.
 * @param[in] _length      its length.
 * @param[in] _timeout_ms  the timeout; 0 blocks.
 * @return D_NET_OK, or the connect's or the system's error.
 *
 * Connects a socket to one address. Without a timeout the connect blocks; with
 * one the socket is non-blocking for the connect, and blocking again after, as
 * every socket here is.
 */
static
enum dj_net_error
d_internal_tcp_connect_socket(
    dj_tcp_socket          _socket,
    const struct sockaddr* _address,
    socklen_t              _length,
    long                   _timeout_ms
)
{
    const bool timed = (_timeout_ms > 0);
    const int  wait  = (!timed)                   ? -1
                     : (_timeout_ms > INT_MAX)    ? INT_MAX
                                                  : (int)_timeout_ms;

    // a timed connect must not block
    if ( (timed) &&
         (!d_internal_os_set_blocking(_socket,
                                      false)) )
    {
        return d_internal_os_error();
    }

    const enum dj_net_error result = d_internal_tcp_connect_once(_socket,
                                                                 _address,
                                                                 _length,
                                                                 wait);

    // the socket blocks again
    if (timed)
    {
        (void)d_internal_os_set_blocking(_socket,
                                         true);
    }

    return result;
}

/**
 * @brief Resolves an endpoint into stream addresses.
 *
 * @param[in]  _endpoint  the endpoint.
 * @param[in]  _passive   whether they are to bind, an empty host meaning every
 *                        local address, or to connect to, meaning loopback.
 * @param[out] _out       the list, the caller's to free with freeaddrinfo.
 * @return D_NET_OK, or the resolver's error, as net's.
 *
 * Resolves an endpoint into stream addresses: passive ones to bind, where an
 * empty host means every local address, or active ones to connect to, where it
 * means loopback.
 */
static
enum dj_net_error
d_internal_tcp_resolve(
    const struct dj_net_endpoint* _endpoint,
    bool                          _passive,
    struct addrinfo**             _out
)
{
    // the port as text, as getaddrinfo takes it
    char port[D_NET_PORT_TEXT_MAX + 1] = { 0 };

    const struct addrinfo hints = { .ai_flags    = (_passive) ? AI_PASSIVE
                                                              : 0,
                                    .ai_family   = AF_UNSPEC,
                                    .ai_socktype = SOCK_STREAM };

    (void)d_net_port_format(_endpoint->port,
                            port,
                            sizeof(port));

    const int code = getaddrinfo((_endpoint->host[0] != '\0') ? _endpoint->host
                                                              : NULL,
                                 port,
                                 &hints,
                                 _out);

    return (code == 0) ? D_NET_OK
                       : d_internal_tcp_resolver_error(code);
}

/**
 * @brief Opens a socket for one resolved address, and connects it.
 *
 * @param[in,out] _connection  the connection.
 * @param[in]     _entry       the address.
 * @param[in]     _options     the options.
 * @return D_NET_OK, or the error of opening or connecting it.
 *
 * Opens a socket for one resolved address and connects it.
 */
static
enum dj_net_error
d_internal_tcp_connect_address(
    struct dj_tcp_connection*    _connection,
    const struct addrinfo*       _entry,
    const struct dj_tcp_options* _options
)
{
    const dj_tcp_socket candidate = d_internal_os_open(_entry->ai_family);

    // a family that cannot be opened fails this address
    if (candidate == D_TCP_SOCKET_INVALID)
    {
        return d_internal_os_error();
    }

    // Nagle is disabled before the first byte
    if (_options->no_delay)
    {
        d_internal_tcp_set_no_delay(candidate);
    }

    const enum dj_net_error result =
        d_internal_tcp_connect_socket(candidate,
                                      _entry->ai_addr,
                                      (socklen_t)_entry->ai_addrlen,
                                      _options->connect_timeout_ms);

    // a failed connect's socket is discarded
    if (result != D_NET_OK)
    {
        d_internal_os_close(candidate);

        return result;
    }

    return d_internal_tcp_take(_connection,
                               candidate,
                               D_NET_PROTOCOL_TCP);
}

/**
 * @brief Tries each resolved address in turn, stopping at the first to connect.
 *
 * @param[in,out] _connection  the connection.
 * @param[in]     _endpoint    the endpoint.
 * @param[in]     _options     the options.
 * @return D_NET_OK; the resolver's error; or the last failure.
 *
 * Tries each resolved address in turn, stopping at the first to connect; the
 * last failure is reported when none does.
 */
static
enum dj_net_error
d_internal_tcp_connect_tcp(
    struct dj_tcp_connection*     _connection,
    const struct dj_net_endpoint* _endpoint,
    const struct dj_tcp_options*  _options
)
{
    struct addrinfo*        results = NULL;
    const enum dj_net_error found   = d_internal_tcp_resolve(_endpoint,
                                                             false,
                                                             &results);

    // an unresolved host has no address to try
    if (found != D_NET_OK)
    {
        return found;
    }

    enum dj_net_error last = D_NET_ERROR_HOST_UNREACHABLE;

    // try each address until one connects
    for (const struct addrinfo* entry = results;
         entry != NULL;
         entry = entry->ai_next)
    {
        last = d_internal_tcp_connect_address(_connection,
                                              entry,
                                              _options);

        // the first connection ends the search
        if (last == D_NET_OK)
        {
            break;
        }
    }

    freeaddrinfo(results);

    return last;
}

/**
 * @brief Connects to a unix-domain socket's path.
 *
 * @param[in,out] _connection  the connection.
 * @param[in]     _endpoint    the endpoint.
 * @param[in]     _options     the options.
 * @return D_NET_OK, or the error of the path, the socket or the connect.
 *
 * Connects to a unix-domain socket's path.
 */
static
enum dj_net_error
d_internal_tcp_connect_unix(
    struct dj_tcp_connection*     _connection,
    const struct dj_net_endpoint* _endpoint,
    const struct dj_tcp_options*  _options
)
{
    struct sockaddr_storage address = { 0 };
    socklen_t               length  = 0;
    const enum dj_net_error built   = d_internal_os_unix_address(_endpoint,
                                                                 &address,
                                                                 &length);

    // a path the platform cannot address fails before a socket exists
    if (built != D_NET_OK)
    {
        return built;
    }

    const dj_tcp_socket candidate = d_internal_os_open(address.ss_family);

    // a socket that cannot be opened ends the attempt
    if (candidate == D_TCP_SOCKET_INVALID)
    {
        return d_internal_os_error();
    }

    const enum dj_net_error result =
        d_internal_tcp_connect_socket(candidate,
                                      (const struct sockaddr*)&address,
                                      length,
                                      _options->connect_timeout_ms);

    // a failed connect's socket is discarded
    if (result != D_NET_OK)
    {
        d_internal_os_close(candidate);

        return result;
    }

    return d_internal_tcp_take(_connection,
                               candidate,
                               D_NET_PROTOCOL_UNIX);
}

/*
d_tcp_available
  Starting the backend is the test of it: BSD sockets always pass, Winsock
passes once started.
*/
bool
d_tcp_available(void)
{
    return d_internal_os_startup();
}

/*
d_tcp_error_from_native
  The platform layer's mapping, shared with every other function here.
*/
enum dj_net_error
d_tcp_error_from_native(
    int _code
)
{
    return d_internal_os_map(_code);
}

/*
d_tcp_socket_cloexec
  The platform layer's close-on-exec, for a socket made elsewhere.
*/
void
d_tcp_socket_cloexec(
    dj_tcp_socket _socket
)
{
    // no socket, nothing to mark
    if (_socket != D_TCP_SOCKET_INVALID)
    {
        d_internal_os_cloexec(d_internal_os_handle(_socket));
    }

    return;
}

/*
d_tcp_socket_no_sigpipe
  The platform layer's per-socket SIGPIPE suppression, for a socket made
elsewhere.
*/
void
d_tcp_socket_no_sigpipe(
    dj_tcp_socket _socket
)
{
    // no socket, nothing to mark
    if (_socket != D_TCP_SOCKET_INVALID)
    {
        d_internal_os_no_sigpipe(d_internal_os_handle(_socket));
    }

    return;
}

/**
 * @brief Gives a connection just opened its I/O timeout, closing it when the
 *        limit cannot be set.
 *
 * @param[in,out] _connection  the connection.
 * @param[in]     _timeout_ms  the timeout; 0 sets none.
 * @return D_NET_OK, or the error of setting it, the connection closed.
 *
 * Gives a connection just opened its I/O timeout. A limit that cannot be set
 * closes the connection again: a caller who asked for one must not be handed a
 * socket that can hang.
 */
static
enum dj_net_error
d_internal_tcp_limit(
    struct dj_tcp_connection* _connection,
    long                      _timeout_ms
)
{
    // no limit asked for, none to set
    if (_timeout_ms <= 0)
    {
        return D_NET_OK;
    }

    const enum dj_net_error limited = d_tcp_connection_set_timeout(_connection,
                                                                   _timeout_ms);

    // a connection that could hang is no connection
    if (limited != D_NET_OK)
    {
        d_tcp_connection_close(_connection);
    }

    return limited;
}

/**
 * @brief Connects by the endpoint's protocol.
 *
 * @param[in,out] _connection  the connection.
 * @param[in]     _endpoint    the endpoint.
 * @param[in]     _options     the options.
 * @return D_NET_OK; the connect's error; or D_NET_ERROR_INVALID_ARGUMENT for a
 *         protocol other than TCP or unix-domain.
 *
 * Connects by the endpoint's protocol.
 */
static
enum dj_net_error
d_internal_tcp_connect_protocol(
    struct dj_tcp_connection*     _connection,
    const struct dj_net_endpoint* _endpoint,
    const struct dj_tcp_options*  _options
)
{
    switch (_endpoint->protocol)
    {
        case D_NET_PROTOCOL_TCP:
            return d_internal_tcp_connect_tcp(_connection,
                                              _endpoint,
                                              _options);
        case D_NET_PROTOCOL_UNIX:
            return d_internal_tcp_connect_unix(_connection,
                                               _endpoint,
                                               _options);
        default:
            return D_NET_ERROR_INVALID_ARGUMENT;
    }
}

/*
d_tcp_connect
  Validates, starts the backend, dispatches on the protocol, and limits the
connection's I/O. The connection is closed first, so every failure leaves
it closed.
*/
enum dj_net_error
d_tcp_connect(
    struct dj_tcp_connection*     _connection,
    const struct dj_net_endpoint* _endpoint,
    const struct dj_tcp_options*  _options
)
{
    // parameter validation
    if ( (!_connection) ||
         (!_endpoint) )
    {
        d_tcp_connection_init(_connection);

        return D_NET_ERROR_INVALID_ARGUMENT;
    }

    struct dj_tcp_options defaults = { .connect_timeout_ms = 0 };

    d_tcp_options_init(&defaults);
    d_tcp_connection_init(_connection);

    // Winsock starts here on first use
    if (!d_internal_os_startup())
    {
        return D_NET_ERROR_NETWORK_DOWN;
    }

    const struct dj_tcp_options* chosen    = (_options) ? _options
                                                       : &defaults;
    const enum dj_net_error      connected =
        d_internal_tcp_connect_protocol(_connection,
                                        _endpoint,
                                        chosen);

    // a connection that failed to open has nothing to limit
    if (connected != D_NET_OK)
    {
        return connected;
    }

    return d_internal_tcp_limit(_connection,
                                chosen->io_timeout_ms);
}

/*
d_tcp_connection_adopt
  A refused socket is closed rather than leaked, since its ownership passed
with the call. UDP is accepted so a connected datagram socket can be
wrapped, as tcp.hpp's socket_connection allowed.
*/
enum dj_net_error
d_tcp_connection_adopt(
    struct dj_tcp_connection* _connection,
    dj_tcp_socket             _socket,
    enum dj_net_protocol      _protocol
)
{
    d_tcp_connection_init(_connection);

    // parameter validation; a refused socket is still the callee's
    if ( (!_connection)                     ||
         (_socket == D_TCP_SOCKET_INVALID)  ||
         ( (_protocol != D_NET_PROTOCOL_TCP)  &&
           (_protocol != D_NET_PROTOCOL_UDP)  &&
           (_protocol != D_NET_PROTOCOL_UNIX) ) )
    {
        // a real socket is closed, not leaked
        if (_socket != D_TCP_SOCKET_INVALID)
        {
            d_internal_os_close(_socket);
        }

        return D_NET_ERROR_INVALID_ARGUMENT;
    }

    return d_internal_tcp_take(_connection,
                               _socket,
                               _protocol);
}

/*
d_tcp_connection_read
  A zero-byte read is answered here: recv would return 0, which reads as the
end of the stream.
*/
struct dj_net_io_result
d_tcp_connection_read(
    struct dj_tcp_connection* _connection,
    void*                     _buffer,
    size_t                    _size
)
{
    // parameter validation
    if ( (!_connection) ||
         ( (!_buffer) &&
           (_size != 0u) ) )
    {
        return d_net_io_result_make(0u,
                                    D_NET_ERROR_INVALID_ARGUMENT);
    }

    // a closed connection has nothing to read
    if (_connection->socket == D_TCP_SOCKET_INVALID)
    {
        return d_net_io_result_make(0u,
                                    D_NET_ERROR_CLOSED);
    }

    // nothing asked for, nothing read
    if (_size == 0u)
    {
        return d_net_io_result_make(0u,
                                    D_NET_OK);
    }

    struct dj_net_io_result result = d_internal_os_receive(_connection->socket,
                                                           _buffer,
                                                           _size);

    // under a limit, the system's "nothing yet" is the limit expiring
    if (_connection->timeout_ms > 0)
    {
        result.error = d_internal_os_expired(_connection->socket,
                                             result.error);
    }

    return result;
}

/*
d_tcp_connection_write
  A zero-byte write is answered here, never reaching the system.
*/
struct dj_net_io_result
d_tcp_connection_write(
    struct dj_tcp_connection* _connection,
    const void*               _data,
    size_t                    _size
)
{
    // parameter validation
    if ( (!_connection) ||
         ( (!_data) &&
           (_size != 0u) ) )
    {
        return d_net_io_result_make(0u,
                                    D_NET_ERROR_INVALID_ARGUMENT);
    }

    // a closed connection takes nothing
    if (_connection->socket == D_TCP_SOCKET_INVALID)
    {
        return d_net_io_result_make(0u,
                                    D_NET_ERROR_CLOSED);
    }

    // nothing given, nothing written
    if (_size == 0u)
    {
        return d_net_io_result_make(0u,
                                    D_NET_OK);
    }

    struct dj_net_io_result result = d_internal_os_send(_connection->socket,
                                                        _data,
                                                        _size);

    // under a limit, the system's "nothing yet" is the limit expiring
    if (_connection->timeout_ms > 0)
    {
        result.error = d_internal_os_expired(_connection->socket,
                                             result.error);
    }

    return result;
}

/*
d_tcp_connection_shutdown
  shutdown() on the socket, its direction translated.
*/
enum dj_net_error
d_tcp_connection_shutdown(
    struct dj_tcp_connection* _connection,
    enum dj_net_shutdown      _mode
)
{
    // parameter validation
    if (!_connection)
    {
        return D_NET_ERROR_INVALID_ARGUMENT;
    }

    // a closed connection has no direction left
    if (_connection->socket == D_TCP_SOCKET_INVALID)
    {
        return D_NET_ERROR_CLOSED;
    }

    const int how = d_internal_os_shutdown_how(_mode);

    // an unknown mode is refused
    if (how < 0)
    {
        return D_NET_ERROR_INVALID_ARGUMENT;
    }

    return (shutdown(d_internal_os_handle(_connection->socket),
                     how) == 0) ? D_NET_OK
                                : d_internal_os_error();
}

/*
d_tcp_connection_set_timeout
  The system holds the limit; the connection remembers it, so its reads and
writes know what an expired wait looks like.
*/
enum dj_net_error
d_tcp_connection_set_timeout(
    struct dj_tcp_connection* _connection,
    long                      _timeout_ms
)
{
    // parameter validation
    if (!_connection)
    {
        return D_NET_ERROR_INVALID_ARGUMENT;
    }

    // a closed connection has no socket to limit
    if (_connection->socket == D_TCP_SOCKET_INVALID)
    {
        return D_NET_ERROR_CLOSED;
    }

    const long limit = (_timeout_ms > 0) ? _timeout_ms
                                         : 0;

    // a limit the system refuses is not recorded
    if (!d_internal_os_set_timeout(_connection->socket,
                                   limit))
    {
        return d_internal_os_error();
    }

    _connection->timeout_ms = limit;

    return D_NET_OK;
}

/*
d_tcp_connection_available
  The count is zeroed first, so a refusal never leaves a stale one behind.
*/
bool
d_tcp_connection_available(
    const struct dj_tcp_connection* _connection,
    size_t*                         _out_count
)
{
    // there must be somewhere to report the count
    if (!_out_count)
    {
        return false;
    }

    *_out_count = 0u;

    // a closed connection has no socket to ask
    if ( (!_connection) ||
         (_connection->socket == D_TCP_SOCKET_INVALID) )
    {
        return false;
    }

    // a failed count leaves the count unknown
    if (!d_internal_tcp_os_count(_connection->socket,
                                 _out_count))
    {
        *_out_count = 0u;

        return false;
    }

    return true;
}

/*
d_tcp_connection_close
  The socket is marked closed before it is released, so the connection
never names a socket another open may reuse.
*/
void
d_tcp_connection_close(
    struct dj_tcp_connection* _connection
)
{
    // NULL, and a closed connection, need nothing
    if ( (_connection) &&
         (_connection->socket != D_TCP_SOCKET_INVALID) )
    {
        const dj_tcp_socket closing = _connection->socket;

        _connection->socket = D_TCP_SOCKET_INVALID;
        d_internal_os_close(closing);
    }

    return;
}

/**
 * @brief Binds a socket to an address, and starts it listening.
 *
 * @param[in] _socket   the socket.
 * @param[in] _address  the address.
 * @param[in] _length   its length.
 * @param[in] _backlog  listen's backlog.
 * @return D_NET_OK, or the system's error.
 *
 * Binds a socket to an address and starts it listening.
 */
static
enum dj_net_error
d_internal_tcp_bind_listen(
    dj_tcp_socket          _socket,
    const struct sockaddr* _address,
    socklen_t              _length,
    int                    _backlog
)
{
    const dj_tcp_native handle = d_internal_os_handle(_socket);

    // the address first
    if (bind(handle,
             _address,
             _length) != 0)
    {
        return d_internal_os_error();
    }

    return (listen(handle,
                   _backlog) == 0) ? D_NET_OK
                                   : d_internal_os_error();
}

/**
 * @brief Opens a socket for one resolved address, sets the reuse options, and
 *        binds and listens.
 *
 * @param[in,out] _listener  the listener.
 * @param[in]     _entry     the address.
 * @param[in]     _options   the options.
 * @return D_NET_OK, or the error of opening, binding or listening.
 *
 * Opens a socket for one resolved address, sets the reuse options, and binds
 * and listens.
 */
static
enum dj_net_error
d_internal_tcp_bind_address(
    struct dj_tcp_listener*      _listener,
    const struct addrinfo*       _entry,
    const struct dj_tcp_options* _options
)
{
    const dj_tcp_socket candidate = d_internal_os_open(_entry->ai_family);

    // a family that cannot be opened fails this address
    if (candidate == D_TCP_SOCKET_INVALID)
    {
        return d_internal_os_error();
    }

    // SO_REUSEADDR as BSD sockets mean it; Winsock's would let this socket
    // take a port another holds, and Windows rebinds past TIME_WAIT anyway
    if (D_INTERNAL_TCP_BACKEND != D_ENV_TCP_BACKEND_WINSOCK)
    {
        d_internal_tcp_set_option(candidate,
                                  SOL_SOCKET,
                                  SO_REUSEADDR,
                                  _options->reuse_address);
    }

    // SO_REUSEPORT is only ever turned on
    if (_options->reuse_port)
    {
        d_internal_tcp_set_reuse_port(candidate);
    }

    const enum dj_net_error bound =
        d_internal_tcp_bind_listen(candidate,
                                   _entry->ai_addr,
                                   (socklen_t)_entry->ai_addrlen,
                                   _options->listen_backlog);

    // a socket that failed to bind is discarded
    if (bound != D_NET_OK)
    {
        d_internal_os_close(candidate);

        return bound;
    }

    _listener->socket   = candidate;
    _listener->protocol = D_NET_PROTOCOL_TCP;

    return D_NET_OK;
}

/**
 * @brief Binds the first resolved address that accepts it.
 *
 * @param[in,out] _listener  the listener.
 * @param[in]     _endpoint  the endpoint.
 * @param[in]     _options   the options.
 * @return D_NET_OK; the resolver's error; or the last failure.
 *
 * Binds the first resolved address that accepts it; the last failure is
 * reported when none does.
 */
static
enum dj_net_error
d_internal_tcp_listen_tcp(
    struct dj_tcp_listener*       _listener,
    const struct dj_net_endpoint* _endpoint,
    const struct dj_tcp_options*  _options
)
{
    struct addrinfo*        results = NULL;
    const enum dj_net_error found   = d_internal_tcp_resolve(_endpoint,
                                                             true,
                                                             &results);

    // an unresolved host has no address to bind
    if (found != D_NET_OK)
    {
        return found;
    }

    enum dj_net_error last = D_NET_ERROR_ADDRESS_UNAVAILABLE;

    // bind the first address that allows it
    for (const struct addrinfo* entry = results;
         entry != NULL;
         entry = entry->ai_next)
    {
        last = d_internal_tcp_bind_address(_listener,
                                           entry,
                                           _options);

        // the first bound address ends the search
        if (last == D_NET_OK)
        {
            break;
        }
    }

    freeaddrinfo(results);

    return last;
}

/**
 * @brief Binds a unix-domain path, removing a file already there first.
 *
 * @param[in,out] _listener  the listener.
 * @param[in]     _endpoint  the endpoint.
 * @param[in]     _options   the options.
 * @return D_NET_OK, or the error of the path, the socket or the binding.
 *
 * Binds a unix-domain path. A file already at the path, typically left by a
 * listener that did not close, is removed first, as tcp.hpp removed it.
 */
static
enum dj_net_error
d_internal_tcp_listen_unix(
    struct dj_tcp_listener*       _listener,
    const struct dj_net_endpoint* _endpoint,
    const struct dj_tcp_options*  _options
)
{
    struct sockaddr_storage address = { 0 };
    socklen_t               length  = 0;
    const enum dj_net_error built   = d_internal_os_unix_address(_endpoint,
                                                                 &address,
                                                                 &length);

    // a path the platform cannot address fails before a socket exists
    if (built != D_NET_OK)
    {
        return built;
    }

    const dj_tcp_socket candidate = d_internal_os_open(address.ss_family);

    // a socket that cannot be opened ends the attempt
    if (candidate == D_TCP_SOCKET_INVALID)
    {
        return d_internal_os_error();
    }

    d_internal_os_remove_path(_endpoint);

    const enum dj_net_error bound =
        d_internal_tcp_bind_listen(candidate,
                                   (const struct sockaddr*)&address,
                                   length,
                                   _options->listen_backlog);

    // a socket that failed to bind is discarded
    if (bound != D_NET_OK)
    {
        d_internal_os_close(candidate);

        return bound;
    }

    _listener->socket    = candidate;
    _listener->protocol  = D_NET_PROTOCOL_UNIX;
    _listener->owns_path = true;

    return d_net_endpoint_set_local(&_listener->local,
                                    d_net_endpoint_host(_endpoint));
}

/**
 * @brief Binds by the endpoint's protocol.
 *
 * @param[in,out] _listener  the listener.
 * @param[in]     _endpoint  the endpoint.
 * @param[in]     _options   the options.
 * @return D_NET_OK; the binding's error; or D_NET_ERROR_INVALID_ARGUMENT for a
 *         protocol other than TCP or unix-domain.
 *
 * Binds by the endpoint's protocol.
 */
static
enum dj_net_error
d_internal_tcp_listen_protocol(
    struct dj_tcp_listener*       _listener,
    const struct dj_net_endpoint* _endpoint,
    const struct dj_tcp_options*  _options
)
{
    switch (_endpoint->protocol)
    {
        case D_NET_PROTOCOL_TCP:
            return d_internal_tcp_listen_tcp(_listener,
                                             _endpoint,
                                             _options);
        case D_NET_PROTOCOL_UNIX:
            return d_internal_tcp_listen_unix(_listener,
                                              _endpoint,
                                              _options);
        default:
            return D_NET_ERROR_INVALID_ARGUMENT;
    }
}

/**
 * @brief Records a TCP listener's bound address, which reveals an ephemeral
 *        port.
 *
 * @param[in,out] _listener  the listener.
 *
 * A unix-domain listener recorded its path when it bound.
 */
static
void
d_internal_tcp_record_listener(
    struct dj_tcp_listener* _listener
)
{
    struct sockaddr_storage address = { 0 };
    socklen_t               length  = (socklen_t)sizeof(address);

    // only TCP needs asking
    if ( (_listener->protocol == D_NET_PROTOCOL_TCP) &&
         (getsockname(d_internal_os_handle(_listener->socket),
                      (struct sockaddr*)&address,
                      &length) == 0) )
    {
        (void)d_internal_tcp_endpoint_from(&address,
                                           length,
                                           D_NET_PROTOCOL_TCP,
                                           &_listener->local);
    }

    return;
}

/*
d_tcp_listen
  A listener already open is closed first. The wake pipe comes after the
bind, so a failed bind leaves nothing to undo but the socket.
*/
enum dj_net_error
d_tcp_listen(
    struct dj_tcp_listener*       _listener,
    const struct dj_net_endpoint* _endpoint,
    const struct dj_tcp_options*  _options
)
{
    // parameter validation
    if ( (!_listener) ||
         (!_endpoint) )
    {
        return D_NET_ERROR_INVALID_ARGUMENT;
    }

    struct dj_tcp_options defaults = { .connect_timeout_ms = 0 };

    d_tcp_options_init(&defaults);
    d_tcp_listener_close(_listener);
    d_tcp_listener_init(_listener);

    const struct dj_tcp_options* chosen = (_options) ? _options
                                                    : &defaults;
    const enum dj_net_error      bound  =
        (d_internal_os_startup())
            ? d_internal_tcp_listen_protocol(_listener,
                                             _endpoint,
                                             chosen)
            : D_NET_ERROR_NETWORK_DOWN;

    // without an open socket there is nothing more to do
    if (bound != D_NET_OK)
    {
        return bound;
    }

    // without its wake pipe, the listener could not be closed from afar
    if (!d_internal_os_wake_open(_listener))
    {
        const enum dj_net_error failed = d_internal_os_error();

        d_tcp_listener_close(_listener);

        return failed;
    }

    _listener->io_timeout_ms = chosen->io_timeout_ms;
    _listener->no_delay      = chosen->no_delay;
    d_internal_os_listening(_listener->socket);
    d_internal_tcp_record_listener(_listener);

    return D_NET_OK;
}

/**
 * @brief Makes a connection of an accepted socket: blocking, without Nagle when
 *        asked, and limited by the listener's I/O timeout.
 *
 * @param[in]  _listener    the listener.
 * @param[out] _connection  the connection.
 * @param[in]  _accepted    the accepted socket.
 * @return D_NET_OK, or the limit's error, the connection closed.
 *
 * Makes a connection of an accepted socket: blocking, as BSD systems do not
 * make it when the listener is not; without Nagle when the listener was asked
 * to; and limited by the listener's I/O timeout.
 */
static
enum dj_net_error
d_internal_tcp_welcome(
    struct dj_tcp_listener*   _listener,
    struct dj_tcp_connection* _connection,
    dj_tcp_socket             _accepted
)
{
    (void)d_internal_os_set_blocking(_accepted,
                                     true);

    // Nagle applies to TCP alone
    if ( (_listener->no_delay) &&
         (_listener->protocol == D_NET_PROTOCOL_TCP) )
    {
        d_internal_tcp_set_no_delay(_accepted);
    }

    (void)d_internal_tcp_take(_connection,
                              _accepted,
                              _listener->protocol);

    return d_internal_tcp_limit(_connection,
                                _listener->io_timeout_ms);
}

/**
 * @brief What a failed accept answers.
 *
 * @param[in] _listener  the listener.
 * @param[in] _wait_ms   the longest wait; negative is unlimited.
 * @return D_NET_ERROR_CLOSED for a listener closed meanwhile; for a connection
 *         that left before the accept, D_NET_OK under an unlimited wait, which
 *         goes on, or D_NET_ERROR_TIMED_OUT; else the system's error.
 *
 * What a failed accept answers: CLOSED for a listener closed meanwhile; for a
 * connection that left between the wait and the accept, which a non-blocking
 * listener reports as "would block", nothing under an unlimited wait, which
 * goes on, and an expired limit under a limited one; and the system's error
 * otherwise.
 */
static
enum dj_net_error
d_internal_tcp_refused(
    const struct dj_tcp_listener* _listener,
    int                           _wait_ms
)
{
    const enum dj_net_error failed = d_internal_os_error();

    // a close from another thread wins
    if (D_INTERNAL_TCP_LOAD(_listener->socket) == D_TCP_SOCKET_INVALID)
    {
        return D_NET_ERROR_CLOSED;
    }

    // a connection that left is no reason to stop an unlimited wait
    if (failed == D_NET_ERROR_WOULD_BLOCK)
    {
        return (_wait_ms < 0) ? D_NET_OK
                              : D_NET_ERROR_TIMED_OUT;
    }

    return failed;
}

/**
 * @brief Waits for a connection and accepts it, round after round.
 *
 * @param[in]  _listener    the listener, this accept counted in it.
 * @param[out] _connection  the connection.
 * @param[in]  _wait_ms     the longest wait; negative is unlimited.
 * @return as d_tcp_accept_wait's.
 *
 * The listener's socket is read afresh each time round, so a close from another
 * thread is seen however the wait ends.
 */
static
enum dj_net_error
d_internal_tcp_accept_rounds(
    struct dj_tcp_listener*   _listener,
    struct dj_tcp_connection* _connection,
    int                       _wait_ms
)
{
    // wait and accept, retrying what signals interrupt
    for (;;)
    {
        // a closed listener accepts nothing
        if (D_INTERNAL_TCP_LOAD(_listener->socket) == D_TCP_SOCKET_INVALID)
        {
            return D_NET_ERROR_CLOSED;
        }

        const enum dj_net_error ready = d_internal_os_await_accept(_listener,
                                                                   _wait_ms);
        const dj_tcp_socket     from  = D_INTERNAL_TCP_LOAD(_listener->socket);

        // closed meanwhile, whatever ended the wait
        if (from == D_TCP_SOCKET_INVALID)
        {
            return D_NET_ERROR_CLOSED;
        }

        // an expired or failed wait ends here
        if (ready != D_NET_OK)
        {
            return ready;
        }

        const dj_tcp_socket accepted = d_internal_os_accept(from);

        // a connection
        if (accepted != D_TCP_SOCKET_INVALID)
        {
            return d_internal_tcp_welcome(_listener,
                                          _connection,
                                          accepted);
        }

        // an interruption, or a connection gone under an unlimited wait, goes
        // round again; anything else is the answer
        if (!d_internal_os_interrupted())
        {
            const enum dj_net_error refused = d_internal_tcp_refused(_listener,
                                                                     _wait_ms);

            // the answer, unless the wait goes on
            if (refused != D_NET_OK)
            {
                return refused;
            }
        }
    }
}

/*
d_tcp_accept_wait
  Counts itself in the listener while it is at it, which is what closing
waits for: once out, it touches the listener no more.
*/
enum dj_net_error
d_tcp_accept_wait(
    struct dj_tcp_listener*   _listener,
    struct dj_tcp_connection* _connection,
    long                      _wait_ms
)
{
    d_tcp_connection_init(_connection);

    // parameter validation
    if ( (!_listener) ||
         (!_connection) )
    {
        return D_NET_ERROR_INVALID_ARGUMENT;
    }

    const int wait = (_wait_ms < 0)              ? -1
                   : (_wait_ms > (long)INT_MAX) ? INT_MAX
                                                : (int)_wait_ms;

    D_INTERNAL_TCP_ADD(_listener->accepting,
                       1);

    const enum dj_net_error answer = d_internal_tcp_accept_rounds(_listener,
                                                                  _connection,
                                                                  wait);

    D_INTERNAL_TCP_ADD(_listener->accepting,
                       -1);

    return answer;
}

/*
d_tcp_host_name
  POSIX bounds a host name at 255 bytes, so the system writes into a local
buffer one byte larger, whose last byte stays the terminator however the
call truncates; only then is the name measured against the caller's room.
*/
enum dj_net_error
d_tcp_host_name(
    char*  _buffer,
    size_t _capacity
)
{
    // parameter validation
    if ( (!_buffer) ||
         (_capacity == 0u) )
    {
        return D_NET_ERROR_INVALID_ARGUMENT;
    }

    _buffer[0] = '\0';

    // Winsock starts here on first use
    if (!d_internal_os_startup())
    {
        return D_NET_ERROR_NETWORK_DOWN;
    }

    char name[256] = { 0 };

    // the system's name, its last byte left as the terminator
    if (!d_internal_tcp_os_host_name(name,
                                     sizeof(name) - 1u))
    {
        return d_internal_os_error();
    }

    const size_t length = strlen(name);

    // the name and its terminator must fit
    if (length >= _capacity)
    {
        return D_NET_ERROR_MESSAGE_TOO_LARGE;
    }

    memcpy(_buffer,
           name,
           length + 1u);

    return D_NET_OK;
}

/*
d_tcp_listener_close
  The socket is marked closed first, so an accept woken in another thread
reads it as closed; the wake byte goes out next, and the descriptors close
once no accept is left on them.
*/
void
d_tcp_listener_close(
    struct dj_tcp_listener* _listener
)
{
    // NULL, and a closed listener, need nothing
    if ( (!_listener) ||
         (_listener->socket == D_TCP_SOCKET_INVALID) )
    {
        return;
    }

    const dj_tcp_socket listening = _listener->socket;

    D_INTERNAL_TCP_STORE(_listener->socket,
                         D_TCP_SOCKET_INVALID);
    d_internal_os_wake_signal(_listener);
    (void)shutdown(d_internal_os_handle(listening),
                   d_internal_os_shutdown_how(D_NET_SHUTDOWN_BOTH));
    d_internal_os_wake_wait(_listener);
    d_internal_os_close(listening);
    d_internal_os_wake_close(_listener);

    // a unix-domain path the listener created goes with it
    if (_listener->owns_path)
    {
        d_internal_os_remove_path(&_listener->local);
        _listener->owns_path = false;
    }

    return;
}

#else

/*
d_tcp_available
  No backend was built.
*/
bool
d_tcp_available(void)
{
    return false;
}

/*
d_tcp_error_from_native
  Without a backend no native code has a meaning, bar success.
*/
enum dj_net_error
d_tcp_error_from_native(
    int _code
)
{
    return (_code == 0) ? D_NET_OK
                        : D_NET_ERROR_UNKNOWN;
}

/*
d_tcp_socket_cloexec
  Without a backend there is no socket to mark.
*/
void
d_tcp_socket_cloexec(
    dj_tcp_socket _socket
)
{
    (void)_socket;

    return;
}

/*
d_tcp_socket_no_sigpipe
  Without a backend there is no socket to mark.
*/
void
d_tcp_socket_no_sigpipe(
    dj_tcp_socket _socket
)
{
    (void)_socket;

    return;
}

/*
d_tcp_connect
  Without a backend no connection can open; the arguments are still
checked, as the backends check them.
*/
enum dj_net_error
d_tcp_connect(
    struct dj_tcp_connection*     _connection,
    const struct dj_net_endpoint* _endpoint,
    const struct dj_tcp_options*  _options
)
{
    (void)_options;
    d_tcp_connection_init(_connection);

    return ( (_connection) &&
             (_endpoint) ) ? D_NET_ERROR_UNSUPPORTED
                           : D_NET_ERROR_INVALID_ARGUMENT;
}

/*
d_tcp_connection_adopt
  Without a backend there is no socket to adopt.
*/
enum dj_net_error
d_tcp_connection_adopt(
    struct dj_tcp_connection* _connection,
    dj_tcp_socket             _socket,
    enum dj_net_protocol      _protocol
)
{
    (void)_protocol;
    d_tcp_connection_init(_connection);

    return ( (_connection) &&
             (_socket != D_TCP_SOCKET_INVALID) )
               ? D_NET_ERROR_UNSUPPORTED
               : D_NET_ERROR_INVALID_ARGUMENT;
}

/*
d_tcp_connection_read
  A stub connection is never open.
*/
struct dj_net_io_result
d_tcp_connection_read(
    struct dj_tcp_connection* _connection,
    void*                     _buffer,
    size_t                    _size
)
{
    (void)_buffer;
    (void)_size;

    return d_net_io_result_make(0u,
                                (_connection) ? D_NET_ERROR_CLOSED
                                              : D_NET_ERROR_INVALID_ARGUMENT);
}

/*
d_tcp_connection_write
  A stub connection is never open.
*/
struct dj_net_io_result
d_tcp_connection_write(
    struct dj_tcp_connection* _connection,
    const void*               _data,
    size_t                    _size
)
{
    (void)_data;
    (void)_size;

    return d_net_io_result_make(0u,
                                (_connection) ? D_NET_ERROR_CLOSED
                                              : D_NET_ERROR_INVALID_ARGUMENT);
}

/*
d_tcp_connection_shutdown
  A stub connection is never open.
*/
enum dj_net_error
d_tcp_connection_shutdown(
    struct dj_tcp_connection* _connection,
    enum dj_net_shutdown      _mode
)
{
    (void)_mode;

    return (_connection) ? D_NET_ERROR_CLOSED
                         : D_NET_ERROR_INVALID_ARGUMENT;
}

/*
d_tcp_connection_close
  A stub connection holds no socket to close.
*/
void
d_tcp_connection_close(
    struct dj_tcp_connection* _connection
)
{
    // only the marker changes
    if (_connection)
    {
        _connection->socket = D_TCP_SOCKET_INVALID;
    }

    return;
}

/*
d_tcp_listen
  Without a backend no listener can open.
*/
enum dj_net_error
d_tcp_listen(
    struct dj_tcp_listener*       _listener,
    const struct dj_net_endpoint* _endpoint,
    const struct dj_tcp_options*  _options
)
{
    (void)_options;
    d_tcp_listener_init(_listener);

    return ( (_listener) &&
             (_endpoint) ) ? D_NET_ERROR_UNSUPPORTED
                           : D_NET_ERROR_INVALID_ARGUMENT;
}

/*
d_tcp_accept_wait
  A stub listener is never open.
*/
enum dj_net_error
d_tcp_accept_wait(
    struct dj_tcp_listener*   _listener,
    struct dj_tcp_connection* _connection,
    long                      _wait_ms
)
{
    (void)_wait_ms;
    d_tcp_connection_init(_connection);

    return ( (_listener) &&
             (_connection) ) ? D_NET_ERROR_CLOSED
                             : D_NET_ERROR_INVALID_ARGUMENT;
}

/*
d_tcp_connection_set_timeout
  A stub connection is never open.
*/
enum dj_net_error
d_tcp_connection_set_timeout(
    struct dj_tcp_connection* _connection,
    long                      _timeout_ms
)
{
    (void)_timeout_ms;

    return (_connection) ? D_NET_ERROR_CLOSED
                         : D_NET_ERROR_INVALID_ARGUMENT;
}

/*
d_tcp_connection_available
  A stub connection is never open, so nothing is ever counted.
*/
bool
d_tcp_connection_available(
    const struct dj_tcp_connection* _connection,
    size_t*                         _out_count
)
{
    (void)_connection;

    // the count is zeroed even here
    if (_out_count)
    {
        *_out_count = 0u;
    }

    return false;
}

/*
d_tcp_host_name
  Without a backend there is no system to ask; the arguments are still
checked, as the backends check them.
*/
enum dj_net_error
d_tcp_host_name(
    char*  _buffer,
    size_t _capacity
)
{
    // parameter validation
    if ( (!_buffer) ||
         (_capacity == 0u) )
    {
        return D_NET_ERROR_INVALID_ARGUMENT;
    }

    _buffer[0] = '\0';

    return D_NET_ERROR_UNSUPPORTED;
}

/*
d_tcp_listener_close
  A stub listener holds no socket to close.
*/
void
d_tcp_listener_close(
    struct dj_tcp_listener* _listener
)
{
    // only the marker changes
    if (_listener)
    {
        _listener->socket = D_TCP_SOCKET_INVALID;
    }

    return;
}

#endif  // D_INTERNAL_TCP_BACKEND

/*
d_tcp_accept
  d_tcp_accept_wait without a limit, in every build.
*/
enum dj_net_error
d_tcp_accept(
    struct dj_tcp_listener*   _listener,
    struct dj_tcp_connection* _connection
)
{
    return d_tcp_accept_wait(_listener,
                             _connection,
                             -1);
}

/*
d_tcp_options_init
  The defaults tcp.hpp's socket_options had, the backlog from cfg_tcp.h,
and no I/O timeout.
*/
void
d_tcp_options_init(
    struct dj_tcp_options* _options
)
{
    // NULL is ignored
    if (_options)
    {
        _options->connect_timeout_ms = 0;
        _options->io_timeout_ms      = 0;
        _options->listen_backlog     = D_INTERNAL_TCP_LISTEN_BACKLOG;
        _options->no_delay           = false;
        _options->reuse_address      = true;
        _options->reuse_port         = false;
    }

    return;
}

/**
 * @brief The vtable's read: a TCP connection's.
 *
 * @param[in,out] _connection  a TCP connection's base.
 * @param[out]    _buffer      where the bytes go.
 * @param[in]     _size        the most to read.
 * @return as d_tcp_connection_read's.
 *
 * The table's read: a dj_net_connection here is the base, and so the start, of
 * a dj_tcp_connection.
 */
static
struct dj_net_io_result
d_internal_tcp_read_operation(
    struct dj_net_connection* _connection,
    void*                     _buffer,
    size_t                    _size
)
{
    return d_tcp_connection_read((struct dj_tcp_connection*)_connection,
                                 _buffer,
                                 _size);
}

/**
 * @brief The vtable's write: a TCP connection's.
 *
 * @param[in,out] _connection  a TCP connection's base.
 * @param[in]     _data        the bytes.
 * @param[in]     _size        how many.
 * @return as d_tcp_connection_write's.
 *
 * The table's write, as d_internal_tcp_read_operation.
 */
static
struct dj_net_io_result
d_internal_tcp_write_operation(
    struct dj_net_connection* _connection,
    const void*               _data,
    size_t                    _size
)
{
    return d_tcp_connection_write((struct dj_tcp_connection*)_connection,
                                  _data,
                                  _size);
}

/**
 * @brief Answers the table's is_open.
 *
 * @param[in] _connection  the connection, a dj_tcp_connection's base.
 * @return whether it is open.
 */
static
bool
d_internal_tcp_is_open_operation(
    const struct dj_net_connection* _connection
)
{
    return d_tcp_connection_is_open(
               (const struct dj_tcp_connection*)_connection);
}

/**
 * @brief Answers the table's close.
 *
 * @param[in,out] _connection  the connection, a dj_tcp_connection's base.
 */
static
void
d_internal_tcp_close_operation(
    struct dj_net_connection* _connection
)
{
    d_tcp_connection_close((struct dj_tcp_connection*)_connection);

    return;
}

/**
 * @brief The vtable's shutdown: a TCP connection's.
 *
 * @param[in,out] _connection  a TCP connection's base.
 * @param[in]     _mode        the direction or directions.
 * @return as d_tcp_connection_shutdown's.
 *
 * The table's shutdown, as d_internal_tcp_read_operation.
 */
static
enum dj_net_error
d_internal_tcp_shutdown_operation(
    struct dj_net_connection* _connection,
    enum dj_net_shutdown      _mode
)
{
    return d_tcp_connection_shutdown((struct dj_tcp_connection*)_connection,
                                     _mode);
}

/**
 * @brief Answers the table's remote_endpoint.
 *
 * @param[in]  _connection  the connection, a dj_tcp_connection's base.
 * @param[out] _out         the endpoint.
 * @return true if one was recorded; false otherwise.
 */
static
bool
d_internal_tcp_remote_operation(
    const struct dj_net_connection* _connection,
    struct dj_net_endpoint*         _out
)
{
    return d_tcp_connection_remote_endpoint(
               (const struct dj_tcp_connection*)_connection,
               _out);
}

/**
 * @brief Answers the table's local_endpoint.
 *
 * @param[in]  _connection  the connection, a dj_tcp_connection's base.
 * @param[out] _out         the endpoint.
 * @return true if one was recorded; false otherwise.
 */
static
bool
d_internal_tcp_local_operation(
    const struct dj_net_connection* _connection,
    struct dj_net_endpoint*         _out
)
{
    return d_tcp_connection_local_endpoint(
               (const struct dj_tcp_connection*)_connection,
               _out);
}

/**
 * @brief Answers the table's available.
 *
 * @param[in]  _connection  the connection, a dj_tcp_connection's base.
 * @param[out] _out_count   the count.
 * @return true if counted; false otherwise.
 */
static
bool
d_internal_tcp_available_operation(
    const struct dj_net_connection* _connection,
    size_t*                         _out_count
)
{
    return d_tcp_connection_available(
               (const struct dj_tcp_connection*)_connection,
               _out_count);
}

/*
TCP_OPERATIONS
  The table every TCP connection's base points at. It has no destroy: a
connection's storage is its owner's.
*/
static const struct dj_net_connection_vtable TCP_OPERATIONS =
{
    d_internal_tcp_read_operation,
    d_internal_tcp_write_operation,
    d_internal_tcp_is_open_operation,
    d_internal_tcp_close_operation,
    d_internal_tcp_shutdown_operation,
    d_internal_tcp_remote_operation,
    d_internal_tcp_local_operation,
    NULL,
    d_internal_tcp_available_operation
};

/*
d_tcp_connection_init
  The table is complete, so d_net_connection_init cannot refuse it.
*/
void
d_tcp_connection_init(
    struct dj_tcp_connection* _connection
)
{
    // NULL is ignored
    if (_connection)
    {
        (void)d_net_connection_init(&_connection->base,
                                    &TCP_OPERATIONS);
        d_net_endpoint_init(&_connection->remote);
        d_net_endpoint_init(&_connection->local);
        _connection->socket     = D_TCP_SOCKET_INVALID;
        _connection->protocol   = D_NET_PROTOCOL_TCP;
        _connection->timeout_ms = 0;
    }

    return;
}

/**
 * @brief Copies a recorded endpoint out, if there is one.
 *
 * @param[in]  _recorded  the endpoint; an empty host was never recorded.
 * @param[out] _out       the copy, written only on success.
 * @return true if copied; false otherwise.
 */
static
bool
d_internal_tcp_copy_endpoint(
    const struct dj_net_endpoint* _recorded,
    struct dj_net_endpoint*       _out
)
{
    // nothing recorded, or nowhere to put it
    if ( (!_out) ||
         (_recorded->host[0] == '\0') )
    {
        return false;
    }

    *_out = *_recorded;

    return true;
}

/*
d_tcp_connection_is_open
  Open while it holds a socket.
*/
bool
d_tcp_connection_is_open(
    const struct dj_tcp_connection* _connection
)
{
    return ( (_connection) &&
             (_connection->socket != D_TCP_SOCKET_INVALID) );
}

/*
d_tcp_connection_remote_endpoint
  The peer recorded at opening.
*/
bool
d_tcp_connection_remote_endpoint(
    const struct dj_tcp_connection* _connection,
    struct dj_net_endpoint*         _out
)
{
    return ( (_connection) &&
             (d_internal_tcp_copy_endpoint(&_connection->remote,
                                           _out)) );
}

/*
d_tcp_connection_local_endpoint
  This end, recorded at opening.
*/
bool
d_tcp_connection_local_endpoint(
    const struct dj_tcp_connection* _connection,
    struct dj_net_endpoint*         _out
)
{
    return ( (_connection) &&
             (d_internal_tcp_copy_endpoint(&_connection->local,
                                           _out)) );
}

/*
d_tcp_connection_native
  The socket, or D_TCP_SOCKET_INVALID.
*/
dj_tcp_socket
d_tcp_connection_native(
    const struct dj_tcp_connection* _connection
)
{
    return (_connection) ? _connection->socket
                         : D_TCP_SOCKET_INVALID;
}

/*
d_tcp_connection_release
  Forgets the socket without closing it.
*/
dj_tcp_socket
d_tcp_connection_release(
    struct dj_tcp_connection* _connection
)
{
    // NULL holds no socket
    if (!_connection)
    {
        return D_TCP_SOCKET_INVALID;
    }

    const dj_tcp_socket released = _connection->socket;

    _connection->socket = D_TCP_SOCKET_INVALID;

    return released;
}

/*
d_tcp_listener_init
  Closed, with no socket, no wake pipe, and nothing recorded.
*/
void
d_tcp_listener_init(
    struct dj_tcp_listener* _listener
)
{
    // NULL is ignored
    if (_listener)
    {
        d_net_endpoint_init(&_listener->local);
        _listener->socket        = D_TCP_SOCKET_INVALID;
        _listener->wake_read     = D_TCP_SOCKET_INVALID;
        _listener->wake_write    = D_TCP_SOCKET_INVALID;
        _listener->protocol      = D_NET_PROTOCOL_TCP;
        _listener->io_timeout_ms = 0;
        _listener->no_delay      = false;
        _listener->owns_path     = false;
        _listener->accepting     = 0;
    }

    return;
}

/*
d_tcp_listener_is_open
  Open while it holds a socket.
*/
bool
d_tcp_listener_is_open(
    const struct dj_tcp_listener* _listener
)
{
    return ( (_listener) &&
             (D_INTERNAL_TCP_LOAD(_listener->socket) !=
              D_TCP_SOCKET_INVALID) );
}

/*
d_tcp_listener_local_endpoint
  The address recorded when the listener bound.
*/
bool
d_tcp_listener_local_endpoint(
    const struct dj_tcp_listener* _listener,
    struct dj_net_endpoint*       _out
)
{
    return ( (_listener) &&
             (d_internal_tcp_copy_endpoint(&_listener->local,
                                           _out)) );
}

/*
d_tcp_listener_native
  The listening socket, or D_TCP_SOCKET_INVALID.
*/
dj_tcp_socket
d_tcp_listener_native(
    const struct dj_tcp_listener* _listener
)
{
    return (_listener) ? D_INTERNAL_TCP_LOAD(_listener->socket)
                       : D_TCP_SOCKET_INVALID;
}
