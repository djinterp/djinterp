/*******************************************************************************
* djinterp [db]                                                   neo4j_schema.h
*
* What a database's graph is made of: its labels, relationship types and
* properties, and the constraints and the indexes on them.
*   LABELS AND TYPES. Neo4j has no tables. A node has any number of labels, a
* relationship one type, and either any properties. A label is there once a node
* has it and goes with the last that did, and so does a type with its
* relationships: there is nothing to create one with. Counting a label's nodes,
* or a type's relationships, reads a count the server keeps, however many there
* are.
*   CONSTRAINTS. One is on a label or a type and says what must hold, as Cypher
* writes it after REQUIRE, `n` being the node and `r` the relationship: "n.email
* IS UNIQUE", "(n.first, n.last) IS UNIQUE". An Enterprise server also has
* "n.born IS NOT NULL", "n.born IS :: DATE" and "(n.first, n.last) IS NODE KEY";
* a Community server refuses those, with
* D_NEO4J_ERROR_SCHEMA_CONSTRAINT_CREATION_FAILED. Uniqueness and keys come with
* an index of the constraint's name, which goes with the constraint alone.
*   INDEXES. One is on a label's or a type's properties, written "n.last,
* n.first" or, for relationships, "r.since", and serves equality, order and
* ranges unless a flag makes it one for text, points, full text or vectors. The
* server fills an index after its creation has returned; d_neo4j_await_indexes
* waits for that.
*   NAMES. A constraint or an index created without a name is given one by the
* server. The two share their names: an index cannot have a constraint's.
*   EXISTENCE. A create of what is there, by its name or by what it is on, fails
* with the server's code for which it is,
* D_NEO4J_ERROR_SCHEMA_INDEX_ALREADY_EXISTS and its like, all of the kind
* D_DB_VENDOR_KIND_CONSTRAINT. A drop of what is not is
* D_NEO4J_ERROR_SCHEMA_CONSTRAINT_NOT_FOUND or
* D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND, where the server itself says only that
* the drop failed. The flags make either a success.
*   TRANSACTIONS. Each of these runs in the open transaction, where there is
* one. A transaction that changes the schema may read, but not write data, and
* one that has written data cannot change the schema: the server refuses with
* D_NEO4J_ERROR_TRANSACTION_FORBIDDEN_DUE_TO_TRANSACTION_TYPE, which ends the
* transaction. Neo4j 5 also fails a transaction that asks after its indexes once
* it has created a constraint; ask before.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j_schema.h"
*     d_neo4j_create_constraint(db, "person_email", "Person",
*                               "n.email IS UNIQUE", D_DB_IF_NOT_EXISTS);
*     d_neo4j_create_index(db, "person_born", "Person", "n.born", NULL, 0);
*     d_neo4j_await_indexes(db, NULL, 60);
*
* OPTIONS
* -------
*   D_DB_IF_NOT_EXISTS and D_DB_IF_EXISTS make a create or a drop idempotent.
* D_NEO4J_RELATIONSHIPS says that the name given is a relationship type's and
* not a label's; D_NEO4J_INDEX_TEXT, _POINT, _FULLTEXT and _VECTOR say what an
* index is for.
*
* CONFIGURATION
* -------------
*   cfg_neo4j_common.h's D_CFG_NEO4J builds the layer as a client over net (1)
* or as stubs that answer D_DB_UNSUPPORTED (0), by default whether net has a
* socket backend.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j_schema.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FLAGS
    -----
    1.  What a name is of
         1.  D_NEO4J_RELATIONSHIPS
    2.  What an index is for
         1.  D_NEO4J_INDEX_<KIND>
2.  LABELS
    ------
    1.  Existence
    2.  Listing
    3.  Counting and deleting
3.  RELATIONSHIP TYPES
    ------------------
    1.  Existence
    2.  Listing
    3.  Counting and deleting
4.  PROPERTIES
    ----------
    1.  Existence
    2.  Listing
5.  CONSTRAINTS
    -----------
    1.  Existence
    2.  Creating and dropping
    3.  Listing
6.  INDEXES
    -------
    1.  Existence
    2.  Creating and dropping
    3.  Waiting
    4.  Listing
*/

