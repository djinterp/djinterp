/*******************************************************************************
* djinterp [net]                                                      client.hpp
*
*   Foundational client-side module for the net subframework. A client is, at
* its core, a factory that produces a live connection to an endpoint. This
* header defines that contract as the `connector` concept, together with the
* connect conveniences and a robust retry-with-backoff driver, and a thin
* `client` facade that pairs a connector with a default retry policy.
*
* CONTENTS (all in namespace djinterp::net):
*   I.   connector concept (C++20)
*   II.  connect() conveniences
*   III. is_retryable + DRetryPolicy + connect_with_retry()
*   IV.  client<Connector> facade
*
*   A concrete backend (e.g. a POSIX TCP connector) supplies
* connect(endpoint, DOpenResult&), which fills the result in place at every
* level, and from C++11 connect(endpoint) -> DOpenResult as well; everything
* here is generic over the first, and each convenience has both forms too.
* From C++20 the `connector` concept states the contract and constrains the
* templates. The foundation is synchronous/blocking - an async connector is
* a later variant, not a foundation-level fork.
*
*   Requires:  net.hpp; C++98 and later. The retry driver sleeps through
*              dmutex.h's d_thread_sleep: link dmutex.c.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/client.hpp"
*     net::DClient<net::DTcpConnector> c;
*     net::DOpenResult r = c.connect(endpoint);  // retried with backoff
*   or net::connect_with_retry over any connector: a type whose
* connect(endpoint, DOpenResult&) fills the result in place. From C++20 the
* connector concept checks it.
*
* OPTIONS
* -------
*   Each client's DRetryPolicy: max_attempts, initial_delay_ms,
* backoff_multiplier and max_delay_ms; is_retryable decides which errors are
* tried again.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/client.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.17
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONNECTOR CONCEPT
    -----------------
2.  CONNECT CONVENIENCES
    --------------------
3.  RETRY POLICY + CONNECT-WITH-RETRY
    ---------------------------------
4.  CLIENT FACADE
    -------------
*/

#ifndef DJINTERP_NET_CLIENT_HPP
#define DJINTERP_NET_CLIENT_HPP 1

// std
#include <ctime>   // timespec
#include <string>  // std::string
// djinterp
#include "../../../c/sync/dmutex.h"  // d_thread_sleep
#include "./net_common.hpp"          // connection, DOpenResult, DEndpoint
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <concepts>  // std::same_as
#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER


NS_DJINTERP
NS_NET


//==============================================================================
// 1.  CONNECTOR CONCEPT
//==============================================================================

#if D_ENV_LANG_IS_CPP20_OR_HIGHER
// connector
//   concept: anything that can produce a connection to an endpoint - a client
// transport backend. connect(endpoint, DOpenResult&) fills the result in
// place (an owned connection, or the error that prevented it) and returns
// the error. DTcpConnector, DTlsConnector and an in-process connector model
// it. C++20 and later; below, the templates take any type with that member.
template<typename Type>
concept connector = requires(Type&           _connector,
                             const DEndpoint& _endpoint,
                             DOpenResult&    _out)
{
    { _connector.connect(_endpoint,
                         _out) } -> std::same_as<DIoError::value>;
};

// D_INTERNAL_NET_REQUIRES_CONNECTOR
//   macro: constrains a template parameter to `connector` from C++20, and
// leaves it unconstrained below, where concepts cannot be spelled. A macro, as
// a requires-clause cannot be spelled below C++20.
#define D_INTERNAL_NET_REQUIRES_CONNECTOR(Type) requires connector<Type>
#else
// D_INTERNAL_NET_REQUIRES_CONNECTOR
//   macro: below C++20, constrains nothing. A macro, as the C++20 one is.
#define D_INTERNAL_NET_REQUIRES_CONNECTOR(Type)
#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER


//==============================================================================
// 2.  CONNECT CONVENIENCES
//==============================================================================

/**
 * @brief Connects to a host and port without building an endpoint by hand.
 *
 * @param[in,out] _connector  the connector that opens it.
 * @param[in]     _host       the host.
 * @param[in]     _port       the port.
 * @param[out]    _out        filled in place: the connection, or the error.
 * @param[in]     _proto      the transport, TCP unless told.
 * @return the error `_out` records, DIoError::none on success.
 */
