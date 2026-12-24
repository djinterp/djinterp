/*******************************************************************************
* djinterp [db]                                          database_connection.hpp
*
* The connection every djinterp C++17 database connection derives from, its
* operations written once for every vendor.
*   DDatabaseConnection implements connection's operations over hooks of the
* vendor's class - connect_impl, execute_update_impl, and so on, each
* named after its operation - and around each call keeps what every vendor
* shares: the connection's state, the latest failure, the rows the latest
* statement changed, and the session its prepared statements belong to,
* which closes them before the connection closes.
*   A failure is returned, as a DFailure with the layer's result
* (db_failure.hpp); a connection failure - a connection that could not be
* made, or that the database dropped - leaves the connection in
* DConnectionState::error, which reconnect() leaves. A connection never
* reconnects on its own.
*   connect_async and the SQL members ending in _async are the operations
* that do not block (database_async.hpp), over the layer's calls that do
* not wait where the vendor's face has them - MariaDB's, MySQL's and
* PostgreSQL's - and done as they start where it does not, as SQLite's;
* MongoDB's connection, whose driver has none, refuses them with
* D_DB_UNSUPPORTED (the audit's 11.26.6). While one is under way it holds the
* connection, as a stream's run does. has_async_operations, and from C++20
* concepts::async_connection, say whether a class has connect_async and the
* three SQL members (section 2): every vendor's has.
*   Prepared statements and transactions are gated, each operation by its
* own hook (B6), as isolation levels and savepoints are: a vendor without
* them lacks those operations at compile time - MongoDB's connection has no
* prepare and no stream_query.
*   A vendor's class derives from DDatabaseConnection<Derived, X>, Derived
* being itself, and provides the hooks the class's description lists, public
* so that the gated operations can tell which it has; programs call the
* operations, never the hooks. The class that holds the face closes the
* session in its own destructor (close_session_noexcept), since by the time
* DDatabaseConnection's destructor runs the face is gone; DDatabaseConnection
* itself never calls a hook from its destructor.
*     vendor class (DSqliteConnection, ...)
*       DDatabaseConnection<vendor class, X>    this header
*         DConnectionTemplate<vendor class, X>   the vendor's traits
*           DConnection<vendor class>            the interface
*
* HOW TO USE
* ----------
*     sqlite::DSqliteConnection db("app.db");
*     db.connect();
*     re_std::int64_t n = db.execute_update("DELETE FROM t WHERE x < 0");
*     auto st = db.prepare("INSERT INTO t (x) VALUES (?)");
*     st->bind_long(1, 7);
*     st->execute_update();
*     db.disconnect();
*
*   A program uses a vendor's connection, which derives from this class; a
* vendor's class provides the hooks and never calls this header's members.
*
* OPTIONS
* -------
*   DConnectionConfig, at construction or connect(). set_isolation_level,
* set_auto_commit and the reconnect attempts are the connection's; a connection
* never reconnects on its own.
*
* CONFIGURATION
* -------------
*   C++17, below which the header compiles to nothing; it has no knob of its
* own.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/database_connection.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.25
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DATABASE CONNECTION
    -------------------
    1.  The class
         1.  internal::DStateRestorer
         2.  DDatabaseConnection
    2.  Definitions
    3.  Operations that do not block
         1.  internal::sent_steps
         2.  internal::connect_steps
    4.  Their definitions
2.  CAPABILITIES
    ------------
    1.  Detectors
         1.  connect_async_t
         2.  execute_async_t
         3.  execute_query_async_t
         4.  execute_update_async_t
    2.  Traits
         1.  has_async_operations
    3.  C++20 concepts
         1.  concepts::async_connection
*/

#ifndef DJINTERP_DB_DATABASE_CONNECTION_HPP
#define DJINTERP_DB_DATABASE_CONNECTION_HPP 1

// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <memory>       // std::shared_ptr, std::make_shared, std::unique_ptr
#include <optional>     // std::optional
#include <string>       // std::string, std::to_string
#include <type_traits>  // std::decay_t, std::is_same_v, std::is_void_v
#include <utility>      // std::move, std::pair
// djinterp
#include "../../../cpp/djinterp.hpp"           // framework root
#include "../../../cpp/meta/type_traits.hpp"   // is_detected
#include "./database.hpp"                      // the vocabulary, DConnection
#include "./database_connection_template.hpp"  // DConnectionTemplate
#include "./database_async.hpp"                // DAsyncOperation
#include "./db_failure.hpp"                    // DFailure, DResult
#include "./database_statement.hpp"            // internal::session,
                                               // DBufferedResultSet,
                                               // DPreparedStatement
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_DB

NS_INTERNAL

    // forward declarations
    // the operations that do not block, section 3: friends of the
    // connection, whose state they keep as its blocking operations do
    template<typename      Derived,
             DDatabaseType DbType,
             typename      Result>
    class sent_steps;

    // forward declarations
    template<typename      Derived,
             DDatabaseType DbType>
    class connect_steps;

NS_END  // internal


//==============================================================================
// 1.  DATABASE CONNECTION
//==============================================================================

// 1.1    The class
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // DStateRestorer
    //   class: sets a connection's state on the way out of a call unless the
    // call dismissed it, so that an exception passing through - the
    // std::bad_alloc a standard container throws, where exceptions are on -
    // leaves the state as a failure would. Not copyable.
    class DStateRestorer
    {
    public:
        DStateRestorer(
            DConnectionState& _state,
            DConnectionState  _to
        ) noexcept
            : m_state(&_state),
              m_to(_to),
              m_armed(true)
        {}

        ~DStateRestorer()
        {
            // a call that returned left the state as it meant to
            if (m_armed)
            {
                *m_state = m_to;
            }
        }

        DStateRestorer(
            const DStateRestorer&
        ) = delete;
        DStateRestorer& operator=(
            const DStateRestorer&
        ) = delete;

        // dismiss - the call returned, and set the state itself
        void dismiss() noexcept
        {
            m_armed = false;

            return;
        }

    private:
        DConnectionState* m_state;
        DConnectionState  m_to;
        bool              m_armed;
    };

NS_END  // internal

// 1.1.2
// DDatabaseConnection
//   class template: the connection, for the vendor DbType, over the hooks of
// Derived, which derives from it. Derived provides:
//     layer_type                the layer's description, as
//                               database_statement.hpp says
//     connect_impl()            opens the connection the configuration
//                               names: DResult<void>
//     disconnect_impl()         closes it; noexcept
//     is_connected_impl()       whether it is open; const, noexcept
//     ping_impl()               whether the database answers, false for any
//                               failure; const, noexcept
//     execute_query_impl(text)  runs one statement - SQL, or the vendor's
//                               own language: a MongoDB command document -
//                               its DResult<face::DRows>
//     execute_update_impl(text) runs it: what it changed, as
//                               DResult<re_std::int64_t>
//     get_server_version_impl() the server's or library's version, as
//                               DResult<std::string>; const
//     get_last_insert_id_impl() the latest generated id, as
//                               DResult<re_std::int64_t>; const
//     native_handle_impl()      the handle (DConnectionTemplate)
// and, for the gated operations, which exist where their hooks do, each
// gated by its own (B6):
//     prepare_impl(sql)         prepares one statement: a
//                               DResult<statement_face>; prepare and
//                               stream_query
//     begin_transaction_impl(), commit_impl(), rollback_impl()
//                               begin_transaction, commit, rollback
//     in_transaction_impl()     whether a transaction is open; const,
//                               noexcept; without it in_transaction answers
//                               from the transactions begun here, and
//                               without either there is no in_transaction
//     begin_transaction_impl(DIsolationLevel), get_isolation_level_impl(),
//     set_isolation_level_impl(DIsolationLevel), create_savepoint_impl(
//     name), release_savepoint_impl(name), rollback_to_savepoint_impl(
//     name), set_auto_commit_impl(bool), get_auto_commit_impl(); and
//     get_face(), the layer's face, const and not, through which run_layer
//     and ask_layer call the layer, describing a failure through layer_type's
//     fail.
// A hook that can fail returns DResult: DResult<void> where it returns
// nothing, DResult<DIsolationLevel> and DResult<bool> for the two that ask,
// each failure made by its layer's fail. Not copyable; movable, the
// connection moved from disconnected.
template<typename      Derived,
         DDatabaseType DbType>
class DDatabaseConnection : public DConnectionTemplate<Derived, DbType>
{
public:
    using base_type          = DConnectionTemplate<Derived, DbType>;
    using traits_type        = typename base_type::traits_type;
    using native_handle_type = typename base_type::native_handle_type;

    /**
     * @brief Opens the connection the configuration names, unless it is
     *        open already.
     *
     * @return nothing; a connection failure, D_DB_UNSUPPORTED, when the
     *         configuration asks for auto_reconnect, which core/db never
     *         does, the connection as it was; a connection failure,
     *         D_DB_INVALID_ARGUMENT, for a setting that holds a NUL; a
     *         connection failure with the layer's result when the
     *         connection cannot be made.
     * @post On success the connection is connected, outside any transaction,
     *       in auto-commit mode, and the reconnect counter is 0; after a
     *       failure to open it is in DConnectionState::error.
     */
    D_NODISCARD DResult<void> connect();

    /**
     * @brief Replaces the configuration, the vendor's port standing in for a
     *        port of 0, and opens the connection it names.
     *
     * @param[in] _config  the configuration.
     * @return as connect().
     */
    D_NODISCARD DResult<void> connect(
        const DConnectionConfig& _config
    );

    /**
     * @brief Closes the connection: its prepared statements first, then the
     *        connection itself.
     *
     * @post The connection is disconnected; every statement prepared on it
     *       is closed.
     */
    void disconnect() noexcept;

    /**
     * @brief Closes the connection, if it is open or in error, and opens it
     *        again.
     *
     * @return nothing; a connection failure, code 0, when as many
     *         reconnections in a row as get_max_reconnect_attempts() allows
     *         have failed already; and as connect().
     * @post As connect(); every statement prepared on the old connection is
     *       closed.
     */
    D_NODISCARD DResult<void> reconnect();

    // liveness - whether the connection is open, as the vendor sees it;
    // whether the database answers, false for any failure; and the state,
    // `error` once a statement found the connection lost
    bool is_connected() const noexcept;
    bool ping() const noexcept;
    DConnectionState get_state() const noexcept;

    /**
     * @brief Runs one statement, and returns its rows.
     *
     * @param[in] _query  the statement: SQL, or the vendor's own language,
     *                    as its connection class says.
     * @return the rows, all of them, held apart from the connection; a
     *         connection failure when the connection is not open, or the
     *         database drops it; a query failure, D_DB_INVALID_ARGUMENT, for
     *         a statement that holds a NUL, while a stream's run holds the
     *         connection (the layer's busy code), or with the layer's result
     *         when the statement fails.
     */
    D_NODISCARD DResult<DBufferedResultSet> execute_query(
        const std::string& _query
    );

    /**
     * @brief Runs SQL, and counts the rows it changed.
     *
     * @note SQLite and PostgreSQL run several statements separated by
     *       semicolons, and count the last; MariaDB and MySQL run one.
     *
     * @param[in] _query  the SQL.
     * @return the rows it inserted, updated or deleted, or returned for a
     *         statement that returns rows, as the layer counts them;
     *         get_affected_rows() answers the same until another statement
     *         runs. A failure as execute_query's.
     */
    D_NODISCARD DResult<re_std::int64_t> execute_update(
        const std::string& _query
    );

    /**
     * @brief Runs SQL, as execute_update does.
     *
     * @param[in] _query  the SQL.
     * @return nothing; a failure as execute_update's, naming execute.
     */
    D_NODISCARD DResult<void> execute(
        const std::string& _query
    );

    /**
     * @brief Prepares one statement; gated (a vendor with prepared
     *        statements).
     *
     * @param[in] _query  the statement, its parameters written as the
     *                    database writes them (DPreparedStatement).
     * @return the statement, which belongs to this connection's session:
     *         closing the connection closes it; a failure as
     *         execute_query's.
     */
    template<typename Type = Derived,
             typename      = internal::prepare_hook_t<Type>>
    auto prepare(
        const std::string& _query
    );

    /**
     * @brief Runs a query whose rows are read a page at a time, as the
     *        stream's cursor reaches them, over a statement of its own; gated
     *        (a vendor with a layer and prepared statements).
     *
     * @note On MariaDB, MySQL and PostgreSQL the run holds the connection
     *       until it ends: every other operation answers a query failure
     *       meanwhile (DStreamingResultSet).
     *
     * @param[in] _query      one statement.
     * @param[in] _page_size  the most rows a page holds; 1 or more.
     * @return the stream, which holds its statement; closing the connection
     *         closes it. A failure as prepare()'s, or as DPreparedStatement's
     *         execute_stream.
     */
    template<typename Type = Derived,
             typename      = internal::face_hook_t<Type>,
             typename      = internal::prepare_hook_t<Type>>
    auto stream_query(
        const std::string& _query,
        std::size_t        _page_size = stream_page_size
    );

    /**
     * @brief Runs a query, and reads the first column of its first row.
     *
     * @param[in] _query  the query.
     * @return the value, NULL among them; std::nullopt when there is no row.
     *         A failure as execute_query's, naming execute_scalar.
     */
    D_NODISCARD DResult<std::optional<DValue>> execute_scalar(
        const std::string& _query
    );

    /**
     * @brief Runs a query, and reads its first row by column name.
     *
     * @param[in] _query  the query.
     * @return the row; std::nullopt when there is none. A failure as
     *         execute_query's, naming execute_single_row.
     */
    D_NODISCARD DResult<std::optional<DRow>> execute_single_row(
        const std::string& _query
    );

    /**
     * @brief Opens the connection, as connect() does, without waiting on
     *        the network: an operation to drive (database_async.hpp);
     *        gated (a vendor with a layer).
     *
     * @note MariaDB, MySQL and PostgreSQL make the handshake without
     *       waiting, but resolve the host's name before it, waiting for
     *       that; the setup a configuration asks for beyond the handshake
     *       - on MariaDB and MySQL a character set other than utf8mb4,
     *       Galera's causal reads, a default storage engine; on PostgreSQL
     *       a search path, a statement timeout - is made once connected,
     *       waiting, a round trip each. SQLite opens as it starts. An open
     *       connection stays as it is, the operation done as it starts. A
     *       vendor whose client has no calls that do not block, and that
     *       is not embedded as SQLite is - MongoDB - refuses it (the
     *       audit's 11.26.6), as it refuses the SQL members below.
     *
     * @return the operation; its result() is connect()'s, the connection in
     *         DConnectionState::error after a failure to open; or, refused,
     *         a connection failure, D_DB_UNSUPPORTED, the connection as it
     *         was. Destroyed while under way, it abandons the connection
     *         being made.
     */
    template<typename Type = Derived,
             typename      = internal::face_hook_t<Type>>
    DAsyncOperation<void> connect_async();

    /**
     * @brief Runs one statement, and returns its rows, as execute_query
     *        does, without waiting: an operation to drive; gated.
     *
     * @param[in] _query  the statement, copied.
     * @return the operation; its result() is execute_query's. Every result
     *         the SQL produced is read, the rows of the first kept. Refused,
     *         as connect_async is, its result() is a query failure,
     *         D_DB_UNSUPPORTED, nothing run.
     */
    template<typename Type = Derived,
             typename      = internal::face_hook_t<Type>>
    DAsyncOperation<DBufferedResultSet> execute_query_async(
        const std::string& _query
    );

    /**
     * @brief Runs SQL, and counts the rows it changed, as execute_update
     *        does, without waiting: an operation to drive; gated.
     *
     * @param[in] _query  the SQL, copied.
     * @return the operation; its result() is execute_update's - the count
     *         of the last result - or its failure; refused, as
     *         execute_query_async's.
     */
    template<typename Type = Derived,
             typename      = internal::face_hook_t<Type>>
    DAsyncOperation<re_std::int64_t> execute_update_async(
        const std::string& _query
    );

    /**
     * @brief Runs SQL, as execute does, without waiting: an operation to
     *        drive; gated.
     *
     * @param[in] _query  the SQL, copied.
     * @return the operation; its result() is execute's; refused, as
     *         execute_query_async's.
     */
    template<typename Type = Derived,
             typename      = internal::face_hook_t<Type>>
    DAsyncOperation<void> execute_async(
        const std::string& _query
    );

    /**
     * @brief Calls the layer, through the vendor's face, as one of this
     *        connection's operations: once the connection is open, its state
     *        `executing` meanwhile, and a failure described and recorded as
     *        the vendor's own operations describe and record theirs; gated (a
     *        vendor with a layer).
     *
     * @note For the layer's calls the connection has no member of its own
     *       for: get_face() lends the face for any of them, but leaves their
     *       results to the caller.
     *
     * @param[in] _operation  the operation's name, for the message.
     * @param[in] _function   called once with the face (Derived's
     *                        get_face()); returns the layer's result, 0 for
     *                        success, and keeps what a call writes through
     *                        a parameter in what it captured.
     * @param[in] _kind       a failure's kind, unless its result means the
     *                        connection was lost.
     * @return nothing; a connection failure when the connection is not
     *         open, or when the result means the database dropped it;
     *         otherwise a failure of `_kind`, the layer's result its code,
     *         described as the vendor describes its failures.
     */
    template<typename Function,
             typename Type = Derived,
             typename      = internal::face_hook_t<Type>>
    D_NODISCARD DResult<void> run_layer(
        const char*  _operation,
        Function&&   _function,
        DFailureKind _kind = DFailureKind::query
    );

    /**
     * @brief Calls the layer, as run_layer does, for calls that only ask:
     *        the face is lent const, and the state is left as it is; gated.
     *
     * @param[in] _operation  the operation's name, for the message.
     * @param[in] _function   called once with the face, const.
     * @param[in] _kind       as run_layer's.
     * @return as run_layer's; a connection failure marks the connection
     *         lost.
     */
    template<typename Function,
             typename Type = Derived,
             typename      = internal::face_hook_t<Type>>
    D_NODISCARD DResult<void> ask_layer(
        const char*  _operation,
        Function&&   _function,
        DFailureKind _kind = DFailureKind::query
    ) const;

    /**
     * @brief Begins a transaction, in the vendor's default mode; gated (a
     *        vendor with transactions).
     *
     * @return nothing; a connection failure when the connection is not
     *         open, or the database drops it; a transaction failure, with
     *         the layer's result, when the transaction cannot begin - one
     *         already open among the reasons.
     */
    template<typename Type = Derived,
             typename      = internal::begin_transaction_hook_t<Type>>
    D_NODISCARD DResult<void> begin_transaction();

    /**
     * @brief Begins a transaction at an isolation level; gated.
     *
     * @note A vendor may run it at a stronger level, as DIsolationLevel
     *       says; default_level begins it as begin_transaction() does.
     *
     * @param[in] _isolation  the level.
     * @return as begin_transaction().
     */
    template<typename Type = Derived,
             typename      = internal::begin_transaction_level_hook_t<Type>>
    D_NODISCARD DResult<void> begin_transaction(
        DIsolationLevel _isolation
    );

    // ending - commit and rollback end the transaction, and fail as
    // begin_transaction() does when the database refuses; PostgreSQL's commit
    // of a failed transaction rolls it back and fails, 25P02; each gated
    template<typename Type = Derived,
             typename      = internal::commit_hook_t<Type>>
    D_NODISCARD DResult<void> commit();

    template<typename Type = Derived,
             typename      = internal::rollback_hook_t<Type>>
    D_NODISCARD DResult<void> rollback();

    // in_transaction - whether a transaction is open, as the vendor sees it:
    // one begun with SQL counts too; gated, existing where the vendor can say
    // or transactions begin through the connection
    template<typename Type = Derived,
             typename      = internal::in_transaction_gate_t<Type>>
    bool in_transaction() const noexcept;

    // isolation - the level of the transactions the session begins from
    // now on; each gated, and failing as begin_transaction() does
    template<typename Type = Derived,
             typename      = internal::get_isolation_level_hook_t<Type>>
    D_NODISCARD DResult<DIsolationLevel> get_isolation_level() const;

    template<typename Type = Derived,
             typename      = internal::set_isolation_level_hook_t<Type>>
    D_NODISCARD DResult<void> set_isolation_level(
        DIsolationLevel _level
    );

    // savepoints - by name, inside a transaction; each gated, and failing as
    // begin_transaction() does, and with a query failure,
    // D_DB_INVALID_ARGUMENT, for a name that holds a NUL
    template<typename Type = Derived,
             typename      = internal::create_savepoint_hook_t<Type>>
    D_NODISCARD DResult<void> create_savepoint(
        const std::string& _name
    );

    template<typename Type = Derived,
             typename      = internal::release_savepoint_hook_t<Type>>
    D_NODISCARD DResult<void> release_savepoint(
        const std::string& _name
    );

    template<typename Type = Derived,
             typename      = internal::rollback_to_savepoint_hook_t<Type>>
    D_NODISCARD DResult<void> rollback_to_savepoint(
        const std::string& _name
    );

    // metadata - the server's version, read once when the connection opens
    // ("" while it is closed); the configured database; the id the latest
    // INSERT generated on this connection, 0 when none has, failing as
    // execute_query does; and the rows the latest statement run on it
    // changed, through the connection or a prepared statement, 0 before any
    std::string get_server_version() const;
    std::string get_database_name() const;
    D_NODISCARD DResult<re_std::int64_t> get_last_insert_id() const;
    re_std::int64_t get_affected_rows() const noexcept;

    /**
     * @brief Turns auto-commit mode on or off; gated (MariaDB and MySQL).
     *
     * @param[in] _enabled  whether each statement commits on its own.
     * @return as begin_transaction().
     */
    template<typename Type = Derived,
             typename      = internal::set_auto_commit_hook_t<Type>>
    D_NODISCARD DResult<void> set_auto_commit(
        bool _enabled
    );

    /**
     * @brief Says whether each statement commits on its own: the session's
     *        setting where the vendor has one, otherwise whether no
     *        transaction is open, and always for a vendor without
     *        transactions.
     *
     * @return the mode; for a closed connection, the mode it opens in. A
     *         failure as execute_query's, where the vendor asks the server.
     */
    D_NODISCARD DResult<bool> get_auto_commit() const;

    // errors - the latest failure an operation returned: its message and the
    // layer's result, until clear_error() or the next connect()
    std::string get_last_error() const;
    int get_last_error_code() const noexcept;
    bool has_error() const noexcept;
    void clear_error() noexcept;

    // reconnection - how many failed reconnections in a row reconnect()
    // allows (3 by default), and how many there have been
    std::size_t get_max_reconnect_attempts() const noexcept;
    void set_max_reconnect_attempts(
        std::size_t _max
    ) noexcept;
    std::size_t get_reconnect_attempts() const noexcept;
    void reset_reconnect_counter() noexcept;

protected:
    DDatabaseConnection();
    explicit
    DDatabaseConnection(
        const DConnectionConfig& _config
    );

    ~DDatabaseConnection() = default;

    DDatabaseConnection(
        const DDatabaseConnection&
    ) = delete;
    DDatabaseConnection& operator=(
        const DDatabaseConnection&
    ) = delete;

    DDatabaseConnection(
        DDatabaseConnection&& _other
    ) noexcept;
    DDatabaseConnection& operator=(
        DDatabaseConnection&& _other
    ) noexcept;

    // ensure_connected - a connection failure unless the connection is open
    // and no statement found it lost; a query failure, with the layer's
    // busy_code, while a stream's run, or an operation that does not block,
    // holds it
    D_NODISCARD DResult<void> ensure_connected() const;

    // capture_error - records a failure as the latest, for vendor members
    // that report one in a form of their own
    void capture_error(
        int                _code,
        const std::string& _message
    ) const;
    void capture_error(
        int         _code,
        const char* _message
    ) const;

    /**
     * @brief Runs a vendor operation as every operation here runs: once the
     *        connection is open, its state `executing` meanwhile, and its
     *        failure recorded.
     *
     * @param[in] _function  the operation; called once, returning a DResult.
     * @return what the operation returns; the failure ensure_connected()
     *         returns when the connection is not open, the operation then
     *         not called. A connection failure leaves the connection in
     *         DConnectionState::error.
     */
    template<typename Function>
    auto run_guarded(
        Function&& _function
    ) -> decltype(_function());

    /**
     * @brief Runs a vendor operation that only asks, as run_guarded does,
     *        without the `executing` state; a connection failure marks the
     *        connection lost.
     *
     * @param[in] _function  the operation; called once, returning a DResult.
     * @return as run_guarded.
     */
    template<typename Function>
    auto ask_guarded(
        Function&& _function
    ) const -> decltype(_function());

    // record_changes - the rows a vendor operation changed, as
    // get_affected_rows() then answers
    void record_changes(
        re_std::int64_t _changes
    ) noexcept;

    // close_statements - closes every statement prepared on the
    // connection, which stays open: for a vendor operation that ends the
    // session's statements without closing the connection, as a reset does
    void close_statements() noexcept;

    /**
     * @brief Closes every statement prepared on the connection, and marks it
     *        disconnected, without calling a hook: for the destructor of the
     *        class that holds the face, before the face closes.
     *
     * @post Every statement prepared on the connection is closed.
     */
    void close_session_noexcept() noexcept;

    // share_session - the session, for a vendor's own objects that read
    // through the connection and must close before it does, as prepared
    // statements do: MongoDB's cursors and change streams enroll in it, mark
    // it lost where a failure lost the connection, and withdraw as they
    // close; empty before the connection first opens
    std::shared_ptr<internal::session> share_session() const noexcept;

private:
    template<typename      Type,
             DDatabaseType Vendor,
             typename      Result>
    friend class internal::sent_steps;

    template<typename      Type,
             DDatabaseType Vendor>
    friend class internal::connect_steps;

    // m_close_quietly - the statements, then the connection; nothing reported
    void m_close_quietly() noexcept;

    // m_query_as - execute_query_impl, for an operation of another name:
    // its rows, or its failure under `_operation`
    DResult<face::DRows> m_query_as(
        const char*        _operation,
        const std::string& _query
    );

    // m_refused - an operation that does not block, refused (the
    // audit's 11.26.6): its result() is a failure of `_kind`, D_DB_UNSUPPORTED,
    // recorded as the latest failure, the connection as it was
    template<typename Result>
    DAsyncOperation<Result> m_refused(
        const char*  _operation,
        DFailureKind _kind
    );

    // m_refuse_nul_settings - a connection failure, D_DB_INVALID_ARGUMENT,
    // for a setting of the generic configuration that holds a NUL, which the
    // layer would read cut short
    DResult<void> m_refuse_nul_settings() const;

    // m_effective_state - the state, `error` where a statement found the
    // connection lost
    DConnectionState m_effective_state() const noexcept;

    // m_capture - records a failure as the latest
    void m_capture(
        const DFailure& _failure
    ) const;

    Derived& m_self() noexcept;
    const Derived& m_self() const noexcept;

    std::shared_ptr<internal::session> m_session;
    std::size_t                        m_reconnect_attempts;
    std::size_t                        m_max_reconnect_attempts;
    mutable int                        m_last_error_code;
    mutable std::string                m_last_error;
    std::string                        m_server_version;
};

// 1.2    Definitions
//------------------------------------------------------------------------------

template<typename      Derived,
         DDatabaseType DbType>
DDatabaseConnection<Derived, DbType>::DDatabaseConnection()
    : base_type(),
      m_session(),
      m_reconnect_attempts(0),
      m_max_reconnect_attempts(3),
      m_last_error_code(0)
{}

template<typename      Derived,
         DDatabaseType DbType>
DDatabaseConnection<Derived, DbType>::DDatabaseConnection(
    const DConnectionConfig& _config
)
    : base_type(_config),
      m_session(),
      m_reconnect_attempts(0),
      m_max_reconnect_attempts(3),
      m_last_error_code(0)
{}

/*
DDatabaseConnection::DDatabaseConnection (move)
  The session moves with the connection, so that the statements prepared on
it, which hold the session and not the connection, still belong to it. The
connection moved from is left disconnected, with no session: its next
connect() makes one.
*/
template<typename      Derived,
         DDatabaseType DbType>
DDatabaseConnection<Derived, DbType>::DDatabaseConnection(
    DDatabaseConnection&& _other
) noexcept
    : base_type(std::move(_other)),
      m_session(std::move(_other.m_session)),
      m_reconnect_attempts(_other.m_reconnect_attempts),
      m_max_reconnect_attempts(_other.m_max_reconnect_attempts),
      m_last_error_code(_other.m_last_error_code),
      m_last_error(std::move(_other.m_last_error)),
      m_server_version(std::move(_other.m_server_version))
{
    _other.m_state              = DConnectionState::disconnected;
    _other.m_in_transaction     = false;
    _other.m_reconnect_attempts = 0;
    _other.m_last_error_code    = 0;
    _other.m_last_error.clear();
}

/*
DDatabaseConnection::operator= (move)
  This connection closes first, through its hooks, while the whole object is
alive; the class that holds the face then moves the face, whose move closes
nothing more, the connection being closed already.
*/
template<typename      Derived,
         DDatabaseType DbType>
DDatabaseConnection<Derived, DbType>&
DDatabaseConnection<Derived, DbType>::operator=(
    DDatabaseConnection&& _other
) noexcept
{
    // a connection assigned to itself keeps what it has
    if (this != &_other)
    {
        m_close_quietly();

        base_type::operator=(std::move(_other));

        m_session                = std::move(_other.m_session);
        m_reconnect_attempts     = _other.m_reconnect_attempts;
        m_max_reconnect_attempts = _other.m_max_reconnect_attempts;
        m_last_error_code        = _other.m_last_error_code;
        m_last_error             = std::move(_other.m_last_error);
        m_server_version         = std::move(_other.m_server_version);

        _other.m_state              = DConnectionState::disconnected;
        _other.m_in_transaction     = false;
        _other.m_reconnect_attempts = 0;
        _other.m_last_error_code    = 0;
        _other.m_last_error.clear();
    }

    return *this;
}

/*
DDatabaseConnection::connect
  The session is made before the connection opens: making it can fail for
memory, and a failure after the open would leave an open connection marked
otherwise. A connection in error - one a statement found lost, or one that
failed to open - is closed first, so that its old handle goes.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<void> DDatabaseConnection<Derived, DbType>::connect()
{
    // an open connection stays as it is
    if (m_effective_state() == DConnectionState::connected)
    {
        return DResult<void>();
    }

    // core/db never reconnects behind a program's back
    if (this->m_config.m_auto_reconnect)
    {
        return internal::fail(DFailureKind::connection,
                              D_DB_UNSUPPORTED,
                              std::string(traits_type::display_name) +
                                  " connect: auto_reconnect is not "
                                  "supported; reconnect() reconnects");
    }

    // what is left of an earlier connection goes first: one in error, or
    // one a statement found lost
    if (this->m_state != DConnectionState::disconnected)
    {
        m_close_quietly();
    }

    // a session for the statements to come, made or renewed
    if (m_session)
    {
        m_session->renew();
    }
    else
    {
        m_session = std::make_shared<internal::session>();
    }

    this->m_state = DConnectionState::connecting;
    clear_error();

    internal::DStateRestorer restorer(this->m_state, DConnectionState::error);
    DResult<void>            opened = m_refuse_nul_settings();

    // the settings, then the connection itself
    if (opened)
    {
        opened = m_self().connect_impl();
    }

    restorer.dismiss();

    if (!opened)
    {
        this->m_state = DConnectionState::error;
        m_capture(opened.error());

        return opened;
    }

    this->m_state          = DConnectionState::connected;
    this->m_in_transaction = false;
    this->m_auto_commit    = true;
    m_reconnect_attempts   = 0;

    DResult<std::string> version = m_self().get_server_version_impl();

    // the version is for reading later; not having it costs nothing
    m_server_version = (version) ? std::move(*version)
                                 : std::string();

    return DResult<void>();
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void> DDatabaseConnection<Derived, DbType>::connect(
    const DConnectionConfig& _config
)
{
    this->m_config = _config;

    // the vendor's port where the configuration names none
    if (this->m_config.m_port == 0)
    {
        this->m_config.m_port = traits_type::default_port;
    }

    return connect();
}

template<typename      Derived,
         DDatabaseType DbType>
void DDatabaseConnection<Derived, DbType>::disconnect() noexcept
{
    // nothing open to close
    if ( (this->m_state == DConnectionState::disconnected) ||
         (this->m_state == DConnectionState::closed) )
    {
        return;
    }

    m_close_quietly();

    this->m_state          = DConnectionState::disconnected;
    this->m_in_transaction = false;

    return;
}

/*
DDatabaseConnection::reconnect
  The counter counts reconnections in a row that did not succeed; connect()
sets it to 0 when one does.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<void> DDatabaseConnection<Derived, DbType>::reconnect()
{
    // as many failures in a row as allowed is enough
    if (m_reconnect_attempts >= m_max_reconnect_attempts)
    {
        return internal::fail(DFailureKind::connection,
                              0,
                              std::string(traits_type::display_name) +
                                  " reconnect: the maximum of " +
                                  std::to_string(m_max_reconnect_attempts) +
                                  " reconnection attempts is reached");
    }

    ++m_reconnect_attempts;

    // the old connection goes, whether open or in error
    if (this->m_state != DConnectionState::disconnected)
    {
        m_close_quietly();

        this->m_state = DConnectionState::disconnected;
    }

    return connect();
}

template<typename      Derived,
         DDatabaseType DbType>
bool DDatabaseConnection<Derived, DbType>::is_connected() const noexcept
{
    // only a connection open and not found lost can be connected
    if (m_effective_state() != DConnectionState::connected)
    {
        return false;
    }

    return m_self().is_connected_impl();
}

template<typename      Derived,
         DDatabaseType DbType>
bool DDatabaseConnection<Derived, DbType>::ping() const noexcept
{
    // a closed connection answers nothing
    if (m_effective_state() != DConnectionState::connected)
    {
        return false;
    }

    return m_self().ping_impl();
}

template<typename      Derived,
         DDatabaseType DbType>
DConnectionState
DDatabaseConnection<Derived, DbType>::get_state() const noexcept
{
    return m_effective_state();
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<DBufferedResultSet>
DDatabaseConnection<Derived, DbType>::execute_query(
    const std::string& _query
)
{
    return run_guarded(
        [this, &_query]() -> DResult<DBufferedResultSet>
        {
            DResult<void> clean = internal::refuse_nul(_query,
                                                       "execute_query",
                                                       "the SQL");

            // SQL the layer reads whole, then its rows
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<face::DRows> rows = m_self().execute_query_impl(_query);

            if (!rows)
            {
                return internal::fail(std::move(rows.error()));
            }

            return DBufferedResultSet(std::move(*rows));
        });
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<re_std::int64_t> DDatabaseConnection<Derived, DbType>::execute_update(
    const std::string& _query
)
{
    return run_guarded(
        [this, &_query]() -> DResult<re_std::int64_t>
        {
            DResult<void> clean = internal::refuse_nul(_query,
                                                       "execute_update",
                                                       "the SQL");

            // SQL the layer reads whole, then what it changed
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<re_std::int64_t> changes =
                m_self().execute_update_impl(_query);

            if (changes)
            {
                m_session->record(*changes);
            }

            return changes;
        });
}

/*
DDatabaseConnection::execute
  Runs the hook execute_update runs, under its own name: the vendor's hook
labels its failures execute_update, which internal::relabel turns into
execute.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<void> DDatabaseConnection<Derived, DbType>::execute(
    const std::string& _query
)
{
    return run_guarded(
        [this, &_query]() -> DResult<void>
        {
            DResult<void> clean = internal::refuse_nul(_query,
                                                       "execute",
                                                       "the SQL");

            // SQL the layer reads whole, then what it changed
            if (!clean)
            {
                return clean;
            }

            DResult<re_std::int64_t> changes =
                m_self().execute_update_impl(_query);

            if (!changes)
            {
                return internal::fail(internal::relabel(
                    std::move(changes.error()), "execute_update", "execute"));
            }

            m_session->record(*changes);

            return DResult<void>();
        });
}

/*
DDatabaseConnection::prepare
  The statement shares the session, never the connection object, which can
move while the statement lives.
*/
template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
auto DDatabaseConnection<Derived, DbType>::prepare(
    const std::string& _query
)
{
    using layer_type     = typename Derived::layer_type;
    using statement_type = DPreparedStatement<layer_type>;

    return run_guarded(
        [this, &_query]() -> DResult<std::unique_ptr<statement_type>>
        {
            DResult<void> clean = internal::refuse_nul(_query,
                                                       "prepare",
                                                       "the SQL");

            // SQL the layer reads whole, then the statement
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            auto prepared = m_self().prepare_impl(_query);

            if (!prepared)
            {
                return internal::fail(std::move(prepared.error()));
            }

            return std::make_unique<statement_type>(m_session,
                                                    std::move(*prepared));
        });
}

/*
DDatabaseConnection::stream_query
  The statement is prepared as prepare() prepares any, then handed to the
stream, which outlives the call; the run is one of the connection's
operations, its failure recorded as theirs are.
*/
template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename,
         typename>
auto DDatabaseConnection<Derived, DbType>::stream_query(
    const std::string& _query,
    std::size_t        _page_size
)
{
    using layer_type     = typename Derived::layer_type;
    using statement_type = DPreparedStatement<layer_type>;
    using result_type    =
        DResult<std::unique_ptr<DStreamingResultSet<layer_type>>>;

    DResult<std::unique_ptr<statement_type>> statement = prepare(_query);

    // a statement, or the failure prepare() recorded
    if (!statement)
    {
        return result_type(internal::fail(std::move(statement.error())));
    }

    return run_guarded(
        [&statement, _page_size]() -> result_type
        {
            return statement_type::stream(std::move(*statement), _page_size);
        });
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<std::optional<DValue>>
DDatabaseConnection<Derived, DbType>::execute_scalar(
    const std::string& _query
)
{
    return run_guarded(
        [this, &_query]() -> DResult<std::optional<DValue>>
        {
            DResult<face::DRows> rows = m_query_as("execute_scalar", _query);

            if (!rows)
            {
                return internal::fail(std::move(rows.error()));
            }

            DBufferedResultSet found(std::move(*rows));

            // the first column of the first row, when there is a row
            if ( (found.next()) &&
                 (found.column_count() > 0u) )
            {
                return std::optional<DValue>(
                    found.get_value(static_cast<std::size_t>(0)));
            }

            return std::optional<DValue>();
        });
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<std::optional<DRow>>
DDatabaseConnection<Derived, DbType>::execute_single_row(
    const std::string& _query
)
{
    return run_guarded(
        [this, &_query]() -> DResult<std::optional<DRow>>
        {
            DResult<face::DRows> rows = m_query_as("execute_single_row",
                                                   _query);

            if (!rows)
            {
                return internal::fail(std::move(rows.error()));
            }

            DBufferedResultSet found(std::move(*rows));

            // the first row, when there is one
            if (found.next())
            {
                return std::optional<DRow>(found.get_current_row());
            }

            return std::optional<DRow>();
        });
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Function,
         typename Type,
         typename>
DResult<void> DDatabaseConnection<Derived, DbType>::run_layer(
    const char*  _operation,
    Function&&   _function,
    DFailureKind _kind
)
{
    return run_guarded(
        [this, _operation, &_function, _kind]() -> DResult<void>
        {
            auto&     face   = m_self().get_face();
            const int result = _function(face);

            // a failure, described as the vendor describes its own
            if (result != 0)
            {
                return internal::fail(Derived::layer_type::fail(face.handle(),
                                                                _kind,
                                                                _operation,
                                                                result));
            }

            return DResult<void>();
        });
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Function,
         typename Type,
         typename>
DResult<void> DDatabaseConnection<Derived, DbType>::ask_layer(
    const char*  _operation,
    Function&&   _function,
    DFailureKind _kind
) const
{
    return ask_guarded(
        [this, _operation, &_function, _kind]() -> DResult<void>
        {
            const auto& face   = m_self().get_face();
            const int   result = _function(face);

            // a failure, described as the vendor describes its own
            if (result != 0)
            {
                return internal::fail(Derived::layer_type::fail(face.handle(),
                                                                _kind,
                                                                _operation,
                                                                result));
            }

            return DResult<void>();
        });
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DResult<void> DDatabaseConnection<Derived, DbType>::begin_transaction()
{
    DResult<void> done =
        run_guarded([this]() -> DResult<void>
                    {
                        return m_self().begin_transaction_impl();
                    });

    // the transaction's state, as the database left it
    if (done)
    {
        this->m_in_transaction = true;
    }

    return done;
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DResult<void> DDatabaseConnection<Derived, DbType>::begin_transaction(
    DIsolationLevel _isolation
)
{
    DResult<void> done =
        run_guarded([this, _isolation]() -> DResult<void>
                    {
                        return m_self().begin_transaction_impl(_isolation);
                    });

    // the transaction's state, as the database left it
    if (done)
    {
        this->m_in_transaction = true;
    }

    return done;
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DResult<void> DDatabaseConnection<Derived, DbType>::commit()
{
    DResult<void> done = run_guarded([this]() -> DResult<void>
                                     {
                                         return m_self().commit_impl();
                                     });

    // the transaction's state, as the database left it
    if (done)
    {
        this->m_in_transaction = false;
    }

    return done;
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DResult<void> DDatabaseConnection<Derived, DbType>::rollback()
{
    DResult<void> done = run_guarded([this]() -> DResult<void>
                                     {
                                         return m_self().rollback_impl();
                                     });

    // the transaction's state, as the database left it
    if (done)
    {
        this->m_in_transaction = false;
    }

    return done;
}

/*
DDatabaseConnection::in_transaction
  A vendor whose connection can say - every one with a layer - is asked,
so that a transaction begun with SQL counts; one that cannot is answered
from what this class saw begin and end.
*/
template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
bool DDatabaseConnection<Derived, DbType>::in_transaction() const noexcept
{
    // the vendor's own answer, where it has one
    if constexpr (is_detected<internal::in_transaction_hook_t,
                              Derived>::value)
    {
        return ( (m_effective_state() == DConnectionState::connected) &&
                 (m_self().in_transaction_impl()) );
    }
    else
    {
        return this->m_in_transaction;
    }
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DResult<DIsolationLevel>
DDatabaseConnection<Derived, DbType>::get_isolation_level() const
{
    return ask_guarded(
        [this]() -> DResult<DIsolationLevel>
        {
            return m_self().get_isolation_level_impl();
        });
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DResult<void> DDatabaseConnection<Derived, DbType>::set_isolation_level(
    DIsolationLevel _level
)
{
    return run_guarded(
        [this, _level]() -> DResult<void>
        {
            return m_self().set_isolation_level_impl(_level);
        });
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DResult<void> DDatabaseConnection<Derived, DbType>::create_savepoint(
    const std::string& _name
)
{
    return run_guarded(
        [this, &_name]() -> DResult<void>
        {
            DResult<void> clean = internal::refuse_nul(_name,
                                                       "create_savepoint",
                                                       "the name");

            // a name the layer reads whole, then the savepoint
            if (!clean)
            {
                return clean;
            }

            return m_self().create_savepoint_impl(_name);
        });
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DResult<void> DDatabaseConnection<Derived, DbType>::release_savepoint(
    const std::string& _name
)
{
    return run_guarded(
        [this, &_name]() -> DResult<void>
        {
            DResult<void> clean = internal::refuse_nul(_name,
                                                       "release_savepoint",
                                                       "the name");

            // a name the layer reads whole, then the savepoint
            if (!clean)
            {
                return clean;
            }

            return m_self().release_savepoint_impl(_name);
        });
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DResult<void> DDatabaseConnection<Derived, DbType>::rollback_to_savepoint(
    const std::string& _name
)
{
    return run_guarded(
        [this, &_name]() -> DResult<void>
        {
            DResult<void> clean = internal::refuse_nul(_name,
                                                       "rollback_to_savepoint",
                                                       "the name");

            // a name the layer reads whole, then the savepoint
            if (!clean)
            {
                return clean;
            }

            return m_self().rollback_to_savepoint_impl(_name);
        });
}

template<typename      Derived,
         DDatabaseType DbType>
std::string DDatabaseConnection<Derived, DbType>::get_server_version() const
{
    return m_server_version;
}

template<typename      Derived,
         DDatabaseType DbType>
std::string DDatabaseConnection<Derived, DbType>::get_database_name() const
{
    return this->m_config.m_database;
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<re_std::int64_t>
DDatabaseConnection<Derived, DbType>::get_last_insert_id() const
{
    return ask_guarded(
        [this]() -> DResult<re_std::int64_t>
        {
            return m_self().get_last_insert_id_impl();
        });
}

template<typename      Derived,
         DDatabaseType DbType>
re_std::int64_t
DDatabaseConnection<Derived, DbType>::get_affected_rows() const noexcept
{
    return (m_session) ? m_session->changes()
                       : 0;
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DResult<void> DDatabaseConnection<Derived, DbType>::set_auto_commit(
    bool _enabled
)
{
    DResult<void> set =
        run_guarded([this, _enabled]() -> DResult<void>
                    {
                        return m_self().set_auto_commit_impl(_enabled);
                    });

    // the mode, as the session now has it
    if (set)
    {
        this->m_auto_commit = _enabled;
    }

    return set;
}

/*
DDatabaseConnection::get_auto_commit
  SQLite and PostgreSQL have no auto-commit setting: a statement outside a
transaction commits on its own, so the mode is whether none is open; a
vendor without transactions commits every write on its own.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<bool> DDatabaseConnection<Derived, DbType>::get_auto_commit() const
{
    // a closed connection opens in the mode it was last set to, or on
    if (!is_connected())
    {
        return this->m_auto_commit;
    }

    // the session's setting, where the vendor has one
    if constexpr (is_detected<internal::get_auto_commit_hook_t,
                              Derived>::value)
    {
        return ask_guarded(
            [this]() -> DResult<bool>
            {
                return m_self().get_auto_commit_impl();
            });
    }
    else if constexpr (internal::has_transaction_state<Derived>::value)
    {
        return !in_transaction();
    }
    else
    {
        return true;
    }
}

template<typename      Derived,
         DDatabaseType DbType>
std::string DDatabaseConnection<Derived, DbType>::get_last_error() const
{
    return m_last_error;
}

template<typename      Derived,
         DDatabaseType DbType>
int DDatabaseConnection<Derived, DbType>::get_last_error_code() const noexcept
{
    return m_last_error_code;
}

template<typename      Derived,
         DDatabaseType DbType>
bool DDatabaseConnection<Derived, DbType>::has_error() const noexcept
{
    return ( (m_last_error_code != 0) ||
             (!m_last_error.empty()) );
}

template<typename      Derived,
         DDatabaseType DbType>
void DDatabaseConnection<Derived, DbType>::clear_error() noexcept
{
    m_last_error_code = 0;
    m_last_error.clear();

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
std::size_t
DDatabaseConnection<Derived, DbType>::get_max_reconnect_attempts(
) const noexcept
{
    return m_max_reconnect_attempts;
}

template<typename      Derived,
         DDatabaseType DbType>
void DDatabaseConnection<Derived, DbType>::set_max_reconnect_attempts(
    std::size_t _max
) noexcept
{
    m_max_reconnect_attempts = _max;

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
std::size_t
DDatabaseConnection<Derived, DbType>::get_reconnect_attempts() const noexcept
{
    return m_reconnect_attempts;
}

template<typename      Derived,
         DDatabaseType DbType>
void DDatabaseConnection<Derived, DbType>::reset_reconnect_counter() noexcept
{
    m_reconnect_attempts = 0;

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void> DDatabaseConnection<Derived, DbType>::ensure_connected() const
{
    // only an open connection, not found lost, runs anything
    if (m_effective_state() != DConnectionState::connected)
    {
        return internal::fail(DFailureKind::connection,
                              0,
                              std::string("not connected to ") +
                                  traits_type::display_name);
    }

    // nor while a stream's run, or an operation that does not block, holds
    // it, which the layer would refuse
    if ( (m_session) &&
         (m_session->holder() != nullptr) )
    {
        return internal::fail(DFailureKind::query,
                              m_session->busy_code(),
                              std::string("a stream's run, or an operation "
                                          "not yet done, holds the "
                                          "connection to ") +
                                  traits_type::display_name);
    }

    return DResult<void>();
}

template<typename      Derived,
         DDatabaseType DbType>
void DDatabaseConnection<Derived, DbType>::capture_error(
    int                _code,
    const std::string& _message
) const
{
    m_last_error_code = _code;
    m_last_error      = _message;

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
void DDatabaseConnection<Derived, DbType>::capture_error(
    int         _code,
    const char* _message
) const
{
    m_last_error_code = _code;
    m_last_error      = (_message) ? _message
                                   : "";

    return;
}

/*
DDatabaseConnection::run_guarded
  The state is put back on every path out: `connected` after success or a
failure of the statement's own, `error` after a connection failure, and
`connected` when an exception passes through - a std::bad_alloc, where
exceptions are on - which the restorer sees to.
*/
template<typename      Derived,
         DDatabaseType DbType>
template<typename Function>
auto DDatabaseConnection<Derived, DbType>::run_guarded(
    Function&& _function
) -> decltype(_function())
{
    using result_type = decltype(_function());

    DResult<void> ready = ensure_connected();

    // an open connection, free to run something
    if (!ready)
    {
        return result_type(internal::fail(std::move(ready.error())));
    }

    this->m_state = DConnectionState::executing;

    internal::DStateRestorer restorer(this->m_state,
                                      DConnectionState::connected);
    result_type              result = _function();

    restorer.dismiss();

    // a lost connection is in error; anything else leaves it open
    if (!result)
    {
        this->m_state =
            (result.error().m_kind == DFailureKind::connection)
                ? DConnectionState::error
                : DConnectionState::connected;
        m_capture(result.error());
    }
    else
    {
        this->m_state = DConnectionState::connected;
    }

    return result;
}

/*
DDatabaseConnection::ask_guarded
  A const operation cannot change the state; the session, which it reaches
through a pointer, carries the loss instead, and m_effective_state reads it.
*/
template<typename      Derived,
         DDatabaseType DbType>
template<typename Function>
auto DDatabaseConnection<Derived, DbType>::ask_guarded(
    Function&& _function
) const -> decltype(_function())
{
    using result_type = decltype(_function());

    DResult<void> ready = ensure_connected();

    // an open connection, free to answer
    if (!ready)
    {
        return result_type(internal::fail(std::move(ready.error())));
    }

    result_type result = _function();

    // the loss is the session's to keep until the next connect
    if (!result)
    {
        if ( (result.error().m_kind == DFailureKind::connection) &&
             (m_session) )
        {
            m_session->mark_lost();
        }

        m_capture(result.error());
    }

    return result;
}

template<typename      Derived,
         DDatabaseType DbType>
void DDatabaseConnection<Derived, DbType>::record_changes(
    re_std::int64_t _changes
) noexcept
{
    // only a connection that ran something has a session to tell
    if (m_session)
    {
        m_session->record(_changes);
    }

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
void DDatabaseConnection<Derived, DbType>::close_statements() noexcept
{
    // only a connection that ran something has statements to close
    if (m_session)
    {
        m_session->close_all();
    }

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
void DDatabaseConnection<Derived, DbType>::close_session_noexcept() noexcept
{
    // the statements go while the connection they run on is still there
    if (m_session)
    {
        m_session->close_all();
    }

    this->m_state          = DConnectionState::disconnected;
    this->m_in_transaction = false;

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
std::shared_ptr<internal::session>
DDatabaseConnection<Derived, DbType>::share_session() const noexcept
{
    return m_session;
}

/*
DDatabaseConnection::m_refuse_nul_settings
  Every text field of the configuration reaches a layer as a C string, a
file's path or a host's name among them, which a NUL would end early.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DDatabaseConnection<Derived, DbType>::m_refuse_nul_settings() const
{
    const DConnectionConfig& config    = this->m_config;
    const std::string        operation =
        std::string(traits_type::display_name) + " connect";
    const char* const        op        = operation.c_str();
    const std::string        none;

    // each field in turn, the first refused standing
    DResult<void> clean = internal::refuse_nul_setting(config.m_host,
                                                       op,
                                                       "host");

    if (clean)
    {
        clean = internal::refuse_nul_setting(config.m_database, op, "database");
    }

    if (clean)
    {
        clean = internal::refuse_nul_setting(config.m_username, op, "username");
    }

    if (clean)
    {
        clean = internal::refuse_nul_setting(config.m_password, op, "password");
    }

    if (clean)
    {
        clean = internal::refuse_nul_setting(config.m_charset.value_or(none),
                                             op,
                                             "charset");
    }

    if (clean)
    {
        clean = internal::refuse_nul_setting(config.m_schema.value_or(none),
                                             op,
                                             "schema");
    }

    if (clean)
    {
        clean = internal::refuse_nul_setting(config.m_ssl_cert.value_or(none),
                                             op,
                                             "ssl_cert");
    }

    if (clean)
    {
        clean = internal::refuse_nul_setting(config.m_ssl_key.value_or(none),
                                             op,
                                             "ssl_key");
    }

    if (clean)
    {
        clean = internal::refuse_nul_setting(config.m_ssl_ca.value_or(none),
                                             op,
                                             "ssl_ca");
    }

    // each custom option, by name and value
    for (const std::pair<const std::string, std::string>& option :
         config.m_custom_options)
    {
        if (!clean)
        {
            break;
        }

        clean = internal::refuse_nul_setting(option.first,
                                             op,
                                             "a custom option's name");

        if (clean)
        {
            clean = internal::refuse_nul_setting(option.second,
                                                 op,
                                                 option.first.c_str());
        }
    }

    return clean;
}

/*
DDatabaseConnection::m_close_quietly
  Statements first: PostgreSQL's must be deallocated on a live connection,
and none may be finalized after its connection closes.
*/
template<typename      Derived,
         DDatabaseType DbType>
void DDatabaseConnection<Derived, DbType>::m_close_quietly() noexcept
{
    // the statements go while the connection they run on is still there
    if (m_session)
    {
        m_session->close_all();
    }

    // closing has nothing to report: the connection is gone either way
    m_self().disconnect_impl();

    return;
}

/*
DDatabaseConnection::m_query_as
  The caller runs it inside run_guarded, which records the failure as
relabeled here.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<face::DRows> DDatabaseConnection<Derived, DbType>::m_query_as(
    const char*        _operation,
    const std::string& _query
)
{
    DResult<void> clean = internal::refuse_nul(_query, _operation, "the SQL");

    // SQL the layer reads whole, then its rows, or the failure renamed
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    DResult<face::DRows> rows = m_self().execute_query_impl(_query);

    if (!rows)
    {
        return internal::fail(internal::relabel(std::move(rows.error()),
                                                "execute_query",
                                                _operation));
    }

    return rows;
}

template<typename      Derived,
         DDatabaseType DbType>
DConnectionState
DDatabaseConnection<Derived, DbType>::m_effective_state() const noexcept
{
    // a statement may have found the connection lost
    if ( (this->m_state == DConnectionState::connected)  &&
         (m_session)                                     &&
         (m_session->lost()) )
    {
        return DConnectionState::error;
    }

    return this->m_state;
}

template<typename      Derived,
         DDatabaseType DbType>
void DDatabaseConnection<Derived, DbType>::m_capture(
    const DFailure& _failure
) const
{
    capture_error(_failure.m_code, _failure.m_message);

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
Derived& DDatabaseConnection<Derived, DbType>::m_self() noexcept
{
    return static_cast<Derived&>(*this);
}

template<typename      Derived,
         DDatabaseType DbType>
const Derived& DDatabaseConnection<Derived, DbType>::m_self() const noexcept
{
    return static_cast<const Derived&>(*this);
}

// 1.3    Operations that do not block
//------------------------------------------------------------------------------
NS_INTERNAL

    // send_query_start_t, connect_start_hook_t - a face that sends SQL
    // without waiting, and a vendor that connects without waiting, as the
    // calls; their absence makes the operation done as it starts for an
    // embedded vendor (SQLite), and refused for any other (MongoDB)
    template<typename Face>
    using send_query_start_t = decltype(std::declval<Face&>().send_query_start(
                                   std::declval<face::DStringArg>(),
                                   std::declval<dj_db_pending&>()));

    template<typename Type>
    using connect_start_hook_t =
        decltype(std::declval<Type&>().connect_start_impl(
            std::declval<dj_db_pending&>()));

    // 1.3.1
    // sent_steps
    //   class template: SQL sent without waiting, and every result it
    // produces read as it arrives - the rows of the first kept, the count of
    // each - for execute_query_async (Result the rows), execute_update_async
    // (the count) and execute_async (void). A failure among the results is
    // described at once, while the connection's message is its own, and
    // returned once the results are read to their end, so that the connection
    // is free again; a second failure ends the reading.
    template<typename      Derived,
             DDatabaseType DbType,
             typename      Result>
    class sent_steps final : public async_steps<Result>
    {
    private:
        using connection_type = DDatabaseConnection<Derived, DbType>;
        using layer_type      = typename Derived::layer_type;

    public:
        sent_steps(
            connection_type& _connection,
            const char*      _operation,
            std::string      _sql
        )
            : m_connection(&_connection),
              m_operation(_operation),
              m_sql(std::move(_sql)),
              m_sending(true),
              m_first(false),
              m_rows(),
              m_reading(),
              m_changes(0),
              m_counted(0),
              m_failure()
        {}

        D_NODISCARD DResult<bool> begin(
            dj_db_pending& _pending
        ) override;
        D_NODISCARD DResult<bool> advance(
            unsigned       _events,
            dj_db_pending& _pending
        ) override;
        D_NODISCARD DResult<Result> take() override;
        void ended() noexcept override;
        D_NODISCARD DResult<void> cancel() override;
        void abandon() noexcept override;

    private:
        // m_sent, m_read - the send's answer, and a result's: false while
        // waiting, true once every result is read
        DResult<bool> m_sent(
            int            _result,
            dj_db_pending& _pending
        );
        DResult<bool> m_read(
            int            _result,
            dj_db_pending& _pending
        );

        // m_fail - the layer's failure for a failed call
        DFailure m_fail(
            int _result
        ) const;

        // m_guarded - a step, its failure recorded as the connection's
        // blocking operations record theirs
        template<typename Step>
        DResult<bool> m_guarded(
            Step&& _step
        );

        connection_type*         m_connection;
        const char*              m_operation;
        std::string              m_sql;
        bool                     m_sending;
        bool                     m_first;
        face::DRows              m_rows;
        face::DRows              m_reading;
        re_std::int64_t          m_changes;
        re_std::int64_t          m_counted;
        std::optional<DFailure>  m_failure;
    };

    // 1.3.2
    // connect_steps
    //   class template: connect_async over the vendor's hooks that connect
    // without waiting - connect_start_impl, connect_continue_impl, each the
    // layer's result as DResult<int>, D_DB_WAIT while waiting, 0 once
    // connected; connect_finish_impl, the setup that follows, DResult<void>;
    // connect_abandon_impl, the connection being made closed, noexcept -
    // around which it keeps the connection's state as connect() keeps it.
    template<typename      Derived,
             DDatabaseType DbType>
    class connect_steps final : public async_steps<void>
    {
    private:
        using connection_type = DDatabaseConnection<Derived, DbType>;

    public:
        explicit connect_steps(
            connection_type& _connection
        ) noexcept
            : m_connection(&_connection)
        {}

        D_NODISCARD DResult<bool> begin(
            dj_db_pending& _pending
        ) override;
        D_NODISCARD DResult<bool> advance(
            unsigned       _events,
            dj_db_pending& _pending
        ) override;
        D_NODISCARD DResult<void> take() override;
        void ended() noexcept override;
        D_NODISCARD DResult<void> cancel() override;
        void abandon() noexcept override;

    private:
        // m_after - a hook's answer: false while waiting; true once
        // connected, the setup made and the state kept
        DResult<bool> m_after(
            DResult<int> _result
        );

        // m_guarded - a step, a failure leaving the connection in error
        template<typename Step>
        DResult<bool> m_guarded(
            Step&& _step
        );

        connection_type* m_connection;
    };

NS_END  // internal

// 1.4    Their definitions
//------------------------------------------------------------------------------
// the connection's members
template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DAsyncOperation<void> DDatabaseConnection<Derived, DbType>::connect_async()
{
    // the vendor's hooks, a connect done as it starts, or a refusal
    if constexpr (is_detected_v<internal::connect_start_hook_t, Derived>)
    {
        return DAsyncOperation<void>(
            std::make_unique<internal::connect_steps<Derived, DbType>>(
                *this));
    }
    else if constexpr (traits_type::is_embedded)
    {
        return DAsyncOperation<void>(
            std::make_unique<internal::at_once_steps<void>>(
                [this]() -> DResult<void>
                {
                    return connect();
                }));
    }
    else
    {
        return m_refused<void>("connect_async", DFailureKind::connection);
    }
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DAsyncOperation<DBufferedResultSet>
DDatabaseConnection<Derived, DbType>::execute_query_async(
    const std::string& _query
)
{
    using result_type = DBufferedResultSet;
    using face_type   = std::decay_t<decltype(m_self().get_face())>;

    // SQL sent without waiting, a query run as it starts, or a refusal
    if constexpr (is_detected_v<internal::send_query_start_t, face_type>)
    {
        return DAsyncOperation<result_type>(
            std::make_unique<internal::sent_steps<Derived,
                                                  DbType,
                                                  result_type>>(
                *this,
                "execute_query",
                _query));
    }
    else if constexpr (traits_type::is_embedded)
    {
        return DAsyncOperation<result_type>(
            std::make_unique<internal::at_once_steps<result_type>>(
                [this, _query]() -> DResult<result_type>
                {
                    return execute_query(_query);
                }));
    }
    else
    {
        return m_refused<result_type>("execute_query_async",
                                      DFailureKind::query);
    }
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DAsyncOperation<re_std::int64_t>
DDatabaseConnection<Derived, DbType>::execute_update_async(
    const std::string& _query
)
{
    using face_type = std::decay_t<decltype(m_self().get_face())>;

    // SQL sent without waiting, run as it starts, or a refusal
    if constexpr (is_detected_v<internal::send_query_start_t, face_type>)
    {
        return DAsyncOperation<re_std::int64_t>(
            std::make_unique<internal::sent_steps<Derived,
                                                  DbType,
                                                  re_std::int64_t>>(
                *this,
                "execute_update",
                _query));
    }
    else if constexpr (traits_type::is_embedded)
    {
        return DAsyncOperation<re_std::int64_t>(
            std::make_unique<internal::at_once_steps<re_std::int64_t>>(
                [this, _query]() -> DResult<re_std::int64_t>
                {
                    return execute_update(_query);
                }));
    }
    else
    {
        return m_refused<re_std::int64_t>("execute_update_async",
                                          DFailureKind::query);
    }
}

template<typename      Derived,
         DDatabaseType DbType>
template<typename Type,
         typename>
DAsyncOperation<void> DDatabaseConnection<Derived, DbType>::execute_async(
    const std::string& _query
)
{
    using face_type = std::decay_t<decltype(m_self().get_face())>;

    // SQL sent without waiting, run as it starts, or a refusal
    if constexpr (is_detected_v<internal::send_query_start_t, face_type>)
    {
        return DAsyncOperation<void>(
            std::make_unique<internal::sent_steps<Derived, DbType, void>>(
                *this,
                "execute",
                _query));
    }
    else if constexpr (traits_type::is_embedded)
    {
        return DAsyncOperation<void>(
            std::make_unique<internal::at_once_steps<void>>(
                [this, _query]() -> DResult<void>
                {
                    return execute(_query);
                }));
    }
    else
    {
        return m_refused<void>("execute_async", DFailureKind::query);
    }
}

/*
DDatabaseConnection::m_refused
  The refusal is the operation's failure, kept for result() as any failure
is: start() does not report it.
*/
template<typename      Derived,
         DDatabaseType DbType>
template<typename Result>
DAsyncOperation<Result> DDatabaseConnection<Derived, DbType>::m_refused(
    const char*  _operation,
    DFailureKind _kind
)
{
    const std::string message = std::string(traits_type::display_name) +
                                " " + _operation + ": the client has no "
                                "calls that do not block";

    return DAsyncOperation<Result>(
        std::make_unique<internal::at_once_steps<Result>>(
            [this, message, _kind]() -> DResult<Result>
            {
                capture_error(D_DB_UNSUPPORTED, message);

                // the kind the operation's own failures are
                return internal::fail(_kind, D_DB_UNSUPPORTED, message);
            }));
}

NS_INTERNAL

    // sent_steps's members
    /*
    sent_steps::begin
      The connection must be free, as for any operation; the operation holds
    it from here until it ends.
    */
    template<typename      Derived,
             DDatabaseType DbType,
             typename      Result>
    DResult<bool> sent_steps<Derived, DbType, Result>::begin(
        dj_db_pending& _pending
    )
    {
        DResult<void> ready = m_connection->ensure_connected();

        // an open connection, free, and SQL the layer reads whole
        if (ready)
        {
            ready = refuse_nul(m_sql, m_operation, "the SQL");
        }

        if (!ready)
        {
            return fail(std::move(ready.error()));
        }

        m_connection->m_session->hold(this, layer_type::busy_code);

        return m_guarded(
            [this, &_pending]() -> DResult<bool>
            {
                auto& face = m_connection->m_self().get_face();

                return m_sent(face.send_query_start(m_sql, _pending),
                              _pending);
            });
    }

    template<typename      Derived,
             DDatabaseType DbType,
             typename      Result>
    DResult<bool> sent_steps<Derived, DbType, Result>::advance(
        unsigned       _events,
        dj_db_pending& _pending
    )
    {
        return m_guarded(
            [this, _events, &_pending]() -> DResult<bool>
            {
                auto& face = m_connection->m_self().get_face();

                // the send, or the result being read
                if (m_sending)
                {
                    return m_sent(face.send_query_continue(_events,
                                                           _pending),
                                  _pending);
                }

                return m_read(face.next_result_continue(_events,
                                                        _pending,
                                                        m_reading,
                                                        m_counted),
                              _pending);
            });
    }

    /*
    sent_steps::take
      The count goes to the session, as the blocking forms record theirs.
    */
    template<typename      Derived,
             DDatabaseType DbType,
             typename      Result>
    DResult<Result> sent_steps<Derived, DbType, Result>::take()
    {
        // the rows of the first result, or the count, or nothing
        if constexpr (std::is_same_v<Result, DBufferedResultSet>)
        {
            return DBufferedResultSet(std::move(m_rows));
        }
        else
        {
            m_connection->m_session->record(m_changes);

            if constexpr (std::is_void_v<Result>)
            {
                return DResult<void>();
            }
            else
            {
                return m_changes;
            }
        }
    }

    /*
    sent_steps::ended
      A begin refused before the connection opened finds no session.
    */
    template<typename      Derived,
             DDatabaseType DbType,
             typename      Result>
    void sent_steps<Derived, DbType, Result>::ended() noexcept
    {
        if (m_connection->m_session)
        {
            m_connection->m_session->release(this);
        }

        return;
    }

    template<typename      Derived,
             DDatabaseType DbType,
             typename      Result>
    DResult<void> sent_steps<Derived, DbType, Result>::cancel()
    {
        return layer_type::cancel(m_connection->m_self().get_face().handle());
    }

    /*
    sent_steps::abandon
      The exchange is left in the middle, which nothing can take up again:
    the connection is lost, for reconnect() to replace.
    */
    template<typename      Derived,
             DDatabaseType DbType,
             typename      Result>
    void sent_steps<Derived, DbType, Result>::abandon() noexcept
    {
        m_connection->m_session->release(this);
        m_connection->m_session->mark_lost();

        return;
    }

    template<typename      Derived,
             DDatabaseType DbType,
             typename      Result>
    DResult<bool> sent_steps<Derived, DbType, Result>::m_sent(
        int            _result,
        dj_db_pending& _pending
    )
    {
        // waiting still, or a failure of the send's own
        if (_result == D_DB_WAIT)
        {
            return false;
        }

        if (_result != 0)
        {
            return fail(m_fail(_result));
        }

        m_sending = false;

        auto& face = m_connection->m_self().get_face();

        return m_read(face.next_result_start(_pending, m_reading, m_counted),
                      _pending);
    }

    /*
    sent_steps::m_read
      Each result read begins the next, until there are none left: the
    first's rows kept, each one's count, the last standing.
    */
    template<typename      Derived,
             DDatabaseType DbType,
             typename      Result>
    DResult<bool> sent_steps<Derived, DbType, Result>::m_read(
        int            _result,
        dj_db_pending& _pending
    )
    {
        auto& face   = m_connection->m_self().get_face();
        int   result = _result;

        for (;;)
        {
            // waiting still
            if (result == D_DB_WAIT)
            {
                return false;
            }

            // none left: the failure, if one came, or done
            if (result == D_DB_NOT_FOUND)
            {
                if (m_failure)
                {
                    return fail(std::move(*m_failure));
                }

                return true;
            }

            // a failure, described now, returned at the end; a second ends
            // it
            if (result != 0)
            {
                if (m_failure)
                {
                    return fail(std::move(*m_failure));
                }

                m_failure = m_fail(result);
            }
            else
            {
                // the first result's rows kept; each one's count
                if (!m_first)
                {
                    m_rows  = std::move(m_reading);
                    m_first = true;
                }

                m_changes = m_counted;
            }

            result = face.next_result_start(_pending, m_reading, m_counted);
        }
    }

    template<typename      Derived,
             DDatabaseType DbType,
             typename      Result>
    DFailure sent_steps<Derived, DbType, Result>::m_fail(
        int _result
    ) const
    {
        return layer_type::fail(m_connection->m_self().get_face().handle(),
                                DFailureKind::query,
                                m_operation,
                                _result);
    }

    /*
    sent_steps::m_guarded
      As run_guarded records a failure: a connection failure leaves the
    connection in error.
    */
    template<typename      Derived,
             DDatabaseType DbType,
             typename      Result>
    template<typename Step>
    DResult<bool> sent_steps<Derived, DbType, Result>::m_guarded(
        Step&& _step
    )
    {
        DResult<bool> stepped = _step();

        // a failure recorded, a lost connection in error
        if (!stepped)
        {
            if (stepped.error().m_kind == DFailureKind::connection)
            {
                m_connection->m_state = DConnectionState::error;
            }

            m_connection->m_capture(stepped.error());
        }

        return stepped;
    }

    // connect_steps's members
    /*
    connect_steps::begin
      As connect() begins: an open connection stays as it is; what is left
    of an earlier one goes; a session made or renewed; the state connecting.
    */
    template<typename      Derived,
             DDatabaseType DbType>
    DResult<bool> connect_steps<Derived, DbType>::begin(
        dj_db_pending& _pending
    )
    {
        connection_type& db = *m_connection;

        // an open connection stays as it is
        if (db.m_effective_state() == DConnectionState::connected)
        {
            return true;
        }

        // core/db never reconnects behind a program's back
        if (db.m_config.m_auto_reconnect)
        {
            return fail(
                DFailureKind::connection,
                D_DB_UNSUPPORTED,
                std::string(connection_type::traits_type::display_name) +
                    " connect_async: auto_reconnect is not supported; "
                    "reconnect() reconnects");
        }

        // what is left of an earlier connection goes first
        if (db.m_state != DConnectionState::disconnected)
        {
            db.m_close_quietly();
        }

        // a session for the statements to come, made or renewed
        if (db.m_session)
        {
            db.m_session->renew();
        }
        else
        {
            db.m_session = std::make_shared<session>();
        }

        db.m_state = DConnectionState::connecting;
        db.clear_error();

        return m_guarded(
            [this, &db, &_pending]() -> DResult<bool>
            {
                DResult<void> clean = db.m_refuse_nul_settings();

                // settings the layer reads whole, then the start
                if (!clean)
                {
                    return fail(std::move(clean.error()));
                }

                return m_after(db.m_self().connect_start_impl(_pending));
            });
    }

    template<typename      Derived,
             DDatabaseType DbType>
    DResult<bool> connect_steps<Derived, DbType>::advance(
        unsigned       _events,
        dj_db_pending& _pending
    )
    {
        return m_guarded(
            [this, _events, &_pending]() -> DResult<bool>
            {
                return m_after(m_connection->m_self().connect_continue_impl(
                                   _events,
                                   _pending));
            });
    }

    template<typename      Derived,
             DDatabaseType DbType>
    DResult<void> connect_steps<Derived, DbType>::take()
    {
        return DResult<void>();
    }

    template<typename      Derived,
             DDatabaseType DbType>
    void connect_steps<Derived, DbType>::ended() noexcept
    {
        return;
    }

    // cancel - a connect has nothing on the server to stop
    template<typename      Derived,
             DDatabaseType DbType>
    DResult<void> connect_steps<Derived, DbType>::cancel()
    {
        return DResult<void>();
    }

    template<typename      Derived,
             DDatabaseType DbType>
    void connect_steps<Derived, DbType>::abandon() noexcept
    {
        m_connection->m_self().connect_abandon_impl();
        m_connection->m_state = DConnectionState::disconnected;

        return;
    }

    /*
    connect_steps::m_after
      Connected: the vendor's setup, then the state connect() leaves.
    */
    template<typename      Derived,
             DDatabaseType DbType>
    DResult<bool> connect_steps<Derived, DbType>::m_after(
        DResult<int> _result
    )
    {
        connection_type& db = *m_connection;

        // a failure, or waiting still
        if (!_result)
        {
            return fail(std::move(_result.error()));
        }

        if (*_result == D_DB_WAIT)
        {
            return false;
        }

        DResult<void> setup = db.m_self().connect_finish_impl();

        if (!setup)
        {
            return fail(std::move(setup.error()));
        }

        db.m_state              = DConnectionState::connected;
        db.m_in_transaction     = false;
        db.m_auto_commit        = true;
        db.m_reconnect_attempts = 0;

        DResult<std::string> version = db.m_self().get_server_version_impl();

        // the version is for reading later; not having it costs nothing
        db.m_server_version = (version) ? std::move(*version)
                                        : std::string();

        return true;
    }

    /*
    connect_steps::m_guarded
      A failure leaves the connection in error, as connect()'s does, and so
    does an exception passing through, which the restorer sees to.
    */
    template<typename      Derived,
             DDatabaseType DbType>
    template<typename Step>
    DResult<bool> connect_steps<Derived, DbType>::m_guarded(
        Step&& _step
    )
    {
        DStateRestorer restorer(m_connection->m_state,
                                DConnectionState::error);
        DResult<bool>  stepped = _step();

        restorer.dismiss();

        // a failure recorded, the connection in error
        if (!stepped)
        {
            m_connection->m_state = DConnectionState::error;
            m_connection->m_capture(stepped.error());
        }

        return stepped;
    }

NS_END  // internal


//==============================================================================
// 2.  CAPABILITIES
//==============================================================================
// Whether a class has the operations that do not block, connect_async and
// the three SQL members (1.1): every class derived from DDatabaseConnection
// has them, done as they start where the vendor's face has no calls that do
// not wait, so the answer is a class's, not a client's. The trait serves from
// C++17; the concept forwards to it where the compiler has concepts.

// 2.1    Detectors
//------------------------------------------------------------------------------
// 2.1.1
// connect_async_t
//   detector: connect_async() method.
template<typename Type>
using connect_async_t = decltype(std::declval<Type&>().connect_async());

// 2.1.2
// execute_async_t
//   detector: execute_async(const std::string&) method.
template<typename Type>
using execute_async_t = decltype(std::declval<Type&>().execute_async(
    std::declval<const std::string&>()));

// 2.1.3
// execute_query_async_t
//   detector: execute_query_async(const std::string&) method.
template<typename Type>
using execute_query_async_t =
    decltype(std::declval<Type&>().execute_query_async(
                 std::declval<const std::string&>()));

// 2.1.4
// execute_update_async_t
//   detector: execute_update_async(const std::string&) method.
template<typename Type>
using execute_update_async_t =
    decltype(std::declval<Type&>().execute_update_async(
                 std::declval<const std::string&>()));

// 2.2    Traits
//------------------------------------------------------------------------------
// 2.2.1
// has_async_operations
//   trait: true if Type has connect_async and the three SQL members that do
// not block.
template<typename Type>
struct has_async_operations
{
    static constexpr bool value =
        ( is_detected<connect_async_t, clean_t<Type>>::value        &&
          is_detected<execute_async_t, clean_t<Type>>::value        &&
          is_detected<execute_query_async_t, clean_t<Type>>::value  &&
          is_detected<execute_update_async_t, clean_t<Type>>::value );
};

// 2.3    C++20 concepts
//------------------------------------------------------------------------------
#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_CONCEPTS

    // 2.3.1
    // async_connection
    //   concept: constrains connections with the operations that do not
    // block (has_async_operations).
    template<typename Type>
    concept async_connection =
        has_async_operations<Type>::value;

NS_END  // concepts

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_DATABASE_CONNECTION_HPP
