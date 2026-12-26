/*******************************************************************************
* djinterp [net]                                                   ssh_libssh2.c
*
*   Definitions for ssh_libssh2.h: the libssh2 engine, an adapter from
* the engine interface to libssh2's blocking API.
*   It works around four libssh2 behaviors. Each call to
* libssh2_userauth_list leaks the previous call's list, so the list is
* asked for once and cached. libssh2_session_free releases libssh2's
* channels but not the wrappers around them, so the engine tracks its
* wrappers. Freeing a channel or a session waits for the server's answer, and
* frees no session when none comes in time, so a session that has failed or
* is being freed is cut off from its socket. And a KEX list set in place of
* libssh2's own loses the pseudo-algorithms libssh2 appends to it, so they
* are appended again.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/net/c/ssh/ssh_libssh2.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_libssh2.h"  // corresponding header
// std
#include <limits.h>   // INT_MAX, UINT_MAX
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // malloc, calloc, free
#include <string.h>   // memcpy, strlen
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/modules/net/config/c/ssh/cfg_ssh.h"  // D_INTERNAL_SSH_LIBSSH2
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_digest.h"  // d_net_wipe
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_engine.h"  // dj_ssh_engine_vtable
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_wire.h"  // d_ssh_name_list_contains
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_internal.h"  // d_ssh_internal_*
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t

#if (D_INTERNAL_SSH_LIBSSH2 == 1)
    #include <libssh2.h>  // libssh2_*, LIBSSH2_*
#endif

#if (D_INTERNAL_SSH_LIBSSH2 == 1)


// file-local sizes
enum
{
    D_SSH_INTERNAL_ANSWER_MAX = 1024  // longest prompt answer
};

// dj_ssh_internal_libssh2
//   struct: one libssh2 engine session. It tracks its channel wrappers, because
// libssh2_session_free releases libssh2's channels but cannot know about the
// wrappers, and it caches the server's method list, because each call to
// libssh2_userauth_list leaks the list the previous call returned.
struct dj_ssh_internal_libssh2
{
    LIBSSH2_SESSION*                        session;         // libssh2's
    struct dj_ssh_internal_libssh2_channel* channels;        // not yet freed
    char*                                   methods;         // cached list
    fn_ssh_prompt                           prompt;          // kbd-int only
    void*                                   prompt_context;  // for prompt
    const char*                             detail;          // or NULL
    char                                    message[256];    // detail's text
};

// dj_ssh_internal_libssh2_channel
//   struct: one libssh2 channel, linked into its engine session's list.
struct dj_ssh_internal_libssh2_channel
{
    LIBSSH2_CHANNEL*                       channel;   // the libssh2 channel
    struct dj_ssh_internal_libssh2*         engine;    // its engine session
    struct dj_ssh_internal_libssh2_channel* previous;  // in engine->channels
    struct dj_ssh_internal_libssh2_channel* next;      // in engine->channels
};

#if defined(LIBSSH2_ERROR_KEYFILE_AUTH_FAILED)

/*
d_internal_libssh2_is_key_error
  File-local: whether libssh2 reports a key file it could not load or
decrypt, which newer releases tell apart.
*/
D_STATIC
bool
d_internal_libssh2_is_key_error(
    int _code
)
{
    return ( (_code == LIBSSH2_ERROR_FILE) ||
             (_code == LIBSSH2_ERROR_KEYFILE_AUTH_FAILED) );
}

#else

/*
d_internal_libssh2_is_key_error
  File-local: whether libssh2 reports a key file it could not load; older
releases have one code for every such failure.
*/
D_STATIC
bool
d_internal_libssh2_is_key_error(
    int _code
)
{
    return (_code == LIBSSH2_ERROR_FILE);
}

#endif

/*
d_internal_libssh2_map
  File-local: translates a libssh2 error code. Codes not named here, which
later libssh2 releases may add, read as protocol failures: fatal, and so on
the safe side. Every named code exists in libssh2 1.9.0.
*/
D_STATIC
enum dj_ssh_error
d_internal_libssh2_map(
    int _code
)
{
    // the several ways a key fails to load are one error to net
    if (d_internal_libssh2_is_key_error(_code))
    {
        return D_SSH_ERROR_KEY;
    }

    // libssh2's codes to the errors net names
    switch (_code)
    {
        case LIBSSH2_ERROR_NONE:
            return D_SSH_OK;

        case LIBSSH2_ERROR_SOCKET_NONE:
        case LIBSSH2_ERROR_SOCKET_SEND:
        case LIBSSH2_ERROR_SOCKET_RECV:
        case LIBSSH2_ERROR_SOCKET_DISCONNECT:
        case LIBSSH2_ERROR_BAD_SOCKET:
        case LIBSSH2_ERROR_EAGAIN:
            return D_SSH_ERROR_TRANSPORT;

        case LIBSSH2_ERROR_TIMEOUT:
        case LIBSSH2_ERROR_SOCKET_TIMEOUT:
            return D_SSH_ERROR_TIMED_OUT;

        case LIBSSH2_ERROR_BANNER_RECV:
        case LIBSSH2_ERROR_BANNER_SEND:
        case LIBSSH2_ERROR_KEX_FAILURE:
        case LIBSSH2_ERROR_KEY_EXCHANGE_FAILURE:
        case LIBSSH2_ERROR_HOSTKEY_INIT:
        case LIBSSH2_ERROR_HOSTKEY_SIGN:
        case LIBSSH2_ERROR_METHOD_NONE:
            return D_SSH_ERROR_HANDSHAKE;

        case LIBSSH2_ERROR_ALLOC:
            return D_SSH_ERROR_OUT_OF_MEMORY;

        case LIBSSH2_ERROR_AUTHENTICATION_FAILED:
        case LIBSSH2_ERROR_PUBLICKEY_UNVERIFIED:
        case LIBSSH2_ERROR_PASSWORD_EXPIRED:
            return D_SSH_ERROR_AUTH;

        case LIBSSH2_ERROR_AGENT_PROTOCOL:
        case LIBSSH2_ERROR_METHOD_NOT_SUPPORTED:
            return D_SSH_ERROR_UNSUPPORTED;

        case LIBSSH2_ERROR_CHANNEL_OUTOFORDER:
        case LIBSSH2_ERROR_CHANNEL_FAILURE:
        case LIBSSH2_ERROR_CHANNEL_REQUEST_DENIED:
        case LIBSSH2_ERROR_CHANNEL_UNKNOWN:
        case LIBSSH2_ERROR_REQUEST_DENIED:
            return D_SSH_ERROR_CHANNEL;

        case LIBSSH2_ERROR_CHANNEL_CLOSED:
        case LIBSSH2_ERROR_CHANNEL_EOF_SENT:
            return D_SSH_ERROR_STATE;

        case LIBSSH2_ERROR_INVAL:
        case LIBSSH2_ERROR_BAD_USE:
        case LIBSSH2_ERROR_BUFFER_TOO_SMALL:
            return D_SSH_ERROR_INVALID_ARGUMENT;

        default:
            return D_SSH_ERROR_PROTOCOL;
    }
}

/*
d_internal_libssh2_send_nothing
  File-local: libssh2's send callback for a session cut off: a failure that is
not "try again", whatever the platform's number for that is.
*/
D_STATIC
ssize_t
d_internal_libssh2_send_nothing(
    libssh2_socket_t _socket,
    const void*      _buffer,
    size_t           _length,
    int              _flags,
    void**           _abstract
)
{
    (void)_socket;
    (void)_buffer;
    (void)_length;
    (void)_flags;
    (void)_abstract;

    return -1;
}

/*
d_internal_libssh2_receive_nothing
  File-local: its receive callback, the same.
*/
D_STATIC
ssize_t
d_internal_libssh2_receive_nothing(
    libssh2_socket_t _socket,
    void*            _buffer,
    size_t           _length,
    int              _flags,
    void**           _abstract
)
{
    (void)_socket;
    (void)_buffer;
    (void)_length;
    (void)_flags;
    (void)_abstract;

    return -1;
}

/**
 * @brief Cuts a libssh2 session off from its socket: from here on every send
 *        and every receive fails at once. The socket is not touched.
 *
 * @param[in,out] _session  the session.
 *
 * libssh2 takes its callbacks as object pointers before 1.11.1, and as function
 * pointers from there on; the first are copied, as ISO C has no conversion
 * between the two.
 */
D_STATIC
void
d_internal_libssh2_cut_off(
    LIBSSH2_SESSION* _session
)
{
#if (LIBSSH2_VERSION_NUM >= 0x010b01)
    (void)libssh2_session_callback_set2(
        _session,
        LIBSSH2_CALLBACK_SEND,
        (libssh2_cb_generic*)d_internal_libssh2_send_nothing);
    (void)libssh2_session_callback_set2(
        _session,
        LIBSSH2_CALLBACK_RECV,
        (libssh2_cb_generic*)d_internal_libssh2_receive_nothing);
#else
    LIBSSH2_SEND_FUNC((* const send_nothing))    =
        d_internal_libssh2_send_nothing;
    LIBSSH2_RECV_FUNC((* const receive_nothing)) =
        d_internal_libssh2_receive_nothing;
    void* send_callback                          = NULL;
    void* receive_callback                       = NULL;

    memcpy(&send_callback,
           &send_nothing,
           sizeof(send_callback));
    memcpy(&receive_callback,
           &receive_nothing,
           sizeof(receive_callback));
    (void)libssh2_session_callback_set(_session,
                                       LIBSSH2_CALLBACK_SEND,
                                       send_callback);
    (void)libssh2_session_callback_set(_session,
                                       LIBSSH2_CALLBACK_RECV,
                                       receive_callback);
#endif

    return;
}

/**
 * @brief Keeps libssh2's description of a failure, and translates its code.
 *
 * @param[in,out] _engine  the engine session.
 * @param[in]     _code    libssh2's code.
 * @return the code, as an SSH error.
 *
 * File-local: keeps libssh2's description of a failure - which it frees at its
 * next error - and translates the code. A failure that ends the session cuts it
 * off as well: nothing is sent over a failed session, and libssh2 would wait
 * for the server once more for each of its channels freed.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_fail(
    struct dj_ssh_internal_libssh2* _engine,
    int                             _code
)
{
    char* message = NULL;
    int   length  = 0;

    (void)libssh2_session_last_error(_engine->session,
                                     &message,
                                     &length,
                                     0);

    // libssh2's own message, cut to fit, when it gives one
    if ( (message) &&
         (length > 0) )
    {
        const size_t limit = sizeof(_engine->message) - 1;
        const size_t size  = ((size_t)length < limit) ? (size_t)length
                                                      : limit;

        memcpy(_engine->message,
               message,
               size);
        _engine->message[size] = '\0';
        _engine->detail        = _engine->message;
    }
    else
    {
        _engine->detail = "libssh2 reported a failure";
    }

    const enum dj_ssh_error status = d_internal_libssh2_map(_code);

    if (d_ssh_internal_is_fatal(status))
    {
        d_internal_libssh2_cut_off(_engine->session);
    }

    return status;
}

/*
d_internal_libssh2_length
  File-local: a string's length as the unsigned int libssh2 takes, or false
if it does not fit one.
*/
D_STATIC
bool
d_internal_libssh2_length(
    const char*   _text,
    unsigned int* _length
)
{
    const uint64_t length = (uint64_t)((_text) ? strlen(_text) : 0);

    *_length = 0;

    // libssh2 counts lengths in an unsigned int
    if (length > (uint64_t)UINT_MAX)
    {
        return false;
    }

    *_length = (unsigned int)length;

    return true;
}

