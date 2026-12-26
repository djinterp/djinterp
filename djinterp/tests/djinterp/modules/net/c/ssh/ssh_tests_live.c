/*******************************************************************************
* djinterp [net]                                                ssh_tests_live.c
*
* SSH's client, over the default engine, against a real server the environment
* names, such as OpenSSH's sshd: a host's key judged under each policy, logins
* by key, what commands print and how they end, streams larger than a window,
* a connection the server makes, and a deadline that passes.
*   DJINTERP_TEST_SSH_HOST and _PORT name the server, _USER the account, and
* _KEY a private key file it takes; _LOCKED_KEY names another it takes, under
* the passphrase _PASSPHRASE. The server offers logins by key alone, lets a
* connection be forwarded, and has a POSIX shell. scripts/ci/sshd_up.sh starts
* OpenSSH's so and prints them. Without them the tests fail: they are a program
* of their own, c_net_ssh_live_tests, labelled needs-server, which a run
* without servers leaves out (ctest -LE needs-server), and a run with them must
* not pass while testing nothing.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/ssh/ssh_tests_live.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./ssh_tests.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdio.h>    // FILE, fclose, fputs, fread, snprintf
#include <stdlib.h>   // strtoul
#include <string.h>   // memset, strchr, strcmp, strlen, strncmp
#include <time.h>     // difftime, time, time_t
// djinterp
#include "../../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_copy
#include "../../../../../../inc/djinterp/c/filesys/file_desc.h"  // d_file_close_fd
#include "../../../../../../inc/djinterp/c/filesys/file_dir.h"   // d_dir_entry_path
#include "../../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_open_stream
#include "../../../../../../inc/djinterp/c/filesys/file_ops.h"   // d_file_remove
#include "../../../../../../inc/djinterp/c/filesys/file_temp.h"  // d_dir_temp, d_file_temp_create
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_auth.h"  // d_ssh_authenticate
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_channel.h"  // d_ssh_channel_*
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_session.h"  // d_ssh_*
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"  // d_tcp_connect
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


// dj_tests_ssh_live
//   struct: what the environment names, and the known_hosts file the tests
// write, a new one in the directory for temporary files.
struct dj_tests_ssh_live
{
    char         host[256];
    unsigned int port;
    char         user[128];
    char         key[1024];
    char         locked_key[1024];
    char         passphrase[128];
    char         hosts[1024];
};

// dj_tests_ssh_live_session
//   struct: a session over a TCP connection of its own. It must not move once
// opened.
struct dj_tests_ssh_live_session
{
    struct dj_tcp_connection transport;
    struct dj_ssh_session    session;
};

// dj_tests_ssh_live_ran
//   struct: what a command gave: how much on each stream, the first bytes of
// each, whether standard output was the pattern a test sent, and its status.
struct dj_tests_ssh_live_ran
{
    size_t out;
    size_t err;
    char   out_text[64];
    char   err_text[64];
    bool   pattern;
    int    status;
};

// dj_tests_ssh_live_decision
//   struct: the answer to a host no file records, and whether to record it.
struct dj_tests_ssh_live_decision
{
    bool accept;
    bool remember;
    bool asked;  // with a type and an OpenSSH fingerprint
};

/**
 * @brief The pattern the streams' tests send: the byte at an offset, which no
 *        block lost, repeated or out of place leaves as it was.
 *
 * @param[in] _at  the offset.
 * @return the byte.
 */
static
unsigned char
d_tests_ssh_live_byte(
    size_t _at
)
{
    return (unsigned char)((_at * 7u) + (_at >> 9));
}

/**
 * @brief Opens a TCP connection to the server and a session over it.
 *
 * @param[in]  _live        the server.
 * @param[out] _open        the session; closing it is safe whatever this gives.
 * @param[in]  _policy      how the host's key is judged, by `_live->hosts`.
 * @param[in]  _timeout_ms  the session's deadline.
 * @param[in]  _decision    the answer under D_SSH_HOST_KEY_CALLBACK, or NULL.
 * @param[in]  _decide      its function, or NULL.
 * @return what d_ssh_connect gives, or the first failure before it.
 */
