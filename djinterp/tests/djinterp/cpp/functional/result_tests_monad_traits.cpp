/*******************************************************************************
* djinterp [functional]                            result_tests_monad_traits.cpp
*
* Tests for the monad_traits<DResult<_T, _E>> specialization defined in
* result.hpp section 5. The generic monad protocol (monad_bind / map_with /
* ... in monad.hpp) is covered by the monad module's own suite; here we test
* only the specialization's own surface as declared in result.hpp:
*   value_type, error_type, rebind, is_specialized, unit, and bind.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/result_tests_monad_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <string>       // std::string
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./result_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

using ri = DResult<int, std::string>;

// compile-time surface of the specialization
D_STATIC_ASSERT(monad_traits<ri>::is_specialized::value,
                "monad_traits<result>: is_specialized is true_type");
D_STATIC_ASSERT((std::is_same<monad_traits<ri>::value_type, int>::value),
                "monad_traits<result>: value_type is the success type");
D_STATIC_ASSERT((std::is_same<monad_traits<ri>::error_type,
                              std::string>::value),
                "monad_traits<result>: error_type is the error type");
D_STATIC_ASSERT((std::is_same<monad_traits<ri>::template rebind<std::string>,
                              DResult<std::string, std::string>>::value),
                "monad_traits<result>: rebind<U> yields result<U, E>");

/*
test_monad_traits
  Unit and bind as the monad's traits give them, for a value and for an error.
*/
bool
test_monad_traits()
{
    bool verdict = true;

    using traits = monad_traits<ri>;

    // unit lifts a value into an ok result
    ri u = traits::unit(5);
    record_assertion(verdict,
                     ( (u.is_ok()) &&
                       (u.value() == 5) ),
                     "monad_traits: unit lifts a value into ok");

    // bind threads an ok value through a result-returning function
    ri okv = ok<int, std::string>(8);
    ri bound = traits::bind(okv,
                            DFnSafeHalve());
    record_assertion(verdict,
                     ( (bound.is_ok()) &&
                       (bound.value() == 4) ),
                     "monad_traits: bind threads an ok value");

    // bind on err short-circuits, preserving the error
    ri errv = err<int, std::string>("e");
    ri bound_err = traits::bind(errv,
                                DFnSafeHalve());
    record_assertion(verdict,
                     ( (bound_err.is_err()) &&
                       (bound_err.error() == "e") ),
                     "monad_traits: bind on err short-circuits");

    // bind where the inner function yields err
    ri odd = ok<int, std::string>(7);
    ri bound_inner = traits::bind(odd,
                                  DFnSafeHalve());
    record_assertion(verdict,
                     ( (bound_inner.is_err()) &&
                       (bound_inner.error() == "odd") ),
                     "monad_traits: bind propagates an inner err");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
