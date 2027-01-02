/*******************************************************************************
* djinterp [net]                                                 server_fuzz.cpp
*
* A fuzz harness for net/server.hpp's reading of requests: the input is all
* that a client says over a connection, in pieces of a size the room gives.
*   Up to four requests are read, one after another, as a connection kept open
* has them. A request that is read must be within the caps, all of its head
* together and its body; the options choose small ones.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/server_fuzz.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::memcpy
#include <string>   // std::string
// djinterp
#include "../../../../../inc/djinterp/modules/net/cpp/server.hpp"  // under test
#include "../c/net_fuzz.h"  // the input, the checks
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


// D_FUZZ_SERVER_GET
//   constant: a request with no body.
#define D_FUZZ_SERVER_GET "GET /hello HTTP/1.1\r\nHost: x\r\n\r\n"

// D_FUZZ_SERVER_LONG
//   constant: four fields of 20 bytes, within a small cap each and past it
// together.
#define D_FUZZ_SERVER_LONG                                                    \
    "X-One: 11111111111\r\nX-Two: 22222222222\r\n"                            \
    "X-Thr: 33333333333\r\nX-Fou: 44444444444\r\n"

const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    D_FUZZ_NET_SEED("\x00\0" D_FUZZ_SERVER_GET D_FUZZ_SERVER_GET),
    D_FUZZ_NET_SEED("\x00\x05" "POST /e HTTP/1.1\r\nHost: x\r\n"
                    "Transfer-Encoding: chunked\r\n\r\n3\r\nabc\r\n"
                    "2;note=1\r\nde\r\n0\r\nX-T: 1\r\n\r\n"
                    D_FUZZ_SERVER_GET),
    D_FUZZ_NET_SEED("\x00\0" "POST /e HTTP/1.0\r\nConnection: keep-alive\r\n"
                    "Content-Length: 3\r\n\r\nabc" D_FUZZ_SERVER_GET),
    D_FUZZ_NET_SEED("\x00\0" "POST / HTTP/1.1\r\n"
                    "Transfer-Encoding: chunked\r\n\r\n"
                    "ffffffffffffffff\r\nabc"),
    D_FUZZ_NET_SEED("\x00\0" "POST / HTTP/1.1\n"
                    "Content-Length: 18446744073709551615\n\nabc"),
    D_FUZZ_NET_SEED("\x01\0" "GET / HTTP/1.1\r\n" D_FUZZ_SERVER_LONG "\r\n"),
    D_FUZZ_NET_SEED("\x01\x01" "POST / HTTP/1.1\r\nContent-Length: 32\r\n\r\n"
                    "0123456789abcdef0123456789abcdef")
};

const std::size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

NS_DJINTERP
NS_TESTING
NS_INTERNAL

    // DFuzzClient
    //   class: a connection whose other end says the input, a piece to a read,
    // and takes what it is sent.
    class DFuzzClient : public ::djinterp::net::DConnection
    {
    public:
        /**
         * @brief Makes a client that says some bytes.
         *
         * @param[in] _says   what it says, borrowed for the client's lifetime.
         * @param[in] _piece  the most a read gives, at least 1.
         */
        DFuzzClient(
            ::dj_pack_text _says,
            std::size_t    _piece
        )
            : m_says(_says),
              m_piece(_piece),
              m_at(0u)
        {}

        /**
         * @brief Gives a piece of what is left, then the end.
         *
         * @param[out] _buffer  receives the bytes.
         * @param[in]  _size    its size.
         * @return the count, and DIoError::none.
         */
        virtual
        ::djinterp::net::DIoResult read(
            void*       _buffer,
            std::size_t _size
        )
        {
            ::djinterp::net::DIoResult result;
            std::size_t                take = m_says.length - m_at;

            take = (take < _size) ? take : _size;
            take = (take < m_piece) ? take : m_piece;

            if (take > 0u)
            {
                std::memcpy(_buffer,
                            m_says.data + m_at,
                            take);
                m_at += take;
            }

            result.error = ::djinterp::net::DIoError::none;
            result.count = take;

            return result;
        }

        /**
         * @brief Takes all of it.
         *
         * @param[in] _data  the bytes.
         * @param[in] _size  how many.
         * @return all of them, and DIoError::none.
         */
        virtual
        ::djinterp::net::DIoResult write(
            const void* _data,
            std::size_t _size
        )
        {
            ::djinterp::net::DIoResult result;

            ::d_fuzz_net_read(_data,
                              _size);
            result.error = ::djinterp::net::DIoError::none;
            result.count = _size;

            return result;
        }

        /**
         * @brief Whether the client is there.
         *
         * @return true.
         */
        virtual
        bool is_open() const
        {
            return true;
        }

        /**
         * @brief Does nothing: there is nothing to release.
         */
        virtual
        void close()
        {
            return;
        }

    private:
        ::dj_pack_text m_says;
        std::size_t    m_piece;
        std::size_t    m_at;
    };

    /**
     * @brief How many bytes a request's fields took at the least: each its
     *        name, a `:` and its value.
     *
     * @param[in] _request  the request.
     * @return the count.
     */
    static
    std::size_t
    fuzz_head_size(
        const ::djinterp::net::DRequest& _request
    )
    {
        std::size_t size = 0u;

        for (std::size_t at = 0u; at < _request.headers.size(); ++at)
        {
            size += _request.headers[at].first.size() + 1u +
                    _request.headers[at].second.size();
        }

        return size;
    }

NS_END  // internal

/**
 * @brief Reads requests off a connection that says the input.
 *
 * @param[in] _input  the input.
 */
static
void
fuzz_server(
    const ::dj_fuzz_net_input& _input
)
{
    namespace http = ::djinterp::net::http;

    const std::size_t       piece = (_input.room > 0u) ? _input.room
                                                       : _input.size + 1u;
    internal::DFuzzClient   client(_input.text,
                                   piece);
    http::internal::DReader reader(client);
    http::DServerOptions    options;

    // caps that an input can reach
    if ((_input.options & 1u) != 0u)
    {
        options.max_header_bytes = 64u;
        options.max_body_bytes   = 32u;
    }

    // as many as a connection kept open might have
    for (int at = 0; at < 4; ++at)
    {
        ::djinterp::net::DRequest request;
        bool                      keep_alive = false;

        if (http::internal::read_request(reader,
                                         options,
                                         request,
                                         keep_alive) !=
            http::internal::DRequestRead::ok)
        {
            return;
        }

        ::d_fuzz_net_expect((internal::fuzz_head_size(request) <=
                             options.max_header_bytes),
                            "a request's head is within its cap");
        ::d_fuzz_net_expect((request.body.size() <= options.max_body_bytes),
                            "and its body within its own");
    }

    return;
}

NS_END  // testing
NS_END  // djinterp

/*
LLVMFuzzerTestOneInput
  An exception isn't caught: none of this throws but where memory runs out.
*/
int
LLVMFuzzerTestOneInput(
    const uint8_t* _data,
    std::size_t    _size
)
{
    ::dj_fuzz_net_input input = ::dj_fuzz_net_input();

    if (!::d_fuzz_net_input_init(&input,
                                 _data,
                                 _size,
                                 static_cast<std::size_t>(-1)))
    {
        return 0;
    }

    ::djinterp::testing::fuzz_server(input);
    ::d_fuzz_net_input_free(&input);

    return 0;
}
