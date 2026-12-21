/*******************************************************************************
* djinterp [net]                                               net_tests_url.cpp
*
* Tests of net/net_url.hpp, the C++ layer over net/net_url.h.
*   Values are checked against the C foundation, whose own suite checks them
* against RFC 3986. What is new in C++ is ownership, so that is checked
* directly: every view a url hands out must point into its own text, after
* copies and moves of a short text, held in a string's inline buffer, and of
* a long one, held on the heap. Texts over 256 bytes take the producers'
* second-call path.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/net_tests_url.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./net_tests.hpp"  // corresponding header
// std
#include <cstddef>     // std::size_t
#include <functional>  // std::less
#include <string>      // std::string
// djinterp
#include "../../../../../inc/djinterp/modules/net/cpp/net_url.hpp"  // the layer under test
#if (D_MOVE_ENABLED == 1)
    // std
    #include <utility>  // std::move
#endif  // D_MOVE_ENABLED


NS_DJINTERP
NS_TESTING

namespace net = ::djinterp::net;

NS_INTERNAL

    /**
     * @brief Whether a view holds exactly a string's characters.
     *
     * @param[in] _view  the view.
     * @param[in] _text  the string.
     * @return true when it does.
     */
    static
    bool
    same(
        net::DUrl::view_type _view,
        const std::string&   _text
    )
    {
        return ( (_view.size() == _text.size()) &&
                 ( (_text.empty()) ||
                   (_text.compare(0u,
                                  _text.size(),
                                  _view.data(),
                                  _view.size()) == 0) ) );
    }

    /**
     * @brief Whether every present view of a url lies inside its own text;
     *        absent views point nowhere.
     *
     * @param[in] _url  the url.
     * @return true when every one does.
     */
    static
    bool
    owns(
        const net::DUrl& _url
    )
    {
        const std::less<const char*> before;
        const char* const            begin = _url.str().data();
        const char* const            end   = begin + _url.str().size();
        const net::DUrl::view_type    views[] =
        {
            _url.scheme(),
            _url.userinfo(),
            _url.host(),
            _url.port_text(),
            _url.path(),
            _url.query(),
            _url.fragment()
        };

        // each view, bounded by the url's text
        for (std::size_t i = 0u; i < sizeof(views) / sizeof(views[0]); ++i)
        {
            const net::DUrl::view_type& view = views[i];

            // a present view outside the text
            if ( (view.data() != D_NULLPTR) &&
                 ( (before(view.data(),
                           begin)) ||
                   (before(end,
                           view.data() + view.size())) ) )
            {
                return false;
            }
        }

        return true;
    }

    /**
     * @brief Whether a url holds a text, owns its views, and has the query "q"
     *        and the fragment "f" every ownership text ends with.
     *
     * @param[in] _url   the url.
     * @param[in] _text  the text.
     * @return true when all three hold.
     */
    static
    bool
    intact(
        const net::DUrl&   _url,
        const std::string& _text
    )
    {
        return ( (_url.str() == _text)  &&
                 (owns(_url))           &&
                 (same(_url.query(),
                       "q"))            &&
                 (same(_url.fragment(),
                       "f")) );
    }

NS_END  // internal

/*
tests_net_url_vocabulary
  Tests the following:
  - enumerators equal their C counterparts, converted either way
  - error names are the C foundation's
  - url_error_to_net is d_net_url_error_to_net, error for error
*/
bool
tests_net_url_vocabulary()
{
    bool mapped = true;
    bool result = true;

    // each error through the C++ face and the C one
    for (int i = 0;
         i <= static_cast<int>(D_NET_URL_ERROR_BUFFER_TOO_SMALL);
         ++i)
    {
        const ::dj_net_url_error error = static_cast< ::dj_net_url_error>(i);

        mapped = ( (mapped) &&
                   (net::to_c(net::url_error_to_net(net::from_c(error))) ==
                    ::d_net_url_error_to_net(error)) );
    }

    result = D_TESTS_NET_CHECK(
                 ( (net::to_c(net::DUrlError::buffer_too_small) ==
                    D_NET_URL_ERROR_BUFFER_TOO_SMALL)  &&
                   (net::from_c(D_NET_URL_ERROR_PORT) ==
                    net::DUrlError::port)              &&
                   (net::to_c(net::DUrlHost::ipv_future) ==
                    D_NET_URL_HOST_IPVFUTURE)          &&
                   (net::from_c(D_NET_URL_HOST_IPV4) ==
                    net::DUrlHost::ipv4)               &&
                   (net::from_c(D_NET_URL_PART_SEGMENT) ==
                    net::DUrlPart::segment) ),
                 "url enumerators equal their C counterparts") && result;
    result = D_TESTS_NET_CHECK(
                 std::string(net::url_error_name(net::DUrlError::percent)) ==
                 ::d_net_url_error_name(D_NET_URL_ERROR_PERCENT),
                 "error names are the C foundation's") && result;
    result = D_TESTS_NET_CHECK(mapped,
                               "errors map onto DIoError as onto dj_net_error")
             && result;

    return result;
}

/*
tests_net_url_parse
  Tests the following:
  - a parsed url's components, as views into its own text
  - presence, host kind, effective port, and TLS
  - a refusal's error and position, with the empty reference as its url
*/
bool
tests_net_url_parse()
{
    const net::DUrlResult full = net::DUrl::parse(
                                     "https://user@Example.COM/a/b?q#f");
    const net::DUrlResult bad  = net::DUrl::parse("http://h:99999/");
    const net::DUrl&      parsed = full.value;
    bool                  result = true;

    result =
        D_TESTS_NET_CHECK(( (full.ok())                      &&
                            (internal::same(parsed.scheme(),
                                            "https"))        &&
                            (internal::same(parsed.userinfo(),
                                            "user"))         &&
                            (internal::same(parsed.host(),
                                            "Example.COM"))  &&
                            (internal::same(parsed.path(),
                                            "/a/b"))         &&
                            (internal::owns(parsed)) ),
                          "a url's components are views into its own text")   &&
             result;
    result =
        D_TESTS_NET_CHECK(( (parsed.has_userinfo())            &&
                            (!parsed.has_port())               &&
                            (parsed.effective_port() == 443u)  &&
                            (parsed.is_tls())                  &&
                            (parsed.is_absolute())             &&
                            (parsed.host_kind() == net::DUrlHost::name) ),
                          "presence, kind, effective port, and TLS") && result;
    result =
        D_TESTS_NET_CHECK(( (!bad.ok())                          &&
                            (bad.error == net::DUrlError::port)  &&
                            (bad.position == 9u)                 &&
                            (bad.value.str().empty())            &&
                            (bad.value.path().empty()) ),
                          "a refusal says why and where, with an empty url")  &&
             result;

    return result;
}

/*
tests_net_url_ownership
  Tests the following:
  - copy construction and assignment and swap, of a short text and of a
    heap-sized one, rebase every view onto the new url's own text; from
    C++11, so do move construction and assignment
  - a copy outlives its source
  - a url swapped with the empty reference, or from C++11 moved from, is the
    empty reference; self-assignment changes nothing
*/
bool
tests_net_url_ownership()
{
    const std::string texts[] =
    {
        "http://h/p?q#f",
        "http://example.com/" + std::string(300u,
                                            'a') + "?q#f"
    };
    bool result = true;

    // an inline-buffer text, then a heap one
    for (std::size_t i = 0u; i < sizeof(texts) / sizeof(texts[0]); ++i)
    {
        const std::string& text = texts[i];
        net::DUrl          copied;
        net::DUrl          taken;

        // the source dies before its copies are read
        {
            net::DUrl source = net::DUrl::parse(text).value;

            copied = source;
            taken.swap(source);

            result = D_TESTS_NET_CHECK(
                         ( (source.str().empty()) &&
                           (internal::owns(source)) ),
                         "a url swapped with the empty reference is it") &&
                     result;
        }

        net::DUrl        duplicate(copied);
        const net::DUrl& alias = duplicate;

        duplicate = alias;

        result =
            D_TESTS_NET_CHECK(( (internal::intact(copied,
                                                  text))  &&
                                (internal::intact(taken,
                                                  text))  &&
                                (internal::intact(duplicate,
                                                  text)) ),
                              "copies and swaps own their views") && result;

#if (D_MOVE_ENABLED == 1)
        net::DUrl moved;

        // the source dies before the move's result is read
        {
            net::DUrl source = net::DUrl::parse(text).value;

            moved = std::move(source);

            result =
                D_TESTS_NET_CHECK(( (source.str().empty()) &&
                                    (internal::owns(source)) ),
                                  "a moved-from url is the empty reference") &&
                     result;
        }

        net::DUrl  constructed(std::move(moved));
        net::DUrl& self = constructed;

        constructed = std::move(self);

        result = D_TESTS_NET_CHECK(( (internal::intact(constructed,
                                                       text)) &&
                                     (moved.str().empty()) ),
                                   "moves own their views") && result;
#endif  // D_MOVE_ENABLED
    }

    return result;
}

