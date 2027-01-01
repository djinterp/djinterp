/*******************************************************************************
* djinterp [net]                                           sftp_client_tests.cpp
*
* C++ tests for net/sftp/sftp_client.hpp: the tiered interface over the C
* client, against OpenSSH's own sftp-server, run as a child process whose
* stdin and stdout are one end of a socket pair: a real server, reached by
* client::open over the other end - tcp.hpp's DSocketConnection, handed to
* the C client by net.hpp's DCConnectionAdapter - with no SSH session in
* between; and over C++ connections that fail as told. POSIX only; the
* server's tests skip where sftp-server is not installed. The core compiles at
* C++98, re_std::expected's value-returning forms included; C++11 adds
* lambdas. The error is scoped in a struct at every level (decision 3.4).
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/sftp/sftp_client_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.29
*                                                            revised: 2026.12.30
*******************************************************************************/
// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::memcmp, std::strlen
#include <string>   // std::string
// POSIX
#include <fcntl.h>       // open, O_*
#include <signal.h>      // signal, SIGPIPE
#include <sys/socket.h>  // socketpair
#include <sys/stat.h>    // stat
#include <sys/types.h>   // pid_t
#include <sys/wait.h>    // waitpid
#include <unistd.h>      // fork, dup2, execl, close
// djinterp
#include "../../../../../../inc/djinterp/modules/net/cpp/net_common.hpp"  // net::DConnection
#include "../../../../../../inc/djinterp/modules/net/cpp/sftp/sftp.hpp"  // sftp::DClient
#include "../../../../../../inc/djinterp/modules/net/cpp/tcp/tcp.hpp"  // DSocketConnection
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
// re_std
#include "../../../../../../inc/re_std/cpp/expected/expected.hpp"  // re_std::expected


// the clients need a 64-bit integer type; where there is none (ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS)
// they compile to nothing, and the tests with them
#if (D_INTERNAL_NET_HAS_INT64 == 1)
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
// std
#include <type_traits>  // std::is_copy_constructible
#endif

namespace net  = djinterp::net;
namespace sftp = djinterp::net::sftp;

// D_TESTS_SFTP_CLIENT_CHECK
//   macro: one check, recorded in the test DTest is running; its
// condition's text names it when it fails.
#define D_TESTS_SFTP_CLIENT_CHECK(c)                                           \
    (void)d_test_suite_require(((c) ? true : false),                           \
                               #c,                                             \
                               __FILE__,                                       \
                               __LINE__)

// DChild
//   struct: the child server, and our end of the socket pair its stdin and
// stdout are.
struct DChild
{
    pid_t pid;
    int   fd;
};

static const char* SERVER = "/usr/lib/openssh/sftp-server";

/**
 * @brief Starts OpenSSH's sftp-server as a child whose stdin and stdout are one
 *        end of a socket pair; false where it is not installed.
 *
 * @param[out] _child  receives the child: its process and its end of the pair.
 * @return true when it started; false where sftp-server is not installed.
 */
static
bool
spawn(
    DChild& _child
)
{
    int pair[2] = {};

    // a connected pair: one end the server's standard input and output, the
    // other the test's
    if (::socketpair(AF_UNIX,
                     SOCK_STREAM,
                     0,
                     pair) != 0)
    {
        return false;
    }

    _child.pid = ::fork();

    // the child: the server, reading and writing its end of the pair
    if (_child.pid == 0)
    {
        ::dup2(pair[1],
               0);
        ::dup2(pair[1],
               1);
        ::close(pair[0]);
        ::close(pair[1]);
        ::execl(SERVER,
                SERVER,
                (char*)NULL);
        ::_exit(127);
    }

    ::close(pair[1]);
    _child.fd = pair[0];

    return _child.pid > 0;
}

/**
 * @brief Waits for the server to exit, which it does at the end of its input,
 *        once our end is closed.
 *
 * @param[in,out] _child  the child.
 */
