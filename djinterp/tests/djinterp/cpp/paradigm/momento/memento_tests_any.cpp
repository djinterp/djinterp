/*******************************************************************************
* djinterp [paradigm]                                      memento_tests_any.cpp
*
*   The type-erased memento (section 7): DAnyMemento (built on re_std::any)
* and DAnyMementoCaretaker. Covers construction + holds<T>, the scalar (SBO)
* and class (heap) get<T> paths, the mutable get, type identity, reset, and
* metadata carriage; then the caretaker's push/pop/peek, its ability to hold
* heterogeneous snapshot types, for_each, clear, and the optional try_pop.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/momento/memento_tests_any.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <optional>  // std::optional
#include <string>    // std::string
// djinterp
#include "memento_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_any_memento_construct_holds
  Verifies construction stores a snapshot and holds<T> reports its type.
  Tests the following:
  - has_value is true after construction
  - holds<T> is true for the stored type and false for another
*/
bool
tests_any_memento_construct_holds()
{
    DAnyMemento m(int(42));

    bool ok = true;

    ok = ( (ok) &&
           (m.has_value()) );
    ok = ( (ok) &&
           (m.holds<int>()) );
    ok = ( (ok) &&
           (!m.holds<double>()) );

    return ok;
}

/*
tests_any_memento_get_sbo
  Verifies the by-value get for scalar (SBO) snapshot types.
  Tests the following:
  - a signed integer snapshot reads back by value
  - a bool snapshot reads back by value
  - a floating-point snapshot reads back by value
*/
bool
tests_any_memento_get_sbo()
{
    DAnyMemento mi(int(-7));
    DAnyMemento mb(true);
    DAnyMemento md(3.5);

    bool ok = true;

    ok = ( (ok) &&
           (mi.get<int>() == -7) );
    ok = ( (ok) &&
           (mb.get<bool>() == true) );
    ok = ( (ok) &&
           (md.get<double>() == 3.5) );

    return ok;
}

/*
tests_any_memento_get_heap
  Verifies the const-reference get for class (heap) snapshot types.
  Tests the following:
  - a std::string snapshot reads back by const reference with the right value
*/
bool
tests_any_memento_get_heap()
{
    DAnyMemento m(std::string("hello"));

    const std::string& s = m.get<std::string>();

    return (s == "hello");
}

/*
tests_any_memento_get_mutable
  Verifies the mutable-reference get for class snapshot types.
  Tests the following:
  - the stored snapshot can be mutated in place through the mutable get
*/
bool
tests_any_memento_get_mutable()
{
    DAnyMemento m(std::string("ab"));

    m.get<std::string>() += "c";

    return (m.get<std::string>() == "abc");
}

/*
tests_any_memento_type
  Verifies the type-id accessor.
  Tests the following:
  - two mementos holding the same type share a type id
  - two mementos holding different types have different type ids
*/
bool
tests_any_memento_type()
{
    DAnyMemento a(int(1));
    DAnyMemento b(int(2));
    DAnyMemento c(std::string("x"));

    bool ok = true;

    ok = ( (ok) &&
           (a.type() == b.type()) );
    ok = ( (ok) &&
           (a.type() != c.type()) );

    return ok;
}

/*
tests_any_memento_reset
  Verifies reset clears the stored snapshot.
  Tests the following:
  - has_value is false after reset
*/
bool
tests_any_memento_reset()
{
    DAnyMemento m(int(5));
    m.reset();

    return (!m.has_value());
}

/*
tests_any_memento_metadata
  Verifies metadata travels with the type-erased memento.
  Tests the following:
  - a memento constructed with metadata carries the sequence through
*/
bool
tests_any_memento_metadata()
{
    DAnyMemento m(int(9),
                  DMementoMetadata(6));

    return (m.metadata().m_sequence == 6);
}

/*
tests_any_caretaker_push_pop
  Verifies the type-erased caretaker's push and pop.
  Tests the following:
  - push grows the history
  - pop returns and removes the newest memento
*/
bool
tests_any_caretaker_push_pop()
{
    DAnyMementoCaretaker<> ct;

    ct.push(DAnyMemento(int(1)));
    ct.push(DAnyMemento(int(2)));

    bool ok = (ct.size() == 2);

    DAnyMemento m = ct.pop();
    ok = ( (ok) &&
           ( (m.holds<int>()) &&
             (m.get<int>() == 2) ) );
    ok = ( (ok) &&
           (ct.size() == 1) );

    return ok;
}

/*
tests_any_caretaker_peek
  Verifies the type-erased caretaker's peek.
  Tests the following:
  - peek returns the newest memento without removing it
*/
bool
tests_any_caretaker_peek()
{
    DAnyMementoCaretaker<> ct;
    ct.push(DAnyMemento(int(1)));
    ct.push(DAnyMemento(std::string("top")));

    bool ok = true;

    ok = ( (ok) &&
           (ct.peek().holds<std::string>()) );
    ok = ( (ok) &&
           (ct.peek().get<std::string>() == "top") );
    ok = ( (ok) &&
           (ct.size() == 2) );

    return ok;
}

/*
tests_any_caretaker_heterogeneous
  Verifies the caretaker holds heterogeneous snapshot types.
  Tests the following:
  - mementos of different stored types coexist and read back correctly
*/
bool
tests_any_caretaker_heterogeneous()
{
    DAnyMementoCaretaker<> ct;
    ct.push(DAnyMemento(int(1)));
    ct.push(DAnyMemento(std::string("two")));
    ct.push(DAnyMemento(double(3.0)));

    // DAnyMementoCaretaker has no indexed at(); walk oldest-to-newest.
    int  idx = 0;
    bool ok  = true;
    ct.for_each([&](const DAnyMemento& _m)
                {
                    if (idx == 0)
                    {
                        ok = ( (ok) &&
                               ( (_m.holds<int>()) &&
                                 (_m.get<int>() == 1) ) );
                    }
                    else if (idx == 1)
                    {
                        ok = ( (ok) &&
                               ( (_m.holds<std::string>()) &&
                                 (_m.get<std::string>() == "two") ) );
                    }
                    else if (idx == 2)
                    {
                        ok = ( (ok) &&
                               ( (_m.holds<double>()) &&
                                 (_m.get<double>() == 3.0) ) );
                    }

                    ++idx;
                });
    ok = ( (ok) &&
           (idx == 3) );

    return ok;
}

/*
tests_any_caretaker_for_each
  Verifies the caretaker's for_each traversal.
  Tests the following:
  - the callback visits every stored memento
*/
bool
tests_any_caretaker_for_each()
{
    DAnyMementoCaretaker<> ct;
    ct.push(DAnyMemento(int(1)));
    ct.push(DAnyMemento(int(2)));
    ct.push(DAnyMemento(int(3)));

    int count = 0;
    ct.for_each([&](const DAnyMemento&)
                {
                    ++count;
                });

    return (count == 3);
}

/*
tests_any_caretaker_empty_clear
  Verifies the caretaker's empty and clear.
  Tests the following:
  - a fresh caretaker is empty
  - clear empties a populated caretaker
*/
bool
tests_any_caretaker_empty_clear()
{
    DAnyMementoCaretaker<> ct;

    bool ok = (ct.empty());

    ct.push(DAnyMemento(int(1)));
    ct.push(DAnyMemento(int(2)));
    ok = ( (ok) &&
           (!ct.empty()) );

    ct.clear();
    ok = ( (ok) &&
           ( (ct.empty()) &&
             (ct.size() == 0) ) );

    return ok;
}

/*
tests_any_caretaker_try_pop
  Verifies the caretaker's optional try_pop.
  Tests the following:
  - try_pop yields the newest memento when non-empty
  - try_pop yields nullopt when empty (C++17+)
*/
bool
tests_any_caretaker_try_pop()
{
#if D_MEMENTO_HAS_OPTIONAL
    DAnyMementoCaretaker<> ct;
    ct.push(DAnyMemento(int(8)));

    std::optional<DAnyMemento> got = ct.try_pop();

    bool ok = ( (got.has_value())    &&
                (got->holds<int>())  &&
                (got->get<int>() == 8) );

    std::optional<DAnyMemento> none = ct.try_pop();
    ok = ( (ok) &&
           (!none.has_value()) );

    return ok;
#else
    return true;
#endif
}

NS_END  // testing
NS_END  // djinterp
