/*******************************************************************************
* djinterp [db]                                                        neo4j.hpp
*
* djinterp Neo4j connection module.
*   The Neo4j connection, DNeo4jConnection, over the Neo4j layer's C++ face
* (modules/db/cpp/neo4j/neo4j_face.hpp), whose handle it holds: every operation
* is the layer's, and core/db adds failures as values, result sets that outlive
* their query, prepared statements, streams, and the pool.
*   Neo4j's language is Cypher: execute_query, execute_update and execute take a
* statement of it, with parameters by name in a DParameterMap where it has some,
* and a record comes back as a row. A value core/db has no type for, a date, a
* point, a list, a node, comes as the text or the JSON d_neo4j_value_format
* writes.
*   A statement is prepared here, not at the server, which keeps its plans by
* their text: DNeo4jStatement holds the text, finds its parameters and keeps
* what is bound to them, by name or by place, in the order they first appear.
* stream_query reads a page of records at a time, as the server makes them.
*   What a database holds is asked for, made and dropped as every vendor's:
* labels, relationship types, constraints, indexes. neo4j_table.hpp's
* DNeo4jTable is a table over a label.
*     DNeo4jConnection (this file)
*       -> DDatabaseConnection<DNeo4jConnection, DDatabaseType::neo4j>
*         -> DConnectionTemplate<DNeo4jConnection, DDatabaseType::neo4j>
*           -> DConnection<DNeo4jConnection>
*   Neo4j reads what is committed, whatever level is asked, and nests no
* transactions, so there are no isolation levels and no savepoints; what does
* not block is refused, since the layer waits (the _async operations). What
* core/db does not repeat, run_layer and get_face reach.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/neo4j/neo4j.hpp"
*     using namespace djinterp::db;
*     neo4j::DNeo4jConnectConfig config("neo4j://localhost:7687");
*     config.m_base.m_username = "neo4j";
*     config.m_base.m_password = password;
*     neo4j::DNeo4jConnection db(config);
*     db.connect();
*     db.execute_update("CREATE (:Person {name: $name, born: $born})",
*                       { { "name", std::string("Ada") }, { "born", 1815 } });
*     auto found = db.execute_query("MATCH (p:Person) RETURN p.name, p.born");
*     db.disconnect();
*
*   Link neo4j.cpp, database.cpp, database_statement.cpp and the Neo4j layer.
*
* OPTIONS
* -------
*   DNeo4jConnectConfig (neo4j_options.hpp): the address, TLS, how to sign in,
* the fetch size, what the connection is for, and the bookmarks its first
* transaction waits for.
*
* CONFIGURATION
* -------------
*   C++17, below which the header compiles to nothing. The layer's knobs set up
* each connection (cfg_neo4j_connection.h).
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/neo4j/neo4j.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VALUES
    ------
    1.  To and from core/db's
         1.  neo4j_type_to_field_type
         2.  value_arg
         3.  value_of
         4.  parameters_of
2.  CHOICES
    -------
    1.  What the catalog takes
         1.  DNeo4jEntity
         2.  DNeo4jIndexKind
3.  THE LAYER
    ---------
    1.  Statements
         1.  DNeo4jStatement
    2.  The layer
         1.  DNeo4jLayer
    3.  Its templates
4.  THE CONNECTION
    --------------
    1.  Results
         1.  DNeo4jSummary
    2.  The class
         1.  DNeo4jConnection
5.  TRAITS
    ------
    1.  Capabilities
         1.  is_neo4j_connection
         2.  has_neo4j_labels
         3.  has_neo4j_schema
    2.  Concepts
         1.  neo4j_connection
*/