template<typename Connector>
D_INTERNAL_NET_REQUIRES_CONNECTOR(Connector)
DIoError::value
connect(
    Connector&         _connector,
    const std::string& _host,
    DPortType          _port,
    DOpenResult&       _out,
    DProtocol::value   _proto = DProtocol::tcp
)
{
    return _connector.connect(DEndpoint(_host,
                                        _port,
                                        _proto),
                              _out);
}

#if (D_MOVE_ENABLED == 1)
/**
 * @brief Connects to a host and port, returning the result, which C++11 can
 *        move.
 *
 * @param[in,out] _connector  the connector that opens it.
 * @param[in]     _host       the host.
 * @param[in]     _port       the port.
 * @param[in]     _proto      the transport, TCP unless told.
 * @return the connection, or the error.
 */
template<typename Connector>
D_INTERNAL_NET_REQUIRES_CONNECTOR(Connector)
D_NODISCARD
DOpenResult
connect(
    Connector&         _connector,
    const std::string& _host,
    DPortType          _port,
    DProtocol::value   _proto = DProtocol::tcp
)
{
    DOpenResult result;

    (void)connect(_connector,
                  _host,
                  _port,
                  result,
                  _proto);

    return result;
}
#endif  // D_MOVE_ENABLED


//==============================================================================
// 3.  RETRY POLICY + CONNECT-WITH-RETRY
//==============================================================================

/**
 * @brief Whether a connect failure is the kind worth retrying, a transient
 *        transport condition, rather than a permanent one: a bad argument, a
 *        refused permission, a connection already closed.
 *
 * @note connect_with_retry reads it, so as not to hammer on a hopeless error.
 *
 * @param[in] _error  the connect's error.
 * @return true for a timeout, a refused, reset or aborted connection, an
 *         unreachable host, a network down, or an interrupted call; false
 *         otherwise.
 */
D_NODISCARD inline
bool
is_retryable(
    DIoError::value _error
)
{
    switch (_error)
    {
        case DIoError::timed_out:
        case DIoError::connection_refused:
        case DIoError::connection_reset:
        case DIoError::connection_aborted:
        case DIoError::host_unreachable:
        case DIoError::network_down:
        case DIoError::interrupted:
            return true;

        default:
            return false;
    }
}

// DRetryPolicy
//   struct: controls connect_with_retry. `max_attempts` is the total number of
// tries (>= 1; 0 is treated as 1). Between failed attempts the driver sleeps
// `initial_delay_ms`, growing it by `backoff_multiplier` each round and capping
// it at `max_delay_ms` (0 = uncapped). The default performs a SINGLE attempt -
// opt into retries explicitly.
struct DRetryPolicy
{
    /**
     * @brief Makes the default policy: one attempt, so no retries; then 100 ms,
     *        doubling, at most 5000 ms.
     */
    DRetryPolicy()
        : max_attempts(1),
          initial_delay_ms(100),
          backoff_multiplier(2.0),
          max_delay_ms(5000)
    {}

    /**
     * @brief Makes a policy of the attempts and delays given.
     *
     * @param[in] _max_attempts        how many attempts in all; 1 means no
     *                                 retry.
     * @param[in] _initial_delay_ms    the delay before the second attempt, in
     *                                 milliseconds.
     * @param[in] _backoff_multiplier  what each delay is multiplied by for the
     *                                 next.
     * @param[in] _max_delay_ms        the delays' ceiling, in milliseconds; 0
     *                                 or less for none.
     */
    DRetryPolicy(
        unsigned _max_attempts,
        long     _initial_delay_ms,
        double   _backoff_multiplier,
        long     _max_delay_ms
    )
        : max_attempts(_max_attempts),
          initial_delay_ms(_initial_delay_ms),
          backoff_multiplier(_backoff_multiplier),
          max_delay_ms(_max_delay_ms)
    {}

    unsigned max_attempts;
    long     initial_delay_ms;
    double   backoff_multiplier;
    long     max_delay_ms;
};

