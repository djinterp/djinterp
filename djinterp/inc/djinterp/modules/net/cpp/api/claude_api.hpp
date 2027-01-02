/*******************************************************************************
* djinterp [net]                                                  claude_api.hpp
*
*   Higher-level programmatic-workflow layer for Anthropic's Claude, built on
* the typed synchronous surface in claude.hpp. Its centerpiece is the Message
* Batches API - the supported path for queueing large volumes of requests for
* asynchronous, server-side processing (at reduced cost) rather than driving
* the interactive product. It also provides a small sequential conversation
* runner for dependent multi-turn workloads.
*
* CONTENTS:
*   0.  batches endpoint constant
*   I.   json_int (added to claude::internal; reuses the readers in claude.hpp)
*   namespace djinterp::net::vendor::claude::batch
*     II.  DProcessingState, DRequestCounts, result_type (+ string helpers)
*     III. status  (a batch object view over its JSON)
*     IV.  result  (one line of the JSONL results file) + parsing/indexing
*     V.   item (custom_id + params) + create-body serialization + helpers
*     VI.  DPollConfig, outcome
*     VII. client - create / retrieve / cancel / delete / list / results /
*          poll / submit_and_wait
*   namespace djinterp::net::vendor::claude::queue
*     VIII. run_conversation - linear dependent-turn runner over claude::DClient
*
*   WHY BATCHES: a batch request is exactly {custom_id, params} where params is
* the same object claude::DMessageRequest::to_json() already emits, so this
* layer is a thin wrapper - submit a queue, poll (most batches finish within
* an hour; 24-hour ceiling), then stream the JSONL results and reconcile them
* by custom_id (batch results are not returned in submission order).
*
*   Requires:  api/claude.hpp (and therefore curl.hpp + libcurl);
*              C++98 and later. The polling wait sleeps through dmutex.h's
*              d_thread_sleep (link dmutex.c), and the enumerations are
*              scoped in structs (decision 3.4): result_type::value.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/api/claude_api.hpp"
*     namespace batch = net::vendor::claude::batch;
*     batch::DClient b(api_key);
*     batch::DOutcome o = b.submit_and_wait(items);  // batch::DItem each
*   or create, poll and results one step at a time; queue::run_conversation runs
* dependent turns in order.
*
* OPTIONS
* -------
*   Each wait's DPollConfig: interval_ms and max_wait_ms. Each item's custom_id
* and params, a DMessageRequest.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. claude.hpp's.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/api/claude_api.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.17
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  CONSTANTS
    ---------
1.  INTEGER JSON READER
    -------------------
2.  PROCESSING STATE / COUNTS / RESULT TYPE
    ---------------------------------------
3.  STATUS
    ------
4.  RESULT
    ------
5.  ITEM + CREATE-BODY SERIALIZATION
    --------------------------------
6.  POLL CONFIG + OUTCOME
    ---------------------
7.  CLIENT
    ------
8.  SEQUENTIAL DEPENDENT-TURN RUNNER
    --------------------------------
*/

#ifndef DJINTERP_NET_API_CLAUDE_API_HPP
#define DJINTERP_NET_API_CLAUDE_API_HPP 1

// std
#include <climits>  // LONG_MAX
#include <cstddef>  // std::size_t
#include <cstdio>   // std::sprintf
#include <ctime>    // timespec
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp - typed synchronous Claude surface (pulls curl.hpp and http.hpp)
// djinterp
#include "../../../../c/sync/dmutex.h"  // d_thread_sleep, for the polling wait
#include "../../c/net_common.h"         // d_net_ascii_is_*
#include "../../c/codec/codec_line.h"   // d_net_line_next, d_net_line_chomp
#include "./claude.hpp"                 // DClient, DMessageRequest,
                                        // json helpers

NS_DJINTERP
NS_NET
D_NAMESPACE(D_KEYWORD_VENDOR)
D_NAMESPACE(D_KEYWORD_CLAUDE)


//==============================================================================
// 0.  CONSTANTS
//==============================================================================

// batches_path
//   constant: the Message Batches API resource path.
D_CONSTEXPR const char* const batches_path = "/v1/messages/batches";


//==============================================================================
// 1.  INTEGER JSON READER
//==============================================================================
// added to claude::internal.