#ifndef DJINTERP_C_DB_NEO4J_SCHEMA_H
#define DJINTERP_C_DB_NEO4J_SCHEMA_H 1

// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../db_common.h"            // D_DB_IF_*, D_DB_VENDOR_FLAGS, the lists
#include "./neo4j_common.h"          // dj_neo4j, the layer's results
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int64_t, INT64_MAX


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing.
#if defined(INT64_MAX)

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FLAGS
//==============================================================================

// 1.1    What a name is of
//------------------------------------------------------------------------------
// 1.1.1
// D_NEO4J_RELATIONSHIPS
//   constant: the name given is a relationship type's, not a label's.
#define D_NEO4J_RELATIONSHIPS   (D_DB_VENDOR_FLAGS << 0)

// 1.2    What an index is for
//------------------------------------------------------------------------------
// 1.2.1
// D_NEO4J_INDEX_<KIND>
//   constant: what an index created is for, one of them at most: _TEXT, texts
// that contain or end with another; _POINT, points within a distance or a box;
// _FULLTEXT, words, in one property or several; _VECTOR, the vectors nearest
// another. Without one, equality, order and ranges.
#define D_NEO4J_INDEX_TEXT      (D_DB_VENDOR_FLAGS << 1)
#define D_NEO4J_INDEX_POINT     (D_DB_VENDOR_FLAGS << 2)
#define D_NEO4J_INDEX_FULLTEXT  (D_DB_VENDOR_FLAGS << 3)
#define D_NEO4J_INDEX_VECTOR    (D_DB_VENDOR_FLAGS << 4)


//==============================================================================
// 2.  LABELS
//==============================================================================

// 2.1    Existence
//------------------------------------------------------------------------------
// existence - whether a node of the database has the label. has_x_s reports a
// failure, and writes false on one: the server's code, the connection's,
// D_NEO4J_LAYER_NO_MEMORY, or D_DB_INVALID_ARGUMENT for a NULL argument
bool
d_neo4j_has_label(
    struct dj_neo4j* _db,
    const char*      _label
) D_NOTHROW;

int
d_neo4j_has_label_s(
    struct dj_neo4j* _db,
    const char*      _label,
    bool*            _exists
) D_NOTHROW;

// 2.2    Listing
//------------------------------------------------------------------------------
/**
 * @brief Lists the labels the database's nodes have, sorted.
 *
 * @param[in,out] _db     the handle.
 * @param[out]    _names  receives the names; written only on success.
 * @return 0; the server's code; the connection's failure;
 *         D_NEO4J_LAYER_NO_MEMORY; or D_DB_INVALID_ARGUMENT for a `NULL`
 *         argument.
 * @post On success the caller releases `_names` with d_db_name_list_free.
 */
int
d_neo4j_list_labels(
    struct dj_neo4j*        _db,
    struct dj_db_name_list* _names
) D_NOTHROW;

// 2.3    Counting and deleting
//------------------------------------------------------------------------------
/**
 * @brief Counts the nodes that have a label.
 *
 * @param[in,out] _db     the handle.
 * @param[in]     _label  the label; `NULL` for every node of the database.
 * @param[out]    _count  receives how many; written only on success.
 * @return as d_neo4j_list_labels. A label there is none of counts 0.
 */
int
d_neo4j_count_nodes(
    struct dj_neo4j* _db,
    const char*      _label,
    int64_t*         _count
) D_NOTHROW;

/**
 * @brief Deletes the nodes that have a label, and every relationship of theirs.
 *
 * @note Outside a transaction they go some thousands at a time, each lot in a
 *       transaction of its own, so that a label of any size can be deleted; a
 *       failure leaves those before it deleted. Inside one they go together.
 *
 * @param[in,out] _db       the handle.
 * @param[in]     _label    the label.
 * @param[out]    _deleted  receives how many nodes went, on a failure too; may
 *                          be `NULL`.
 * @return as d_neo4j_list_labels.
 */
