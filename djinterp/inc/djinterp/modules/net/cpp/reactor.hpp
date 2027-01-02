/*******************************************************************************
* djinterp [net]                                                     reactor.hpp
*
*   Non-blocking, event-driven backend for the net subframework, built on the
* readiness mechanism env_net.h selects (epoll on Linux). Where the blocking
* foundation gives each connection a thread, the reactor multiplexes many
* connections on one thread via readiness notification - the C10k model the
* would_block vocabulary and the readiness-backend detection were laid down for.
*
* CONTENTS (namespace djinterp::net):
*   internal:         non-blocking fd helper, epoll<->DEventMask conversion
*   DEventMask        readiness/condition flags (readable/writable/error/hangup)
*   reactor           an epoll event loop: register fds with interest +
*                     callback, wait, dispatch; thread-safe stop() via eventfd.
*                     Reentrancy-safe - a callback may add/modify/remove fds,
*                     including removing its own (erase is deferred past
*                     dispatch)
*   DEventConnection  a non-blocking connection with an outbound buffer:
*                     send() flushes what it can and queues the rest; the
*                     server drains it on write-readiness (backpressure without
*                     blocking)
*   DEventServer      accepts connections and dispatches on_connect / on_data /
*                     on_close callbacks from a single-threaded reactor loop
*
*   The blocking backends remain the default; this is a distinct concurrency
* model (non-blocking, callback-driven) rather than an execution_policy, since a
* reactor cannot run to-completion blocking handlers. It reuses
* DSocketConnection from tcp.hpp - already non-blocking-correct (EAGAIN ->
* would_block) - and only needs the descriptor made non-blocking and
* registered.
*
*   Requires:  net.hpp, tcp.hpp, env_net.h, and epoll (D_ENV_NET_HAS_EPOLL). A
*              kqueue backend would be a sibling of the same shape; without
*              epoll the header is empty. C++98 and later: callbacks are
*              re_std::function, the run flags sit under a lock of dmutex.h's
*              (link dmutex.c), the registrations are in a std::map, and the
*              outbound queue is a string with a read offset. DEventMask is
*              scoped in a struct (decision 3.4): DEventMask::value. The
*              owner's decision 4 (2026.09.28) rebuilds the poller as a
*              portable one in C, with this reactor as its C++ layer.
*
*   Where D_ENV_NET_HAS_EPOLL is 0, with no epoll, it compiles to nothing,
* unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error (decision 101 of the
* register).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/reactor.hpp"
*     net::DEventServer srv;
*     net::DEventServer::DCallbacks cb;
*     cb.on_data = on_data;  // and on_connect, on_close
*     srv.bind(endpoint);
*     srv.run(cb);  // stop() from another thread
*   or a net::DReactor directly: add a descriptor with its interest and
* callback, then run or run_once. Link dmutex.c.
*
* OPTIONS
* -------
*   Each registration's interest, a DEventMask.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Where D_ENV_NET_HAS_EPOLL is 0, with no
* epoll, it compiles to nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an
* #error (decision 101 of the register).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/reactor.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.17
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  EVENT MASK
    ----------
2.  INTERNAL HELPERS
    ----------------
3.  REACTOR
    -------
4.  EVENT CONNECTION
    ----------------
5.  EVENT SERVER
    ------------
*/

#ifndef DJINTERP_NET_REACTOR_HPP
#define DJINTERP_NET_REACTOR_HPP 1

// djinterp
#include "../env/env_net.h"       // D_ENV_NET_HAS_EPOLL
#include "./net_common.hpp"       // connection, DIoError, DEndpoint
#include "./tcp/tcp.hpp"          // DSocketConnection, DTcpAcceptor
#include "../config/c/cfg_net.h"  // D_INTERNAL_NET_REQUIRE_BACKENDS

// epoll is the readiness mechanism; without it there is nothing
#if D_ENV_NET_HAS_EPOLL

// std
#include <cerrno>   // errno, EINTR, EAGAIN, EWOULDBLOCK, ECONNABORTED
#include <cstddef>  // std::size_t
#include <cstring>  // std::memset
#include <map>      // std::map
#include <new>      // std::nothrow
#include <string>   // std::string
#include <vector>   // std::vector
// posix
#include <fcntl.h>        // fcntl, O_NONBLOCK
#include <sys/epoll.h>    // epoll_create1, epoll_ctl, epoll_wait
#include <sys/eventfd.h>  // eventfd
#include <sys/socket.h>   // accept
#include <unistd.h>       // close, read, write
// djinterp
#include "../../../c/sync/dmutex.h"  // dj_mutex_t, for the run flags
#include "./reactor_codes.hpp"       // its enum's values
#if (D_MOVE_ENABLED == 1)
    // std
    #include <utility>  // std::move
#endif  // D_MOVE_ENABLED
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"      // uint32_t, uint64_t
#include "../../../../re_std/cpp/functional/function.hpp"  // re_std::function


NS_DJINTERP
NS_NET


//==============================================================================
// 1.  EVENT MASK
//==============================================================================