NS_INTERNAL

    /**
     * @brief From `_s`, finds the first occurrence of `"key"` used as a key
     *        (followed by ':') whose value is an integer, decodes it into
     *        `_out`, and returns true.
     *
     * @param[in]  _s     the JSON text.
     * @param[in]  _key   the key.
     * @param[in]  _from  where the search starts.
     * @param[out] _out   receives the integer.
     * @return true when a key and its integer were found; false otherwise.
     *
     * An optional leading '+'/'-' is honored, and a number past LONG_MAX either
     * way stops at it. A targeted reader matching the string helpers in
     * claude.hpp - adequate for the small, uniquely-named numeric fields
     * (request counts) this layer reads.
     */
    inline
    bool
    json_int_value(
        const std::string& _s,
        const std::string& _key,
        std::size_t        _from,
        long&              _out
    )
    {
        const std::string needle = "\"" + _key + "\"";
        std::size_t       pos    = _s.find(needle,
                                           _from);

        // scan each candidate key occurrence
        while (pos != std::string::npos)
        {
            std::size_t i = pos + needle.size();

            // skip whitespace before the ':'
            while ( (i < _s.size()) &&
                    (::d_net_ascii_is_space(_s[i])) )
            {
                ++i;
            }

            // confirm this is a key by the following ':'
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

                bool negative = false;

                // optional sign
                if ( (i < _s.size())    &&
                     ( (_s[i] == '-') ||
                       (_s[i] == '+') ) )
                {
                    negative = (_s[i] == '-');
                    ++i;
                }

                // require at least one digit
                if ( (i < _s.size()) &&
                     (::d_net_ascii_is_digit(_s[i])) )
                {
                    long value = 0;

                    // each digit, checked for overflow before it is added
                    while ( (i < _s.size()) &&
                            (::d_net_ascii_is_digit(_s[i])) )
                    {
                        const int digit = _s[i] - '0';

                        value = (value > ((LONG_MAX - digit) / 10))
                                    ? LONG_MAX
                                    : ((value * 10) + digit);
                        ++i;
                    }

                    _out = negative ? -value : value;

                    return true;
                }
            }

            pos = _s.find(needle,
                          pos + needle.size());
        }

        return false;
    }

    /**
     * @brief The first integer value for a key.
     *
     * @param[in] _s         the JSON text.
     * @param[in] _key       the key.
     * @param[in] _fallback  what to give when there is none.
     * @return the value; `_fallback` when there is none.
     */
    inline
    long
    json_int(
        const std::string& _s,
        const std::string& _key,
        long               _fallback = 0
    )
    {
        long value = 0;

        return json_int_value(_s,
                              _key,
                              0,
                              value) ? value : _fallback;
    }

NS_END  // internal

D_NAMESPACE(batch)


//==============================================================================
// 2.  PROCESSING STATE / COUNTS / RESULT TYPE
//==============================================================================

// DProcessingState
//   enum: the stage a Message Batch is in. `unknown` covers an unrecognized or
// absent status string.
struct DProcessingState
{
    enum value
    {
        unknown = 0,
        in_progress,
        canceling,
        ended
    };
};

/**
 * @brief The API token for a processing state.
 *
 * @param[in] _state  the state.
 * @return "in_progress", "canceling" or "ended"; "" for unknown.
 */
D_NODISCARD inline
const char*
to_string(
    DProcessingState::value _state
)
{
    switch (_state)
    {
        case DProcessingState::in_progress: return "in_progress";
        case DProcessingState::canceling:   return "canceling";
        case DProcessingState::ended:       return "ended";
        case DProcessingState::unknown:     return "";
    }

    return "";
}

/**
 * @brief Maps a status token to a DProcessingState.
 *
 * @param[in] _token  the token.
 * @return the state; DProcessingState::unknown for a token it does not know.
 */
D_NODISCARD inline
DProcessingState::value
processing_state_from_string(
    const std::string& _token
)
{
    if (_token == "in_progress")
    {
        return DProcessingState::in_progress;
    }

    if (_token == "canceling")
    {
        return DProcessingState::canceling;
    }

    if (_token == "ended")
    {
        return DProcessingState::ended;
    }

    return DProcessingState::unknown;
}

