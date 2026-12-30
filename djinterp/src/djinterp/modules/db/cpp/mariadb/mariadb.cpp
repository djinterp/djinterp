/*******************************************************************************
* djinterp [db]                                                      mariadb.cpp
*
* Definitions for mariadb.hpp: DMariadbConnection's constructors,
* configuration and hooks, and the MySQL family's members instantiated for
* it.
*   Everything the connection does is DMysqlCommonConnection's, over the
* MariaDB layer's face; what MariaDB adds is its configuration, applied by
* the client within the connect, as init commands: wsrep_sync_wait for
* Galera's causal reads, and the session's default storage engine.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/db/cpp/mariadb/mariadb.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.25
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/cpp/mariadb/mariadb.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>  // std::string
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/mariadb/mariadb.h"  // d_mariadb_*
#include "../../../../../../inc/djinterp/modules/db/cpp/mysql/mysql_common.hpp"  // DMysqlCommonConnection's members


NS_DJINTERP
NS_DB
NS_MARIADB


//==============================================================================
// 7.  MARIADB CONNECTION
//==============================================================================

NS_END  // mariadb

template class mysql::DMysqlCommonConnection<
    mariadb::DMariadbConnection, DDatabaseType::mariadb>;

NS_MARIADB

/*
DMariadbConnection::DMariadbConnection
  The base's common part, once the base has it, is the copy's too.
*/
DMariadbConnection::DMariadbConnection()
    : base_type(),
      m_mariadb_config()
{
    m_mariadb_config.m_mysql_config = this->m_mysql_config;
}

/*
DMariadbConnection::DMariadbConnection
  The base's common part, once the base has it, is the copy's too.
*/
DMariadbConnection::DMariadbConnection(
    const DConnectionConfig& _config
)
    : base_type(_config),
      m_mariadb_config(_config)
{
    m_mariadb_config.m_mysql_config = this->m_mysql_config;
}

/*
DMariadbConnection::DMariadbConnection
  The base's common part, once the base has it, is the copy's too.
*/
DMariadbConnection::DMariadbConnection(
    const mysql::DMysqlConnectConfig& _config
)
    : base_type(_config),
      m_mariadb_config()
{
    m_mariadb_config.m_mysql_config = this->m_mysql_config;
}

/*
DMariadbConnection::DMariadbConnection
  The base's common part, once the base has it, is the copy's too.
*/
DMariadbConnection::DMariadbConnection(
    const DMariadbConnectConfig& _config
)
    : base_type(_config.m_mysql_config),
      m_mariadb_config(_config)
{
    m_mariadb_config.m_mysql_config = this->m_mysql_config;
}

/*
DMariadbConnection::get_mariadb_config
  The family's settings, and the generic configuration in them, as they now
are (get_mysql_config); the copy kept here is only what was set.
*/
DMariadbConnectConfig
DMariadbConnection::get_mariadb_config() const
{
    DMariadbConnectConfig config = m_mariadb_config;

    config.m_mysql_config = this->get_mysql_config();

    return config;
}

/*
DMariadbConnection::set_mariadb_config
  The common part goes to the base first, which may change it, and is read
back into the copy kept here.
*/
void
DMariadbConnection::set_mariadb_config(
    const DMariadbConnectConfig& _config
)
{
    this->set_mysql_config(_config.m_mysql_config);

    m_mariadb_config                = _config;
    m_mariadb_config.m_mysql_config = this->m_mysql_config;

    return;
}

/*
DMariadbConnection::add_settings_impl
  Galera's causal reads and the session's default storage engine, as init
commands: the client runs them within the connect - so that connect_async
never waits for them - after the configuration's own init command, a server
that refuses either failing the connect; a reset runs them again. An
engine's name is an identifier, refused otherwise, since no connection is
there yet to quote it.
*/
DResult<void>
DMariadbConnection::add_settings_impl(
    mysql::internal::mariadb_settings& _settings
) const
{
    const std::string& engine = m_mariadb_config.m_default_storage_engine;

    // Galera's causal reads, by either name
    if ( (m_mariadb_config.m_galera_wsrep_sync_wait) ||
         (m_mariadb_config.m_galera_wsrep_causal_reads) )
    {
        _settings.add_text(D_MARIADB_SETTING_INIT_COMMAND,
                           "SET SESSION wsrep_sync_wait = 1");
    }

    // the session's default storage engine, where one is named
    if (!engine.empty())
    {
        for (const char letter : engine)
        {
            const bool word = ( ( (letter >= 'a') &&
                                  (letter <= 'z') )  ||
                                ( (letter >= 'A') &&
                                  (letter <= 'Z') )  ||
                                ( (letter >= '0') &&
                                  (letter <= '9') )  ||
                                (letter == '_') );

            if (!word)
            {
                return db::internal::fail(
                    DFailureKind::connection,
                    D_DB_INVALID_ARGUMENT,
                    "MariaDB connect: default_storage_engine '" + engine +
                        "' is not an engine's name");
            }
        }

        _settings.add_text(D_MARIADB_SETTING_INIT_COMMAND,
                           "SET SESSION default_storage_engine = '" + engine +
                               "'");
    }

    return DResult<void>();
}

/*
DMariadbConnection::on_connected_impl
  Nothing: the leaf's session set-up runs within the connect, as init
commands (add_settings_impl).
*/
DResult<void>
DMariadbConnection::on_connected_impl(
    face::DMariadb& _db
)
{
    static_cast<void>(_db);

    return DResult<void>();
}

NS_END  // mariadb
NS_END  // db
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
