/*******************************************************************************
* djinterp [db]                                                 mysql_common.hpp
*
* djinterp MySQL-family common connection module:
*   The connection MariaDB and Oracle's MySQL share, DMysqlCommonConnection,
* over the MariaDB layer's C++ face (modules/db/cpp/mariadb/mariadb_face.hpp),
* whose connection it holds: the layer serves both servers through either
* client, MariaDB Connector/C or libmysqlclient. Every operation is the layer's,
* and core/db adds failures as values, result sets that outlive their query,
* and prepared statements that close with the connection. Beside the operations
* every connection has, the family's own: the character set, scripts of several
* statements, escaping, the current database, changing user, resetting the
* session, what the server reports changing in it, the server's diagnostics, the
* default storage engine, client options and flags, connect attributes, and the
* schema's tables.
*     DMariadbConnection, DMysqlConnection (the leaves)
*       -> DMysqlCommonConnection<leaf, X>     this file
*         -> DDatabaseConnection<leaf, X>
*           -> DConnectionTemplate<leaf, X>
*             -> DConnection<leaf>
*   Each leaf adds its settings and its session set-up through two hooks
* (DMysqlCommonConnection's description), and instantiates this template's
* members explicitly in its source. The header needs C++17 and includes no
* client header: env includes mysql.h only where a program asks for env's
* detection (D_CFG_ENV_USING_MARIADB, D_CFG_ENV_USING_MYSQL). Its trailing
* sections carry the family's capability-detection traits and C++20
* concepts.
*
* HOW TO USE
* ----------
*     mariadb::DMariadbConnection db(config);  // or mysql::DMysqlConnection
*     db.connect();
*     db.set_charset("utf8mb4");
*     db.execute_script("CREATE TABLE a (x INT); CREATE TABLE b (y INT);");
*     std::string quoted = db.escape_string(input);
*
*   A program uses a leaf, mariadb.hpp's or mysql.hpp's; this header is what the
* two share. Link mysql_common.cpp, database.cpp and the MariaDB layer.
*
* OPTIONS
* -------
*   DMysqlConnectConfig: client flags, a Unix socket, the default character
* set, an init command, compression, LOCAL INFILE, multi-statements and connect
* attributes.
*
* CONFIGURATION
* -------------
*   C++17. cfg_mariadb_common.h's D_CFG_MARIADB_CHARSET is the character set a
* connection asks for unless its configuration names one; the client's
* capabilities read env_mariadb.h or env_mysql.h, whose detection a program asks
* for with D_CFG_ENV_USING_MARIADB or D_CFG_ENV_USING_MYSQL.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/mysql/mysql_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.25
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CLIENT FLAGS
    ------------
    1.  The flags
         1.  DMysqlClientFlag
    2.  Operators
         1.  operator|
         2.  operator&
         3.  operator|=
2.  CONNECTION CONFIGURATION
    ------------------------
    1.  The configuration
         1.  DMysqlConnectConfig
3.  MYSQL-FAMILY CONNECTION
    -----------------------
    1.  The layer
         1.  DMariadbLayer
         2.  DPreparedStatement<DMariadbLayer>
         3.  DStreamingResultSet<DMariadbLayer>
    2.  Settings for a connect
         1.  internal::mariadb_settings
    3.  Session tracking
         1.  DMysqlSessionTrack
    4.  The class
         1.  DMysqlCommonConnection
4.  MYSQL-FAMILY CONNECTION DEFINITIONS
    -----------------------------------
    1.  Helpers
         1.  mysql_isolation_to_layer
             mysql_isolation_from_layer
         2.  mysql_seconds
         3.  mysql_or_null
    2.  Members
5.  EXPRESSION DETECTORS
    --------------------
    1.  Character set management
    2.  Multi-result set iteration
    3.  Options API
    4.  Server diagnostics
    5.  Result set mode
    6.  Auto-commit
    7.  Escape and select
    8.  Storage engine
6.  TAGGED CAPABILITY TRAITS
    ------------------------
    1.  Traits
         1.  has_mysql_charset
         2.  has_mysql_multi_result
         3.  has_mysql_options
         4.  has_mysql_diagnostics
         5.  has_mysql_result_modes
         6.  has_mysql_escape
         7.  has_mysql_change_user
         8.  has_mysql_engine
         9.  is_mysql_connection
7.  TAGLESS CAPABILITY TRAITS
    -------------------------
    1.  Individual capabilities
    2.  Compound capabilities
8.  SFINAE HELPERS
    --------------
    1.  Helpers that enable an overload
9.  C++20 CONCEPTS
    --------------
    1.  Connection concepts
    2.  Capability concepts
    3.  Tagless capability concepts
    4.  Former names
*/

#ifndef DJINTERP_DB_MYSQL_COMMON_HPP
#define DJINTERP_DB_MYSQL_COMMON_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <chrono>       // std::chrono::milliseconds
#include <cstddef>      // std::size_t
#include <cstring>      // std::strlen
#include <deque>        // std::deque
#include <limits>       // std::numeric_limits
#include <map>          // std::map
#include <memory>       // std::unique_ptr
#include <optional>     // std::optional
#include <string>       // std::string, std::to_string
#include <type_traits>  // std::enable_if, std::void_t
#include <utility>      // std::pair, std::move
#include <vector>       // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"                 // framework root
#include "../db_common.hpp"                             // NS_MYSQL
#include "../mariadb/mariadb_face.hpp"                  // face::DMariadb,
                                                        // the layer
#include "./mysql_common_codes.hpp"                     // its enums' values
#include "../../config/c/mariadb/cfg_mariadb_common.h"  // the charset
#include "../../env/mysql/env_mysql_common.h"           // D_ENV_MYSQL_*
#include "../../../../cpp/meta/type_utility.hpp"        // clean_t
#include "../db_failure.hpp"                            // DFailure, DResult
#include "../database_connection.hpp"                   // DDatabaseConnection
#include "../database_statement.hpp"                    // DPreparedStatement,
                                                        // DFailureKind
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_DB
NS_MYSQL


//==============================================================================
// 1.  CLIENT FLAGS
//==============================================================================
// Portable compile-time constants for commonly used MySQL client flags.
// The actual CLIENT_* macros come from the MySQL C API header; these
// provide named constants usable without including <mysql.h>.

// 1.1    The flags
//------------------------------------------------------------------------------
// 1.1.1
// DMysqlClientFlag
//   enumeration: portable client flags for mysql_real_connect().
// values mirror the CLIENT_* macros from the MySQL wire protocol.
// Values: mysql_common_codes.hpp, 1.
enum class DMysqlClientFlag : unsigned long
{
    none              = D_MYSQL_CLIENT_FLAG_NONE_V,
    long_password     = D_MYSQL_CLIENT_FLAG_LONG_PASSWORD_V,
    found_rows        = D_MYSQL_CLIENT_FLAG_FOUND_ROWS_V,
    long_flag         = D_MYSQL_CLIENT_FLAG_LONG_FLAG_V,
    connect_with_db   = D_MYSQL_CLIENT_FLAG_CONNECT_WITH_DB_V,
    no_schema         = D_MYSQL_CLIENT_FLAG_NO_SCHEMA_V,
    compress          = D_MYSQL_CLIENT_FLAG_COMPRESS_V,
    local_files       = D_MYSQL_CLIENT_FLAG_LOCAL_FILES_V,
    ignore_space      = D_MYSQL_CLIENT_FLAG_IGNORE_SPACE_V,
    protocol_41       = D_MYSQL_CLIENT_FLAG_PROTOCOL_41_V,
    interactive       = D_MYSQL_CLIENT_FLAG_INTERACTIVE_V,
    ssl               = D_MYSQL_CLIENT_FLAG_SSL_V,
    transactions      = D_MYSQL_CLIENT_FLAG_TRANSACTIONS_V,
    secure_connection = D_MYSQL_CLIENT_FLAG_SECURE_CONNECTION_V,
    multi_statements  = D_MYSQL_CLIENT_FLAG_MULTI_STATEMENTS_V,
    multi_results     = D_MYSQL_CLIENT_FLAG_MULTI_RESULTS_V,
    ps_multi_results  = D_MYSQL_CLIENT_FLAG_PS_MULTI_RESULTS_V,
    plugin_auth       = D_MYSQL_CLIENT_FLAG_PLUGIN_AUTH_V,
    remember_options  = D_MYSQL_CLIENT_FLAG_REMEMBER_OPTIONS_V
};

// 1.2    Operators
//------------------------------------------------------------------------------
// 1.2.1
// operator|
//   function: bitwise OR for combining DMysqlClientFlag values.
D_INLINE constexpr
DMysqlClientFlag
operator|(
    DMysqlClientFlag _a,
    DMysqlClientFlag _b
)
{
    return static_cast<DMysqlClientFlag>(static_cast<unsigned long>(_a) |
                                         static_cast<unsigned long>(_b));
}

// 1.2.2
// operator&
//   function: bitwise AND for testing DMysqlClientFlag values.
D_INLINE constexpr
DMysqlClientFlag
operator&(
    DMysqlClientFlag _a,
    DMysqlClientFlag _b
)
{
    return static_cast<DMysqlClientFlag>(static_cast<unsigned long>(_a) &
                                         static_cast<unsigned long>(_b));
}

// 1.2.3
// operator|=
//   function: bitwise OR assignment for DMysqlClientFlag values.
D_INLINE constexpr
DMysqlClientFlag&
operator|=(
    DMysqlClientFlag& _a,
    DMysqlClientFlag  _b
)
{
    _a = _a | _b;

    return _a;
}


//==============================================================================
// 2.  CONNECTION CONFIGURATION
//==============================================================================

// 2.1    The configuration
//------------------------------------------------------------------------------
// 2.1.1
// DMysqlConnectConfig
//   struct: what a MySQL-family connection needs beyond DConnectionConfig:
// the client flags, the Unix socket, the character set, an init command,
// compression, LOAD DATA LOCAL, and connect attributes. m_multi_statements is
// refused at connect: the layer runs several statements through
// execute_script, which turns the client's mode on for that call alone.
struct DMysqlConnectConfig
{
    DConnectionConfig m_base;
    DMysqlClientFlag m_client_flags;
    std::string       m_unix_socket;
    std::string       m_default_charset;   // "utf8mb4"
    std::string       m_init_command;
    bool              m_use_compression;
    bool              m_use_local_infile;
    bool              m_multi_statements;  // refused: execute_script instead

    std::map<std::string, std::string> m_connect_attributes;

    // construction - the family's defaults, over a generic configuration's
    DMysqlConnectConfig()
        : m_client_flags(DMysqlClientFlag::none),
          m_default_charset("utf8mb4"),
          m_use_compression(false),
          m_use_local_infile(false),
          m_multi_statements(false)
    {}

    explicit
    DMysqlConnectConfig(
        const DConnectionConfig& _base
    )
        : m_base(_base),
          m_client_flags(DMysqlClientFlag::none),
          m_default_charset("utf8mb4"),
          m_use_compression(false),
          m_use_local_infile(false),
          m_multi_statements(false)
    {}
};


//==============================================================================
// 3.  MYSQL-FAMILY CONNECTION
//==============================================================================

// 3.1    The layer
//------------------------------------------------------------------------------
// 3.1.1
// DMariadbLayer
//   struct: the MariaDB layer, which serves MariaDB and MySQL through either
// client, as database_statement.hpp's templates take a layer. A result
// means the connection was lost when it is the client's 2006 (gone away),
// 2013 (lost) or 2055 (lost, with a system error), MySQL's 4031 (dropped
// for inactivity), MariaDB's 1927 (killed) or either server's 1053 (shutting
// down). A point in time is bound as its UTC date and time alone, which
// neither server reads an offset in before MySQL 8.0.19.
struct DMariadbLayer
{
    using statement_face = face::DMariadbStatement;
    using handle_type    = struct ::dj_mariadb*;

    static constexpr const char* utc_offset = "";

    // holds_connection, busy_code - a stream's run holds the connection,
    // whose every other command the layer refuses meanwhile with
    // CR_COMMANDS_OUT_OF_SYNC (2014), as the clients do
    static constexpr bool holds_connection = true;
    static constexpr int  busy_code        = 2014;

    // connection_lost - whether a result means the connection was lost, as
    // the description above lists
    static constexpr
    bool connection_lost(
        int _result
    ) noexcept
    {
        return ( (_result == 2006)  ||
                 (_result == 2013)  ||
                 (_result == 2055)  ||
                 (_result == 4031)  ||
                 (_result == 1927)  ||
                 (_result == 1053) );
    }

    /**
     * @brief Describes a failed call of the MariaDB layer, as fail does.
     *
     * @note The connection's message describes its latest failure only
     *       until the next call on it, which is why an operation that must
     *       call again before it fails - change_user's ping - describes
     *       the failure first.
     *
     * @param[in] _db         the connection the call ran on; may be `NULL`.
     * @param[in] _operation  the operation's name.
     * @param[in] _result     the call's result.
     * @return the server's name, the operation, the connection's message -
     *         the result's own, for a result of the layer's - the result,
     *         and an SQLSTATE that says more than the number.
     * @throws std::bad_alloc when memory runs out.
     */
    static
    std::string describe(
        handle_type _db,
        const char* _operation,
        int         _result
    );

    /**
     * @brief The failure for a failed call already described.
     *
     * @param[in] _kind     the failure's kind, unless `_result` means the
     *                      connection was lost.
     * @param[in] _message  the failure, as describe gives it.
     * @param[in] _result   the call's result.
     * @return a connection failure for a lost connection, otherwise one of
     *         `_kind`, with `_message` and `_result` as its code.
     */
    static
    DFailure fail_as(
        DFailureKind _kind,
        std::string  _message,
        int          _result
    );

    /**
     * @brief The failure for a failed call of the MariaDB layer.
     *
     * @note A packet too large for the client (2020) is a statement the
     *       client refused to send, the connection kept, or a row larger than
     *       it takes, the connection closed; a ping, after the failure is
     *       described, tells which.
     *
     * @param[in] _db         the connection the call ran on; may be `NULL`.
     * @param[in] _kind       the failure's kind, unless `_result` means the
     *                        connection was lost.
     * @param[in] _operation  the operation's name, for the message.
     * @param[in] _result     the call's result.
     * @return a connection failure for a lost connection, otherwise one of
     *         `_kind`, with `_result` as its code and, for a client or server
     *         error, the connection's message and SQLSTATE in its own.
     */
    static
    DFailure fail(
        handle_type  _db,
        DFailureKind _kind,
        const char*  _operation,
        int          _result
    );

    /**
     * @brief Asks the server to stop what a connection runs, from a
     *        connection of the layer's own (d_mariadb_cancel), waiting for
     *        it: an operation's cancel().
     *
     * @note KILL QUERY, which MariaDB discards when it reaches a connection
     *       between statements: a statement sent but not yet begun is not
     *       stopped (mariadb_connection.h, 1.9).
     *
     * @param[in] _db  the connection whose statement is to stop.
     * @return nothing; a query failure, with the layer's result and the
     *         reason it gave, when the request cannot be made.
     */
    D_NODISCARD static
    DResult<void> cancel(
        handle_type _db
    );
};

NS_END  // mysql

// 3.1.2
// DPreparedStatement<DMariadbLayer>
//   class: MariaDB's and MySQL's prepared statements, instantiated once, in
// mysql_common.cpp.
extern template class DPreparedStatement<mysql::DMariadbLayer>;

// 3.1.3
// DStreamingResultSet<DMariadbLayer>
//   class: its streams, instantiated with them.
extern template class DStreamingResultSet<mysql::DMariadbLayer>;

NS_MYSQL

// 3.2    Settings for a connect
//------------------------------------------------------------------------------
// 3.2.1
// internal::mariadb_settings
//   class: the layer's client settings for one connect, with the text they
// point to kept alive beside them, in a std::deque whose elements never
// move. Not copyable.
NS_INTERNAL

    class mariadb_settings
    {
    public:
        // construction - empty
        mariadb_settings() = default;

        mariadb_settings(
            const mariadb_settings& _other
        ) = delete;

        mariadb_settings& operator=(
            const mariadb_settings& _other
        ) = delete;

        // adding - a number, a text, a connect attribute, or a native
        // option; each throws std::bad_alloc when memory runs out, where
        // exceptions are on. A text or an attribute holding a NUL is not
        // added, and the first such is the settings' refusal
        void add_number(
            enum dj_mariadb_setting_name _name,
            unsigned long                _number
        )
        {
            m_settings.push_back(
                dj_mariadb_setting{ _name, _number, nullptr, nullptr });

            return;
        }

        void add_text(
            enum dj_mariadb_setting_name _name,
            const std::string&           _text
        )
        {
            DResult<void> clean = db::internal::refuse_nul_setting(_text,
                                                                   "connect",
                                                                   "a setting");

            // text the client reads whole, or the refusal
            if (!clean)
            {
                m_refuse(std::move(clean.error()));

                return;
            }

            m_texts.push_back(_text);
            m_settings.push_back(
                dj_mariadb_setting{ _name, 0ul, m_texts.back().c_str(),
                                   nullptr });

            return;
        }

        void add_attribute(
            const std::string& _name,
            const std::string& _value
        )
        {
            DResult<void> clean =
                db::internal::refuse_nul_setting(_name,
                                                 "connect",
                                                 "a connect attribute's name");

            // a name and a value the client reads whole, or the refusal
            if (clean)
            {
                clean = db::internal::refuse_nul_setting(_value,
                                                         "connect",
                                                         _name.c_str());
            }

            if (!clean)
            {
                m_refuse(std::move(clean.error()));

                return;
            }

            m_texts.push_back(_name);

            const char* const name = m_texts.back().c_str();

            m_texts.push_back(_value);
            m_settings.push_back(
                dj_mariadb_setting{ D_MARIADB_SETTING_CONNECT_ATTRIBUTE, 0ul,
                                   name, m_texts.back().c_str() });

            return;
        }

        void add_native(
            int         _option,
            const void* _value
        )
        {
            m_settings.push_back(
                dj_mariadb_setting{ D_MARIADB_SETTING_NATIVE,
                                   static_cast<unsigned long>(_option),
                                   nullptr,
                                   _value });

            return;
        }

        // reading - whether a setting of a name is there, and the array
        bool has(
            enum dj_mariadb_setting_name _name
        ) const noexcept
        {
            // any setting of the name
            for (const dj_mariadb_setting& setting : m_settings)
            {
                if (setting.name == _name)
                {
                    return true;
                }
            }

            return false;
        }

        const dj_mariadb_setting* data() const noexcept
        {
            return m_settings.data();
        }

        std::size_t size() const noexcept
        {
            return m_settings.size();
        }

        // refusal - the first text or attribute refused, a connection
        // failure, D_DB_INVALID_ARGUMENT; nothing while none is
        D_NODISCARD DResult<void> refusal() const
        {
            // the first refused, which stands
            if (m_refusal)
            {
                return db::internal::fail(*m_refusal);
            }

            return DResult<void>();
        }

    private:
        // m_refuse - keeps the first refusal
        void m_refuse(
            DFailure _failure
        )
        {
            if (!m_refusal)
            {
                m_refusal = std::move(_failure);
            }

            return;
        }

        std::vector<dj_mariadb_setting> m_settings;
        std::deque<std::string>        m_texts;
        std::optional<DFailure>        m_refusal;
    };

NS_END  // internal

// 3.3    Session tracking
//------------------------------------------------------------------------------
// 3.3.1
// DMysqlSessionTrack
//   enum: the kinds of session state a server reports changes to, as the
// protocol numbers them, and the layer's enum dj_mariadb_track; a server
// reports a kind only as the session variable named here asks.
enum class DMysqlSessionTrack : re_std::uint8_t
{
    system_variables            = 0,  // each variable changed, then its
                                      // value: those
                                      // session_track_system_variables names
    schema                      = 1,  // the new current database
                                      // (session_track_schema)
    state_change                = 2,  // "1" for any change at all
                                      // (session_track_state_change)
    gtids                       = 3,  // the transaction's GTIDs
                                      // (session_track_gtids)
    transaction_characteristics = 4,  // the SQL that would begin the
                                      // transaction again
                                      // (session_track_transaction_info)
    transaction_state           = 5   // eight characters, one for each of
                                      // the transaction's states
                                      // (session_track_transaction_info)
};

// 3.4    The class
//------------------------------------------------------------------------------
// 3.4.1
// DMysqlCommonConnection
//   class template: the connection MariaDB and MySQL share, over the MariaDB
// layer's face, which it holds and which closes the connection when it
// goes. Derived is DMariadbConnection or DMysqlConnection, DbType its
// DDatabaseType; each adds its own settings and session set-up through two
// hooks, add_settings_impl(internal::mariadb_settings&), which may also
// refuse what the layer cannot apply, and on_connected_impl(face::DMariadb&),
// run on the new connection before the object takes it, each returning
// DResult<void>. A set-up the
// client can run as an init command is better added as one: the client runs
// those within the connect, so connect_async never waits for them, and a
// reset runs them again.
//   Connecting applies DConnectionConfig and DMysqlConnectConfig: where and
// as whom; the timeouts, in seconds rounded up, 0 leaving the client's; TLS,
// REQUIRED with enable_ssl, VERIFY_IDENTITY with verify_ssl too; the files;
// compression; LOAD DATA LOCAL; an init command, the leaf's after it;
// connect attributes; client flags beyond those the other settings stand
// for; a character set other than the layer's, which the handshake carries
// and the layer sets again where the handshake loses it; and native options
// (set_option), which come last and so win. max_packet_size is the largest
// packet the client takes from the server, 0 leaving the client's own,
// 1 GiB: DConnectionConfig's 16 MiB is below MySQL 8's 64 MiB, and a row
// past it loses the connection (a connection failure, 2013 or 2020).
// reset_connection gives the connection a fresh session, set up as connect
// set it up. The operations that do not block are the layer's
// (mariadb_connection.h 1.8): where the client cannot carry TLS so
// (Connector/C before 3.4.10 with Schannel; face::DMariadb::
// client_nonblocking_tls), they fail with D_DB_UNSUPPORTED over a connection
// under TLS, and connect_async for one that would ask for it, the layer's
// PREFERRED among them; DMysqlConnection's ssl_mode, or Connector/C's own
// switches through set_option, make one without. Parameters are written
// `?`. Each statement reads every result it produces, so
// next_result has no result left to read. Each member the connection adds
// fails as the operations do (database_connection.hpp): a connection failure
// when the connection is not open, or a failure lost it, and otherwise the
// failure its contract names, with the client's or the server's error
// number, or a negative D_DB_*, as its code. Not copyable; movable.
template<typename      Derived,
         DDatabaseType DbType>
class DMysqlCommonConnection : public DDatabaseConnection<Derived, DbType>
{
public:
    using base_type      = DDatabaseConnection<Derived, DbType>;
    using traits_type    = typename base_type::traits_type;
    using layer_type     = DMariadbLayer;
    using statement_type = DPreparedStatement<DMariadbLayer>;

    /**
     * @brief Sets the session's character set, through the client's own
     *        call, so that escaping follows it; the next connect takes it
     *        too.
     *
     * @param[in] _charset  the character set's name, e.g. "utf8mb4".
     * @return nothing; a query failure, D_DB_INVALID_ARGUMENT, for a name
     *         holding a NUL, and with the client's number when it refuses:
     *         2019 for a character set it does not know.
     * @post On success both configurations name the character set.
     */
    D_NODISCARD DResult<void> set_charset(
        const std::string& _charset
    );

    /**
     * @brief Reads the session's character set, as the client records it,
     *        without asking the server.
     *
     * @return the character set's name; a query failure with the client's
     *         number when it cannot say.
     */
    D_NODISCARD DResult<std::string> get_charset() const;

    /**
     * @brief Moves to a statement's next result: none is ever left, since
     *        each statement reads every result it produces.
     *
     * @return -1, no more results; a connection failure when the connection
     *         is not open.
     */
    D_NODISCARD DResult<int> next_result();

    // more_results - false, for the same reason
    bool more_results() const;

    /**
     * @brief Runs several statements, separated by semicolons, with the
     *        client's multi-statement mode on for that call alone; the first
     *        that fails stops it, the ones before having run.
     *
     * @param[in] _sql  the statements.
     * @return nothing; a query failure, D_DB_INVALID_ARGUMENT, for SQL
     *         holding a NUL, and with the client's or the server's number
     *         for the statement that failed.
     */
    D_NODISCARD DResult<void> execute_script(
        const std::string& _sql
    );

    /**
     * @brief Escapes text for a string literal, as the connection's
     *        character set and SQL mode require (mysql_real_escape_string),
     *        without the quotes around it.
     *
     * @param[in] _input  the text.
     * @return the escaped text; a query failure, D_DB_INVALID_ARGUMENT, for
     *         text that holds a NUL, and with the client's number when it
     *         refuses; as every operation's when the connection is not open.
     */
    D_NODISCARD DResult<std::string> escape_string(
        const std::string& _input
    ) const;

    /**
     * @brief Makes a database the connection's current one, which the
     *        configuration then names.
     *
     * @param[in] _database  the database.
     * @return nothing; a query failure, D_DB_INVALID_ARGUMENT, for a name
     *         holding a NUL, or an empty one, and with the server's number
     *         when it refuses: 1049 for no such database.
     */
    D_NODISCARD DResult<void> use_database(
        const std::string& _database
    );

    /**
     * @brief Changes the user the connection is authenticated as.
     *
     * @note MariaDB keeps the connection when the server refuses the user;
     *       MySQL closes it, which is then lost.
     *
     * @param[in] _user      the user.
     * @param[in] _password  the password.
     * @param[in] _database  the current database to take; "" for none.
     * @return nothing; a connection failure when the refusal closed the
     *         connection; a query failure, with the client's number, when it
     *         did not.
     */
    D_NODISCARD DResult<void> change_user(
        const std::string& _user,
        const std::string& _password,
        const std::string& _database
    );

    /**
     * @brief Gives the connection a fresh session without signing in again
     *        (mysql_reset_connection), set up as connect set it up.
     *
     * @note The server rolls back an open transaction and ends the
     *       session's temporary tables, user variables, session variables
     *       and prepared statements, keeping the current database; the
     *       statements prepared on the connection are closed first. The
     *       layer then runs the init command again and sets the character
     *       set again where the session's can differ from the client's, and
     *       the leaf sets its session up as after a connect (MariaDB's
     *       storage engine and Galera's causal reads).
     *
     * @return nothing; a query failure, D_DB_UNSUPPORTED, where the server
     *         (MySQL before 5.7.3, MariaDB before 10.2.4) or the client (a
     *         MariaDB client before Connector/C 3.0) has no reset, nothing
     *         having changed; with the client's or the server's number when
     *         the reset, or the session's set-up after it, fails; a
     *         connection failure when the connection is not open, the reset
     *         lost it, or the leaf's set-up fails.
     * @post On success no transaction is open, auto-commit is the server's
     *       default, and every statement prepared on the connection is
     *       closed.
     */
    D_NODISCARD DResult<void> reset_connection();

