/*******************************************************************************
* djinterp [db]                                                   neo4j_schema.c
*
* Implementation of neo4j_schema.h: labels, relationship types and properties,
* and the constraints and indexes on them.
*   What there is, the server's own procedures and SHOW commands say, which one
* statement asks, counts and sorts. A name that is a value there is a parameter;
* one that is part of a pattern, which takes no parameter, is quoted. What a
* caller writes in Cypher goes in as it is written.
*   The servers call a drop of what is not there a failure of the database, with
* the code of any other drop that fails, and end the transaction it was in. So
* the layer has each drop let the thing be gone, and reads in what the server
* counted whether it was.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_schema.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_schema.h"  // corresponding header
// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // D_DB_*, the lists
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_common.h"  // the results
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_query.h"  // d_neo4j_execf, d_neo4j_summary
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_value.h"  // d_neo4j_value_string
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_INTERNAL_NEO4J
#include "./neo4j_internal.h"  // the catalog, failures
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t

#if (D_INTERNAL_NEO4J == 1)


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// LOT
//   constant: how many nodes or relationships are deleted in one transaction. A
// server holds in memory what a transaction changes until it ends.
static const int LOT = 10000;

// dj_internal_index_kind
//   struct: a flag that says what an index is for, and what it adds to CREATE.
struct dj_internal_index_kind
{
    unsigned    flag;  // the caller's
    const char* word;  // the command's
};

// dj_internal_index_kinds
//   table: every such flag.
static const struct dj_internal_index_kind dj_internal_index_kinds[] =
{
    { D_NEO4J_INDEX_TEXT,     "TEXT "     },
    { D_NEO4J_INDEX_POINT,    "POINT "    },
    { D_NEO4J_INDEX_FULLTEXT, "FULLTEXT " },
    { D_NEO4J_INDEX_VECTOR,   "VECTOR "   }
};

/**
 * @brief Refuses a call without the arguments it needs.
 *
 * @param[in,out] _db     the handle; may be `NULL`.
 * @param[in]     _given  whether everything else that is needed was given.
 * @return 0; or D_DB_INVALID_ARGUMENT, recorded where there is a handle.
 */
