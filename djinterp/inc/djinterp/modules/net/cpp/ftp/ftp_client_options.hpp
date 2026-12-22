/*******************************************************************************
* djinterp [net]                                          ftp_client_options.hpp
*
* How a C++ FTP client logs in, secures and moves data.
*   The options of ftp_client.hpp's clients, in a header of their own, the C++
* twin of ftp_options.h: DOptions, whose setters chain over dj_ftp_options and
* its defaults, and the scoped enums its setters take, DSecurity, DProtection
* and DDataMode, with their conversions to and from C. ftp_client.hpp includes
* this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/ftp/ftp_client_options.hpp"
*     djinterp::net::ftp::DOptions o;
*     o.user("app").password(secret)
*      .security(djinterp::net::ftp::DSecurity::explicit_tls);
*   then hand them to ftp_client.hpp's DClient.
*
* OPTIONS
* -------
*   DOptions: user, password and account, security and require_security,
* protection and clear_control, data_mode and ignore_pasv_address, verify_peer
* and verify_host, use_utf8, and the three timeouts.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. d_ftp_options_init's defaults are
* where DOptions starts.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/ftp/ftp_client_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Security
         1.  DSecurity
         2.  DProtection
         3.  Conversions
    2.  Data connections
         1.  DDataMode
         2.  Conversions
2.  OPTIONS
    -------
    1.  Builder
         1.  DOptions
*/

#ifndef DJINTERP_NET_FTP_CLIENT_OPTIONS_HPP
#define DJINTERP_NET_FTP_CLIENT_OPTIONS_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../../c/ftp/ftp_options.h"     // dj_ftp_options, dj_ftp_data_mode
#include "../../c/ftp/ftp_security.h"    // dj_ftp_security, dj_ftp_protection
#include "../../c/ftp/ftp_transfer.h"    // D_FTP_TYPE_*
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // uint32_t


namespace djinterp
{
namespace net
{
namespace ftp
{


//==============================================================================
// 1.  VOCABULARY
//==============================================================================
// each enumeration is scoped in a struct at every level (decision 3.4): the
// enumerators are spelled type::enumerator, the type is type::value, and
// each value is its C counterpart's.

// 1.1    Security
//------------------------------------------------------------------------------
// 1.1.1
// DSecurity
//   enum: TLS on the control connection: none, explicit (AUTH TLS after the
// greeting), or implicit (from the first byte, port 990 by default).
struct DSecurity
{
    enum value
    {
        none         = D_FTP_SECURITY_NONE,
        explicit_tls = D_FTP_SECURITY_EXPLICIT,
        implicit_tls = D_FTP_SECURITY_IMPLICIT
    };
};

// 1.1.2
// DProtection
//   enum: the PROT level asked for data connections under TLS. Only clear
// and private_ mean anything to TLS (RFC 4217 section 9); `private` being a
// keyword, the last takes a trailing underscore.
struct DProtection
{
    enum value
    {
        clear        = D_FTP_PROTECTION_CLEAR,
        safe         = D_FTP_PROTECTION_SAFE,
        confidential = D_FTP_PROTECTION_CONFIDENTIAL,
        private_     = D_FTP_PROTECTION_PRIVATE
    };
};

// 1.1.3
// Conversions
//   to_c and from_c for security and protection.
/**
 * @brief A security mode under its C name.
 *
 * @param[in] _security  the mode.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
inline
::dj_ftp_security
to_c(
    DSecurity::value _security
) D_NOEXCEPT
{
    return static_cast< ::dj_ftp_security>(static_cast<int>(_security));
}

/**
 * @brief A C security mode under its C++ name.
 *
 * @param[in] _security  the mode.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
inline
DSecurity::value
from_c(
    ::dj_ftp_security _security
) D_NOEXCEPT
{
    return static_cast<DSecurity::value>(_security);
}

/**
 * @brief A protection level under its C name.
 *
 * @param[in] _protection  the level.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
inline
::dj_ftp_protection
to_c(
    DProtection::value _protection
) D_NOEXCEPT
{
    return static_cast< ::dj_ftp_protection>(static_cast<int>(_protection));
}

/**
 * @brief A C protection level under its C++ name.
 *
 * @param[in] _protection  the level.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
inline
DProtection::value
from_c(
    ::dj_ftp_protection _protection
) D_NOEXCEPT
{
    return static_cast<DProtection::value>(_protection);
}

// 1.2    Data connections
//------------------------------------------------------------------------------
// 1.2.1
// DDataMode
//   enum: how data connections are made: passive, the client connecting, or
// active, the server connecting back; extended (EPSV, EPRT) or classic
// (PASV, PORT); and the automatic modes, which try extended first.
struct DDataMode
{
    enum value
    {
        passive_auto     = D_FTP_DATA_PASSIVE_AUTO,
        passive          = D_FTP_DATA_PASSIVE,
        extended_passive = D_FTP_DATA_EXTENDED_PASSIVE,
        active_auto      = D_FTP_DATA_ACTIVE_AUTO,
        active           = D_FTP_DATA_ACTIVE,
        extended_active  = D_FTP_DATA_EXTENDED_ACTIVE
    };
};

// 1.2.2
// Conversions
//   to_c and from_c for DDataMode.
/**
 * @brief A data mode under its C name.
 *
 * @param[in] _mode  the mode.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
inline
::dj_ftp_data_mode
to_c(
    DDataMode::value _mode
) D_NOEXCEPT
{
    return static_cast< ::dj_ftp_data_mode>(static_cast<int>(_mode));
}

/**
 * @brief A C data mode under its C++ name.
 *
 * @param[in] _mode  the mode.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
inline
DDataMode::value
from_c(
    ::dj_ftp_data_mode _mode
) D_NOEXCEPT
{
    return static_cast<DDataMode::value>(_mode);
}


//==============================================================================
// 2.  OPTIONS
//==============================================================================

// 2.1    Builder
//------------------------------------------------------------------------------
// 2.1.1
// DOptions
//   class: a client's settings, built fluently over dj_ftp_options, whose
// defaults it starts from: anonymous, plain, passive, binary, peer and host
// verified. The strings are borrowed, not copied: each must outlive every
// client made from these options.
class DOptions
{
public:
    /**
     * @brief Makes the kernel's default options.
     */
    DOptions() D_NOEXCEPT
    {
        ::d_ftp_options_init(&m_options);
    }