// DEventMask
//   enum: the readiness conditions a reactor reports and a caller registers
// interest in. readable/writable are requested and reported; error/hangup are
// always reported by the poller and need not be requested. Scoped in a struct
// (decision 3.4): the type is DEventMask::value. Values: reactor_codes.hpp, 1.
struct DEventMask
{
    enum value
    {
        none     = D_EVENT_MASK_NONE_V,
        readable = D_EVENT_MASK_READABLE_V,
        writable = D_EVENT_MASK_WRITABLE_V,
        error    = D_EVENT_MASK_ERROR_V,
        hangup   = D_EVENT_MASK_HANGUP_V
    };
};

/**
 * @brief The union of two event sets.
 *
 * @param[in] _a  one set.
 * @param[in] _b  the other.
 * @return the events in either.
 */
D_NODISCARD inline
DEventMask::value
operator|(
    DEventMask::value _a,
    DEventMask::value _b
)
{
    return static_cast<DEventMask::value>(static_cast<unsigned int>(_a) |
                                          static_cast<unsigned int>(_b));
}

/**
 * @brief The intersection of two event sets.
 *
 * @param[in] _a  one set.
 * @param[in] _b  the other.
 * @return the events in both.
 */
D_NODISCARD inline
DEventMask::value
operator&(
    DEventMask::value _a,
    DEventMask::value _b
)
{
    return static_cast<DEventMask::value>(static_cast<unsigned int>(_a) &
                                          static_cast<unsigned int>(_b));
}

/**
 * @brief Adds an event set to another.
 *
 * @param[in,out] _a  the set added to.
 * @param[in]     _b  the set added.
 * @return `_a`.
 */
inline
DEventMask::value&
operator|=(
    DEventMask::value& _a,
    DEventMask::value  _b
)
{
    _a = _a | _b;

    return _a;
}

/**
 * @brief Whether an event is set in a mask.
 *
 * @param[in] _mask  the mask.
 * @param[in] _flag  the event, or events.
 * @return true when any of `_flag` is in `_mask`.
 */
D_NODISCARD inline
bool
has_event(
    DEventMask::value _mask,
    DEventMask::value _flag
)
{
    return (static_cast<unsigned int>(_mask & _flag) != 0u);
}

/**
 * @brief Whether any event is set.
 *
 * @param[in] _mask  the mask.
 * @return true unless it is none.
 */
D_NODISCARD inline
bool
any_event(
    DEventMask::value _mask
)
{
    return (static_cast<unsigned int>(_mask) != 0u);
}


//==============================================================================
// 2.  INTERNAL HELPERS
//==============================================================================

NS_INTERNAL

    /**
     * @brief Sets O_NONBLOCK on a descriptor.
     *
     * @param[in] _fd  the descriptor.
     * @return DIoError::none, or fcntl's errno, as net's.
     */
    D_NODISCARD inline
    DIoError::value
    set_nonblocking(
        int _fd
    )
    {
        const int flags = ::fcntl(_fd,
                                  F_GETFL,
                                  0);

        // the flags cannot be read
        if (flags < 0)
        {
            return from_errno(errno);
        }

        // the flags cannot be written
        if (::fcntl(_fd,
                    F_SETFL,
                    flags | O_NONBLOCK) < 0)
        {
            return from_errno(errno);
        }

        return DIoError::none;
    }

    /**
     * @brief The epoll bits to ask for an interest set. Peer hangup,
     *        EPOLLRDHUP, is asked where it is available, so a half-close is
     *        seen at once.
     *
     * @param[in] _mask  the interest set.
     * @return EPOLLIN for readable, EPOLLOUT for writable, and EPOLLRDHUP where
     *         it is defined.
     */
    D_NODISCARD inline
    uint32_t
    epoll_interest(
        DEventMask::value _mask
    )
    {
        uint32_t bits = 0;

        // reading
        if (has_event(_mask,
                      DEventMask::readable))
        {
            bits |= EPOLLIN;
        }

        // writing
        if (has_event(_mask,
                      DEventMask::writable))
        {
            bits |= EPOLLOUT;
        }

    #ifdef EPOLLRDHUP
        bits |= EPOLLRDHUP;
    #endif  // EPOLLRDHUP

        return bits;
    }

    /**
     * @brief Reported epoll bits as an event set.
     *
     * @param[in] _bits  the bits epoll reported.
     * @return readable for EPOLLIN, writable for EPOLLOUT, error for EPOLLERR,
     *         and hangup for EPOLLHUP or EPOLLRDHUP.
     */
    D_NODISCARD inline
    DEventMask::value
    epoll_to_event(
        uint32_t _bits
    )
    {
        DEventMask::value mask = DEventMask::none;

        // readable
        if (_bits & EPOLLIN)
        {
            mask |= DEventMask::readable;
        }

        // writable
        if (_bits & EPOLLOUT)
        {
            mask |= DEventMask::writable;
        }

        // an error on the descriptor
        if (_bits & EPOLLERR)
        {
            mask |= DEventMask::error;
        }

    #ifdef EPOLLRDHUP
        const uint32_t hung = EPOLLHUP | EPOLLRDHUP;
    #else
        const uint32_t hung = EPOLLHUP;
    #endif  // EPOLLRDHUP

        // the peer hung up, or half-closed
        if (_bits & hung)
        {
            mask |= DEventMask::hangup;
        }

        return mask;
    }

NS_END  // internal


//==============================================================================
// 3.  REACTOR
//==============================================================================

