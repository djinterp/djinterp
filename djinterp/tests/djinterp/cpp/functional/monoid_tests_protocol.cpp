/*******************************************************************************
* djinterp [functional]                                monoid_tests_protocol.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/monoid_tests_protocol.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.11
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp [test]  monoid_tests_protocol.cpp
//   Section 2 - MONOID PROTOCOL (is_monoid / is_monoid_v / Monoid).

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "monoid_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_is_monoid_positive
  Confirms is_monoid is true for every standard instance.
  Tests the following:
  - std::string and std::vector<T> (container instances)
  - sum / product over int and double
  - all / any
  - min / max
*/
bool
tests_is_monoid_positive()
{
    bool ok = true;

    ok = ( (ok) &&
           (is_monoid<std::string>::value) );
    ok = ( (ok) &&
           (is_monoid<std::vector<int> >::value) );
    ok = ( (ok) &&
           (is_monoid<std::vector<std::string> >::value) );
    ok = ( (ok) &&
           (is_monoid<DSum<int> >::value) );
    ok = ( (ok) &&
           (is_monoid<DSum<double> >::value) );
    ok = ( (ok) &&
           (is_monoid<DProduct<int> >::value) );
    ok = ( (ok) &&
           (is_monoid<DProduct<double> >::value) );
    ok = ( (ok) &&
           (is_monoid<DAll>::value) );
    ok = ( (ok) &&
           (is_monoid<DAny>::value) );
    ok = ( (ok) &&
           (is_monoid<DMin<int> >::value) );
    ok = ( (ok) &&
           (is_monoid<DMax<int> >::value) );

    return ok;
}

/*
tests_is_monoid_negative
  Confirms is_monoid is false for types with no monoid_traits specialization,
  and - critically - that the detector resolves cleanly rather than hard-
  erroring on the undefined primary template.
  Tests the following:
  - scalars (int, double, char, bool)
  - an unrelated user struct (DNotAMonoid)
  - pointers, including a pointer to a monoid type
*/
bool
tests_is_monoid_negative()
{
    bool ok = true;

    ok = ( (ok) &&
           (!is_monoid<int>::value) );
    ok = ( (ok) &&
           (!is_monoid<double>::value) );
    ok = ( (ok) &&
           (!is_monoid<char>::value) );
    ok = ( (ok) &&
           (!is_monoid<bool>::value) );
    ok = ( (ok) &&
           (!is_monoid<DNotAMonoid>::value) );
    ok = ( (ok) &&
           (!is_monoid<void*>::value) );

    // a pointer to a monoid type is itself not a monoid.
    ok = ( (ok) &&
           (!is_monoid<DSum<int>*>::value) );

    return ok;
}

/*
tests_is_monoid_decay
  Confirms is_monoid strips cv-qualifiers and references before testing.
  Tests the following:
  - const / lvalue-ref / const-ref / volatile qualified monoid types resolve
    true
  - a cv/ref qualified non-monoid resolves false
*/
bool
tests_is_monoid_decay()
{
    bool ok = true;

    ok = ( (ok) &&
           (is_monoid<DSum<int> >::value) );
    ok = ( (ok) &&
           (is_monoid<const DSum<int> >::value) );
    ok = ( (ok) &&
           (is_monoid<DSum<int>&>::value) );
    ok = ( (ok) &&
           (is_monoid<const DSum<int>&>::value) );
    ok = ( (ok) &&
           (is_monoid<volatile DSum<int> >::value) );

    // decay of a non-monoid stays non-monoid.
    ok = ( (ok) &&
           (!is_monoid<const int&>::value) );

    return ok;
}

/*
tests_is_monoid_v
  Confirms the is_monoid_v variable-template shorthand agrees with the trait
  (skipped, reporting pass, where variable templates are unavailable).
  Tests the following:
  - is_monoid_v<T> == is_monoid<T>::value for positive and negative T
  - the concrete true / false values
*/
bool
tests_is_monoid_v()
{
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    bool ok = true;

    // agreement with the trait.
    ok = ( (ok) &&
           (is_monoid_v<DSum<int> >    == is_monoid<DSum<int> >::value) );
    ok = ( (ok) &&
           (is_monoid_v<std::string>  == is_monoid<std::string>::value) );
    ok = ( (ok) &&
           (is_monoid_v<int>          == is_monoid<int>::value) );
    ok = ( (ok) &&
           (is_monoid_v<DNotAMonoid> == is_monoid<DNotAMonoid>::value) );

    // concrete values.
    ok = ( (ok) &&
           (is_monoid_v<DSum<int> > == true) );
    ok = ( (ok) &&
           (is_monoid_v<int>       == false) );

    return ok;
#else
    // variable templates unavailable: nothing to check.
    return true;
#endif
}

/*
tests_monoid_concept
  Confirms the C++20 Monoid concept mirrors is_monoid (skipped, reporting pass,
  where concepts are unavailable).
  Tests the following:
  - instances satisfy Monoid
  - scalars and unrelated structs do not
*/
bool
tests_monoid_concept()
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    D_STATIC_ASSERT(Monoid<DSum<int> >,
                    "sum models Monoid");
    D_STATIC_ASSERT(Monoid<std::string>,
                    "string models Monoid");
    D_STATIC_ASSERT(Monoid<std::vector<int> >,
                    "vector models Monoid");
    D_STATIC_ASSERT(Monoid<DAll>,
                    "all models Monoid");
    D_STATIC_ASSERT(Monoid<DMin<int> >,
                    "min models Monoid");

    D_STATIC_ASSERT(!Monoid<int>,
                    "int does not model Monoid");
    D_STATIC_ASSERT(!Monoid<DNotAMonoid>,
                    "plain struct is not a Monoid");
#endif

    return true;
}

/*
tests_monoid_implies_semigroup
  Confirms the documented invariant: a monoid is necessarily a semigroup, so
  is_semigroup holds for every type is_monoid holds for.
  Tests the following:
  - for each standard instance, is_monoid AND is_semigroup are both true
*/
bool
tests_monoid_implies_semigroup()
{
    bool ok = true;

    ok = ( (ok) &&
           ( is_monoid<std::string>::value &&
             is_semigroup<std::string>::value ) );
    ok = ( (ok) &&
           ( is_monoid<std::vector<int> >::value &&
             is_semigroup<std::vector<int> >::value ) );
    ok = ( (ok) &&
           ( is_monoid<DSum<int> >::value &&
             is_semigroup<DSum<int> >::value ) );
    ok = ( (ok) &&
           ( is_monoid<DProduct<int> >::value &&
             is_semigroup<DProduct<int> >::value ) );
    ok = ( (ok) &&
           ( is_monoid<DAll>::value &&
             is_semigroup<DAll>::value ) );
    ok = ( (ok) &&
           ( is_monoid<DAny>::value &&
             is_semigroup<DAny>::value ) );
    ok = ( (ok) &&
           ( is_monoid<DMin<int> >::value &&
             is_semigroup<DMin<int> >::value ) );
    ok = ( (ok) &&
           ( is_monoid<DMax<int> >::value &&
             is_semigroup<DMax<int> >::value ) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp
