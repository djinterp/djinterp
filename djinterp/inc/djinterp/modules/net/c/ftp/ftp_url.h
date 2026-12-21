/*******************************************************************************
* djinterp [net]                                                       ftp_url.h
*
* FTP URLs (RFC 1738, RFC 3986): ftp://, ftps://, and ftpes://.
*   Splits a URL into scheme, credentials, host, port, path, and ;type= code
* without decoding it, and percent-decodes and -encodes its parts, refusing
* bytes that would truncate a name or inject a command. Hosts, ports, and
* percent-encoding are net_url.h's; the rest is FTP's own.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_url.h"
*     struct dj_ftp_url u;
*     if (d_ftp_url_parse(text, length, &u) == D_FTP_OK)
*         port = d_ftp_url_port(&u);
*   The parts are left encoded; d_ftp_percent_decode decodes one, refusing bytes
* that would truncate a name or inject a command.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/ftp/ftp_url.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  URLs
         1.  dj_ftp_scheme
         2.  dj_ftp_url
2.  URLS
    ----
    1.  Schemes
    2.  Parsing
    3.  Percent-encoding
*/

#ifndef DJINTERP_C_NET_FTP_URL_H
#define DJINTERP_C_NET_FTP_URL_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"          // framework root
#include "../../../../c/util/sink_common.h"  // dj_pack_text
#include "./ftp_common.h"                    // dj_ftp_error, dj_ftp_buffer
#include "./ftp_security.h"                  // dj_ftp_security
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint16_t


// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in ftp_url.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    URLs
//------------------------------------------------------------------------------
// 1.1.1
// dj_ftp_scheme
//   enum: the URL schemes that name an FTP resource.
enum dj_ftp_scheme
{
    D_FTP_SCHEME_NONE = 0,  // not an FTP URL
    D_FTP_SCHEME_FTP,       // ftp://: plain FTP (RFC 1738)
    D_FTP_SCHEME_FTPS,      // ftps://: implicit TLS on port 990
    D_FTP_SCHEME_FTPES      // ftpes://: explicit TLS, a client convention
};

// 1.1.2
// dj_ftp_url
//   struct: a parsed ftp:// URL. Every span points into the parsed text and
// is still percent-encoded; decode it with d_ftp_percent_decode() before use.
struct dj_ftp_url
{
    enum dj_ftp_scheme  scheme;        // the scheme
    struct dj_pack_text user;          // user name, if has_user
    struct dj_pack_text password;      // password, if has_password
    struct dj_pack_text host;          // host; an IPv6 literal's brackets go
    struct dj_pack_text path;          // path after the authority's '/'
    uint16_t            port;          // explicit port, if has_port
    char                type_code;     // ';type=' code: 'a', 'i', 'd', or 0
    bool                has_user;      // a user name was given, maybe empty
    bool                has_password;  // a ':' followed the user name
    bool                has_port;      // an explicit port was given
    bool                ipv6_literal;  // the host was written in brackets
};


//==============================================================================
// 2.  URLS
//==============================================================================

// 2.1    Schemes
//------------------------------------------------------------------------------
// the port a scheme implies (990 for ftps, 21 otherwise, 0 for none), and the
// control-connection security it asks for.
/**
 * @brief Gives the port a scheme implies.
 *
 * @param[in] _scheme  the scheme.
 * @return 990 for ftps, 21 for ftp and ftpes, 0 for a value outside the enum.
 */
uint16_t
d_ftp_scheme_default_port(
    enum dj_ftp_scheme _scheme
);

/**
 * @brief Gives the control connection's security a scheme asks for.
 *
 * @param[in] _scheme  the scheme.
 * @return implicit TLS for ftps, explicit for ftpes, none otherwise; options
 *         may still ask for explicit TLS.
 */
enum dj_ftp_security
d_ftp_scheme_security(
    enum dj_ftp_scheme _scheme
);

// 2.2    Parsing
//------------------------------------------------------------------------------
/**
 * @brief Parses an ftp://, ftps://, or ftpes:// URL (RFC 1738 3.2).
 *
 * The form is scheme://[user[:password]@]host[:port][/path][;type=X], where
 * X is a, i, or d. The credentials end at the authority's last '@'; the host
 * and port are read by net_url.h's RFC 3986 authority parser, so a host is a
 * registered name, an IPv4 address, or a bracketed IPv6 literal (a zone
 * written "%25", as RFC 6874 has it). Control characters and spaces are
 * refused anywhere, since they must be percent-encoded.
 *
 * @param[in]  _text   the URL.
 * @param[in]  _length its length in bytes.
 * @param[out] _out    the parts, as encoded spans into `_text`.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, D_FTP_ERROR_MALFORMED, or
 *         D_FTP_ERROR_UNSUPPORTED for another scheme.
 */
enum dj_ftp_error
d_ftp_url_parse(
    const char*        _text,
    size_t             _length,
    struct dj_ftp_url* _out
);

/**
 * @brief Returns a URL's explicit port, or its scheme's default.
 *
 * @param[in] _url the parsed URL.
 * @return the port; 0 for a NULL `_url`.
 */
uint16_t
d_ftp_url_port(
    const struct dj_ftp_url* _url
);

// 2.3    Percent-encoding
//------------------------------------------------------------------------------
/**
 * @brief Appends the percent-decoded form of a URL part, as net_url.h's
 *        d_net_url_decode() decodes it.
 *
 * A NUL, CR, or LF in the decoded text is refused, escaped or not: in a path
 * it would truncate the name or inject a command into the control
 * connection. A malformed escape is reported as such even where the text
 * would not have fit.
 *
 * @param[in]     _text   the encoded text.
 * @param[in]     _length its length in bytes.
 * @param[in,out] _out    the buffer to append to; unchanged unless the call
 *                        succeeds.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, D_FTP_ERROR_MALFORMED for
 *         a bad escape or a forbidden byte, or D_FTP_ERROR_BUFFER_TOO_SMALL.
 */
enum dj_ftp_error
d_ftp_percent_decode(
    const char*           _text,
    size_t                _length,
    struct dj_ftp_buffer* _out
);

/**
 * @brief Appends the percent-encoded form of a URL part, escaping all but
 *        RFC 3986's unreserved characters, as net_url.h's d_net_url_encode()
 *        does for D_NET_URL_PART_COMPONENT.
 *
 * @param[in]     _text         the raw text.
 * @param[in]     _length       its length in bytes.
 * @param[in]     _keep_slashes true to leave '/' unescaped, for paths.
 * @param[in,out] _out          the buffer to append to.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, or
 *         D_FTP_ERROR_BUFFER_TOO_SMALL.
 */
enum dj_ftp_error
d_ftp_percent_encode(
    const char*           _text,
    size_t                _length,
    bool                  _keep_slashes,
    struct dj_ftp_buffer* _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_FTP_URL_H