/*
tests_net_url_resolution
  Tests the following:
  - resolution against a base, including a target over 256 bytes
  - a relative base is refused
  - a normal form, parsed as a url of its own
*/
bool
tests_net_url_resolution()
{
    const std::string     tail    = std::string(300u,
                                                'x');
    const net::DUrl        base   = net::DUrl::parse(
                                        "http://a/b/c/d;p?q").value;
    const net::DUrlResult near    =
        base.resolve(net::DUrl::parse("../g").value);
    const net::DUrlResult far     = base.resolve(net::DUrl::parse("g/../../" +
                                                                  tail).value);
    const net::DUrlResult refused = net::DUrl::parse("g").value.resolve(base);
    const net::DUrlResult normal  = net::DUrl::parse(
                                        "HTTP://Example.COM:80/%7Ea/./b")
                                        .value.normalized();
    bool                  result  = true;

    result = D_TESTS_NET_CHECK(( (near.ok())                           &&
                                 (near.value.str() == "http://a/b/g")  &&
                                 (internal::owns(near.value))          &&
                                 (far.ok())                            &&
                                 (far.value.str() == "http://a/b/" + tail) ),
                               "targets resolve, at any length") && result;
    result = D_TESTS_NET_CHECK(( (!refused.ok()) &&
                                 (refused.error == net::DUrlError::base) ),
                               "a relative base is refused") && result;
    result =
        D_TESTS_NET_CHECK(( (normal.ok()) &&
                            (normal.value.str() == "http://example.com/~a/b") ),
                          "a normal form is a url of its own") && result;

    return result;
}

/*
tests_net_url_encoding
  Tests the following:
  - each part encodes what it must, including output over 256 bytes
  - decoding reverses encoding, keeps interior NULs, and refuses a
    malformed escape
*/
bool
tests_net_url_encoding()
{
    const std::string          raw     = "a b/c?d#e%f";
    const std::string          spaces(300u,
                                      ' ');
    const net::DUrlTextResult nul      = net::url_decode("x%00y");
    const net::DUrlTextResult bad      = net::url_decode("%zz");
    const std::string          encoded = net::url_encode(
                                             spaces,
                                             net::DUrlPart::component);
    bool                       result  = true;

    result = D_TESTS_NET_CHECK(( (net::url_encode(raw,
                                                  net::DUrlPart::component) ==
                                  "a%20b%2Fc%3Fd%23e%25f")  &&
                                 (net::url_encode(raw,
                                                  net::DUrlPart::path) ==
                                  "a%20b/c%3Fd%23e%25f")    &&
                                 (encoded.size() == 900u) ),
                               "each part encodes what it must") && result;
    result = D_TESTS_NET_CHECK(
                 ( (net::url_decode(encoded).text == spaces)  &&
                   (nul.ok())                                 &&
                   (nul.text == std::string("x\0y",
                                            3u))              &&
                   (!bad.ok())                                &&
                   (bad.error == net::DUrlError::percent)     &&
                   (bad.text.empty()) ),
                 "decoding reverses, keeps NULs, refuses bad escapes") &&
             result;

    return result;
}

/*
tests_net_url_endpoints
  Tests the following:
  - a URL's endpoint, by its scheme's default port or its own, with an
    IPv6 zone decoded
  - a URL naming no host is refused, and the output left untouched
  - default ports and TLS schemes
*/
bool
tests_net_url_endpoints()
{
    net::DEndpoint web;
    net::DEndpoint zoned;
    net::DEndpoint untouched("keep",
                             7u);
    bool          result = true;

    const net::DUrl secure = net::DUrl::parse("https://example.com/x").value;
    const net::DUrl link   = net::DUrl::parse("http://[fe80::1%25eth0]:8080/")
                                .value;
    const net::DUrl mail   = net::DUrl::parse("mailto:x@example.com").value;

    const net::DIoError::value reached = net::url_endpoint(secure,
                                                           web);
    const net::DIoError::value scoped  = net::url_endpoint(link,
                                                           zoned);
    const net::DIoError::value refused = net::url_endpoint(mail,
                                                           untouched);

    result = D_TESTS_NET_CHECK(( (reached == net::DIoError::none)    &&
                                 (web.host == "example.com")         &&
                                 (web.port == 443u)                  &&
                                 (web.proto == net::DProtocol::tcp)  &&
                                 (scoped == net::DIoError::none)     &&
                                 (zoned.host == "fe80::1%eth0")      &&
                                 (zoned.port == 8080u) ),
                               "URLs reach their endpoints") && result;
    result = D_TESTS_NET_CHECK(
                 ( (refused == net::DIoError::address_invalid)  &&
                   (untouched.host == "keep")                   &&
                   (untouched.port == 7u) ),
                 "a URL naming no host is refused, output untouched") &&
             result;
    result = D_TESTS_NET_CHECK(( (net::url_default_port("HTTPS") == 443u)  &&
                                 (net::url_scheme_is_tls("wss"))           &&
                                 (!net::url_scheme_is_tls("http")) ),
                               "default ports and TLS schemes") && result;

    return result;
}

NS_END  // testing
NS_END  // djinterp
