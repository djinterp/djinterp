/*******************************************************************************
* djinterp [desc]                                    desc_of_net_options_tests.c
*
*   The suite of desc's describers of net's protocols' options
* (desc/of/net_options_desc.h), in DTest's C face: each type against its
* describer's record of it; then an SMTP client's options and its attach
* options, an IMAP client's options, an FTP client's options and curl's
* options, each in facts and in its rings; and each secret - IMAP's
* password and token, FTP's password, curl's proxy password - which shows
* only as far as D_CFG_DESC_OF_NET_SECRETS lets it, in prose and in facts.
* The suite passes at each of its settings.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_of_net_options_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./desc_of_tests.h"  // corresponding header

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // memset, strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/of/net_options_desc.h"  // tested


//==============================================================================
// 1.  HELPERS
//==============================================================================

#if D_INTERNAL_DESC_OF_NET_OPTIONS

// D_TESTS_NOPT_SECRETS
//   constant: the secrets setting the suite is built at.
#define D_TESTS_NOPT_SECRETS  D_CFG_DESC_OF_NET_SECRETS

#if (D_TESTS_NOPT_SECRETS < 2)
/**
 * @brief Whether no kept fact's text holds a secret, searched by each text's
 *        size, as a text need not end in a terminator.
 *
 * @param[in] _keep    the keeper.
 * @param[in] _secret  the secret; not empty.
 * @return true when none does.
 */
static
bool
d_internal_tests_nopt_keeps_none(
    const struct dj_tests_of_keep* _keep,
    const char*                    _secret
)
{
    for (size_t index = 0u; index < _keep->count; ++index)
    {
        const struct dj_ostream_value* value = &_keep->facts[index].value;

        // not text
        if ( (value->kind != (int32_t)D_OSTREAM_VALUE_TEXT) ||
             (value->text == NULL) )
        {
            continue;
        }

        // each place the secret could start
        for (size_t at = 0u; at < value->size; ++at)
        {
            size_t length = 0u;

            // as far as the secret matches
            while ( (_secret[length] != '\0')      &&
                    ((at + length) < value->size)  &&
                    (value->text[at + length] == _secret[length]) )
            {
                ++length;
            }

            if (_secret[length] == '\0')
            {
                return false;
            }
        }
    }

    return true;
}

#if D_TESTS_OF_FULL_BUILD
/**
 * @brief Whether a text holds no secret.
 *
 * @param[in] _text    the text.
 * @param[in] _secret  the secret.
 * @return true when it does not.
 */
static
bool
d_internal_tests_nopt_says_none(
    const char* _text,
    const char* _secret
)
{
    return (strstr(_text,
                   _secret) == NULL);
}
#endif  // D_TESTS_OF_FULL_BUILD
#endif  // D_TESTS_NOPT_SECRETS < 2

#endif  // D_INTERNAL_DESC_OF_NET_OPTIONS


//==============================================================================
// 2.  THE TESTS
//==============================================================================

/*
d_tests_desc_of_net_options_layout
  The options' records against their types.
  Tests the following:
  - each type against its record, and the describers' build against this
    program's, as d_tests_of_layout does
*/
static
void
d_tests_desc_of_net_options_layout(
    struct dj_test_suite* _suite
)
{
    const struct dj_desc_of_layout* rows  = NULL;
    size_t count = d_desc_of_net_options_layout_here(&rows);
    size_t index = count;
    int    agree = d_desc_of_net_options_agrees(&index);

    d_tests_of_layout(_suite,
                      "net's options'",
                      D_INTERNAL_DESC_OF_NET_OPTIONS,
                      rows,
                      count,
                      agree,
                      index);

    return;
}

#if D_INTERNAL_DESC_OF_NET_OPTIONS

