/*******************************************************************************
* djinterp [core]                                        djinterp_tests_self.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/djinterp_tests_self.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "djinterp_tests.hpp"


NS_DJINTERP
NS_TESTING

/*
tests_self_is_self_positive
  Tests the following:
  - is_self<self>::value is true and is_self_v<self> is true (specialization)
  - is_self<self> derives from std::true_type
  - self is an empty, trivial marker type
*/
bool tests_self_is_self_positive()
{
    bool _ok = true;
    using ::djinterp::DSelf;
    using ::djinterp::is_self;

    D_DT_CHECK(_ok, is_self<DSelf>::value == true);
    D_DT_CHECK(_ok, ::djinterp::is_self_v<DSelf> == true);
    D_DT_CHECK(_ok, (std::is_base_of<std::true_type, is_self<DSelf>>::value));

    // self is an empty, trivial marker
    D_DT_CHECK(_ok, std::is_empty<DSelf>::value == true);
    D_DT_CHECK(_ok, std::is_trivial<DSelf>::value == true);

    static_assert(is_self<DSelf>::value, "");
    static_assert(::djinterp::is_self_v<DSelf>, "");
    return _ok;
}

/*
tests_self_is_self_negative
  Tests the following:
  - is_self is false for unrelated types (int, void, a user type, a tuple of
    self) via the primary template
  - is_self matches the marker EXACTLY: cv-qualified self, reference-to-self,
    and pointer-to-self are all NOT recognized as self
*/
bool tests_self_is_self_negative()
{
    bool _ok = true;
    using ::djinterp::DSelf;
    using ::djinterp::is_self;

    D_DT_CHECK(_ok, is_self<int>::value == false);
    D_DT_CHECK(_ok, is_self<void>::value == false);
    D_DT_CHECK(_ok, is_self<probe_target>::value == false);
    D_DT_CHECK(_ok, (is_self<std::tuple<DSelf>>::value) == false);
    D_DT_CHECK(_ok, ::djinterp::is_self_v<int> == false);

    // exact-match semantics: each of these is a distinct type from `DSelf`
    D_DT_CHECK(_ok, is_self<const DSelf>::value == false);
    D_DT_CHECK(_ok, is_self<volatile DSelf>::value == false);
    D_DT_CHECK(_ok, is_self<DSelf&>::value == false);
    D_DT_CHECK(_ok, is_self<DSelf&&>::value == false);
    D_DT_CHECK(_ok, is_self<DSelf*>::value == false);

    static_assert(!is_self<int>::value, "");
    static_assert(!::djinterp::is_self_v<DSelf*>, "");
    return _ok;
}

NS_END  // testing
NS_END  // djinterp