    /**
     * @brief Copies the kernel's options.
     *
     * @param[in] _options  the options.
     */
    explicit
    DOptions(
        const ::dj_ftp_options& _options
    ) D_NOEXCEPT
        : m_options(_options)
    {}

    /**
     * @brief Sets the login name.
     *
     * @param[in] _user  the name, borrowed; NULL logs in as "anonymous".
     * @return *this, for chaining.
     */
    DOptions& user(
        const char* _user
    ) D_NOEXCEPT
    {
        m_options.user = _user;

        return *this;
    }

    /**
     * @brief Sets the password.
     *
     * @param[in] _password  the password, borrowed; NULL sends "anonymous@".
     * @return *this, for chaining.
     */
    DOptions& password(
        const char* _password
    ) D_NOEXCEPT
    {
        m_options.password = _password;

        return *this;
    }

    /**
     * @brief Sets the ACCT a server may ask for with 332.
     *
     * @param[in] _account  the account, borrowed.
     * @return *this, for chaining.
     */
    DOptions& account(
        const char* _account
    ) D_NOEXCEPT
    {
        m_options.account = _account;

        return *this;
    }

    /**
     * @brief Sets TLS on the control connection.
     *
     * @param[in] _security  the security mode.
     * @return *this, for chaining.
     */
    DOptions& security(
        ftp::DSecurity::value _security
    ) D_NOEXCEPT
    {
        m_options.security = to_c(_security);

        return *this;
    }

    /**
     * @brief Sets whether security is required: no fallback to plaintext, ever.
     *
     * @param[in] _require  true to require it.
     * @return *this, for chaining.
     */
    DOptions& require_security(
        bool _require
    ) D_NOEXCEPT
    {
        m_options.require_security = _require;

        return *this;
    }

    /**
     * @brief Sets the PROT level asked for data under TLS.
     *
     * @param[in] _protection  the level.
     * @return *this, for chaining.
     */
    DOptions& protection(
        ftp::DProtection::value _protection
    ) D_NOEXCEPT
    {
        m_options.data_protection = to_c(_protection);

        return *this;
    }

    /**
     * @brief Sets whether CCC follows the login, for servers behind NAT.
     *
     * @param[in] _clear  true to clear the control connection.
     * @return *this, for chaining.
     */
    DOptions& clear_control(
        bool _clear
    ) D_NOEXCEPT
    {
        m_options.clear_control = _clear;

        return *this;
    }

    /**
     * @brief Sets how data connections are made.
     *
     * @param[in] _mode  the mode.
     * @return *this, for chaining.
     */
    DOptions& data_mode(
        ftp::DDataMode::value _mode
    ) D_NOEXCEPT
    {
        m_options.data_mode = to_c(_mode);

        return *this;
    }

    /**
     * @brief Asks for TYPE I: bytes as they are.
     *
     * @return *this, for chaining.
     */
    DOptions& binary() D_NOEXCEPT
    {
        m_options.type.data_type = D_FTP_TYPE_IMAGE;

        return *this;
    }

    /**
     * @brief Asks for TYPE A: line ends converted to and from CR LF.
     *
     * @return *this, for chaining.
     */
    DOptions& ascii() D_NOEXCEPT
    {
        m_options.type.data_type = D_FTP_TYPE_ASCII;

        return *this;
    }

    /**
     * @brief Sets whether PASV's address is ignored, the data connected to the
     *        control connection's peer.
     *
     * @param[in] _ignore  true to ignore it.
     * @return *this, for chaining.
     */
    DOptions& ignore_pasv_address(
        bool _ignore
    ) D_NOEXCEPT
    {
        m_options.ignore_pasv_address = _ignore;

        return *this;
    }

    /**
     * @brief Sets whether the server's certificate is checked.
     *
     * @param[in] _verify  true to check it.
     * @return *this, for chaining.
     */
    DOptions& verify_peer(
        bool _verify
    ) D_NOEXCEPT
    {
        m_options.verify_peer = _verify;

        return *this;
    }

    /**
     * @brief Sets whether the certificate must name the host.
     *
     * @param[in] _verify  true to check the name.
     * @return *this, for chaining.
     */
    DOptions& verify_host(
        bool _verify
    ) D_NOEXCEPT
    {
        m_options.verify_host = _verify;

        return *this;
    }

    /**
     * @brief Sets whether OPTS UTF8 ON is sent where the server offers it.
     *
     * @param[in] _use  true to send it.
     * @return *this, for chaining.
     */
    DOptions& use_utf8(
        bool _use
    ) D_NOEXCEPT
    {
        m_options.use_utf8 = _use;

        return *this;
    }

    /**
     * @brief Sets the time each connection attempt may take.
     *
     * @param[in] _milliseconds  the time, in milliseconds; 0 for no limit.
     * @return *this, for chaining.
     */
    DOptions& connect_timeout(
        uint32_t _milliseconds
    ) D_NOEXCEPT
    {
        m_options.connect_timeout_ms = _milliseconds;

        return *this;
    }

    /**
     * @brief Sets the time to wait for a reply.
     *
     * @param[in] _milliseconds  the time, in milliseconds; 0 for no limit.
     * @return *this, for chaining.
     */
    DOptions& response_timeout(
        uint32_t _milliseconds
    ) D_NOEXCEPT
    {
        m_options.response_timeout_ms = _milliseconds;

        return *this;
    }

    /**
     * @brief Sets the time a transfer may stall.
     *
     * @param[in] _milliseconds  the time, in milliseconds; 0 for no limit.
     * @return *this, for chaining.
     */
    DOptions& idle_timeout(
        uint32_t _milliseconds
    ) D_NOEXCEPT
    {
        m_options.idle_timeout_ms = _milliseconds;

        return *this;
    }

    /**
     * @brief The dj_ftp_options beneath, for what has no member here.
     *
     * @return the C options.
     */
    ::dj_ftp_options& c_options() D_NOEXCEPT
    {
        return m_options;
    }

    /**
     * @brief The dj_ftp_options beneath, read-only.
     *
     * @return the C options.
     */
    const ::dj_ftp_options& c_options() const D_NOEXCEPT
    {
        return m_options;
    }

private:
    ::dj_ftp_options m_options;
};

}  // namespace ftp
}  // namespace net
}  // namespace djinterp


#endif  // DJINTERP_NET_FTP_CLIENT_OPTIONS_HPP
