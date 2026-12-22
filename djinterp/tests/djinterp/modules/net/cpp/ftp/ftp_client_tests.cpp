/*******************************************************************************
* djinterp [net]                                            ftp_client_tests.cpp
*
* C++ tests for net/ftp/ftp_client.hpp and net/ftps/ftps.hpp: the interfaces
* over the C clients, against the threaded FTP and FTPS server of
* ftps_tests_support.c. The core
* compiles at C++98; the section guarded by C++11 adds lambdas and the
* compile-time guarantees C++11 can state. The enumerations are scoped in
* structs at every level (decision 3.4): an error is an ftp::DError::value.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/ftp/ftp_client_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.29
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::memcmp, std::memcpy, std::memset, std::strcmp
#include <string>   // std::string
// djinterp
#include "../../../../../../inc/djinterp/modules/net/cpp/ftp/ftp.hpp"  // ftp::DClient
#include "../../../../../../inc/djinterp/modules/net/cpp/ftps/ftps.hpp"  // ftps::DClient
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


// the clients need a 64-bit integer type; where there is none (ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS)
// they compile to nothing, and the tests with them
#if (D_INTERNAL_NET_HAS_INT64 == 1)
// djinterp
#include "../../c/ftps/ftps_tests_support.h"  // the server, the toy engine
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
#include <algorithm>    // std::find, std::min
#include <type_traits>  // std::is_same, std::is_enum, ...
#endif

namespace ftp  = djinterp::net::ftp;
namespace ftps = djinterp::net::ftps;

// each enumerator is its C counterpart, at compile time at every level; at
// namespace scope, since below C++11 D_STATIC_ASSERT is a typedef, which a
// block would warn of as unused
D_STATIC_ASSERT((static_cast<int>(ftp::DError::timed_out) ==
                 D_FTP_ERROR_TIMED_OUT),
                "an error's values are dj_ftp_error's");
D_STATIC_ASSERT((static_cast<int>(ftp::DDataMode::extended_active) ==
                 D_FTP_DATA_EXTENDED_ACTIVE),
                "a data mode's values are dj_ftp_data_mode's");

// D_TESTS_FTP_CLIENT_CHECK
//   macro: one check, recorded in the test DTest is running; its
// condition's text names it when it fails.
#define D_TESTS_FTP_CLIENT_CHECK(c)                                            \
    (void)d_test_suite_require(((c) ? true : false),                           \
                               #c,                                             \
                               __FILE__,                                       \
                               __LINE__)

/**
 * @brief A simple sum of a string's octets, to compare a transfer with its
 *        source.
 *
 * @param[in] _data  the bytes.
 * @param[in] _size  how many.
 * @return the sum.
 */
static
unsigned long
checksum(
    const char* _data,
    std::size_t _size
)
{
    unsigned long sum = 0u;

    // fold each byte into the sum
    for (std::size_t i = 0u; i < _size; i++)
    {
        sum = sum * 31u + (unsigned char)_data[i];
    }

    return sum;
}

// DTally
//   struct: a sink, as a function object: counts the bytes, and folds them into
// a checksum.
struct DTally
{
    /**
     * @brief Makes an empty tally: no bytes, the sum 0.
     */
    DTally()
        : size(0u),
          sum(0u)
    {}

    /**
     * @brief Counts the bytes received and folds them into the running sum.
     *
     * @param[in] _data  the bytes.
     * @param[in] _size  how many.
     * @return DError::none.
     */
    ftp::DError::value operator()(
        const char* _data,
        std::size_t _size
    )
    {
        // fold each received byte into the running sum
        for (std::size_t i = 0u; i < _size; i++)
        {
            sum = sum * 31u + (unsigned char)_data[i];
        }

        size += _size;

        return ftp::DError::none;
    }

    std::size_t   size;
    unsigned long sum;
};

// DRefuser
//   struct: a const sink, as a function object, that refuses the data.
struct DRefuser
{
    /**
     * @brief Refuses whatever it is given, ending the transfer.
     *
     * @param[in] _data  the bytes; unused.
     * @param[in] _size  how many; unused.
     * @return DError::local_error, always.
     */
    ftp::DError::value operator()(
        const char* _data,
        std::size_t _size
    ) const
    {
        (void)_data;
        (void)_size;

        return ftp::DError::local_error;
    }
};

/**
 * @brief The options every session logs in with: alice and her password, and a
 *        five-second connect timeout.
 *
 * @return the options.
 */
static
ftp::DOptions
login_options(void)
{
    ftp::DOptions o;
    o.user("alice").password("secret").connect_timeout(5000u);

    return o;
}

/**
 * @brief Starts the shared test server with its default configuration; false
 *        when it could not.
 *
 * @param[in,out] _server  the server.
 * @return true when it started; false when it could not.
 */
static
bool
start(
    struct dj_tests_ftps_server& _server
)
{
    struct dj_tests_ftps_server_config config = {};
    std::memset(&config,
                0,
                sizeof config);

    return d_tests_ftps_server_start(&_server,
                                     config) != 0;
}

/*
tests_ftp_client_plain
  Plain FTP: login, both callback styles, strings, listings, commands, quit.
  Tests the following:
  - connect, unsecured and not yet logged in, then login
  - hello.txt into a string, and big.bin into a callback, its size and checksum
    right
  - uploads from a temporary string, a non-const one and a const one, the last
    arriving whole
  - an MLSD listing that names hello.txt
  - SIZE answered 213 with 24, DELE NOT_IMPLEMENTED, and PASV refused as an
    argument
  - a const, temporary sink refusing the data stops the transfer as LOCAL_ERROR,
    and the session goes on
  - QUIT disconnecting
*/
static
bool
tests_ftp_client_plain(void)
{
    struct dj_tests_ftps_server s = {};
    D_TESTS_FTP_CLIENT_CHECK(start(s));
    {
        ftp::DClient c(login_options());
        D_TESTS_FTP_CLIENT_CHECK(c.connect("127.0.0.1",
                                           s.port) ==
                                 ftp::DError::none);
        D_TESTS_FTP_CLIENT_CHECK( (c.connected())   &&
                                  (!c.logged_in())  &&
                                  (!c.control_secured()) );
        D_TESTS_FTP_CLIENT_CHECK( (c.login() == ftp::DError::none) &&
                                  (c.logged_in()) );

        std::string hello;
        D_TESTS_FTP_CLIENT_CHECK( (c.retrieve("hello.txt",
                                              hello) == ftp::DError::none) &&
                                  (hello == HELLO) );

        DTally t;
        D_TESTS_FTP_CLIENT_CHECK(c.retrieve("big.bin",
                                            t) == ftp::DError::none);
        D_TESTS_FTP_CLIENT_CHECK( (t.size == sizeof g_big) &&
                                  (t.sum == checksum(g_big,
                                                     sizeof g_big)) );

        D_TESTS_FTP_CLIENT_CHECK(
            c.store("up.txt",
                    std::string("from C++\r\n")) == ftp::DError::none);
        std::string       mutable_body("mutable\r\n");
        const std::string const_body("const\r\n");
        D_TESTS_FTP_CLIENT_CHECK(c.store("m.txt",
                                         mutable_body) ==
                                 ftp::DError::none);  // a non-const string
        D_TESTS_FTP_CLIENT_CHECK(c.store("c.txt",
                                         const_body) ==
                                 ftp::DError::none);  // a const one
        D_TESTS_FTP_CLIENT_CHECK(
            c.store("up.txt",
                    std::string("from C++\r\n")) == ftp::DError::none);

        std::string           listing;
        dj_ftp_listing_format format = D_FTP_LISTING_AUTO;
        D_TESTS_FTP_CLIENT_CHECK(c.list(NULL,
                                        listing,
                                        &format) ==
                                 ftp::DError::none);
        D_TESTS_FTP_CLIENT_CHECK( (format == D_FTP_LISTING_MLSX) &&
                                  (listing.find("hello.txt") !=
                                   std::string::npos) );

        D_TESTS_FTP_CLIENT_CHECK(c.command(D_FTP_COMMAND_SIZE,
                                           "hello.txt") ==
                                 ftp::DError::none);
        D_TESTS_FTP_CLIENT_CHECK( (c.reply_code() == 213u) &&
                                  (c.reply_text() == "24") );
        D_TESTS_FTP_CLIENT_CHECK(c.command(D_FTP_COMMAND_DELE,
                                           "x") ==
                                 ftp::DError::not_implemented);
        D_TESTS_FTP_CLIENT_CHECK(c.command(D_FTP_COMMAND_PASV) ==
                                 ftp::DError::invalid_argument);

        // a const, temporary sink refusing the data stops the transfer
        D_TESTS_FTP_CLIENT_CHECK(c.retrieve("hello.txt",
                                            DRefuser()) ==
                                 ftp::DError::local_error);
        // and the session goes on
        hello.clear();
        D_TESTS_FTP_CLIENT_CHECK( (c.retrieve("hello.txt",
                                              hello) == ftp::DError::none) &&
                                  (hello == HELLO) );

        D_TESTS_FTP_CLIENT_CHECK( (c.quit() == ftp::DError::none) &&
                                  (!c.connected()) );
    }
    d_tests_ftps_server_stop(&s);
    D_TESTS_FTP_CLIENT_CHECK( (s.stored_len == 10u) &&
                              (std::memcmp(s.stored,
                                           "from C++\r\n",
                                           10u) == 0) );

    return true;
}

