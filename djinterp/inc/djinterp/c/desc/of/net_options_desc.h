/*******************************************************************************
* djinterp [desc]                                             net_options_desc.h
*
*   desc's describers of net's protocols' options: an SMTP client's options
* and its attach options, an IMAP client's options, an FTP client's options
* and curl's transfer options, each a struct dj_desc_type, so
* d_desc_units_say writes it in prose and d_desc_facts as facts. They are
* desc's, in djinterp_c_desc_of beside net's common describers (net_desc.h),
* under a knob of their own (ruled 2026.12.23): net includes nothing of
* desc, and a program that describes none of these links none of this.
*   Each describer reads the record's fields and calls none of net's
* functions, so the library needs net's protocol headers and none of their
* units or backends. A secret is shown as D_CFG_DESC_OF_NET_SECRETS says, as
* a URL's password is (ruled 2026.12.23): IMAP's password and OAuth token and
* FTP's password show only whether each is set at 0 and 1, and their value
* at 2; a user, FTP's account and IMAP's authorization identity show at
* every setting; curl's proxy shows its host and user at every setting, its
* whole text with the password masked at 1, and in full at 2. The fields
* each describer reads are recorded beside it (section 2), and the layout
* rows check the records against the types and the library's build against
* the caller's (desc_of.h).
*
* HOW TO USE
* ----------
*   d_desc_units_say(D_DESC_OF(dj_imap_options), &options, ring, layers, 0,
* put, context) writes an IMAP client's options in prose: "an IMAP connection
* to imap.example, with port 993, implicit TLS, user ann and a password";
* d_desc_facts(D_DESC_OF(dj_ftp_options), &options, sink) gives an FTP
* client's options as facts, as a log record's might.
*
* OPTIONS
* -------
*   desc's own: desc.ring, desc.layers and the rest; desc.imap_options.ring
* and its kin, once d_desc_declare has declared the type.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF, D_CFG_DESC_OF_NET, D_CFG_DESC_OF_NET_OPTIONS and
* D_CFG_DESC_OF_NET_SECRETS (cfg_desc_of.h); desc's knobs.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/of/net_options_desc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DESCRIPTIONS
    ------------
    1.  Mail
         1.  dj_desc_type_dj_smtp_client_options
         2.  dj_desc_type_dj_smtp_client_attach_options
         3.  dj_desc_type_dj_imap_options
    2.  Files and transfers
         1.  dj_desc_type_dj_ftp_options
         2.  dj_desc_type_dj_curl_options
2.  RECORDS
    -------
3.  LAYOUT
    ------
*/

#ifndef DJINTERP_C_DESC_OF_NET_OPTIONS_DESC_H
#define DJINTERP_C_DESC_OF_NET_OPTIONS_DESC_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
// djinterp
#include "./desc_of.h"                                        // layout, knobs
#include "../../../modules/net/c/smtp/smtp_client_options.h"  // SMTP
#include "../../../modules/net/c/imap/imap.h"                 // IMAP
#include "../../../modules/net/c/ftp/ftp_options.h"           // FTP
#include "../../../modules/net/c/curl/curl_options.h"         // curl
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


// D_INTERNAL_DESC_OF_NET_IMAP
//   constant: 1 where the IMAP client's options are described: these
// describers are built, and net's IMAP options are, which need a 64-bit
// integer (net_common.h); else 0.
#if ( (D_INTERNAL_DESC_OF_NET_OPTIONS) &&                                      \
      (D_INTERNAL_NET_HAS_INT64 == 1) )
    #define D_INTERNAL_DESC_OF_NET_IMAP 1
#else
    #define D_INTERNAL_DESC_OF_NET_IMAP 0
#endif

D_EXTERN_C_BEGIN

#if D_INTERNAL_DESC_OF_NET_OPTIONS


//==============================================================================
// 1.  DESCRIPTIONS
//==============================================================================

// 1.1    Mail
//------------------------------------------------------------------------------
// 1.1.1
// dj_desc_type_dj_smtp_client_options
//   constant: an SMTP client's options: "an SMTP connection to mail.example,
// with port 587 and STARTTLS", "an LMTP connection at /run/lmtp, with no
// TLS"; its server name, HELO domain and insecure authentication in the
// sentence, its timeouts in detail. Its facts: host, port, security,
// tls_set, server_name, helo_domain, connect_timeout_ms, io_timeout_ms,
// allow_insecure_auth, dialect and local.
extern const struct dj_desc_type dj_desc_type_dj_smtp_client_options;

// 1.1.2
// dj_desc_type_dj_smtp_client_attach_options
//   constant: an SMTP client's options for a stream it is given: "an SMTP
// session on an encrypted stream". Its facts: secure, helo_domain,
// allow_insecure_auth and dialect.
extern const struct dj_desc_type dj_desc_type_dj_smtp_client_attach_options;

#if D_INTERNAL_DESC_OF_NET_IMAP
// 1.1.3
// dj_desc_type_dj_imap_options
//   constant: an IMAP client's options: "an IMAP connection to imap.example,
// with port 993, implicit TLS, user ann and a password"; what it does not
// verify and its authorization identity in the sentence; its limits,
// timeouts and, at secrets setting 2, its password and token in detail. Its
// facts: host, port, security, auth_mechanisms, auth_default, verify_peer,
// verify_host, allow_cleartext_auth, connect_timeout_ms, io_timeout_ms,
// line_limit, literal_limit, user, password_set, password, token_set,
// token and authzid, the password and token as D_CFG_DESC_OF_NET_SECRETS
// allows.
extern const struct dj_desc_type dj_desc_type_dj_imap_options;
#endif  // D_INTERNAL_DESC_OF_NET_IMAP

// 1.2    Files and transfers
//------------------------------------------------------------------------------
// 1.2.1
// dj_desc_type_dj_ftp_options
//   constant: an FTP client's options: "an FTP connection with user ann, a
// password and explicit TLS"; its data connections, type, protection and
// what it does not verify in the sentence; its timeouts and, at secrets
// setting 2, its password in detail. Its facts: user, anonymous,
// password_set, password, account, security, require_security,
// data_protection, clear_control, data_mode, transfer_type, byte_size,
// format, ignore_pasv_address, verify_peer, verify_host, use_utf8,
// create_directories, connect_timeout_ms, response_timeout_ms and
// idle_timeout_ms, the password as D_CFG_DESC_OF_NET_SECRETS allows.
extern const struct dj_desc_type dj_desc_type_dj_ftp_options;

// 1.2.2
// dj_desc_type_dj_curl_options
//   constant: curl's transfer options: "a curl transfer through proxy
// proxy.example, with a timeout of 30000 ms and redirects followed"; its
// proxy, user agent, HTTP version and redirect limit in the sentence. Its
// facts: timeout_ms, connect_timeout_ms, follow_redirects, max_redirects,
// verify_tls, verbose, accept_encoding, user_agent, http_version,
// proxy_host, proxy_user, proxy_password_set and proxy, the proxy's text as
// D_CFG_DESC_OF_NET_SECRETS allows.
extern const struct dj_desc_type dj_desc_type_dj_curl_options;

#endif  // D_INTERNAL_DESC_OF_NET_OPTIONS

#if D_INTERNAL_DESC_OF_NET_OPTIONS


//==============================================================================
// 2.  RECORDS
//==============================================================================
// each described type as its describer knows it, as net's common types' are
// (net_desc.h): the type's fields, in its order. Every field of each is
// read but the SMTP client's TLS context, of which only whether it is set
// is read.

// dj_net_desc_smtp_options_record
//   struct: struct dj_smtp_client_options as its describer knows it, the
// fields it reads, in its order.
struct dj_net_desc_smtp_options_record
{
    const char*                  host;
    unsigned int                 port;
    enum dj_smtp_security        security;
    const struct dj_tls_context* tls;
    const char*                  server_name;
    const char*                  helo_domain;
    long                         connect_timeout_ms;
    long                         io_timeout_ms;
    bool                         allow_insecure_auth;
    enum dj_smtp_dialect         dialect;
    bool                         local;
};

// dj_net_desc_smtp_attach_record
//   struct: struct dj_smtp_client_attach_options as its describer knows it,
// the fields it reads, in its order.
struct dj_net_desc_smtp_attach_record
{
    bool                 secure;
    const char*          helo_domain;
    bool                 allow_insecure_auth;
    enum dj_smtp_dialect dialect;
};

#if D_INTERNAL_DESC_OF_NET_IMAP
// dj_net_desc_imap_options_record
//   struct: struct dj_imap_options as its describer knows it, the fields it
// reads, in its order.
struct dj_net_desc_imap_options_record
{
    uint64_t            literal_limit;
    uint32_t            port;
    int32_t             security;
    uint32_t            auth_mechanisms;
    uint32_t            flags;
    uint32_t            connect_timeout_ms;
    uint32_t            io_timeout_ms;
    uint32_t            line_limit;
    struct dj_pack_text host;
    struct dj_pack_text username;
    struct dj_pack_text password;
    struct dj_pack_text token;
    struct dj_pack_text authzid;
};
#endif  // D_INTERNAL_DESC_OF_NET_IMAP

// dj_net_desc_ftp_options_record
//   struct: struct dj_ftp_options as its describer knows it, the fields it
// reads, in its order.
struct dj_net_desc_ftp_options_record
{
    const char*            user;
    const char*            password;
    const char*            account;
    enum dj_ftp_security   security;
    bool                   require_security;
    enum dj_ftp_protection data_protection;
    bool                   clear_control;
    enum dj_ftp_data_mode  data_mode;
    struct dj_ftp_type     type;
    bool                   ignore_pasv_address;
    bool                   verify_peer;
    bool                   verify_host;
    bool                   use_utf8;
    bool                   create_directories;
    uint32_t               connect_timeout_ms;
    uint32_t               response_timeout_ms;
    uint32_t               idle_timeout_ms;
};

// dj_net_desc_curl_options_record
//   struct: struct dj_curl_options as its describer knows it, the fields it
// reads, in its order.
struct dj_net_desc_curl_options_record
{
    long                      timeout_ms;
    long                      connect_timeout_ms;
    bool                      follow_redirects;
    long                      max_redirects;
    bool                      verify_tls;
    bool                      verbose;
    const char*               accept_encoding;
    const char*               user_agent;
    const char*               proxy;
    enum dj_curl_http_version http_version;
};

#endif  // D_INTERNAL_DESC_OF_NET_OPTIONS


//==============================================================================
// 3.  LAYOUT
//==============================================================================

// D_NET_OPTIONS_DESC_*_ROW
//   macros: the layout row of one field of a described type, by the field
// alone, each type's tag and its record's named once.
// Macros, so that they can stand in a static table's initialiser.

// D_NET_OPTIONS_DESC_SMTP_ROW
//   macro: a row of an SMTP client's options.
#define D_NET_OPTIONS_DESC_SMTP_ROW(field_)                                    \
    D_DESC_OF_LAYOUT_FIELD(dj_smtp_client_options,                             \
                           dj_net_desc_smtp_options_record,                    \
                           field_)

// D_NET_OPTIONS_DESC_ATTACH_ROW
//   macro: a row of an SMTP client's attach options.
#define D_NET_OPTIONS_DESC_ATTACH_ROW(field_)                                  \
    D_DESC_OF_LAYOUT_FIELD(dj_smtp_client_attach_options,                      \
                           dj_net_desc_smtp_attach_record,                     \
                           field_)

// D_NET_OPTIONS_DESC_IMAP_ROW
//   macro: a row of an IMAP client's options.
#define D_NET_OPTIONS_DESC_IMAP_ROW(field_)                                    \
    D_DESC_OF_LAYOUT_FIELD(dj_imap_options,                                    \
                           dj_net_desc_imap_options_record,                    \
                           field_)

