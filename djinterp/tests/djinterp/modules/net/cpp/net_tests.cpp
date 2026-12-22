/*******************************************************************************
* djinterp [net]                                                   net_tests.cpp
*
* djinterp net foundation C++ tests.
*   Every test runs over in-memory connections: a C++ one defined here, and
* the scripted C connection of net_tests_support.c, so each bridge is
* driven from both of its sides. Each check goes to DTest, through
* net_tests.hpp's D_TESTS_NET_CHECK.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/net_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.27
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./net_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::memcmp, std::memcpy, std::strcmp
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../c/net_tests_support.h"  // the scripted C connection


NS_DJINTERP
NS_TESTING

namespace net = ::djinterp::net;

NS_INTERNAL

    /**
     * @brief A vector's first byte, or null when it has none;
     *
     * @param[in,out] _bytes  the vector.
     * @return its first byte; NULL when it is empty.
     *
     * C++98's std::vector has no data().
     */
    inline
    net::DByte*
    bytes_of(
        std::vector<net::DByte>& _bytes
    )
    {
        return (_bytes.empty()) ? D_NULLPTR
                                : &_bytes[0];
    }

    /**
     * @brief A const vector's first byte, or null when it has none.
     *
     * @param[in] _bytes  the vector.
     * @return its first byte; NULL when it is empty.
     */
    inline
    const net::DByte*
    bytes_of(
        const std::vector<net::DByte>& _bytes
    )
    {
        return (_bytes.empty()) ? D_NULLPTR
                                : &_bytes[0];
    }

    /**
     * @brief `_size` bytes of d_tests_net_pattern's sequence.
     *
     * @param[in] _size  how many bytes.
     * @param[in] _seed  the sequence's seed.
     * @return the bytes.
     */
    static
    std::vector<net::DByte>
    pattern(
        std::size_t  _size,
        unsigned int _seed
    )
    {
        std::vector<net::DByte> data(_size);

        ::d_tests_net_pattern(bytes_of(data),
                              data.size(),
                              _seed);

        return data;
    }

    /**
     * @brief The bytes net.h's writer produces for `_payload` followed by "hi",
     *        written through the scripted C connection.
     *
     * @param[in] _payload  the payload.
     * @return the bytes.
     */
    static
    std::vector<net::DByte>
    c_frames(
        const std::vector<net::DByte>& _payload
    )
    {
        std::vector<net::DByte> wire(_payload.size() + 16u);
        dj_tests_net_mock       mock = {};

        ::d_tests_net_mock_init(&mock,
                                false);
        ::d_tests_net_mock_output(&mock,
                                  bytes_of(wire),
                                  wire.size());
        (void)::d_net_write_frame(&mock.base,
                                  bytes_of(_payload),
                                  _payload.size(),
                                  D_NET_FRAME_MAX);
        (void)::d_net_write_frame(&mock.base,
                                  "hi",
                                  2u,
                                  D_NET_FRAME_MAX);
        wire.resize(mock.output_length);

        return wire;
    }

    // DMemoryConnection
    //   class: a C++ connection over two byte vectors. Reads drain `input`
    // and writes append to `output`, each at most `_limit` bytes at a time,
    // 0 meaning no limit. It knows its peer, 198.51.100.7:443, and counts
    // shutdowns.
    class DMemoryConnection : public net::DConnection
    {
    public:
        /**
         * @brief Makes an open connection with nothing to read and nothing
         *        written.
         *
         * @param[in] _limit  the most bytes a read or write moves at once; 0
         *                    for no limit.
         */
        explicit
        DMemoryConnection(
            std::size_t _limit
        )
            : net::DConnection(),
              input(),
              output(),
              shutdowns(0u),
              m_at(0u),
              m_limit(_limit),
              m_open(true)
        {}

        /**
         * @brief Replaces the bytes reads deliver, from their start.
         *
         * @param[in] _input  the bytes.
         */
        void feed(
            const std::vector<net::DByte>& _input
        )
        {
            input = _input;
            m_at  = 0u;

            return;
        }

        /**
         * @brief Reads the next bytes fed, up to the limit.
         *
         * @param[out] _buffer  receives the bytes.
         * @param[in]  _size    the buffer's size, in bytes.
         * @return the bytes read; none at the end of the input; none, with
         *         DIoError::closed, once closed.
         */
        net::DIoResult read(
            void*       _buffer,
            std::size_t _size
        ) D_OVERRIDE
        {
            const std::size_t take = m_cut(_size,
                                           input.size() - m_at);

            // a closed connection reads nothing
            if (!m_open)
            {
                return net::DIoResult(0u,
                                      net::DIoError::closed);
            }

            // an empty slice has no bytes to copy
            if (take > 0u)
            {
                std::memcpy(_buffer,
                            bytes_of(input) + m_at,
                            take);
            }

            m_at += take;

            return net::DIoResult(take,
                                  net::DIoError::none);
        }

        /**
         * @brief Appends to what was written, up to the limit.
         *
         * @param[in] _data  the bytes.
         * @param[in] _size  how many.
         * @return the bytes taken; none, with DIoError::closed, once closed.
         */
        net::DIoResult write(
            const void* _data,
            std::size_t _size
        ) D_OVERRIDE
        {
            const net::DByte* const in  = static_cast<const net::DByte*>(_data);
            const std::size_t      take = m_cut(_size,
                                                _size);

            // a closed connection writes nothing
            if (!m_open)
            {
                return net::DIoResult(0u,
                                      net::DIoError::closed);
            }

            output.insert(output.end(),
                          in,
                          in + take);

            return net::DIoResult(take,
                                  net::DIoError::none);
        }

        /**
         * @brief Whether the connection is open.
         *
         * @return true until it is closed.
         */
        bool is_open() const D_OVERRIDE
        {
            return m_open;
        }

        /**
         * @brief Closes the connection.
         */
        void close() D_OVERRIDE
        {
            m_open = false;

            return;
        }

        /**
         * @brief Counts a shutdown.
         *
         * @param[in] _mode  the mode; unused.
         * @return DIoError::none.
         */
        net::DIoError::value shutdown(
            net::DShutdownMode::value _mode
        ) D_OVERRIDE
        {
            (void)_mode;
            shutdowns += 1u;

            return net::DIoError::none;
        }

        /**
         * @brief The peer, which it knows.
         *
         * @return 198.51.100.7:443, over TCP.
         */
        net::DEndpoint remote_endpoint() const D_OVERRIDE
        {
            return net::DEndpoint("198.51.100.7",
                                  443u);
        }

        std::vector<net::DByte> input;      // the bytes reads deliver
        std::vector<net::DByte> output;     // where writes land
        std::size_t             shutdowns;  // shutdown calls

    private:
        /**
         * @brief A request cut to what is available and to the limit.
         *
         * @param[in] _wanted     how many bytes were asked for.
         * @param[in] _available  how many are available.
         * @return the smaller of the two, and of the limit when there is one.
         */
        std::size_t m_cut(
            std::size_t _wanted,
            std::size_t _available
        ) const
        {
            const std::size_t take = (_wanted < _available) ? _wanted
                                                            : _available;

            return ( (m_limit != 0u) &&
                     (take > m_limit) ) ? m_limit
                                        : take;
        }

        std::size_t m_at;     // how many input bytes were read
        std::size_t m_limit;  // most bytes per read or write
        bool        m_open;   // cleared by close
    };

NS_END  // internal

// the trait from C++11, and the concept from C++20, checked where they are
// resolved
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
D_STATIC_ASSERT((net::is_byte_stream<net::DConnection>::value),
                "the abstract connection is a byte stream");
D_STATIC_ASSERT((net::is_byte_stream<internal::DMemoryConnection>::value),
                "a concrete backend is a byte stream");
D_STATIC_ASSERT((!net::is_byte_stream<std::string>::value),
                "a string is not a byte stream");
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
D_STATIC_ASSERT((net::byte_stream<net::DCConnection>),
                "the concept agrees with the trait");
#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER

/*
tests_net_vocabulary
  Tests the following:
  - every DIoError is its dj_net_error, and describes itself identically
  - results, shutdown modes, and protocols convert to C and back
*/
bool
tests_net_vocabulary()
{
    const net::DIoResult  torn(3u,
                               net::DIoError::connection_reset);
    const dj_net_io_result c_torn = net::to_c(torn);
    const net::DIoResult   back   = net::from_c(c_torn);
    bool                   same   = true;
    bool                   result = true;

    // every enumerator is its C counterpart, and describes itself the same;
    // HOST_NOT_FOUND is the last
    for (int i = 0; i <= static_cast<int>(D_NET_ERROR_HOST_NOT_FOUND); ++i)
    {
        const dj_net_error         c_error   = static_cast<dj_net_error>(i);
        const net::DIoError::value cpp_error = net::from_c(c_error);

        same = ( (same)                              &&
                 (static_cast<int>(cpp_error) == i)  &&
                 (net::to_c(cpp_error) == c_error)   &&
                 (std::strcmp(net::to_string(cpp_error),
                              ::d_net_error_string(c_error)) == 0) );
    }

    const bool results = ( (c_torn.count == 3u)                             &&
                           (c_torn.error == D_NET_ERROR_CONNECTION_RESET)   &&
                           (back.count == 3u)                               &&
                           (back.error == net::DIoError::connection_reset)  &&
                           (!back.ok())                                     &&
                           (net::DIoResult().eof()) );
    const bool modes   = ( (net::to_c(net::DShutdownMode::write) ==
                            D_NET_SHUTDOWN_WRITE)      &&
                           (net::from_c(D_NET_SHUTDOWN_BOTH) ==
                            net::DShutdownMode::both)  &&
                           (net::to_c(net::DProtocol::unix_socket) ==
                            D_NET_PROTOCOL_UNIX)       &&
                           (net::from_c(D_NET_PROTOCOL_UDP) ==
                            net::DProtocol::udp) );

    result = D_TESTS_NET_CHECK(same,
                               "DIoError is dj_net_error, value and phrase")  &&
             result;
    result = D_TESTS_NET_CHECK(results,
                               "results convert to C and back") && result;
    result = D_TESTS_NET_CHECK(modes,
                               "modes and protocols convert to C and back")   &&
             result;

    return result;
}