int
d_neo4j_delete_nodes(
    struct dj_neo4j* _db,
    const char*      _label,
    int64_t*         _deleted
) D_NOTHROW;


//==============================================================================
// 3.  RELATIONSHIP TYPES
//==============================================================================

// 3.1    Existence
//------------------------------------------------------------------------------
// existence - whether a relationship of the database has the type; has_x_s as a
// label's
bool
d_neo4j_has_relationship_type(
    struct dj_neo4j* _db,
    const char*      _type
) D_NOTHROW;

int
d_neo4j_has_relationship_type_s(
    struct dj_neo4j* _db,
    const char*      _type,
    bool*            _exists
) D_NOTHROW;

// 3.2    Listing
//------------------------------------------------------------------------------
/**
 * @brief Lists the types the database's relationships have, sorted.
 *
 * @param[in,out] _db     the handle.
 * @param[out]    _names  receives the names; written only on success.
 * @return as d_neo4j_list_labels.
 * @post On success the caller releases `_names` with d_db_name_list_free.
 */
int
d_neo4j_list_relationship_types(
    struct dj_neo4j*        _db,
    struct dj_db_name_list* _names
) D_NOTHROW;

// 3.3    Counting and deleting
//------------------------------------------------------------------------------
/**
 * @brief Counts the relationships of a type.
 *
 * @param[in,out] _db     the handle.
 * @param[in]     _type   the type; `NULL` for every relationship.
 * @param[out]    _count  receives how many; written only on success.
 * @return as d_neo4j_list_labels. A type there is none of counts 0.
 */
int
d_neo4j_count_relationships(
    struct dj_neo4j* _db,
    const char*      _type,
    int64_t*         _count
) D_NOTHROW;

/**
 * @brief Deletes the relationships of a type, as d_neo4j_delete_nodes does a
 *        label's nodes; the nodes at their ends stay.
 *
 * @param[in,out] _db       the handle.
 * @param[in]     _type     the type.
 * @param[out]    _deleted  receives how many went, on a failure too; may be
 *                          `NULL`.
 * @return as d_neo4j_list_labels.
 */
int
d_neo4j_delete_relationships(
    struct dj_neo4j* _db,
    const char*      _type,
    int64_t*         _deleted
) D_NOTHROW;


//==============================================================================
// 4.  PROPERTIES
//==============================================================================

// 4.1    Existence
//------------------------------------------------------------------------------
// existence - whether a node of the label, or, where _flags has
// D_NEO4J_RELATIONSHIPS, a relationship of the type, has the property; has_x_s
// as a label's. Without an index on the property the server looks at each until
// it finds one
bool
d_neo4j_has_property(
    struct dj_neo4j* _db,
    const char*      _label,
    const char*      _property,
    unsigned         _flags
) D_NOTHROW;

int
d_neo4j_has_property_s(
    struct dj_neo4j* _db,
    const char*      _label,
    const char*      _property,
    unsigned         _flags,
    bool*            _exists
) D_NOTHROW;

// 4.2    Listing
//------------------------------------------------------------------------------
/**
 * @brief Lists the properties a label's nodes have between them, sorted.
 *
 * @note The server looks at every one of them. No node need have all, and one
 *       property may hold values of several types.
 *
 * @param[in,out] _db     the handle.
 * @param[in]     _label  the label, or, with D_NEO4J_RELATIONSHIPS, the type;
 *                        `NULL` for every name the database has ever had for a
 *                        property, which the server need not look for.
 * @param[in]     _flags  D_NEO4J_RELATIONSHIPS, or 0.
 * @param[out]    _names  receives the names; written only on success.
 * @return as d_neo4j_list_labels.
 * @post On success the caller releases `_names` with d_db_name_list_free.
 */
int
d_neo4j_list_properties(
    struct dj_neo4j*        _db,
    const char*             _label,
    unsigned                _flags,
    struct dj_db_name_list* _names
) D_NOTHROW;


//==============================================================================
// 5.  CONSTRAINTS
//==============================================================================

