/*******************************************************************************
* djinterp [desc]                                                    db_desc.hpp
*
*   The C++ face of desc's describers of db's common types
* (desc/of/db_desc.h): units<T> and type_name<T> for a column to create, a
* column of a table, the column and name lists, a call's wait, and a query's
* value, field and rows, so describe(column) is the column's description.
* Built where the C describers are (D_CFG_DESC_OF_DB); from C++98.
*
* HOW TO USE
* ----------
*   djinterp::desc::describe(column) is a column's description at desc.ring;
* describe(pending, D_DESC_RING_DETAILED) is a call's wait in detail.
*
* OPTIONS
* -------
*   desc's own, as for the C describers.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF and D_CFG_DESC_OF_DB (cfg_desc_of.h).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/of/db_desc.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNITS
    -----
    1.  Columns and names
         1.  units<dj_db_column>
         2.  units<dj_db_column_info>
         3.  units<dj_db_column_list>
         4.  units<dj_db_name_list>
    2.  A call's wait
         1.  units<dj_db_pending>
    3.  A query's results
         1.  units<dj_db_value>
         2.  units<dj_db_field>
         3.  units<dj_db_rows>
*/

#ifndef DJINTERP_DESC_OF_DB_DESC_HPP
#define DJINTERP_DESC_OF_DB_DESC_HPP 1

// djinterp
#include "./desc_of.hpp"                 // D_DESC_OF_UNITS
#include "../../../c/desc/of/db_desc.h"  // the describers

#if D_INTERNAL_DESC_OF_DB


NS_DJINTERP
D_NAMESPACE(desc)


//==============================================================================
// 1.  UNITS
//==============================================================================

// 1.1    Columns and names
//------------------------------------------------------------------------------
// 1.1.1
// units<dj_db_column>
//   trait: a column definition's units and name, from its C description.
D_DESC_OF_UNITS(dj_db_column);

// 1.1.2
// units<dj_db_column_info>
//   trait: a table column's units and name, from its C description.
D_DESC_OF_UNITS(dj_db_column_info);

// 1.1.3
// units<dj_db_column_list>
//   trait: a column list's units and name, from its C description.
D_DESC_OF_UNITS(dj_db_column_list);

// 1.1.4
// units<dj_db_name_list>
//   trait: a name list's units and name, from its C description.
D_DESC_OF_UNITS(dj_db_name_list);

// 1.2    A call's wait
//------------------------------------------------------------------------------
// 1.2.1
// units<dj_db_pending>
//   trait: a database wait's units and name, from its C description.
D_DESC_OF_UNITS(dj_db_pending);

// 1.3    A query's results
//------------------------------------------------------------------------------
//   Built where the C describers of them are (D_DB_DESC_ROWS_BUILT).

#if D_DB_DESC_ROWS_BUILT

// 1.3.1
// units<dj_db_value>
//   trait: a database value's units and name, from its C description.
D_DESC_OF_UNITS(dj_db_value);

// 1.3.2
// units<dj_db_field>
//   trait: a result field's units and name, from its C description.
D_DESC_OF_UNITS(dj_db_field);

// 1.3.3
// units<dj_db_rows>
//   trait: a query result's units and name, from its C description.
D_DESC_OF_UNITS(dj_db_rows);

#endif  // D_DB_DESC_ROWS_BUILT

NS_END  // desc
NS_END  // djinterp

#endif  // D_INTERNAL_DESC_OF_DB


#endif  // DJINTERP_DESC_OF_DB_DESC_HPP