static
void
reap(
    DChild& _child
)
{
    int status = 0;
    ::waitpid(_child.pid,
              &status,
              0);

    return;
}

// DFailing
//   class: a connection whose reads fail as told - DIoError::none ends the
// stream - and whose writes all succeed; it counts its closes.
class DFailing : public net::DConnection
{
public:
    /**
     * @brief Makes a connection whose reads fail as told.
     *
     * @param[in] _error  the error each read gives; DIoError::none ends the
     *                    stream.
     */
    explicit
    DFailing(
        net::DIoError::value _error
    )
        : m_error(_error),
          m_closes(0)
    {}

    /**
     * @brief Reads nothing.
     *
     * @param[out] _buffer    unused.
     * @param[in]  _capacity  unused.
     * @return no bytes, and the error it was told.
     */
    net::DIoResult read(
        void*       _buffer,
        std::size_t _capacity
    ) D_OVERRIDE
    {
        (void)_buffer;
        (void)_capacity;

        return net::DIoResult(0u,
                              m_error);
    }

    /**
     * @brief Takes every byte.
     *
     * @param[in] _data  the bytes.
     * @param[in] _size  how many.
     * @return all of them, with no error.
     */
    net::DIoResult write(
        const void* _data,
        std::size_t _size
    ) D_OVERRIDE
    {
        (void)_data;

        return net::DIoResult(_size,
                              net::DIoError::none);
    }

    /**
     * @brief Whether the connection is open.
     *
     * @return true until it is first closed.
     */
    bool is_open() const D_OVERRIDE
    {
        return m_closes == 0;
    }

    /**
     * @brief Counts a close.
     */
    void close() D_OVERRIDE
    {
        m_closes++;

        return;
    }

    /**
     * @brief How many closes were asked.
     *
     * @return the count.
     */
    int closes() const
    {
        return m_closes;
    }

private:
    net::DIoError::value m_error;
    int                  m_closes;
};

/*
tests_sftp_client_failing
  A failing stream: the client over a stream that fails beneath it.
  Tests the following:
  - a stream timing out: TRANSPORT, net_error() TIMED_OUT, no SSH status without
    a channel, and the client closed
  - a stream ended CONNECTION_LOST with CLOSED, and one reset CONNECTION_LOST
    with CONNECTION_RESET
  - no connection refused as an argument
  - each connection left to its owner, never closed
*/
static
bool
tests_sftp_client_failing(void)
{
    DFailing                   timed(net::DIoError::timed_out);
    DFailing                   ended(net::DIoError::none);
    DFailing                   reset(net::DIoError::connection_reset);
    net::DCConnectionAdapter timed_adapter(timed);
    net::DCConnectionAdapter ended_adapter(ended);
    net::DCConnectionAdapter reset_adapter(reset);
    sftp::DClient              c;
    D_TESTS_SFTP_CLIENT_CHECK(c.open(timed_adapter.get()) ==
                              sftp::DError::transport);
    D_TESTS_SFTP_CLIENT_CHECK( (c.net_error() == D_NET_ERROR_TIMED_OUT)  &&
                               (c.ssh_status() == D_SSH_OK)              &&
                               (!c.is_open()) );
    D_TESTS_SFTP_CLIENT_CHECK( (c.open(ended_adapter.get()) ==
                                sftp::DError::connection_lost) &&
                               (c.net_error() == D_NET_ERROR_CLOSED) );
    D_TESTS_SFTP_CLIENT_CHECK( (c.open(reset_adapter.get()) ==
                                sftp::DError::connection_lost) &&
                               (c.net_error() ==
                                D_NET_ERROR_CONNECTION_RESET) );
    D_TESTS_SFTP_CLIENT_CHECK(c.open(NULL) == sftp::DError::invalid_argument);
    c.close();
    D_TESTS_SFTP_CLIENT_CHECK( (timed.closes() == 0)  &&
                               (ended.closes() == 0)  &&
                               (reset.closes() == 0) );

    return true;
}

