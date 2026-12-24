/*******************************************************************************
* djinterp [utility]                                  counter_tests_children.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/counter/counter_tests_children.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.09.21
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "./counter_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

/*
tests_counter_add_child
  Verifies add_child() with default arguments.
  Tests the following:
  - the child count increments
  - the returned reference is usable and backed by the parent
  - the new child carries a zero value and the widest default bounds

*/
bool
tests_counter_add_child()
{
    DCtr parent;

    D_CTR_CHECK(parent.child_count() == 0);

    DCtr& c = parent.add_child();

    D_CTR_CHECK(parent.child_count() == 1);
    D_CTR_CHECK(c.value()            == 0);
    D_CTR_CHECK(c.initial()          == 0);
    D_CTR_CHECK(c.min()              == k_lowest);
    D_CTR_CHECK(c.max()              == k_highest);

    // the returned reference drives the same child the parent owns.
    c.increment(3);

    D_CTR_CHECK(parent.child(0).value() == 3);

    return true;
}

/*
tests_counter_add_child_with_bounds
  Verifies add_child(initial, min, max) sets the child's fields.
  Tests the following:
  - the returned child reports the supplied initial value and bounds
  - the parent's stored child reflects the same values

*/
bool
tests_counter_add_child_with_bounds()
{
    DCtr parent;

    DCtr& c = parent.add_child(5,
                               0,
                               10);

    D_CTR_CHECK(c.value()              == 5);
    D_CTR_CHECK(c.initial()            == 5);
    D_CTR_CHECK(c.min()                == 0);
    D_CTR_CHECK(c.max()                == 10);
    D_CTR_CHECK(parent.child(0).max()  == 10);

    return true;
}

/*
tests_counter_multiple_children
  Verifies several children coexist with distinct state.
  Tests the following:
  - the child count reflects all additions
  - each child retains its own value

*/
bool
tests_counter_multiple_children()
{
    DCtr parent;

    parent.add_child(1,
                     0,
                     10);
    parent.add_child(2,
                     0,
                     10);
    parent.add_child(3,
                     0,
                     10);

    D_CTR_CHECK(parent.child_count()    == 3);
    D_CTR_CHECK(parent.child(0).value() == 1);
    D_CTR_CHECK(parent.child(1).value() == 2);
    D_CTR_CHECK(parent.child(2).value() == 3);

    return true;
}

/*
tests_counter_child_access
  Verifies the non-const child() accessor returns a mutable reference.
  Tests the following:
  - a change made through child() persists in the parent's stored child

*/
bool
tests_counter_child_access()
{
    DCtr parent;

    parent.add_child(0,
                     0,
                     10);

    // mutate through the non-const child() reference.
    parent.child(0).increment(4);

    D_CTR_CHECK(parent.child(0).value() == 4);

    return true;
}

/*
tests_counter_child_access_const
  Verifies the const child() overload via a const reference.
  Tests the following:
  - the const overload returns a const child whose value reads correctly
  - child_count() reads correctly in a const context

*/
bool
tests_counter_child_access_const()
{
    DCtr parent;

    parent.add_child(9,
                     0,
                     10);

    const DCtr& cp = parent;

    D_CTR_CHECK(cp.child(0).value()   == 9);
    D_CTR_CHECK(cp.child(0).initial() == 9);
    D_CTR_CHECK(cp.child_count()      == 1);

    return true;
}

/*
tests_counter_child_count
  Verifies child_count() tracks additions.
  Tests the following:
  - the count starts at zero and increments with each add_child()

*/
bool
tests_counter_child_count()
{
    DCtr parent;

    D_CTR_CHECK(parent.child_count() == 0);

    parent.add_child();

    D_CTR_CHECK(parent.child_count() == 1);

    parent.add_child();

    D_CTR_CHECK(parent.child_count() == 2);

    return true;
}

/*
tests_counter_children_independent
  Verifies children hold independent state.
  Tests the following:
  - incrementing one child does not disturb its sibling

*/
bool
tests_counter_children_independent()
{
    DCtr parent;

    parent.add_child(0,
                     0,
                     100);
    parent.add_child(0,
                     0,
                     100);

    // change child 0 only.
    parent.child(0).increment(10);

    D_CTR_CHECK(parent.child(0).value() == 10);
    D_CTR_CHECK(parent.child(1).value() == 0);

    return true;
}

/*
tests_counter_copy_deep_copies_children
  Verifies the owning contract: children are held by value, so a copied
  counter owns an independent copy of the subtree.
  Tests the following:
  - a copy reproduces the child's value
  - mutating the copy's child does not affect the original's child

*/
bool
tests_counter_copy_deep_copies_children()
{
    DCtr original(0,
                  0,
                  100);

    original.add_child(5,
                       0,
                       100);

    // copy-construct: children held by value are deep-copied.
    DCtr copy = original;

    D_CTR_CHECK(copy.child_count()    == 1);
    D_CTR_CHECK(copy.child(0).value() == 5);

    // mutating the copy's child must not affect the original.
    copy.child(0).increment(20);

    D_CTR_CHECK(copy.child(0).value()     == 25);
    D_CTR_CHECK(original.child(0).value()  == 5);

    return true;
}

/*
tests_mutex_counter_children
  DMutexCounter's owned children, which its mutex keeps from being moved.
  Tests the following:
  - a hundred children, each reached by the reference its making gave and by
    its index, and neither changed by the children made after it
  - reset_all resets each
*/
bool
tests_mutex_counter_children()
{
    using locked_type = DMutexCounter<int64_t>;

    locked_type               parent;
    std::vector<locked_type*> made;

    for (int64_t i = 0; i < 100; ++i)
    {
        made.push_back(&parent.add_child(i, 0, 1000));
        made.back()->increment(5);
    }

    D_CTR_CHECK(parent.child_count() == 100u);

    for (std::size_t i = 0u; i < made.size(); ++i)
    {
        D_CTR_CHECK(&parent.child(i) == made[i]);
        D_CTR_CHECK(made[i]->value() == (static_cast<int64_t>(i) + 5));
    }

    parent.reset_all();

    for (std::size_t i = 0u; i < made.size(); ++i)
    {
        D_CTR_CHECK(made[i]->value() == static_cast<int64_t>(i));
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp
