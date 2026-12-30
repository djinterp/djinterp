/*******************************************************************************
* djinterp [container]                       container_memory_strategy_tests.hpp
*
* Unit tests for container_memory_strategy.hpp.  This is a spec-mode suite (see
* djinterp_testing.html): a two-faced header whose normal face (the section TUs)
* pulls in the code under test and the fixtures, and whose spec face (the
* runner) exposes the container_memory_strategy_spec() provider.  The
* bool tests_*() declarations are visible in both.
*
* SELF-CONTAINED BY DESIGN:
*   The dependency between the two axes runs ONE WAY - the container binding
* knows the memory-strategy core, the core knows nothing of containers.  This
* suite honours that: it defines its own fixtures below rather than including
* the memory tests' shared fixture header, so nothing under tests/.../memory is
* reached from the container axis and no memory suite carries a container test.
*   The two strategy fixtures (DCnElementDynamic, DCnElementStaticMonotonic)
* are the minimal declarations the resolver needs as a step-1 alias target;
* they intentionally mirror the memory axis's equivalents without sharing them.
*
* THE FIXTURES:
*   DECLARATION-ONLY: member functions are declared and never defined.  Every
* structural trait probes them in an unevaluated context (decltype / declval),
* so declarations suffice - and the missing definitions are a guard rail: any
* test that accidentally odr-uses a fixture fails at link rather than reading
* garbage.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/container_memory_strategy_tests.hpp
*                                        container_memory_strategy_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  Check macro
    -----------
2.  Fixtures - strategies (alias targets)
    -------------------------------------
3.  Fixtures - container shapes
    ---------------------------
4.  Test declarations   (visible in BOTH faces)
    -------------------------------------------
5.  Spec provider   (spec mode only)
    --------------------------------
*/

#ifndef DJINTERP_TESTING_CONTAINER_MEMORY_STRATEGY_TESTS_
#define DJINTERP_TESTING_CONTAINER_MEMORY_STRATEGY_TESTS_ 1

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::printf
#include <memory>   // std::allocator
// djinterp
// - mode-gated includes ----------------------------------------------------
// djinterp core is always first and unconditional (NS_*, D_* qualifiers), so
// both faces have it.
#include <djinterp/cpp/djinterp.hpp>                    // framework root
#include <djinterp/modules/test/cpp/test_defaults.hpp>  // DModuleSpec
#ifndef DTEST_SPEC_MODE
// normal mode (the section TUs): the header under test + the fixtures.
#include <djinterp/cpp/container/traits/container_memory_strategy.hpp>  // the header under test
#endif  // !DTEST_SPEC_MODE

// the name ::djinterp::test exists in both faces for the dt alias below
// (test_defaults.hpp declares it in the spec face; this reopens it)
NS_DJINTERP
NS_TEST

NS_END  // test
NS_END  // djinterp

NS_DJINTERP
NS_TESTING

// dt names the framework entities.  These live in ::djinterp::test (opened by
// test_defaults.hpp), NOT in ::djinterp::testing, which is the namespace the
// SUITES live in and which encloses this line - aliasing dt to ::djinterp::
// testing would alias it to itself and leave dt::DModuleSpec unresolvable.
// Declared unconditionally because the spec provider builds a dt::DModuleSpec.
namespace dt = ::djinterp::test;


//==============================================================================
// 1.  Check macro
//==============================================================================

// D_CN_CHECK
//   macro: evaluate the argument once; on failure print the stringized
// expression and its location and early-return false from the enclosing
// tests_* body.  Self-contained (printf only), so it is left OUTSIDE the
// fixture guard.  Variadic so a top-level comma in a trait expression
// (std::is_same<A, B>::value) passes through whole.
#define D_CN_CHECK(...)                                                       \
    do                                                                        \
    {                                                                         \
        if (!(__VA_ARGS__))                                                   \
        {                                                                     \
            std::printf("    check failed: %s\n    at: %s:%d\n",              \
                        #__VA_ARGS__, __FILE__, __LINE__);                    \
            return false;                                                     \
        }                                                                     \
    }                                                                         \
    while (false)

#ifndef DTEST_SPEC_MODE  // fixtures - normal mode only (they name types from
                         // the header under test, absent in spec mode)


//==============================================================================
// 2.  Fixtures - strategies (alias targets)
//==============================================================================

// DCnElementDynamic
//   struct: the canonical operational element strategy - dynamic, unstable,
// individually releasing.  Used as a step-1 memory_strategy alias target.
struct DCnElementDynamic
{
    using value_type = int;

    static constexpr DStorageKind strategy_storage_kind =
        DStorageKind::dynamic_storage;
    static constexpr bool         pointer_stable              = false;
    static constexpr bool         supports_individual_release = true;

    value_type* allocate(
        std::size_t _n
    );

    void deallocate(
        value_type* _p,
        std::size_t _n
    );
};

// DCnElementStaticMonotonic
//   struct: element-typed, static, pointer-stable, monotonic.  The second
// alias target, chosen so the precedence tests can tell the two apart by their
// declared kind.
struct DCnElementStaticMonotonic
{
    using value_type = double;

    static constexpr DStorageKind strategy_storage_kind =
        DStorageKind::static_storage;
    static constexpr bool         pointer_stable              = true;
    static constexpr bool         supports_individual_release = false;

    value_type* allocate(
        std::size_t _n
    );

    void deallocate(
        value_type* _p,
        std::size_t _n
    );
};


//==============================================================================
// 3.  Fixtures - container shapes
//==============================================================================

// DCnContainerExplicit
//   struct: names its strategy outright - precedence step 1.  The member alias
// deliberately shares the spelling of the `memory_strategy` CONCEPT; class
// scope shadows the namespace name, and the resolver must still find it.
struct DCnContainerExplicit
{
    using value_type      = int;
    using memory_strategy = DCnElementDynamic;
};

// DCnContainerAllocAndAlias
//   struct: declares BOTH an explicit strategy alias and an allocator_type.
// The precedence edge case: step 1 must beat step 2, and the two resolver
// specializations must not be ambiguous.
struct DCnContainerAllocAndAlias
{
    using value_type      = int;
    using allocator_type  = std::allocator<int>;
    using memory_strategy = DCnElementStaticMonotonic;
};

// DCnContainerAllocator
//   struct: an allocator_type and no alias - precedence step 2.
struct DCnContainerAllocator
{
    using value_type     = char;
    using allocator_type = std::allocator<char>;
};

// DCnContainerExtent
//   struct: a compile-time extent plus a value_type - precedence step 3.
struct DCnContainerExtent
{
    using value_type = double;

    static constexpr std::size_t extent = 8;
};

// DCnContainerExtentNoVt
//   struct: an extent with NO value_type.  Edge case: the resolver's
// detected_or_t fallback substitutes `unsigned char`.
struct DCnContainerExtentNoVt
{
    static constexpr std::size_t extent = 4;
};

// DCnContainerGrowable
//   struct: capacity() + reserve(), nothing else.  Edge case: no strategy
// resolves (type is void, resolved is false) yet shape inference still yields
// dynamic_storage - resolution and inference are independent answers.
struct DCnContainerGrowable
{
    using value_type = int;

    std::size_t capacity() const;

    void reserve(
        std::size_t _n
    );
};

// DCnContainerFixedCap
//   struct: capacity() WITHOUT reserve() - non-growable, so shape inference
// yields fixed_storage.  The one bit that separates fixed from dynamic.
struct DCnContainerFixedCap
{
    using value_type = int;

    std::size_t capacity() const;
};

// DCnContainerOpaque
//   struct: no shape at all - inference yields unknown.
struct DCnContainerOpaque
{};

#endif  // !DTEST_SPEC_MODE  (fixtures)


//==============================================================================
// 4.  Test declarations   (visible in BOTH faces)
//==============================================================================

bool
tests_container_shape_detection();

bool
tests_container_strategy_resolution();

bool
tests_container_strategy_precedence();

bool
tests_container_kind_inference();

bool
tests_container_strategy_concepts();


//==============================================================================
// 5.  Spec provider   (spec mode only)
//==============================================================================
#ifdef DTEST_SPEC_MODE

// container_memory_strategy_spec
//   the suite as data: one block per section TU, one row per test, each row
// carrying the address of its declaration and a descriptor of what it verifies.
inline
dt::DModuleSpec
container_memory_strategy_spec()
{
    return dt::DModuleSpec{
        "container_memory_strategy",
        "The container-shape to strategy binding: the shape detectors, "
        "strategy_resolver and the resolved type, the four-step "
        "precedence, kind inference, and the container concepts.",
        {
            dt::DBlockSpec{
                "container",
                "The container-shape to strategy resolution binding.",
                {
                    { "tests_container_shape_detection",
                      "the cms_has_* container-shape detectors",
                      &tests_container_shape_detection },
                    { "tests_container_strategy_resolution",
                      "strategy_resolver and container_memory_strategy::type",
                      &tests_container_strategy_resolution },
                    { "tests_container_strategy_precedence",
                      "the four-step precedence, esp. the step-1/step-2 boundary",
                      &tests_container_strategy_precedence },
                    { "tests_container_kind_inference",
                      "cms_infer_kind and the declared-kind-wins rule",
                      &tests_container_kind_inference },
                    { "tests_container_strategy_concepts",
                      "container_uses_*_storage_v and the container concepts",
                      &tests_container_strategy_concepts },
                }
            },
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTING_CONTAINER_MEMORY_STRATEGY_TESTS_