#ifndef DJINTERP_DB_NEO4J_HPP
#define DJINTERP_DB_NEO4J_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <chrono>       // std::chrono::milliseconds
#include <cstddef>      // std::size_t
#include <optional>     // std::optional
#include <string>       // std::string
#include <type_traits>  // std::is_base_of, std::void_t
#include <utility>      // std::declval
#include <vector>       // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../db_common.hpp"              // NS_NEO4J
#include "./neo4j_options.hpp"           // DNeo4jConnectConfig, DNeo4jAccess
#include "./neo4j_face.hpp"              // face::DNeo4j, the layer
#include "../db_failure.hpp"             // DFailure, DResult
#include "../database_connection.hpp"    // DDatabaseConnection
#include "../database_statement.hpp"  // DPreparedStatement, DBufferedResultSet


NS_DJINTERP
NS_DB
NS_NEO4J


//==============================================================================
// 1.  VALUES
//==============================================================================
// Neo4j's types are more than core/db's DValue has: what it has no type for
// crosses as text, lists and maps as JSON, a node as a JSON object.

// 1.1    To and from core/db's
//------------------------------------------------------------------------------
// 1.1.1
// neo4j_type_to_field_type
//   function: the DFieldType a value of one of Neo4j's types is read as.
inline
DFieldType
neo4j_type_to_field_type(
    enum dj_neo4j_type _type
) noexcept
{
    switch (_type)
    {
        case D_NEO4J_TYPE_NULL:            return DFieldType::null;
        case D_NEO4J_TYPE_BOOLEAN:         return DFieldType::boolean;
        case D_NEO4J_TYPE_INTEGER:         return DFieldType::big_integer;
        case D_NEO4J_TYPE_FLOAT:           return DFieldType::floating_point;
        case D_NEO4J_TYPE_BYTES:           return DFieldType::binary;
        case D_NEO4J_TYPE_STRING:          return DFieldType::string;
        case D_NEO4J_TYPE_LIST:
        case D_NEO4J_TYPE_VECTOR:          return DFieldType::array;
        case D_NEO4J_TYPE_MAP:
        case D_NEO4J_TYPE_NODE:
        case D_NEO4J_TYPE_RELATIONSHIP:
        case D_NEO4J_TYPE_PATH:            return DFieldType::json;
        case D_NEO4J_TYPE_DATE:            return DFieldType::date;
        case D_NEO4J_TYPE_TIME:
        case D_NEO4J_TYPE_LOCAL_TIME:      return DFieldType::time;
        case D_NEO4J_TYPE_DATE_TIME:       return DFieldType::timestamp;
        case D_NEO4J_TYPE_LOCAL_DATE_TIME: return DFieldType::datetime;
        case D_NEO4J_TYPE_UUID:            return DFieldType::uuid;
        case D_NEO4J_TYPE_DURATION:
        case D_NEO4J_TYPE_POINT:
        case D_NEO4J_TYPE_UNSUPPORTED:
        default:                           return DFieldType::custom;
    }
}

// 1.1.2
// value_arg
//   function: a DValue as a parameter takes it: a point in time as a
// ZONED DATETIME in UTC, bytes as a BYTE ARRAY, and every other as the type it
// is. It borrows the text and the bytes, which must outlive the call.
face::DNeo4jValueArg
value_arg(
    const DValue& _value
) noexcept;

// 1.1.3
// value_of
//   function: a value read as a DValue: a ZONED DATETIME as a point in time,
// and what DValue has no type for as the text d_neo4j_value_format writes; null
// for a view of nothing.
DValue
value_of(
    face::DNeo4jValueView _value
);

// 1.1.4
// parameters_of
//   function: a statement's parameters, by their names, as the layer takes
// them. They borrow the map, which must outlive them.
std::vector<face::DNeo4jParameter>
parameters_of(
    const DParameterMap& _parameters
);


//==============================================================================
// 2.  CHOICES
//==============================================================================

// 2.1    What the catalog takes
//------------------------------------------------------------------------------
// 2.1.1
// DNeo4jEntity
//   enum: whether a constraint, an index or a property is of the nodes that
// have a label, or of the relationships of a type.
enum class DNeo4jEntity
{
    node,
    relationship
};

// 2.1.2
// DNeo4jIndexKind
//   enum: the kinds of index Neo4j has (neo4j_schema.h, 6).
enum class DNeo4jIndexKind
{
    range,     // equality, ranges, prefixes and order
    text,      // text that contains or ends in another
    point,     // points, by distance and box
    fulltext,  // words, by an analyzer
    vector     // the nearest to a vector
};


//==============================================================================
// 3.  THE LAYER
//==============================================================================

// 3.1    Statements
//------------------------------------------------------------------------------
// 3.1.1
// DNeo4jStatement
//   class: a statement and what is bound to its parameters, as core/db's
// DPreparedStatement holds one. Its parameters are found in the text, `$name`,
// past strings, comments and quoted names, and have the places, from 1, that
// they first appear in; where every one is a number, `$1`, `$2`, the numbers
// are the places. A value bound is copied. One left unbound is not sent, and
// the server says which it misses (D_NEO4J_ERROR_STATEMENT_PARAMETER_MISSING).
// Not copyable; movable.
class DNeo4jStatement
{
public:
    DNeo4jStatement() noexcept;

    /**
     * @brief Makes a statement over an open handle; nothing is sent.
     *
     * @param[in] _db      the handle, which outlives the statement.
     * @param[in] _cypher  the text, whole.
     */
    DNeo4jStatement(
        struct ::dj_neo4j* _db,
        std::string        _cypher
    );

    ~DNeo4jStatement() = default;

    DNeo4jStatement(
        const DNeo4jStatement& _other
    ) = delete;

    DNeo4jStatement& operator=(
        const DNeo4jStatement& _other
    ) = delete;

    DNeo4jStatement(
        DNeo4jStatement&& _other
    ) noexcept;

    DNeo4jStatement& operator=(
        DNeo4jStatement&& _other
    ) noexcept;

    // binding - each keeps a copy of a value at a place, from 1, and returns 0;
    // D_DB_NOT_FOUND for a place there is not; D_NEO4J_LAYER_NO_MEMORY; or
    // D_DB_INVALID_ARGUMENT once the statement is ended
    int bind_null(
        std::size_t _index
    );

    int bind_bool(
        std::size_t _index,
        bool        _value
    );

    int bind_int64(
        std::size_t     _index,
        re_std::int64_t _value
    );

    int bind_double(
        std::size_t _index,
        double      _value
    );

    int bind_text(
        std::size_t      _index,
        face::DStringArg _text
    );

    int bind_blob(
        std::size_t _index,
        const void* _bytes,
        std::size_t _size
    );

    int bind_time_point(
        std::size_t                           _index,
        std::chrono::system_clock::time_point _value
    );

    int bind_neo4j(
        std::size_t                 _index,
        const face::DNeo4jValueArg& _value
    );

    // the parameters - how many; one's place by its name, or D_DB_NOT_FOUND;
    // and forgetting what is bound to them
    std::size_t parameter_count() const noexcept;

    int parameter_index(
        face::DStringArg _name,
        std::size_t&     _index
    ) const noexcept;

    int clear_bindings();

    // running - whole, for its rows; for what it changed, as
    // DNeo4jConnection::execute_update counts it; and by page: a cursor opened,
    // read and closed
    int execute_query(
        face::DRows& _rows
    );

    int execute_update(
        re_std::int64_t& _changes
    );

    int open_cursor();

    int fetch_rows(
        std::size_t  _max,
        face::DRows& _rows
    );

    int close_cursor() noexcept;

    // the statement - whether it is open, ended by finalize; its text; and the
    // handle it runs on, NULL once ended
    bool is_prepared() const noexcept;

    int finalize() noexcept;

    const std::string& text() const noexcept;

    struct ::dj_neo4j* handle() const noexcept;

    struct ::dj_neo4j* statement_connection() const noexcept;

private:
    // the parameters bound, as the layer takes them: into m_entries
    face::DNeo4jParametersArg m_bound();

    // m_place - whether the place is one that can be bound now
    int m_place(
        std::size_t _index
    ) const noexcept;

