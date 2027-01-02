/*******************************************************************************
* djinterp [db]                                      neo4j_wire_tests_loopback.c
*
* The layer over real sockets, to servers on this machine: addresses, the way to
* a server of a cluster, silence and its limits, a connection made again, and
* TLS.
*   Each server is a thread that takes connections one after another and gives
* each a script of the harness's: it says all of it at once, and then listens
* until the layer hangs up. Without sockets on this machine the tests are
* skipped.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_wire_tests_loopback.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./neo4j_wire_tests.h"  // the suite
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, free
#include <string.h>  // memset, strcmp, strncmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/c/dtime.h"  // d_monotonic_time_ms
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"  // threads
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // dj_net_endpoint
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"  // the listener
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // the servers' side of TLS
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls_openssl.h"  // the engine
#include "../../../net/c/net_tests_pki.h"  // certificates for a run
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


// D_TESTS_NEO4J_HOST_SCRIPTS
//   constant: the most connections a server takes.
#define D_TESTS_NEO4J_HOST_SCRIPTS 4u

// HOST_WAIT_MS
//   constant: how long a server waits for a connection, and for a word on one.
static const long HOST_WAIT_MS = 5000l;

// dj_internal_tests_neo4j_host
//   struct: a server on this machine.
struct dj_internal_tests_neo4j_host
{
    struct dj_tcp_listener       listener;  // where it listens
    unsigned                     port;      // its port
    size_t                       count;     // how many connections it takes
    // what it says to each, and whether it then says that it is done
    struct dj_tests_neo4j_server scripts[D_TESTS_NEO4J_HOST_SCRIPTS];
    bool                         ends[D_TESTS_NEO4J_HOST_SCRIPTS];
    const struct dj_tls_context* tls;       // NULL: plain text
    struct dj_tls_session        session;   // the current one
    dj_thread_t                  thread;    // where it serves them
    bool                         started;   // the thread runs
};

/**
 * @brief Serves one connection: says a script, and hears until the other side
 *        hangs up.
 *
 * @param[in,out] _host        the server.
 * @param[in,out] _script      the script.
 * @param[in]     _ends        whether to say, after it, that no more comes.
 * @param[in,out] _connection  the connection.
 */
static
void
d_internal_tests_neo4j_serve(
    struct dj_internal_tests_neo4j_host* _host,
    struct dj_tests_neo4j_server*        _script,
    bool                                 _ends,
    struct dj_tcp_connection*            _connection
)
{
    struct dj_net_connection* transport = &_connection->base;
    unsigned char             bytes[1024];  // filled before it is read
    struct dj_net_io_result   got;

    if (_host->tls)
    {
        const struct dj_pack_text nobody = { "", 0u };

        if ( (d_tls_session_init(&_host->session,
                                 _host->tls,
                                 transport,
                                 nobody) != D_TLS_OK) ||
             (d_tls_session_handshake(&_host->session) != D_TLS_OK) )
        {
            d_tls_session_destroy(&_host->session);

            return;
        }

        transport = &_host->session.base;
    }

    (void)d_net_write_all(transport,
                          _script->says.data,
                          _script->says.size,
                          NULL);
    _script->says_at = _script->says.size;

    if (_ends)
    {
        (void)d_tcp_connection_shutdown(_connection,
                                        D_NET_SHUTDOWN_WRITE);
    }

    // until the end, or the limit
    for (;;)
    {
        got = d_net_connection_read(transport,
                                    bytes,
                                    sizeof(bytes));

        if (got.count == 0u)
        {
            break;
        }

        (void)d_net_connection_write(&_script->base,
                                     bytes,
                                     got.count);
    }

    if (_host->tls)
    {
        (void)d_tls_session_shutdown(&_host->session);
        d_tls_session_destroy(&_host->session);
    }

    return;
}

/**
 * @brief The server's thread: a connection after another.
 *
 * @param[in,out] _user  the server.
 * @return D_THREAD_SUCCESS.
 */
static
dj_thread_result_t
d_internal_tests_neo4j_host_run(
    void* _user
)
{
    struct dj_internal_tests_neo4j_host* const host =
        (struct dj_internal_tests_neo4j_host*)_user;

    for (size_t i = 0u; i < host->count; ++i)
    {
        struct dj_tcp_connection connection;  // filled before it is read

        d_tcp_connection_init(&connection);

        if (d_tcp_accept_wait(&host->listener,
                              &connection,
                              HOST_WAIT_MS) ==
            D_NET_OK)
        {
            d_internal_tests_neo4j_serve(host,
                                         &host->scripts[i],
                                         host->ends[i],
                                         &connection);
        }

        d_tcp_connection_close(&connection);
    }

    return D_THREAD_SUCCESS;
}

/**
 * @brief Makes a server that listens on a port of this machine's, its scripts
 *        empty.
 *
 * @param[in] _count  how many connections it is to take.
 * @param[in] _tls    its side of TLS; `NULL` for plain text.
 * @return the server, for d_internal_tests_neo4j_host_free; `NULL` where this
 *         machine has no sockets to listen on.
 */
static
struct dj_internal_tests_neo4j_host*
d_internal_tests_neo4j_host_new(
    size_t                       _count,
    const struct dj_tls_context* _tls
)
{
    struct dj_internal_tests_neo4j_host* const host =
        (struct dj_internal_tests_neo4j_host*)calloc(1u,
                                                     sizeof(*host));
    struct dj_net_endpoint endpoint;  // filled before it is read
    struct dj_tcp_options  options;   // filled before it is read

    if (!host)
    {
        return NULL;
    }

    d_net_endpoint_init(&endpoint);
    d_tcp_options_init(&options);
    d_tcp_listener_init(&host->listener);
    options.io_timeout_ms = HOST_WAIT_MS;
    host->count           = _count;
    host->tls             = _tls;

    for (size_t i = 0u; i < D_TESTS_NEO4J_HOST_SCRIPTS; ++i)
    {
        d_tests_neo4j_server_init(&host->scripts[i]);
    }

    if ( (d_net_endpoint_set(&endpoint,
                             d_pack_text_from_cstr("127.0.0.1"),
                             0u,
                             D_NET_PROTOCOL_TCP) != D_NET_OK)  ||
         (d_tcp_listen(&host->listener,
                       &endpoint,
                       &options) !=
              D_NET_OK)                                        ||
         (!d_tcp_listener_local_endpoint(&host->listener,
                                         &endpoint)) )
    {
        d_tcp_listener_close(&host->listener);
        free(host);

        return NULL;
    }

    host->port = endpoint.port;

    return host;
}

/**
 * @brief Starts a server's thread, once its scripts are written.
 *
 * @param[in,out] _host  the server.
 * @return whether it runs.
 */
static
bool
d_internal_tests_neo4j_host_start(
    struct dj_internal_tests_neo4j_host* _host
)
{
    _host->started = (d_thread_create(&_host->thread,
                                      d_internal_tests_neo4j_host_run,
                                      _host) == D_MUTEX_SUCCESS);

    return _host->started;
}

/**
 * @brief Waits for a server to have served its connections, after which what it
 *        heard may be read.
 *
 * @param[in,out] _host  the server; one that is not running is not waited for.
 */
static
void
d_internal_tests_neo4j_host_join(
    struct dj_internal_tests_neo4j_host* _host
)
{
    if (_host->started)
    {
        (void)d_thread_join(_host->thread,
                            NULL);
        _host->started = false;
    }

    return;
}

/**
 * @brief Waits for a server, closes it and frees it.
 *
 * @param[in,out] _host  the server; `NULL` is accepted.
 */
static
void
d_internal_tests_neo4j_host_free(
    struct dj_internal_tests_neo4j_host* _host
)
{
    if (!_host)
    {
        return;
    }

    d_internal_tests_neo4j_host_join(_host);
    d_tcp_listener_close(&_host->listener);

    for (size_t i = 0u; i < D_TESTS_NEO4J_HOST_SCRIPTS; ++i)
    {
        d_tests_neo4j_server_free(&_host->scripts[i]);
    }

    free(_host);

    return;
}

/**
 * @brief A port of this machine's that nobody listens on: one that was, a
 *        moment ago.
 *
 * @return the port; 0 where there are no sockets.
 */
static
unsigned
d_internal_tests_neo4j_dead_port(void)
{
    struct dj_internal_tests_neo4j_host* const host =
        d_internal_tests_neo4j_host_new(0u,
                                        NULL);
    const unsigned port = (host) ? host->port
                                 : 0u;

    d_internal_tests_neo4j_host_free(host);

    return port;
}

/*
d_tests_neo4j_loopback_addresses
  addresses that are Neo4j's
  Tests the following:
  - a scheme in any case; a user, a password and a database in the text,
    percent-encoded; what an option replaces of it
  - a name for this machine, options without a text, and a port alone, which is
    this machine's too
*/
bool
d_tests_neo4j_loopback_addresses(void)
{
    static const struct
    {
        const char* format;    // the address, its port to be written; NULL: a
                               // port alone, or with a host
        const char* host;      // the option
        const char* user;      // the option
        const char* logon;     // what the server hears
        const char* database;  // the one in use
    } rows[] =
    {
        { "bolt://127.0.0.1:%u", NULL, NULL, "LOGON {scheme: 'none'}", "" },
        { "BOLT://a.user%%20of%%20many%%20letters:s%%3Ac%%40@127.0.0.1:%u/"
          "my%%20db", NULL, NULL,
          "LOGON {scheme: 'basic', principal: 'a.user of many letters', "
          "credentials: 's:c@'}", "my db" },
        { "bolt://ada:pw@localhost:%u/", NULL, "eve",
          "LOGON {scheme: 'basic', principal: 'eve', credentials: 'pw'}", "" },
        { "bolt://a@127.0.0.1:%u/m", NULL, NULL,
          "LOGON {scheme: 'basic', principal: 'a', credentials: ''}", "m" },
        { NULL, "127.0.0.1", "ada",
          "LOGON {scheme: 'basic', principal: 'ada', credentials: ''}", "" },
        { NULL, NULL, NULL, "LOGON {scheme: 'none'}", "" }
    };

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        struct dj_internal_tests_neo4j_host* const host =
            d_internal_tests_neo4j_host_new(1u,
                                            NULL);
        struct dj_neo4j_options options = { NULL, NULL, NULL, NULL, 0u, NULL };
        struct dj_neo4j*        db      = NULL;
        char*                   why     = NULL;
        char                    uri[128];  // filled before it is read

        if (!host)
        {
            D_TEST_SKIP("no sockets on this machine");
        }

        d_tests_neo4j_say_welcome(&host->scripts[0],
                                  508u);
        D_TEST_REQUIRE(d_internal_tests_neo4j_host_start(host));

        if (rows[i].format)
        {
            snprintf(uri,
                     sizeof(uri),
                     rows[i].format,
                     host->port);
            options.uri = uri;
        }
        else
        {
            options.host = rows[i].host;
            options.port = host->port;
        }

        options.user = rows[i].user;

        if (!D_TEST_EXPECT(d_neo4j_connect_with(&options,
                                                NULL,
                                                0u,
                                                &db,
                                                &why) == 0))
        {
            D_TEST_NOTE("for %s: %s",
                        (rows[i].format) ? uri
                                         : "a port",
                        why);
        }

        D_TEST_EXPECT(strcmp(d_neo4j_database(db),
                             rows[i].database) == 0);
        (void)d_neo4j_close(db);
        d_db_free(why);
        d_internal_tests_neo4j_host_join(host);
        (void)d_tests_neo4j_heard_bytes(&host->scripts[0],
                                        25u);
        (void)d_tests_neo4j_heard(&host->scripts[0]);
        D_TEST_EXPECT(d_tests_neo4j_hears(&host->scripts[0],
                                          rows[i].logon));
        D_TEST_EXPECT(d_tests_neo4j_hears(&host->scripts[0],
                                          "GOODBYE"));
        d_internal_tests_neo4j_host_free(host);
    }

    return true;
}