// DReactor
//   class: an epoll-based event loop. Descriptors are registered with an
// interest set and a callback; run()/run_once() wait and dispatch the callbacks
// for ready descriptors. A single reactor instance is driven from one thread;
// stop() (and the internal wake) are thread-safe. Callbacks may add, modify, or
// remove registrations during dispatch - including removing their own fd -
// because entry erasure is deferred until the current dispatch completes, so a
// callback is never destroyed while it runs. Non-copyable, non-movable.
class DReactor
{
public:
    // callback
    //   type: what a registration runs when its descriptor is ready, given the
    // descriptor and the events it is ready for.
    typedef re_std::function<void(int,
                                  DEventMask::value)> callback;

private:
    // DEntry
    //   struct: a registered descriptor: its callback, the events it wants, and
    // whether it has been removed while a dispatch was under way.
    struct DEntry
    {
        /**
         * @brief Makes an empty registration: no callback, no interest, not
         *        removed.
         */
        DEntry()
            : cb(),
              interest(DEventMask::none),
              dead(false)
        {}

        callback          cb;
        DEventMask::value interest;
        bool              dead;
    };

public:
    /**
     * @brief Makes the epoll instance and its wake eventfd, registered outside
     *        the entries; when either cannot be had, the reactor holds neither
     *        and is_valid() says so.
     */
    DReactor()
        : m_epoll(-1),
          m_wake(-1),
          m_entries(),
          m_events(),
          m_deferred(),
          m_stop(false),
          m_running(false),
          m_dispatching(false)
    {
        (void)::d_mutex_init(&m_flags);
        m_epoll = ::epoll_create1(EPOLL_CLOEXEC);

        // no epoll instance, no reactor
        if (m_epoll < 0)
        {
            return;
        }

        m_wake = ::eventfd(0,
                           EFD_CLOEXEC | EFD_NONBLOCK);

        // no wake descriptor: the reactor gives up its epoll instance
        if (m_wake < 0)
        {
            (void)::close(m_epoll);
            m_epoll = -1;

            return;
        }

        // register the wake eventfd directly (kept out of the entry map)
        struct epoll_event ev = {};

        std::memset(&ev,
                    0,
                    sizeof(ev));
        ev.events  = EPOLLIN;
        ev.data.fd = m_wake;

        // a wake descriptor epoll will not take is no wake at all
        if (::epoll_ctl(m_epoll,
                        EPOLL_CTL_ADD,
                        m_wake,
                        &ev) < 0)
        {
            (void)::close(m_wake);
            (void)::close(m_epoll);
            m_wake  = -1;
            m_epoll = -1;

            return;
        }
    }

    /**
     * @brief Closes the wake eventfd and the epoll instance, those that were
     *        made, and releases the flags' lock.
     */
    ~DReactor()
    {
        // the wake descriptor, if made
        if (m_wake >= 0)
        {
            (void)::close(m_wake);
            m_wake = -1;
        }

        // the epoll instance, if made
        if (m_epoll >= 0)
        {
            (void)::close(m_epoll);
            m_epoll = -1;
        }

        (void)::d_mutex_destroy(&m_flags);
    }

    /**
     * @brief Whether the epoll instance was created.
     *
     * @return true when it was.
     */
    D_NODISCARD
    bool is_valid() const
    {
        return (m_epoll >= 0);
    }

    /**
     * @brief Registers a descriptor with an interest set and a callback.
     *
     * @param[in] _fd        the descriptor.
     * @param[in] _interest  the events wanted.
     * @param[in] _cb        called with the descriptor and the events ready.
     * @return DIoError::none; DIoError::invalid_argument without epoll, or for
     *         a negative descriptor; or epoll's errno, as net's.
     */
    D_NODISCARD
    DIoError::value add(
        int               _fd,
        DEventMask::value _interest,
        const callback&   _cb
    )
    {
        // a reactor without epoll, or no descriptor
        if ( (m_epoll < 0) ||
             (_fd < 0) )
        {
            return DIoError::invalid_argument;
        }

        struct epoll_event ev = {};

        std::memset(&ev,
                    0,
                    sizeof(ev));
        ev.events  = internal::epoll_interest(_interest);
        ev.data.fd = _fd;

        // epoll refuses the descriptor
        if (::epoll_ctl(m_epoll,
                        EPOLL_CTL_ADD,
                        _fd,
                        &ev) < 0)
        {
            return internal::from_errno(errno);
        }

        DEntry& e = m_entries[_fd];

        e.cb       = _cb;
        e.interest = _interest;
        e.dead     = false;

        return DIoError::none;
    }

    /**
     * @brief Changes a registered descriptor's interest set.
     *
     * @param[in] _fd        the descriptor.
     * @param[in] _interest  the events wanted.
     * @return DIoError::none; DIoError::invalid_argument for one not
     *         registered; or epoll's errno, as net's.
     */
    D_NODISCARD
    DIoError::value modify(
        int               _fd,
        DEventMask::value _interest
    )
    {
        const std::map<int, DEntry>::iterator it = m_entries.find(_fd);

        // not registered
        if (it == m_entries.end())
        {
            return DIoError::invalid_argument;
        }

        // nothing to change
        if (it->second.interest == _interest)
        {
            return DIoError::none;
        }

        struct epoll_event ev = {};

        std::memset(&ev,
                    0,
                    sizeof(ev));
        ev.events  = internal::epoll_interest(_interest);
        ev.data.fd = _fd;

        // epoll refuses the change
        if (::epoll_ctl(m_epoll,
                        EPOLL_CTL_MOD,
                        _fd,
                        &ev) < 0)
        {
            return internal::from_errno(errno);
        }

        it->second.interest = _interest;

        return DIoError::none;
    }