    /**
     * @brief Reads what the server reported changing in the session, of one
     *        kind, with its reply to the connection's last command, its own
     *        among them (has_table's query, say).
     *
     * @note Through Connector/C, a statement that returns rows, use_database
     *       and reset_connection report none (d_mariadb_session_track); a
     *       failed statement and a ping report none through either client.
     *
     * @param[in] _kind  the kind of state.
     * @return the entries, in the server's order - for system variables a
     *         name and its value, one after the other, for each - and none
     *         when the reply reported nothing of the kind; a query failure,
     *         D_DB_UNSUPPORTED, where the server (MySQL before 5.7.4, MariaDB
     *         before 10.2.2) or the client (a MariaDB client before
     *         Connector/C 3.0) has no session tracking.
     */
    D_NODISCARD DResult<std::vector<std::string>> get_session_track_info(
        DMysqlSessionTrack _kind
    ) const;

    // session features - whether the server connected and the client have
    // the reset and session tracking, asked of the layer at run time
    // (d_mariadb_supports); false while the connection is not open
    bool supports_reset_connection() const noexcept
    {
        return m_supports(D_MARIADB_FEATURE_RESET_CONNECTION);
    }

    bool supports_session_tracking() const noexcept
    {
        return m_supports(D_MARIADB_FEATURE_SESSION_TRACKING);
    }

    // result modes - the client's names for core/db's two ways of reading
    // rows: store_result reads them all when the query runs, as
    // execute_query does (mysql_store_result); use_result reads them a page
    // at a time as the stream's cursor reaches them, holding the connection
    // until the run ends, as stream_query does (mysql_use_result)
    D_NODISCARD DResult<DBufferedResultSet> store_result(
        const std::string& _query
    )
    {
        return this->execute_query(_query);
    }

    D_NODISCARD
    DResult<std::unique_ptr<DStreamingResultSet<DMariadbLayer>>> use_result(
        const std::string& _query,
        std::size_t        _page_size = stream_page_size
    )
    {
        return this->stream_query(_query,
                                  _page_size);
    }

    /**
     * @brief Reads the server's summary of itself, as mysql_stat words it.
     *
     * @return the summary: "Uptime: 3600  Threads: 2  Questions: 15 ...";
     *         a query failure with the client's number when the server does
     *         not answer.
     */
    D_NODISCARD DResult<std::string> get_stat() const;

    // diagnostics - the connection's id on the server, and the latest
    // statement's warning count and SQLSTATE, as the client keeps them; 0,
    // 0 and "" when closed
    unsigned long get_thread_id() const noexcept;

    unsigned int get_warning_count() const noexcept;

    std::string get_sqlstate() const;

    /**
     * @brief Reads the session's default storage engine.
     *
     * @return the engine's name, e.g. "InnoDB"; a query failure with the
     *         server's number when it cannot say.
     */
    D_NODISCARD DResult<std::string> get_engine() const;

    /**
     * @brief Sets the session's default storage engine.
     *
     * @param[in] _engine  the engine's name, passed as a quoted literal.
     * @return nothing; a query failure, D_DB_INVALID_ARGUMENT, for a name
     *         holding a NUL, and with the server's number when it refuses
     *         the engine.
     */
    D_NODISCARD DResult<void> set_engine(
        const std::string& _engine
    );

    /**
     * @brief Turns auto-commit mode on or off: set_auto_commit's MySQL
     *        spelling.
     *
     * @param[in] _enabled  whether each statement commits on its own.
     * @return as set_auto_commit.
     */
    D_NODISCARD DResult<void> set_autocommit(
        bool _enabled
    );

    /**
     * @brief Adds a mysql_options option and its argument, applied as given
     *        at each connect from now on.
     *
     * @param[in] _option  the option, as mysql.h numbers it.
     * @param[in] _value   its argument, as mysql_options takes it.
     * @pre `_value` outlives every connect that applies it.
     */
    void set_option(
        int         _option,
        const void* _value
    );

    /**
     * @brief Reads one of the client's options for the open connection back,
     *        as mysql_get_option reads it (d_mariadb_get_option).
     *
     * @param[in]  _option  the option, as mysql.h numbers it.
     * @param[out] _value   points at the option's own type, as mysql.h
     *                      documents it for mysql_options; receives its
     *                      value.
     * @return nothing; a connection failure when the connection is not open;
     *         a query failure, D_DB_UNSUPPORTED, for an option the client
     *         cannot read back, or a client without mysql_get_option
     *         (Connector/C before 3.0); D_DB_INVALID_ARGUMENT for a `NULL`
     *         value.
     */
    D_NODISCARD DResult<void> get_option(
        int   _option,
        void* _value
    ) const;

    // client flags - CLIENT_* bits the next connect asks for
    DMysqlClientFlag get_client_flags() const noexcept;

    void set_client_flags(
        DMysqlClientFlag _flags
    ) noexcept;

    void add_client_flag(
        DMysqlClientFlag _flag
    ) noexcept;

    bool has_client_flag(
        DMysqlClientFlag _flag
    ) const noexcept;

    // connect attributes - name and value, which performance_schema shows,
    // for the next connect, which refuses a NUL in either
    void set_connect_attribute(
        const std::string& _key,
        const std::string& _value
    );

    const std::map<std::string, std::string>& get_connect_attributes() const noexcept;

    // configuration - the family's settings, the generic configuration
    // among them as it now is (connect(config) and use_database change it);
    // setting them replaces the generic configuration with theirs, for the
    // next connect
    DMysqlConnectConfig get_mysql_config() const;

    void set_mysql_config(
        const DMysqlConnectConfig& _config
    );

    /**
     * @brief Says whether the current database has a base table of a name;
     *        a view is not one, nor a temporary table.
     *
     * @param[in] _table_name  the name.
     * @return whether the table exists; a query failure,
     *         D_DB_INVALID_ARGUMENT, for a name holding a NUL, and with the
     *         client's or the server's number when it cannot tell.
     */
    D_NODISCARD DResult<bool> has_table(
        const std::string& _table_name
    ) const;

    /**
     * @brief Lists the current database's base tables.
     *
     * @return the names, sorted by bytes; a query failure with the client's
     *         or the server's number when it cannot list them.
     */
    D_NODISCARD DResult<std::vector<std::string>> list_tables() const;

    // vendor queries - the family, and which of its servers DbType names,
    // at compile time
    static constexpr
    bool is_mysql_family() noexcept
    {
        return true;
    }

    static constexpr
    bool is_mariadb() noexcept
    {
        return (DbType == DDatabaseType::mariadb);
    }

    static constexpr
    bool is_oracle_mysql() noexcept
    {
        return (DbType == DDatabaseType::mysql);
    }

    // get_face - the MariaDB layer's face, for the layer's other calls;
    // closing or replacing the connection through it is the connection's to
    // do, not the face's
    face::DMariadb& get_face() noexcept;

    const face::DMariadb& get_face() const noexcept;

    // hooks - DDatabaseConnection calls these, programs the operations
    // they implement, whose contracts they keep; connect_start_impl to
    // connect_abandon_impl are connect_async's (database_connection.hpp,
    // db::internal::connect_steps), into a face of their own until connected;
    // the server's version and the latest id cannot fail, and are returned
    // plainly
    DResult<void> connect_impl();

    DResult<int> connect_start_impl(
        dj_db_pending& _pending
    );

    DResult<int> connect_continue_impl(
        unsigned       _events,
        dj_db_pending& _pending
    );

    DResult<void> connect_finish_impl();

    void connect_abandon_impl() noexcept;

    void disconnect_impl() noexcept;

    bool is_connected_impl() const noexcept;

    bool ping_impl() const noexcept;

    DResult<face::DRows> execute_query_impl(
        const std::string& _query
    );

    DResult<re_std::int64_t> execute_update_impl(
        const std::string& _query
    );

    DResult<face::DMariadbStatement> prepare_impl(
        const std::string& _query
    );

    std::string get_server_version_impl() const;

    re_std::int64_t get_last_insert_id_impl() const noexcept;

    DResult<void> begin_transaction_impl();

    DResult<void> begin_transaction_impl(
        DIsolationLevel _isolation
    );

    DResult<void> commit_impl();

    DResult<void> rollback_impl();

    bool in_transaction_impl() const noexcept;

    DResult<DIsolationLevel> get_isolation_level_impl() const;

    DResult<void> set_isolation_level_impl(
        DIsolationLevel _level
    );

    DResult<void> create_savepoint_impl(
        const std::string& _name
    );

    DResult<void> release_savepoint_impl(
        const std::string& _name
    );

    DResult<void> rollback_to_savepoint_impl(
        const std::string& _name
    );

    DResult<void> set_auto_commit_impl(
        bool _enabled
    );

    DResult<bool> get_auto_commit_impl() const;

    struct ::dj_mariadb* native_handle_impl() const noexcept;

protected:
    // construction - the leaves': with the family's defaults, with a
    // generic configuration, or with the family's. Nothing connects before
    // connect()
    DMysqlCommonConnection();

    explicit
    DMysqlCommonConnection(
        const DConnectionConfig& _config
    );

    explicit
    DMysqlCommonConnection(
        const DMysqlConnectConfig& _config
    );

    /**
     * @brief Closes the connection, its prepared statements first.
     */
    ~DMysqlCommonConnection();

    DMysqlCommonConnection(
        const DMysqlCommonConnection& _other
    ) = delete;

    DMysqlCommonConnection& operator=(
        const DMysqlCommonConnection& _other
    ) = delete;

    DMysqlCommonConnection(
        DMysqlCommonConnection&& _other
    ) noexcept = default;

    DMysqlCommonConnection& operator=(
        DMysqlCommonConnection&& _other
    ) noexcept = default;

    /**
     * @brief Describes a failure of the MariaDB layer, as DMariadbLayer::fail
     *        does.
     *
     * @param[in] _result     the call's result.
     * @param[in] _kind       a failure's kind, unless it lost the
     *                        connection.
     * @param[in] _operation  the operation's name, for the message.
     * @return nothing for 0; otherwise DMariadbLayer::fail's failure.
     */
    DResult<void> m_check(
        int          _result,
        DFailureKind _kind,
        const char*  _operation
    ) const;

    // m_supports - the layer's answer for the server connected
    // (d_mariadb_supports), by its flavor and release; false while the
    // connection is not open
    bool m_supports(
        dj_mariadb_feature _feature
    ) const noexcept;

    // m_supports_modern_sql - window functions and CTEs, with LATERAL on
    // MySQL, and with sequences and system versioning on MariaDB, as env
    // defines each flavor's (D_ENV_MYSQL_HAS_MODERN_SQL,
    // D_ENV_MARIADB_HAS_MODERN_SQL), for the server connected; false while
    // the connection is not open
    bool m_supports_modern_sql() const noexcept;

    DMysqlConnectConfig m_mysql_config;

private:
    // m_derived - the leaf, for its two hooks
    Derived& m_derived() noexcept;

    // m_prepare_connect - the settings and the options a connect passes,
    // the configuration's refusals first (m_check_connect), then the
    // leaf's settings, the transport's (m_add_transport_settings) and the
    // family's (m_add_family_settings), or a refusal; m_finish_connect - the
    // set-up on a connection made, which the object then takes;
    // m_refuse_connect - the connection failure for a connect that failed,
    // in the client's words where it gave some
    DResult<struct dj_mariadb_options> m_prepare_connect(
        internal::mariadb_settings& _settings
    );

    DResult<void> m_check_connect(
        unsigned long _flags
    ) const;

    DResult<void> m_add_transport_settings(
        internal::mariadb_settings& _settings
    ) const;

    void m_add_family_settings(
        internal::mariadb_settings& _settings,
        unsigned long               _flags
    ) const;

    DResult<void> m_finish_connect(
        face::DMariadb& _opened
    );

    DFailure m_refuse_connect(
        const face::DText& _reason,
        int                _result
    ) const;

    face::DMariadb                            m_db;
    face::DMariadb                            m_opening;
    std::vector<std::pair<int, const void*>>  m_native_options;
};


//==============================================================================
// 4.  MYSQL-FAMILY CONNECTION DEFINITIONS
//==============================================================================
// DMysqlCommonConnection's members, which each leaf's source instantiates
// explicitly for its leaf, and its header declares that instantiation
// extern.

// 4.1    Helpers
//------------------------------------------------------------------------------
NS_INTERNAL

    // 4.1.1
    // mysql_isolation_to_layer
    // mysql_isolation_from_layer
    //   function: DIsolationLevel and the layer's levels, both ways; the
    // default level is the layer's default, repeatable read.
    inline enum dj_mariadb_isolation
    mysql_isolation_to_layer(
        DIsolationLevel _level
    ) noexcept
    {
        // the four the standard names
        switch (_level)
        {
            case DIsolationLevel::read_uncommitted:
                return D_MARIADB_ISOLATION_READ_UNCOMMITTED;

            case DIsolationLevel::read_committed:
                return D_MARIADB_ISOLATION_READ_COMMITTED;

            case DIsolationLevel::serializable:
                return D_MARIADB_ISOLATION_SERIALIZABLE;

            case DIsolationLevel::repeatable_read:
            case DIsolationLevel::default_level:
            default:
                return D_MARIADB_ISOLATION_REPEATABLE_READ;
        }
    }

    inline DIsolationLevel
    mysql_isolation_from_layer(
        enum dj_mariadb_isolation _level
    ) noexcept
    {
        // the four the servers have
        switch (_level)
        {
            case D_MARIADB_ISOLATION_READ_UNCOMMITTED:
                return DIsolationLevel::read_uncommitted;

            case D_MARIADB_ISOLATION_READ_COMMITTED:
                return DIsolationLevel::read_committed;

            case D_MARIADB_ISOLATION_SERIALIZABLE:
                return DIsolationLevel::serializable;

            case D_MARIADB_ISOLATION_REPEATABLE_READ:
            default:
                return DIsolationLevel::repeatable_read;
        }
    }

    // 4.1.2
    // mysql_seconds
    //   function: a timeout in whole seconds, rounded up, as the client
    // takes one.
    inline
    unsigned long
    mysql_seconds(
        std::chrono::milliseconds _timeout
    ) noexcept
    {
        return static_cast<unsigned long>((_timeout.count() + 999) / 1000);
    }

    // 4.1.3
    // mysql_or_null
    //   function: a string the client reads as a C string, NULL for empty,
    // which it reads as its default.
    inline
    const char*
    mysql_or_null(
        const std::string& _text
    ) noexcept
    {
        return (_text.empty()) ? nullptr
                               : _text.c_str();
    }

