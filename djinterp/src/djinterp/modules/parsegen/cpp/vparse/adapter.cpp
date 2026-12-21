/*******************************************************************************
* djinterp [parsegen.vparse]                                         adapter.cpp
*
* Definitions for `adapter.hpp`.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/parsegen/cpp/vparse/adapter.cpp
* link(s):   TBA
* author(s): vparse                                          created: 2026.06.19
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "djinterp/modules/parsegen/cpp/vparse/adapter.hpp"  // corresponding header
#if D_ENV_LANG_IS_CPP11_OR_HIGHER  // the floor its header has

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector


NS_DJINTERP
NS_PARSEGEN
NS_VPARSE

// as_parser
//   function: wrap a compiled vparse program as a parser<std::string, char>.
// The returned handle runs the program over the parse_state from its offset;
// on a match it advances the offset (so a following parser continues where
// this one stopped) and yields the matched text, and on failure it leaves the
// offset put and yields a parse_error.  The op registry is built once and
// carried by the closure.
DParser<std::string, char> as_parser(
    const peg::DProgram& _prog
)
{
    const peg::DProgram prog = _prog;
    const DOpSet       ops  = peg::make_ops();

    return DParser<std::string, char>(
        [prog, ops](DParseState<char>& _st) -> DParseResult<std::string>
        {
            const std::size_t         start = _st.m_offset;
            std::vector<peg::DCapture> caps;

            const bool matched = peg::run(_st, prog, ops, &caps);

            if (matched)
            {
                std::string text(_st.m_data + start, _st.m_data + _st.m_offset);
                return DParseResult<std::string>::make_ok(text);
            }

            return DParseResult<std::string>::make_error(
                DParseStatusFailure, _st.m_offset, "vparse: no match");
        });
}

NS_END  // vparse
NS_END  // parsegen
NS_END  // djinterp


#endif  // floor, for now