    struct ::dj_neo4j*                   m_db;
    std::string                          m_cypher;
    std::vector<std::string>             m_names;    // the parameters', by
                                                     // place
    std::vector<face::DNeo4jValue>       m_values;   // what is bound to each
    std::vector<struct ::dj_neo4j_entry> m_entries;  // what one run is given
    face::DNeo4jCursor                   m_cursor;   // a stream's
};

// 3.2    The layer
//------------------------------------------------------------------------------
// 3.2.1
// DNeo4jLayer
//   struct: the Neo4j layer, as core/db reads it: how a failure of its is said,
// and which mean that the connection is gone.
struct DNeo4jLayer
{
    using statement_face = DNeo4jStatement;
    using handle_type    = struct ::dj_neo4j*;

    // a time as text is UTC's
    static constexpr const char* utc_offset = "Z";

    // cursors share a connection
    static constexpr bool holds_connection = false;

    // connection_lost - whether a result says the connection is gone
    static
    bool connection_lost(
        int _result
    ) noexcept;

    // describe - a failure in words: the operation, the message, and the
    // server's name for it, or the layer's number
    static
    std::string describe(
        handle_type _db,
        const char* _operation,
        int         _result
    );

    // fail_as, fail - the failure itself, a connection's where the connection
    // is gone, whatever was running
    static
    DFailure fail_as(
        DFailureKind _kind,
        std::string  _message,
        int          _result
    );

    static
    DFailure fail(
        handle_type  _db,
        DFailureKind _kind,
        const char*  _operation,
        int          _result
    );
};

NS_END  // neo4j

// 3.3    Its templates
//------------------------------------------------------------------------------
// compiled once, in neo4j.cpp
extern template class DPreparedStatement<neo4j::DNeo4jLayer>;
extern template class DStreamingResultSet<neo4j::DNeo4jLayer>;

NS_NEO4J


//==============================================================================
// 4.  THE CONNECTION
//==============================================================================

// 4.1    Results
//------------------------------------------------------------------------------
// 4.1.1
// DNeo4jSummary
//   struct: what the server said of a statement (neo4j_query.h, 1.1.3), kept.
struct DNeo4jSummary
{
    enum dj_neo4j_query_type   m_type = D_NEO4J_QUERY_UNKNOWN;
    struct ::dj_neo4j_counters m_counters = {};
    std::string                m_database;        // the one it ran in
    re_std::int64_t            m_available = -1;  // milliseconds until its
                                                  // first record; -1: not said
    re_std::int64_t            m_consumed  = -1;  // until its last
    std::string                m_metadata;        // what the server said, as
                                                  // JSON
};