static
enum dj_ssh_error
d_tests_ssh_live_open(
    const struct dj_tests_ssh_live*    _live,
    struct dj_tests_ssh_live_session*  _open,
    enum dj_ssh_host_key_policy        _policy,
    unsigned int                       _timeout_ms,
    struct dj_tests_ssh_live_decision* _decision,
    fn_ssh_host_key_decision           _decide
)
{
    struct dj_net_endpoint endpoint = { 0 };
    struct dj_ssh_options  options  = d_ssh_options_default();
    struct dj_pack_text    host     = { _live->host, strlen(_live->host) };

    memset(&_open->session,
           0,
           sizeof(_open->session));
    d_tcp_connection_init(&_open->transport);
    d_net_endpoint_init(&endpoint);

    if ( (d_net_endpoint_set(&endpoint,
                             host,
                             (dj_net_port)_live->port,
                             D_NET_PROTOCOL_TCP) != D_NET_OK)  ||
         (d_tcp_connect(&_open->transport,
                        &endpoint,
                        NULL) != D_NET_OK) )
    {
        return D_SSH_ERROR_TRANSPORT;
    }

    options.host               = _live->host;
    options.port               = _live->port;
    options.host_key_policy    = _policy;
    options.known_hosts        = _live->hosts;
    options.system_known_hosts = NULL;
    options.timeout_ms         = _timeout_ms;
    options.decide             = _decide;
    options.decide_context     = _decision;

    const enum dj_ssh_error status =
        d_ssh_init(&_open->session,
                   &options,
                   (dj_ssh_socket)d_tcp_connection_native(&_open->transport),
                   false);

    return (status == D_SSH_OK) ? d_ssh_connect(&_open->session)
                                : status;
}

/**
 * @brief Ends a session, then its TCP connection.
 *
 * @param[in,out] _open  the session, in whatever state.
 */
static
void
d_tests_ssh_live_close(
    struct dj_tests_ssh_live_session* _open
)
{
    (void)d_ssh_disconnect(&_open->session,
                           "the test is over");
    d_ssh_destroy(&_open->session);
    d_tcp_connection_close(&_open->transport);

    return;
}

/**
 * @brief Logs in with a private key file.
 *
 * @param[in]     _live        the account.
 * @param[in,out] _open        the session.
 * @param[in]     _key         the file, or NULL for no credential at all.
 * @param[in]     _passphrase  its passphrase, or NULL.
 * @return what d_ssh_authenticate gives.
 */
static
enum dj_ssh_error
d_tests_ssh_live_login(
    const struct dj_tests_ssh_live*   _live,
    struct dj_tests_ssh_live_session* _open,
    const char*                       _key,
    const char*                       _passphrase
)
{
    struct dj_ssh_credentials credentials = d_ssh_credentials_default();

    credentials.user        = _live->user;
    credentials.use_agent   = false;
    credentials.private_key = _key;
    credentials.passphrase  = _passphrase;

    return d_ssh_authenticate(&_open->session,
                              &credentials);
}

/**
 * @brief Opens a session that trusts any key, and logs in: what the tests of
 *        channels begin with.
 *
 * @param[in]  _live        the server and account.
 * @param[out] _open        the session.
 * @param[in]  _timeout_ms  its deadline.
 * @return true when logged in; false otherwise.
 */
static
bool
d_tests_ssh_live_ready(
    const struct dj_tests_ssh_live*   _live,
    struct dj_tests_ssh_live_session* _open,
    unsigned int                      _timeout_ms
)
{
    return ( (d_tests_ssh_live_open(_live,
                                    _open,
                                    D_SSH_HOST_KEY_INSECURE_ACCEPT_ANY,
                                    _timeout_ms,
                                    NULL,
                                    NULL) == D_SSH_OK)   &&
             (d_tests_ssh_live_login(_live,
                                     _open,
                                     _live->key,
                                     NULL) == D_SSH_OK)  &&
             (d_ssh_is_authenticated(&_open->session)) );
}

/**
 * @brief Reads one of a channel's streams to its end.
 *
 * @param[in,out] _channel  the channel.
 * @param[in]     _stream   the stream.
 * @param[out]    _text     receives its first bytes, terminated.
 * @param[in]     _room     the size of `_text`.
 * @param[out]    _count    receives how many bytes came.
 * @param[out]    _pattern  receives whether they were d_tests_ssh_live_byte's.
 * @return true when the stream ended; false when a read failed.
 */
static
bool
d_tests_ssh_live_drain(
    struct dj_ssh_channel* _channel,
    enum dj_ssh_stream     _stream,
    char*                  _text,
    size_t                 _room,
    size_t*                _count,
    bool*                  _pattern
)
{
    static unsigned char buffer[65536] = { 0 };
    size_t               got           = 0u;
    enum dj_ssh_error    status        = D_SSH_OK;

    *_count   = 0u;
    *_pattern = true;
    memset(_text,
           0,
           _room);

    // until the stream ends, or the session does
    while ((status = d_ssh_channel_read(_channel,
                                        _stream,
                                        buffer,
                                        sizeof(buffer),
                                        &got)) == D_SSH_OK)
    {
        for (size_t i = 0u; i < got; ++i)
        {
            const size_t at = *_count + i;

            *_pattern = ( (*_pattern) &&
                          (buffer[i] == d_tests_ssh_live_byte(at)) );

            if (at < (_room - 1u))
            {
                _text[at] = (char)buffer[i];
            }
        }

        *_count += got;
    }

    return (status == D_SSH_ERROR_CLOSED);
}

/**
 * @brief Runs a command to its end: writes its input, reads both streams, and
 *        asks for its status.
 *
 * @param[in,out] _open     the session.
 * @param[in]     _command  the command.
 * @param[in]     _in       its input; may be NULL when `_size` is 0.
 * @param[in]     _size     its length.
 * @param[out]    _ran      what it gave.
 * @return true when every step went through; false otherwise.
 */
static
bool
d_tests_ssh_live_run(
    struct dj_tests_ssh_live_session* _open,
    const char*                       _command,
    const void*                       _in,
    size_t                            _size,
    struct dj_tests_ssh_live_ran*     _ran
)
{
    struct dj_ssh_channel channel = { .exit_status = 0 };
    bool                  ignored = false;
    const bool            through =
        ( (d_ssh_channel_open(&_open->session,
                              &channel) == D_SSH_OK)      &&
          (d_ssh_channel_exec(&channel,
                              _command) == D_SSH_OK)      &&
          (d_ssh_channel_write(&channel,
                               _in,
                               _size) == D_SSH_OK)        &&
          (d_ssh_channel_send_eof(&channel) == D_SSH_OK)  &&
          (d_tests_ssh_live_drain(&channel,
                                  D_SSH_STREAM_STDOUT,
                                  _ran->out_text,
                                  sizeof(_ran->out_text),
                                  &_ran->out,
                                  &_ran->pattern))        &&
          (d_tests_ssh_live_drain(&channel,
                                  D_SSH_STREAM_STDERR,
                                  _ran->err_text,
                                  sizeof(_ran->err_text),
                                  &_ran->err,
                                  &ignored))              &&
          (d_ssh_channel_exit_status(&channel) == -1)     &&
          (d_ssh_channel_close(&channel) == D_SSH_OK) );

    _ran->status = d_ssh_channel_exit_status(&channel);
    d_ssh_channel_free(&channel);

    return through;
}

/*
d_tests_ssh_live_decide
  The function of D_SSH_HOST_KEY_CALLBACK: answers as its context says, and
notes that it was given a key's type and a fingerprint in OpenSSH's form.
*/
static
bool
d_tests_ssh_live_decide(
    void*        _context,
    const char*  _host,
    unsigned int _port,
    const char*  _key_type,
    const char*  _fingerprint,
    bool*        _remember
)
{
    struct dj_tests_ssh_live_decision* const decision = _context;

    decision->asked = ( (_host[0] != '\0')      &&
                        (_port != 0u)           &&
                        (_key_type[0] != '\0')  &&
                        (strncmp(_fingerprint,
                                 "SHA256:",
                                 7u) == 0) );
    *_remember      = decision->remember;

    return decision->accept;
}

/**
 * @brief Writes the known_hosts file: a text, then a text.
 *
 * @param[in] _live   whose file.
 * @param[in] _first  the first text.
 * @param[in] _then   the second.
 * @return true when written; false otherwise.
 */
static
bool
d_tests_ssh_live_hosts_write(
    const struct dj_tests_ssh_live* _live,
    const char*                     _first,
    const char*                     _then
)
{
    FILE* const stream = d_file_open_stream(_live->hosts,
                                            "wb");

    if (!stream)
    {
        return false;
    }

    const bool written = ( (fputs(_first,
                                  stream) >= 0) &&
                           (fputs(_then,
                                  stream) >= 0) );

    return ( (fclose(stream) == 0) &&
             (written) );
}

/**
 * @brief Reads the known_hosts file, of less than `_room` bytes.
 *
 * @param[in]  _live  whose file.
 * @param[out] _text  receives it, terminated; empty when there is none.
 * @param[in]  _room  the size of `_text`.
 */
static
void
d_tests_ssh_live_hosts_read(
    const struct dj_tests_ssh_live* _live,
    char*                           _text,
    size_t                          _room
)
{
    FILE* const stream = d_file_open_stream(_live->hosts,
                                            "rb");
    size_t      got    = 0u;

    if (stream)
    {
        got = fread(_text,
                    1u,
                    _room - 1u,
                    stream);
        (void)fclose(stream);
    }

    _text[got] = '\0';

    return;
}

/**
 * @brief Connects under a policy, and lets go: whether it went, and what the
 *        file said of the key.
 *
 * @param[in] _live      the server.
 * @param[in] _policy    the policy.
 * @param[in] _decision  the answer under D_SSH_HOST_KEY_CALLBACK, or NULL.
 * @param[in] _want      the status expected.
 * @param[in] _match     the verdict expected.
 * @return true when both were as expected, a refusal having failed the session;
 *         false otherwise.
 */
static
bool
d_tests_ssh_live_judged(
    const struct dj_tests_ssh_live*    _live,
    enum dj_ssh_host_key_policy        _policy,
    struct dj_tests_ssh_live_decision* _decision,
    enum dj_ssh_error                  _want,
    enum dj_ssh_host_match             _match
)
{
    struct dj_tests_ssh_live_session open;
    const enum dj_ssh_error          status =
        d_tests_ssh_live_open(_live,
                              &open,
                              _policy,
                              30000u,
                              _decision,
                              (_decision) ? d_tests_ssh_live_decide : NULL);
    const bool                       judged =
        ( (status == _want)                                &&
          (d_ssh_host_key_match(&open.session) == _match)  &&
          (d_ssh_get_state(&open.session) ==
               ((_want == D_SSH_OK) ? D_SSH_STATE_VERIFIED
                                    : D_SSH_STATE_FAILED)) );

    d_tests_ssh_live_close(&open);

    return judged;
}

/*
d_tests_ssh_live_hosts
  A host's key, judged under each policy.
  Tests the following:
  - a host no file records is refused under STRICT and by a callback that says
    no; one that says yes, once, records nothing; ACCEPT_NEW records it, and
    STRICT then knows it
  - a host recorded with another key is refused under ACCEPT_NEW, and so is a
    key marked @revoked; INSECURE_ACCEPT_ANY asks no file
*/
static
bool
d_tests_ssh_live_hosts(
    struct dj_test_suite*           _suite,
    const struct dj_tests_ssh_live* _live
)
{
    static const char                 OTHER[] =
        " ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAICEiIyQlJicoKSorLC0uLzAxMjM0NTY3"
        "ODk6Ozw9Pj9A\n";
    struct dj_tests_ssh_live_decision no      = { false, false, false };
    struct dj_tests_ssh_live_decision once    = { true, false, false };
    char                              text[4096] = { 0 };
    char                              name[300]  = { 0 };
    bool                              result     = true;

    (void)snprintf(name,
                   sizeof(name),
                   "[%s]:%u",
                   _live->host,
                   _live->port);

    const bool refused = ( (d_tests_ssh_live_hosts_write(_live,
                                                         "",
                                                         ""))  &&
                           (d_tests_ssh_live_judged(
                                _live,
                                D_SSH_HOST_KEY_STRICT,
                                NULL,
                                D_SSH_ERROR_HOST_UNKNOWN,
                                D_SSH_HOST_UNKNOWN))           &&
                           (d_tests_ssh_live_judged(
                                _live,
                                D_SSH_HOST_KEY_CALLBACK,
                                &no,
                                D_SSH_ERROR_HOST_UNKNOWN,
                                D_SSH_HOST_UNKNOWN))           &&
                           (no.asked) );

    result = D_TESTS_NET_ASSERT(refused,
                                "host keys",
                                "an unrecorded host refused",
                                _suite) && result;

    const bool accepted = d_tests_ssh_live_judged(_live,
                                                  D_SSH_HOST_KEY_CALLBACK,
                                                  &once,
                                                  D_SSH_OK,
                                                  D_SSH_HOST_UNKNOWN);

    d_tests_ssh_live_hosts_read(_live,
                                text,
                                sizeof(text));
    result = D_TESTS_NET_ASSERT( (accepted)    &&
                                 (once.asked)  &&
                                 (text[0] == '\0'),
                                "host keys",
                                "one accepted once and not recorded",
                                _suite) && result;

    const bool recorded = ( (d_tests_ssh_live_judged(
                                 _live,
                                 D_SSH_HOST_KEY_ACCEPT_NEW,
                                 NULL,
                                 D_SSH_OK,
                                 D_SSH_HOST_UNKNOWN)) &&
                            (d_tests_ssh_live_judged(
                                 _live,
                                 D_SSH_HOST_KEY_STRICT,
                                 NULL,
                                 D_SSH_OK,
                                 D_SSH_HOST_KNOWN)) );

    result = D_TESTS_NET_ASSERT(recorded,
                                "host keys",
                                "one recorded when new, and known then",
                                _suite) && result;
    d_tests_ssh_live_hosts_read(_live,
                                text,
                                sizeof(text));

    // the server's own key, after the name it was recorded under
    const char* const key     = strchr(text,
                                       ' ');
    const bool        changed = ( (key != NULL)              &&
                                  (d_tests_ssh_live_hosts_write(
                                       _live,
                                       "@revoked *",
                                       (key) ? key : ""))    &&
                                  (d_tests_ssh_live_judged(
                                       _live,
                                       D_SSH_HOST_KEY_ACCEPT_NEW,
                                       NULL,
                                       D_SSH_ERROR_HOST_REVOKED,
                                       D_SSH_HOST_REVOKED))  &&
                                  (d_tests_ssh_live_hosts_write(
                                       _live,
                                       (_live->port == 22u) ? _live->host
                                                            : name,
                                       OTHER))               &&
                                  (d_tests_ssh_live_judged(
                                       _live,
                                       D_SSH_HOST_KEY_ACCEPT_NEW,
                                       NULL,
                                       D_SSH_ERROR_HOST_CHANGED,
                                       D_SSH_HOST_CHANGED)) );

    result = D_TESTS_NET_ASSERT(changed,
                                "host keys",
                                "a key revoked, and one changed, refused",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_ssh_live_judged(
                                    _live,
                                    D_SSH_HOST_KEY_INSECURE_ACCEPT_ANY,
                                    NULL,
                                    D_SSH_OK,
                                    D_SSH_HOST_UNKNOWN),
                                "host keys",
                                "no file asked under INSECURE_ACCEPT_ANY",
                                _suite) && result;

    return result;
}