// DCompare
//   struct: a sink, as a function object: counts the bytes, and compares them
// with the expected ones.
struct DCompare
{
    /**
     * @brief Makes a sink that compares what it is given with the expected
     *        bytes.
     *
     * @param[in] _expected  the bytes expected, borrowed.
     */
    explicit
    DCompare(
        const std::string& _expected
    )
        : expected(&_expected),
          at(0u),
          same(true)
    {}

    /**
     * @brief Counts the bytes and compares them with the expected ones, from
     *        where the last left off.
     *
     * @param[in] _data  the bytes.
     * @param[in] _size  how many.
     * @return DError::none.
     */
    sftp::DError::value operator()(
        const char* _data,
        std::size_t _size
    )
    {
        same = ( (same)                            &&
                 (at + _size <= expected->size())  &&
                 (std::memcmp(expected->data() + at,
                              _data,
                              _size) == 0) );
        at += _size;

        return sftp::DError::none;
    }

    const std::string* expected;
    std::size_t        at;
    bool               same;
};

// DFinder
//   struct: a directory walker that looks for one name, and counts the entries.
struct DFinder
{
    /**
     * @brief Makes a walker that looks for one name.
     *
     * @param[in] _wanted  the name, borrowed.
     */
    explicit
    DFinder(
        const char* _wanted
    )
        : wanted(_wanted),
          found(false),
          entries(0)
    {}

    /**
     * @brief Counts an entry, and notes whether it is the one sought.
     *
     * @param[in] _entry  the entry.
     * @return DError::none.
     */
    sftp::DError::value operator()(
        const sftp::DName& _entry
    )
    {
        entries++;
        found = ( (found) ||
                  ( (_entry.filename.length == std::strlen(wanted)) &&
                    (std::memcmp(_entry.filename.data,
                                 wanted,
                                 _entry.filename.length) == 0) ) );

        return sftp::DError::none;
    }

    const char* wanted;
    bool        found;
    int         entries;
};

/**
 * @brief A whole session against the real server: a file opened, written, read
 *        back and stat'ed; realpath, a symlink and readlink; a rename, a
 *        listing, get, and the removals.
 *
 * @param[in,out] _c    the open client.
 * @param[in]     _dir  the directory the session works in.
 */
static
void
t_session(
    sftp::DClient&     _c,
    const std::string& _dir
)
{
    std::string where;
    D_TESTS_SFTP_CLIENT_CHECK( (_c.realpath(_dir.c_str(),
                                            where) == sftp::DError::none) &&
                               (where == _dir) );

    // a whole file up and back: 300 KB crosses many pipelined chunks
    std::string body(300000u,
                     '\0');

    // a pattern no run of zeros could pass for
    for (std::size_t i = 0u; i < body.size(); i++)
    {
        body[i] = (char)(i * 131u + 17u);
    }

    const std::string file = _dir + "/data.bin";
    D_TESTS_SFTP_CLIENT_CHECK(_c.put(file.c_str(),
                                     body) == sftp::DError::none);
    std::string back;
    D_TESTS_SFTP_CLIENT_CHECK( (_c.get(file.c_str(),
                                       back) == sftp::DError::none) &&
                               (back == body) );
    DCompare cmp(body);
    D_TESTS_SFTP_CLIENT_CHECK( (_c.get(file.c_str(),
                                       cmp) == sftp::DError::none)  &&
                               (cmp.same)                           &&
                               (cmp.at == body.size()) );

    sftp::DAttributes a = sftp::DAttributes();
    D_TESTS_SFTP_CLIENT_CHECK(_c.stat(file.c_str(),
                                      a) == sftp::DError::none);
    D_TESTS_SFTP_CLIENT_CHECK( ((a.flags & sftp::ATTR_SIZE) != 0u) &&
                               (a.size == 300000u) );

    // an open file: write at an offset, read it back, fstat, close
    sftp::DHandle     h     = sftp::DHandle();
    const std::string small = _dir + "/small.txt";
    D_TESTS_SFTP_CLIENT_CHECK(
        _c.open_file(small.c_str(),
                     sftp::OPEN_WRITE | sftp::OPEN_CREATE | sftp::OPEN_TRUNCATE,
                     NULL,
                     h) == sftp::DError::none);
    D_TESTS_SFTP_CLIENT_CHECK(_c.write(h,
                                       0u,
                                       "hello, sftp",
                                       11u) ==
                              sftp::DError::none);
    D_TESTS_SFTP_CLIENT_CHECK(_c.close_file(h) == sftp::DError::none);
    D_TESTS_SFTP_CLIENT_CHECK(_c.open_file(small.c_str(),
                                           sftp::OPEN_READ,
                                           NULL,
                                           h) ==
                              sftp::DError::none);
    char        buffer[32] = {};
    std::size_t got        = 0u;
    D_TESTS_SFTP_CLIENT_CHECK( (_c.read(h,
                                        7u,
                                        buffer,
                                        sizeof buffer,
                                        got) == sftp::DError::none)  &&
                               (got == 4u)                           &&
                               (std::memcmp(buffer,
                                            "sftp",
                                            4u) == 0) );
    D_TESTS_SFTP_CLIENT_CHECK(_c.read(h,
                                      11u,
                                      buffer,
                                      sizeof buffer,
                                      got) ==
                              sftp::DError::eof);
    D_TESTS_SFTP_CLIENT_CHECK( (_c.fstat(h,
                                         a) == sftp::DError::none) &&
                               (a.size == 11u) );
    D_TESTS_SFTP_CLIENT_CHECK(_c.close_file(h) == sftp::DError::none);

    // names: rename with replace, links, directories, listings
    const std::string moved = _dir + "/moved.txt";
    D_TESTS_SFTP_CLIENT_CHECK(_c.rename(small.c_str(),
                                        moved.c_str(),
                                        true) ==
                              sftp::DError::none);
    const std::string link = _dir + "/link";
    D_TESTS_SFTP_CLIENT_CHECK(_c.symlink("moved.txt",
                                         link.c_str()) ==
                              sftp::DError::none);
    std::string target;
    D_TESTS_SFTP_CLIENT_CHECK( (_c.readlink(link.c_str(),
                                            target) == sftp::DError::none) &&
                               (target == "moved.txt") );
    D_TESTS_SFTP_CLIENT_CHECK( (_c.lstat(link.c_str(),
                                         a) == sftp::DError::none) &&
                               (S_ISLNK(a.permissions)) );
    const std::string sub = _dir + "/sub";
    D_TESTS_SFTP_CLIENT_CHECK(_c.mkdir(sub.c_str()) == sftp::DError::none);
    DFinder f("sub");
    D_TESTS_SFTP_CLIENT_CHECK( (_c.list(_dir.c_str(),
                                        f) == sftp::DError::none)  &&
                               (f.found)                           &&
                               (f.entries >= 6) );

    // errors are values, switched on and described
    const sftp::DError::value e = _c.stat((_dir + "/missing").c_str(),
                                          a);
    D_TESTS_SFTP_CLIENT_CHECK( (e == sftp::DError::no_such_file) &&
                               (_c.status_code() == 2u) );
    int seen = 0;
    switch (e)
    {
        case sftp::DError::no_such_file:
            seen = 1;
            break;
        case sftp::DError::permission_denied:
            seen = 2;
            break;
        default:
            seen = 3;
            break;
    }

    D_TESTS_SFTP_CLIENT_CHECK(seen == 1);
    D_TESTS_SFTP_CLIENT_CHECK(
        std::strcmp(sftp::error_string(sftp::DError::eof),
                    d_sftp_error_string(D_SFTP_ERROR_EOF)) == 0);
    D_TESTS_SFTP_CLIENT_CHECK(
        sftp::to_c(sftp::from_c(D_SFTP_ERROR_MESSAGE_TOO_LARGE)) ==
        D_SFTP_ERROR_MESSAGE_TOO_LARGE);
    // to_net is d_sftp_error_to_net, error for error: the status codes, then
    // the client's own
    for (int n = 0; n <= 0x106; n = (n == 8) ? 0x100 : n + 1)
    {
        D_TESTS_SFTP_CLIENT_CHECK(djinterp::net::to_c(
            sftp::to_net(sftp::from_c(static_cast<dj_sftp_error>(n)))) ==
                                  d_sftp_error_to_net(
                                      static_cast<dj_sftp_error>(n)));
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    D_STATIC_ASSERT((!std::is_copy_constructible<sftp::DClient>::value),
                    "a client must not be copyable");
    D_STATIC_ASSERT((std::is_enum<sftp::DError::value>::value),
                    "an error is an enumeration scoped in a struct");
#endif
    // the value-returning forms, at every level
    typedef re_std::expected<sftp::DAttributes, sftp::DError::value>
                                                              attributes_result;
    typedef re_std::expected<std::string, sftp::DError::value>   text_result;
    typedef re_std::expected<sftp::DHandle, sftp::DError::value> handle_result;
    typedef re_std::expected<std::size_t, sftp::DError::value>   count_result;
    const attributes_result stat = _c.stat(file.c_str());
    D_TESTS_SFTP_CLIENT_CHECK( (stat.has_value()) &&
                               ((*stat).size == 300000u) );
    const attributes_result missing = _c.stat((_dir + "/missing").c_str());
    D_TESTS_SFTP_CLIENT_CHECK( (!missing.has_value()) &&
                               (missing.error() ==
                                sftp::DError::no_such_file) );
    const text_result real = _c.realpath(_dir.c_str());
    D_TESTS_SFTP_CLIENT_CHECK( (real.has_value()) &&
                               (*real == _dir) );
    const handle_result opened = _c.open_file(moved.c_str(),
                                              sftp::OPEN_READ);
    D_TESTS_SFTP_CLIENT_CHECK(opened.has_value());
    if (opened.has_value())
    {
        const count_result count = _c.read(*opened,
                                           0u,
                                           buffer,
                                           sizeof buffer);
        D_TESTS_SFTP_CLIENT_CHECK( (count.has_value()) &&
                                   (*count == 11u) );
        D_TESTS_SFTP_CLIENT_CHECK(_c.close_file(*opened) == sftp::DError::none);
    }

    const text_result pointed = _c.readlink(link.c_str());
    D_TESTS_SFTP_CLIENT_CHECK( (pointed.has_value()) &&
                               (*pointed == "moved.txt") );
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

    // lambdas written in place
    std::size_t total = 0u;
    D_TESTS_SFTP_CLIENT_CHECK( (_c.get(file.c_str(),
                                       [&total](const char*,
                                                std::size_t _size)
                                       {
                                           total += _size;

                                           return sftp::DError::none;
                                       }) == sftp::DError::none) &&
                               (total == 300000u) );
    int entries = 0;
    D_TESTS_SFTP_CLIENT_CHECK( (_c.list(_dir.c_str(),
                                        [&entries](const sftp::DName&)
                                        {
                                            entries++;

                                            return sftp::DError::none;
                                        }) == sftp::DError::none) &&
                               (entries >= 6) );
#endif

    D_TESTS_SFTP_CLIENT_CHECK(_c.remove(link.c_str()) == sftp::DError::none);
    D_TESTS_SFTP_CLIENT_CHECK(_c.remove(moved.c_str()) == sftp::DError::none);
    D_TESTS_SFTP_CLIENT_CHECK(_c.remove(file.c_str()) == sftp::DError::none);
    D_TESTS_SFTP_CLIENT_CHECK(_c.rmdir(sub.c_str()) == sftp::DError::none);

    return;
}

/*
tests_sftp_client_server
  OpenSSH's sftp-server, a child over a socket pair.
  Tests the following:
  - skipped where sftp-server is not installed
  - the client opening over the adapter, version 3
  - t_session's whole session in a fresh directory
  - close leaving the connection to its owner, still open
*/
static
bool
tests_sftp_client_server(void)
{
    // with no server there is nothing to open
    if (::access(SERVER,
                 X_OK) != 0)
    {
        D_TEST_SKIP("sftp-server is not installed");
    }

    char        pattern[] = "/tmp/sftp_cpp_XXXXXX";
    const char* made      = ::mkdtemp(pattern);
    D_TESTS_SFTP_CLIENT_CHECK(made != NULL);
    char              resolved[4096] = {};
    const std::string dir =
        ( (made) &&
          (::realpath(made,
                      resolved)) ) ? resolved : "";

    DChild server = DChild();
    D_TESTS_SFTP_CLIENT_CHECK(spawn(server));
    {
        // the client is made last, so it goes first, before what it borrows
        net::DSocketConnection    conn(server.fd,
                                       net::DProtocol::unix_socket);
        net::DCConnectionAdapter adapter(conn);
        sftp::DClient              c;
        D_TESTS_SFTP_CLIENT_CHECK( (!c.is_open()) &&
                                   (conn.is_open()) );
        D_TESTS_SFTP_CLIENT_CHECK(c.open(adapter.get()) == sftp::DError::none);
        D_TESTS_SFTP_CLIENT_CHECK( (c.is_open()) &&
                                   (c.version() == 3u) );
        if ( (c.is_open()) &&
             (!dir.empty()) )
        {
            t_session(c,
                      dir);
        }

        c.close();
        D_TESTS_SFTP_CLIENT_CHECK( (!c.is_open()) &&
                                   (conn.is_open()) );
    }
    reap(server);
    ::rmdir(dir.c_str());

    return true;
}

/*
main
  Ignores SIGPIPE for the socket pair, then runs the tests through DTest,
which reports each test and the tally; the title names the C++ standard.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    static const struct dj_test_case_spec   ROWS[]     =
    {
        D_TEST_CASE(tests_sftp_client_failing,
                    "a failing stream"),
        D_TEST_CASE(tests_sftp_client_server,
                    "OpenSSH's sftp-server")
    };
    static const struct dj_test_block_spec  BLOCKS[]   =
    {
        { "sftp_client",
          "net/sftp/sftp.hpp over a failing stream and the real server",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]) }
    };
    static const struct dj_test_module_spec MODULE     =
    {
        "cpp_net_sftp",
        "the SFTP C++ client",
        BLOCKS,
        1u
    };
    const struct dj_test_module_spec*       modules[1] = { &MODULE };

    ::signal(SIGPIPE,
             SIG_IGN);

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp [net] sftp C++ client tests, "
                              D_ENV_LANG_CPP_STANDARD_NAME,
                              modules,
                              1u);
}

#else

/*
tests_sftp_client_without_int64
  Below the 64-bit floor the clients compile to nothing, and so do the tests.
  Tests the following:
  - one test, skipped, saying why
*/
static
bool
tests_sftp_client_without_int64(void)
{
    D_TEST_SKIP("no 64-bit integer type: nothing to test");
}

/*
main
  Runs that one test through DTest.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    static const struct dj_test_case_spec   ROWS[]     =
    {
        D_TEST_CASE(tests_sftp_client_without_int64,
                    "int64")
    };
    static const struct dj_test_block_spec  BLOCKS[]   =
    {
        { "sftp_client", "the SFTP C++ client", ROWS, 1u }
    };
    static const struct dj_test_module_spec MODULE     =
    {
        "cpp_net_sftp",
        "the SFTP C++ client, without a 64-bit integer type",
        BLOCKS,
        1u
    };
    const struct dj_test_module_spec*       modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp [net] sftp C++ client tests",
                              modules,
                              1u);
}


#endif  // D_INTERNAL_NET_HAS_INT64
