/*******************************************************************************
* djinterp [event]                                 event_table_tests_storage.cpp
*
*   Section I - INTERNAL STORAGE TYPES.  Covers the erasure key kappa
* (internal::type_key: a per-type token that is stable across calls for the
* same type and distinct across types) and the type-erased slot
* (internal::DHandlerEntry: an id, an erased verdict(void*) callable, and the
* enabled mask bit - each field stored and retrievable).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/event/event_table_tests_storage.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.29
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "event_table_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

// tests_type_key_stable_unique
bool tests_type_key_stable_unique()
{
    bool ok = true;

    // the key is stable: repeated calls for the same type agree.
    ok = D_ET_CHECK(internal::type_key<DTkA>() == internal::type_key<DTkA>())
         && ok;
    ok = D_ET_CHECK(internal::type_key<DTkB>() == internal::type_key<DTkB>())
         && ok;

    // the key is injective enough for use as a map key: distinct types yield
    // distinct keys.
    ok = D_ET_CHECK(internal::type_key<DTkA>() != internal::type_key<DTkB>())
         && ok;

    return ok;
}

// tests_handler_entry_fields
bool tests_handler_entry_fields()
{
    bool ok = true;

    // each field of the erased slot is independently stored and retrievable,
    // including the erased callable (invoked here through the entry).
    internal::DHandlerEntry e;
    e.m_id.m_value = 7;
    e.m_invoke     = &ret_consume;
    e.m_enabled    = true;

    ok = D_ET_CHECK(e.m_id.m_value == 7u) && ok;
    ok = D_ET_CHECK(e.m_enabled) && ok;
    ok = D_ET_CHECK(static_cast<bool>(e.m_invoke)) && ok;
    ok = D_ET_CHECK(e.m_invoke(nullptr) == DVerdict::consume) && ok;

    // the mask bit is plain data and can be cleared.
    e.m_enabled = false;
    ok = D_ET_CHECK(!e.m_enabled) && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
