/*******************************************************************************
* djinterp [net]                                                      claude.hpp
*
*   Vendor integration for automating Anthropic's Claude via the Messages API.
* It layers a typed request/response surface and a client over net's neutral
* HTTP vocabulary (http.hpp) and the libcurl transport (curl/curl.hpp).
*
* CONTENTS (all in namespace djinterp::net::vendor::claude):
*   0.  endpoint / header / model constants
*   1.  minimal JSON writer + string reader (internal; we own the request
*        JSON entirely, and read only the few response fields we expose)
*   2.  DRoleType + message, DMessageRequest (+ to_json), DMessageResponse
*   3.  server-sent-events parser (streaming)
*   4.  client + quick_message convenience
*
*   JSON NOTE: request bodies are serialized by the small writer here (fully
* controlled and correct). For responses, only a handful of scalar fields and
* the concatenated assistant text are surfaced via a targeted string reader -
* the complete JSON is always available as response.raw() for callers that want
* to parse it with a full JSON library.
*
*   SECURITY NOTE: the API key is sent in the x-api-key header over TLS (which
* curl.hpp verifies by default). Keep keys out of source; prefer supplying them
* from the environment or a secret store at construction time.
*
*   Requires:  curl/curl.hpp (and therefore libcurl) and http.hpp, whose
*              header helpers link http/http.c and the codec's sources;
*              C++98 and later. The SSE callback is a re_std::function, the
*              JSON writer's integers are long, and DRoleType is scoped in a
*              struct (decision 3.4): DRoleType::value.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/api/claude.hpp"
*     net::vendor::claude::DClient c(api_key);
*     net::vendor::claude::DMessageRequest req;
*     req.model = net::vendor::claude::default_model;
*     req.add_user("Hello");
*     net::vendor::claude::DMessageResponse r = c.send(req);
*     if (r.ok())
*         text = r.text();
*   stream() delivers server-sent events as they arrive; quick_message sends one
* prompt. Transfers go through curl.hpp.
*
* OPTIONS
* -------
*   Each request's fields: model, messages, system, max_tokens, temperature,
* top_p, top_k, stop_sequences and stream. Each client's base URL and API
* version, set_beta, add_header, and options(), the curl::DOptions of its
* transfers.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. curl.hpp's, from cfg_curl.h.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/api/claude.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.16
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  CONSTANTS
    ---------
1.  MINIMAL JSON WRITER + STRING READER
    -----------------------------------
2.  MESSAGES: ROLE, MESSAGE, REQUEST, RESPONSE
    ------------------------------------------
3.  SERVER-SENT-EVENTS PARSER
    -------------------------
4.  CLIENT + CONVENIENCE
    --------------------
*/

#ifndef DJINTERP_NET_API_CLAUDE_HPP
#define DJINTERP_NET_API_CLAUDE_HPP 1

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::sprintf
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp - libcurl transport (pulls http.hpp: neutral vocabulary and types)
// djinterp
#include "../../c/net_common.h"        // d_net_ascii_is_space
#include "../../c/codec/codec_hex.h"   // d_net_hex_digit, d_net_hex_value
#include "../../c/codec/codec_line.h"  // d_net_line_find
#include "../curl/curl.hpp"  // curl::perform, perform_stream, DBodySink
// re_std
#include "../../../../../re_std/cpp/functional/function.hpp"  // re_std::function

// D_KEYWORD_VENDOR
//   keyword: resolves to `vendor`. Namespace tag grouping third-party service
// integrations. Guarded for forward compatibility with the core.
#ifndef D_KEYWORD_VENDOR
    #define D_KEYWORD_VENDOR            vendor
#endif  // D_KEYWORD_VENDOR

// D_KEYWORD_CLAUDE
//   keyword: resolves to `claude`. Namespace tag for the Anthropic integration.
#ifndef D_KEYWORD_CLAUDE
    #define D_KEYWORD_CLAUDE            claude
#endif  // D_KEYWORD_CLAUDE

NS_DJINTERP
NS_NET
D_NAMESPACE(D_KEYWORD_VENDOR)
D_NAMESPACE(D_KEYWORD_CLAUDE)


//==============================================================================
// 0.  CONSTANTS
//==============================================================================

// api_base_url
//   constant: default Anthropic API origin.
D_CONSTEXPR const char* const api_base_url    = "https://api.anthropic.com";

// messages_path
//   constant: the Messages API resource path.
D_CONSTEXPR const char* const messages_path   = "/v1/messages";

// default_version
//   constant: default value for the anthropic-version header.
D_CONSTEXPR const char* const default_version = "2023-06-01";

// header_api_key / header_version / header_beta
//   constant: Anthropic-specific request header names.
D_CONSTEXPR const char* const header_api_key  = "x-api-key";
D_CONSTEXPR const char* const header_version  = "anthropic-version";
D_CONSTEXPR const char* const header_beta     = "anthropic-beta";

// model
//   namespace: documented API model identifier strings. Model availability and
// naming change over time; treat these as convenient defaults, not a fixed
// catalog, and pass any current identifier string directly when needed.
D_NAMESPACE(model)

    D_CONSTEXPR const char* const opus   = "claude-opus-5-5";
    D_CONSTEXPR const char* const sonnet = "claude-sonnet-5-5";
    D_CONSTEXPR const char* const haiku  = "claude-haiku-5-5";
    D_CONSTEXPR const char* const fable  = "claude-fable-5-2";

NS_END  // model

// default_model
//   constant: the model used when a request specifies none.
D_CONSTEXPR const char* const default_model   = model::opus;


//==============================================================================
// 1.  MINIMAL JSON WRITER + STRING READER
//==============================================================================

NS_INTERNAL

    /**
     * @brief Appends `_in` to `_out`, escaping it for inclusion inside a JSON
     *        string literal (control characters below 0x20 become \u00XX; the
     *        standard short escapes are used where defined).
     *
     * @param[in,out] _out  the string appended to.
     * @param[in]     _in   the text to escape.
     *
     * Hex digits are net's codec's.
     */
    inline
    void
    append_json_escaped(
        std::string&       _out,
        const std::string& _in
    )
    {
        // escape each byte per the JSON string grammar
        for (std::size_t i = 0; i < _in.size(); ++i)
        {
            const unsigned char c = static_cast<unsigned char>(_in[i]);

            switch (c)
            {
                case '"':  _out += "\\\""; break;
                case '\\': _out += "\\\\"; break;
                case '\b': _out += "\\b";  break;
                case '\f': _out += "\\f";  break;
                case '\n': _out += "\\n";  break;
                case '\r': _out += "\\r";  break;
                case '\t': _out += "\\t";  break;
                default:
                    if (c < 0x20)
                    {
                        _out += "\\u00";
                        _out.push_back(::d_net_hex_digit((c >> 4) & 0x0Fu,
                                                         D_NET_HEX_UPPER));
                        _out.push_back(::d_net_hex_digit(c & 0x0Fu,
                                                         D_NET_HEX_UPPER));
                    }
                    else
                    {
                        _out.push_back(static_cast<char>(c));
                    }

                    break;
            }
        }

        return;
    }

    // DJsonWriter
    //   class: a tiny streaming JSON builder that tracks structural state so
    // callers need not manage commas. Values are emitted with value_* methods;
    // objects/arrays are bracketed with the begin_/end_ pairs.
    class DJsonWriter
    {
    public:
        /**
         * @brief Makes an empty writer: no output, no comma owed.
         */
        DJsonWriter()
            : m_out(),
              m_need_comma(false)
        {}

        // begin_object / end_object
        /**
         * @brief Opens an object, after a comma where one is owed.
         */
        void begin_object()
        {
            separate();
            m_out.push_back('{');
            m_need_comma = false;

            return;
        }

        /**
         * @brief Closes an object; a comma is owed before its next sibling.
         */
        void end_object()
        {
            m_out.push_back('}');
            m_need_comma = true;

            return;
        }

        // begin_array / end_array
        /**
         * @brief Opens an array, after a comma where one is owed.
         */
        void begin_array()
        {
            separate();
            m_out.push_back('[');
            m_need_comma = false;

            return;
        }

        /**
         * @brief Closes an array; a comma is owed before its next sibling.
         */
        void end_array()
        {
            m_out.push_back(']');
            m_need_comma = true;

            return;
        }

        /**
         * @brief Writes an object key; the next value follows without a
         *        separating comma.
         *
         * @param[in] _name  the key's name, escaped as it is written.
         */
        void key(
            const std::string& _name
        )
        {
            separate();
            m_out.push_back('"');
            append_json_escaped(m_out,
                                _name);
            m_out.push_back('"');
            m_out.push_back(':');
            m_need_comma = false;

            return;
        }

        /**
         * @brief Writes a string value, escaped, after a comma where one is
         *        owed.
         *
         * @param[in] _string  the string.
         */
        void value(
            const std::string& _string
        )
        {
            separate();
            m_out.push_back('"');
            append_json_escaped(m_out,
                                _string);
            m_out.push_back('"');
            m_need_comma = true;

            return;
        }

        /**
         * @brief Writes an integer, in decimal, after a comma where one is
         *        owed; std::to_string is C++11's.
         *
         * @param[in] _n  the integer.
         *
         * long, which every level has, holds what the API counts, max_tokens
         * and top_k, so the writer needs no 64-bit type, which ISO strict C++98
         * lacks wherever int64_t is `long long`: a 32-bit target, 64-bit
         * Windows or macOS.
         */
        void value_int(
            long _n
        )
        {
            char      digits[32] = {};
            const int length     = std::sprintf(digits,
                                                "%ld",
                                                _n);

            value_raw(std::string(digits,
                                  static_cast<std::size_t>(length)));

            return;
        }

        /**
         * @brief Writes a real as std::to_string would, "%f", after a comma
         *        where one is owed.
         *
         * @param[in] _d  the real.
         */
        void value_double(
            double _d
        )
        {
            char      digits[512] = {};
            const int length      = std::sprintf(digits,
                                                 "%f",
                                                 _d);

            value_raw(std::string(digits,
                                  static_cast<std::size_t>(length)));

            return;
        }

        /**
         * @brief Writes true or false, after a comma where one is owed.
         *
         * @param[in] _b  the value.
         */
        void value_bool(
            bool _b
        )
        {
            value_raw(_b ? "true" : "false");

            return;
        }

        /**
         * @brief Emits pre-serialized JSON verbatim (numbers, literals, or a
         *        nested document).
         *
         * @param[in] _raw  the JSON text, as it is.
         *
         * The caller is responsible for its validity.
         */
        void value_raw(
            const std::string& _raw
        )
        {
            separate();
            m_out += _raw;
            m_need_comma = true;

            return;
        }

        /**
         * @brief The accumulated JSON document.
         *
         * @return the document.
         */
        D_NODISCARD
        const std::string& str() const
        {
            return m_out;
        }

    private:
        /**
         * @brief Emits a comma when the previous token requires one before the
         *        next sibling.
         */
        void separate()
        {
            if (m_need_comma)
            {
                m_out.push_back(',');
            }

            return;
        }

        std::string m_out;
        bool        m_need_comma;
    };

    /**
     * @brief Appends the UTF-8 encoding of a code point of the Basic
     *        Multilingual Plane (below 0x10000): one, two or three octets.
     *
     * @param[in,out] _out   the string appended to.
     * @param[in]     _code  the code point, below 0x10000.
     */
    inline
    void
    append_utf8(
        std::string& _out,
        int          _code
    )
    {
        // the encoding's length follows the code point's size
        if (_code < 0x80)
        {
            _out.push_back(static_cast<char>(_code));
        }
        else if (_code < 0x800)
        {
            _out.push_back(static_cast<char>(0xC0 | (_code >> 6)));
            _out.push_back(static_cast<char>(0x80 | (_code & 0x3F)));
        }
        else
        {
            _out.push_back(static_cast<char>(0xE0 | (_code >> 12)));
            _out.push_back(static_cast<char>(0x80 | ((_code >> 6) & 0x3F)));
            _out.push_back(static_cast<char>(0x80 | (_code & 0x3F)));
        }

        return;
    }

    /**
     * @brief For a \u escape whose four hex digits start at `_i`, appends the
     *        code point as UTF-8 and moves `_i` past the digits.
     *
     * @param[in]     _s      the text.
     * @param[in,out] _i      where the four hex digits start; moved past them
     *                        when there are four.
     * @param[in,out] _value  the string the code point is appended to.
     *
     * Without four hex digits the escape stands for a plain 'u', and `_i`
     * stays.
     */
    inline
    void
    read_unicode_escape(
        const std::string& _s,
        std::size_t&       _i,
        std::string&       _value
    )
    {
        int code = 0;

        // four characters must remain
        if ((_i + 4) > _s.size())
        {
            _value.push_back('u');

            return;
        }

        // each of them a hex digit
        for (std::size_t k = 0; k < 4u; ++k)
        {
            const int d = ::d_net_hex_value(_s[_i + k]);

            if (d < 0)
            {
                _value.push_back('u');

                return;
            }

            code = (code << 4) | d;
        }

        _i += 4;
        append_utf8(_value,
                    code);

        return;
    }

    /**
     * @brief Decodes the escape whose letter is at `_i`, moving `_i` past it; a
     *        letter JSON does not define stands for itself.
     *
     * @param[in]     _s      the text.
     * @param[in,out] _i      where the escape's letter is; moved past it.
     * @param[in,out] _value  the string the decoded character is appended to.
     */
    inline
    void
    read_escape(
        const std::string& _s,
        std::size_t&       _i,
        std::string&       _value
    )
    {
        const char e = _s[_i++];

        switch (e)
        {
            case '"':  _value.push_back('"');  break;
            case '\\': _value.push_back('\\'); break;
            case '/':  _value.push_back('/');  break;
            case 'b':  _value.push_back('\b'); break;
            case 'f':  _value.push_back('\f'); break;
            case 'n':  _value.push_back('\n'); break;
            case 'r':  _value.push_back('\r'); break;
            case 't':  _value.push_back('\t'); break;
            case 'u':
                read_unicode_escape(_s,
                                    _i,
                                    _value);
                break;
            default:
                _value.push_back(e);
                break;
        }

        return;
    }

    /**
     * @brief Reads a JSON string literal from `_s` beginning at `_pos` (which
     *        must index the opening quote), decoding escapes into `_out` and
     *        setting `_end` to the index just past the closing quote.
     *
     * @param[in]  _s    the text.
     * @param[in]  _pos  the opening quote's index.
     * @param[out] _out  receives the decoded string.
     * @param[out] _end  receives the index just past the closing quote.
     * @return true when a literal was read; false for a malformed or
     *         unterminated one.
     *
     * \uXXXX escapes are decoded to UTF-8 for the Basic Multilingual Plane
     * (surrogate pairs are passed through as their raw code units, which is
     * sufficient for the scalar fields read here).
     */
    inline
    bool
    read_json_string(
        const std::string& _s,
        std::size_t        _pos,
        std::string&       _out,
        std::size_t&       _end
    )
    {
        // require the opening quote
        if ( (_pos >= _s.size()) ||
             (_s[_pos] != '"') )
        {
            return false;
        }

        std::string value;
        std::size_t i = _pos + 1;

        // consume characters until the unescaped closing quote
        while (i < _s.size())
        {
            const char c = _s[i++];

            if (c == '"')
            {
                _out.swap(value);
                _end = i;

                return true;
            }

            // an escape, unless the backslash is the last character
            if ( (c == '\\') &&
                 (i < _s.size()) )
            {
                read_escape(_s,
                            i,
                            value);
            }
            else
            {
                value.push_back(c);
            }
        }

        return false;
    }

    /**
     * @brief From `_from`, finds the first occurrence of `"key"` used as a key
     *        (i.e. followed by ':') and reads its string value.
     *
     * @param[in]  _s     the JSON text.
     * @param[in]  _key   the key.
     * @param[in]  _from  where the search starts.
     * @param[out] _out   receives the value.
     * @return true when a key and its string were found; false otherwise.
     *
     * This is a targeted reader, not a full JSON parser; it is adequate for the
     * unique top-level scalar fields the response surface exposes.
     */
    inline
    bool
    string_value_at_key(
        const std::string& _s,
        const std::string& _key,
        std::size_t        _from,
        std::string&       _out
    )
    {
        const std::string needle = "\"" + _key + "\"";
        std::size_t       pos    = _s.find(needle,
                                           _from);

        // scan each candidate key occurrence
        while (pos != std::string::npos)
        {
            std::size_t i = pos + needle.size();

            // skip insignificant whitespace before the ':'
            while ( (i < _s.size()) &&
                    (::d_net_ascii_is_space(_s[i])) )
            {
                ++i;
            }

            // a ':' confirms this is a key, not a matching string value
            if ( (i < _s.size()) &&
                 (_s[i] == ':') )
            {
                ++i;

                // skip whitespace before the value
                while ( (i < _s.size()) &&
                        (::d_net_ascii_is_space(_s[i])) )
                {
                    ++i;
                }

                if ( (i < _s.size()) &&
                     (_s[i] == '"') )
                {
                    std::size_t end = 0;

                    if (read_json_string(_s,
                                         i,
                                         _out,
                                         end))
                    {
                        return true;
                    }
                }
            }

            pos = _s.find(needle,
                          pos + needle.size());
        }

        return false;
    }

    /**
     * @brief The first string value for a key.
     *
     * @param[in] _s    the JSON text.
     * @param[in] _key  the key.
     * @return the value; "" when there is none.
     */
    inline
    std::string
    json_string(
        const std::string& _s,
        const std::string& _key
    )
    {
        std::string out;

        return string_value_at_key(_s,
                                   _key,
                                   0,
                                   out) ? out : std::string();
    }

    /**
     * @brief The first string value for `_key` occurring AFTER the first
     *        appearance of `"_anchor"` (used to reach a nested field such as
     *        the subtype inside an error object), or "".
     *
     * @param[in] _s       the JSON text.
     * @param[in] _anchor  the key whose first appearance the search starts
     *                     after.
     * @param[in] _key     the key.
     * @return the value; "" when there is none.
     */
    inline
    std::string
    json_string_after(
        const std::string& _s,
        const std::string& _anchor,
        const std::string& _key
    )
    {
        const std::string anchor = "\"" + _anchor + "\"";
        const std::size_t pos    = _s.find(anchor);

        if (pos == std::string::npos)
        {
            return std::string();
        }

        std::string out;

        return string_value_at_key(_s,
                                   _key,
                                   pos,
                                   out) ? out : std::string();
    }

    /**
     * @brief Concatenates the string values of EVERY `"key":` occurrence (used
     *        to join the text of all response content blocks).
     *
     * @param[in] _s    the JSON text.
     * @param[in] _key  the key.
     * @return the values, joined; empty when the key never appears as a key.
     */
    inline
    std::string
    concat_string_values(
        const std::string& _s,
        const std::string& _key
    )
    {
        const std::string needle = "\"" + _key + "\"";
        std::string       result;
        std::size_t       from = 0;

        // walk every key occurrence, appending each string value
        for (;;)
        {
            const std::size_t pos = _s.find(needle,
                                            from);

            if (pos == std::string::npos)
            {
                break;
            }

            std::size_t i = pos + needle.size();

            // skip whitespace before ':'
            while ( (i < _s.size()) &&
                    (::d_net_ascii_is_space(_s[i])) )
            {
                ++i;
            }

            if ( (i < _s.size()) &&
                 (_s[i] == ':') )
            {
                ++i;

                while ( (i < _s.size()) &&
                        (::d_net_ascii_is_space(_s[i])) )
                {
                    ++i;
                }

                if ( (i < _s.size()) &&
                     (_s[i] == '"') )
                {
                    std::string piece;
                    std::size_t end = 0;

                    if (read_json_string(_s,
                                         i,
                                         piece,
                                         end))
                    {
                        result += piece;
                        from    = end;

                        continue;
                    }
                }
            }

            from = pos + needle.size();
        }

        return result;
    }

NS_END  // internal


//==============================================================================
// 2.  MESSAGES: ROLE, MESSAGE, REQUEST, RESPONSE
//==============================================================================

// DRoleType
//   enum: the author of a message in a conversation. (The type is named
// DRoleType so that message may carry a natural `role` member without the name
// colliding with the type inside class scope.)
struct DRoleType
{
    enum value
    {
        user,
        assistant
    };
};

/**
 * @brief The API token for a role.
 *
 * @param[in] _role  the role.
 * @return "user" or "assistant".
 */
D_NODISCARD inline
const char*
to_string(
    DRoleType::value _role
)
{
    switch (_role)
    {
        case DRoleType::user:      return "user";
        case DRoleType::assistant: return "assistant";
    }

    return "user";
}

// DMessage
//   struct: one conversational turn - a role plus its text content. Content is
// serialized as a JSON string (the API's shorthand for a single text block).
struct DMessage
{
    /**
     * @brief Makes an empty user message.
     */
    DMessage()
        : role(DRoleType::user),
          content()
    {}

    /**
     * @brief Makes a message of a role and its text.
     *
     * @param[in] _role     the role.
     * @param[in] _content  the text.
     */
    DMessage(
        DRoleType::value   _role,
        const std::string& _content
    )
        : role(_role),
          content(_content)
    {}