// 4.2    The class
//------------------------------------------------------------------------------
// 4.2.1
// DNeo4jConnection
//   class: a connection to a Neo4j server: DDatabaseConnection's operations
// over the layer's, and Neo4j's own. Every member that can fail returns a
// DResult, and a text with a NUL in it is refused before the layer sees it, but
// for a value's. A transaction that failed is over but for its rollback. Not
// copyable; movable, the one moved from disconnected.
class DNeo4jConnection : public DDatabaseConnection<DNeo4jConnection,
                                                    DDatabaseType::neo4j>
{
public:
    using base_type      = DDatabaseConnection<DNeo4jConnection,
                                               DDatabaseType::neo4j>;
    using layer_type     = DNeo4jLayer;
    using statement_type = DPreparedStatement<DNeo4jLayer>;

    using base_type::begin_transaction;
    using base_type::execute_query;
    using base_type::execute_update;

    DNeo4jConnection();

    explicit
    DNeo4jConnection(
        const DConnectionConfig& _config
    );

    explicit
    DNeo4jConnection(
        const DNeo4jConnectConfig& _config
    );

    explicit
    DNeo4jConnection(
        const std::string& _uri
    );

    ~DNeo4jConnection();

    DNeo4jConnection(
        const DNeo4jConnection& _other
    ) = delete;

    DNeo4jConnection& operator=(
        const DNeo4jConnection& _other
    ) = delete;

    DNeo4jConnection(
        DNeo4jConnection&& _other
    ) noexcept = default;

    DNeo4jConnection& operator=(
        DNeo4jConnection&& _other
    ) noexcept = default;

    /**
     * @brief Opens the connection over one the program made, as d_neo4j_adopt
     *        does, in place of the address.
     *
     * @param[in] _transport  the connection, open and blocking, which outlives
     *                        this one.
     * @param[in] _owned      whether disconnect closes it as well.
     * @return nothing; or connect's failure.
     * @post On failure `_transport` is the caller's still. A reconnect goes to
     *       the configured address.
     */
    D_NODISCARD DResult<void> adopt(
        struct ::dj_net_connection* _transport,
        bool                        _owned
    );

    // statements - with parameters by name; execute_update returns what the
    // statement changed: the nodes and relationships it made and deleted, or,
    // where there are none, the properties it set, the labels it put on and
    // took off, or the constraints and indexes it made and dropped
    D_NODISCARD DResult<DBufferedResultSet> execute_query(
        const std::string&   _cypher,
        const DParameterMap& _parameters
    );

    D_NODISCARD DResult<re_std::int64_t> execute_update(
        const std::string&   _cypher,
        const DParameterMap& _parameters
    );

    // get_summary - what the server said of the latest statement; the failure
    // D_DB_NOT_FOUND before any
    D_NODISCARD DResult<DNeo4jSummary> get_summary() const;

    // begin_transaction - for reading alone, or with a limit on how long it may
    // take, 0 being the server's own
    D_NODISCARD DResult<void> begin_transaction(
        DNeo4jAccess              _access,
        std::chrono::milliseconds _timeout = std::chrono::milliseconds(0)
    );

    bool in_failed_transaction() const noexcept;

    // databases - one's being there; listed; made and dropped, which the
    // Community edition refuses; the one the statements that follow run in, ""
    // being the user's own; and the one in use by its own name
    D_NODISCARD DResult<bool> has_database(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<std::vector<std::string>> list_databases() const;

    D_NODISCARD DResult<void> create_database(
        const std::string& _name,
        bool               _if_not_exists = true
    );

    D_NODISCARD DResult<void> drop_database(
        const std::string& _name,
        bool               _if_exists = true
    );

    D_NODISCARD DResult<void> use_database(
        const std::string& _name
    );

    D_NODISCARD DResult<std::string> get_current_database() const;

    // labels - a label is there while a node has it; count_nodes counts every
    // node for ""; delete_nodes deletes those of one, with their relationships,
    // and returns how many there were. Outside a transaction it deletes some
    // thousands at a time, however many there are, so that a failure leaves
    // those before it deleted
    D_NODISCARD DResult<bool> has_label(
        const std::string& _label
    ) const;

    D_NODISCARD DResult<std::vector<std::string>> list_labels() const;

    D_NODISCARD DResult<re_std::int64_t> count_nodes(
        const std::string& _label = ""
    ) const;

    D_NODISCARD DResult<re_std::int64_t> delete_nodes(
        const std::string& _label
    );

    // relationship types - as labels
    D_NODISCARD DResult<bool> has_relationship_type(
        const std::string& _type
    ) const;

    D_NODISCARD DResult<std::vector<std::string>> list_relationship_types() const;

    D_NODISCARD DResult<re_std::int64_t> count_relationships(
        const std::string& _type = ""
    ) const;

    D_NODISCARD DResult<re_std::int64_t> delete_relationships(
        const std::string& _type
    );

    // properties - of the nodes with a label, or the relationships of a type;
    // list_properties lists every name the database has for ""
    D_NODISCARD DResult<bool> has_property(
        const std::string& _label,
        const std::string& _property,
        DNeo4jEntity       _of       = DNeo4jEntity::node
    ) const;

    D_NODISCARD DResult<std::vector<std::string>> list_properties(
        const std::string& _label = "",
        DNeo4jEntity       _of    = DNeo4jEntity::node
    ) const;

    // constraints - `_requirement` is what comes after REQUIRE, of the node `n`
    // or the relationship `r`: "n.id IS UNIQUE". A name of "" has the server
    // name it, and a label of "" lists them all
    D_NODISCARD DResult<bool> has_constraint(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<void> create_constraint(
        const std::string& _name,
        const std::string& _label,
        const std::string& _requirement,
        bool               _if_not_exists = true,
        DNeo4jEntity       _of            = DNeo4jEntity::node
    );

    D_NODISCARD DResult<void> drop_constraint(
        const std::string& _name,
        bool               _if_exists = true
    );

    D_NODISCARD DResult<std::vector<std::string>> list_constraints(
        const std::string& _label = "",
        DNeo4jEntity       _of    = DNeo4jEntity::node
    ) const;

    D_NODISCARD DResult<DBufferedResultSet> describe_constraints(
        const std::string& _label = "",
        DNeo4jEntity       _of    = DNeo4jEntity::node
    ) const;

    // indexes - `_properties` are written as Cypher does, "n.a, n.b";
    // `_options` is a map of them, "{indexConfig: {...}}", or "". An index
    // fills after it is made: await_indexes waits for one, or for all with "",
    // and fails when the time is up
    D_NODISCARD DResult<bool> has_index(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<void> create_index(
        const std::string& _name,
        const std::string& _label,
        const std::string& _properties,
        DNeo4jIndexKind    _kind          = DNeo4jIndexKind::range,
        const std::string& _options       = "",
        bool               _if_not_exists = true,
        DNeo4jEntity       _of            = DNeo4jEntity::node
    );

    D_NODISCARD DResult<void> drop_index(
        const std::string& _name,
        bool               _if_exists = true
    );

    D_NODISCARD DResult<void> await_indexes(
        const std::string&   _name  = "",
        std::chrono::seconds _limit = std::chrono::seconds(300)
    );

    D_NODISCARD DResult<std::vector<std::string>> list_indexes(
        const std::string& _label = "",
        DNeo4jEntity       _of    = DNeo4jEntity::node
    ) const;

    D_NODISCARD DResult<DBufferedResultSet> describe_indexes(
        const std::string& _label = "",
        DNeo4jEntity       _of    = DNeo4jEntity::node
    ) const;

    // settings - what the transactions that follow are for, and how long each
    // may take; how many records are asked for at a time, 0 being all; and the
    // server's own, by its name, "" setting its default again
    D_NODISCARD DResult<void> set_access(
        DNeo4jAccess _access
    );

    DNeo4jAccess get_access() const noexcept;

    D_NODISCARD DResult<void> set_transaction_timeout(
        std::chrono::milliseconds _timeout
    );

    std::chrono::milliseconds get_transaction_timeout() const noexcept;

    D_NODISCARD DResult<void> set_fetch_size(
        re_std::int64_t _records
    );

    re_std::int64_t get_fetch_size() const noexcept;

    D_NODISCARD DResult<std::string> get_server_setting(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<void> set_server_setting(
        const std::string& _name,
        const std::string& _value
    );

    // upkeep - indexes sampled, one or all with ""; the plans the server keeps
    // forgotten; a checkpoint
    D_NODISCARD DResult<void> analyze(
        const std::string& _index = ""
    );

    D_NODISCARD DResult<void> clear_query_caches();

    D_NODISCARD DResult<void> checkpoint();

    // bookmarks - the point the latest transaction reached, "" before any; and
    // those the next one waits for, so that it reads what another connection
    // wrote
    std::string get_bookmark() const;

    D_NODISCARD DResult<void> set_bookmarks(
        const std::vector<std::string>& _bookmarks
    );

    // the server - its version as a number, MAJOR*10000 + MINOR*100 + PATCH;
    // whether it is at least one; its name; Bolt's version, MAJOR*100 + MINOR;
    // its name for the connection; and what it can do
    unsigned long server_version_number() const noexcept;

    bool server_at_least(
        unsigned _major,
        unsigned _minor,
        unsigned _patch = 0u
    ) const noexcept;

    std::string get_server_agent() const;

    unsigned get_bolt_version() const noexcept;

    std::string get_connection_id() const;

    bool supports(
        enum dj_neo4j_feature _feature
    ) const noexcept;

    // the latest failure - the server's name for it, "Neo.ClientError...", and
    // its GQLSTATUS where the server gives one; "" for none
    std::string get_error_name() const;

    std::string get_error_gql_status() const;

    // the configuration, whose base is the connection's; and the face, for the
    // layer's own calls
    DNeo4jConnectConfig get_neo4j_config() const;

    void set_neo4j_config(
        const DNeo4jConnectConfig& _config
    );

    face::DNeo4j& get_face() noexcept;

    const face::DNeo4j& get_face() const noexcept;

    // hooks - what DDatabaseConnection's operations are made of
    DResult<void> connect_impl();

    void disconnect_impl() noexcept;

    bool is_connected_impl() const noexcept;

    bool ping_impl() const noexcept;

    DResult<face::DRows> execute_query_impl(
        const std::string& _cypher
    );

    DResult<re_std::int64_t> execute_update_impl(
        const std::string& _cypher
    );

    DResult<DNeo4jStatement> prepare_impl(
        const std::string& _cypher
    );

    std::string get_server_version_impl() const;

    DResult<re_std::int64_t> get_last_insert_id_impl() const;

    DResult<void> begin_transaction_impl();

    DResult<void> commit_impl();

    DResult<void> rollback_impl();

    bool in_transaction_impl() const noexcept;

    struct ::dj_neo4j* native_handle_impl() const noexcept;

private:
    // DAdoption
    //   struct: a connection of the program's, for the length of adopt.
    struct DAdoption
    {
        struct ::dj_net_connection* m_transport;
        bool                        m_owned;
    };

    // m_check - nothing for 0; else the failure, described
    DResult<void> m_check(
        int          _result,
        DFailureKind _kind,
        const char*  _operation
    ) const;

    DNeo4jConnectConfig      m_neo4j_config;
    face::DNeo4j             m_db;
    std::optional<DAdoption> m_adopting;
};


//==============================================================================
// 5.  TRAITS
//==============================================================================

// 5.1    Capabilities
//------------------------------------------------------------------------------
// 5.1.1
// is_neo4j_connection
//   trait: whether a type is the connection, or derives from it.
template<typename Type>
struct is_neo4j_connection : std::is_base_of<DNeo4jConnection, Type>
{};

// 5.1.2
// has_neo4j_labels
//   trait: whether a type can ask after labels, whatever it derives from.
template<typename Type,
         typename = void>
struct has_neo4j_labels : std::false_type
{};

template<typename Type>
struct has_neo4j_labels<
    Type,
    std::void_t<
        decltype(std::declval<const Type&>().has_label(std::string())),
        decltype(std::declval<const Type&>().list_labels()),
        decltype(std::declval<const Type&>().count_nodes(std::string()))>>
    : std::true_type
{};

// 5.1.3
// has_neo4j_schema
//   trait: whether a type can list constraints and indexes, and make them.
template<typename Type,
         typename = void>
struct has_neo4j_schema : std::false_type
{};

template<typename Type>
struct has_neo4j_schema<
    Type,
    std::void_t<
        decltype(std::declval<const Type&>().list_constraints(std::string())),
        decltype(std::declval<const Type&>().list_indexes(std::string())),
        decltype(std::declval<Type&>().create_index(std::string(),
                                                    std::string(),
                                                    std::string()))>>
    : std::true_type
{};

// 5.2    Concepts
//------------------------------------------------------------------------------
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

// 5.2.1
// neo4j_connection
//   concept: a connection to Neo4j: core/db's, with labels and a schema.
template<typename Type>
concept neo4j_connection = ( (is_neo4j_connection<Type>::value)  &&
                             (has_neo4j_labels<Type>::value)     &&
                             (has_neo4j_schema<Type>::value) );

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // neo4j
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_NEO4J_HPP