/*
tests_ftp_client_secure
  Explicit FTPS, PROT P, through the toy engine.
  Tests the following:
  - connect securing the control connection, then login under protection P
  - hello.txt back whole, and QUIT
  - the server saw TLS data, no plain data, and no user in the clear
*/
static
bool
tests_ftp_client_secure(void)
{
    ftp::DOptions o = login_options();
    o.security(ftp::DSecurity::explicit_tls)
        .protection(ftp::DProtection::private_)
        .require_security(true);

    dj_tls_config config = dj_tls_config();
    ftps::DClient::tls_config(o,
                              config);
    dj_tls_context context = dj_tls_context();
    D_TESTS_FTP_CLIENT_CHECK(d_tls_context_init(&context,
                                                &TOY,
                                                &config) ==
                             D_TLS_OK);

    struct dj_tests_ftps_server s = {};
    D_TESTS_FTP_CLIENT_CHECK(start(s));
    {
        ftps::DClient c(o,
                        &context);
        D_TESTS_FTP_CLIENT_CHECK(c.connect("localhost",
                                           s.port) ==
                                 ftp::DError::none);
        D_TESTS_FTP_CLIENT_CHECK(c.control_secured());
        D_TESTS_FTP_CLIENT_CHECK(c.login() == ftp::DError::none);
        D_TESTS_FTP_CLIENT_CHECK(c.protection() == ftp::DProtection::private_);

        std::string hello;
        D_TESTS_FTP_CLIENT_CHECK( (c.retrieve("hello.txt",
                                              hello) == ftp::DError::none) &&
                                  (hello == HELLO) );
        D_TESTS_FTP_CLIENT_CHECK(c.quit() == ftp::DError::none);
    }
    d_tests_ftps_server_stop(&s);
    D_TESTS_FTP_CLIENT_CHECK( (s.data_tls >= 1)    &&
                              (s.data_plain == 0)  &&
                              (!s.saw_user_in_clear) );
    d_tls_context_destroy(&context);

    return true;
}

/*
tests_ftp_client_active
  Active mode: the server connects back to the client's TCP listener.
  Tests the following:
  - connect, login, hello.txt back whole, and QUIT
*/
static
bool
tests_ftp_client_active(void)
{
    ftp::DOptions o = login_options();
    o.data_mode(ftp::DDataMode::active_auto);

    struct dj_tests_ftps_server s = {};
    D_TESTS_FTP_CLIENT_CHECK(start(s));
    {
        ftp::DClient c(o);
        std::string hello;
        D_TESTS_FTP_CLIENT_CHECK(c.connect("127.0.0.1",
                                           s.port) ==
                                 ftp::DError::none);
        D_TESTS_FTP_CLIENT_CHECK(c.login() == ftp::DError::none);
        D_TESTS_FTP_CLIENT_CHECK( (c.retrieve("hello.txt",
                                              hello) == ftp::DError::none) &&
                                  (hello == HELLO) );
        D_TESTS_FTP_CLIENT_CHECK(c.quit() == ftp::DError::none);
    }
    d_tests_ftps_server_stop(&s);

    return true;
}

