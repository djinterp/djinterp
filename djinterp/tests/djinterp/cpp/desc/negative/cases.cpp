/*******************************************************************************
* djinterp [desc]                                                      cases.cpp
*
*   What the C++ face must refuse at compile time, one case per CASE_n; CASE_0
* is the control, which must compile. negative.sh, beside it, builds each at
* each standard.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/cpp/desc/negative/cases.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "djinterp/cpp/desc/desc_en.hpp"                    // English, in C++
#include "djinterp/cpp/container/stack/min_stack_desc.hpp"  // the stack


using namespace djinterp::desc;

struct klingon {};

/*
main
  The case CASE_n names, or the control: a C++ face it must refuse to
compile, or one it must take.
*/
int
main()
{
    features<lang::english> f;
#if CASE_0
    // the control: what English's words say
    f.set(dimension::number::pl).set(dimension::tense::past);
    DPreferences<lang::english> p(en::stack::cl_named);
    p.add(en::cl_be);
    return (f.get<dimension::number>() == dimension::number::pl) ? 0 : 1;
#elif CASE_1
    // English's words have no gender
    f.set(dimension::gender::fem);
#elif CASE_2
    // nor a mood (their case is a pronoun's: I, me)
    (void)f.get<dimension::mood>();
#elif CASE_3
    // int is no language desc has
    features<int> g;
    (void)g;
#elif CASE_4
    // a construction no grammar has
    DPreferences<lang::english> p(en::cl_bee);
#elif CASE_5
    // another language's construction, preferred in English
    static const DConstruction<klingon> k = { "x", "S" };
    DPreferences<lang::english> p(k);
#elif CASE_6
    // the stack's constructions are its module's, not English's core
    DPreferences<lang::english> p(en::cl_named);
#endif
    return 0;
}
