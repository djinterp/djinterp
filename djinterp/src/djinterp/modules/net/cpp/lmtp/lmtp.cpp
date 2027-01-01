/*******************************************************************************
* djinterp [net]                                                        lmtp.cpp
*
* djinterp LMTP - C++ facade implementation.
*   Each opening copies its options with LMTP's dialect set, whatever the
* caller left in them, so the SMTP face beneath only ever opens LMTP
* sessions; the rest is the SMTP face's own. Empty where the header is:
* without a 64-bit integer type.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/net/cpp/lmtp/lmtp.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/net/cpp/lmtp/lmtp.hpp"  // corresponding header

// the header's 64-bit floor
#if (D_INTERNAL_NET_HAS_INT64 == 1)

// std
#include <memory>  // std::unique_ptr
// re_std
#include "../../../../../../inc/re_std/cpp/expected/unexpected.hpp"  // re_std::unexpected
#include "../../../../../../inc/re_std/cpp/string_view/string_view_typedefs.hpp"  // re_std::string_view


NS_DJINTERP
NS_NET
D_NAMESPACE(lmtp)

NS_INTERNAL

    /**
     * @brief A copy of SMTP's options of any kind, in LMTP's dialect.
     *
     * @param[in] _options  the options to copy.
     * @return the copy, its dialect LMTP.
     */
    template<typename Options>
    static
    Options
    held(
    const Options& _options
)
    {
        Options copy(_options);

        copy.dialect = smtp::DDialect::lmtp;

        return copy;
    }

NS_END  // internal

/*
DClient::DClient
  A closed client: SMTP's.
*/
DClient::DClient() D_NOEXCEPT
    : smtp::DClient()
{}

#if (D_MOVE_ENABLED == 1)
/*
DClient::DClient
  SMTP's move: takes the other's session, leaving it closed.
*/
DClient::DClient(
    DClient&& _other
) D_NOEXCEPT
    : smtp::DClient(static_cast<smtp::DClient&&>(_other))
{}

/*
DClient::operator=
  SMTP's move assignment.
*/
DClient&
DClient::operator=(
    DClient&& _other
) D_NOEXCEPT
{
    smtp::DClient::operator=(static_cast<smtp::DClient&&>(_other));

    return *this;
}
#endif  // D_MOVE_ENABLED

/*
DClient::open
  SMTP's open, with a copy of the options in LMTP's dialect.
*/
DVoidResult
DClient::open(
    const DClientOptions& _options
)
{
    return smtp::DClient::open(internal::held<smtp::DClientOptions>(_options));
}

/*
DClient::open
  SMTP's open over `_connection`, with a copy of the options in LMTP's dialect.
*/
DVoidResult
DClient::open(
    net::DConnection*     _connection,
    const DAttachOptions& _options
)
{
    return smtp::DClient::open(_connection,
                               internal::held<smtp::DAttachOptions>(_options));
}

#if (D_MOVE_ENABLED == 1)
/*
DClient::connect
  Opens a client, and moves it into the result; a failure is the open's.
*/
DResult<DClient>
DClient::connect(
    const DClientOptions& _options
)
{
    DClient           opened;
    const DVoidResult outcome = opened.open(_options);

    // the failure, or the open client
    if (!outcome.has_value())
    {
        return ::re_std::unexpected<DFailure>(outcome.error());
    }

    return DResult<DClient>(static_cast<DClient&&>(opened));
}

/*
DClient::attach
  Opens a client over `_connection`, which it takes, and moves it into the
result; a failure is the open's.
*/
DResult<DClient>
DClient::attach(
    std::unique_ptr<net::DConnection> _connection,
    const DAttachOptions&             _options
)
{
    DClient           opened;
    const DVoidResult outcome = opened.open(_connection.release(),
                                            _options);

    // the failure, or the open client
    if (!outcome.has_value())
    {
        return ::re_std::unexpected<DFailure>(outcome.error());
    }

    return DResult<DClient>(static_cast<DClient&&>(opened));
}
#endif  // D_MOVE_ENABLED

/*
send
  SMTP's send, with a copy of the options in LMTP's dialect.
*/
DReportResult
send(
    const DClientOptions& _options,
    const DCredentials&   _credentials,
    const DEnvelope&      _envelope,
    re_std::string_view   _message
)
{
    return smtp::send(internal::held<smtp::DClientOptions>(_options),
                      _credentials,
                      _envelope,
                      _message);
}

/*
DServer::DServer
  SMTP's server, with a copy of the options in LMTP's dialect.
*/
DServer::DServer(
    const DServerOptions& _options,
    const DServerHandler& _handler
)
    : smtp::DServer(internal::held<smtp::DServerOptions>(_options),
                    _handler)
{}

NS_END  // lmtp
NS_END  // net
NS_END  // djinterp


#endif  // D_INTERNAL_NET_HAS_INT64
