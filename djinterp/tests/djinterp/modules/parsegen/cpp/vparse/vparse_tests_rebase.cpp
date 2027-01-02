/*******************************************************************************
* djinterp [parsegen.vparse]                             vparse_tests_rebase.cpp
*
* vparse tests: the carrier adapter - a compiled program as a parser handle,
* and two of them threading one parse_state.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/parsegen/cpp/vparse/vparse_tests_rebase.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.08
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./vparse_tests.hpp"  // helpers, and the section declarations
#if D_ENV_LANG_IS_CPP11_OR_HIGHER  // the floor its header has


namespace djinterp
{
namespace testing
{

// tests_rebase_handle
//   a compiled program wears the parser<std::string, char> handle: it consumes
// a parse_state and returns a parse_result, advancing the offset on a match and
// leaving it (and reporting failure) otherwise.
bool tests_rebase_handle()
{
    const std::string D = "0123456789";
    vp::DRuleset g;
    g.m_rules.push_back(vp::DRule{ "S", { { vp::cls(D), vp::cls(D, true) } } });

    pr::DParser<std::string, char> p = vp::as_parser(vp::gen::compile(g));

    // a grammar that compiles
    if (!p.ok())
    {
        return false;
    }

    {   // whole-input match advances the offset and yields the text
        std::string           s = "12345";
        pr::DParseState<char> st(s.data(), s.size(), 0);
        pr::DParseResult<std::string> r = p(st);

        // the text, and the offset past it
        if ( (!r.ok())               ||
             (r.value() != "12345")  ||
             (st.m_offset != 5) )
        {
            return false;
        }
    }
    {   // failure restores the offset and reports the status
        std::string           s = "12a";
        pr::DParseState<char> st(s.data(), s.size(), 0);
        pr::DParseResult<std::string> r = p(st);

        // the status, and the offset left put
        if ( (r.ok())            ||
             (st.m_offset != 0)  ||
             (r.error().status() != pr::DParseStatusFailure) )
        {
            return false;
        }
    }
    return true;
}

// tests_rebase_compose
//   two vparse parsers thread one parse_state: the second continues where the
// first stopped - the contract seq / bind rely on.
bool tests_rebase_compose()
{
    const std::string D = "0123456789";
    const std::string L = "abcdefghijklmnopqrstuvwxyz";

    pr::DParser<std::string, char> p_dig = vp::as_parser(run_matcher(D));
    pr::DParser<std::string, char> p_low = vp::as_parser(run_matcher(L));

    {   // digits then letters over "42abc"
        std::string           s = "42abc";
        pr::DParseState<char> st(s.data(), s.size(), 0);

        pr::DParseResult<std::string> r1 = p_dig(st);

        // the digits
        if ( (!r1.ok())            ||
             (r1.value() != "42")  ||
             (st.m_offset != 2) )
        {
            return false;
        }

        pr::DParseResult<std::string> r2 = p_low(st);

        // the letters, from where the digits stopped
        if ( (!r2.ok())             ||
             (r2.value() != "abc")  ||
             (st.m_offset != 5) )
        {
            return false;
        }
    }
    {   // letters-first fails at '4' and leaves the offset put
        std::string           s = "42abc";
        pr::DParseState<char> st(s.data(), s.size(), 0);
        pr::DParseResult<std::string> r = p_low(st);

        // no letter there
        if ( (r.ok()) ||
             (st.m_offset != 0) )
        {
            return false;
        }
    }
    return true;
}

}  // namespace testing
}  // namespace djinterp


#endif  // floor, for now