static
int
d_internal_check(
    struct dj_neo4j* _db,
    bool             _given
)
{
    if (!_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    return (_given) ? 0
                    : d_neo4j_internal_fail(
                        _db,
                        D_DB_INVALID_ARGUMENT,
                        "a name, a text or a place for the answer is missing");
}

/**
 * @brief Whether the name a call gives is a relationship type's.
 *
 * @param[in] _flags  the call's flags.
 * @return whether they have D_NEO4J_RELATIONSHIPS.
 */
static
bool
d_internal_on_relationships(
    unsigned _flags
)
{
    return ((_flags & D_NEO4J_RELATIONSHIPS) != 0u);
}

/**
 * @brief What makes a create idempotent, where its flags ask for that.
 *
 * @param[in] _flags  the call's flags.
 * @return the words, a space before them; or "".
 */
static
const char*
d_internal_unless_there(
    unsigned _flags
)
{
    return ((_flags & D_DB_IF_NOT_EXISTS) != 0u) ? " IF NOT EXISTS"
                                                 : "";
}

/**
 * @brief Lists or describes what a SHOW command has for a label, a type, or
 *        all.
 *
 * @param[in,out] _db     the handle.
 * @param[in]     _all    the statement for all.
 * @param[in]     _some   the statement for one, of $entity and $label.
 * @param[in]     _label  the label or the type; `NULL` for all.
 * @param[in]     _flags  D_NEO4J_RELATIONSHIPS for a type.
 * @param[out]    _names  receives the names; `NULL` where rows are wanted.
 * @param[out]    _rows   receives the rows; `NULL` where names are.
 * @return as d_neo4j_list_labels.
 */
static
int
d_internal_show(
    struct dj_neo4j*        _db,
    const char*             _all,
    const char*             _some,
    const char*             _label,
    unsigned                _flags,
    struct dj_db_name_list* _names,
    struct dj_db_rows*      _rows
)
{
    const char* const           entity =
        (d_internal_on_relationships(_flags)) ? "RELATIONSHIP"
                                              : "NODE";
    const struct dj_neo4j_entry of[2]  =
    {
        { "entity", d_neo4j_value_string(entity) },
        { "label",  d_neo4j_value_string(_label) }
    };
    const char* const           cypher = (_label) ? _some
                                                  : _all;
    const size_t                count  = (_label) ? 2u
                                                  : 0u;

    return (_rows) ? d_neo4j_query_rows_params(_db,
                                               _rows,
                                               cypher,
                                               of,
                                               count)
                   : d_neo4j_internal_names(_db,
                                            cypher,
                                            of,
                                            count,
                                            _names);
}

/**
 * @brief Deletes everything of a name, a lot at a time outside a transaction.
 *
 * @param[in,out] _db       the handle; may be `NULL`.
 * @param[in]     _name     the label or the type; may be `NULL`.
 * @param[in]     _lot      the statement for a lot, which counts what it
 *                          deleted: a `%I` for the name, a `%d` for the lot.
 * @param[in]     _whole    the statement for all at once: a `%I`.
 * @param[out]    _deleted  receives how many went; may be `NULL`.
 * @return as d_neo4j_delete_nodes.
 */
static
int
d_internal_delete(
    struct dj_neo4j* _db,
    const char*      _name,
    const char*      _lot,
    const char*      _whole,
    int64_t*         _deleted
)
{
    int64_t total  = 0;
    int64_t gone   = 0;
    int     result = d_internal_check(_db,
                                      (_name != NULL));

    if ( (result == 0) &&
         (_db->transaction) )
    {
        result = d_neo4j_query_int64f(_db,
                                      &total,
                                      _whole,
                                      _name);
    }
    else if (result == 0)
    {
        // a lot that is not full is the last
        do
        {
            gone    = 0;
            result  = d_neo4j_query_int64f(_db,
                                           &gone,
                                           _lot,
                                           _name,
                                           LOT);
            total  += gone;
        }
        while ( (result == 0) &&
                (gone == LOT) );
    }

    if (_deleted)
    {
        *_deleted = total;
    }

    return result;
}

/**
 * @brief Drops a constraint or an index, and says whether it was there.
 *
 * @param[in,out] _db          the handle; may be `NULL`.
 * @param[in]     _name        its name; may be `NULL`.
 * @param[in]     _flags       the caller's: D_DB_IF_EXISTS.
 * @param[in]     _constraint  whether it is a constraint.
 * @return as d_neo4j_drop_constraint.
 */
static
int
d_internal_drop(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _flags,
    bool             _constraint
)
{
    struct dj_neo4j_summary summary;  // filled before it is read
    int                     result = d_internal_check(_db,
                                                      (_name != NULL));

    result = (result == 0) ? d_neo4j_execf(
                                 _db,
                                 (_constraint) ? "DROP CONSTRAINT %I IF EXISTS"
                                               : "DROP INDEX %I IF EXISTS",
                                 _name)
                           : result;
    result = (result == 0) ? d_neo4j_summary(_db,
                                             &summary)
                           : result;

    if ( (result != 0)                               ||
         ((_flags & D_DB_IF_EXISTS) != 0u)           ||
         (summary.counters.constraints_removed > 0)  ||
         (summary.counters.indexes_removed > 0) )
    {
        return result;
    }

    return d_neo4j_internal_fail(
               _db,
               (_constraint) ? D_NEO4J_ERROR_SCHEMA_CONSTRAINT_NOT_FOUND
                             : D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND,
               "there is no %s called \"%s\" to drop",
               (_constraint) ? "constraint"
                             : "index",
               _name);
}


//==============================================================================
// 2.  LABELS
//==============================================================================

// 2.1    Existence
//------------------------------------------------------------------------------
/*
d_neo4j_has_label
  The _s form, with every failure read as "no".
*/
bool
d_neo4j_has_label(
    struct dj_neo4j* _db,
    const char*      _label
)
{
    bool exists = false;

    return ( (d_neo4j_has_label_s(_db,
                                  _label,
                                  &exists) == 0) &&
             (exists) );
}

/*
d_neo4j_has_label_s
  db.labels has the labels some node has.
*/
int
d_neo4j_has_label_s(
    struct dj_neo4j* _db,
    const char*      _label,
    bool*            _exists
)
{
    return d_neo4j_internal_has(_db,
                                "CALL db.labels() YIELD label "
                                "WHERE label = $name RETURN count(*)",
                                _label,
                                _exists);
}

// 2.2    Listing
//------------------------------------------------------------------------------
/*
d_neo4j_list_labels
  In the order of their characters.
*/
int
d_neo4j_list_labels(
    struct dj_neo4j*        _db,
    struct dj_db_name_list* _names
)
{
    return d_neo4j_internal_names(_db,
                                  "CALL db.labels() YIELD label "
                                  "RETURN label ORDER BY label",
                                  NULL,
                                  0u,
                                  _names);
}

// 2.3    Counting and deleting
//------------------------------------------------------------------------------
/*
d_neo4j_count_nodes
  A pattern of a label and nothing else, which the server answers from its
counts.
*/
int
d_neo4j_count_nodes(
    struct dj_neo4j* _db,
    const char*      _label,
    int64_t*         _count
)
{
    const int result = d_internal_check(_db,
                                        (_count != NULL));

    if (result != 0)
    {
        return result;
    }

    return (_label) ? d_neo4j_query_int64f(_db,
                                           _count,
                                           "MATCH (n:%I) RETURN count(n)",
                                           _label)
                    : d_neo4j_query_int64(_db,
                                          _count,
                                          "MATCH (n) RETURN count(n)");
}

/*
d_neo4j_delete_nodes
  DETACH takes a node's relationships with it.
*/
int
d_neo4j_delete_nodes(
    struct dj_neo4j* _db,
    const char*      _label,
    int64_t*         _deleted
)
{
    return d_internal_delete(_db,
                             _label,
                             "MATCH (n:%I) WITH n LIMIT %d "
                             "DETACH DELETE n RETURN count(*)",
                             "MATCH (n:%I) DETACH DELETE n RETURN count(*)",
                             _deleted);
}


//==============================================================================
// 3.  RELATIONSHIP TYPES
//==============================================================================

// 3.1    Existence
//------------------------------------------------------------------------------
/*
d_neo4j_has_relationship_type
  The _s form, with every failure read as "no".
*/
bool
d_neo4j_has_relationship_type(
    struct dj_neo4j* _db,
    const char*      _type
)
{
    bool exists = false;

    return ( (d_neo4j_has_relationship_type_s(_db,
                                              _type,
                                              &exists) == 0) &&
             (exists) );
}

/*
d_neo4j_has_relationship_type_s
  db.relationshipTypes has the types some relationship has.
*/
int
d_neo4j_has_relationship_type_s(
    struct dj_neo4j* _db,
    const char*      _type,
    bool*            _exists
)
{
    return d_neo4j_internal_has(_db,
                                "CALL db.relationshipTypes() "
                                "YIELD relationshipType "
                                "WHERE relationshipType = $name "
                                "RETURN count(*)",
                                _type,
                                _exists);
}

// 3.2    Listing
//------------------------------------------------------------------------------
/*
d_neo4j_list_relationship_types
  In the order of their characters.
*/
int
d_neo4j_list_relationship_types(
    struct dj_neo4j*        _db,
    struct dj_db_name_list* _names
)
{
    return d_neo4j_internal_names(_db,
                                  "CALL db.relationshipTypes() "
                                  "YIELD relationshipType "
                                  "RETURN relationshipType "
                                  "ORDER BY relationshipType",
                                  NULL,
                                  0u,
                                  _names);
}

// 3.3    Counting and deleting
//------------------------------------------------------------------------------
/*
d_neo4j_count_relationships
  With a direction, which counts each once and is answered from the server's
counts.
*/
int
d_neo4j_count_relationships(
    struct dj_neo4j* _db,
    const char*      _type,
    int64_t*         _count
)
{
    const int result = d_internal_check(_db,
                                        (_count != NULL));

    if (result != 0)
    {
        return result;
    }

    return (_type) ? d_neo4j_query_int64f(_db,
                                          _count,
                                          "MATCH ()-[r:%I]->() RETURN count(r)",
                                          _type)
                   : d_neo4j_query_int64(_db,
                                         _count,
                                         "MATCH ()-[r]->() RETURN count(r)");
}

/*
d_neo4j_delete_relationships
  As a label's nodes.
*/
int
d_neo4j_delete_relationships(
    struct dj_neo4j* _db,
    const char*      _type,
    int64_t*         _deleted
)
{
    return d_internal_delete(_db,
                             _type,
                             "MATCH ()-[r:%I]->() WITH r LIMIT %d "
                             "DELETE r RETURN count(*)",
                             "MATCH ()-[r:%I]->() DELETE r RETURN count(*)",
                             _deleted);
}


//==============================================================================
// 4.  PROPERTIES
//==============================================================================

// 4.1    Existence
//------------------------------------------------------------------------------
/*
d_neo4j_has_property
  The _s form, with every failure read as "no".
*/
bool
d_neo4j_has_property(
    struct dj_neo4j* _db,
    const char*      _label,
    const char*      _property,
    unsigned         _flags
)
{
    bool exists = false;

    return ( (d_neo4j_has_property_s(_db,
                                     _label,
                                     _property,
                                     _flags,
                                     &exists) == 0) &&
             (exists) );
}

/*
d_neo4j_has_property_s
  The first that has it is enough.
*/
int
d_neo4j_has_property_s(
    struct dj_neo4j* _db,
    const char*      _label,
    const char*      _property,
    unsigned         _flags,
    bool*            _exists
)
{
    const char* const format = (d_internal_on_relationships(_flags))
                                   ? "MATCH ()-[n:%I]->() "
                                     "WHERE n.%I IS NOT NULL "
                                     "WITH n LIMIT 1 RETURN count(n)"
                                   : "MATCH (n:%I) WHERE n.%I IS NOT NULL "
                                     "WITH n LIMIT 1 RETURN count(n)";
    int64_t           found  = 0;
    int               result = d_internal_check(_db,
                                                ( (_label)     &&
                                                  (_property)  &&
                                                  (_exists) ));

    result = (result == 0) ? d_neo4j_query_int64f(_db,
                                                  &found,
                                                  format,
                                                  _label,
                                                  _property)
                           : result;

    if (_exists)
    {
        *_exists = ( (result == 0) &&
                     (found > 0) );
    }

    return result;
}

// 4.2    Listing
//------------------------------------------------------------------------------
/*
d_neo4j_list_properties
  A label's by looking at its nodes: the names the database keeps are of
properties that may be gone from all of them.
*/
int
d_neo4j_list_properties(
    struct dj_neo4j*        _db,
    const char*             _label,
    unsigned                _flags,
    struct dj_db_name_list* _names
)
{
    const int result = d_internal_check(_db,
                                        (_names != NULL));

    if (result != 0)
    {
        return result;
    }

    if (!_label)
    {
        return d_neo4j_internal_names(_db,
                                      "CALL db.propertyKeys() "
                                      "YIELD propertyKey "
                                      "RETURN propertyKey "
                                      "ORDER BY propertyKey",
                                      NULL,
                                      0u,
                                      _names);
    }

    return d_neo4j_internal_namesf(_db,
                                   _names,
                                   (d_internal_on_relationships(_flags))
                                       ? "MATCH ()-[n:%I]->() "
                                         "UNWIND keys(n) AS key "
                                         "RETURN DISTINCT key ORDER BY key"
                                       : "MATCH (n:%I) UNWIND keys(n) AS key "
                                         "RETURN DISTINCT key ORDER BY key",
                                   _label);
}


//==============================================================================
// 5.  CONSTRAINTS
//==============================================================================

// 5.1    Existence
//------------------------------------------------------------------------------
/*
d_neo4j_has_constraint
  The _s form, with every failure read as "no".
*/
bool
d_neo4j_has_constraint(
    struct dj_neo4j* _db,
    const char*      _name
)
{
    bool exists = false;

    return ( (d_neo4j_has_constraint_s(_db,
                                       _name,
                                       &exists) == 0) &&
             (exists) );
}

/*
d_neo4j_has_constraint_s
  By the exact name.
*/
int
d_neo4j_has_constraint_s(
    struct dj_neo4j* _db,
    const char*      _name,
    bool*            _exists
)
{
    return d_neo4j_internal_has(_db,
                                "SHOW CONSTRAINTS YIELD name "
                                "WHERE name = $name RETURN count(*)",
                                _name,
                                _exists);
}

// 5.2    Creating and dropping
//------------------------------------------------------------------------------
/*
d_neo4j_create_constraint
  A name for the server to make is one that is not written.
*/
int
d_neo4j_create_constraint(
    struct dj_neo4j* _db,
    const char*      _name,
    const char*      _label,
    const char*      _requirement,
    unsigned         _flags
)
{
    const bool        related = d_internal_on_relationships(_flags);
    const char* const maybe   = d_internal_unless_there(_flags);
    const int         result  = d_internal_check(_db,
                                                 ( (_label) &&
                                                   (_requirement) ));

    if (result != 0)
    {
        return result;
    }

    return (_name) ? d_neo4j_execf(_db,
                                   (related) ? "CREATE CONSTRAINT %I%s "
                                               "FOR ()-[r:%I]-() REQUIRE %s"
                                             : "CREATE CONSTRAINT %I%s "
                                               "FOR (n:%I) REQUIRE %s",
                                   _name,
                                   maybe,
                                   _label,
                                   _requirement)
                   : d_neo4j_execf(_db,
                                   (related) ? "CREATE CONSTRAINT%s "
                                               "FOR ()-[r:%I]-() REQUIRE %s"
                                             : "CREATE CONSTRAINT%s "
                                               "FOR (n:%I) REQUIRE %s",
                                   maybe,
                                   _label,
                                   _requirement);
}

/*
d_neo4j_drop_constraint
  The index it owns goes with it.
*/
int
d_neo4j_drop_constraint(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _flags
)
{
    return d_internal_drop(_db,
                           _name,
                           _flags,
                           true);
}

// 5.3    Listing
//------------------------------------------------------------------------------
/*
d_neo4j_list_constraints
  Those of one label, or all.
*/
int
d_neo4j_list_constraints(
    struct dj_neo4j*        _db,
    const char*             _label,
    unsigned                _flags,
    struct dj_db_name_list* _names
)
{
    const int result = d_internal_check(_db,
                                        (_names != NULL));

    if (result != 0)
    {
        return result;
    }

    return d_internal_show(_db,
                           "SHOW CONSTRAINTS YIELD name "
                           "RETURN name ORDER BY name",
                           "SHOW CONSTRAINTS "
                           "YIELD name, entityType, labelsOrTypes "
                           "WHERE entityType = $entity "
                           "AND $label IN labelsOrTypes "
                           "RETURN name ORDER BY name",
                           _label,
                           _flags,
                           _names,
                           NULL);
}

/*
d_neo4j_describe_constraints
  The columns named, since what SHOW gives by itself differs between releases.
*/
int
d_neo4j_describe_constraints(
    struct dj_neo4j*   _db,
    const char*        _label,
    unsigned           _flags,
    struct dj_db_rows* _rows
)
{
    const int result = d_internal_check(_db,
                                        (_rows != NULL));

    if (result != 0)
    {
        return result;
    }

    return d_internal_show(
               _db,
               "SHOW CONSTRAINTS YIELD name, type, entityType, "
               "labelsOrTypes, properties, ownedIndex, createStatement "
               "RETURN name, type, entityType, labelsOrTypes, properties, "
               "ownedIndex, createStatement ORDER BY name",
               "SHOW CONSTRAINTS YIELD name, type, entityType, "
               "labelsOrTypes, properties, ownedIndex, createStatement "
               "WHERE entityType = $entity "
               "AND $label IN labelsOrTypes "
               "RETURN name, type, entityType, labelsOrTypes, properties, "
               "ownedIndex, createStatement ORDER BY name",
               _label,
               _flags,
               NULL,
               _rows);
}


//==============================================================================
// 6.  INDEXES
//==============================================================================

// 6.1    Existence
//------------------------------------------------------------------------------
/*
d_neo4j_has_index
  The _s form, with every failure read as "no".
*/
bool
d_neo4j_has_index(
    struct dj_neo4j* _db,
    const char*      _name
)
{
    bool exists = false;

    return ( (d_neo4j_has_index_s(_db,
                                  _name,
                                  &exists) == 0) &&
             (exists) );
}

/*
d_neo4j_has_index_s
  By the exact name.
*/
int
d_neo4j_has_index_s(
    struct dj_neo4j* _db,
    const char*      _name,
    bool*            _exists
)
{
    return d_neo4j_internal_has(_db,
                                "SHOW INDEXES YIELD name "
                                "WHERE name = $name RETURN count(*)",
                                _name,
                                _exists);
}

// 6.2    Creating and dropping
//------------------------------------------------------------------------------
/*
d_neo4j_create_index
  Full text alone writes its properties as a list, after EACH.
*/
int
d_neo4j_create_index(
    struct dj_neo4j* _db,
    const char*      _name,
    const char*      _label,
    const char*      _properties,
    const char*      _options,
    unsigned         _flags
)
{
    const bool        related = d_internal_on_relationships(_flags);
    const bool        words   = ((_flags & D_NEO4J_INDEX_FULLTEXT) != 0u);
    const char* const maybe   = d_internal_unless_there(_flags);
    const char*       kind    = "";
    size_t            kinds   = 0u;
    const int         result  = d_internal_check(_db,
                                                 ( (_label) &&
                                                   (_properties) ));

    if (result != 0)
    {
        return result;
    }

    for (size_t i = 0u;
         i < (sizeof(dj_internal_index_kinds) /
              sizeof(dj_internal_index_kinds[0]));
         ++i)
    {
        if ((_flags & dj_internal_index_kinds[i].flag) != 0u)
        {
            kind = dj_internal_index_kinds[i].word;
            ++kinds;
        }
    }

    if (kinds > 1u)
    {
        return d_neo4j_internal_fail(
                   _db,
                   D_DB_INVALID_ARGUMENT,
                   "an index is of one kind; the flags name %lu",
                   (unsigned long)kinds);
    }

    // a name for the server to make is one that is not written
    return (_name) ? d_neo4j_execf(_db,
                                   (related) ? "CREATE %sINDEX %I%s "
                                               "FOR ()-[r:%I]-() ON %s%s%s%s%s"
                                             : "CREATE %sINDEX %I%s "
                                               "FOR (n:%I) ON %s%s%s%s%s",
                                   kind,
                                   _name,
                                   maybe,
                                   _label,
                                   (words) ? "EACH [" : "(",
                                   _properties,
                                   (words) ? "]" : ")",
                                   (_options) ? " OPTIONS " : "",
                                   (_options) ? _options : "")
                   : d_neo4j_execf(_db,
                                   (related) ? "CREATE %sINDEX%s "
                                               "FOR ()-[r:%I]-() ON %s%s%s%s%s"
                                             : "CREATE %sINDEX%s "
                                               "FOR (n:%I) ON %s%s%s%s%s",
                                   kind,
                                   maybe,
                                   _label,
                                   (words) ? "EACH [" : "(",
                                   _properties,
                                   (words) ? "]" : ")",
                                   (_options) ? " OPTIONS " : "",
                                   (_options) ? _options : "");
}

/*
d_neo4j_drop_index
  As a constraint; one that a constraint owns the server refuses to drop.
*/
int
d_neo4j_drop_index(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _flags
)
{
    return d_internal_drop(_db,
                           _name,
                           _flags,
                           false);
}

// 6.3    Waiting
//------------------------------------------------------------------------------
/*
d_neo4j_await_indexes
  The server's procedures wait, not the layer.
*/
int
d_neo4j_await_indexes(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _seconds
)
{
    const struct dj_neo4j_entry of[2] =
    {
        { "seconds", d_neo4j_value_integer((int64_t)_seconds) },
        { "name",    d_neo4j_value_string(_name) }
    };

    return (_name) ? d_neo4j_exec_params(_db,
                                         "CALL db.awaitIndex($name, $seconds)",
                                         of,
                                         2u)
                   : d_neo4j_exec_params(_db,
                                         "CALL db.awaitIndexes($seconds)",
                                         of,
                                         1u);
}

// 6.4    Listing
//------------------------------------------------------------------------------
/*
d_neo4j_list_indexes
  Those of one label, or all.
*/
int
d_neo4j_list_indexes(
    struct dj_neo4j*        _db,
    const char*             _label,
    unsigned                _flags,
    struct dj_db_name_list* _names
)
{
    const int result = d_internal_check(_db,
                                        (_names != NULL));

    if (result != 0)
    {
        return result;
    }

    return d_internal_show(_db,
                           "SHOW INDEXES YIELD name "
                           "RETURN name ORDER BY name",
                           "SHOW INDEXES "
                           "YIELD name, entityType, labelsOrTypes "
                           "WHERE entityType = $entity "
                           "AND $label IN labelsOrTypes "
                           "RETURN name ORDER BY name",
                           _label,
                           _flags,
                           _names,
                           NULL);
}

/*
d_neo4j_describe_indexes
  The columns named, as a constraint's.
*/
int
d_neo4j_describe_indexes(
    struct dj_neo4j*   _db,
    const char*        _label,
    unsigned           _flags,
    struct dj_db_rows* _rows
)
{
    const int result = d_internal_check(_db,
                                        (_rows != NULL));

    if (result != 0)
    {
        return result;
    }

    return d_internal_show(
               _db,
               "SHOW INDEXES YIELD name, type, entityType, labelsOrTypes, "
               "properties, state, populationPercent, owningConstraint, "
               "createStatement "
               "RETURN name, type, entityType, labelsOrTypes, properties, "
               "state, populationPercent, owningConstraint, "
               "createStatement ORDER BY name",
               "SHOW INDEXES YIELD name, type, entityType, labelsOrTypes, "
               "properties, state, populationPercent, owningConstraint, "
               "createStatement "
               "WHERE entityType = $entity "
               "AND $label IN labelsOrTypes "
               "RETURN name, type, entityType, labelsOrTypes, properties, "
               "state, populationPercent, owningConstraint, "
               "createStatement ORDER BY name",
               _label,
               _flags,
               NULL,
               _rows);
}

#else


//==============================================================================
// WITHOUT SOCKETS
//==============================================================================
// Built as stubs (D_CFG_NEO4J 0), no server can be asked: each function reports
// D_DB_UNSUPPORTED, or answers as it would without a handle.

/*
d_neo4j_has_label
  Without a server there is nothing: `false`.
*/
bool
d_neo4j_has_label(
    struct dj_neo4j* _db,
    const char*      _label
)
{
    (void)_db;
    (void)_label;

    return false;
}

/*
d_neo4j_has_label_s
  Without a server, no and D_DB_UNSUPPORTED.
*/
int
d_neo4j_has_label_s(
    struct dj_neo4j* _db,
    const char*      _label,
    bool*            _exists
)
{
    (void)_db;
    (void)_label;

    if (_exists)
    {
        *_exists = false;
    }

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_list_labels
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_list_labels(
    struct dj_neo4j*        _db,
    struct dj_db_name_list* _names
)
{
    (void)_db;
    (void)_names;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_count_nodes
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_count_nodes(
    struct dj_neo4j* _db,
    const char*      _label,
    int64_t*         _count
)
{
    (void)_db;
    (void)_label;
    (void)_count;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_delete_nodes
  Without a server, none and D_DB_UNSUPPORTED.
*/
int
d_neo4j_delete_nodes(
    struct dj_neo4j* _db,
    const char*      _label,
    int64_t*         _deleted
)
{
    (void)_db;
    (void)_label;

    if (_deleted)
    {
        *_deleted = 0;
    }

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_has_relationship_type
  Without a server there is nothing: `false`.
*/
bool
d_neo4j_has_relationship_type(
    struct dj_neo4j* _db,
    const char*      _type
)
{
    (void)_db;
    (void)_type;

    return false;
}

/*
d_neo4j_has_relationship_type_s
  Without a server, no and D_DB_UNSUPPORTED.
*/
int
d_neo4j_has_relationship_type_s(
    struct dj_neo4j* _db,
    const char*      _type,
    bool*            _exists
)
{
    (void)_db;
    (void)_type;

    if (_exists)
    {
        *_exists = false;
    }

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_list_relationship_types
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_list_relationship_types(
    struct dj_neo4j*        _db,
    struct dj_db_name_list* _names
)
{
    (void)_db;
    (void)_names;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_count_relationships
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_count_relationships(
    struct dj_neo4j* _db,
    const char*      _type,
    int64_t*         _count
)
{
    (void)_db;
    (void)_type;
    (void)_count;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_delete_relationships
  Without a server, none and D_DB_UNSUPPORTED.
*/
int
d_neo4j_delete_relationships(
    struct dj_neo4j* _db,
    const char*      _type,
    int64_t*         _deleted
)
{
    (void)_db;
    (void)_type;

    if (_deleted)
    {
        *_deleted = 0;
    }

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_has_property
  Without a server there is nothing: `false`.
*/
bool
d_neo4j_has_property(
    struct dj_neo4j* _db,
    const char*      _label,
    const char*      _property,
    unsigned         _flags
)
{
    (void)_db;
    (void)_label;
    (void)_property;
    (void)_flags;

    return false;
}

/*
d_neo4j_has_property_s
  Without a server, no and D_DB_UNSUPPORTED.
*/
int
d_neo4j_has_property_s(
    struct dj_neo4j* _db,
    const char*      _label,
    const char*      _property,
    unsigned         _flags,
    bool*            _exists
)
{
    (void)_db;
    (void)_label;
    (void)_property;
    (void)_flags;

    if (_exists)
    {
        *_exists = false;
    }

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_list_properties
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_list_properties(
    struct dj_neo4j*        _db,
    const char*             _label,
    unsigned                _flags,
    struct dj_db_name_list* _names
)
{
    (void)_db;
    (void)_label;
    (void)_flags;
    (void)_names;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_has_constraint
  Without a server there is nothing: `false`.
*/
bool
d_neo4j_has_constraint(
    struct dj_neo4j* _db,
    const char*      _name
)
{
    (void)_db;
    (void)_name;

    return false;
}

/*
d_neo4j_has_constraint_s
  Without a server, no and D_DB_UNSUPPORTED.
*/
int
d_neo4j_has_constraint_s(
    struct dj_neo4j* _db,
    const char*      _name,
    bool*            _exists
)
{
    (void)_db;
    (void)_name;

    if (_exists)
    {
        *_exists = false;
    }

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_create_constraint
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_create_constraint(
    struct dj_neo4j* _db,
    const char*      _name,
    const char*      _label,
    const char*      _requirement,
    unsigned         _flags
)
{
    (void)_db;
    (void)_name;
    (void)_label;
    (void)_requirement;
    (void)_flags;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_drop_constraint
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_drop_constraint(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _flags
)
{
    (void)_db;
    (void)_name;
    (void)_flags;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_list_constraints
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_list_constraints(
    struct dj_neo4j*        _db,
    const char*             _label,
    unsigned                _flags,
    struct dj_db_name_list* _names
)
{
    (void)_db;
    (void)_label;
    (void)_flags;
    (void)_names;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_describe_constraints
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_describe_constraints(
    struct dj_neo4j*   _db,
    const char*        _label,
    unsigned           _flags,
    struct dj_db_rows* _rows
)
{
    (void)_db;
    (void)_label;
    (void)_flags;
    (void)_rows;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_has_index
  Without a server there is nothing: `false`.
*/
bool
d_neo4j_has_index(
    struct dj_neo4j* _db,
    const char*      _name
)
{
    (void)_db;
    (void)_name;

    return false;
}

/*
d_neo4j_has_index_s
  Without a server, no and D_DB_UNSUPPORTED.
*/
int
d_neo4j_has_index_s(
    struct dj_neo4j* _db,
    const char*      _name,
    bool*            _exists
)
{
    (void)_db;
    (void)_name;

    if (_exists)
    {
        *_exists = false;
    }

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_create_index
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_create_index(
    struct dj_neo4j* _db,
    const char*      _name,
    const char*      _label,
    const char*      _properties,
    const char*      _options,
    unsigned         _flags
)
{
    (void)_db;
    (void)_name;
    (void)_label;
    (void)_properties;
    (void)_options;
    (void)_flags;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_drop_index
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_drop_index(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _flags
)
{
    (void)_db;
    (void)_name;
    (void)_flags;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_await_indexes
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_await_indexes(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _seconds
)
{
    (void)_db;
    (void)_name;
    (void)_seconds;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_list_indexes
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_list_indexes(
    struct dj_neo4j*        _db,
    const char*             _label,
    unsigned                _flags,
    struct dj_db_name_list* _names
)
{
    (void)_db;
    (void)_label;
    (void)_flags;
    (void)_names;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_describe_indexes
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_describe_indexes(
    struct dj_neo4j*   _db,
    const char*        _label,
    unsigned           _flags,
    struct dj_db_rows* _rows
)
{
    (void)_db;
    (void)_label;
    (void)_flags;
    (void)_rows;

    return D_DB_UNSUPPORTED;
}


#endif  // D_INTERNAL_NEO4J == 1
