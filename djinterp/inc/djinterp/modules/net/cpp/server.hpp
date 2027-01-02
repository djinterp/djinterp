/*******************************************************************************
* djinterp [net]                                                      server.hpp
*
*   A small HTTP/1.1 server: it accepts connections from a transport acceptor,
* reads requests off each, invokes a request -> response handler, and writes
* the responses, looping for keep-alive. Templating the acceptor selects the
* wire: net::DTcpAcceptor serves http; net::DTlsAcceptor<> (include
* tls/tls.hpp) serves https, the caller loading the certificate and key on
* its context. The vocabulary is http.hpp's.
*
* CONTENTS (namespace djinterp::net::http):
*   DServerOptions   keep-alive, header/body caps, per-connection request cap,
*                    concurrent-connection cap, Server header
*   DRequestHandler  re_std::function<response(const request&)>
*   internal:        a buffered line reader, request parsing (line, headers,
*                    Content-Length / chunked body), response serialisation
*   serve_connection drive the request/response (keep-alive) loop on one
*                    connection - usable with any net::DConnection
*   server           binds/runs/stops, a thread of dmutex.h's per connection
*
*   HTTP/1.1 keep-alive is honoured (Connection negotiation, bounded reuse);
* the request body is read by Content-Length or chunked transfer-encoding.
* Blocking, one thread per connection for its lifetime, at most
* max_connections at once - the reactor is the path to massive
* idle-connection counts.
*
*   PATCHED, NOT REBUILT. The owner's answer to the register's item 23 (C,
* 2026.10.05): patch the header to compile. It had been built on a generic
* net::server that was never written and on the HTTP reader retired with
* the old client, and it included itself; it now carries what it needs -
* the reader, the chunked decoder, an accept loop with a thread per
* connection - and the execution-policy parameter, which only the missing
* server gave meaning to, is gone. Decision 4 still rebuilds both servers:
* a generic one at the net root, the HTTP one in net/http/ on the native
* parser.
*
*   Requires:  http.hpp, net_common.hpp, tcp.hpp; dmutex.h's threads (link
*              dmutex.c, net_common.c, net_common.cpp and tcp.c), and HTTP's
*              foundation (link http/http.c and
*              the codec's sources, under codec/). C++98 and later.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/server.hpp"
*     net::http::DServer<> srv;  // over a DTcpAcceptor
*     srv.options().max_connections = 128;
*     srv.bind(endpoint);
*     srv.run(handler);  // response handler(const request&)
*   For https, a DServer<net::DTlsAcceptor<> > with its certificate and key
* loaded on acceptor().context().
*
* OPTIONS
* -------
*   Each server's DServerOptions: keep_alive, max_header_bytes, max_body_bytes,
* max_requests_per_connection, max_connections and server_name, in a header of
* their own, server_options.hpp, which this one includes.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/server.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.17
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HANDLERS
    --------
2.  INTERNAL HELPERS
    ----------------
3.  SERVE CONNECTION
    ----------------
4.  SERVER
    ------
*/

#ifndef DJINTERP_NET_SERVER_HPP
#define DJINTERP_NET_SERVER_HPP 1

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::sprintf
#include <new>      // std::nothrow
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../c/sync/dmutex.h"  // d_thread_create, dj_mutex_t, dj_cond_t
#include "../c/net_common.h"         // d_net_ascii_lower
#include "../c/codec/codec_hex.h"    // d_net_hex_value
#include "../c/codec/codec_line.h"   // d_net_line_find
#include "./http/http.hpp"           // DRequest, DResponse, headers
#include "./net_common.hpp"          // DConnection, DOpenResult, write_all
#include "./server_options.hpp"      // DServerOptions
#include "./tcp/tcp.hpp"             // DTcpAcceptor, the default transport
// re_std
#include "../../../../re_std/cpp/functional/function.hpp"  // re_std::function


NS_DJINTERP
NS_NET
D_NAMESPACE(http)


//==============================================================================
// 1.  HANDLERS
//==============================================================================

// DRequestHandler
//   type: an application handler mapping a parsed request to a response; an
// empty handler answers 404.
typedef re_std::function<DResponse(const DRequest&)> DRequestHandler;


//==============================================================================
// 2.  INTERNAL HELPERS
//==============================================================================

