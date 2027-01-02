/*******************************************************************************
* djinterp [net]                                                 claude_fuzz.cpp
*
* A fuzz harness for the Claude API client's reading of an answer: JSON's
* strings and numbers by their keys, and a stream of server-sent events.
*   The input is a body, in which a key the room chooses is looked for, and the
* stream, fed in pieces of a size the options choose; a consumer takes as many
* events as they say, and then asks it to stop. No event is longer than the
* stream.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/api/claude_fuzz.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../../../../../inc/djinterp/modules/net/cpp/api/claude_api.hpp"  // under test
#include "../../c/net_fuzz.h"  // the input, the checks
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    D_FUZZ_NET_SEED("\x00\x00" "{\"content\":[{\"type\":\"text\","
                    "\"text\":\"a\\u00e9\\n\\\"q\\\"\\ud83d\\ude00\"}],"
                    "\"stop_reason\":\"end_turn\","
                    "\"usage\":{\"input_tokens\":12}}"),
    D_FUZZ_NET_SEED("\x13\x01" "event: message_start\n"
                    "data: {\"type\":\"message_start\"}\n\n"
                    "event: x\r\ndata: a\r\ndata: b\r\n\r\n: c\ndata:z"),
    D_FUZZ_NET_SEED("\x00\x02" "{\"id\":-9223372036854775809}"),
    D_FUZZ_NET_SEED("\x00\x02" "{\"id\":99999999999999999999999}"),
    D_FUZZ_NET_SEED("\x00\x02" "{\"id\" : 42 , \"id\":\"x\"}"),
    D_FUZZ_NET_SEED("\x00\x01" "{\"type\":\"\\u12"),
    D_FUZZ_NET_SEED("\x10\x00" "data: one\n\ndata: two\n\ndata: three\n\n")
};

const std::size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

NS_DJINTERP
NS_TESTING
NS_INTERNAL

    // DFuzzConsumer
    //   struct: takes a stream's events, as many as it is told to.
    struct DFuzzConsumer
    {
        /**
         * @brief Makes a consumer.
         *
         * @param[in,out] _left  how many events it takes before it stops;
         *                       borrowed, and counted down.
         * @param[in]     _most  the longest an event may be.
         */
        DFuzzConsumer(
            std::size_t& _left,
            std::size_t  _most
        )
            : left(&_left),
              most(_most)
        {}

        /**
         * @brief Takes an event.
         *
         * @param[in] _event  its name.
         * @param[in] _data   its data.
         * @return true to go on; false once it has had enough.
         */
        bool operator()(
            const std::string& _event,
            const std::string& _data
        ) const
        {
            ::d_fuzz_net_expect((*left > 0u),
                                "a consumer that stopped gets no more");
            ::d_fuzz_net_expect((_event.size() + _data.size() <= most),
                                "an event is no longer than its stream");
            --*left;

            return (*left > 0u);
        }

        std::size_t* left;
        std::size_t  most;
    };

NS_END  // internal

/**
 * @brief The input as an answer's body, in which a key is looked for.
 *
 * @param[in] _input  the input; its room chooses the key.
 */
static
void
fuzz_claude_json(
    const ::dj_fuzz_net_input& _input
)
{
    namespace claude = ::djinterp::net::vendor::claude;

    static const char* const keys[] =
    {
        "text",
        "type",
        "id",
        "a\"b",
        "stop_reason"
    };

    const std::string body(_input.text.data,
                           _input.size);
    const std::string key(keys[_input.room % 5u]);
    const std::string found = claude::internal::json_string(body,
                                                            key);

    // an escape is never longer than what it stands for is written in
    ::d_fuzz_net_expect((found.size() <= body.size()),
                        "a string is no longer than its body");
    (void)claude::internal::json_string_after(body,
                                              "text",
                                              key);
    (void)claude::internal::json_int(body,
                                     key);

    return;
}

/**
 * @brief The input as a stream of events, in pieces.
 *
 * @param[in] _input  the input; its options' lower four bits are the piece's
 *                    size and its upper four how many events are taken.
 */
static
void
fuzz_claude_stream(
    const ::dj_fuzz_net_input& _input
)
{
    namespace claude = ::djinterp::net::vendor::claude;

    const std::size_t piece = (_input.options & 15u) + 1u;
    std::size_t       left  = (_input.options >> 4) + 1u;
    std::size_t       at    = 0u;
    bool              more  = true;
    claude::DSseParser parser(internal::DFuzzConsumer(left,
                                                      _input.size));

    while ( (more) &&
            (at < _input.size) )
    {
        const std::size_t rest = _input.size - at;
        const std::size_t size = (piece < rest) ? piece : rest;

        more  = parser.feed(_input.text.data + at,
                            size);
        at   += size;
    }

    parser.finish();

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

    ::djinterp::testing::fuzz_claude_json(input);
    ::djinterp::testing::fuzz_claude_stream(input);
    ::d_fuzz_net_input_free(&input);

    return 0;
}