// DRequestCounts
//   struct: the tally of per-request outcomes reported on a batch object.
struct DRequestCounts
{
    /**
     * @brief Makes a tally of nothing: every count 0.
     */
    DRequestCounts()
        : processing(0),
          succeeded(0),
          errored(0),
          canceled(0),
          expired(0)
    {}

    /**
     * @brief The sum of all counted requests.
     *
     * @return the sum.
     */
    D_NODISCARD
    long total() const
    {
        return processing + succeeded + errored + canceled + expired;
    }

    long processing;
    long succeeded;
    long errored;
    long canceled;
    long expired;
};

// result_type
//   enum: the outcome of a single request within a completed batch. `unknown`
// covers an unrecognized type string.
struct result_type
{
    enum value
    {
        unknown = 0,
        succeeded,
        errored,
        canceled,
        expired
    };
};

/**
 * @brief The API token for a result type.
 *
 * @param[in] _type  the type.
 * @return "succeeded", "errored", "canceled" or "expired"; "" for unknown.
 */
D_NODISCARD inline
const char*
to_string(
    result_type::value _type
)
{
    switch (_type)
    {
        case result_type::succeeded: return "succeeded";
        case result_type::errored:   return "errored";
        case result_type::canceled:  return "canceled";
        case result_type::expired:   return "expired";
        case result_type::unknown:   return "";
    }

    return "";
}

/**
 * @brief Maps a result-type token to a result_type.
 *
 * @param[in] _token  the token.
 * @return the type; result_type::unknown for a token it does not know.
 */
D_NODISCARD inline
result_type::value
result_type_from_string(
    const std::string& _token
)
{
    if (_token == "succeeded")
    {
        return result_type::succeeded;
    }

    if (_token == "errored")
    {
        return result_type::errored;
    }

    if (_token == "canceled")
    {
        return result_type::canceled;
    }

    if (_token == "expired")
    {
        return result_type::expired;
    }

    return result_type::unknown;
}


//==============================================================================
// 3.  STATUS
//==============================================================================

// DStatus
//   struct: the outcome of a batch lifecycle call (create / retrieve / cancel).
// It carries the neutral HTTP response and reads the batch object's fields on
// demand from the JSON body. The complete body is available via raw().
struct DStatus
{
    /**
     * @brief Whether the call completed transport-cleanly with a 2xx status
     *        (i.e. the batch object was returned).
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
    int http_status() const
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
     * @brief The raw JSON body: the batch object, or an error document.
     *
     * @return the body.
     */
    D_NODISCARD
    const std::string& raw() const
    {
        return http.body;
    }

    /**
     * @brief The batch id (e.g. "msgbatch_..."), or "".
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
     * @brief The raw processing-status token ("in_progress" / "canceling" /
     *        "ended"), or "".
     *
     * @return the value; "" when there is none.
     */
    D_NODISCARD
    std::string processing_status() const
    {
        return internal::json_string(http.body,
                                     "processing_status");
    }

    /**
     * @brief The processing status as an enum.
     *
     * @return the state; unknown when the token is not one it knows.
     */
    D_NODISCARD
    DProcessingState::value state() const
    {
        return processing_state_from_string(processing_status());
    }

    /**
     * @brief Whether processing has finished and results are ready.
     *
     * @return true when processing has ended.
     */
    D_NODISCARD
    bool is_ended() const
    {
        return (processing_status() == "ended");
    }

    /**
     * @brief Whether the batch is still in progress or canceling.
     *
     * @return true while it is in_progress or canceling.
     */
    D_NODISCARD
    bool is_processing() const
    {
        const std::string s = processing_status();

        return ( (s == "in_progress") ||
                 (s == "canceling") );
    }

    /**
     * @brief The DRequestCounts tally parsed from the batch object.
     *
     * @return the tally; 0 for each count the object lacks.
     */
    D_NODISCARD
    DRequestCounts counts() const
    {
        DRequestCounts c;
        c.processing = internal::json_int(http.body,
                                          "processing");
        c.succeeded  = internal::json_int(http.body,
                                          "succeeded");
        c.errored    = internal::json_int(http.body,
                                          "errored");
        c.canceled   = internal::json_int(http.body,
                                          "canceled");
        c.expired    = internal::json_int(http.body,
                                          "expired");

        return c;
    }