    /**
     * @brief Unregisters a descriptor.
     *
     * @note The epoll deletion happens at once; from within a callback, the
     *       entry and its callback go after the dispatch, so a callback may
     *       remove its own descriptor.
     *
     * @param[in] _fd  the descriptor.
     * @return DIoError::none, or DIoError::invalid_argument for one not
     *         registered.
     */
    DIoError::value remove(
        int _fd
    )
    {
        const std::map<int, DEntry>::iterator it = m_entries.find(_fd);

        // not registered
        if (it == m_entries.end())
        {
            return DIoError::invalid_argument;
        }

        (void)::epoll_ctl(m_epoll,
                          EPOLL_CTL_DEL,
                          _fd,
                          D_NULLPTR);

        // within a dispatch the entry waits for it to end
        if (m_dispatching)
        {
            it->second.dead = true;
            m_deferred.push_back(_fd);
        }
        else
        {
            m_entries.erase(it);
        }

        return DIoError::none;
    }

    /**
     * @brief Waits, and dispatches the ready callbacks once.
     *
     * @param[in] _timeout_ms  the longest wait; -1 blocks.
     * @return DIoError::none; DIoError::interrupted for a wait a signal ended;
     *         DIoError::invalid_argument without epoll; or the poller's error.
     */
    D_NODISCARD
    DIoError::value run_once(
        int _timeout_ms
    )
    {
        return dispatch(_timeout_ms);
    }

    /**
     * @brief Dispatches until stop().
     *
     * @return DIoError::none on a clean stop; DIoError::invalid_argument
     *         without epoll; or the first fatal poller error.
     */
    D_NODISCARD
    DIoError::value run()
    {
        // no epoll instance to wait on
        if (m_epoll < 0)
        {
            return DIoError::invalid_argument;
        }

        set_flags(false,
                  true);

        DIoError::value result = DIoError::none;

        // until stopped, or a fatal error
        while (!stopping())
        {
            result = dispatch(-1);

            // an interrupted wait is waited again
            if ( (result != DIoError::none) &&
                 (result != DIoError::interrupted) )
            {
                break;
            }
        }

        set_flags(stopping(),
                  false);

        return (result == DIoError::interrupted) ? DIoError::none
                                                 : result;
    }

    /**
     * @brief Asks the run loop to exit, waking a blocked wait.
     *
     * @note Safe to call from another thread.
     */
    void stop()
    {
        (void)::d_mutex_lock(&m_flags);
        m_stop = true;
        (void)::d_mutex_unlock(&m_flags);
        wake();

        return;
    }

    /**
     * @brief Whether a run loop is active.
     *
     * @return true while one is.
     */
    D_NODISCARD
    bool is_running() const
    {
        (void)::d_mutex_lock(&m_flags);

        const bool running = m_running;

        (void)::d_mutex_unlock(&m_flags);

        return running;
    }

    /**
     * @brief How many descriptors are registered, the wake eventfd not among
     *        them.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t handle_count() const
    {
        return m_entries.size();
    }

private:
    D_DELETED_FN(DReactor(const DReactor&))
    D_DELETED_FN(DReactor& operator=(const DReactor&))

    // stopping, set_flags
    //   function: the run flags, read and written under their lock.
    /**
     * @brief Whether a stop was asked, read under the flags' lock.
     *
     * @return true once it was.
     */
    bool stopping() const
    {
        (void)::d_mutex_lock(&m_flags);

        const bool stop = m_stop;

        (void)::d_mutex_unlock(&m_flags);

        return stop;
    }

    /**
     * @brief Sets the run flags, under their lock.
     *
     * @param[in] _stop     whether a stop is asked.
     * @param[in] _running  whether a run loop is active.
     */
    void set_flags(
        bool _stop,
        bool _running
    )
    {
        (void)::d_mutex_lock(&m_flags);
        m_stop    = _stop;
        m_running = _running;
        (void)::d_mutex_unlock(&m_flags);

        return;
    }

    /**
     * @brief Nudges the wake eventfd, so a blocked epoll_wait returns; with no
     *        eventfd it does nothing.
     */
    void wake()
    {
        // no wake descriptor to nudge
        if (m_wake < 0)
        {
            return;
        }

        const uint64_t one = 1;
        const ssize_t  n   = ::write(m_wake,
                                     &one,
                                     sizeof(one));

        (void)n;

        return;
    }

    /**
     * @brief Handles one ready descriptor: the wake eventfd's counter is
     *        drained, and any other descriptor still registered gets its
     *        callback.
     *
     * @param[in] _fd    the descriptor.
     * @param[in] _bits  the epoll bits it is ready with.
     */
    void deliver(
        int      _fd,
        uint32_t _bits
    )
    {
        // the wake descriptor: drain the counter and carry on
        if (_fd == m_wake)
        {
            uint64_t      sink = 0;
            const ssize_t r    = ::read(m_wake,
                                        &sink,
                                        sizeof(sink));

            (void)r;

            return;
        }

        const std::map<int, DEntry>::iterator it = m_entries.find(_fd);

        // removed by an earlier callback in this same batch
        if ( (it == m_entries.end()) ||
             (it->second.dead) )
        {
            return;
        }

        // the callback may add / modify / remove registrations; a
        // std::map's entries stay where they are while it does
        it->second.cb(_fd,
                      internal::epoll_to_event(_bits));

        return;
    }

    /**
     * @brief Once a dispatch is done, erases the entries removed during it,
     *        unless they were added again.
     */
    void erase_deferred()
    {
        for (std::size_t k = 0; k < m_deferred.size(); ++k)
        {
            const std::map<int, DEntry>::iterator dit =
                m_entries.find(m_deferred[k]);

            // still dead: not re-added during the dispatch
            if ( (dit != m_entries.end()) &&
                 (dit->second.dead) )
            {
                m_entries.erase(dit);
            }
        }

        m_deferred.clear();

        return;
    }

    /**
     * @brief Waits once, dispatches the callbacks, then processes the deferred
     *        removals.
     *
     * @param[in] _timeout_ms  the longest wait; -1 blocks.
     * @return DIoError::none; DIoError::interrupted for a wait a signal ended;
     *         DIoError::invalid_argument without epoll; or the poller's error.
     */
    D_NODISCARD
    DIoError::value dispatch(
        int _timeout_ms
    )
    {
        // no epoll instance to wait on
        if (m_epoll < 0)
        {
            return DIoError::invalid_argument;
        }

        // size the result buffer to current registrations (plus the wake fd)
        std::size_t want = m_entries.size() + 1;

        // never fewer than sixteen at a time
        if (want < 16)
        {
            want = 16;
        }

        m_events.resize(want);

        const int n = ::epoll_wait(m_epoll,
                                   &m_events[0],
                                   static_cast<int>(m_events.size()),
                                   _timeout_ms);

        // the wait failed: a signal, or worse
        if (n < 0)
        {
            return (errno == EINTR) ? DIoError::interrupted
                                    : internal::from_errno(errno);
        }

        m_dispatching = true;

        // each ready descriptor's callback
        for (int i = 0; i < n; ++i)
        {
            const struct epoll_event& event =
                m_events[static_cast<std::size_t>(i)];

            deliver(event.data.fd,
                    event.events);
        }

        m_dispatching = false;

        // now that dispatch is done, erase entries removed during it
        erase_deferred();

        return DIoError::none;
    }

    int                             m_epoll;
    int                             m_wake;
    std::map<int, DEntry>           m_entries;
    std::vector<struct epoll_event> m_events;
    std::vector<int>                m_deferred;
    bool                            m_stop;     // under m_flags
    bool                            m_running;  // under m_flags
    bool                            m_dispatching;
    mutable dj_mutex_t              m_flags;
};


//==============================================================================
// 4.  EVENT CONNECTION
//==============================================================================

// DEventConnection
//   class: a non-blocking connection managed by a DEventServer. Wraps a
// DSocketConnection and an outbound buffer. send() writes as much as the socket
// accepts immediately and queues the remainder; the server flushes the queue on
// write-readiness. close() requests a graceful close once the queue drains. A
// user_data slot carries per-connection state: a pointer the callbacks own
// what it points to (C++98 has no shared_ptr to own it here). Non-copyable;
// held by pointer.
class DEventConnection
{
public:
    /**
     * @brief Makes a connection over a connected descriptor, which it adopts as
     *        TCP, with nothing queued.
     *
     * @param[in] _fd  the descriptor, now owned here.
     */
    explicit
    DEventConnection(
        DSocketConnection::native_handle_type _fd
    )
        : user_data(D_NULLPTR),
          m_socket(_fd,
                   DProtocol::tcp),
          m_outbound(),
          m_sent(0u),
          m_closing(false)
    {}

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Makes a connection over a DSocketConnection, moved in (C++11),
     *        with nothing queued.
     *
     * @param[in,out] _socket  the connection to take; it is left closed.
     */
    explicit
    DEventConnection(
        DSocketConnection&& _socket
    )
        : user_data(D_NULLPTR),
          m_socket(std::move(_socket)),
          m_outbound(),
          m_sent(0u),
          m_closing(false)
    {}
#endif  // D_MOVE_ENABLED

    /**
     * @brief The underlying descriptor.
     *
     * @return the descriptor; -1 once closed.
     */
    D_NODISCARD
    int native_handle() const
    {
        return m_socket.native_handle();
    }

    // remote_endpoint / local_endpoint
    /**
     * @brief The peer's address.
     *
     * @return the endpoint recorded when the connection opened; a default
     *         endpoint when it is unknown.
     */
    D_NODISCARD
    DEndpoint remote_endpoint() const
    {
        return m_socket.remote_endpoint();
    }

    /**
     * @brief The local address.
     *
     * @return the endpoint recorded when the connection opened; a default
     *         endpoint when it is unknown.
     */
    D_NODISCARD
    DEndpoint local_endpoint() const
    {
        return m_socket.local_endpoint();
    }

