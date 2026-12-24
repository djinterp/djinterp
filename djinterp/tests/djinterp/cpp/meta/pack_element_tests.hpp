/*******************************************************************************
* djinterp [meta]                                         pack_element_tests.hpp
*
*   Unit-test surface for the positional pack accessor (core/meta/
* pack_element.hpp).  This header carries ONLY declarations and the fixtures
* the section TUs share; every `tests_pack_element_*` function is defined in
* its own section .cpp and reported by pack_element_tests_runner.cpp.
*
*   WHAT IS TESTED, AND HOW:
*   The module is three declarations - a recursive struct, its index-0
* specialization, and an alias - so the risk is not that some case is
* complicated but that some case is never VISITED.  Two devices below make
* the coverage exhaustive rather than anecdotal:
*
*     1. DPeRebuild walks index_sequence over a pack and reconstructs it
*        through pack_element_t, one index at a time.  Comparing the
*        reconstruction against the original states "every index of this
*        pack answers with its own element" as a SINGLE claim, so the whole
*        26-type adversarial zoo can be checked in one line - void,
*        function, array, unbounded-array, reference, member-pointer and
*        incomplete types included.  pe_rebuild_via_struct does the same
*        through ::type, which is what makes the alias equivalence
*        exhaustive instead of spot-checked, and pe_rebuild_via_tuple does
*        it through std::tuple_element_t as an independent oracle.
*
*     2. DPeTagList builds a pack of _N distinct indexed types, and
*        DPeIndicesMatch asserts that index K answers with tag K for every
*        K below _N.  That turns recursion DEPTH into a parameter, so the
*        deep cases are stated the same way the shallow ones are.
*
*   THE OUT-OF-RANGE BOUNDARY:
*   The header documents an out-of-range index as a hard error, and it is
* worth being precise about where that error lives, because the two halves
* behave differently and only one of them is testable:
*
*     - NAMING pack_element<9, int> is well formed.  Nothing is
*       instantiated, so nothing fails; pe_is_nameable reports true.
*     - RESOLVING ::type on it instantiates the primary template, whose
*       member names pack_element<8> with an empty tail.  That is "wrong
*       number of template arguments", raised inside an instantiation and
*       therefore a hard error rather than a substitution failure.  It can
*       be neither caught nor probed, so pe_is_resolvable MUST NOT be
*       pointed at an out-of-range index - it would fail the BUILD, not
*       return false.  Section IV states the half that is checkable and
*       documents the half that is not.
*
*   What IS checkable at the boundary is the arity requirement: naming
* pack_element with an empty pack is a genuine substitution failure,
* because too-few-template-arguments is diagnosed during naming rather
* than during instantiation.  And the header's prescribed remedy - guard
* the index before accessing it - is checkable end to end: DPeElementOr
* mirrors pack_element_or in bsearch.hpp, and the point of it is that the
* out-of-range branch never NAMES pack_element at all.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/pack_element_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.20
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
I.    check plumbing            (D_PE_CHECK)
      --------------------------------------

II.   element fixtures          (DPeFirst, pe_tag, DPeList)
      -----------------------------------------------------

III.  rebuild machinery         (DPeRebuild, DPeIndicesMatch)
      --------------------------------------------------------

IV.   boundary probes           (pe_is_nameable, pe_binds_*, DPeElementOr)
      ---------------------------------------------------------------------

V.    test declarations
      -----------------
*/

#ifndef DJINTERP_TESTING_PACK_ELEMENT_TESTS_
#define DJINTERP_TESTING_PACK_ELEMENT_TESTS_ 1

// std
#include <cstddef>  // std::size_t
#include <cstdio>  // std::printf
#include <tuple>  // std::tuple
#include <type_traits>  // std::is_same, std::false_type, std::true_type
#include <utility>  // std::index_sequence, std::make_index_sequence
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#ifndef DTEST_SPEC_MODE
#include "../../../../inc/djinterp/cpp/meta/pack_element.hpp"                // the module under test
#include "djinterp/modules/test/cpp/test_traits.hpp"   // hostile type zoo + quantifiers
#endif
#ifdef DTEST_SPEC_MODE
#include "../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec, run_module
#endif


