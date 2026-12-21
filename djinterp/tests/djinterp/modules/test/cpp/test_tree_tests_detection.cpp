/*******************************************************************************
* djinterp [test]                                  test_tree_tests_detection.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_tree_tests_detection.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.26
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "test_tree_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

/*
tests_tree_is_test_tree_true_for_instantiation
  Verifies is_test_tree recognises instantiations of the class template,
  including a non-default (rank-disabled) instantiation.
  Tests the following:
  - is_test_tree<DTestTree<...>>::value == true (default + variant)
*/
bool tests_tree_is_test_tree_true_for_instantiation()
{
    using tree_no_rank =
        DTestTree<DBasicTest,
                  DNaryTree<DBasicTest>,
                  std::vector<DTestKind>,
                  false>;

    static_assert(is_test_tree<DTestTree<DBasicTest>>::value,
                  "default DTestTree should be recognised");
    static_assert(is_test_tree<tree_no_rank>::value,
                  "rank-disabled DTestTree should be recognised");

    return ( is_test_tree<DTestTree<DBasicTest>>::value &&
             is_test_tree<tree_no_rank>::value );
}

/*
tests_tree_is_test_tree_false_for_non_tree
  Verifies is_test_tree rejects unrelated types - scalars, the element type,
  the kind container, and the bare backing.
  Tests the following:
  - is_test_tree<int>, <DBasicTest>, <std::vector<DTestKind>>,
    <nary_tree<DBasicTest>> are all false
*/
bool tests_tree_is_test_tree_false_for_non_tree()
{
    static_assert(!is_test_tree<int>::value, "");
    static_assert(!is_test_tree<DBasicTest>::value, "");
    static_assert(!is_test_tree<std::vector<DTestKind>>::value, "");
    static_assert(!is_test_tree<DNaryTree<DBasicTest>>::value, "");

    return ( !is_test_tree<int>::value                     &&
             !is_test_tree<DBasicTest>::value              &&
             !is_test_tree<std::vector<DTestKind>>::value  &&
             !is_test_tree<DNaryTree<DBasicTest>>::value );
}

/*
tests_tree_is_test_tree_strips_cv_ref
  Verifies is_test_tree applies clean_t, so cv- and reference-qualified forms
  agree with the bare type.
  Tests the following:
  - const, lvalue-ref, const-lvalue-ref, rvalue-ref, and volatile forms are
    all recognised
*/
bool tests_tree_is_test_tree_strips_cv_ref()
{
    using tree = DTestTree<DBasicTest>;

    static_assert(is_test_tree<const tree>::value, "");
    static_assert(is_test_tree<tree&>::value, "");
    static_assert(is_test_tree<const tree&>::value, "");
    static_assert(is_test_tree<tree&&>::value, "");
    static_assert(is_test_tree<volatile tree>::value, "");

    return ( is_test_tree<const tree>::value   &&
             is_test_tree<tree&>::value        &&
             is_test_tree<const tree&>::value  &&
             is_test_tree<tree&&>::value       &&
             is_test_tree<volatile tree>::value );
}

/*
tests_tree_is_test_tree_value_alias
  Verifies the is_test_tree_v variable-template companion mirrors the trait,
  where variable templates are available.
  Tests the following:
  - is_test_tree_v is true for a DTestTree and false for a non-tree (C++14+)
*/
bool tests_tree_is_test_tree_value_alias()
{
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    static_assert(::djinterp::test::is_test_tree_v<DTestTree<DBasicTest>>,
                  "");
    static_assert(!::djinterp::test::is_test_tree_v<int>, "");

    return ( (::djinterp::test::is_test_tree_v<DTestTree<DBasicTest>>
                  == true) &&
             (::djinterp::test::is_test_tree_v<int>
                  == false) );
#else
    // variable templates unavailable (pre-C++14): nothing to check
    return true;
#endif
}

/*
tests_tree_test_tree_concept
  Verifies the test_tree_type concept mirrors is_test_tree, where concepts are
  available.
  Tests the following:
  - test_tree_type is satisfied by a DTestTree and not by a non-tree (C++20+)
*/
bool tests_tree_test_tree_concept()
{
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    static_assert(::djinterp::test::test_tree_type<DTestTree<DBasicTest>>,
                  "");
    static_assert(!::djinterp::test::test_tree_type<int>, "");

    return ( ::djinterp::test::test_tree_type<DTestTree<DBasicTest>> &&
             !::djinterp::test::test_tree_type<int> );
#else
    // concepts unavailable (pre-C++20): nothing to check
    return true;
#endif
}

NS_END  // testing
NS_END  // djinterp
