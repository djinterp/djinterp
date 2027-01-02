/*******************************************************************************
* djinterp [db]                                                 mariadb_face.hpp
*
* The C++ face of djinterp's MariaDB and MySQL layer.
*   face::DMariadb owns a connection - the layer's handle, struct dj_mariadb,
* over the client's MYSQL - and closes it when it goes; every function of
* the layer (mariadb.h) is a member of the same name, the connection
* argument dropped, each with its C function's contract:
*     const dj_mariadb_options where = { "db.example", "app", secret, "shop",
*                                       0u, 0 };
*     face::DMariadb db;
*     if (db.connect(&where) == 0)
*     {
*         face::DTransaction<face::DMariadb> work(db);
*
*         db.create_table_sql(0, "notes", "id INT PRIMARY KEY, body TEXT",
*                             D_DB_IF_NOT_EXISTS);
*         work.commit();
*     }
* One face for both servers, through either client library. Results are the
* layer's: 0, the client's error number, or a negative D_DB_*. Functions
* that need no connection - the client's version, quoting a name - are
* static. db_face.hpp describes what the face adds, how strings, lists and
* text cross it, and what each language level adds beside the exact forms:
* from C++17 std::optional text, from C++20 formats checked at compile time
* and std::span columns, from C++23 std::expected results.
*   connect, connect_with and adopt replace the connection only when they
* succeed; a failure leaves the face as it was. Their forms that do not
* block - connect_start and connect_with_start - replace it with the
* connection being made when they answer D_DB_WAIT, or made when they answer
* 0, and connect_continue goes on with the connection held, which the face
* holds no more once it fails. cancel_start puts a cancel request's own
* connection in another face, whose cancel_continue goes on with it until
* the layer closes it. A member called on a face with no connection passes
* NULL to the layer, which answers D_DB_INVALID_ARGUMENT, or false, 0 or
* NULL.
*   face::DMariadbStatement owns a prepared statement, the layer's struct
* dj_mariadb_statement over the client's MYSQL_STMT, and finalizes it when it
* goes; prepare and preparef fill one, and every function of
* mariadb_statement.h that takes a statement is its member, the statement
* argument dropped:
*     face::DMariadbStatement insert;
*     if (db.prepare(insert, "INSERT INTO notes (body) VALUES (?)") == 0)
*     {
*         re_std::int64_t changes = 0;
*
*         insert.bind_text(1, "first");
*         insert.execute_update(changes);
*     }
* face::DRows (db_face.hpp) holds the rows a query or a statement returned.
* Finalize a statement before closing its connection.
*   The members that forward keep the C functions' contracts, in the headers
* each part names; the ones that connect, close or hand over the connection or
* the statement carry their own. Each is written by hand.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/mariadb/mariadb_face.hpp"
*     using namespace djinterp::db;
*     face::DNameList names;
*     db.list_tables(0, names);
*     for (std::size_t i = 0; i < names.size(); ++i)
*         std::puts(names[i]);
*
*   The example above opens a connection; the face releases the list, as it does
* every list, row set, text and statement, when it goes.
*
* OPTIONS
* -------
*   The layer's own, passed as they are: its flags, enums and option structs.
* face::runtime_format leaves a format built at run time unchecked, call by
* call.
*
* CONFIGURATION
* -------------
*   cfg_db_face.h's D_CFG_DB_FACE_FORMAT_CHECK, 1 by default, checks a literal
* format against its arguments at compile time, from C++20.
* cfg_mariadb_common.h's D_CFG_MARIADB builds the layer over a MySQL-protocol
* client or as stubs; the face is the same either way. C++98 and up; std::span
* and std::expected forms where the level has them.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/mariadb/mariadb_face.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.14
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FACE
    ----
    1.  The statement
         1.  DMariadbStatement
              1.  Ownership
              2.  Describing, binding and running
    2.  The connection
         1.  DMariadb
              1.  Ownership
              2.  Library
              3.  Servers and errors
              4.  Connections
              5.  Queries
              6.  Statements
              7.  Databases
              8.  Schema
              9.  Transactions
              10. Settings
              11. Maintenance
    3.  Swapping
2.  COST
    ----
    1.  Sizes and moves
*/

#ifndef DJINTERP_DB_MARIADB_FACE_HPP
#define DJINTERP_DB_MARIADB_FACE_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../db_face.hpp"  // DStringArg, DText, the lists, the levels
#include "../../c/mariadb/mariadb.h"  // the layer
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t,
                                                          // INT64_MAX


// std, by level: what the forms each level adds take and return
// (db_face.hpp, 1)
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <type_traits>  // std::is_nothrow_move_constructible
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_INTERNAL_DB_FACE_OPTIONAL
    #include <optional>  // std::optional
#endif  // D_INTERNAL_DB_FACE_OPTIONAL
#if D_INTERNAL_DB_FACE_SPAN
    #include <span>  // std::span
#endif  // D_INTERNAL_DB_FACE_SPAN
#if D_INTERNAL_DB_FACE_EXPECTED
    #include <expected>  // std::expected, std::unexpected
#endif  // D_INTERNAL_DB_FACE_EXPECTED

// 64-bit floor: the layer needs a 64-bit integer type, and below it the face
// compiles to nothing, as db_face.hpp does.
#if defined(INT64_MAX)

namespace djinterp
{
namespace db
{
namespace face
{


//==============================================================================
// 1.  FACE
//==============================================================================

// 1.1    The statement
//------------------------------------------------------------------------------
// 1.1.1
// DMariadbStatement
//   class: a prepared statement - the layer's struct dj_mariadb_statement,
// over the client's MYSQL_STMT - owned: finalized when the object goes.
// Made empty, and filled by face::DMariadb's prepare and preparef; every
// function of mariadb_statement.h that takes a statement is a member of the
// same name, whose contract it keeps. Finalize it before closing its
// connection. Not copyable; movable from C++11.
class DMariadbStatement
{
public:
    // 1.1.1.1
    // Ownership
    //   a statement made empty holds none; whatever a statement holds, it
    // finalizes when it goes.
    D_CONSTEXPR
    DMariadbStatement() D_NOEXCEPT
        : m_statement(D_NULLPTR)
    {}

    /**
     * @brief Makes a statement that owns one prepared elsewhere.
     *
     * @param[in] _owned  the statement, or `NULL` for none.
     * @post The object finalizes `_owned`; the caller no longer does.
     */
    explicit D_CONSTEXPR
    DMariadbStatement(
        struct dj_mariadb_statement* _owned
    ) D_NOEXCEPT
        : m_statement(_owned)
    {}

    ~DMariadbStatement()
    {
        // a statement, when there is one; an empty object calls nothing
        if (m_statement)
        {
            (void)d_mariadb_finalize(m_statement);
        }
    }

#if D_MOVE_ENABLED
    // moving - the statement passes to the object moved to, which
    // finalizes what it held; the object moved from holds none
    DMariadbStatement(
        DMariadbStatement&& _other
    ) D_NOEXCEPT
        : m_statement(_other.release())
    {}

    DMariadbStatement& operator=(
        DMariadbStatement&& _other
    ) D_NOEXCEPT
    {
        reset(_other.release());

        return *this;
    }
#endif  // D_MOVE_ENABLED

    // the handle - the statement, for the layer's own calls, NULL when
    // there is none; and whether there is one
    D_NODISCARD struct dj_mariadb_statement* handle() const D_NOEXCEPT
    {
        return m_statement;
    }

