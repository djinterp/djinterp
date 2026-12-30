/*******************************************************************************
* djinterp [db]                                                     postgres.cpp
*
* Definitions for postgres.hpp: DPgConnection's hooks and members, and the
* PostgreSQL layer's failures, over the layer's face.
*   Every operation is one call of the face, whose result decides: 0
* succeeds, anything else is a failure, described by DPostgresLayer::fail,
* with the result - the SQLSTATE packed, or a negative D_DB_* - as its code,
* and the server's or libpq's own message where the connection holds one
* about the failure. Connecting connects a face of its own, with libpq's
* keywords for the configuration and the connection string after them, and
* sets the session's search path and statement timeout there, so that a
* connection is either open with all of it applied or not open at all.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/db/cpp/postgres/postgres.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/cpp/postgres/postgres.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <chrono>    // std::chrono::ceil, std::chrono::seconds
#include <cstddef>   // std::size_t
#include <deque>     // std::deque
#include <map>       // std::map
#include <memory>    // std::unique_ptr, std::make_unique
#include <optional>  // std::optional, std::nullopt
#include <string>    // std::string, std::to_string
#include <utility>   // std::pair, std::move
#include <vector>    // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/postgres/postgres.h"  // the layer
#include "../../../../../../inc/djinterp/modules/db/cpp/db_failure.hpp"  // DFailure, DResult
#include "../../../../../../inc/djinterp/modules/db/cpp/database_statement.hpp"  // DFailureKind, DBufferedResultSet, DPreparedStatement
// re_std
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_DB
NS_POSTGRES


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

namespace
{

// connect_keywords
//   class: the keyword and value arrays d_postgres_connect_with takes, with
// the text they point to kept alive beside them, in a std::deque whose
// elements never move, and the first keyword or value refused, which a
// connect checks before it begins. Not copyable.
class connect_keywords
{
public:
    connect_keywords() = default;

    connect_keywords(
        const connect_keywords& _other
    ) = delete;

    connect_keywords& operator=(
        const connect_keywords& _other
    ) = delete;

    /**
     * @brief Adds a keyword and its value, unless the value is empty, which
     *        leaves the keyword to libpq.
     *
     * @param[in] _keyword  the keyword.
     * @param[in] _value    its value.
     * @post A keyword or a value that holds a NUL is not added, and the
     *       first such is the keywords' refusal; std::bad_alloc, where
     *       exceptions are on, when memory runs out.
     */
    void add(
        const std::string& _keyword,
        const std::string& _value
    )
    {
        // a value of none is libpq's to choose
        if (_value.empty())
        {
            return;
        }

        DResult<void> clean = internal::refuse_nul_setting(_keyword,
                                                           "PostgreSQL connect",
                                                           "a keyword");

        // a keyword and a value libpq reads whole, or the refusal
        if (clean)
        {
            clean = internal::refuse_nul_setting(_value,
                                                 "PostgreSQL connect",
                                                 _keyword.c_str());
        }

        if (!clean)
        {
            // the first refused, which stands
            if (!m_refusal)
            {
                m_refusal = std::move(clean.error());
            }

            return;
        }

        m_texts.push_back(_keyword);
        m_keywords.push_back(m_texts.back().c_str());
        m_texts.push_back(_value);
        m_values.push_back(m_texts.back().c_str());

        return;
    }

    // keywords
    //   method: the keywords, for libpq.
    const char* const* keywords() const noexcept
    {
        return m_keywords.data();
    }

    // values
    //   method: the values, each at its keyword's place, for libpq.
    const char* const* values() const noexcept
    {
        return m_values.data();
    }

    // size
    //   method: how many keywords there are.
    std::size_t size() const noexcept
    {
        return m_keywords.size();
    }

    // refusal
    //   method: the first keyword or value refused, a connection failure,
    // D_DB_INVALID_ARGUMENT; nothing while none is.
    DResult<void> refusal() const
    {
        // the first refused, which stands
        if (m_refusal)
        {
            return internal::fail(*m_refusal);
        }

        return DResult<void>();
    }

private:
    std::deque<std::string>  m_texts;
    std::vector<const char*> m_keywords;
    std::vector<const char*> m_values;
    std::optional<DFailure>  m_refusal;
};

/**
 * @brief libpq's sslmode for a configured mode.
 *
 * @param[in] _mode  the mode.
 * @return its name, as libpq takes it.
 */
const char*
ssl_mode_name(
    DPgSslMode _mode
) noexcept
{
    // the six libpq knows
    switch (_mode)
    {
        case DPgSslMode::disable:
            return "disable";

        case DPgSslMode::allow:
            return "allow";

        case DPgSslMode::require:
            return "require";

        case DPgSslMode::verify_ca:
            return "verify-ca";

        case DPgSslMode::verify_full:
            return "verify-full";

        case DPgSslMode::prefer:
        default:
            return "prefer";
    }
}

/**
 * @brief The layer's transaction mode for an isolation level.
 *
 * @param[in] _level  the level.
 * @return the mode that begins a transaction at it; READ COMMITTED for
 *         read_uncommitted, as PostgreSQL runs it.
 */
enum dj_postgres_transaction_mode
transaction_mode(
    DIsolationLevel _level
) noexcept
{
    // the three PostgreSQL runs, and the session's own
    switch (_level)
    {
        case DIsolationLevel::read_uncommitted:
        case DIsolationLevel::read_committed:
            return D_POSTGRES_TRANSACTION_READ_COMMITTED;

        case DIsolationLevel::repeatable_read:
            return D_POSTGRES_TRANSACTION_REPEATABLE_READ;

        case DIsolationLevel::serializable:
            return D_POSTGRES_TRANSACTION_SERIALIZABLE;

        case DIsolationLevel::default_level:
        default:
            return D_POSTGRES_TRANSACTION_DEFAULT;
    }
}

/**
 * @brief The layer's isolation level for core/db's.
 *
 * @param[in] _level  the level; not default_level.
 * @return the layer's.
 */
enum dj_postgres_isolation
layer_isolation(
    DIsolationLevel _level
) noexcept
{
    // the four the standard names
    switch (_level)
    {
        case DIsolationLevel::read_uncommitted:
            return D_POSTGRES_ISOLATION_READ_UNCOMMITTED;

        case DIsolationLevel::repeatable_read:
            return D_POSTGRES_ISOLATION_REPEATABLE_READ;

        case DIsolationLevel::serializable:
            return D_POSTGRES_ISOLATION_SERIALIZABLE;

        case DIsolationLevel::read_committed:
        case DIsolationLevel::default_level:
        default:
            return D_POSTGRES_ISOLATION_READ_COMMITTED;
    }
}

/**
 * @brief core/db's isolation level for the layer's.
 *
 * @param[in] _level  the layer's.
 * @return core/db's.
 */
DIsolationLevel
core_isolation(
    enum dj_postgres_isolation _level
) noexcept
{
    // the four, one for one
    switch (_level)
    {
        case D_POSTGRES_ISOLATION_READ_UNCOMMITTED:
            return DIsolationLevel::read_uncommitted;

        case D_POSTGRES_ISOLATION_REPEATABLE_READ:
            return DIsolationLevel::repeatable_read;

        case D_POSTGRES_ISOLATION_SERIALIZABLE:
            return DIsolationLevel::serializable;

        case D_POSTGRES_ISOLATION_READ_COMMITTED:
        default:
            return DIsolationLevel::read_committed;
    }
}

/**
 * @brief A message of libpq's or the server's, cut at its first line, with
 *        the severity the server writes before it ("ERROR:  ") left out.
 *
 * @param[in]  _message  the message.
 * @param[out] _rest     receives the lines after the first, with no
 *                       newline at either end; "" for none.
 * @return the first line.
 */