    DRoleType::value role;
    std::string      content;
};

/**
 * @brief Makes a user-authored message.
 *
 * @param[in] _content  its text.
 * @return the message.
 */
D_NODISCARD inline
DMessage
user_message(
    const std::string& _content
)
{
    return DMessage(DRoleType::user,
                    _content);
}

/**
 * @brief Makes an assistant-authored message.
 *
 * @param[in] _content  its text.
 * @return the message.
 */
D_NODISCARD inline
DMessage
assistant_message(
    const std::string& _content
)
{
    return DMessage(DRoleType::assistant,
                    _content);
}

// DMessageRequest
//   struct: the parameters of a Messages API call. `model`, `max_tokens`, and
// at least one message are required; the remaining fields are omitted from the
// serialized body when left at their unset sentinels (negative numbers / empty
// containers).
struct DMessageRequest
{
    /**
     * @brief Makes a request of default_model and 1024 tokens, with no
     *        messages, no system prompt, the sampling controls and stop
     *        sequences unset, and no streaming.
     */
    DMessageRequest()
        : model(default_model),
          messages(),
          system(),
          max_tokens(1024),
          temperature(-1.0),
          top_p(-1.0),
          top_k(-1),
          stop_sequences(),
          stream(false)
    {}

    /**
     * @brief Appends a message.
     *
     * @param[in] _role     its role.
     * @param[in] _content  its text.
     * @return *this, for chaining.
     */
    DMessageRequest& add_message(
        DRoleType::value   _role,
        const std::string& _content
    )
    {
        messages.push_back(DMessage(_role,
                                    _content));

        return *this;
    }

