/*******************************************************************************
* djinterp [sync]                                       datomic_tests_spinlock.c
*
*   threadsafe_common.h's spinlock, over datomic.h's uint32 row: its layout,
* four bytes at every level, and its lock, try and unlock, from a static
* initializer and from d_spinlock_init.
*
*
* requires:  C17
* path:      /tests/djinterp/c/sync/datomic_tests_spinlock.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#include "datomic_tests.h"  // the entry points, d_test_suite_*

// std
#include <stddef.h>  // offsetof
// djinterp
#include "../../../../inc/djinterp/c/sync/threadsafe_common.h"  // dj_spinlock_t


// d_internal_tests_datomic_spinlock_place
//   struct: a spinlock after one byte, so its offset is its alignment.
struct d_internal_tests_datomic_spinlock_place
{
    char          before;  // one byte ahead of it
    dj_spinlock_t lock;    // the lock, at its alignment
};

/*
d_tests_datomic_spinlock_layout
  Tests the spinlock's layout.
  Tests the following:
  - it is four bytes, aligned to four, whichever backend holds it: the same
    as a C99 unit's, a C11 unit's and a C++ unit's, so a struct holding one
    has one layout in each (an atomic_flag made it one byte on C11)
*/
bool d_tests_datomic_spinlock_layout(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_test(_suite, "datomic_spinlock_layout");

    result = true;

    result = D_TEST_CHECK_MSG(_suite,
                              "spinlock_is_four_bytes",
                              sizeof(dj_spinlock_t) == 4u,
                              "A spinlock should be four bytes") && result;
    result = D_TEST_CHECK_MSG(_suite,
                              "spinlock_is_aligned_to_four",
                              offsetof(struct
                                       d_internal_tests_datomic_spinlock_place,
                                       lock) == 4u,
                              "A spinlock should be aligned to four") && result;

    return result;
}

/*
d_tests_datomic_spinlock_locks
  Tests taking and giving back the spinlock.
  Tests the following:
  - one from D_SPINLOCK_INIT is free: try takes it, and a second try is busy
  - unlock frees it: try takes it again
  - lock takes a free one; d_spinlock_init frees a held one
*/
bool d_tests_datomic_spinlock_locks(
    struct dj_test_suite* _suite
)
{
    bool          result;
    dj_spinlock_t lock = D_SPINLOCK_INIT;

    d_test_suite_test(_suite, "datomic_spinlock_locks");

    result = true;

    // free from the initializer, then held
    result = D_TEST_CHECK_MSG(_suite,
                              "try_takes_a_free_lock",
                              d_spinlock_trylock(&lock) == D_MUTEX_SUCCESS,
                              "A free lock should be taken") && result;
    result = D_TEST_CHECK_MSG(_suite,
                              "try_finds_a_held_lock_busy",
                              d_spinlock_trylock(&lock) == D_MUTEX_BUSY,
                              "A held lock should be busy") && result;

    // unlock frees it
    d_spinlock_unlock(&lock);
    result = D_TEST_CHECK_MSG(_suite,
                              "unlock_frees_it",
                              d_spinlock_trylock(&lock) == D_MUTEX_SUCCESS,
                              "An unlocked lock should be taken") && result;

    // lock takes a free one; init frees a held one
    d_spinlock_unlock(&lock);
    d_spinlock_lock(&lock);
    result = D_TEST_CHECK_MSG(_suite,
                              "lock_takes_it",
                              d_spinlock_trylock(&lock) == D_MUTEX_BUSY,
                              "A locked lock should be busy") && result;
    d_spinlock_init(&lock);
    result = D_TEST_CHECK_MSG(_suite,
                              "init_frees_it",
                              d_spinlock_trylock(&lock) == D_MUTEX_SUCCESS,
                              "An initialized lock should be taken") && result;
    d_spinlock_unlock(&lock);

    return result;
}

/*
d_tests_datomic_spinlock_all
  Runs the spinlock's tests.
  Tests the following:
  - layout, locks
*/
bool d_tests_datomic_spinlock_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "datomic_spinlock_all");

    result = true;

    result = d_tests_datomic_spinlock_layout(_suite) && result;
    result = d_tests_datomic_spinlock_locks(_suite) && result;

    return result;
}