// 5.1    Existence
//------------------------------------------------------------------------------
// existence - whether the database has a constraint of the name; has_x_s as a
// label's
bool
d_neo4j_has_constraint(
    struct dj_neo4j* _db,
    const char*      _name
) D_NOTHROW;

int
d_neo4j_has_constraint_s(
    struct dj_neo4j* _db,
    const char*      _name,
    bool*            _exists
) D_NOTHROW;

// 5.2    Creating and dropping
//------------------------------------------------------------------------------
/**
 * @brief Creates a constraint, once every node or relationship there is keeps
 *        it.
 *
 * @param[in,out] _db           the handle.
 * @param[in]     _name         its name; `NULL` for one the server makes.
 * @param[in]     _label        the label it is on, or, with
 *                              D_NEO4J_RELATIONSHIPS, the type.
 * @param[in]     _requirement  what must hold, as Cypher; `n` is the node, and
 *                              `r` the relationship.
 * @param[in]     _flags        D_DB_IF_NOT_EXISTS, D_NEO4J_RELATIONSHIPS.
 * @return 0; the server's code, D_NEO4J_ERROR_SCHEMA_CONSTRAINT_CREATION_FAILED
 *         where something does not keep it, or this edition does not have it;
 *         the connection's failure; D_NEO4J_LAYER_NO_MEMORY; or
 *         D_DB_INVALID_ARGUMENT for a `NULL` argument but `_name`.
 */
int
d_neo4j_create_constraint(
    struct dj_neo4j* _db,
    const char*      _name,
    const char*      _label,
    const char*      _requirement,
    unsigned         _flags
) D_NOTHROW;

// drops the constraint of the name, and the index that came with it; one that
// is not there is D_NEO4J_ERROR_SCHEMA_CONSTRAINT_NOT_FOUND, unless _flags has
// D_DB_IF_EXISTS. Otherwise as d_neo4j_list_labels
int
d_neo4j_drop_constraint(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _flags
) D_NOTHROW;

// 5.3    Listing
//------------------------------------------------------------------------------
/**
 * @brief Lists the constraints on a label by name, sorted.
 *
 * @param[in,out] _db     the handle.
 * @param[in]     _label  the label, or, with D_NEO4J_RELATIONSHIPS, the type;
 *                        `NULL` for every constraint of the database.
 * @param[in]     _flags  D_NEO4J_RELATIONSHIPS, or 0.
 * @param[out]    _names  receives the names; written only on success.
 * @return as d_neo4j_list_labels.
 * @post On success the caller releases `_names` with d_db_name_list_free.
 */
int
d_neo4j_list_constraints(
    struct dj_neo4j*        _db,
    const char*             _label,
    unsigned                _flags,
    struct dj_db_name_list* _names
) D_NOTHROW;

/**
 * @brief Describes the constraints on a label, a row each, sorted by name.
 *
 * @note The columns are the server's, in this order: name, type, entityType,
 *       labelsOrTypes, properties, ownedIndex, propertyType and
 *       createStatement, the Cypher that would make it again. Lists are written
 *       as JSON. What the types are called differs between releases.
 *
 * @param[in,out] _db     the handle.
 * @param[in]     _label  as d_neo4j_list_constraints'.
 * @param[in]     _flags  as d_neo4j_list_constraints'.
 * @param[out]    _rows   receives the rows; written only on success.
 * @return as d_neo4j_list_labels.
 * @post On success the caller releases `_rows` with d_db_rows_free.
 */
int
d_neo4j_describe_constraints(
    struct dj_neo4j*   _db,
    const char*        _label,
    unsigned           _flags,
    struct dj_db_rows* _rows
) D_NOTHROW;


//==============================================================================
// 6.  INDEXES
//==============================================================================

// 6.1    Existence
//------------------------------------------------------------------------------
// existence - whether the database has an index of the name, one that came with
// a constraint among them; has_x_s as a label's
bool
d_neo4j_has_index(
    struct dj_neo4j* _db,
    const char*      _name
) D_NOTHROW;

int
d_neo4j_has_index_s(
    struct dj_neo4j* _db,
    const char*      _name,
    bool*            _exists
) D_NOTHROW;

// 6.2    Creating and dropping
//------------------------------------------------------------------------------
/**
 * @brief Creates an index, which the server then fills (6.3).
 *
 * @param[in,out] _db          the handle.
 * @param[in]     _name        its name; `NULL` for one the server makes.
 * @param[in]     _label       the label it is on, or, with
 *                             D_NEO4J_RELATIONSHIPS, the type.
 * @param[in]     _properties  the properties, as Cypher: "n.last, n.first"; a
 *                             relationship is `r`. Several are for ranges and
 *                             for full text.
 * @param[in]     _options     a Cypher map, or `NULL`: a vector index's
 *                             "{indexConfig: {`vector.dimensions`: 384}}", a
 *                             full-text one's analyzer.
 * @param[in]     _flags       D_DB_IF_NOT_EXISTS, D_NEO4J_RELATIONSHIPS and one
 *                             D_NEO4J_INDEX_<KIND>.
 * @return as d_neo4j_create_constraint; D_DB_INVALID_ARGUMENT also for more
 *         kinds than one.
 */
int
d_neo4j_create_index(
    struct dj_neo4j* _db,
    const char*      _name,
    const char*      _label,
    const char*      _properties,
    const char*      _options,
    unsigned         _flags
) D_NOTHROW;

// drops the index of the name; one that is not there is
// D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND, unless _flags has D_DB_IF_EXISTS, and
// one that came with a constraint D_NEO4J_ERROR_SCHEMA_INDEX_DROP_FAILED.
// Otherwise as d_neo4j_list_labels
int
d_neo4j_drop_index(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _flags
) D_NOTHROW;

// 6.3    Waiting
//------------------------------------------------------------------------------
/**
 * @brief Waits until an index is filled, and so is used.
 *
 * @param[in,out] _db       the handle.
 * @param[in]     _name     the index; `NULL` for every one of the database.
 * @param[in]     _seconds  the longest to wait.
 * @return as d_neo4j_list_labels; the server's code where the time runs out, or
 *         where an index could not be filled; and
 *         D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND for one that is not there.
 */
int
d_neo4j_await_indexes(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _seconds
) D_NOTHROW;

// 6.4    Listing
//------------------------------------------------------------------------------
/**
 * @brief Lists the indexes on a label by name, sorted.
 *
 * @param[in,out] _db     the handle.
 * @param[in]     _label  the label, or, with D_NEO4J_RELATIONSHIPS, the type;
 *                        `NULL` for every index of the database, the two that
 *                        find labels and types themselves among them.
 * @param[in]     _flags  D_NEO4J_RELATIONSHIPS, or 0.
 * @param[out]    _names  receives the names; written only on success.
 * @return as d_neo4j_list_labels.
 * @post On success the caller releases `_names` with d_db_name_list_free.
 */
int
d_neo4j_list_indexes(
    struct dj_neo4j*        _db,
    const char*             _label,
    unsigned                _flags,
    struct dj_db_name_list* _names
) D_NOTHROW;

/**
 * @brief Describes the indexes on a label, a row each, sorted by name.
 *
 * @note The columns are the server's, in this order: name, type, entityType,
 *       labelsOrTypes, properties, state, populationPercent, owningConstraint
 *       and createStatement, the Cypher that would make it again. Lists are
 *       written as JSON.
 *
 * @param[in,out] _db     the handle.
 * @param[in]     _label  as d_neo4j_list_indexes'.
 * @param[in]     _flags  as d_neo4j_list_indexes'.
 * @param[out]    _rows   receives the rows; written only on success.
 * @return as d_neo4j_list_labels.
 * @post On success the caller releases `_rows` with d_db_rows_free.
 */
int
d_neo4j_describe_indexes(
    struct dj_neo4j*   _db,
    const char*        _label,
    unsigned           _flags,
    struct dj_db_rows* _rows
) D_NOTHROW;

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_DB_NEO4J_SCHEMA_H
