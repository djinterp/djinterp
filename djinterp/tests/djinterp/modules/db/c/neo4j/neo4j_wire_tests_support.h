/*******************************************************************************
* djinterp [db]                                       neo4j_wire_tests_support.h
*
* A Neo4j server that is a script: what neo4j_wire_tests.h's tests connect the
* layer to.
*   The server is a connection in memory. A test says what it answers, before or
* between its calls, runs the layer over it, and then reads what the layer sent.
* Both sides are written as text, a message a time:
*     RUN 'RETURN $x' {x: 1} {db: 'movies'}
*     SUCCESS {fields: ['x'], t_first: 3}
*     RECORD [N(1, ['Person'], {name: 'Ada'}, '4:a:1')]
* A value is null, true, a number, a text in single quotes, bytes as #00FF, a
* list, a map, or a structure: its tag and its fields in brackets. A text may be
* repeated, 'ab'*1000. The encoder and the decoder are the harness's own, so a
* fault in the layer's cannot hide behind itself.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_wire_tests_support.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SERVER
    ----------
    1.  Types
         1.  dj_tests_neo4j_bytes
         2.  dj_tests_neo4j_server
    2.  Making one
    3.  What it says
    4.  What it heard
2.  HANDLES
    -------
    1.  Connecting
*/

#ifndef DJINTERP_TESTS_C_DB_NEO4J_WIRE_TESTS_SUPPORT_H
#define DJINTERP_TESTS_C_DB_NEO4J_WIRE_TESTS_SUPPORT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j.h"  // under test
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // dj_net_connection


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE SERVER
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_tests_neo4j_bytes
//   struct: bytes that grow as they are added to. All zero is empty.
struct dj_tests_neo4j_bytes
{
    unsigned char* data;
    size_t         size;
    size_t         capacity;
};

// 1.1.2
// dj_tests_neo4j_server
//   struct: the server, as a connection whose reads are what it says and whose
// writes are what it hears. `chunk`, `limit` and `ending` are the test's to
// set.
struct dj_tests_neo4j_server
{
    struct dj_net_connection    base;      // the connection; must stay first
    struct dj_tests_neo4j_bytes says;      // its side, in order
    size_t                      says_at;   // the next byte of it
    struct dj_tests_neo4j_bytes heard;     // the layer's
    size_t                      heard_at;  // the next byte of it to look at
    size_t                      chunk;     // the most bytes a read gives; 0:
                                           // any
    size_t                      limit;     // the bytes it takes before it is
                                           // gone; 0: any number
    enum dj_net_error           ending;    // what a read past its side reports;
                                           // D_NET_OK: the stream's end
    bool                        open;      // until closed
    char*                       text;      // what _heard gave last
};

// 1.2    Making one
//------------------------------------------------------------------------------
// making one - an open server that has nothing to say, whose stream ends there;
// and freeing what it holds, whether or not it was closed
void
d_tests_neo4j_server_init(
    struct dj_tests_neo4j_server* _server
);

void
d_tests_neo4j_server_free(
    struct dj_tests_neo4j_server* _server
);

// 1.3    What it says
//------------------------------------------------------------------------------
/**
 * @brief Adds messages to what the server says.
 *
 * @param[in,out] _server    the server.
 * @param[in]     _messages  the messages, one a line; a message ends at the
 *                           line's end or the text's.
 *
 * A text that is no message ends the program: it is the test's mistake.
 */
void
d_tests_neo4j_say(
    struct dj_tests_neo4j_server* _server,
    const char*                   _messages
);

// adds bytes as they are, written as pairs of hexadecimal digits, spaces
// allowed between them; and the same as one message, in chunks of a size
void
d_tests_neo4j_say_bytes(
    struct dj_tests_neo4j_server* _server,
    const char*                   _digits
);

void
d_tests_neo4j_say_message(
    struct dj_tests_neo4j_server* _server,
    const char*                   _digits,
    size_t                        _chunk
);

/**
 * @brief Adds a text to a longer one, for a test that builds what is said.
 *
 * @param[in,out] _whole  the longer one: all zero at first, and freed by
 *                        d_tests_neo4j_bytes_free.
 * @param[in]     _part   the text.
 * @param[in]     _times  how often.
 * @return the whole so far, NUL-terminated, until more is added or it is freed.
 */
const char*
d_tests_neo4j_add(
    struct dj_tests_neo4j_bytes* _whole,
    const char*                  _part,
    size_t                       _times
);

// frees bytes, which are empty after, and may be added to anew
void
d_tests_neo4j_bytes_free(
    struct dj_tests_neo4j_bytes* _bytes
);

// 1.4    What it heard
//------------------------------------------------------------------------------
/**
 * @brief Takes the next message the layer sent.
 *
 * @param[in,out] _server  the server.
 * @return the message as text, until the next call; "" where there is none, and
 *         a text in angle brackets that says what is wrong with one that is no
 *         message.
 */
const char*
d_tests_neo4j_heard(
    struct dj_tests_neo4j_server* _server
);

// takes the next messages the layer sent and compares them with the text, one a
// line; false, the first that differs noted on the test, where one does
bool
d_tests_neo4j_hears(
    struct dj_tests_neo4j_server* _server,
    const char*                   _messages
);

// takes the next bytes the layer sent, as pairs of hexadecimal digits with a
// space between, until the next call; fewer where there are fewer
const char*
d_tests_neo4j_heard_bytes(
    struct dj_tests_neo4j_server* _server,
    size_t                        _count
);


//==============================================================================
// 2.  HANDLES
//==============================================================================

// 2.1    Connecting
//------------------------------------------------------------------------------
/**
 * @brief Has the server agree on a version of Bolt and accept a sign-in, and
 *        connects the layer to it.
 *
 * @param[out] _server    the server, made anew; what the layer said until then
 *                        is taken already.
 * @param[in]  _bolt      the version, MAJOR*100 + MINOR.
 * @param[in]  _settings  settings for the handle; may be `NULL`.
 * @param[in]  _count     how many.
 * @return the handle, signed in as "ada"; `NULL` where the layer refused, noted
 *         on the test.
 */
struct dj_neo4j*
d_tests_neo4j_open(
    struct dj_tests_neo4j_server*  _server,
    unsigned                       _bolt,
    const struct dj_neo4j_setting* _settings,
    size_t                         _count
);

// says what a server says while a connection is made: the version, HELLO's
// answer, and, from Bolt 5.1 on, LOGON's
void
d_tests_neo4j_say_welcome(
    struct dj_tests_neo4j_server* _server,
    unsigned                      _bolt
);

// closes a handle and frees its server; false, noted, where the layer sent
// something no test asked for, or left something the server said unread
bool
d_tests_neo4j_done(
    struct dj_neo4j*              _db,
    struct dj_tests_neo4j_server* _server
);

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_DB_NEO4J_WIRE_TESTS_SUPPORT_H
