/*******************************************************************************
* djinterp [db]                                           database_statement.hpp
*
* Statements and result sets over the C layers, once for every vendor.
*   DBufferedResultSet is database.hpp's DResultSet over the rows a C layer
* returned (face::DRows): every row read when the query ran, held in one
* allocation, read through a cursor in any direction, and usable after the
* connection that made it is gone. Each value keeps the type the database
* gave it, and converts to another only where nothing is lost, as the C
* layers' conversions do.
*   DStreamingResultSet<Layer> is a DResultSet over a statement's run read a
* page at a time, as its cursor reaches the rows, rather than all at once: a
* page in memory, the cursor moving forward only. On MariaDB, MySQL and
* PostgreSQL the run holds the connection until it ends, and the session
* refuses everything else meanwhile, with the layer's own result for it.
*   DPreparedStatement<Layer> is database.hpp's statement over a face's
* prepared statement, for the layer Layer names. It belongs to its
* connection's session, which closes it when the connection closes, so that
* no statement outlives the connection it runs on; a closed statement then
* refuses to run, with a query failure. A failure is returned, as the
* connection's are, with the layer's result (db_failure.hpp).
*   A layer is described to the templates by a class of its own - DSqliteLayer
* in sqlite.hpp, DMariadbLayer in mysql_common.hpp, DPostgresLayer in
* postgres.hpp - that names:
*     statement_face    the face's statement class
*     handle_type       the connection handle a statement belongs to, as
*                       statement_face::statement_connection() returns it
*     utc_offset        what follows a point in time bound as text: "+00:00"
*                       where the database reads an offset, "" where it reads
*                       a UTC date and time as it is; not read where the
*                       statement's class binds one itself, by a member
*                       bind_time_point, as Neo4j's does
*     connection_lost   static, noexcept: whether a result means the database
*                       dropped the connection
*     fail              static: the failure for a failed call, given the
*                       handle, the DFailureKind, the operation's name and
*                       the result - a connection failure for a lost
*                       connection, which it may learn of from the handle
*                       where the result alone cannot say
*     holds_connection  static constexpr bool: whether a statement's run,
*                       read a page at a time, holds the connection until it
*                       ends - false for SQLite, which steps a statement while
*                       the connection runs others
*     busy_code         static constexpr int, where holds_connection: the
*                       layer's result for a call the run would refuse -
*                       2014 for MariaDB and MySQL, 08000 packed for
*                       PostgreSQL
*     cancel            static, where holds_connection: asks the server to
*                       stop what a connection runs, a query failure when
*                       it cannot - for the operations that do not block
*   DPreparedStatement's execute_query_async, execute_update_async and
* execute_async are its operations that do not block (database_async.hpp):
* over the face's execute_start and its continuations where it has them -
* MariaDB's client and libpq; libmysqlclient answers D_DB_UNSUPPORTED - and
* done as they start where it does not, as SQLite's. Each holds the
* connection while under way, and the statement's values with it.
*   Neither class is thread-safe: a connection, its statements and its result
* sets belong to one thread at a time, as each client's own do.
*
* HOW TO USE
* ----------
*     auto prepared = db.prepare("SELECT name FROM t WHERE id = ?");
*     if (prepared && (*prepared)->bind_long(1, 7))
*     {
*         auto rows = (*prepared)->execute_query();
*         if (rows && rows->next())
*             std::cout << rows->get_string(0)->value_or("") << '\n';
*     }
*
*   A buffered result set holds every row, and outlives the connection; a
* streaming one, from a connection's stream_query, reads a page at a time,
* its cursor's moves answering false at a failure that last_failure() then
* holds.
*
* OPTIONS
* -------
*   A streaming result set's page size, given where it is opened.
*
* CONFIGURATION
* -------------
*   C++17, below which the header compiles to nothing; it has no knob of its
* own.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/database_statement.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SESSIONS
    --------
    1.  The session
         1.  internal::session
2.  RESULT SETS
    -----------
    1.  Buffered result sets
         1.  DBufferedResultSet
    2.  Streaming result sets
         1.  DStreamingResultSet
3.  STATEMENTS
    ----------
    1.  Prepared statements
         1.  DPreparedStatement
    2.  Definitions
    3.  Streams' definitions
    4.  Operations that do not block
         1.  internal::statement_steps
*/

#ifndef DJINTERP_DB_DATABASE_STATEMENT_HPP
#define DJINTERP_DB_DATABASE_STATEMENT_HPP 1

// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <chrono>       // std::chrono::system_clock
#include <cstddef>      // std::size_t
#include <memory>       // std::shared_ptr, std::unique_ptr
#include <optional>     // std::optional
#include <string>       // std::string
#include <type_traits>  // std::is_same_v, std::decay_t
#include <utility>      // std::declval, std::move
#include <variant>      // std::visit
#include <vector>       // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"          // framework root
#include "../../../cpp/meta/type_traits.hpp"  // is_detected_v
#include "db_face.hpp"                        // face::DRows, face::DStringArg,
                                              // d_db_*
#include "./database.hpp"                     // DValue, DResultSet, DStatement,
                                              // DFailure, DResult
#include "./database_async.hpp"               // DAsyncOperation
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int32_t,
                                                       // int64_t, uint8_t


NS_DJINTERP
NS_DB


//==============================================================================
// 1.  SESSIONS
//==============================================================================

// 1.1    The session
//------------------------------------------------------------------------------
// 1.1.1
// internal::session
//   class: what a connection shares with the statements prepared on it: the
// statements still open, which close_all() closes before the connection
// closes; the rows the latest statement changed; whether a statement found
// the connection lost; and the stream whose run holds the connection, while
// one does, with the result the layer would give anything else meanwhile.
// Held by std::shared_ptr, so that a statement that outlives its connection
// still has a session to leave. Not copyable.
NS_INTERNAL

    class session
    {
    public:
        // closer
        //   type: finalizes one statement, given the address it enrolled.
        using closer = void (*)(void*) noexcept;

        session() noexcept;

        session(
            const session& _other
        ) = delete;

        session& operator=(
            const session& _other
        ) = delete;

        /**
         * @brief Enrolls a statement, to be closed by close_all().
         *
         * @param[in] _statement  the statement's address, the closer's
         *                        argument.
         * @param[in] _close      finalizes it.
         * @throws std::bad_alloc when the session cannot grow.
         */
        void enroll(
            void*  _statement,
            closer _close
        );

        // withdrawing, closing - withdraw forgets one statement, which
        // closes itself; close_all closes every statement enrolled and forgets
        // them all, as the connection closes
        void withdraw(
            void* _statement
        ) noexcept;

        void close_all() noexcept;

        // state - the rows the latest statement changed, as each run
        // records them; whether a statement found the connection lost; and
        // starting afresh for a new connection
        void record(
            re_std::int64_t _changes
        ) noexcept;

        re_std::int64_t changes() const noexcept;

        void mark_lost() noexcept;

        bool lost() const noexcept;

        void renew() noexcept;

        // holding - hold names the stream whose run holds the connection,
        // and the result the layer gives any other call meanwhile; release
        // forgets it, when it is that stream; holder answers it, NULL while
        // the connection is free, and busy_code its result. close_all and
        // renew free the connection too.
        void hold(
            const void* _stream,
            int         _busy_code
        ) noexcept;

        void release(
            const void* _stream
        ) noexcept;

        const void* holder() const noexcept;

        int busy_code() const noexcept;

    private:
        // entry
        //   struct: one statement enrolled.
        struct entry
        {
            void*  m_statement;
            closer m_close;
        };

        std::vector<entry> m_entries;
        re_std::int64_t    m_changes;
        bool               m_lost;
        const void*        m_holder;
        int                m_busy_code;
    };

NS_END  // internal


//==============================================================================
// 2.  RESULT SETS
//==============================================================================

// 2.1    Buffered result sets
//------------------------------------------------------------------------------
// 2.1.1
// DBufferedResultSet
//   class: the rows a query returned, all of them, read through a cursor. The
// cursor starts before the first row (current_row() -1) and stops after the
// last (current_row() == row_count()); next, previous, first, last and
// absolute move it and answer whether it is on a row, absolute counting from
// 0 and, for a negative row, back from the end, -1 being the last.
//   A value keeps the type the database gave it: NULL; an integer, as a
// boolean in a boolean column, as re_std::int32_t in an integer column whose
// value fits, otherwise re_std::int64_t; a real number; text; bytes. get_bool,
// get_int, get_long and get_double read a value as their type where it is one
// or converts to it exactly, as db_common.h's conversions say, and return a
// conversion failure, D_DB_MISMATCH, where it does not; get_string reads
// text, bytes, and a number written as value_to_string writes it;
// get_binary reads bytes, and text as its bytes. Each answers std::nullopt
// for NULL. column_index answers a query failure, D_DB_NOT_FOUND, for a name
// no column has. A value read with no current row, a column index past the
// last and a name no column has break a precondition: std::out_of_range
// where exceptions are on, the program ended where they are off
// (db_failure.hpp). Not copyable; movable.
class DBufferedResultSet : public DResultSet<DBufferedResultSet>
{
public:
    // construction - empty, or holding the rows a layer filled
    DBufferedResultSet() noexcept;

    explicit
    DBufferedResultSet(
        face::DRows&& _rows
    ) noexcept;

    ~DBufferedResultSet() = default;

    DBufferedResultSet(
        DBufferedResultSet&& _other
    ) noexcept;

    DBufferedResultSet& operator=(
        DBufferedResultSet&& _other
    ) noexcept;

    // navigation - each moves the cursor and answers whether it is on a row
    bool next() noexcept;

    bool previous() noexcept;

    bool first() noexcept;

    bool last() noexcept;

    bool absolute(
        re_std::int64_t _row
    ) noexcept;

    // metadata - column_name and column_type break a precondition for a
    // column that is not there; column_index finds a name exactly, or
    // failing that without ASCII case, or answers D_DB_NOT_FOUND
    std::size_t column_count() const noexcept;

    std::string column_name(
        std::size_t _index
    ) const;

    DFieldType column_type(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::size_t> column_index(
        const std::string& _name
    ) const;

    re_std::int64_t row_count() const noexcept;

    re_std::int64_t current_row() const noexcept;

    // values by column index - the current row's, as the class describes
    DValue get_value(
        std::size_t _index
    ) const;

    bool is_null(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::optional<bool>> get_bool(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::optional<re_std::int32_t>> get_int(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::optional<re_std::int64_t>> get_long(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::optional<double>> get_double(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::optional<std::string>> get_string(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::optional<std::vector<re_std::uint8_t>>> get_binary(
        std::size_t _index
    ) const;

    // values by column name - column_index(name), then as by index
    DValue get_value(
        const std::string& _name
    ) const;

    bool is_null(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<std::optional<bool>> get_bool(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<std::optional<re_std::int32_t>> get_int(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<std::optional<re_std::int64_t>> get_long(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<std::optional<double>> get_double(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<std::optional<std::string>> get_string(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<std::optional<std::vector<re_std::uint8_t>>> get_binary(
        const std::string& _name
    ) const;

    /**
     * @brief Reads the current row as values by column name.
     *
     * @pre The cursor is on a row: otherwise a broken precondition,
     *      std::out_of_range.
     * @return the row; where two columns share a name, the first's value.
     */
    DRow get_current_row() const;

    /**
     * @brief Reads the rows after the cursor, as get_current_row reads each,
     *        and moves the cursor after the last: every row, for a result set
     *        no one has moved through.
     *
     * @return the rows, in order; a buffered result set never fails, but
     *         answers as a stream does.
     */
    D_NODISCARD DResult<DResultRows> get_all_rows();

    /**
     * @brief Releases the rows.
     *
     * @post The result set is empty, its cursor before the first row; every
     *       reference obtained from rows() is invalid.
     */
    void close() noexcept;

    // rows - the C rows themselves, for reading values exactly as the
    // layer holds them (face::DRows, db_common.h's dj_db_value)
    const face::DRows& rows() const noexcept;

private:
    // m_require_row, m_value, m_index - a broken precondition unless the
    // cursor is on a row; the current row's value in a column, the column
    // past the last a broken precondition; and a name's column, a name no
    // column has a broken precondition
    void m_require_row(
        const char* _caller
    ) const;

    const struct dj_db_value& m_value(
        std::size_t _index,
        const char* _caller
    ) const;

    std::size_t m_index(
        const std::string& _name,
        const char*        _caller
    ) const;

    face::DRows      m_rows;
    re_std::int64_t  m_cursor;
};

// forward declarations
// 2.2    Streaming result sets
//------------------------------------------------------------------------------
// DPreparedStatement, declared for the streams that run over it (3.1.1)
template<typename Layer>
class DPreparedStatement;

// internal::statement_steps, declared for the statements whose operations
// it makes (3.4.1)
NS_INTERNAL

    // forward declarations
    template<typename Layer,
             typename Result>
    class statement_steps;

NS_END  // internal

// stream_page_size
//   constant: the rows a stream reads a page at a time where a program names
// no number (DPreparedStatement::execute_stream; a connection's
// stream_query).
inline constexpr std::size_t stream_page_size = 256u;

// 2.2.1
// DStreamingResultSet
//   class template: the rows of a statement's run, read a page at a time as
// the cursor reaches them (DPreparedStatement::execute_stream; a
// connection's stream_query), one page held. The cursor moves forward: next()
// moves one row on, reading the next page when the one held is spent; last()
// and absolute() to a later row read ahead, keeping the page they land in;
// previous(), and first() or absolute() to a row before the cursor, fail
// with a query failure, D_DB_UNSUPPORTED - first() excepted while the first
// page is the one held, and a negative absolute(), which reads to the end
// and counts back, where the row is in the last page. A move that fails
// answers false, and last_failure() holds its failure until the next move.
// row_count() is -1 until the last page has been read; current_row() counts
// from 0 across pages.
// Values, the columns and get_current_row() read the current page as
// DBufferedResultSet reads its rows; the columns come with every page, the
// last too, though it be empty.
//   On MariaDB, MySQL and PostgreSQL the run holds the connection until it
// ends (Layer::holds_connection): every other operation of the connection,
// and every other statement's run, fails with a query failure,
// Layer::busy_code, without calling the layer. On every vendor the
// statement's own values cannot change meanwhile: binding or clearing them
// fails, D_DB_INVALID_ARGUMENT. The run ends with its last page - one
// shorter than the page size -, a failure, close() or the destructor;
// running the statement again, closing it, or closing the connection ends
// it too, and closes the stream, whose next move fails. A failure reading a
// page is the move's, with the layer's result, and ends the run. Not
// copyable or movable: its statement knows it by its address.
template<typename Layer>
class DStreamingResultSet : public DResultSet<DStreamingResultSet<Layer>>
{
public:
    using layer_type = Layer;

    /**
     * @brief Ends the run, unless it has ended, and releases the page.
     */
    ~DStreamingResultSet();

    DStreamingResultSet(
        const DStreamingResultSet& _other
    ) = delete;

    DStreamingResultSet& operator=(
        const DStreamingResultSet& _other
    ) = delete;

    DStreamingResultSet(
        DStreamingResultSet&& _other
    ) = delete;

    DStreamingResultSet& operator=(
        DStreamingResultSet&& _other
    ) = delete;

    // navigation - each answers whether the cursor is on a row; false, its
    // failure in last_failure(), on a closed stream, and as the class
    // describes for a move backward or a page that fails
    bool next();

    bool previous();

    bool first();

    bool last();

    bool absolute(
        re_std::int64_t _row
    );

    // metadata - as DBufferedResultSet's, of the page held; row_count -1
    // until the last page is read, then every row the run gave; current_row
    // from 0 across pages, -1 before the first row and row_count() after the
    // last
    std::size_t column_count() const noexcept;

    std::string column_name(
        std::size_t _index
    ) const;

    DFieldType column_type(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::size_t> column_index(
        const std::string& _name
    ) const;

    re_std::int64_t row_count() const noexcept;

    re_std::int64_t current_row() const noexcept;

    // values by column index and by name - the current row's, as
    // DBufferedResultSet reads them
    DValue get_value(
        std::size_t _index
    ) const;

    bool is_null(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::optional<bool>> get_bool(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::optional<re_std::int32_t>> get_int(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::optional<re_std::int64_t>> get_long(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::optional<double>> get_double(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::optional<std::string>> get_string(
        std::size_t _index
    ) const;

    D_NODISCARD DResult<std::optional<std::vector<re_std::uint8_t>>> get_binary(
        std::size_t _index
    ) const;

    DValue get_value(
        const std::string& _name
    ) const;

    bool is_null(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<std::optional<bool>> get_bool(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<std::optional<re_std::int32_t>> get_int(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<std::optional<re_std::int64_t>> get_long(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<std::optional<double>> get_double(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<std::optional<std::string>> get_string(
        const std::string& _name
    ) const;

    D_NODISCARD DResult<std::optional<std::vector<re_std::uint8_t>>> get_binary(
        const std::string& _name
    ) const;

    // rows - the current row by column name, as DBufferedResultSet's; and
    // every row after the cursor, read to the run's end, the cursor after
    // the last
    DRow get_current_row() const;

    D_NODISCARD DResult<DResultRows> get_all_rows();

    /**
     * @brief Ends the run, reading away whatever rows it had left, and
     *        releases the page.
     *
     * @post The stream is closed: a move fails, and the connection is free
     *       of it.
     */
    void close() noexcept;

    // state - whether the stream is open, and whether its run has ended
    // (the last page read, or a failure); the latest move's failure, if it
    // failed; the page held, for reading values exactly as the layer holds
    // them
    bool is_open() const noexcept;

    bool is_ended() const noexcept;

    const std::optional<DFailure>& last_failure() const noexcept;

    const DBufferedResultSet& page() const noexcept;

private:
    friend class DPreparedStatement<Layer>;

    // made by the statement it reads, which has begun the run
    DStreamingResultSet(
        DPreparedStatement<Layer>& _statement,
        std::size_t                _page_size
    ) noexcept;

    // m_fetch - the next page, the run ended with a short one; a failure
    // ends the run, and names `_operation`
    DResult<DBufferedResultSet> m_fetch(
        const char* _operation
    );

    // m_end_run - the run over: the connection free of it
    void m_end_run() noexcept;

    // m_detach - the statement ending the stream: closed, its page released
    void m_detach() noexcept;

    // m_begin_move - a move begun: the latest failure forgotten, and false,
    // the failure kept, for a closed stream; m_backward and m_failed - false,
    // D_DB_UNSUPPORTED kept for a move to a row the stream no longer holds,
    // and a failure kept
    bool m_begin_move(
        const char* _operation
    );

    bool m_backward(
        const char* _operation
    );

    bool m_failed(
        DFailure _failure
    ) noexcept;

    DPreparedStatement<Layer>*                 m_statement;
    std::unique_ptr<DPreparedStatement<Layer>> m_owned;
    DBufferedResultSet                         m_page;
    std::size_t                                m_page_size;
    re_std::int64_t                            m_base;
    bool                                       m_ended;
    bool                                       m_open;
    std::optional<DFailure>                    m_failure;
};


//==============================================================================
// 3.  STATEMENTS
//==============================================================================

// 3.1    Prepared statements
//------------------------------------------------------------------------------
// 3.1.1
// DPreparedStatement
//   class template: a statement a connection prepared, for the layer Layer
// describes (the header's description says what it names). Parameters are
// numbered from 1, as each layer numbers them, and written as the database
// writes them: `?` for SQLite, MariaDB and MySQL, `$1` for PostgreSQL. A
// parameter never bound is NULL; a value stays bound until another is bound
// or clear_parameters() clears them, across runs. Each run starts from the
// beginning and leaves the statement ready for the next. Binding by name
// exists where the layer names parameters (SQLite: `:name`, `@name`,
// `$name`, the prefix included). Every member that runs or binds returns a
// query failure when the statement is closed, and, with the layer's result,
// when the call fails. Not copyable or movable: the session knows it by its
// address, and a connection hands it out as std::unique_ptr.
template<typename Layer>
class DPreparedStatement : public DStatement<DPreparedStatement<Layer>>
{
public:
    using layer_type     = Layer;
    using statement_face = typename Layer::statement_face;

    /**
     * @brief Takes a statement a face prepared, and enrolls it in its
     *        connection's session.
     *
     * @param[in] _session    the connection's session.
     * @param[in] _statement  the face's statement, prepared; taken.
     * @throws std::bad_alloc when the session cannot grow; the statement is
     *         then finalized.
     */
    DPreparedStatement(
        std::shared_ptr<internal::session> _session,
        statement_face&&                   _statement
    );

    /**
     * @brief Finalizes the statement, unless the session closed it first, and
     *        leaves the session.
     */
    ~DPreparedStatement();

    DPreparedStatement(
        const DPreparedStatement& _other
    ) = delete;

    DPreparedStatement& operator=(
        const DPreparedStatement& _other
    ) = delete;

    DPreparedStatement(
        DPreparedStatement&& _other
    ) = delete;

    DPreparedStatement& operator=(
        DPreparedStatement&& _other
    ) = delete;

    // binding by index - each returns a query failure for a parameter the
    // statement does not have, with the layer's result; bind_string also
    // for text that holds a NUL, D_DB_INVALID_ARGUMENT, which bind_binary
    // binds instead
    D_NODISCARD DResult<void> bind_null(
        std::size_t _index
    );

    D_NODISCARD DResult<void> bind_bool(
        std::size_t _index,
        bool        _value
    );

    D_NODISCARD DResult<void> bind_int(
        std::size_t     _index,
        re_std::int32_t _value
    );

    D_NODISCARD DResult<void> bind_long(
        std::size_t     _index,
        re_std::int64_t _value
    );

    D_NODISCARD DResult<void> bind_double(
        std::size_t _index,
        double      _value
    );

    D_NODISCARD DResult<void> bind_string(
        std::size_t        _index,
        const std::string& _value
    );

    D_NODISCARD DResult<void> bind_binary(
        std::size_t                         _index,
        const std::vector<re_std::uint8_t>& _value
    );

    /**
     * @brief Binds a value of any of value's types: NULL, a boolean, an
     *        integer, a double, text, bytes, or a point in time.
     *
     * @note A point in time is bound as value_to_string writes it, its UTC
     *       date and time, followed by the layer's utc_offset: "+00:00" for
     *       PostgreSQL, nothing for SQLite, MariaDB and MySQL. Neo4j's
     *       statement binds it as one, a ZONED DATETIME in UTC. A MySQL or
     *       MariaDB TIMESTAMP column reads it in the session's time zone, so
     *       a program that stores points in time there sets time_zone to
     *       '+00:00' first.
     *
     * @param[in] _index  the parameter, from 1.
     * @param[in] _value  the value.
     * @return as the bind member for the value's type returns.
     */
    D_NODISCARD DResult<void> bind_value(
        std::size_t   _index,
        const DValue& _value
    );

    // binding by name - where the layer names parameters; each returns a
    // query failure, D_DB_NOT_FOUND, for a name no parameter has, and
    // otherwise as binding by index
    template<typename Face = statement_face,
             typename      = decltype(std::declval<const Face&>().
                                 parameter_index(
                                          std::declval<face::DStringArg>(),
                                          std::declval<std::size_t&>()))>
    D_NODISCARD DResult<std::size_t> parameter_index(
        const std::string& _name
    ) const;

    template<typename Face = statement_face,
             typename      = decltype(std::declval<const Face&>().
                                 parameter_index(
                                          std::declval<face::DStringArg>(),
                                          std::declval<std::size_t&>()))>
    D_NODISCARD DResult<void> bind_null(
        const std::string& _name
    );

    template<typename Face = statement_face,
             typename      = decltype(std::declval<const Face&>().
                                 parameter_index(
                                          std::declval<face::DStringArg>(),
                                          std::declval<std::size_t&>()))>
    D_NODISCARD DResult<void> bind_bool(
        const std::string& _name,
        bool               _value
    );

    template<typename Face = statement_face,
             typename      = decltype(std::declval<const Face&>().
                                 parameter_index(
                                          std::declval<face::DStringArg>(),
                                          std::declval<std::size_t&>()))>
    D_NODISCARD DResult<void> bind_int(
        const std::string& _name,
        re_std::int32_t    _value
    );

    template<typename Face = statement_face,
             typename      = decltype(std::declval<const Face&>().
                                 parameter_index(
                                          std::declval<face::DStringArg>(),
                                          std::declval<std::size_t&>()))>
    D_NODISCARD DResult<void> bind_long(
        const std::string& _name,
        re_std::int64_t    _value
    );

    template<typename Face = statement_face,
             typename      = decltype(std::declval<const Face&>().
                                 parameter_index(
                                          std::declval<face::DStringArg>(),
                                          std::declval<std::size_t&>()))>
    D_NODISCARD DResult<void> bind_double(
        const std::string& _name,
        double             _value
    );

    template<typename Face = statement_face,
             typename      = decltype(std::declval<const Face&>().
                                 parameter_index(
                                          std::declval<face::DStringArg>(),
                                          std::declval<std::size_t&>()))>
    D_NODISCARD DResult<void> bind_string(
        const std::string& _name,
        const std::string& _value
    );

    template<typename Face = statement_face,
             typename      = decltype(std::declval<const Face&>().
                                 parameter_index(
                                          std::declval<face::DStringArg>(),
                                          std::declval<std::size_t&>()))>
    D_NODISCARD DResult<void> bind_binary(
        const std::string&                  _name,
        const std::vector<re_std::uint8_t>& _value
    );

    template<typename Face = statement_face,
             typename      = decltype(std::declval<const Face&>().
                                 parameter_index(
                                          std::declval<face::DStringArg>(),
                                          std::declval<std::size_t&>()))>
    D_NODISCARD DResult<void> bind_value(
        const std::string& _name,
        const DValue&      _value
    );

    /**
     * @brief Runs the statement, and returns its rows.
     *
     * @return the rows, all of them, held apart from the statement and the
     *         connection; a query failure when the statement is closed or
     *         the run fails; a connection failure when the database dropped
     *         the connection.
     */
    D_NODISCARD DResult<DBufferedResultSet> execute_query();

    /**
     * @brief Runs the statement, and counts the rows it changed.
     *
     * @return the rows it inserted, updated or deleted, or returned for a
     *         statement that returns rows, as the layer counts them; the
     *         connection's get_affected_rows() answers the same until another
     *         statement runs; or a failure, as execute_query's.
     */
    D_NODISCARD DResult<re_std::int64_t> execute_update();

    /**
     * @brief Runs the statement, as execute_update does.
     *
     * @return nothing; or a failure, as execute_update's.
     */
    D_NODISCARD DResult<void> execute();

    /**
     * @brief Runs the statement, and returns its rows, as execute_query
     *        does, without waiting: an operation to drive
     *        (database_async.hpp).
     *
     * @note The statement must outlive the operation. While it is under
     *       way, binding and clearing fail with Layer::busy_code, as
     *       everything else on the connection does.
     *
     * @return the operation; its result() is what execute_query returns -
     *         D_DB_UNSUPPORTED with libmysqlclient.
     */
    DAsyncOperation<DBufferedResultSet> execute_query_async();

    // the counts that do not block - execute_update_async and
    // execute_async run the statement as execute_update and execute do,
    // as execute_query_async runs it: operations whose result() is the
    // count, and nothing
    DAsyncOperation<re_std::int64_t> execute_update_async();

    DAsyncOperation<void> execute_async();

    /**
     * @brief Runs the statement, its rows to be read a page at a time as the
     *        stream's cursor reaches them (DStreamingResultSet).
     *
     * @note The stream's own run, if one is open, ends first. On MariaDB,
     *       MySQL and PostgreSQL the run holds the connection until it ends;
     *       on every vendor the statement's values cannot change until then.
     *       The first page is read before the call returns, so that the
     *       columns are known and a statement the database refuses fails
     *       here.
     *
     * @param[in] _page_size  the most rows a page holds; 1 or more.
     * @return the stream, which reads through this statement: it must not
     *         outlive it, and running the statement again closes it. A
     *         query failure when the statement is closed, for a page size
     *         of 0 (D_DB_INVALID_ARGUMENT), while another statement's stream
     *         holds the connection (Layer::busy_code), or when the run
     *         fails; a connection failure when the database dropped the
     *         connection.
     */
    D_NODISCARD
    DResult<std::unique_ptr<DStreamingResultSet<Layer>>> execute_stream(
        std::size_t _page_size = stream_page_size
    );

    /**
     * @brief Runs a statement as execute_stream does, the stream taking the
     *        statement, which then lives as long as it: a connection's
     *        stream_query.
     *
     * @param[in] _statement  the statement; taken.
     * @param[in] _page_size  as execute_stream's.
     * @return the stream, holding the statement; or a failure, as
     *         execute_stream's, the statement then closed.
     */
    D_NODISCARD static
    DResult<std::unique_ptr<DStreamingResultSet<Layer>>> stream(
        std::unique_ptr<DPreparedStatement> _statement,
        std::size_t                         _page_size
    );

    // describing - the number of the highest parameter; a query failure
    // when the statement is closed
    D_NODISCARD DResult<std::size_t> parameter_count() const;

    // clearing, resetting - clear_parameters makes every parameter NULL
    // again, and fails as binding does; reset does nothing, every run
    // starting from the beginning and leaving the statement ready
    D_NODISCARD DResult<void> clear_parameters();

    void reset() noexcept;

    /**
     * @brief Finalizes the statement, and leaves the session.
     *
     * @post The statement is closed: every member that runs or binds fails.
     */
    void close() noexcept;

    // state and handle - whether the statement is still open, and the
    // layer's own statement, for its calls, NULL once closed
    bool is_open() const noexcept;

    auto get_native_handle() const noexcept;

private:
    friend class DStreamingResultSet<Layer>;

    template<typename Type,
             typename Result>
    friend class internal::statement_steps;

    // m_require_open - a query failure for a closed statement
    DResult<void> m_require_open(
        const char* _operation
    ) const;

    // m_require_free - a query failure, Layer's busy_code, while another
    // statement's stream, or an operation that does not block, holds the
    // connection; m_require_unstreamed - a query failure,
    // D_DB_INVALID_ARGUMENT, while the statement's own stream's run is open,
    // and Layer's busy_code while an operation of its own is under way, for
    // a call that would change its values; m_require_bindable - both
    // m_require_open and m_require_unstreamed, for a binding
    DResult<void> m_require_free(
        const char* _operation
    ) const;

    DResult<void> m_require_unstreamed(
        const char* _operation
    ) const;

    DResult<void> m_require_bindable(
        const char* _operation
    ) const;

    // m_end_stream - the statement's stream, if it has one, ended: its run
    // read away, the connection freed, the stream closed
    void m_end_stream() noexcept;

    // m_check - nothing for 0; for any other result, the failure the layer
    // makes of it, a lost connection marked in the session
    DResult<void> m_check(
        int         _result,
        const char* _operation
    ) const;

    // m_close_from_session - the session's closer for this class
    static
    void m_close_from_session(
        void* _self
    ) noexcept;

    std::shared_ptr<internal::session> m_session;
    statement_face                     m_statement;
    DStreamingResultSet<Layer>*        m_stream;
    const void*                        m_operation;
};

// 3.2    Definitions
//------------------------------------------------------------------------------
NS_INTERNAL

    // bind_time_point_t
    //   type: the call by which a statement's class binds a point in time as
    // one, where it can, rather than as text.
    template<typename Face>
    using bind_time_point_t = decltype(std::declval<Face&>().bind_time_point(
        std::declval<std::size_t>(),
        std::declval<std::chrono::system_clock::time_point>()));

NS_END  // internal

// DPreparedStatement's members, which every vendor instantiates for its
// layer; each vendor's source instantiates its own explicitly, and its
// header declares that instantiation extern.

/*
DPreparedStatement::DPreparedStatement
  The face statement moves in first, so that if enrolling fails the member's
destructor finalizes it: nothing leaks, and nothing is left enrolled.
*/
template<typename Layer>
DPreparedStatement<Layer>::DPreparedStatement(
    std::shared_ptr<internal::session> _session,
    statement_face&&                   _statement
)
    : m_session(std::move(_session)),
      m_statement(std::move(_statement)),
      m_stream(nullptr),
      m_operation(nullptr)
{
    m_session->enroll(this,
                      &DPreparedStatement::m_close_from_session);
}

/*
DPreparedStatement::~DPreparedStatement
  Withdrawing first: once the session forgets the statement, nothing else
can reach it while the member finalizes it; its stream, if it has one, ends
before the statement it reads goes.
*/
template<typename Layer>
DPreparedStatement<Layer>::
~DPreparedStatement()
{
    m_session->withdraw(this);
    m_end_stream();
}

template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::bind_null(
    std::size_t _index
)
{
    DResult<void> ready = m_require_bindable("bind_null");

    // a statement that cannot take a value says why
    if (!ready)
    {
        return ready;
    }

    return m_check(m_statement.bind_null(_index),
                   "bind_null");
}

template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::bind_bool(
    std::size_t _index,
    bool        _value
)
{
    DResult<void> ready = m_require_bindable("bind_bool");

    // a statement that cannot take a value says why
    if (!ready)
    {
        return ready;
    }

    return m_check(m_statement.bind_bool(_index,
                                         _value),
                   "bind_bool");
}

template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::bind_int(
    std::size_t     _index,
    re_std::int32_t _value
)
{
    DResult<void> ready = m_require_bindable("bind_int");

    // a statement that cannot take a value says why
    if (!ready)
    {
        return ready;
    }

    return m_check(m_statement.bind_int64(_index,
                                          _value),
                   "bind_int");
}

template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::bind_long(
    std::size_t     _index,
    re_std::int64_t _value
)
{
    DResult<void> ready = m_require_bindable("bind_long");

    // a statement that cannot take a value says why
    if (!ready)
    {
        return ready;
    }

    return m_check(m_statement.bind_int64(_index,
                                          _value),
                   "bind_long");
}

template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::bind_double(
    std::size_t _index,
    double      _value
)
{
    DResult<void> ready = m_require_bindable("bind_double");

    // a statement that cannot take a value says why
    if (!ready)
    {
        return ready;
    }

    return m_check(m_statement.bind_double(_index,
                                           _value),
                   "bind_double");
}

/*
DPreparedStatement::bind_string
  The layers take text as a C string, so a NUL inside would end it early and
bind less than the caller gave; the text is refused instead, the way to bind
such bytes named in the message.
*/
template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::bind_string(
    std::size_t        _index,
    const std::string& _value
)
{
    DResult<void> ready = m_require_bindable("bind_string");

    // a statement that cannot take a value says why
    if (!ready)
    {
        return ready;
    }

    // text with a NUL inside cannot cross as a C string
    if (_value.find('\0') != std::string::npos)
    {
        return internal::fail(DFailureKind::query,
                              D_DB_INVALID_ARGUMENT,
                              "bind_string: the text holds a NUL character, "
                              "which only bind_binary can bind");
    }

    return m_check(m_statement.bind_text(_index,
                                         _value.c_str()),
                   "bind_string");
}

/*
DPreparedStatement::bind_binary
  An empty vector's data() may be NULL, which the layers read as SQL NULL;
an empty BLOB needs a pointer to no bytes, so one is supplied.
*/
template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::bind_binary(
    std::size_t                         _index,
    const std::vector<re_std::uint8_t>& _value
)
{
    static const re_std::uint8_t none = 0u;

    DResult<void> ready = m_require_bindable("bind_binary");

    // a statement that cannot take a value says why
    if (!ready)
    {
        return ready;
    }

    return m_check(m_statement.bind_blob(_index,
                                         (_value.empty()) ? &none
                                                          : _value.data(),
                                         _value.size()),
                   "bind_binary");
}

/*
DPreparedStatement::bind_value
  One bind call per alternative; a point in time goes through value_to_string,
so that what is bound is what the utilities write and read back.
*/
template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::bind_value(
    std::size_t   _index,
    const DValue& _value
)
{
    return std::visit(
        [this, _index](const auto& _held) -> DResult<void>
        {
            using held_type = std::decay_t<decltype(_held)>;

            // each alternative to the bind for its type
            if constexpr (std::is_same_v<held_type, std::monostate>)
            {
                return bind_null(_index);
            }
            else if constexpr (std::is_same_v<held_type, bool>)
            {
                return bind_bool(_index,
                                 _held);
            }
            else if constexpr (std::is_same_v<held_type, re_std::int32_t>)
            {
                return bind_int(_index,
                                _held);
            }
            else if constexpr (std::is_same_v<held_type, re_std::int64_t>)
            {
                return bind_long(_index,
                                 _held);
            }
            else if constexpr (std::is_same_v<held_type, double>)
            {
                return bind_double(_index,
                                   _held);
            }
            else if constexpr (std::is_same_v<held_type, std::string>)
            {
                return bind_string(_index,
                                   _held);
            }
            else if constexpr (std::is_same_v<held_type,
                                              std::vector<re_std::uint8_t>>)
            {
                return bind_binary(_index,
                                   _held);
            }
            else if constexpr (is_detected_v<internal::bind_time_point_t,
                                             statement_face>)
            {
                DResult<void> ready = m_require_bindable("bind_value");

                // an open statement, whose stream is not being read
                if (!ready)
                {
                    return ready;
                }

                return m_check(m_statement.bind_time_point(_index,
                                                           _held),
                               "bind_value");
            }
            else
            {
                return bind_string(_index,
                                   value_to_string(DValue(_held)) +
                                       Layer::utc_offset);
            }
        },
        _value);
}

template<typename Layer>
template<typename Face,
         typename>
DResult<std::size_t>
DPreparedStatement<Layer>::parameter_index(
    const std::string& _name
) const
{
    std::size_t    index  = 0u;
    DResult<void> opened = m_require_open("parameter_index");

    // a closed statement has no parameters to name
    if (!opened)
    {
        return internal::fail(std::move(opened.error()));
    }

    const int result = m_statement.parameter_index(_name.c_str(),
                                                   index);

    // a name no parameter has is the caller's to hear of by name
    if (result == D_DB_NOT_FOUND)
    {
        return internal::fail(DFailureKind::query,
                              D_DB_NOT_FOUND,
                              "parameter_index: the statement has no "
                              "parameter named " + _name);
    }

    DResult<void> checked = m_check(result,
                                    "parameter_index");

    // any other result is the layer's failure
    if (!checked)
    {
        return internal::fail(std::move(checked.error()));
    }

    return index;
}

template<typename Layer>
template<typename Face,
         typename>
DResult<void>
DPreparedStatement<Layer>::bind_null(
    const std::string& _name
)
{
    DResult<std::size_t> index = parameter_index(_name);

    // a name no parameter has binds nothing
    if (!index)
    {
        return internal::fail(std::move(index.error()));
    }

    return bind_null(*index);
}

template<typename Layer>
template<typename Face,
         typename>
DResult<void>
DPreparedStatement<Layer>::bind_bool(
    const std::string& _name,
    bool               _value
)
{
    DResult<std::size_t> index = parameter_index(_name);

    // a name no parameter has binds nothing
    if (!index)
    {
        return internal::fail(std::move(index.error()));
    }

    return bind_bool(*index,
                     _value);
}

template<typename Layer>
template<typename Face,
         typename>
DResult<void>
DPreparedStatement<Layer>::bind_int(
    const std::string& _name,
    re_std::int32_t    _value
)
{
    DResult<std::size_t> index = parameter_index(_name);

    // a name no parameter has binds nothing
    if (!index)
    {
        return internal::fail(std::move(index.error()));
    }

    return bind_int(*index,
                    _value);
}

template<typename Layer>
template<typename Face,
         typename>
DResult<void>
DPreparedStatement<Layer>::bind_long(
    const std::string& _name,
    re_std::int64_t    _value
)
{
    DResult<std::size_t> index = parameter_index(_name);

    // a name no parameter has binds nothing
    if (!index)
    {
        return internal::fail(std::move(index.error()));
    }

    return bind_long(*index,
                     _value);
}

template<typename Layer>
template<typename Face,
         typename>
DResult<void>
DPreparedStatement<Layer>::bind_double(
    const std::string& _name,
    double             _value
)
{
    DResult<std::size_t> index = parameter_index(_name);

    // a name no parameter has binds nothing
    if (!index)
    {
        return internal::fail(std::move(index.error()));
    }

    return bind_double(*index,
                       _value);
}

template<typename Layer>
template<typename Face,
         typename>
DResult<void>
DPreparedStatement<Layer>::bind_string(
    const std::string& _name,
    const std::string& _value
)
{
    DResult<std::size_t> index = parameter_index(_name);

    // a name no parameter has binds nothing
    if (!index)
    {
        return internal::fail(std::move(index.error()));
    }

    return bind_string(*index,
                       _value);
}

template<typename Layer>
template<typename Face,
         typename>
DResult<void>
DPreparedStatement<Layer>::bind_binary(
    const std::string&                  _name,
    const std::vector<re_std::uint8_t>& _value
)
{
    DResult<std::size_t> index = parameter_index(_name);

    // a name no parameter has binds nothing
    if (!index)
    {
        return internal::fail(std::move(index.error()));
    }

    return bind_binary(*index,
                       _value);
}

template<typename Layer>
template<typename Face,
         typename>
DResult<void>
DPreparedStatement<Layer>::bind_value(
    const std::string& _name,
    const DValue&      _value
)
{
    DResult<std::size_t> index = parameter_index(_name);

    // a name no parameter has binds nothing
    if (!index)
    {
        return internal::fail(std::move(index.error()));
    }

    return bind_value(*index,
                      _value);
}

/*
DPreparedStatement::execute_query
  Its own stream ends before the run, and the connection must be free of any
other's; the rows are read whole.
*/
template<typename Layer>
DResult<DBufferedResultSet>
DPreparedStatement<Layer>::execute_query()
{
    face::DRows     found;
    DResult<void> ready = m_require_open("execute_query");

    // a closed statement runs nothing
    if (!ready)
    {
        return internal::fail(std::move(ready.error()));
    }

    m_end_stream();
    ready = m_require_free("execute_query");

    // another's run holds the connection
    if (!ready)
    {
        return internal::fail(std::move(ready.error()));
    }

    ready = m_check(m_statement.execute_query(found),
                    "execute_query");

    // the run failed
    if (!ready)
    {
        return internal::fail(std::move(ready.error()));
    }

    return DBufferedResultSet(std::move(found));
}

/*
DPreparedStatement::execute_update
  The count goes to the session too, so that the connection's
get_affected_rows() answers for the latest statement run on it, however it
ran.
*/
template<typename Layer>
DResult<re_std::int64_t>
DPreparedStatement<Layer>::execute_update()
{
    re_std::int64_t changes = 0;
    DResult<void>   ready   = m_require_open("execute_update");

    // a closed statement runs nothing
    if (!ready)
    {
        return internal::fail(std::move(ready.error()));
    }

    m_end_stream();
    ready = m_require_free("execute_update");

    // another's run holds the connection
    if (!ready)
    {
        return internal::fail(std::move(ready.error()));
    }

    ready = m_check(m_statement.execute_update(changes),
                    "execute_update");

    // the run failed
    if (!ready)
    {
        return internal::fail(std::move(ready.error()));
    }

    m_session->record(changes);

    return changes;
}

template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::execute()
{
    re_std::int64_t changes = 0;
    DResult<void>   ready   = m_require_open("execute");

    // a closed statement runs nothing
    if (!ready)
    {
        return ready;
    }

    m_end_stream();
    ready = m_require_free("execute");

    // another's run holds the connection
    if (!ready)
    {
        return ready;
    }

    ready = m_check(m_statement.execute_update(changes),
                    "execute");

    // the run, counted where it ran
    if (ready)
    {
        m_session->record(changes);
    }

    return ready;
}

/*
DPreparedStatement::execute_stream
  The run begins in the layer before the stream exists, and the stream holds
the connection from then on; its first page is read last, so that a failure
there goes with the stream, whose destructor ends the run.
*/
template<typename Layer>
DResult<std::unique_ptr<DStreamingResultSet<Layer>>>
DPreparedStatement<Layer>::execute_stream(
    std::size_t _page_size
)
{
    DResult<void> ready = m_require_open("execute_stream");

    // a closed statement runs nothing
    if (!ready)
    {
        return internal::fail(std::move(ready.error()));
    }

    // a page holds at least one row
    if (_page_size == 0u)
    {
        return internal::fail(DFailureKind::query,
                              D_DB_INVALID_ARGUMENT,
                              "execute_stream: a page holds at least one "
                              "row");
    }

    m_end_stream();
    ready = m_require_free("execute_stream");

    // another's run holds the connection
    if (!ready)
    {
        return internal::fail(std::move(ready.error()));
    }

    ready = m_check(m_statement.open_cursor(),
                    "execute_stream");

    // the run could not begin
    if (!ready)
    {
        return internal::fail(std::move(ready.error()));
    }

    std::unique_ptr<DStreamingResultSet<Layer>> made(
        new DStreamingResultSet<Layer>(*this,
                                       _page_size));

    m_stream = made.get();

    // the run holds the connection, where the layer's runs do
    if constexpr (Layer::holds_connection)
    {
        m_session->hold(m_stream,
                        Layer::busy_code);
    }

    DResult<DBufferedResultSet> first = made->m_fetch("execute_stream");

    // the first page failed: the stream goes, ending the run
    if (!first)
    {
        return internal::fail(std::move(first.error()));
    }

    made->m_page = std::move(*first);

    return made;
}

/*
DPreparedStatement::stream
  The statement moves into the stream only once the stream exists; until
then a failure leaves it with the caller's unique_ptr, which closes it.
*/
template<typename Layer>
DResult<std::unique_ptr<DStreamingResultSet<Layer>>>
DPreparedStatement<Layer>::stream(
    std::unique_ptr<DPreparedStatement> _statement,
    std::size_t                         _page_size
)
{
    DResult<std::unique_ptr<DStreamingResultSet<Layer>>> made =
        _statement->execute_stream(_page_size);

    // a stream made takes its statement
    if (made)
    {
        (*made)->m_owned = std::move(_statement);
    }

    return made;
}

template<typename Layer>
DResult<std::size_t>
DPreparedStatement<Layer>::parameter_count() const
{
    DResult<void> opened = m_require_open("parameter_count");

    // a closed statement has no parameters to count
    if (!opened)
    {
        return internal::fail(std::move(opened.error()));
    }

    return m_statement.parameter_count();
}

template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::clear_parameters()
{
    DResult<void> ready = m_require_bindable("clear_parameters");

    // a statement whose values cannot change says why
    if (!ready)
    {
        return ready;
    }

    return m_check(m_statement.clear_bindings(),
                   "clear_parameters");
}

template<typename Layer>
void
DPreparedStatement<Layer>::reset() noexcept
{
    return;
}

template<typename Layer>
void
DPreparedStatement<Layer>::close() noexcept
{
    m_session->withdraw(this);
    m_end_stream();
    (void)m_statement.finalize();

    return;
}

template<typename Layer>
bool
DPreparedStatement<Layer>::is_open() const noexcept
{
    return m_statement.is_prepared();
}

template<typename Layer>
auto
DPreparedStatement<Layer>::get_native_handle() const noexcept
{
    return m_statement.handle();
}

template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::m_require_open(
    const char* _operation
) const
{
    // a statement the session or close() finalized runs nothing
    if (!m_statement.is_prepared())
    {
        return internal::fail(DFailureKind::query,
                              0,
                              std::string(_operation) +
                                  ": the statement is closed");
    }

    return DResult<void>();
}

/*
DPreparedStatement::m_check
  A statement cannot reach its connection object, which may have moved; the
session is what they share, so a lost connection is marked there, and the
connection reads it before its next operation. A result that means a lost
connection marks it; so does a failure the layer makes a connection's -
the MariaDB layer learns more from the handle than the result says, and a
statement's failure the layer calls a connection's is only ever a lost
connection.
*/
template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::m_check(
    int         _result,
    const char* _operation
) const
{
    // success needs nothing
    if (_result == 0)
    {
        return DResult<void>();
    }

    DFailure failed = Layer::fail(m_statement.statement_connection(),
                                  DFailureKind::query,
                                  _operation,
                                  _result);

    // a dropped connection is the connection's to hear of too
    if ( (Layer::connection_lost(_result)) ||
         (failed.m_kind == DFailureKind::connection) )
    {
        m_session->mark_lost();
    }

    return internal::fail(std::move(failed));
}

/*
DPreparedStatement::m_require_free
  The session names the stream that holds the connection; the statement's
own was ended before this is asked.
*/
template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::m_require_free(
    const char* _operation
) const
{
    // another statement's run, or an operation, holds the connection
    if ( (m_session->holder() != nullptr) &&
         (m_session->holder() != m_stream) )
    {
        return internal::fail(DFailureKind::query,
                              m_session->busy_code(),
                              std::string(_operation) +
                                  ": a stream's run, or an operation not "
                                  "yet done, holds the connection");
    }

    return DResult<void>();
}

template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::m_require_unstreamed(
    const char* _operation
) const
{
    // the statement's own run reads the values it began with
    if ( (m_stream != nullptr) &&
         (!m_stream->m_ended) )
    {
        return internal::fail(DFailureKind::query,
                              D_DB_INVALID_ARGUMENT,
                              std::string(_operation) +
                                  ": the statement's stream is open; its "
                                  "values cannot change until the run ends");
    }

    // and an operation of its own sends them, where the layer has any
    if constexpr (Layer::holds_connection)
    {
        if (m_operation != nullptr)
        {
            return internal::fail(DFailureKind::query,
                                  Layer::busy_code,
                                  std::string(_operation) +
                                      ": an operation of the statement's "
                                      "is under way; its values cannot "
                                      "change until it is done");
        }
    }

    return DResult<void>();
}

template<typename Layer>
DResult<void>
DPreparedStatement<Layer>::m_require_bindable(
    const char* _operation
) const
{
    DResult<void> opened = m_require_open(_operation);

    // a closed statement takes no value
    if (!opened)
    {
        return opened;
    }

    return m_require_unstreamed(_operation);
}

/*
DPreparedStatement::m_end_stream
  The link goes first, so that the stream, told it is closed, does not come
back to end what is already ending; the layer reads the rest of the run
away, whatever it held.
*/
template<typename Layer>
void
DPreparedStatement<Layer>::m_end_stream() noexcept
{
    // no stream to end
    if (m_stream == nullptr)
    {
        return;
    }

    DStreamingResultSet<Layer>* const ending = m_stream;

    m_stream = nullptr;
    (void)m_statement.close_cursor();
    m_session->release(ending);
    ending->m_detach();

    return;
}

template<typename Layer>
void
DPreparedStatement<Layer>::m_close_from_session(
    void* _self
) noexcept
{
    DPreparedStatement* const self = static_cast<DPreparedStatement*>(_self);

    self->m_end_stream();
    (void)self->m_statement.finalize();

    return;
}

// 3.3    Streams' definitions
//------------------------------------------------------------------------------
// DStreamingResultSet's members, instantiated with DPreparedStatement's.

template<typename Layer>
DStreamingResultSet<Layer>::DStreamingResultSet(
    DPreparedStatement<Layer>& _statement,
    std::size_t                _page_size
) noexcept
    : m_statement(&_statement),
      m_owned(),
      m_page(),
      m_page_size(_page_size),
      m_base(0),
      m_ended(false),
      m_open(true),
      m_failure()
{}

/*
DStreamingResultSet::~DStreamingResultSet
  The run ends before the statement a stream_query stream owns goes with it.
*/
template<typename Layer>
DStreamingResultSet<Layer>::
~DStreamingResultSet()
{
    close();
}

/*
DStreamingResultSet::next
  The page held is read to its end first; then the next, its rows counted
after the page's. An empty last page is held all the same, for its columns.
*/
template<typename Layer>
bool
DStreamingResultSet<Layer>::next()
{
    // a closed stream moves nowhere
    if (!m_begin_move("next"))
    {
        return false;
    }

    // a row of the page held, or the end of the run
    if ( (m_page.next()) ||
         (m_ended) )
    {
        return (m_page.current_row() < m_page.row_count());
    }

    DResult<DBufferedResultSet> more = m_fetch("next");

    // the page could not be read
    if (!more)
    {
        return m_failed(std::move(more.error()));
    }

    m_base += m_page.row_count();
    m_page  = std::move(*more);

    return m_page.next();
}

template<typename Layer>
bool
DStreamingResultSet<Layer>::previous()
{
    // a closed stream moves nowhere
    if (!m_begin_move("previous"))
    {
        return false;
    }

    return m_backward("previous");
}

/*
DStreamingResultSet::first
  The first page still held is the one place the first row can be found.
*/
template<typename Layer>
bool
DStreamingResultSet<Layer>::first()
{
    // a closed stream moves nowhere
    if (!m_begin_move("first"))
    {
        return false;
    }

    // the first page gone
    if (m_base != 0)
    {
        return m_backward("first");
    }

    return m_page.first();
}

/*
DStreamingResultSet::last
  Pages are read to the run's end; an empty last page, which only says the
run is over, leaves the page before it held, whose last row is the run's.
*/
template<typename Layer>
bool
DStreamingResultSet<Layer>::last()
{
    // a closed stream moves nowhere
    if (!m_begin_move("last"))
    {
        return false;
    }

    // every page to the end, keeping the last that has rows
    while (!m_ended)
    {
        DResult<DBufferedResultSet> more = m_fetch("last");

        // a page that could not be read ends the move
        if (!more)
        {
            return m_failed(std::move(more.error()));
        }

        // an empty page only says the run is over
        if (more->row_count() > 0)
        {
            m_base += m_page.row_count();
            m_page  = std::move(*more);
        }
    }

    return m_page.last();
}

/*
DStreamingResultSet::absolute
  A row from the end needs the run's length, so the stream reads to it; a
row ahead is reached a page at a time; a row behind, or beyond the last
page held, is out of reach.
*/
template<typename Layer>
bool
DStreamingResultSet<Layer>::absolute(
    re_std::int64_t _row
)
{
    // a closed stream moves nowhere
    if (!m_begin_move("absolute"))
    {
        return false;
    }

    // from the end: the length first, then the row within the last page
    if (_row < 0)
    {
        // the end could not be reached
        if ( (!last()) &&
             (m_failure) )
        {
            return false;
        }

        const re_std::int64_t target = row_count() + _row;

        // a place before the last page: within reach only when the run fit
        // in one page, and then only the place before the first row
        if (target < m_base)
        {
            if (m_base != 0)
            {
                return m_backward("absolute");
            }

            return m_page.absolute(-(m_page.row_count() + 1));
        }

        return m_page.absolute(target - m_base);
    }

    // a row behind the cursor
    if (_row < current_row())
    {
        return m_backward("absolute");
    }

    // pages read until the row's, or the end
    while ( (_row >= (m_base + m_page.row_count())) &&
            (!m_ended) )
    {
        DResult<DBufferedResultSet> more = m_fetch("absolute");

        // a page that could not be read ends the move
        if (!more)
        {
            return m_failed(std::move(more.error()));
        }

        m_base += m_page.row_count();
        m_page  = std::move(*more);
    }

    return m_page.absolute(_row - m_base);
}

template<typename Layer>
std::size_t
DStreamingResultSet<Layer>::column_count() const noexcept
{
    return m_page.column_count();
}

template<typename Layer>
std::string
DStreamingResultSet<Layer>::column_name(
    std::size_t _index
) const
{
    return m_page.column_name(_index);
}

template<typename Layer>
DFieldType
DStreamingResultSet<Layer>::column_type(
    std::size_t _index
) const
{
    return m_page.column_type(_index);
}

template<typename Layer>
DResult<std::size_t>
DStreamingResultSet<Layer>::column_index(
    const std::string& _name
) const
{
    return m_page.column_index(_name);
}

template<typename Layer>
re_std::int64_t
DStreamingResultSet<Layer>::row_count() const noexcept
{
    return (m_ended) ? (m_base + m_page.row_count())
                     : -1;
}

/*
DStreamingResultSet::current_row
  The page's place, counted after the pages before it; before the first row
only the first page is ever held.
*/
template<typename Layer>
re_std::int64_t
DStreamingResultSet<Layer>::current_row() const noexcept
{
    return m_base + m_page.current_row();
}

template<typename Layer>
DValue
DStreamingResultSet<Layer>::get_value(
    std::size_t _index
) const
{
    return m_page.get_value(_index);
}

template<typename Layer>
bool
DStreamingResultSet<Layer>::is_null(
    std::size_t _index
) const
{
    return m_page.is_null(_index);
}

template<typename Layer>
DResult<std::optional<bool>>
DStreamingResultSet<Layer>::get_bool(
    std::size_t _index
) const
{
    return m_page.get_bool(_index);
}

template<typename Layer>
DResult<std::optional<re_std::int32_t>>
DStreamingResultSet<Layer>::get_int(
    std::size_t _index
) const
{
    return m_page.get_int(_index);
}

template<typename Layer>
DResult<std::optional<re_std::int64_t>>
DStreamingResultSet<Layer>::get_long(
    std::size_t _index
) const
{
    return m_page.get_long(_index);
}

template<typename Layer>
DResult<std::optional<double>>
DStreamingResultSet<Layer>::get_double(
    std::size_t _index
) const
{
    return m_page.get_double(_index);
}

template<typename Layer>
DResult<std::optional<std::string>>
DStreamingResultSet<Layer>::get_string(
    std::size_t _index
) const
{
    return m_page.get_string(_index);
}

template<typename Layer>
DResult<std::optional<std::vector<re_std::uint8_t>>>
DStreamingResultSet<Layer>::get_binary(
    std::size_t _index
) const
{
    return m_page.get_binary(_index);
}

template<typename Layer>
DValue
DStreamingResultSet<Layer>::get_value(
    const std::string& _name
) const
{
    return m_page.get_value(_name);
}

template<typename Layer>
bool
DStreamingResultSet<Layer>::is_null(
    const std::string& _name
) const
{
    return m_page.is_null(_name);
}

template<typename Layer>
DResult<std::optional<bool>>
DStreamingResultSet<Layer>::get_bool(
    const std::string& _name
) const
{
    return m_page.get_bool(_name);
}

template<typename Layer>
DResult<std::optional<re_std::int32_t>>
DStreamingResultSet<Layer>::get_int(
    const std::string& _name
) const
{
    return m_page.get_int(_name);
}

template<typename Layer>
DResult<std::optional<re_std::int64_t>>
DStreamingResultSet<Layer>::get_long(
    const std::string& _name
) const
{
    return m_page.get_long(_name);
}

template<typename Layer>
DResult<std::optional<double>>
DStreamingResultSet<Layer>::get_double(
    const std::string& _name
) const
{
    return m_page.get_double(_name);
}

template<typename Layer>
DResult<std::optional<std::string>>
DStreamingResultSet<Layer>::get_string(
    const std::string& _name
) const
{
    return m_page.get_string(_name);
}

template<typename Layer>
DResult<std::optional<std::vector<re_std::uint8_t>>>
DStreamingResultSet<Layer>::get_binary(
    const std::string& _name
) const
{
    return m_page.get_binary(_name);
}

template<typename Layer>
DRow
DStreamingResultSet<Layer>::get_current_row() const
{
    return m_page.get_current_row();
}

/*
DStreamingResultSet::get_all_rows
  The rows read before a page fails are not handed over: the failure is.
*/
template<typename Layer>
DResult<DResultRows>
DStreamingResultSet<Layer>::get_all_rows()
{
    DResultRows all;

    // each row after the cursor, page after page
    while (next())
    {
        all.push_back(m_page.get_current_row());
    }

    // the run ended by a failure, or a closed stream
    if (m_failure)
    {
        return internal::fail(*m_failure);
    }

    return all;
}

/*
DStreamingResultSet::close
  The statement ends the run, and tells the stream so (m_detach); a stream
its statement already ended has nothing more to end.
*/
template<typename Layer>
void
DStreamingResultSet<Layer>::close() noexcept
{
    // the run, ended by the statement that reads it
    if (m_statement != nullptr)
    {
        m_statement->m_end_stream();
    }

    m_detach();

    return;
}

template<typename Layer>
bool
DStreamingResultSet<Layer>::is_open() const noexcept
{
    return m_open;
}

template<typename Layer>
bool
DStreamingResultSet<Layer>::is_ended() const noexcept
{
    return m_ended;
}

template<typename Layer>
const std::optional<DFailure>&
DStreamingResultSet<Layer>::last_failure() const noexcept
{
    return m_failure;
}

template<typename Layer>
const DBufferedResultSet&
DStreamingResultSet<Layer>::page() const noexcept
{
    return m_page;
}

/*
DStreamingResultSet::m_fetch
  The layer ends the run itself on a failure and on a short page; the
connection is freed before the failure is returned, so that the program's
next operation runs.
*/
template<typename Layer>
DResult<DBufferedResultSet>
DStreamingResultSet<Layer>::m_fetch(
    const char* _operation
)
{
    face::DRows found;
    const int   result = m_statement->m_statement.fetch_rows(m_page_size,
                                                             found);

    // a failure ends the run
    if (result != 0)
    {
        m_end_run();

        DResult<void> checked = m_statement->m_check(result,
                                                     _operation);

        return internal::fail(std::move(checked.error()));
    }

    DBufferedResultSet page(std::move(found));

    // a short page is the last
    if (page.row_count() < static_cast<re_std::int64_t>(m_page_size))
    {
        m_end_run();
    }

    return page;
}

template<typename Layer>
void
DStreamingResultSet<Layer>::m_end_run() noexcept
{
    m_ended = true;

    // the connection, free of the run
    if (m_statement != nullptr)
    {
        m_statement->m_session->release(this);
    }

    return;
}

template<typename Layer>
void
DStreamingResultSet<Layer>::m_detach() noexcept
{
    m_statement = nullptr;
    m_ended     = true;
    m_open      = false;
    m_page.close();

    return;
}

template<typename Layer>
bool
DStreamingResultSet<Layer>::m_begin_move(
    const char* _operation
)
{
    m_failure.reset();

    // a stream its statement or close() ended reads nothing more
    if (!m_open)
    {
        return m_failed(DFailure{ DFailureKind::query,
                                 0,
                                 std::string(_operation) +
                                     ": the stream is closed" });
    }

    return true;
}

template<typename Layer>
bool
DStreamingResultSet<Layer>::m_backward(
    const char* _operation
)
{
    return m_failed(DFailure{ DFailureKind::query,
                             D_DB_UNSUPPORTED,
                             std::string(_operation) +
                                 ": a stream moves forward; the row is no "
                                 "longer held" });
}

template<typename Layer>
bool
DStreamingResultSet<Layer>::m_failed(
    DFailure _failure
) noexcept
{
    m_failure.emplace(std::move(_failure));

    return false;
}

// 3.4    Operations that do not block
//------------------------------------------------------------------------------
NS_INTERNAL

    // execute_start_t - a statement face that runs without waiting, as the
    // call; its absence makes the operation done as it starts
    template<typename Face>
    using execute_start_t = decltype(std::declval<Face&>().execute_start(
                                         std::declval<dj_db_pending&>()));

    // 3.4.1
    // statement_steps
    //   class template: a statement run without waiting - its values sent
    // by the face's execute_start, its results read by the continuation for
    // what Result is: the rows of the first, for execute_query_async; the
    // count, for execute_update_async; nothing, for execute_async. A failure
    // is the statement's m_check's, which marks a lost connection.
    template<typename Layer,
             typename Result>
    class statement_steps final : public async_steps<Result>
    {
    private:
        using statement_type = DPreparedStatement<Layer>;

    public:
        statement_steps(
            statement_type& _statement,
            const char*     _operation
        ) noexcept
            : m_statement(&_statement),
              m_operation(_operation),
              m_rows(),
              m_changes(0)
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
        // m_answer - a continuation's answer: false while waiting, true once
        // read, or the failure
        DResult<bool> m_answer(
            int _result
        );

        statement_type*  m_statement;
        const char*      m_operation;
        face::DRows      m_rows;
        re_std::int64_t  m_changes;
    };

    /*
    statement_steps::begin
      As the blocking runs begin: open, its own stream ended, the connection
    free; held from here until the operation ends. A start that answered 0
    - none does - would still leave the results to read.
    */
    template<typename Layer,
             typename Result>
    DResult<bool>
    statement_steps<Layer, Result>::begin(
        dj_db_pending& _pending
    )
    {
        statement_type& statement = *m_statement;
        DResult<void>   ready     = statement.m_require_open(m_operation);

        // a closed statement runs nothing
        if (!ready)
        {
            return internal::fail(std::move(ready.error()));
        }

        statement.m_end_stream();
        ready = statement.m_require_free(m_operation);

        // another's run holds the connection
        if (!ready)
        {
            return internal::fail(std::move(ready.error()));
        }

        statement.m_session->hold(this,
                                  Layer::busy_code);
        statement.m_operation = this;

        const int started = statement.m_statement.execute_start(_pending);

        // waiting for the results, or a failure before anything was sent
        if (started == D_DB_WAIT)
        {
            return false;
        }

        ready = statement.m_check(started,
                                  m_operation);

        // nothing was sent
        if (!ready)
        {
            return internal::fail(std::move(ready.error()));
        }

        return advance(0u,
                       _pending);
    }

    template<typename Layer,
             typename Result>
    DResult<bool>
    statement_steps<Layer, Result>::advance(
        unsigned       _events,
        dj_db_pending& _pending
    )
    {
        auto& face = m_statement->m_statement;

        // the rows, or the count
        if constexpr (std::is_same_v<Result, DBufferedResultSet>)
        {
            return m_answer(face.execute_query_continue(_events,
                                                        _pending,
                                                        m_rows));
        }
        else
        {
            return m_answer(face.execute_update_continue(_events,
                                                         _pending,
                                                         m_changes));
        }
    }

    /*
    statement_steps::take
      The count goes to the session, as the blocking runs record theirs.
    */
    template<typename Layer,
             typename Result>
    DResult<Result>
    statement_steps<Layer, Result>::take()
    {
        // the rows, or the count, or nothing
        if constexpr (std::is_same_v<Result, DBufferedResultSet>)
        {
            return DBufferedResultSet(std::move(m_rows));
        }
        else
        {
            m_statement->m_session->record(m_changes);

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

    template<typename Layer,
             typename Result>
    void
    statement_steps<Layer, Result>::ended() noexcept
    {
        m_statement->m_session->release(this);
        m_statement->m_operation = nullptr;

        return;
    }

    template<typename Layer,
             typename Result>
    DResult<void>
    statement_steps<Layer, Result>::cancel()
    {
        return Layer::cancel(m_statement->m_statement.statement_connection());
    }

    /*
    statement_steps::abandon
      The run is left in the middle, which nothing can take up again: the
    connection is lost, for reconnect() to replace.
    */
    template<typename Layer,
             typename Result>
    void
    statement_steps<Layer, Result>::abandon() noexcept
    {
        m_statement->m_session->release(this);
        m_statement->m_session->mark_lost();
        m_statement->m_operation = nullptr;

        return;
    }

    template<typename Layer,
             typename Result>
    DResult<bool>
    statement_steps<Layer, Result>::m_answer(
        int _result
    )
    {
        // waiting still
        if (_result == D_DB_WAIT)
        {
            return false;
        }

        DResult<void> checked = m_statement->m_check(_result,
                                                     m_operation);

        // read, or failed
        if (!checked)
        {
            return internal::fail(std::move(checked.error()));
        }

        return true;
    }

NS_END  // internal

// DPreparedStatement's members that do not block, over the steps
template<typename Layer>
DAsyncOperation<DBufferedResultSet>
DPreparedStatement<Layer>::execute_query_async()
{
    using result_type = DBufferedResultSet;

    // the face's run without waiting, or the run made as it starts
    if constexpr (is_detected_v<internal::execute_start_t, statement_face>)
    {
        return DAsyncOperation<result_type>(
            std::make_unique<internal::statement_steps<Layer, result_type>>(
                *this,
                "execute_query"));
    }
    else
    {
        return DAsyncOperation<result_type>(
                   std::make_unique<internal::at_once_steps<result_type>>(
                       [this]() -> DResult<result_type>
                       {
                           return execute_query();
                       }));
    }
}

template<typename Layer>
DAsyncOperation<re_std::int64_t>
DPreparedStatement<Layer>::execute_update_async()
{
    // the face's run without waiting, or the run made as it starts
    if constexpr (is_detected_v<internal::execute_start_t, statement_face>)
    {
        return DAsyncOperation<re_std::int64_t>(
                   std::make_unique<internal::statement_steps<Layer,
                                                              re_std::int64_t>>(
                       *this,
                       "execute_update"));
    }
    else
    {
        return DAsyncOperation<re_std::int64_t>(
                   std::make_unique<internal::at_once_steps<re_std::int64_t>>(
                       [this]() -> DResult<re_std::int64_t>
                       {
                           return execute_update();
                       }));
    }
}

template<typename Layer>
DAsyncOperation<void>
DPreparedStatement<Layer>::execute_async()
{
    // the face's run without waiting, or the run made as it starts
    if constexpr (is_detected_v<internal::execute_start_t, statement_face>)
    {
        return DAsyncOperation<void>(
                   std::make_unique<internal::statement_steps<Layer, void>>(
                       *this,
                       "execute"));
    }
    else
    {
        return DAsyncOperation<void>(
                   std::make_unique<internal::at_once_steps<void>>(
                       [this]() -> DResult<void>
                       {
                           return execute();
                       }));
    }
}

NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_DATABASE_STATEMENT_HPP