/*
tests_net_endpoints
  Tests the following:
  - text parses and formats through net.h, zones and brackets included
  - malformed text, and a unix-domain protocol, leave the output alone
  - local() builds a path endpoint, which formats bare
  - endpoints convert to C records and back, and an overlong host is
    refused without touching the record
*/
bool
tests_net_endpoints()
{
    const net::DEndpoint local = net::DEndpoint::local("/run/d.sock");
    const std::string    longest(D_NET_HOST_MAX + 1u,
                                 'a');
    net::DEndpoint       parsed;
    dj_net_endpoint      record = {};
    bool                 result = true;

    const bool zoned   = ( (net::DEndpoint::parse("[fe80::1%e0]:443",
                                                  parsed))  &&
                           (parsed.host == "fe80::1%e0")    &&
                           (parsed.port == 443u)            &&
                           (parsed.to_string() == "[fe80::1%e0]:443") );
    const bool plain   = ( (net::DEndpoint::parse("example.com:80",
                                                  parsed,
                                                  net::DProtocol::udp))     &&
                           (parsed == net::DEndpoint("example.com",
                                                     80u,
                                                     net::DProtocol::udp))  &&
                           (parsed.to_string() == "example.com:80") );
    const bool refused = ( (!net::DEndpoint::parse("::1:80",
                                                   parsed))     &&
                           (!net::DEndpoint::parse(
                                 "h:1",
                                 parsed,
                                 net::DProtocol::unix_socket))  &&
                           (!net::DEndpoint::parse("h:0",
                                                   parsed))     &&
                           (parsed.host == "example.com") );
    const bool paths   = ( (local.is_unix())                     &&
                           (local.port == 0u)                    &&
                           (local.to_string() == "/run/d.sock")  &&
                           (local != parsed) );
    const bool bridged = ( (net::to_c(parsed,
                                      record) == net::DIoError::none)  &&
                           (std::strcmp(record.host,
                                        "example.com") == 0)           &&
                           (net::from_c(record) == parsed)             &&
                           (net::to_c(net::DEndpoint(longest,
                                                     1u),
                                      record) ==
                            net::DIoError::address_invalid)            &&
                           (net::from_c(record) == parsed) );

    result = D_TESTS_NET_CHECK( ( (zoned) &&
                                  (plain) ),
                                "text parses and formats through net.h")   &&
             result;
    result = D_TESTS_NET_CHECK(refused,
                               "malformed text leaves the output alone")   &&
             result;
    result = D_TESTS_NET_CHECK(paths,
                               "local() builds a bare path endpoint") && result;
    result = D_TESTS_NET_CHECK(bridged,
                               "endpoints convert to C records and back")  &&
             result;

    return result;
}

/*
tests_net_bridge_from_c
  Tests the following:
  - a DCConnection over the scripted C connection serves the C++
    algorithms, across short reads
  - its shutdown and endpoint queries reach the C backend's operations
  - destroying it closes the C connection and releases it
*/
bool
tests_net_bridge_from_c()
{
    dj_tests_net_mock mock    = {};
    char              text[5] = {};
    bool              result  = true;

    // room for what the C++ side writes
    unsigned char output[16] = {};

    ::d_tests_net_mock_init(&mock,
                            true);
    ::d_tests_net_mock_input(&mock,
                             "hello",
                             5u);
    ::d_tests_net_mock_output(&mock,
                              output,
                              sizeof(output));
    mock.read_limit = 2u;

    // the wrapper owns the C connection until the end of this block
    {
        net::DCConnection wrapped(&mock.base);

        const bool read  = ( (net::read_exactly(wrapped,
                                                text,
                                                sizeof(text)) ==
                              net::DIoError::none) &&
                             (std::memcmp(text,
                                          "hello",
                                          5u) == 0) );
        const bool wrote = ( (net::write_all(wrapped,
                                             std::string("world")) ==
                              net::DIoError::none) &&
                             (mock.output_length == 5u) );
        const bool state = ( (wrapped.is_open())                          &&
                             (wrapped.shutdown(net::DShutdownMode::read) ==
                              net::DIoError::none)                        &&
                             (mock.last_shutdown == D_NET_SHUTDOWN_READ)  &&
                             (wrapped.remote_endpoint() ==
                              net::DEndpoint("192.0.2.1",
                                             80u))                        &&
                             (wrapped.local_endpoint() == net::DEndpoint()) );

        result = D_TESTS_NET_CHECK( ( (read) &&
                                      (wrote) ),
                                    "a C connection serves C++ algorithms")  &&
                 result;
        result = D_TESTS_NET_CHECK(state,
                                   "C++ queries reach the C operations")     &&
                 result;
    }

    result = D_TESTS_NET_CHECK( ( (!mock.open) &&
                                  (mock.destroys == 1u) ),
                                "destruction closes and releases it") &&
             result;

    return result;
}

/*
tests_net_bridge_to_c
  Tests the following:
  - an adapted C++ connection serves net.h's algorithms, across short reads
  - C endpoint queries report what it knows, and refuse what it does not
  - C shutdown and destroy reach its operations, closing it
*/
bool
tests_net_bridge_to_c()
{
    internal::DMemoryConnection target(3u);
    net::DCConnectionAdapter   adapter(target);
    dj_net_endpoint             address = {};
    unsigned char               got[4]  = {};
    std::size_t                 done    = 0u;
    bool                        result  = true;

    target.feed(internal::pattern(4u,
                                  7u));

    const bool read = ( (::d_net_read_exactly(adapter.get(),
                                              got,
                                              sizeof(got),
                                              &done) == D_NET_OK)   &&
                        (done == 4u)                                &&
                        (std::memcmp(got,
                                     internal::bytes_of(target.input),
                                     4u) == 0)                      &&
                        (::d_net_write_all(adapter.get(),
                                           "xyz",
                                           3u,
                                           D_NULLPTR) == D_NET_OK)  &&
                        (target.output.size() == 3u) );
    const bool known = ( (::d_net_connection_remote_endpoint(adapter.get(),
                                                             &address))  &&
                         (std::strcmp(address.host,
                                      "198.51.100.7") == 0)              &&
                         (address.port == 443u)                          &&
                         (!::d_net_connection_local_endpoint(adapter.get(),
                                                             &address)) );
    const bool shut = ( (::d_net_connection_shutdown(adapter.get(),
                                                     D_NET_SHUTDOWN_WRITE) ==
                         D_NET_OK) &&
                        (target.shutdowns == 1u) );

    ::d_net_connection_destroy(adapter.get());

    result = D_TESTS_NET_CHECK(read,
                               "a C++ connection serves C algorithms")     &&
             result;
    result = D_TESTS_NET_CHECK(known,
                               "C endpoint queries report what is known")  &&
             result;
    result = D_TESTS_NET_CHECK( ( (shut) &&
                                  (!target.is_open()) ),
                                "C shutdown and destroy reach it") && result;

    return result;
}

/*
tests_net_wire
  Tests the following:
  - frames the C++ writer produces are byte for byte the C writer's, both
    for a frame that fits one write and for one that does not
  - the C reader takes the C++ writer's frames, and the C++ reader the C
    writer's, into every kind of result buffer
*/
bool
tests_net_wire()
{
    const std::vector<net::DByte> payload = internal::pattern(
                                                D_NET_IO_CHUNK + 300u,
                                                9u);
    const std::vector<net::DByte> c_wire  = internal::c_frames(payload);
    internal::DMemoryConnection  wire(0u);
    net::DCConnectionAdapter    adapter(wire);
    dj_tests_net_mock             mock    = {};
    std::vector<net::DByte>       back(payload.size());
    std::string                  text;
    std::size_t                  length = 0u;
    bool                         result = true;

    // the C++ writer writes the frames the C writer wrote
    const bool written = ( (net::write_frame(wire,
                                             internal::bytes_of(payload),
                                             payload.size()) ==
                            net::DIoError::none) &&
                           (net::write_frame(wire,
                                             std::string("hi")) ==
                            net::DIoError::none) );

    const bool identical = (wire.output == c_wire);

    // each reader takes the other language's frames
    wire.feed(wire.output);
    ::d_tests_net_mock_init(&mock,
                            false);
    ::d_tests_net_mock_input(&mock,
                             internal::bytes_of(c_wire),
                             c_wire.size());

    net::DCConnection reader(&mock.base);

    const bool c_read   = ( (::d_net_read_frame(adapter.get(),
                                                internal::bytes_of(back),
                                                back.size(),
                                                &length) == D_NET_OK) &&
                            (back == payload) );
    const bool cpp_read = ( (net::read_frame(reader,
                                             back) == net::DIoError::none)  &&
                            (back == payload)                               &&
                            (net::read_frame(reader,
                                             text) == net::DIoError::none)  &&
                            (text == "hi") );

    result = D_TESTS_NET_CHECK( ( (written) &&
                                  (identical) ),
                                "C++ frames are the C writer's bytes")   &&
             result;
    result = D_TESTS_NET_CHECK( ( (c_read) &&
                                  (cpp_read) ),
                                "each reader takes the other's frames")  &&
             result;

    return result;
}

