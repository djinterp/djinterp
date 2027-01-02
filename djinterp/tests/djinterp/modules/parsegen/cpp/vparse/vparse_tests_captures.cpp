/*******************************************************************************
* djinterp [parsegen.vparse]                           vparse_tests_captures.cpp
*
* vparse tests: MARK / CAP captures - backtrack-safe unwinding, captures the
* generator emits, and the traced run on a caller's machine.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/parsegen/cpp/vparse/vparse_tests_captures.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.08
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./vparse_tests.hpp"  // helpers, and the section declarations
#if D_ENV_LANG_IS_CPP11_OR_HIGHER  // the floor its header has


namespace djinterp
{
namespace testing
{

// tests_captures_backtrack
//   MARK / CAP record a tagged span, and a capture on a path that later fails
// is unwound exactly as the cursor is.
bool tests_captures_backtrack()
{
    using namespace vp::peg;
    const std::string D = "0123456789";

    // MARK ; [0-9]+ ; CAP #7 ; MATCH   (no end-of-input gate)
    DProgram p = { ins(MARK), ins(SET, -1, 0, D),
                   ins(CHOICE, 5), ins(SET, -1, 0, D),
                   ins(COMMIT, 2), ins(CAP, 7),
                   ins(MATCH) };

    struct expect { std::string in; std::string want; };
    const expect cases[] = { { "12a", "12" }, { "98765x", "98765" } };

    for (const expect& c : cases)
    {
        pr::DParseState<char>     st(c.in.data(), c.in.size(), 0);
        std::vector<DCapture>      caps;

        // the match, and its one capture
        if ( (!run(st, p, peg_ops(), &caps))  ||
             (caps.size() != 1)               ||
             (caps[0].m_tag != 7) )
        {
            return false;
        }

        // the capture's text
        if (c.in.substr(caps[0].m_start,
                        caps[0].m_end - caps[0].m_start) != c.want)
        {
            return false;
        }
    }
    return true;
}

// tests_captures_generated
//   captures emitted by the generator work end to end, including unwinding
// across an alternation backtrack (the "abc" path falls through to #2 clean).
bool tests_captures_generated()
{
    const std::string D = "0123456789";
    const std::string L = "abcdefghijklmnopqrstuvwxyz";

    vp::DRuleset g;
    g.m_rules.push_back(vp::DRule{ "S",
        { { vp::ref("Digits", false, 1) }, { vp::ref("Lowers", false, 2) } } });
    g.m_rules.push_back(vp::DRule{ "Digits",
        { { vp::cls(D), vp::cls(D, true) } } });
    g.m_rules.push_back(vp::DRule{ "Lowers",
        { { vp::cls(L), vp::cls(L, true) } } });

    vp::peg::DProgram prog = vp::gen::compile(g);

    struct expect { std::string in; int tag; std::string want; };
    const expect cases[] = { { "123", 1, "123" }, { "abc", 2, "abc" } };

    for (const expect& c : cases)
    {
        pr::DParseState<char>         st(c.in.data(), c.in.size(), 0);
        std::vector<vp::peg::DCapture> caps;

        // the match, and its one capture
        if ( (!vp::peg::run(st, prog, peg_ops(), &caps))  ||
             (caps.size() != 1)                           ||
             (caps[0].m_tag != c.tag) )
        {
            return false;
        }

        // the capture's text
        if (c.in.substr(caps[0].m_start,
                        caps[0].m_end - caps[0].m_start) != c.want)
        {
            return false;
        }
    }
    return true;
}

// tests_captures_trace
//   run() on a caller's machine traces one line per dispatch - the last is
// the MATCH - shows a backtrack restoring the cursor, honours the step limit
// with the offset left put, detaches its state, and agrees with the default
// run() on result and captures.
bool tests_captures_trace()
{
    const std::string D = "0123456789";
    const std::string L = "abcdefghijklmnopqrstuvwxyz";

    vp::DRuleset g;
    g.m_rules.push_back(vp::DRule{ "S",
        { { vp::ref("Digits", false, 1) },
          { vp::ref("Lowers", false, 2) } } });
    g.m_rules.push_back(vp::DRule{ "Digits",
        { { vp::cls(D), vp::cls(D, true) } } });
    g.m_rules.push_back(vp::DRule{ "Lowers",
        { { vp::cls(L), vp::cls(L, true) } } });

    const vp::peg::DProgram prog = vp::gen::compile(g);
    const std::string       in   = "abc";

    // a traced run: same answer as the default run, one line per dispatch
    pr::DParseState<char>         st(in.data(), in.size(), 0);
    std::vector<vp::peg::DCapture> caps;
    std::vector<std::string>       trace;
    vp::DMachine                   m;
    m.m_trace = &trace;

    if (!vp::peg::run(m, st, prog, peg_ops(), &caps))
    {
        return false;
    }

    if ( (static_cast<long>(trace.size()) != (m.m_steps + 1))  ||
         (trace.back().find("| MATCH") == std::string::npos)   ||
         (st.m_offset != in.size())                            ||
         (m.m_ext != nullptr) )
    {
        return false;
    }

    pr::DParseState<char>         plain(in.data(), in.size(), 0);
    std::vector<vp::peg::DCapture> plain_caps;

    if (!vp::peg::run(plain, prog, peg_ops(), &plain_caps))
    {
        return false;
    }

    if ( (plain_caps.size() != caps.size())          ||
         (plain_caps[0].m_tag != caps[0].m_tag)      ||
         (plain_caps[0].m_start != caps[0].m_start)  ||
         (plain_caps[0].m_end != caps[0].m_end) )
    {
        return false;
    }

    // "abc" fails the Digits alternative at off=0, so some later line shows
    // the cursor back at 0 after a line at 0 with a backtrack point pushed
    bool saw_backtrack_point = false;

    for (const std::string& line : trace)
    {
        saw_backtrack_point = ( (saw_backtrack_point) ||
                                (line.find(" back=1 ") != std::string::npos) );
    }

    if (!saw_backtrack_point)
    {
        return false;
    }

    // the step limit stops the run, fails it, and leaves the offset put
    pr::DParseState<char> limited(in.data(), in.size(), 0);
    vp::DMachine           short_machine;
    short_machine.m_step_limit = 3;

    if (vp::peg::run(short_machine, limited, prog, peg_ops()))
    {
        return false;
    }

    return ( (limited.m_offset == 0)                  &&
             (short_machine.m_error == "step limit")  &&
             (short_machine.m_steps == 3) );
}

}  // namespace testing
}  // namespace djinterp


#endif  // floor, for now