    /**
     * @brief The URL to download the JSONL results, or "" when not yet
     *        available (still processing, or the value is null).
     *
     * @return the URL; "" while it is not available.
     */
    D_NODISCARD
    std::string results_url() const
    {
        return internal::json_string(http.body,
                                     "results_url");
    }

    /**
     * @brief Whether a results URL is present.
     *
     * @return true when one is.
     */
    D_NODISCARD
    bool has_results() const
    {
        return !results_url().empty();
    }

    /**
     * @brief The batch's "created_at" timestamp.
     *
     * @return the value; "" when there is none.
     */
    D_NODISCARD
    std::string created_at() const
    {
        return internal::json_string(http.body,
                                     "created_at");
    }

    /**
     * @brief The batch's "expires_at" timestamp.
     *
     * @return the value; "" when there is none.
     */
    D_NODISCARD
    std::string expires_at() const
    {
        return internal::json_string(http.body,
                                     "expires_at");
    }

    /**
     * @brief The batch's "ended_at" timestamp.
     *
     * @return the value; "" when there is none.
     */
    D_NODISCARD
    std::string ended_at() const
    {
        return internal::json_string(http.body,
                                     "ended_at");
    }

    /**
     * @brief For a failed lifecycle call carrying an error document, the error
     *        subtype.
     *
     * @return the value; "" when there is none.
     */
    D_NODISCARD
    std::string error_type() const
    {
        return internal::json_string_after(http.body,
                                           "error",
                                           "type");
    }

    /**
     * @brief For a failed lifecycle call carrying an error document, the error
     *        message.
     *
     * @return the value; "" when there is none.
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
// 4.  RESULT
//==============================================================================

// DResult
//   struct: the outcome of one request within a completed batch, parsed from a
// single line of the JSONL results file. Accessors read the line's JSON on
// demand; the full line is available via raw().
struct DResult
{
    /**
     * @brief Makes an empty result: no custom_id, its type unknown, no line.
     */
    DResult()
        : custom_id(),
          type(result_type::unknown),
          line()
    {}

    /**
     * @brief Whether this request succeeded and produced a message.
     *
     * @return true for a succeeded result.
     */
    D_NODISCARD
    bool ok() const
    {
        return (type == result_type::succeeded);
    }

    /**
     * @brief The raw JSON line for this result.
     *
     * @return the line.
     */
    D_NODISCARD
    const std::string& raw() const
    {
        return line;
    }

    /**
     * @brief The assistant reply as the concatenation of every text block, for
     *        a succeeded result; "" otherwise.
     *
     * @return the text; "" for a result that did not succeed.
     */
    D_NODISCARD
    std::string text() const
    {
        return ok() ? internal::concat_string_values(line,
                                                     "text")
                    : std::string();
    }

    /**
     * @brief The message stop reason for a succeeded result, or "".
     *
     * @return the value; "" when there is none.
     */
    D_NODISCARD
    std::string stop_reason() const
    {
        return internal::json_string(line,
                                     "stop_reason");
    }

    /**
     * @brief The id of the produced message (from inside the "message" object),
     *        or "".
     *
     * @return the value; "" when there is none.
     */
    D_NODISCARD
    std::string message_id() const
    {
        return internal::json_string_after(line,
                                           "message",
                                           "id");
    }

    /**
     * @brief The model reported on the produced message, or "".
     *
     * @return the value; "" when there is none.
     */
    D_NODISCARD
    std::string model() const
    {
        return internal::json_string(line,
                                     "model");
    }

    /**
     * @brief For an errored result, the error subtype from the error object.
     *
     * @return the value; "" when there is none.
     */
    D_NODISCARD
    std::string error_type() const
    {
        return internal::json_string_after(line,
                                           "error",
                                           "type");
    }

    /**
     * @brief For an errored result, the error message from the error object.
     *
     * @return the value; "" when there is none.
     */
    D_NODISCARD
    std::string error_message() const
    {
        return internal::json_string_after(line,
                                           "error",
                                           "message");
    }

    std::string        custom_id;
    result_type::value type;
    std::string        line;  // the raw JSON for this result
};

/**
 * @brief Parses a JSONL results payload into one result per non-empty line.
 *
 * @param[in] _jsonl  the JSONL payload.
 * @return the results, in the order of their lines.
 *
 * Each line's custom_id and result type are extracted eagerly; the rest is read
 * lazily by the result accessors.
 */
D_NODISCARD inline
std::vector<DResult>
parse_results(
    const std::string& _jsonl
)
{
    std::vector<DResult> out;
    ::dj_pack_text       cursor = { _jsonl.data(),
                                   _jsonl.size() };
    ::dj_pack_text       piece  = { D_NULLPTR,
                                   0u };

    // each line, CRLF or LF, without the CRs that end it
    while (::d_net_line_next(&cursor,
                             &piece))
    {
        const ::dj_pack_text text = ::d_net_line_chomp(piece);

        // parse non-blank lines
        if (text.length > 0u)
        {
            const std::string line(text.data,
                                   text.length);
            DResult            r;

            r.line      = line;
            r.custom_id = internal::json_string(line,
                                                "custom_id");
            r.type      =
                result_type_from_string(internal::json_string(line,
                                                              "type"));

            out.push_back(r);
        }
    }

    return out;
}

/**
 * @brief A pointer to the result with the given custom_id, or null.
 *
 * @param[in] _results    the results.
 * @param[in] _custom_id  the custom_id.
 * @return the result, among `_results`; NULL when there is none.
 *
 * Since batch results are unordered, callers reconcile by custom_id.
 */
D_NODISCARD inline
const DResult*
find_result(
    const std::vector<DResult>& _results,
    const std::string&          _custom_id
)
{
    // linear search over the parsed results
    for (std::size_t i = 0; i < _results.size(); ++i)
    {
        if (_results[i].custom_id == _custom_id)
        {
            return &_results[i];
        }
    }

    return D_NULLPTR;
}


//==============================================================================
// 5.  ITEM + CREATE-BODY SERIALIZATION
//==============================================================================

// DItem
//   struct: one request in a batch - a caller-chosen custom_id plus the
// message parameters (a claude::DMessageRequest). custom_id must match
// ^[a-zA-Z0-9_-]{1,64}$ (see is_valid_custom_id) and be unique within a batch.
struct DItem
{
    /**
     * @brief Makes an empty item: no custom_id, a default request.
     */
    DItem()
        : custom_id(),
          params()
    {}

    /**
     * @brief Makes an item of a custom_id and its request.
     *
     * @param[in] _custom_id  the custom_id.
     * @param[in] _params     the request, copied.
     */
    DItem(
        const std::string&     _custom_id,
        const DMessageRequest& _params
    )
        : custom_id(_custom_id),
          params(_params)
    {}

    std::string     custom_id;
    DMessageRequest params;
};

/**
 * @brief Whether `_id` satisfies the API's custom_id constraint (1 to 64
 *        characters of ASCII letters, digits, hyphen, or underscore).
 *
 * @param[in] _id  the id.
 * @return true when it does.
 */
