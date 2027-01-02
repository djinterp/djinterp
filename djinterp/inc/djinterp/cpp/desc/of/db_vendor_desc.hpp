/*******************************************************************************
* djinterp [desc]                                             db_vendor_desc.hpp
*
*   The C++ face of desc's describers of db's vendors' types
* (desc/of/db_vendor_desc.h): units<T> and type_name<T> for the connection
* options of PostgreSQL, MariaDB, MongoDB and Neo4j, a setting of each of the
* last three, a Neo4j transaction's options, MongoDB's write counts, and
* Neo4j's counters and summary, so describe(options) is the options'
* description. What it shows of a secret is the C describers' to say
* (D_CFG_DESC_OF_DB_SECRETS). Built where the C describers are
* (D_CFG_DESC_OF_DB_VENDORS); from C++98.
*
* HOW TO USE
* ----------
*   djinterp::desc::describe(options) is a connection's options at
* desc.ring; describe(setting, D_DESC_RING_DETAILED) is a setting in detail.
*
* OPTIONS
* -------
*   desc's own, as for the C describers.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF, D_CFG_DESC_OF_DB, D_CFG_DESC_OF_DB_VENDORS and
* D_CFG_DESC_OF_DB_SECRETS (cfg_desc_of.h).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/of/db_vendor_desc.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNITS
    -----
    1.  Connection options
         1.  units<dj_postgres_options>
         2.  units<dj_mariadb_options>
         3.  units<dj_mongodb_options>
         4.  units<dj_neo4j_options>
    2.  Settings
         1.  units<dj_mariadb_setting>
         2.  units<dj_mongodb_setting>
         3.  units<dj_neo4j_setting>
    3.  Transactions
         1.  units<dj_neo4j_transaction_options>
    4.  Results
         1.  units<dj_mongodb_write_counts>
         2.  units<dj_neo4j_counters>
         3.  units<dj_neo4j_summary>
*/

#ifndef DJINTERP_DESC_OF_DB_VENDOR_DESC_HPP
#define DJINTERP_DESC_OF_DB_VENDOR_DESC_HPP 1

// djinterp
#include "./desc_of.hpp"                        // D_DESC_OF_UNITS
#include "../../../c/desc/of/db_vendor_desc.h"  // the describers

#if D_INTERNAL_DESC_OF_DB_VENDORS


NS_DJINTERP
D_NAMESPACE(desc)


//==============================================================================
// 1.  UNITS
//==============================================================================

// 1.1    Connection options
//------------------------------------------------------------------------------
// 1.1.1
// units<dj_postgres_options>
//   trait: PostgreSQL's connection options' units and name, from their C
// description.
D_DESC_OF_UNITS(dj_postgres_options);

// 1.1.2
// units<dj_mariadb_options>
//   trait: MariaDB's connection options' units and name, from their C
// description.
D_DESC_OF_UNITS(dj_mariadb_options);

// 1.1.3
// units<dj_mongodb_options>
//   trait: MongoDB's connection options' units and name, from their C
// description.
D_DESC_OF_UNITS(dj_mongodb_options);

// 1.1.4
// units<dj_neo4j_options>
//   trait: Neo4j's connection options' units and name, from their C
// description.
D_DESC_OF_UNITS(dj_neo4j_options);

// 1.2    Settings
//------------------------------------------------------------------------------
// 1.2.1
// units<dj_mariadb_setting>
//   trait: a MariaDB setting's units and name, from its C description.
D_DESC_OF_UNITS(dj_mariadb_setting);

// 1.2.2
// units<dj_mongodb_setting>
//   trait: a MongoDB setting's units and name, from its C description.
D_DESC_OF_UNITS(dj_mongodb_setting);

// 1.2.3
// units<dj_neo4j_setting>
//   trait: a Neo4j setting's units and name, from its C description.
D_DESC_OF_UNITS(dj_neo4j_setting);

// 1.3    Transactions
//------------------------------------------------------------------------------
// 1.3.1
// units<dj_neo4j_transaction_options>
//   trait: a Neo4j transaction's options' units and name, from their C
// description.
D_DESC_OF_UNITS(dj_neo4j_transaction_options);

// 1.4    Results
//------------------------------------------------------------------------------
//   Built where the C describers of them are (D_DB_VENDOR_DESC_COUNTS_BUILT).

#if D_DB_VENDOR_DESC_COUNTS_BUILT

// 1.4.1
// units<dj_mongodb_write_counts>
//   trait: MongoDB's write counts' units and name, from their C
// description.
D_DESC_OF_UNITS(dj_mongodb_write_counts);

// 1.4.2
// units<dj_neo4j_counters>
//   trait: Neo4j's counters' units and name, from their C description.
D_DESC_OF_UNITS(dj_neo4j_counters);

// 1.4.3
// units<dj_neo4j_summary>
//   trait: Neo4j's summary's units and name, from its C description.
D_DESC_OF_UNITS(dj_neo4j_summary);

#endif  // D_DB_VENDOR_DESC_COUNTS_BUILT

NS_END  // desc
NS_END  // djinterp

#endif  // D_INTERNAL_DESC_OF_DB_VENDORS


#endif  // DJINTERP_DESC_OF_DB_VENDOR_DESC_HPP
