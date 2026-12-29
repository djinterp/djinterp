/*******************************************************************************
* djinterp [net]                                                client_tests.cpp
*
* Tests of net/client.hpp.
*   A scripted connector fails as many times as it is told, with the error it
* is told, so the retry driver's attempts can be counted; the facade then
* reaches a real loopback acceptor through DTcpConnector. The suite runs
* from C++98; the by-value forms are checked from C++11, and the connector
* concept from C++20. Link net_common.c, tcp.c and dmutex.c.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/client_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./client_tests.hpp"  // corresponding header
// std
#include <ctime>  // std::time
// djinterp
#include "../../../../../inc/djinterp/modules/net/cpp/tcp/tcp.hpp"  // DTcpConnector, acceptor


// D_TESTS_NET_CHECK
//   macro: records one check in the test DTest is running, with what a
// failure means, at the place it was made; its value is the check's.
#define D_TESTS_NET_CHECK(_condition, _message)                                \
    d_test_suite_require(((_condition) ? true : false),                        \
                         (_message),                                           \
                         __FILE__,                                             \
                         __LINE__)

NS_DJINTERP
NS_TESTING

namespace net = ::djinterp::net;

NS_INTERNAL

    // DScripted
    //   struct: a connector that fails `failures` times with `error`, then
    // hands over a closed connection of net.hpp's; it counts its calls.
    struct DScripted
    {
        /**
         * @brief Makes a connector that fails a number of times, then succeeds.
         *
         * @param[in] _failures  how many connects fail first.
         * @param[in] _error     the error each failure gives.
         */
        DScripted(
            unsigned             _failures,
            net::DIoError::value _error
        )
            : failures(_failures),
              error(_error),
              calls(0u)
        {}

        /**
         * @brief Counts the call; fails while failures are left, then connects
         *        to nothing.
         *
         * @param[in]  _endpoint  unused.
         * @param[out] _out       receives the failure, or a connection of no
         *                        transport when it succeeds.
         * @return `error` while failures are left; DIoError::none after.
         */
        net::DIoError::value connect(
            const net::DEndpoint& _endpoint,
            net::DOpenResult&     _out
        )
        {
            (void)_endpoint;
            calls += 1u;

            // still failing
            if (calls <= failures)
            {
                _out.fail(error);

                return error;
            }

            _out.reset(new net::DCConnection(D_NULLPTR));

            return net::DIoError::none;
        }

        unsigned             failures;
        net::DIoError::value error;
        unsigned             calls;
    };

#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    D_STATIC_ASSERT((net::connector<DScripted>),
                    "a type with the in-place connect is a connector");
    D_STATIC_ASSERT((net::connector<net::DTcpConnector>),
                    "DTcpConnector is a connector");
    D_STATIC_ASSERT((!net::connector<int>),
                    "a type without it is not");
#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER

NS_END  // internal

/*
tests_client_retryable
  Tests the following:
  - transient failures are retryable, permanent ones are not
*/
bool
tests_client_retryable()
{
    bool result = true;

    // the transient failures
    const bool transient =
        ( (net::is_retryable(net::DIoError::timed_out))           &&
          (net::is_retryable(net::DIoError::connection_refused))  &&
          (net::is_retryable(net::DIoError::interrupted)) );

    // the permanent ones
    const bool permanent =
        ( (net::is_retryable(net::DIoError::invalid_argument))  ||
          (net::is_retryable(net::DIoError::none))              ||
          (net::is_retryable(net::DIoError::access_denied)) );

    result = D_TESTS_NET_CHECK(transient,
                               "transient failures retry") && result;
    result = D_TESTS_NET_CHECK(!permanent,
                               "permanent failures do not") && result;

    return result;
}

