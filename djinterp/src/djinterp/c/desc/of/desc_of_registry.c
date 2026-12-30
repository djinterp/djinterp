/*******************************************************************************
* djinterp [desc]                                             desc_of_registry.c
*
*   The fixed registry of every type desc describes in this library, by its
* name in C, as the library was built: a row for each describer its knobs
* keep (cfg_desc_of.h). It is a unit apart from the registry's own, since it
* names every describer: a program that finds only the types it registers
* does not link it, nor the describers with it.
*   A new describer has a row here, in the order strcmp gives the names;
* desc's suite says which described type has none, and which row is out of
* order.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/of/desc_of_registry.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../inc/djinterp/c/desc/of/desc_registry.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/desc/of/container_desc.h"  // containers'
#include "../../../../../inc/djinterp/c/desc/of/db_desc.h"  // db's types
#include "../../../../../inc/djinterp/c/desc/of/db_vendor_desc.h"  // its vendors'
#include "../../../../../inc/djinterp/c/desc/of/filesys_desc.h"  // filesys's
#include "../../../../../inc/djinterp/c/desc/of/mem_desc.h"          // memory's
#include "../../../../../inc/djinterp/c/desc/of/net_desc.h"          // net's
#include "../../../../../inc/djinterp/c/desc/of/net_options_desc.h"  // its protocols'
#include "../../../../../inc/djinterp/c/desc/of/test_desc.h"         // DTest's
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  THE LIBRARY'S TYPES
//==============================================================================

// D_INTERNAL_DESC_OF_ROW
//   macro: a described type's row, by its name in C. dj_stat_t and
// dj_dirent_t name filesys's default width's, beside each width's own row.
// A macro, because it makes the name and the description's from one word.
#define D_INTERNAL_DESC_OF_ROW(type_)  { #type_, D_DESC_OF(type_) }

// dj_internal_desc_of_registry_rows
//   constant: the rows, in strcmp's order, each where its describer is built;
// and an empty one, which is not counted, so that a library built without
// any describer has a table still.
static const struct dj_desc_named dj_internal_desc_of_registry_rows[] =
{
#if D_INTERNAL_DESC_OF_MEMORY
    D_INTERNAL_DESC_OF_ROW(dj_arena),
#endif
#if D_INTERNAL_DESC_OF_NET_OPTIONS
    D_INTERNAL_DESC_OF_ROW(dj_curl_options),
#endif
#if D_INTERNAL_DESC_OF_DB
    D_INTERNAL_DESC_OF_ROW(dj_db_column),
    D_INTERNAL_DESC_OF_ROW(dj_db_column_info),
    D_INTERNAL_DESC_OF_ROW(dj_db_column_list),
#endif
#if ( (D_INTERNAL_DESC_OF_DB) &&                                               \
      (D_DB_DESC_ROWS_BUILT) )
    D_INTERNAL_DESC_OF_ROW(dj_db_field),
#endif
#if D_INTERNAL_DESC_OF_DB
    D_INTERNAL_DESC_OF_ROW(dj_db_name_list),
    D_INTERNAL_DESC_OF_ROW(dj_db_pending),
#endif
#if ( (D_INTERNAL_DESC_OF_DB) &&                                               \
      (D_DB_DESC_ROWS_BUILT) )
    D_INTERNAL_DESC_OF_ROW(dj_db_rows),
    D_INTERNAL_DESC_OF_ROW(dj_db_value),
#endif
#if D_INTERNAL_DESC_OF_FILESYS
    D_INTERNAL_DESC_OF_ROW(dj_dirent32_t),
#endif
#if ( (D_INTERNAL_DESC_OF_FILESYS) &&                                          \
      (D_FILE_64_IS_AVAILABLE) )
    D_INTERNAL_DESC_OF_ROW(dj_dirent64_t),
#endif
#if D_INTERNAL_DESC_OF_FILESYS
    D_INTERNAL_DESC_OF_ROW(dj_dirent_t),
    D_INTERNAL_DESC_OF_ROW(dj_file_notice),
#endif
#if D_INTERNAL_DESC_OF_NET_OPTIONS
    D_INTERNAL_DESC_OF_ROW(dj_ftp_options),
#endif
#if D_INTERNAL_DESC_OF_NET_IMAP
    D_INTERNAL_DESC_OF_ROW(dj_imap_options),
#endif
#if D_INTERNAL_DESC_OF_DB_VENDORS
    D_INTERNAL_DESC_OF_ROW(dj_mariadb_options),
    D_INTERNAL_DESC_OF_ROW(dj_mariadb_setting),
#endif
#if D_INTERNAL_DESC_OF_MEMORY
    D_INTERNAL_DESC_OF_ROW(dj_mem_block),
    D_INTERNAL_DESC_OF_ROW(dj_mem_source),
    D_INTERNAL_DESC_OF_ROW(dj_mem_stats),
#endif
#if D_INTERNAL_DESC_OF_CONTAINER
    D_INTERNAL_DESC_OF_ROW(dj_min_enum_map),
#endif
#if D_INTERNAL_DESC_OF_DB_VENDORS
    D_INTERNAL_DESC_OF_ROW(dj_mongodb_options),
    D_INTERNAL_DESC_OF_ROW(dj_mongodb_setting),
#endif
#if ( (D_INTERNAL_DESC_OF_DB_VENDORS) &&                                       \
      (D_DB_VENDOR_DESC_COUNTS_BUILT) )
    D_INTERNAL_DESC_OF_ROW(dj_mongodb_write_counts),
    D_INTERNAL_DESC_OF_ROW(dj_neo4j_counters),
#endif
#if D_INTERNAL_DESC_OF_DB_VENDORS
    D_INTERNAL_DESC_OF_ROW(dj_neo4j_options),
    D_INTERNAL_DESC_OF_ROW(dj_neo4j_setting),
#endif
#if ( (D_INTERNAL_DESC_OF_DB_VENDORS) &&                                       \
      (D_DB_VENDOR_DESC_COUNTS_BUILT) )
    D_INTERNAL_DESC_OF_ROW(dj_neo4j_summary),
#endif
#if D_INTERNAL_DESC_OF_DB_VENDORS
    D_INTERNAL_DESC_OF_ROW(dj_neo4j_transaction_options),
#endif
#if D_INTERNAL_DESC_OF_NET
    D_INTERNAL_DESC_OF_ROW(dj_net_endpoint),
    D_INTERNAL_DESC_OF_ROW(dj_net_io_result),
    D_INTERNAL_DESC_OF_ROW(dj_net_ring),
    D_INTERNAL_DESC_OF_ROW(dj_net_url),
#endif
#if D_INTERNAL_DESC_OF_MEMORY
    D_INTERNAL_DESC_OF_ROW(dj_pool),
#endif
#if D_INTERNAL_DESC_OF_DB_VENDORS
    D_INTERNAL_DESC_OF_ROW(dj_postgres_options),
#endif
#if D_INTERNAL_DESC_OF_CONTAINER
    D_INTERNAL_DESC_OF_ROW(dj_ptr_vector),
    D_INTERNAL_DESC_OF_ROW(dj_registry),
#endif
#if D_INTERNAL_DESC_OF_NET_OPTIONS
    D_INTERNAL_DESC_OF_ROW(dj_smtp_client_attach_options),
    D_INTERNAL_DESC_OF_ROW(dj_smtp_client_options),
#endif
#if D_INTERNAL_DESC_OF_FILESYS
    D_INTERNAL_DESC_OF_ROW(dj_stat32_t),
#endif
#if ( (D_INTERNAL_DESC_OF_FILESYS) &&                                          \
      (D_FILE_64_IS_AVAILABLE) )
    D_INTERNAL_DESC_OF_ROW(dj_stat64_t),
#endif
#if D_INTERNAL_DESC_OF_FILESYS
    D_INTERNAL_DESC_OF_ROW(dj_stat_t),
#endif
#if D_INTERNAL_DESC_OF_TEST
    D_INTERNAL_DESC_OF_ROW(dj_test_block_spec),
    D_INTERNAL_DESC_OF_ROW(dj_test_case_spec),
    D_INTERNAL_DESC_OF_ROW(dj_test_module_spec),
    D_INTERNAL_DESC_OF_ROW(dj_test_suite_options),
    D_INTERNAL_DESC_OF_ROW(dj_test_summary),
#endif
    { NULL, NULL }
};

// dj_desc_of_registry
//   constant: the registry over them, with no room and no parent.
const struct dj_desc_registry dj_desc_of_registry =
{
    dj_internal_desc_of_registry_rows,
    NULL,
    (uint32_t)( ( sizeof(dj_internal_desc_of_registry_rows) /
                  sizeof(dj_internal_desc_of_registry_rows[0]) ) - 1u ),
    0u,
    NULL
};