std::string
first_line(
    const std::string& _message,
    std::string&       _rest
)
{
    std::string::size_type end = _message.size();

    // no newline at the end
    while ( (end > 0u) &&
            ( (_message[end - 1u] == '\n') ||
              (_message[end - 1u] == '\r') ) )
    {
        --end;
    }

    const std::string            text     = _message.substr(0u,
                                                            end);
    const std::string::size_type break_at = text.find('\n');
    std::string                  line     = text.substr(0u,
                                                        break_at);

    _rest = (break_at == std::string::npos) ? std::string()
                                            : text.substr(break_at + 1u);

    // the severity: one word, a colon and two spaces, as the server writes
    const std::string::size_type label = line.find(":  ");

    if ( (label != std::string::npos)  &&
         (label > 0u)                  &&
         (label <= 16u)                &&
         (line.find(' ') > label) )
    {
        line.erase(0u,
                   label + 3u);
    }

    return line;
}

/**
 * @brief The last line of a message that does not continue the one before
 *        it, as an indented line does.
 *
 * @param[in] _message  the message.
 * @return the line; "" for an empty message.
 */
std::string
last_line(
    const std::string& _message
)
{
    std::string::size_type end = _message.size();

    // no newline at the end
    while ( (end > 0u) &&
            ( (_message[end - 1u] == '\n') ||
              (_message[end - 1u] == '\r') ) )
    {
        --end;
    }

    // back to the start of a line that is not indented
    std::string::size_type start = _message.rfind('\n',
                                                  (end > 0u) ? end - 1u
                                                             : 0u);

    while (start != std::string::npos)
    {
        const char first = _message[start + 1u];

        if ( (first != ' ') &&
             (first != '\t') )
        {
            break;
        }

        start = (start > 0u) ? _message.rfind('\n',
                                              start - 1u)
                             : std::string::npos;
    }

    const std::string::size_type from = (start == std::string::npos)
                                            ? 0u
                                            : start + 1u;

    return _message.substr(from,
                           end - from);
}

/**
 * @brief Splits a list of hosts with their ports, as a URI writes it and
 *        parse_connection_string keeps it, into libpq's host and port
 *        keywords: "a:5432,b,[::1]:5433" is the hosts "a,b,::1" and the
 *        ports "5432,,5433", an empty port libpq's default.
 *
 * @param[in]  _list   the list; split only when it holds a comma.
 * @param[out] _hosts  receives the hosts.
 * @param[out] _ports  receives the ports; "" when no host names one.
 * @return `true` when the list was split.
 */
bool
split_hosts(
    const std::string& _list,
    std::string&       _hosts,
    std::string&       _ports
)
{
    bool        any_port = false;
    std::size_t at       = 0u;

    // a single host is libpq's to read as it is
    if (_list.find(',') == std::string::npos)
    {
        return false;
    }

    _hosts.clear();
    _ports.clear();

    while (at <= _list.size())
    {
        const std::size_t comma = _list.find(',',
                                             at);
        const std::string entry = _list.substr(at,
                                               (comma == std::string::npos)
                                                   ? std::string::npos
                                                   : comma - at);
        std::string       host  = entry;
        std::string       port;

        // an IPv6 address in brackets, or a name or address and a port
        if ( (!entry.empty())   &&
             (entry[0] == '[')  &&
             (entry.find(']') != std::string::npos) )
        {
            const std::size_t close = entry.find(']');

            host = entry.substr(1u,
                                close - 1u);

            if (entry.compare(close + 1u,
                              1u,
                              ":") == 0)
            {
                port = entry.substr(close + 2u);
            }
        }
        else if (entry.rfind(':') != std::string::npos)
        {
            const std::size_t colon = entry.rfind(':');

            host = entry.substr(0u,
                                colon);
            port = entry.substr(colon + 1u);
        }

        any_port = ( (any_port) ||
                     (!port.empty()) );
        _hosts  += ((at == 0u) ? "" : ",") + host;
        _ports  += ((at == 0u) ? "" : ",") + port;

        // the last entry ends the list
        if (comma == std::string::npos)
        {
            break;
        }

        at = comma + 1u;
    }

    if (!any_port)
    {
        _ports.clear();
    }

    return true;
}

/**
 * @brief Describes a failed connect, in libpq's words where it gave some.
 *
 * @param[in] _reason  libpq's reason; may be null.
 * @param[in] _result  the connect's result.
 * @return the description.
 */
std::string
connect_failure(
    const face::DText& _reason,
    int                _result
)
{
    std::string rest;
    std::string said = (_reason.is_null())
                           ? std::string(d_postgres_result_message(_result))
                           : first_line(_reason.str(),
                                        rest);
    std::string message = "PostgreSQL connect: " + said;

    // the SQLSTATE the layer gave, or db_common.h's number
    if (_result > 0)
    {
        message += " (SQLSTATE " + face::DPostgres::result_sqlstate(_result) +
                   ")";
    }
    else
    {
        message += " (" + std::to_string(_result) + ")";
    }

    // the lines after the first, a hint among them
    if (!rest.empty())
    {
        message += "\n" + rest;
    }

    return message;
}

/*
fill_keywords
  The fields go to libpq as keywords, base's first, then the PostgreSQL
ones, then base.m_custom_options and extra_params, each where it holds a
value; the connection string follows them, and overrides them, in
d_postgres_connect_with.
*/
void
fill_keywords(
    const DPgConnectConfig& _pg_config,
    connect_keywords&       _keywords
)
{
    const DConnectionConfig& config = _pg_config.m_base;

    std::string hosts;
    std::string ports;

    // where - a list of hosts with their ports, as a URI writes one, split
    // into libpq's two lists - and as whom
    if (split_hosts(config.m_host,
                    hosts,
                    ports))
    {
        _keywords.add("host",
                      hosts);
        _keywords.add("port",
                      (!ports.empty())
                          ? ports
                          : ( (config.m_port != 0u)
                                  ? std::to_string(config.m_port)
                                  : std::string() ));
    }
    else
    {
        _keywords.add("host",
                      config.m_host);
        _keywords.add("port",
                      (config.m_port != 0u) ? std::to_string(config.m_port)
                                          : std::string());
    }

    _keywords.add("user",
                  config.m_username);
    _keywords.add("password",
                  config.m_password);
    _keywords.add("dbname",
                  config.m_database);

    // TLS: PostgreSQL's mode where named, else the generic switches
    if (_pg_config.m_ssl_mode != DPgSslMode::prefer)
    {
        _keywords.add("sslmode",
                      ssl_mode_name(_pg_config.m_ssl_mode));
    }
    else if (config.m_enable_ssl)
    {
        _keywords.add("sslmode",
                      (config.m_verify_ssl) ? "verify-full"
                                          : "require");
    }

    _keywords.add("sslcert",
                  config.m_ssl_cert.value_or(std::string()));
    _keywords.add("sslkey",
                  config.m_ssl_key.value_or(std::string()));
    _keywords.add("sslrootcert",
                  config.m_ssl_ca.value_or(std::string()));

    // the connect timeout, in whole seconds, rounded up
    if (_pg_config.m_connect_timeout_seconds > 0)
    {
        _keywords.add("connect_timeout",
                      std::to_string(_pg_config.m_connect_timeout_seconds));
    }
    else if (config.m_connect_timeout.count() > 0)
    {
        _keywords.add("connect_timeout",
                      std::to_string(std::chrono::ceil<std::chrono::seconds>(
                                         config.m_connect_timeout).count()));
    }

    _keywords.add("application_name",
                  _pg_config.m_application_name);
    _keywords.add("client_encoding",
                  (!_pg_config.m_client_encoding.empty())
                       ? _pg_config.m_client_encoding
                       : config.m_charset.value_or(std::string()));
    _keywords.add("options",
                  _pg_config.m_options);

    // any other keyword, by its name; a URI's scheme is no keyword
    for (const std::pair<const std::string, std::string>& option :
         config.m_custom_options)
    {
        if (option.first != "scheme")
        {
            _keywords.add(option.first,
                          option.second);
        }
    }

    for (const std::pair<const std::string, std::string>& option :
         _pg_config.m_extra_params)
    {
        _keywords.add(option.first,
                      option.second);
    }

    return;
}

}  // namespace


//==============================================================================
// 7.  POSTGRESQL CONNECTION
//==============================================================================

/*
DPostgresLayer::describe
  The connection's message is about the latest failure libpq or the server
reported; a result the layer gave on its own (d_postgres_result_is_own)
leaves an older message in place, so for those the result's own description
stands in, and for the same codes from the server, its message. The
server's message comes as several lines - the message, then any DETAIL,
HINT or the statement's position - which the description keeps, the
SQLSTATE after the first. libpq adds its refusal of a call, 08000 ("no COPY
in progress"), to the end of what the message held, which may be an older
failure's, so for 08000 its last line alone is the failure.
*/
std::string
DPostgresLayer::describe(
    handle_type _db,
    const char* _operation,
    int         _result
)
{
    const char* const said = ( (_db) &&
                               (!d_postgres_result_is_own(_db,
                                                          _result)) )
                                 ? d_postgres_error_message(_db)
                                 : nullptr;
    std::string       rest;
    std::string       line;

    // libpq's refusal, last; or the message from its start
    if ( (said) &&
         (said[0] != '\0') )
    {
        line = (_result == D_POSTGRES_SQLSTATE_CONNECTION_EXCEPTION)
                   ? last_line(said)
                   : first_line(said,
                                rest);
    }

    // the result's words where the connection's are not about it
    if (line.empty())
    {
        line = d_postgres_result_message(_result);
        rest.clear();
    }

    std::string message = std::string("PostgreSQL ") + _operation + ": " +
                          line;

    // the SQLSTATE, spelled; or db_common.h's number
    if (_result > 0)
    {
        message += " (SQLSTATE " + face::DPostgres::result_sqlstate(_result) +
                   ")";
    }
    else
    {
        message += " (" + std::to_string(_result) + ")";
    }

    if (!rest.empty())
    {
        message += "\n" + rest;
    }

    return message;
}

/*
DPostgresLayer::fail_as
  A lost connection is the connection's failure, whatever was running.
*/
DFailure
DPostgresLayer::fail_as(
    DFailureKind _kind,
    std::string  _message,
    int          _result
)
{
    // a lost connection is the connection's failure, whatever was running
    return DFailure{ (connection_lost(_result)) ? DFailureKind::connection
                                                : _kind,
                     _result,
                     std::move(_message) };
}

/*
DPostgresLayer::fail
  The words are the connection's (describe).
*/
DFailure
DPostgresLayer::fail(
    handle_type  _db,
    DFailureKind _kind,
    const char*  _operation,
    int          _result
)
{
    return fail_as(_kind,
                   describe(_db,
                            _operation,
                            _result),
                   _result);
}

/*
DPostgresLayer::cancel
  libpq's reason is the only word on a request that failed.
*/
DResult<void>
DPostgresLayer::cancel(
    handle_type _db
)
{
    char*     reason = nullptr;
    const int result = d_postgres_cancel(_db,
                                         &reason);

    // made, or not, and why
    if (result != 0)
    {
        std::string message =
            std::string("PostgreSQL cancel: ") +
            ((reason) ? reason : d_postgres_result_message(result)) + " (" +
            std::to_string(result) + ")";

        d_db_free(reason);

        return internal::fail(DFailureKind::query,
                              result,
                              std::move(message));
    }

    return DResult<void>();
}

NS_END  // postgres

template class DPreparedStatement<postgres::DPostgresLayer>;
template class DStreamingResultSet<postgres::DPostgresLayer>;

NS_POSTGRES

/*
DPgConnection::DPgConnection
  A configuration of defaults, and no connection yet.
*/
DPgConnection::DPgConnection()
    : base_type(DPgConnectConfig().m_base),
      m_pg_config(),
      m_db(),
      m_opening(),
      m_opening_stage(0)
{}

/*
DPgConnection::DPgConnection
  The PostgreSQL configuration is the generic one, and defaults for the rest.
*/
DPgConnection::DPgConnection(
    const DConnectionConfig& _config
)
    : base_type(_config),
      m_pg_config(_config),
      m_db(),
      m_opening(),
      m_opening_stage(0)
{}

/*
DPgConnection::DPgConnection
  The generic configuration is the PostgreSQL one's base.
*/
DPgConnection::DPgConnection(
    const DPgConnectConfig& _config
)
    : base_type(_config.m_base),
      m_pg_config(_config),
      m_db(),
      m_opening(),
      m_opening_stage(0)
{}

/*
DPgConnection::DPgConnection
  The string alone says where: no default port stands in for its own.
*/
DPgConnection::DPgConnection(
    const std::string& _conn_string
)
    : base_type(DPgConnectConfig(_conn_string).m_base),
      m_pg_config(_conn_string),
      m_db(),
      m_opening(),
      m_opening_stage(0)
{
    // the string alone says where: no default port stands in for its own
    this->m_config.m_port = 0;
}

/*
DPgConnection::~DPgConnection
  The statements go first, deallocated on the connection they belong to
while it is open; the face then closes the connection as it goes.
*/
DPgConnection::
~DPgConnection()
{
    this->close_session_noexcept();
}

/*
DPgConnection::send_query
  The face's send_query, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<void>
DPgConnection::send_query(
    const std::string& _query
)
{
    DResult<void> clean = internal::refuse_nul(_query,
                                               "send_query");

    // SQL libpq reads whole
    if (!clean)
    {
        return clean;
    }

    return this->run_guarded([this, &_query]() -> DResult<void>
                             {
                                 return m_check(m_db.send_query(_query),
                                                DFailureKind::query,
                                                "send_query");
                             });
}

/*
DPgConnection::get_result
  The face's next_result, under run_guarded; a failure of it is a query
failure.
*/
DResult<std::unique_ptr<DBufferedResultSet>>
DPgConnection::get_result()
{
    return this->run_guarded(
        [this]() -> DResult<std::unique_ptr<DBufferedResultSet>>
        {
            face::DRows      found;
            re_std::int64_t  changes = 0;
            const int        result  = m_db.next_result(found,
                                                        changes);

            // every result read
            if (result == D_DB_NOT_FOUND)
            {
                return std::unique_ptr<DBufferedResultSet>();
            }

            DResult<void> read = m_check(result,
                                         DFailureKind::query,
                                         "get_result");

            if (!read)
            {
                return internal::fail(std::move(read.error()));
            }

            this->record_changes(changes);

            return std::make_unique<DBufferedResultSet>(std::move(found));
        });
}

/*
DPgConnection::is_busy
  The face's is_busy.
*/
bool
DPgConnection::is_busy() const noexcept
{
    return m_db.is_busy();
}

/*
DPgConnection::set_chunked_rows_mode
  The face's set_chunked_rows, under run_guarded; a failure of it is a query
failure.
*/
DResult<void>
DPgConnection::set_chunked_rows_mode(
    int _chunk_size
)
{
    return this->run_guarded(
               [this, _chunk_size]() -> DResult<void>
               {
                   return m_check(m_db.set_chunked_rows(_chunk_size),
                                  DFailureKind::query,
                                  "set_chunked_rows_mode");
               });
}

