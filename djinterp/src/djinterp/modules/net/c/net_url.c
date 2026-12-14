/*******************************************************************************
* djinterp [net]                                                       net_url.c
*
* URLs parsed and recomposed: net_url.h's section 2.
*   Parsing splits a reference at its delimiters, as RFC 3986's Appendix B
* does, then checks each component against its own grammar, so an error names
* the first character no grammar allows: every host form (registered names,
* strict IPv4, IPv6 with "::" and an IPv4 tail, RFC 6874 zones, IPvFuture),
* ports, and the rule that a relative reference's first segment holds no
* colon. Recomposition (section 5.3) writes every present component back,
* empty ones included.
*
*
* path:      /src/djinterp/modules/net/c/net_url.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.14
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/net/c/net_url.h"  // corresponding header
// std
#include <string.h>  // memcmp, memset, strchr
// djinterp
#include "../../../../../inc/djinterp/modules/net/c/net_common.h"  // d_net_ascii_is_*
#include "../../../../../inc/djinterp/modules/net/c/codec/codec_hex.h"  // d_net_hex_is_digit
#include "./net_url_internal.h"  // shared helpers


/**
 * @brief Finds the first character of a set at or after an offset.
 *
 * @param[in] _text   the text.
 * @param[in] _start  where to start.
 * @param[in] _set    the set, NUL-terminated; a NUL in the text is never taken
 *                    for its terminator.
 * @return the offset; the text's length if none is there.
 */
static
size_t
d_internal_url_find(
    struct dj_pack_text _text,
    size_t              _start,
    const char*         _set
)
{
    // each character, until one is in the set
    for (size_t i = _start; i < _text.length; ++i)
    {
        // the set's own terminator is not one of its characters
        if ( (_text.data[i] != '\0') &&
             (strchr(_set,
                     _text.data[i]) != NULL) )
        {
            return i;
        }
    }

    return _text.length;
}

/**
 * @brief Checks one component of a URL against the characters it allows.
 *
 * @param[in]  _part      the component.
 * @param[in]  _offset    the component's offset in the whole text.
 * @param[in]  _allows    the characters it may hold unescaped.
 * @param[in]  _refusal   the error for a character it may not hold.
 * @param[out] _error_at  on failure, the offending offset in the whole text.
 * @return D_NET_URL_OK; `_refusal` for a character the component may not hold,
 *         or D_NET_URL_ERROR_PERCENT for a malformed escape.
 *
 * Checks a component against its character class, escapes as units. On failure
 * the offending offset, counted from the whole text, goes to _error_at, and the
 * result is _refusal, or D_NET_URL_ERROR_PERCENT for a malformed escape.
 */
static
enum dj_net_url_error
d_internal_url_scan(
    struct dj_pack_text   _part,
    size_t                _offset,
    dj_net_url_allows     _allows,
    enum dj_net_url_error _refusal,
    size_t*               _error_at
)
{
    // each character, an escape taken whole
    for (size_t i = 0u; i < _part.length; ++i)
    {
        const char c = _part.data[i];

        // a character the component may not hold
        if (!_allows(c))
        {
            *_error_at = _offset + i;

            return _refusal;
        }

        // an escape needs its two hex digits
        if (c == '%')
        {
            // the digits are missing or wrong
            if ( (i + 2u >= _part.length)                  ||
                 (!d_net_hex_is_digit(_part.data[i + 1u])) ||
                 (!d_net_hex_is_digit(_part.data[i + 2u])) )
            {
                *_error_at = _offset + i;

                return D_NET_URL_ERROR_PERCENT;
            }

            i += 2u;
        }
    }

    return D_NET_URL_OK;
}

/**
 * @brief Reads one dec-octet of an IPv4 address: 0 to 255, without a leading
 *        zero.
 *
 * @param[in]     _text  the text.
 * @param[in,out] _pos   where to read; moved past the octet.
 * @return true if one was read; false otherwise.
 */
