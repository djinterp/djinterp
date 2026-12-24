/*******************************************************************************
* djinterp [container]                         container_filter_traits_tests.hpp
*
*   Declarations, shared helpers, and helper container TYPES for the
* container_filter_traits.hpp unit-test suite.  The section translation units
* (container_filter_traits_tests_*.cpp) DEFINE the tests_* functions declared
* here; the runner (in the config tree) calls them.  Every test function is
* flat in djinterp::testing and returns true on success.
*
*   MECHANISM.  The Filterability traits are compile-time facts, so each check
* compares a constant trait reading against its expected result.  A failing
* check prints the offending expression and drives the function's bool result
* to false, which the runner reports and turns into a non-zero exit code - the
* runtime contract the DTest runner is built around.
*
*   HELPER TYPES.  Five custom container-shaped types exercise branches the
* standard library cannot reach on its own:
*     - DNativeFilterable   a filterable source that exposes its OWN
*                           filter(bool(*)(const value_type&)) primitive; the
*                           only way to reach has_native_filter / the `native`
*                           strategy (no std container has a filter() member).
*     - DNativeWrongSig    a filterable source whose filter() has the WRONG
*                           signature, confirming native detection is signature-
*                           precise (has_native_filter is FALSE, and the
*                           strategy falls through to `indexed`).
*     - DSortedSeq          an ordered, filterable sequence that opts into the
*                           sorted invariant, the only way to make
*                           filter_preserves_sortedness TRUE (a std::set is
*                           `monotone`, not `sorted`, on the sortedness axis).
*     - value_only          exposes a value_type but is NOT iterable, so it is
*                           not a filter source (the iterability conjunct fails).
*     - DIterableNoValue   iterable (begin()/end()) but exposes NO value_type,
*                           so it is not a source either (the value_type
*                           conjunct fails) - isolating the other half of the
*                           is_filter_source conjunction.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/container_filter_traits_tests.hpp
* link(s):   TBA
* author(s): unit-test suite                                 created: 2026.07.15
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_CONTAINER_FILTER_TRAITS_TESTS_
#define DJINTERP_CONTAINER_FILTER_TRAITS_TESTS_ 1

// std
#include <array>
#include <cstddef>  // std::size_t
#include <cstdio>  // std::printf
#include <deque>
#include <forward_list>
#include <iterator>  // std::bidirectional_iterator_tag, std::iterator_traits
#include <list>
#include <map>
#include <set>
#include <string>
#include <type_traits>  // std::is_base_of
#include <unordered_set>  // std::unordered_set
#include <vector>
// djinterp
// djinterp (bare include; the leaf CMakeLists adds inc/djinterp/cpp/container/traits)
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#ifndef DTEST_SPEC_MODE
#include "../../../../../inc/djinterp/cpp/container/traits/container_filter_traits.hpp"  // the header under test
#endif
#ifdef DTEST_SPEC_MODE
#include "../../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec, run_module
#endif

#ifndef DTEST_SPEC_MODE  // fixtures - normal mode only

// NS_TESTING / D_KEYWORD_TESTING may not be defined by the core headers; mirror
// the defensive guard test_common.hpp uses so this header stands alone.
#ifndef D_KEYWORD_TESTING
    #define D_KEYWORD_TESTING   testing
#endif  // D_KEYWORD_TESTING

#ifndef NS_TESTING
    #define NS_TESTING          D_NAMESPACE(D_KEYWORD_TESTING)
#endif  // NS_TESTING

// D_CF_CHECK
//   macro: the per-suite runtime check (unique letters: CF = Container Filter).
// Records a failure into the enclosing function's `_cf_ok` accumulator and
// prints the offending expression, so the runner's FAIL line is actionable.
// Each `_cond` is a compile-time-constant trait reading, so the check is
// deterministic.  Always pass the condition already wrapped in parentheses so
// interior template commas (map<int,int>, array<int,N>, is_same<A,B>) survive
// macro argument splitting.
#define D_CF_CHECK(_cond)                                                     \
    do {                                                                      \
        if (!(_cond)) {                                                       \
            std::printf("    - check failed: %s\n", #_cond);                  \
            _cf_ok = false;                                                   \
        }                                                                     \
    } while (false)

#endif  // !DTEST_SPEC_MODE
// the name ::djinterp::test exists in both faces for the dt alias below
// (test_defaults.hpp declares it in the spec face; this reopens it)
namespace djinterp { namespace test {} }

NS_DJINTERP
NS_TESTING

// dt names DTest; unconditional, the spec provider needs it
namespace dt = ::djinterp::test;

// unordered_set_is_bidirectional
//   fixture: whether this standard library's std::unordered_set<int>
// iterator is bidirectional. The standard asks only for a forward one;
// libstdc++ and libc++ give exactly that, and MSVC's library gives a
// bidirectional one. The strategy a std::unordered_set earns follows its
// iterator, so the checks expect it from the library in use.
D_CONSTEXPR
bool unordered_set_is_bidirectional()
{
    return std::is_base_of<
        std::bidirectional_iterator_tag,
        std::iterator_traits<
            std::unordered_set<int>::iterator>::iterator_category>::value;
}

#ifndef DTEST_SPEC_MODE  // fixtures - normal mode only

// ===========================================================================
// Shared helpers
// ===========================================================================

// cf_cstr_eq
//   helper: constexpr C-string equality, so the *_name spellings can be checked
// directly (std::strcmp is not constexpr before C++23).  Single-return
// recursive form, valid under the C++11 constexpr rules.
constexpr
bool cf_cstr_eq(
    const char* _a,
    const char* _b
) noexcept
{
    return (*_a == *_b) && (*_a == '\0' ? true : cf_cstr_eq(_a + 1, _b + 1));
}

// ===========================================================================
// Helper container-shaped types
// ===========================================================================

// DNativeFilterable
//   type: a filterable source (iterable + value_type + push_back) that ALSO
// exposes its own filter(bool(*)(const value_type&)) primitive.  It is the only
// way to reach has_native_filter == true and the `native` strategy, which is
// selected ahead of every iteration-based realization.  The user-provided
// destructor and default-initialised size member keep it a runtime-lifetime
// type (so its filter stage is `runtime`), and size() is deliberately not
// constexpr.
struct DNativeFilterable
{
    using value_type = int;

    int         m_buf[4];
    std::size_t m_size = 0;

    ~DNativeFilterable() noexcept {}

    std::size_t size() const noexcept { return m_size; }

    int*        begin()       noexcept { return m_buf; }
    int*        end()         noexcept { return m_buf + m_size; }
    const int*  begin() const noexcept { return m_buf; }
    const int*  end()   const noexcept { return m_buf + m_size; }

    void        push_back(const int&) {}                     // build capability
    void        filter(bool(*)(const int&)) const {}         // native primitive (exact shape)
};

// DNativeWrongSig
//   type: a filterable source whose filter() member takes the WRONG argument
// (an int, not a bool(*)(const value_type&)).  has_native_filter must be FALSE
// - a filter() member of the wrong shape is not the native primitive - so the
// strategy falls through to `indexed` (it is contiguous and random-access).
struct DNativeWrongSig
{
    using value_type = int;

    int         m_buf[4];
    std::size_t m_size = 0;

    ~DNativeWrongSig() noexcept {}

    std::size_t size() const noexcept { return m_size; }

    int*        begin()       noexcept { return m_buf; }
    int*        end()         noexcept { return m_buf + m_size; }
    const int*  begin() const noexcept { return m_buf; }
    const int*  end()   const noexcept { return m_buf + m_size; }
    const int*  data()  const noexcept { return m_buf; }     // -> indexed with random-access iterator

    void        push_back(const int&) {}
    void        filter(int) const {}                         // WRONG signature: not detected as native
};

// DSortedSeq
//   type: an ordered, filterable, contiguous int sequence that opts into the
// sorted invariant (static sorted_invariant == true).  On the sortedness axis
// this makes it `sorted` (not merely `order_dependent`), so
// filter_preserves_sortedness is TRUE - a verdict no standard container yields
// (a std::set is classified `monotone`).  Runtime-lifetime, like the others.
struct DSortedSeq
{
    using value_type = int;

    static constexpr bool sorted_invariant = true;           // opt-in sigma

    int         m_buf[4];
    std::size_t m_size = 0;

    ~DSortedSeq() noexcept {}

    std::size_t size() const noexcept { return m_size; }

    int*        begin()       noexcept { return m_buf; }
    int*        end()         noexcept { return m_buf + m_size; }
    const int*  begin() const noexcept { return m_buf; }
    const int*  end()   const noexcept { return m_buf + m_size; }
    const int*  data()  const noexcept { return m_buf; }

    void        push_back(const int&) {}
};

// value_only
//   type: exposes a value_type but no begin()/end() - it LOOKS container-ish
// yet is not iterable, so is_filter_source is FALSE (the iterability conjunct
// fails even though the value_type conjunct holds).
struct value_only
{
    using value_type = int;
};

// DIterableNoValue
//   type: iterable (begin()/end()) but exposes NO value_type alias, so
// element_type_of is void and is_filter_source is FALSE (the value_type
// conjunct fails even though the iterability conjunct holds) - the complement
// of value_only.
struct DIterableNoValue
{
    int m_buf[4];

    int*        begin()       noexcept { return m_buf; }
    int*        end()         noexcept { return m_buf + 4; }
    const int*  begin() const noexcept { return m_buf; }
    const int*  end()   const noexcept { return m_buf + 4; }
};
#endif  // !DTEST_SPEC_MODE  (fixtures)

// ===========================================================================
// Test-function declarations (defined in the section .cpp files)
// ===========================================================================

// - I.   Capability detection -
bool tests_is_filter_source();
bool tests_is_container_filterable();
bool tests_is_filter_input_only();
bool tests_has_native_filter();

// - II.  Strategy (the realization) -
bool tests_filter_strategy_name();
bool tests_container_filter_strategy();

// - III. Stage (when a selection may run) -
bool tests_filter_stage_name();
bool tests_filter_stage_of();

// - IV.  Preservation -
bool tests_filter_preserves_order();
bool tests_filter_preserves_sortedness();
bool tests_filter_preserves_uniqueness();
bool tests_filter_preserves_capacity_bounds();

// - V.   Result type -
bool tests_filter_result_type();

// - VI.  Combined classification + variable-template companions -
bool tests_container_filter_class();
bool tests_filter_variable_templates();

// - the spec provider: spec mode only ----------------------------------------
#ifdef DTEST_SPEC_MODE
// container_filter_traits_spec
//   function: the suite as DTest's module spec, one block per section.
inline
dt::DModuleSpec
container_filter_traits_spec()
{
    return dt::DModuleSpec{
        "container_filter_traits",
        "whether a container may be FILTERED - reduced to the sub-container "
        "of elements satisfying a...",
        {
            dt::DBlockSpec{
                "capability",
                "Capability",
                {
                    { "tests_is_filter_source",
                      "checks (is_filter_source<std::vector<int>>::value)",
                      &tests_is_filter_source },
                    { "tests_is_container_filterable",
                      "checks "
                      "(is_container_filterable<std::vector<int>>::value)",
                      &tests_is_container_filterable },
                    { "tests_is_filter_input_only",
                      "checks "
                      "(is_filter_input_only<std::forward_list<int>>::value)",
                      &tests_is_filter_input_only },
                    { "tests_has_native_filter",
                      "checks (has_native_filter<DNativeFilterable>::value)",
                      &tests_has_native_filter },
                }
            },
            dt::DBlockSpec{
                "strategy",
                "Strategy",
                {
                    { "tests_filter_strategy_name",
                      "checks "
                      "(cf_cstr_eq(filter_strategy_name(DFilterStrategy::native), "
                      "\"native\"))",
                      &tests_filter_strategy_name },
                    { "tests_container_filter_strategy",
                      "checks "
                      "(DContainerFilterStrategy<DNativeFilterable>::value == "
                      "DFilterStrat",
                      &tests_container_filter_strategy },
                }
            },
            dt::DBlockSpec{
                "stage",
                "Stage",
                {
                    { "tests_filter_stage_name",
                      "checks "
                      "(cf_cstr_eq(filter_stage_name(DFilterStage::none), "
                      "\"none\"))",
                      &tests_filter_stage_name },
                    { "tests_filter_stage_of",
                      "checks (filter_stage_of<std::array<int, 4>>::value == "
                      "DFilterStage::compil",
                      &tests_filter_stage_of },
                }
            },
            dt::DBlockSpec{
                "preservation",
                "Preservation",
                {
                    { "tests_filter_preserves_order",
                      "checks "
                      "(filter_preserves_order<std::vector<int>>::value)",
                      &tests_filter_preserves_order },
                    { "tests_filter_preserves_sortedness",
                      "checks (filter_preserves_sortedness<DSortedSeq>::value)",
                      &tests_filter_preserves_sortedness },
                    { "tests_filter_preserves_uniqueness",
                      "checks "
                      "(filter_preserves_uniqueness<std::set<int>>::value)",
                      &tests_filter_preserves_uniqueness },
                    { "tests_filter_preserves_capacity_bounds",
                      "checks "
                      "(filter_preserves_capacity_ceiling<std::vector<int>>::value)",
                      &tests_filter_preserves_capacity_bounds },
                }
            },
            dt::DBlockSpec{
                "result_type",
                "Result type",
                {
                    { "tests_filter_result_type",
                      "checks "
                      "(std::is_same<filter_result_type_t<std::vector<int>>, "
                      "std::vector<i",
                      &tests_filter_result_type },
                }
            },
            dt::DBlockSpec{
                "classification",
                "Classification",
                {
                    { "tests_container_filter_class",
                      "checks (C::is_filterable)",
                      &tests_container_filter_class },
                    { "tests_filter_variable_templates",
                      "checks (is_filter_source_v<std::vector<int>> == "
                      "is_filter_source<std::vect",
                      &tests_filter_variable_templates },
                }
            },
        }
    };
}
#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_CONTAINER_FILTER_TRAITS_TESTS_
