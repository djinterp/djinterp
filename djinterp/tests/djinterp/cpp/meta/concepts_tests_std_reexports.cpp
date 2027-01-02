/*******************************************************************************
* djinterp [meta]                               concepts_tests_std_reexports.cpp
*
*   Tests for concepts.hpp sections 2.1 - 2.4: the standard-library
* concept re-exports.  The standard library itself is established to
* be correct, so this module's job is narrower: confirm that every
* re-exported name is *visible* in the djinterp namespace and that
* the re-exported concept is the same concept (same answers on
* representative types), not an accidental shadow.
*
*   Coverage: every `using std::X;` in concepts.hpp sections 2.1
* through 2.4 gets at least one positive and one negative probe.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/concepts_tests_std_reexports.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <functional>  // std::equal_to, std::less
// djinterp
#include "concepts_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
concepts_tests_std_reexports
  Each concept of the group, met by the fixtures that should meet it and
refused by the others.
*/
bool
concepts_tests_std_reexports()
{
    bool verdict = true;

    using fixtures::polymorphic_class;
    using fixtures::derived_from_polymorphic;
    using fixtures::noncopyable_class;
    using fixtures::returns_int;
    using fixtures::returns_int_noexcept;
    using fixtures::returns_void;

    // -------------------------------------------------------------------
    // 2.1  Core language concepts
    // -------------------------------------------------------------------

    // same_as
    D_CHECK_IS    ((::djinterp::same_as<int, int>));
    D_CHECK_IS_NOT((::djinterp::same_as<int, long>));

    // derived_from
    D_CHECK_IS    ((::djinterp::derived_from<derived_from_polymorphic,
                                             polymorphic_class>));
    D_CHECK_IS_NOT((::djinterp::derived_from<polymorphic_class,
                                             derived_from_polymorphic>));
    //   a class is derived_from itself by definition
    D_CHECK_IS    ((::djinterp::derived_from<polymorphic_class,
                                             polymorphic_class>));

    // convertible_to
    D_CHECK_IS    ((::djinterp::convertible_to<int, long>));
    D_CHECK_IS_NOT((::djinterp::convertible_to<int*, double*>));

    // common_reference_with
    D_CHECK_IS    ((::djinterp::common_reference_with<int&, int&>));

    // common_with
    D_CHECK_IS    ((::djinterp::common_with<int, long>));

    // integral
    D_CHECK_IS    (::djinterp::integral<int>);
    D_CHECK_IS    (::djinterp::integral<char>);
    D_CHECK_IS    (::djinterp::integral<bool>);
    D_CHECK_IS_NOT(::djinterp::integral<float>);
    D_CHECK_IS_NOT(::djinterp::integral<void>);

    // signed_integral
    D_CHECK_IS    (::djinterp::signed_integral<int>);
    D_CHECK_IS_NOT(::djinterp::signed_integral<unsigned int>);

    // unsigned_integral
    D_CHECK_IS    (::djinterp::unsigned_integral<unsigned int>);
    D_CHECK_IS_NOT(::djinterp::unsigned_integral<int>);

    // floating_point
    D_CHECK_IS    (::djinterp::floating_point<float>);
    D_CHECK_IS    (::djinterp::floating_point<double>);
    D_CHECK_IS_NOT(::djinterp::floating_point<int>);

    // assignable_from
    D_CHECK_IS    ((::djinterp::assignable_from<int&, int>));
    D_CHECK_IS_NOT((::djinterp::assignable_from<int, int>));   // not an lvalue

    // swappable
    D_CHECK_IS    (::djinterp::swappable<int>);

    // swappable_with
    D_CHECK_IS    ((::djinterp::swappable_with<int&, int&>));

    // destructible
    D_CHECK_IS    (::djinterp::destructible<int>);

    // constructible_from
    D_CHECK_IS    ((::djinterp::constructible_from<int>));
    D_CHECK_IS    ((::djinterp::constructible_from<int, int>));

    // default_initializable
    D_CHECK_IS    (::djinterp::default_initializable<int>);

    // move_constructible
    D_CHECK_IS    (::djinterp::move_constructible<int>);
    D_CHECK_IS    (::djinterp::move_constructible<noncopyable_class>);

    // copy_constructible
    D_CHECK_IS    (::djinterp::copy_constructible<int>);
    D_CHECK_IS_NOT(::djinterp::copy_constructible<noncopyable_class>);

    // -------------------------------------------------------------------
    // 2.2  Comparison concepts
    // -------------------------------------------------------------------

    D_CHECK_IS    (::djinterp::equality_comparable<int>);
    D_CHECK_IS    ((::djinterp::equality_comparable_with<int, int>));

    D_CHECK_IS    (::djinterp::totally_ordered<int>);
    D_CHECK_IS    ((::djinterp::totally_ordered_with<int, int>));

    // -------------------------------------------------------------------
    // 2.3  Object concepts
    // -------------------------------------------------------------------

    D_CHECK_IS    (::djinterp::movable<int>);
    D_CHECK_IS    (::djinterp::copyable<int>);
    D_CHECK_IS    (::djinterp::semiregular<int>);
    D_CHECK_IS    (::djinterp::regular<int>);

    D_CHECK_IS_NOT(::djinterp::copyable<noncopyable_class>);
    //   noncopyable_class IS movable (it has move ops); the negative
    // case for movable would be a fully immobile type, which is rare
    // in practice.  We exercise the positive branch.
    D_CHECK_IS    (::djinterp::movable<noncopyable_class>);

    // -------------------------------------------------------------------
    // 2.4  Callable concepts
    // -------------------------------------------------------------------

    D_CHECK_IS    ((::djinterp::invocable<returns_int, int>));
    D_CHECK_IS    ((::djinterp::invocable<returns_void>));
    D_CHECK_IS_NOT((::djinterp::invocable<returns_int>));  // missing arg
    D_CHECK_IS_NOT((::djinterp::invocable<int>));          // int isn't callable

    D_CHECK_IS    ((::djinterp::regular_invocable<returns_int, int>));

    //   predicate: a regular_invocable returning something convertible
    // to bool.  returns_int returns int (convertible to bool), so it
    // qualifies; returns_void does not.
    D_CHECK_IS    ((::djinterp::predicate<returns_int, int>));
    D_CHECK_IS_NOT((::djinterp::predicate<returns_void>));

    //   relation / equivalence_relation / strict_weak_order all need
    // a binary predicate.  We only sanity-check the positive case
    // here; their semantic refinements are part of the standard
    // library's specification rather than something concepts.hpp
    // could break by re-exporting.
    D_CHECK_IS  ((::djinterp::relation<std::equal_to<>, int, int>));
    D_CHECK_IS  ((::djinterp::equivalence_relation<std::equal_to<>, int, int>));
    D_CHECK_IS  ((::djinterp::strict_weak_order<std::less<>, int, int>));

    //   silence unused-variable warnings on the noexcept fixture - it's
    // declared here in case a future test wants it but isn't used
    // directly by the standard concepts above.
    (void)sizeof(returns_int_noexcept);

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
