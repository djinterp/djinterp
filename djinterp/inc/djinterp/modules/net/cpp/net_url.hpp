/*******************************************************************************
* djinterp [net]                                                     net_url.hpp
*
* URLs in C++, over net/net_url.h.
*   An owning url holds its text and the C parse of it; every accessor returns
* a view into that text, so reading a component never allocates. Copies and
* moves rebase the views onto the copy's own text, so no url ever points into
* another. It supplies
*     - the error, host, and part vocabulary as enumerations scoped in
*       structs (decision 3.4), each enumerator defined as its C
*       counterpart                                                        [1]
*     - url, and DUrlResult for parses that may fail                       [2]
*     - parsing, resolution, normalization, percent-encoding, schemes, and
*       endpoints, each a thin call into the C foundation                  [3]
*   C++98 and later; moves arrive with C++11, and below it copies and swap do
* their work. Text the C foundation produces is written first into a buffer
* on the stack, and copied out once; only text longer than that buffer costs
* a second call, at the exact length the first one reported.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/net_url.hpp"
*     net::DUrlResult r = net::DUrl::parse("https://example.com/a?b");
*     if (r.ok())
*         host = r.value.host();  // a view into the url's own text
*   and resolve, the normalizer, the encoders and the endpoint conversion, each
* a thin call into net_url.h.
*
* OPTIONS
* -------
*   Each call's: the base resolve works against, and the part an encoder encodes
* for.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/net_url.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Enumerations
         1.  DUrlError
         2.  DUrlHost
         3.  DUrlPart
    2.  Conversions
2.  THE URL
    -------
    1.  The class
         1.  DUrl
    2.  Results
         1.  DUrlResult
         2.  DUrlTextResult
3.  OPERATIONS
    ----------
    1.  Parsing
    2.  Resolution and normalization
    3.  Percent-encoding
    4.  Schemes and endpoints
4.  SCHEMES, QUERIES AND URL PARTS
    ------------------------------
    1.  Schemes
         1.  DUrlScheme
         2.  to_string(DUrlScheme)
         3.  scheme_from_string
         4.  is_secure
         5.  default_port
    2.  Percent-encoding and queries
         1.  is_unreserved
         2.  percent_encode
         3.  percent_decode
         4.  DQueryParam
         5.  DQueryList
         6.  encode_query
         7.  parse_query
    3.  URL parts
         1.  DUrlParts
         2.  internal::url_text
         3.  split_url
*/

#ifndef DJINTERP_NET_URL_HPP
#define DJINTERP_NET_URL_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "./net_common.hpp"           // DEndpoint, DIoError
#include "../c/net_url.h"             // the C URL API
// re_std
#include "../../../../re_std/cpp/string_view/string_view_typedefs.hpp"  // string_view


NS_DJINTERP
NS_NET

// forward declarations
struct DUrlResult;


//==============================================================================
// 1.  VOCABULARY
//==============================================================================
// the C URL vocabulary under C++ names. Each enumerator is defined as its C
// counterpart, so the two cannot disagree.

// 1.1    Enumerations
//------------------------------------------------------------------------------
// 1.1.1
// DUrlError
//   enum: why a URL was refused, or why an output did not fit. Scoped in a
// struct at every level (decision 3.4): the type is DUrlError::value.
struct DUrlError
{
    enum value
    {
        none             = D_NET_URL_OK,
        invalid_argument = D_NET_URL_ERROR_INVALID_ARGUMENT,
        scheme           = D_NET_URL_ERROR_SCHEME,
        userinfo         = D_NET_URL_ERROR_USERINFO,
        host             = D_NET_URL_ERROR_HOST,
        ip_literal       = D_NET_URL_ERROR_IP_LITERAL,
        port             = D_NET_URL_ERROR_PORT,
        path             = D_NET_URL_ERROR_PATH,
        query            = D_NET_URL_ERROR_QUERY,
        fragment         = D_NET_URL_ERROR_FRAGMENT,
        percent          = D_NET_URL_ERROR_PERCENT,
        base             = D_NET_URL_ERROR_BASE,
        buffer_too_small = D_NET_URL_ERROR_BUFFER_TOO_SMALL
    };
};

// 1.1.2
// DUrlHost
//   enum: what kind of host a URL's authority names; the type is
// DUrlHost::value.
struct DUrlHost
{
    enum value
    {
        none       = D_NET_URL_HOST_NONE,
        name       = D_NET_URL_HOST_NAME,
        ipv4       = D_NET_URL_HOST_IPV4,
        ipv6       = D_NET_URL_HOST_IPV6,
        ipv_future = D_NET_URL_HOST_IPVFUTURE
    };
};

// 1.1.3
// DUrlPart
//   enum: the component a percent-encoding is for; the type is
// DUrlPart::value.
struct DUrlPart
{
    enum value
    {
        userinfo  = D_NET_URL_PART_USERINFO,
        host      = D_NET_URL_PART_HOST,
        path      = D_NET_URL_PART_PATH,
        segment   = D_NET_URL_PART_SEGMENT,
        query     = D_NET_URL_PART_QUERY,
        fragment  = D_NET_URL_PART_FRAGMENT,
        component = D_NET_URL_PART_COMPONENT
    };
};