/**
 * @brief Sets one method preference, when a list was given.
 *
 * @param[in,out] _engine  the engine session.
 * @param[in]     _method  libssh2's method.
 * @param[in]     _list    the names, or NULL.
 * @return D_SSH_OK, or libssh2's failure, translated, its description kept.
 *
 * File-local: sets one method preference when a list was given. libssh2 copies
 * the list and drops the names it does not implement.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_prefer(
    struct dj_ssh_internal_libssh2* _engine,
    int                             _method,
    const char*                     _list
)
{
    // no list asked for: libssh2's defaults stand
    if (!_list)
    {
        return D_SSH_OK;
    }

    const int code = libssh2_session_method_pref(_engine->session,
                                                 _method,
                                                 _list);

    return (code == 0) ? D_SSH_OK
                       : d_internal_libssh2_fail(_engine,
                                                 code);
}

// dj_ssh_internal_libssh2_markers
//   the pseudo-algorithms libssh2 adds to its own KEX list, which a list set
// in their place would lose: the request for the server's extensions (RFC
// 8308), and OpenSSH's strict key exchange marker, the Terrapin
// countermeasure. A release that implements neither drops the names.
D_STATIC const char* const dj_ssh_internal_libssh2_markers[2] =
{
    "ext-info-c",
    "kex-strict-c-v00@openssh.com"
};

/**
 * @brief Sets the KEX preference, with libssh2's markers kept.
 *
 * @param[in,out] _engine  the engine session.
 * @param[in]     _list    the names, or NULL.
 * @return D_SSH_OK; the list's refusal; or D_SSH_ERROR_OUT_OF_MEMORY.
 *
 * File-local: sets a KEX preference with libssh2's markers kept. Builds with
 * strict key exchange - 1.11.1, and distributions' patched 1.11.0 - enable it
 * whenever the server offers it, so a list without the client's marker leaves
 * the two sides numbering packets differently after the first key exchange,
 * which surfaces as a corrupted MAC under any non-AEAD cipher. Without
 * extension negotiation, RSA user keys fall back to SHA-1 signatures that
 * current servers refuse. The list alone is set first, so that one naming no
 * algorithm libssh2 knows is still refused as unsupported.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_prefer_kex(
    struct dj_ssh_internal_libssh2* _engine,
    const char*                     _list
)
{
    enum dj_ssh_error status = d_internal_libssh2_prefer(_engine,
                                                         LIBSSH2_METHOD_KEX,
                                                         _list);

    if ( (status != D_SSH_OK) ||
         (!_list) )
    {
        return status;
    }

    const size_t length = strlen(_list);
    size_t       extra  = 0;

    // room for each marker the list does not name already
    for (size_t i = 0; i < 2; i++)
    {
        const char* const marker = dj_ssh_internal_libssh2_markers[i];

        // a marker the list already names takes no room
        if (!d_ssh_name_list_contains(_list,
                                      length,
                                      marker))
        {
            extra += strlen(marker) + 1;
        }
    }

    char* const list = malloc(length + extra + 1);

    if (!list)
    {
        return D_SSH_ERROR_OUT_OF_MEMORY;
    }

    size_t used = length;

    memcpy(list,
           _list,
           length + 1);

    for (size_t i = 0; i < 2; i++)
    {
        const char* const marker = dj_ssh_internal_libssh2_markers[i];
        const size_t      size   = strlen(marker);

        // nor is it named twice
        if (!d_ssh_name_list_contains(_list,
                                      length,
                                      marker))
        {
            list[used] = ',';
            memcpy(list + used + 1,
                   marker,
                   size + 1);
            used += size + 1;
        }
    }

    status = d_internal_libssh2_prefer(_engine,
                                       LIBSSH2_METHOD_KEX,
                                       list);
    free(list);

    return status;
}

/**
 * @brief Applies every preference, the KEX list first.
 *
 * @param[in,out] _engine      the engine session.
 * @param[in]     _algorithms  the lists.
 * @return D_SSH_OK, or the first refusal.
 *
 * File-local: applies every preference, the KEX list first; ciphers and MACs
 * apply in both directions. The first refusal stops it.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_prefer_all(
    struct dj_ssh_internal_libssh2* _engine,
    const struct dj_ssh_algorithms* _algorithms
)
{
    const int         methods[5] = { LIBSSH2_METHOD_HOSTKEY,
                                     LIBSSH2_METHOD_CRYPT_CS,
                                     LIBSSH2_METHOD_CRYPT_SC,
                                     LIBSSH2_METHOD_MAC_CS,
                                     LIBSSH2_METHOD_MAC_SC };
    const char* const lists[5]   = { _algorithms->host_keys,
                                     _algorithms->ciphers,
                                     _algorithms->ciphers,
                                     _algorithms->macs,
                                     _algorithms->macs };
    enum dj_ssh_error status     =
        d_internal_libssh2_prefer_kex(_engine,
                                      _algorithms->kex);

    // one preference at a time, until one is refused
    for (size_t i = 0;
         ( (i < 5)              &&
           (status == D_SSH_OK) );
         i++)
    {
        status = d_internal_libssh2_prefer(_engine,
                                           methods[i],
                                           lists[i]);
    }

    return status;
}

/**
 * @brief Creates an engine session: the engine's create.
 *
 * @param[in]  _algorithms  the preferences.
 * @param[in]  _timeout_ms  the deadline for every operation.
 * @param[out] _handle      the engine session.
 * @return D_SSH_OK; D_SSH_ERROR_OUT_OF_MEMORY; or a preference's refusal.
 *
 * The engine is libssh2's abstract pointer, which is how the
 * keyboard-interactive callback finds the prompt. Blocking mode, with the
 * deadline as libssh2's timeout, gives every operation the same bound.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_create(
    const struct dj_ssh_algorithms* _algorithms,
    unsigned int                    _timeout_ms,
    void**                          _handle
)
{
    *_handle = NULL;

    struct dj_ssh_internal_libssh2* const engine = calloc(1,
                                                          sizeof(*engine));

    if (!engine)
    {
        return D_SSH_ERROR_OUT_OF_MEMORY;
    }

    engine->session = libssh2_session_init_ex(NULL,
                                              NULL,
                                              NULL,
                                              engine);

    // no libssh2 session: the engine goes with it
    if (!engine->session)
    {
        free(engine);

        return D_SSH_ERROR_OUT_OF_MEMORY;
    }

    libssh2_session_set_blocking(engine->session,
                                 1);
    libssh2_session_set_timeout(engine->session,
                                (long)_timeout_ms);

    const enum dj_ssh_error status = d_internal_libssh2_prefer_all(engine,
                                                                   _algorithms);

    if (status != D_SSH_OK)
    {
        (void)libssh2_session_free(engine->session);
        free(engine);

        return status;
    }

    *_handle = engine;

    return D_SSH_OK;
}

/**
 * @brief Runs the handshake over a socket: the engine's handshake.
 *
 * @param[in,out] _handle  the engine session.
 * @param[in]     _socket  the connected socket.
 * @return D_SSH_OK; the transport's error; or D_SSH_ERROR_HANDSHAKE for
 *         anything the transport did not cause.
 *
 * Whatever the transport did not cause is a failed key exchange, however
 * libssh2 classifies it.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_handshake(
    void*         _handle,
    dj_ssh_socket _socket
)
{
    struct dj_ssh_internal_libssh2* const engine = _handle;
    const int                             code   =
        libssh2_session_handshake(engine->session,
                                  (libssh2_socket_t)_socket);

    // key exchange done
    if (code == 0)
    {
        return D_SSH_OK;
    }

    const enum dj_ssh_error status = d_internal_libssh2_fail(engine,
                                                             code);

    // a broken link is the link's failure, not the handshake's
    if ( (status == D_SSH_ERROR_TRANSPORT)  ||
         (status == D_SSH_ERROR_TIMED_OUT)  ||
         (status == D_SSH_ERROR_OUT_OF_MEMORY) )
    {
        return status;
    }

    return D_SSH_ERROR_HANDSHAKE;
}

/**
 * @brief Gives the server's host key: the engine's host_key.
 *
 * @param[in]  _handle  the engine session.
 * @param[out] _key     the blob, libssh2's for the session's lifetime.
 * @param[out] _size    its size.
 * @return D_SSH_OK, or D_SSH_ERROR_PROTOCOL without a key.
 *
 * libssh2 keeps the blob for the session's lifetime.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_host_key(
    void*                 _handle,
    const unsigned char** _key,
    size_t*               _size
)
{
    struct dj_ssh_internal_libssh2* const engine = _handle;
    size_t                                length = 0;
    int                                   type   = 0;
    const char* const                     key    =
        libssh2_session_hostkey(engine->session,
                                &length,
                                &type);

    // a server must present a key
    if ( (!key) ||
         (length == 0) )
    {
        engine->detail = "the server presented no host key";

        return D_SSH_ERROR_PROTOCOL;
    }

    *_key  = (const unsigned char*)key;
    *_size = length;

    return D_SSH_OK;
}

/**
 * @brief Gives the methods the server accepts for a user: the engine's
 *        auth_methods.
 *
 * @param[in,out] _handle   the engine session.
 * @param[in]     _user     the user.
 * @param[out]    _methods  the list, cached; NULL when the user is
 *                          authenticated already.
 * @return D_SSH_OK, or libssh2's failure, translated, its description kept;
 *         D_SSH_ERROR_INVALID_ARGUMENT; or D_SSH_ERROR_OUT_OF_MEMORY.
 *
 * libssh2 asks with the "none" method, so a server that needs no credentials
 * authenticates the user here, which libssh2 reports as a NULL list. The list
 * is asked for once and cached: a server fixes it for the session's user, and
 * OpenSSH refuses a change of user mid-authentication anyway.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_auth_methods(
    void*        _handle,
    const char*  _user,
    const char** _methods
)
{
    struct dj_ssh_internal_libssh2* const engine = _handle;
    unsigned int                          length = 0;

    *_methods = engine->methods;

    // the list is asked for once; libssh2 would ask the server again
    if (engine->methods)
    {
        return D_SSH_OK;
    }

    if (!d_internal_libssh2_length(_user,
                                   &length))
    {
        return D_SSH_ERROR_INVALID_ARGUMENT;
    }

    const char* const list = libssh2_userauth_list(engine->session,
                                                   _user,
                                                   length);

    // the list, the engine's own copy, kept for the session
    if (list)
    {
        const size_t size = strlen(list) + 1;
        char* const  copy = malloc(size);

        if (!copy)
        {
            return D_SSH_ERROR_OUT_OF_MEMORY;
        }

        memcpy(copy,
               list,
               size);
        engine->methods = copy;
        *_methods       = copy;

        return D_SSH_OK;
    }

    // no list, yet authenticated: "none" let the user in
    if (libssh2_userauth_authenticated(engine->session))
    {
        return D_SSH_OK;
    }

    return d_internal_libssh2_fail(engine,
                                   libssh2_session_last_errno(engine->session));
}

/**
 * @brief Authenticates with a password: the engine's auth_password.
 *
 * @param[in,out] _handle    the engine session.
 * @param[in]     _user      the user.
 * @param[in]     _password  the password.
 * @return D_SSH_OK once authenticated; D_SSH_ERROR_INVALID_ARGUMENT; or
 *         libssh2's refusal, translated, an expired password included.
 *
 * No password-change callback: an expired password is a refusal.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_auth_password(
    void*       _handle,
    const char* _user,
    const char* _password
)
{
    struct dj_ssh_internal_libssh2* const engine          = _handle;
    unsigned int                          user_length     = 0;
    unsigned int                          password_length = 0;

    if ( (!d_internal_libssh2_length(_user,
                                     &user_length)) ||
         (!d_internal_libssh2_length(_password,
                                     &password_length)) )
    {
        return D_SSH_ERROR_INVALID_ARGUMENT;
    }

    const int code = libssh2_userauth_password_ex(engine->session,
                                                  _user,
                                                  user_length,
                                                  _password,
                                                  password_length,
                                                  NULL);

    return (code == 0) ? D_SSH_OK
                       : d_internal_libssh2_fail(engine,
                                                 code);
}

/**
 * @brief Authenticates with a key file: the engine's auth_key_file.
 *
 * @param[in,out] _handle       the engine session.
 * @param[in]     _user         the user.
 * @param[in]     _public_key   the public key's path, or NULL.
 * @param[in]     _private_key  the private key's path.
 * @param[in]     _passphrase   its passphrase, or NULL for the empty one.
 * @return D_SSH_OK once authenticated; D_SSH_ERROR_INVALID_ARGUMENT; or
 *         libssh2's refusal, translated.
 *
 * A missing passphrase is passed as the empty one: libssh2 must never fall back
 * to a crypto library's terminal prompt.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_auth_key_file(
    void*       _handle,
    const char* _user,
    const char* _public_key,
    const char* _private_key,
    const char* _passphrase
)
{
    struct dj_ssh_internal_libssh2* const engine = _handle;
    unsigned int                          length = 0;

    if (!d_internal_libssh2_length(_user,
                                   &length))
    {
        return D_SSH_ERROR_INVALID_ARGUMENT;
    }

    const int code =
        libssh2_userauth_publickey_fromfile_ex(engine->session,
                                               _user,
                                               length,
                                               _public_key,
                                               _private_key,
                                               (_passphrase) ? _passphrase
                                                             : "");

    return (code == 0) ? D_SSH_OK
                       : d_internal_libssh2_fail(engine,
                                                 code);
}

/**
 * @brief Offers each identity the agent lists until one is accepted.
 *
 * @param[in,out] _engine  the engine session.
 * @param[in,out] _agent   the agent, connected.
 * @param[in]     _user    the user.
 * @return D_SSH_OK once one is accepted; D_SSH_ERROR_UNSUPPORTED when the agent
 *         held none; a fatal error at once; or the last refusal.
 *
 * File-local: offers each identity the agent lists until one is accepted.
 * Reports D_SSH_ERROR_UNSUPPORTED if it held none, since nothing was offered.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_try_identities(
    struct dj_ssh_internal_libssh2* _engine,
    LIBSSH2_AGENT*                  _agent,
    const char*                     _user
)
{
    struct libssh2_agent_publickey* previous = NULL;
    struct libssh2_agent_publickey* identity = NULL;
    enum dj_ssh_error               status   = D_SSH_ERROR_UNSUPPORTED;

    // until the list ends, one is accepted, or the session breaks
    for (;;)
    {
        const int next = libssh2_agent_get_identity(_agent,
                                                    &identity,
                                                    previous);

        // the agent's list has ended
        if (next == 1)
        {
            break;
        }

        // a broken agent stops the search; a fatal break is reported
        if (next < 0)
        {
            const enum dj_ssh_error error = d_internal_libssh2_fail(_engine,
                                                                    next);

            return (d_ssh_internal_is_fatal(error)) ? error : status;
        }

        const int code = libssh2_agent_userauth(_agent,
                                                _user,
                                                identity);

        // this identity let the user in
        if (code == 0)
        {
            return D_SSH_OK;
        }

        status = d_internal_libssh2_fail(_engine,
                                         code);

        if (d_ssh_internal_is_fatal(status))
        {
            return status;
        }

        status   = D_SSH_ERROR_AUTH;
        previous = identity;
    }

    return status;
}

/**
 * @brief Authenticates with the agent's identities: the engine's auth_agent.
 *
 * @param[in,out] _handle  the engine session.
 * @param[in]     _user    the user.
 * @return D_SSH_OK once one is accepted; D_SSH_ERROR_UNSUPPORTED for an agent
 *         that cannot be reached, or holds nothing; D_SSH_ERROR_OUT_OF_MEMORY;
 *         or the refusal.
 *
 * An agent that cannot be reached is a missing capability, not a refusal: the
 * session goes on to other methods.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_auth_agent(
    void*       _handle,
    const char* _user
)
{
    struct dj_ssh_internal_libssh2* const engine = _handle;
    LIBSSH2_AGENT* const                  agent  =
        libssh2_agent_init(engine->session);

    if (!agent)
    {
        return d_internal_libssh2_fail(engine,
                                       LIBSSH2_ERROR_ALLOC);
    }

    enum dj_ssh_error status = D_SSH_ERROR_UNSUPPORTED;

    // the agent's identities, once it answers and lists them
    if ( (libssh2_agent_connect(agent) == 0) &&
         (libssh2_agent_list_identities(agent) == 0) )
    {
        status = d_internal_libssh2_try_identities(engine,
                                                   agent,
                                                   _user);
        (void)libssh2_agent_disconnect(agent);
    }
    else
    {
        engine->detail = "no authentication agent could be reached";
    }

    libssh2_agent_free(agent);

    return status;
}

/*
d_internal_libssh2_answer
  File-local: answers one keyboard-interactive prompt. The prompt is copied
into a terminated string for the engine's prompt function, and the answer
is handed to libssh2 in a malloc'd copy - which libssh2 frees with the
session's allocator, malloc's partner - before the local copy is wiped.
Returns false if the prompt went unanswered.
*/
D_STATIC
bool
d_internal_libssh2_answer(
    struct dj_ssh_internal_libssh2*       _engine,
    const LIBSSH2_USERAUTH_KBDINT_PROMPT* _prompt,
    LIBSSH2_USERAUTH_KBDINT_RESPONSE*     _response
)
{
    const size_t length = (size_t)_prompt->length;
    char* const  prompt = malloc(length + 1);

    if (!prompt)
    {
        return false;
    }

    // an empty prompt may come with no text at all
    if (length > 0)
    {
        memcpy(prompt,
               _prompt->text,
               length);
    }

    prompt[length] = '\0';

    char answer[D_SSH_INTERNAL_ANSWER_MAX] = { 0 };

    const bool answered = _engine->prompt(_engine->prompt_context,
                                          prompt,
                                          (_prompt->echo != 0),
                                          answer,
                                          sizeof(answer));

    free(prompt);
    answer[sizeof(answer) - 1] = '\0';

    const size_t answer_length = strlen(answer);
    char* const  copy          = (answered) ? malloc(answer_length + 1)
                                            : NULL;

    if (copy)
    {
        memcpy(copy,
               answer,
               answer_length + 1);
        _response->text   = copy;
        _response->length = (unsigned int)answer_length;
    }

    d_net_wipe(answer,
               sizeof(answer));

    return (copy != NULL);
}