D_NODISCARD inline
bool
is_valid_custom_id(
    const std::string& _id
)
{
    // enforce the length bounds
    if ( (_id.empty())     ||
         (_id.size() > 64) )
    {
        return false;
    }

    // enforce the character set
    for (std::size_t i = 0; i < _id.size(); ++i)
    {
        const char c = _id[i];

        const bool allowed = ( (::d_net_ascii_is_alnum(c))  ||
                               (c == '-')                   ||
                               (c == '_') );

        if (!allowed)
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Convenience - a batch item carrying a single user prompt.
 *
 * @param[in] _custom_id   the custom_id.
 * @param[in] _prompt      the prompt.
 * @param[in] _model       the model.
 * @param[in] _max_tokens  the most tokens the reply may run to.
 * @return the item.
 *
 * Ideal for bulk independent one-shot requests.
 */
D_NODISCARD inline
DItem
user_item(
    const std::string& _custom_id,
    const std::string& _prompt,
    const std::string& _model = default_model,
    int                _max_tokens = 1024
)
{
    DMessageRequest req;
    req.model      = _model;
    req.max_tokens = _max_tokens;
    req.add_user(_prompt);

    return DItem(_custom_id,
                 req);
}

/**
 * @brief Serializes a list of items into the JSON body the create endpoint
 *        expects: { "requests": [ { "custom_id", "params" }, ... ] }.
 *
 * @param[in] _items  the items.
 * @return the body.
 *
 * The streaming flag is forced off on each item's params, since batch requests
 * are never streamed.
 */
D_NODISCARD inline
std::string
build_create_body(
    const std::vector<DItem>& _items
)
{
    internal::DJsonWriter w;

    w.begin_object();
    w.key("requests");
    w.begin_array();

    // emit each request as {custom_id, params}
    for (std::size_t i = 0; i < _items.size(); ++i)
    {
        w.begin_object();

        w.key("custom_id");
        w.value(_items[i].custom_id);

        w.key("params");

        // params must be non-streaming; embed the DMessageRequest JSON verbatim
        DMessageRequest params = _items[i].params;
        params.stream = false;
        w.value_raw(params.to_json());

        w.end_object();
    }

    w.end_array();
    w.end_object();

    return w.str();
}


//==============================================================================
// 6.  POLL CONFIG + OUTCOME
//==============================================================================

// DPollConfig
//   struct: controls the blocking poll loop. `interval_ms` is the pause
// between status checks; `max_wait_ms` caps the total wait (0 = wait until the
// batch ends or the server's 24-hour ceiling expires it).
struct DPollConfig
{
    /**
     * @brief Makes the default polling: every 60 seconds, with no deadline.
     */
    DPollConfig()
        : interval_ms(60000),
          max_wait_ms(0)
    {}

    /**
     * @brief Makes a polling of an interval and a deadline.
     *
     * @param[in] _interval_ms  the time between retrievals, in milliseconds.
     * @param[in] _max_wait_ms  how long to wait in all, in milliseconds; 0 to
     *                          wait until it ends.
     */
    DPollConfig(
        long _interval_ms,
        long _max_wait_ms
    )
        : interval_ms(_interval_ms),
          max_wait_ms(_max_wait_ms)
    {}

    long interval_ms;
    long max_wait_ms;
};

// DOutcome
//   struct: the combined result of a submit-then-wait run - the final batch
// status and the parsed per-request results (empty unless the batch ended and
// results were fetched).
struct DOutcome
{
    DStatus              final_status;
    std::vector<DResult> results;
};


//==============================================================================
// 7.  CLIENT
//==============================================================================

// DClient
//   class: a configured entry point to the Message Batches API. Holds the API
// key and endpoint/version settings plus the transport options, and drives the
// batch lifecycle (create, poll, fetch results, cancel, delete, list).
class DClient
{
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
     * @brief Adds/overrides a default request header applied to every batch API
     *        call.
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
     * @brief Mutable access to the transport options.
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
     * @brief Submits a new batch of items for asynchronous processing.
     *
     * @note The batch returned is typically in processing_status "in_progress".
     *
     * @param[in] _items  the requests, each under its custom id.
     * @return the status: ok() when the call completed cleanly with a 2xx, and
     *         the batch object, its fields read on demand; else the transport's
     *         error or the HTTP status, with the body.
     */
    D_NODISCARD
    DStatus create(
        const std::vector<DItem>& _items
    ) const
    {
        DStatus st;

        const DRequest req = base_request(net::DHttpMethod::post,
                                          batches_url(),
                                          build_create_body(_items));
        st.http = curl::perform(req,
                                m_options);

        return st;
    }

    /**
     * @brief Fetches the current state of a batch.
     *
     * @param[in] _batch_id  the batch's id.
     * @return the status: ok() when the call completed cleanly with a 2xx, and
     *         the batch object, its fields read on demand; else the transport's
     *         error or the HTTP status, with the body.
     */
    D_NODISCARD
    DStatus retrieve(
        const std::string& _batch_id
    ) const
    {
        DStatus st;

        const DRequest req = base_request(net::DHttpMethod::get,
                                          batch_url(_batch_id),
                                          std::string());
        st.http = curl::perform(req,
                                m_options);

        return st;
    }

    /**
     * @brief Asks for an in-progress batch to be canceled.
     *
     * @note The batch moves to "canceling" and then "ended", possibly with
     *       partial results.
     *
     * @param[in] _batch_id  the batch's id.
     * @return the status: ok() when the call completed cleanly with a 2xx, and
     *         the batch object, its fields read on demand; else the transport's
     *         error or the HTTP status, with the body.
     */
    D_NODISCARD
    DStatus cancel(
        const std::string& _batch_id
    ) const
    {
        DStatus st;

        const DRequest req = base_request(net::DHttpMethod::post,
                                          batch_url(_batch_id) + "/cancel",
                                          std::string());
        st.http = curl::perform(req,
                                m_options);

        return st;
    }

    /**
     * @brief Deletes a batch (which must not be in progress).
     *
     * @param[in] _batch_id  the batch's id.
     * @return the raw response.
     */
    D_NODISCARD
    DResponse delete_batch(
        const std::string& _batch_id
    ) const
    {
        const DRequest req = base_request(net::DHttpMethod::delete_,
                                          batch_url(_batch_id),
                                          std::string());

        return curl::perform(req,
                             m_options);
    }

    /**
     * @brief Lists batches in the workspace (most recent first), up to
     *        `_limit`.
     *
     * @param[in] _limit  the most batches to list; 20 by default.
     * @return the raw response, whose body is a JSON page with a "data" array
     *         of batch objects.
     */
    D_NODISCARD
    DResponse list(
        int _limit = 20
    ) const
    {
        char              digits[24] = {};
        const int         length     = std::sprintf(digits,
                                                    "%d",
                                                    _limit);
        const std::string url        =
            batches_url() + "?limit=" +
            std::string(digits,
                        static_cast<std::size_t>(length));

        const DRequest req = base_request(net::DHttpMethod::get,
                                          url,
                                          std::string());

        return curl::perform(req,
                             m_options);
    }

    /**
     * @brief Downloads and parses the JSONL results for an ended batch, given
     *        its status.
     *
     * @param[in] _status  the batch's status, as retrieve gave it.
     * @return the results; empty when no results URL is present.
     *
     * The results URL is a pre-signed download link, so it is fetched without
     * the API credentials.
     */
    D_NODISCARD
    std::vector<DResult> fetch_results(
        const DStatus& _status
    ) const
    {
        std::vector<DResult> out;

        const std::string url = _status.results_url();

        // nothing to fetch until the batch has produced results
        if (url.empty())
        {
            return out;
        }

        // the results URL is pre-signed: a bare GET, no auth headers
        DRequest req;
        req.method = net::DHttpMethod::get;
        req.url    = url;

        const DResponse r = curl::perform(req,
                                          m_options);

        return parse_results(r.body);
    }

    /**
     * @brief Convenience - retrieves a batch by id and, if it has ended,
     *        downloads and parses its results.
     *
     * @param[in] _batch_id  the batch's id.
     * @return the results; empty when it has not ended.
     */
    D_NODISCARD
    std::vector<DResult> results(
        const std::string& _batch_id
    ) const
    {
        return fetch_results(retrieve(_batch_id));
    }

    /**
     * @brief Blocks, re-checking a batch until it ends, the wait runs out, or a
     *        retrieve fails.
     *
     * @param[in] _batch_id  the batch's id.
     * @param[in] _config    how often to check, and the longest to wait, 0 for
     *                       no limit.
     * @return the last status seen: is_ended() and ok() on it tell the reasons
     *         apart.
     */
    D_NODISCARD
    DStatus poll(
        const std::string& _batch_id,
        const DPollConfig& _config = DPollConfig()
    ) const
    {
        long waited = 0;

        for (;;)
        {
            DStatus st = retrieve(_batch_id);

            // a failed retrieve ends the loop; the caller inspects st.ok()
            if (!st.ok())
            {
                return st;
            }

            // finished - results are ready
            if (st.is_ended())
            {
                return st;
            }

            // honor the optional wait budget
            if ( (_config.max_wait_ms > 0) &&
                 (waited >= _config.max_wait_ms) )
            {
                return st;
            }

            // the polling interval, slept through dmutex.h at every level
            struct timespec span = {};

            span.tv_sec  = static_cast<time_t>(_config.interval_ms / 1000L);
            span.tv_nsec = (_config.interval_ms % 1000L) * 1000000L;
            (void)::d_thread_sleep(&span,
                                   D_NULLPTR);

            waited += _config.interval_ms;
        }
    }

    /**
     * @brief The headline convenience - creates a batch from `_items`, polls
     *        until it ends, and fetches its results.
     *
     * @param[in] _items   the items.
     * @param[in] _config  how often to poll, and how long.
     * @return the outcome: the last status, and the results when the batch
     *         ended.
     *
     * On a create failure the outcome carries the failing status and no
     * results; on a poll timeout it carries the last (still-processing) status
     * and no results.
     */
    D_NODISCARD
    DOutcome submit_and_wait(
        const std::vector<DItem>& _items,
        const DPollConfig&        _config = DPollConfig()
    ) const
    {
        DOutcome out;

        // submit
        const DStatus created = create(_items);

        if (!created.ok())
        {
            out.final_status = created;

            return out;
        }

        // wait for completion
        out.final_status = poll(created.id(),
                                _config);

        // collect results once ended
        if (out.final_status.is_ended())
        {
            out.results = fetch_results(out.final_status);
        }

        return out;
    }

private:
    /**
     * @brief Builds a neutral net::DRequest for a batch endpoint, applying the
     *        standard Anthropic auth/version headers, any default headers, and
     *        - when a body is supplied - the JSON content type and body.
     *
     * @param[in] _method  the method.
     * @param[in] _url     the URL.
     * @param[in] _body    the JSON body; empty for none.
     * @return the request.
     */
    D_NODISCARD
    DRequest base_request(
        net::DHttpMethod::value _method,
        const std::string&      _url,
        const std::string&      _body
    ) const
    {
        DRequest req;

        req.method = _method;
        req.url    = _url;

        req.set_header(header_api_key,
                       m_api_key);
        req.set_header(header_version,
                       m_version);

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

        // body + content type when present
        if (!_body.empty())
        {
            req.set_header(http_field::content_type,
                           http_media::json);
            req.body = _body;
        }

        return req;
    }

    /**
     * @brief The absolute batches collection URL.
     *
     * @return the URL.
     */
    D_NODISCARD
    std::string batches_url() const
    {
        return m_base_url + batches_path;
    }

    /**
     * @brief The absolute URL of a single batch by id.
     *
     * @param[in] _batch_id  the batch's id.
     * @return the URL.
     */
    D_NODISCARD
    std::string batch_url(
        const std::string& _batch_id
    ) const
    {
        return batches_url() + "/" + _batch_id;
    }

    std::string    m_api_key;
    std::string    m_base_url;
    std::string    m_version;
    std::string    m_beta;
    curl::DOptions m_options;
    DHeaderList    m_extra_headers;
};

NS_END  // batch

D_NAMESPACE(queue)


//==============================================================================
// 8.  SEQUENTIAL DEPENDENT-TURN RUNNER
//==============================================================================

// DTurnResult
//   struct: one exchanged turn in a run_conversation run - the user input that
// was sent and the model's response to it.
struct DTurnResult
{
    std::string      user;
    DMessageResponse response;
};

/**
 * @brief Drives a linear, dependent multi-turn conversation to its end through
 *        the synchronous client.
 *
 * @note Each turn is sent with the whole context so far, the assistant's text
 *       threaded back before the next; a reply that is not plain text, such as
 *       tool use, threads back only its text.
 *
 * @param[in] _client      the client that sends each turn.
 * @param[in] _seed        the request each turn extends: model, max_tokens,
 *                         system, and any prior messages.
 * @param[in] _user_turns  the user turns, in order.
 * @return each turn sent and its response, in order, up to and including the
 *         first that failed.
 */
D_NODISCARD inline
std::vector<DTurnResult>
run_conversation(
    const DClient&                  _client,
    DMessageRequest                 _seed,
    const std::vector<std::string>& _user_turns
)
{
    std::vector<DTurnResult> out;

    // send each user turn with the running context
    for (std::size_t i = 0; i < _user_turns.size(); ++i)
    {
        _seed.add_user(_user_turns[i]);

        DTurnResult turn;
        turn.user     = _user_turns[i];
        turn.response = _client.send(_seed);

        out.push_back(turn);

        // stop the chain on any failure
        if (!turn.response.ok())
        {
            break;
        }

        // thread the assistant reply back in for the next turn
        _seed.add_assistant(turn.response.text());
    }

    return out;
}

NS_END  // queue

NS_END  // claude
NS_END  // vendor
NS_END  // net
NS_END  // djinterp


#endif  // DJINTERP_NET_API_CLAUDE_API_HPP
