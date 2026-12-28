/*******************************************************************************
* djinterp [db]                                                neo4j_options.hpp
*
* How core/db's Neo4j connections are made.
*   The options of neo4j.hpp's DNeo4jConnection, in a header of their own:
* DNeo4jConnectConfig, core/db's configuration with what only Neo4j has, and
* DNeo4jAccess, what a connection or a transaction is for. The layer's own,
* which neo4j.cpp makes of them, are neo4j_connection_options.h's. neo4j.hpp
* includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/neo4j/neo4j_options.hpp"
*     using namespace djinterp::db;
*     neo4j::DNeo4jConnectConfig config =
*         neo4j::DNeo4jConnectConfig::with_user("neo4j://localhost:7687",
*                                               "neo4j",
*                                               password);
*     config.m_access = neo4j::DNeo4jAccess::read;
*   then hand it to a neo4j::DNeo4jConnection.
*
* OPTIONS
* -------
*   DNeo4jConnectConfig: the address and TLS, how to sign in and whom to act as,
* which notices the server sends, the fetch size, what the connection is for,
* and the bookmarks its first transaction waits for.
*
* CONFIGURATION
* -------------
*   C++17, below which the header compiles to nothing. What the configuration
* leaves open the layer's knobs say (cfg_neo4j_connection.h).
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/neo4j/neo4j_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CHOICES
    -------
    1.  What a connection is for
         1.  DNeo4jAccess
2.  CONFIGURATION
    -------------
    1.  How a connection is made
         1.  DNeo4jConnectConfig
*/

#ifndef DJINTERP_DB_NEO4J_OPTIONS_HPP
#define DJINTERP_DB_NEO4J_OPTIONS_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <optional>  // std::optional
#include <string>    // std::string
#include <vector>    // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"              // framework root
#include "../db_common.hpp"                          // NS_NEO4J
#include "../database.hpp"                           // DConnectionConfig
#include "../../c/neo4j/neo4j_connection_options.h"  // enum dj_neo4j_access
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_DB
NS_NEO4J


//==============================================================================
// 1.  CHOICES
//==============================================================================

// 1.1    What a connection is for
//------------------------------------------------------------------------------
// 1.1.1
// DNeo4jAccess
//   enum: what a connection, or a transaction, is for, which in a cluster
// decides which server it goes to; a server refuses a write in one for reading.
// Values: the layer's enum dj_neo4j_access.
enum class DNeo4jAccess
{
    write = D_NEO4J_ACCESS_WRITE,  // reading and writing
    read  = D_NEO4J_ACCESS_READ    // reading alone
};


//==============================================================================
// 2.  CONFIGURATION
//==============================================================================

// 2.1    How a connection is made
//------------------------------------------------------------------------------
// 2.1.1
// DNeo4jConnectConfig
//   struct: how a Neo4j connection is made: the generic configuration, and what
// only Neo4j has. m_connection_uri, bolt:// or neo4j://, says where, and
// m_base's host and port are then not read; without one they are, over bolt://.
// The base's timeouts, TLS and its files are the layer's settings of those
// names; Neo4j has no character set, no schema and no option by name, and a
// connect refuses a custom option.
struct DNeo4jConnectConfig
{
    DConnectionConfig              m_base;
    std::string                    m_connection_uri;     // "": the host and
                                                         // the port
    std::string                    m_user_agent;         // what the server logs
    std::string                    m_auth_scheme;        // "": basic, where
                                                         // there is a user
    std::string                    m_auth_realm;
    std::string                    m_impersonated_user;  // whom to act as
    std::string                    m_notifications;      // OFF, WARNING or
                                                         // INFORMATION
    std::optional<re_std::int64_t> m_fetch_size;         // 0: all at once
    DNeo4jAccess                   m_access;
    std::vector<std::string>       m_bookmarks;          // waited for first

    // localhost and Neo4j's port
    DNeo4jConnectConfig()
        : m_access(DNeo4jAccess::write)
    {
        m_base.m_host = "localhost";
        m_base.m_port = 7687;
    }

    explicit
    DNeo4jConnectConfig(
        const DConnectionConfig& _base
    )
        : m_base(_base),
          m_access(DNeo4jAccess::write)
    {}

    // an address: bolt:// or neo4j://, each with +s or +ssc
    explicit
    DNeo4jConnectConfig(
        const std::string& _uri
    )
        : m_connection_uri(_uri),
          m_access(DNeo4jAccess::write)
    {
        m_base.m_host.clear();
        m_base.m_port = 0;
    }

    // with_user - an address, and who signs in
    static
    DNeo4jConnectConfig with_user(
        const std::string& _uri,
        const std::string& _user,
        const std::string& _password
    )
    {
        DNeo4jConnectConfig config(_uri);

        config.m_base.m_username = _user;
        config.m_base.m_password = _password;

        return config;
    }
};

NS_END  // neo4j
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_NEO4J_OPTIONS_HPP