// 1.2    Conversions
//------------------------------------------------------------------------------
// to_c / from_c - the same values under the other language's names; the
// enumerators are defined as each other, so these are casts
/**
 * @brief A URL error under its C name.
 *
 * @param[in] _error  the error.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
dj_net_url_error
to_c(
    DUrlError::value _error
) D_NOEXCEPT
{
    return static_cast<dj_net_url_error>(_error);
}

/**
 * @brief A C URL error under its C++ name.
 *
 * @param[in] _error  the error.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
DUrlError::value
from_c(
    dj_net_url_error _error
) D_NOEXCEPT
{
    return static_cast<DUrlError::value>(_error);
}

/**
 * @brief A host kind under its C name.
 *
 * @param[in] _host  the kind.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
dj_net_url_host
to_c(
    DUrlHost::value _host
) D_NOEXCEPT
{
    return static_cast<dj_net_url_host>(_host);
}

/**
 * @brief A C host kind under its C++ name.
 *
 * @param[in] _host  the kind.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
DUrlHost::value
from_c(
    dj_net_url_host _host
) D_NOEXCEPT
{
    return static_cast<DUrlHost::value>(_host);
}

/**
 * @brief A URL part under its C name.
 *
 * @param[in] _part  the part.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
dj_net_url_part
to_c(
    DUrlPart::value _part
) D_NOEXCEPT
{
    return static_cast<dj_net_url_part>(_part);
}

/**
 * @brief A C URL part under its C++ name.
 *
 * @param[in] _part  the part.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
DUrlPart::value
from_c(
    dj_net_url_part _part
) D_NOEXCEPT
{
    return static_cast<DUrlPart::value>(_part);
}

/**
 * @brief A short phrase for an error, for messages.
 *
 * @param[in] _error  the error.
 * @return the phrase; never NULL.
 */
D_NODISCARD inline
const char*
url_error_name(
    DUrlError::value _error
) D_NOEXCEPT
{
    return ::d_net_url_error_name(to_c(_error));
}

/**
 * @brief The DIoError an error maps to, by the rules net.h gives with
 *        dj_net_error.
 *
 * @param[in] _error  the error.
 * @return the DIoError.
 */
D_NODISCARD inline
DIoError::value
url_error_to_net(
    DUrlError::value _error
) D_NOEXCEPT
{
    return from_c(::d_net_url_error_to_net(to_c(_error)));
}

NS_INTERNAL

    /**
     * @brief A C view of a string's characters.
     *
     * @param[in] _text  the string.
     * @return the view, valid while `_text` is unchanged.
     */
    D_NODISCARD inline
    ::dj_pack_text
    url_pack(
        const std::string& _text
    ) D_NOEXCEPT
    {
        const ::dj_pack_text text = { _text.data(),
                                     _text.size() };

        return text;
    }

    /**
     * @brief A C++ view of a C view.
     *
     * @param[in] _text  the C view.
     * @return the view; an empty one for an absent part.
     */
    D_NODISCARD inline
    ::re_std::string_view
    url_view(
        ::dj_pack_text _text
    ) D_NOEXCEPT
    {
        return (_text.data) ? ::re_std::string_view(_text.data,
                                                    _text.length)
                            : ::re_std::string_view();
    }

    /**
     * @brief A view moved from one copy of a text to another, at the same
     *        offset.
     *
     * @param[in] _view  the view, into the copy at `_from`.
     * @param[in] _from  that copy's first character.
     * @param[in] _to    the other copy's first character.
     * @return the view into the copy at `_to`; an absent part points nowhere in
     *         either.
     */
    D_NODISCARD inline
    ::dj_pack_text
    url_rebased(
        ::dj_pack_text _view,
        const char*    _from,
        const char*    _to
    ) D_NOEXCEPT
    {
        const ::dj_pack_text moved = { (_view.data) ? _to + (_view.data - _from)
                                                   : D_NULLPTR,
                                      _view.length };

        return moved;
    }

    /**
     * @brief Runs one of the C text producers into a string: a stack buffer
     *        first, then one of the length it reported.
     *
     * @param[out] _out      takes the text.
     * @param[in]  _produce  the producer: (buffer, capacity, length) to a
     *                       dj_net_url_error.
     * @return DUrlError::none, or the producer's error.
     */
    template<typename Producer>
    D_NODISCARD
    DUrlError::value
    url_produce(
        std::string& _out,
        Producer     _produce
    )
    {
        std::size_t length = 0u;

        // most URLs fit here, costing one copy and no second call
        char local[256] = {};

        dj_net_url_error found = _produce(local,
                                          sizeof(local),
                                          &length);

        // it fit
        if (found == D_NET_URL_OK)
        {
            _out.assign(local,
                        length);

            return DUrlError::none;
        }

        // an error other than size is final
        if (found != D_NET_URL_ERROR_BUFFER_TOO_SMALL)
        {
            return from_c(found);
        }

        std::string text(length + 1u,
                         '\0');

        found = _produce(&text[0],
                         text.size(),
                         &length);

        // the reported length suffices, by the C contract
        if (found == D_NET_URL_OK)
        {
            text.resize(length);
            _out.swap(text);
        }

        return from_c(found);
    }

    // DUrlResolver
    //   struct: url_produce's producer for d_net_url_resolve, over a base and a
    // reference.
    struct DUrlResolver
    {
        /**
         * @brief Makes the producer for d_net_url_resolve over a base and a
         *        reference.
         *
         * @param[in] _base       the base, borrowed.
         * @param[in] _reference  the reference, borrowed.
         */
        DUrlResolver(
            const ::dj_net_url* _base,
            const ::dj_net_url* _reference
        )
            : base(_base),
              reference(_reference)
        {}

        /**
         * @brief Resolves the reference against the base into a buffer.
         *
         * @param[out] _buffer    receives the text and its terminator.
         * @param[in]  _capacity  the buffer's capacity, in bytes.
         * @param[out] _length    receives the length the text needs, without
         *                        the terminator.
         * @return the C call's error: D_NET_URL_OK when the text fit;
         *         BUFFER_TOO_SMALL, the length set, when it did not.
         */
        dj_net_url_error operator()(
            char*        _buffer,
            std::size_t  _capacity,
            std::size_t* _length
        ) const
        {
            return ::d_net_url_resolve(base,
                                       reference,
                                       _buffer,
                                       _capacity,
                                       _length);
        }

        const ::dj_net_url* base;
        const ::dj_net_url* reference;
    };

    // DUrlNormalizer
    //   struct: url_produce's producer for d_net_url_normalize, over a URL's
    // parts.
    struct DUrlNormalizer
    {
        /**
         * @brief Makes the producer for d_net_url_normalize over a URL's parse.
         *
         * @param[in] _parts  the parse, borrowed.
         */
        explicit
        DUrlNormalizer(
            const ::dj_net_url* _parts
        )
            : parts(_parts)
        {}

        /**
         * @brief Normalizes the URL into a buffer.
         *
         * @param[out] _buffer    receives the text and its terminator.
         * @param[in]  _capacity  the buffer's capacity, in bytes.
         * @param[out] _length    receives the length the text needs, without
         *                        the terminator.
         * @return the C call's error: D_NET_URL_OK when the text fit;
         *         BUFFER_TOO_SMALL, the length set, when it did not.
         */
        dj_net_url_error operator()(
            char*        _buffer,
            std::size_t  _capacity,
            std::size_t* _length
        ) const
        {
            return ::d_net_url_normalize(parts,
                                         _buffer,
                                         _capacity,
                                         _length);
        }

        const ::dj_net_url* parts;
    };

    // DUrlEncoder
    //   struct: url_produce's producer for d_net_url_encode, over raw text and
    // the part it is for.
    struct DUrlEncoder
    {
        /**
         * @brief Makes the producer for d_net_url_encode over raw bytes and a
         *        part.
         *
         * @param[in] _raw   the raw bytes, borrowed.
         * @param[in] _part  the part they are encoded for.
         */
        DUrlEncoder(
            ::dj_pack_text  _raw,
            dj_net_url_part _part
        )
            : raw(_raw),
              part(_part)
        {}

        /**
         * @brief Encodes the bytes for the part into a buffer.
         *
         * @param[out] _buffer    receives the text and its terminator.
         * @param[in]  _capacity  the buffer's capacity, in bytes.
         * @param[out] _length    receives the length the text needs, without
         *                        the terminator.
         * @return the C call's error: D_NET_URL_OK when the text fit;
         *         BUFFER_TOO_SMALL, the length set, when it did not.
         */
        dj_net_url_error operator()(
            char*        _buffer,
            std::size_t  _capacity,
            std::size_t* _length
        ) const
        {
            return ::d_net_url_encode(raw,
                                      part,
                                      _buffer,
                                      _capacity,
                                      _length);
        }

        ::dj_pack_text  raw;
        dj_net_url_part part;
    };

    // DUrlDecoder
    //   struct: url_produce's producer for d_net_url_decode, over encoded text.
    struct DUrlDecoder
    {
        /**
         * @brief Makes the producer for d_net_url_decode over encoded text.
         *
         * @param[in] _text  the text, borrowed.
         */
        explicit
        DUrlDecoder(
            ::dj_pack_text _text
        )
            : text(_text)
        {}

        /**
         * @brief Decodes the text into a buffer.
         *
         * @param[out] _buffer    receives the text and its terminator.
         * @param[in]  _capacity  the buffer's capacity, in bytes.
         * @param[out] _length    receives the length the text needs, without
         *                        the terminator.
         * @return the C call's error: D_NET_URL_OK when the text fit;
         *         BUFFER_TOO_SMALL, the length set, when it did not.
         */
        dj_net_url_error operator()(
            char*        _buffer,
            std::size_t  _capacity,
            std::size_t* _length
        ) const
        {
            return ::d_net_url_decode(text,
                                      _buffer,
                                      _capacity,
                                      _length);
        }

        ::dj_pack_text text;
    };

NS_END  // internal


//==============================================================================
// 2.  THE URL
//==============================================================================
// an owning URI reference, and the results of calls that may refuse one.

// 2.1    The class
//------------------------------------------------------------------------------
// 2.1.1
// DUrl
//   class: an owning URI reference. Its accessors return views into its own
// text, valid until the url is changed or destroyed; copies and moves rebase
// the views onto the new owner's text. A default url is the empty reference.
class DUrl
{
public:
    // view_type
    //   type: a view into the url's own text, as its accessors return.
    typedef ::re_std::string_view view_type;

    /**
     * @brief Makes the empty reference.
     */
    DUrl()
        : m_text(),
          m_parts()
    {
        m_parse();
    }

    /**
     * @brief Copies a url, moving the copy's views onto its own text.
     *
     * @param[in] _other  the url to copy.
     */
    DUrl(
        const DUrl& _other
    )
        : m_text(_other.m_text),
          m_parts(_other.m_parts)
    {
        m_rebase(_other.m_text.data());
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes another url's text and parse, rebased onto this one; the
     *        other becomes the empty reference.
     *
     * @param[in,out] _other  the url to take from.
     */
    DUrl(
        DUrl&& _other
    ) D_NOEXCEPT
        : m_text(),
          m_parts(_other.m_parts)
    {
        const char* const from = _other.m_text.data();

        m_text = static_cast<std::string&&>(_other.m_text);
        m_rebase(from);
        _other.m_clear();
    }
#endif  // D_MOVE_ENABLED

    /**
     * @brief Copies a url into this one. The text is copied first, so a failed
     *        allocation leaves this url as it was.
     *
     * @param[in] _other  the url to copy.
     * @return *this.
     */
    DUrl& operator=(
        const DUrl& _other
    )
    {
        // copied first, so a failed allocation leaves this url as it was
        DUrl copy(_other);

        swap(copy);

        return *this;
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes another url's text and parse, rebased onto this one; the
     *        other becomes the empty reference. Assigning a url to itself
     *        leaves it unchanged.
     *
     * @param[in,out] _other  the url to take from.
     * @return *this.
     */
    DUrl& operator=(
        DUrl&& _other
    ) D_NOEXCEPT
    {
        // assigning a url to itself leaves it unchanged
        if (this != &_other)
        {
            const char* const from = _other.m_text.data();

            m_text  = static_cast<std::string&&>(_other.m_text);
            m_parts = _other.m_parts;
            m_rebase(from);
            _other.m_clear();
        }

        return *this;
    }
#endif  // D_MOVE_ENABLED

    /**
     * @brief Destroys the url; its views go with its text.
     */
    ~DUrl()
    {}

    /**
     * @brief Exchanges two urls' texts and parts.
     *
     * @param[in,out] _other  the url to exchange with.
     * @post each url's views lie in its own text, wherever the exchange put
     *       the characters.
     */
    void swap(
        DUrl& _other
    ) D_NOEXCEPT
    {
        const char* const mine   = m_text.data();
        const char* const theirs = _other.m_text.data();
        const ::dj_net_url parts  = m_parts;

        m_text.swap(_other.m_text);
        m_parts        = _other.m_parts;
        _other.m_parts = parts;

        // each side's views still point where the other's text was
        m_rebase(theirs);
        _other.m_rebase(mine);

        return;
    }

    // the text, whole and by component; absent components are empty views,
    // told from empty present ones by the has_ accessors
    /**
     * @brief The text, whole.
     *
     * @return the text.
     */
    D_NODISCARD
    const std::string& str() const D_NOEXCEPT
    {
        return m_text;
    }

    /**
     * @brief The scheme, without its colon.
     *
     * @return a view of it; empty when it is absent.
     */
    D_NODISCARD
    view_type scheme() const D_NOEXCEPT
    {
        return internal::url_view(m_parts.scheme);
    }

    /**
     * @brief The userinfo, without its "@".
     *
     * @return a view of it; empty when it is absent, which has_userinfo tells
     *         from empty.
     */
    D_NODISCARD
    view_type userinfo() const D_NOEXCEPT
    {
        return internal::url_view(m_parts.userinfo);
    }

    /**
     * @brief The host, an IP literal with its brackets.
     *
     * @return a view of it; empty when there is no authority.
     */
    D_NODISCARD
    view_type host() const D_NOEXCEPT
    {
        return internal::url_view(m_parts.host);
    }

    /**
     * @brief The port as written, without its colon.
     *
     * @return a view of it; empty when it is absent, which has_port tells from
     *         empty.
     */
    D_NODISCARD
    view_type port_text() const D_NOEXCEPT
    {
        return internal::url_view(m_parts.port_text);
    }

    /**
     * @brief The path.
     *
     * @return a view of it; it may be empty.
     */
    D_NODISCARD
    view_type path() const D_NOEXCEPT
    {
        return internal::url_view(m_parts.path);
    }

    /**
     * @brief The query, without its "?".
     *
     * @return a view of it; empty when it is absent, which has_query tells from
     *         empty.
     */
    D_NODISCARD
    view_type query() const D_NOEXCEPT
    {
        return internal::url_view(m_parts.query);
    }

    /**
     * @brief The fragment, without its "#".
     *
     * @return a view of it; empty when it is absent, which has_fragment tells
     *         from empty.
     */
    D_NODISCARD
    view_type fragment() const D_NOEXCEPT
    {
        return internal::url_view(m_parts.fragment);
    }

    // presence, kind, and port
    /**
     * @brief Whether the url has an authority, after "//".
     *
     * @return true when it does.
     */
    D_NODISCARD
    bool has_authority() const D_NOEXCEPT
    {
        return m_parts.has_authority;
    }

    /**
     * @brief Whether the url has userinfo, even empty.
     *
     * @return true when it does.
     */
    D_NODISCARD
    bool has_userinfo() const D_NOEXCEPT
    {
        return m_parts.has_userinfo;
    }

    /**
     * @brief Whether the url has a port, even empty.
     *
     * @return true when it does.
     */
    D_NODISCARD
    bool has_port() const D_NOEXCEPT
    {
        return m_parts.has_port;
    }

    /**
     * @brief Whether the url has a query, even empty.
     *
     * @return true when it does.
     */
    D_NODISCARD
    bool has_query() const D_NOEXCEPT
    {
        return m_parts.has_query;
    }

    /**
     * @brief Whether the url has a fragment, even empty.
     *
     * @return true when it does.
     */
    D_NODISCARD
    bool has_fragment() const D_NOEXCEPT
    {
        return m_parts.has_fragment;
    }

    /**
     * @brief Whether the url is absolute: it has a scheme.
     *
     * @return true when it does.
     */
    D_NODISCARD
    bool is_absolute() const D_NOEXCEPT
    {
        return ::d_net_url_is_absolute(&m_parts);
    }

    /**
     * @brief The kind of the url's host.
     *
     * @return the kind; none without one.
     */
    D_NODISCARD
    DUrlHost::value host_kind() const D_NOEXCEPT
    {
        return from_c(m_parts.host_kind);
    }

    /**
     * @brief The explicit port.
     *
     * @return the port; 0 when there is none.
     */
    D_NODISCARD
    DPortType port() const D_NOEXCEPT
    {
        return m_parts.port;
    }

    /**
     * @brief The port the url names, or else its scheme's default.
     *
     * @return the port; 0 for a scheme with no default.
     */
    D_NODISCARD
    DPortType effective_port() const D_NOEXCEPT
    {
        return ( (m_parts.has_port) &&
                 (m_parts.port_text.length > 0u) )
                   ? m_parts.port
                   : ::d_net_url_default_port(m_parts.scheme);
    }

    /**
     * @brief Whether the scheme begins with TLS.
     *
     * @return true for https, wss, ftps, smtps, imaps, pop3s and ldaps.
     */
    D_NODISCARD
    bool is_tls() const D_NOEXCEPT
    {
        return ::d_net_url_scheme_is_tls(m_parts.scheme);
    }

    /**
     * @brief The C parse, for calls into the C foundation.
     *
     * @return the parse, its views into this url's text.
     */
    D_NODISCARD
    const ::dj_net_url& c_url() const D_NOEXCEPT
    {
        return m_parts;
    }

    /**
     * @brief Parses a URI reference into a url that owns its text.
     *
     * @param[in] _text  the reference, moved into the url.
     * @return the url; or the error and the offset of the first character
     *         refused, with the empty reference as the url.
     */
    D_NODISCARD static
    DUrlResult parse(
        std::string _text
    );

    /**
     * @brief Resolves a reference against this url (RFC 3986, 5.2).
     *
     * @param[in] _reference  the reference to resolve.
     * @return the target; or DUrlError::base when this url is relative.
     */
    D_NODISCARD
    DUrlResult resolve(
        const DUrl& _reference
    ) const;

    /**
     * @brief This url's normal form, for comparison (RFC 3986, 6.2).
     *
     * @return the normalized url.
     */
    D_NODISCARD
    DUrlResult normalized() const;

private:
    /**
     * @brief Parses the text in place; used only on text known to parse.
     */
    void m_parse() D_NOEXCEPT
    {
        (void)::d_net_url_parse(internal::url_pack(m_text),
                                &m_parts,
                                D_NULLPTR);

        return;
    }

    /**
     * @brief Becomes the empty reference.
     */
    void m_clear() D_NOEXCEPT
    {
        m_text.clear();
        m_parse();

        return;
    }

    /**
     * @brief Moves every view from a copy of the text onto this url's own text,
     *        at the same offsets.
     *
     * @param[in] _from  that copy's first character.
     */
    void m_rebase(
        const char* _from
    ) D_NOEXCEPT
    {
        const char* const to = m_text.data();

        // a view member of the C parse; the alias keeps "::dj_pack_text" and
        // "::dj_net_url" from reading as one qualified name
        typedef ::dj_pack_text dj_net_url::* view_member;

        // every view the C parse holds
        const view_member VIEWS[] =
        {
            &::dj_net_url::text,
            &::dj_net_url::scheme,
            &::dj_net_url::userinfo,
            &::dj_net_url::host,
            &::dj_net_url::port_text,
            &::dj_net_url::path,
            &::dj_net_url::query,
            &::dj_net_url::fragment
        };

        // each view, at the same offset in this url's text
        for (std::size_t i = 0u; i < sizeof(VIEWS) / sizeof(VIEWS[0]); ++i)
        {
            m_parts.*VIEWS[i] = internal::url_rebased(m_parts.*VIEWS[i],
                                                      _from,
                                                      to);
        }

        return;
    }

    std::string  m_text;
    ::dj_net_url m_parts;
};

// 2.2    Results
//------------------------------------------------------------------------------
// 2.2.1
// DUrlResult
//   struct: a url, or why none could be made: the error, and the offset of
// the first character refused. On failure the url is the empty reference.
struct DUrlResult
{
    /**
     * @brief Makes an empty result: the empty reference, no error, position 0.
     */
    DUrlResult()
        : value(),
          error(DUrlError::none),
          position(0u)
    {}

    /**
     * @brief Whether the call succeeded.
     *
     * @return true when the error is none.
     */
    D_NODISCARD
    bool ok() const D_NOEXCEPT
    {
        return (error == DUrlError::none);
    }

    DUrl             value;
    DUrlError::value error;
    std::size_t      position;
};

// 2.2.2
// DUrlTextResult
//   struct: text a call produced, or why it refused its input.
struct DUrlTextResult
{
    /**
     * @brief Makes an empty result: no text, no error.
     */
    DUrlTextResult()
        : text(),
          error(DUrlError::none)
    {}

    /**
     * @brief Whether the call succeeded.
     *
     * @return true when the error is none.
     */
    D_NODISCARD
    bool ok() const D_NOEXCEPT
    {
        return (error == DUrlError::none);
    }

    std::string      text;
    DUrlError::value error;
};


//==============================================================================
// 3.  OPERATIONS
//==============================================================================
// each a thin call into the C foundation.

// 3.1    Parsing
//------------------------------------------------------------------------------
// DUrl::parse - the text moved into the url, and parsed where it now lives
/**
 * @brief Moves the text into a url, and parses it where it now lives.
 *
 * @param[in] _text  the text.
 * @return the url, or the error that refused the text.
 */
inline
DUrlResult
DUrl::parse(
    std::string _text
)
{
    DUrlResult  result;
    std::size_t at = 0u;

    result.value.m_text.swap(_text);

    const dj_net_url_error found =
        ::d_net_url_parse(internal::url_pack(result.value.m_text),
                          &result.value.m_parts,
                          &at);

    // a refused text leaves the empty reference, and says why and where
    if (found != D_NET_URL_OK)
    {
        result.value.m_clear();
        result.error    = from_c(found);
        result.position = at;
    }

    return result;
}

// 3.2    Resolution and normalization
//------------------------------------------------------------------------------
// DUrl::resolve - the target's text produced by the C resolver, then parsed
// as a url of its own
/**
 * @brief Resolves a reference against this url, as the C resolver does, and
 *        parses the target.
 *
 * @param[in] _reference  the reference.
 * @return the target, or the error that stopped the resolution.
 */
inline
DUrlResult
DUrl::resolve(
    const DUrl& _reference
) const
{
    const ::dj_net_url* const base      = &m_parts;
    const ::dj_net_url* const reference = &_reference.m_parts;
    DUrlResult                result;
    std::string               text;

    result.error = internal::url_produce(text,
                                         internal::DUrlResolver(base,
                                                                reference));

    // the target parses, since the resolver writes only valid references
    if (result.error == DUrlError::none)
    {
        result = DUrl::parse(text);
    }

    return result;
}

// DUrl::normalized - the normal form's text, then parsed as a url
inline
DUrlResult
DUrl::normalized() const
{
    const ::dj_net_url* const parts = &m_parts;
    DUrlResult                result;
    std::string               text;

    result.error = internal::url_produce(text,
                                         internal::DUrlNormalizer(parts));

    // the normal form of a valid reference is valid
    if (result.error == DUrlError::none)
    {
        result = DUrl::parse(text);
    }

    return result;
}

// 3.3    Percent-encoding
//------------------------------------------------------------------------------
/**
 * @brief Raw bytes encoded for a component.
 *
 * @param[in] _raw   the raw bytes.
 * @param[in] _part  the component; any DUrlPart is a valid one.
 * @return the encoded text. Only the buffer's size can intervene, and never
 *         fatally.
 */
D_NODISCARD inline
std::string
url_encode(
    const std::string& _raw,
    DUrlPart::value    _part
)
{
    const ::dj_pack_text  raw  = internal::url_pack(_raw);
    const dj_net_url_part part = to_c(_part);
    std::string           text;

    (void)internal::url_produce(text,
                                internal::DUrlEncoder(raw,
                                                      part));

    return text;
}

/**
 * @brief Decodes percent escapes; everything else is copied as it is.
 *
 * @param[in] _text  the encoded text.
 * @return the decoded bytes, which may hold NULs; or DUrlError::percent
 *         for a malformed escape, with no text.
 */
D_NODISCARD inline
DUrlTextResult
url_decode(
    const std::string& _text
)
{
    const ::dj_pack_text text = internal::url_pack(_text);
    DUrlTextResult       result;

    result.error = internal::url_produce(result.text,
                                         internal::DUrlDecoder(text));

    return result;
}

// 3.4    Schemes and endpoints
//------------------------------------------------------------------------------
/**
 * @brief The default port of a scheme, by net_url.h's table.
 *
 * @param[in] _scheme  the scheme, compared without case.
 * @return the port; 0 for a scheme it does not know.
 */
D_NODISCARD inline
DPortType
url_default_port(
    const std::string& _scheme
) D_NOEXCEPT
{
    return ::d_net_url_default_port(internal::url_pack(_scheme));
}

/**
 * @brief Whether a scheme runs over TLS, by net_url.h's table.
 *
 * @param[in] _scheme  the scheme, compared without case.
 * @return true when it does.
 */
D_NODISCARD inline
bool
url_scheme_is_tls(
    const std::string& _scheme
) D_NOEXCEPT
{
    return ::d_net_url_scheme_is_tls(internal::url_pack(_scheme));
}

/**
 * @brief The TCP endpoint a URL names: its host, and its explicit port or
 *        its scheme's default.
 *
 * @param[in]  _url  the URL.
 * @param[out] _out  receives the endpoint; untouched on failure.
 * @return DIoError::none, or DIoError::address_invalid when the URL names
 *         no reachable host: no authority or host, an IPvFuture address, a
 *         non-ASCII name, or no port.
 */
D_NODISCARD inline
DIoError::value
url_endpoint(
    const DUrl& _url,
    DEndpoint&  _out
)
{
    ::dj_net_endpoint record = ::dj_net_endpoint();

    const DIoError::value found = from_c(::d_net_url_endpoint(&_url.c_url(),
                                                              &record));

    // only a found endpoint is copied out
    if (found == DIoError::none)
    {
        _out = from_c(record);
    }

    return found;
}


//==============================================================================
// 4.  SCHEMES, QUERIES AND URL PARTS
//==============================================================================
// schemes by name, percent-encoding and query strings over std::string, and
// an absolute URL split into its parts.

// 4.1    Schemes
//------------------------------------------------------------------------------
// 4.1.1
// DUrlScheme
//   enum: the URI schemes this vocabulary recognizes. `unknown` is the zero
// value for an unrecognized or absent scheme.
struct DUrlScheme
{
    enum value
    {
        unknown = 0,
        http,
        https,
        ws,
        wss,
        ftp,
        ftps,
        file,
        data
    };
};

// 4.1.2
/**
 * @brief A scheme's lowercase token.
 *
 * @param[in] _scheme  the scheme.
 * @return the token, such as "https"; "" when it is unknown.
 */
D_NODISCARD inline D_CONSTEXPR_CPP14
const char*
to_string(
    DUrlScheme::value _scheme
)
{
    switch (_scheme)
    {
        case DUrlScheme::http:  return "http";
        case DUrlScheme::https: return "https";
        case DUrlScheme::ws:    return "ws";
        case DUrlScheme::wss:   return "wss";
        case DUrlScheme::ftp:   return "ftp";
        case DUrlScheme::ftps:  return "ftps";
        case DUrlScheme::file:  return "file";
        case DUrlScheme::data:  return "data";
        case DUrlScheme::unknown: return "";
    }

    return "";
}

// 4.1.3
/**
 * @brief Maps a scheme token, compared without case, to a DUrlScheme.
 *
 * @param[in] _scheme  the token.
 * @return the scheme; DUrlScheme::unknown when it names none.
 */
D_NODISCARD inline
DUrlScheme::value
scheme_from_string(
    const std::string& _scheme
)
{
    static const struct
    {
        const char*       token;
        DUrlScheme::value scheme;
    } schemes[] =
    {
        { "http",  DUrlScheme::http  },
        { "https", DUrlScheme::https },
        { "ws",    DUrlScheme::ws    },
        { "wss",   DUrlScheme::wss   },
        { "ftp",   DUrlScheme::ftp   },
        { "ftps",  DUrlScheme::ftps  },
        { "file",  DUrlScheme::file  },
        { "data",  DUrlScheme::data  }
    };
    const ::dj_pack_text scheme = { _scheme.data(),
                                   _scheme.size() };

    // the first token that matches names the scheme
    for (std::size_t i = 0; i < (sizeof(schemes) / sizeof(schemes[0])); ++i)
    {
        if (::d_net_ascii_ieq_cstr(scheme,
                                   schemes[i].token))
        {
            return schemes[i].scheme;
        }
    }

    return DUrlScheme::unknown;
}

// 4.1.4
/**
 * @brief Whether a scheme implies transport security, TLS.
 *
 * @param[in] _scheme  the scheme.
 * @return true for https, wss and ftps.
 */
D_NODISCARD inline D_CONSTEXPR_CPP14
bool
is_secure(
    DUrlScheme::value _scheme
)
{
    return ( (_scheme == DUrlScheme::https)  ||
             (_scheme == DUrlScheme::wss)    ||
             (_scheme == DUrlScheme::ftps) );
}

// 4.1.5
/**
 * @brief A scheme's well-known default port.
 *
 * @param[in] _scheme  the scheme.
 * @return the port; 0 for a scheme with no network port, such as file and data,
 *         and for unknown.
 */
D_NODISCARD inline D_CONSTEXPR_CPP14
DPortType
default_port(
    DUrlScheme::value _scheme
)
{
    switch (_scheme)
    {
        case DUrlScheme::http:  return 80;
        case DUrlScheme::https: return 443;
        case DUrlScheme::ws:    return 80;
        case DUrlScheme::wss:   return 443;
        case DUrlScheme::ftp:   return 21;
        case DUrlScheme::ftps:  return 990;
        case DUrlScheme::file:  return 0;
        case DUrlScheme::data:  return 0;
        case DUrlScheme::unknown: return 0;
    }

    return 0;
}

// 4.2    Percent-encoding and queries
//------------------------------------------------------------------------------
// 4.2.1
/**
 * @brief Whether a byte is an RFC 3986 unreserved character, ALPHA, DIGIT, "-",
 *        ".", "_" or "~", and so never percent-encoded.
 *
 * @param[in] _c  the byte.
 * @return true when it is.
 */
D_NODISCARD inline D_CONSTEXPR
bool
is_unreserved(
    char _c
)
{
    return ( ( (_c >= 'A') &&
               (_c <= 'Z') )  ||
             ( (_c >= 'a') &&
               (_c <= 'z') )  ||
             ( (_c >= '0') &&
               (_c <= '9') )  ||
             (_c == '-')      ||
             (_c == '.')      ||
             (_c == '_')      ||
             (_c == '~') );
}

// 4.2.2
/**
 * @brief Percent-encodes a string as RFC 3986 asks, escaping every byte that is
 *        not unreserved as %XX in upper case: url_encode for a component, such
 *        as a path segment or a query key or value.
 *
 * @param[in] _input  the bytes.
 * @return the encoded text.
 */
D_NODISCARD inline
std::string
percent_encode(
    const std::string& _input
)
{
    return ::djinterp::net::url_encode(_input,
                                       ::djinterp::net::DUrlPart::component);
}

// 4.2.3
/**
 * @brief Reverses percent-encoding, turning each valid %XX into its byte; a
 *        malformed escape is copied through as it is.
 *
 * @param[in] _input          the encoded text.
 * @param[in] _plus_as_space  whether '+' becomes a space, as
 *                            application/x-www-form-urlencoded has it.
 * @return the decoded bytes.
 */
D_NODISCARD inline
std::string
percent_decode(
    const std::string& _input,
    bool               _plus_as_space = false
)
{
    std::string result;
    result.reserve(_input.size());

    std::size_t i = 0;

    // walk the input, decoding %XX escapes
    while (i < _input.size())
    {
        const char c = _input[i];

        if ( (c == '%') &&
             ((i + 2) < _input.size()) )
        {
            const int hi = ::d_net_hex_value(_input[i + 1]);
            const int lo = ::d_net_hex_value(_input[i + 2]);

            if ( (hi >= 0) &&
                 (lo >= 0) )
            {
                result.push_back(static_cast<char>((hi << 4) | lo));
                i += 3;

                continue;
            }
        }

        if ( (_plus_as_space) &&
             (c == '+') )
        {
            result.push_back(' ');
        }
        else
        {
            result.push_back(c);
        }

        ++i;
    }

    return result;
}

// 4.2.4
// DQueryParam
//   type: a single URL query parameter as a (key, value) pair (values as yet
// undecoded/decoded per the caller).
typedef std::pair<std::string, std::string> DQueryParam;

// 4.2.5
// DQueryList
//   type: an ordered collection of query parameters.
typedef std::vector<DQueryParam> DQueryList;

// 4.2.6
/**
 * @brief Serializes query parameters into an encoded query string,
 *        "k1=v1&k2=v2", each key and value percent-encoded; no leading "?".
 *
 * @param[in] _params  the parameters, in order.
 * @return the query string.
 */
D_NODISCARD inline
std::string
encode_query(
    const DQueryList& _params
)
{
    std::string result;

    // join encoded key=value pairs with '&'
    for (std::size_t i = 0; i < _params.size(); ++i)
    {
        if (i != 0)
        {
            result.push_back('&');
        }

        result += percent_encode(_params[i].first);
        result.push_back('=');
        result += percent_encode(_params[i].second);
    }

    return result;
}

// 4.2.7
/**
 * @brief Splits an encoded query string, with or without a leading "?", into
 *        decoded key and value pairs. A parameter with no "=" has an empty
 *        value; '+' is decoded as a space, as forms have it.
 *
 * @param[in] _query  the query.
 * @return the pairs, in order.
 */
D_NODISCARD inline
DQueryList
parse_query(
    const std::string& _query
)
{
    DQueryList result;

    std::size_t start = 0;

    // skip an optional leading '?'
    if ( (!_query.empty()) &&
         (_query[0] == '?') )
    {
        start = 1;
    }

    // split on '&', then each token on its first '='
    while (start <= _query.size())
    {
        std::size_t amp = _query.find('&',
                                      start);

        if (amp == std::string::npos)
        {
            amp = _query.size();
        }

        if (amp > start)
        {
            const std::string token = _query.substr(start,
                                                    amp - start);
            const std::size_t eq    = token.find('=');

            if (eq == std::string::npos)
            {
                result.push_back(DQueryParam(percent_decode(token,
                                                            true),
                                             std::string()));
            }
            else
            {
                result.push_back(
                    DQueryParam(percent_decode(token.substr(0,
                                                            eq),
                                               true),
                                percent_decode(token.substr(eq + 1),
                                               true)));
            }
        }

        start = amp + 1;
    }

    return result;
}

// 4.3    URL parts
//------------------------------------------------------------------------------
// 4.3.1
// DUrlParts
//   struct: the components of an absolute URL with an authority, as
// split_url produces them. All fields are raw (still percent-encoded where
// the source was); an IP literal's host comes without its brackets, and
// `port` is 0 when the URL carried no explicit port.
struct DUrlParts
{
    /**
     * @brief Makes empty parts: no scheme, userinfo, host, path, query or
     *        fragment, port 0.
     */
    DUrlParts()
        : scheme(),
          userinfo(),
          host(),
          port(0),
          path(),
          query(),
          fragment()
    {}

    std::string scheme;
    std::string userinfo;
    std::string host;
    DPortType   port;
    std::string path;
    std::string query;
    std::string fragment;
};

NS_INTERNAL

    // 4.3.2
    // internal::url_text
    //   function: a parsed URL's view as a string; an absent part is empty.
    /**
     * @brief A parsed URL's view as a string.
     *
     * @param[in] _view  the view.
     * @return the string; empty for an absent part.
     */
    D_NODISCARD inline
    std::string
    url_text(
        ::dj_pack_text _view
    )
    {
        return (_view.data) ? std::string(_view.data,
                                          _view.length)
                            : std::string();
    }

NS_END  // internal

// 4.3.3
/**
 * @brief Splits an absolute URL with an authority, scheme "://" [userinfo "@"]
 *        host [":" port] path ["?" query] ["#" fragment], by net_url.h's RFC
 *        3986 parser, so IP literals, zones, userinfo and ports read as the RFC
 *        has them.
 *
 * @param[in]  _url  the URL.
 * @param[out] _out  receives its parts; unchanged on failure.
 * @return true when it split; false for a text that is not an absolute URL with
 *         "//".
 */
D_NODISCARD inline
bool
split_url(
    const std::string& _url,
    DUrlParts&         _out
)
{
    const ::dj_pack_text text = { _url.data(),
                                 _url.size() };
    ::dj_net_url         url  = ::dj_net_url();

    // RFC 3986 decides; only an absolute URL with "//" is split
    if ( (::d_net_url_parse(text,
                            &url,
                            D_NULLPTR) != D_NET_URL_OK)  ||
         (!::d_net_url_is_absolute(&url))                ||
         (!url.has_authority) )
    {
        return false;
    }

    _out.scheme   = internal::url_text(url.scheme);
    _out.userinfo = internal::url_text(url.userinfo);
    _out.host     = internal::url_text(url.host);
    _out.port     = url.port;
    _out.path     = internal::url_text(url.path);
    _out.query    = internal::url_text(url.query);
    _out.fragment = internal::url_text(url.fragment);

    return true;
}

NS_END  // net
NS_END  // djinterp


#endif  // DJINTERP_NET_URL_HPP