/*
tests_client_retry
  Tests the following:
  - connect_with_retry tries until a connection, sleeping between
  - it stops at the first permanent failure, and after max_attempts
  - a policy of 0 attempts tries once
*/
bool
tests_client_retry()
{
    const net::DEndpoint      where("127.0.0.1",
                                    1u);
    const net::DRetryPolicy  three(3u,
                                   10,
                                   2.0,
                                   20);
    internal::DScripted       flaky(2u,
                                    net::DIoError::connection_refused);
    internal::DScripted       hopeless(5u,
                                       net::DIoError::invalid_argument);
    internal::DScripted       stubborn(9u,
                                       net::DIoError::timed_out);
    internal::DScripted       once(9u,
                                   net::DIoError::timed_out);
    net::DOpenResult         first;
    net::DOpenResult         second;
    net::DOpenResult         third;
    net::DOpenResult         fourth;
    bool                     result = true;

    const net::DIoError::value recovered = net::connect_with_retry(flaky,
                                                                   where,
                                                                   first,
                                                                   three);
    const net::DIoError::value refused   = net::connect_with_retry(hopeless,
                                                                   where,
                                                                   second,
                                                                   three);
    const net::DIoError::value exhausted = net::connect_with_retry(stubborn,
                                                                   where,
                                                                   third,
                                                                   three);
    const net::DIoError::value single    =
        net::connect_with_retry(once,
                                where,
                                fourth,
                                net::DRetryPolicy(0u,
                                                  10,
                                                  2.0,
                                                  0));

    result = D_TESTS_NET_CHECK(( (recovered == net::DIoError::none)  &&
                                 (first.ok())                        &&
                                 (flaky.calls == 3u) ),
                               "two transient failures, then a connection") &&
             result;
    result = D_TESTS_NET_CHECK(
                 ( (refused == net::DIoError::invalid_argument)  &&
                   (hopeless.calls == 1u)                        &&
                   (!second.ok()) ),
                 "a permanent failure stops at once") && result;
    result = D_TESTS_NET_CHECK(( (exhausted == net::DIoError::timed_out)  &&
                                 (stubborn.calls == 3u)                   &&
                                 (third.error == net::DIoError::timed_out) ),
                               "max_attempts bounds the tries") && result;
    result = D_TESTS_NET_CHECK(( (single == net::DIoError::timed_out) &&
                                 (once.calls == 1u) ),
                               "zero attempts means one") && result;

#if (D_MOVE_ENABLED == 1)
    internal::DScripted     later(1u,
                                  net::DIoError::connection_reset);
    const net::DOpenResult value = net::connect_with_retry(later,
                                                           where,
                                                           three);

    result = D_TESTS_NET_CHECK(( (value.ok()) &&
                                 (later.calls == 2u) ),
                               "the by-value form retries the same") && result;
#endif  // D_MOVE_ENABLED

    return result;
}

/*
tests_client_facade
  Tests the following:
  - a client over DTcpConnector reaches a loopback acceptor by host and port
  - its retry policy is set and read back, and its backend reachable
*/
bool
tests_client_facade()
{
    net::DTcpAcceptor                acceptor;
    net::DClient<net::DTcpConnector> client;
    net::DOpenResult                 opened;
    net::DOpenResult                 accepted;
    bool                             result = true;

    const bool bound = (acceptor.bind(net::DEndpoint("127.0.0.1",
                                                     0u)) ==
                        net::DIoError::none);

    client.set_retry(net::DRetryPolicy(2u,
                                       10,
                                       2.0,
                                       0));
    client.backend().options().no_delay = true;

    const net::DIoError::value reached =
        client.connect("127.0.0.1",
                       acceptor.local_endpoint().port,
                       opened);

    (void)acceptor.accept(accepted);
    result = D_TESTS_NET_CHECK(( (bound)                           &&
                                 (reached == net::DIoError::none)  &&
                                 (opened.ok())                     &&
                                 (accepted.ok()) ),
                               "the facade connects by host and port")  &&
             result;
    result = D_TESTS_NET_CHECK(( (client.retry().max_attempts == 2u) &&
                                 (client.backend().options().no_delay) ),
                               "the policy and the backend are the "
                               "client's")                              &&
             result;

#if (D_MOVE_ENABLED == 1)
    const net::DOpenResult by_value = client.connect(acceptor.local_endpoint());
    net::DOpenResult taken;

    (void)acceptor.accept(taken);
    result = D_TESTS_NET_CHECK(( (by_value.ok()) &&
                                 (taken.ok()) ),
                               "the by-value connect reaches it too")   &&
             result;
#endif  // D_MOVE_ENABLED

    return result;
}

/*
tests_client_spec
  The suite as DTest runs it: one block, a row for each test, in the order
they ran in.
*/
const struct dj_test_module_spec*
tests_client_spec()
{
    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_client_retryable,
                    "retryable"),
        D_TEST_CASE(tests_client_retry,
                    "retry"),
        D_TEST_CASE(tests_client_facade,
                    "facade")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "client",
          "the client facade, its retry policy and its retries",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "cpp_net_client",
        "net/client.hpp: the client facade and its retries",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0])
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp
