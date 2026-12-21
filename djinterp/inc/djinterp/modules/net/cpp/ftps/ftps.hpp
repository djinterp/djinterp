/*******************************************************************************
* djinterp [net]                                                        ftps.hpp
*
* The C++ interface to the FTPS client.
*   A zero-cost view of ftps.h: `client` holds a dj_ftps_client, and its
* session's members are ftp::internal::DClientBase's, the plain client's,
* over the FTP client inside it; it adds what TLS has: the context it is
* made with, a kernel configuration from the options, and the kernel's
* status for a failure. The options, errors and callbacks are ftp's
* (ftp_client.hpp).
*   C++98 is the floor; C++11 only adds: copying is deleted rather than
* hidden, and the members are noexcept. Errors are values, never
* exceptions.
*
* HOW TO USE
* ----------
*     ftp::DOptions o;
*     o.security(ftp::DSecurity::explicit_tls);
*     dj_tls_config c;
*     ftps::DClient::tls_config(o, c);
*     dj_tls_context ctx;
*     d_tls_context_init(&ctx, engine, &c);
*     ftps::DClient client(o, &ctx);
*     client.connect("ftp.example.com", 0);
*     client.login();
*     ...
*     client.quit();
*
* OPTIONS
* -------
*   ftp::DOptions's: security, require_security, protection, verify_peer and
* verify_host are the ones TLS honours.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. ftps.h's. Where
* D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it compiles to
* nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error (decision 101 of
* the register).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/ftps/ftps.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CLIENT
    ------
    1.  Sessions
         1.  DClient
*/

#ifndef DJINTERP_NET_FTPS_HPP
#define DJINTERP_NET_FTPS_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../ftp/ftp_client.hpp"  // ftp::DOptions, ftp::internal::DClientBase
#include "../../c/ftp/ftp_client.h"      // dj_ftp_client
#include "../../c/ftps/ftps.h"           // the C client
#include "../../c/net_common.h"          // D_INTERNAL_NET_HAS_INT64
#include "../../c/tls/tls.h"             // dj_tls_context, dj_tls_error
#include "../../config/c/cfg_net.h"      // D_INTERNAL_NET_REQUIRE_BACKENDS

// 64-bit floor: as ftp_client.hpp's.
#if (D_INTERNAL_NET_HAS_INT64 == 1)


namespace djinterp
{
namespace net
{
namespace ftps
{


//==============================================================================
// 1.  CLIENT
//==============================================================================

// 1.1    Sessions
//------------------------------------------------------------------------------
// 1.1.1
// DClient
//   class: an FTPS session, its members ftp::internal::DClientBase's; the
// destructor closes whatever is open, sending nothing. The C client holds
// pointers into itself, so a client can be neither copied nor moved: hold
// it where it is made, or on the heap.
class DClient : public ftp::internal::DClientBase<DClient>
{
public:
    /**
     * @brief Makes a closed client, with the default options and no TLS
     *        context.
     */
    DClient() D_NOEXCEPT
    {
        ::d_ftps_client_init(&m_client,
                             NULL,
                             NULL);
    }

    /**
     * @brief Makes a closed client with the options and, for FTPS, a TLS
     *        context.
     *
     * @param[in] _options  the options, copied.
     * @param[in] _tls      the TLS context, a client's, borrowed for the
     *                      client's lifetime; NULL for plain FTP.
     */
    explicit
    DClient(
        const ftp::DOptions&          _options,
        const ::dj_tls_context* const _tls = NULL
    ) D_NOEXCEPT
    {
        ::d_ftps_client_init(&m_client,
                             &_options.c_options(),
                             _tls);
    }

    /**
     * @brief Closes the connection, if one is open.
     */
    ~DClient()
    {
        ::d_ftp_client_close(&m_client.ftp);
    }

    /**
     * @brief Fills a TLS configuration from the options, as the client would
     *        make one.
     *
     * @param[in]  _options  the options.
     * @param[out] _config   receives the configuration.
     */
    static
    void tls_config(
        const ftp::DOptions& _options,
        ::dj_tls_config&     _config
    ) D_NOEXCEPT
    {
        ::d_ftps_client_tls_config(&_options.c_options(),
                                   &_config);

        return;
    }

    /**
     * @brief The TLS kernel's status for the last ERROR_TLS.
     *
     * @return the dj_tls_error the last ERROR_TLS came with; D_TLS_OK before
     *         any.
     */
    ::dj_tls_error tls_status() const D_NOEXCEPT
    {
        return ::d_ftps_client_tls_status(&m_client);
    }

    /**
     * @brief The dj_ftp_client beneath, for what has no member here.
     *
     * @return the C client, valid as long as this one.
     */
    ::dj_ftp_client& c_client() D_NOEXCEPT
    {
        return m_client.ftp;
    }

    /**
     * @brief The dj_ftp_client beneath, read-only.
     *
     * @return the C client, valid as long as this one.
     */
    const ::dj_ftp_client& c_client() const D_NOEXCEPT
    {
        return m_client.ftp;
    }

    /**
     * @brief The dj_ftps_client beneath.
     *
     * @return the C FTPS client, valid as long as this one.
     */
    ::dj_ftps_client& c_ftps_client() D_NOEXCEPT
    {
        return m_client;
    }

    /**
     * @brief The dj_ftps_client beneath, read-only.
     *
     * @return the C FTPS client, valid as long as this one.
     */
    const ::dj_ftps_client& c_ftps_client() const D_NOEXCEPT
    {
        return m_client;
    }

private:
    D_DELETED_FN(DClient(const DClient&))
    D_DELETED_FN(DClient& operator=(const DClient&))

    ::dj_ftps_client m_client;
};

}  // namespace ftps
}  // namespace net
}  // namespace djinterp

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "ftps.hpp: no 64-bit integer type (D_INTERNAL_NET_HAS_INT64)"
#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_NET_FTPS_HPP