/*
d_tests_ssh_live_logins
  Logins by key.
  Tests the following:
  - before one, a channel is refused as out of turn
  - no key file, and a wrong passphrase, are D_SSH_ERROR_KEY; no credential, and
    a password a server of keys alone does not ask for, are
    D_SSH_ERROR_NO_AUTH_METHOD; and the session stays open to another try
  - the right passphrase, then, logs in; and a second login is out of turn
*/
static
bool
d_tests_ssh_live_logins(
    struct dj_test_suite*           _suite,
    const struct dj_tests_ssh_live* _live
)
{
    struct dj_tests_ssh_live_session open;
    struct dj_ssh_channel            channel     = { .exit_status = 0 };
    struct dj_ssh_credentials        credentials = d_ssh_credentials_default();
    const bool                       opened      =
        (d_tests_ssh_live_open(_live,
                               &open,
                               D_SSH_HOST_KEY_INSECURE_ACCEPT_ANY,
                               30000u,
                               NULL,
                               NULL) == D_SSH_OK);
    bool                             result      = true;

    result = D_TESTS_NET_ASSERT( (opened) &&
                                 (d_ssh_channel_open(&open.session,
                                                     &channel) ==
                                      D_SSH_ERROR_STATE),
                                "logins",
                                "no channel before one",
                                _suite) && result;
    credentials.user      = _live->user;
    credentials.use_agent = false;
    credentials.password  = "a password";

    const bool offered = ( (d_ssh_authenticate(&open.session,
                                               &credentials) ==
                                D_SSH_ERROR_NO_AUTH_METHOD)  &&
                           (d_tests_ssh_live_login(_live,
                                                   &open,
                                                   NULL,
                                                   NULL) ==
                                D_SSH_ERROR_NO_AUTH_METHOD) );

    result = D_TESTS_NET_ASSERT(offered,
                                "logins",
                                "nothing the server asks for",
                                _suite) && result;

    const bool unusable = ( (d_tests_ssh_live_login(
                                 _live,
                                 &open,
                                 "djinterp-no-such-directory/id",
                                 NULL) == D_SSH_ERROR_KEY)  &&
                            (d_tests_ssh_live_login(
                                 _live,
                                 &open,
                                 _live->locked_key,
                                 "not the passphrase") ==
                                 D_SSH_ERROR_KEY)           &&
                            (d_ssh_get_state(&open.session) ==
                                 D_SSH_STATE_VERIFIED) );

    result = D_TESTS_NET_ASSERT(unusable,
                                "logins",
                                "no key file, and a wrong passphrase",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT( (d_tests_ssh_live_login(
                                      _live,
                                      &open,
                                      _live->locked_key,
                                      _live->passphrase) == D_SSH_OK)  &&
                                 (d_ssh_is_authenticated(&open.session)),
                                "logins",
                                "the right passphrase, then",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_ssh_live_login(_live,
                                                       &open,
                                                       _live->key,
                                                       NULL) ==
                                    D_SSH_ERROR_STATE,
                                "logins",
                                "a second is out of turn",
                                _suite) && result;
    d_tests_ssh_live_close(&open);

    return result;
}

/*
d_tests_ssh_live_commands
  Commands, and how they end.
  Tests the following:
  - each stream's bytes, and the status: 0, 7, and 255 where a program gives it
  - a command that a signal killed has none, and reads -1, never 0
  - input reaches the command, and its end does; a command the shell does not
    find ends with 127
  - a channel takes one request
*/
static
bool
d_tests_ssh_live_commands(
    struct dj_test_suite*           _suite,
    const struct dj_tests_ssh_live* _live
)
{
    struct dj_tests_ssh_live_session open;
    struct dj_tests_ssh_live_ran     ran     = { 0 };
    struct dj_ssh_channel            channel = { .exit_status = 0 };
    const bool                       ready   = d_tests_ssh_live_ready(_live,
                                                                      &open,
                                                                      30000u);
    bool                             result  = true;

    result = D_TESTS_NET_ASSERT( (ready)                 &&
                                 (d_tests_ssh_live_run(
                                      &open,
                                      "echo out; echo err >&2; exit 7",
                                      NULL,
                                      0u,
                                      &ran))             &&
                                 (strcmp(ran.out_text,
                                         "out\n") == 0)  &&
                                 (strcmp(ran.err_text,
                                         "err\n") == 0)  &&
                                 (ran.status == 7),
                                "commands",
                                "each stream and the status",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT( (d_tests_ssh_live_run(&open,
                                                       "true",
                                                       NULL,
                                                       0u,
                                                       &ran))  &&
                                 (ran.out + ran.err == 0u)     &&
                                 (ran.status == 0)             &&
                                 (d_tests_ssh_live_run(&open,
                                                       "exit 255",
                                                       NULL,
                                                       0u,
                                                       &ran))  &&
                                 (ran.status == 255),
                                "commands",
                                "0 for success, and 255 as it is",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT( (d_tests_ssh_live_run(&open,
                                                       "kill -KILL $$",
                                                       NULL,
                                                       0u,
                                                       &ran)) &&
                                 (ran.status == -1),
                                "commands",
                                "one killed has no status, and is no success",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT( (d_tests_ssh_live_run(
                                      &open,
                                      "cat; echo -; exit 3",
                                      "in\n",
                                      3u,
                                      &ran))               &&
                                 (strcmp(ran.out_text,
                                         "in\n-\n") == 0)  &&
                                 (ran.status == 3),
                                "commands",
                                "input, and its end",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT( (d_tests_ssh_live_run(
                                      &open,
                                      "djinterp-no-such-command",
                                      NULL,
                                      0u,
                                      &ran))      &&
                                 (ran.out == 0u)  &&
                                 (ran.err > 0u)   &&
                                 (ran.status == 127),
                                "commands",
                                "one the shell does not find",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT( (d_ssh_channel_open(&open.session,
                                                     &channel) ==
                                      D_SSH_OK)           &&
                                 (d_ssh_channel_exec(&channel,
                                                     "true") ==
                                      D_SSH_OK)           &&
                                 (d_ssh_channel_exec(&channel,
                                                     "true") ==
                                      D_SSH_ERROR_STATE)  &&
                                 (d_ssh_channel_subsystem(&channel,
                                                          "sftp") ==
                                      D_SSH_ERROR_STATE),
                                "commands",
                                "one request a channel",
                                _suite) && result;
    d_ssh_channel_free(&channel);
    d_tests_ssh_live_close(&open);

    return result;
}

/*
d_tests_ssh_live_streams
  Streams.
  Tests the following:
  - a MiB sent to a command and back is the same bytes
  - more than a window, 5,000,000 bytes, comes whole; and so does standard
    error, of which standard output's end is read past
  - two channels of a session at once keep to themselves
*/
static
bool
d_tests_ssh_live_streams(
    struct dj_test_suite*           _suite,
    const struct dj_tests_ssh_live* _live
)
{
    static unsigned char             big[1u << 20] = { 0 };
    struct dj_tests_ssh_live_session open;
    struct dj_tests_ssh_live_ran     ran           = { 0 };
    struct dj_ssh_channel            one           = { .exit_status = 0 };
    struct dj_ssh_channel            two           = { .exit_status = 0 };
    char                             of_one[8]     = { 0 };
    char                             of_two[8]     = { 0 };
    size_t                           got_one       = 0u;
    size_t                           got_two       = 0u;
    bool                             result        = true;

    for (size_t i = 0u; i < sizeof(big); ++i)
    {
        big[i] = d_tests_ssh_live_byte(i);
    }

    const bool ready = d_tests_ssh_live_ready(_live,
                                              &open,
                                              60000u);

    result = D_TESTS_NET_ASSERT( (ready)                   &&
                                 (d_tests_ssh_live_run(
                                      &open,
                                      "cat",
                                      big,
                                      sizeof(big),
                                      &ran))               &&
                                 (ran.out == sizeof(big))  &&
                                 (ran.pattern)             &&
                                 (ran.status == 0),
                                "streams",
                                "a MiB there and back",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT( (d_tests_ssh_live_run(
                                      &open,
                                      "head -c 5000000 /dev/zero",
                                      NULL,
                                      0u,
                                      &ran))            &&
                                 (ran.out == 5000000u)  &&
                                 (ran.status == 0)      &&
                                 (d_tests_ssh_live_run(
                                      &open,
                                      "head -c 1000000 /dev/zero >&2; echo ok",
                                      NULL,
                                      0u,
                                      &ran))            &&
                                 (ran.err == 1000000u)  &&
                                 (strcmp(ran.out_text,
                                         "ok\n") == 0),
                                "streams",
                                "more than a window, and standard error",
                                _suite) && result;

    const bool apart = ( (d_ssh_channel_open(&open.session,
                                             &one) == D_SSH_OK)      &&
                         (d_ssh_channel_open(&open.session,
                                             &two) == D_SSH_OK)      &&
                         (d_ssh_channel_exec(&one,
                                             "cat") == D_SSH_OK)     &&
                         (d_ssh_channel_exec(&two,
                                             "cat") == D_SSH_OK)     &&
                         (d_ssh_channel_write(&one,
                                              "one",
                                              3u) == D_SSH_OK)       &&
                         (d_ssh_channel_write(&two,
                                              "two",
                                              3u) == D_SSH_OK)       &&
                         (d_ssh_channel_read(&two,
                                             D_SSH_STREAM_STDOUT,
                                             of_two,
                                             sizeof(of_two) - 1u,
                                             &got_two) == D_SSH_OK)  &&
                         (d_ssh_channel_read(&one,
                                             D_SSH_STREAM_STDOUT,
                                             of_one,
                                             sizeof(of_one) - 1u,
                                             &got_one) == D_SSH_OK)  &&
                         (strcmp(of_one,
                                 "one") == 0)                        &&
                         (strcmp(of_two,
                                 "two") == 0) );

    result = D_TESTS_NET_ASSERT(apart,
                                "streams",
                                "two channels at once",
                                _suite) && result;
    d_ssh_channel_free(&one);
    d_ssh_channel_free(&two);
    d_tests_ssh_live_close(&open);

    return result;
}

/*
d_tests_ssh_live_forwarded
  A connection the server makes.
  Tests the following:
  - one to the server's own port reads its greeting
  - one to a port nothing listens on is refused, and the session goes on
*/
static
bool
d_tests_ssh_live_forwarded(
    struct dj_test_suite*           _suite,
    const struct dj_tests_ssh_live* _live
)
{
    struct dj_tests_ssh_live_session open;
    struct dj_tests_ssh_live_ran     ran      = { 0 };
    struct dj_ssh_channel            channel  = { .exit_status = 0 };
    char                             text[16] = { 0 };
    size_t                           got      = 0u;
    const bool                       ready    = d_tests_ssh_live_ready(_live,
                                                                       &open,
                                                                       30000u);
    bool                             result   = true;

    result = D_TESTS_NET_ASSERT( (ready)                      &&
                                 (d_ssh_channel_open_tcpip(
                                      &open.session,
                                      _live->host,
                                      _live->port,
                                      &channel) == D_SSH_OK)  &&
                                 (d_ssh_channel_read(
                                      &channel,
                                      D_SSH_STREAM_STDOUT,
                                      text,
                                      sizeof(text) - 1u,
                                      &got) == D_SSH_OK)      &&
                                 (strncmp(text,
                                          "SSH-2.0-",
                                          8u) == 0),
                                "a forwarded connection",
                                "to the server itself",
                                _suite) && result;
    d_ssh_channel_free(&channel);
    result = D_TESTS_NET_ASSERT( (d_ssh_channel_open_tcpip(
                                      &open.session,
                                      "127.0.0.1",
                                      1u,
                                      &channel) == D_SSH_ERROR_CHANNEL)  &&
                                 (d_tests_ssh_live_run(&open,
                                                       "echo on",
                                                       NULL,
                                                       0u,
                                                       &ran))            &&
                                 (strcmp(ran.out_text,
                                         "on\n") == 0),
                                "a forwarded connection",
                                "to nothing, and the session goes on",
                                _suite) && result;
    d_ssh_channel_free(&channel);
    d_tests_ssh_live_close(&open);

    return result;
}

/*
d_tests_ssh_live_deadline
  A deadline that passes.
  Tests the following:
  - a read of a command that says nothing is D_SSH_ERROR_TIMED_OUT once the
    session's deadline has passed; it fails the channel, which keeps it, and the
    session, which takes no other; and the command has no status
  - both are released without another such wait, though the command runs on
*/
static
bool
d_tests_ssh_live_deadline(
    struct dj_test_suite*           _suite,
    const struct dj_tests_ssh_live* _live
)
{
    struct dj_tests_ssh_live_session open;
    struct dj_ssh_channel            channel = { .exit_status = 0 };
    struct dj_ssh_channel            other   = { .exit_status = 0 };
    char                             text[8] = { 0 };
    size_t                           got     = 0u;
    const bool                       ready   = d_tests_ssh_live_ready(_live,
                                                                      &open,
                                                                      3000u);
    const bool                       passed  =
        ( (ready)                                                 &&
          (d_ssh_channel_open(&open.session,
                              &channel) == D_SSH_OK)              &&
          (d_ssh_channel_exec(&channel,
                              "sleep 20") == D_SSH_OK)            &&
          (d_ssh_channel_read(&channel,
                              D_SSH_STREAM_STDOUT,
                              text,
                              sizeof(text),
                              &got) == D_SSH_ERROR_TIMED_OUT)     &&
          (channel.state == D_SSH_CHANNEL_FAILED)                 &&
          (channel.failure == D_SSH_ERROR_TIMED_OUT)              &&
          (d_ssh_get_state(&open.session) == D_SSH_STATE_FAILED)  &&
          (d_ssh_channel_open(&open.session,
                              &other) == D_SSH_ERROR_STATE)       &&
          (d_ssh_channel_close(&channel) == D_SSH_OK)             &&
          (d_ssh_channel_exit_status(&channel) == -1) );

    const time_t                     before  = time(NULL);
    bool                             result  = true;

    d_ssh_channel_free(&other);
    d_ssh_channel_free(&channel);
    d_tests_ssh_live_close(&open);

    const bool prompt = (difftime(time(NULL),
                                  before) < 3.0);

    result = D_TESTS_NET_ASSERT(passed,
                                "a deadline",
                                "a silent command, and what is left after it",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(prompt,
                                "a deadline",
                                "released without waiting for another",
                                _suite) && result;

    return result;
}

/**
 * @brief Reads the settings, and claims the known_hosts file.
 *
 * @param[out] _live  receives them.
 * @return true when all are set and the file is there; false otherwise.
 */
static
bool
d_tests_ssh_live_settings(
    struct dj_tests_ssh_live* _live
)
{
    const struct
    {
        const char* name;
        char*       out;
        size_t      room;
    } SETTINGS[] =
    {
        { "DJINTERP_TEST_SSH_HOST",
          _live->host,
          sizeof(_live->host) },
        { "DJINTERP_TEST_SSH_USER",
          _live->user,
          sizeof(_live->user) },
        { "DJINTERP_TEST_SSH_KEY",
          _live->key,
          sizeof(_live->key) },
        { "DJINTERP_TEST_SSH_LOCKED_KEY",
          _live->locked_key,
          sizeof(_live->locked_key) },
        { "DJINTERP_TEST_SSH_PASSPHRASE",
          _live->passphrase,
          sizeof(_live->passphrase) }
    };
    char   port[16]   = { 0 };
    char   base[1024] = { 0 };
    size_t length     = 0u;

    // every setting there, and one that fits
    for (size_t i = 0u; i < (sizeof(SETTINGS) / sizeof(SETTINGS[0])); ++i)
    {
        if ( (d_getenv_copy(SETTINGS[i].name,
                            SETTINGS[i].out,
                            SETTINGS[i].room,
                            &length) != 0) ||
             (length == 0u) )
        {
            return false;
        }
    }

    if (d_getenv_copy("DJINTERP_TEST_SSH_PORT",
                      port,
                      sizeof(port),
                      &length) != 0)
    {
        return false;
    }

    _live->port = (unsigned int)strtoul(port,
                                        NULL,
                                        10);

    if ( (d_dir_temp(base,
                     sizeof(base)) == NULL)            ||
         (d_dir_entry_path(_live->hosts,
                           sizeof(_live->hosts),
                           base,
                           "djsshXXXXXX") == NULL) )
    {
        return false;
    }

    const int descriptor = d_file_temp_create(_live->hosts);

    if (descriptor < 0)
    {
        return false;
    }

    (void)d_file_close_fd(descriptor);

    return (_live->port != 0u);
}

/*
d_tests_ssh_live_section
  c_net_ssh_live_tests' section: opens the ssh module, then each test against
  the real server, in a test of its own. Returns whether every one held.
  Tests the following:
  - every case of CASES, in order, against the server the environment names
*/
bool
d_tests_ssh_live_section(
    struct dj_test_suite* _suite
)
{
    static const struct
    {
        const char* name;
        bool        (*run)(struct dj_test_suite*           _suite,
                           const struct dj_tests_ssh_live* _live);
    } CASES[] =
    {
        { "host keys",              d_tests_ssh_live_hosts },
        { "logins",                 d_tests_ssh_live_logins },
        { "commands",               d_tests_ssh_live_commands },
        { "streams",                d_tests_ssh_live_streams },
        { "a forwarded connection", d_tests_ssh_live_forwarded },
        { "a deadline",             d_tests_ssh_live_deadline }
    };
    struct dj_tests_ssh_live live = { .port = 0u };
    bool                     all  = true;

    (void)d_test_suite_module(_suite,
                              "ssh");
    (void)d_test_suite_describe(_suite,
                                "SSH's client against a real server: the one "
                                "the environment names");

    // nothing to test against, which a run of these tests must not hide
    if (!d_tests_ssh_live_settings(&live))
    {
        (void)d_test_suite_test(_suite,
                                "a real server");

        return D_TESTS_NET_ASSERT(false,
                                  "live SSH",
                                  "DJINTERP_TEST_SSH_HOST, _PORT, _USER, _KEY, "
                                  "_LOCKED_KEY and _PASSPHRASE name a server "
                                  "and an account",
                                  _suite);
    }

    // each case in order, in a test of its own
    for (size_t i = 0u; i < (sizeof(CASES) / sizeof(CASES[0])); ++i)
    {
        (void)d_test_suite_test(_suite,
                                CASES[i].name);

        const bool passed = ( (d_ssh_library_init() == D_SSH_OK) &&
                              (CASES[i].run(_suite,
                                            &live)) );
        all = (passed) && all;
    }

    (void)d_file_remove(live.hosts);
    d_ssh_library_cleanup();

    return all;
}
