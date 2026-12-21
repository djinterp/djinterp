/*******************************************************************************
* djinterp [net]                                             lmtp_live_tests.cpp
*
* The test of the LMTP C++ facade against a real LMTP server, as the C
* program c_net_lmtp_live_tests does: one session to each transport the
* environment names, delivering to a mailbox that takes mail and, where
* named, to one refused at RCPT and to one refused after the data.
*   DJINTERP_TEST_LMTP_SOCKET names a unix-domain socket's path, and
* DJINTERP_TEST_LMTP_HOST and _PORT a server over TCP; _ACCEPTS, _REFUSES
* and _FULL the three mailboxes, each an address as RCPT gives it;
* scripts/ci/lmtp_up.sh starts Dovecot so and prints them. Without a server
* and _ACCEPTS the test fails: the program is labelled needs-server, and a
* run with servers must not pass while testing nothing.
*   C++98 and later. Link what lmtp_tests.cpp links.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/lmtp/lmtp_live_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.27
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./lmtp_live_tests.hpp"  // corresponding header

#if (D_INTERNAL_NET_HAS_INT64 == 1)

// std
#include <cstddef>  // std::size_t
#include <cstdlib>  // std::free, std::strtoul
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_dup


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

namespace lmtp = ::djinterp::net::lmtp;

NS_INTERNAL

    /**
     * @brief An environment variable's value, or empty, through dstdlib.h's
     *        d_getenv_dup, the same on every platform.
     *
     * @param[in] _name  the variable's name.
     * @return the value; empty when it is unset.
     */
    static
    std::string
    setting(
        const char* _name
    )
    {
        char*       value = D_NULLPTR;
        std::string result;

        // a copy of the value, freed here
        if (::d_getenv_dup(_name,
                           &value) == 0)
        {
            result = value;
        }

        std::free(value);

        return result;
    }

NS_END  // internal

/*
tests_lmtp_live
  A real server, each one the environment names.
  Tests the following:
  - nothing named failing, as a program labelled needs-server tests nothing
  - an LMTP session to each server, over a socket or a host and port
  - the mailbox that takes mail delivered to
  - an unknown one, when named, refused at RCPT
  - a full one, when named, accepted at RCPT and refused after the data, alone
*/
bool
tests_lmtp_live()
{
    const std::string accepts = internal::setting("DJINTERP_TEST_LMTP_ACCEPTS");
    const std::string refuses = internal::setting("DJINTERP_TEST_LMTP_REFUSES");
    const std::string full    = internal::setting("DJINTERP_TEST_LMTP_FULL");
    const std::string path    = internal::setting("DJINTERP_TEST_LMTP_SOCKET");
    const std::string host    = internal::setting("DJINTERP_TEST_LMTP_HOST");
    const std::string port    = internal::setting("DJINTERP_TEST_LMTP_PORT");
    std::vector<lmtp::DClientOptions> servers;

    // a socket, and a host and port, each a server to try
    if (!path.empty())
    {
        lmtp::DClientOptions options;

        options.host  = path;
        options.local = true;
        servers.push_back(options);
    }

    if ( (!host.empty()) &&
         (!port.empty()) )
    {
        lmtp::DClientOptions options;

        options.host = host;
        options.port = static_cast<unsigned int>(std::strtoul(port.c_str(),
                                                              D_NULLPTR,
                                                              10));
        servers.push_back(options);
    }

    // nothing named: a program labelled needs-server tests nothing, and
    // fails
    if ( (accepts.empty()) ||
         (servers.empty()) )
    {
        return D_TESTS_NET_CHECK(false,
                                 "DJINTERP_TEST_LMTP_ACCEPTS, and "
                                 "DJINTERP_TEST_LMTP_SOCKET or _HOST and "
                                 "_PORT, name a server");
    }

    lmtp::DEnvelope envelope;

    envelope.sender = "djinterp-tests@example.org";
    envelope.recipients.push_back(accepts);

    const std::size_t refused_at = (refuses.empty())
                                       ? 3u
                                       : envelope.recipients.size();

    // a mailbox that refuses at RCPT, where the environment names one
    if (!refuses.empty())
    {
        envelope.recipients.push_back(refuses);
    }

    const std::size_t full_at = (full.empty())
                                    ? 3u
                                    : envelope.recipients.size();

    // a mailbox that refuses after the data, where the environment names one
    if (!full.empty())
    {
        envelope.recipients.push_back(full);
    }

    bool result = true;

    // one session to each server named
    for (std::size_t i = 0u; i < servers.size(); ++i)
    {
        const lmtp::DReportResult sent =
            lmtp::send(servers[i],
                       lmtp::DCredentials(),
                       envelope,
                       "From: djinterp-tests@example.org\r\n"
                       "Subject: djinterp's C++ LMTP test\r\n\r\n"
                       "Delivered by cpp_net_lmtp_tests.\r\n");

        result = D_TESTS_NET_CHECK( (sent.has_value())                    &&
                                    (sent->deliveries[0].code / 100u == 2u),
                                    "the mailbox that takes mail took it") &&
                 result;

        // the rest needs the report
        if (!sent.has_value())
        {
            (void)::d_test_suite_note_current("live: failure %d, reply %u",
                                              static_cast<int>(
                                                  sent.error().code),
                                              sent.error().server_reply.code);

            continue;
        }

        if (refused_at < envelope.recipients.size())
        {
            result = D_TESTS_NET_CHECK(
                         (sent->recipients[refused_at].code / 100u == 5u) &&
                         (sent->deliveries[refused_at].code == 0u),
                         "the unknown mailbox is refused at RCPT") && result;
        }

        if (full_at < envelope.recipients.size())
        {
            const unsigned int last = sent->deliveries[full_at].code;

            result = D_TESTS_NET_CHECK(
                         (sent->recipients[full_at].code / 100u == 2u) &&
                         ( (last / 100u == 4u) ||
                           (last / 100u == 5u) ),
                         "the full mailbox is refused after the data, "
                         "alone") && result;
        }
    }

    return result;
}

/*
tests_lmtp_live_spec
  The program as DTest runs it: one block, of the one test.
*/
const struct dj_test_module_spec*
tests_lmtp_live_spec()
{
    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_lmtp_live,
                    "a real server")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "lmtp_live",
          "one session to each transport the environment names",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "cpp_net_lmtp_live",
        "net/lmtp/lmtp.hpp against a real LMTP server",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0])
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_INTERNAL_NET_HAS_INT64