    D_NODISCARD bool is_prepared() const D_NOEXCEPT
    {
        return (m_statement != D_NULLPTR);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    D_EXPLICIT_BOOL operator bool() const D_NOEXCEPT
    {
        return is_prepared();
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Gives up the statement without finalizing it.
     *
     * @return the statement, which the caller then finalizes with
     *         d_mariadb_finalize; `NULL` when there is none.
     * @post The object holds no statement.
     */
    D_NODISCARD struct dj_mariadb_statement* release() D_NOEXCEPT
    {
        struct dj_mariadb_statement* const held = m_statement;

        m_statement = D_NULLPTR;

        return held;
    }

    /**
     * @brief Finalizes the statement held, if any, and takes another.
     *
     * @param[in] _owned  the statement to own, or `NULL` for none; the one
     *                    already held is kept, not finalized.
     * @post The statement that was held, if another, is finalized.
     */
    void reset(
        struct dj_mariadb_statement* _owned = D_NULLPTR
    ) D_NOEXCEPT
    {
        // what is held is finalized, unless it is what comes
        if (_owned != m_statement)
        {
            // a statement, when there is one
            if (m_statement)
            {
                (void)d_mariadb_finalize(m_statement);
            }

            m_statement = _owned;
        }

        return;
    }

    /**
     * @brief Finalizes the statement, as d_mariadb_finalize does.
     *
     * @return d_mariadb_finalize's result: 0, or the client's error
     *         number when the server could not be told.
     * @post The object holds no statement, whatever the result.
     */
    int finalize() D_NOEXCEPT
    {
        return d_mariadb_finalize(release());
    }

    /**
     * @brief Finalizes the statement held, if any, and hands its slot to a
     *        layer's prepare to fill.
     *
     * @return where the layer writes the statement it prepares; the object
     *         owns what is written there.
     * @post The object holds no statement until the prepare fills the slot,
     *       and holds none when the prepare fails.
     */
    struct dj_mariadb_statement** out() D_NOEXCEPT
    {
        reset();

        return &m_statement;
    }

    // swap - the two objects trade statements
    void swap(
        DMariadbStatement& _other
    ) D_NOEXCEPT
    {
        struct dj_mariadb_statement* const held = m_statement;

        m_statement        = _other.m_statement;
        _other.m_statement = held;

        return;
    }

    // 1.1.1.2
    // Describing, binding and running
    //   mariadb_statement.h's functions that take a statement.
    D_NODISCARD std::size_t parameter_count() const D_NOEXCEPT
    {
        return d_mariadb_parameter_count(m_statement);
    }

    D_NODISCARD dj_mariadb* statement_connection() const D_NOEXCEPT
    {
        return d_mariadb_statement_connection(m_statement);
    }

    int prepare_continue(
        unsigned       _events,
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        return d_mariadb_prepare_continue(m_statement,
                                          _events,
                                          &_pending);
    }

    int bind_null(
        std::size_t _index
    ) D_NOEXCEPT
    {
        return d_mariadb_bind_null(m_statement,
                                   _index);
    }

    int bind_bool(
        std::size_t _index,
        bool        _value
    ) D_NOEXCEPT
    {
        return d_mariadb_bind_bool(m_statement,
                                   _index,
                                   _value);
    }

    int bind_int64(
        std::size_t     _index,
        re_std::int64_t _value
    ) D_NOEXCEPT
    {
        return d_mariadb_bind_int64(m_statement,
                                    _index,
                                    _value);
    }

    int bind_double(
        std::size_t _index,
        double      _value
    ) D_NOEXCEPT
    {
        return d_mariadb_bind_double(m_statement,
                                     _index,
                                     _value);
    }

    int bind_text(
        std::size_t _index,
        DStringArg  _text
    ) D_NOEXCEPT
    {
        return d_mariadb_bind_text(m_statement,
                                   _index,
                                   _text.c_str());
    }

    int bind_blob(
        std::size_t _index,
        const void* _bytes,
        std::size_t _size
    ) D_NOEXCEPT
    {
        return d_mariadb_bind_blob(m_statement,
                                   _index,
                                   _bytes,
                                   _size);
    }

    int clear_bindings() D_NOEXCEPT
    {
        return d_mariadb_clear_bindings(m_statement);
    }

    int execute_update(
        re_std::int64_t& _changes
    ) D_NOEXCEPT
    {
        return d_mariadb_execute_update(m_statement,
                                        &_changes);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<re_std::int64_t, int> execute_update() D_NOEXCEPT
    {
        re_std::int64_t value{};
        const int       result = d_mariadb_execute_update(m_statement,
                                                          &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int execute_query(
        DRows& _rows
    ) D_NOEXCEPT
    {
        return d_mariadb_execute_query(m_statement,
                                       _rows.out());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DRows, int> execute_query() D_NOEXCEPT
    {
        DRows     value{};
        const int result = d_mariadb_execute_query(m_statement,
                                                   value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int open_cursor() D_NOEXCEPT
    {
        return d_mariadb_open_cursor(m_statement);
    }

    int fetch_rows(
        std::size_t _max,
        DRows&      _rows
    ) D_NOEXCEPT
    {
        return d_mariadb_fetch_rows(m_statement,
                                    _max,
                                    _rows.out());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DRows, int> fetch_rows(
        std::size_t _max
    ) D_NOEXCEPT
    {
        DRows     value{};
        const int result = d_mariadb_fetch_rows(m_statement,
                                                _max,
                                                value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int close_cursor() D_NOEXCEPT
    {
        return d_mariadb_close_cursor(m_statement);
    }

    int execute_start(
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        return d_mariadb_execute_start(m_statement,
                                       &_pending);
    }

    int execute_update_continue(
        unsigned         _events,
        dj_db_pending&   _pending,
        re_std::int64_t& _changes
    ) D_NOEXCEPT
    {
        return d_mariadb_execute_update_continue(m_statement,
                                                 _events,
                                                 &_pending,
                                                 &_changes);
    }

    int execute_query_continue(
        unsigned       _events,
        dj_db_pending& _pending,
        DRows&         _rows
    ) D_NOEXCEPT
    {
        return d_mariadb_execute_query_continue(m_statement,
                                                _events,
                                                &_pending,
                                                _rows.out());
    }

    int open_cursor_start(
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        return d_mariadb_open_cursor_start(m_statement,
                                           &_pending);
    }

    int open_cursor_continue(
        unsigned       _events,
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        return d_mariadb_open_cursor_continue(m_statement,
                                              _events,
                                              &_pending);
    }

    int fetch_rows_start(
        std::size_t    _max,
        dj_db_pending& _pending,
        DRows&         _rows
    ) D_NOEXCEPT
    {
        return d_mariadb_fetch_rows_start(m_statement,
                                          _max,
                                          &_pending,
                                          _rows.out());
    }

    int fetch_rows_continue(
        unsigned       _events,
        dj_db_pending& _pending,
        DRows&         _rows
    ) D_NOEXCEPT
    {
        return d_mariadb_fetch_rows_continue(m_statement,
                                             _events,
                                             &_pending,
                                             _rows.out());
    }

private:
    D_DELETED_FN_MSG(DMariadbStatement(const DMariadbStatement&),
                     "a statement owns what the server prepared; move it")
    D_DELETED_FN_MSG(DMariadbStatement& operator=(const DMariadbStatement&),
                     "a statement owns what the server prepared; move it")

    struct dj_mariadb_statement* m_statement;
};

// 1.2    The connection
//------------------------------------------------------------------------------
// 1.2.1
// DMariadb
//   class: a MariaDB or MySQL connection, owned: closed when the object goes.
// Every member forwards to the layer's function of the same name, whose
// contract it keeps. Not copyable; movable from C++11.
class DMariadb
{
public:
    // transaction_mode
    //   type: how a transaction begins, for face::DTransaction.
    typedef enum dj_mariadb_transaction_mode transaction_mode;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // format
    //   type: an f form's format, for the arguments that follow it: a
    // literal in the shared dialect, read at compile time from C++20, or a
    // format runtime_format marked (db_face.hpp, 2.3).
    template<typename... Args>
    using format = DFormatArg<internal::shared_dialect, Args...>;
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    // 1.2.1.1
    // Ownership
    //   a face made empty holds no connection; whatever a face holds, it
    // closes when it goes.
    D_CONSTEXPR
    DMariadb() D_NOEXCEPT
        : m_db(D_NULLPTR)
    {}

    /**
     * @brief Makes a face that owns a handle made elsewhere: by the layer,
     *        or by d_mariadb_adopt.
     *
     * @param[in] _owned  the handle, or `NULL` for none.
     * @post The face closes `_owned`; the caller no longer does.
     */
    explicit D_CONSTEXPR
    DMariadb(
        struct dj_mariadb* _owned
    ) D_NOEXCEPT
        : m_db(_owned)
    {}

    ~DMariadb()
    {
        // a connection, when there is one; an empty face calls nothing
        if (m_db)
        {
            (void)d_mariadb_close(m_db);
        }
    }

#if D_MOVE_ENABLED
    // moving - the connection passes to the face moved to, which closes
    // what it held; the face moved from holds none
    DMariadb(
        DMariadb&& _other
    ) D_NOEXCEPT
        : m_db(_other.release())
    {}

    DMariadb& operator=(
        DMariadb&& _other
    ) D_NOEXCEPT
    {
        reset(_other.release());

        return *this;
    }
#endif  // D_MOVE_ENABLED

    // the handle - the layer's handle, for its calls, NULL when there is
    // none (native() is the client's MYSQL*); and whether there is one
    D_NODISCARD struct dj_mariadb* handle() const D_NOEXCEPT
    {
        return m_db;
    }

    D_NODISCARD bool is_open() const D_NOEXCEPT
    {
        return (m_db != D_NULLPTR);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    D_EXPLICIT_BOOL operator bool() const D_NOEXCEPT
    {
        return is_open();
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Gives up the handle without closing it.
     *
     * @return the handle, which the caller then closes with
     *         d_mariadb_close; `NULL` when there is none.
     * @post The face holds no connection.
     */
    D_NODISCARD struct dj_mariadb* release() D_NOEXCEPT
    {
        struct dj_mariadb* const held = m_db;

        m_db = D_NULLPTR;

        return held;
    }

    /**
     * @brief Closes the handle held, if any, and takes another.
     *
     * @param[in] _owned  the handle to own, or `NULL` for none; the one
     *                    already held is kept, not closed.
     * @post The handle that was held, if another, is closed, and every
     *       pointer obtained through it is invalid.
     */
    void reset(
        struct dj_mariadb* _owned = D_NULLPTR
    ) D_NOEXCEPT
    {
        // what is held closes, unless it is what comes
        if (_owned != m_db)
        {
            // a connection, when there is one
            if (m_db)
            {
                (void)d_mariadb_close(m_db);
            }

            m_db = _owned;
        }

        return;
    }

    // swap - the two faces trade connections
    void swap(
        DMariadb& _other
    ) D_NOEXCEPT
    {
        struct dj_mariadb* const held = m_db;

        m_db        = _other.m_db;
        _other.m_db = held;

        return;
    }

    // default_transaction_mode - how face::DTransaction begins when told
    // nothing: READ WRITE
    D_NODISCARD static D_CONSTEXPR
    transaction_mode default_transaction_mode() D_NOEXCEPT
    {
        return D_MARIADB_TRANSACTION_READ_WRITE;
    }

    // 1.2.1.2
    // Library
    //   mariadb_common.h's client versions and result messages: static,
    // since they need no connection.
    D_NODISCARD static const char* client_version() D_NOEXCEPT
    {
        return d_mariadb_client_version();
    }

    D_NODISCARD static unsigned long client_version_number() D_NOEXCEPT
    {
        return d_mariadb_client_version_number();
    }

    D_NODISCARD static bool client_is_mariadb() D_NOEXCEPT
    {
        return d_mariadb_client_is_mariadb();
    }

    D_NODISCARD static bool client_nonblocking_tls() D_NOEXCEPT
    {
        return d_mariadb_client_nonblocking_tls();
    }

    D_NODISCARD static const char* result_message(
        int _result
    ) D_NOEXCEPT
    {
        return d_mariadb_result_message(_result);
    }

    static void kind_set(
        dj_db_kind_fn _fn,
        void*         _user
    ) D_NOEXCEPT
    {
        return d_mariadb_kind_set(_fn,
                                  _user);

        return;
    }

    static dj_db_vendor_kind kind_default(
        re_std::int32_t _result,
        DStringArg      _sqlstate,
        void*           _user
    ) D_NOEXCEPT
    {
        return d_mariadb_kind_default(_result,
                                      _sqlstate.c_str(),
                                      _user);
    }

    // 1.2.1.3
    // Servers and errors
    //   mariadb_common.h's server flavor, versions and features, the
    // client's own handle, and the connection's latest error.
    D_NODISCARD dj_mariadb_flavor server_flavor() const D_NOEXCEPT
    {
        return d_mariadb_server_flavor(m_db);
    }

    D_NODISCARD const char* server_version() const D_NOEXCEPT
    {
        return d_mariadb_server_version(m_db);
    }

    D_NODISCARD unsigned long server_version_number() const D_NOEXCEPT
    {
        return d_mariadb_server_version_number(m_db);
    }

    D_NODISCARD bool server_at_least(
        dj_mariadb_flavor _flavor,
        unsigned          _major,
        unsigned          _minor,
        unsigned          _patch
    ) const D_NOEXCEPT
    {
        return d_mariadb_server_at_least(m_db,
                                         _flavor,
                                         _major,
                                         _minor,
                                         _patch);
    }

    D_NODISCARD bool supports(
        dj_mariadb_feature _feature
    ) const D_NOEXCEPT
    {
        return d_mariadb_supports(m_db,
                                  _feature);
    }

    D_NODISCARD void* native() const D_NOEXCEPT
    {
        return d_mariadb_native(m_db);
    }

    D_NODISCARD unsigned error_code() const D_NOEXCEPT
    {
        return d_mariadb_error_code(m_db);
    }

    D_NODISCARD const char* error_message() const D_NOEXCEPT
    {
        return d_mariadb_error_message(m_db);
    }

    D_NODISCARD const char* sqlstate() const D_NOEXCEPT
    {
        return d_mariadb_sqlstate(m_db);
    }

    dj_db_vendor_kind kind(
        re_std::int32_t _result
    ) D_NOEXCEPT
    {
        return d_mariadb_kind(m_db,
                              _result);
    }

    // 1.2.1.4
    // Connections
    //   mariadb_connection.h.

    /**
     * @brief Connects to a server, as d_mariadb_connect does, in place of
     *        the connection held.
     *
     * @param[in] _options  where and as whom; `NULL` connects with every
     *                      field defaulted.
     * @return d_mariadb_connect's result.
     * @post On success the face holds the new connection, and the one it
     *       held is closed; on failure the face is as it was.
     */
    int connect(
        const struct dj_mariadb_options* _options
    ) D_NOEXCEPT
    {
        struct dj_mariadb* made   = D_NULLPTR;
        const int         result = d_mariadb_connect(_options,
                                                     &made);

        return m_take(result,
                      made);
    }

    /**
     * @brief Connects to a server with client settings applied first, as
     *        d_mariadb_connect_with does, in place of the connection held.
     *
     * @param[in] _options   where and as whom; `NULL` connects with every
     *                       field defaulted.
     * @param[in] _settings  the settings, applied in order.
     * @param[in] _count     how many there are.
     * @return d_mariadb_connect_with's result.
     * @post As for connect.
     */
    int connect_with(
        const struct dj_mariadb_options* _options,
        const struct dj_mariadb_setting* _settings,
        std::size_t                      _count
    ) D_NOEXCEPT
    {
        struct dj_mariadb* made   = D_NULLPTR;
        const int         result = d_mariadb_connect_with(_options,
                                                          _settings,
                                                          _count,
                                                          &made,
                                                          D_NULLPTR);

        return m_take(result,
                      made);
    }

    /**
     * @brief Connects as connect_with does, and says why a connection could
     *        not be made.
     *
     * @param[in]  _options   where and as whom; `NULL` connects with every
     *                        field defaulted.
     * @param[in]  _settings  the settings, applied in order.
     * @param[in]  _count     how many there are.
     * @param[out] _message   the reason when no connection was made, in the
     *                        client's words or the layer's; null otherwise.
     * @return d_mariadb_connect_with's result.
     * @post As for connect.
     */
    int connect_with(
        const struct dj_mariadb_options* _options,
        const struct dj_mariadb_setting* _settings,
        std::size_t                      _count,
        DText&                           _message
    ) D_NOEXCEPT
    {
        struct dj_mariadb* made   = D_NULLPTR;
        const int         result = d_mariadb_connect_with(_options,
                                                          _settings,
                                                          _count,
                                                          &made,
                                                          _message.out());

        return m_take(result,
                      made);
    }

    // connect_with - the settings as an array, its size the count; from
    // C++20 as a std::span; each with the reason too
    template<std::size_t Count>
    int connect_with(
        const struct dj_mariadb_options* _options,
        const struct dj_mariadb_setting  (&_settings)[Count]
    ) D_NOEXCEPT
    {
        return connect_with(_options,
                            _settings,
                            Count);
    }

    template<std::size_t Count>
    int connect_with(
        const struct dj_mariadb_options* _options,
        const struct dj_mariadb_setting  (&_settings)[Count],
        DText&                           _message
    ) D_NOEXCEPT
    {
        return connect_with(_options,
                            _settings,
                            Count,
                            _message);
    }

#if D_INTERNAL_DB_FACE_SPAN
    int connect_with(
        const struct dj_mariadb_options*           _options,
        std::span<const struct dj_mariadb_setting> _settings
    ) noexcept
    {
        return connect_with(_options,
                            _settings.data(),
                            _settings.size());
    }

    int connect_with(
        const struct dj_mariadb_options*           _options,
        std::span<const struct dj_mariadb_setting> _settings,
        DText&                                     _message
    ) noexcept
    {
        return connect_with(_options,
                            _settings.data(),
                            _settings.size(),
                            _message);
    }
#endif  // D_INTERNAL_DB_FACE_SPAN

    /**
     * @brief Wraps a connection made with the client's own calls, as
     *        d_mariadb_adopt does, in place of the connection held.
     *
     * @param[in] _native  a connected MYSQL*, which is left as it is.
     * @param[in] _owned   whether closing the face closes it as well.
     * @return d_mariadb_adopt's result.
     * @post As for connect; on failure `_native` is the caller's, whatever
     *       `_owned` said.
     */
    int adopt(
        void* _native,
        bool  _owned
    ) D_NOEXCEPT
    {
        struct dj_mariadb* made   = D_NULLPTR;
        const int         result = d_mariadb_adopt(_native,
                                                   _owned,
                                                   &made);

        return m_take(result,
                      made);
    }

    /**
     * @brief Closes the connection, as d_mariadb_close does.
     *
     * @return 0.
     * @post The face holds no connection.
     */
    int close() D_NOEXCEPT
    {
        return d_mariadb_close(release());
    }

    /**
     * @brief Starts a connection, as d_mariadb_connect_start does, to
     *        replace the connection held.
     *
     * @param[in]  _options  where and as whom; `NULL` connects with every
     *                       field defaulted.
     * @param[out] _pending  receives what to wait for before continuing.
     * @return d_mariadb_connect_start's result.
     * @post On D_DB_WAIT the face holds the connection being made, and on 0
     *       the connection made, the one it held closed either way; on
     *       failure the face is as it was.
     */
    int connect_start(
        const struct dj_mariadb_options* _options,
        dj_db_pending&                   _pending
    ) D_NOEXCEPT
    {
        struct dj_mariadb* made   = D_NULLPTR;
        const int         result = d_mariadb_connect_start(_options,
                                                           &made,
                                                           &_pending);

        return m_take_started(result,
                              made);
    }

    /**
     * @brief Starts a connection with client settings applied first, as
     *        d_mariadb_connect_with_start does, to replace the connection
     *        held.
     *
     * @param[in]  _options   where and as whom; `NULL` connects with every
     *                        field defaulted.
     * @param[in]  _settings  the settings, applied in order.
     * @param[in]  _count     how many there are.
     * @param[out] _pending   receives what to wait for before continuing.
     * @return d_mariadb_connect_with_start's result.
     * @post As for connect_start.
     */
    int connect_with_start(
        const struct dj_mariadb_options* _options,
        const struct dj_mariadb_setting* _settings,
        std::size_t                      _count,
        dj_db_pending&                   _pending
    ) D_NOEXCEPT
    {
        struct dj_mariadb* made   = D_NULLPTR;
        const int         result = d_mariadb_connect_with_start(_options,
                                                                _settings,
                                                                _count,
                                                                &made,
                                                                &_pending,
                                                                D_NULLPTR);

        return m_take_started(result,
                              made);
    }

    /**
     * @brief Starts a connection as connect_with_start does, and says why
     *        one could not be.
     *
     * @param[in]  _options   where and as whom; `NULL` connects with every
     *                        field defaulted.
     * @param[in]  _settings  the settings, applied in order.
     * @param[in]  _count     how many there are.
     * @param[out] _pending   receives what to wait for before continuing.
     * @param[out] _message   the reason when no connection was made, in the
     *                        client's words or the layer's; null otherwise.
     * @return d_mariadb_connect_with_start's result.
     * @post As for connect_start.
     */
    int connect_with_start(
        const struct dj_mariadb_options* _options,
        const struct dj_mariadb_setting* _settings,
        std::size_t                      _count,
        dj_db_pending&                   _pending,
        DText&                           _message
    ) D_NOEXCEPT
    {
        struct dj_mariadb* made   = D_NULLPTR;
        const int         result = d_mariadb_connect_with_start(_options,
                                                                _settings,
                                                                _count,
                                                                &made,
                                                                &_pending,
                                                                _message.out());

        return m_take_started(result,
                              made);
    }

    // connect_with_start - the settings as an array, its size the count;
    // from C++20 as a std::span; each with the reason too
    template<std::size_t Count>
    int connect_with_start(
        const struct dj_mariadb_options* _options,
        const struct dj_mariadb_setting  (&_settings)[Count],
        dj_db_pending&                   _pending
    ) D_NOEXCEPT
    {
        return connect_with_start(_options,
                                  _settings,
                                  Count,
                                  _pending);
    }

    template<std::size_t Count>
    int connect_with_start(
        const struct dj_mariadb_options* _options,
        const struct dj_mariadb_setting  (&_settings)[Count],
        dj_db_pending&                   _pending,
        DText&                           _message
    ) D_NOEXCEPT
    {
        return connect_with_start(_options,
                                  _settings,
                                  Count,
                                  _pending,
                                  _message);
    }

#if D_INTERNAL_DB_FACE_SPAN
    int connect_with_start(
        const struct dj_mariadb_options*           _options,
        std::span<const struct dj_mariadb_setting> _settings,
        dj_db_pending&                             _pending
    ) noexcept
    {
        return connect_with_start(_options,
                                  _settings.data(),
                                  _settings.size(),
                                  _pending);
    }

    int connect_with_start(
        const struct dj_mariadb_options*           _options,
        std::span<const struct dj_mariadb_setting> _settings,
        dj_db_pending&                             _pending,
        DText&                                     _message
    ) noexcept
    {
        return connect_with_start(_options,
                                  _settings.data(),
                                  _settings.size(),
                                  _pending,
                                  _message);
    }
#endif  // D_INTERNAL_DB_FACE_SPAN

    /**
     * @brief Continues the connection a start began, as
     *        d_mariadb_connect_continue does.
     *
     * @param[in]     _events   what came, as dj_db_wait.
     * @param[in,out] _pending  what the start or the last continuation
     *                          wrote; receives what to wait for next.
     * @return d_mariadb_connect_continue's result.
     * @post On a failure the face holds no connection: the layer closed the
     *       one being made.
     */
    int connect_continue(
        unsigned       _events,
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        struct dj_mariadb* db     = m_db;
        const int         result = d_mariadb_connect_continue(&db,
                                                              _events,
                                                              &_pending,
                                                              D_NULLPTR);

        m_db = db;

        return result;
    }

    /**
     * @brief Continues the connection as connect_continue does, and says
     *        why it could not be made.
     *
     * @param[in]     _events   what came, as dj_db_wait.
     * @param[in,out] _pending  what the start or the last continuation
     *                          wrote; receives what to wait for next.
     * @param[out]    _message  the reason when the connection could not be
     *                          made, in the client's words or the layer's;
     *                          null otherwise.
     * @return d_mariadb_connect_continue's result.
     * @post As for connect_continue.
     */
    int connect_continue(
        unsigned       _events,
        dj_db_pending& _pending,
        DText&         _message
    ) D_NOEXCEPT
    {
        struct dj_mariadb* db     = m_db;
        const int         result = d_mariadb_connect_continue(&db,
                                                              _events,
                                                              &_pending,
                                                              _message.out());

        m_db = db;

        return result;
    }

    /**
     * @brief Starts asking the server, from a connection of its own, to
     *        stop what this connection runs, as d_mariadb_cancel_start
     *        does.
     *
     * @param[out] _canceller  receives the request's connection, in place
     *                         of the one it held, while the request is
     *                         under way; it is continued by its own
     *                         cancel_continue.
     * @param[out] _pending    receives what to wait for before continuing.
     * @return d_mariadb_cancel_start's result.
     * @post On D_DB_WAIT `_canceller` holds the request under way, the
     *       connection it held closed; otherwise it is as it was.
     */
    int cancel_start(
        DMariadb&      _canceller,
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        struct dj_mariadb* made   = D_NULLPTR;
        const int         result = d_mariadb_cancel_start(m_db,
                                                          &made,
                                                          &_pending,
                                                          D_NULLPTR);

        return _canceller.m_take_request(result,
                                         made);
    }

    /**
     * @brief Starts a cancel as cancel_start does, and says why it could
     *        not be made.
     *
     * @param[out] _canceller  as for cancel_start.
     * @param[out] _pending    receives what to wait for before continuing.
     * @param[out] _message    the reason when the request failed, in the
     *                         client's words or the layer's; null
     *                         otherwise.
     * @return d_mariadb_cancel_start's result.
     * @post As for cancel_start.
     */
    int cancel_start(
        DMariadb&      _canceller,
        dj_db_pending& _pending,
        DText&         _message
    ) D_NOEXCEPT
    {
        struct dj_mariadb* made   = D_NULLPTR;
        const int         result = d_mariadb_cancel_start(m_db,
                                                          &made,
                                                          &_pending,
                                                          _message.out());

        return _canceller.m_take_request(result,
                                         made);
    }

    /**
     * @brief Continues the cancel request this face holds, as
     *        d_mariadb_cancel_continue does.
     *
     * @param[in]     _events   what came, as dj_db_wait.
     * @param[in,out] _pending  what the start or the last continuation
     *                          wrote; receives what to wait for next.
     * @return d_mariadb_cancel_continue's result.
     * @post Done, whatever the outcome, the face holds no connection: the
     *       layer closed the request's. A request abandoned is closed with
     *       the face.
     */
    int cancel_continue(
        unsigned       _events,
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        struct dj_mariadb* db     = m_db;
        const int         result = d_mariadb_cancel_continue(&db,
                                                             _events,
                                                             &_pending,
                                                             D_NULLPTR);

        m_db = db;

        return result;
    }

    /**
     * @brief Continues the cancel request as cancel_continue does, and says
     *        why it failed.
     *
     * @param[in]     _events   what came, as dj_db_wait.
     * @param[in,out] _pending  what the start or the last continuation
     *                          wrote; receives what to wait for next.
     * @param[out]    _message  the reason when the request failed; null
     *                          otherwise.
     * @return d_mariadb_cancel_continue's result.
     * @post As for cancel_continue.
     */
    int cancel_continue(
        unsigned       _events,
        dj_db_pending& _pending,
        DText&         _message
    ) D_NOEXCEPT
    {
        struct dj_mariadb* db     = m_db;
        const int         result = d_mariadb_cancel_continue(&db,
                                                             _events,
                                                             &_pending,
                                                             _message.out());

        m_db = db;

        return result;
    }

    int change_user(
        DStringArg _user,
        DStringArg _password,
        DStringArg _database
    ) D_NOEXCEPT
    {
        return d_mariadb_change_user(m_db,
                                     _user.c_str(),
                                     _password.c_str(),
                                     _database.c_str());
    }

    int reset_connection() D_NOEXCEPT
    {
        return d_mariadb_reset_connection(m_db);
    }

    int ping() D_NOEXCEPT
    {
        return d_mariadb_ping(m_db);
    }

    D_NODISCARD unsigned long connection_id() const D_NOEXCEPT
    {
        return d_mariadb_connection_id(m_db);
    }

    int server_status(
        DText& _status
    ) const D_NOEXCEPT
    {
        return d_mariadb_server_status(m_db,
                                       _status.out());
    }

    int server_status(
        std::string& _status
    ) const
    {
        DText      text_value;
        const int  result = d_mariadb_server_status(m_db,
                                                    text_value.out());

        _status = text_value.str();

        return result;
    }

#if D_INTERNAL_DB_FACE_OPTIONAL
    int server_status(
        std::optional<std::string>& _status
    ) const
    {
        DText      text_value;
        const int  result = d_mariadb_server_status(m_db,
                                                    text_value.out());

        // the text; nothing for SQL NULL, and for a failure
        if (text_value.is_null())
        {
            _status.reset();
        }
        else
        {
            _status = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DText, int> server_status() const D_NOEXCEPT
    {
        DText     value{};
        const int result = d_mariadb_server_status(m_db,
                                                   value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    D_NODISCARD re_std::uint64_t last_insert_id() const D_NOEXCEPT
    {
        return d_mariadb_last_insert_id(m_db);
    }

    D_NODISCARD re_std::int64_t changes() const D_NOEXCEPT
    {
        return d_mariadb_changes(m_db);
    }

    D_NODISCARD unsigned warning_count() const D_NOEXCEPT
    {
        return d_mariadb_warning_count(m_db);
    }

    D_NODISCARD int get_option(
        int   _option,
        void* _value
    ) const D_NOEXCEPT
    {
        return d_mariadb_get_option(m_db,
                                    _option,
                                    _value);
    }

    int change_user_start(
        DStringArg     _user,
        DStringArg     _password,
        DStringArg     _database,
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        return d_mariadb_change_user_start(m_db,
                                           _user.c_str(),
                                           _password.c_str(),
                                           _database.c_str(),
                                           &_pending);
    }

    int reset_connection_start(
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        return d_mariadb_reset_connection_start(m_db,
                                                &_pending);
    }

    int ping_start(
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        return d_mariadb_ping_start(m_db,
                                    &_pending);
    }

    int change_user_continue(
        unsigned       _events,
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        return d_mariadb_change_user_continue(m_db,
                                              _events,
                                              &_pending);
    }

    int reset_connection_continue(
        unsigned       _events,
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        return d_mariadb_reset_connection_continue(m_db,
                                                   _events,
                                                   &_pending);
    }

    int ping_continue(
        unsigned       _events,
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        return d_mariadb_ping_continue(m_db,
                                       _events,
                                       &_pending);
    }

    int cancel(
        DText& _message
    ) D_NOEXCEPT
    {
        return d_mariadb_cancel(m_db,
                                _message.out());
    }

    int cancel(
        std::string& _message
    )
    {
        DText      text_value;
        const int  result = d_mariadb_cancel(m_db,
                                             text_value.out());

        _message = text_value.str();

        return result;
    }

#if D_INTERNAL_DB_FACE_OPTIONAL
    int cancel(
        std::optional<std::string>& _message
    )
    {
        DText      text_value;
        const int  result = d_mariadb_cancel(m_db,
                                             text_value.out());

        // the text; nothing for SQL NULL, and for a failure
        if (text_value.is_null())
        {
            _message.reset();
        }
        else
        {
            _message = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

    // 1.2.1.5
    // Queries
    //   mariadb_query.h; the f forms from C++11, their formats checked from
    // C++20 (db_face.hpp, 2.2 to 2.5).
    int exec(
        DStringArg _sql
    ) D_NOEXCEPT
    {
        return d_mariadb_exec(m_db,
                              _sql.c_str());
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int execf(
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        return d_mariadb_execf(m_db,
                               _format.c_str(),
                               _args...);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    int exec_script(
        DStringArg _sql
    ) D_NOEXCEPT
    {
        return d_mariadb_exec_script(m_db,
                                     _sql.c_str());
    }

    int exec_changes(
        re_std::int64_t& _changes,
        DStringArg       _sql
    ) D_NOEXCEPT
    {
        return d_mariadb_exec_changes(m_db,
                                      &_changes,
                                      _sql.c_str());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<re_std::int64_t, int> exec_changes(
        DStringArg _sql
    ) D_NOEXCEPT
    {
        re_std::int64_t value{};
        const int       result = d_mariadb_exec_changes(m_db,
                                                        &value,
                                                        _sql.c_str());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int execf_changes(
        re_std::int64_t& _changes,
        format<Args...>  _format,
        Args...          _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        return d_mariadb_execf_changes(m_db,
                                       &_changes,
                                       _format.c_str(),
                                       _args...);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_EXPECTED
    template<typename... Args>
    D_NODISCARD std::expected<re_std::int64_t, int> execf_changes(
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        re_std::int64_t value{};
        const int       result = d_mariadb_execf_changes(m_db,
                                                         &value,
                                                         _format.c_str(),
                                                         _args...);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int query_int64(
        re_std::int64_t& _value,
        DStringArg       _sql
    ) D_NOEXCEPT
    {
        return d_mariadb_query_int64(m_db,
                                     &_value,
                                     _sql.c_str());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<re_std::int64_t, int> query_int64(
        DStringArg _sql
    ) D_NOEXCEPT
    {
        re_std::int64_t value{};
        const int       result = d_mariadb_query_int64(m_db,
                                                       &value,
                                                       _sql.c_str());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int query_int64f(
        re_std::int64_t& _value,
        format<Args...>  _format,
        Args...          _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        return d_mariadb_query_int64f(m_db,
                                      &_value,
                                      _format.c_str(),
                                      _args...);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_EXPECTED
    template<typename... Args>
    D_NODISCARD std::expected<re_std::int64_t, int> query_int64f(
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        re_std::int64_t value{};
        const int       result = d_mariadb_query_int64f(m_db,
                                                        &value,
                                                        _format.c_str(),
                                                        _args...);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int query_double(
        double&    _value,
        DStringArg _sql
    ) D_NOEXCEPT
    {
        return d_mariadb_query_double(m_db,
                                      &_value,
                                      _sql.c_str());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<double, int> query_double(
        DStringArg _sql
    ) D_NOEXCEPT
    {
        double    value{};
        const int result = d_mariadb_query_double(m_db,
                                                  &value,
                                                  _sql.c_str());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int query_doublef(
        double&         _value,
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        return d_mariadb_query_doublef(m_db,
                                       &_value,
                                       _format.c_str(),
                                       _args...);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_EXPECTED
    template<typename... Args>
    D_NODISCARD std::expected<double, int> query_doublef(
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        double    value{};
        const int result = d_mariadb_query_doublef(m_db,
                                                   &value,
                                                   _format.c_str(),
                                                   _args...);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int query_text(
        DText&     _value,
        DStringArg _sql
    ) D_NOEXCEPT
    {
        return d_mariadb_query_text(m_db,
                                    _value.out(),
                                    _sql.c_str());
    }

    int query_text(
        std::string& _value,
        DStringArg   _sql
    )
    {
        DText      text_value;
        const int  result = d_mariadb_query_text(m_db,
                                                 text_value.out(),
                                                 _sql.c_str());

        _value = text_value.str();

        return result;
    }

#if D_INTERNAL_DB_FACE_OPTIONAL
    int query_text(
        std::optional<std::string>& _value,
        DStringArg                  _sql
    )
    {
        DText      text_value;
        const int  result = d_mariadb_query_text(m_db,
                                                 text_value.out(),
                                                 _sql.c_str());

        // the text; nothing for SQL NULL, and for a failure
        if (text_value.is_null())
        {
            _value.reset();
        }
        else
        {
            _value = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DText, int> query_text(
        DStringArg _sql
    ) D_NOEXCEPT
    {
        DText     value{};
        const int result = d_mariadb_query_text(m_db,
                                                value.out(),
                                                _sql.c_str());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int query_textf(
        DText&          _value,
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        return d_mariadb_query_textf(m_db,
                                     _value.out(),
                                     _format.c_str(),
                                     _args...);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int query_textf(
        std::string&    _value,
        format<Args...> _format,
        Args...         _args
    )
    {
        internal::check_varargs<Args...>();

        DText      text_value;
        const int  result = d_mariadb_query_textf(m_db,
                                                  text_value.out(),
                                                  _format.c_str(),
                                                  _args...);

        _value = text_value.str();

        return result;
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_OPTIONAL
    template<typename... Args>
    int query_textf(
        std::optional<std::string>& _value,
        format<Args...>             _format,
        Args...                     _args
    )
    {
        internal::check_varargs<Args...>();

        DText      text_value;
        const int  result = d_mariadb_query_textf(m_db,
                                                  text_value.out(),
                                                  _format.c_str(),
                                                  _args...);

        // the text; nothing for SQL NULL, and for a failure
        if (text_value.is_null())
        {
            _value.reset();
        }
        else
        {
            _value = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    template<typename... Args>
    D_NODISCARD std::expected<DText, int> query_textf(
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        DText     value{};
        const int result = d_mariadb_query_textf(m_db,
                                                 value.out(),
                                                 _format.c_str(),
                                                 _args...);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int query_rows(
        DRows&     _rows,
        DStringArg _sql
    ) D_NOEXCEPT
    {
        return d_mariadb_query_rows(m_db,
                                    _rows.out(),
                                    _sql.c_str());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DRows, int> query_rows(
        DStringArg _sql
    ) D_NOEXCEPT
    {
        DRows     value{};
        const int result = d_mariadb_query_rows(m_db,
                                                value.out(),
                                                _sql.c_str());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int query_rowsf(
        DRows&          _rows,
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        return d_mariadb_query_rowsf(m_db,
                                     _rows.out(),
                                     _format.c_str(),
                                     _args...);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_EXPECTED
    template<typename... Args>
    D_NODISCARD std::expected<DRows, int> query_rowsf(
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        DRows     value{};
        const int result = d_mariadb_query_rowsf(m_db,
                                                 value.out(),
                                                 _format.c_str(),
                                                 _args...);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    static void quote_identifier(
        DStringArg _name,
        DText&     _quoted
    ) D_NOEXCEPT
    {
        _quoted.reset(d_mariadb_quote_identifier(_name.c_str()));

        return;
    }

    D_NODISCARD static std::string quote_identifier(
        DStringArg _name
    )
    {
        const DText result(d_mariadb_quote_identifier(_name.c_str()));

        return result.str();
    }

    void quote_literal(
        DStringArg _text,
        DText&     _quoted
    ) const D_NOEXCEPT
    {
        _quoted.reset(d_mariadb_quote_literal(m_db,
                                              _text.c_str()));

        return;
    }

    D_NODISCARD std::string quote_literal(
        DStringArg _text
    ) const
    {
        const DText result(d_mariadb_quote_literal(m_db,
                                                   _text.c_str()));

        return result.str();
    }

    int set_query_attribute(
        DStringArg _name,
        DStringArg _value
    ) D_NOEXCEPT
    {
        return d_mariadb_set_query_attribute(m_db,
                                             _name.c_str(),
                                             _value.c_str());
    }

    int clear_query_attributes() D_NOEXCEPT
    {
        return d_mariadb_clear_query_attributes(m_db);
    }

    int send_query_start(
        DStringArg     _sql,
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        return d_mariadb_send_query_start(m_db,
                                          _sql.c_str(),
                                          &_pending);
    }

    int next_result_start(
        dj_db_pending&   _pending,
        DRows&           _rows,
        re_std::int64_t& _changes
    ) D_NOEXCEPT
    {
        return d_mariadb_next_result_start(m_db,
                                           &_pending,
                                           _rows.out(),
                                           &_changes);
    }

    int send_query_continue(
        unsigned       _events,
        dj_db_pending& _pending
    ) D_NOEXCEPT
    {
        return d_mariadb_send_query_continue(m_db,
                                             _events,
                                             &_pending);
    }

    int next_result_continue(
        unsigned         _events,
        dj_db_pending&   _pending,
        DRows&           _rows,
        re_std::int64_t& _changes
    ) D_NOEXCEPT
    {
        return d_mariadb_next_result_continue(m_db,
                                              _events,
                                              &_pending,
                                              _rows.out(),
                                              &_changes);
    }

    // 1.2.1.6
    // Statements
    //   mariadb_statement.h's preparing, into a
    // face::DMariadbStatement, whose members its other functions are.
    int prepare(
        DMariadbStatement& _statement,
        DStringArg         _sql
    ) D_NOEXCEPT
    {
        return d_mariadb_prepare(m_db,
                                 _statement.out(),
                                 _sql.c_str());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DMariadbStatement, int> prepare(
        DStringArg _sql
    ) D_NOEXCEPT
    {
        DMariadbStatement value{};
        const int         result = d_mariadb_prepare(m_db,
                                                     value.out(),
                                                     _sql.c_str());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int preparef(
        DMariadbStatement& _statement,
        format<Args...>    _format,
        Args...            _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        return d_mariadb_preparef(m_db,
                                  _statement.out(),
                                  _format.c_str(),
                                  _args...);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_EXPECTED
    template<typename... Args>
    D_NODISCARD std::expected<DMariadbStatement, int> preparef(
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        DMariadbStatement value{};
        const int         result = d_mariadb_preparef(m_db,
                                                      value.out(),
                                                      _format.c_str(),
                                                      _args...);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int prepare_start(
        DMariadbStatement& _statement,
        DStringArg         _sql,
        dj_db_pending&     _pending
    ) D_NOEXCEPT
    {
        return d_mariadb_prepare_start(m_db,
                                       _statement.out(),
                                       _sql.c_str(),
                                       &_pending);
    }

    // 1.2.1.7
    // Databases
    //   mariadb_database.h.
    D_NODISCARD bool has_database(
        DStringArg _name
    ) const D_NOEXCEPT
    {
        return d_mariadb_has_database(m_db,
                                      _name.c_str());
    }

    int has_database_s(
        DStringArg _name,
        bool&      _exists
    ) const D_NOEXCEPT
    {
        return d_mariadb_has_database_s(m_db,
                                        _name.c_str(),
                                        &_exists);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> has_database_s(
        DStringArg _name
    ) const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_mariadb_has_database_s(m_db,
                                                    _name.c_str(),
                                                    &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int create_database(
        DStringArg _name,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_mariadb_create_database(m_db,
                                         _name.c_str(),
                                         _flags);
    }

    int drop_database(
        DStringArg _name,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_mariadb_drop_database(m_db,
                                       _name.c_str(),
                                       _flags);
    }

    int list_databases(
        DNameList& _names
    ) const D_NOEXCEPT
    {
        return d_mariadb_list_databases(m_db,
                                        _names.out());
    }

    int list_databases(
        std::vector<std::string>& _names
    ) const
    {
        DNameList names;
        const int result = d_mariadb_list_databases(m_db,
                                                    names.out());

        names.to_vector(_names);

        return result;
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DNameList, int> list_databases() const D_NOEXCEPT
    {
        DNameList value{};
        const int result = d_mariadb_list_databases(m_db,
                                                    value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int use_database(
        DStringArg _name
    ) D_NOEXCEPT
    {
        return d_mariadb_use_database(m_db,
                                      _name.c_str());
    }

    int current_database(
        DText& _name
    ) const D_NOEXCEPT
    {
        return d_mariadb_current_database(m_db,
                                          _name.out());
    }

    int current_database(
        std::string& _name
    ) const
    {
        DText      text_value;
        const int  result = d_mariadb_current_database(m_db,
                                                       text_value.out());

        _name = text_value.str();

        return result;
    }

#if D_INTERNAL_DB_FACE_OPTIONAL
    int current_database(
        std::optional<std::string>& _name
    ) const
    {
        DText      text_value;
        const int  result = d_mariadb_current_database(m_db,
                                                       text_value.out());

        // the text; nothing for SQL NULL, and for a failure
        if (text_value.is_null())
        {
            _name.reset();
        }
        else
        {
            _name = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DText, int> current_database() const D_NOEXCEPT
    {
        DText     value{};
        const int result = d_mariadb_current_database(m_db,
                                                      value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    // 1.2.1.8
    // Schema
    //   mariadb_schema.h.
    D_NODISCARD bool has_table(
        DStringArg _schema,
        DStringArg _table
    ) const D_NOEXCEPT
    {
        return d_mariadb_has_table(m_db,
                                   _schema.c_str(),
                                   _table.c_str());
    }

    int has_table_s(
        DStringArg _schema,
        DStringArg _table,
        bool&      _exists
    ) const D_NOEXCEPT
    {
        return d_mariadb_has_table_s(m_db,
                                     _schema.c_str(),
                                     _table.c_str(),
                                     &_exists);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> has_table_s(
        DStringArg _schema,
        DStringArg _table
    ) const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_mariadb_has_table_s(m_db,
                                                 _schema.c_str(),
                                                 _table.c_str(),
                                                 &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int create_table(
        DStringArg          _schema,
        DStringArg          _table,
        const dj_db_column* _columns,
        std::size_t         _count,
        unsigned            _flags
    ) D_NOEXCEPT
    {
        return d_mariadb_create_table(m_db,
                                      _schema.c_str(),
                                      _table.c_str(),
                                      _columns,
                                      _count,
                                      _flags);
    }

    template<std::size_t Count>
    int create_table(
        DStringArg         _schema,
        DStringArg         _table,
        const dj_db_column (&_columns)[Count],
        unsigned           _flags
    ) D_NOEXCEPT
    {
        return d_mariadb_create_table(m_db,
                                      _schema.c_str(),
                                      _table.c_str(),
                                      _columns,
                                      Count,
                                      _flags);
    }

#if D_INTERNAL_DB_FACE_SPAN
    int create_table(
        DStringArg                    _schema,
        DStringArg                    _table,
        std::span<const dj_db_column> _columns,
        unsigned                      _flags
    ) D_NOEXCEPT
    {
        return d_mariadb_create_table(m_db,
                                      _schema.c_str(),
                                      _table.c_str(),
                                      _columns.data(),
                                      _columns.size(),
                                      _flags);
    }
#endif  // D_INTERNAL_DB_FACE_SPAN

    int create_table_sql(
        DStringArg _schema,
        DStringArg _table,
        DStringArg _definition,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_mariadb_create_table_sql(m_db,
                                          _schema.c_str(),
                                          _table.c_str(),
                                          _definition.c_str(),
                                          _flags);
    }

    int drop_table(
        DStringArg _schema,
        DStringArg _table,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_mariadb_drop_table(m_db,
                                    _schema.c_str(),
                                    _table.c_str(),
                                    _flags);
    }

    int rename_table(
        DStringArg _schema,
        DStringArg _table,
        DStringArg _new_name
    ) D_NOEXCEPT
    {
        return d_mariadb_rename_table(m_db,
                                      _schema.c_str(),
                                      _table.c_str(),
                                      _new_name.c_str());
    }

    int truncate_table(
        DStringArg _schema,
        DStringArg _table
    ) D_NOEXCEPT
    {
        return d_mariadb_truncate_table(m_db,
                                        _schema.c_str(),
                                        _table.c_str());
    }

    int count_rows(
        DStringArg       _schema,
        DStringArg       _table,
        re_std::int64_t& _count
    ) const D_NOEXCEPT
    {
        return d_mariadb_count_rows(m_db,
                                    _schema.c_str(),
                                    _table.c_str(),
                                    &_count);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<re_std::int64_t, int> count_rows(
        DStringArg _schema,
        DStringArg _table
    ) const D_NOEXCEPT
    {
        re_std::int64_t value{};
        const int       result = d_mariadb_count_rows(m_db,
                                                      _schema.c_str(),
                                                      _table.c_str(),
                                                      &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int list_tables(
        DStringArg _schema,
        DNameList& _names
    ) const D_NOEXCEPT
    {
        return d_mariadb_list_tables(m_db,
                                     _schema.c_str(),
                                     _names.out());
    }

    int list_tables(
        DStringArg                _schema,
        std::vector<std::string>& _names
    ) const
    {
        DNameList names;
        const int result = d_mariadb_list_tables(m_db,
                                                 _schema.c_str(),
                                                 names.out());

        names.to_vector(_names);

        return result;
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DNameList, int> list_tables(
        DStringArg _schema
    ) const D_NOEXCEPT
    {
        DNameList value{};
        const int result = d_mariadb_list_tables(m_db,
                                                 _schema.c_str(),
                                                 value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    D_NODISCARD bool has_column(
        DStringArg _schema,
        DStringArg _table,
        DStringArg _column
    ) const D_NOEXCEPT
    {
        return d_mariadb_has_column(m_db,
                                    _schema.c_str(),
                                    _table.c_str(),
                                    _column.c_str());
    }

    int has_column_s(
        DStringArg _schema,
        DStringArg _table,
        DStringArg _column,
        bool&      _exists
    ) const D_NOEXCEPT
    {
        return d_mariadb_has_column_s(m_db,
                                      _schema.c_str(),
                                      _table.c_str(),
                                      _column.c_str(),
                                      &_exists);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> has_column_s(
        DStringArg _schema,
        DStringArg _table,
        DStringArg _column
    ) const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_mariadb_has_column_s(m_db,
                                                  _schema.c_str(),
                                                  _table.c_str(),
                                                  _column.c_str(),
                                                  &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int add_column(
        DStringArg          _schema,
        DStringArg          _table,
        const dj_db_column& _column
    ) D_NOEXCEPT
    {
        return d_mariadb_add_column(m_db,
                                    _schema.c_str(),
                                    _table.c_str(),
                                    &_column);
    }

    int add_column_sql(
        DStringArg _schema,
        DStringArg _table,
        DStringArg _definition
    ) D_NOEXCEPT
    {
        return d_mariadb_add_column_sql(m_db,
                                        _schema.c_str(),
                                        _table.c_str(),
                                        _definition.c_str());
    }

    int modify_column(
        DStringArg          _schema,
        DStringArg          _table,
        const dj_db_column& _column
    ) D_NOEXCEPT
    {
        return d_mariadb_modify_column(m_db,
                                       _schema.c_str(),
                                       _table.c_str(),
                                       &_column);
    }

    int rename_column(
        DStringArg _schema,
        DStringArg _table,
        DStringArg _column,
        DStringArg _new_name
    ) D_NOEXCEPT
    {
        return d_mariadb_rename_column(m_db,
                                       _schema.c_str(),
                                       _table.c_str(),
                                       _column.c_str(),
                                       _new_name.c_str());
    }

    int drop_column(
        DStringArg _schema,
        DStringArg _table,
        DStringArg _column
    ) D_NOEXCEPT
    {
        return d_mariadb_drop_column(m_db,
                                     _schema.c_str(),
                                     _table.c_str(),
                                     _column.c_str());
    }

    int list_columns(
        DStringArg   _schema,
        DStringArg   _table,
        DColumnList& _columns
    ) const D_NOEXCEPT
    {
        return d_mariadb_list_columns(m_db,
                                      _schema.c_str(),
                                      _table.c_str(),
                                      _columns.out());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DColumnList, int> list_columns(
        DStringArg _schema,
        DStringArg _table
    ) const D_NOEXCEPT
    {
        DColumnList value{};
        const int   result = d_mariadb_list_columns(m_db,
                                                    _schema.c_str(),
                                                    _table.c_str(),
                                                    value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    D_NODISCARD bool has_index(
        DStringArg _schema,
        DStringArg _index,
        DStringArg _table
    ) const D_NOEXCEPT
    {
        return d_mariadb_has_index(m_db,
                                   _schema.c_str(),
                                   _index.c_str(),
                                   _table.c_str());
    }

    int has_index_s(
        DStringArg _schema,
        DStringArg _index,
        DStringArg _table,
        bool&      _exists
    ) const D_NOEXCEPT
    {
        return d_mariadb_has_index_s(m_db,
                                     _schema.c_str(),
                                     _index.c_str(),
                                     _table.c_str(),
                                     &_exists);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> has_index_s(
        DStringArg _schema,
        DStringArg _index,
        DStringArg _table
    ) const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_mariadb_has_index_s(m_db,
                                                 _schema.c_str(),
                                                 _index.c_str(),
                                                 _table.c_str(),
                                                 &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int create_index(
        DStringArg _schema,
        DStringArg _index,
        DStringArg _table,
        DStringArg _columns,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_mariadb_create_index(m_db,
                                      _schema.c_str(),
                                      _index.c_str(),
                                      _table.c_str(),
                                      _columns.c_str(),
                                      _flags);
    }

    int drop_index(
        DStringArg _schema,
        DStringArg _index,
        DStringArg _table,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_mariadb_drop_index(m_db,
                                    _schema.c_str(),
                                    _index.c_str(),
                                    _table.c_str(),
                                    _flags);
    }

    int list_indexes(
        DStringArg _schema,
        DStringArg _table,
        DNameList& _names
    ) const D_NOEXCEPT
    {
        return d_mariadb_list_indexes(m_db,
                                      _schema.c_str(),
                                      _table.c_str(),
                                      _names.out());
    }

    int list_indexes(
        DStringArg                _schema,
        DStringArg                _table,
        std::vector<std::string>& _names
    ) const
    {
        DNameList names;
        const int result = d_mariadb_list_indexes(m_db,
                                                  _schema.c_str(),
                                                  _table.c_str(),
                                                  names.out());

        names.to_vector(_names);

        return result;
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DNameList, int> list_indexes(
        DStringArg _schema,
        DStringArg _table
    ) const D_NOEXCEPT
    {
        DNameList value{};
        const int result = d_mariadb_list_indexes(m_db,
                                                  _schema.c_str(),
                                                  _table.c_str(),
                                                  value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    D_NODISCARD bool has_view(
        DStringArg _schema,
        DStringArg _view
    ) const D_NOEXCEPT
    {
        return d_mariadb_has_view(m_db,
                                  _schema.c_str(),
                                  _view.c_str());
    }

    int has_view_s(
        DStringArg _schema,
        DStringArg _view,
        bool&      _exists
    ) const D_NOEXCEPT
    {
        return d_mariadb_has_view_s(m_db,
                                    _schema.c_str(),
                                    _view.c_str(),
                                    &_exists);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> has_view_s(
        DStringArg _schema,
        DStringArg _view
    ) const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_mariadb_has_view_s(m_db,
                                                _schema.c_str(),
                                                _view.c_str(),
                                                &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int create_view(
        DStringArg _schema,
        DStringArg _view,
        DStringArg _select,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_mariadb_create_view(m_db,
                                     _schema.c_str(),
                                     _view.c_str(),
                                     _select.c_str(),
                                     _flags);
    }

    int drop_view(
        DStringArg _schema,
        DStringArg _view,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_mariadb_drop_view(m_db,
                                   _schema.c_str(),
                                   _view.c_str(),
                                   _flags);
    }

    int list_views(
        DStringArg _schema,
        DNameList& _names
    ) const D_NOEXCEPT
    {
        return d_mariadb_list_views(m_db,
                                    _schema.c_str(),
                                    _names.out());
    }

    int list_views(
        DStringArg                _schema,
        std::vector<std::string>& _names
    ) const
    {
        DNameList names;
        const int result = d_mariadb_list_views(m_db,
                                                _schema.c_str(),
                                                names.out());

        names.to_vector(_names);

        return result;
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DNameList, int> list_views(
        DStringArg _schema
    ) const D_NOEXCEPT
    {
        DNameList value{};
        const int result = d_mariadb_list_views(m_db,
                                                _schema.c_str(),
                                                value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    D_NODISCARD bool has_trigger(
        DStringArg _schema,
        DStringArg _trigger
    ) const D_NOEXCEPT
    {
        return d_mariadb_has_trigger(m_db,
                                     _schema.c_str(),
                                     _trigger.c_str());
    }

    int has_trigger_s(
        DStringArg _schema,
        DStringArg _trigger,
        bool&      _exists
    ) const D_NOEXCEPT
    {
        return d_mariadb_has_trigger_s(m_db,
                                       _schema.c_str(),
                                       _trigger.c_str(),
                                       &_exists);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> has_trigger_s(
        DStringArg _schema,
        DStringArg _trigger
    ) const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_mariadb_has_trigger_s(m_db,
                                                   _schema.c_str(),
                                                   _trigger.c_str(),
                                                   &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int create_trigger(
        DStringArg _schema,
        DStringArg _trigger,
        DStringArg _definition,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_mariadb_create_trigger(m_db,
                                        _schema.c_str(),
                                        _trigger.c_str(),
                                        _definition.c_str(),
                                        _flags);
    }

    int drop_trigger(
        DStringArg _schema,
        DStringArg _trigger,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_mariadb_drop_trigger(m_db,
                                      _schema.c_str(),
                                      _trigger.c_str(),
                                      _flags);
    }

    int list_triggers(
        DStringArg _schema,
        DStringArg _table,
        DNameList& _names
    ) const D_NOEXCEPT
    {
        return d_mariadb_list_triggers(m_db,
                                       _schema.c_str(),
                                       _table.c_str(),
                                       _names.out());
    }

    int list_triggers(
        DStringArg                _schema,
        DStringArg                _table,
        std::vector<std::string>& _names
    ) const
    {
        DNameList names;
        const int result = d_mariadb_list_triggers(m_db,
                                                   _schema.c_str(),
                                                   _table.c_str(),
                                                   names.out());

        names.to_vector(_names);

        return result;
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DNameList, int> list_triggers(
        DStringArg _schema,
        DStringArg _table
    ) const D_NOEXCEPT
    {
        DNameList value{};
        const int result = d_mariadb_list_triggers(m_db,
                                                   _schema.c_str(),
                                                   _table.c_str(),
                                                   value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    // 1.2.1.9
    // Transactions
    //   mariadb_transaction.h; face::DTransaction and face::DSavepoint guard
    // them.
    int begin_transaction(
        dj_mariadb_transaction_mode _mode
    ) D_NOEXCEPT
    {
        return d_mariadb_begin_transaction(m_db,
                                           _mode);
    }

    int commit() D_NOEXCEPT
    {
        return d_mariadb_commit(m_db);
    }

    int rollback() D_NOEXCEPT
    {
        return d_mariadb_rollback(m_db);
    }

    D_NODISCARD bool in_transaction() const D_NOEXCEPT
    {
        return d_mariadb_in_transaction(m_db);
    }

    int create_savepoint(
        DStringArg _name
    ) D_NOEXCEPT
    {
        return d_mariadb_create_savepoint(m_db,
                                          _name.c_str());
    }

    int release_savepoint(
        DStringArg _name
    ) D_NOEXCEPT
    {
        return d_mariadb_release_savepoint(m_db,
                                           _name.c_str());
    }

    int rollback_to_savepoint(
        DStringArg _name
    ) D_NOEXCEPT
    {
        return d_mariadb_rollback_to_savepoint(m_db,
                                               _name.c_str());
    }

    // 1.2.1.10
    // Settings
    //   mariadb_settings.h.
    int set_autocommit(
        bool _enabled
    ) D_NOEXCEPT
    {
        return d_mariadb_set_autocommit(m_db,
                                        _enabled);
    }

    int get_autocommit(
        bool& _enabled
    ) const D_NOEXCEPT
    {
        return d_mariadb_get_autocommit(m_db,
                                        &_enabled);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> get_autocommit() const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_mariadb_get_autocommit(m_db,
                                                    &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int set_isolation_level(
        dj_mariadb_isolation _level
    ) D_NOEXCEPT
    {
        return d_mariadb_set_isolation_level(m_db,
                                             _level);
    }

    int get_isolation_level(
        dj_mariadb_isolation& _level
    ) const D_NOEXCEPT
    {
        return d_mariadb_get_isolation_level(m_db,
                                             &_level);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD
    std::expected<dj_mariadb_isolation, int> get_isolation_level() const D_NOEXCEPT
    {
        dj_mariadb_isolation value{};
        const int            result = d_mariadb_get_isolation_level(m_db,
                                                                    &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int set_next_isolation_level(
        dj_mariadb_isolation _level
    ) D_NOEXCEPT
    {
        return d_mariadb_set_next_isolation_level(m_db,
                                                  _level);
    }

    int set_lock_wait_timeout(
        unsigned _seconds
    ) D_NOEXCEPT
    {
        return d_mariadb_set_lock_wait_timeout(m_db,
                                               _seconds);
    }

    int get_lock_wait_timeout(
        unsigned& _seconds
    ) const D_NOEXCEPT
    {
        return d_mariadb_get_lock_wait_timeout(m_db,
                                               &_seconds);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD
    std::expected<unsigned, int> get_lock_wait_timeout() const D_NOEXCEPT
    {
        unsigned  value{};
        const int result = d_mariadb_get_lock_wait_timeout(m_db,
                                                           &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int set_charset(
        DStringArg _charset
    ) D_NOEXCEPT
    {
        return d_mariadb_set_charset(m_db,
                                     _charset.c_str());
    }

    int get_charset(
        DText& _charset
    ) const D_NOEXCEPT
    {
        return d_mariadb_get_charset(m_db,
                                     _charset.out());
    }

    int get_charset(
        std::string& _charset
    ) const
    {
        DText      text_value;
        const int  result = d_mariadb_get_charset(m_db,
                                                  text_value.out());

        _charset = text_value.str();

        return result;
    }

#if D_INTERNAL_DB_FACE_OPTIONAL
    int get_charset(
        std::optional<std::string>& _charset
    ) const
    {
        DText      text_value;
        const int  result = d_mariadb_get_charset(m_db,
                                                  text_value.out());

        // the text; nothing for SQL NULL, and for a failure
        if (text_value.is_null())
        {
            _charset.reset();
        }
        else
        {
            _charset = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DText, int> get_charset() const D_NOEXCEPT
    {
        DText     value{};
        const int result = d_mariadb_get_charset(m_db,
                                                 value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int set_time_zone(
        DStringArg _zone
    ) D_NOEXCEPT
    {
        return d_mariadb_set_time_zone(m_db,
                                       _zone.c_str());
    }

    int get_time_zone(
        DText& _zone
    ) const D_NOEXCEPT
    {
        return d_mariadb_get_time_zone(m_db,
                                       _zone.out());
    }

    int get_time_zone(
        std::string& _zone
    ) const
    {
        DText      text_value;
        const int  result = d_mariadb_get_time_zone(m_db,
                                                    text_value.out());

        _zone = text_value.str();

        return result;
    }

#if D_INTERNAL_DB_FACE_OPTIONAL
    int get_time_zone(
        std::optional<std::string>& _zone
    ) const
    {
        DText      text_value;
        const int  result = d_mariadb_get_time_zone(m_db,
                                                    text_value.out());

        // the text; nothing for SQL NULL, and for a failure
        if (text_value.is_null())
        {
            _zone.reset();
        }
        else
        {
            _zone = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DText, int> get_time_zone() const D_NOEXCEPT
    {
        DText     value{};
        const int result = d_mariadb_get_time_zone(m_db,
                                                   value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int set_sql_mode(
        DStringArg _mode
    ) D_NOEXCEPT
    {
        return d_mariadb_set_sql_mode(m_db,
                                      _mode.c_str());
    }

    int get_sql_mode(
        DText& _mode
    ) const D_NOEXCEPT
    {
        return d_mariadb_get_sql_mode(m_db,
                                      _mode.out());
    }

    int get_sql_mode(
        std::string& _mode
    ) const
    {
        DText      text_value;
        const int  result = d_mariadb_get_sql_mode(m_db,
                                                   text_value.out());

        _mode = text_value.str();

        return result;
    }

#if D_INTERNAL_DB_FACE_OPTIONAL
    int get_sql_mode(
        std::optional<std::string>& _mode
    ) const
    {
        DText      text_value;
        const int  result = d_mariadb_get_sql_mode(m_db,
                                                   text_value.out());

        // the text; nothing for SQL NULL, and for a failure
        if (text_value.is_null())
        {
            _mode.reset();
        }
        else
        {
            _mode = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DText, int> get_sql_mode() const D_NOEXCEPT
    {
        DText     value{};
        const int result = d_mariadb_get_sql_mode(m_db,
                                                  value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int set_variable(
        DStringArg _name,
        DStringArg _value
    ) D_NOEXCEPT
    {
        return d_mariadb_set_variable(m_db,
                                      _name.c_str(),
                                      _value.c_str());
    }

    int get_variable(
        DStringArg _name,
        DText&     _value
    ) const D_NOEXCEPT
    {
        return d_mariadb_get_variable(m_db,
                                      _name.c_str(),
                                      _value.out());
    }

    int get_variable(
        DStringArg   _name,
        std::string& _value
    ) const
    {
        DText      text_value;
        const int  result = d_mariadb_get_variable(m_db,
                                                   _name.c_str(),
                                                   text_value.out());

        _value = text_value.str();

        return result;
    }

#if D_INTERNAL_DB_FACE_OPTIONAL
    int get_variable(
        DStringArg                  _name,
        std::optional<std::string>& _value
    ) const
    {
        DText      text_value;
        const int  result = d_mariadb_get_variable(m_db,
                                                   _name.c_str(),
                                                   text_value.out());

        // the text; nothing for SQL NULL, and for a failure
        if (text_value.is_null())
        {
            _value.reset();
        }
        else
        {
            _value = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DText, int> get_variable(
        DStringArg _name
    ) const D_NOEXCEPT
    {
        DText     value{};
        const int result = d_mariadb_get_variable(m_db,
                                                  _name.c_str(),
                                                  value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int session_track(
        dj_mariadb_track _kind,
        DNameList&       _entries
    ) D_NOEXCEPT
    {
        return d_mariadb_session_track(m_db,
                                       _kind,
                                       _entries.out());
    }

    int session_track(
        dj_mariadb_track          _kind,
        std::vector<std::string>& _entries
    )
    {
        DNameList names;
        const int result = d_mariadb_session_track(m_db,
                                                   _kind,
                                                   names.out());

        names.to_vector(_entries);

        return result;
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DNameList, int> session_track(
        dj_mariadb_track _kind
    ) D_NOEXCEPT
    {
        DNameList value{};
        const int result = d_mariadb_session_track(m_db,
                                                   _kind,
                                                   value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    // 1.2.1.11
    // Maintenance
    //   mariadb_maintenance.h.
    int analyze_table(
        DStringArg _schema,
        DStringArg _table
    ) D_NOEXCEPT
    {
        return d_mariadb_analyze_table(m_db,
                                       _schema.c_str(),
                                       _table.c_str());
    }

    int optimize_table(
        DStringArg _schema,
        DStringArg _table
    ) D_NOEXCEPT
    {
        return d_mariadb_optimize_table(m_db,
                                        _schema.c_str(),
                                        _table.c_str());
    }

    int check_table(
        DStringArg _schema,
        DStringArg _table,
        bool&      _ok
    ) const D_NOEXCEPT
    {
        return d_mariadb_check_table(m_db,
                                     _schema.c_str(),
                                     _table.c_str(),
                                     &_ok);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> check_table(
        DStringArg _schema,
        DStringArg _table
    ) const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_mariadb_check_table(m_db,
                                                 _schema.c_str(),
                                                 _table.c_str(),
                                                 &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int checksum_table(
        DStringArg        _schema,
        DStringArg        _table,
        re_std::uint64_t& _checksum
    ) const D_NOEXCEPT
    {
        return d_mariadb_checksum_table(m_db,
                                        _schema.c_str(),
                                        _table.c_str(),
                                        &_checksum);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<re_std::uint64_t, int> checksum_table(
        DStringArg _schema,
        DStringArg _table
    ) const D_NOEXCEPT
    {
        re_std::uint64_t value{};
        const int        result = d_mariadb_checksum_table(m_db,
                                                           _schema.c_str(),
                                                           _table.c_str(),
                                                           &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

private:
    D_DELETED_FN_MSG(DMariadb(const DMariadb&),
                     "a face owns its connection; move it")
    D_DELETED_FN_MSG(DMariadb& operator=(const DMariadb&),
                     "a face owns its connection; move it")

    // m_take - a connect's result; the handle it made replaces the face's
    // when it succeeded. Each connect calls the layer first, in a statement
    // of its own, since the order a call's arguments are evaluated in is the
    // compiler's.
    int m_take(
        int                _result,
        struct dj_mariadb* _made
    ) D_NOEXCEPT
    {
        // a failed connect made nothing to keep
        if (_result == 0)
        {
            reset(_made);
        }

        return _result;
    }

    // m_take_started - a start's result; the connection being made, or
    // made at once, replaces the face's when it answered D_DB_WAIT or 0
    int m_take_started(
        int                _result,
        struct dj_mariadb* _made
    ) D_NOEXCEPT
    {
        // a failed start made nothing to keep
        if ( (_result == D_DB_WAIT) ||
             (_result == 0) )
        {
            reset(_made);
        }

        return _result;
    }

    // m_take_request - a cancel's start's result; the request's connection
    // replaces the face's while it is under way, the layer having closed it
    // otherwise
    int m_take_request(
        int                _result,
        struct dj_mariadb* _made
    ) D_NOEXCEPT
    {
        // a request done or failed at once left nothing to keep
        if (_result == D_DB_WAIT)
        {
            reset(_made);
        }

        return _result;
    }

    struct dj_mariadb* m_db;
};

// 1.3    Swapping
//------------------------------------------------------------------------------
// swapping - the two connections, or statements, trade places, as std::swap
// would have them, for code that swaps unqualified
inline void
swap(
    DMariadbStatement& _left,
    DMariadbStatement& _right
) D_NOEXCEPT
{
    _left.swap(_right);

    return;
}

inline void
swap(
    DMariadb& _left,
    DMariadb& _right
) D_NOEXCEPT
{
    _left.swap(_right);

    return;
}


//==============================================================================
// 2.  COST
//==============================================================================

// 2.1    Sizes and moves
//------------------------------------------------------------------------------
// the face is its handle, and a statement its own, and from C++11 each moves
// without throwing (db_face.hpp, 6)
D_STATIC_ASSERT(sizeof(DMariadbStatement) ==
                    sizeof(struct dj_mariadb_statement*),
                "face::DMariadbStatement is its handle, and no more");
D_STATIC_ASSERT(sizeof(DMariadb) == sizeof(struct dj_mariadb*),
                "face::DMariadb is its handle, and no more");
#if D_MOVE_ENABLED
D_STATIC_ASSERT(
    ( (std::is_nothrow_move_constructible<DMariadbStatement>::value) &&
      (std::is_nothrow_move_assignable<DMariadbStatement>::value) ),
    "face::DMariadbStatement moves without throwing");
D_STATIC_ASSERT( ( (std::is_nothrow_move_constructible<DMariadb>::value) &&
                   (std::is_nothrow_move_assignable<DMariadb>::value) ),
                 "face::DMariadb moves without throwing");
#endif  // D_MOVE_ENABLED

}  // namespace face
}  // namespace db
}  // namespace djinterp

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_DB_MARIADB_FACE_HPP