/*
d_tests_desc_of_net_options_smtp
  An SMTP client's options, and its attach options.
  Tests the following:
  - the host, port, security, names, timeouts and switches, as facts; an
    unset text, port 0 and a timeout of 0 as none
  - the noun by the dialect; to a host, or at a local socket, which has no
    port; the security's phrase; its names, a missing TLS context and
    insecure authentication at the sentence; its timeouts in detail
  - the attach options: the stream's encryption, and the rest
*/
static
void
d_tests_desc_of_net_options_smtp(
    struct dj_test_suite* _suite
)
{
    struct dj_smtp_client_options        options;
    struct dj_smtp_client_attach_options attach;
    struct dj_tests_of_keep              keep      = { 0 };
    char                                 text[512] = { 0 };

    (void)d_test_suite_test(_suite,
                            "an SMTP client's options");
    memset(&options,
           0,
           sizeof(options));
    options.host               = "mail.example";
    options.port               = 587u;
    options.security           = D_SMTP_SECURITY_STARTTLS;
    options.helo_domain        = "client.example";
    options.connect_timeout_ms = 5000L;
    options.dialect            = D_SMTP_DIALECT_SMTP;

    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_smtp_client_options),
                                     &options,
                                     &keep) == 0)                       &&
                   (d_tests_of_text(&keep, "host", "mail.example"))     &&
                   (d_tests_of_is(&keep, "port", 0u, 587u))             &&
                   (d_tests_of_text(&keep, "security", "starttls"))     &&
                   (d_tests_of_flag(&keep, "tls_set", 0u))              &&
                   (d_tests_of_text(&keep, "server_name", NULL))        &&
                   (d_tests_of_text(&keep, "helo_domain",
                                    "client.example"))                  &&
                   (d_tests_of_is(&keep, "connect_timeout_ms", 0u,
                                  5000u))                               &&
                   (d_tests_of_find(&keep, "io_timeout_ms", 0u) !=
                    NULL)                                               &&
                   (d_tests_of_flag(&keep, "allow_insecure_auth", 0u))  &&
                   (d_tests_of_text(&keep, "dialect", "smtp"))          &&
                   (d_tests_of_flag(&keep, "local", 0u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_smtp_client_options),
                         &options,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "SMTP at the line",
                    text,
                    D_TESTS_OF_AN "SMTP connection to mail.example, with port "
                    "587 and STARTTLS");
    (void)d_tests_of_say(D_DESC_OF(dj_smtp_client_options),
                         &options,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "SMTP in detail",
                    text,
                    D_TESTS_OF_AN "SMTP connection to mail.example, with port "
                    "587 and STARTTLS. Its HELO domain is client.example. It "
                    "has no TLS context, so it can speak only plaintext. Its "
                    "connect timeout is 5000 ms.");
#endif

    // LMTP at a local socket: no port, and plaintext
    options.host     = "/run/lmtp";
    options.local    = true;
    options.dialect  = D_SMTP_DIALECT_LMTP;
    options.security = D_SMTP_SECURITY_NONE;
    options.allow_insecure_auth = true;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_smtp_client_options),
                                     &options,
                                     &keep) == 0)                &&
                   (d_tests_of_text(&keep, "dialect", "lmtp"))   &&
                   (d_tests_of_text(&keep, "security", "none"))  &&
                   (d_tests_of_flag(&keep, "local", 1u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_smtp_client_options),
                         &options,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "LMTP at a socket",
                    text,
                    D_TESTS_OF_AN "LMTP connection at /run/lmtp, with no TLS. "
                    "Its HELO domain is client.example. It allows "
                    "authentication without TLS.");
    (void)d_tests_of_say(D_DESC_OF(dj_smtp_client_options),
                         &options,
                         D_DESC_RING_NAME,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "the name",
                    text,
                    "LMTP connection");
#endif

    // the attach options
    memset(&attach,
           0,
           sizeof(attach));
    attach.secure              = true;
    attach.allow_insecure_auth = true;
    attach.dialect             = D_SMTP_DIALECT_SMTP;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(
                        D_DESC_OF(dj_smtp_client_attach_options),
                        &attach,
                        &keep) == 0)                                    &&
                   (d_tests_of_flag(&keep, "secure", 1u))               &&
                   (d_tests_of_text(&keep, "helo_domain", NULL))        &&
                   (d_tests_of_flag(&keep, "allow_insecure_auth", 1u))  &&
                   (d_tests_of_text(&keep, "dialect", "smtp")) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_smtp_client_attach_options),
                         &attach,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "attached, encrypted",
                    text,
                    D_TESTS_OF_AN "SMTP session on an encrypted stream. It "
                    "allows authentication without TLS.");
    attach.secure = false;
    (void)d_tests_of_say(D_DESC_OF(dj_smtp_client_attach_options),
                         &attach,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "attached, plaintext",
                    text,
                    D_TESTS_OF_AN "SMTP session on a plaintext stream");
#else
    (void)text;
#endif

    return;
}

#if D_INTERNAL_DESC_OF_NET_IMAP
/*
d_tests_desc_of_net_options_imap
  An IMAP client's options.
  Tests the following:
  - the host, port, security, mechanisms, flags, limits and identities, as
    facts; mechanisms and a literal limit left at 0 as the defaults they
    stand for; whether a password and a token are set
  - the password and the token as values only at secrets setting 2, in
    facts and in prose
  - the line's host, port, security, user, password and token; the
    sentence's identity and what it does not verify
*/
static
void
d_tests_desc_of_net_options_imap(
    struct dj_test_suite* _suite
)
{
    struct dj_imap_options  options;
    struct dj_tests_of_keep keep      = { 0 };
    char                    text[512] = { 0 };

    (void)d_test_suite_test(_suite,
                            "an IMAP client's options");
    memset(&options,
           0,
           sizeof(options));
    options.port            = 993u;
    options.security        = (int32_t)D_IMAP_SECURITY_TLS;
    options.flags           = D_IMAP_OPTION_NO_VERIFY_HOST;
    options.host.data       = "imap.example";
    options.host.length     = 12u;
    options.username.data   = "ann";
    options.username.length = 3u;
    options.password.data   = "hunter2";
    options.password.length = 7u;
    options.token.data      = "t0k3n";
    options.token.length    = 5u;
    options.authzid.data    = "boss";
    options.authzid.length  = 4u;

    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_imap_options),
                                     &options,
                                     &keep) == 0)                        &&
                   (d_tests_of_text(&keep, "host", "imap.example"))      &&
                   (d_tests_of_is(&keep, "port", 0u, 993u))              &&
                   (d_tests_of_text(&keep, "security", "tls"))           &&
                   (d_tests_of_is(&keep, "auth_mechanisms", 0u,
                                  D_IMAP_AUTH_DEFAULT_SET))              &&
                   (d_tests_of_flag(&keep, "auth_default", 1u))          &&
                   (d_tests_of_flag(&keep, "verify_peer", 1u))           &&
                   (d_tests_of_flag(&keep, "verify_host", 0u))           &&
                   (d_tests_of_flag(&keep, "allow_cleartext_auth", 0u))  &&
                   (d_tests_of_is(&keep, "literal_limit", 0u,
                                  D_IMAP_LITERAL_LIMIT_DEFAULT))         &&
                   (d_tests_of_text(&keep, "user", "ann"))               &&
                   (d_tests_of_flag(&keep, "password_set", 1u))          &&
                   (d_tests_of_flag(&keep, "token_set", 1u))             &&
                   (d_tests_of_text(&keep, "authzid", "boss")) ));
#if (D_TESTS_NOPT_SECRETS < 2)
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep, "password", NULL))     &&
                   (d_tests_of_text(&keep, "token", NULL))        &&
                   (d_internal_tests_nopt_keeps_none(&keep,
                                                     "hunter2"))  &&
                   (d_internal_tests_nopt_keeps_none(&keep,
                                                     "t0k3n")) ));
#else
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep, "password", "hunter2")) &&
                   (d_tests_of_text(&keep, "token", "t0k3n")) ));
#endif

#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_imap_options),
                         &options,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
#if (D_TESTS_NOPT_SECRETS < 2)
    D_TESTS_OF_SAYS(_suite,
                    "withheld",
                    text,
                    D_TESTS_OF_AN "IMAP connection to imap.example, with port "
                    "993, implicit TLS, user ann, a password and a token. It "
                    "acts for boss. It does not verify the server's name.");
    D_TEST_CHECK(_suite,
                 ( (d_internal_tests_nopt_says_none(text, "hunter2")) &&
                   (d_internal_tests_nopt_says_none(text, "t0k3n")) ));
#else
    D_TESTS_OF_SAYS(_suite,
                    "shown",
                    text,
                    D_TESTS_OF_AN "IMAP connection to imap.example, with port "
                    "993, implicit TLS, user ann, a password and a token. It "
                    "acts for boss. It does not verify the server's name. Its "
                    "password is hunter2. Its token is t0k3n.");
#endif
#else
    (void)text;
#endif

    // plaintext, no credentials, its own mechanisms and limits
    memset(&options,
           0,
           sizeof(options));
    options.security        = (int32_t)D_IMAP_SECURITY_NONE;
    options.auth_mechanisms = D_IMAP_AUTH_BIT(D_IMAP_AUTH_PLAIN);
    options.flags           = D_IMAP_OPTION_ALLOW_CLEARTEXT_AUTH;
    options.literal_limit   = 4096u;
    options.io_timeout_ms   = 250u;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_imap_options),
                                     &options,
                                     &keep) == 0)                       &&
                   (d_tests_of_text(&keep, "host", NULL))               &&
                   (d_tests_of_text(&keep, "security", "none"))         &&
                   (d_tests_of_is(&keep, "auth_mechanisms", 0u,
                                  D_IMAP_AUTH_BIT(D_IMAP_AUTH_PLAIN)))  &&
                   (d_tests_of_flag(&keep, "auth_default", 0u))         &&
                   (d_tests_of_is(&keep, "literal_limit", 0u, 4096u))   &&
                   (d_tests_of_is(&keep, "io_timeout_ms", 0u, 250u))    &&
                   (d_tests_of_flag(&keep, "password_set", 0u))         &&
                   (d_tests_of_flag(&keep, "token_set", 0u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_imap_options),
                         &options,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "plaintext",
                    text,
                    D_TESTS_OF_AN "IMAP connection with no TLS. It allows "
                    "authentication without TLS. Its I/O timeout is 250 ms.");
#endif

    return;
}
#endif  // D_INTERNAL_DESC_OF_NET_IMAP

/*
d_tests_desc_of_net_options_ftp
  An FTP client's options.
  Tests the following:
  - no user as anonymous; the account at every setting; the password only
    at secrets setting 2; the security, protection, data mode, type and
    switches, as facts
  - the line's user, password and security; the sentence's account, its
    data connections, type, protection, and what weakens it; its switches
    and timeouts in detail
*/
static
void
d_tests_desc_of_net_options_ftp(
    struct dj_test_suite* _suite
)
{
    struct dj_ftp_options   options;
    struct dj_tests_of_keep keep      = { 0 };
    char                    text[768] = { 0 };

    (void)d_test_suite_test(_suite,
                            "an FTP client's options");
    memset(&options,
           0,
           sizeof(options));
    options.security         = D_FTP_SECURITY_EXPLICIT;
    options.require_security = true;
    options.data_protection  = D_FTP_PROTECTION_PRIVATE;
    options.data_mode        = D_FTP_DATA_PASSIVE_AUTO;
    options.type.data_type   = D_FTP_TYPE_IMAGE;
    options.type.format      = D_FTP_FORMAT_NONE;
    options.verify_peer      = true;
    options.verify_host      = false;

    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_ftp_options),
                                     &options,
                                     &keep) == 0)                      &&
                   (d_tests_of_text(&keep, "user", "anonymous"))       &&
                   (d_tests_of_flag(&keep, "anonymous", 1u))           &&
                   (d_tests_of_flag(&keep, "password_set", 0u))        &&
                   (d_tests_of_text(&keep, "security", "explicit"))    &&
                   (d_tests_of_flag(&keep, "require_security", 1u))    &&
                   (d_tests_of_text(&keep, "data_protection",
                                    "private"))                        &&
                   (d_tests_of_text(&keep, "data_mode",
                                    "passive_auto"))                   &&
                   (d_tests_of_text(&keep, "transfer_type", "image"))  &&
                   (d_tests_of_text(&keep, "byte_size", NULL))         &&
                   (d_tests_of_text(&keep, "format", "none"))          &&
                   (d_tests_of_flag(&keep, "verify_host", 0u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_ftp_options),
                         &options,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "anonymous, explicit TLS",
                    text,
                    D_TESTS_OF_AN "FTP connection with user anonymous and "
                    "explicit TLS. It never falls back to plain FTP. Its data "
                    "connections are passive, by EPSV, else PASV. It "
                    "transfers binary (image). Its data channel's protection "
                    "is private. It does not verify the server's name.");