/*
tests_ftp_client_errors
  Errors as values: compared, switched on, converted, and described. It runs
  past 75 lines because each kind of error gets its own short check.
  Tests the following:
  - login before connect BAD_SEQUENCE, an empty host refused, and a refused port
    CONNECT with its net error, which a switch takes
  - a wrong password LOGIN_DENIED, and close disconnecting
  - error_string as d_ftp_error_string's, and to_net as d_ftp_error_to_net for
    every error
  - errors, security, protection and data modes to C and back
  - a value-initialized error none
  - the options' setters reaching the C options: ASCII, no UTF8, no peer
    verification
*/
static
bool
tests_ftp_client_errors(void)
{
    {
        ftp::DClient c;
        D_TESTS_FTP_CLIENT_CHECK(c.login() == ftp::DError::bad_sequence);
        D_TESTS_FTP_CLIENT_CHECK(c.connect("") ==
                                 ftp::DError::invalid_argument);

        const ftp::DError::value e = c.connect("127.0.0.1",
                                               1u);
        D_TESTS_FTP_CLIENT_CHECK(e == ftp::DError::connect);
        D_TESTS_FTP_CLIENT_CHECK(c.net_error() ==
                                 D_NET_ERROR_CONNECTION_REFUSED);

        int seen = 0;
        switch (e)
        {
            case ftp::DError::connect:
                seen = 1;
                break;
            case ftp::DError::timed_out:
                seen = 2;
                break;
            default:
                seen = 3;
                break;
        }

        D_TESTS_FTP_CLIENT_CHECK(seen == 1);
    }

    struct dj_tests_ftps_server s = {};
    D_TESTS_FTP_CLIENT_CHECK(start(s));
    {
        ftp::DOptions o = login_options();
        o.password("wrong");
        ftp::DClient c(o);
        D_TESTS_FTP_CLIENT_CHECK(c.connect(std::string("127.0.0.1"),
                                           s.port) ==
                                 ftp::DError::none);
        D_TESTS_FTP_CLIENT_CHECK( (c.login() == ftp::DError::login_denied) &&
                                  (!c.logged_in()) );
        c.close();
        D_TESTS_FTP_CLIENT_CHECK(!c.connected());
    }
    d_tests_ftps_server_stop(&s);

    D_TESTS_FTP_CLIENT_CHECK(
        std::strcmp(ftp::error_string(ftp::DError::timed_out),
                    d_ftp_error_string(D_FTP_ERROR_TIMED_OUT)) == 0);
    // to_net is d_ftp_error_to_net, error for error
    for (int e = 0; e <= static_cast<int>(D_FTP_ERROR_UNKNOWN); ++e)
    {
        D_TESTS_FTP_CLIENT_CHECK(
            djinterp::net::to_c(
                ftp::to_net(ftp::from_c(static_cast<dj_ftp_error>(e)))) ==
            d_ftp_error_to_net(static_cast<dj_ftp_error>(e)));
    }

    D_TESTS_FTP_CLIENT_CHECK(ftp::to_c(ftp::from_c(D_FTP_ERROR_TLS)) ==
                             D_FTP_ERROR_TLS);
    D_TESTS_FTP_CLIENT_CHECK(ftp::from_c(D_FTP_OK) == ftp::DError::none);
    D_TESTS_FTP_CLIENT_CHECK(ftp::to_c(ftp::DSecurity::implicit_tls) ==
                             D_FTP_SECURITY_IMPLICIT);
    D_TESTS_FTP_CLIENT_CHECK(ftp::to_c(ftp::DProtection::private_) ==
                             D_FTP_PROTECTION_PRIVATE);
    D_TESTS_FTP_CLIENT_CHECK(ftp::to_c(ftp::DDataMode::extended_active) ==
                             D_FTP_DATA_EXTENDED_ACTIVE);

    // a value-initialized error is success, dj_ftp_error's zero
    const ftp::DError::value defaulted = ftp::DError::value();
    D_TESTS_FTP_CLIENT_CHECK(defaulted == ftp::DError::none);

    ftp::DOptions o;
    o.ascii().use_utf8(false).verify_peer(false);
    D_TESTS_FTP_CLIENT_CHECK(o.c_options().type.data_type == D_FTP_TYPE_ASCII);
    D_TESTS_FTP_CLIENT_CHECK( (!o.c_options().use_utf8) &&
                              (!o.c_options().verify_peer) );

    return true;
}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
/*
tests_ftp_client_lambdas
  C++11 lambdas and guarantees.
  Tests the following:
  - at compile time, a client cannot be copied, and an error is a plain
    enumeration scoped in a struct
  - big.bin counted by a lambda written in place, its size whole
  - an upload from a lambda that fills each buffer, arriving whole
*/
static
bool
tests_ftp_client_lambdas(void)
{
    D_STATIC_ASSERT((!std::is_copy_constructible<ftp::DClient>::value),
                    "a client must not be copyable");
    D_STATIC_ASSERT((std::is_enum<ftp::DError::value>::value),
                    "an error is a plain enumeration scoped in a struct");

    struct dj_tests_ftps_server s = {};
    D_TESTS_FTP_CLIENT_CHECK(start(s));
    {
        ftp::DClient c(login_options());
        D_TESTS_FTP_CLIENT_CHECK(c.connect("127.0.0.1",
                                           s.port) ==
                                 ftp::DError::none);
        D_TESTS_FTP_CLIENT_CHECK(c.login() == ftp::DError::none);

        std::size_t total = 0u;
        D_TESTS_FTP_CLIENT_CHECK(
            c.retrieve("big.bin",
                       [&total](const char*, std::size_t _size)
                       {
                           total += _size;

                           return ftp::DError::none;
                       }) == ftp::DError::none);
        D_TESTS_FTP_CLIENT_CHECK(total == sizeof g_big);

        const std::string body   = "lambda upload\r\n";
        std::size_t       offset = 0u;
        D_TESTS_FTP_CLIENT_CHECK(
            c.store(
                "l.txt",
                [&](char* _buffer, std::size_t _capacity, std::size_t& _size)
                {
                    _size = std::min(_capacity,
                                     body.size() - offset);
                    std::memcpy(_buffer,
                                body.data() + offset,
                                _size);
                    offset += _size;

                    return ftp::DError::none;
                }) == ftp::DError::none);
        D_TESTS_FTP_CLIENT_CHECK(c.quit() == ftp::DError::none);
    }
    d_tests_ftps_server_stop(&s);
    D_TESTS_FTP_CLIENT_CHECK( (s.stored_len == 15u) &&
                              (std::memcmp(s.stored,
                                           "lambda upload\r\n",
                                           15u) == 0) );

    return true;
}
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