/*
d_internal_libssh2_respond
  File-local: libssh2's keyboard-interactive callback. Every response starts
out empty, so a prompt left unanswered, and every one after it, reaches the
server empty, and the server refuses.
*/
D_STATIC
void
d_internal_libssh2_respond(
    const char*                           _name,
    int                                   _name_length,
    const char*                           _instruction,
    int                                   _instruction_length,
    int                                   _count,
    const LIBSSH2_USERAUTH_KBDINT_PROMPT* _prompts,
    LIBSSH2_USERAUTH_KBDINT_RESPONSE*     _responses,
    void**                                _abstract
)
{
    struct dj_ssh_internal_libssh2* const engine =
        (_abstract) ? (struct dj_ssh_internal_libssh2*)*_abstract : NULL;

    (void)_name;
    (void)_name_length;
    (void)_instruction;
    (void)_instruction_length;

    for (int i = 0; i < _count; i++)
    {
        _responses[i].text   = NULL;
        _responses[i].length = 0;
    }

    if ( (!engine) ||
         (!engine->prompt) )
    {
        return;
    }

    // one prompt at a time, stopping at the first left unanswered
    for (int i = 0; i < _count; i++)
    {
        const bool answered = d_internal_libssh2_answer(engine,
                                                        &_prompts[i],
                                                        &_responses[i]);

        if (!answered)
        {
            break;
        }
    }

    return;
}

/**
 * @brief Authenticates by keyboard-interactive: the engine's auth_interactive.
 *
 * @param[in,out] _handle   the engine session.
 * @param[in]     _user     the user.
 * @param[in]     _prompt   answers each prompt, for the call alone.
 * @param[in]     _context  the prompt's context.
 * @return D_SSH_OK once authenticated; D_SSH_ERROR_INVALID_ARGUMENT; or
 *         libssh2's refusal, translated.
 *
 * The prompt is installed only for the duration of the call.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_auth_interactive(
    void*         _handle,
    const char*   _user,
    fn_ssh_prompt _prompt,
    void*         _context
)
{
    struct dj_ssh_internal_libssh2* const engine = _handle;
    unsigned int                          length = 0;

    if (!d_internal_libssh2_length(_user,
                                   &length))
    {
        return D_SSH_ERROR_INVALID_ARGUMENT;
    }

    engine->prompt         = _prompt;
    engine->prompt_context = _context;

    const int code =
        libssh2_userauth_keyboard_interactive_ex(engine->session,
                                                 _user,
                                                 length,
                                                 d_internal_libssh2_respond);

    engine->prompt         = NULL;
    engine->prompt_context = NULL;

    return (code == 0) ? D_SSH_OK
                       : d_internal_libssh2_fail(engine,
                                                 code);
}

/**
 * @brief Opens a session channel, or a direct-tcpip one: the engine's
 *        channel_open.
 *
 * @param[in,out] _handle   the engine session.
 * @param[in]     _host     the host to reach, or NULL for a session channel.
 * @param[in]     _port     the host's port.
 * @param[out]    _channel  the channel.
 * @return D_SSH_OK, or libssh2's failure, translated, its description kept; or
 *         D_SSH_ERROR_OUT_OF_MEMORY.
 *
 * A direct-tcpip channel names 127.0.0.1:22 as its originator, as libssh2's own
 * convenience call does; the server only logs it.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_channel_open(
    void*        _handle,
    const char*  _host,
    unsigned int _port,
    void**       _channel
)
{
    struct dj_ssh_internal_libssh2* const engine  = _handle;
    LIBSSH2_CHANNEL* const                channel =
        (_host) ? libssh2_channel_direct_tcpip(engine->session,
                                               _host,
                                               (int)_port)
                : libssh2_channel_open_session(engine->session);

    *_channel = NULL;

    if (!channel)
    {
        return d_internal_libssh2_fail(engine,
                                       libssh2_session_last_errno(
                                               engine->session));
    }

    struct dj_ssh_internal_libssh2_channel* const wrapper =
        malloc(sizeof(*wrapper));

    if (!wrapper)
    {
        (void)libssh2_channel_free(channel);

        return D_SSH_ERROR_OUT_OF_MEMORY;
    }

    wrapper->channel  = channel;
    wrapper->engine   = engine;
    wrapper->previous = NULL;
    wrapper->next     = engine->channels;

    // the engine frees what is still linked when it is destroyed
    if (engine->channels)
    {
        engine->channels->previous = wrapper;
    }

    engine->channels = wrapper;
    *_channel        = wrapper;

    return D_SSH_OK;
}

/**
 * @brief Sends exec, subsystem or shell: the engine's channel_request.
 *
 * @param[in,out] _channel  the channel.
 * @param[in]     _type     the request.
 * @param[in]     _value    its value, or NULL.
 * @return D_SSH_OK; D_SSH_ERROR_INVALID_ARGUMENT; or libssh2's refusal,
 *         translated.
 *
 * exec, subsystem, and shell are all one channel request in SSH, with or
 * without a value.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_channel_request(
    void*       _channel,
    const char* _type,
    const char* _value
)
{
    struct dj_ssh_internal_libssh2_channel* const wrapper      = _channel;
    unsigned int                                  type_length  = 0;
    unsigned int                                  value_length = 0;

    if ( (!d_internal_libssh2_length(_type,
                                     &type_length)) ||
         (!d_internal_libssh2_length(_value,
                                     &value_length)) )
    {
        return D_SSH_ERROR_INVALID_ARGUMENT;
    }

    const int code = libssh2_channel_process_startup(wrapper->channel,
                                                     _type,
                                                     type_length,
                                                     _value,
                                                     value_length);

    return (code == 0) ? D_SSH_OK
                       : d_internal_libssh2_fail(wrapper->engine,
                                                 code);
}

/**
 * @brief Asks for a terminal: the engine's channel_pty.
 *
 * @param[in,out] _channel  the channel.
 * @param[in]     _term     the terminal's type.
 * @param[in]     _columns  its width.
 * @param[in]     _rows     its height.
 * @return D_SSH_OK; D_SSH_ERROR_INVALID_ARGUMENT; or libssh2's refusal,
 *         translated.
 *
 * No terminal modes are sent; the server's defaults apply.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_channel_pty(
    void*        _channel,
    const char*  _term,
    unsigned int _columns,
    unsigned int _rows
)
{
    struct dj_ssh_internal_libssh2_channel* const wrapper = _channel;
    unsigned int                                  length  = 0;

    if ( (!d_internal_libssh2_length(_term,
                                     &length))  ||
         (_columns > (unsigned int)INT_MAX)     ||
         (_rows > (unsigned int)INT_MAX) )
    {
        return D_SSH_ERROR_INVALID_ARGUMENT;
    }

    const int code = libssh2_channel_request_pty_ex(wrapper->channel,
                                                    _term,
                                                    length,
                                                    NULL,
                                                    0,
                                                    (int)_columns,
                                                    (int)_rows,
                                                    0,
                                                    0);

    return (code == 0) ? D_SSH_OK
                       : d_internal_libssh2_fail(wrapper->engine,
                                                 code);
}

/**
 * @brief Reads a stream of the channel: the engine's channel_read.
 *
 * @param[in,out] _channel   the channel.
 * @param[in]     _stream    standard output, or standard error.
 * @param[out]    _buffer    where the bytes go.
 * @param[in]     _capacity  its room.
 * @param[out]    _received  how many came.
 * @return D_SSH_OK; D_SSH_ERROR_CLOSED once the stream has ended; or libssh2's
 *         failure, translated.
 *
 * In blocking mode, libssh2 returns 0 only once the stream has ended.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_channel_read(
    void*              _channel,
    enum dj_ssh_stream _stream,
    void*              _buffer,
    size_t             _capacity,
    size_t*            _received
)
{
    struct dj_ssh_internal_libssh2_channel* const wrapper = _channel;
    const int                                     stream  =
        (_stream == D_SSH_STREAM_STDERR) ? SSH_EXTENDED_DATA_STDERR : 0;
    const ssize_t                                 got     =
        libssh2_channel_read_ex(wrapper->channel,
                                stream,
                                (char*)_buffer,
                                _capacity);

    *_received = 0;

    // data read
    if (got > 0)
    {
        *_received = (size_t)got;

        return D_SSH_OK;
    }

    // nothing at all: the stream has ended
    if (got == 0)
    {
        return D_SSH_ERROR_CLOSED;
    }

    return d_internal_libssh2_fail(wrapper->engine,
                                   (int)got);
}

/**
 * @brief Writes to the channel: the engine's channel_write.
 *
 * @param[in,out] _channel  the channel.
 * @param[in]     _data     the bytes.
 * @param[in]     _size     how many.
 * @param[out]    _sent     how many went, at least one on success.
 * @return D_SSH_OK; D_SSH_ERROR_TRANSPORT for a stalled transport; or libssh2's
 *         failure, translated.
 *
 * In blocking mode, libssh2 waits for window space and writes at least one
 * byte; a zero return would mean the transport stalled.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_channel_write(
    void*       _channel,
    const void* _data,
    size_t      _size,
    size_t*     _sent
)
{
    struct dj_ssh_internal_libssh2_channel* const wrapper = _channel;
    const ssize_t                                 put     =
        libssh2_channel_write_ex(wrapper->channel,
                                 0,
                                 (const char*)_data,
                                 _size);

    *_sent = 0;

    if (put > 0)
    {
        *_sent = (size_t)put;

        return D_SSH_OK;
    }

    // a write that takes nothing has failed
    if (put == 0)
    {
        return D_SSH_ERROR_TRANSPORT;
    }

    return d_internal_libssh2_fail(wrapper->engine,
                                   (int)put);
}

/**
 * @brief Sends EOF: the engine's channel_send_eof.
 *
 * @param[in,out] _channel  the channel.
 * @return D_SSH_OK, or libssh2's failure, translated.
 *
 * One message; the channel stays readable.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_channel_send_eof(
    void* _channel
)
{
    struct dj_ssh_internal_libssh2_channel* const wrapper = _channel;
    const int                                     code    =
        libssh2_channel_send_eof(wrapper->channel);

    return (code == 0) ? D_SSH_OK
                       : d_internal_libssh2_fail(wrapper->engine,
                                                 code);
}

/**
 * @brief Closes the channel: the engine's channel_close.
 *
 * @param[in,out] _channel      the channel.
 * @param[out]    _exit_status  the program's exit status; -1 when the server
 *                              reported the signal that killed it instead.
 * @return D_SSH_OK, or libssh2's failure, translated.
 *
 * libssh2_channel_wait_closed refuses a channel whose peer has not sent EOF, so
 * it is called only once one has. libssh2 keeps a status of 0 until the server
 * sends one, and a program killed by a signal has none (RFC 4254, 6.10): so the
 * signal is asked for, lest one killed read as one that succeeded. Where the
 * server sent neither, libssh2 does not say so, and the status is its 0.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_channel_close(
    void* _channel,
    int*  _exit_status
)
{
    struct dj_ssh_internal_libssh2_channel* const wrapper       = _channel;
    size_t                                        signal_length = 0;
    int                                           code          =
        libssh2_channel_close(wrapper->channel);

    // the server's own close awaited only once its EOF has come
    if ( (code == 0) &&
         (libssh2_channel_eof(wrapper->channel) == 1) )
    {
        code = libssh2_channel_wait_closed(wrapper->channel);
    }

    // the length of the signal's name, 0 for none; nothing is allocated
    (void)libssh2_channel_get_exit_signal(wrapper->channel,
                                          NULL,
                                          &signal_length,
                                          NULL,
                                          NULL,
                                          NULL,
                                          NULL);
    *_exit_status = (signal_length != 0)
                    ? -1
                    : libssh2_channel_get_exit_status(wrapper->channel);

    return (code == 0) ? D_SSH_OK
                       : d_internal_libssh2_fail(wrapper->engine,
                                                 code);
}

/**
 * @brief Frees the channel: the engine's channel_free.
 *
 * @param[in,out] _channel  the channel; freed.
 *
 * Unlinks the wrapper from its engine session's list; libssh2 closes a channel
 * that is still open before freeing it, which a session cut off fails to do at
 * once.
 */
D_STATIC
void
d_internal_libssh2_channel_free(
    void* _channel
)
{
    struct dj_ssh_internal_libssh2_channel* const wrapper = _channel;

    if (wrapper->previous)
    {
        wrapper->previous->next = wrapper->next;
    }
    else
    {
        wrapper->engine->channels = wrapper->next;
    }

    if (wrapper->next)
    {
        wrapper->next->previous = wrapper->previous;
    }

    (void)libssh2_channel_free(wrapper->channel);
    free(wrapper);

    return;
}

/**
 * @brief Sends a disconnect: the engine's disconnect.
 *
 * @param[in,out] _handle  the engine session.
 * @param[in]     _reason  the reason given.
 * @return D_SSH_OK, or libssh2's failure, translated.
 *
 * SSH_DISCONNECT_BY_APPLICATION, with no language tag.
 */
D_STATIC
enum dj_ssh_error
d_internal_libssh2_disconnect(
    void*       _handle,
    const char* _reason
)
{
    struct dj_ssh_internal_libssh2* const engine = _handle;
    const int                             code   =
        libssh2_session_disconnect_ex(engine->session,
                                      SSH_DISCONNECT_BY_APPLICATION,
                                      _reason,
                                      "");

    return (code == 0) ? D_SSH_OK
                       : d_internal_libssh2_fail(engine,
                                                 code);
}

/*
d_internal_libssh2_detail
  The last failure's description, kept by d_internal_libssh2_fail.
*/
D_STATIC
const char*
d_internal_libssh2_detail(
    void* _handle
)
{
    const struct dj_ssh_internal_libssh2* const engine = _handle;

    return engine->detail;
}

/**
 * @brief Frees the engine session and its channels' wrappers: the engine's
 *        destroy.
 *
 * @param[in,out] _handle  the engine session; freed.
 *
 * libssh2_session_free closes each channel still open first, and waits for the
 * server's answer. A server that does not give one - it is busy with a command,
 * or gone, which may be why the session ends - would hold it for as long as the
 * deadline, or for ever without one, and at the deadline it gives up with
 * nothing freed. So the session is cut off first: a server sees its channels
 * close when the connection does. The session's channels are freed with it, so
 * the wrappers still linked are freed after it without touching them.
 */
D_STATIC
void
d_internal_libssh2_destroy(
    void* _handle
)
{
    struct dj_ssh_internal_libssh2* const engine = _handle;

    d_internal_libssh2_cut_off(engine->session);
    (void)libssh2_session_free(engine->session);

    // each wrapper's libssh2 channel is gone; only the wrapper remains
    while (engine->channels)
    {
        struct dj_ssh_internal_libssh2_channel* const next =
            engine->channels->next;

        free(engine->channels);
        engine->channels = next;
    }

    free(engine->methods);
    free(engine);

    return;
}

// dj_ssh_internal_libssh2_vtable
//   the libssh2 engine's operations.
D_STATIC const struct dj_ssh_engine_vtable dj_ssh_internal_libssh2_vtable =
{
    .name             = "libssh2",
    .create           = d_internal_libssh2_create,
    .handshake        = d_internal_libssh2_handshake,
    .host_key         = d_internal_libssh2_host_key,
    .auth_methods     = d_internal_libssh2_auth_methods,
    .auth_password    = d_internal_libssh2_auth_password,
    .auth_key_file    = d_internal_libssh2_auth_key_file,
    .auth_agent       = d_internal_libssh2_auth_agent,
    .auth_interactive = d_internal_libssh2_auth_interactive,
    .channel_open     = d_internal_libssh2_channel_open,
    .channel_request  = d_internal_libssh2_channel_request,
    .channel_pty      = d_internal_libssh2_channel_pty,
    .channel_read     = d_internal_libssh2_channel_read,
    .channel_write    = d_internal_libssh2_channel_write,
    .channel_send_eof = d_internal_libssh2_channel_send_eof,
    .channel_close    = d_internal_libssh2_channel_close,
    .channel_free     = d_internal_libssh2_channel_free,
    .disconnect       = d_internal_libssh2_disconnect,
    .detail           = d_internal_libssh2_detail,
    .destroy          = d_internal_libssh2_destroy
};

/*
d_ssh_internal_libssh2_startup
  libssh2_init sets up its crypto backend. It is the call that is not
thread-safe; every later one only counts.
*/
enum dj_ssh_error
d_ssh_internal_libssh2_startup(void)
{
    return (libssh2_init(0) == 0) ? D_SSH_OK : D_SSH_ERROR_UNSUPPORTED;
}

/*
d_ssh_internal_libssh2_shutdown
  Balances d_ssh_internal_libssh2_startup.
*/
void
d_ssh_internal_libssh2_shutdown(void)
{
    libssh2_exit();

    return;
}

/*
d_ssh_engine_libssh2
  The engine is stateless apart from its sessions, so one table serves all.
*/
const struct dj_ssh_engine_vtable*
d_ssh_engine_libssh2(void)
{
    return &dj_ssh_internal_libssh2_vtable;
}

#else

/*
d_ssh_internal_libssh2_startup
  Not compiled, so there is nothing to start.
*/
enum dj_ssh_error
d_ssh_internal_libssh2_startup(void)
{
    return D_SSH_OK;
}

/*
d_ssh_internal_libssh2_shutdown
  Nothing was started.
*/
void
d_ssh_internal_libssh2_shutdown(void)
{
    return;
}

/*
d_ssh_engine_libssh2
  Not compiled: libssh2 was not detected, or D_CFG_SSH_LIBSSH2 is 0.
*/
const struct dj_ssh_engine_vtable*
d_ssh_engine_libssh2(void)
{
    return NULL;
}


#endif