/*
DPgConnection::enter_pipeline
  The face's enter_pipeline, under run_guarded; a failure of it is a query
failure.
*/
DResult<void>
DPgConnection::enter_pipeline()
{
    return this->run_guarded([this]() -> DResult<void>
                             {
                                 return m_check(m_db.enter_pipeline(),
                                                DFailureKind::query,
                                                "enter_pipeline");
                             });
}

/*
DPgConnection::exit_pipeline
  The face's exit_pipeline, under run_guarded; a failure of it is a query
failure.
*/
DResult<void>
DPgConnection::exit_pipeline()
{
    return this->run_guarded([this]() -> DResult<void>
                             {
                                 return m_check(m_db.exit_pipeline(),
                                                DFailureKind::query,
                                                "exit_pipeline");
                             });
}

/*
DPgConnection::pipeline_sync
  The face's pipeline_sync, under run_guarded; a failure of it is a query
failure.
*/
DResult<void>
DPgConnection::pipeline_sync()
{
    return this->run_guarded([this]() -> DResult<void>
                             {
                                 return m_check(m_db.pipeline_sync(),
                                                DFailureKind::query,
                                                "pipeline_sync");
                             });
}

/*
DPgConnection::pipeline_flush
  The face's pipeline_flush, under run_guarded; a failure of it is a query
failure.
*/
DResult<void>
DPgConnection::pipeline_flush()
{
    return this->run_guarded([this]() -> DResult<void>
                             {
                                 return m_check(m_db.pipeline_flush(),
                                                DFailureKind::query,
                                                "pipeline_flush");
                             });
}

/*
DPgConnection::get_pipeline_status
  The layer's three states, one for one; a connection not open has none.
*/
DPgPipelineStatus
DPgConnection::get_pipeline_status() const noexcept
{
    // only an open connection can be in the mode
    if (!this->is_connected())
    {
        return DPgPipelineStatus::off;
    }

    switch (m_db.pipeline_status())
    {
        case D_POSTGRES_PIPELINE_ON:
            return DPgPipelineStatus::on;

        case D_POSTGRES_PIPELINE_ABORTED:
            return DPgPipelineStatus::aborted;

        case D_POSTGRES_PIPELINE_OFF:
        default:
            return DPgPipelineStatus::off;
    }
}

/*
DPgConnection::close_prepared
  The face's close_prepared, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<void>
DPgConnection::close_prepared(
    const std::string& _stmt_name
)
{
    DResult<void> clean = internal::refuse_nul(_stmt_name,
                                               "close_prepared",
                                               "the name");

    // text libpq reads whole
    if (!clean)
    {
        return clean;
    }

    return this->run_guarded([this, &_stmt_name]() -> DResult<void>
                             {
                                 return m_check(m_db.close_prepared(_stmt_name),
                                                DFailureKind::query,
                                                "close_prepared");
                             });
}

/*
DPgConnection::lo_import
  The face's lo_import, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<unsigned int>
DPgConnection::lo_import(
    const std::string& _path
)
{
    DResult<void> clean = internal::refuse_nul(_path,
                                               "lo_import",
                                               "the path");

    // a path the C library reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    return this->run_guarded(
               [this, &_path]() -> DResult<unsigned int>
               {
                   unsigned int  oid      = 0u;
                   DResult<void> imported = m_check(m_db.lo_import(_path,
                                                                   oid),
                                                    DFailureKind::query,
                                                    "lo_import");

                   // the object's OID, once it is made
                   if (!imported)
                   {
                       return internal::fail(std::move(imported.error()));
                   }

                   return oid;
               });
}

/*
DPgConnection::lo_export
  The face's lo_export, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<void>
DPgConnection::lo_export(
    unsigned int       _oid,
    const std::string& _path
)
{
    DResult<void> clean = internal::refuse_nul(_path,
                                               "lo_export",
                                               "the path");

    // text libpq reads whole
    if (!clean)
    {
        return clean;
    }

    return this->run_guarded([this, _oid, &_path]() -> DResult<void>
                             {
                                 return m_check(m_db.lo_export(_oid,
                                                               _path),
                                                DFailureKind::query,
                                                "lo_export");
                             });
}

/*
DPgConnection::consume_input
  The face's consume_input, under run_guarded; a failure of it is a connection
failure.
*/
DResult<void>
DPgConnection::consume_input()
{
    return this->run_guarded([this]() -> DResult<void>
                             {
                                 return m_check(m_db.consume_input(),
                                                DFailureKind::connection,
                                                "consume_input");
                             });
}

/*
DPgConnection::exec_params
  Each value goes as the layer's C string; the first text that holds a NUL is
refused.
*/
DResult<DBufferedResultSet>
DPgConnection::exec_params(
    const std::string&              _query,
    const std::vector<std::string>& _params
)
{
    std::vector<const char*> values;
    DResult<void>            clean = internal::refuse_nul(_query,
                                                          "exec_params");

    values.reserve(_params.size());

    // each value as the layer's C string, the first holding a NUL refused
    for (const std::string& param : _params)
    {
        if (!clean)
        {
            break;
        }

        clean = internal::refuse_nul(param,
                                     "exec_params",
                                     "a value");
        values.push_back(param.c_str());
    }

    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    return m_exec_params(_query,
                         values);
}

/*
DPgConnection::exec_params
  Each value goes as the layer's C string, a value that is none as NULL; the
first text that holds a NUL is refused.
*/
DResult<DBufferedResultSet>
DPgConnection::exec_params(
    const std::string&                             _query,
    const std::vector<std::optional<std::string>>& _params
)
{
    std::vector<const char*> values;
    DResult<void>            clean = internal::refuse_nul(_query,
                                                          "exec_params");

    values.reserve(_params.size());

    // each value as the layer's C string, NULL for none, the first holding
    // a NUL refused
    for (const std::optional<std::string>& param : _params)
    {
        if (!clean)
        {
            break;
        }

        if (param)
        {
            clean = internal::refuse_nul(*param,
                                         "exec_params",
                                         "a value");
            values.push_back(param->c_str());
        }
        else
        {
            values.push_back(nullptr);
        }
    }

    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    return m_exec_params(_query,
                         values);
}

/*
DPgConnection::copy_in_start
  The face's copy_in_start, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<void>
DPgConnection::copy_in_start(
    const std::string& _copy_sql
)
{
    DResult<void> clean = internal::refuse_nul(_copy_sql,
                                               "copy_in_start");

    // text libpq reads whole
    if (!clean)
    {
        return clean;
    }

    return this->run_guarded([this, &_copy_sql]() -> DResult<void>
                             {
                                 return m_check(m_db.copy_in_start(_copy_sql),
                                                DFailureKind::query,
                                                "copy_in_start");
                             });
}

/*
DPgConnection::copy_data
  The face's copy_in_data, under run_guarded; a failure of it is a query
failure.
*/
DResult<void>
DPgConnection::copy_data(
    const char* _data,
    std::size_t _length
)
{
    return this->run_guarded([this, _data, _length]() -> DResult<void>
                             {
                                 return m_check(m_db.copy_in_data(_data,
                                                                  _length),
                                                DFailureKind::query,
                                                "copy_data");
                             });
}

/*
DPgConnection::copy_end
  The face's copy_in_end, under run_guarded; a failure of it is a query
failure.
*/
DResult<re_std::int64_t>
DPgConnection::copy_end()
{
    return this->run_guarded(
               [this]() -> DResult<re_std::int64_t>
               {
                   re_std::int64_t changes = 0;
                   DResult<void>   ended   =
                       m_check(m_db.copy_in_end(face::DStringArg(),
                                                changes),
                               DFailureKind::query,
                               "copy_end");

                   // the rows taken, once the server kept them
                   if (!ended)
                   {
                       return internal::fail(std::move(ended.error()));
                   }

                   this->record_changes(changes);

                   return changes;
               });
}

/*
DPgConnection::copy_abort
  The server answers an abandoned COPY with 57014, query_canceled, which is
what was asked for here; anything else is a failure. A reason must reach
libpq, which takes none as the COPY ended well, so an empty one is given
words.
*/
DResult<void>
DPgConnection::copy_abort(
    const std::string& _reason
)
{
    DResult<void> clean = internal::refuse_nul(_reason,
                                               "copy_abort",
                                               "the reason");

    // a reason libpq reads whole
    if (!clean)
    {
        return clean;
    }

    const std::string reason = (_reason.empty()) ? std::string("abandoned")
                                                 : _reason;

    return this->run_guarded(
               [this, &reason]() -> DResult<void>
               {
                   re_std::int64_t changes = 0;
                   const int       result  = m_db.copy_in_end(reason,
                                                              changes);

                   // abandoned, as asked
                   if (result == D_POSTGRES_SQLSTATE('5',
                                                     '7',
                                                     '0',
                                                     '1',
                                                     '4'))
                   {
                       this->record_changes(0);

                       return DResult<void>();
                   }

                   DResult<void> ended = m_check(result,
                                                 DFailureKind::query,
                                                 "copy_abort");

                   if (ended)
                   {
                       this->record_changes(0);
                   }

                   return ended;
               });
}

/*
DPgConnection::listen
  The face's listen, under run_guarded, once no text given holds a NUL, which
would end it short; a failure of it is a query failure.
*/
DResult<void>
DPgConnection::listen(
    const std::string& _channel
)
{
    DResult<void> clean = internal::refuse_nul(_channel,
                                               "listen",
                                               "the channel");

    // text libpq reads whole
    if (!clean)
    {
        return clean;
    }

    return this->run_guarded([this, &_channel]() -> DResult<void>
                             {
                                 return m_check(m_db.listen(_channel),
                                                DFailureKind::query,
                                                "listen");
                             });
}

/*
DPgConnection::unlisten
  The face's unlisten, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<void>
DPgConnection::unlisten(
    const std::string& _channel
)
{
    DResult<void> clean = internal::refuse_nul(_channel,
                                               "unlisten",
                                               "the channel");

    // text libpq reads whole
    if (!clean)
    {
        return clean;
    }

    // an empty channel is no channel: unlisten_all ends every subscription
    if (_channel.empty())
    {
        return internal::fail(DFailureKind::query,
                              D_DB_INVALID_ARGUMENT,
                              "unlisten: the channel is empty");
    }

    return this->run_guarded([this, &_channel]() -> DResult<void>
                             {
                                 return m_check(m_db.unlisten(_channel),
                                                DFailureKind::query,
                                                "unlisten");
                             });
}

/*
DPgConnection::unlisten_all
  The face's unlisten, under run_guarded; a failure of it is a query failure.
*/
DResult<void>
DPgConnection::unlisten_all()
{
    return this->run_guarded(
               [this]() -> DResult<void>
               {
                   return m_check(m_db.unlisten(face::DStringArg()),
                                  DFailureKind::query,
                                  "unlisten_all");
               });
}

/*
DPgConnection::notify
  The face's notify, under run_guarded, once no text given holds a NUL, which
would end it short; a failure of it is a query failure.
*/
DResult<void>
DPgConnection::notify(
    const std::string& _channel,
    const std::string& _payload
)
{
    DResult<void> clean = internal::refuse_nul(_channel,
                                               "notify",
                                               "the channel");

    if (clean)
    {
        clean = internal::refuse_nul(_payload,
                                     "notify",
                                     "the payload");
    }

    // text libpq reads whole
    if (!clean)
    {
        return clean;
    }

    return this->run_guarded([this, &_channel, &_payload]() -> DResult<void>
                             {
                                 return m_check(m_db.notify(_channel,
                                                            _payload),
                                                DFailureKind::query,
                                                "notify");
                             });
}

/*
DPgConnection::get_notification
  The face's next_notification, under run_guarded; a failure of it is a query
failure.
*/
DResult<std::optional<DPgNotification>>
DPgConnection::get_notification()
{
    return this->run_guarded(
               [this]() -> DResult<std::optional<DPgNotification>>
               {
                   DPgNotification arrived{ std::string(), std::string(), 0 };
                   const int       result =
                       m_db.next_notification(arrived.m_channel,
                                              arrived.m_payload,
                                              arrived.m_backend_pid);

                   // nothing has arrived
                   if (result == D_DB_NOT_FOUND)
                   {
                       return std::optional<DPgNotification>();
                   }

                   DResult<void> read = m_check(result,
                                                DFailureKind::query,
                                                "get_notification");

                   if (!read)
                   {
                       return internal::fail(std::move(read.error()));
                   }

                   return std::optional<DPgNotification>(std::move(arrived));
               });
}

/*
DPgConnection::escape_literal
  The face's quote_literal, under ask_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<std::string>
DPgConnection::escape_literal(
    const std::string& _input
) const
{
    DResult<void> clean = internal::refuse_nul(_input,
                                               "escape_literal");

    // text libpq reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    return this->ask_guarded(
        [this, &_input]() -> DResult<std::string>
        {
            face::DText quoted;

            m_db.quote_literal(_input,
                               quoted);

            // libpq refused the text, for the encoding, or for memory
            if (quoted.is_null())
            {
                const char* const said =
                    d_postgres_error_message(m_db.handle());
                std::string       rest;

                return internal::fail(
                    DFailureKind::query,
                    D_DB_INVALID_ARGUMENT,
                    std::string("PostgreSQL escape_literal: ") +
                        ( ( (said) &&
                            (said[0] != '\0') )
                              ? first_line(said,
                                           rest)
                              : std::string("the text cannot be quoted for "
                                            "the connection's encoding")) +
                        " (" + std::to_string(D_DB_INVALID_ARGUMENT) + ")");
            }

            return quoted.str();
        });
}

/*
DPgConnection::escape_identifier
  libpq's own quoting, which needs no connection; a name that holds a NUL is
refused, since libpq reads it as a C string.
*/
DResult<std::string>
DPgConnection::escape_identifier(
    const std::string& _input
) const
{
    face::DText    quoted;
    DResult<void>  clean = internal::refuse_nul(_input,
                                                "escape_identifier",
                                                "the name");

    // a name libpq reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    face::DPostgres::quote_identifier(_input,
                                      quoted);

    // only memory can fail it
    if (quoted.is_null())
    {
        return internal::fail(DPostgresLayer::fail_as(
                                  DFailureKind::query,
                                  "PostgreSQL escape_identifier: out of memory",
                                  D_POSTGRES_SQLSTATE_OUT_OF_MEMORY));
    }

    return quoted.str();
}

/*
DPgConnection::get_backend_pid
  The face's backend_pid.
*/
int
DPgConnection::get_backend_pid() const noexcept
{
    return m_db.backend_pid();
}

/*
DPgConnection::get_transaction_status
  libpq's states, by the letters psql's prompt shows for them, and 'U' for
libpq's PQTRANS_UNKNOWN: no connection, or a lost one.
*/
char
DPgConnection::get_transaction_status() const noexcept
{
    // libpq's five
    switch (m_db.transaction_status())
    {
        case D_POSTGRES_STATE_IDLE:
            return 'I';

        case D_POSTGRES_STATE_ACTIVE:
            return 'A';

        case D_POSTGRES_STATE_IN_TRANSACTION:
            return 'T';

        case D_POSTGRES_STATE_IN_FAILED_TRANSACTION:
            return 'E';

        case D_POSTGRES_STATE_UNKNOWN:
        default:
            return 'U';
    }
}

/*
DPgConnection::get_parameter_status
  A name that holds a NUL is no parameter's, and one the server did not report
reads as empty.
*/
std::string
DPgConnection::get_parameter_status(
    const std::string& _name
) const
{
    // a name with a NUL is no parameter's
    if (_name.find('\0') != std::string::npos)
    {
        return std::string();
    }

    const char* const reported = m_db.parameter_status(_name);

    return (reported) ? std::string(reported)
                      : std::string();
}

/*
DPgConnection::has_table
  The face's has_table_s, under ask_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<bool>
DPgConnection::has_table(
    const std::string& _table_name
) const
{
    DResult<void> clean = internal::refuse_nul(_table_name,
                                               "has_table",
                                               "the name");

    // a name libpq reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    return this->ask_guarded(
        [this, &_table_name]() -> DResult<bool>
        {
            bool          exists = false;
            DResult<void> asked  = m_check(m_db.has_table_s(face::DStringArg(),
                                                            _table_name,
                                                            exists),
                                           DFailureKind::query,
                                           "has_table");

            // the server's answer, once it gave one
            if (!asked)
            {
                return internal::fail(std::move(asked.error()));
            }

            return exists;
        });
}

/*
DPgConnection::list_tables
  The face's list_tables, under ask_guarded; a failure of it is a query
failure.
*/
DResult<std::vector<std::string>>
DPgConnection::list_tables() const
{
    return this->ask_guarded(
               [this]() -> DResult<std::vector<std::string>>
               {
                   std::vector<std::string> names;
                   DResult<void>            listed =
                       m_check(m_db.list_tables(face::DStringArg(),
                                                names),
                               DFailureKind::query,
                               "list_tables");

                   // the names, once the server listed them
                   if (!listed)
                   {
                       return internal::fail(std::move(listed.error()));
                   }

                   return names;
               });
}

/*
DPgConnection::get_pg_config
  base is the connection's generic configuration, which connect(config)
replaces; the copy kept here is only what was last set or connected with.
*/
DPgConnectConfig
DPgConnection::get_pg_config() const
{
    DPgConnectConfig config = m_pg_config;

    config.m_base = this->m_config;

    return config;
}

/*
DPgConnection::set_pg_config
  Kept for the next connection made; the one that is open does not change.
*/
void
DPgConnection::set_pg_config(
    const DPgConnectConfig& _config
)
{
    m_pg_config    = _config;
    this->m_config = _config.m_base;

    return;
}

/*
DPgConnection::get_face
  The face itself, for what it can do and this class does not.
*/
face::DPostgres&
DPgConnection::get_face() noexcept
{
    return m_db;
}

/*
DPgConnection::get_face
  The face itself, for what it can do and this class does not.
*/
const face::DPostgres&
DPgConnection::get_face() const noexcept
{
    return m_db;
}

/*
DPgConnection::connect_impl
  The keywords (fill_keywords) and the connection string open a connection
into a face of its own; the search path and statement timeout are set there
(m_finish_connect), and only then does the object take it, so that a
failure at any step leaves the old state and the new connection closed.
*/
DResult<void>
DPgConnection::connect_impl()
{
    connect_keywords keywords;

    m_pg_config.m_base = this->m_config;
    fill_keywords(m_pg_config,
                  keywords);

    // keywords, and a connection string, libpq reads whole
    DResult<void> clean = keywords.refusal();

    if (clean)
    {
        clean = internal::refuse_nul_setting(m_pg_config.m_connection_string,
                                             "PostgreSQL connect",
                                             "the connection string");
    }

    if (!clean)
    {
        return clean;
    }

    face::DPostgres opened;
    face::DText     reason;
    const int       result =
        opened.connect_with(m_pg_config.m_connection_string,
                            keywords.keywords(),
                            keywords.values(),
                            keywords.size(),
                            reason);

    // a failure, in libpq's words where it gave some
    if (result != 0)
    {
        return internal::fail(DFailureKind::connection,
                              result,
                              connect_failure(reason,
                                              result));
    }

    return m_finish_connect(opened);
}

/*
DPgConnection::connect_start_impl
  As connect_impl begins, into the face kept for a connection being made;
libpq copies the keywords before the start returns. A handshake done at
once goes on to the setup (m_setup_step).
*/
DResult<int>
DPgConnection::connect_start_impl(
    dj_db_pending& _pending
)
{
    connect_keywords keywords;

    m_pg_config.m_base = this->m_config;
    fill_keywords(m_pg_config,
                  keywords);

    // keywords, and a connection string, libpq reads whole
    DResult<void> clean = keywords.refusal();

    if (clean)
    {
        clean = internal::refuse_nul_setting(m_pg_config.m_connection_string,
                                             "PostgreSQL connect",
                                             "the connection string");
    }

    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    face::DText reason;
    const int   result =
        m_opening.connect_with_start(m_pg_config.m_connection_string,
                                     keywords.keywords(),
                                     keywords.values(),
                                     keywords.size(),
                                     _pending,
                                     reason);

    m_opening_stage = 0;

    // under way, or failed in libpq's words
    if ( (result != 0) &&
         (result != D_DB_WAIT) )
    {
        return internal::fail(DFailureKind::connection,
                              result,
                              connect_failure(reason,
                                              result));
    }

    if (result == D_DB_WAIT)
    {
        return result;
    }

    return m_setup_step(0u,
                        _pending);
}

/*
DPgConnection::connect_continue_impl
  The handshake, then the setup (m_setup_step).
*/
DResult<int>
DPgConnection::connect_continue_impl(
    unsigned       _events,
    dj_db_pending& _pending
)
{
    // past the handshake: the setup
    if (m_opening_stage != 0)
    {
        return m_setup_step(_events,
                            _pending);
    }

    face::DText reason;
    const int   result = m_opening.connect_continue(_events,
                                                    _pending,
                                                    reason);

    // under way, made, or failed in libpq's words
    if ( (result != 0) &&
         (result != D_DB_WAIT) )
    {
        return internal::fail(DFailureKind::connection,
                              result,
                              connect_failure(reason,
                                              result));
    }

    if (result == D_DB_WAIT)
    {
        return result;
    }

    return m_setup_step(0u,
                        _pending);
}

/*
DPgConnection::connect_finish_impl
  As connect_impl ends, the setup already made without waiting
(m_setup_step): the object takes the connection.
*/
DResult<void>
DPgConnection::connect_finish_impl()
{
    m_db.swap(m_opening);
    (void)m_opening.close();
    m_opening_stage = 0;

    return DResult<void>();
}

/*
DPgConnection::connect_abandon_impl
  The connection being made is closed, whose status no caller could use here,
and its steps start over.
*/
void
DPgConnection::connect_abandon_impl() noexcept
{
    (void)m_opening.close();
    m_opening_stage = 0;

    return;
}

/*
DPgConnection::m_session_setup
  set_config for each, as set_search_path and set_statement_timeout run it,
in one statement: the search path as m_finish_connect chooses it, quoted as
a literal on the connection made; the timeout in milliseconds.
*/
DResult<std::string>
DPgConnection::m_session_setup(
    face::DPostgres& _opened
) const
{
    const DConnectionConfig& config = this->m_config;
    std::string              setup;

    const std::string search_path =
        (!m_pg_config.m_search_path.empty())
            ? m_pg_config.m_search_path
            : ( (!config.m_schema)
                    ? std::string()
                    : ( (config.m_schema->find(',') != std::string::npos)
                            ? *config.m_schema
                            : face::DPostgres::quote_identifier(
                                  *config.m_schema) ) );

    // the session's search path, where named
    if (!search_path.empty())
    {
        DResult<void> clean = internal::refuse_nul_setting(search_path,
                                                           "PostgreSQL connect",
                                                           "the search path");

        // a search path libpq reads whole
        if (!clean)
        {
            return internal::fail(std::move(clean.error()));
        }

        face::DText quoted;

        _opened.quote_literal(search_path,
                              quoted);

        // libpq quotes on the connection, which may fail
        if (quoted.is_null())
        {
            return internal::fail(
                       DPostgresLayer::fail(_opened.handle(),
                                            DFailureKind::connection,
                                            "set_search_path",
                                            D_POSTGRES_SQLSTATE_OUT_OF_MEMORY));
        }

        setup = "pg_catalog.set_config('search_path', " +
                std::string(quoted.c_str()) + ", false)";
    }

    // and its statement timeout
    if (m_pg_config.m_statement_timeout_ms > 0)
    {
        setup += (setup.empty()) ? "" : ", ";
        setup += "pg_catalog.set_config('statement_timeout', '" +
                 std::to_string(static_cast<unsigned>(
                                    m_pg_config.m_statement_timeout_ms)) +
                 "', false)";
    }

    return (setup.empty()) ? setup
                           : "SELECT " + setup;
}

/*
DPgConnection::m_setup_step
  m_setup_advance's steps, with the connection being made closed and its
steps started over when they fail - a failure returned, or, where
exceptions are on, std::bad_alloc passing through - as m_finish_connect's
would leave it.
*/
DResult<int>
DPgConnection::m_setup_step(
    unsigned       _events,
    dj_db_pending& _pending
)
{
    // closer
    //   struct: closes the connection being made as it goes, unless
    // dismissed.
    struct closer
    {
        face::DPostgres& m_face;
        int&             m_stage;
        bool             m_armed;

        // ~closer
        //   method: closes the connection being made and starts its steps over,
        // unless it was disarmed, so that a failure leaves nothing half made.
        ~closer()
        {
            // a failure leaves nothing half made
            if (m_armed)
            {
                (void)m_face.close();
                m_stage = 0;
            }
        }
    };

    closer       closing{ m_opening, m_opening_stage, true };
    DResult<int> stepped = m_setup_advance(_events,
                                           _pending);

    closing.m_armed = !stepped;

    return stepped;
}

/*
DPgConnection::m_setup_advance
  1, the statement sent; 2, its results read to their end, a read under way
continued and each next one started.
*/
DResult<int>
DPgConnection::m_setup_advance(
    unsigned       _events,
    dj_db_pending& _pending
)
{
    int  result    = 0;
    bool under_way = (m_opening_stage == 2);

    // the handshake just done: the statement, if there is one, sent
    if (m_opening_stage == 0)
    {
        DResult<std::string> setup = m_session_setup(m_opening);

        if (!setup)
        {
            return internal::fail(std::move(setup.error()));
        }

        if (setup->empty())
        {
            m_opening_stage = 3;

            return 0;
        }

        m_opening_stage = 1;
        result          = m_opening.send_query_start(*setup,
                                                     _pending);
    }
    else if (m_opening_stage == 1)
    {
        result = m_opening.send_query_continue(_events,
                                               _pending);
    }

    // sending
    if (m_opening_stage == 1)
    {
        if (result == D_DB_WAIT)
        {
            return result;
        }

        if (result != 0)
        {
            return internal::fail(DPostgresLayer::fail(m_opening.handle(),
                                                       DFailureKind::connection,
                                                       "the session's settings",
                                                       result));
        }

        m_opening_stage = 2;
    }

    // the results, each read, to their end
    for (;; under_way = false)
    {
        face::DRows      rows;
        re_std::int64_t  changes = 0;

        result = (under_way) ? m_opening.next_result_continue(_events,
                                                              _pending,
                                                              rows,
                                                              changes)
                             : m_opening.next_result_start(_pending,
                                                           rows,
                                                           changes);

        if ( (result == D_DB_WAIT) ||
             (result == D_DB_NOT_FOUND) )
        {
            break;
        }

        if (result != 0)
        {
            return internal::fail(DPostgresLayer::fail(m_opening.handle(),
                                                       DFailureKind::connection,
                                                       "the session's settings",
                                                       result));
        }
    }

    if (result == D_DB_WAIT)
    {
        return result;
    }

    m_opening_stage = 3;

    return 0;
}

/*
DPgConnection::m_finish_connect
  The search path: PostgreSQL's own; else base.m_schema, one schema's name,
quoted - or, holding a comma, a list as SQL writes it, as
parse_connection_string reads search_path into it. Then the statement
timeout; then the object takes the connection.
*/
DResult<void>
DPgConnection::m_finish_connect(
    face::DPostgres& _opened
)
{
    const DConnectionConfig& config = this->m_config;

    // the search path: PostgreSQL's own; else base.m_schema, one schema's
    // name, quoted - or, holding a comma, a list as SQL writes it, as
    // parse_connection_string reads search_path into it
    const std::string search_path =
        (!m_pg_config.m_search_path.empty())
            ? m_pg_config.m_search_path
            : ( (!config.m_schema)
                    ? std::string()
                    : ( (config.m_schema->find(',') != std::string::npos)
                            ? *config.m_schema
                            : face::DPostgres::quote_identifier(
                                  *config.m_schema) ) );

    // the session's search path, where named
    if (!search_path.empty())
    {
        DResult<void> clean = internal::refuse_nul_setting(search_path,
                                                           "PostgreSQL connect",
                                                           "the search path");

        // a search path libpq reads whole
        if (!clean)
        {
            return clean;
        }

        const int set = _opened.set_search_path(search_path);

        if (set != 0)
        {
            return internal::fail(DPostgresLayer::fail(_opened.handle(),
                                                       DFailureKind::connection,
                                                       "set_search_path",
                                                       set));
        }
    }

    // and its statement timeout
    if (m_pg_config.m_statement_timeout_ms > 0)
    {
        const int set = _opened.set_statement_timeout(
            static_cast<unsigned>(m_pg_config.m_statement_timeout_ms));

        if (set != 0)
        {
            return internal::fail(DPostgresLayer::fail(_opened.handle(),
                                                       DFailureKind::connection,
                                                       "set_statement_timeout",
                                                       set));
        }
    }

    m_db.swap(_opened);

    return DResult<void>();
}

/*
DPgConnection::disconnect_impl
  The face's close, whose status no caller could use here.
*/
void
DPgConnection::disconnect_impl() noexcept
{
    (void)m_db.close();

    return;
}

/*
DPgConnection::is_connected_impl
  The face's is_open.
*/
bool
DPgConnection::is_connected_impl() const noexcept
{
    return m_db.is_open();
}

/*
DPgConnection::ping_impl
  A ping is a round trip that changes nothing a caller can see, and the
face's is not const, so the face is reached through const_cast. With SQL
sent, or a COPY, still running, a round trip would end it; reading what the
server has sent says as much.
*/
bool
DPgConnection::ping_impl() const noexcept
{
    face::DPostgres& db = const_cast<face::DPostgres&>(m_db);

    // something running, which a round trip would end
    if (db.transaction_status() == D_POSTGRES_STATE_ACTIVE)
    {
        return (db.consume_input() == 0);
    }

    return (db.ping() == 0);
}

/*
DPgConnection::execute_query_impl
  The rows, once the query ran.
*/
DResult<face::DRows>
DPgConnection::execute_query_impl(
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
        return internal::fail(std::move(ran.error()));
    }

    return found;
}

/*
DPgConnection::execute_update_impl
  What the statement changed, once it ran.
*/
DResult<re_std::int64_t>
DPgConnection::execute_update_impl(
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
        return internal::fail(std::move(ran.error()));
    }

    return changes;
}

/*
DPgConnection::prepare_impl
  The statement, once the server prepared it.
*/
DResult<face::DPostgresStatement>
DPgConnection::prepare_impl(
    const std::string& _query
)
{
    face::DPostgresStatement prepared;
    DResult<void>            done = m_check(m_db.prepare(prepared,
                                                         _query),
                                            DFailureKind::query,
                                            "prepare");

    // the statement, once the server prepared it
    if (!done)
    {
        return internal::fail(std::move(done.error()));
    }

    return prepared;
}

/*
DPgConnection::get_server_version_impl
  A server that was never asked has no version, and reads as empty.
*/
std::string
DPgConnection::get_server_version_impl() const
{
    const char* const version = m_db.server_version();

    return (version) ? version
                     : "";
}

/*
DPgConnection::get_last_insert_id_impl
  PostgreSQL keeps no id beside the connection; lastval() is the value the
session's latest nextval() gave, a serial column's or an identity's among
them, and the layer reads it without risking the transaction. None yet
answers 0, as the other vendors do.
*/
DResult<re_std::int64_t>
DPgConnection::get_last_insert_id_impl() const
{
    re_std::int64_t last   = 0;
    const int       result =
        const_cast<face::DPostgres&>(m_db).last_value(last);

    // no sequence used yet in the session
    if (result == D_DB_NOT_FOUND)
    {
        return 0;
    }

    DResult<void> read = m_check(result,
                                 DFailureKind::query,
                                 "get_last_insert_id");

    if (!read)
    {
        return internal::fail(std::move(read.error()));
    }

    return last;
}

/*
DPgConnection::begin_transaction_impl
  The face's begin_transaction; a failure of it is a transaction failure.
*/
DResult<void>
DPgConnection::begin_transaction_impl()
{
    return m_check(m_db.begin_transaction(D_POSTGRES_TRANSACTION_DEFAULT),
                   DFailureKind::transaction,
                   "begin_transaction");
}

/*
DPgConnection::begin_transaction_impl
  The face's begin_transaction; a failure of it is a transaction failure.
*/
DResult<void>
DPgConnection::begin_transaction_impl(
    DIsolationLevel _isolation
)
{
    return m_check(m_db.begin_transaction(transaction_mode(_isolation)),
                   DFailureKind::transaction,
                   "begin_transaction");
}

/*
DPgConnection::commit_impl
  The face's commit; a failure of it is a transaction failure.
*/
DResult<void>
DPgConnection::commit_impl()
{
    return m_check(m_db.commit(),
                   DFailureKind::transaction,
                   "commit");
}

/*
DPgConnection::rollback_impl
  The face's rollback; a failure of it is a transaction failure.
*/
DResult<void>
DPgConnection::rollback_impl()
{
    return m_check(m_db.rollback(),
                   DFailureKind::transaction,
                   "rollback");
}

/*
DPgConnection::in_transaction_impl
  The face's in_transaction.
*/
bool
DPgConnection::in_transaction_impl() const noexcept
{
    return m_db.in_transaction();
}

/*
DPgConnection::get_isolation_level_impl
  The level the server says, in core/db's words for it.
*/
DResult<DIsolationLevel>
DPgConnection::get_isolation_level_impl() const
{
    enum dj_postgres_isolation level = D_POSTGRES_ISOLATION_READ_COMMITTED;
    DResult<void>              read  = m_check(m_db.get_isolation_level(level),
                                               DFailureKind::transaction,
                                               "get_isolation_level");

    // the level, once the server said
    if (!read)
    {
        return internal::fail(std::move(read.error()));
    }

    return core_isolation(level);
}

/*
DPgConnection::set_isolation_level_impl
  The level the session's transactions begin at; default_level returns it
to the server's own default, whatever that is configured as.
*/
DResult<void>
DPgConnection::set_isolation_level_impl(
    DIsolationLevel _level
)
{
    // the server's default, which no level names
    if (_level == DIsolationLevel::default_level)
    {
        return m_check(m_db.exec("RESET default_transaction_isolation"),
                       DFailureKind::transaction,
                       "set_isolation_level");
    }

    return m_check(m_db.set_isolation_level(layer_isolation(_level)),
                   DFailureKind::transaction,
                   "set_isolation_level");
}

/*
DPgConnection::create_savepoint_impl
  The face's create_savepoint; a failure of it is a transaction failure.
*/
DResult<void>
DPgConnection::create_savepoint_impl(
    const std::string& _name
)
{
    return m_check(m_db.create_savepoint(_name),
                   DFailureKind::transaction,
                   "create_savepoint");
}

/*
DPgConnection::release_savepoint_impl
  The face's release_savepoint; a failure of it is a transaction failure.
*/
DResult<void>
DPgConnection::release_savepoint_impl(
    const std::string& _name
)
{
    return m_check(m_db.release_savepoint(_name),
                   DFailureKind::transaction,
                   "release_savepoint");
}

/*
DPgConnection::rollback_to_savepoint_impl
  The face's rollback_to_savepoint; a failure of it is a transaction failure.
*/
DResult<void>
DPgConnection::rollback_to_savepoint_impl(
    const std::string& _name
)
{
    return m_check(m_db.rollback_to_savepoint(_name),
                   DFailureKind::transaction,
                   "rollback_to_savepoint");
}

/*
DPgConnection::native_handle_impl
  The face's handle.
*/
struct ::pg_conn*
DPgConnection::native_handle_impl() const noexcept
{
    return m_db.handle();
}

/*
DPgConnection::m_check
  Only a result that is not 0 is a failure; its words are the connection's, by
DPostgresLayer::fail.
*/
DResult<void>
DPgConnection::m_check(
    int          _result,
    DFailureKind _kind,
    const char*  _operation
) const
{
    // only a failure is one
    if (_result != 0)
    {
        return internal::fail(DPostgresLayer::fail(m_db.handle(),
                                                   _kind,
                                                   _operation,
                                                   _result));
    }

    return DResult<void>();
}

/*
DPgConnection::m_supports
  A connection that is not open supports nothing.
*/
bool
DPgConnection::m_supports(
    dj_postgres_feature _feature
) const noexcept
{
    return ( (this->is_connected()) &&
             (m_db.supports(_feature)) );
}

/*
DPgConnection::m_server_at_least
  A connection that is not open is at no version.
*/
bool
DPgConnection::m_server_at_least(
    unsigned _major,
    unsigned _minor
) const noexcept
{
    return ( (this->is_connected()) &&
             (m_db.server_at_least(_major,
                                   _minor)) );
}

/*
DPgConnection::m_exec_params
  The face's query_rows_params, under run_guarded; a failure of it is a query
failure.
*/
DResult<DBufferedResultSet>
DPgConnection::m_exec_params(
    const std::string&              _query,
    const std::vector<const char*>& _values
)
{
    return this->run_guarded(
        [this, &_query, &_values]() -> DResult<DBufferedResultSet>
        {
            face::DRows    found;
            DResult<void>  ran = m_check(m_db.query_rows_params(found,
                                                                _query,
                                                                _values.data(),
                                                                _values.size()),
                                         DFailureKind::query,
                                         "exec_params");

            // the rows, once the statement ran
            if (!ran)
            {
                return internal::fail(std::move(ran.error()));
            }

            return DBufferedResultSet(std::move(found));
        });
}

NS_END  // postgres
NS_END  // db
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