    /**
     * @brief Appends a user turn.
     *
     * @param[in] _content  its text.
     * @return *this, for chaining.
     */
    DMessageRequest& add_user(
        const std::string& _content
    )
    {
        return add_message(DRoleType::user,
                           _content);
    }

    /**
     * @brief Appends an assistant turn.
     *
     * @param[in] _content  its text.
     * @return *this, for chaining.
     */
    DMessageRequest& add_assistant(
        const std::string& _content
    )
    {
        return add_message(DRoleType::assistant,
                           _content);
    }

    /**
     * @brief Serializes this request to the JSON body the Messages API expects.
     *
     * @return the body.
     */
    D_NODISCARD
    std::string to_json() const
    {
        internal::DJsonWriter w;

        w.begin_object();

        w.key("model");
        w.value(model);

        w.key("max_tokens");
        w.value_int(max_tokens);

        // optional top-level system prompt
        if (!system.empty())
        {
            w.key("system");
            w.value(system);
        }

        // the conversation, then the sampling controls that are set
        write_messages(w);
        write_sampling(w);

        // streaming toggle (only emitted when enabled)
        if (stream)
        {
            w.key("stream");
            w.value_bool(true);
        }

        w.end_object();

        return w.str();
    }

    std::string              model;
    std::vector<DMessage>    messages;
    std::string              system;          // omitted when empty
    int                      max_tokens;
    double                   temperature;     // omitted when < 0
    double                   top_p;           // omitted when < 0
    int                      top_k;           // omitted when < 0
    std::vector<std::string> stop_sequences;  // omitted when empty
    bool                     stream;

private:
    /**
     * @brief The conversation, as to_json's "messages" array.
     *
     * @param[in,out] _writer  the writer, inside the object.
     */
    void write_messages(
        internal::DJsonWriter& _writer
    ) const
    {
        _writer.key("messages");
        _writer.begin_array();

        // each turn as its role and content
        for (std::size_t i = 0; i < messages.size(); ++i)
        {
            _writer.begin_object();
            _writer.key("role");
            _writer.value(to_string(messages[i].role));
            _writer.key("content");
            _writer.value(messages[i].content);
            _writer.end_object();
        }

        _writer.end_array();

        return;
    }

