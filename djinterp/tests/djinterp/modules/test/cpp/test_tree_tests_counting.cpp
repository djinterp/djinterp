/*******************************************************************************
* djinterp [test]                                   test_tree_tests_counting.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_tree_tests_counting.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.06.26
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "test_tree_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

/*
tests_tree_count_by_status_empty_all_zero
  Verifies every count is zero on an empty forest (the walk visits nothing).
  Tests the following:
  - count_passed / count_failed / count_skipped / count_pending == 0
  - count_by_status for an arbitrary status == 0
*/
bool tests_tree_count_by_status_empty_all_zero()
{
    DTestTree<DBasicTest> t;

    return ( (t.count_passed()  == 0)  &&
             (t.count_failed()  == 0)  &&
             (t.count_skipped() == 0)  &&
             (t.count_pending() == 0)  &&
             (t.count_by_status(DTestStatus::error) == 0) );
}

/*
tests_tree_count_by_status_int_and_enum_agree
  Verifies count_by_status compares numerically, so the enum, a plain int, and
  the element's own status_type all yield the same count.
  Tests the following:
  - count_by_status<DTestStatus>, <int>, and <status_type> agree for passed
  - the pending conjunctive root is counted for pending (enum and int)
*/
bool tests_tree_count_by_status_int_and_enum_agree()
{
    DTestTree<DBasicTest> t;
    t.add_root(make_status_test(1, DTestStatus::passed));

    // passed: one root child; the conjunctive root is pending, not passed
    const bool passed_ok =
        ( (t.count_by_status(DTestStatus::passed)         == 1)  &&
          (t.count_by_status(0)                           == 1)  &&
          (t.count_by_status(DBasicTest::status_passed)   == 1) );

    // pending: only the conjunctive root
    const bool pending_ok =
        ( (t.count_by_status(DTestStatus::pending) == 1) &&
          (t.count_by_status(3)                    == 1) );

    return ( passed_ok &&
             pending_ok );
}

/*
tests_tree_count_passed_failed_skipped_pending
  Verifies each per-status count over a forest holding one node of every
  status, remembering the conjunctive root contributes one extra pending.
  Tests the following:
  - count_passed / failed / skipped == 1 each
  - count_pending == 2 (one explicit pending child + the conjunctive root)
  - count_by_status(error) == 1
  - size() == 6 (five roots + conjunctive root)
*/
bool tests_tree_count_passed_failed_skipped_pending()
{
    DTestTree<DBasicTest> t;
    t.add_root(make_status_test(1, DTestStatus::passed));
    t.add_root(make_status_test(2, DTestStatus::failed));
    t.add_root(make_status_test(3, DTestStatus::skipped));
    t.add_root(make_status_test(4, DTestStatus::pending));
    t.add_root(make_status_test(5, DTestStatus::error));

    return ( (t.size()          == 6)  &&
             (t.count_passed()  == 1)  &&
             (t.count_failed()  == 1)  &&
             (t.count_skipped() == 1)  &&
             (t.count_pending() == 2)  &&
             (t.count_by_status(DTestStatus::error) == 1) );
}

/*
tests_tree_count_includes_conjunctive_root
  Isolates the conjunctive root's contribution to the counting surface.
  Tests the following:
  - before any add_root: count_pending == 0
  - after one passed root: count_pending == 1 (only the conjunctive root),
    count_passed == 1, and root() is itself pending
*/
bool tests_tree_count_includes_conjunctive_root()
{
    DTestTree<DBasicTest> t;

    const bool empty_ok = (t.count_pending() == 0);

    t.add_root(make_status_test(1, DTestStatus::passed));

    const bool after_ok =
        ( (t.count_pending() == 1)  &&
          (t.count_passed()  == 1)  &&
          (t.root() != nullptr)     &&
          status_is(t.root()->data(), DTestStatus::pending) );

    return ( empty_ok &&
             after_ok );
}

/*
tests_tree_all_passed_empty_true
  Verifies all_passed is vacuously true (and any_failed false) on an empty
  forest - no failed, pending, or error nodes exist.
  Tests the following:
  - all_passed() == true on the empty tree
  - any_failed() == false on the empty tree
*/
bool tests_tree_all_passed_empty_true()
{
    DTestTree<DBasicTest> t;

    return ( (t.all_passed() == true)   &&
             (t.any_failed() == false)  &&
             (t.empty()      == true) );
}

/*
tests_tree_all_passed_false_pending_root
  Verifies that an add_root-grown forest of only-passing roots is NOT
  all_passed, because the conjunctive root remains pending.  This exercises
  the second condition of all_passed (pending count drives the result).
  Tests the following:
  - all_passed() == false while the conjunctive root is pending
  - any_failed() == false (no failed/error nodes)
*/
bool tests_tree_all_passed_false_pending_root()
{
    DTestTree<DBasicTest> t;
    t.add_root(make_status_test(1, DTestStatus::passed));
    t.add_root(make_status_test(2, DTestStatus::passed));

    return ( (t.all_passed() == false) &&
             (t.any_failed() == false) );
}

/*
tests_tree_all_passed_true_skipped_allowed
  Verifies all_passed is true on a forest with no failed/pending/error nodes -
  even when skipped nodes are present (skipped does not break all_passed).
  A pre-built forest with an EVALUATED (passed, non-pending) root is used so no
  pending conjunctive root interferes.
  Tests the following:
  - all_passed() == true with passed + skipped nodes and a non-pending root
  - any_failed() == false
  - count_skipped() == 1
*/
bool tests_tree_all_passed_true_skipped_allowed()
{
    DNaryTree<DBasicTest> f;
    f.emplace_root(make_status_test(0, DTestStatus::passed));
    f.append_child(f.root(), make_status_test(1, DTestStatus::passed));
    f.append_child(f.root(), make_status_test(2, DTestStatus::skipped));

    DTestTree<DBasicTest> t(std::vector<DTestKind>(), std::move(f));

    return ( (t.all_passed()    == true)   &&
             (t.any_failed()    == false)  &&
             (t.count_skipped() == 1) );
}

/*
tests_tree_failed_tree_all_passed_false_any_failed_true
  Verifies a forest containing a failed node fails all_passed (first
  condition) and trips any_failed.
  Tests the following:
  - all_passed() == false when a failed node is present
  - any_failed() == true when a failed node is present
*/
bool tests_tree_failed_tree_all_passed_false_any_failed_true()
{
    DTestTree<DBasicTest> t;
    t.add_root(make_status_test(1, DTestStatus::failed));

    return ( (t.all_passed() == false) &&
             (t.any_failed() == true) );
}

/*
tests_tree_error_tree_all_passed_false_any_failed_true
  Verifies an error node fails all_passed via its THIRD condition (failed and
  pending both zero, error non-zero) and trips any_failed via its SECOND
  operand.  A pre-built forest with an evaluated root removes the pending
  conjunctive root so the error node is the deciding factor.
  Tests the following:
  - all_passed() == false driven solely by the error count
  - any_failed() == true driven by the error count
  - count_by_status(error) == 1
*/
bool tests_tree_error_tree_all_passed_false_any_failed_true()
{
    DNaryTree<DBasicTest> f;
    f.emplace_root(make_status_test(0, DTestStatus::passed));   // non-pending
    f.append_child(f.root(), make_status_test(1, DTestStatus::error));

    DTestTree<DBasicTest> t(std::vector<DTestKind>(), std::move(f));

    return ( (t.all_passed() == false)  &&
             (t.any_failed() == true)   &&
             (t.count_by_status(DTestStatus::error) == 1) );
}

/*
tests_tree_any_failed_false_when_none
  Verifies any_failed is false when neither failed nor error nodes exist, for
  both a populated (passed-only) forest and the empty forest.
  Tests the following:
  - any_failed() == false on a passed-only pre-built forest
  - any_failed() == false on the empty tree
*/
bool tests_tree_any_failed_false_when_none()
{
    DNaryTree<DBasicTest> f;
    f.emplace_root(make_status_test(0, DTestStatus::passed));
    f.append_child(f.root(), make_status_test(1, DTestStatus::passed));

    DTestTree<DBasicTest> populated(std::vector<DTestKind>(), std::move(f));

    DTestTree<DBasicTest> empty;

    return ( (populated.any_failed() == false) &&
             (empty.any_failed()     == false) );
}

NS_END  // testing
NS_END  // djinterp
