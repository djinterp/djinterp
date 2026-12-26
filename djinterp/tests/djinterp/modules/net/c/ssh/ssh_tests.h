/*******************************************************************************
* djinterp [net]                                                     ssh_tests.h
*
* Tests of SSH channels, of a channel as a net.h connection, and of the
* known_hosts files a host's key is judged by.
*   Each channel test runs a real session - options, connect, authenticate - over
* the toy SSH engine of net_tests_ssh_toy.h, which needs no SSH library and
* no server: a channel reads what the test scripted and keeps what it is
* sent, and each engine failure is placed exactly where a test asks for it.
* The channel tests hold the engine to its promises and check what a failed
* channel keeps; the view tests reach the channel only through its base, as
* code written for a socket would. Each test returns true when every
* assertion held.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/ssh/ssh_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.13
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUPPORT
    -------
    1.  Types
         1.  dj_tests_ssh_case
         2.  dj_tests_ssh_fixture
    2.  Helpers
2.  TESTS
    -----
    1.  Channels
    2.  Channels as connections
    3.  Known hosts
    4.  The sections
*/

#ifndef DJINTERP_NET_SSH_SSH_TESTS_H
#define DJINTERP_NET_SSH_SSH_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // dj_net_connection
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_channel.h"  // dj_ssh_channel
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_session.h"  // dj_ssh_session
#include "../net_tests_assert.h"  // asserts
#include "../net_tests_ssh_toy.h"  // the toy engine
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SUPPORT
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_tests_ssh_case
//   struct: a named test, as the section's table lists it.
struct dj_tests_ssh_case
{
    const char* name;
    bool        (*run)(struct dj_test_suite* _suite);
};

// 1.1.2
// dj_tests_ssh_fixture
//   struct: an authenticated session over a toy, and one channel of it
// running a command. It must not move once opened: the session's engine
// handle is the toy, and the channel's base points into the channel.
struct dj_tests_ssh_fixture
{
    struct dj_tests_ssh_toy toy;
    struct dj_ssh_session   session;
    struct dj_ssh_channel   channel;
};

// 1.2    Helpers
//------------------------------------------------------------------------------
// the fixture - open connects the session and opens the channel, false if
// either failed; close frees the channel and ends the session, whatever
// state either is in; toy is the toy channel behind the fixture's channel;
// is says whether a result moved `_count` bytes and reported `_error`
/**
 * @brief Opens a session and a channel over the toy engine.
 *
 * @param[out] _fixture  the fixture; zeroed first, so closing it is safe
 *                       however far opening got.
 * @return true when open; false otherwise.
 */
bool
d_tests_ssh_fixture_open(
    struct dj_tests_ssh_fixture* _fixture
);

/**
 * @brief Closes the channel, then the session.
 *
 * @param[in,out] _fixture  the fixture.
 */
void
d_tests_ssh_fixture_close(
    struct dj_tests_ssh_fixture* _fixture
);

/**
 * @brief The toy channel behind a fixture's channel.
 *
 * @param[in,out] _fixture  the fixture.
 * @return the toy channel.
 */
struct dj_tests_ssh_toy_channel*
d_tests_ssh_fixture_toy(
    struct dj_tests_ssh_fixture* _fixture
);

/**
 * @brief Whether a result moved a count of bytes and reported an error.
 *
 * @param[in] _result  the result.
 * @param[in] _count   the count expected.
 * @param[in] _error   the error expected.
 * @return true if so; false otherwise.
 */
bool
d_tests_ssh_is(
    struct dj_net_io_result _result,
    size_t                  _count,
    enum dj_net_error       _error
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Channels
//------------------------------------------------------------------------------
bool
d_tests_ssh_read_promise(
    struct dj_test_suite* _suite
);

bool
d_tests_ssh_failure_kept(
    struct dj_test_suite* _suite
);

bool
d_tests_ssh_failure_mild(
    struct dj_test_suite* _suite
);

bool
d_tests_ssh_read_arguments(
    struct dj_test_suite* _suite
);

// 2.2    Channels as connections
//------------------------------------------------------------------------------
bool
d_tests_ssh_view_transfers(
    struct dj_test_suite* _suite
);

bool
d_tests_ssh_view_ends(
    struct dj_test_suite* _suite
);

bool
d_tests_ssh_view_closing(
    struct dj_test_suite* _suite
);

bool
d_tests_ssh_view_failures(
    struct dj_test_suite* _suite
);

bool
d_tests_ssh_view_elsewhere(
    struct dj_test_suite* _suite
);

bool
d_tests_ssh_view_unopened(
    struct dj_test_suite* _suite
);

// 2.3    Known hosts
//------------------------------------------------------------------------------
bool
d_tests_ssh_known_hosts_names(
    struct dj_test_suite* _suite
);

bool
d_tests_ssh_known_hosts_verdicts(
    struct dj_test_suite* _suite
);

bool
d_tests_ssh_known_hosts_refusals(
    struct dj_test_suite* _suite
);

bool
d_tests_ssh_known_hosts_added(
    struct dj_test_suite* _suite
);

// 2.4    The sections
//------------------------------------------------------------------------------
// the suite's own, which needs no server, and c_net_ssh_live_tests', against
// the one the environment names (ssh_tests_live.c)
bool
d_tests_ssh(
    struct dj_test_suite* _suite
);

bool
d_tests_ssh_live_section(
    struct dj_test_suite* _suite
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_SSH_SSH_TESTS_H