/*
d_tests_neo4j_loopback_port
  where an address without a port goes
  Tests the following:
  - to Bolt's, 7687, whatever else the text has: net's failure, whose reason
    names host and port, since nobody can be connected to at the address of
    everybody
  - a port and brackets as the text has them
*/
bool
d_tests_neo4j_loopback_port(void)
{
    static const struct
    {
        const char* address;
        const char* reached;  // in the reason
    } rows[] =
    {
        { "bolt://255.255.255.255",           "255.255.255.255:7687" },
        { "bolt://255.255.255.255:",          "255.255.255.255:7687" },
        { "bolt://255.255.255.255/movies",    "255.255.255.255:7687" },
        { "neo4j://255.255.255.255?a=b",      "255.255.255.255:7687" },
        { "neo4j+s://ada:pw@255.255.255.255", "255.255.255.255:7687" },
        { "bolt+ssc://255.255.255.255:17",    "255.255.255.255:17"   },
        { "bolt://[ff00::1]:17",              "[ff00::1]:17"         },
        { "bolt://[ff00::1]",                 "[ff00::1]:7687"       }
    };
    static const struct dj_neo4j_setting wait[] =
    {
        { D_NEO4J_SETTING_CONNECT_TIMEOUT, 1000ul, NULL }
    };

    if (!d_tcp_available())
    {
        D_TEST_SKIP("no sockets on this machine");
    }

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        const struct dj_neo4j_options options = { NULL, NULL, NULL, NULL, 0u,
                                                  rows[i].address };
        struct dj_neo4j* db     = NULL;
        char*            why    = NULL;
        const int        result = d_neo4j_connect_with(&options,
                                                       wait,
                                                       1u,
                                                       &db,
                                                       &why);

        if (!D_TEST_EXPECT( (result > D_NEO4J_LAYER_NET)  &&
                            (result < D_NEO4J_LAYER_TLS)  &&
                            (db == NULL)                  &&
                            (why)                         &&
                            (strstr(why,
                                    rows[i].reached) != NULL) ))
        {
            D_TEST_NOTE("for %s: %d, %s",
                        rows[i].address,
                        result,
                        (why) ? why
                              : "no reason");
        }

        d_db_free(why);
    }

    return true;
}

/*
d_tests_neo4j_loopback_nobody
  a port nobody listens on, and those the layer goes to by itself
  Tests the following:
  - net's failure, and a reason that names the address, which is this machine's
    where no host is given
  - the last port there is; and Bolt's on this machine, where nothing says where
    to go, whoever answers there
*/
bool
d_tests_neo4j_loopback_nobody(void)
{
    const unsigned          port    = d_internal_tests_neo4j_dead_port();
    struct dj_neo4j_options options = { "127.0.0.1", NULL, NULL, NULL, 0u,
                                        NULL };
    struct dj_neo4j*        db      = NULL;
    char*                   why     = NULL;
    char                    address[32];  // filled before it is read

    if (port == 0u)
    {
        D_TEST_SKIP("no sockets on this machine");
    }

    options.port = port;
    snprintf(address,
             sizeof(address),
             "127.0.0.1:%u",
             port);
    D_TEST_EXPECT(d_neo4j_connect_with(&options,
                                       NULL,
                                       0u,
                                       &db,
                                       &why) ==
                  (D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CONNECTION_REFUSED));
    D_TEST_EXPECT( (db == NULL)  &&
                   (why)         &&
                   (strstr(why,
                           address) != NULL) );
    d_db_free(why);
    options.host = NULL;
    snprintf(address,
             sizeof(address),
             "localhost:%u",
             port);
    D_TEST_EXPECT(d_neo4j_connect_with(&options,
                                       NULL,
                                       0u,
                                       &db,
                                       &why) > D_NEO4J_LAYER_NET);
    D_TEST_EXPECT( (why) &&
                   (strstr(why,
                           address) != NULL) );
    d_db_free(why);
    options.port = 65535u;
    D_TEST_EXPECT(d_neo4j_connect_with(&options,
                                       NULL,
                                       0u,
                                       &db,
                                       &why) !=
                  D_DB_INVALID_ARGUMENT);
    d_db_free(why);
    (void)d_neo4j_close(db);

    // a server that is there signs nobody in, or does
    const int result = d_neo4j_connect_with(NULL,
                                            NULL,
                                            0u,
                                            &db,
                                            &why);

    if (!D_TEST_EXPECT( (result == 0)                       ||
                        (d_neo4j_result_is_server(result))  ||
                        ( (why) &&
                          (strstr(why,
                                  "localhost:7687") != NULL) ) ))
    {
        D_TEST_NOTE("%d, %s",
                    result,
                    (why) ? why : "no reason");
    }

    d_db_free(why);
    (void)d_neo4j_close(db);

    return true;
}

/*
d_tests_neo4j_loopback_route
  neo4j:// where the server asked is itself fit
  Tests the following:
  - the routing context, in HELLO and in the ROUTE, with the address this side
    knows the server by; the bookmarks and the database the table is for, and
    the user acted as
  - the connection stays, and the statements go over it
*/
bool
d_tests_neo4j_loopback_route(void)
{
    static const struct dj_neo4j_setting settings[] =
    {
        { D_NEO4J_SETTING_BOOKMARK,    0ul, "b:1" },
        { D_NEO4J_SETTING_IMPERSONATE, 0ul, "eve" }
    };
    struct dj_internal_tests_neo4j_host* const host =
        d_internal_tests_neo4j_host_new(1u,
                                        NULL);
    struct dj_neo4j_options options = { NULL, NULL, NULL, NULL, 0u, NULL };
    struct dj_neo4j*        db      = NULL;
    char*                   why     = NULL;
    char                    text[512];  // filled before it is read

    if (!host)
    {
        D_TEST_SKIP("no sockets on this machine");
    }

    snprintf(text,
             sizeof(text),
             "SUCCESS {rt: {ttl: 300, db: 'movies', servers: ["
             "{addresses: ['127.0.0.1:%u'], role: 'ROUTE'}, "
             "{addresses: ['other:1', '127.0.0.1:%u'], role: 'WRITE'}]}}\n"
             "SUCCESS {fields: []}\nSUCCESS {}",
             host->port,
             host->port);
    d_tests_neo4j_say_welcome(&host->scripts[0],
                              508u);
    d_tests_neo4j_say(&host->scripts[0],
                      text);
    D_TEST_REQUIRE(d_internal_tests_neo4j_host_start(host));
    snprintf(text,
             sizeof(text),
             "neo4j://127.0.0.1:%u/movies?region=eu&x=%%26",
             host->port);
    options.uri = text;

    if (!D_TEST_EXPECT(d_neo4j_connect_with(&options,
                                            settings,
                                            2u,
                                            &db,
                                            &why) == 0))
    {
        D_TEST_NOTE("%s",
                    why);
    }

    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") == 0);
    (void)d_neo4j_close(db);
    d_db_free(why);
    d_internal_tests_neo4j_host_join(host);
    (void)d_tests_neo4j_heard_bytes(&host->scripts[0],
                                    25u);
    snprintf(text,
             sizeof(text),
             "routing: {address: '127.0.0.1:%u', region: 'eu', x: '&'}}",
             host->port);
    D_TEST_EXPECT(strstr(d_tests_neo4j_heard(&host->scripts[0]),
                         text) != NULL);
    (void)d_tests_neo4j_heard(&host->scripts[0]);
    snprintf(text,
             sizeof(text),
             "ROUTE {address: '127.0.0.1:%u', region: 'eu', x: '&'} ['b:1'] "
             "{db: 'movies', imp_user: 'eve'}\n"
             "RUN 'X' {} {bookmarks: ['b:1'], db: 'movies', imp_user: 'eve'}\n"
             "PULL {n: 1000}\nGOODBYE",
             host->port);
    D_TEST_EXPECT(d_tests_neo4j_hears(&host->scripts[0],
                                      text));
    d_internal_tests_neo4j_host_free(host);

    return true;
}

/*
d_tests_neo4j_loopback_route_on
  neo4j:// where another server is the one
  Tests the following:
  - the first is asked for the table of no database by name, and told goodbye
  - the one its table names for what the connection is for is gone to, past one
    that does not answer and one that is no address
  - a table without such a server, or none, is D_NEO4J_LAYER_NO_ROUTE; one whose
    servers do not answer the last one's failure; a table refused the server's
    own
*/
bool
d_tests_neo4j_loopback_route_on(void)
{
    static const struct dj_neo4j_setting read[] =
    {
        { D_NEO4J_SETTING_ACCESS, D_NEO4J_ACCESS_READ, NULL }
    };
    const unsigned dead = d_internal_tests_neo4j_dead_port();
    struct dj_internal_tests_neo4j_host* const second =
        d_internal_tests_neo4j_host_new(2u,
                                        NULL);
    struct dj_neo4j_options options = { NULL, NULL, NULL, NULL, 0u, NULL };
    struct dj_neo4j*        db      = NULL;
    char                    text[512];  // filled before it is read

    if (!second)
    {
        D_TEST_SKIP("no sockets on this machine");
    }

    d_tests_neo4j_say_welcome(&second->scripts[0],
                              508u);
    d_tests_neo4j_say_welcome(&second->scripts[1],
                              504u);
    D_TEST_REQUIRE(d_internal_tests_neo4j_host_start(second));

    // for writing, then for reading, then for what there is none of
    for (unsigned i = 0u; i < 7u; ++i)
    {
        static const int results[7] =
        {
            0, 0, D_NEO4J_LAYER_NO_ROUTE,
            D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CONNECTION_REFUSED,
            D_NEO4J_ERROR_DATABASE_NOT_FOUND, D_NEO4J_LAYER_NO_ROUTE,
            D_NEO4J_LAYER_NO_ROUTE
        };
        struct dj_internal_tests_neo4j_host* const first =
            d_internal_tests_neo4j_host_new(1u,
                                            NULL);

        D_TEST_REQUIRE(first != NULL);
        d_tests_neo4j_say_welcome(&first->scripts[0],
                                  508u);

        if (i < 3u)
        {
            snprintf(text,
                     sizeof(text),
                     "SUCCESS {rt: {servers: [{addresses: ['127.0.0.1:%u', "
                     "'127.0.0.1:%u', 'no address:x'], role: '%s'}, "
                     "{addresses: ['127.0.0.1:%u'], role: 'ROUTE'}]}}",
                     dead,
                     second->port,
                     (i == 0u)   ? "WRITE"
                     : (i == 1u) ? "READ"
                                 : "OTHER",
                     first->port);
        }
        else if (i == 3u)
        {
            snprintf(text,
                     sizeof(text),
                     "SUCCESS {rt: {servers: [{addresses: ['127.0.0.1:%u', "
                     "'none:x'], role: 'WRITE'}, {addresses: 5, role: "
                     "'WRITE'}, 7]}}",
                     dead);
        }
        else
        {
            snprintf(text,
                     sizeof(text),
                     "%s",
                     (i == 4u)   ? "FAILURE {code: 'Neo.ClientError.Database."
                                   "DatabaseNotFound', message: 'none'}"
                     : (i == 5u) ? "SUCCESS {rt: {servers: 5}}"
                                 : "SUCCESS {}");
        }

        d_tests_neo4j_say(&first->scripts[0],
                          text);
        D_TEST_REQUIRE(d_internal_tests_neo4j_host_start(first));
        snprintf(text,
                 sizeof(text),
                 "neo4j://127.0.0.1:%u",
                 first->port);
        options.uri = text;

        char*     why    = NULL;
        const int result = d_neo4j_connect_with(&options,
                                                read,
                                                (i == 1u) ? 1u
                                                          : 0u,
                                                &db,
                                                &why);

        if (!D_TEST_EXPECT(result == results[i]))
        {
            D_TEST_NOTE("case %u: %d, %s",
                        i,
                        result,
                        (why) ? why
                              : "no reason");
        }

        D_TEST_EXPECT((db != NULL) == (i < 2u));

        if (i == 2u)
        {
            D_TEST_EXPECT( (why) &&
                           (strstr(why,
                                   "that writes") != NULL) );
        }

        // the two versions tell which of the second's scripts it was
        D_TEST_EXPECT(d_neo4j_bolt_version(db) == ((i == 0u)   ? 508u
                                                   : (i == 1u) ? 504u
                                                               : 0u));
        d_db_free(why);
        (void)d_neo4j_close(db);
        d_internal_tests_neo4j_host_join(first);
        (void)d_tests_neo4j_heard_bytes(&first->scripts[0],
                                        25u);

        (void)d_tests_neo4j_heard(&first->scripts[0]);
        (void)d_tests_neo4j_heard(&first->scripts[0]);
        snprintf(text,
                 sizeof(text),
                 "ROUTE {address: '127.0.0.1:%u'} [] {}\nGOODBYE",
                 first->port);
        D_TEST_EXPECT(d_tests_neo4j_hears(&first->scripts[0],
                                          text));
        d_internal_tests_neo4j_host_free(first);
    }

    d_internal_tests_neo4j_host_free(second);

    return true;
}