#endif

    // a user, a password, an account, local bytes, in detail
    options.user                = "ann";
    options.password            = "s3cret";
    options.account             = "acct1";
    options.security            = D_FTP_SECURITY_NONE;
    options.data_mode           = D_FTP_DATA_ACTIVE;
    options.type.data_type      = D_FTP_TYPE_LOCAL;
    options.type.byte_size      = 8u;
    options.use_utf8            = true;
    options.response_timeout_ms = 30000u;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_ftp_options),
                                     &options,
                                     &keep) == 0)                      &&
                   (d_tests_of_text(&keep, "user", "ann"))             &&
                   (d_tests_of_flag(&keep, "anonymous", 0u))           &&
                   (d_tests_of_flag(&keep, "password_set", 1u))        &&
                   (d_tests_of_text(&keep, "account", "acct1"))        &&
                   (d_tests_of_text(&keep, "transfer_type", "local"))  &&
                   (d_tests_of_is(&keep, "byte_size", 0u, 8u))         &&
                   (d_tests_of_is(&keep, "response_timeout_ms", 0u,
                                  30000u)) ));
#if (D_TESTS_NOPT_SECRETS < 2)
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep, "password", NULL)) &&
                   (d_internal_tests_nopt_keeps_none(&keep,
                                                     "s3cret")) ));
#else
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep, "password", "s3cret"));
#endif
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_ftp_options),
                         &options,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
#if (D_TESTS_NOPT_SECRETS < 2)
    D_TESTS_OF_SAYS(_suite,
                    "a user, in detail",
                    text,
                    D_TESTS_OF_AN "FTP connection with user ann, a password "
                    "and no TLS. Its account is acct1. Its data connections "
                    "are active, by PORT. It transfers local bytes. It asks "
                    "for UTF-8 paths. Its response timeout is 30000 ms.");
    D_TEST_CHECK(_suite,
                 d_internal_tests_nopt_says_none(text, "s3cret"));
#else
    D_TESTS_OF_SAYS(_suite,
                    "a user, in detail",
                    text,
                    D_TESTS_OF_AN "FTP connection with user ann, a password "
                    "and no TLS. Its account is acct1. Its data connections "
                    "are active, by PORT. It transfers local bytes. It asks "
                    "for UTF-8 paths. Its response timeout is 30000 ms. Its "
                    "password is s3cret.");
#endif
#else
    (void)text;
#endif

    return;
}

/*
d_tests_desc_of_net_options_curl
  curl's options.
  Tests the following:
  - the timeouts, redirects, verification, encodings, user agent and HTTP
    version, as facts
  - the proxy's host and user at every setting; whether it has a password;
    its text not at 0, masked at 1 where it has a password and in full where
    it has none, and in full at 2
  - a proxy with no scheme, or a bracketed host, split as one with them
  - a proxy curl refuses, its password written with a '/', a '?', a '#' or a
    "://" in it: no fact and no prose holds the password below 2
*/
static
void
d_tests_desc_of_net_options_curl(
    struct dj_test_suite* _suite
)
{
    struct dj_curl_options  options;
    struct dj_tests_of_keep keep      = { 0 };
    char                    text[512] = { 0 };

    (void)d_test_suite_test(_suite,
                            "curl's options");
    memset(&options,
           0,
           sizeof(options));
    options.timeout_ms       = 30000L;
    options.follow_redirects = true;
    options.max_redirects    = 5L;
    options.verify_tls       = true;
    options.user_agent       = "djinterp/0.9";
    options.proxy            = "http://bob:pw9@proxy.example:3128";
    options.http_version     = D_CURL_HTTP_2_TLS;

    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_curl_options),
                                     &options,
                                     &keep) == 0)                     &&
                   (d_tests_of_is(&keep, "timeout_ms", 0u, 30000u))   &&
                   (d_tests_of_flag(&keep, "follow_redirects", 1u))   &&
                   (d_tests_of_is(&keep, "max_redirects", 0u, 5u))    &&
                   (d_tests_of_flag(&keep, "verify_tls", 1u))         &&
                   (d_tests_of_text(&keep, "user_agent",
                                    "djinterp/0.9"))                  &&
                   (d_tests_of_text(&keep, "http_version", "2_tls"))  &&
                   (d_tests_of_text(&keep, "proxy_host",
                                    "proxy.example"))                 &&
                   (d_tests_of_text(&keep, "proxy_user", "bob"))      &&
                   (d_tests_of_flag(&keep, "proxy_password_set", 1u)) ));
#if (D_TESTS_NOPT_SECRETS < 2)
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_text(&keep, "proxy", NULL)) &&
                   (d_internal_tests_nopt_keeps_none(&keep, "pw9")) ));
#else
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "proxy",
                                 "http://bob:pw9@proxy.example:3128"));
#endif

#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_curl_options),
                         &options,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
#if (D_TESTS_NOPT_SECRETS == 0)
    D_TESTS_OF_SAYS(_suite,
                    "withheld",
                    text,
                    D_TESTS_OF_A "curl transfer through proxy proxy.example, "
                    "with a timeout of 30000 ms and redirects followed. Its "
                    "proxy's user is bob. Its user agent is djinterp/0.9. It "
                    "speaks HTTP/2 over TLS. It follows at most 5 "
                    "redirects.");
    D_TEST_CHECK(_suite,
                 d_internal_tests_nopt_says_none(text, "pw9"));
#elif (D_TESTS_NOPT_SECRETS == 1)
    D_TESTS_OF_SAYS(_suite,
                    "masked",
                    text,
                    D_TESTS_OF_A "curl transfer through proxy proxy.example, "
                    "with a timeout of 30000 ms and redirects followed. Its "
                    "proxy is http://bob:****@proxy.example:3128. Its "
                    "proxy's user is bob. Its user agent is djinterp/0.9. It "
                    "speaks HTTP/2 over TLS. It follows at most 5 "
                    "redirects.");
    D_TEST_CHECK(_suite,
                 d_internal_tests_nopt_says_none(text, "pw9"));
#else
    D_TESTS_OF_SAYS(_suite,
                    "shown",
                    text,
                    D_TESTS_OF_A "curl transfer through proxy proxy.example, "
                    "with a timeout of 30000 ms and redirects followed. Its "
                    "proxy is http://bob:pw9@proxy.example:3128. Its proxy's "
                    "user is bob. Its user agent is djinterp/0.9. It speaks "
                    "HTTP/2 over TLS. It follows at most 5 redirects.");
#endif
#endif

    // no scheme, a bracketed host, no password; and no verification
    options.proxy            = "carol@[::1]:8080";
    options.verify_tls       = false;
    options.follow_redirects = false;
    options.http_version     = D_CURL_HTTP_DEFAULT;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_curl_options),
                                     &options,
                                     &keep) == 0)                      &&
                   (d_tests_of_text(&keep, "proxy_host", "[::1]"))     &&
                   (d_tests_of_text(&keep, "proxy_user", "carol"))     &&
                   (d_tests_of_flag(&keep, "proxy_password_set", 0u))  &&
                   (d_tests_of_text(&keep, "http_version", "default")) ));
#if (D_TESTS_NOPT_SECRETS >= 1)
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "proxy",
                                 "carol@[::1]:8080"));
#else
    D_TESTS_FACT(_suite,
                 d_tests_of_text(&keep,
                                 "proxy",
                                 NULL));
#endif
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_curl_options),
                         &options,
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "bracketed, unverified",
                    text,
                    D_TESTS_OF_A "curl transfer through proxy [::1], with a "
                    "timeout of 30000 ms and no TLS verification");
