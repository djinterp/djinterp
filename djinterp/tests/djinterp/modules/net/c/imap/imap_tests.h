/*******************************************************************************
* djinterp [net]                                                    imap_tests.h
*
* Tests of the IMAP kernel: its vocabulary, its writers and
* parsers, and both sides of a session run through them.
*   imap.h does no I/O: it names, writes and parses what an IMAP client and
* server exchange. These tests hold it to its header's contracts and to the
* grammar and examples of RFC 9051 and RFC 3501 - every name and lookup, the
* octets each writer produces, the fields each parser fills and the input it
* refuses - and run a scripted session whose client lines the writers build
* and whose server lines the parsers read, over a memory stream that delivers
* them a few octets at a time. Each test returns true when every assertion
* held.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/imap/imap_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.18
*                                                            revised: 2026.12.21
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  SUPPORT
    -------
    1.  Types
         1.  dj_tests_imap_case
         2.  dj_tests_imap_capture
    2.  Helpers
2.  TESTS
    -----
    1.  Vocabulary
    2.  Tags and options
    3.  Strings and mailbox names
    4.  Response data
    5.  Sequence sets and dates
    6.  Responses and the lexer
    7.  A session
    8.  The section
*/

#ifndef DJINTERP_NET_IMAP_IMAP_TESTS_H
#define DJINTERP_NET_IMAP_IMAP_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../../inc/djinterp/c/util/sink_common.h"         // sinks,
                                                                       // spans
#include "../../../../../../inc/djinterp/modules/net/c/imap/imap.h"  // the kernel
#include "../net_tests_assert.h"  // asserts
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SUPPORT
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_tests_imap_case
//   struct: a named test, as the section's table lists it.
struct dj_tests_imap_case
{
    const char* name;
    bool        (*run)(struct dj_test_suite* _suite);
};

// 1.1.2
// dj_tests_imap_capture
//   struct: a sink's storage. It keeps the first `limit` octets it is given,
// `limit` being at most the size of `data`, and refuses every octet after
// them, so that a writer can be stopped at any octet of its output.
struct dj_tests_imap_capture
{
    char   data[1024];
    size_t length;  // octets kept
    size_t limit;   // octets it will keep
};

// 1.2    Helpers
//------------------------------------------------------------------------------
// captures - init empties a capture and sets its limit, held to the size of
// `data`; capture_sink writes into one; capture_is compares what it holds
// with a C string, octet for octet
/**
 * @brief Empties a capture and sets its limit, held to the size of its storage.
 *
 * @param[out] _capture  the capture.
 * @param[in]  _limit    the most it holds.
 */
void
d_tests_imap_capture_init(
    struct dj_tests_imap_capture* _capture,
    size_t                        _limit
);

/**
 * @brief A sink that writes into a capture.
 *
 * @param[in,out] _capture  the capture.
 * @return the sink.
 */
struct dj_pack_sink
d_tests_imap_capture_sink(
    struct dj_tests_imap_capture* _capture
);

/**
 * @brief Whether a capture holds exactly the octets of a string.
 *
 * @param[in] _capture  the capture.
 * @param[in] _text     the string.
 * @return true if so; false otherwise.
 */
bool
d_tests_imap_capture_is(
    const struct dj_tests_imap_capture* _capture,
    const char*                         _text
);

// spans - span_is compares a span with a C string; a span without data, or
// a NULL string, is empty
/**
 * @brief Whether a span holds exactly the octets of a string; a span without
 *        data, and a NULL string, are both empty.
 *
 * @param[in] _span  the span.
 * @param[in] _text  the string.
 * @return true if so; false otherwise.
 */
bool
d_tests_imap_span_is(
    struct dj_pack_text _span,
    const char*         _text
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Vocabulary
//------------------------------------------------------------------------------
bool
d_tests_imap_errors(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_names(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_command_states(
    struct dj_test_suite* _suite
);

// 2.2    Tags and options
//------------------------------------------------------------------------------
bool
d_tests_imap_tags(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_options(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_auth_select(
    struct dj_test_suite* _suite
);

// 2.3    Strings and mailbox names
//------------------------------------------------------------------------------
bool
d_tests_imap_astring(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_quoted(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_literal(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_mutf7(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_mailbox(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_sink_refusals(
    struct dj_test_suite* _suite
);

// 2.4    Response data
//------------------------------------------------------------------------------
bool
d_tests_imap_capabilities(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_flags(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_mailbox_attributes(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_status(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_search(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_list(
    struct dj_test_suite* _suite
);

// 2.5    Sequence sets and dates
//------------------------------------------------------------------------------
bool
d_tests_imap_seqset(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_dates(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_date_parsing(
    struct dj_test_suite* _suite
);

// 2.6    Responses and the lexer
//------------------------------------------------------------------------------
bool
d_tests_imap_responses(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_response_refusals(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_lexer(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_lexer_incomplete(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_decode(
    struct dj_test_suite* _suite
);

// 2.7    A session
//------------------------------------------------------------------------------
bool
d_tests_imap_session_client(
    struct dj_test_suite* _suite
);

bool
d_tests_imap_session_stream(
    struct dj_test_suite* _suite
);

// 2.8    The section
//------------------------------------------------------------------------------
bool
d_tests_imap(
    struct dj_test_suite* _suite
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_IMAP_IMAP_TESTS_H