NS_END  // internal

// 4.2    Members
//------------------------------------------------------------------------------
// construction
template<typename      Derived,
         DDatabaseType DbType>
DMysqlCommonConnection<Derived, DbType>::DMysqlCommonConnection()
    : base_type(),
      m_mysql_config(),
      m_db(),
      m_opening(),
      m_native_options()
{
    m_mysql_config.m_base = this->m_config;
}

template<typename      Derived,
         DDatabaseType DbType>
DMysqlCommonConnection<Derived, DbType>::DMysqlCommonConnection(
    const DConnectionConfig& _config
)
    : base_type(_config),
      m_mysql_config(_config),
      m_db(),
      m_opening(),
      m_native_options()
{
    m_mysql_config.m_base = this->m_config;
}

template<typename      Derived,
         DDatabaseType DbType>
DMysqlCommonConnection<Derived, DbType>::DMysqlCommonConnection(
    const DMysqlConnectConfig& _config
)
    : base_type(_config.m_base),
      m_mysql_config(_config),
      m_db(),
      m_opening(),
      m_native_options()
{
    m_mysql_config.m_base = this->m_config;
}

/*
DMysqlCommonConnection::~DMysqlCommonConnection
  This class holds the face, so it closes the session: by the time the base's
destructor runs, the face is gone, and the leaf's is gone already, so no
hook is called.
*/
template<typename      Derived,
         DDatabaseType DbType>