NS_INTERNAL

    /**
     * @brief Sleeps the calling thread, through dmutex.h, at every level;
     *        std::this_thread is C++11's.
     *
     * @param[in] _milliseconds  how long, in milliseconds.
     */
    inline
    void
    pause_ms(
        long _milliseconds
    )
    {
        struct timespec span = {};

        span.tv_sec  = static_cast<time_t>(_milliseconds / 1000L);
        span.tv_nsec = (_milliseconds % 1000L) * 1000000L;
        (void)::d_thread_sleep(&span,
                               D_NULLPTR);

        return;
    }

    /**
     * @brief The delay after `_delay`, grown by the policy's multiplier and
     *        capped by its ceiling.
     *
     * @param[in] _delay   the delay just waited, in milliseconds.
     * @param[in] _policy  the policy.
     * @return the next delay, in milliseconds; never past 2147483647, nor past
     *         the policy's ceiling when it has one.
     */
    inline
    long
    next_delay(
        long                _delay,
        const DRetryPolicy& _policy
    )
    {
        const double next  = static_cast<double>(_delay) *
                             _policy.backoff_multiplier;
        long         grown = (next >= 2147483647.0) ? 2147483647L
                                                    : static_cast<long>(next);

        // apply the optional ceiling
        if ( (_policy.max_delay_ms > 0) &&
             (grown > _policy.max_delay_ms) )
        {
            grown = _policy.max_delay_ms;
        }

        return grown;
    }

NS_END  // internal

/**
 * @brief Connects, retrying transient failures with exponential backoff.
 *
 * @param[in,out] _connector  the connector that opens it.
 * @param[in]     _endpoint   where to connect.
 * @param[out]    _out        the first success, or the last failure once the
 *                            attempts are spent or an error is not one to
 *                            retry.
 * @param[in]     _policy     the attempts and the backoff.
 * @return the error `_out` records, DIoError::none on success.
 */
template<typename Connector>
D_INTERNAL_NET_REQUIRES_CONNECTOR(Connector)
DIoError::value
connect_with_retry(
    Connector&          _connector,
    const DEndpoint&    _endpoint,
    DOpenResult&        _out,
    const DRetryPolicy& _policy = DRetryPolicy()
)
{
    const unsigned attempts =
        (_policy.max_attempts == 0) ? 1u
                                    : _policy.max_attempts;
    long           delay    = _policy.initial_delay_ms;

    // try, backing off between transient failures
    for (unsigned i = 0; i < attempts; ++i)
    {
        const DIoError::value tried = _connector.connect(_endpoint,
                                                         _out);

        // a connection, or a failure not worth retrying, ends it
        if ( (tried == DIoError::none) ||
             (!is_retryable(tried)) )
        {
            return tried;
        }

        // sleep and grow the delay before the next attempt (if any)
        if ((i + 1) < attempts)
        {
            // a positive delay is slept
            if (delay > 0)
            {
                internal::pause_ms(delay);
            }

            delay = internal::next_delay(delay,
                                         _policy);
        }
    }

    return _out.error;
}

#if (D_MOVE_ENABLED == 1)
/**
 * @brief Connects, retrying transient failures, and returns the result, which
 *        C++11 can move.
 *
 * @param[in,out] _connector  the connector that opens it.
 * @param[in]     _endpoint   where to connect.
 * @param[in]     _policy     the attempts and the backoff.
 * @return the connection, or the last failure.
 */
template<typename Connector>
D_INTERNAL_NET_REQUIRES_CONNECTOR(Connector)
D_NODISCARD
DOpenResult
connect_with_retry(
    Connector&          _connector,
    const DEndpoint&    _endpoint,
    const DRetryPolicy& _policy = DRetryPolicy()
)
{
    DOpenResult result;

    (void)connect_with_retry(_connector,
                             _endpoint,
                             result,
                             _policy);

    return result;
}
#endif  // D_MOVE_ENABLED


//==============================================================================
// 4.  CLIENT FACADE
//==============================================================================