// D_NET_OPTIONS_DESC_FTP_ROW
//   macro: a row of an FTP client's options.
#define D_NET_OPTIONS_DESC_FTP_ROW(field_)                                     \
    D_DESC_OF_LAYOUT_FIELD(dj_ftp_options,                                     \
                           dj_net_desc_ftp_options_record,                     \
                           field_)

// D_NET_OPTIONS_DESC_CURL_ROW
//   macro: a row of curl's options.
#define D_NET_OPTIONS_DESC_CURL_ROW(field_)                                    \
    D_DESC_OF_LAYOUT_FIELD(dj_curl_options,                                    \
                           dj_net_desc_curl_options_record,                    \
                           field_)

/**
 * @brief The layout rows of net's protocols' options as the caller is built:
 *        each described type's size, and the offset and width of each field
 *        its describer reads, as recorded and as the type has them.
 *
 * @param[out] _rows  set to the rows, static; null when these describers are
 *                    not built. May be null.
 * @return the rows' count; 0 when these describers are not built.
 */
D_INLINE
size_t
d_desc_of_net_options_layout_here(
    const struct dj_desc_of_layout** _rows
)
{
#if D_INTERNAL_DESC_OF_NET_OPTIONS
    static const struct dj_desc_of_layout rows[] =
    {
        D_DESC_OF_LAYOUT_SIZE(dj_smtp_client_options,
                              dj_net_desc_smtp_options_record),
        D_NET_OPTIONS_DESC_SMTP_ROW(host),
        D_NET_OPTIONS_DESC_SMTP_ROW(port),
        D_NET_OPTIONS_DESC_SMTP_ROW(security),
        D_NET_OPTIONS_DESC_SMTP_ROW(tls),
        D_NET_OPTIONS_DESC_SMTP_ROW(server_name),
        D_NET_OPTIONS_DESC_SMTP_ROW(helo_domain),
        D_NET_OPTIONS_DESC_SMTP_ROW(connect_timeout_ms),
        D_NET_OPTIONS_DESC_SMTP_ROW(io_timeout_ms),
        D_NET_OPTIONS_DESC_SMTP_ROW(allow_insecure_auth),
        D_NET_OPTIONS_DESC_SMTP_ROW(dialect),
        D_NET_OPTIONS_DESC_SMTP_ROW(local),
        D_DESC_OF_LAYOUT_SIZE(dj_smtp_client_attach_options,
                              dj_net_desc_smtp_attach_record),
        D_NET_OPTIONS_DESC_ATTACH_ROW(secure),
        D_NET_OPTIONS_DESC_ATTACH_ROW(helo_domain),
        D_NET_OPTIONS_DESC_ATTACH_ROW(allow_insecure_auth),
        D_NET_OPTIONS_DESC_ATTACH_ROW(dialect),
#if D_INTERNAL_DESC_OF_NET_IMAP
        D_DESC_OF_LAYOUT_SIZE(dj_imap_options,
                              dj_net_desc_imap_options_record),
        D_NET_OPTIONS_DESC_IMAP_ROW(literal_limit),
        D_NET_OPTIONS_DESC_IMAP_ROW(port),
        D_NET_OPTIONS_DESC_IMAP_ROW(security),
        D_NET_OPTIONS_DESC_IMAP_ROW(auth_mechanisms),
        D_NET_OPTIONS_DESC_IMAP_ROW(flags),
        D_NET_OPTIONS_DESC_IMAP_ROW(connect_timeout_ms),
        D_NET_OPTIONS_DESC_IMAP_ROW(io_timeout_ms),
        D_NET_OPTIONS_DESC_IMAP_ROW(line_limit),
        D_NET_OPTIONS_DESC_IMAP_ROW(host),
        D_NET_OPTIONS_DESC_IMAP_ROW(username),
        D_NET_OPTIONS_DESC_IMAP_ROW(password),
        D_NET_OPTIONS_DESC_IMAP_ROW(token),
        D_NET_OPTIONS_DESC_IMAP_ROW(authzid),
#endif  // D_INTERNAL_DESC_OF_NET_IMAP
        D_DESC_OF_LAYOUT_SIZE(dj_ftp_options,
                              dj_net_desc_ftp_options_record),
        D_NET_OPTIONS_DESC_FTP_ROW(user),
        D_NET_OPTIONS_DESC_FTP_ROW(password),
        D_NET_OPTIONS_DESC_FTP_ROW(account),
        D_NET_OPTIONS_DESC_FTP_ROW(security),
        D_NET_OPTIONS_DESC_FTP_ROW(require_security),
        D_NET_OPTIONS_DESC_FTP_ROW(data_protection),
        D_NET_OPTIONS_DESC_FTP_ROW(clear_control),
        D_NET_OPTIONS_DESC_FTP_ROW(data_mode),
        D_NET_OPTIONS_DESC_FTP_ROW(type),
        D_NET_OPTIONS_DESC_FTP_ROW(ignore_pasv_address),
        D_NET_OPTIONS_DESC_FTP_ROW(verify_peer),
        D_NET_OPTIONS_DESC_FTP_ROW(verify_host),
        D_NET_OPTIONS_DESC_FTP_ROW(use_utf8),
        D_NET_OPTIONS_DESC_FTP_ROW(create_directories),
        D_NET_OPTIONS_DESC_FTP_ROW(connect_timeout_ms),
        D_NET_OPTIONS_DESC_FTP_ROW(response_timeout_ms),
        D_NET_OPTIONS_DESC_FTP_ROW(idle_timeout_ms),
        D_DESC_OF_LAYOUT_SIZE(dj_curl_options,
                              dj_net_desc_curl_options_record),
        D_NET_OPTIONS_DESC_CURL_ROW(timeout_ms),
        D_NET_OPTIONS_DESC_CURL_ROW(connect_timeout_ms),
        D_NET_OPTIONS_DESC_CURL_ROW(follow_redirects),
        D_NET_OPTIONS_DESC_CURL_ROW(max_redirects),
        D_NET_OPTIONS_DESC_CURL_ROW(verify_tls),
        D_NET_OPTIONS_DESC_CURL_ROW(verbose),
        D_NET_OPTIONS_DESC_CURL_ROW(accept_encoding),
        D_NET_OPTIONS_DESC_CURL_ROW(user_agent),
        D_NET_OPTIONS_DESC_CURL_ROW(proxy),
        D_NET_OPTIONS_DESC_CURL_ROW(http_version)
    };

    // the rows, where asked
    if (_rows != NULL)
    {
        *_rows = rows;
    }

    return sizeof(rows) / sizeof(rows[0]);
#else
    // no rows in this build
    if (_rows != NULL)
    {
        *_rows = NULL;
    }

    return 0u;
#endif
}

#undef D_NET_OPTIONS_DESC_SMTP_ROW
#undef D_NET_OPTIONS_DESC_ATTACH_ROW
#undef D_NET_OPTIONS_DESC_IMAP_ROW
#undef D_NET_OPTIONS_DESC_FTP_ROW
#undef D_NET_OPTIONS_DESC_CURL_ROW

/**
 * @brief The layout rows of net's protocols' options as the library was
 *        built.
 *
 * @param[out] _rows  as d_desc_of_net_options_layout_here.
 * @return as d_desc_of_net_options_layout_here.
 */
size_t
d_desc_of_net_options_layout(
    const struct dj_desc_of_layout** _rows
);

/**
 * @brief Whether the library lays net's protocols' options out as the caller
 *        does, as far as their describers read.
 *
 * @param[out] _index  set to the first row the two differ in; may be null.
 * @return 1 when they agree, or neither has these describers; else 0.
 */
D_INLINE
int
d_desc_of_net_options_agrees(
    size_t* _index
)
{
    const struct dj_desc_of_layout* built = NULL;
    const struct dj_desc_of_layout* here  = NULL;
    size_t built_count = d_desc_of_net_options_layout(&built);
    size_t here_count  = d_desc_of_net_options_layout_here(&here);

    return d_desc_of_agree(built,
                           built_count,
                           here,
                           here_count,
                           _index);
}

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_OF_NET_OPTIONS_DESC_H