/*
d_tests_neo4j_loopback_silence
  a server that says nothing more
  Tests the following:
  - the program's limit, and, without one, the server's own advice: net's
    D_NET_ERROR_TIMED_OUT, no sooner and not much later, and the connection is
    gone
*/
bool
d_tests_neo4j_loopback_silence(void)
{
    static const struct dj_neo4j_setting limit[] =
    {
        { D_NEO4J_SETTING_IO_TIMEOUT, 300ul, NULL }
    };

    for (unsigned i = 0u; i < 2u; ++i)
    {
        struct dj_internal_tests_neo4j_host* const host =
            d_internal_tests_neo4j_host_new(1u,
                                            NULL);
        struct dj_neo4j_options options = { "127.0.0.1", NULL, NULL, NULL, 0u,
                                            NULL };
        struct dj_neo4j*        db      = NULL;
        const int64_t           least   = (i == 0u) ? 300
                                                    : 1000;

        if (!host)
        {
            D_TEST_SKIP("no sockets on this machine");
        }

        d_tests_neo4j_say_bytes(&host->scripts[0],
                                "00 00 04 05");
        d_tests_neo4j_say(&host->scripts[0],
                          "SUCCESS {hints: {connection.recv_timeout_seconds: "
                          "1}}\nSUCCESS {}");
        D_TEST_REQUIRE(d_internal_tests_neo4j_host_start(host));
        options.port = host->port;
        D_TEST_REQUIRE(d_neo4j_connect_with(&options,
                                            limit,
                                            (i == 0u) ? 1u
                                                      : 0u,
                                            &db,
                                            NULL) == 0);

        const int64_t start  = d_monotonic_time_ms();
        const int     result = d_neo4j_exec(db,
                                            "X");
        const int64_t took   = d_monotonic_time_ms() - start;

        D_TEST_EXPECT(result ==
                      (D_NEO4J_LAYER_NET + (int)D_NET_ERROR_TIMED_OUT));

        // a clock may be coarse, and a machine busy
        if (!D_TEST_EXPECT( (took >= (least - 50)) &&
                            (took < (least + 3000)) ))
        {
            D_TEST_NOTE("it took %ld ms",
                        (long)took);
        }

        D_TEST_EXPECT(!d_neo4j_is_open(db));
        (void)d_neo4j_close(db);
        d_internal_tests_neo4j_host_free(host);
    }

    return true;
}

/*
d_tests_neo4j_loopback_again
  a connection made again
  Tests the following:
  - after one was lost, and with one that stands, which is told goodbye; the
    database and the bookmarks stay, a transaction does not
  - a cursor of the one that stood says so, whatever failed before
  - where the server refuses the user, or nobody answers, the handle is closed
    and can be tried again
*/
bool
d_tests_neo4j_loopback_again(void)
{
    struct dj_internal_tests_neo4j_host* const host =
        d_internal_tests_neo4j_host_new(4u,
                                        NULL);
    struct dj_neo4j_options options = { "127.0.0.1", "ada", "pw", "movies", 0u,
                                        NULL };
    struct dj_neo4j*             db     = NULL;
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* record = NULL;

    if (!host)
    {
        D_TEST_SKIP("no sockets on this machine");
    }

    for (size_t i = 0u; i < 3u; ++i)
    {
        d_tests_neo4j_say_welcome(&host->scripts[i],
                                  508u);
    }

    d_tests_neo4j_say(&host->scripts[0],
                      "SUCCESS {fields: []}\nSUCCESS {bookmark: 'b:1'}");
    host->ends[0] = true;
    d_tests_neo4j_say(&host->scripts[1],
                      "SUCCESS {}\nSUCCESS {fields: ['a']}\nRECORD [1]");
    d_tests_neo4j_say_bytes(&host->scripts[3],
                            "00 00 01 FF 01 00 00 08 05 00");
    d_tests_neo4j_say(&host->scripts[3],
                      "SUCCESS {}\n"
                      "FAILURE {neo4j_code: 'Neo.ClientError.Security."
                      "Unauthorized', message: 'no'}");
    D_TEST_REQUIRE(d_internal_tests_neo4j_host_start(host));
    options.port = host->port;
    D_TEST_REQUIRE(d_neo4j_connect(&options,
                                   &db) == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "X") == 0);
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "Y") ==
                  (D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CLOSED));
    D_TEST_EXPECT(!d_neo4j_is_open(db));
    D_TEST_EXPECT(d_neo4j_reconnect(db) == 0);
    D_TEST_EXPECT( (d_neo4j_is_open(db))    &&
                   (strcmp(d_neo4j_database(db),
                           "movies") == 0)  &&
                   (strcmp(d_neo4j_bookmark(db),
                           "b:1") == 0) );
    D_TEST_EXPECT(d_neo4j_begin(db) == 0);
    D_TEST_REQUIRE(d_neo4j_query_cursor(db,
                                        &cursor,
                                        "Z",
                                        NULL,
                                        0u) == 0);
    D_TEST_EXPECT(d_neo4j_execf(db,
                                "%y") == D_DB_INVALID_ARGUMENT);
    D_TEST_EXPECT(d_neo4j_reconnect(db) == 0);
    D_TEST_EXPECT( (d_neo4j_is_open(db)) &&
                   (!d_neo4j_in_transaction(db)) );
    D_TEST_EXPECT(d_neo4j_cursor_next(cursor,
                                      &record) == D_NEO4J_LAYER_CLOSED);
    D_TEST_EXPECT(strstr(d_neo4j_error_message(db),
                         "closed before the rest") != NULL);
    D_TEST_EXPECT(d_neo4j_cursor_close(cursor) == 0);
    D_TEST_EXPECT(d_neo4j_reconnect(db) == D_NEO4J_ERROR_SECURITY_UNAUTHORIZED);
    D_TEST_EXPECT(!d_neo4j_is_open(db));
    d_internal_tests_neo4j_host_join(host);
    d_tcp_listener_close(&host->listener);
    D_TEST_EXPECT(d_neo4j_reconnect(db) ==
                  (D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CONNECTION_REFUSED));
    D_TEST_EXPECT(!d_neo4j_is_open(db));
    D_TEST_EXPECT(d_neo4j_exec(db,
                               "Z") == D_NEO4J_LAYER_CLOSED);
    (void)d_neo4j_close(db);

    for (size_t i = 0u; i < 4u; ++i)
    {
        (void)d_tests_neo4j_heard_bytes(&host->scripts[i],
                                        25u);
        (void)d_tests_neo4j_heard(&host->scripts[i]);
        D_TEST_EXPECT(d_tests_neo4j_hears(&host->scripts[i],
                                          "LOGON {scheme: 'basic', principal: "
                                          "'ada', credentials: 'pw'}"));
    }

    D_TEST_EXPECT(d_tests_neo4j_hears(&host->scripts[1],
                                      "BEGIN {bookmarks: ['b:1'], db: "
                                      "'movies'}\nRUN 'Z' {} {}\n"
                                      "PULL {n: 1000}\nGOODBYE"));
    D_TEST_EXPECT(d_tests_neo4j_hears(&host->scripts[2],
                                      "GOODBYE"));
    // the server that refuses hangs up itself
    D_TEST_EXPECT(d_tests_neo4j_heard(&host->scripts[3])[0] == '\0');
    d_internal_tests_neo4j_host_free(host);

    return true;
}

/**
 * @brief A transaction's work: one statement.
 *
 * @param[in,out] _db    the handle.
 * @param[in,out] _user  an int, counted up.
 * @return the statement's result.
 */
static
int
d_internal_tests_neo4j_statement(
    struct dj_neo4j* _db,
    void*            _user
)
{
    ++*(int*)_user;

    return d_neo4j_exec(_db,
                        "X");
}

/*
d_tests_neo4j_loopback_transact
  work run again over a new connection
  Tests the following:
  - after the connection went in the middle of it, and after a server that no
    longer leads: the handle connects again, and the work is committed there
  - a commit whose answer was lost is not run again
*/
bool
d_tests_neo4j_loopback_transact(void)
{
    static const char* const firsts[3] =
    {
        "SUCCESS {}\nSUCCESS {fields: []}",
        ("SUCCESS {}\nFAILURE {code: 'Neo.ClientError.Cluster.NotALeader', "
         "message: 'a'}\nIGNORED\nSUCCESS {}"),
        "SUCCESS {}\nSUCCESS {fields: []}\nSUCCESS {}"
    };

    for (unsigned i = 0u; i < 3u; ++i)
    {
        struct dj_internal_tests_neo4j_host* const host =
            d_internal_tests_neo4j_host_new((i == 2u) ? 1u
                                                      : 2u,
                                            NULL);
        struct dj_neo4j_options options = { "127.0.0.1", NULL, NULL, NULL, 0u,
                                            NULL };
        struct dj_neo4j*        db      = NULL;
        int                     runs    = 0;

        if (!host)
        {
            D_TEST_SKIP("no sockets on this machine");
        }

        d_tests_neo4j_say_welcome(&host->scripts[0],
                                  504u);
        d_tests_neo4j_say(&host->scripts[0],
                          firsts[i]);
        host->ends[0] = (i != 1u);
        d_tests_neo4j_say_welcome(&host->scripts[1],
                                  504u);
        d_tests_neo4j_say(&host->scripts[1],
                          "SUCCESS {}\nSUCCESS {fields: []}\nSUCCESS {}\n"
                          "SUCCESS {bookmark: 'b:2'}");
        D_TEST_REQUIRE(d_internal_tests_neo4j_host_start(host));
        options.port = host->port;
        D_TEST_REQUIRE(d_neo4j_connect(&options,
                                       &db) == 0);

        const int result = d_neo4j_transact(db,
                                            NULL,
                                            d_internal_tests_neo4j_statement,
                                            &runs);

        if (i < 2u)
        {
            D_TEST_EXPECT( (result == 0)  &&
                           (runs == 2)    &&
                           (strcmp(d_neo4j_bookmark(db),
                                   "b:2") == 0) );
        }
        else
        {
            D_TEST_EXPECT( (result ==
                                (D_NEO4J_LAYER_NET +
                                 (int)D_NET_ERROR_CLOSED)) &&
                           (runs == 1) );
        }

        (void)d_neo4j_close(db);
        d_internal_tests_neo4j_host_free(host);
    }

    return true;
}

/**
 * @brief A server's side of TLS.
 *
 * @param[out] _context      receives it.
 * @param[in]  _certificate  the server's certificate's file.
 * @param[in]  _key          its key's.
 * @param[in]  _asks         the file of the certificates it asks its clients'
 *                           to be vouched for by; `NULL` asks for none.
 * @return whether there is one.
 */
static
bool
d_internal_tests_neo4j_tls_server(
    struct dj_tls_context* _context,
    const char*            _certificate,
    const char*            _key,
    const char*            _asks
)
{
    struct dj_tls_config config;  // filled before it is read

    d_tls_config_init(&config,
                      D_TLS_ROLE_SERVER);
    config.use_system_trust = false;
    config.certificate_file = _certificate;
    config.private_key_file = _key;

    if (_asks)
    {
        config.verify  = D_TLS_VERIFY_REQUIRED;
        config.ca_file = _asks;
    }

    return (d_tls_context_init(_context,
                               d_tls_engine_openssl(),
                               &config) ==
            D_TLS_OK);
}

/*
d_tests_neo4j_loopback_tls
  TLS, and whom it trusts
  Tests the following:
  - a certificate vouched for by the file given, for the host's name; any, for
    +ssc; the same of a server that is asked for its cluster's
  - one the system does not vouch for, one that has run out, one of another
    authority; a server that speaks no TLS, and one that speaks nothing else
  - a server that asks for the client's own
  - over a connection of the program's
*/
bool
d_tests_neo4j_loopback_tls(void)
{
    // what the server has, how it is connected to, and what comes of it: 0,
    // TLS's failure, or -1 for any failure
    static const struct
    {
        const char* scheme;       // before ://127.0.0.1
        int         certificate;  // 0 the server's, 1 run out, 2 a rogue's; -1:
                                  // the server speaks no TLS; -2: it hangs up
        bool        vouched;      // the authority's file is given
        bool        asks;         // the server asks for the client's own
        bool        shows;        // and it has one
        int         result;
        const char* words;        // in the reason; NULL: any
    } rows[] =
    {
        { "bolt+s",    0,  true,  false, false, 0, NULL },
        { "bolt+ssc",  0,  false, false, false, 0, NULL },
        { "bolt+ssc",  1,  false, false, false, 0, NULL },
        { "neo4j+s",   0,  true,  false, false, 0, NULL },
        { "neo4j+ssc", 2,  false, false, false, 0, NULL },
        { "bolt+s",    0,  false, false, false,
          D_NEO4J_LAYER_TLS + (int)D_TLS_ERROR_VERIFY, "issuer" },
        { "bolt+s",    1,  true,  false, false,
          D_NEO4J_LAYER_TLS + (int)D_TLS_ERROR_VERIFY, "expired" },
        { "bolt+s",    2,  true,  false, false,
          D_NEO4J_LAYER_TLS + (int)D_TLS_ERROR_VERIFY, "issuer" },
        { "bolt+s",    0,  true,  true,  true,  0, NULL },
        { "bolt+s",    0,  true,  true,  false, -1, NULL },
        { "bolt+s",    -1, true,  false, false, -1, NULL },
        { "bolt+s",    -2, true,  false, false,
          D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CLOSED, NULL },
        { "bolt",      0,  false, false, false, -1, NULL }
    };
    struct dj_tests_net_pki pki;  // filled before it is read

    if ( (!d_tls_engine_openssl()) ||
         (!d_tests_net_pki_make(&pki)) )
    {
        D_TEST_SKIP("no TLS library in this build");
    }

    const char* const files[3][2] =
    {
        { pki.server_cert,  pki.server_key  },
        { pki.expired_cert, pki.expired_key },
        { pki.rogue_cert,   pki.rogue_key   }
    };

    for (size_t i = 0u; i < (sizeof(rows) / sizeof(rows[0])); ++i)
    {
        struct dj_tls_context context;  // filled before it is read
        const bool            speaks = (rows[i].certificate >= 0);

        memset(&context,
               0,
               sizeof(context));

        if (speaks)
        {
            D_TEST_REQUIRE(
                d_internal_tests_neo4j_tls_server(&context,
                                                  files[rows[i].certificate][0],
                                                  files[rows[i].certificate][1],
                                                  (rows[i].asks) ? pki.ca
                                                                 : NULL));
        }

        struct dj_internal_tests_neo4j_host* const host =
            d_internal_tests_neo4j_host_new(1u,
                                            (speaks) ? &context
                                                     : NULL);
        struct dj_neo4j_options options     = { NULL, "ada", "pw", NULL, 0u,
                                                NULL };
        struct dj_neo4j_setting settings[3];  // filled before it is read
        size_t                  count       = 0u;
        struct dj_neo4j*        db          = NULL;
        char*                   why         = NULL;
        char                    uri[128];  // filled before it is read

        D_TEST_REQUIRE(host != NULL);
        memset(settings,
               0,
               sizeof(settings));

        if (rows[i].vouched)
        {
            settings[count].name   = D_NEO4J_SETTING_TLS_CA_FILE;
            settings[count++].text = pki.ca;
        }

        if (rows[i].shows)
        {
            settings[count].name   = D_NEO4J_SETTING_TLS_CERTIFICATE_FILE;
            settings[count++].text = pki.client_cert;
            settings[count].name   = D_NEO4J_SETTING_TLS_KEY_FILE;
            settings[count++].text = pki.client_key;
        }

        if (rows[i].certificate != -2)
        {
            d_tests_neo4j_say_welcome(&host->scripts[0],
                                      508u);

            // its own address is the whole of its table
            if (strncmp(rows[i].scheme,
                        "neo4j",
                        5u) == 0)
            {
                snprintf(uri,
                         sizeof(uri),
                         "SUCCESS {rt: {servers: [{addresses: "
                         "['127.0.0.1:%u'], role: 'WRITE'}]}}",
                         host->port);
                d_tests_neo4j_say(&host->scripts[0],
                                  uri);
            }

            d_tests_neo4j_say(
                &host->scripts[0],
                "SUCCESS {fields: ['x']}\nRECORD [1]\nSUCCESS {}");
        }

        host->ends[0] = (rows[i].certificate == -2);
        D_TEST_REQUIRE(d_internal_tests_neo4j_host_start(host));
        snprintf(uri,
                 sizeof(uri),
                 "%s://127.0.0.1:%u",
                 rows[i].scheme,
                 host->port);
        options.uri = uri;

        const int result = d_neo4j_connect_with(&options,
                                                settings,
                                                count,
                                                &db,
                                                &why);
        int64_t   number = 0;

        if (!D_TEST_EXPECT( (result == rows[i].result) ||
                            ( (rows[i].result == -1) &&
                              (result != 0) ) ))
        {
            D_TEST_NOTE("case %lu: %d, %s",
                        (unsigned long)i,
                        result,
                        (why) ? why
                              : "no reason");
        }

        D_TEST_EXPECT((why != NULL) == (result != 0));

        // what is wrong with a certificate is said
        if ( (rows[i].words) &&
             (why) )
        {
            D_TEST_EXPECT(strstr(why,
                                 rows[i].words) != NULL);
        }

        if (db)
        {
            D_TEST_EXPECT( (d_neo4j_query_int64(db,
                                                &number,
                                                "X") == 0) &&
                           (number == 1) );
        }

        d_db_free(why);
        (void)d_neo4j_close(db);
        d_internal_tests_neo4j_host_free(host);
        d_tls_context_destroy(&context);
    }

    d_tests_net_pki_remove(&pki);

    return true;
}

/*
d_tests_neo4j_loopback_tls_given
  TLS as a setting asks for it
  Tests the following:
  - over a connection of the program's, whose server's name only it knows: the
    certificate must be vouched for, and may be any host's
  - the setting replaces what the text says
  - a file that is not there is TLS's failure, not a crash
*/
bool
d_tests_neo4j_loopback_tls_given(void)
{
    struct dj_tests_net_pki pki;  // filled before it is read
    struct dj_tls_context   context;  // filled before it is read
    struct dj_neo4j*        db = NULL;

    memset(&context,
           0,
           sizeof(context));

    if ( (!d_tls_engine_openssl()) ||
         (!d_tests_net_pki_make(&pki)) )
    {
        D_TEST_SKIP("no TLS library in this build");
    }

    const struct dj_neo4j_setting settings[3] =
    {
        { D_NEO4J_SETTING_TLS,         D_NEO4J_TLS_VERIFY, NULL             },
        { D_NEO4J_SETTING_TLS_CA_FILE, 0ul,                pki.ca           },
        { D_NEO4J_SETTING_TLS_CA_FILE, 0ul,                "/no/such/file"  }
    };

    D_TEST_REQUIRE(d_internal_tests_neo4j_tls_server(&context,
                                                     pki.server_cert,
                                                     pki.server_key,
                                                     NULL));

    struct dj_internal_tests_neo4j_host* const host =
        d_internal_tests_neo4j_host_new(3u,
                                        &context);
    struct dj_neo4j_options  options = { NULL, NULL, NULL, NULL, 0u, NULL };
    struct dj_tcp_connection own;       // filled before it is read
    struct dj_net_endpoint   endpoint;  // filled before it is read
    char                     uri[64];

    D_TEST_REQUIRE(host != NULL);

    for (size_t i = 0u; i < 3u; ++i)
    {
        d_tests_neo4j_say_welcome(&host->scripts[i],
                                  508u);
    }

    D_TEST_REQUIRE(d_internal_tests_neo4j_host_start(host));
    d_tcp_connection_init(&own);
    d_net_endpoint_init(&endpoint);
    D_TEST_REQUIRE(d_net_endpoint_set(&endpoint,
                                      d_pack_text_from_cstr("127.0.0.1"),
                                      (dj_net_port)host->port,
                                      D_NET_PROTOCOL_TCP) == D_NET_OK);
    D_TEST_REQUIRE(d_tcp_connect(&own,
                                 &endpoint,
                                 NULL) == D_NET_OK);
    D_TEST_EXPECT(d_neo4j_adopt(&own.base,
                                false,
                                NULL,
                                settings,
                                2u,
                                &db,
                                NULL) == 0);
    D_TEST_EXPECT(d_neo4j_is_open(db));
    (void)d_neo4j_close(db);
    D_TEST_EXPECT(d_tcp_connection_is_open(&own));
    d_tcp_connection_close(&own);
    snprintf(uri,
             sizeof(uri),
             "bolt://127.0.0.1:%u",
             host->port);
    options.uri = uri;
    D_TEST_EXPECT(d_neo4j_connect_with(&options,
                                       settings,
                                       2u,
                                       &db,
                                       NULL) == 0);
    (void)d_neo4j_close(db);

    char*     why    = NULL;
    const int result = d_neo4j_connect_with(&options,
                                            settings,
                                            3u,
                                            &db,
                                            &why);

    D_TEST_EXPECT( (result > D_NEO4J_LAYER_TLS)  &&
                   (db == NULL)                  &&
                   (why)                         &&
                   (why[0] != '\0') );
    d_db_free(why);
    d_internal_tests_neo4j_host_free(host);
    d_tls_context_destroy(&context);
    d_tests_net_pki_remove(&pki);

    return true;
}
