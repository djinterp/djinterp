/*******************************************************************************
* djinterp [meta]                                      value_list_tests_list.cpp
*
*   Section 1 - DValueList<auto...>: the NTTP sequence and its size().
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/value_list_tests_list.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.12
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_empty, std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "value_list_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_value_list_size_member
  The list reports its own length.
  Tests the following:
  - size() on the empty list, on a singleton, and on longer lists
  - it is callable both on the type and on an instance
*/
bool
tests_value_list_size_member()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    D_STATIC_ASSERT(DValueList<>::size() == 0u,
                    "empty");
    D_STATIC_ASSERT(DValueList<1>::size() == 1u,
                    "singleton");
    D_STATIC_ASSERT((DValueList<1, 2, 3>::size() == 3u),
                    "three");
    D_STATIC_ASSERT((DValueList<0, 1, 2, 3, 4, 5, 6, 7>::size() == 8u),
                    "eight");

    // on an instance, too - the list is passed by value.
    constexpr DValueList<1, 2, 3> list{};
    D_STATIC_ASSERT(list.size() == 3u,
                    "instance");

    ok = ( (ok) &&
           (DValueList<1, 2, 3>::size() == 3u) );
#endif

    return ok;
}

/*
tests_value_list_is_empty_object
  The values live in the TYPE, so the list carries no storage - it is an empty
  struct, cheap to pass by value into the constexpr free-function ops.
  Tests the following:
  - the list is an empty class, whatever its length
  - it is trivially and constexpr default-constructible
*/
bool
tests_value_list_is_empty_object()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    D_STATIC_ASSERT(std::is_empty<DValueList<> >::value,
                    "empty list");
    D_STATIC_ASSERT((std::is_empty<DValueList<1, 2, 3> >::value),
                    "populated list");
    D_STATIC_ASSERT((std::is_empty<DValueList<0, 1, 2, 3, 4, 5, 6, 7> >::value),
                    "a long list is still empty");

    D_STATIC_ASSERT(
        (std::is_trivially_default_constructible<DValueList<1, 2, 3> >::value),
        "trivially constructible");

    // an empty class still has non-zero size, but carries no members.
    D_STATIC_ASSERT(sizeof(DValueList<1, 2, 3>) == sizeof(DValueList<>),
                    "length does not change the object's size");

    constexpr DValueList<1, 2, 3> list{};
    (void)list;

    ok = ( (ok) &&
           (std::is_empty<DValueList<1, 2, 3> >::value) );
#endif

    return ok;
}

/*
tests_value_list_heterogeneous
  The pack is auto..., so the elements need not share a type - this is the
  value-domain analog of a std::tuple's heterogeneity.
  Tests the following:
  - an int, a char, a bool, and a scoped enum coexist in one list
  - every element is counted
*/
bool
tests_value_list_heterogeneous()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    using mixed = DValueList<10, 'x', true, color::red>;

    D_STATIC_ASSERT(mixed::size() == 4u,
                    "four elements of four kinds");
    D_STATIC_ASSERT((value_list_at_v<0, mixed> == 10),
                    "int");
    D_STATIC_ASSERT((value_list_at_v<1, mixed> == 'x'),
                    "char");
    D_STATIC_ASSERT((value_list_at_v<2, mixed> == true),
                    "bool");
    D_STATIC_ASSERT((value_list_at_v<3, mixed> == color::red),
                    "enum");

    ok = ( (ok) &&
           (mixed::size() == 4u) );
#endif

    return ok;
}

