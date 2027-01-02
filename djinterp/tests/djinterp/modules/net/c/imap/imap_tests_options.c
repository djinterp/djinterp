/*******************************************************************************
* djinterp [net]                                            imap_tests_options.c
*
* Tests of the IMAP kernel's session pieces: the tags a client prefixes to
* its commands, the option block every backend accepts, and the choice of
* how to authenticate.
*   The choice is tried against the advertisements real servers make, with
* and without TLS, credentials and the backend's support, and each answer is
* the one imap.h's ranking and security rules give.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/imap/imap_tests_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.18
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./imap_tests.h"  // the suite
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t,
                                                             // uint32_t
// std
#include <string.h>  // strcmp


// dj_tests_imap_prefix_case
//   struct: a prefix a tagger is offered, and whether it takes it.
struct dj_tests_imap_prefix_case
{
    const char* prefix;
    bool        taken;
};

// dj_tests_imap_options_case
//   struct: an option block - `security` and `port` and so on set over a
// zeroed block, NULL leaving a text empty - and what validating it gives.
struct dj_tests_imap_options_case
{
    int32_t            security;
    uint32_t           port;
    uint32_t           mechanisms;
    uint32_t           flags;
    const char*        host;
    const char*        username;
    const char*        password;
    const char*        token;
    enum dj_imap_error error;
    const char*        what;
};

// dj_tests_imap_auth_case
//   struct: one choice of mechanism: the server's capabilities, what the
// options permit (0: the default set) and the backend supports, the option
// flags and credentials, whether TLS protects the connection, and what
// d_imap_auth_select gives - a mechanism, or -1 when it fails.
struct dj_tests_imap_auth_case
{
    const char*        capabilities;
    uint32_t           permitted;
    uint32_t           supported;
    uint32_t           flags;
    const char*        username;
    const char*        password;
    const char*        token;
    bool               secure;
    enum dj_imap_error error;
    int                chosen;
    const char*        what;
};

// EVERY_MECHANISM, NO_SCRAM, NAMED_ONLY, WEAK
//   constant: D_IMAP_AUTH_BIT sets: all fifteen mechanisms; all but the
// SCRAM family; the three only an option block naming them permits; the
// three weak ones.
enum
{
    EVERY_MECHANISM = (1 << D_IMAP_AUTH_COUNT) - 1,
    NO_SCRAM        = EVERY_MECHANISM & ~(0xF << D_IMAP_AUTH_SCRAM_SHA_1),
    NAMED_ONLY      = (1 << D_IMAP_AUTH_GSSAPI)   |
                      (1 << D_IMAP_AUTH_EXTERNAL) |
                      (1 << D_IMAP_AUTH_ANONYMOUS),
    WEAK            = (1 << D_IMAP_AUTH_CRAM_MD5)   |
                      (1 << D_IMAP_AUTH_DIGEST_MD5) |
                      (1 << D_IMAP_AUTH_NTLM)
};

/*
dj_internal_host
  The server every option block here names.
*/
static const char dj_internal_host[] = "imap.example.com";

/*
dj_internal_prefixes
  A tag is 1*<any ASTRING-CHAR except "+">, and a tagger holds eight octets
of prefix: "]" may be in one, an atom-special, a control or 8-bit octet may
not.
*/
static const struct dj_tests_imap_prefix_case dj_internal_prefixes[] =
{
    { "abcdefgh",  true  },
    { "abcdefghi", false },
    { "a]",        true  },
    { "~-_.:!",    true  },
    { "a+",        false },
    { "a b",       false },
    { "a*",        false },
    { "a%",        false },
    { "a{",        false },
    { "a(",        false },
    { "a\"",       false },
    { "a\\",       false },
    { "a\x01",     false },
    { "\xc3\xa9",  false }
};

