/*******************************************************************************
* djinterp [parsegen.vparse]                            vparse_tests_windows.cpp
*
* vparse tests: the names <windows.h> takes for its own macros. wingdi.h
* defines ERROR as 0, so a header that names ERROR does not compile in a unit
* that includes <windows.h> first. This unit defines it so before any header,
* then includes every vparse header through the suite's: that it builds is
* the first test.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/parsegen/cpp/vparse/vparse_tests_windows.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

// ERROR
//   macro: wingdi.h's own definition, which every vparse header is held to.
#ifndef ERROR
    #define ERROR 0
#endif  // ERROR

#include "./vparse_tests.hpp"  // helpers, and the section declarations
#if D_ENV_LANG_IS_CPP11_OR_HIGHER  // the floor its header has

// std
#include <string>  // std::string
#include <vector>  // std::vector


namespace djinterp
{
namespace testing
{

/*
tests_lr_windows_names
  The LR family's opcodes after <windows.h>'s macros.
  Tests the following:
  - this unit, ERROR defined as wingdi.h defines it before every header,
    builds
  - REJECT is none of the other three opcodes, and the registry runs it
    under its own name
  - a state with no action for its token runs REJECT: the run fails, and
    the trace's one line ends with it
*/
bool tests_lr_windows_names()
{
    const vp::DOpSet         ops    = vp::lr::make_ops();
    const vp::lr::DTable     table  = vp::lr::DTable();
    const vp::lr::DTokens    tokens = { { 0, 0L } };
    std::vector<std::string> trace;
    vp::DMachine             machine;

    machine.m_trace = &trace;

    // an opcode of its own, registered under its own name
    if ( (vp::lr::REJECT == vp::lr::SHIFT)      ||
         (vp::lr::REJECT == vp::lr::REDUCE)     ||
         (vp::lr::REJECT == vp::lr::ACCEPT)     ||
         (ops.find(vp::lr::REJECT) == nullptr)  ||
         (ops.name(vp::lr::REJECT) != "REJECT") )
    {
        return false;
    }

    const vp::lr::DResult result = vp::lr::run(machine,
                                               table,
                                               tokens,
                                               ops);

    // an empty table has no action for any token: the one step is REJECT
    return ( (!result.m_ok)               &&
             (trace.size() == 1u)         &&
             (trace.back().size() >= 6u)  &&
             (trace.back().compare(trace.back().size() - 6u,
                                   6u,
                                   "REJECT") == 0) );
}

}  // namespace testing
}  // namespace djinterp


#endif  // floor, for now