NS_INTERNAL

    // DRequestRead
    //   enum: the outcome of trying to read one request from a connection.
    struct DRequestRead
    {
        enum value
        {
            ok,           // a complete request was parsed
            clean_eof,    // the peer closed at a request boundary
            too_large,    // a header or the body exceeded its cap
            bad_request   // malformed or truncated
        };
    };

    /**
     * @brief Whether a string holds another, compared case-insensitively in
     *        ASCII.
     *
     * @param[in] _haystack  the string searched.
     * @param[in] _needle    the string sought.
     * @return true when it does; true for an empty `_needle`, false for one
     *         longer than `_haystack`.
     */
    D_NODISCARD inline
    bool
    icontains(
        const std::string& _haystack,
        const std::string& _needle
    )
    {
        // nothing is in everything; something longer is in nothing
        if (_needle.empty())
        {
            return true;
        }

        if (_needle.size() > _haystack.size())
        {
            return false;
        }

        const std::size_t last = _haystack.size() - _needle.size();

        // each start position
        for (std::size_t i = 0; i <= last; ++i)
        {
            std::size_t j = 0;

            // the needle, matched character by character
            while ( (j < _needle.size()) &&
                    (::d_net_ascii_lower(_haystack[i + j]) ==
                     ::d_net_ascii_lower(_needle[j])) )
            {
                ++j;
            }

            // all of it matched
            if (j == _needle.size())
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Reads a non-negative size in a base, the whole of `_text` after
     *        trimming.
     *
     * @param[in]  _text  the text.
     * @param[in]  _base  the base: 10 or 16.
     * @param[out] _out   receives the size.
     * @return true when it read one; false for no digits, a character not of
     *         the base, or a value past size_t.
     */
    D_NODISCARD inline
    bool
    parse_size(
        const std::string& _text,
        unsigned           _base,
        std::size_t&       _out
    )
    {
        const std::string digits = ::djinterp::net::http_trim_whitespace(_text);
        std::size_t       value  = 0;

        // no digits is no size
        if (digits.empty())
        {
            return false;
        }

        // each digit, checked for overflow before it is added
        for (std::size_t i = 0; i < digits.size(); ++i)
        {
            const int      hex   = ::d_net_hex_value(digits[i]);
            const unsigned digit = (hex >= 0) ? static_cast<unsigned>(hex)
                                              : 16u;

            // not a digit of this base, or a value past size_t
            if ( (digit >= _base) ||
                 (value > (static_cast<std::size_t>(-1) - digit) / _base) )
            {
                return false;
            }

            value = (value * _base) + digit;
        }

        _out = value;

        return true;
    }

    /**
     * @brief A number as decimal text; std::to_string is C++11's.
     *
     * @param[in] _number  the number.
     * @return the text.
     */
    D_NODISCARD inline
    std::string
    decimal(
        unsigned long _number
    )
    {
        char      digits[32] = {};
        const int length     = std::sprintf(digits,
                                            "%lu",
                                            _number);

        return std::string(digits,
                           static_cast<std::size_t>(length));
    }

    // DReader
    //   class: buffers reads from a net::DConnection so a request can be
    // parsed line by line and by count without over-reading. Bytes are held
    // in a std::string; the consumed prefix is reclaimed as it grows.
    class DReader
    {
    public:
        /**
         * @brief Makes a reader over a connection, its buffer empty.
         *
         * @param[in,out] _connection  the connection read from, borrowed for
         *                             the reader's lifetime.
         */
        explicit
        DReader(
            net::DConnection& _connection
        )
            : m_connection(_connection),
              m_buffer(),
              m_pos(0u),
              m_eof(false)
        {}

        /**
         * @brief Reads one CRLF- or LF-terminated line, framed by codec_line.h,
         *        without its terminator.
         *
         * @param[out] _out  the line; what came, at a failure.
         * @param[in]  _max  the most characters, a CR that would end it
         *                   counted; 0 for no cap.
         * @return DIoError::none; closed at the stream's end before a
         *         terminator; message_too_large past `_max`, `_out` holding the
         *         first `_max` + 1; or the transport's error.
         */
        D_NODISCARD
        net::DIoError::value read_line(
            std::string& _out,
            std::size_t  _max
        )
        {
            std::size_t scanned = 0u;

            _out.clear();

            // until a line feed, refilling as needed
            for (;;)
            {
                const ::dj_pack_text held  = { m_buffer.data() + m_pos,
                                              m_buffer.size() - m_pos };
                ::dj_net_line        line  = { { D_NULLPTR, 0u }, 0u, false };
                const bool          found = ::d_net_line_find(held,
                                                              scanned,
                                                              &line);
                const std::size_t   taken =
                    (found) ? (line.text.length + ((line.crlf) ? 1u : 0u))
                            : held.length;

                // past the cap: as much of the line as reached it is taken
                if ( (_max != 0u) &&
                     (taken > _max) )
                {
                    return take(_out,
                                _max + 1u,
                                net::DIoError::message_too_large);
                }

                // the line, its terminator consumed
                if (found)
                {
                    _out.assign(line.text.data,
                                line.text.length);
                    m_pos += line.size;
                    compact();

                    return net::DIoError::none;
                }

                scanned = held.length;

                const net::DIoError::value filled = fill();

                // no more bytes: what came of the line is taken
                if (filled != net::DIoError::none)
                {
                    return take(_out,
                                held.length,
                                filled);
                }
            }
        }

        /**
         * @brief Appends exactly `_count` bytes.
         *
         * @param[out] _out    appended to.
         * @param[in]  _count  how many.
         * @return DIoError::none; closed on a short read; or the transport's
         *         error.
         */
        D_NODISCARD
        net::DIoError::value read_exact(
            std::string& _out,
            std::size_t  _count
        )
        {
            // until enough are buffered
            while ((m_buffer.size() - m_pos) < _count)
            {
                const net::DIoError::value filled = fill();

                // the stream ended first
                if (filled != net::DIoError::none)
                {
                    return filled;
                }
            }

            _out.append(m_buffer,
                        m_pos,
                        _count);
            m_pos += _count;
            compact();

            return net::DIoError::none;
        }

    private:
        /**
         * @brief Consumes buffered bytes into a string, and returns the outcome
         *        it is given.
         *
         * @param[out] _out    takes the bytes.
         * @param[in]  _count  how many.
         * @param[in]  _error  the outcome to return.
         * @return `_error`.
         */
        D_NODISCARD
        net::DIoError::value take(
            std::string&         _out,
            std::size_t          _count,
            net::DIoError::value _error
        )
        {
            _out.assign(m_buffer,
                        m_pos,
                        _count);
            m_pos += _count;

            return _error;
        }

        /**
         * @brief Reads another chunk into the buffer.
         *
         * @return DIoError::none; closed at the stream's end; or the
         *         transport's error.
         */
        D_NODISCARD
        net::DIoError::value fill()
        {
            // an ended stream gives no more
            if (m_eof)
            {
                return net::DIoError::closed;
            }

            char                 chunk[16384] = {};
            const net::DIoResult got          =
                m_connection.read(chunk,
                                  sizeof(chunk));

            // a failed read
            if (got.error != net::DIoError::none)
            {
                return got.error;
            }

            // nothing, with no error: the end of the stream
            if (got.count == 0u)
            {
                m_eof = true;

                return net::DIoError::closed;
            }

            m_buffer.append(chunk,
                            got.count);

            return net::DIoError::none;
        }

        /**
         * @brief Reclaims a consumed prefix of the buffer, once it is past 64
         *        KiB.
         */
        void compact()
        {
            // only a large consumed prefix is worth moving the rest for
            if (m_pos > (64u * 1024u))
            {
                m_buffer.erase(0u,
                               m_pos);
                m_pos = 0u;
            }

            return;
        }

        net::DConnection& m_connection;
        std::string       m_buffer;
        std::size_t       m_pos;
        bool              m_eof;
    };

    /**
     * @brief What is left of the head's cap once a line of it is read, the
     *        line's CR LF counted with it.
     *
     * @param[in] _left  the bytes left before the line.
     * @param[in] _line  the line, its CR LF removed.
     * @return the bytes left after it; 0 for none.
     */
    D_NODISCARD inline
    std::size_t
    head_left(
        std::size_t        _left,
        const std::string& _line
    )
    {
        const std::size_t taken = _line.size() + 2u;

        return (_left > taken) ? (_left - taken) : 0u;
    }

    /**
     * @brief Reads a chunked body's trailers, which are ignored, up to the
     *        blank line that ends them.
     *
     * @param[in,out] _reader   the request reader.
     * @param[in]     _options  the caps.
     * @param[in]     _left     what the chunks' extensions left of the head's
     *                          cap.
     * @return DIoError::none at the blank line; message_too_large for trailers
     *         past the cap; or the read's error.
     */
    D_NODISCARD inline
    net::DIoError::value
    skip_trailers(
        DReader&              _reader,
        const DServerOptions& _options,
        std::size_t           _left
    )
    {
        std::string trailer;
        std::size_t left = _left;

        // each trailer, to the blank line
        for (;;)
        {
            // trailers that have used up the cap, when there is one
            if ( (left == 0u) &&
                 (_options.max_header_bytes != 0u) )
            {
                return net::DIoError::message_too_large;
            }

            const net::DIoError::value got = _reader.read_line(trailer,
                                                               left);

            // the trailers ended early, or one is past the cap
            if (got != net::DIoError::none)
            {
                return got;
            }

            // the blank line ends the body
            if (trailer.empty())
            {
                return net::DIoError::none;
            }

            left = head_left(left,
                             trailer);
        }
    }

    /**
     * @brief Reads one chunk's bytes, and the empty line after them.
     *
     * @param[in,out] _reader  the request reader.
     * @param[in,out] _body    appended to.
     * @param[in]     _size    the chunk's size.
     * @param[in]     _max     the largest body, 0 for no cap.
     * @return DIoError::none; message_too_large past `_max`; unknown when the
     *         line after is not empty; or the read's error.
     */
    D_NODISCARD inline
    net::DIoError::value
    read_chunk_data(
        DReader&     _reader,
        std::string& _body,
        std::size_t  _size,
        std::size_t  _max
    )
    {
        // past the cap
        if ( (_max != 0u) &&
             ( (_size > _max) ||
               (_body.size() > (_max - _size)) ) )
        {
            return net::DIoError::message_too_large;
        }

        net::DIoError::value got = _reader.read_exact(_body,
                                                      _size);

        // a short chunk
        if (got != net::DIoError::none)
        {
            return got;
        }

        std::string ending;

        got = _reader.read_line(ending,
                                8u);

        // the CRLF after the data, which must be empty
        if (got != net::DIoError::none)
        {
            return got;
        }

        return (ending.empty()) ? net::DIoError::none
                                : net::DIoError::unknown;
    }

    /**
     * @brief Decodes a chunked body, skipping chunk extensions and trailers,
     *        which are held together to a cap of the head's size, as RFC 9112,
     *        7.1.1, asks of a server.
     *
     * @param[in,out] _reader   the request reader.
     * @param[in]     _options  the caps.
     * @param[out]    _body     the body.
     * @return DIoError::none; message_too_large for a body past its cap, or for
     *         extensions and trailers past theirs; unknown for a malformed
     *         chunk header; or the read's error.
     */
    D_NODISCARD inline
    net::DIoError::value
    read_chunked(
        DReader&              _reader,
        const DServerOptions& _options,
        std::string&          _body
    )
    {
        std::size_t left = _options.max_header_bytes;

        // each chunk, until the last
        for (;;)
        {
            std::string          line;
            net::DIoError::value got = _reader.read_line(line,
                                                         4096u);

            // no chunk header
            if (got != net::DIoError::none)
            {
                return got;
            }

            const std::size_t semi = line.find(';');
            std::size_t       size = 0u;

            // a size that is not hex
            if (!parse_size(line.substr(0u,
                                        semi),
                            16u,
                            size))
            {
                return net::DIoError::unknown;
            }

            // an extension takes its share of the cap
            if (semi != std::string::npos)
            {
                left = head_left(left,
                                 line.substr(semi));

                // extensions that have used it up, when there is one
                if ( (left == 0u) &&
                     (_options.max_header_bytes != 0u) )
                {
                    return net::DIoError::message_too_large;
                }
            }

            // the last chunk: trailers up to the blank line
            if (size == 0u)
            {
                return skip_trailers(_reader,
                                     _options,
                                     left);
            }

            got = read_chunk_data(_reader,
                                  _body,
                                  size,
                                  _options.max_body_bytes);

            // a chunk too large, short, or badly ended
            if (got != net::DIoError::none)
            {
                return got;
            }
        }
    }

    /**
     * @brief Reads a request line, METHOD SP target SP version, into `_out`'s
     *        method and url.
     *
     * @param[in]  _line      the line, its CR LF removed.
     * @param[out] _out       receives the method and the url.
     * @param[out] _http_1_1  receives whether the version is HTTP/1.1.
     * @return true when it parsed; false when the two spaces are not there.
     */
    D_NODISCARD inline
    bool
    parse_request_line(
        const std::string& _line,
        DRequest&          _out,
        bool&              _http_1_1
    )
    {
        const std::size_t sp1 = _line.find(' ');
        const std::size_t sp2 = (sp1 == std::string::npos)
                                    ? std::string::npos
                                    : _line.find(' ',
                                                 sp1 + 1u);

        // no METHOD SP target SP version
        if (sp2 == std::string::npos)
        {
            return false;
        }

        net::DHttpMethod::value method = net::DHttpMethod::get;

        (void)method_from_string(_line.substr(0u,
                                              sp1),
                                 method);
        _out.method = method;
        _out.url    = _line.substr(sp1 + 1u,
                                   sp2 - sp1 - 1u);
        _http_1_1   = icontains(_line.substr(sp2 + 1u),
                                "HTTP/1.1");

        return true;
    }

    /**
     * @brief Reads each header line up to the blank one into `_out`'s headers;
     *        a line with no colon is skipped.
     *
     * @param[in,out] _reader   the reader.
     * @param[in]     _options  the caps.
     * @param[in]     _left     what the request line left of the head's cap.
     * @param[in,out] _out      receives the headers.
     * @return ok at the blank line; too_large for a head past its cap;
     *         bad_request when the stream ends first.
     */
    D_NODISCARD inline
    DRequestRead::value
    read_headers(
        DReader&              _reader,
        const DServerOptions& _options,
        std::size_t           _left,
        DRequest&             _out
    )
    {
        std::string line;
        std::size_t left = _left;

        // each header, to the blank line
        for (;;)
        {
            // a head that has used up its cap, when it has one
            if ( (left == 0u) &&
                 (_options.max_header_bytes != 0u) )
            {
                return DRequestRead::too_large;
            }

            const net::DIoError::value got = _reader.read_line(line,
                                                               left);

            // a header past the cap
            if (got == net::DIoError::message_too_large)
            {
                return DRequestRead::too_large;
            }

            // the stream ended mid-headers
            if (got != net::DIoError::none)
            {
                return DRequestRead::bad_request;
            }

            // the blank line ends the head
            if (line.empty())
            {
                return DRequestRead::ok;
            }

            left = head_left(left,
                             line);

            const std::size_t colon = line.find(':');

            // a line with no colon is skipped
            if (colon != std::string::npos)
            {
                const std::string name  =
                    ::djinterp::net::http_trim_whitespace(line.substr(0u,
                                                                      colon));
                const std::string value = ::djinterp::net::http_trim_whitespace(
                                              line.substr(colon + 1u));

                _out.headers.push_back(DHeaderField(name,
                                                    value));
            }
        }
    }

    /**
     * @brief Reads the request line and the headers into `_out`.
     *
     * @param[in,out] _reader      the reader.
     * @param[in]     _options     the caps.
     * @param[in,out] _out         receives the request line and the headers.
     * @param[out]    _keep_alive  receives whether the client wants the
     *                             connection kept alive: HTTP/1.1 unless it
     *                             says close, HTTP/1.0 only when it says
     *                             keep-alive.
     * @return ok; clean_eof when the stream ends before the request line
     *         starts; too_large for a line or header past its cap; bad_request
     *         otherwise.
     */
    D_NODISCARD inline
    DRequestRead::value
    parse_head(
        DReader&              _reader,
        const DServerOptions& _options,
        DRequest&             _out,
        bool&                 _keep_alive
    )
    {
        std::string                line;
        bool                       http_1_1 = false;
        const net::DIoError::value first    =
            _reader.read_line(line,
                              _options.max_header_bytes);

        // the end of the stream, cleanly or mid-line
        if (first == net::DIoError::closed)
        {
            return (line.empty()) ? DRequestRead::clean_eof
                                  : DRequestRead::bad_request;
        }

        // a request line past the cap
        if (first == net::DIoError::message_too_large)
        {
            return DRequestRead::too_large;
        }

        // a read failure, or no METHOD SP target SP version
        if ( (first != net::DIoError::none) ||
             (!parse_request_line(line,
                                  _out,
                                  http_1_1)) )
        {
            return DRequestRead::bad_request;
        }

        const DRequestRead::value headers =
            read_headers(_reader,
                         _options,
                         head_left(_options.max_header_bytes,
                                   line),
                         _out);

        // a header past the cap, or a stream that ended mid-headers
        if (headers != DRequestRead::ok)
        {
            return headers;
        }

        const std::string connection = header_value(_out.headers,
                                                    http_field::connection,
                                                    std::string());

        // HTTP/1.1 keeps alive unless told to close; 1.0 only when asked
        _keep_alive = (http_1_1) ? !icontains(connection,
                                              "close")
                                 : icontains(connection,
                                             "keep-alive");

        return DRequestRead::ok;
    }

    /**
     * @brief Reads the body the head announces, chunked, by Content-Length, or
     *        none, into `_out`'s body.
     *
     * @param[in,out] _reader   the reader.
     * @param[in]     _options  the caps.
     * @param[in,out] _out      the request, its headers read; receives the
     *                          body.
     * @return ok; too_large for a body past the cap, or for a chunked one's
     *         extensions and trailers past the head's; bad_request for a length
     *         that is no number, or a stream that ends first.
     */
    D_NODISCARD inline
    DRequestRead::value
    parse_body(
        DReader&              _reader,
        const DServerOptions& _options,
        DRequest&             _out
    )
    {
        // a chunked body
        if (icontains(header_value(_out.headers,
                                   "Transfer-Encoding",
                                   std::string()),
                      "chunked"))
        {
            const net::DIoError::value got = read_chunked(_reader,
                                                          _options,
                                                          _out.body);

            return (got == net::DIoError::none)
                       ? DRequestRead::ok
                       : (got == net::DIoError::message_too_large)
                             ? DRequestRead::too_large
                             : DRequestRead::bad_request;
        }

        const DHeaderField* const length_field =
            find_header(_out.headers,
                        http_field::content_length);

        // no length, no body
        if (!length_field)
        {
            return DRequestRead::ok;
        }

        std::size_t length = 0u;

        // a length that is no number
        if (!parse_size(length_field->second,
                        10u,
                        length))
        {
            return DRequestRead::bad_request;
        }

        // a body past the cap
        if ( (_options.max_body_bytes != 0u) &&
             (length > _options.max_body_bytes) )
        {
            return DRequestRead::too_large;
        }

        return (_reader.read_exact(_out.body,
                                   length) == net::DIoError::none)
                   ? DRequestRead::ok
                   : DRequestRead::bad_request;
    }

    /**
     * @brief Reads a request's head, then the body it announces, into `_out`.
     *
     * @param[in,out] _reader      the reader.
     * @param[in]     _options     the caps.
     * @param[out]    _out         receives the request.
     * @param[out]    _keep_alive  receives whether the client wants the
     *                             connection kept alive.
     * @return parse_head's outcome when the head does not parse; parse_body's
     *         otherwise.
     */
    D_NODISCARD inline
    DRequestRead::value
    read_request(
        DReader&              _reader,
        const DServerOptions& _options,
        DRequest&             _out,
        bool&                 _keep_alive
    )
    {
        const DRequestRead::value head = parse_head(_reader,
                                                    _options,
                                                    _out,
                                                    _keep_alive);

        // a head that did not parse announces no body
        if (head != DRequestRead::ok)
        {
            return head;
        }

        return parse_body(_reader,
                          _options,
                          _out);
    }

    /**
     * @brief Serialises a response, supplying Server, Content-Length when it is
     *        not chunked, and the negotiated Connection, where the handler has
     *        not.
     *
     * @param[in] _response    the response.
     * @param[in] _options     the options, for the server name.
     * @param[in] _keep_alive  whether the connection stays open.
     * @param[in] _head        whether the request was HEAD, whose response
     *                         omits the body.
     * @return the response as it goes on the wire.
     */
    D_NODISCARD inline
    std::string
    build_response_wire(
        const DResponse&      _response,
        const DServerOptions& _options,
        bool                  _keep_alive,
        bool                  _head
    )
    {
        const int   code = (_response.status != 0) ? _response.status
                                                   : 200;
        std::string out;

        out.reserve(128u + _response.body.size());
        out += "HTTP/1.1 ";
        out += decimal(static_cast<unsigned long>(code));
        out += " ";
        out += reason_phrase(code);
        out += "\r\n";

        const bool chunked = icontains(header_value(_response.headers,
                                                    "Transfer-Encoding",
                                                    std::string()),
                                       "chunked");

        // the server's name, unless the handler gave one
        if ( (!_options.server_name.empty()) &&
             (!has_header(_response.headers,
                          "Server")) )
        {
            out += "Server: " + _options.server_name + "\r\n";
        }

        // the length, unless chunked or given
        if ( (!chunked) &&
             (!has_header(_response.headers,
                          http_field::content_length)) )
        {
            out += std::string(http_field::content_length) + ": " +
                   decimal(static_cast<unsigned long>(
                               _response.body.size())) + "\r\n";
        }

        // the connection's fate, unless given
        if (!has_header(_response.headers,
                        http_field::connection))
        {
            out += std::string(http_field::connection) +
                   ((_keep_alive) ? ": keep-alive\r\n"
                                  : ": close\r\n");
        }

        // the handler's own fields
        for (std::size_t i = 0u; i < _response.headers.size(); ++i)
        {
            out += _response.headers[i].first + ": " +
                   _response.headers[i].second + "\r\n";
        }

        out += "\r\n";

        // no body for HEAD
        if (!_head)
        {
            out += _response.body;
        }

        return out;
    }

    /**
     * @brief Writes a status-only response, for a protocol error, saying the
     *        connection closes.
     *
     * @param[in,out] _connection  the connection.
     * @param[in]     _code        the status code.
     * @param[in]     _options     the options, for the server name.
     */
    inline
    void
    write_status(
        net::DConnection&     _connection,
        int                   _code,
        const DServerOptions& _options
    )
    {
        DResponse status;

        status.status = _code;
        (void)net::write_all(_connection,
                             build_response_wire(status,
                                                 _options,
                                                 false,
                                                 false));

        return;
    }

    /**
     * @brief The handler's answer to a request.
     *
     * @param[in] _handler   the handler; it may be empty.
     * @param[in] _incoming  the request.
     * @return the handler's response; 404 when there is no handler.
     */
    D_NODISCARD inline
    DResponse
    handle(
        const DRequestHandler& _handler,
        const DRequest&        _incoming
    )
    {
        DResponse answer;

        // the handler answers; with none, nothing is found
        if (!_handler.empty())
        {
            answer = _handler(_incoming);
        }
        else
        {
            answer.status = 404;
        }

        return answer;
    }

    /**
     * @brief Whether a connection stays open after a response: the server
     *        allows it, the client asked for it, and the request cap leaves
     *        room for another.
     *
     * @param[in] _options     the options.
     * @param[in] _wants_keep  whether the client asked to keep it.
     * @param[in] _served      how many requests the connection has served.
     * @return true when all three hold.
     */
    D_NODISCARD inline
    bool
    keeps_alive(
        const DServerOptions& _options,
        bool                  _wants_keep,
        int                   _served
    )
    {
        return ( (_options.keep_alive)  &&
                 (_wants_keep)          &&
                 ( (_options.max_requests_per_connection <= 0) ||
                   ((_served + 1) < _options.max_requests_per_connection) ) );
    }

NS_END  // internal


//==============================================================================
// 3.  SERVE CONNECTION
//==============================================================================

NS_INTERNAL

    /**
     * @brief Serves requests on a connection until keep-alive ends, leaving the
     *        connection open for its caller to close.
     *
     * @param[in,out] _connection  the connection.
     * @param[in]     _handler     the handler each request goes to.
     * @param[in]     _options     the options.
     */
    inline
    void
    serve_requests(
        net::DConnection&      _connection,
        const DRequestHandler& _handler,
        const DServerOptions&  _options
    );

NS_END  // internal

/**
 * @brief Runs the HTTP request and response loop on one connection: reads a
 *        request, calls the handler, writes the response, and repeats while
 *        keep-alive holds, up to the request cap; then closes the connection.
 *
 * @param[in,out] _connection  the connection, any net::DConnection, from an
 *                             accept of your own or a test pipe.
 * @param[in]     _handler     the handler each request goes to.
 * @param[in]     _options     the options.
 */
inline
void
serve_connection(
    net::DConnection&      _connection,
    const DRequestHandler& _handler,
    const DServerOptions&  _options
)
{
    internal::serve_requests(_connection,
                             _handler,
                             _options);
    _connection.close();

    return;
}

// internal::serve_requests
//   function: one request at a time: the head, then the body it announces, the
// handler, and the response, until the client leaves, a request fails, or
// keep-alive ends.
inline
void
internal::serve_requests(
    net::DConnection&      _connection,
    const DRequestHandler& _handler,
    const DServerOptions&  _options
)
{
    internal::DReader reader(_connection);
    int              served = 0;

    // requests, while the connection is kept
    for (;;)
    {
        DRequest incoming;
        bool     wants_keep = false;
        const internal::DRequestRead::value outcome =
            internal::read_request(reader,
                                   _options,
                                   incoming,
                                   wants_keep);

        // the client left between requests
        if (outcome == internal::DRequestRead::clean_eof)
        {
            break;
        }

        // too much, or malformed: a status, then the connection closes
        if (outcome != internal::DRequestRead::ok)
        {
            internal::write_status(_connection,
                                   (outcome ==
                                    internal::DRequestRead::too_large)
                                       ? 413
                                       : 400,
                                   _options);

            break;
        }

        const DResponse answer = internal::handle(_handler,
                                                  incoming);
        const bool      keep   = internal::keeps_alive(_options,
                                                       wants_keep,
                                                       served);

        // a write that fails ends the connection
        if (net::write_all(_connection,
                           internal::build_response_wire(
                               answer,
                               _options,
                               keep,
                               incoming.method == net::DHttpMethod::head)) !=
            net::DIoError::none)
        {
            break;
        }

        ++served;

        // a connection not kept ends here
        if (!keep)
        {
            break;
        }
    }

    return;
}


//==============================================================================
// 4.  SERVER
//==============================================================================

// server
//   class: an HTTP/1.1 server over a transport acceptor - net::DTcpAcceptor
// for http, net::DTlsAcceptor<> for https (load the certificate and key via
// acceptor().context()). bind(), then run(handler), which blocks serving,
// a thread per connection and at most max_connections at once, until
// stop(); stop() is thread-safe, and run() returns once every connection
// has finished. The server must outlive its run(). Non-copyable.
template<typename Acceptor = net::DTcpAcceptor>
class DServer
{
private:
    // DSession
    //   struct: one connection being served on a thread of its own. The
    // connection is closed under the server's lock, so stop() never touches
    // it closed, and deleted by run()'s thread once the session is joined.
    struct DSession
    {
        DServer*          owner;
        net::DConnection* connection;  // owned
        dj_thread_t       thread;
        bool              done;        // under the owner's lock
    };

public:
    /**
     * @brief Makes a server that is not listening, with the default options and
     *        no handler.
     */
    DServer()
        : m_acceptor(),
          m_options(),
          m_handler(),
          m_sessions(),
          m_stopping(false)
    {
        (void)::d_mutex_init(&m_lock);
        (void)::d_cond_init(&m_finished);
    }

    /**
     * @brief Releases the server's lock and condition; stop() and run() have
     *        ended every session by then.
     */
    ~DServer()
    {
        (void)::d_cond_destroy(&m_finished);
        (void)::d_mutex_destroy(&m_lock);
    }

    /**
     * @brief The server options, to set before run().
     *
     * @return the options.
     */
    D_NODISCARD
    DServerOptions& options()
    {
        return m_options;
    }

    /**
     * @brief The transport acceptor, to load a TLS certificate and key into.
     *
     * @return the acceptor.
     */
    D_NODISCARD
    Acceptor& acceptor()
    {
        return m_acceptor;
    }

    /**
     * @brief Binds the transport acceptor.
     *
     * @param[in] _endpoint  the address and port.
     * @return DIoError::none, or the acceptor's error.
     */
    D_NODISCARD
    net::DIoError::value bind(
        const net::DEndpoint& _endpoint
    )
    {
        return m_acceptor.bind(_endpoint);
    }

    /**
     * @brief The bound address, its ephemeral port resolved.
     *
     * @return the endpoint; a default endpoint before listen().
     */
    D_NODISCARD
    net::DEndpoint local_endpoint() const
    {
        return m_acceptor.local_endpoint();
    }

    /**
     * @brief Serves HTTP until stop(), then waits for the connections still
     *        being served.
     *
     * @param[in] _handler  answers each request.
     * @return DIoError::none after a stop, or the accept error that ended the
     *         loop.
     */
    D_NODISCARD
    net::DIoError::value run(
        const DRequestHandler& _handler
    )
    {
        net::DIoError::value result = net::DIoError::none;

        m_handler = _handler;

        // accept until stopped, or the acceptor fails for good
        while (!stopping())
        {
            net::DOpenResult           accepted;
            const net::DIoError::value got = m_acceptor.accept(accepted);

            // a failed accept: the end, unless only one connection failed
            if (got != net::DIoError::none)
            {
                // a connection the peer gave up on: carry on
                if ( (got == net::DIoError::connection_aborted)  ||
                     (got == net::DIoError::interrupted)         ||
                     (got == net::DIoError::out_of_memory) )
                {
                    continue;
                }

                result = (stopping()) ? net::DIoError::none
                                      : got;

                break;
            }

            start_session(accepted.release());
        }

        finish_sessions();

        return result;
    }

    /**
     * @brief Stops serving: run() accepts nothing more and every connection's
     *        reading side is shut, so an idle keep-alive connection ends at
     *        once and a busy one after its current response; run() returns once
     *        they have.
     *
     * @note Safe from any thread, a handler's included. Shutting the reading
     *       side is safe beside a read in progress, for TCP and TLS alike,
     *       where closing would not be.
     */
    void stop()
    {
        (void)::d_mutex_lock(&m_lock);
        m_stopping = true;

        // each live connection's reads end
        for (std::size_t i = 0u; i < m_sessions.size(); ++i)
        {
            // a finished session's connection is closed already
            if (!m_sessions[i]->done)
            {
                (void)m_sessions[i]->connection->shutdown(
                          net::DShutdownMode::read);
            }
        }

        (void)::d_mutex_unlock(&m_lock);
        m_acceptor.close();

        return;
    }

private:
    D_DELETED_FN(DServer(const DServer&))
    D_DELETED_FN(DServer& operator=(const DServer&))

    /**
     * @brief A connection's thread: serves it, closes it under the server's
     *        lock, and marks its session done.
     *
     * @param[in,out] _session  the session, a DSession.
     * @return D_THREAD_SUCCESS.
     */
    static
    dj_thread_result_t session_main(
        void* _session
    )
    {
        DSession* const work  = static_cast<DSession*>(_session);
        DServer* const  owner = work->owner;

        internal::serve_requests(*work->connection,
                                 owner->m_handler,
                                 owner->m_options);

        (void)::d_mutex_lock(&owner->m_lock);
        work->connection->close();
        work->done = true;
        (void)::d_cond_broadcast(&owner->m_finished);
        (void)::d_mutex_unlock(&owner->m_lock);

        return D_THREAD_SUCCESS;
    }

    /**
     * @brief Whether stop() was called.
     *
     * @return true once it was.
     */
    bool stopping()
    {
        (void)::d_mutex_lock(&m_lock);

        const bool stop = m_stopping;

        (void)::d_mutex_unlock(&m_lock);

        return stop;
    }

    /**
     * @brief Starts a thread for the connection, once fewer than the cap are
     *        running; without memory or a thread the connection is dropped.
     *
     * @param[in,out] _connection  the connection, which the session owns.
     */
    void start_session(
        net::DConnection* _connection
    )
    {
        reap(m_options.max_connections);

        DSession* const work = new (std::nothrow) DSession();

        // no memory for the session: the connection is dropped
        if (!work)
        {
            delete _connection;

            return;
        }

        work->owner      = this;
        work->connection = _connection;
        work->done       = false;

        // the session is listed before its thread starts, so stop() can
        // reach it at once
        (void)::d_mutex_lock(&m_lock);
        m_sessions.push_back(work);

        const bool late = m_stopping;

        // a stop that came while it was accepted shuts it at once
        if (late)
        {
            (void)_connection->shutdown(net::DShutdownMode::read);
        }

        (void)::d_mutex_unlock(&m_lock);

        // a thread that cannot start serves nobody
        if (::d_thread_create(&work->thread,
                              &session_main,
                              work) != 0)
        {
            (void)::d_mutex_lock(&m_lock);
            m_sessions.pop_back();
            (void)::d_mutex_unlock(&m_lock);
            delete _connection;
            delete work;
        }

        return;
    }

    /**
     * @brief Joins finished sessions, waiting while more than `_room` are still
     *        running.
     *
     * @param[in] _room  how many may still run; 0 for no cap.
     */
    void reap(
        std::size_t _room
    )
    {
        (void)::d_mutex_lock(&m_lock);

        // until fewer than the cap are running
        for (;;)
        {
            std::vector<DSession*> running;

            // the finished are joined, the rest kept
            for (std::size_t i = 0u; i < m_sessions.size(); ++i)
            {
                DSession* const work = m_sessions[i];

                // a finished session's thread ends at once
                if (work->done)
                {
                    (void)::d_thread_join(work->thread,
                                          D_NULLPTR);
                    delete work->connection;
                    delete work;
                }
                else
                {
                    running.push_back(work);
                }
            }

            m_sessions.swap(running);

            // room enough, or no cap
            if ( (_room == 0u) ||
                 (m_sessions.size() < _room) )
            {
                break;
            }

            (void)::d_cond_wait(&m_finished,
                                &m_lock);
        }

        (void)::d_mutex_unlock(&m_lock);

        return;
    }

    /**
     * @brief Waits for every session and joins it: room for fewer than one is
     *        room for none.
     */
    void finish_sessions()
    {
        reap(1u);

        return;
    }

    Acceptor               m_acceptor;
    DServerOptions         m_options;
    DRequestHandler        m_handler;
    std::vector<DSession*> m_sessions;  // under m_lock
    bool                   m_stopping;  // under m_lock
    dj_mutex_t             m_lock;
    dj_cond_t              m_finished;
};

NS_END  // http
NS_END  // net
NS_END  // djinterp


#endif  // DJINTERP_NET_SERVER_HPP
