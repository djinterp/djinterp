/*******************************************************************************
* djinterp [utility]                                    timer_tests_children.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/timer/timer_tests_children.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.09.21
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "./timer_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

/*
tests_timer_add_child
  Verifies add_child() with no maximum.
  Tests the following:
  - the child count increments
  - the returned reference is usable and backed by the parent
  - the new child carries no maximum

*/
bool
tests_timer_add_child()
{
    reset_clock();

    DMsTimer parent;

    D_TM_CHECK(parent.child_count() == 0);

    DMsTimer& c = parent.add_child();

    D_TM_CHECK(parent.child_count() == 1);
    D_TM_CHECK(c.has_max()          == false);

    // the returned reference drives the same child the parent owns.
    c.start();
    test_clock::advance(DMsec(10));
    c.stop();

    D_TM_CHECK(parent.child(0).elapsed() == DMsec(10));

    return true;
}

/*
tests_timer_add_child_with_max
  Verifies add_child(max) sets the child's maximum.
  Tests the following:
  - the returned child reports has_max() true and the supplied maximum
  - the parent's stored child reflects the same maximum

*/
bool
tests_timer_add_child_with_max()
{
    reset_clock();

    DMsTimer parent;

    DMsTimer& c = parent.add_child(DMsec(50));

    D_TM_CHECK(c.has_max()           == true);
    D_TM_CHECK(c.max()               == DMsec(50));
    D_TM_CHECK(parent.child(0).max() == DMsec(50));

    return true;
}

/*
tests_timer_multiple_children
  Verifies several children coexist with distinct state.
  Tests the following:
  - the child count reflects all additions
  - each child retains its own maximum

*/
bool
tests_timer_multiple_children()
{
    reset_clock();

    DMsTimer parent;

    parent.add_child(DMsec(10));
    parent.add_child(DMsec(20));
    parent.add_child(DMsec(30));

    D_TM_CHECK(parent.child_count() == 3);
    D_TM_CHECK(parent.child(0).max() == DMsec(10));
    D_TM_CHECK(parent.child(1).max() == DMsec(20));
    D_TM_CHECK(parent.child(2).max() == DMsec(30));

    return true;
}

/*
tests_timer_child_access
  Verifies the non-const child() accessor returns independent children.
  Tests the following:
  - driving child 0 leaves child 1 unaffected

*/
bool
tests_timer_child_access()
{
    reset_clock();

    DMsTimer parent;

    parent.add_child();
    parent.add_child();

    // drive child 0 only.
    parent.child(0).start();
    test_clock::advance(DMsec(10));
    parent.child(0).stop();

    D_TM_CHECK(parent.child(0).elapsed() == DMsec(10));
    D_TM_CHECK(parent.child(1).elapsed() == DMsec(0));

    return true;
}

/*
tests_timer_child_access_const
  Verifies the const child() overload via a const reference.
  Tests the following:
  - the const overload returns a const child whose maximum reads correctly
  - child_count() reads correctly in a const context

*/
bool
tests_timer_child_access_const()
{
    reset_clock();

    DMsTimer parent;

    parent.add_child(DMsec(99));

    const DMsTimer& cp = parent;

    // the const child() overload returns a const reference.
    D_TM_CHECK(cp.child(0).max() == DMsec(99));
    D_TM_CHECK(cp.child_count()  == 1);

    return true;
}

/*
tests_timer_child_count
  Verifies child_count() tracks additions.
  Tests the following:
  - the count starts at zero and increments with each add_child()

*/
bool
tests_timer_child_count()
{
    reset_clock();

    DMsTimer parent;

    D_TM_CHECK(parent.child_count() == 0);

    parent.add_child();

    D_TM_CHECK(parent.child_count() == 1);

    parent.add_child();

    D_TM_CHECK(parent.child_count() == 2);

    return true;
}

/*
tests_timer_children_independent
  Verifies children measure their own intervals independently.
  Tests the following:
  - two children driven over different intervals report different elapsed

*/
bool
tests_timer_children_independent()
{
    reset_clock();

    DMsTimer parent;

    parent.add_child();
    parent.add_child();

    // run the two children over different intervals.
    parent.child(0).start();
    test_clock::advance(DMsec(10));
    parent.child(0).stop();

    parent.child(1).start();
    test_clock::advance(DMsec(25));
    parent.child(1).stop();

    D_TM_CHECK(parent.child(0).elapsed() == DMsec(10));
    D_TM_CHECK(parent.child(1).elapsed() == DMsec(25));

    return true;
}

/*
tests_timer_copy_deep_copies_children
  Verifies the owning contract: children are held by value, so a copied
  timer owns an independent copy of the subtree.
  Tests the following:
  - a copy reproduces the child's accumulated time
  - mutating the copy's child does not affect the original's child

*/
bool
tests_timer_copy_deep_copies_children()
{
    reset_clock();

    DMsTimer parent;

    parent.add_child();

    parent.child(0).start();
    test_clock::advance(DMsec(10));
    parent.child(0).stop();

    // copy-construct: children held by value are deep-copied.
    DMsTimer copy = parent;

    D_TM_CHECK(copy.child_count()      == 1);
    D_TM_CHECK(copy.child(0).elapsed() == DMsec(10));

    // mutating the copy's child must not affect the original.
    copy.child(0).reset();

    D_TM_CHECK(copy.child(0).elapsed()   == DMsec(0));
    D_TM_CHECK(parent.child(0).elapsed() == DMsec(10));

    return true;
}

/*
tests_mutex_timer_children
  DMutexTimer's owned children, which its mutex keeps from being moved.
  Tests the following:
  - children with a limit and without, each reached by the reference its making
    gave and by its index, and neither changed by the children made after it
  - reset_all resets each
*/
bool
tests_mutex_timer_children()
{
    using locked_type = DMutexTimer<test_clock, DMsec>;

    locked_type               parent;
    std::vector<locked_type*> made;

    for (int i = 0; i < 50; ++i)
    {
        made.push_back(((i % 2) == 0) ? &parent.add_child()
                                      : &parent.add_child(DMsec(i)));
        made.back()->start();
    }

    test_clock::advance(DMsec(10));

    D_TM_CHECK(parent.child_count() == 50u);

    for (std::size_t i = 0u; i < made.size(); ++i)
    {
        made[i]->stop();

        D_TM_CHECK(&parent.child(i) == made[i]);
        D_TM_CHECK(made[i]->elapsed() == DMsec(10));
        D_TM_CHECK(made[i]->expired() == ( ((i % 2u) == 1u) && (i <= 10u) ));
    }

    parent.reset_all();

    for (std::size_t i = 0u; i < made.size(); ++i)
    {
        D_TM_CHECK(made[i]->elapsed() == DMsec(0));
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp
