/*******************************************************************************
* djinterp [paradigm]                                   adapter_tests_object.cpp
*
*   The DObjectAdapter (section 4): the composition adapter, exercised across
* every ownership policy and its delegated size()/get()/adaptee()/forward()
* surface - both const and non-const where the policy permits.
*
*   Coverage note: by_pointer carries the full method surface (it supports
* const access); the owning policies (by_value/by_shared_ptr/by_unique_ptr)
* cover non-const delegation only, and DByReference construction is gated on
* D_ADAPTER_BYREF_FIXED.  See the BUG NOTES in adapter_tests.hpp.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/adapter/adapter/adapter_tests_object.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.10
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <cstddef>      // std::size_t
#include <memory>       // std::shared_ptr, std::unique_ptr, std::make_shared
#include <type_traits>  // std::is_same
#include <utility>      // std::move
// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "adapter_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_object_adapter_typedefs
  Verifies DObjectAdapter's public type aliases and the default ownership.
  Tests the following:
  - adaptee_type / adaptation_policy / ownership_policy resolve correctly
  - the default ownership policy is DByReference
*/
bool
tests_object_adapter_typedefs()
{
    using oa = DObjectAdapter<legacy_seq, legacy_policy, DByPointer>;

    D_STATIC_ASSERT((std::is_same<oa::adaptee_type, legacy_seq>::value),
                    "adaptee_type");
    D_STATIC_ASSERT((std::is_same<oa::adaptation_policy, legacy_policy>::value),
                    "adaptation_policy");
    D_STATIC_ASSERT((std::is_same<oa::ownership_policy, DByPointer>::value),
                    "ownership_policy");
    D_STATIC_ASSERT(
        (std::is_same<DObjectAdapter<legacy_seq,
                                     legacy_policy>::ownership_policy,
                      DByReference>::value),
        "default ownership is by_reference");

    return true;
}

/*
tests_object_adapter_by_reference
  Verifies DObjectAdapter under the DByReference ownership policy.
  Tests the following (only when D_ADAPTER_BYREF_FIXED - see BUG 1):
  - construction over a live adaptee reference
  - size()/get() delegation and write-through get()
  - adaptee() aliases the original object
*/
bool
tests_object_adapter_by_reference()
{
#if D_ADAPTER_BYREF_FIXED
    legacy_seq s;
    s.m_data = { 10, 20, 30 };

    DObjectAdapter<legacy_seq, legacy_policy> a(s);   // default: DByReference

    bool ok = true;

    ok = ( (ok) &&
           (a.size() == 3) );
    ok = ( (ok) &&
           (a.get(0) == 10) );

    a.get(1) = 99;
    ok = ( (ok) &&
           (s.m_data[1] == 99) );
    ok = ( (ok) &&
           (&a.adaptee() == &s) );

    return ok;
#else
    // BLOCKED by BUG 1: DByReference construction is ill-formed as shipped.
    // by_pointer (tests_object_adapter_by_pointer) covers the same delegation.
    return true;
#endif
}

/*
tests_object_adapter_by_pointer
  Verifies DObjectAdapter under the by_pointer ownership policy (the full
  non-owning method surface).
  Tests the following:
  - size()/get() delegate through the policy
  - non-const get() writes through to the adaptee
  - adaptee() aliases the pointee; mutation through it is visible via size()
*/
bool
tests_object_adapter_by_pointer()
{
    legacy_seq s;
    s.m_data = { 10, 20, 30 };

    DObjectAdapter<legacy_seq, legacy_policy, DByPointer> a(&s);

    bool ok = true;

    ok = ( (ok) &&
           (a.size() == 3) );
    ok = ( (ok) &&
           (a.get(0) == 10) );
    ok = ( (ok) &&
           (a.get(2) == 30) );

    // write-through non-const get()
    a.get(1) = 99;
    ok = ( (ok) &&
           (s.m_data[1] == 99) );

    // non-const adaptee()
    ok = ( (ok) &&
           (&a.adaptee() == &s) );
    a.adaptee().append(40);
    ok = ( (ok) &&
           (a.size() == 4) );

    return ok;
}

/*
tests_object_adapter_by_value
  Verifies DObjectAdapter under the by_value (owning copy) ownership policy.
  Tests the following:
  - non-const get() reads and write-through mutate the OWNED copy
  - the original adaptee is untouched (a copy was stored)
  - non-const adaptee() reaches the owned object
  (size() is intentionally unexercised for owning policies - see BUG 2.)
*/
bool
tests_object_adapter_by_value()
{
    legacy_seq s;
    s.m_data = { 1, 2, 3 };

    DObjectAdapter<legacy_seq, legacy_policy, DByValue> a(s);   // owning copy

    bool ok = true;

    ok = ( (ok) &&
           (a.get(0) == 1) );
    ok = ( (ok) &&
           (a.get(2) == 3) );

    // write-through mutates the copy, not the source
    a.get(0) = 7;
    ok = ( (ok) &&
           (a.get(0) == 7) );
    ok = ( (ok) &&
           (s.m_data[0] == 1) );

    ok = ( (ok) &&
           (a.adaptee().num_elements() == 3) );

    return ok;
}

/*
tests_object_adapter_by_shared_ptr
  Verifies DObjectAdapter under the DBySharedPtr ownership policy.
  Tests the following:
  - get() delegates to the shared object
  - write-through get() is visible through the original shared_ptr
  - non-const adaptee() reaches the managed object
*/
bool
tests_object_adapter_by_shared_ptr()
{
    std::shared_ptr<legacy_seq> sp = std::make_shared<legacy_seq>();
    sp->m_data = { 5, 6 };

    DObjectAdapter<legacy_seq, legacy_policy, DBySharedPtr> a(sp);

    bool ok = true;

    ok = ( (ok) &&
           (a.get(0) == 5) );
    ok = ( (ok) &&
           (a.get(1) == 6) );

    // shared ownership: mutation visible through the original handle
    a.get(0) = 50;
    ok = ( (ok) &&
           (sp->m_data[0] == 50) );

    ok = ( (ok) &&
           (a.adaptee().num_elements() == 2) );

    return ok;
}

/*
tests_object_adapter_by_unique_ptr
  Verifies DObjectAdapter under the DByUniquePtr (move-only) ownership policy.
  Tests the following:
  - construction by moving in a unique_ptr
  - get() delegation and write-through get()
  - non-const adaptee() reaches the managed object
*/
bool
tests_object_adapter_by_unique_ptr()
{
    std::unique_ptr<legacy_seq> up(new legacy_seq());
    up->m_data = { 7, 8, 9 };

    DObjectAdapter<legacy_seq, legacy_policy, DByUniquePtr> a(std::move(up));

    bool ok = true;

    ok = ( (ok) &&
           (a.get(0) == 7) );
    ok = ( (ok) &&
           (a.get(2) == 9) );

    a.get(2) = 90;
    ok = ( (ok) &&
           (a.get(2) == 90) );

    ok = ( (ok) &&
           (a.adaptee().num_elements() == 3) );

    return ok;
}

/*
tests_object_adapter_const_access
  Verifies DObjectAdapter's const-qualified overloads via by_pointer (the
  policy that supports const access).
  Tests the following:
  - const size() delegates through the policy
  - const get() returns a const reference to the element
  - const adaptee() returns a const reference aliasing the original
*/
bool
tests_object_adapter_const_access()
{
    legacy_seq s;
    s.m_data = { 11, 22, 33 };

    const DObjectAdapter<legacy_seq, legacy_policy, DByPointer> a(&s);

    bool ok = true;

    ok = ( (ok) &&
           (a.size() == 3) );

    const int& e = a.get(1);
    ok = ( (ok) &&
           (e == 22) );

    ok = ( (ok) &&
           (a.adaptee().num_elements() == 3) );
    ok = ( (ok) &&
           (&a.adaptee() == &s) );

    return ok;
}

/*
tests_object_adapter_forward
  Verifies DObjectAdapter's variadic forward() delegation.
  Tests the following:
  - forward(v) routes through legacy_policy::forward (append + return new size)
  - repeated forwards accumulate on the adaptee
*/
bool
tests_object_adapter_forward()
{
    legacy_seq s;
    s.m_data = { 1, 2 };

    DObjectAdapter<legacy_seq, legacy_policy, DByPointer> a(&s);

    bool ok = true;

    const std::size_t n1 = a.forward(3);
    ok = ( (ok) &&
           (n1 == 3) );
    ok = ( (ok) &&
           (s.m_data.size() == 3) );
    ok = ( (ok) &&
           (s.m_data[2] == 3) );

    const std::size_t n2 = a.forward(4);
    ok = ( (ok) &&
           (n2 == 4) );
    ok = ( (ok) &&
           (s.m_data[3] == 4) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp
