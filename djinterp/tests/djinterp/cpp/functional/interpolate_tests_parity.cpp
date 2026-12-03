/*******************************************************************************
* djinterp [cpp][functional]                        interpolate_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - c/functional/interpolate.h against interpolate.hpp
*                           over the same templates and the same two frames of
*                           bindings: the keys each brace and sigil scanner
*                           finds, in order, and the text each engine writes,
*                           hits, misses and malformed placeholders included;
*                           the C report's counts against the C++ resolver's
*                           answers. Not compared until the faces agree on
*                           them: doubled-delimiter escapes and keys padded
*                           with spaces, which only the C++ scanners read.
*
*
* path:      /tests/djinterp/cpp/functional/interpolate_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.03
*******************************************************************************/

// std
#include <cstddef>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>
// djinterp
#include "interpolate_tests.hpp"

extern "C"
{
    #include "../../../../inc/djinterp/c/functional/interpolate.h"  // the C kernel
}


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
            if (entry.first == sv(_key, _key_length))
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
        struct dj_interp_piece piece;

        while (_scanner.next(_scanner.state, &piece))
        {
            if (piece.kind == D_INTERP_KEY)
            {
                keys.push_back(sv(piece.begin, piece.length));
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
        char                  buffer[256];
        struct dj_interp_sink sink;

        d_interp_sink_init(&sink, buffer, sizeof(buffer));
        d_interpolate(&_scanner, _chain, &sink, _report);

        return std::string(buffer, sink.written);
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

        ::djinterp::interpolate_into(sink, _scanner, _resolver);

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
    unterminated opener, lone closers, a key holding an opener, no keys, and
    the empty template; d_interpolate_text as well as d_interpolate
  - sigil syntax with '$' and with '%': hits, misses, bare and trailing
    sigils, and keys ending at a byte that is not a name byte
  - the chain: a key in both frames takes the first frame's value, a key in
    the second frame alone is found there
  - the C report: resolved and missed agree with the C++ resolver
*/
bool test_parity_c_kernel()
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
                         "no keys at all",
                         "" };
    const sv sigil[] = { "$name is $age years",
                         "$missing, $name",
                         "cost: 5 $ each",
                         "trailing $",
                         "$name_2x. $both/$only_b",
                         "$",
                         "" };
    const sv percent[] = { "%name%", "%% %age", "50%" };

    struct dj_interp_frame frames[2];
    struct dj_interp_chain c_chain;
    struct dj_interp_scanner state;
    struct dj_interp_report  report;

    const auto cpp_chain = ::djinterp::chain(::djinterp::DMapResolver<char>(first),
                                             ::djinterp::DMapResolver<char>(second));

    frames[0] = d_interp_frame_make(&c_lookup, (void*)&first);
    frames[1] = d_interp_frame_make(&c_lookup, (void*)&second);
    D_INTERP_CHECK(d_interp_chain_init(&c_chain, frames, 2));

    for (sv t : brace)
    {
        const std::vector<sv> keys =
            cpp_keys(::djinterp::DBraceScanner<char>(t));
        const std::string expect =
            cpp_render(::djinterp::DBraceScanner<char>(t), cpp_chain);
        char buffer[256];

        D_INTERP_CHECK(c_keys(d_interp_brace_scanner(&state, t.data(), t.size())) == keys);
        D_INTERP_CHECK(c_render(d_interp_brace_scanner(&state, t.data(), t.size()),
                                &c_chain,
                                &report) == expect);
        D_INTERP_CHECK(report.resolved + report.missed == keys.size());
        D_INTERP_CHECK(report.missed == cpp_misses(keys, cpp_chain));
        D_INTERP_CHECK(report.overflow == 0);

        D_INTERP_CHECK(d_interpolate_text(t.data(), t.size(), &c_chain,
                                          buffer, sizeof(buffer), &report));
        D_INTERP_CHECK(std::string(buffer, report.written) == expect);
    }

    for (sv t : sigil)
    {
        const std::vector<sv> keys =
            cpp_keys(::djinterp::DSigilScanner<char>(t, '$'));

        D_INTERP_CHECK(c_keys(d_interp_sigil_scanner(&state, t.data(), t.size(), '$')) == keys);
        D_INTERP_CHECK(c_render(d_interp_sigil_scanner(&state, t.data(), t.size(), '$'),
                                &c_chain,
                                &report) ==
                       cpp_render(::djinterp::DSigilScanner<char>(t, '$'), cpp_chain));
        D_INTERP_CHECK(report.missed == cpp_misses(keys, cpp_chain));
    }

    for (sv t : percent)
    {
        if (t.find("%%") != sv::npos)
        {
            continue;   // a doubled sigil is an escape only to the C++ face
        }

        D_INTERP_CHECK(c_keys(d_interp_sigil_scanner(&state, t.data(), t.size(), '%')) ==
                       cpp_keys(::djinterp::DSigilScanner<char>(t, '%')));
        D_INTERP_CHECK(c_render(d_interp_sigil_scanner(&state, t.data(), t.size(), '%'),
                                &c_chain,
                                &report) ==
                       cpp_render(::djinterp::DSigilScanner<char>(t, '%'), cpp_chain));
    }

    return true;
}

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


dt::block_spec parity_block()
{
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    return dt::block_spec{
        "parity",
        "Parity with the C kernel (c/functional/interpolate.h)",
        {
            { "c_kernel", "the same templates scan and render alike on both faces", &test_parity_c_kernel }
        }
    };
#else
    return dt::block_spec{ "parity", "parity with the C kernel (requires C++17)", {} };
#endif
}


NS_END  // testing
NS_END  // djinterp
