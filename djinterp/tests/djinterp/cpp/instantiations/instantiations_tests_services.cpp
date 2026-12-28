/*******************************************************************************
* djinterp [instantiations]                    instantiations_tests_services.cpp
*
*   16 class templates of the db and net modules, each made whole for one set
* of arguments, so that every member of it is compiled, whether or not
* another suite calls it.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/djinterp/cpp/instantiations/instantiations_tests_services.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./instantiations_tests.hpp"
// djinterp
#include "../../../../inc/djinterp/modules/db/cpp/cassandra/cassandra_table.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/database_async.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/database_table.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/db2/db2_table.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/db_face.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/dynamodb/dynamodb_table.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/mariadb/mariadb_table.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/mongodb/mongodb_table.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/mysql/mysql_table.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/neo4j/neo4j_table.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/postgres/postgres_table.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/redis/redis_table.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/sqlite/sqlite_table.hpp"
#include "../../../../inc/djinterp/modules/net/cpp/server.hpp"
#include "../../../../inc/djinterp/modules/net/cpp/tls/tls.hpp"


// djinterp/modules/db/cpp/cassandra/cassandra_table.hpp
template class djinterp::db::cassandra::DCassandraTable<>;

// djinterp/modules/db/cpp/database_async.hpp
template class djinterp::db::DAsyncOperation<int>;

// djinterp/modules/db/cpp/database_table.hpp
template class djinterp::db::DTableRow<int>;

// djinterp/modules/db/cpp/db2/db2_table.hpp
template class djinterp::db::db2::DDb2Table<>;

// djinterp/modules/db/cpp/db_face.hpp
template class djinterp::db::face::DCheckedFormat<int, int>;

// djinterp/modules/db/cpp/dynamodb/dynamodb_table.hpp
template class djinterp::db::dynamodb::DDynamodbTable<>;

// djinterp/modules/db/cpp/mariadb/mariadb_table.hpp
template class djinterp::db::mariadb::DMariadbTable<>;

// djinterp/modules/db/cpp/mongodb/mongodb_table.hpp
template class djinterp::db::mongodb::DMongoTable<>;

// djinterp/modules/db/cpp/mysql/mysql_table.hpp
template class djinterp::db::mysql::DMysqlTable<>;

// djinterp/modules/db/cpp/neo4j/neo4j_table.hpp
template class djinterp::db::neo4j::DNeo4jTable<>;

// djinterp/modules/db/cpp/postgres/postgres_table.hpp
template class djinterp::db::postgres::DPostgresTable<>;

// djinterp/modules/db/cpp/redis/redis_table.hpp
template class djinterp::db::redis::DRedisTable<>;

// djinterp/modules/db/cpp/sqlite/sqlite_table.hpp
template class djinterp::db::sqlite::DSqliteTable<>;

// djinterp/modules/net/cpp/server.hpp
template class djinterp::net::http::DServer<>;

// djinterp/modules/net/cpp/tls/tls.hpp
template class djinterp::net::DTlsAcceptor<>;
template class djinterp::net::DTlsConnector<>;
