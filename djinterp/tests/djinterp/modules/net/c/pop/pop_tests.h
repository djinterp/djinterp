/*******************************************************************************
* djinterp [net]                                                     pop_tests.h
*
* Tests of the POP3 kernel where it meets net.h: the send
* helpers, the reader over a connection, and the errors a connection's
* become here; and of its grammar, which needs no connection.
*   The connections are net_memory.h's - a memory stream playing a scripted
* peer, a pipe joining a client and a server in one thread - and a script
* of this suite's own, whose reads report bytes and an error together, as
* net.h allows a backend to. Each test returns true when every assertion
* held.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/pop/pop_tests.h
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
         1.  dj_tests_pop_case
         2.  dj_tests_pop_step
         3.  dj_tests_pop_script
         4.  dj_tests_pop_capture
    2.  Helpers
2.  TESTS
    -----
    1.  Errors and sending
    2.  Reading
    3.  The grammar
    4.  The section
*/

#ifndef DJINTERP_NET_POP_POP_TESTS_H
#define DJINTERP_NET_POP_POP_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/net_memory.h"  // pipes,
                                                                      // memory streams
#include "../../../../../../inc/djinterp/modules/net/c/pop/pop.h"  // the kernel
#include "../net_tests_assert.h"  // asserts
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SUPPORT
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_tests_pop_case
//   struct: a named test, as the section's table lists it.
struct dj_tests_pop_case
{
    const char* name;
    bool        (*run)(struct dj_test_suite* _suite);
};

// 1.1.2
// dj_tests_pop_step
//   struct: what one step of a script delivers: `bytes`, a C string that may
// be empty, and `error`, reported with the last of them, or alone when there
// are none.
struct dj_tests_pop_step
{
    const char*      bytes;
    enum dj_net_error error;
};

// 1.1.3
// dj_tests_pop_script
//   struct: a connection whose reads follow `steps` in order. A read that
// takes part of a step's bytes reports nothing; the read that takes the last
// of them reports the step's error. Past the last step, a read is the end of
// the stream. Writes are refused as CLOSED. `reads` counts the reads that
// reached the script.
struct dj_tests_pop_script
{
    struct dj_net_connection        base;    // must stay first
    const struct dj_tests_pop_step* steps;   // the reads, in order
    size_t                          count;   // how many
    size_t                          at;      // the step being read
    size_t                          offset;  // bytes of it already read
    size_t                          reads;   // reads made
};

// 1.1.4
// dj_tests_pop_capture
//   struct: a sink's storage, which takes what fits and refuses the rest.
struct dj_tests_pop_capture
{
    char   data[1024];
    size_t length;
};

// 1.2    Helpers
//------------------------------------------------------------------------------
// scripts - init opens a script over `_count` steps, which it borrows
/**
 * @brief Sets a script at its first step, with no reads made.
 *
 * @param[out] _script  the script.
 * @param[in]  _steps   the steps.
 * @param[in]  _count   how many.
 */
void
d_tests_pop_script_init(
    struct dj_tests_pop_script*     _script,
    const struct dj_tests_pop_step* _steps,
    size_t                          _count
);

// lines - a command with one argument, or none for a NULL `_argument`, and
// a status line without a response code; each borrows its C strings
/**
 * @brief A command line of a command and an argument; its keyword left for the
 *        formatter to write.
 *
 * @param[in] _command   the command.
 * @param[in] _argument  the argument; NULL for none.
 * @return the line.
 */
struct dj_pop_command_line
d_tests_pop_command(
    enum dj_pop_command _command,
    const char*         _argument
);

/**
 * @brief A response of an indicator and text, with no response code.
 *
 * @param[in] _indicator  the indicator.
 * @param[in] _text       the text.
 * @return the response.
 */
struct dj_pop_response
d_tests_pop_response(
    enum dj_pop_indicator _indicator,
    const char*           _text
);

// sinks and texts - capture_sink wraps a capture, which capture_is compares
// with a C string; connection_sink writes all it is given to a connection,
// and takes nothing when the connection fails; text_is compares a span with
// a C string
/**
 * @brief A sink that writes into a capture.
 *
 * @param[in,out] _capture  the capture.
 * @return the sink.
 */
struct dj_pack_sink
d_tests_pop_capture_sink(
    struct dj_tests_pop_capture* _capture
);

/**
 * @brief Whether a capture holds exactly the octets of a string.
 *
 * @param[in] _capture  the capture.
 * @param[in] _text     the string.
 * @return true if so; false otherwise.
 */
bool
d_tests_pop_capture_is(
    const struct dj_tests_pop_capture* _capture,
    const char*                        _text
);

/**
 * @brief A sink that writes to a connection.
 *
 * @param[in,out] _connection  the connection.
 * @return the sink.
 */
struct dj_pack_sink
d_tests_pop_connection_sink(
    struct dj_net_connection* _connection
);

/**
 * @brief Whether a span holds exactly the octets of a string.
 *
 * @param[in] _text      the span.
 * @param[in] _expected  the string.
 * @return true if so; false otherwise.
 */
bool
d_tests_pop_text_is(
    struct dj_pack_text _text,
    const char*         _expected
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Errors and sending
//------------------------------------------------------------------------------
bool
d_tests_pop_from_net(
    struct dj_test_suite* _suite
);

bool
d_tests_pop_send(
    struct dj_test_suite* _suite
);

bool
d_tests_pop_send_failures(
    struct dj_test_suite* _suite
);

// 2.2    Reading
//------------------------------------------------------------------------------
bool
d_tests_pop_read_pieces(
    struct dj_test_suite* _suite
);

bool
d_tests_pop_read_body(
    struct dj_test_suite* _suite
);

bool
d_tests_pop_read_strict(
    struct dj_test_suite* _suite
);

bool
d_tests_pop_read_stalls(
    struct dj_test_suite* _suite
);

bool
d_tests_pop_read_failures(
    struct dj_test_suite* _suite
);

bool
d_tests_pop_read_refusals(
    struct dj_test_suite* _suite
);

bool
d_tests_pop_session(
    struct dj_test_suite* _suite
);

// 2.3    The grammar
//------------------------------------------------------------------------------
bool
d_tests_pop_kernel_commands(
    struct dj_test_suite* _suite
);

bool
d_tests_pop_kernel_states(
    struct dj_test_suite* _suite
);

bool
d_tests_pop_kernel_replies(
    struct dj_test_suite* _suite
);

bool
d_tests_pop_kernel_listings(
    struct dj_test_suite* _suite
);

bool
d_tests_pop_kernel_stuffing(
    struct dj_test_suite* _suite
);

bool
d_tests_pop_kernel_apop(
    struct dj_test_suite* _suite
);

// 2.4    The section
//------------------------------------------------------------------------------
bool
d_tests_pop(
    struct dj_test_suite* _suite
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_POP_POP_TESTS_H
