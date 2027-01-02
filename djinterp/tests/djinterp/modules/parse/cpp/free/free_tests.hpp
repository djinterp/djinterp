/*******************************************************************************
* djinterp [parse]                                                free_tests.hpp
*
*   Declarations and shared fixtures for the parser/free.hpp unit suite - the
* three "free" strata over the parser carrier: FreeAp (applicative), FreeSel
* (selective), and Free (monadic), plus lift_to_program / to_parser and the
* cross-stratum lifts.
*
*   The strata wrap parser<R, E>, so the fixtures are atomic parsers built
* directly on the parser handle: atom_val (succeed with a value, consume
* nothing), atom_char (consume one element iff it matches), atom_any (consume
* one element), and atom_fail (always fail).  run() interprets any stratum
* wrapper (they are all DParserExpr-derived) on an input string and returns its
* parse_result; run_pos() returns how far the input was consumed, so tests can
* check residual threading.  Named callables (times2 / plus100 / to_code /
* add_len) are used where a parsed value must be transformed or where a parser
* must yield a function (for ap_apply / sel_select).
*
*   Every predicate lives flat in djinterp::testing and returns true iff all of
* its checks pass.  Each section .cpp keeps its predicates file-local (internal
* linkage) and exposes exactly one block-provider, declared below.
*
*   SECTIONS (mirroring parser/free.hpp's table of contents):
*     III-IV  monad stratum ............. free_tests_monad.cpp
*     V.      applicative stratum ....... free_tests_applicative.cpp
*     VI.     selective stratum ......... free_tests_selective.cpp
*     VII.    cross-stratum lifts ....... free_tests_crossstratum.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/parse/cpp/free/free_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.07
*                                                            revised: 2026.12.30
*******************************************************************************/

#ifndef DJINTERP_PARSE_FREE_TESTS_
#define DJINTERP_PARSE_FREE_TESTS_ 1

// std
#include <cstddef>      // std::size_t
#include <functional>   // std::function, for the units
#include <string>       // std::string
#include <type_traits>  // std::is_same, for the units
// djinterp
// djinterp - the header under test (which pulls in parse.hpp / parser.hpp /
//   the functional companion), plus the DTest authoring + runner surface.
//   NOTE: include paths are rooted at the djinterp include directory; adjust to
//   match your build tree.
#include "djinterp/modules/parse/cpp/parser/free.hpp"   // the strata
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // DTest

NS_DJINTERP
NS_TESTING

///////////////////////////////////////////////////////////////////////////////
///                I.   PARSE VOCABULARY (aliases)                          ///
///////////////////////////////////////////////////////////////////////////////

using ::djinterp::parse::DParseState;
using ::djinterp::parse::DParseResult;
using ::djinterp::parse::DParser;
using ::djinterp::parse::DParseStatusFailure;

///////////////////////////////////////////////////////////////////////////////
///                II.  RUNNERS                                             ///
///////////////////////////////////////////////////////////////////////////////

// run
//   helper: interprets any DParserExpr-derived wrapper on an input string,
// returning its parse_result.  Erases through a parser<R,E> handle so every
// stratum wrapper is driven the same way.
template<typename _P>
DParseResult<typename _P::result_type> run(
    const _P&          _p,
    const std::string& _in
)
{
    DParser<typename _P::result_type, typename _P::input_type> _handle(_p);
    DParseState<char> _st(_in.data(), _in.size(), 0);

    return _handle.parse(_st);
}

// run_pos
//   helper: like run() but returns how far the input was consumed (the final
// offset), for checking residual threading.
template<typename _P>
std::size_t run_pos(
    const _P&          _p,
    const std::string& _in
)
{
    DParser<typename _P::result_type, typename _P::input_type> _handle(_p);
    DParseState<char> _st(_in.data(), _in.size(), 0);

    // only how far it read is wanted here, not what it read
    (void)_handle.parse(_st);

    return _st.m_offset;
}

///////////////////////////////////////////////////////////////////////////////
///                III. ATOMIC PARSERS                                      ///
///////////////////////////////////////////////////////////////////////////////

// atom_val
//   parser: always succeeds with _v, consuming no input.
template<typename _R>
DParser<_R, char> atom_val(
    _R _v
)
{
    return DParser<_R, char>(
        [_v](DParseState<char>& /*_s*/) -> DParseResult<_R>
        {
            return DParseResult<_R>(_v);
        });
}

// atom_char
//   parser: consumes one element iff it equals _c; fails otherwise.
inline
DParser<char, char> atom_char(
    char _c
)
{
    return DParser<char, char>(
        [_c](DParseState<char>& _s) -> DParseResult<char>
        {
            if ((!_s.at_end()) && (*_s.current() == _c))
            {
                char _d = *_s.current();
                _s.advance();
                return DParseResult<char>(_d);
            }

            return DParseResult<char>::make_error(
                DParseStatusFailure, _s.m_offset, "atom_char: mismatch");
        });
}

// atom_any
//   parser: consumes one element (any) and returns it; fails at end of input.
inline
DParser<char, char> atom_any()
{
    return DParser<char, char>(
        [](DParseState<char>& _s) -> DParseResult<char>
        {
            if (!_s.at_end())
            {
                char _d = *_s.current();
                _s.advance();
                return DParseResult<char>(_d);
            }

            return DParseResult<char>::make_error(
                DParseStatusFailure, _s.m_offset, "atom_any: end of input");
        });
}

// atom_fail
//   parser: always fails without consuming input.
template<typename _R>
DParser<_R, char> atom_fail()
{
    return DParser<_R, char>(
        [](DParseState<char>& _s) -> DParseResult<_R>
        {
            return DParseResult<_R>::make_error(
                DParseStatusFailure, _s.m_offset, "atom_fail");
        });
}

///////////////////////////////////////////////////////////////////////////////
///                IV.  NAMED CALLABLES                                     ///
///////////////////////////////////////////////////////////////////////////////

// times2 / plus100 : int -> int
struct DTimes2  { int operator()(int _x) const { return (_x * 2); } };
struct DPlus100 { int operator()(int _x) const { return (_x + 100); } };

// to_code : char -> int (the element's code)
struct to_code
{
    int operator()(char _c) const
    {
        return static_cast<int>(_c);
    }
};

///////////////////////////////////////////////////////////////////////////////
///                V.   SECTION BLOCK-PROVIDERS                             ///
///////////////////////////////////////////////////////////////////////////////

::djinterp::test::DBlockSpec free_monad_block();
::djinterp::test::DBlockSpec free_applicative_block();
::djinterp::test::DBlockSpec free_selective_block();
::djinterp::test::DBlockSpec free_crossstratum_block();

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_PARSE_FREE_TESTS_
