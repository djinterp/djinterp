/*******************************************************************************
* djinterp [option]                                             option_tests.hpp
*
*   Declarations, fixtures, and section block-providers for the option.hpp
* unit suite.  option.hpp is a purely TYPE-LEVEL header (the core DOption<>
* aggregate, the is_option detection trait, and the C++20 option_type /
* unary_option_type / args_option_type concept analogs), so the suite
* verifies its contract at COMPILE TIME.
*
*   VERIFICATION MODEL (why static_assert AND a returned bool):
*   Every test function pins its facet with a `static_assert` on a
* `constexpr bool` - that is the real, strongest check for a metaprogramming
* header: a regression fails the build at the exact assertion, with a message.
* The very same `constexpr bool` is then RETURNED so the framework's runtime
* runner (run_module) has a verdict to record and a report to print, and so
* every DOption<> specialization named here is actually instantiated (that is
* the coverage).  When the header is correct the asserts hold and the report
* is green; if it ever regresses, the offending translation unit stops
* compiling at the precise facet - which for a type-level header is the ideal
* signal.
*
*   LAYOUT:
*     - one .hpp (this file): declarations + fixtures + block-providers,
*     - one .cpp per section of option.hpp:
*         option_sentinels_tests.cpp   (I.   DArgNotFound / arg_npos)
*         option_core_tests.cpp        (II.  DOption<> core type)
*         option_is_option_tests.cpp   (III. is_option / is_option_v)
*         option_tests_concepts.cpp    (IV.  option_type / unary_option_type /
*                                            args_option_type)
*     - one runner (option_tests_runner.cpp) with main().
*
*   All unit tests live FLAT in namespace djinterp::testing (no nesting).
*   The framework spec model (DModuleSpec / DBlockSpec / DTestSpec) and the
* run_module entry point come from test_defaults.hpp; the header under test
* comes from option.hpp.  Both resolve through the project's configured
* include path (the `inc/` root), matching the rest of the framework.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/option/option_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.06
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
I.    FIXTURES              (sample keys / arg tags / decoy / NTTP source)
      --------------------------------------------------------------------

II.   MEMBER DETECTORS      (SFINAE presence probes for the DOption<> surface)
      -----------------------------------------------------------------------

III.  TEST DECLARATIONS     (per section, flat in djinterp::testing)
      --------------------------------------------------------------

IV.   BLOCK PROVIDERS        (one DBlockSpec per section)
      ---------------------------------------------------
*/

#ifndef DJINTERP_OPTION_TESTS_
#define DJINTERP_OPTION_TESTS_ 1

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple
#include <type_traits>  // std::false_type, std::void_t, std::true_type
// djinterp
// djinterp (resolved via the project include path)
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // DTest's specs and runners
#ifndef DTEST_SPEC_MODE
#include "djinterp/cpp/option/option.hpp"      // the header under test
#endif  // !DTEST_SPEC_MODE

NS_DJINTERP
NS_TESTING

#ifndef DTEST_SPEC_MODE   // fixtures: normal face only
// ===========================================================================
// I.   FIXTURES
// ===========================================================================
//   DOption<> imposes NO meaning on its key or args, so the fixtures are the
// most neutral shapes that still exercise every axis: a scoped key enum, a
// second scoped enum (for key-type distinctness), an unscoped enum, a few
// opaque arg tags, a duck-typed "looks like an option but is not" decoy, and
// a linkage-bearing object for a pointer-valued NTTP key.

// scoped key enums
enum class opt_key  { alpha, beta, gamma };
enum class opt_key2 { red, green };

// unscoped (plain) key enum
enum opt_plain_key { opk_zero, opk_one };

// opaque arg tags (args are stored verbatim; DOption<> never inspects them)
struct DArgA {};
struct DArgB {};
struct DArgC {};

// DOptionDecoy
//   fixture: a type that duck-types the entire DOption<> member surface yet is
// NOT a DOption<...> specialization.  is_option must reject it - detection is
// by template identity, never by structural shape.
struct DOptionDecoy
{
    using key_type  = opt_key;
    using args_type = std::tuple<DArgA>;

    static constexpr opt_key     key       = opt_key::alpha;
    static constexpr bool        has_args  = true;
    static constexpr std::size_t arg_count = 1;
};

// opt_nttp_object
//   fixture: a constexpr object with linkage, usable as the referent of a
// pointer-valued non-type template parameter (DOption<&opt_nttp_object>).
inline constexpr int opt_nttp_object = 7;

// ===========================================================================
// II.  MEMBER DETECTORS
// ===========================================================================
//   SFINAE presence probes for each member of the DOption<> surface.  Needed
// because the unary form deliberately OMITS args_type: naming it directly on
// a unary option would be a hard error, so absence is asserted through a
// probe, not an access.  Each yields a plain constexpr bool via ::value.

template<typename _T, typename = void>
struct has_key_type_member : std::false_type {};
template<typename _T>
struct has_key_type_member<_T, std::void_t<typename _T::key_type>>
    : std::true_type {};

template<typename _T, typename = void>
struct has_args_type_member : std::false_type {};
template<typename _T>
struct has_args_type_member<_T, std::void_t<typename _T::args_type>>
    : std::true_type {};

template<typename _T, typename = void>
struct has_key_value_member : std::false_type {};
template<typename _T>
struct has_key_value_member<_T,
                            std::void_t<decltype(_T::key)>> : std::true_type {};

template<typename _T, typename = void>
struct has_has_args_member : std::false_type {};
template<typename _T>
struct has_has_args_member<_T, std::void_t<decltype(_T::has_args)>>
    : std::true_type {};

template<typename _T, typename = void>
struct has_arg_count_member : std::false_type {};
template<typename _T>
struct has_arg_count_member<_T, std::void_t<decltype(_T::arg_count)>>
    : std::true_type {};

#endif  // !DTEST_SPEC_MODE

// ===========================================================================
// III. TEST DECLARATIONS
// ===========================================================================
//   Every test is a nullary predicate returning true iff its facet holds.
// Grouped by the section of option.hpp it covers; all flat in this namespace.

// - I.  DArgNotFound / arg_npos sentinels -
bool sentinel_arg_not_found_shape();
bool sentinel_arg_not_found_distinct();
bool sentinel_arg_npos_value();
bool sentinel_arg_npos_type();

// - II.  DOption<> core type -
bool core_unary_members();
bool core_unary_member_surface();
bool core_args_single_members();
bool core_args_single_member_surface();
bool core_args_multi_counts();
bool core_args_many();
bool core_arg_count_matches_tuple_size();
bool core_key_type_variety();
bool core_key_value_variety();
bool core_key_nullptr();
bool core_key_pointer();
bool core_args_not_flattened();
bool core_args_duplicates_preserved();
bool core_args_ref_cv_ptr();
bool core_type_identity_same();
bool core_type_identity_distinct();

// - III.  is_option / is_option_v -
bool isopt_true_forms();
bool isopt_false_nonoptions();
bool isopt_struct_does_not_clean();
bool isopt_v_cleans_cvref();
bool isopt_decoy_rejected();
bool isopt_trait_shape();

// - IV.  option_type / unary_option_type / args_option_type (C++20 concepts) -
#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS
bool concept_option_tracks_trait();
bool concept_unary_positive_negative();
bool concept_args_positive_negative();
bool concept_unary_args_exclusive();
bool concept_reference_edge();
bool concept_constrains_overloads();
#endif

// ===========================================================================
// IV.  BLOCK PROVIDERS
// ===========================================================================
//   One block per section.  Each returns a fully-populated DBlockSpec that a
// runner folds into the option.hpp DModuleSpec.  option_concepts_block is
// declared unconditionally; below C++20 it yields an empty block (there is no
// concept surface to test), so the runner needs no version gate at its call
// site.

::djinterp::test::DBlockSpec option_sentinels_block();
::djinterp::test::DBlockSpec option_core_block();
::djinterp::test::DBlockSpec option_is_option_block();
::djinterp::test::DBlockSpec option_concepts_block();

// ===========================================================================
// SPEC PROVIDER   (spec face - the runner hands this to run_module)
// ===========================================================================
#ifdef DTEST_SPEC_MODE
inline
::djinterp::test::DModuleSpec option_spec()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DModuleSpec mod;
    mod.name       = "option.hpp";
    mod.descriptor = "Core option<> type, is_option detection trait, and the "
                     "Option/UnaryOption/ArgsOption concept analogs.";
    mod.blocks.push_back(tt::option_sentinels_block());   // I.   sentinels
    mod.blocks.push_back(tt::option_core_block());        // II.  DOption<> core
    mod.blocks.push_back(tt::option_is_option_block());   // III. is_option
    // IV.  concepts (C++20)
    mod.blocks.push_back(tt::option_concepts_block());

    return mod;
}
#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_OPTION_TESTS_