/*
tests_value_list_size_noexcept
  size() is a static constexpr noexcept function - usable anywhere a constant is
  needed, and never throwing.
  Tests the following:
  - the call is noexcept
  - it folds in a constant expression (used as an array bound)
*/
bool
tests_value_list_size_noexcept()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    D_STATIC_ASSERT(noexcept(DValueList<1, 2>::size()),
                    "noexcept");
    D_STATIC_ASSERT(noexcept(DValueList<>::size()),
                    "noexcept, empty");

    // a constant expression: it may be an array bound.
    int arr[DValueList<1, 2, 3>::size()];  // filled before it is read
    ok = ( (ok) &&
           (sizeof(arr) / sizeof(arr[0]) == 3u) );

    D_STATIC_ASSERT((std::is_same<decltype(DValueList<1>::size()),
                                  std::size_t>::value),
                    "yields size_t");
#endif

    return ok;
}

/*
tests_value_list_duplicates
  A list is a sequence, not a set: repeated values are distinct elements, each
  addressable.
  Tests the following:
  - a list of identical values has that many elements
  - every index yields the value
*/
bool
tests_value_list_duplicates()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    using triple = DValueList<7, 7, 7>;

    D_STATIC_ASSERT(triple::size() == 3u,
                    "three distinct elements");
    D_STATIC_ASSERT((value_list_at_v<0, triple> == 7),
                    "first");
    D_STATIC_ASSERT((value_list_at_v<2, triple> == 7),
                    "last");

    ok = ( (ok) &&
           (triple::size() == 3u) );
#endif

    return ok;
}

/*
tests_value_list_type_identity
  Two lists are the same type exactly when their packs match - so ORDER matters,
  and so does the TYPE of each value, since an NTTP carries its type with it.
  Tests the following:
  - reordering the values yields a different type
  - a differing length yields a different type
  - the int 1 and the char 1 are different elements, though they compare equal
*/
bool
tests_value_list_type_identity()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    D_STATIC_ASSERT((std::is_same<DValueList<1, 2>, DValueList<1, 2> >::value),
                    "same pack, same type");
    D_STATIC_ASSERT((!std::is_same<DValueList<1, 2>, DValueList<2, 1> >::value),
                    "order matters");
    D_STATIC_ASSERT((!std::is_same<DValueList<1>, DValueList<1, 2> >::value),
                    "length matters");

    // the value's TYPE is part of the pack: int 1 is not char 1.
    D_STATIC_ASSERT((!std::is_same<DValueList<1>,
                                   DValueList<static_cast<char>(1)> >::value),
                    "the NTTP's type is part of the identity");
    D_STATIC_ASSERT((value_list_at_v<0, DValueList<1> > ==
                     value_list_at_v<0, DValueList<static_cast<char>(1)> >),
                    "...though the values compare equal");

    ok = ( (ok) &&
           (!std::is_same<DValueList<1, 2>, DValueList<2, 1> >::value) );
#endif

    return ok;
}

/*
tests_value_list_tier_gate
  The TIER claim: DValueList is an auto-NTTP facility, so the module is gated to
  C++17 and below that the header declares NOTHING (it adds no trait-floor
  surface). That this translation unit includes the header and still compiles
  under -std=c++11 and -std=c++14 IS the check - nothing below the gate may name
  DValueList at all.
  Tests the following:
  - at C++17 and above, the sequence and its ops are present and work
  - below, the header contributed nothing, and the suite still builds
*/
bool
tests_value_list_tier_gate()
{
    bool ok = true;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // at the tier: the facility exists.
    ok = ( (ok) &&
           (DValueList<1, 2, 3>::size() == 3u) );
    ok = ( (ok) &&
           (is_value_list<DValueList<> >::value) );
    ok = ( (ok) &&
           (value_list_size_v<DValueList<1, 2> > == 2u) );
    D_STATIC_ASSERT(D_ENV_LANG_IS_CPP17_OR_HIGHER,
                    "the gate agrees with the language level");
#else
    // below the tier: the header declared nothing. Naming DValueList here would
    // not compile - which is exactly the property under test, and the build
    // itself is the assertion.
    ok = ( (ok) &&
           (true) );
#endif

    return ok;
}

NS_END  // testing
NS_END  // djinterp
