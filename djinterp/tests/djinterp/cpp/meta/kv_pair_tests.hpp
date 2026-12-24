/*******************************************************************************
* djinterp [meta]                                              kv_pair_tests.hpp
*
* Unit test suite for kv_pair.hpp - the minimal key-value pair.
*   Two faces, selected by DTEST_SPEC_MODE (see djinterp_testing.html S3):
*
*     - normal mode (the section TUs): pulls in the header under test and
*       exposes the fixtures + the D_KV_CHECK macro.
*     - spec  mode (the runner):       pulls in test_defaults.hpp and exposes
*       kv_pair_spec(), the module -> block -> test description.
*
*   WHAT IS UNDER TEST.  DKvPair<K, V> is a small aggregate-like value type with
* two public members (key, value), named by the key/value contract, the nested typedefs key_type / value_type,
* four constructors (default, const-ref key+value, rvalue key+value), the three
* comparison operators, key_eq, and the free make_kv factory.  It satisfies the
* key/value structural contract meta/kv.hpp detects (a key and a value),
* which section III checks.
*
*   THE SEMANTICS THAT MATTER.  operator== and operator!= consult the key and
* the value; key_eq consults the key alone, as C's d_option_key_eq does beside
* d_option_eq; operator< orders by key alone. So two pairs with the same key but
* different values are key-equal, not equal, and a sorted option_set orders
* purely by key. The fixtures below make "same key, different value" and
* "different key, same value" both expressible.
*
*   CONSTEXPR.  The value/rvalue constructors, the three operators and key_eq
* are constexpr, so a DKvPair can live in a constant expression; make_kv is
* D_CONSTEXPR (constexpr under the normal build).  The tests assert several of
* these facts at compile time with static_assert in addition to at runtime.
*
*   THE FIXTURE VOCABULARY (normal mode only)
*     ii              a shorthand for DKvPair<int, int>, the common case.
*     tracked         a move-observing value type (counts how many times it was
*                     moved-constructed) so the rvalue constructor can be shown
*                     to actually MOVE its operands rather than copy them.
*     Key literals are just ints; the "same key / different value" and "different
*     key / same value" pairs are formed inline in each body.
*
*   BUILD PREREQUISITE: none.  kv_pair.hpp compiles as shipped.
*
* CONTENTS
*   I.    CONSTRUCTION   (kv_pair_tests_construction.cpp)
*   II.   COMPARISON     (kv_pair_tests_comparison.cpp)
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/kv_pair_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.25
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_TESTS_KV_PAIR_TESTS_
#define DJINTERP_TESTS_KV_PAIR_TESTS_ 1

// std
#include <cstdio>  // std::printf
#include <string>
#include <type_traits>
#include <utility>
// djinterp
// - (part 1) mode-gated includes --------------------------------------------
#include <djinterp/cpp/djinterp.hpp>  // framework root
#ifndef DTEST_SPEC_MODE
#include "../../../../inc/djinterp/cpp/meta/kv_pair.hpp"                          // the header under test (normal)
#endif
#ifdef DTEST_SPEC_MODE
#include "djinterp/modules/test/cpp/test_defaults.hpp"      // DModuleSpec + run_module (spec)
#endif

// the name ::djinterp::test exists in both faces for the dt alias below
// (test_defaults.hpp declares it in the spec face; this reopens it)
namespace djinterp { namespace test {} }

NS_DJINTERP
NS_TESTING

// dt names the entities under test (djinterp::test).  Declared UNCONDITIONALLY.
namespace dt = ::djinterp::test;

// kv_pair_check
//   function: routes one D_KV_CHECK evaluation.  Prints the failing expression
// and its location and hands the condition back.  Self-contained (<cstdio>).
inline
bool kv_pair_check(
    bool        _condition,
    const char* _expression,
    const char* _file,
    int         _line
)
{
    if (!_condition)
    {
        std::printf("    [FAIL] %s:%d: %s\n", _file, _line, _expression);
    }

    return _condition;
}

// D_KV_CHECK
//   macro: evaluate a checked expression exactly once; on failure report it and
// early-return false from the enclosing tests_* body.  Variadic so a top-level
// comma inside a trait expression passes through whole.  The `KV` suffix is
// this suite's unique two letters.
#define D_KV_CHECK(...)                                                       \
    do                                                                        \
    {                                                                         \
        if (!::djinterp::testing::kv_pair_check(                              \
                 (__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__))            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    }                                                                         \
    while (0)

#ifndef DTEST_SPEC_MODE  // (part 1 cont.) fixtures - normal mode only

///////////////////////////////////////////////////////////////////////////////
///             F.1   SHORTHANDS                                            ///
///////////////////////////////////////////////////////////////////////////////

// ii
//   alias: the common DKvPair<int, int>, so a body reads ii(1, 2) rather than
// restating the type each time.
using ii = DKvPair<int, int>;

///////////////////////////////////////////////////////////////////////////////
///             F.2   MOVE-OBSERVING VALUE                                  ///
///////////////////////////////////////////////////////////////////////////////

// tracked
//   struct: a value type that counts move-constructions in a member, so the
// rvalue DKvPair constructor can be shown to MOVE its operands.  Comparable by
// its tag so it can serve as a key.
struct tracked
{
    int  m_tag   = 0;
    int  m_moves = 0;

    tracked() = default;
    explicit tracked(int _t) : m_tag(_t), m_moves(0) {}

    tracked(const tracked& _o) : m_tag(_o.m_tag), m_moves(_o.m_moves) {}
    tracked(tracked&& _o) noexcept : m_tag(_o.m_tag), m_moves(_o.m_moves + 1) {}

    tracked& operator=(
        const tracked&
    ) = default;
    tracked& operator=(
        tracked&&
    ) noexcept = default;

    bool operator==(const tracked& _o) const { return m_tag == _o.m_tag; }
    bool operator!=(const tracked& _o) const { return m_tag != _o.m_tag; }
    bool operator<(const tracked& _o) const  { return m_tag < _o.m_tag; }
};

#endif  // !DTEST_SPEC_MODE  (fixtures)

// - (part 2) declarations - visible in BOTH modes --------------------------

// I.   CONSTRUCTION   (kv_pair_tests_construction.cpp)
bool tests_construction_member_typedefs();
bool tests_construction_value_constructor_sets_members();
bool tests_construction_default_constructor();
bool tests_construction_rvalue_constructor_moves();
bool tests_construction_make_kv_deduces_decayed_types();
bool tests_construction_is_constexpr_constructible();

// II.  COMPARISON   (kv_pair_tests_comparison.cpp)
bool tests_comparison_equality_is_key_and_value();
bool tests_comparison_inequality_is_its_negation();
bool tests_comparison_key_eq_is_key_only();
bool tests_comparison_ordering_is_by_key();
bool tests_comparison_value_moves_equality_not_order();
bool tests_comparison_operators_are_constexpr();
bool tests_comparison_with_string_keys();

// III. CONTRACT     (kv_pair_tests_contract.cpp)
bool tests_contract_is_kv_pair();
bool tests_contract_members_are_the_contracts();

// - (part 3) the spec provider - spec mode only ----------------------------
#ifdef DTEST_SPEC_MODE

// kv_pair_spec
//   function: the authoritative description of this suite.
inline
dt::DModuleSpec kv_pair_spec()
{
    return dt::DModuleSpec{
        "kv_pair",
        "The minimal key-value pair kv_pair<K, V>: two public members, the "
        "key_type / value_type typedefs, four constructors (default, const-ref, "
        "rvalue), three comparison operators, key_eq, and the make_kv "
        "factory. operator== and != consult the key and the value; key_eq "
        "the key alone, as C's d_option_key_eq does; operator< orders by key, "
        "so a sorted option_set orders by key alone. The constructors, "
        "operators and key_eq are constexpr. This suite pins construction "
        "and member layout, make_kv's decayed-type deduction, the move "
        "behaviour of the rvalue constructor, and the comparisons across "
        "value and key variation.",
        {
            dt::DBlockSpec{
                "construction",
                "Building a kv_pair and its type surface: the nested typedefs, "
                "the value and default constructors, the moving rvalue "
                "constructor, make_kv's decayed deduction, and constexpr "
                "constructibility.",
                {
                    { "tests_construction_member_typedefs",
                      "kv_pair<K, V> exposes key_type = K and value_type = V.",
                      &tests_construction_member_typedefs },
                    { "tests_construction_value_constructor_sets_members",
                      "The const-ref constructor stores the key and value in "
                      "key and value.",
                      &tests_construction_value_constructor_sets_members },
                    { "tests_construction_default_constructor",
                      "The default constructor yields a pair whose members are "
                      "then assignable and read back.",
                      &tests_construction_default_constructor },
                    { "tests_construction_rvalue_constructor_moves",
                      "The rvalue constructor MOVES its operands rather than "
                      "copying them, observed through a move-counting value "
                      "type.",
                      &tests_construction_rvalue_constructor_moves },
                    { "tests_construction_make_kv_deduces_decayed_types",
                      "make_kv deduces decayed key and value types - a string "
                      "literal and a const int& become std::string and int - "
                      "and builds the corresponding kv_pair.",
                      &tests_construction_make_kv_deduces_decayed_types },
                    { "tests_construction_is_constexpr_constructible",
                      "A kv_pair<int, int> can be built and read in a constant "
                      "expression.",
                      &tests_construction_is_constexpr_constructible },
                }
            },
            dt::DBlockSpec{
                "comparison",
                "The comparisons: equality and inequality consult the key and "
                "the value, key_eq and the ordering the key alone; all are "
                "constexpr, and they hold for non-trivial key types.",
                {
                    { "tests_comparison_equality_is_key_and_value",
                      "Two pairs compare equal only when both their keys and "
                      "their values are equal.",
                      &tests_comparison_equality_is_key_and_value },
                    { "tests_comparison_inequality_is_its_negation",
                      "operator!= is the negation of ==: true when the keys or "
                      "the values differ.",
                      &tests_comparison_inequality_is_its_negation },
                    { "tests_comparison_key_eq_is_key_only",
                      "key_eq is true when the keys are equal, whatever the "
                      "values.",
                      &tests_comparison_key_eq_is_key_only },
                    { "tests_comparison_ordering_is_by_key",
                      "operator< orders by key: a smaller key is less regardless "
                      "of values, and equal keys are not less than one another.",
                      &tests_comparison_ordering_is_by_key },
                    { "tests_comparison_value_moves_equality_not_order",
                      "Holding the key fixed and varying only the value changes "
                      "== and != and leaves key_eq and < as they are.",
                      &tests_comparison_value_moves_equality_not_order },
                    { "tests_comparison_operators_are_constexpr",
                      "==, !=, key_eq and < are usable in constant "
                      "expressions.",
                      &tests_comparison_operators_are_constexpr },
                    { "tests_comparison_with_string_keys",
                      "The comparisons work for a non-trivial key type "
                      "(std::string): equal string keys are key-equal but not "
                      "equal with differing values, and ordering follows the "
                      "string key.",
                      &tests_comparison_with_string_keys },
                }
            },
            dt::DBlockSpec{
                "contract",
                "DKvPair against the key/value structural contract meta/kv.hpp "
                "detects: its members are named key and value, so is_kv_pair "
                "holds and the contract's readers see a pair.",
                {
                    { "tests_contract_is_kv_pair",
                      "has_kv_key, has_kv_value and is_kv_pair hold, and "
                      "kv_key_t / kv_value_t name the pair's types.",
                      &tests_contract_is_kv_pair },
                    { "tests_contract_members_are_the_contracts",
                      "key and value are public data members, reachable by "
                      "pointer to member; a pair of trivial types is "
                      "kv-addressable.",
                      &tests_contract_members_are_the_contracts },
                }
            },
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_KV_PAIR_TESTS_