/*
main
  Fills the large transfer's source, then runs the tests through DTest,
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
        D_TEST_CASE(tests_ftp_client_plain,
                    "plain FTP"),
        D_TEST_CASE(tests_ftp_client_secure,
                    "explicit FTPS, PROT P"),
        D_TEST_CASE(tests_ftp_client_active,
                    "active mode"),
        D_TEST_CASE(tests_ftp_client_errors,
                    "errors as values"),
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
        D_TEST_CASE(tests_ftp_client_lambdas,
                    "C++11 lambdas and guarantees"),
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
    };
    static const struct dj_test_block_spec  BLOCKS[]   =
    {
        { "ftp_client",
          "net/ftp/ftp.hpp and net/ftps/ftps.hpp, over the threaded server",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]) }
    };
    static const struct dj_test_module_spec MODULE     =
    {
        "cpp_net_ftp",
        "the FTP and FTPS C++ clients",
        BLOCKS,
        1u
    };
    const struct dj_test_module_spec*       modules[1] = { &MODULE };

    // the large transfer's source
    for (std::size_t i = 0u; i < sizeof g_big; i++)
    {
        g_big[i] = (char)(i * 31u + 7u);
    }

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp [net] ftp C++ client tests, "
                              D_ENV_LANG_CPP_STANDARD_NAME,
                              modules,
                              1u);
}

#else

/*
tests_ftp_client_without_int64
  Below the 64-bit floor the clients compile to nothing, and so do the tests.
  Tests the following:
  - one test, skipped, saying why
*/
static
bool
tests_ftp_client_without_int64(void)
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
        D_TEST_CASE(tests_ftp_client_without_int64,
                    "int64")
    };
    static const struct dj_test_block_spec  BLOCKS[]   =
    {
        { "ftp_client", "the FTP and FTPS C++ clients", ROWS, 1u }
    };
    static const struct dj_test_module_spec MODULE     =
    {
        "cpp_net_ftp",
        "the FTP and FTPS C++ clients, without a 64-bit integer type",
        BLOCKS,
        1u
    };
    const struct dj_test_module_spec*       modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp [net] ftp C++ client tests",
                              modules,
                              1u);
}


#endif  // D_INTERNAL_NET_HAS_INT64
