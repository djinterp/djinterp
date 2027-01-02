/*******************************************************************************
* djinterp [paradigm]                           observer_tests_sig_decompose.cpp
*
*   Signature decomposition (section 1): sig_decompose<R(Args...)> exposes the
* return type, the corresponding function-pointer type, and the arity. Verified
* across void and non-void returns and zero-, one-, and multi-argument shapes.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/observer/observer_tests_sig_decompose.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "observer_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_sig_decompose_return_type
  Verifies the return_type alias.
  Tests the following:
  - return_type is the signature's return type (void and non-void)
*/
bool
tests_sig_decompose_return_type()
{
    D_STATIC_ASSERT(
        (std::is_same<sig_decompose<void(int)>::return_type, void>::value),
        "void return");
    D_STATIC_ASSERT(
        (std::is_same<sig_decompose<int(double)>::return_type, int>::value),
        "int return");

    return (std::is_same<sig_decompose<void(int)>::return_type, void>::value &&
            std::is_same<sig_decompose<int(double)>::return_type, int>::value);
}

/*
tests_sig_decompose_arity
  Verifies the arity constant.
  Tests the following:
  - arity is zero for a no-argument signature
  - arity counts each argument
*/
bool
tests_sig_decompose_arity()
{
    D_STATIC_ASSERT(sig_decompose<void()>::arity == 0,
                    "nullary");
    D_STATIC_ASSERT(sig_decompose<void(int)>::arity == 1,
                    "unary");
    D_STATIC_ASSERT(sig_decompose<void(int, int, int)>::arity == 3,
                    "ternary");

    return ( (sig_decompose<void()>::arity == 0)     &&
             (sig_decompose<void(int)>::arity == 1)  &&
             (sig_decompose<void(int, int, int)>::arity == 3) );
}

/*
tests_sig_decompose_fn_ptr_type
  Verifies the fn_ptr_type alias.
  Tests the following:
  - fn_ptr_type is the pointer-to-function type for the signature
*/
bool
tests_sig_decompose_fn_ptr_type()
{
    D_STATIC_ASSERT((std::is_same<sig_decompose<int(char, double)>::fn_ptr_type,
                                  int(*)(char, double)>::value),
                    "fn ptr type");

    return std::is_same<
        sig_decompose<int(char, double)>::fn_ptr_type,
        int(*)(char, double)>::value;
}

/*
tests_sig_decompose_void_and_multi
  Verifies decomposition of a void multi-argument signature end to end.
  Tests the following:
  - return_type, arity, and fn_ptr_type are all consistent for void(int, double)
*/
bool
tests_sig_decompose_void_and_multi()
{
    using S = sig_decompose<void(int, double)>;

    bool ok = true;

    ok = ( (ok) &&
           (std::is_same<S::return_type, void>::value) );
    ok = ( (ok) &&
           (S::arity == 2) );
    ok = ( (ok) &&
           (std::is_same<S::fn_ptr_type, void(*)(int, double)>::value) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp
