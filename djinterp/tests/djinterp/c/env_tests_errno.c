/*******************************************************************************
* djinterp [core]                                              env_tests_errno.c
*
* Unit tests for env's names for errno's reasons, env_errno.h.
*   They are tried twice in this one unit: as this system's C library has them,
* and then as if it had only the three that ISO C names, the header read again
* with every other name gone. What a small C library would meet is so tested on
* every system.
*
*
* requires:  C17
* path:      /tests/djinterp/c/env_tests_errno.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "./env_tests.h"  // the declarations, DTest's C face
#include "../../../inc/djinterp/env/c/env_errno.h"  // the names under test


// D_INTERNAL_TESTS_ERRNO_NAMES
//   x-macro: the first names of the reasons, each a row X(name).
#define D_INTERNAL_TESTS_ERRNO_NAMES(X)                                        \
    X(EINVAL)                                                                  \
    X(EFAULT)                                                                  \
    X(ENOMEM)                                                                  \
    X(EOVERFLOW)                                                               \
    X(EILSEQ)                                                                  \
    X(ENOSYS)                                                                  \
    X(ENOTSUP)                                                                 \
    X(EINTR)                                                                   \
    X(EAGAIN)                                                                  \
    X(EBUSY)                                                                   \
    X(ETIMEDOUT)                                                               \
    X(EBADF)                                                                   \
    X(ENOENT)                                                                  \
    X(EEXIST)                                                                  \
    X(ENOTDIR)                                                                 \
    X(EISDIR)                                                                  \
    X(ENOTEMPTY)                                                               \
    X(ENAMETOOLONG)                                                            \
    X(ELOOP)                                                                   \
    X(EMLINK)                                                                  \
    X(EXDEV)                                                                   \
    X(EACCES)                                                                  \
    X(EPERM)                                                                   \
    X(EROFS)                                                                   \
    X(EIO)                                                                     \
    X(EFBIG)                                                                   \
    X(ENOSPC)                                                                  \
    X(EDQUOT)                                                                  \
    X(ESPIPE)                                                                  \
    X(EPIPE)                                                                   \
    X(ENOLCK)                                                                  \
    X(EMFILE)                                                                  \
    X(ENFILE)                                                                  \
    X(EADDRINUSE)                                                              \
    X(EADDRNOTAVAIL)                                                           \
    X(EAFNOSUPPORT)                                                            \
    X(ENETDOWN)                                                                \
    X(ENETUNREACH)                                                             \
    X(EHOSTUNREACH)                                                            \
    X(ECONNREFUSED)                                                            \
    X(ECONNRESET)                                                              \
    X(ECONNABORTED)                                                            \
    X(EINPROGRESS)                                                             \
    X(ENOBUFS)

// D_INTERNAL_TESTS_ERRNO_ROW
//   macro: a table's row for a name.
#define D_INTERNAL_TESTS_ERRNO_ROW(_name) { #_name, _name },

// dj_internal_tests_errno_row
//   struct: a name and the number it has.
struct dj_internal_tests_errno_row
{
    const char* name;
    int         number;
};

// dj_internal_tests_errno_here
//   constant: the names as this system's C library has them, a fallback for
// each it lacks.
static const struct dj_internal_tests_errno_row
dj_internal_tests_errno_here[] =
{
    D_INTERNAL_TESTS_ERRNO_NAMES(D_INTERNAL_TESTS_ERRNO_ROW)
};

// dj_internal_tests_errno_here_second
//   constant: the two second names' numbers, in the header's order.
static const int dj_internal_tests_errno_here_second[] =
{
    EWOULDBLOCK,
    EOPNOTSUPP
};

// the same header again, over a C library that has the three of ISO C alone:
// EILSEQ stays, and EDOM and ERANGE, which the header leaves to it
#undef EINVAL
#undef EFAULT
#undef ENOMEM
#undef EOVERFLOW
#undef ENOSYS
#undef ENOTSUP
#undef EINTR
#undef EAGAIN
#undef EBUSY
#undef ETIMEDOUT
#undef EBADF
#undef ENOENT
#undef EEXIST
#undef ENOTDIR
#undef EISDIR
#undef ENOTEMPTY
#undef ENAMETOOLONG
#undef ELOOP
#undef EMLINK
#undef EXDEV
#undef EACCES
#undef EPERM
#undef EROFS
#undef EIO
#undef EFBIG
#undef ENOSPC
#undef EDQUOT
#undef ESPIPE
#undef EPIPE
#undef ENOLCK
#undef EMFILE
#undef ENFILE
#undef EADDRINUSE
#undef EADDRNOTAVAIL
#undef EAFNOSUPPORT
#undef ENETDOWN
#undef ENETUNREACH
#undef EHOSTUNREACH
#undef ECONNREFUSED
#undef ECONNRESET
#undef ECONNABORTED
#undef EINPROGRESS
#undef ENOBUFS
#undef EWOULDBLOCK
#undef EOPNOTSUPP
#undef DJINTERP_ENV_C_ENV_ERRNO_H
#include "../../../inc/djinterp/env/c/env_errno.h"  // each fallback

// dj_internal_tests_errno_bare
//   constant: the names where the C library lacks them.
static const struct dj_internal_tests_errno_row
dj_internal_tests_errno_bare[] =
{
    D_INTERNAL_TESTS_ERRNO_NAMES(D_INTERNAL_TESTS_ERRNO_ROW)
};

// D_INTERNAL_TESTS_ERRNO_COUNT
//   constant: how many first names there are.
#define D_INTERNAL_TESTS_ERRNO_COUNT                                           \
    (sizeof(dj_internal_tests_errno_here) /                                    \
     sizeof(dj_internal_tests_errno_here[0]))

/**
 * @brief Checks that a table's numbers are errors, each another one.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _rows   the table, D_INTERNAL_TESTS_ERRNO_COUNT rows.
 * @return whether every check passed.
 *
 * EDOM and ERANGE are ISO C's own, and none of these. A failed check names the
 * two reasons that share a number.
 */
static
bool
d_internal_tests_errno_apart(
    struct dj_test_suite*                     _suite,
    const struct dj_internal_tests_errno_row* _rows
)
{
    bool passed = true;

    // each against ISO C's two, and against each after it
    for (size_t at = 0; at < D_INTERNAL_TESTS_ERRNO_COUNT; ++at)
    {
        passed = D_TEST_CHECK_MSG(_suite,
                                  _rows[at].name,
                                  (_rows[at].number > 0)      &&
                                  (_rows[at].number != EDOM)  &&
                                  (_rows[at].number != ERANGE),
                                  "a positive number, and not ISO C's own") &&
                 passed;

        for (size_t other = at + 1; other < D_INTERNAL_TESTS_ERRNO_COUNT;
             ++other)
        {
            passed = D_TEST_CHECK_MSG(_suite,
                                      _rows[at].name,
                                      _rows[at].number != _rows[other].number,
                                      _rows[other].name) &&
                     passed;
        }
    }

    return passed;
}

/*
d_tests_env_errno_here
  The names as this system has them.
  Tests the following:
  - each is a positive number, and neither EDOM nor ERANGE
  - no two are one number
  - each second name is a positive number
*/
bool
d_tests_env_errno_here(
    struct dj_test_suite* _suite
)
{
    // no suite, nothing to count against
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "env_errno_here");

    bool passed = d_internal_tests_errno_apart(_suite,
                                               dj_internal_tests_errno_here);

    passed = D_TEST_CHECK_MSG(_suite,
                              "EWOULDBLOCK",
                              dj_internal_tests_errno_here_second[0] > 0,
                              "a positive number") &&
             passed;
    passed = D_TEST_CHECK_MSG(_suite,
                              "EOPNOTSUPP",
                              dj_internal_tests_errno_here_second[1] > 0,
                              "a positive number") &&
             passed;

    return passed;
}

/*
d_tests_env_errno_bare
  The names over a C library that has only ISO C's three.
  Tests the following:
  - each is a positive number, and neither EDOM nor ERANGE
  - no two are one number
  - each but EILSEQ is past every C library's, and within the smallest int
  - a second name is its first
*/
bool
d_tests_env_errno_bare(
    struct dj_test_suite* _suite
)
{
    // no suite, nothing to count against
    if (!_suite)
    {
        return false;
    }

    d_test_suite_test(_suite,
                      "env_errno_bare");

    bool passed = d_internal_tests_errno_apart(_suite,
                                               dj_internal_tests_errno_bare);

    // EILSEQ is the C library's own, whatever that is
    for (size_t at = 0; at < D_INTERNAL_TESTS_ERRNO_COUNT; ++at)
    {
        const int number = dj_internal_tests_errno_bare[at].number;

        passed = D_TEST_CHECK_MSG(_suite,
                                  dj_internal_tests_errno_bare[at].name,
                                  (number == EILSEQ) ||
                                  ( (number > 30000) &&
                                    (number <= 32767) ),
                                  "past every C library's, within an int") &&
                 passed;
    }

    passed = D_TEST_CHECK_MSG(_suite,
                              "EWOULDBLOCK",
                              EWOULDBLOCK == EAGAIN,
                              "is EAGAIN") &&
             passed;
    passed = D_TEST_CHECK_MSG(_suite,
                              "EOPNOTSUPP",
                              EOPNOTSUPP == ENOTSUP,
                              "is ENOTSUP") &&
             passed;

    return passed;
}

/*
d_tests_env_errno_all
  Runs env_errno.h's tests.
*/
bool
d_tests_env_errno_all(
    struct dj_test_suite* _suite
)
{
    bool passed = d_tests_env_errno_here(_suite);

    passed = d_tests_env_errno_bare(_suite) && passed;

    return passed;
}