// DClient
//   class: a thin facade pairing a connector backend with a default retry
// policy, so callers can just say connect(host, port). Owns its connector by
// value; the backend type is fixed at compile time (static dispatch). For
// runtime transport selection, instantiate with a connector that itself
// type-erases, or hold connections through the abstract connection interface.
// A connector that cannot be copied (DTlsConnector) is default-constructed
// and configured through backend(), or from C++11 moved in.
template<typename Connector>
D_INTERNAL_NET_REQUIRES_CONNECTOR(Connector)
class DClient
{
public:
    /**
     * @brief Makes a client over a default-constructed connector, with the
     *        default retry policy.
     */
    DClient()
        : m_connector(),
          m_retry()
    {}

    /**
     * @brief Makes a client over a copy of the connector, with the default
     *        retry policy.
     *
     * @param[in] _connector  the connector to copy.
     */
    explicit
    DClient(
        const Connector& _connector
    )
        : m_connector(_connector),
          m_retry()
    {}

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Makes a client over the connector, moved in, with the default
     *        retry policy (C++11).
     *
     * @param[in,out] _connector  the connector to take.
     */
    explicit
    DClient(
        Connector&& _connector
    )
        : m_connector(static_cast<Connector&&>(_connector)),
          m_retry()
    {}
#endif  // D_MOVE_ENABLED

    /**
     * @brief Sets the default retry policy.
     *
     * @param[in] _policy  the policy, copied.
     * @return *this, for chaining.
     */
    DClient& set_retry(
        const DRetryPolicy& _policy
    )
    {
        m_retry = _policy;

        return *this;
    }

    /**
     * @brief The current default retry policy.
     *
     * @return the policy.
     */
    D_NODISCARD
    const DRetryPolicy& retry() const
    {
        return m_retry;
    }

    /**
     * @brief The underlying connector.
     *
     * @return the connector, for calls this client does not wrap.
     */
    D_NODISCARD
    Connector& backend()
    {
        return m_connector;
    }

    // connect (endpoint)
    //   function: connects to `_endpoint` using the default retry policy,
    // into `_out`.
    /**
     * @brief Connects to an endpoint under the default retry policy.
     *
     * @param[in]  _endpoint  where to connect.
     * @param[out] _out       the connection, or the last failure.
     * @return the error `_out` records, DIoError::none on success.
     */
    DIoError::value connect(
        const DEndpoint& _endpoint,
        DOpenResult&     _out
    )
    {
        return connect_with_retry(m_connector,
                                  _endpoint,
                                  _out,
                                  m_retry);
    }

    // connect (host / port)
    //   function: connects to a host and port using the default retry policy,
    // into `_out`.
    /**
     * @brief Connects to a host and port under the default retry policy.
     *
     * @param[in]  _host   the host.
     * @param[in]  _port   the port.
     * @param[out] _out    the connection, or the last failure.
     * @param[in]  _proto  the transport, TCP unless told.
     * @return the error `_out` records, DIoError::none on success.
     */
    DIoError::value connect(
        const std::string& _host,
        DPortType          _port,
        DOpenResult&       _out,
        DProtocol::value   _proto = DProtocol::tcp
    )
    {
        return connect(DEndpoint(_host,
                                 _port,
                                 _proto),
                       _out);
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Connects to an endpoint under the default retry policy, returning
     *        the result, which C++11 can move.
     *
     * @param[in] _endpoint  where to connect.
     * @return the connection, or the last failure.
     */
    D_NODISCARD
    DOpenResult connect(
        const DEndpoint& _endpoint
    )
    {
        DOpenResult result;

        (void)connect(_endpoint,
                      result);

        return result;
    }

    /**
     * @brief Connects to a host and port under the default retry policy,
     *        returning the result, which C++11 can move.
     *
     * @param[in] _host   the host.
     * @param[in] _port   the port.
     * @param[in] _proto  the transport, TCP unless told.
     * @return the connection, or the last failure.
     */
    D_NODISCARD
    DOpenResult connect(
        const std::string& _host,
        DPortType          _port,
        DProtocol::value   _proto = DProtocol::tcp
    )
    {
        return connect(DEndpoint(_host,
                                 _port,
                                 _proto));
    }
#endif  // D_MOVE_ENABLED

private:
    Connector    m_connector;
    DRetryPolicy m_retry;
};

NS_END  // net
NS_END  // djinterp


#endif  // DJINTERP_NET_CLIENT_HPP