    /**
     * @brief Sends bytes, flushing at once where it can and queuing the rest.
     *
     * @param[in] _data    the bytes.
     * @param[in] _length  how many.
     * @return DIoError::none, would_block being handled by queuing;
     *         DIoError::closed for a closed connection; or a hard transport
     *         error.
     */
    D_NODISCARD
    DIoError::value send(
        const void* _data,
        std::size_t _length
    )
    {
        // a closing connection takes nothing more
        if (m_closing)
        {
            return DIoError::closed;
        }

        // nothing to send
        if (_length == 0)
        {
            return DIoError::none;
        }

        const char* const p = static_cast<const char*>(_data);

        // already queuing: preserve order, append behind the pending bytes
        if (wants_write())
        {
            m_outbound.append(p,
                              _length);

            return DIoError::none;
        }

        std::size_t off = 0;

        // nothing queued: try to write straight through first
        while (off < _length)
        {
            const DIoResult r = m_socket.write(p + off,
                                               _length - off);

            // the socket took some, or none: carry on, or stop
            if (r.error == DIoError::none)
            {
                // nothing taken and no error: queue the rest
                if (r.count == 0)
                {
                    break;
                }

                off += r.count;
            }
            else if (r.error == DIoError::would_block)
            {
                break;
            }
            else
            {
                return r.error;
            }
        }

        // what the socket did not take waits for write-readiness
        if (off < _length)
        {
            m_outbound.assign(p + off,
                              _length - off);
            m_sent = 0u;
        }

        return DIoError::none;
    }

    /**
     * @brief Sends a string's bytes, flushing at once where it can and queuing
     *        the rest.
     *
     * @param[in] _text  the bytes.
     * @return as send(const void*, std::size_t)'s.
     */
    D_NODISCARD
    DIoError::value send(
        const std::string& _text
    )
    {
        return send(_text.data(),
                    _text.size());
    }

    /**
     * @brief Writes as much queued data as the socket takes; the server calls
     *        it on write-readiness.
     *
     * @return DIoError::none, or the write's error.
     */
    D_NODISCARD
    DIoError::value flush_outbound()
    {
        // until drained, or the socket is full
        while (wants_write())
        {
            const DIoResult r = m_socket.write(m_outbound.data() + m_sent,
                                               m_outbound.size() - m_sent);

            // the socket took some, or none: carry on, or stop
            if (r.error == DIoError::none)
            {
                // nothing taken and no error: try again on readiness
                if (r.count == 0)
                {
                    break;
                }

                m_sent += r.count;
            }
            else if (r.error == DIoError::would_block)
            {
                break;
            }
            else
            {
                return r.error;
            }
        }

        // fully drained: the storage is reclaimed
        if (!wants_write())
        {
            m_outbound.clear();
            m_sent = 0u;
        }
        else if (m_sent > (m_outbound.size() / 2u))
        {
            // mostly sent: the sent prefix goes, so the queue cannot grow
            // without bound behind a slow reader
            m_outbound.erase(0u,
                             m_sent);
            m_sent = 0u;
        }

        return DIoError::none;
    }

    /**
     * @brief Asks for a graceful close: the queue is flushed, then the
     *        connection closes.
     */
    void close()
    {
        m_closing = true;

        return;
    }

    /**
     * @brief Whether a graceful close was asked.
     *
     * @return true once it was.
     */
    D_NODISCARD
    bool is_closing() const
    {
        return m_closing;
    }

    /**
     * @brief Whether queued data is still to send.
     *
     * @return true while it is.
     */
    D_NODISCARD
    bool wants_write() const
    {
        return (m_sent < m_outbound.size());
    }

    /**
     * @brief The underlying connection, for reads.
     *
     * @return the connection.
     */
    D_NODISCARD
    DSocketConnection& socket()
    {
        return m_socket;
    }

    // per-connection user state (set/read by callbacks), borrowed
    void* user_data;

private:
    D_DELETED_FN(DEventConnection(const DEventConnection&))
    D_DELETED_FN(DEventConnection& operator=(const DEventConnection&))

    DSocketConnection m_socket;
    std::string       m_outbound;  // queued bytes, from m_sent on
    std::size_t       m_sent;      // how much of m_outbound has gone
    bool              m_closing;
};


//==============================================================================
// 5.  EVENT SERVER
//==============================================================================

// DEventServer
//   class: a single-threaded, event-driven TCP server. It binds a listener,
// registers it with a reactor, accepts connections non-blocking, and drives
// three callbacks: on_connect when a connection is accepted, on_data for each
// chunk read (its bytes are valid only for the call), and on_close when a
// connection ends. From a callback, event_connection::send() queues a reply and
// close() ends the connection gracefully. run() blocks until stop(); stop() is
// thread-safe. Non-copyable, non-movable.
class DEventServer
{
private:
    // DListenerReady
    //   struct: the listener's reactor callback, as a function object over the
    // server.
    struct DListenerReady
    {
        /**
         * @brief Makes the listener's callback over the server.
         *
         * @param[in,out] _server  the server, borrowed.
         */
        explicit
        DListenerReady(
            DEventServer* _server
        )
            : server(_server)
        {}

        /**
         * @brief Accepts what the listener has ready.
         *
         * @param[in] _fd     the listener; unused.
         * @param[in] _ready  the events it is ready with.
         */
        void operator()(
            int               _fd,
            DEventMask::value _ready
        ) const
        {
            (void)_fd;
            server->on_listener(_ready);

            return;
        }

        DEventServer* server;
    };

    // DConnectionReady
    //   struct: a connection's reactor callback, as a function object over the
    // server.
    struct DConnectionReady
    {
        /**
         * @brief Makes a connection's callback over the server.
         *
         * @param[in,out] _server  the server, borrowed.
         */
        explicit
        DConnectionReady(
            DEventServer* _server
        )
            : server(_server)
        {}

        /**
         * @brief Services a ready connection.
         *
         * @param[in] _fd     the connection's descriptor.
         * @param[in] _ready  the events it is ready with.
         */
        void operator()(
            int               _fd,
            DEventMask::value _ready
        ) const
        {
            server->on_connection(_fd,
                                  _ready);

            return;
        }

        DEventServer* server;
    };

public:
    // DCallbacks
    //   struct: the server's three callbacks: on_connect, on_data and on_close.
    struct DCallbacks
    {
        re_std::function<void(DEventConnection&)> on_connect;
        re_std::function<void(DEventConnection&,
                              const DByte*,
                              std::size_t)>        on_data;
        re_std::function<void(DEventConnection&)> on_close;
    };

    /**
     * @brief Makes a server that is not listening, over a reactor of its own.
     */
    DEventServer()
        : m_reactor(),
          m_acceptor(),
          m_conns(),
          m_callbacks(),
          m_listen_fd(-1)
    {}

    /**
     * @brief Destroys the connections still open, with the server.
     */
    ~DEventServer()
    {
        // the connections still open go with the server
        for (std::map<int, DEventConnection*>::iterator it = m_conns.begin();
             it != m_conns.end();
             ++it)
        {
            delete it->second;
        }
    }

    /**
     * @brief Whether the underlying reactor was created.
     *
     * @return true when it was.
     */
    D_NODISCARD
    bool is_valid() const
    {
        return m_reactor.is_valid();
    }

    /**
     * @brief Binds and listens through the TCP acceptor, and makes the listener
     *        non-blocking.
     *
     * @param[in] _endpoint  the address and port.
     * @return DIoError::none; the acceptor's error; DIoError::unknown with no
     *         descriptor to listen on; or fcntl's error.
     */
    D_NODISCARD
    DIoError::value bind(
        const DEndpoint& _endpoint
    )
    {
        const DIoError::value e = m_acceptor.bind(_endpoint);

        // the acceptor would not bind
        if (e != DIoError::none)
        {
            return e;
        }

        m_listen_fd = m_acceptor.native_handle();

        // no descriptor to listen on
        if (m_listen_fd < 0)
        {
            return DIoError::unknown;
        }

        return internal::set_nonblocking(m_listen_fd);
    }

    /**
     * @brief The bound address, its ephemeral port resolved.
     *
     * @return the endpoint; a default endpoint before listen().
     */
    D_NODISCARD
    DEndpoint local_endpoint() const
    {
        return m_acceptor.local_endpoint();
    }

    /**
     * @brief Registers the listener and runs the reactor loop until stop().
     *
     * @param[in] _callbacks  the server's callbacks.
     * @return DIoError::none on a clean stop; DIoError::invalid_argument with
     *         no reactor or nothing bound; or the registration's or the loop's
     *         error.
     */
    D_NODISCARD
    DIoError::value run(
        const DCallbacks& _callbacks
    )
    {
        // no reactor, or nothing bound
        if ( (!m_reactor.is_valid()) ||
             (m_listen_fd < 0) )
        {
            return DIoError::invalid_argument;
        }

        m_callbacks = _callbacks;

        const DIoError::value e =
            m_reactor.add(m_listen_fd,
                          DEventMask::readable,
                          DReactor::callback(DListenerReady(this)));

        // the listener would not register
        if (e != DIoError::none)
        {
            return e;
        }

        return m_reactor.run();
    }

    /**
     * @brief Stops the reactor loop.
     *
     * @note Safe to call from another thread.
     */
    void stop()
    {
        m_reactor.stop();

        return;
    }

    /**
     * @brief How many connections are live.
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t connection_count() const
    {
        return m_conns.size();
    }

private:
    D_DELETED_FN(DEventServer(const DEventServer&))
    D_DELETED_FN(DEventServer& operator=(const DEventServer&))

    /**
     * @brief Accepts every pending connection without blocking, wraps and
     *        registers each, and calls on_connect.
     *
     * @param[in] _ready  the events the listener is ready with; an error
     *                    accepts nothing.
     */
    void on_listener(
        DEventMask::value _ready
    )
    {
        // an error on the listener accepts nothing
        if (has_event(_ready,
                      DEventMask::error))
        {
            return;
        }

        // every pending connection
        for (;;)
        {
            const int cfd = ::accept(m_listen_fd,
                                     D_NULLPTR,
                                     D_NULLPTR);

            // no connection: a signal, an empty queue, or one aborted
            if (cfd < 0)
            {
                // a signal, or a connection aborted before it was taken
                if ( (errno == EINTR) ||
                     (errno == ECONNABORTED) )
                {
                    continue;
                }

                break;
            }

            internal::set_cloexec(cfd);
            internal::suppress_sigpipe(cfd);

            // a descriptor that cannot be made non-blocking is dropped
            if (internal::set_nonblocking(cfd) != DIoError::none)
            {
                (void)::close(cfd);

                continue;
            }

            accept_one(cfd);
        }

        return;
    }

    /**
     * @brief Wraps and registers one accepted descriptor and calls on_connect;
     *        without memory, or a registration, the descriptor is dropped.
     *
     * @param[in] _fd  the accepted descriptor.
     */
    void accept_one(
        int _fd
    )
    {
        DEventConnection* const conn =
            new (std::nothrow) DEventConnection(_fd);

        // no memory for the connection: the descriptor is dropped
        if (!conn)
        {
            (void)::close(_fd);

            return;
        }

        m_conns[_fd] = conn;

        const DIoError::value e =
            m_reactor.add(_fd,
                          DEventMask::readable,
                          DReactor::callback(DConnectionReady(this)));

        // a connection the reactor will not watch is dropped
        if (e != DIoError::none)
        {
            m_conns.erase(_fd);
            delete conn;

            return;
        }

        // the caller hears of it
        if (!m_callbacks.on_connect.empty())
        {
            m_callbacks.on_connect(*conn);
        }

        settle(_fd,
               conn);

        return;
    }

    /**
     * @brief Services a ready connection: flushes on writable, reads and
     *        delivers on readable, and closes on EOF or an error.
     *
     * @param[in] _fd     the connection's descriptor.
     * @param[in] _ready  the events it is ready with.
     */
    void on_connection(
        int               _fd,
        DEventMask::value _ready
    )
    {
        const std::map<int, DEventConnection*>::iterator it = m_conns.find(_fd);

        // already closed
        if (it == m_conns.end())
        {
            return;
        }

        DEventConnection* const c     = it->second;
        bool                    fatal = has_event(_ready,
                                                  DEventMask::error);

        // writable: drain queued output
        if ( (!fatal)                           &&
             (has_event(_ready,
                        DEventMask::writable))  &&
             (c->flush_outbound() != DIoError::none) )
        {
            fatal = true;
        }

        // readable (or peer hangup): read all available and deliver
        if ( (!fatal) &&
             ( (has_event(_ready,
                          DEventMask::readable)) ||
               (has_event(_ready,
                          DEventMask::hangup)) ) )
        {
            fatal = drain(*c);
        }

        // EOF or an error ends the connection
        if (fatal)
        {
            close_connection(_fd);

            return;
        }

        settle(_fd,
               c);

        return;
    }

    /**
     * @brief Reads all a connection has, handing each chunk to on_data.
     *
     * @param[in,out] _c  the connection.
     * @return true when the connection has ended, at an orderly EOF or a hard
     *         error; false when the socket is empty or a callback asked to
     *         close.
     */
    bool drain(
        DEventConnection& _c
    )
    {
        // until the socket is empty, the stream ends, or a close is asked
        for (;;)
        {
            DByte           buffer[16384];  // filled before it is read
            const DIoResult r = _c.socket().read(buffer,
                                                 sizeof(buffer));

            // a would-block read leaves the connection open
            if (r.error == DIoError::would_block)
            {
                return false;
            }

            // an orderly EOF, or a hard error, ends it
            if ( (r.error != DIoError::none) ||
                 (r.count == 0) )
            {
                return true;
            }

            // the caller hears each chunk
            if (!m_callbacks.on_data.empty())
            {
                m_callbacks.on_data(_c,
                                    buffer,
                                    r.count);
            }

            // a callback may have asked to close; stop reading if so
            if (_c.is_closing())
            {
                return false;
            }
        }
    }

    /**
     * @brief After servicing and the callbacks: closes a closing connection
     *        with nothing left to send, or else updates its interest, writable
     *        only while bytes are queued.
     *
     * @param[in]     _fd  the connection's descriptor.
     * @param[in,out] _c   the connection; gone already when a callback closed
     *                     it.
     */
    void settle(
        int               _fd,
        DEventConnection* _c
    )
    {
        // closed by a callback already
        if (m_conns.find(_fd) == m_conns.end())
        {
            return;
        }

        // a closing connection with nothing left to send goes now
        if ( (_c->is_closing()) &&
             (!_c->wants_write()) )
        {
            close_connection(_fd);

            return;
        }

        DEventMask::value interest = DEventMask::readable;

        // queued bytes wait for write-readiness
        if (_c->wants_write())
        {
            interest |= DEventMask::writable;
        }

        (void)m_reactor.modify(_fd,
                               interest);

        return;
    }

    /**
     * @brief Calls on_close, unregisters the connection from the reactor, and
     *        destroys it, closing its descriptor; unregistered first, before
     *        the descriptor is closed.
     *
     * @param[in] _fd  the connection's descriptor; one already closed is left.
     */
    void close_connection(
        int _fd
    )
    {
        const std::map<int, DEventConnection*>::iterator it = m_conns.find(_fd);

        // already closed
        if (it == m_conns.end())
        {
            return;
        }

        DEventConnection* const conn = it->second;

        // the caller hears of it
        if (!m_callbacks.on_close.empty())
        {
            m_callbacks.on_close(*conn);
        }

        (void)m_reactor.remove(_fd);
        m_conns.erase(it);
        delete conn;

        return;
    }

    DReactor                         m_reactor;
    DTcpAcceptor                     m_acceptor;
    std::map<int, DEventConnection*> m_conns;  // each owned
    DCallbacks                       m_callbacks;
    int                              m_listen_fd;
};

NS_END  // net
NS_END  // djinterp

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "reactor.hpp: no epoll (D_ENV_NET_HAS_EPOLL)"
#endif  // D_ENV_NET_HAS_EPOLL


#endif  // DJINTERP_NET_REACTOR_HPP