#endif

    // a host and port alone
    options.proxy = "proxy.example:3128";
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_curl_options),
                                     &options,
                                     &keep) == 0)      &&
                   (d_tests_of_text(&keep, "proxy_host",
                                    "proxy.example"))  &&
                   (d_tests_of_text(&keep, "proxy_user", NULL)) ));

    // a password that ends the authority early
    for (size_t row = 0u; row < 5u; ++row)
    {
        static const char* const proxies[5] =
        {
            "http://bob:pw9/x@proxy.example:3128",
            "http://bob:pw9?x@proxy.example:3128",
            "bob:pw9#x@proxy.example:3128",
            "bob:pw9://x@proxy.example:3128",
            "bob://pw9:x@proxy.example:3128/a@b"
        };

        options.proxy = proxies[row];
        D_TESTS_FACT(_suite,
                     d_tests_of_facts(D_DESC_OF(dj_curl_options),
                                      &options,
                                      &keep) == 0);
#if (D_TESTS_NOPT_SECRETS == 2)
        D_TESTS_FACT(_suite,
                     d_tests_of_text(&keep,
                                     "proxy",
                                     proxies[row]));
#else
        // the last has a scheme named bob, and a user named pw9
        D_TESTS_FACT(_suite,
                     ( (d_tests_of_text(&keep, "proxy", NULL)) &&
                       ( (row == 4u) ||
                         (d_internal_tests_nopt_keeps_none(&keep,
                                                           "pw9")) ) ));
#if D_TESTS_OF_FULL_BUILD
        (void)d_tests_of_say(D_DESC_OF(dj_curl_options),
                             &options,
                             D_DESC_RING_DETAILED,
                             text,
                             sizeof(text));
        D_TEST_CHECK(_suite,
                     ( (row == 4u) ||
                       (d_internal_tests_nopt_says_none(text,
                                                        "pw9")) ));
#endif
#endif
    }

    // no proxy at all
    options.proxy = NULL;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_curl_options),
                                     &options,
                                     &keep) == 0)                &&
                   (d_tests_of_text(&keep, "proxy_host", NULL))  &&
                   (d_tests_of_flag(&keep, "proxy_password_set", 0u)) ));
#if !D_TESTS_OF_FULL_BUILD
    (void)text;
#endif

    return;
}

/*
d_tests_desc_of_net_options_declare
  The options' types declared to desc.
  Tests the following:
  - each type's name is an identifier, so it declares to desc
*/
static
void
d_tests_desc_of_net_options_declare(
    struct dj_test_suite* _suite
)
{
    bool declared =
        ( (d_desc_declare(D_DESC_OF(dj_smtp_client_options)) == 0)         &&
          (d_desc_declare(D_DESC_OF(dj_smtp_client_attach_options)) == 0)  &&
#if D_INTERNAL_DESC_OF_NET_IMAP
          (d_desc_declare(D_DESC_OF(dj_imap_options)) == 0)                &&
#endif
          (d_desc_declare(D_DESC_OF(dj_ftp_options)) == 0)                 &&
          (d_desc_declare(D_DESC_OF(dj_curl_options)) == 0) );

    (void)d_test_suite_test(_suite,
                            "each type declares by its name");
    D_TEST_CHECK(_suite,
                 declared);

    return;
}

#endif  // D_INTERNAL_DESC_OF_NET_OPTIONS

/*
d_tests_desc_of_net_options
  The suite's section for desc/of/net_options_desc.h, in the module
d_tests_desc opened.
*/
void
d_tests_desc_of_net_options(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "desc_of_net_options");

    d_tests_desc_of_net_options_layout(_suite);
#if D_INTERNAL_DESC_OF_NET_OPTIONS
    d_tests_desc_of_net_options_smtp(_suite);
#if D_INTERNAL_DESC_OF_NET_IMAP
    d_tests_desc_of_net_options_imap(_suite);
#endif
    d_tests_desc_of_net_options_ftp(_suite);
    d_tests_desc_of_net_options_curl(_suite);
    d_tests_desc_of_net_options_declare(_suite);
#endif

    return;
}
