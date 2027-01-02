/*******************************************************************************
* djinterp [meta]                                     concepts_tests_numeric.cpp
*
*   Tests for concepts.hpp section 3.10: size and numeric concepts.
* Covers: valid_size_type, nonzero_size, zero_size.
*
*   Edge cases of particular interest:
*     - valid_size_type requires BOTH `is_unsigned` AND `is_arithmetic`.
*       The arithmetic check is what makes a hypothetical unsigned-
*       qualified non-arithmetic type fail (no such type exists in
*       built-ins, but the concept is defensive about it).
*     - nonzero_size and zero_size take a `std::size_t _N` non-type
*       template parameter and partition it: every N is in exactly one.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/concepts_tests_numeric.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.22
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
// djinterp
#include "concepts_tests.hpp"  // the suite's declarations
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // SIZE_MAX


NS_DJINTERP
NS_TESTING

/*
concepts_tests_numeric
  Each concept of the group, met by the fixtures that should meet it and
refused by the others.
*/
bool
concepts_tests_numeric()
{
    bool verdict = true;

    using fixtures::unscoped_enum_t;
    using fixtures::trivial_class;

    // -------------------------------------------------------------------
    // valid_size_type - unsigned AND arithmetic
    // -------------------------------------------------------------------

    D_CHECK_IS    (valid_size_type<unsigned int>);
    D_CHECK_IS    (valid_size_type<unsigned long>);
    D_CHECK_IS    (valid_size_type<unsigned long long>);
    D_CHECK_IS    (valid_size_type<unsigned short>);
    D_CHECK_IS    (valid_size_type<unsigned char>);
    D_CHECK_IS    (valid_size_type<std::size_t>);
    // bool is "unsigned arithmetic"
    D_CHECK_IS    (valid_size_type<bool>);

    //   signed types fail
    D_CHECK_IS_NOT(valid_size_type<int>);
    D_CHECK_IS_NOT(valid_size_type<long>);
    D_CHECK_IS_NOT(valid_size_type<signed char>);

    //   non-arithmetic fails
    D_CHECK_IS_NOT(valid_size_type<void>);
    D_CHECK_IS_NOT(valid_size_type<int*>);
    D_CHECK_IS_NOT(valid_size_type<trivial_class>);
    // enum is NOT arithmetic
    D_CHECK_IS_NOT(valid_size_type<unscoped_enum_t>);

    //   floating-point fails (signed)
    D_CHECK_IS_NOT(valid_size_type<float>);
    D_CHECK_IS_NOT(valid_size_type<double>);

    // -------------------------------------------------------------------
    // nonzero_size - _N != 0
    // -------------------------------------------------------------------

    D_CHECK_IS    (nonzero_size<1>);
    D_CHECK_IS    (nonzero_size<2>);
    D_CHECK_IS    (nonzero_size<42>);
    D_CHECK_IS    (nonzero_size<SIZE_MAX>);
    D_CHECK_IS_NOT(nonzero_size<0>);

    // -------------------------------------------------------------------
    // zero_size - _N == 0
    // -------------------------------------------------------------------

    D_CHECK_IS    (zero_size<0>);
    D_CHECK_IS_NOT(zero_size<1>);
    D_CHECK_IS_NOT(zero_size<42>);
    D_CHECK_IS_NOT(zero_size<SIZE_MAX>);

    //   structural invariant: nonzero_size and zero_size partition
    // std::size_t.  For any N exactly one of them is satisfied.
    D_CHECK_IS(zero_size<0>     != nonzero_size<0>);
    D_CHECK_IS(zero_size<1>     != nonzero_size<1>);
    D_CHECK_IS(zero_size<100>   != nonzero_size<100>);
    D_CHECK_IS( zero_size<0> ||
                nonzero_size<0> );
    D_CHECK_IS( zero_size<7> ||
                nonzero_size<7> );

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
