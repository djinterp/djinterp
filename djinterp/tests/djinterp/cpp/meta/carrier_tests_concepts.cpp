/*******************************************************************************
* djinterp [meta]                                     carrier_tests_concepts.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/carrier_tests_concepts.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "carrier_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

namespace
{
    // accept
    //   function: the overload that asks nothing, taken only where the argument
    // is no Carrier.
    template<typename _Type>
    constexpr
    int
    accept(
        _Type
    )
    {
        return 0;
    }

    // accept
    //   function: the overload that asks for a Carrier: more specialized than
    // the other wherever the argument is one, so it wins for each.
    template<Carrier _Type>
    constexpr
    int
    accept(
        _Type
    )
    {
        return 1;
    }
}

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

/*
tests_carrier_concept_type_carrier
  Verifies the TypeCarrier concept face (C++20).
  Tests the following:
  - a type_t satisfies TypeCarrier; a builtin and a value carrier do not
  - cv-ref is cleaned (the concept mirrors is_type_carrier, which cleans)
*/
bool
tests_carrier_concept_type_carrier()
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    D_STATIC_ASSERT(TypeCarrier<type_t<int>>,
                    "type_t satisfies TypeCarrier");
    D_STATIC_ASSERT(!TypeCarrier<int>,
                    "int does not");
    D_STATIC_ASSERT(!TypeCarrier<val_t<5>>,
                    "a value carrier does not");
    D_STATIC_ASSERT(TypeCarrier<const type_t<int>&>,
                    "cv-ref is cleaned via the trait");

#endif

    return true;
}

/*
tests_carrier_concept_value_carrier
  Verifies the ValueCarrier concept face (C++20).
  Tests the following:
  - a val_t satisfies ValueCarrier; a builtin and a type carrier do not
  - cv-ref is cleaned
*/
bool
tests_carrier_concept_value_carrier()
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    D_STATIC_ASSERT(ValueCarrier<val_t<5>>,
                    "val_t satisfies ValueCarrier");
    D_STATIC_ASSERT(!ValueCarrier<int>,
                    "int does not");
    D_STATIC_ASSERT(!ValueCarrier<type_t<int>>,
                    "a type carrier does not");
    D_STATIC_ASSERT(ValueCarrier<const val_t<5>&>,
                    "cv-ref is cleaned");

#endif

    return true;
}

/*
tests_carrier_concept_carrier
  Verifies the Carrier concept face (C++20), satisfied by either kind.
  Tests the following:
  - both a type carrier and a value carrier satisfy Carrier
  - a builtin and the decoy do not
*/
bool
tests_carrier_concept_carrier()
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    D_STATIC_ASSERT(Carrier<type_t<int>>,
                    "a type carrier satisfies Carrier");
    D_STATIC_ASSERT(Carrier<val_t<5>>,
                    "a value carrier satisfies Carrier");
    D_STATIC_ASSERT(!Carrier<int>,
                    "a builtin does not");
    D_STATIC_ASSERT(!Carrier<decoy>,
                    "the decoy does not");

#endif

    return true;
}

/*
tests_carrier_concept_constrains
  Verifies the Carrier concept actually constrains overload resolution - its
  intended use. This is a genuine run-time check on the dispatch outcome.
  Tests the following:
  - carrier arguments (type_c, val) select the constrained overload (1)
  - non-carrier arguments (a builtin, a user type) fall back (0)
*/
bool
tests_carrier_concept_constrains()
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    D_CR_CHECK(accept(type_c<int>) == 1);
    D_CR_CHECK(accept(val<5>)      == 1);
    D_CR_CHECK(accept(42)          == 0);
    D_CR_CHECK(accept(sample{})    == 0);

#endif

    return true;
}

NS_END  // testing
NS_END  // djinterp