    /**
     * @brief The optional sampling controls and stop sequences, each only when
     *        it is set.
     *
     * @param[in,out] _writer  the writer, inside the object.
     */
    void write_sampling(
        internal::DJsonWriter& _writer
    ) const
    {
        // optional sampling controls
        if (temperature >= 0.0)
        {
            _writer.key("temperature");
            _writer.value_double(temperature);
        }

        if (top_p >= 0.0)
        {
            _writer.key("top_p");
            _writer.value_double(top_p);
        }

        if (top_k >= 0)
        {
            _writer.key("top_k");
            _writer.value_int(top_k);
        }

        // optional stop sequences
        if (!stop_sequences.empty())
        {
            _writer.key("stop_sequences");
            _writer.begin_array();

            for (std::size_t i = 0; i < stop_sequences.size(); ++i)
            {
                _writer.value(stop_sequences[i]);
            }

            _writer.end_array();
        }

        return;
    }
};

// DMessageResponse
//   struct: the outcome of a Messages API call. It carries the neutral HTTP
// response (status, headers, raw JSON body, transport error) and exposes
// targeted accessors for the fields callers most often need. The complete
// body is always available via raw() for full JSON parsing.
struct DMessageResponse
{
    /**
     * @brief Whether the call both completed transport-cleanly and returned a
     *        2xx status.
     *
     * @return true when both hold.
     */
    D_NODISCARD
    bool ok() const
    {
        return ( (http.error == DTransportError::none) &&
                 (http.ok()) );
    }

    /**
     * @brief The HTTP status code.
     *
     * @return the code; 0 when none was received.
     */
    D_NODISCARD
    int status() const
    {
        return http.status;
    }

    /**
     * @brief The library-neutral transport error.
     *
     * @return the error; none on success.
     */
    D_NODISCARD
    DTransportError::value transport() const
    {
        return http.error;
    }

    /**
     * @brief The raw JSON body of the response.
     *
     * @return the body.
     */
    D_NODISCARD
    const std::string& raw() const
    {
        return http.body;
    }

    /**
     * @brief The assistant's reply as the concatenation of every text content
     *        block.
     *
     * @return the text.
     *
     * Best-effort over the raw JSON; empty on an error response or when no text
     * block is present.
     */
    D_NODISCARD
    std::string text() const
    {
        return internal::concat_string_values(http.body,
                                              "text");
    }

    /**
     * @brief The response's top-level "id".
     *
     * @return the value; "" when there is none.
     */
    D_NODISCARD
    std::string id() const
    {
        return internal::json_string(http.body,
                                     "id");
    }

    /**
     * @brief The response's top-level "model".
     *
     * @return the value; "" when there is none.
     */
    D_NODISCARD
    std::string model() const
    {
        return internal::json_string(http.body,
                                     "model");
    }

    /**
     * @brief The response's top-level "stop_reason".
     *
     * @return the value; "" when there is none.
     */
    D_NODISCARD
    std::string stop_reason() const
    {
        return internal::json_string(http.body,
                                     "stop_reason");
    }

    /**
     * @brief Whether the call did not succeed (transport failure or a non-2xx
     *        status, which for this API carries an error document).
     *
     * @return true when it did not.
     */
    D_NODISCARD
    bool is_error() const
    {
        return !ok();
    }

    /**
     * @brief The API error subtype (e.g. "invalid_request_error") read from the
     *        error object, or "".
     *
     * @return the subtype; "" when there is none.
     */
    D_NODISCARD
    std::string error_type() const
    {
        return internal::json_string_after(http.body,
                                           "error",
                                           "type");
    }

    /**
     * @brief The API error message read from the error object, or "".
     *
     * @return the message; "" when there is none.
     */
    D_NODISCARD
    std::string error_message() const
    {
        return internal::json_string_after(http.body,
                                           "error",
                                           "message");
    }

    DResponse http;
};


//==============================================================================
// 3.  SERVER-SENT-EVENTS PARSER
//==============================================================================

// DSseParser
//   class: an incremental parser for the text/event-stream framing the
// streaming Messages API emits. Bytes are handed in via feed() as they arrive;
// each completed event (terminated by a blank line) invokes the callback with
// the event name and the accumulated data payload. The callback returns false
// to request that streaming stop (surfaced as DTransportError::canceled).
class DSseParser
{
public:
    // event_fn
    //   type: the per-event callback - (event_name, data) -> keep_going.
    typedef re_std::function<bool(const std::string&,
                                  const std::string&)> event_fn;

    /**
     * @brief Makes a parser that hands each completed event to the consumer.
     *
     * @param[in] _on_event  the consumer, copied; it returns false to stop the
     *                       stream.
     */
    explicit
    DSseParser(
        event_fn _on_event
    )
        : m_on_event(_on_event),
          m_buffer(),
          m_event(),
          m_data(),
          m_stopped(false)
    {}

    /**
     * @brief Consumes a chunk of stream bytes, dispatching any events it
     *        completes.
     *
     * @param[in] _data    the chunk.
     * @param[in] _length  the chunk's length, in bytes.
     * @return true to go on; false once the consumer asked to stop.
     */
    bool feed(
        const char* _data,
        std::size_t _length
    )
    {
        // honor an earlier stop request
        if (m_stopped)
        {
            return false;
        }

        m_buffer.append(_data,
                        _length);

        // process every complete line currently buffered, CRLF or LF
        for (;;)
        {
            const ::dj_pack_text held  = { m_buffer.data(),
                                          m_buffer.size() };
            ::dj_net_line        found = { { D_NULLPTR, 0u }, 0u, false };

            // the rest waits for its LF
            if (!::d_net_line_find(held,
                                   0u,
                                   &found))
            {
                break;
            }

            const std::string line(found.text.data,
                                   found.text.length);

            m_buffer.erase(0,
                           found.size);

            // a blank line terminates the current event
            if (line.empty())
            {
                if (!dispatch())
                {
                    m_stopped = true;

                    return false;
                }

                continue;
            }

            // a leading ':' marks a comment line
            if (line[0] == ':')
            {
                continue;
            }

            handle_field(line);
        }

        return true;
    }

    /**
     * @brief Flushes any final unterminated event at end of stream.
     *
     * @return true to go on; false if the consumer asked to stop.
     */
    bool finish()
    {
        if (m_stopped)
        {
            return false;
        }

        return dispatch();
    }

    /**
     * @brief Whether the consumer has requested a stop.
     *
     * @return true once it has.
     */
    D_NODISCARD
    bool stopped() const
    {
        return m_stopped;
    }

private:
    /**
     * @brief Applies one "field: value" line to the pending event.
     *
     * @param[in] _line  the line, its line end removed.
     */
    void handle_field(
        const std::string& _line
    )
    {
        const std::size_t colon = _line.find(':');

        std::string field;
        std::string value;

        // split on the first ':'; a line without one is a bare field name
        if (colon == std::string::npos)
        {
            field = _line;
        }
        else
        {
            field = _line.substr(0,
                                 colon);

            std::size_t vstart = colon + 1;

            // a single leading space after ':' is not part of the value
            if ( (vstart < _line.size()) &&
                 (_line[vstart] == ' ') )
            {
                ++vstart;
            }

            value = _line.substr(vstart);
        }

        // accumulate the event name and data payload
        if (field == "event")
        {
            m_event = value;
        }
        else if (field == "data")
        {
            if (!m_data.empty())
            {
                m_data.push_back('\n');
            }

            m_data += value;
        }

        // "id" and "retry" fields are recognized by SSE but unused here

        return;
    }

    /**
     * @brief Delivers the pending event (if any) and resets the accumulators.
     *
     * @return true to go on; false when the consumer asked to stop.
     */
    bool dispatch()
    {
        // nothing pending -> nothing to do
        if ( (m_event.empty()) &&
             (m_data.empty()) )
        {
            return true;
        }

        std::string ev;
        std::string da;
        ev.swap(m_event);
        da.swap(m_data);

        // no callback keeps the stream going
        return (!m_on_event.empty()) ? m_on_event(ev,
                                                  da)
                                     : true;
    }

    event_fn    m_on_event;
    std::string m_buffer;
    std::string m_event;
    std::string m_data;
    bool        m_stopped;
};


//==============================================================================
// 4.  CLIENT + CONVENIENCE
//==============================================================================

// DClient
//   class: a configured entry point to the Messages API. Holds the API key and
// endpoint/version settings plus the transport options, and turns a
// DMessageRequest into an HTTP exchange (buffered via send(), or streamed via
// stream()).
class DClient
{
private:
    // DSseFeeder
    //   struct: stream()'s sink: hands each body chunk to the SSE parser.
    struct DSseFeeder
    {
        /**
         * @brief Makes the sink over a parser.
         *
         * @param[in,out] _parser  the parser, borrowed.
         */
        explicit
        DSseFeeder(
            DSseParser* _parser
        )
            : parser(_parser)
        {}

        /**
         * @brief Hands one body chunk to the parser.
         *
         * @param[in] _data    the chunk.
         * @param[in] _length  the chunk's length, in bytes.
         * @return the parser's answer: true to go on.
         */
        bool operator()(
            const char* _data,
            std::size_t _length
        ) const
        {
            return parser->feed(_data,
                                _length);
        }

        DSseParser* parser;
    };

public:
    /**
     * @brief Makes a client of an API key, a base URL and an API version, with
     *        the transport's default options and no beta or extra headers.
     *
     * @param[in] _api_key   the API key, sent as x-api-key.
     * @param[in] _base_url  the base URL; api_base_url by default.
     * @param[in] _version   the anthropic-version; default_version by default.
     */
    explicit
    DClient(
        const std::string& _api_key,
        const std::string& _base_url = api_base_url,
        const std::string& _version  = default_version
    )
        : m_api_key(_api_key),
          m_base_url(_base_url),
          m_version(_version),
          m_beta(),
          m_options(),
          m_extra_headers()
    {}

    /**
     * @brief Sets the anthropic-beta header value (empty to clear).
     *
     * @param[in] _beta  the value; empty clears it.
     * @return *this, for chaining.
     */
    DClient& set_beta(
        const std::string& _beta
    )
    {
        m_beta = _beta;

        return *this;
    }

    /**
     * @brief Adds/overrides a default request header applied to every call.
     *
     * @param[in] _name   the header's name.
     * @param[in] _value  its value.
     * @return *this, for chaining.
     */
    DClient& add_header(
        const std::string& _name,
        const std::string& _value
    )
    {
        set_header(m_extra_headers,
                   _name,
                   _value);

        return *this;
    }

    /**
     * @brief Mutable access to the transport options (timeouts, TLS
     *        verification, verbosity, ...).
     *
     * @return the options.
     */
    D_NODISCARD
    curl::DOptions& options()
    {
        return m_options;
    }

    // options (const)
    //   function: read-only access to the transport options.
    /**
     * @brief
     *
     * @return the options.
     */
    D_NODISCARD
    const curl::DOptions& options() const
    {
        return m_options;
    }

    /**
     * @brief Assembles the neutral net::DRequest (URL, auth/version/content
     *        headers, any defaults, and the serialized body) for a
     *        DMessageRequest.
     *
     * @param[in] _request  the request.
     * @return the HTTP request.
     */
    D_NODISCARD
    DRequest build_request(
        const DMessageRequest& _request
    ) const
    {
        DRequest req;

        req.method = net::DHttpMethod::post;
        req.url    = m_base_url + messages_path;

        req.set_header(header_api_key,
                       m_api_key);
        req.set_header(header_version,
                       m_version);
        req.set_header(http_field::content_type,
                       http_media::json);

        // optional beta opt-in header
        if (!m_beta.empty())
        {
            req.set_header(header_beta,
                           m_beta);
        }

        // caller-supplied default headers
        for (std::size_t i = 0; i < m_extra_headers.size(); ++i)
        {
            set_header(req.headers,
                       m_extra_headers[i].first,
                       m_extra_headers[i].second);
        }

        req.body = _request.to_json();

        return req;
    }

    /**
     * @brief Performs a buffered (non-streaming) Messages call and returns the
     *        wrapped response.
     *
     * @param[in] _request  the request.
     * @return the response, its transport error and status inside it.
     */
    D_NODISCARD
    DMessageResponse send(
        const DMessageRequest& _request
    ) const
    {
        DMessageResponse out;

        const DRequest req = build_request(_request);
        out.http = curl::perform(req,
                                 m_options);

        return out;
    }

    /**
     * @brief Performs a streaming Messages call, forwarding each SSE event as
     *        it arrives.
     *
     * @param[in]  _request   the request; sent with stream on, whatever its
     *                        flag says.
     * @param[in]  _on_event  takes each event; returns false to stop early.
     * @param[out] _meta      the response's status and headers; the body goes
     *                        to `_on_event`, and is not kept.
     * @return DTransportError::none, or the transport's error.
     */
    D_NODISCARD
    DTransportError::value stream(
        const DMessageRequest&      _request,
        const DSseParser::event_fn& _on_event,
        DMessageResponse&           _meta
    ) const
    {
        DMessageRequest streamed = _request;
        streamed.stream = true;

        const DRequest req = build_request(streamed);

        DSseParser parser(_on_event);

        // bridge libcurl body chunks into the SSE parser
        const curl::DBodySink sink = DSseFeeder(&parser);

        const DTransportError::value err = curl::perform_stream(req,
                                                                sink,
                                                                _meta.http,
                                                                m_options);

        parser.finish();

        return err;
    }

private:
    std::string    m_api_key;
    std::string    m_base_url;
    std::string    m_version;
    std::string    m_beta;
    curl::DOptions m_options;
    DHeaderList    m_extra_headers;
};

/**
 * @brief One-shot convenience - send a single user prompt with a default client
 *        and return the response.
 *
 * @param[in] _api_key     the API key.
 * @param[in] _prompt      the prompt.
 * @param[in] _model       the model.
 * @param[in] _max_tokens  the most tokens the reply may run to.
 * @return the response.
 *
 * `_model` defaults to default_model.
 */
D_NODISCARD inline
DMessageResponse
quick_message(
    const std::string& _api_key,
    const std::string& _prompt,
    const std::string& _model      = default_model,
    int                _max_tokens = 1024
)
{
    const DClient c(_api_key);

    DMessageRequest req;
    req.model      = _model;
    req.max_tokens = _max_tokens;
    req.add_user(_prompt);

    return c.send(req);
}

NS_END  // claude
NS_END  // vendor
NS_END  // net
NS_END  // djinterp


#endif  // DJINTERP_NET_API_CLAUDE_HPP
