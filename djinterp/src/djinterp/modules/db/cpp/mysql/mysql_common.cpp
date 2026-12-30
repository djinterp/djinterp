/*******************************************************************************
* djinterp [db]                                                 mysql_common.cpp
*
* Definitions for mysql_common.hpp that are not the template's: the MariaDB
* layer's failures - described, then returned - and its prepared statements'
* one instantiation.
*   DMysqlCommonConnection's own members are defined in its header and
* instantiated by each leaf's source, mariadb.cpp and mysql.cpp, so that a
* program builds only the leaves it uses, with this source beside them.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/db/cpp/mysql/mysql_common.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/cpp/mysql/mysql_common.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstring>  // std::strcmp
#include <string>   // std::string, std::to_string
#include <utility>  // std::move
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/mariadb/mariadb.h"  // d_mariadb_*
#include "../../../../../../inc/djinterp/modules/db/cpp/database_statement.hpp"  // DPreparedStatement
#include "../../../../../../inc/djinterp/modules/db/cpp/db_failure.hpp"  // DFailure, DResult, DFailureKind


NS_DJINTERP
NS_DB
NS_MYSQL


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

namespace
{

/**
 * @brief Whether a result is one the layer returns itself, whose number the
 *        client keeps no text for.
 *
 * @param[in] _result  the result.
 * @return `true` for 2000 (a failure without a number), 2008 (out of memory),
 *         2014 (a run holds the connection: mariadb_statement.h 3.3) and
 *         2034 (no such parameter), and for every negative D_DB_*.
 */
bool
layer_own_result(
    int _result
) noexcept
{
    return ( (_result <= 0)     ||
             (_result == 2000)  ||
             (_result == 2008)  ||
             (_result == 2014)  ||
             (_result == 2034) );
}

/**
 * @brief The server's name, as the connection learned it.
 *
 * @param[in] _db  the connection; may be `NULL`.
 * @return "MariaDB", "MySQL", or "MySQL-family" when it is not known.
 */
const char*
server_name(
    const struct dj_mariadb* _db
) noexcept
{
    // the flavor the handle read from the server's version
    switch (d_mariadb_server_flavor(_db))
    {
        case D_MARIADB_FLAVOR_MARIADB:
            return "MariaDB";

        case D_MARIADB_FLAVOR_MYSQL:
            return "MySQL";

        case D_MARIADB_FLAVOR_UNKNOWN:
        default:
            return "MySQL-family";
    }
}

}  // namespace


//==============================================================================
// 3.  MYSQL-FAMILY CONNECTION
//==============================================================================

/*
DMariadbLayer::describe
  The connection's text and SQLSTATE describe the latest failure the client
met; for a result of the layer's own they may describe an older one, so the
result's own description stands in, and no SQLSTATE is named. HY000, the
general error, says nothing a message does not.
*/
std::string
DMariadbLayer::describe(
    handle_type _db,
    const char* _operation,
    int         _result
)
{
    const bool  own  = layer_own_result(_result);
    const char* said = ( (!own) &&
                         (_db) ) ? d_mariadb_error_message(_db)
                                 : nullptr;

    // the result's words where the connection's are not about it
    if ( (!said) ||
         (said[0] == '\0') )
    {
        said = d_mariadb_result_message(_result);
    }

    std::string message = std::string(server_name(_db)) + " " + _operation +
                          ": " + said + " (" + std::to_string(_result);
    const char* const state = ( (!own) &&
                                (_db) ) ? d_mariadb_sqlstate(_db)
                                        : nullptr;

    // the SQLSTATE, where it says more than the number
    if ( (state)                      &&
         (state[0] != '\0')           &&
         (std::strcmp(state,
                      "00000") != 0)  &&
         (std::strcmp(state,
                      "HY000") != 0) )
    {
        message += std::string(", SQLSTATE ") + state;
    }

    message += ")";

    return message;
}

/*
DMariadbLayer::fail_as
  A lost connection is the connection's failure, whatever was running.
*/
DFailure
DMariadbLayer::fail_as(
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
DMariadbLayer::fail
  The failure is described before anything more is asked of the connection.
A packet too large for the client (2020) is a statement's failure when the
client refused to send a statement that large, which leaves the connection
as it was, and the connection's when the server sent a row larger than the
client takes, which closes it; a TLS failure (2026) is the connection's when
the server closed it under TLS, as Connector/C before 3.4 reports that: a
ping, which a closed connection answers without the server, tells which.
*/
DFailure
DMariadbLayer::fail(
    handle_type  _db,
    DFailureKind _kind,
    const char*  _operation,
    int          _result
)
{
    std::string message = describe(_db,
                                   _operation,
                                   _result);
    const bool  closed  = ( ( (_result == 2020) ||
                              (_result == 2026) )  &&
                            (_db)                  &&
                            (d_mariadb_ping(_db) != 0) );

    return fail_as((closed) ? DFailureKind::connection : _kind,
                   std::move(message),
                   _result);
}

/*
DMariadbLayer::cancel
  The request's own connection is gone by the time it fails, so its reason
is the only word on the failure.
*/
DResult<void>
DMariadbLayer::cancel(
    handle_type _db
)
{
    char*     reason = nullptr;
    const int result = d_mariadb_cancel(_db,
                                        &reason);

    // made, or not, and why
    if (result != 0)
    {
        std::string message =
            std::string(server_name(_db)) + " cancel: " +
            ((reason) ? reason : d_mariadb_result_message(result)) + " (" +
            std::to_string(result) + ")";

        d_db_free(reason);

        return db::internal::fail(DFailureKind::query,
                                  result,
                                  std::move(message));
    }

    return DResult<void>();
}

NS_END  // mysql

template class DPreparedStatement<mysql::DMariadbLayer>;
template class DStreamingResultSet<mysql::DMariadbLayer>;

NS_MYSQL

NS_END  // mysql
NS_END  // db
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