DMysqlCommonConnection<Derived, DbType>::
~DMysqlCommonConnection()
{
    this->close_session_noexcept();
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::set_charset(
    const std::string& _charset
)
{
    DResult<void> set = this->run_guarded(
        [this, &_charset]() -> DResult<void>
        {
            DResult<void> clean = db::internal::refuse_nul(_charset,
                                                           "set_charset",
                                                           "the name");

            // a name the client reads whole
            if (!clean)
            {
                return clean;
            }

            return m_check(m_db.set_charset(_charset),
                           DFailureKind::query,
                           "set_charset");
        });

    // the character set, as the session now has it
    if (set)
    {
        m_mysql_config.m_default_charset = _charset;
        this->m_config.m_charset         = _charset;
    }

    return set;
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<std::string>
DMysqlCommonConnection<Derived, DbType>::get_charset() const
{
    return this->ask_guarded(
               [this]() -> DResult<std::string>
               {
                   std::string charset;
                   DResult<void> read = m_check(m_db.get_charset(charset),
                                                DFailureKind::query,
                                                "get_charset");

                   // the answer, once the client gave it
                   if (!read)
                   {
                       return db::internal::fail(std::move(read.error()));
                   }

                   return charset;
               });
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<int>
DMysqlCommonConnection<Derived, DbType>::next_result()
{
    DResult<void> ready = this->ensure_connected();

    // an open connection, which has no result left
    if (!ready)
    {
        return db::internal::fail(std::move(ready.error()));
    }

    return -1;
}

template<typename      Derived,
         DDatabaseType DbType>
bool
DMysqlCommonConnection<Derived, DbType>::more_results() const
{
    return false;
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::execute_script(
    const std::string& _sql
)
{
    return this->run_guarded(
        [this, &_sql]() -> DResult<void>
        {
            DResult<void> clean = db::internal::refuse_nul(_sql,
                                                           "execute_script",
                                                           "the SQL");

            // SQL the client reads whole
            if (!clean)
            {
                return clean;
            }

            return m_check(m_db.exec_script(_sql),
                           DFailureKind::query,
                           "execute_script");
        });
}

/*
DMysqlCommonConnection::escape_string
  The client quotes a literal whole; the quotes it adds are taken off, so
that the text goes between a caller's own.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<std::string>
DMysqlCommonConnection<Derived, DbType>::escape_string(
    const std::string& _input
) const
{
    // the layer takes a C string, which a NUL would end
    if (_input.find('\0') != std::string::npos)
    {
        return db::internal::fail(DFailureKind::query,
                                  D_DB_INVALID_ARGUMENT,
                                  std::string(traits_type::display_name) +
                                  " escape_string: the text holds a NUL "
                                  "character");
    }

    return this->ask_guarded(
               [this, &_input]() -> DResult<std::string>
               {
                   face::DText quoted;

                   m_db.quote_literal(_input,
                                      quoted);

                   const std::size_t length = (quoted.is_null())
                                                  ? 0u
                                                  : std::strlen(quoted.c_str());

                   // the client refused, for memory or for the text
                   if (length < 2u)
                   {
                       return db::internal::fail(
                                  DMariadbLayer::fail(m_db.handle(),
                                                      DFailureKind::query,
                                                      "escape_string",
                                                      D_DB_INVALID_ARGUMENT));
                   }

                   // the literal without its quotes
                   return std::string(quoted.c_str() + 1,
                                      length - 2u);
               });
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::use_database(
    const std::string& _database
)
{
    DResult<void> used = this->run_guarded(
        [this, &_database]() -> DResult<void>
        {
            DResult<void> clean = db::internal::refuse_nul(_database,
                                                           "use_database",
                                                           "the name");

            // a name the client reads whole
            if (!clean)
            {
                return clean;
            }

            return m_check(m_db.use_database(_database),
                           DFailureKind::query,
                           "use_database");
        });

    // the database, as the session now has it
    if (used)
    {
        this->m_config.m_database = _database;
    }

    return used;
}

/*
DMysqlCommonConnection::change_user
  MySQL closes the connection when it refuses the new user, MariaDB does not;
a ping after a refusal tells which happened, so that a closed connection is
reported as lost rather than left looking open. The refusal is described
before the ping, whose success would leave the client no words for it.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::change_user(
    const std::string& _user,
    const std::string& _password,
    const std::string& _database
)
{
    DResult<void> changed = this->run_guarded(
        [this, &_user, &_password, &_database]() -> DResult<void>
        {
            DResult<void> clean = db::internal::refuse_nul(_user,
                                                           "change_user",
                                                           "the user");

            // a user, a password and a database the client reads whole
            if (clean)
            {
                clean = db::internal::refuse_nul(_password,
                                                 "change_user",
                                                 "the password");
            }

            if (clean)
            {
                clean = db::internal::refuse_nul(_database,
                                                 "change_user",
                                                 "the database");
            }

            if (!clean)
            {
                return clean;
            }

            const int result =
                m_db.change_user(_user,
                                 _password,
                                 internal::mysql_or_null(_database));

            // a refusal, which closed the connection when the ping fails
            if (result != 0)
            {
                std::string message = DMariadbLayer::describe(m_db.handle(),
                                                              "change_user",
                                                              result);

                return db::internal::fail(DMariadbLayer::fail_as(
                    (m_db.ping() != 0) ? DFailureKind::connection
                                       : DFailureKind::query,
                    std::move(message),
                    result));
            }

            return DResult<void>();
        });

    // the user, as the session now has it
    if (!changed)
    {
        return changed;
    }

    this->m_config.m_username = _user;
    this->m_config.m_password = _password;

    // a database named, or none
    if (!_database.empty())
    {
        this->m_config.m_database = _database;
    }

    return DResult<void>();
}

/*
DMysqlCommonConnection::reset_connection
  The reset is checked for first, so that one the server or the client
lacks changes nothing; the statements prepared on the connection are closed
next, while the server still has them, and the layer resets the session and
sets it up as its connect did - the init command, the character set -
after which the leaf's set-up runs, as after a connect.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::reset_connection()
{
    DResult<void> reset = this->run_guarded(
        [this]() -> DResult<void>
        {
            // a server or a client without the reset
            if (!m_db.supports(D_MARIADB_FEATURE_RESET_CONNECTION))
            {
                return m_check(D_DB_UNSUPPORTED,
                               DFailureKind::query,
                               "reset_connection");
            }

            this->close_statements();

            DResult<void> done = m_check(m_db.reset_connection(),
                                         DFailureKind::query,
                                         "reset_connection");

            // the session reset, then set up as after a connect
            if (!done)
            {
                return done;
            }

            return m_derived().on_connected_impl(m_db);
        });

    // a fresh session, as the server now has it
    if (reset)
    {
        this->m_in_transaction = false;
        this->m_auto_commit    = true;
    }

    return reset;
}

/*
DMysqlCommonConnection::get_session_track_info
  Reading the client's record changes nothing a caller can see, and the
face's call is not const, so the face is reached through const_cast, as
ping_impl reaches it. The kinds number as the layer's.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<std::vector<std::string>>
DMysqlCommonConnection<Derived, DbType>::get_session_track_info(
    DMysqlSessionTrack _kind
) const
{
    return this->ask_guarded(
               [this, _kind]() -> DResult<std::vector<std::string>>
               {
                   std::vector<std::string> entries;
                   DResult<void>            read =
                       m_check(const_cast<face::DMariadb&>(m_db).session_track(
                                   static_cast<dj_mariadb_track>(_kind),
                                   entries),
                               DFailureKind::query,
                               "get_session_track_info");

                   // the entries, once the client read them
                   if (!read)
                   {
                       return db::internal::fail(std::move(read.error()));
                   }

                   return entries;
               });
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<std::string>
DMysqlCommonConnection<Derived, DbType>::get_stat() const
{
    return this->ask_guarded(
               [this]() -> DResult<std::string>
               {
                   std::string status;
                   DResult<void> read = m_check(m_db.server_status(status),
                                                DFailureKind::query,
                                                "get_stat");

                   // the answer, once the client gave it
                   if (!read)
                   {
                       return db::internal::fail(std::move(read.error()));
                   }

                   return status;
               });
}

template<typename      Derived,
         DDatabaseType DbType>
unsigned long
DMysqlCommonConnection<Derived, DbType>::get_thread_id() const noexcept
{
    return m_db.connection_id();
}

template<typename      Derived,
         DDatabaseType DbType>
unsigned int
DMysqlCommonConnection<Derived, DbType>::get_warning_count() const noexcept
{
    return m_db.warning_count();
}

template<typename      Derived,
         DDatabaseType DbType>
std::string
DMysqlCommonConnection<Derived, DbType>::get_sqlstate() const
{
    const char* const state = m_db.sqlstate();

    return (state) ? state
                   : "";
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<std::string>
DMysqlCommonConnection<Derived, DbType>::get_engine() const
{
    return this->ask_guarded(
               [this]() -> DResult<std::string>
               {
                   std::string   engine;
                   DResult<void> read =
                       m_check(m_db.get_variable("default_storage_engine",
                                                 engine),
                               DFailureKind::query,
                               "get_engine");

                   // the answer, once the client gave it
                   if (!read)
                   {
                       return db::internal::fail(std::move(read.error()));
                   }

                   return engine;
               });
}

/*
DMysqlCommonConnection::set_engine
  The layer takes a variable's value as SQL, so the name goes as a quoted
literal, which both servers read for an engine, and which nothing in it can
break out of.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::set_engine(
    const std::string& _engine
)
{
    // the layer takes a C string, which a NUL would end
    if (_engine.find('\0') != std::string::npos)
    {
        return db::internal::fail(DFailureKind::query,
                                  D_DB_INVALID_ARGUMENT,
                                  std::string(traits_type::display_name) +
                                  " set_engine: the name holds a NUL "
                                  "character");
    }

    return this->run_guarded(
               [this, &_engine]() -> DResult<void>
               {
                   face::DText quoted;

                   m_db.quote_literal(_engine,
                                      quoted);

                   // the client refused, for memory or for the text
                   if (quoted.is_null())
                   {
                       return m_check(D_DB_INVALID_ARGUMENT,
                                      DFailureKind::query,
                                      "set_engine");
                   }

                   return m_check(m_db.set_variable("default_storage_engine",
                                                    quoted.c_str()),
                                  DFailureKind::query,
                                  "set_engine");
               });
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::set_autocommit(
    bool _enabled
)
{
    return this->set_auto_commit(_enabled);
}

template<typename      Derived,
         DDatabaseType DbType>
void
DMysqlCommonConnection<Derived, DbType>::set_option(
    int         _option,
    const void* _value
)
{
    m_native_options.emplace_back(_option,
                                  _value);

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::get_option(
    int   _option,
    void* _value
) const
{
    return this->ask_guarded([this, _option, _value]() -> DResult<void>
                             {
                                 return m_check(m_db.get_option(_option,
                                                                _value),
                                                DFailureKind::query,
                                                "get_option");
                             });
}

template<typename      Derived,
         DDatabaseType DbType>
DMysqlClientFlag
DMysqlCommonConnection<Derived, DbType>::get_client_flags() const noexcept
{
    return m_mysql_config.m_client_flags;
}

template<typename      Derived,
         DDatabaseType DbType>
void
DMysqlCommonConnection<Derived, DbType>::set_client_flags(
    DMysqlClientFlag _flags
) noexcept
{
    m_mysql_config.m_client_flags = _flags;

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
void
DMysqlCommonConnection<Derived, DbType>::add_client_flag(
    DMysqlClientFlag _flag
) noexcept
{
    m_mysql_config.m_client_flags |= _flag;

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
bool
DMysqlCommonConnection<Derived, DbType>::has_client_flag(
    DMysqlClientFlag _flag
) const noexcept
{
    return (static_cast<unsigned long>(m_mysql_config.m_client_flags & _flag) !=
            0ul);
}

template<typename      Derived,
         DDatabaseType DbType>
void
DMysqlCommonConnection<Derived, DbType>::set_connect_attribute(
    const std::string& _key,
    const std::string& _value
)
{
    m_mysql_config.m_connect_attributes[_key] = _value;

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
const std::map<std::string, std::string>&
DMysqlCommonConnection<Derived, DbType>::get_connect_attributes(
) const noexcept
{
    return m_mysql_config.m_connect_attributes;
}

/*
DMysqlCommonConnection::get_mysql_config
  The generic configuration is the connection's own, which connect(config)
and use_database change; the copy in the family's settings is only what was
set, so it is replaced on the way out.
*/
template<typename      Derived,
         DDatabaseType DbType>
DMysqlConnectConfig
DMysqlCommonConnection<Derived, DbType>::get_mysql_config() const
{
    DMysqlConnectConfig config = m_mysql_config;

    config.m_base = this->m_config;

    return config;
}

template<typename      Derived,
         DDatabaseType DbType>
void
DMysqlCommonConnection<Derived, DbType>::set_mysql_config(
    const DMysqlConnectConfig& _config
)
{
    m_mysql_config = _config;
    this->m_config = _config.m_base;

    // the vendor's port where the configuration names none
    if (this->m_config.m_port == 0u)
    {
        this->m_config.m_port = traits_type::default_port;
    }

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<bool>
DMysqlCommonConnection<Derived, DbType>::has_table(
    const std::string& _table_name
) const
{
    return this->ask_guarded(
               [this, &_table_name]() -> DResult<bool>
               {
                   bool          exists = false;
                   DResult<void> asked  = db::internal::refuse_nul(_table_name,
                                                                   "has_table",
                                                                   "the name");

                   // a name the client reads whole, then the server's answer
                   if (asked)
                   {
                       asked = m_check(m_db.has_table_s(face::DStringArg(),
                                                        _table_name,
                                                        exists),
                                       DFailureKind::query,
                                       "has_table");
                   }

                   if (!asked)
                   {
                       return db::internal::fail(std::move(asked.error()));
                   }

                   return exists;
               });
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<std::vector<std::string>>
DMysqlCommonConnection<Derived, DbType>::list_tables() const
{
    return this->ask_guarded(
               [this]() -> DResult<std::vector<std::string>>
               {
                   std::vector<std::string> names;
                   DResult<void>            read =
                       m_check(m_db.list_tables(face::DStringArg(),
                                                names),
                               DFailureKind::query,
                               "list_tables");

                   // the answer, once the client gave it
                   if (!read)
                   {
                       return db::internal::fail(std::move(read.error()));
                   }

                   return names;
               });
}

template<typename      Derived,
         DDatabaseType DbType>
face::DMariadb&
DMysqlCommonConnection<Derived, DbType>::get_face() noexcept
{
    return m_db;
}

template<typename      Derived,
         DDatabaseType DbType>
const face::DMariadb&
DMysqlCommonConnection<Derived, DbType>::get_face() const noexcept
{
    return m_db;
}

/*
DMysqlCommonConnection::connect_impl
  The leaf's settings go first, so that a TLS mode of its own stands in for
enable_ssl's (m_prepare_connect); the connection opens into a face of its
own - the character set and the init commands applied within the connect
-- the leaf's on_connected_impl runs there, and only then does the object
take it (m_finish_connect), so that a failure at any step leaves the old
state and the new connection closed. A failed
connect is described by the client's own words, which the layer copies
before it closes what failed.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::connect_impl()
{
    internal::mariadb_settings          settings;
    DResult<struct dj_mariadb_options> options = m_prepare_connect(settings);

    // the configuration, which the client takes
    if (!options)
    {
        return db::internal::fail(std::move(options.error()));
    }

    face::DMariadb opened;
    face::DText    reason;
    const int      result = opened.connect_with(&*options,
                                                settings.data(),
                                                settings.size(),
                                                reason);

    // a failure, in the client's words where it gave some
    if (result != 0)
    {
        return db::internal::fail(m_refuse_connect(reason,
                                                   result));
    }

    return m_finish_connect(opened);
}

/*
DMysqlCommonConnection::connect_start_impl
  As connect_impl begins, into the face kept for a connection being made; the
settings are the client's by the time the start returns.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<int>
DMysqlCommonConnection<Derived, DbType>::connect_start_impl(
    dj_db_pending& _pending
)
{
    internal::mariadb_settings          settings;
    DResult<struct dj_mariadb_options> options = m_prepare_connect(settings);

    // the configuration, which the client takes
    if (!options)
    {
        return db::internal::fail(std::move(options.error()));
    }

    face::DText reason;
    const int   result = m_opening.connect_with_start(&*options,
                                                      settings.data(),
                                                      settings.size(),
                                                      _pending,
                                                      reason);

    // under way, made, or failed in the client's words
    if ( (result != 0) &&
         (result != D_DB_WAIT) )
    {
        return db::internal::fail(m_refuse_connect(reason,
                                                   result));
    }

    return result;
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<int>
DMysqlCommonConnection<Derived, DbType>::connect_continue_impl(
    unsigned       _events,
    dj_db_pending& _pending
)
{
    face::DText reason;
    const int   result = m_opening.connect_continue(_events,
                                                    _pending,
                                                    reason);

    // under way, made, or failed in the client's words
    if ( (result != 0) &&
         (result != D_DB_WAIT) )
    {
        return db::internal::fail(m_refuse_connect(reason,
                                                   result));
    }

    return result;
}

/*
DMysqlCommonConnection::connect_finish_impl
  As connect_impl ends; the face kept for the connection being made closes on
every way out - after a set-up that failed it holds the connection made, and
after one that succeeded the old one, already closed - an exception passing
through among them.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::connect_finish_impl()
{
    // closer
    //   struct: closes the face it names as it goes.
    struct closer
    {
        face::DMariadb& m_face;

        ~closer()
        {
            (void)m_face.close();
        }
    };

    const closer closing{ m_opening };

    return m_finish_connect(m_opening);
}

template<typename      Derived,
         DDatabaseType DbType>
void
DMysqlCommonConnection<Derived, DbType>::connect_abandon_impl() noexcept
{
    (void)m_opening.close();

    return;
}

/*
DMysqlCommonConnection::m_prepare_connect
  The family's refusals, then every setting a connect passes on, the leaf's
first; the options point into the configuration. A text a setting would
hold with a NUL in it is refused where it is added (mariadb_settings), and
that refusal checked after the init command, after the leaf's settings, and
at the end.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<struct dj_mariadb_options>
DMysqlCommonConnection<Derived, DbType>::m_prepare_connect(
    internal::mariadb_settings& _settings
)
{
    const DConnectionConfig& config  = this->m_config;
    const unsigned long      handled =
        static_cast<unsigned long>(DMysqlClientFlag::compress        |
                                   DMysqlClientFlag::ssl             |
                                   DMysqlClientFlag::connect_with_db |
                                   DMysqlClientFlag::local_files     |
                                   DMysqlClientFlag::multi_results);
    const unsigned long      flags   =
        static_cast<unsigned long>(m_mysql_config.m_client_flags) & ~handled;
    DResult<void>            added   = m_check_connect(flags);

    // the configuration's init command, ahead of the leaf's, which the
    // configuration's own fields make and which so win
    if ( (added) &&
         (!m_mysql_config.m_init_command.empty()) )
    {
        _settings.add_text(D_MARIADB_SETTING_INIT_COMMAND,
                           m_mysql_config.m_init_command);
    }

    // the leaf's settings, or its refusal, or one of a text it added
    if (added)
    {
        added = _settings.refusal();
    }

    if (added)
    {
        added = m_derived().add_settings_impl(_settings);
    }

    if (added)
    {
        added = _settings.refusal();
    }

    // then the transport's and the family's
    if (added)
    {
        added = m_add_transport_settings(_settings);
    }

    if (added)
    {
        m_add_family_settings(_settings,
                              flags);
        added = _settings.refusal();
    }

    // every text the client reads whole
    if (!added)
    {
        return db::internal::fail(std::move(added.error()));
    }

    return dj_mariadb_options
    {
        internal::mysql_or_null(config.m_host),
        internal::mysql_or_null(config.m_username),
        internal::mysql_or_null(config.m_password),
        internal::mysql_or_null(config.m_database),
        static_cast<unsigned>(config.m_port),
        internal::mysql_or_null(m_mysql_config.m_unix_socket)
    };
}

/*
DMysqlCommonConnection::m_check_connect
  What the family refuses in a configuration, before any setting is made:
several statements a call, a custom option, and a NUL in a setting.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::m_check_connect(
    unsigned long _flags
) const
{
    const DConnectionConfig& config = this->m_config;

    // several statements a call are execute_script's, for that call alone
    if ( (m_mysql_config.m_multi_statements) ||
         ( (_flags &
            static_cast<unsigned long>(DMysqlClientFlag::multi_statements))
           != 0ul ) )
    {
        return db::internal::fail(DFailureKind::connection,
                                  D_DB_UNSUPPORTED,
                                  std::string(traits_type::display_name) +
                                      " connect: multi_statements is not "
                                      "supported; execute_script runs "
                                      "several statements");
    }

    // settings the client has no keyword for; a URI's scheme is none
    for (const std::pair<const std::string, std::string>& option :
         config.m_custom_options)
    {
        if (option.first != "scheme")
        {
            return db::internal::fail(DFailureKind::connection,
                                      D_DB_UNSUPPORTED,
                                      std::string(traits_type::display_name) +
                                          " connect: the custom option '" +
                                          option.first + "' is not "
                                          "supported; set the client's "
                                          "option with set_option");
        }
    }

    DResult<void> clean =
        db::internal::refuse_nul_setting(m_mysql_config.m_unix_socket,
                                         "connect",
                                         "unix_socket");

    // a socket and a character set the client reads whole
    if (clean)
    {
        clean =
            db::internal::refuse_nul_setting(m_mysql_config.m_default_charset,
                                             "connect",
                                             "default_charset");
    }

    return clean;
}

/*
DMysqlCommonConnection::m_add_transport_settings
  The settings of the connection itself the configuration gives: its
timeouts, the largest packet, and TLS, where the leaf named no mode of its
own, with its files.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::m_add_transport_settings(
    internal::mariadb_settings& _settings
) const
{
    const DConnectionConfig& config = this->m_config;

    // the timeouts the configuration gives
    if (config.m_connect_timeout.count() > 0)
    {
        _settings.add_number(D_MARIADB_SETTING_CONNECT_TIMEOUT,
                             internal::mysql_seconds(config.m_connect_timeout));
    }

    if (config.m_read_timeout.count() > 0)
    {
        _settings.add_number(D_MARIADB_SETTING_READ_TIMEOUT,
                             internal::mysql_seconds(config.m_read_timeout));
    }

    if (config.m_write_timeout.count() > 0)
    {
        _settings.add_number(D_MARIADB_SETTING_WRITE_TIMEOUT,
                             internal::mysql_seconds(config.m_write_timeout));
    }

    // the largest packet the client takes, as many bytes as the client's
    // unsigned long holds (max parenthesized, against <windows.h>'s macro);
    // 0 leaves the client's own
    if (config.m_max_packet_size > 0u)
    {
        if (config.m_max_packet_size >
            static_cast<std::size_t>(
                (std::numeric_limits<unsigned long>::max)()))
        {
            return db::internal::fail(DFailureKind::connection,
                                      D_DB_INVALID_ARGUMENT,
                                      std::string(traits_type::display_name) +
                                          " connect: max_packet_size is past "
                                          "what the client takes");
        }

        _settings.add_number(
            D_MARIADB_SETTING_MAX_PACKET,
            static_cast<unsigned long>(config.m_max_packet_size));
    }

    // TLS, where the leaf named no mode of its own, and the files
    if ( (config.m_enable_ssl) &&
         (!_settings.has(D_MARIADB_SETTING_SSL_MODE)) )
    {
        _settings.add_number(
            D_MARIADB_SETTING_SSL_MODE,
            static_cast<unsigned long>((config.m_verify_ssl)
                                           ? D_MARIADB_SSL_VERIFY_IDENTITY
                                           : D_MARIADB_SSL_REQUIRED));
    }

    if (config.m_ssl_key)
    {
        _settings.add_text(D_MARIADB_SETTING_SSL_KEY,
                           *config.m_ssl_key);
    }

    if (config.m_ssl_cert)
    {
        _settings.add_text(D_MARIADB_SETTING_SSL_CERT,
                           *config.m_ssl_cert);
    }

    if (config.m_ssl_ca)
    {
        _settings.add_text(D_MARIADB_SETTING_SSL_CA,
                           *config.m_ssl_ca);
    }

    return DResult<void>();
}

/*
DMysqlCommonConnection::m_add_family_settings
  The family's own settings: compression, LOCAL INFILE, connect attributes,
the client flags left over, a character set other than the layer's, and the
client options set_option gave. A text it adds with a NUL in it is the
settings' refusal, which m_prepare_connect checks.
*/
template<typename      Derived,
         DDatabaseType DbType>
void
DMysqlCommonConnection<Derived, DbType>::m_add_family_settings(
    internal::mariadb_settings& _settings,
    unsigned long               _flags
) const
{
    const DConnectionConfig& config = this->m_config;

    // the family's own settings
    if (m_mysql_config.m_use_compression)
    {
        _settings.add_number(D_MARIADB_SETTING_COMPRESS,
                             1ul);
    }

    if (m_mysql_config.m_use_local_infile)
    {
        _settings.add_number(D_MARIADB_SETTING_LOCAL_INFILE,
                             1ul);
    }

    for (const std::pair<const std::string, std::string>& attribute :
         m_mysql_config.m_connect_attributes)
    {
        _settings.add_attribute(attribute.first,
                                attribute.second);
    }

    if (_flags != 0ul)
    {
        _settings.add_number(D_MARIADB_SETTING_CLIENT_FLAGS,
                             _flags);
    }

    // a character set other than the one the layer asks for: the
    // handshake's, so that nothing follows the connect
    const std::string& charset = (config.m_charset)
                                     ? *config.m_charset
                                     : m_mysql_config.m_default_charset;

    if ( (!charset.empty()) &&
         (charset != D_CFG_MARIADB_CHARSET) )
    {
        _settings.add_text(D_MARIADB_SETTING_CHARSET,
                           charset);
    }

    for (const std::pair<int, const void*>& option : m_native_options)
    {
        _settings.add_native(option.first,
                             option.second);
    }

    return;
}

/*
DMysqlCommonConnection::m_finish_connect
  The leaf's set-up on the new connection, the character set and the init
commands already applied within the connect (m_prepare_connect); then the
object takes it.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::m_finish_connect(
    face::DMariadb& _opened
)
{
    DResult<void> set_up = m_derived().on_connected_impl(_opened);

    // the object takes a connection set up, and only one
    if (set_up)
    {
        m_db.swap(_opened);
    }

    return set_up;
}

template<typename      Derived,
         DDatabaseType DbType>
DFailure
DMysqlCommonConnection<Derived, DbType>::m_refuse_connect(
    const face::DText& _reason,
    int                _result
) const
{
    return DFailure{ DFailureKind::connection,
                     _result,
                     std::string(traits_type::display_name) + " connect: " +
                         ((_reason.is_null())
                              ? d_mariadb_result_message(_result)
                              : _reason.c_str()) +
                         " (" + std::to_string(_result) + ")" };
}

template<typename      Derived,
         DDatabaseType DbType>
void
DMysqlCommonConnection<Derived, DbType>::disconnect_impl() noexcept
{
    (void)m_db.close();

    return;
}

template<typename      Derived,
         DDatabaseType DbType>
bool
DMysqlCommonConnection<Derived, DbType>::is_connected_impl() const noexcept
{
    return m_db.is_open();
}

/*
DMysqlCommonConnection::ping_impl
  A ping is a round trip that changes nothing a caller can see, and the
face's is not const, so the face is reached through const_cast.
*/
template<typename      Derived,
         DDatabaseType DbType>
bool
DMysqlCommonConnection<Derived, DbType>::ping_impl() const noexcept
{
    return (const_cast<face::DMariadb&>(m_db).ping() == 0);
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<face::DRows>
DMysqlCommonConnection<Derived, DbType>::execute_query_impl(
    const std::string& _query
)
{
    face::DRows    found;
    DResult<void>  ran = m_check(m_db.query_rows(found,
                                                 _query),
                                 DFailureKind::query,
                                 "execute_query");

    // the rows, once the query ran
    if (!ran)
    {
        return db::internal::fail(std::move(ran.error()));
    }

    return found;
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<re_std::int64_t>
DMysqlCommonConnection<Derived, DbType>::execute_update_impl(
    const std::string& _query
)
{
    re_std::int64_t changes = 0;
    DResult<void>   ran     = m_check(m_db.exec_changes(changes,
                                                        _query),
                                      DFailureKind::query,
                                      "execute_update");

    // what it changed, once it ran
    if (!ran)
    {
        return db::internal::fail(std::move(ran.error()));
    }

    return changes;
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<face::DMariadbStatement>
DMysqlCommonConnection<Derived, DbType>::prepare_impl(
    const std::string& _query
)
{
    face::DMariadbStatement prepared;
    DResult<void>           done = m_check(m_db.prepare(prepared,
                                                        _query),
                                           DFailureKind::query,
                                           "prepare");

    // the statement, once the server prepared it
    if (!done)
    {
        return db::internal::fail(std::move(done.error()));
    }

    return prepared;
}

template<typename      Derived,
         DDatabaseType DbType>
std::string
DMysqlCommonConnection<Derived, DbType>::get_server_version_impl() const
{
    const char* const version = m_db.server_version();

    return (version) ? version
                     : "";
}

template<typename      Derived,
         DDatabaseType DbType>
re_std::int64_t
DMysqlCommonConnection<Derived, DbType>::get_last_insert_id_impl(
) const noexcept
{
    return static_cast<re_std::int64_t>(m_db.last_insert_id());
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::begin_transaction_impl()
{
    return m_check(
        m_db.begin_transaction(face::DMariadb::default_transaction_mode()),
        DFailureKind::transaction,
        "begin_transaction");
}

/*
DMysqlCommonConnection::begin_transaction_impl (DIsolationLevel)
  SET TRANSACTION ISOLATION LEVEL without SESSION sets the next transaction's
level alone, so the session's own level is untouched; the default level sets
nothing.
*/
template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::begin_transaction_impl(
    DIsolationLevel _isolation
)
{
    // the next transaction's level, where one is asked for
    if (_isolation != DIsolationLevel::default_level)
    {
        DResult<void> set = m_check(m_db.set_next_isolation_level(
            internal::mysql_isolation_to_layer(_isolation)),
                                    DFailureKind::transaction,
                                    "begin_transaction");

        if (!set)
        {
            return set;
        }
    }

    return begin_transaction_impl();
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::commit_impl()
{
    return m_check(m_db.commit(),
                   DFailureKind::transaction,
                   "commit");
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::rollback_impl()
{
    return m_check(m_db.rollback(),
                   DFailureKind::transaction,
                   "rollback");
}

template<typename      Derived,
         DDatabaseType DbType>
bool
DMysqlCommonConnection<Derived, DbType>::in_transaction_impl() const noexcept
{
    return m_db.in_transaction();
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<DIsolationLevel>
DMysqlCommonConnection<Derived, DbType>::get_isolation_level_impl() const
{
    enum dj_mariadb_isolation level = D_MARIADB_ISOLATION_REPEATABLE_READ;
    DResult<void>             read  = m_check(m_db.get_isolation_level(level),
                                              DFailureKind::transaction,
                                              "get_isolation_level");

    // the level, once the server said
    if (!read)
    {
        return db::internal::fail(std::move(read.error()));
    }

    return internal::mysql_isolation_from_layer(level);
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::set_isolation_level_impl(
    DIsolationLevel _level
)
{
    return m_check(
        m_db.set_isolation_level(internal::mysql_isolation_to_layer(_level)),
        DFailureKind::transaction,
        "set_isolation_level");
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::create_savepoint_impl(
    const std::string& _name
)
{
    return m_check(m_db.create_savepoint(_name),
                   DFailureKind::transaction,
                   "create_savepoint");
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::release_savepoint_impl(
    const std::string& _name
)
{
    return m_check(m_db.release_savepoint(_name),
                   DFailureKind::transaction,
                   "release_savepoint");
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::rollback_to_savepoint_impl(
    const std::string& _name
)
{
    return m_check(m_db.rollback_to_savepoint(_name),
                   DFailureKind::transaction,
                   "rollback_to_savepoint");
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::set_auto_commit_impl(
    bool _enabled
)
{
    return m_check(m_db.set_autocommit(_enabled),
                   DFailureKind::transaction,
                   "set_auto_commit");
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<bool>
DMysqlCommonConnection<Derived, DbType>::get_auto_commit_impl() const
{
    bool          enabled = true;
    DResult<void> read    = m_check(m_db.get_autocommit(enabled),
                                    DFailureKind::transaction,
                                    "get_auto_commit");

    // the mode, once the server said
    if (!read)
    {
        return db::internal::fail(std::move(read.error()));
    }

    return enabled;
}

template<typename      Derived,
         DDatabaseType DbType>
struct ::dj_mariadb*
DMysqlCommonConnection<Derived, DbType>::native_handle_impl() const noexcept
{
    return m_db.handle();
}

template<typename      Derived,
         DDatabaseType DbType>
DResult<void>
DMysqlCommonConnection<Derived, DbType>::m_check(
    int          _result,
    DFailureKind _kind,
    const char*  _operation
) const
{
    // only a failure is one
    if (_result != 0)
    {
        return db::internal::fail(DMariadbLayer::fail(m_db.handle(),
                                                      _kind,
                                                      _operation,
                                                      _result));
    }

    return DResult<void>();
}

template<typename      Derived,
         DDatabaseType DbType>
bool
DMysqlCommonConnection<Derived, DbType>::m_supports(
    dj_mariadb_feature _feature
) const noexcept
{
    return ( (this->is_connected()) &&
             (m_db.supports(_feature)) );
}

template<typename      Derived,
         DDatabaseType DbType>
bool
DMysqlCommonConnection<Derived, DbType>::m_supports_modern_sql() const noexcept
{
    // each flavor's set, beside what both have
    const bool own =
        (m_db.server_flavor() == D_MARIADB_FLAVOR_MARIADB)
            ? ( (m_supports(D_MARIADB_FEATURE_SEQUENCES)) &&
                (m_supports(D_MARIADB_FEATURE_SYSTEM_VERSIONING)) )
            : m_supports(D_MARIADB_FEATURE_LATERAL_DERIVED);

    return ( (own)                                             &&
             (m_supports(D_MARIADB_FEATURE_WINDOW_FUNCTIONS))  &&
             (m_supports(D_MARIADB_FEATURE_CTE)) );
}

template<typename      Derived,
         DDatabaseType DbType>
Derived&
DMysqlCommonConnection<Derived, DbType>::m_derived() noexcept
{
    return static_cast<Derived&>(*this);
}


//==============================================================================
// 5.  EXPRESSION DETECTORS
//==============================================================================
// Sections 5 to 9, once mysql_common_traits.hpp and
// mysql_common_concepts.hpp, detect which of the family's members a type
// has, as database.hpp's section 5 does for every connection: as traits
// from C++17 and as concepts under C++20. A detector is the type of one
// member's call, which is_detected tests; some name calls
// DMysqlCommonConnection does not offer, so the traits built on them are
// false for it.

// 5.1    Character set management
//------------------------------------------------------------------------------
// mysql_set_charset_t
//   detector: set_charset(const std::string&) method.
template<typename Type>
using mysql_set_charset_t = decltype(std::declval<Type&>().set_charset(
                                         std::declval<const std::string&>()));

// mysql_get_charset_t
//   detector: get_charset() const method.
template<typename Type>
using mysql_get_charset_t = decltype(std::declval<const Type&>().get_charset());

// 5.2    Multi-result set iteration
//------------------------------------------------------------------------------
// mysql_next_result_t
//   detector: next_result() method.
// wraps mysql_next_result() for iterating over multiple result sets
// from multi-statement queries or stored procedures.
template<typename Type>
using mysql_next_result_t = decltype(std::declval<Type&>().next_result());

// mysql_more_results_t
//   detector: more_results() const method.
// wraps mysql_more_results() to check if additional result sets
// remain.
template<typename Type>
using mysql_more_results_t =
    decltype(std::declval<const Type&>().more_results());

// 5.3    Options API
//------------------------------------------------------------------------------
// mysql_set_option_t
//   detector: set_option(int, const void*) method.
// wraps mysql_options() for setting connection options before
// connecting.
template<typename Type>
using mysql_set_option_t =
    decltype(std::declval<Type&>().set_option(std::declval<int>(),
                                              std::declval<const void*>()));

// mysql_get_option_t
//   detector: get_option(int, void*) const method.
// wraps mysql_get_option() for querying connection option values.
template<typename Type>
using mysql_get_option_t =
    decltype(std::declval<const Type&>().get_option(std::declval<int>(),
                                                    std::declval<void*>()));

// 5.4    Server diagnostics
//------------------------------------------------------------------------------
// mysql_get_stat_t
//   detector: get_stat() const method.
// wraps mysql_stat() for server status string.
template<typename Type>
using mysql_get_stat_t = decltype(std::declval<const Type&>().get_stat());

// mysql_get_thread_id_t
//   detector: get_thread_id() const method.
// wraps mysql_thread_id() for the connection's thread identifier.
template<typename Type>
using mysql_get_thread_id_t =
    decltype(std::declval<const Type&>().get_thread_id());

// mysql_get_warning_count_t
//   detector: get_warning_count() const method.
// wraps mysql_warning_count().
template<typename Type>
using mysql_get_warning_count_t =
    decltype(std::declval<const Type&>().get_warning_count());

// mysql_get_sqlstate_t
//   detector: get_sqlstate() const method.
// wraps mysql_sqlstate() for SQLSTATE error code access.
template<typename Type>
using mysql_get_sqlstate_t =
    decltype(std::declval<const Type&>().get_sqlstate());

// 5.5    Result set mode
//------------------------------------------------------------------------------
// mysql_store_result_t
//   detector: store_result(const std::string&) method: rows read when the
// query runs (mysql_store_result).
template<typename Type>
using mysql_store_result_t = decltype(std::declval<Type&>().store_result(
                                          std::declval<const std::string&>()));

// mysql_use_result_t
//   detector: use_result(const std::string&) method: rows read a page at a
// time (mysql_use_result).
template<typename Type>
using mysql_use_result_t = decltype(std::declval<Type&>().use_result(
                                        std::declval<const std::string&>()));

// 5.6    Auto-commit
//------------------------------------------------------------------------------
// mysql_set_autocommit_t
//   detector: set_autocommit(bool) method.
// wraps mysql_autocommit().
template<typename Type>
using mysql_set_autocommit_t =
    decltype(std::declval<Type&>().set_autocommit(std::declval<bool>()));

// 5.7    Escape and select
//------------------------------------------------------------------------------
// mysql_escape_string_t
//   detector: escape_string(const std::string&) const method.
// wraps mysql_real_escape_string().
template<typename Type>
using mysql_escape_string_t =
    decltype(std::declval<const Type&>().escape_string(
                 std::declval<const std::string&>()));

// mysql_use_database_t
//   detector: use_database(const std::string&) method.
// wraps mysql_select_db() for switching the active database.
template<typename Type>
using mysql_use_database_t = decltype(std::declval<Type&>().use_database(
                                          std::declval<const std::string&>()));

// mysql_change_user_t
//   detector: change_user(const std::string&, const std::string&,
// const std::string&) method. wraps mysql_change_user().
template<typename Type>
using mysql_change_user_t = decltype(std::declval<Type&>().change_user(
                                         std::declval<const std::string&>(),
                                         std::declval<const std::string&>(),
                                         std::declval<const std::string&>()));

// 5.8    Storage engine
//------------------------------------------------------------------------------
// mysql_get_engine_t
//   detector: get_engine() const method.
// returns the default storage engine name.
template<typename Type>
using mysql_get_engine_t = decltype(std::declval<const Type&>().get_engine());

// mysql_set_engine_t
//   detector: set_engine(const std::string&) method.
// sets the session default storage engine.
template<typename Type>
using mysql_set_engine_t = decltype(std::declval<Type&>().set_engine(
                                        std::declval<const std::string&>()));


//==============================================================================
// 6.  TAGGED CAPABILITY TRAITS
//==============================================================================
// Each trait is a type with ::value, true where every detector it names finds
// its member; name_v is the value, where the language has variable templates.

// 6.1    Traits
//------------------------------------------------------------------------------
// 6.1.1
// has_mysql_charset
//   trait: checks if type Type supports character set management
// (set_charset + get_charset).
template<typename Type>
struct has_mysql_charset : djinterp::conjunction<
    is_detected<mysql_set_charset_t, clean_t<Type>>,
    is_detected<mysql_get_charset_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_mysql_charset_v
    //   value: convenience alias for has_mysql_charset<Type>::value.
    template<typename Type>
    constexpr bool has_mysql_charset_v =
        has_mysql_charset<clean_t<Type>>::value;
#endif

// 6.1.2
// has_mysql_multi_result
//   trait: checks if type Type supports multi-result set iteration
// (next_result + more_results).
template<typename Type>
struct has_mysql_multi_result : djinterp::conjunction<
    is_detected<mysql_next_result_t, clean_t<Type>>,
    is_detected<mysql_more_results_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_mysql_multi_result_v
    //   value: convenience alias for has_mysql_multi_result<Type>::value.
    template<typename Type>
    constexpr bool has_mysql_multi_result_v =
        has_mysql_multi_result<clean_t<Type>>::value;
#endif

// 6.1.3
// has_mysql_options
//   trait: checks if type Type supports the MySQL options API
// (set_option + get_option).
template<typename Type>
struct has_mysql_options : djinterp::conjunction<
    is_detected<mysql_set_option_t, clean_t<Type>>,
    is_detected<mysql_get_option_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_mysql_options_v
    //   value: convenience alias for has_mysql_options<Type>::value.
    template<typename Type>
    constexpr bool has_mysql_options_v =
        has_mysql_options<clean_t<Type>>::value;
#endif

// 6.1.4
// has_mysql_diagnostics
//   trait: checks if type Type supports MySQL server diagnostics
// (get_stat + get_thread_id + get_warning_count + get_sqlstate).
template<typename Type>
struct has_mysql_diagnostics : djinterp::conjunction<
    is_detected<mysql_get_stat_t, clean_t<Type>>,
    is_detected<mysql_get_thread_id_t, clean_t<Type>>,
    is_detected<mysql_get_warning_count_t, clean_t<Type>>,
    is_detected<mysql_get_sqlstate_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_mysql_diagnostics_v
    //   value: convenience alias for has_mysql_diagnostics<Type>::value.
    template<typename Type>
    constexpr bool has_mysql_diagnostics_v =
        has_mysql_diagnostics<clean_t<Type>>::value;
#endif

// 6.1.5
// has_mysql_result_modes
//   trait: checks if type Type supports both buffered and streaming
// result set modes (store_result + use_result).
template<typename Type>
struct has_mysql_result_modes : djinterp::conjunction<
    is_detected<mysql_store_result_t, clean_t<Type>>,
    is_detected<mysql_use_result_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_mysql_result_modes_v
    //   value: convenience alias for has_mysql_result_modes<Type>::value.
    template<typename Type>
    constexpr bool has_mysql_result_modes_v =
        has_mysql_result_modes<clean_t<Type>>::value;
#endif

// 6.1.6
// has_mysql_escape
//   trait: checks if type Type supports MySQL string escaping.
template<typename Type>
struct has_mysql_escape : is_detected<mysql_escape_string_t, clean_t<Type>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_mysql_escape_v
    //   value: convenience alias for has_mysql_escape<Type>::value.
    template<typename Type>
    constexpr bool has_mysql_escape_v = has_mysql_escape<clean_t<Type>>::value;
#endif

// 6.1.7
// has_mysql_change_user
//   trait: checks if type Type supports runtime user switching.
template<typename Type>
struct has_mysql_change_user : is_detected<mysql_change_user_t, clean_t<Type>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_mysql_change_user_v
    //   value: convenience alias for has_mysql_change_user<Type>::value.
    template<typename Type>
    constexpr bool has_mysql_change_user_v =
        has_mysql_change_user<clean_t<Type>>::value;
#endif

// 6.1.8
// has_mysql_engine
//   trait: checks if type Type supports storage engine queries
// (get_engine + set_engine).
template<typename Type>
struct has_mysql_engine : djinterp::conjunction<
    is_detected<mysql_get_engine_t, clean_t<Type>>,
    is_detected<mysql_set_engine_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // has_mysql_engine_v
    //   value: convenience alias for has_mysql_engine<Type>::value.
    template<typename Type>
    constexpr bool has_mysql_engine_v = has_mysql_engine<clean_t<Type>>::value;
#endif

// 6.1.9
// is_mysql_connection
//   trait: compound trait verifying type Type implements a MySQL-
// family connection interface (vendor connection + charset +
// multi-result + diagnostics + escape).
template<typename Type>
struct is_mysql_connection : djinterp::conjunction<
    is_vendor_connection<clean_t<Type>>,
    has_mysql_charset<clean_t<Type>>,
    has_mysql_multi_result<clean_t<Type>>,
    has_mysql_diagnostics<clean_t<Type>>,
    has_mysql_escape<clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    // is_mysql_connection_v
    //   value: convenience alias for is_mysql_connection<Type>::value.
    template<typename Type>
    constexpr bool is_mysql_connection_v =
        is_mysql_connection<clean_t<Type>>::value;
#endif


//==============================================================================
// 7.  TAGLESS CAPABILITY TRAITS
//==============================================================================
// The same capabilities as constexpr bool variable templates, for a condition
// that needs no type: one member each, then the sets.

// 7.1    Individual capabilities
//------------------------------------------------------------------------------
// mysql_can_set_charset
//   tagless trait: true if Type has a set_charset() method.
template<typename Type,
         typename = void>
constexpr bool mysql_can_set_charset = false;

template<typename Type>
constexpr bool mysql_can_set_charset<Type,
    std::void_t<mysql_set_charset_t<Type>>> = true;

// mysql_can_get_charset
//   tagless trait: true if Type has a get_charset() method.
template<typename Type,
         typename = void>
constexpr bool mysql_can_get_charset = false;

template<typename Type>
constexpr bool mysql_can_get_charset<Type,
    std::void_t<mysql_get_charset_t<Type>>> = true;

// mysql_can_iterate_results
//   tagless trait: true if Type has next_result() for multi-result
// iteration.
template<typename Type,
         typename = void>
constexpr bool mysql_can_iterate_results = false;

template<typename Type>
constexpr bool mysql_can_iterate_results<Type,
    std::void_t<mysql_next_result_t<Type>>> = true;

// mysql_can_check_more_results
//   tagless trait: true if Type has more_results().
template<typename Type,
         typename = void>
constexpr bool mysql_can_check_more_results = false;

template<typename Type>
constexpr bool mysql_can_check_more_results<Type,
    std::void_t<mysql_more_results_t<Type>>> = true;

// mysql_can_set_option
//   tagless trait: true if Type has set_option().
template<typename Type,
         typename = void>
constexpr bool mysql_can_set_option = false;

template<typename Type>
constexpr bool mysql_can_set_option<Type,
    std::void_t<mysql_set_option_t<Type>>> = true;

// mysql_can_get_stat
//   tagless trait: true if Type has get_stat().
template<typename Type,
         typename = void>
constexpr bool mysql_can_get_stat = false;

template<typename Type>
constexpr bool mysql_can_get_stat<Type,
    std::void_t<mysql_get_stat_t<Type>>> = true;

// mysql_can_get_sqlstate
//   tagless trait: true if Type has get_sqlstate().
template<typename Type,
         typename = void>
constexpr bool mysql_can_get_sqlstate = false;

template<typename Type>
constexpr bool mysql_can_get_sqlstate<Type,
    std::void_t<mysql_get_sqlstate_t<Type>>> = true;

// mysql_can_store_result
//   tagless trait: true if Type has store_result(const std::string&).
template<typename Type,
         typename = void>
constexpr bool mysql_can_store_result = false;

template<typename Type>
constexpr bool mysql_can_store_result<Type,
    std::void_t<mysql_store_result_t<Type>>> = true;

// mysql_can_use_result
//   tagless trait: true if Type has use_result(const std::string&): rows a
// page at a time.
template<typename Type,
         typename = void>
constexpr bool mysql_can_use_result = false;

template<typename Type>
constexpr bool mysql_can_use_result<Type,
    std::void_t<mysql_use_result_t<Type>>> = true;

// mysql_can_escape_string
//   tagless trait: true if Type has escape_string().
template<typename Type,
         typename = void>
constexpr bool mysql_can_escape_string = false;

template<typename Type>
constexpr bool mysql_can_escape_string<Type,
    std::void_t<mysql_escape_string_t<Type>>> = true;

// mysql_can_use_database
//   tagless trait: true if Type has use_database().
template<typename Type,
         typename = void>
constexpr bool mysql_can_use_database = false;

template<typename Type>
constexpr bool mysql_can_use_database<Type,
    std::void_t<mysql_use_database_t<Type>>> = true;

// mysql_can_change_user
//   tagless trait: true if Type has change_user().
template<typename Type,
         typename = void>
constexpr bool mysql_can_change_user = false;

template<typename Type>
constexpr bool mysql_can_change_user<Type,
    std::void_t<mysql_change_user_t<Type>>> = true;

// 7.2    Compound capabilities
//------------------------------------------------------------------------------
// mysql_does_charset
//   tagless trait: true if Type supports full charset management
// (set + get).
template<typename Type>
constexpr bool mysql_does_charset =
    ( mysql_can_set_charset<clean_t<Type>> &&
      mysql_can_get_charset<clean_t<Type>> );

// mysql_does_multi_result
//   tagless trait: true if Type supports multi-result iteration
// (next_result + more_results).
template<typename Type>
constexpr bool mysql_does_multi_result =
    ( mysql_can_iterate_results<clean_t<Type>> &&
      mysql_can_check_more_results<clean_t<Type>> );

// mysql_does_result_modes
//   tagless trait: true if Type supports both buffered and streaming
// result sets.
template<typename Type>
constexpr bool mysql_does_result_modes =
    ( mysql_can_store_result<clean_t<Type>> &&
      mysql_can_use_result<clean_t<Type>> );

// mysql_does_diagnostics
//   tagless trait: true if Type supports server diagnostics
// (stat + sqlstate).
template<typename Type>
constexpr bool mysql_does_diagnostics =
    ( mysql_can_get_stat<clean_t<Type>> &&
      mysql_can_get_sqlstate<clean_t<Type>> );

// mysql_is_full_connection
//   tagless trait: true if Type satisfies the complete MySQL-family
// connection interface (full vendor + charset + multi-result +
// diagnostics + escape).
template<typename Type>
constexpr bool mysql_is_full_connection =
    ( is_full_vendor<clean_t<Type>>           &&
      mysql_does_charset<clean_t<Type>>       &&
      mysql_does_multi_result<clean_t<Type>>  &&
      mysql_does_diagnostics<clean_t<Type>>   &&
      mysql_can_escape_string<clean_t<Type>> );


//==============================================================================
// 8.  SFINAE HELPERS
//==============================================================================

// 8.1    Helpers that enable an overload
//------------------------------------------------------------------------------
// enable_if_mysql_connection
//   type: SFINAE helper for MySQL-family connection constraints.
template<typename Type>
using enable_if_mysql_connection =
    typename std::enable_if<is_mysql_connection<clean_t<Type>>::value>::type;

// enable_if_has_mysql_charset
//   type: SFINAE helper for MySQL charset constraints.
template<typename Type>
using enable_if_has_mysql_charset =
    typename std::enable_if<has_mysql_charset<clean_t<Type>>::value>::type;

// enable_if_has_mysql_multi_result
//   type: SFINAE helper for MySQL multi-result constraints.
template<typename Type>
using enable_if_has_mysql_multi_result =
    typename std::enable_if<has_mysql_multi_result<clean_t<Type>>::value>::type;

// enable_if_has_mysql_diagnostics
//   type: SFINAE helper for MySQL diagnostics constraints.
template<typename Type>
using enable_if_has_mysql_diagnostics =
    typename std::enable_if<has_mysql_diagnostics<clean_t<Type>>::value>::type;


//==============================================================================
// 9.  C++20 CONCEPTS
//==============================================================================
// Each concept forwards to a trait or a tagless capability above. They live
// in db::mysql::concepts (2026.10.21), where a concept may take the name of
// the class it constrains; each former name in db::mysql forwards to its
// concept for one release. They exist where the compiler has concepts; the
// traits serve at C++17 without them, as in functor.hpp and monoid.hpp.

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

namespace concepts
{

// 9.1    Connection concepts
//------------------------------------------------------------------------------
// mysql_family_connection
//   concept: constrains types implementing the MySQL-family connection
// interface.
template<typename Type>
concept mysql_family_connection =
    is_mysql_connection<clean_t<Type>>::value;

// non_mysql_connection
//   concept: constrains types that do not implement the MySQL-family
// connection interface.
template<typename Type>
concept non_mysql_connection =
    !mysql_family_connection<Type>;

// mysql_charset_connection
//   concept: constrains MySQL-family connections supporting character-set
// management.
template<typename Type>
concept mysql_charset_connection =
    has_mysql_charset<clean_t<Type>>::value;

// mysql_multi_result_connection
//   concept: constrains MySQL-family connections supporting multi-result
// iteration.
template<typename Type>
concept mysql_multi_result_connection =
    has_mysql_multi_result<clean_t<Type>>::value;

// mysql_diagnostics_connection
//   concept: constrains MySQL-family connections supporting server
// diagnostics.
template<typename Type>
concept mysql_diagnostics_connection =
    has_mysql_diagnostics<clean_t<Type>>::value;

// mysql_result_modes_connection
//   concept: constrains MySQL-family connections supporting both buffered
// and streaming result modes.
template<typename Type>
concept mysql_result_modes_connection =
    has_mysql_result_modes<clean_t<Type>>::value;

// mysql_escape_connection
//   concept: constrains MySQL-family connections supporting SQL string
// escaping.
template<typename Type>
concept mysql_escape_connection =
    has_mysql_escape<clean_t<Type>>::value;

// mysql_options_connection
//   concept: constrains MySQL-family connections supporting the options API.
template<typename Type>
concept mysql_options_connection =
    has_mysql_options<clean_t<Type>>::value;

// mysql_engine_connection
//   concept: constrains MySQL-family connections supporting storage-engine
// queries.
template<typename Type>
concept mysql_engine_connection =
    has_mysql_engine<clean_t<Type>>::value;

// 9.2    Capability concepts
//------------------------------------------------------------------------------
// mysql_use_database_connection
//   concept: constrains types exposing use_database(database).
template<typename Type>
concept mysql_use_database_connection =
    is_detected<mysql_use_database_t, clean_t<Type>>::value;

// mysql_autocommit_connection
//   concept: constrains types exposing set_autocommit(bool).
template<typename Type>
concept mysql_autocommit_connection =
    is_detected<mysql_set_autocommit_t, clean_t<Type>>::value;

// mysql_set_option_connection
//   concept: constrains types exposing set_option(option, value).
template<typename Type>
concept mysql_set_option_connection =
    mysql_can_set_option<clean_t<Type>>;

// mysql_get_option_connection
//   concept: constrains types exposing get_option(option, value).
template<typename Type>
concept mysql_get_option_connection =
    is_detected<mysql_get_option_t, clean_t<Type>>::value;

// mysql_stat_connection
//   concept: constrains types exposing get_stat().
template<typename Type>
concept mysql_stat_connection =
    mysql_can_get_stat<clean_t<Type>>;

// mysql_thread_id_connection
//   concept: constrains types exposing get_thread_id().
template<typename Type>
concept mysql_thread_id_connection =
    is_detected<mysql_get_thread_id_t, clean_t<Type>>::value;

// mysql_warning_count_connection
//   concept: constrains types exposing get_warning_count().
template<typename Type>
concept mysql_warning_count_connection =
    is_detected<mysql_get_warning_count_t, clean_t<Type>>::value;

// mysql_sqlstate_connection
//   concept: constrains types exposing get_sqlstate().
template<typename Type>
concept mysql_sqlstate_connection =
    mysql_can_get_sqlstate<clean_t<Type>>;

// mysql_store_result_connection
//   concept: constrains types exposing store_result(const std::string&).
template<typename Type>
concept mysql_store_result_connection =
    mysql_can_store_result<clean_t<Type>>;

// mysql_use_result_connection
//   concept: constrains types exposing use_result(const std::string&).
template<typename Type>
concept mysql_use_result_connection =
    mysql_can_use_result<clean_t<Type>>;

// mysql_change_user_connection
//   concept: constrains types exposing change_user(user, password,
// database).
template<typename Type>
concept mysql_change_user_connection =
    has_mysql_change_user<clean_t<Type>>::value;

// mysql_set_engine_connection
//   concept: constrains types exposing set_engine(name).
template<typename Type>
concept mysql_set_engine_connection =
    is_detected<mysql_set_engine_t, clean_t<Type>>::value;

// mysql_get_engine_connection
//   concept: constrains types exposing get_engine().
template<typename Type>
concept mysql_get_engine_connection =
    is_detected<mysql_get_engine_t, clean_t<Type>>::value;

// 9.3    Tagless capability concepts
//------------------------------------------------------------------------------
// mysql_charset_manageable
//   concept: constrains types satisfying the tagless charset capability set.
template<typename Type>
concept mysql_charset_manageable =
    mysql_does_charset<clean_t<Type>>;

// mysql_multi_result_iterable
//   concept: constrains types satisfying the tagless multi-result
// capability set.
template<typename Type>
concept mysql_multi_result_iterable =
    mysql_does_multi_result<clean_t<Type>>;

// mysql_result_mode_selectable
//   concept: constrains types satisfying the tagless result-mode capability
// set.
template<typename Type>
concept mysql_result_mode_selectable =
    mysql_does_result_modes<clean_t<Type>>;

// mysql_diagnostic_connection_tagless
//   concept: constrains types satisfying the tagless diagnostics capability
// set.
template<typename Type>
concept mysql_diagnostic_connection_tagless =
    mysql_does_diagnostics<clean_t<Type>>;

// mysql_charset_settable
//   concept: constrains types satisfying the tagless set-charset capability.
template<typename Type>
concept mysql_charset_settable =
    mysql_can_set_charset<clean_t<Type>>;

// mysql_charset_gettable
//   concept: constrains types satisfying the tagless get-charset capability.
template<typename Type>
concept mysql_charset_gettable =
    mysql_can_get_charset<clean_t<Type>>;

// mysql_result_iterable
//   concept: constrains types satisfying the tagless next-result capability.
template<typename Type>
concept mysql_result_iterable =
    mysql_can_iterate_results<clean_t<Type>>;

// mysql_more_results_query
//   concept: constrains types satisfying the tagless more-results capability.
template<typename Type>
concept mysql_more_results_query =
    mysql_can_check_more_results<clean_t<Type>>;

// mysql_string_escapable
//   concept: constrains types satisfying the tagless escape-string
// capability.
template<typename Type>
concept mysql_string_escapable =
    mysql_can_escape_string<clean_t<Type>>;

// mysql_database_selectable
//   concept: constrains types satisfying the tagless select-db capability.
template<typename Type>
concept mysql_database_selectable =
    mysql_can_use_database<clean_t<Type>>;

// mysql_user_switchable
//   concept: constrains types satisfying the tagless change-user capability.
template<typename Type>
concept mysql_user_switchable =
    mysql_can_change_user<clean_t<Type>>;

// mysql_full_connection
//   concept: constrains types satisfying the complete tagless MySQL-family
// connection capability set.
template<typename Type>
concept mysql_full_connection =
    mysql_is_full_connection<clean_t<Type>>;

}  // namespace concepts

// 9.4    Former names
//------------------------------------------------------------------------------
// Mysql_connection
//   concept: concepts::mysql_family_connection, by its former name, for one
// release.
template<typename Type>
concept Mysql_connection =
    concepts::mysql_family_connection<Type>;

// non_mysql_connection
//   concept: concepts::non_mysql_connection, by its former name, for one
// release.
template<typename Type>
concept non_mysql_connection =
    concepts::non_mysql_connection<Type>;

// mysql_charset_connection
//   concept: concepts::mysql_charset_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_charset_connection =
    concepts::mysql_charset_connection<Type>;

// mysql_multi_result_connection
//   concept: concepts::mysql_multi_result_connection, by its former name, for
// one release.
template<typename Type>
concept mysql_multi_result_connection =
    concepts::mysql_multi_result_connection<Type>;

// mysql_diagnostics_connection
//   concept: concepts::mysql_diagnostics_connection, by its former name, for
// one release.
template<typename Type>
concept mysql_diagnostics_connection =
    concepts::mysql_diagnostics_connection<Type>;

// mysql_result_modes_connection
//   concept: concepts::mysql_result_modes_connection, by its former name, for
// one release.
template<typename Type>
concept mysql_result_modes_connection =
    concepts::mysql_result_modes_connection<Type>;

// mysql_escape_connection
//   concept: concepts::mysql_escape_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_escape_connection =
    concepts::mysql_escape_connection<Type>;

// mysql_options_connection
//   concept: concepts::mysql_options_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_options_connection =
    concepts::mysql_options_connection<Type>;

// mysql_engine_connection
//   concept: concepts::mysql_engine_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_engine_connection =
    concepts::mysql_engine_connection<Type>;

// mysql_use_database_connection
//   concept: concepts::mysql_use_database_connection, by its former name, for
// one release.
template<typename Type>
concept mysql_use_database_connection =
    concepts::mysql_use_database_connection<Type>;

// mysql_autocommit_connection
//   concept: concepts::mysql_autocommit_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_autocommit_connection =
    concepts::mysql_autocommit_connection<Type>;

// mysql_set_option_connection
//   concept: concepts::mysql_set_option_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_set_option_connection =
    concepts::mysql_set_option_connection<Type>;

// mysql_get_option_connection
//   concept: concepts::mysql_get_option_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_get_option_connection =
    concepts::mysql_get_option_connection<Type>;

// mysql_stat_connection
//   concept: concepts::mysql_stat_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_stat_connection =
    concepts::mysql_stat_connection<Type>;

// mysql_thread_id_connection
//   concept: concepts::mysql_thread_id_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_thread_id_connection =
    concepts::mysql_thread_id_connection<Type>;

// mysql_warning_count_connection
//   concept: concepts::mysql_warning_count_connection, by its former name, for
// one release.
template<typename Type>
concept mysql_warning_count_connection =
    concepts::mysql_warning_count_connection<Type>;

// mysql_sqlstate_connection
//   concept: concepts::mysql_sqlstate_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_sqlstate_connection =
    concepts::mysql_sqlstate_connection<Type>;

// mysql_store_result_connection
//   concept: concepts::mysql_store_result_connection, by its former name, for
// one release.
template<typename Type>
concept mysql_store_result_connection =
    concepts::mysql_store_result_connection<Type>;

// mysql_use_result_connection
//   concept: concepts::mysql_use_result_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_use_result_connection =
    concepts::mysql_use_result_connection<Type>;

// mysql_change_user_connection
//   concept: concepts::mysql_change_user_connection, by its former name, for
// one release.
template<typename Type>
concept mysql_change_user_connection =
    concepts::mysql_change_user_connection<Type>;

// mysql_set_engine_connection
//   concept: concepts::mysql_set_engine_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_set_engine_connection =
    concepts::mysql_set_engine_connection<Type>;

// mysql_get_engine_connection
//   concept: concepts::mysql_get_engine_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_get_engine_connection =
    concepts::mysql_get_engine_connection<Type>;

// mysql_charset_manageable
//   concept: concepts::mysql_charset_manageable, by its former name, for one
// release.
template<typename Type>
concept mysql_charset_manageable =
    concepts::mysql_charset_manageable<Type>;

// mysql_multi_result_iterable
//   concept: concepts::mysql_multi_result_iterable, by its former name, for one
// release.
template<typename Type>
concept mysql_multi_result_iterable =
    concepts::mysql_multi_result_iterable<Type>;

// mysql_result_mode_selectable
//   concept: concepts::mysql_result_mode_selectable, by its former name, for
// one release.
template<typename Type>
concept mysql_result_mode_selectable =
    concepts::mysql_result_mode_selectable<Type>;

// mysql_diagnostic_connection_tagless
//   concept: concepts::mysql_diagnostic_connection_tagless, by its former name,
// for one release.
template<typename Type>
concept mysql_diagnostic_connection_tagless =
    concepts::mysql_diagnostic_connection_tagless<Type>;

// mysql_charset_settable
//   concept: concepts::mysql_charset_settable, by its former name, for one
// release.
template<typename Type>
concept mysql_charset_settable =
    concepts::mysql_charset_settable<Type>;

// mysql_charset_gettable
//   concept: concepts::mysql_charset_gettable, by its former name, for one
// release.
template<typename Type>
concept mysql_charset_gettable =
    concepts::mysql_charset_gettable<Type>;

// mysql_result_iterable
//   concept: concepts::mysql_result_iterable, by its former name, for one
// release.
template<typename Type>
concept mysql_result_iterable =
    concepts::mysql_result_iterable<Type>;

// mysql_more_results_query
//   concept: concepts::mysql_more_results_query, by its former name, for one
// release.
template<typename Type>
concept mysql_more_results_query =
    concepts::mysql_more_results_query<Type>;

// mysql_string_escapable
//   concept: concepts::mysql_string_escapable, by its former name, for one
// release.
template<typename Type>
concept mysql_string_escapable =
    concepts::mysql_string_escapable<Type>;

// mysql_database_selectable
//   concept: concepts::mysql_database_selectable, by its former name, for one
// release.
template<typename Type>
concept mysql_database_selectable =
    concepts::mysql_database_selectable<Type>;

// mysql_user_switchable
//   concept: concepts::mysql_user_switchable, by its former name, for one
// release.
template<typename Type>
concept mysql_user_switchable =
    concepts::mysql_user_switchable<Type>;

// mysql_full_connection
//   concept: concepts::mysql_full_connection, by its former name, for one
// release.
template<typename Type>
concept mysql_full_connection =
    concepts::mysql_full_connection<Type>;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // mysql
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_MYSQL_COMMON_HPP