// the name ::djinterp::test exists in both faces for the dt alias below
// (test_defaults.hpp declares it in the spec face; this reopens it)
namespace djinterp { namespace test {} }

NS_DJINTERP
NS_TESTING

// dt names DTest; unconditional, the spec provider needs it
namespace dt = ::djinterp::test;

#ifndef DTEST_SPEC_MODE  // fixtures - normal mode only

// ===========================================================================
// I.   check plumbing
// ===========================================================================

// pack_element_check
//   function: records one assertion.  Clears _all on failure and emits a
// line naming the failing expression and its source line, so a red run
// says WHICH claim broke without a debugger.  Returns the outcome so a
// caller may also branch on it.
D_INLINE
bool pack_element_check(
    bool&       _all,
    bool        _ok,
    const char* _expression,
    int         _line
)
{
    // report the failure; the section keeps running so one break does
    // not mask the state of every claim after it
    if (!_ok)
    {
        std::printf("      ! line %d: %s\n", _line, _expression);
        _all = false;
    }

    return _ok;
}

// D_PE_CHECK
//   macro: states one claim about pack_element.hpp.  The condition is
// passed as __VA_ARGS__ so that a template argument list may contain
// commas (`std::is_same_v<a, b>` is one argument here, not two).
#define D_PE_CHECK(_all, ...)                                                 \
    ::djinterp::testing::pack_element_check((_all),                           \
                                            (__VA_ARGS__),                    \
                                            #__VA_ARGS__,                     \
                                            __LINE__)

// ===========================================================================
// II.  element fixtures
// ===========================================================================

// DPeFirst / DPeSecond / DPeThird / DPeFourth
//   type: four distinct, ordinary element types.  Distinct so that a wrong
// index is a visible failure rather than an accidental match.
struct DPeFirst
{};

struct DPeSecond
{};

struct DPeThird
{};

struct DPeFourth
{};

// pe_incomplete
//   type: declared and never defined.  pack_element only ever CARRIES its
// elements, so an incomplete type must survive at any position; this is
// the fixture that states it.
// forward declarations
struct pe_incomplete;

// pe_tag
//   type: a distinct element type per index, so a positional answer can be
// checked against the very index it came from.  This is what lets recursion
// depth become a parameter rather than a hand-written battery.
template<std::size_t _Number>
struct pe_tag
{
    static constexpr std::size_t value = _Number;
};

// DPeList
//   type: an inert type list.  Used as the comparison shape for a rebuilt
// pack - comparing two DPeList instantiations compares every element and
// its position in one std::is_same.
template<typename... _Types>
struct DPeList
{};

// ===========================================================================
// III. rebuild machinery
// ===========================================================================

// pe_rebuild_helper
//   trait: reconstructs a pack by visiting index 0.._N-1 through three
// independent routes - the alias, the struct's ::type, and
// std::tuple_element_t.  The index_sequence supplies the indices; the pack
// is passed alongside so that the two expansions do not share a pattern.
// forward declarations
template<typename    _Seq,
         typename... _Pack>
struct pe_rebuild_helper;

// pe_rebuild_helper (sequence case)
//   trait: the expansion over every index of the pack.
template<std::size_t... _Index,
         typename...    _Pack>
struct pe_rebuild_helper<std::index_sequence<_Index...>, _Pack...>
{
    // via_alias
    //   type: the pack rebuilt through pack_element_t.
    using via_alias = DPeList<pack_element_t<_Index, _Pack...>...>;

    // via_struct
    //   type: the pack rebuilt through pack_element<...>::type.
    using via_struct =
        DPeList<typename pack_element<_Index, _Pack...>::type...>;

    // via_tuple
    //   type: the pack rebuilt through std::tuple_element_t - an
    // independent oracle for the same mapping.
    using via_tuple =
        DPeList<std::tuple_element_t<_Index, std::tuple<_Pack...>>...>;
};

// DPeRebuild
//   trait: pe_rebuild_helper with the index sequence supplied.  Naming
// DPeRebuild<A, B, C>::via_alias and comparing it with DPeList<A, B, C> is
// the whole "every index answers correctly" claim in one expression.
template<typename... _Pack>
using DPeRebuild = pe_rebuild_helper<std::index_sequence_for<_Pack...>,
                                     _Pack...>;

// DPeOrigin
//   type: the pack in its original order, for comparison against a rebuild.
template<typename... _Pack>
using DPeOrigin = DPeList<_Pack...>;

// ---------------------------------------------------------------------------
//  one-parameter probes
// ---------------------------------------------------------------------------
//   DPeRebuild states "every index of ONE pack is right".  These state "ONE
// index is right for every type", which is the other axis: they are the
// shape the type-set quantifiers take, so a single line can put all 26
// adversarial types through the same position.

// pe_singleton_holds
//   trait: index 0 of the single-element pack _Type is _Type.  The base
// case, run over every type the zoo can produce.
template<typename _Type>
struct pe_singleton_holds
    : std::is_same<pack_element_t<0, _Type>, _Type>
{};

// pe_after_head_holds
//   trait: index 1 finds _Type sitting behind an ordinary head, so the
// RECURSIVE case carries an arbitrary element intact.
template<typename _Type>
struct pe_after_head_holds
    : std::is_same<pack_element_t<1, DPeFirst, _Type>, _Type>
{};

// pe_head_survives_tail
//   trait: index 0 still answers with the head when an arbitrary type sits
// behind it - the tail is carried, never inspected.
template<typename _Type>
struct pe_head_survives_tail
    : std::is_same<pack_element_t<0, DPeFirst, _Type>, DPeFirst>
{};

// pe_routes_agree
//   trait: true iff ALL THREE rebuild routes - the alias, the struct's
// ::type, and std::tuple_element_t - reproduce the pack exactly, in order.
// This is the strongest single statement available about a whole pack, and
// it lets a pack be spelled once rather than once per route.
template<typename... _Pack>
struct pe_routes_agree
    : std::bool_constant<
        ( std::is_same_v<typename DPeRebuild<_Pack...>::via_alias,
                         DPeOrigin<_Pack...>>  &&
          std::is_same_v<typename DPeRebuild<_Pack...>::via_struct,
                         DPeOrigin<_Pack...>>  &&
          std::is_same_v<typename DPeRebuild<_Pack...>::via_tuple,
                         DPeOrigin<_Pack...>> )>
{};

// pe_at_list
//   trait: indexes into a DPeList rather than a loose pack, so a long pack
// can be built once and then queried.
// forward declarations
template<std::size_t _Index,
         typename    _List>
struct pe_at_list;

// pe_at_list (list case)
//   trait: unpacks the list and forwards to the module.
template<std::size_t _Index,
         typename... _Pack>
struct pe_at_list<_Index, DPeList<_Pack...>>
{
    using type = pack_element_t<_Index, _Pack...>;
};

// pe_tag_list_helper
//   trait: builds DPeList<pe_tag<0>, pe_tag<1>, ...> of a chosen length.
// forward declarations
template<typename _Seq>
struct pe_tag_list_helper;

// pe_tag_list_helper (sequence case)
//   trait: one tag per index.
template<std::size_t... _Index>
struct pe_tag_list_helper<std::index_sequence<_Index...>>
{
    using type = DPeList<pe_tag<_Index>...>;
};

// DPeTagList
//   type: a pack of _Count distinct indexed types.
template<std::size_t _Count>
using DPeTagList =
    typename pe_tag_list_helper<std::make_index_sequence<_Count>>::type;

// pe_indices_match_helper
//   trait: whether index K of _List is pe_tag<K>, for every K in the
// sequence.  The fold has no short circuit, so every index is really
// instantiated.
// forward declarations
template<typename _List,
         typename _Seq>
struct pe_indices_match_helper;

// pe_indices_match_helper (sequence case)
//   trait: the fold over every index.
template<typename    _List,
         std::size_t... _Index>
struct pe_indices_match_helper<_List, std::index_sequence<_Index...>>
    : std::bool_constant<
        ( std::is_same_v<typename pe_at_list<_Index, _List>::type,
                         pe_tag<_Index>> && ... )>
{};

// DPeIndicesMatch
//   trait: every index below _Count of a _Count-long tag pack answers with
// its own tag.  This is the depth stress, stated as a parameter.
template<std::size_t _Count>
struct DPeIndicesMatch
    : pe_indices_match_helper<DPeTagList<_Count>,
                              std::make_index_sequence<_Count>>
{};

// ===========================================================================
// IV.  boundary probes
// ===========================================================================

// pe_is_nameable
//   trait: whether pack_element<_Index, _Pack...> can be NAMED.  Naming
// does not instantiate, so this is true even for an out-of-range index;
// what it does catch is the arity requirement, since too-few-template-
// arguments is diagnosed while naming and is therefore a genuine
// substitution failure.
template<std::size_t _Index,
         typename... _Pack>
struct pe_is_nameable
    : std::bool_constant<requires { typename pack_element<_Index,
                                                          _Pack...>; }>
{};

// pe_is_resolvable
//   trait: whether ::type can be resolved on pack_element<_Index,
// _Pack...>.
//
//   WARNING: resolving ::type INSTANTIATES the primary template, and an
// out-of-range index fails inside that instantiation - a hard error, not a
// substitution failure.  This trait must therefore only ever be pointed at
// an index that is in range, or at a pack so short that naming fails
// first (an empty pack, where the arity check rejects it before any
// instantiation happens).  Pointing it at an out-of-range index would fail
// the BUILD rather than return false.
template<std::size_t _Index,
         typename... _Pack>
struct pe_is_resolvable
    : std::bool_constant<requires { typename pack_element<_Index,
                                                          _Pack...>::type; }>
{};

// pe_is_resolvable<_Index>
//   trait: an empty pack never resolves.  pack_element needs at least one
// type, so pack_element<_Index> cannot even be named: GCC and Clang take that
// as an unsatisfied requirement, MSVC as a hard error.  The empty pack is
// answered here instead, without naming it; pe_binds_indexed checks the
// signature that needs the one type.
template<std::size_t _Index>
struct pe_is_resolvable<_Index>
    : std::false_type
{};

// pe_binds_indexed
//   trait: true when _Op has the STRUCT's exact template signature - a
// std::size_t index, one required type, then a pack.  Binding a template
// as a template template argument checks its signature without
// instantiating it.
template<template<std::size_t, typename, typename...> class _Op>
struct pe_binds_indexed : std::true_type
{};

// pe_binds_alias
//   trait: true when _Op has the ALIAS's signature - a std::size_t index
// and a pack, with no separately required head.
template<template<std::size_t, typename...> class _Op>
struct pe_binds_alias : std::true_type
{};

// pe_element_or_helper
//   trait: the out-of-range branch of the guarded accessor.  It yields the
// fallback and, crucially, never NAMES pack_element - which is what keeps
// the hard error from firing.
template<bool        _InRange,
         std::size_t _Index,
         typename    _Fallback,
         typename... _Pack>
struct pe_element_or_helper
{
    using type = _Fallback;
};

// pe_element_or_helper (in-range case)
//   trait: the index is known good, so the module may be consulted.
template<std::size_t _Index,
         typename    _Fallback,
         typename... _Pack>
struct pe_element_or_helper<true, _Index, _Fallback, _Pack...>
{
    using type = pack_element_t<_Index, _Pack...>;
};

// DPeElementOr
//   type: the guard the header prescribes for a caller that may pass an
// invalid index - the _Index-th element when the pack is long enough, and
// _Fallback otherwise.  Mirrors pack_element_or in bsearch.hpp, and exists
// here so the header's stated remedy is tested rather than assumed.
template<std::size_t _Index,
         typename    _Fallback,
         typename... _Pack>
using DPeElementOr =
    typename pe_element_or_helper<(_Index < sizeof...(_Pack)),
                                  _Index,
                                  _Fallback,
                                  _Pack...>::type;
#endif  // !DTEST_SPEC_MODE  (fixtures)

// ===========================================================================
// V.   test declarations
// ===========================================================================

// section I - indexing (pack_element_tests_indexing.cpp)
bool tests_pack_element_base_case();
bool tests_pack_element_recursion();
bool tests_pack_element_trait_shape();

// section II - the alias (pack_element_tests_alias.cpp)
bool tests_pack_element_alias_equivalence();
bool tests_pack_element_alias_arity();

// section III - element fidelity (pack_element_tests_types.cpp)
bool tests_pack_element_type_preservation();
bool tests_pack_element_hostile_pack();
bool tests_pack_element_duplicates();

// section IV - bounds and the guard (pack_element_tests_bounds.cpp)
bool tests_pack_element_arity_contract();
bool tests_pack_element_guarded_access();
bool tests_pack_element_depth();

// - the spec provider: spec mode only ----------------------------------------
#ifdef DTEST_SPEC_MODE
// pack_element_spec
//   function: the suite as DTest's module spec, one block per section.
inline
dt::DModuleSpec
pack_element_spec()
{
    return dt::DModuleSpec{
        "pack_element",
        "direct positional access into a typename parameter pack, without "
        "routing through std::tuple",
        {
            dt::DBlockSpec{
                "indexing",
                "Indexing",
                {
                    { "tests_pack_element_base_case",
                      "The index-0 specialization",
                      &tests_pack_element_base_case },
                    { "tests_pack_element_recursion",
                      "The primary template - one head peeled per step",
                      &tests_pack_element_recursion },
                    { "tests_pack_element_trait_shape",
                      "pack_element AS A TYPE, independent of the answer it "
                      "carries",
                      &tests_pack_element_trait_shape },
                }
            },
            dt::DBlockSpec{
                "alias",
                "The pack_element_t alias",
                {
                    { "tests_pack_element_alias_equivalence",
                      "pack_element_t against the struct it abbreviates",
                      &tests_pack_element_alias_equivalence },
                    { "tests_pack_element_alias_arity",
                      "The two templates' SIGNATURES, and the asymmetry "
                      "between them",
                      &tests_pack_element_alias_arity },
                }
            },
            dt::DBlockSpec{
                "types",
                "Element fidelity",
                {
                    { "tests_pack_element_type_preservation",
                      "Elements come back EXACTLY as they went in",
                      &tests_pack_element_type_preservation },
                    { "tests_pack_element_hostile_pack",
                      "The whole adversarial type zoo as a single pack",
                      &tests_pack_element_hostile_pack },
                    { "tests_pack_element_duplicates",
                      "Packs in which the same type appears more than once",
                      &tests_pack_element_duplicates },
                }
            },
            dt::DBlockSpec{
                "bounds",
                "Bounds and the guard",
                {
                    { "tests_pack_element_arity_contract",
                      "Where the out-of-range error lives, and which half of "
                      "it is testable",
                      &tests_pack_element_arity_contract },
                    { "tests_pack_element_guarded_access",
                      "The remedy the header prescribes for a caller that may "
                      "pass a bad index",
                      &tests_pack_element_guarded_access },
                    { "tests_pack_element_depth",
                      "Recursion depth as a parameter rather than a "
                      "hand-written battery",
                      &tests_pack_element_depth },
                }
            },
        }
    };
}
#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTING_PACK_ELEMENT_TESTS_
