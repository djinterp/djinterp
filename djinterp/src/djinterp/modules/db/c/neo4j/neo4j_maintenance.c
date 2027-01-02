/*******************************************************************************
* djinterp [db]                                              neo4j_maintenance.c
*
* Implementation of neo4j_maintenance.h: the server's own procedures for it, one
* each.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_maintenance.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_maintenance.h"  // corresponding header
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // D_DB_UNSUPPORTED
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_common.h"  // the results
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_query.h"  // d_neo4j_exec, d_neo4j_exec_params
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_value.h"  // d_neo4j_value_string
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_INTERNAL_NEO4J
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t

#if (D_INTERNAL_NEO4J == 1)


//==============================================================================
// 1.  MAINTENANCE
//==============================================================================

// 1.1    Statistics and plans
//------------------------------------------------------------------------------
/*
d_neo4j_analyze
  The server samples in the background, and answers at once.
*/
int
d_neo4j_analyze(
    struct dj_neo4j* _db,
    const char*      _index
)
{
    const struct dj_neo4j_entry name = { "name", d_neo4j_value_string(_index) };

    return (_index) ? d_neo4j_exec_params(_db,
                                          "CALL db.resampleIndex($name)",
                                          &name,
                                          1u)
                    : d_neo4j_exec(_db,
                                   "CALL db.resampleOutdatedIndexes()");
}

/*
d_neo4j_replan
  Sampling, waiting and forgetting plans are one procedure's.
*/
int
d_neo4j_replan(
    struct dj_neo4j* _db,
    unsigned         _seconds
)
{
    const struct dj_neo4j_entry limit =
    {
        "seconds",
        d_neo4j_value_integer((int64_t)_seconds)
    };

    return d_neo4j_exec_params(_db,
                               "CALL db.prepareForReplanning($seconds)",
                               &limit,
                               1u);
}

/*
d_neo4j_clear_query_caches
  What the procedure says of how many it was is passed over.
*/
int
d_neo4j_clear_query_caches(
    struct dj_neo4j* _db
)
{
    return d_neo4j_exec(_db,
                        "CALL db.clearQueryCaches()");
}

// 1.2    Checkpoints
//------------------------------------------------------------------------------
/*
d_neo4j_checkpoint
  One already under way is waited for instead.
*/
int
d_neo4j_checkpoint(
    struct dj_neo4j* _db
)
{
    return d_neo4j_exec(_db,
                        "CALL db.checkpoint()");
}

#else


//==============================================================================
// WITHOUT SOCKETS
//==============================================================================
// Built as stubs (D_CFG_NEO4J 0), no server can be asked: each function reports
// D_DB_UNSUPPORTED, or answers as it would without a handle.

/*
d_neo4j_analyze
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_analyze(
    struct dj_neo4j* _db,
    const char*      _index
)
{
    (void)_db;
    (void)_index;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_replan
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_replan(
    struct dj_neo4j* _db,
    unsigned         _seconds
)
{
    (void)_db;
    (void)_seconds;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_clear_query_caches
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_clear_query_caches(
    struct dj_neo4j* _db
)
{
    (void)_db;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_checkpoint
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_checkpoint(
    struct dj_neo4j* _db
)
{
    (void)_db;

    return D_DB_UNSUPPORTED;
}


#endif  // D_INTERNAL_NEO4J == 1