/*
dj_internal_options
  validate's checks, one change at a time from a block naming dj_internal_host.
*/
static const struct dj_tests_imap_options_case dj_internal_options[] =
{
    { D_IMAP_SECURITY_TLS, 0u, 0u, 0u, dj_internal_host, NULL, NULL, NULL,
      D_IMAP_OK, "a host is all a block needs" },
    { D_IMAP_SECURITY_TLS, 0u, 0u, 0u, NULL, NULL, NULL, NULL,
      D_IMAP_ERROR_INVALID_ARGUMENT, "but it needs one" },
    { D_IMAP_SECURITY_TLS, 0u, 0u, 0u, "imap example.com", NULL, NULL, NULL,
      D_IMAP_ERROR_INVALID_ARGUMENT, "a host holds no space" },
    { D_IMAP_SECURITY_TLS, 0u, 0u, 0u, "imap\x01.example", NULL, NULL, NULL,
      D_IMAP_ERROR_INVALID_ARGUMENT, "nor a control character" },
    { 4, 0u, 0u, 0u, dj_internal_host, NULL, NULL, NULL,
      D_IMAP_ERROR_INVALID_ARGUMENT, "the security mode is one of four" },
    { -1, 0u, 0u, 0u, dj_internal_host, NULL, NULL, NULL,
      D_IMAP_ERROR_INVALID_ARGUMENT, "none of them negative" },
    { D_IMAP_SECURITY_TLS, 65535u, 0u, 0u, dj_internal_host, NULL, NULL, NULL,
      D_IMAP_OK, "a port up to 65535" },
    { D_IMAP_SECURITY_TLS, 65536u, 0u, 0u, dj_internal_host, NULL, NULL, NULL,
      D_IMAP_ERROR_RANGE, "and no higher" },
    { D_IMAP_SECURITY_TLS, 0u, 1u << 15, 0u, dj_internal_host, NULL, NULL, NULL,
      D_IMAP_ERROR_INVALID_ARGUMENT, "no mechanism bit past ANONYMOUS's" },
    { D_IMAP_SECURITY_TLS, 0u, 1u << 14, 0u, dj_internal_host, NULL, NULL, NULL,
      D_IMAP_OK, "ANONYMOUS's is known" },
    { D_IMAP_SECURITY_TLS, 0u, 0u, 1u << 3, dj_internal_host, NULL, NULL, NULL,
      D_IMAP_ERROR_INVALID_ARGUMENT, "no option bit past the three" },
    { D_IMAP_SECURITY_TLS, 0u, 0u, 7u, dj_internal_host, NULL, NULL, NULL,
      D_IMAP_OK, "all three together" },
    { D_IMAP_SECURITY_TLS, 0u, 0u, 0u, dj_internal_host, NULL, "pw", NULL,
      D_IMAP_ERROR_INVALID_ARGUMENT, "a password needs a username" },
    { D_IMAP_SECURITY_TLS, 0u, 0u, 0u, dj_internal_host, "fred", "pw", NULL,
      D_IMAP_OK, "credentials travel over TLS" },
    { D_IMAP_SECURITY_STARTTLS, 0u, 0u, 0u, dj_internal_host, "fred", "pw",
      NULL, D_IMAP_OK, "and over STARTTLS" },
    { D_IMAP_SECURITY_OPPORTUNISTIC, 0u, 0u, 0u, dj_internal_host, "fred", "pw",
      NULL, D_IMAP_OK, "an opportunistic block may carry them" },
    { D_IMAP_SECURITY_NONE, 0u, 0u, 0u, dj_internal_host, "fred", "pw", NULL,
      D_IMAP_ERROR_SECURITY, "a password never goes in the clear" },
    { D_IMAP_SECURITY_NONE, 0u, 0u, D_IMAP_OPTION_ALLOW_CLEARTEXT_AUTH,
      dj_internal_host, "fred", "pw", NULL,
      D_IMAP_OK, "unless the options allow it" },
    { D_IMAP_SECURITY_NONE, 0u, 0u, 0u, dj_internal_host, "fred", NULL, "tok",
      D_IMAP_ERROR_SECURITY, "nor a token" },
    { D_IMAP_SECURITY_NONE, 0u, 0u, 0u, dj_internal_host, "fred", NULL, NULL,
      D_IMAP_OK, "a username alone may" }
};

/*
dj_internal_choices
  imap.h's ranking - SCRAM-SHA-256-PLUS down to ANONYMOUS - over the
mechanisms permitted, supported, advertised and served by the credentials
held, channel binding and exposed secrets needing TLS.
*/
static const struct dj_tests_imap_auth_case dj_internal_choices[] =
{
    { "IMAP4rev2 AUTH=PLAIN AUTH=SCRAM-SHA-256 AUTH=SCRAM-SHA-256-PLUS",
      0u, EVERY_MECHANISM, 0u, "fred", "pw", NULL, true,
      D_IMAP_OK, D_IMAP_AUTH_SCRAM_SHA_256_PLUS,
      "channel binding first, under TLS" },
    { "IMAP4rev2 AUTH=PLAIN AUTH=SCRAM-SHA-256 AUTH=SCRAM-SHA-256-PLUS",
      0u, EVERY_MECHANISM, 0u, "fred", "pw", NULL, false,
      D_IMAP_OK, D_IMAP_AUTH_SCRAM_SHA_256,
      "and SCRAM without binding when there is no TLS" },
    { "IMAP4rev2 AUTH=PLAIN AUTH=SCRAM-SHA-256 AUTH=SCRAM-SHA-256-PLUS",
      0u, NO_SCRAM, 0u, "fred", "pw", NULL, true,
      D_IMAP_OK, D_IMAP_AUTH_PLAIN,
      "PLAIN before the LOGIN command" },
    { "IMAP4rev2 AUTH=PLAIN AUTH=SCRAM-SHA-256 AUTH=SCRAM-SHA-256-PLUS",
      0u, NO_SCRAM, 0u, "fred", "pw", NULL, false,
      D_IMAP_ERROR_SECURITY, -1,
      "neither exposes a password without TLS" },
    { "IMAP4rev2 AUTH=PLAIN AUTH=SCRAM-SHA-256 AUTH=SCRAM-SHA-256-PLUS",
      0u, NO_SCRAM, D_IMAP_OPTION_ALLOW_CLEARTEXT_AUTH,
      "fred", "pw", NULL, false,
      D_IMAP_OK, D_IMAP_AUTH_PLAIN,
      "unless the options allow it" },
    { "IMAP4rev1", 0u, EVERY_MECHANISM, 0u, "fred", "pw", NULL, true,
      D_IMAP_OK, D_IMAP_AUTH_LOGIN_COMMAND,
      "the LOGIN command when no AUTH= is offered" },
    { "IMAP4rev1 LOGINDISABLED", 0u, EVERY_MECHANISM, 0u,
      "fred", "pw", NULL, true,
      D_IMAP_ERROR_UNSUPPORTED, -1,
      "but not under LOGINDISABLED" },
    { "IMAP4rev1 AUTH=XOAUTH2 AUTH=OAUTHBEARER AUTH=PLAIN",
      0u, EVERY_MECHANISM, 0u, "fred", NULL, "tok", true,
      D_IMAP_OK, D_IMAP_AUTH_OAUTHBEARER,
      "a token: OAUTHBEARER before XOAUTH2" },
    { "IMAP4rev1 AUTH=XOAUTH2 AUTH=OAUTHBEARER AUTH=PLAIN",
      0u, EVERY_MECHANISM, 0u, "fred", NULL, "tok", false,
      D_IMAP_ERROR_SECURITY, -1,
      "a bearer token needs TLS" },
    { "IMAP4rev1 AUTH=XOAUTH2 AUTH=OAUTHBEARER AUTH=PLAIN",
      0u, EVERY_MECHANISM, 0u, "fred", NULL, NULL, true,
      D_IMAP_ERROR_UNSUPPORTED, -1,
      "no credential, no mechanism" },
    { "IMAP4rev1 AUTH=EXTERNAL AUTH=GSSAPI AUTH=ANONYMOUS",
      0u, EVERY_MECHANISM, 0u, "fred", NULL, NULL, true,
      D_IMAP_ERROR_UNSUPPORTED, -1,
      "EXTERNAL, GSSAPI and ANONYMOUS need naming" },
    { "IMAP4rev1 AUTH=EXTERNAL AUTH=GSSAPI AUTH=ANONYMOUS",
      NAMED_ONLY, EVERY_MECHANISM, 0u, "fred", NULL, NULL, true,
      D_IMAP_OK, D_IMAP_AUTH_EXTERNAL,
      "EXTERNAL before GSSAPI" },
    { "IMAP4rev1 AUTH=EXTERNAL AUTH=GSSAPI AUTH=ANONYMOUS",
      NAMED_ONLY, EVERY_MECHANISM, 0u, "fred", NULL, NULL, false,
      D_IMAP_OK, D_IMAP_AUTH_EXTERNAL,
      "EXTERNAL exposes nothing, so needs no TLS" },
    { "IMAP4rev1 AUTH=EXTERNAL AUTH=GSSAPI AUTH=ANONYMOUS",
      NAMED_ONLY, NAMED_ONLY & ~(1 << D_IMAP_AUTH_EXTERNAL), 0u,
      "fred", NULL, NULL, true,
      D_IMAP_OK, D_IMAP_AUTH_GSSAPI,
      "what the backend lacks is passed over" },
    { "IMAP4rev1 AUTH=EXTERNAL AUTH=GSSAPI AUTH=ANONYMOUS",
      1u << D_IMAP_AUTH_ANONYMOUS, EVERY_MECHANISM, 0u,
      "fred", NULL, NULL, true,
      D_IMAP_OK, D_IMAP_AUTH_ANONYMOUS,
      "ANONYMOUS when it alone is named" },
    { "IMAP4rev1 AUTH=CRAM-MD5 AUTH=DIGEST-MD5 AUTH=NTLM",
      0u, EVERY_MECHANISM, 0u, "fred", "pw", NULL, true,
      D_IMAP_OK, D_IMAP_AUTH_LOGIN_COMMAND,
      "the weak mechanisms need naming" },
    { "IMAP4rev1 AUTH=CRAM-MD5 AUTH=DIGEST-MD5 AUTH=NTLM",
      WEAK, EVERY_MECHANISM, 0u, "fred", "pw", NULL, true,
      D_IMAP_OK, D_IMAP_AUTH_CRAM_MD5,
      "CRAM-MD5 first of them" },
    { "IMAP4rev1 AUTH=CRAM-MD5 AUTH=DIGEST-MD5 AUTH=NTLM",
      WEAK, EVERY_MECHANISM, 0u, "fred", "pw", NULL, false,
      D_IMAP_OK, D_IMAP_AUTH_CRAM_MD5,
      "it sends no password, so needs no TLS" },
    { "IMAP4rev1 AUTH=SCRAM-SHA-1-PLUS AUTH=SCRAM-SHA-1",
      0u, EVERY_MECHANISM, 0u, "fred", "pw", NULL, true,
      D_IMAP_OK, D_IMAP_AUTH_SCRAM_SHA_1_PLUS,
      "SCRAM-SHA-1 with binding under TLS" },
    { "IMAP4rev1 AUTH=SCRAM-SHA-1-PLUS AUTH=SCRAM-SHA-1",
      0u, EVERY_MECHANISM, 0u, "fred", "pw", NULL, false,
      D_IMAP_OK, D_IMAP_AUTH_SCRAM_SHA_1,
      "and without it otherwise" },
    { "IMAP4rev1 AUTH=PLAIN AUTH=LOGIN",
      0u, EVERY_MECHANISM, 0u, "fred", "pw", NULL, true,
      D_IMAP_OK, D_IMAP_AUTH_PLAIN,
      "PLAIN before SASL LOGIN" },
    { "IMAP4rev1 AUTH=PLAIN AUTH=LOGIN",
      1u << D_IMAP_AUTH_LOGIN, EVERY_MECHANISM, 0u, "fred", "pw", NULL, true,
      D_IMAP_OK, D_IMAP_AUTH_LOGIN,
      "SASL LOGIN when it alone is permitted" },
    { "IMAP4rev1 AUTH=PLAIN AUTH=LOGIN",
      1u << D_IMAP_AUTH_LOGIN_COMMAND, EVERY_MECHANISM, 0u,
      "fred", "pw", NULL, true,
      D_IMAP_OK, D_IMAP_AUTH_LOGIN_COMMAND,
      "and the LOGIN command likewise" },
    { "IMAP4rev1 AUTH=PLAIN",
      0u, EVERY_MECHANISM, 0u, NULL, "pw", NULL, true,
      D_IMAP_ERROR_UNSUPPORTED, -1,
      "a password without a username serves nothing" }
};

/*
d_tests_imap_tags_counter
  The tagger's counter.
  Tests the following:
  - tags are zero-padded to four digits, widening past 9999
  - the counter wraps after 4294967295 to 1
*/
static
bool
d_tests_imap_tags_counter(
    struct dj_test_suite* _suite
)
{
    struct dj_imap_tagger tagger = { .next = 0u };
    struct dj_imap_tag    tag    = { .length = 0u };
    bool                  result = true;

    (void)d_imap_tagger_init(&tagger,
                             d_pack_text_from_cstr("x"));
    tagger.next = 9999u;
    (void)d_imap_tagger_next(&tagger,
                             &tag);

    const bool four = (strcmp(tag.text,
                              "x9999") == 0);

    (void)d_imap_tagger_next(&tagger,
                             &tag);

    const bool five = (strcmp(tag.text,
                              "x10000") == 0);

    tagger.next = 4294967295u;
    (void)d_imap_tagger_next(&tagger,
                             &tag);

    const bool last = ( (strcmp(tag.text,
                                "x4294967295") == 0) &&
                        (tag.length == 11u) );

    (void)d_imap_tagger_next(&tagger,
                             &tag);

    const bool wrapped = (strcmp(tag.text,
                                 "x0001") == 0);

    result = D_TESTS_NET_ASSERT(( (four) &&
                                  (five) ),
                                "d_imap_tagger_next",
                                "four digits, widening as needed",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(( (last) &&
                                  (wrapped) ),
                                "d_imap_tagger_next",
                                "after 4294967295 the counter wraps to 1",
                                _suite) && result;

    return result;
}

/*
d_tests_imap_tags_refusals
  What a tagger refuses.
  Tests the following:
  - prefixes a tag may not hold: ASTRING-CHARs but +, up to eight
  - NULL and a corrupt tagger
*/
static
bool
d_tests_imap_tags_refusals(
    struct dj_test_suite* _suite
)
{
    struct dj_imap_tagger tagger   = { .next = 0u };
    struct dj_imap_tag    tag      = { .length = 0u };
    const size_t          count    = sizeof(dj_internal_prefixes) /
                                     sizeof(dj_internal_prefixes[0]);
    bool                  prefixes = true;
    bool                  result   = true;

    // each prefix, taken or refused
    for (size_t i = 0u; i < count; ++i)
    {
        const enum dj_imap_error error = d_imap_tagger_init(
            &tagger,
            d_pack_text_from_cstr(dj_internal_prefixes[i].prefix));

        prefixes = ( ( (error == D_IMAP_OK) ==
                      dj_internal_prefixes[i].taken ) &&
                     (prefixes) );
    }

    (void)d_imap_tagger_init(&tagger,
                             d_pack_text_from_cstr("A"));

    const bool nulls =
        ( (d_imap_tagger_init(NULL,
                              d_pack_text_from_cstr("A")) ==
           D_IMAP_ERROR_INVALID_ARGUMENT)  &&
          (d_imap_tagger_next(NULL,
                              &tag) ==
           D_IMAP_ERROR_INVALID_ARGUMENT)  &&
          (d_imap_tagger_next(&tagger,
                              NULL) ==
           D_IMAP_ERROR_INVALID_ARGUMENT) );

    tagger.prefix_length = D_IMAP_TAG_PREFIX_MAX + 1u;

    const bool corrupt = (d_imap_tagger_next(&tagger,
                                             &tag) ==
                          D_IMAP_ERROR_INVALID_ARGUMENT);

    result = D_TESTS_NET_ASSERT(prefixes,
                                "d_imap_tagger_init",
                                "takes ASTRING-CHARs but +, up to eight",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(( (nulls) &&
                                  (corrupt) ),
                                "d_imap_tagger_next",
                                "refuses NULL and a corrupt tagger",
                                _suite) && result;

    return result;
}

/*
d_tests_imap_tags
  Tags.
  Tests the following:
  - an empty prefix is "A", and tags count from 0001
  - the counter widens past 9999 and wraps after 4294967295
  - prefixes a tag may not hold, NULL and corrupt arguments are refused
  - a tag's text is a view of it, and a tag matches only its exact echo
*/
bool
d_tests_imap_tags(
    struct dj_test_suite* _suite
)
{
    struct dj_imap_tagger tagger = { .next = 0u };
    struct dj_imap_tag    first  = { .length = 0u };
    struct dj_imap_tag    second = { .length = 0u };
    bool                  result = true;

    const bool issued =
        ( (d_imap_tagger_init(&tagger,
                              d_pack_text_from_cstr("")) == D_IMAP_OK)  &&
          (d_imap_tagger_next(&tagger,
                              &first) == D_IMAP_OK)                     &&
          (d_imap_tagger_next(&tagger,
                              &second) == D_IMAP_OK)                    &&
          (strcmp(first.text,
                  "A0001") == 0)                                        &&
          (first.length == 5u)                                          &&
          (strcmp(second.text,
                  "A0002") == 0) );
    const bool viewed =
        ( (d_tests_imap_span_is(d_imap_tag_text(&first),
                                "A0001")) &&
          (d_imap_tag_text(NULL).length == 0u) );
    const bool matched =
        ( (d_imap_tag_matches(&first,
                              d_pack_text_from_cstr("A0001")))    &&
          (!d_imap_tag_matches(&first,
                               d_pack_text_from_cstr("a0001")))   &&
          (!d_imap_tag_matches(&first,
                               d_pack_text_from_cstr("A00011")))  &&
          (!d_imap_tag_matches(&first,
                               d_pack_text_from_cstr("")))        &&
          (!d_imap_tag_matches(NULL,
                               d_pack_text_from_cstr("A0001"))) );

    result = D_TESTS_NET_ASSERT(issued,
                                "d_imap_tagger_next",
                                "an empty prefix issues A0001, then A0002",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(viewed,
                                "d_imap_tag_text",
                                "views the tag, and a NULL tag as empty",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(matched,
                                "d_imap_tag_matches",
                                "only the tag's exact echo, case and all",
                                _suite) && result;
    result = d_tests_imap_tags_counter(_suite) && result;
    result = d_tests_imap_tags_refusals(_suite) && result;

    return result;
}

/**
 * @brief The block a row describes, validated.
 *
 * @param[in] _row  the row.
 * @return the validation's result.
 */
static
enum dj_imap_error
d_tests_imap_options_row(
    const struct dj_tests_imap_options_case* _row
)
{
    struct dj_imap_options options = { .literal_limit = 0u };

    d_imap_options_init(&options);
    options.security        = _row->security;
    options.port            = _row->port;
    options.auth_mechanisms = _row->mechanisms;
    options.flags           = _row->flags;
    options.host            = d_pack_text_from_cstr(_row->host);
    options.username        = d_pack_text_from_cstr(_row->username);
    options.password        = d_pack_text_from_cstr(_row->password);
    options.token           = d_pack_text_from_cstr(_row->token);

    return d_imap_options_validate(&options);
}

/*
d_tests_imap_options_credentials
  The options' credentials.
  Tests the following:
  - a NUL in any of the four credentials is refused
  - a NULL block is refused
*/
static
bool
d_tests_imap_options_credentials(
    struct dj_test_suite* _suite
)
{
    struct dj_imap_options    options = { .literal_limit = 0u };
    const struct dj_pack_text nul     = d_pack_text_from_span("a\0b",
                                                              3u);
    bool                      refused = true;

    // each credential in turn holds the NUL
    for (int which = 0; which < 4; ++which)
    {
        d_imap_options_init(&options);
        options.host     = d_pack_text_from_cstr(dj_internal_host);
        options.username = (which == 0) ? nul : d_pack_text_from_cstr("fred");
        options.password = (which == 1) ? nul : d_pack_text_from_cstr("pw");
        options.token    = (which == 2) ? nul : d_pack_text_from_cstr("");
        options.authzid  = (which == 3) ? nul : d_pack_text_from_cstr("");
        refused = ( (d_imap_options_validate(&options) ==
                     D_IMAP_ERROR_INVALID_ARGUMENT) &&
                    (refused) );
    }

    refused = ( (d_imap_options_validate(NULL) ==
                 D_IMAP_ERROR_INVALID_ARGUMENT) &&
                (refused) );

    return D_TESTS_NET_ASSERT(refused,
                              "d_imap_options_validate",
                              "no NUL in a credential, and no NULL block",
                              _suite);
}

/*
d_tests_imap_options_ports
  The port to connect to.
  Tests the following:
  - an explicit port, else the mode's default
  - 0 for a port or a mode out of range
  - the modes' defaults: 993 for implicit TLS, 143 otherwise
*/
static
bool
d_tests_imap_options_ports(
    struct dj_test_suite* _suite
)
{
    struct dj_imap_options options = { .literal_limit = 0u };
    bool                   result  = true;

    d_imap_options_init(&options);

    const bool tls = (d_imap_options_port(&options) == D_IMAP_PORT_TLS);

    options.security = D_IMAP_SECURITY_STARTTLS;

    const bool plain = (d_imap_options_port(&options) == D_IMAP_PORT);

    options.port = 1993u;

    const bool explicit_port = (d_imap_options_port(&options) == 1993u);

    options.port = 65536u;

    const bool high = (d_imap_options_port(&options) == 0u);

    options.port     = 0u;
    options.security = D_IMAP_SECURITY_COUNT;

    const bool unknown = ( (d_imap_options_port(&options) == 0u) &&
                           (d_imap_options_port(NULL) == 0u) );
    const bool defaults =
        ( (d_imap_security_default_port(D_IMAP_SECURITY_TLS) == 993u)       &&
          (d_imap_security_default_port(D_IMAP_SECURITY_STARTTLS) == 143u)  &&
          (d_imap_security_default_port(
               D_IMAP_SECURITY_OPPORTUNISTIC) == 143u)                      &&
          (d_imap_security_default_port(D_IMAP_SECURITY_NONE) == 143u)      &&
          (d_imap_security_default_port(
               (enum dj_imap_security)D_IMAP_SECURITY_COUNT) == 0u) );

    result = D_TESTS_NET_ASSERT(( (tls)    &&
                                  (plain)  &&
                                  (explicit_port) ),
                                "d_imap_options_port",
                                "an explicit port, else the mode's default",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(( (high) &&
                                  (unknown) ),
                                "d_imap_options_port",
                                "0 for a port or mode out of range",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(defaults,
                                "d_imap_security_default_port",
                                "993 for implicit TLS, 143 otherwise",
                                _suite) && result;

    return result;
}

/*
d_tests_imap_options
  Options.
  Tests the following:
  - init zeroes every field, the secure defaults, and ignores NULL
  - validate's every check, one change at a time
  - a NUL in a credential, and a NULL block, are refused
  - the port resolves to the explicit one or the mode's default
*/
bool
d_tests_imap_options(
    struct dj_test_suite* _suite
)
{
    struct dj_imap_options options = { .literal_limit = 7u,
                                      .port          = 7u,
                                      .security      = 2,
                                      .flags         = 7u };
    const size_t           count   = sizeof(dj_internal_options) /
                                     sizeof(dj_internal_options[0]);
    bool                   result  = true;

    d_imap_options_init(NULL);
    d_imap_options_init(&options);

    const bool zeroed = ( (options.literal_limit == 0u)  &&
                          (options.port == 0u)           &&
                          (options.security == 0)        &&
                          (options.flags == 0u)          &&
                          (options.host.length == 0u) );

    result = D_TESTS_NET_ASSERT(zeroed,
                                "d_imap_options_init",
                                "zeroes every field, and ignores NULL",
                                _suite) && result;

    // each change, validated
    for (size_t i = 0u; i < count; ++i)
    {
        result = D_TESTS_NET_ASSERT(
                     (d_tests_imap_options_row(&dj_internal_options[i]) ==
                      dj_internal_options[i].error),
                     "d_imap_options_validate",
                     dj_internal_options[i].what,
                     _suite) && result;
    }

    result = d_tests_imap_options_credentials(_suite) && result;
    result = d_tests_imap_options_ports(_suite) && result;

    return result;
}

/**
 * @brief A row's choice: its capabilities parsed and its options built, then
 *        the mechanism chosen compared with the row's.
 *
 * @param[in] _row  the row.
 * @return true when it held; false otherwise.
 */
static
bool
d_tests_imap_auth_row(
    const struct dj_tests_imap_auth_case* _row
)
{
    struct dj_imap_options      options      = { .literal_limit = 0u };
    struct dj_imap_capabilities capabilities = { .set = 0u };
    enum dj_imap_auth_mechanism chosen       = D_IMAP_AUTH_LOGIN_COMMAND;

    d_imap_options_init(&options);
    options.host            = d_pack_text_from_cstr(dj_internal_host);
    options.auth_mechanisms = _row->permitted;
    options.flags           = _row->flags;
    options.username        = d_pack_text_from_cstr(_row->username);
    options.password        = d_pack_text_from_cstr(_row->password);
    options.token           = d_pack_text_from_cstr(_row->token);

    const bool parsed =
        (d_imap_capabilities_parse(d_pack_text_from_cstr(_row->capabilities),
                                   &capabilities) == D_IMAP_OK);
    const enum dj_imap_error error = d_imap_auth_select(&options,
                                                        capabilities,
                                                        _row->supported,
                                                        _row->secure,
                                                        &chosen);

    return ( (parsed)                &&
             (error == _row->error)  &&
             ( (_row->chosen < 0) ||
               ((int)chosen == _row->chosen) ) );
}

/*
d_tests_imap_auth_select
  Choosing a mechanism.
  Tests the following:
  - the strongest permitted, supported and advertised mechanism the
    credentials serve is chosen, in imap.h's order
  - channel binding needs TLS, and so do the mechanisms that expose a
    password or token, unless the options allow cleartext
  - LOGINDISABLED rules out the LOGIN command
  - GSSAPI, EXTERNAL, ANONYMOUS and the weak mechanisms need naming
  - NULL arguments are refused
*/
bool
d_tests_imap_auth_select(
    struct dj_test_suite* _suite
)
{
    struct dj_imap_options      options      = { .literal_limit = 0u };
    struct dj_imap_capabilities capabilities = { .set = 0u };
    enum dj_imap_auth_mechanism chosen       = D_IMAP_AUTH_LOGIN_COMMAND;
    const size_t                count        = sizeof(dj_internal_choices) /
                                               sizeof(dj_internal_choices[0]);
    bool                        result       = true;

    // each advertisement and set of credentials
    for (size_t i = 0u; i < count; ++i)
    {
        result =
            D_TESTS_NET_ASSERT(d_tests_imap_auth_row(&dj_internal_choices[i]),
                               "d_imap_auth_select",
                               dj_internal_choices[i].what,
                               _suite) && result;
    }

    d_imap_options_init(&options);

    const bool nulls =
        ( (d_imap_auth_select(NULL,
                              capabilities,
                              (uint32_t)EVERY_MECHANISM,
                              true,
                              &chosen) == D_IMAP_ERROR_INVALID_ARGUMENT) &&
          (d_imap_auth_select(&options,
                              capabilities,
                              (uint32_t)EVERY_MECHANISM,
                              true,
                              NULL) == D_IMAP_ERROR_INVALID_ARGUMENT) );

    result = D_TESTS_NET_ASSERT(nulls,
                                "d_imap_auth_select",
                                "refuses NULL options or out-pointer",
                                _suite) && result;

    return result;
}
