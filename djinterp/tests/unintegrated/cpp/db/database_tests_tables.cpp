/*******************************************************************************
* djinterp [db]                                        database_tests_tables.cpp
*
*   The tables of the vendors that have no C layer. In a file of its own, since
* their headers give vendor_traits specializations that the vendor metadata's
* tests must not see.
*
*
* requires:  C++20
* path:      /tests/unintegrated/cpp/db/database_tests_tables.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "database_tests.hpp"  // D_DB_CHECK, the declarations
#include "../../../../inc/djinterp/modules/db/cpp/arangodb/arango_table.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/db2/db2_table.hpp"
#include "../../../../inc/djinterp/modules/db/cpp/oracle/oracle_table.hpp"


NS_DJINTERP
NS_DB
namespace testing
{
    /*
    tests_vendor_table_names
      The tables of the vendors that have no C layer, which nothing else
      constructs, over a connection never opened.
      Tests the following:
      - Oracle's and Db2's names are quoted, a quote inside doubled, and
        Oracle's owner before it
      - ArangoDB's collection is the table's name as it is
    */
    bool tests_vendor_table_names()
    {
        DTableSchema schema;

        schema.m_table_name = "or\"ders";

        oracle::DOracleConnection   oracle_connection;
        db2::DDb2Connection         db2_connection;
        arangodb::DArangoConnection arango_connection;

        oracle::DOracleTable<>   oracle_table(oracle_connection, schema);
        db2::DDb2Table<>         db2_table(db2_connection, schema);
        arangodb::DArangoTable<> arango_table(arango_connection, schema);

        D_DB_CHECK(oracle_table.qualified_table_name() == "\"or\"\"ders\"");

        oracle_table.set_owner("me");

        D_DB_CHECK(oracle_table.qualified_table_name() ==
                   "\"me\".\"or\"\"ders\"");
        D_DB_CHECK(db2_table.qualified_table_name().has_value());
        D_DB_CHECK(*db2_table.qualified_table_name() == "\"or\"\"ders\"");
        D_DB_CHECK(arango_table.collection_name() == "or\"ders");

        return true;
    }

}   // namespace testing
NS_END  // db
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