static
bool
d_internal_url_take_octet(
    struct dj_pack_text _text,
    size_t*             _pos
)
{
    const size_t start = *_pos;
    unsigned int value = 0u;

    // at most three digits
    while ( (*_pos < _text.length)              &&
            (*_pos - start < 3u)                &&
            (d_net_ascii_is_digit(_text.data[*_pos])) )
    {
        value = (value * 10u) + (unsigned int)(_text.data[*_pos] - '0');
        *_pos += 1u;
    }

    const size_t digits = *_pos - start;

    return ( (digits > 0u)     &&
             (value <= 255u)   &&
             ( (digits == 1u) ||
               (_text.data[start] != '0') ) );
}

/**
 * @brief Whether a host is an IPv4address: four dec-octets separated by dots.
 *
 * @param[in] _text  the host.
 * @return true if it is; false otherwise, as for a registered name, which
 *         digits and dots can also form.
 */
static
bool
d_internal_url_is_ipv4(
    struct dj_pack_text _text
)
{
    size_t pos = 0u;

    // four octets, a dot between each two
    for (unsigned int octet = 0u; octet < 4u; ++octet)
    {
        // a malformed octet ends it
        if (!d_internal_url_take_octet(_text,
                                       &pos))
        {
            return false;
        }

        // the dot, except after the last octet
        if (octet < 3u)
        {
            // no dot where one belongs
            if ( (pos >= _text.length) ||
                 (_text.data[pos] != '.') )
            {
                return false;
            }

            pos += 1u;
        }
    }

    return (pos == _text.length);
}

/**
 * @brief Reads the separator after a group of an IPv6 address: ':' or "::".
 *
 * @param[in]     _text        the address.
 * @param[in,out] _pos         where to read; moved past the separator.
 * @param[in,out] _compressed  whether a "::" was read, here or before.
 * @param[out]    _done        set at the end of the text.
 * @return true if read; false for a malformed separator, a second "::"
 *         included.
 */
static
bool
d_internal_url_ipv6_step(
    struct dj_pack_text _text,
    size_t*             _pos,
    bool*               _compressed,
    bool*               _done
)
{
    // the address ends after this group
    if (*_pos == _text.length)
    {
        *_done = true;

        return true;
    }

    // groups are separated by ':'
    if (_text.data[*_pos] != ':')
    {
        return false;
    }

    *_pos += 1u;

    // a second ':' makes "::", of which there may be one
    if ( (*_pos < _text.length) &&
         (_text.data[*_pos] == ':') )
    {
        // a second "::"
        if (*_compressed)
        {
            return false;
        }

        *_compressed = true;
        *_pos       += 1u;
        *_done       = (*_pos == _text.length);

        return true;
    }

    // a single ':' must lead to another group
    const bool another = (*_pos < _text.length);

    return another;
}

/**
 * @brief Whether a text is an IPv6address (RFC 3986, 3.2.2).
 *
 * @param[in] _text  the text.
 * @return true for up to eight groups of one to four hex digits, one "::"
 *         standing for one or more zero groups, and an IPv4 address in place of
 *         the last two; false otherwise.
 */
static
bool
d_internal_url_is_ipv6(
    struct dj_pack_text _text
)
{
    size_t       pos        = 0u;
    unsigned int groups     = 0u;
    bool         compressed = false;
    bool         done       = false;

    // a leading "::"
    if ( (_text.length >= 2u) &&
         (memcmp(_text.data,
                 "::",
                 2u) == 0) )
    {
        compressed = true;
        pos        = 2u;
        done       = (pos == _text.length);
    }

    // groups and their separators, in turn
    while (!done)
    {
        const size_t start = pos;

        // one to four hex digits
        while ( (pos < _text.length)            &&
                (pos - start < 4u)              &&
                (d_net_hex_is_digit(_text.data[pos])) )
        {
            pos += 1u;
        }

        // an IPv4 address takes the last two groups
        if ( (pos < _text.length) &&
             (_text.data[pos] == '.') )
        {
            return ( ( (compressed) ? (groups <= 5u)
                                    : (groups == 6u) ) &&
                     (d_internal_url_is_ipv4(d_internal_url_view(
                                                 _text,
                                                 start,
                                                 _text.length))) );
        }

        groups += 1u;

        // an empty group, or a malformed separator
        if ( (pos == start) ||
             (!d_internal_url_ipv6_step(_text,
                                        &pos,
                                        &compressed,
                                        &done)) )
        {
            return false;
        }
    }

    return (compressed) ? (groups <= 7u)
                        : (groups == 8u);
}

/**
 * @brief Whether a bracketed host's text is IPvFuture: "v" 1*HEXDIG "." 1*(
 *        unreserved / sub-delims / ":" ).
 *
 * @param[in] _inner  the text inside the brackets.
 * @return true if it is; false otherwise.
 */
static
bool
d_internal_url_is_future(
    struct dj_pack_text _inner
)
{
    size_t pos    = 1u;
    size_t unused = 0u;

    // the version: one or more hex digits
    while ( (pos < _inner.length) &&
            (d_net_hex_is_digit(_inner.data[pos])) )
    {
        pos += 1u;
    }

    // a version, a '.', and at least one character after it
    if ( (pos == 1u)                 ||
         (pos + 1u >= _inner.length) ||
         (_inner.data[pos] != '.') )
    {
        return false;
    }

    return (d_internal_url_scan(d_internal_url_view(_inner,
                                                    pos + 1u,
                                                    _inner.length),
                                0u,
                                d_internal_url_allows_future,
                                D_NET_URL_ERROR_IP_LITERAL,
                                &unused) == D_NET_URL_OK);
}

/**
 * @brief Gives what a bracketed host holds.
 *
 * @param[in] _inner  the text inside the brackets.
 * @return D_NET_URL_HOST_IPVFUTURE, or D_NET_URL_HOST_IPV6 with or without an
 *         RFC 6874 zone ("%25" and one or more characters); D_NET_URL_HOST_NONE
 *         for nothing valid.
 */
static
enum dj_net_url_host
d_internal_url_literal_kind(
    struct dj_pack_text _inner
)
{
    // IPvFuture begins with its version marker
    if ( (_inner.length > 0u) &&
         ( (_inner.data[0] == 'v') ||
           (_inner.data[0] == 'V') ) )
    {
        return (d_internal_url_is_future(_inner)) ? D_NET_URL_HOST_IPVFUTURE
                                              : D_NET_URL_HOST_NONE;
    }

    const size_t zone   = d_internal_url_find_char(_inner,
                                                   0u,
                                                   _inner.length,
                                                   '%');
    size_t       unused = 0u;

    // no zone: the whole literal is the address
    if (zone == _inner.length)
    {
        return (d_internal_url_is_ipv6(_inner)) ? D_NET_URL_HOST_IPV6
                                                : D_NET_URL_HOST_NONE;
    }

    const bool zoned = ( (zone + 3u < _inner.length) &&
                         (_inner.data[zone + 1u] == '2') &&
                         (_inner.data[zone + 2u] == '5') &&
                         (d_internal_url_is_ipv6(d_internal_url_view(_inner,
                                                                     0u,
                                                                     zone))) &&
                         (d_internal_url_scan(d_internal_url_view(
                                                  _inner,
                                                  zone + 3u,
                                                  _inner.length),
                                              0u,
                                              d_internal_url_allows_zone,
                                              D_NET_URL_ERROR_IP_LITERAL,
                                              &unused) == D_NET_URL_OK) );

    return (zoned) ? D_NET_URL_HOST_IPV6
                   : D_NET_URL_HOST_NONE;
}

/**
 * @brief Takes a URL's scheme, if it has one.
 *
 * @param[in]     _text      the whole URL.
 * @param[in,out] _out       the parts so far; takes the scheme.
 * @param[in,out] _pos       where parsing stands; moved past the scheme and its
 *                           colon.
 * @param[out]    _error_at  on failure, the offending offset.
 * @return D_NET_URL_OK, with or without a scheme, or D_NET_URL_ERROR_SCHEME for
 *         a colon there that ends no valid scheme.
 *
 * A scheme is everything before the first ':' that comes before any '/', '?',
 * or '#', when that is a letter followed by letters, digits, '+', '-', and '.'.
 * A colon there ending no valid scheme is an error: a relative reference's
 * first segment may not hold one (RFC 3986, 4.2).
 */
static
enum dj_net_url_error
d_internal_url_take_scheme(
    struct dj_pack_text _text,
    struct dj_net_url*  _out,
    size_t*             _pos,
    size_t*             _error_at
)
{
    const size_t colon = d_internal_url_find(_text,
                                             0u,
                                             ":/?#");

    // no colon before the first delimiter: a relative reference
    if ( (colon == _text.length) ||
         (_text.data[colon] != ':') )
    {
        return D_NET_URL_OK;
    }

    // each character of the candidate scheme; an empty one fails at 0
    for (size_t i = 0u; i < colon; ++i)
    {
        const char c = _text.data[i];

        // a letter first, then letters, digits, '+', '-', '.'
        if ( ( (i == 0u) &&
               (!d_net_ascii_is_alpha(c)) ) ||
             ( (!d_net_ascii_is_alpha(c)) &&
               (!d_net_ascii_is_digit(c)) &&
               (c != '+')                 &&
               (c != '-')                 &&
               (c != '.') ) )
        {
            *_error_at = i;

            return D_NET_URL_ERROR_SCHEME;
        }
    }

    _out->scheme = d_internal_url_view(_text,
                                       0u,
                                       colon);
    *_pos = colon + 1u;

    return (colon == 0u) ? D_NET_URL_ERROR_SCHEME
                         : D_NET_URL_OK;
}

/**
 * @brief Takes the port after a host's colon.
 *
 * @param[in]     _text      the whole URL.
 * @param[in,out] _out       the parts so far; takes the port.
 * @param[in]     _colon     the colon's offset.
 * @param[in]     _end       the authority's end.
 * @param[out]    _error_at  on failure, the offending offset.
 * @return D_NET_URL_OK, or D_NET_URL_ERROR_PORT for a character that is not a
 *         digit or a value past 65535.
 *
 * port = *DIGIT, here also bounded by 65535. Leading zeros are allowed.
 */
static
enum dj_net_url_error
d_internal_url_take_port(
    struct dj_pack_text _text,
    struct dj_net_url*  _out,
    size_t              _colon,
    size_t              _end,
    size_t*             _error_at
)
{
    unsigned long value = 0u;

    // no ':' after the host, no port
    if (_colon >= _end)
    {
        return D_NET_URL_OK;
    }

    // each digit, the value kept within a port's range
    for (size_t i = _colon + 1u; i < _end; ++i)
    {
        // a port is digits only
        if (!d_net_ascii_is_digit(_text.data[i]))
        {
            *_error_at = i;

            return D_NET_URL_ERROR_PORT;
        }

        value = (value * 10u) + (unsigned long)(_text.data[i] - '0');

        // and at most 65535, reported at its first digit
        if (value > 65535u)
        {
            *_error_at = _colon + 1u;

            return D_NET_URL_ERROR_PORT;
        }
    }

    _out->has_port  = true;
    _out->port_text = d_internal_url_view(_text,
                                          _colon + 1u,
                                          _end);
    _out->port      = (dj_net_port)value;

    return D_NET_URL_OK;
}

/**
 * @brief Takes a bracketed IP literal, and the port after it.
 *
 * @param[in]     _text      the whole URL.
 * @param[in,out] _out       the parts so far; takes the host and any port.
 * @param[in]     _start     the opening bracket's offset.
 * @param[in]     _end       the authority's end.
 * @param[out]    _error_at  on failure, the offending offset.
 * @return D_NET_URL_OK; D_NET_URL_ERROR_IP_LITERAL for a literal that is not
 *         one, or what is not a port after it; or the port's error.
 *
 * An IP literal: a bracketed IPv6 or IPvFuture address, which only a port may
 * follow.
 */
static
enum dj_net_url_error
d_internal_url_take_literal(
    struct dj_pack_text _text,
    struct dj_net_url*  _out,
    size_t              _start,
    size_t              _end,
    size_t*             _error_at
)
{
    const size_t close = d_internal_url_find_char(_text,
                                                  _start,
                                                  _end,
                                                  ']');

    // an unclosed bracket
    if (close == _end)
    {
        *_error_at = _start;

        return D_NET_URL_ERROR_IP_LITERAL;
    }

    const struct dj_pack_text  inner = d_internal_url_view(_text,
                                                           _start + 1u,
                                                           close);
    const enum dj_net_url_host kind  = d_internal_url_literal_kind(inner);

    // not an address, or something other than a port after the bracket
    if ( (kind == D_NET_URL_HOST_NONE) ||
         ( (close + 1u < _end) &&
           (_text.data[close + 1u] != ':') ) )
    {
        *_error_at = (kind == D_NET_URL_HOST_NONE) ? _start + 1u
                                                   : close + 1u;

        return D_NET_URL_ERROR_IP_LITERAL;
    }

    _out->host      = inner;
    _out->host_kind = kind;

    return d_internal_url_take_port(_text,
                                    _out,
                                    close + 1u,
                                    _end,
                                    _error_at);
}

/**
 * @brief Takes a host, and the port after it.
 *
 * @param[in]     _text      the whole URL.
 * @param[in,out] _out       the parts so far; takes the host and any port.
 * @param[in]     _start     the host's offset.
 * @param[in]     _end       the authority's end.
 * @param[out]    _error_at  on failure, the offending offset.
 * @return D_NET_URL_OK, or the error of the literal, the name or the port that
 *         was refused.
 *
 * host = IP-literal / IPv4address / reg-name, and then the port. A name ends at
 * the first ':', which no name may hold.
 */
static
enum dj_net_url_error
d_internal_url_take_host(
    struct dj_pack_text _text,
    struct dj_net_url*  _out,
    size_t              _start,
    size_t              _end,
    size_t*             _error_at
)
{
    // a bracketed literal
    if ( (_start < _end) &&
         (_text.data[_start] == '[') )
    {
        return d_internal_url_take_literal(_text,
                                           _out,
                                           _start,
                                           _end,
                                           _error_at);
    }

    const size_t                colon = d_internal_url_find_char(_text,
                                                                 _start,
                                                                 _end,
                                                                 ':');
    const struct dj_pack_text   name  = d_internal_url_view(_text,
                                                            _start,
                                                            colon);
    const enum dj_net_url_error found = d_internal_url_scan(
                                            name,
                                            _start,
                                            d_internal_url_allows_name,
                                            D_NET_URL_ERROR_HOST,
                                            _error_at);

    // a character no name may hold
    if (found != D_NET_URL_OK)
    {
        return found;
    }

    _out->host      = name;
    _out->host_kind = (d_internal_url_is_ipv4(name)) ? D_NET_URL_HOST_IPV4
                                                     : D_NET_URL_HOST_NAME;

    return d_internal_url_take_port(_text,
                                    _out,
                                    colon,
                                    _end,
                                    _error_at);
}

/**
 * @brief Takes an authority: userinfo, host and port.
 *
 * @param[in]     _text      the whole URL, or an authority alone.
 * @param[in,out] _out       the parts so far; takes the authority's.
 * @param[in]     _first     the authority's first offset.
 * @param[in]     _end       the offset past it.
 * @param[out]    _error_at  on failure, the offending offset.
 * @return D_NET_URL_OK, or the error of the userinfo, the host or the port that
 *         was refused.
 *
 * authority = [ userinfo "@" ] host [ ":" port ], over [_first, _end): the part
 * of a URL after "//", or an authority standing alone. No part of it may hold a
 * second '@'.
 */
static
enum dj_net_url_error
d_internal_url_take_authority_body(
    struct dj_pack_text _text,
    struct dj_net_url*  _out,
    size_t              _first,
    size_t              _end,
    size_t*             _error_at
)
{
    const size_t first = _first;
    const size_t end   = _end;
    const size_t at    = d_internal_url_find_char(_text,
                                                  first,
                                                  end,
                                                  '@');

    _out->has_authority = true;
    _out->host_kind     = D_NET_URL_HOST_NAME;

    // userinfo, before the '@'
    if (at < end)
    {
        const enum dj_net_url_error user = d_internal_url_scan(
                                               d_internal_url_view(_text,
                                                                   first,
                                                                   at),
                                               first,
                                               d_internal_url_allows_userinfo,
                                               D_NET_URL_ERROR_USERINFO,
                                               _error_at);

        // a character userinfo may not hold
        if (user != D_NET_URL_OK)
        {
            return user;
        }

        _out->has_userinfo = true;
        _out->userinfo     = d_internal_url_view(_text,
                                                 first,
                                                 at);
    }

    return d_internal_url_take_host(_text,
                                    _out,
                                    (at < end) ? at + 1u
                                               : first,
                                    end,
                                    _error_at);
}

/**
 * @brief Takes the authority after "//", if there is one.
 *
 * @param[in]     _text      the whole URL.
 * @param[in,out] _out       the parts so far; takes the authority's.
 * @param[in,out] _pos       where parsing stands; moved past the authority.
 * @param[out]    _error_at  on failure, the offending offset.
 * @return D_NET_URL_OK, with or without an authority, or the error of the part
 *         of it that was refused.
 *
 * An authority follows "//", up to the next '/', '?', or '#'.
 */
static
enum dj_net_url_error
d_internal_url_take_authority(
    struct dj_pack_text _text,
    struct dj_net_url*  _out,
    size_t*             _pos,
    size_t*             _error_at
)
{
    const size_t start = *_pos;

    // no "//", no authority
    if ( (_text.length - start < 2u)      ||
         (_text.data[start] != '/')       ||
         (_text.data[start + 1u] != '/') )
    {
        return D_NET_URL_OK;
    }

    const size_t end = d_internal_url_find(_text,
                                           start + 2u,
                                           "/?#");

    *_pos = end;

    return d_internal_url_take_authority_body(_text,
                                              _out,
                                              start + 2u,
                                              end,
                                              _error_at);
}

/**
 * @brief Takes the path, the query and the fragment.
 *
 * @param[in]     _text      the whole URL.
 * @param[in,out] _out       the parts so far; takes the rest.
 * @param[in]     _pos       where the path starts.
 * @param[out]    _error_at  on failure, the offending offset.
 * @return D_NET_URL_OK, or the error of the part holding a character it may
 *         not.
 *
 * The path, up to a '?' or '#'; the query, up to a '#'; the fragment, to the
 * end. With an authority the path is empty or begins with '/', which the
 * authority's own end guarantees.
 */
static
enum dj_net_url_error
d_internal_url_take_rest(
    struct dj_pack_text _text,
    struct dj_net_url*  _out,
    size_t              _pos,
    size_t*             _error_at
)
{
    const size_t          path_end = d_internal_url_find(_text,
                                                         _pos,
                                                         "?#");
    enum dj_net_url_error result   = d_internal_url_scan(
                                         d_internal_url_view(_text,
                                                             _pos,
                                                             path_end),
                                         _pos,
                                         d_internal_url_allows_path,
                                         D_NET_URL_ERROR_PATH,
                                         _error_at);
    size_t                next     = path_end;

    _out->path = d_internal_url_view(_text,
                                     _pos,
                                     path_end);

    // a query, up to any '#'
    if ( (result == D_NET_URL_OK) &&
         (next < _text.length)    &&
         (_text.data[next] == '?') )
    {
        next            = d_internal_url_find(_text,
                                              next + 1u,
                                              "#");
        _out->has_query = true;
        _out->query     = d_internal_url_view(_text,
                                              path_end + 1u,
                                              next);
        result          = d_internal_url_scan(_out->query,
                                              path_end + 1u,
                                              d_internal_url_allows_query,
                                              D_NET_URL_ERROR_QUERY,
                                              _error_at);
    }

    // a fragment, to the end
    if ( (result == D_NET_URL_OK) &&
         (next < _text.length) )
    {
        _out->has_fragment = true;
        _out->fragment     = d_internal_url_view(_text,
                                                 next + 1u,
                                                 _text.length);
        result             = d_internal_url_scan(_out->fragment,
                                                 next + 1u,
                                                 d_internal_url_allows_query,
                                                 D_NET_URL_ERROR_FRAGMENT,
                                                 _error_at);
    }

    return result;
}

/*
d_net_url_parse
  Scheme, authority, then path, query, and fragment, each validated as it
is taken. A refusal zeroes the whole result.
*/
enum dj_net_url_error
d_net_url_parse(
    struct dj_pack_text _text,
    struct dj_net_url*  _out,
    size_t*             _error_at
)
{
    // parameter validation
    if ( (!_out) ||
         ( (!_text.data) &&
           (_text.length != 0u) ) )
    {
        return D_NET_URL_ERROR_INVALID_ARGUMENT;
    }

    size_t                    ignored = 0u;
    size_t*                   at      = (_error_at) ? _error_at
                                                    : &ignored;
    const struct dj_pack_text text    = { (_text.data) ? _text.data
                                                      : "",
                                         _text.length };
    size_t                    pos     = 0u;

    memset(_out,
           0,
           sizeof(*_out));
    _out->text = text;
    *at        = 0u;

    enum dj_net_url_error result = d_internal_url_take_scheme(text,
                                                              _out,
                                                              &pos,
                                                              at);

    // the authority, then everything after it
    if (result == D_NET_URL_OK)
    {
        result = d_internal_url_take_authority(text,
                                               _out,
                                               &pos,
                                               at);
    }

    // the path, query, and fragment
    if (result == D_NET_URL_OK)
    {
        result = d_internal_url_take_rest(text,
                                          _out,
                                          pos,
                                          at);
    }

    // a refused reference leaves nothing half-parsed
    if (result != D_NET_URL_OK)
    {
        memset(_out,
               0,
               sizeof(*_out));
    }

    return result;
}

/*
d_net_url_parse_authority
  The whole text as an authority's body; a '/', '?', or '#' in it is refused
by the host's grammar, as it would be after "//".
*/
enum dj_net_url_error
d_net_url_parse_authority(
    struct dj_pack_text _text,
    struct dj_net_url*  _out,
    size_t*             _error_at
)
{
    // parameter validation
    if ( (!_out) ||
         ( (!_text.data) &&
           (_text.length != 0u) ) )
    {
        return D_NET_URL_ERROR_INVALID_ARGUMENT;
    }

    size_t                    ignored = 0u;
    size_t*                   at      = (_error_at) ? _error_at
                                                    : &ignored;
    const struct dj_pack_text text    = { (_text.data) ? _text.data
                                                      : "",
                                         _text.length };

    memset(_out,
           0,
           sizeof(*_out));
    _out->text = text;
    *at        = 0u;

    const enum dj_net_url_error result = d_internal_url_take_authority_body(
                                             text,
                                             _out,
                                             0u,
                                             text.length,
                                             at);

    // a refused authority leaves nothing half-parsed
    if (result != D_NET_URL_OK)
    {
        memset(_out,
               0,
               sizeof(*_out));
    }

    return result;
}

/*
d_net_url_is_absolute
  A scheme is what makes a reference absolute.
*/
bool
d_net_url_is_absolute(
    const struct dj_net_url* _url
)
{
    return ( (_url) &&
             (_url->scheme.length > 0u) );
}

/*
d_net_url_format
  RFC 3986's recomposition (5.3), keeping every present component, even an
empty one.
*/
enum dj_net_url_error
d_net_url_format(
    const struct dj_net_url* _url,
    char*                    _buffer,
    size_t                   _capacity,
    size_t*                  _length
)
{
    // parameter validation
    if ( (!_url)    ||
         (!_length) ||
         ( (!_buffer) &&
           (_capacity != 0u) ) )
    {
        return D_NET_URL_ERROR_INVALID_ARGUMENT;
    }

    struct dj_net_url_writer out = { _buffer,
                                    _capacity,
                                    0u };

    // the scheme and its ':'
    if (_url->scheme.length > 0u)
    {
        d_internal_url_put(&out,
                           _url->scheme);
        d_internal_url_put_char(&out,
                                ':');
    }

    // the authority
    if (_url->has_authority)
    {
        d_internal_url_put_authority(&out,
                                     _url);
    }

    d_internal_url_put(&out,
                       _url->path);
    d_internal_url_put_tail(&out,
                            _url,
                            _url);

    return d_internal_url_finish(&out,
                                 _length);
}
