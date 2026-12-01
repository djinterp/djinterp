/*******************************************************************************
* djinterp [cpp][net]                                        lmtp_live_tests.cpp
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
* path:      /tests/djinterp/cpp/modules/net/lmtp/lmtp_live_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.27
*                                                            revised: 2026.11.27
*******************************************************************************/
#include "./lmtp_live_tests.hpp"  // corresponding header


#if (D_INTERNAL_NET_HAS_INT64 == 1)

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::printf
#include <cstdlib>  // std::free, std::getenv, std::strtoul
#include <string>   // std::string
#include <vector>   // std::vector


NS_DJINTERP
NS_TESTING

namespace lmtp = ::djinterp::net::lmtp;

NS_INTERNAL

    // tally
    //   struct: checks run and failed.
    struct tally
    {
        tally()
            : checks(0u),
              failures(0u)
        {}

        std::size_t checks;
        std::size_t failures;
    };

    // counts
    //   function: the program's tally.
    static
    tally& counts() D_NOEXCEPT
    {
        static tally instance;

        return instance;
    }

    // check
    //   function: records one check, printing it if it failed.
    static
    bool check(
        bool        _condition,
        const char* _message
    ) D_NOEXCEPT
    {
        counts().checks += 1u;

        // only failures are worth a line
        if (!_condition)
        {
            counts().failures += 1u;
            std::printf("    FAIL %s\n",
                        _message);
        }

        return _condition;
    }

    // setting
    //   function: an environment variable's value, or empty; MSVC's
    // runtime is asked through _dupenv_s, which /sdl accepts.
    static
    std::string setting(
        const char* _name
    )
    {
#if defined(_MSC_VER)
        char*       value  = D_NULLPTR;
        std::size_t length = 0u;
        std::string result;

        // a copy of the value, freed here
        if ( (::_dupenv_s(&value,
                          &length,
                          _name) == 0) &&
             (value) )
        {
            result = value;
        }

        std::free(value);

        return result;
#else
        const char* const value = std::getenv(_name);

        return (value) ? std::string(value)
                       : std::string();
#endif  // _MSC_VER
    }

NS_END  // internal


/*
tests_lmtp_live
  Tests the following, against each server the environment names:
  - an LMTP session to a real server: the mailbox that takes mail is
    delivered to; one unknown is refused at RCPT; one full is refused
    after the data, while the first is delivered
*/
bool tests_lmtp_live()
{
    const std::string accepts = internal::setting("DJINTERP_TEST_LMTP_ACCEPTS");
    const std::string refuses = internal::setting("DJINTERP_TEST_LMTP_REFUSES");
    const std::string full    = internal::setting("DJINTERP_TEST_LMTP_FULL");
    const std::string path    = internal::setting("DJINTERP_TEST_LMTP_SOCKET");
    const std::string host    = internal::setting("DJINTERP_TEST_LMTP_HOST");
    const std::string port    = internal::setting("DJINTERP_TEST_LMTP_PORT");
    std::vector<lmtp::client_options> servers;

    // a socket, and a host and port, each a server to try
    if (!path.empty())
    {
        lmtp::client_options options;

        options.host  = path;
        options.local = true;
        servers.push_back(options);
    }

    if ( (!host.empty()) &&
         (!port.empty()) )
    {
        lmtp::client_options options;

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
        return internal::check(false,
                               "DJINTERP_TEST_LMTP_ACCEPTS, and "
                               "DJINTERP_TEST_LMTP_SOCKET or _HOST and _PORT, "
                               "name a server");
    }

    lmtp::envelope envelope;

    envelope.sender = "djinterp-tests@example.org";
    envelope.recipients.push_back(accepts);

    const std::size_t refused_at = (refuses.empty())
                                       ? 3u
                                       : envelope.recipients.size();

    if (!refuses.empty())
    {
        envelope.recipients.push_back(refuses);
    }

    const std::size_t full_at = (full.empty())
                                    ? 3u
                                    : envelope.recipients.size();

    if (!full.empty())
    {
        envelope.recipients.push_back(full);
    }

    bool result = true;

    // one session to each server named
    for (std::size_t i = 0u; i < servers.size(); ++i)
    {
        const lmtp::report_result sent =
            lmtp::send(servers[i],
                       lmtp::credentials(),
                       envelope,
                       "From: djinterp-tests@example.org\r\n"
                       "Subject: djinterp's C++ LMTP test\r\n\r\n"
                       "Delivered by cpp_net_lmtp_tests.\r\n");

        result = internal::check( (sent.has_value())                    &&
                                  (sent->deliveries[0].code / 100u == 2u),
                                  "the mailbox that takes mail took it") &&
                 result;

        // the rest needs the report
        if (!sent.has_value())
        {
            std::printf("    live: failure %d, reply %u\n",
                        static_cast<int>(sent.error().code),
                        sent.error().server_reply.code);

            continue;
        }

        if (refused_at < envelope.recipients.size())
        {
            result = internal::check(
                         (sent->recipients[refused_at].code / 100u == 5u) &&
                         (sent->deliveries[refused_at].code == 0u),
                         "the unknown mailbox is refused at RCPT") && result;
        }

        if (full_at < envelope.recipients.size())
        {
            const unsigned int last = sent->deliveries[full_at].code;

            result = internal::check(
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
tests_lmtp_live_run_all
  Runs the test, reporting it, and the tally.
*/
bool tests_lmtp_live_run_all()
{
    const bool passed = tests_lmtp_live();

    std::printf("  [%s] a real server\n",
                (passed) ? "PASS" : "FAIL");
    std::printf("%lu/%lu checks\n",
                static_cast<unsigned long>(internal::counts().checks -
                                           internal::counts().failures),
                static_cast<unsigned long>(internal::counts().checks));

    return passed;
}

NS_END  // testing
NS_END  // djinterp

#endif  // D_INTERNAL_NET_HAS_INT64