/*
tests_net_streams
  Tests the following:
  - read_all fills a vector, a string, and from C++17 a DByteBuffer, through
    short reads and through a connection reference
  - pump copies one stream into another
  - zero chunks and NULL buffers are refused
*/
bool
tests_net_streams()
{
    internal::DMemoryConnection source(700u);
    internal::DMemoryConnection sink(333u);
    net::DConnection&       base   = source;
    std::vector<net::DByte> all;
    std::string             text;
    bool                    filled = true;
    bool                    result = true;

    source.feed(internal::pattern(10000u,
                                  3u));

    const bool vector_read = ( (net::read_all(base,
                                              all) == net::DIoError::none) &&
                               (all == source.input) );

    source.feed(source.input);

    const bool string_read = ( (net::read_all(source,
                                              text) == net::DIoError::none) &&
                               (text.size() == 10000u) );

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    net::DBytes buffer;

    source.feed(source.input);
    filled = ( (net::read_all(source,
                              buffer) == net::DIoError::none) &&
               (buffer.size() == 10000u) );
#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

    source.feed(source.input);

    const bool pumped = ( (net::pump(source,
                                     sink) == net::DIoError::none) &&
                          (sink.output == source.input) );
    const bool edges  = ( (net::read_all(source,
                                         all,
                                         0u) ==
                           net::DIoError::invalid_argument) &&
                          (net::read_exactly(source,
                                             D_NULLPTR,
                                             1u) ==
                           net::DIoError::invalid_argument) );

    result = D_TESTS_NET_CHECK( ( (vector_read)  &&
                                  (string_read)  &&
                                  (filled) ),
                                "read_all fills every kind of buffer")    &&
             result;
    result = D_TESTS_NET_CHECK( ( (pumped) &&
                                  (edges) ),
                                "pump copies; bad requests are refused")  &&
             result;

    return result;
}

/*
tests_net_spec
  The suite as DTest runs it: a block for net.hpp's tests and one for
net_url.hpp's, a row for each test, in the order they ran in.
*/
const struct dj_test_module_spec*
tests_net_spec()
{
    static const struct dj_test_case_spec ROWS_NET[] =
    {
        D_TEST_CASE(tests_net_vocabulary,
                    "vocabulary"),
        D_TEST_CASE(tests_net_endpoints,
                    "endpoints"),
        D_TEST_CASE(tests_net_bridge_from_c,
                    "bridge from C"),
        D_TEST_CASE(tests_net_bridge_to_c,
                    "bridge to C"),
        D_TEST_CASE(tests_net_wire,
                    "wire compatibility"),
        D_TEST_CASE(tests_net_streams,
                    "streams")
    };
    static const struct dj_test_case_spec ROWS_URL[] =
    {
        D_TEST_CASE(tests_net_url_vocabulary,
                    "url vocabulary"),
        D_TEST_CASE(tests_net_url_parse,
                    "url parsing"),
        D_TEST_CASE(tests_net_url_ownership,
                    "url ownership"),
        D_TEST_CASE(tests_net_url_resolution,
                    "url resolution"),
        D_TEST_CASE(tests_net_url_encoding,
                    "url encoding"),
        D_TEST_CASE(tests_net_url_endpoints,
                    "url endpoints")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "net",
          "net/net.hpp: vocabulary, endpoints, bridges, wire and streams",
          ROWS_NET,
          sizeof(ROWS_NET) / sizeof(ROWS_NET[0]) },
        { "url",
          "net/net_url.hpp: parsing, ownership, resolution, encoding",
          ROWS_URL,
          sizeof(ROWS_URL) / sizeof(ROWS_URL[0]) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "cpp_net_net",
        "net/net.hpp and net/net_url.hpp: the C++ layer's foundation",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0])
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp
