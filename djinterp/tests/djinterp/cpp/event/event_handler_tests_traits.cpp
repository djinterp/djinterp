/*******************************************************************************
* djinterp [event]                                event_handler_tests_traits.cpp
*
*   Sections III + IV - HANDLER COMPATIBILITY DETECTION and HANDLER TRAITS.
* Covers the internal detection traits (handler_invoke_result: invocable vs
* not, and the extracted return type; handler_nothrow_helper: noexcept vs not)
* through the public handler_traits facade.  Exercises is_invocable (with both
* too-few and too-many argument mismatches driving the not-invocable path),
* return_type extraction, the returns_void / returns_verdict split,
* is_compatible (invocable and result void-or-verdict), is_nothrow, the
* event-derived expected_arity, and cv/reference cleaning of both the callable
* and the event operand.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/event/event_handler_tests_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2027.01.01
*******************************************************************************/

// djinterp
#include "event_handler_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

// tests_handler_traits_is_invocable
bool tests_handler_traits_is_invocable()
{
    bool ok = true;

    // a callable accepting exactly the payload's value domains is invocable.
    ok = D_EH_CHECK((handler_traits<DHVoidUnary, DEvUnary>::is_invocable)
                ) && ok;
    ok = D_EH_CHECK((handler_traits<DHVoidBinary, DEvBinary>::is_invocable)
                ) && ok;
    ok = D_EH_CHECK((handler_traits<DHVoidNullary, DEvEmpty>::is_invocable)
                ) && ok;

    // too many parameters for the payload: not invocable.
    ok = D_EH_CHECK((!handler_traits<DHVoidBinary, DEvUnary>::is_invocable)
                ) && ok;

    // too few parameters for the payload: not invocable.
    ok = D_EH_CHECK((!handler_traits<DHVoidNullary, DEvUnary>::is_invocable)
                ) && ok;

    return ok;
}

// tests_handler_traits_lvalues
bool tests_handler_traits_lvalues()
{
    bool ok = true;

    // dispatch passes the payload's elements as lvalues, so a handler may take
    // one by reference and change it...
    ok = D_EH_CHECK((handler_traits<DHRefUnary, DEvUnary>::is_invocable)
                ) && ok;
    ok = D_EH_CHECK((handler_traits<DHRefUnary, DEvUnary>::is_compatible)
                ) && ok;
    ok = D_EH_CHECK((handler_traits<DHRefUnary, DEvUnary>::is_nothrow)
                ) && ok;

    // ...and one that takes an rvalue alone could not be called.
    ok = D_EH_CHECK((!handler_traits<DHRvalueUnary, DEvUnary>::is_invocable)
                ) && ok;
    ok = D_EH_CHECK((!handler_traits<DHRvalueUnary, DEvUnary>::is_compatible)
                ) && ok;

    // the result is the one the call has: the overload for an lvalue.
    ok = D_EH_CHECK(
        (std::is_same<
            handler_traits<DHOverloadedUnary, DEvUnary>::return_type, DVerdict
        >::value)
    ) && ok;

    return ok;
}

// tests_handler_traits_return_type
bool tests_handler_traits_return_type()
{
    bool ok = true;

    // the callable's return type is extracted when invocable...
    ok = D_EH_CHECK((std::is_same<
                        handler_traits<DHVoidUnary, DEvUnary>::return_type, void
                    >::value)
                ) && ok;
    ok = D_EH_CHECK(
        (std::is_same<
            handler_traits<DHPassUnary, DEvUnary>::return_type, DVerdict
        >::value)
    ) && ok;
    ok = D_EH_CHECK((std::is_same<
                        handler_traits<DHIntUnary, DEvUnary>::return_type, int
                    >::value)
                ) && ok;

    // ...and defaults to void when the callable is not invocable.
    ok = D_EH_CHECK(
        (std::is_same<
            handler_traits<DHVoidBinary, DEvUnary>::return_type, void
        >::value)
    ) && ok;

    return ok;
}

// tests_handler_traits_returns_void_verdict
bool tests_handler_traits_returns_void_verdict()
{
    bool ok = true;

    // a void handler reports returns_void and not returns_verdict.
    ok = D_EH_CHECK((handler_traits<DHVoidUnary, DEvUnary>::returns_void)
                ) && ok;
    ok = D_EH_CHECK((!handler_traits<DHVoidUnary, DEvUnary>::returns_verdict)
                ) && ok;

    // a verdict handler reports the opposite.
    ok = D_EH_CHECK((handler_traits<DHPassUnary, DEvUnary>::returns_verdict)
                ) && ok;
    ok = D_EH_CHECK((!handler_traits<DHPassUnary, DEvUnary>::returns_void)
                ) && ok;

    // a foreign return type reports neither.
    ok = D_EH_CHECK((!handler_traits<DHIntUnary, DEvUnary>::returns_void)
                ) && ok;
    ok = D_EH_CHECK((!handler_traits<DHIntUnary, DEvUnary>::returns_verdict)
                ) && ok;

    return ok;
}

// tests_handler_traits_is_compatible
bool tests_handler_traits_is_compatible()
{
    bool ok = true;

    // compatible == invocable and result is void or verdict.
    ok = D_EH_CHECK((handler_traits<DHVoidUnary, DEvUnary>::is_compatible)
                ) && ok;
    ok = D_EH_CHECK((handler_traits<DHPassUnary, DEvUnary>::is_compatible)
                ) && ok;
    ok = D_EH_CHECK((handler_traits<DHVoidNullary, DEvEmpty>::is_compatible)
                ) && ok;

    // invocable but the wrong return type is not compatible.
    ok = D_EH_CHECK((!handler_traits<DHIntUnary, DEvUnary>::is_compatible)
                ) && ok;

    // not invocable is not compatible.
    ok = D_EH_CHECK((!handler_traits<DHVoidBinary, DEvUnary>::is_compatible)
                ) && ok;

    return ok;
}

// tests_handler_traits_is_nothrow
bool tests_handler_traits_is_nothrow()
{
    bool ok = true;

    // a noexcept invocation is detected...
    ok = D_EH_CHECK((handler_traits<DHNoexceptUnary, DEvUnary>::is_nothrow)
                ) && ok;

    // ...a potentially-throwing invocation is not...
    ok = D_EH_CHECK((!handler_traits<DHThrowingUnary, DEvUnary>::is_nothrow)
                ) && ok;

    // ...and a non-invocable pairing is not nothrow either.
    ok = D_EH_CHECK((!handler_traits<DHVoidBinary, DEvUnary>::is_nothrow)
                ) && ok;

    return ok;
}

// tests_handler_traits_expected_arity
bool tests_handler_traits_expected_arity()
{
    bool ok = true;

    // expected_arity is the event's payload width, independent of the callable.
    ok = D_EH_CHECK(
        (handler_traits<DHVoidNullary, DEvEmpty>::expected_arity == 0u)
    ) && ok;
    ok = D_EH_CHECK(
        (handler_traits<DHVoidUnary, DEvUnary>::expected_arity == 1u)
    ) && ok;
    ok = D_EH_CHECK(
        (handler_traits<DHVoidBinary, DEvBinary>::expected_arity == 2u)
    ) && ok;
    ok = D_EH_CHECK(
        (handler_traits<DHVoidTernary, DEvTernary>::expected_arity == 3u)
    ) && ok;
    ok = D_EH_CHECK(
        (handler_traits<DHVoidQuaternary, DEvQuaternary>::expected_arity == 4u)
    ) && ok;

    return ok;
}

// tests_handler_traits_cvref
bool tests_handler_traits_cvref()
{
    bool ok = true;

    // cv/reference qualifiers are stripped from both the callable and the
    // event operand before the traits are computed.
    ok = D_EH_CHECK(
        (handler_traits<const DHVoidUnary&, const DEvUnary&>::is_compatible)
    ) && ok;
    ok = D_EH_CHECK((handler_traits<DHPassUnary&&, DEvUnary>::returns_verdict)
                ) && ok;
    ok = D_EH_CHECK(
        (handler_traits<DHVoidUnary, const DEvBinary&>::expected_arity == 2u)
    ) && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
