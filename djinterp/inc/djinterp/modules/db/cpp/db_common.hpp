/*******************************************************************************
* djinterp [db]                                                    db_common.hpp
*
* The namespaces of djinterp's database layers: db, inside djinterp, with one
* namespace per vendor inside it - db::sqlite, db::postgres, db::mariadb and
* the rest - and the faces in db::face.
*   The root defines D_KEYWORD_DB and NS_DB; this header adds a keyword and a
* namespace macro for each vendor. The C++17 layer reaches them through
* database.hpp and database_async.hpp, and each vendor's header includes it.
* C++98 or later; it declares nothing else.
*
* HOW TO USE
* ----------
*     NS_DJINTERP
*     NS_DB
*     NS_SQLITE
*     ...
*     NS_END  // sqlite
*     NS_END  // db
*     NS_END  // djinterp
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/db_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.19
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NAMESPACES
    ----------
    1.  Vendor keywords
         1.  D_KEYWORD_ARANGODB
         2.  D_KEYWORD_CASSANDRA
         3.  D_KEYWORD_DB2
         4.  D_KEYWORD_DYNAMODB
         5.  D_KEYWORD_MARIADB
         6.  D_KEYWORD_MONGODB
         7.  D_KEYWORD_MYSQL
         8.  D_KEYWORD_NEO4J
         9.  D_KEYWORD_ORACLE
         10. D_KEYWORD_POSTGRES
         11. D_KEYWORD_REDIS
         12. D_KEYWORD_SQLITE
    2.  Vendor namespaces
         1.  NS_ARANGODB
         2.  NS_CASSANDRA
         3.  NS_DB2
         4.  NS_DYNAMODB
         5.  NS_MARIADB
         6.  NS_MONGODB
         7.  NS_MYSQL
         8.  NS_NEO4J
         9.  NS_ORACLE
         10. NS_POSTGRES
         11. NS_REDIS
         12. NS_SQLITE
*/

#ifndef DJINTERP_DB_COMMON_HPP
#define DJINTERP_DB_COMMON_HPP 1

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root


//==============================================================================
// 1.  NAMESPACES
//==============================================================================

// 1.1    Vendor keywords
//------------------------------------------------------------------------------
// 1.1.1
// D_KEYWORD_ARANGODB
//   keyword: resolves to `arangodb`.
// Used for ArangoDB: its layer's identifiers, macros, and namespace
// (NS_ARANGODB).
#define D_KEYWORD_ARANGODB          arangodb

// 1.1.2
// D_KEYWORD_CASSANDRA
//   keyword: resolves to `cassandra`.
// Used for Apache Cassandra: its layer's identifiers, macros, and namespace
// (NS_CASSANDRA).
#define D_KEYWORD_CASSANDRA         cassandra

// 1.1.3
// D_KEYWORD_DB2
//   keyword: resolves to `db2`.
// Used for IBM Db2: its layer's identifiers, macros, and namespace (NS_DB2).
#define D_KEYWORD_DB2               db2

// 1.1.4
// D_KEYWORD_DYNAMODB
//   keyword: resolves to `dynamodb`.
// Used for Amazon DynamoDB: its layer's identifiers, macros, and namespace
// (NS_DYNAMODB).
#define D_KEYWORD_DYNAMODB          dynamodb

// 1.1.5
// D_KEYWORD_MARIADB
//   keyword: resolves to `mariadb`.
// Used for MariaDB: its layer's identifiers, macros, and namespace
// (NS_MARIADB).
#define D_KEYWORD_MARIADB           mariadb

// 1.1.6
// D_KEYWORD_MONGODB
//   keyword: resolves to `mongodb`.
// Used for MongoDB: its layer's identifiers, macros, and namespace
// (NS_MONGODB).
#define D_KEYWORD_MONGODB           mongodb

// 1.1.7
// D_KEYWORD_MYSQL
//   keyword: resolves to `mysql`.
// Used for MySQL: its layer's identifiers, macros, and namespace (NS_MYSQL).
#define D_KEYWORD_MYSQL             mysql

// 1.1.8
// D_KEYWORD_NEO4J
//   keyword: resolves to `neo4j`.
// Used for Neo4j: its layer's identifiers, macros, and namespace (NS_NEO4J).
#define D_KEYWORD_NEO4J             neo4j

// 1.1.9
// D_KEYWORD_ORACLE
//   keyword: resolves to `oracle`.
// Used for Oracle Database: its layer's identifiers, macros, and namespace
// (NS_ORACLE).
#define D_KEYWORD_ORACLE            oracle

// 1.1.10
// D_KEYWORD_POSTGRES
//   keyword: resolves to `postgres`.
// Used for PostgreSQL: its layer's identifiers, macros, and namespace
// (NS_POSTGRES).
#define D_KEYWORD_POSTGRES          postgres

// 1.1.11
// D_KEYWORD_REDIS
//   keyword: resolves to `redis`.
// Used for Redis: its layer's identifiers, macros, and namespace (NS_REDIS).
#define D_KEYWORD_REDIS             redis

// 1.1.12
// D_KEYWORD_SQLITE
//   keyword: resolves to `sqlite`.
// Used for SQLite: its layer's identifiers, macros, and namespace (NS_SQLITE).
#define D_KEYWORD_SQLITE            sqlite

// 1.2    Vendor namespaces
//------------------------------------------------------------------------------
// 1.2.1
// NS_ARANGODB
//   namespace: the `arangodb` namespace, ArangoDB's layer. Nest it inside NS_DB
// and close it with NS_END.
#define NS_ARANGODB                 D_NAMESPACE(D_KEYWORD_ARANGODB)

// 1.2.2
// NS_CASSANDRA
//   namespace: the `cassandra` namespace, Apache Cassandra's layer. Nest it
// inside NS_DB and close it with NS_END.
#define NS_CASSANDRA                D_NAMESPACE(D_KEYWORD_CASSANDRA)

// 1.2.3
// NS_DB2
//   namespace: the `db2` namespace, IBM Db2's layer. Nest it inside NS_DB and
// close it with NS_END.
#define NS_DB2                      D_NAMESPACE(D_KEYWORD_DB2)

// 1.2.4
// NS_DYNAMODB
//   namespace: the `dynamodb` namespace, Amazon DynamoDB's layer. Nest it
// inside NS_DB and close it with NS_END.
#define NS_DYNAMODB                 D_NAMESPACE(D_KEYWORD_DYNAMODB)

// 1.2.5
// NS_MARIADB
//   namespace: the `mariadb` namespace, MariaDB's layer. Nest it inside NS_DB
// and close it with NS_END.
#define NS_MARIADB                  D_NAMESPACE(D_KEYWORD_MARIADB)

// 1.2.6
// NS_MONGODB
//   namespace: the `mongodb` namespace, MongoDB's layer. Nest it inside NS_DB
// and close it with NS_END.
#define NS_MONGODB                  D_NAMESPACE(D_KEYWORD_MONGODB)

// 1.2.7
// NS_MYSQL
//   namespace: the `mysql` namespace, MySQL's layer. Nest it inside NS_DB and
// close it with NS_END.
#define NS_MYSQL                    D_NAMESPACE(D_KEYWORD_MYSQL)

// 1.2.8
// NS_NEO4J
//   namespace: the `neo4j` namespace, Neo4j's layer. Nest it inside NS_DB and
// close it with NS_END.
#define NS_NEO4J                    D_NAMESPACE(D_KEYWORD_NEO4J)

// 1.2.9
// NS_ORACLE
//   namespace: the `oracle` namespace, Oracle Database's layer. Nest it inside
// NS_DB and close it with NS_END.
#define NS_ORACLE                   D_NAMESPACE(D_KEYWORD_ORACLE)

// 1.2.10
// NS_POSTGRES
//   namespace: the `postgres` namespace, PostgreSQL's layer. Nest it inside
// NS_DB and close it with NS_END.
#define NS_POSTGRES                 D_NAMESPACE(D_KEYWORD_POSTGRES)

// 1.2.11
// NS_REDIS
//   namespace: the `redis` namespace, Redis's layer. Nest it inside NS_DB and
// close it with NS_END.
#define NS_REDIS                    D_NAMESPACE(D_KEYWORD_REDIS)

// 1.2.12
// NS_SQLITE
//   namespace: the `sqlite` namespace, SQLite's layer. Nest it inside NS_DB and
// close it with NS_END.
#define NS_SQLITE                   D_NAMESPACE(D_KEYWORD_SQLITE)


#endif  // DJINTERP_DB_COMMON_HPP
