/*******************************************************************************
* djinterp [functional]                             interpolate_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - c/functional/interpolate.h against interpolate.hpp
*                           over the same templates and the same two frames of
*                           bindings: the keys each brace and sigil scanner
*                           finds, in order, with each key's placeholder as
*                           written, and the text each engine writes; hits,
*                           misses, doubled delimiters, padded keys and
*                           malformed placeholders included; the C report's
*                           counts against the C++ resolver's answers.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/interpolate_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>           // std::size_t
#include <initializer_list>  // std::initializer_list
#include <string>            // std::string
#include <utility>           // std::pair
#include <vector>            // std::vector
// djinterp
#include "interpolate_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/c/functional/interpolate.h"  // the C kernel


NS_DJINTERP
NS_TESTING

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

namespace
{

    typedef std::initializer_list<std::pair<sv, sv>> parity_frame;

    // c_lookup
    //   helper: a C resolver over one frame of bindings, the frame its
    // context; the same pairs the C++ DMapResolver is built from.
    bool
    c_lookup(
        const char*  _key,
        size_t       _key_length,
        const char** _out_value,
        size_t*      _out_length,
        void*        _context
    )
    {
        const parity_frame* frame = static_cast<const parity_frame*>(_context);

        for (const std::pair<sv, sv>& entry : *frame)
        {
            if (entry.first == sv(_key,
                                  _key_length))
            {
                *_out_value  = entry.second.data();
                *_out_length = entry.second.size();

                return true;
            }
        }

        return false;
    }

    // c_keys
    //   helper: the keys a C scanner yields, in order.
    std::vector<sv>
    c_keys(
        struct dj_producer _scanner
    )
    {
        std::vector<sv>        keys;
        struct dj_interp_piece piece;  // filled before it is read

        while (_scanner.next(_scanner.state,
                             &piece))
        {
            if (piece.kind == D_INTERP_KEY)
            {
                keys.push_back(sv(piece.begin,
                                  piece.length));
            }
        }

        return keys;
    }

    // cpp_keys
    //   helper: the keys a C++ scanner yields, in order.
    template<typename _Scanner>
    std::vector<sv>
    cpp_keys(
        _Scanner _scanner
    )
    {
        std::vector<sv> keys;

        for (const ::djinterp::DPiece<char>& piece : scan_all(_scanner))
        {
            if (piece.is_key())
            {
                keys.push_back(piece.m_key);
            }
        }

        return keys;
    }

    // c_raws
    //   helper: each key's placeholder as written, as a C scanner yields it.
    std::vector<sv>
    c_raws(
        struct dj_producer _scanner
    )
    {
        std::vector<sv>        raws;
        struct dj_interp_piece piece;  // filled before it is read

        while (_scanner.next(_scanner.state,
                             &piece))
        {
            if (piece.kind == D_INTERP_KEY)
            {
                raws.push_back(sv(piece.raw,
                                  piece.raw_length));
            }
        }

        return raws;
    }

    // cpp_raws
    //   helper: each key's placeholder as written, as a C++ scanner yields it.
    template<typename _Scanner>
    std::vector<sv>
    cpp_raws(
        _Scanner _scanner
    )
    {
        std::vector<sv> raws;

        for (const ::djinterp::DPiece<char>& piece : scan_all(_scanner))
        {
            if (piece.is_key())
            {
                raws.push_back(piece.m_raw);
            }
        }

        return raws;
    }

    // c_render
    //   helper: the C engine over a scanner, into a buffer that cannot
    // overflow for these templates; the report is handed back.
    std::string
    c_render(
        struct dj_producer            _scanner,
        const struct dj_interp_chain* _chain,
        struct dj_interp_report*      _report
    )
    {
        char                  buffer[256];  // filled before it is read
        struct dj_interp_sink sink;         // filled before it is read

        d_interp_sink_init(&sink,
                           buffer,
                           sizeof(buffer));
        d_interpolate(&_scanner,
                      _chain,
                      &sink,
                      _report);

        return std::string(buffer,
                           sink.written);
    }

    // cpp_render
    //   helper: the C++ engine over a scanner into a string.
    template<typename _Scanner,
             typename _Resolver>
    std::string
    cpp_render(
        _Scanner         _scanner,
        const _Resolver& _resolver
    )
    {
        std::string                         out;
        ::djinterp::DInterpStringSink<char> sink(out);

        ::djinterp::interpolate_into(sink,
                                     _scanner,
                                     _resolver);

        return out;
    }

    // cpp_misses
    //   helper: how many of the keys the C++ resolver misses.
    template<typename _Resolver>
    std::size_t
    cpp_misses(
        const std::vector<sv>& _keys,
        const _Resolver&       _resolver
    )
    {
        std::size_t n = 0;

        for (sv key : _keys)
        {
            n = n + (_resolver(key).found() ? 0u : 1u);
        }

        return n;
    }

}   // namespace

/*
test_parity_c_kernel
  Each template through both faces with the same two frames.
  Tests the following:
  - brace syntax: hits, a miss left standing, adjacent keys, an empty key, an
    unterminated opener, lone closers, a key holding an opener, doubled
    delimiters, padded keys, no keys, and the empty template;
    d_interpolate_text as well as d_interpolate
  - each key's placeholder as written, against the C++ piece's raw text
  - sigil syntax with '$' and with '%': hits, misses, doubled, bare and
    trailing sigils, and keys ending at a byte that is not a name byte
  - the chain: a key in both frames takes the first frame's value, a key in
    the second frame alone is found there
  - the C report: resolved and missed agree with the C++ resolver
*/
bool
test_parity_c_kernel()
{
    const parity_frame first  = { { "name", "Ada" },
                                  { "age",  "36" },
                                  { "both", "first" } };
    const parity_frame second = { { "both",   "second" },
                                  { "only_b", "from b" },
                                  { "name_2x", "N2" } };
    const sv brace[] = { "Hello, {name}! You are {age}.",
                         "{name}{age}",
                         "{missing} and {name}",
                         "{}",
                         "x {name",
                         "a } b {name} }",
                         "{a {b}",
                         "{both}, {only_b}",
                         "{{name}} is {name}",
                         "a }} b {{ c }",
                         "{ name } and {\tname\r\n}",
                         "{ missing } {  }",
                         "{{{name}",
                         "}}}",
                         "no keys at all",
                         "" };
    const sv sigil[] = { "$name is $age years",
                         "$missing, $name",
                         "cost: 5 $ each",
                         "trailing $",
                         "$name_2x. $both/$only_b",
                         "$$name costs $$5, $name$",
                         "$$$name",
                         "$$",
                         "$",
                         "" };
    const sv percent[] = { "%name%", "%% %age", "50%" };

    struct dj_interp_frame frames[2];  // filled before it is read
    struct dj_interp_chain c_chain;    // filled before it is read
    struct dj_interp_scanner state;    // filled before it is read
    struct dj_interp_report  report;   // filled before it is read

    const auto cpp_chain =
        ::djinterp::chain(::djinterp::DMapResolver<char>(first),
                          ::djinterp::DMapResolver<char>(second));

    frames[0] = d_interp_frame_make(&c_lookup,
                                    (void*)&first);
    frames[1] = d_interp_frame_make(&c_lookup,
                                    (void*)&second);
    D_INTERP_CHECK(d_interp_chain_init(&c_chain,
                                       frames,
                                       2));

    for (sv t : brace)
    {
        const std::vector<sv> keys =
            cpp_keys(::djinterp::DBraceScanner<char>(t));
        const std::string expect =
            cpp_render(::djinterp::DBraceScanner<char>(t),
                       cpp_chain);
        char buffer[256];  // filled before it is read

        D_INTERP_CHECK(c_keys(d_interp_brace_scanner(&state,
                                                     t.data(),
                                                     t.size())) == keys);
        D_INTERP_CHECK(c_raws(d_interp_brace_scanner(&state,
                                                     t.data(),
                                                     t.size())) ==
                       cpp_raws(::djinterp::DBraceScanner<char>(t)));
        D_INTERP_CHECK(c_render(d_interp_brace_scanner(&state,
                                                       t.data(),
                                                       t.size()),
                                &c_chain,
                                &report) == expect);
        D_INTERP_CHECK(report.resolved + report.missed == keys.size());
        D_INTERP_CHECK(report.missed == cpp_misses(keys,
                                                   cpp_chain));
        D_INTERP_CHECK(report.overflow == 0);

        D_INTERP_CHECK(d_interpolate_text(t.data(),
                                          t.size(),
                                          &c_chain,
                                          buffer,
                                          sizeof(buffer),
                                          &report));
        D_INTERP_CHECK(std::string(buffer,
                                   report.written) == expect);
    }

    for (sv t : sigil)
    {
        const std::vector<sv> keys =
            cpp_keys(::djinterp::DSigilScanner<char>(t,
                                                     '$'));

        D_INTERP_CHECK(c_keys(d_interp_sigil_scanner(&state,
                                                     t.data(),
                                                     t.size(),
                                                     '$')) == keys);
        D_INTERP_CHECK(c_raws(d_interp_sigil_scanner(&state,
                                                     t.data(),
                                                     t.size(),
                                                     '$')) ==
                       cpp_raws(::djinterp::DSigilScanner<char>(t,
                                                                '$')));
        D_INTERP_CHECK(c_render(d_interp_sigil_scanner(&state,
                                                       t.data(),
                                                       t.size(),
                                                       '$'),
                                &c_chain,
                                &report) ==
                       cpp_render(::djinterp::DSigilScanner<char>(t,
                                                                  '$'),
                                  cpp_chain));
        D_INTERP_CHECK(report.missed == cpp_misses(keys,
                                                   cpp_chain));
    }

    for (sv t : percent)
    {
        D_INTERP_CHECK(c_keys(d_interp_sigil_scanner(&state,
                                                     t.data(),
                                                     t.size(),
                                                     '%')) ==
                       cpp_keys(::djinterp::DSigilScanner<char>(t,
                                                                '%')));
        D_INTERP_CHECK(c_render(d_interp_sigil_scanner(&state,
                                                       t.data(),
                                                       t.size(),
                                                       '%'),
                                &c_chain,
                                &report) ==
                       cpp_render(::djinterp::DSigilScanner<char>(t,
                                                                  '%'),
                                  cpp_chain));
    }

    return true;
}

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

/*
parity_block
  This file's block of the suite: its name, what it covers and its tests.
*/
dt::DBlockSpec
parity_block()
{
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    return dt::DBlockSpec{
        "parity",
        "Parity with the C kernel (c/functional/interpolate.h)",
        {
            { "c_kernel", "the same templates scan and render alike on both faces", &test_parity_c_kernel }
        }
    };
#else
    return dt::DBlockSpec{ "parity",
                           "parity with the C kernel (requires C++17)",
                           {} };
#endif
}

NS_END  // testing
NS_END  // djinterp
