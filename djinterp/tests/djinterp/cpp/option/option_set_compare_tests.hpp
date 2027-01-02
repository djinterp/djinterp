/*******************************************************************************
* djinterp [option]                                 option_set_compare_tests.hpp
*
*   Declarations, fixtures, and section block-providers for the
* option_set_compare.hpp unit suite.
*
*   The header is a set of compile-time comparison traits over DOptionSet<>,
* entirely type-level and available at the framework's base standard (fold
* expressions and inline-variable shorthands; no concepts, no value face), so
* the suite is UNCONDITIONAL - every test compiles and runs at both C++17 and
* C++20 with no version gating.
*
*   NOTE ON THE CORRECTED HEADER:
*   The shipped header's Section V ("extractors": extract_actual /
* extract_default / extract_effective) referenced the retired actual<> /
* default_ option-carrier vocabulary (option_actual_tag_t / option_default_tag_t
* / actual<> / default_), which option_override.hpp documents as "no longer
* defined anywhere in the option layer".  That section made the whole header
* fail to compile.  The corrected header removes Section V and drops the
* now-dangling `= extract_actual` default on option_set_value_eq (so _Extract is
* a REQUIRED parameter).  The value-equality trait is still fully covered here:
* it is extractor-parameterized by design, so the suite exercises it through a
* self-contained custom extractor (extract_cmp_val below) over a local value
* carrier - no retired vocabulary required.
*
*   VERIFICATION MODEL:
*   Every facet is a compile-time trait, pinned with a `static_assert` on a
* `constexpr bool` that is then returned for the runner to record (the assert is
* the real check; the return drives instantiation and yields a verdict).
*
*   LAYOUT:
*     - one .hpp (this file): declarations + fixtures + block-providers,
*     - one .cpp per section group of option_set_compare.hpp:
*         option_set_compare_tests_keylist.cpp   (I + II. key lists +
*                                                         operations)
*         option_set_compare_tests_congruity.cpp (III.   key / type congruity)
*         option_set_compare_tests_carriers.cpp  (IV.    value carriers +
*                                                        carrier_eq)
*         option_set_compare_tests_value_eq.cpp  (V.     option_set_value_eq)
*     - one runner (option_set_compare_tests_runner.cpp) with main().
*
*   All unit tests live FLAT in namespace djinterp::testing.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/option/option_set_compare_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.07
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
I.    FIXTURES              (key enum / expander / value carrier + extractor)
      -----------------------------------------------------------------------

II.   TEST DECLARATIONS     (per section, flat in djinterp::testing)
      --------------------------------------------------------------

III.  BLOCK PROVIDERS        (one DBlockSpec per section group)
      ---------------------------------------------------------
*/

#ifndef DJINTERP_OPTION_SET_COMPARE_TESTS_
#define DJINTERP_OPTION_SET_COMPARE_TESTS_ 1

// std
#include <tuple>        // std::tuple
#include <type_traits>  // std::is_same, for the sections
// djinterp
// djinterp (resolved via the project include path)
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // DTest's specs and runners
#ifndef DTEST_SPEC_MODE
#include "djinterp/cpp/option/option_set_compare.hpp"  // DKeyList, congruity,
                                                       // value carriers,
                                                       // value_eq
#endif  // !DTEST_SPEC_MODE

NS_DJINTERP
NS_TESTING

#ifndef DTEST_SPEC_MODE   // fixtures: normal face only
// ===========================================================================
// I.   FIXTURES
// ===========================================================================
//   One scoped key enum for the members of any one set (DOptionSet enforces a
// uniform key_type, and the congruity traits compare within that type).  The
// expander drives DOptionSet's flat view so the "flat-view aware" claim can be
// checked.  DCmpVal is a local stand-in for a compile-time value carried in an
// option's args, and extract_cmp_val is a self-contained extractor over it -
// this is what exercises option_set_value_eq without the retired actual<> /
// default_ carriers (see the header note above).

enum class cmp_key { a, b, c, d };

// multi-expander: contributes options for keys a and b through ::expanded_t
struct DCmpExpanderAb
{
    using expanded_t = std::tuple<DOption<cmp_key::a>, DOption<cmp_key::b>>;
};

// passthrough marker: contributes nothing
struct DCmpMarker
{
    using expanded_t = std::tuple<>;
};

// DCmpVal
//   a local compile-time value carrier, meant to sit in an option's args as
// DOption<K, DCmpVal<V>>.  Stands in for whatever value carrier a real caller
// would use now that actual<> / default_ are gone.
template<auto _V>
struct DCmpVal
{};

// multi-expander: contributes options for keys a and b, each with a value
struct DCmpExpanderValues
{
    using expanded_t = std::tuple<DOption<cmp_key::a, DCmpVal<5>>,
                                  DOption<cmp_key::b, DCmpVal<10>>>;
};

// extract_cmp_val
//   a self-contained unary extractor in the {DValueAbsent | DValuePresent<V>}
// interface: DValuePresent<V> when the option leads with DCmpVal<V>, else
// DValueAbsent, which the primary gives for every other option.
template<typename _Opt>
struct extract_cmp_val
{
    using type = DValueAbsent;
};

template<auto _Key,
         auto _V,
         typename... _Rest>
struct extract_cmp_val<DOption<_Key, DCmpVal<_V>, _Rest...>>
{
    using type = DValuePresent<_V>;
};

#endif  // !DTEST_SPEC_MODE

// ===========================================================================
// II.  TEST DECLARATIONS
// ===========================================================================

// - I + II.  key lists + operations -
bool keylist_key_list_size();
bool keylist_option_set_keys();
bool keylist_value_in_pack();
bool keylist_subset();
bool keylist_equal();

// - III.  congruity -
bool congruity_key();
bool congruity_type();
bool congruity_type_stronger_than_key();
bool congruity_type_expander();

// - IV.  value carriers -
bool carriers_value_absent();
bool carriers_value_present();
bool carriers_carrier_eq();

// - V.  option_set_value_eq -
bool value_eq_equal();
bool value_eq_value_differs();
bool value_eq_keys_differ();
bool value_eq_absent_carrier();
bool value_eq_empty();
bool value_eq_expander();

// ===========================================================================
// III. BLOCK PROVIDERS
// ===========================================================================

::djinterp::test::DBlockSpec option_set_compare_keylist_block();
::djinterp::test::DBlockSpec option_set_compare_congruity_block();
::djinterp::test::DBlockSpec option_set_compare_carriers_block();
::djinterp::test::DBlockSpec option_set_compare_value_eq_block();

// ===========================================================================
// SPEC PROVIDER   (spec face - the runner hands this to run_module)
// ===========================================================================
#ifdef DTEST_SPEC_MODE
inline
::djinterp::test::DModuleSpec option_set_compare_spec()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DModuleSpec mod;
    mod.name       = "option_set_compare.hpp";
    mod.descriptor = "key lists, key/type congruity, value carriers, parameterized value equality";

    mod.blocks.push_back(tt::option_set_compare_keylist_block());     // I + II.
    mod.blocks.push_back(tt::option_set_compare_congruity_block());   // III.
    mod.blocks.push_back(tt::option_set_compare_carriers_block());    // IV.
    mod.blocks.push_back(tt::option_set_compare_value_eq_block());    // V.

    return mod;
}
#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_OPTION_SET_COMPARE_TESTS_
