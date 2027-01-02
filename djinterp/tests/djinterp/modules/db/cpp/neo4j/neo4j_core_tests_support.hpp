/*******************************************************************************
* djinterp [db]                                     neo4j_core_tests_support.hpp
*
* What the suites of core/db's Neo4j connection and table share: a connection to
* a server that is a script, and checks of what core/db returns.
*   The server is neo4j_wire_tests_support.h's, in memory, and speaks Bolt 5.8.
* What it says and what it hears are text, a message a line, so that a test
* shows an exchange whole.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/db/cpp/neo4j/neo4j_core_tests_support.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TESTS_DB_NEO4J_CORE_TESTS_SUPPORT_HPP
#define DJINTERP_TESTS_DB_NEO4J_CORE_TESTS_SUPPORT_HPP 1

// std
#include <string>   // std::string
#include <variant>  // std::get_if, std::holds_alternative
// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../../inc/djinterp/modules/db/cpp/neo4j/neo4j.hpp"  // under test
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_EXPECT
#include "../../c/neo4j/neo4j_wire_tests_support.h"  // the scripted server


NS_DJINTERP
NS_TESTING

// D_TESTS_NEO4J_DONE
//   constant: what a server says of a statement that returns nothing.
#define D_TESTS_NEO4J_DONE "SUCCESS {fields: []}\nSUCCESS {}\n"

// D_TESTS_NEO4J_ONE
//   macro: what a server says of a statement that returns one value.
#define D_TESTS_NEO4J_ONE(_value)                                              \
    "SUCCESS {fields: ['a']}\nRECORD [" _value "]\nSUCCESS {}\n"

// D_TESTS_NEO4J_REFUSED
//   constant: what a server says of a statement it refuses, and to the RESET
// that follows.
#define D_TESTS_NEO4J_REFUSED                                                  \
    "FAILURE {neo4j_code: 'Neo.ClientError.Security.Forbidden', "              \
    "message: 'not for you'}\nIGNORED\nSUCCESS {}\n"

// D_TESTS_NEO4J_TEXT
//   macro: checks that a std::string is a text, and notes where the two part.
#define D_TESTS_NEO4J_TEXT(_actual, _expected)                                 \
    D_TEST_EXPECT_TEXT(::d_test_text_cstr(std::string(_actual).c_str()),       \
                       ::d_test_text_cstr(_expected))

// DNeo4jScript
//   class: a connection of core/db's to a server that is a script
// (neo4j_wire_tests_support.h). say() gives the server's next answers, a
// message a line; sent() returns what the connection has sent since it was last
// asked, a message a line; and hello() what it sent to connect.
class DNeo4jScript
{
public:
    explicit
    DNeo4jScript(
        const db::neo4j::DNeo4jConnectConfig& _config =
            db::neo4j::DNeo4jConnectConfig()
    )
        : m_connection(_config)
    {
        ::d_tests_neo4j_server_init(&m_server);
        ::d_tests_neo4j_say_welcome(&m_server,
                                    508u);

        const db::DResult<void> adopted = m_connection.adopt(&m_server.base,
                                                             false);

        if (!adopted)
        {
            ::d_test_suite_note_current("%s",
                                        adopted.error().m_message.c_str());
        }

        // the handshake, which is no message
        (void)::d_tests_neo4j_heard_bytes(&m_server,
                                          25u);
        m_hello = sent();
    }

    ~DNeo4jScript()
    {
        m_connection.disconnect();
        ::d_tests_neo4j_server_free(&m_server);
    }

    DNeo4jScript(
        const DNeo4jScript& _other
    ) = delete;

    DNeo4jScript& operator=(
        const DNeo4jScript& _other
    ) = delete;

    db::neo4j::DNeo4jConnection& connection() noexcept
    {
        return m_connection;
    }

    dj_tests_neo4j_server& server() noexcept
    {
        return m_server;
    }

    const std::string& hello() const noexcept
    {
        return m_hello;
    }

    void say(
        const std::string& _messages
    )
    {
        ::d_tests_neo4j_say(&m_server,
                            _messages.c_str());

        return;
    }

    std::string sent()
    {
        std::string messages;

        for (const char* message = ::d_tests_neo4j_heard(&m_server);
             message[0] != '\0';
             message = ::d_tests_neo4j_heard(&m_server))
        {
            messages += message;
            messages += '\n';
        }

        return messages;
    }

private:
    dj_tests_neo4j_server       m_server;
    db::neo4j::DNeo4jConnection m_connection;
    std::string                 m_hello;
};

// failed_as
//   function template: whether a result is a failure of a kind, with a code.
template<typename Result>
bool
failed_as(
    const Result&    _result,
    db::DFailureKind _kind,
    int              _code
)
{
    return ( (!_result)                         &&
             (_result.error().m_kind == _kind)  &&
             (_result.error().m_code == _code) );
}

// says
//   function: whether a text has another in it.
inline
bool
says(
    const std::string& _text,
    const std::string& _part
)
{
    return (_text.find(_part) != std::string::npos);
}

// is_none
//   function: whether a DValue holds nothing.
inline
bool
is_none(
    const db::DValue& _value
)
{
    return std::holds_alternative<std::monostate>(_value);
}

// is_held
//   function template: whether a DValue holds one of its types, and a value.
template<typename Type>
bool
is_held(
    const db::DValue& _value,
    const Type&       _expected
)
{
    const Type* const held = std::get_if<Type>(&_value);

    return ( (held) &&
             (*held == _expected) );
}

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_DB_NEO4J_CORE_TESTS_SUPPORT_HPP
