/*******************************************************************************
* djinterp [db]                                                        mysql.cpp
*
* Definitions for mysql.hpp: DMysqlConnection's constructors, configuration,
* query attributes and hooks, and the MySQL family's members instantiated
* for it.
*   Everything the connection does is DMysqlCommonConnection's, over the
* MariaDB layer's face; what MySQL adds is its configuration - a TLS mode of
* its own, connect attributes, the TLS versions and cipher suites, the
* authentication plugin and the clear-text switch by the client's options
* where it has them, session tracking by an init command, and the refusal of
* the X protocol and a statement cache, which neither client has - and the
* query attributes only its server reads.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/db/cpp/mysql/mysql.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/cpp/mysql/mysql.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>   // std::string
#include <utility>  // std::pair
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/mariadb/mariadb.h"  // d_mariadb_*
#include "../../../../../../inc/djinterp/modules/db/cpp/mysql/mysql_common.hpp"  // DMysqlCommonConnection's members


NS_DJINTERP
NS_DB
NS_MYSQL


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

namespace
{

/**
 * @brief Refuses a setting no client can apply, when it is set.
 *
 * @param[in] _set    whether the setting differs from its default.
 * @param[in] _field  the configuration's field.
 * @param[in] _why    why no client can.
 * @return nothing; a connection failure, D_DB_UNSUPPORTED, when `_set`.
 */
DResult<void>
refuse_if_set(
    bool        _set,
    const char* _field,
    const char* _why
)
{
    // a setting left as it was made needs nothing
    if (_set)
    {
        return db::internal::fail(DFailureKind::connection,
                                  D_DB_UNSUPPORTED,
                                  std::string("MySQL connect: ") + _field +
                                      " is not supported: " + _why);
    }

    return DResult<void>();
}

/**
 * @brief The layer's TLS mode for one of MySQL's.
 *
 * @param[in] _mode  MySQL's mode.
 * @return the layer's.
 */
enum dj_mariadb_ssl_mode
layer_ssl_mode(
    DMysqlSslMode _mode
) noexcept
{
    // the five both name
    switch (_mode)
    {
        case DMysqlSslMode::disabled:
            return D_MARIADB_SSL_DISABLED;

        case DMysqlSslMode::required:
            return D_MARIADB_SSL_REQUIRED;

        case DMysqlSslMode::verify_ca:
            return D_MARIADB_SSL_VERIFY_CA;

        case DMysqlSslMode::verify_identity:
            return D_MARIADB_SSL_VERIFY_IDENTITY;

        case DMysqlSslMode::preferred:
        default:
            return D_MARIADB_SSL_PREFERRED;
    }
}

}  // namespace


//==============================================================================
// 4.  MYSQL CONNECTION
//==============================================================================

template class DMysqlCommonConnection<DMysqlConnection,
                                       DDatabaseType::mysql>;

/*
DMysqlConnection::DMysqlConnection
  The base's common part, once the base has it, is the copy's too.
*/
DMysqlConnection::DMysqlConnection()
    : base_type(),
      m_oracle_config()
{
    m_oracle_config.m_common = this->m_mysql_config;
}

/*
DMysqlConnection::DMysqlConnection
  The base's common part, once the base has it, is the copy's too.
*/
DMysqlConnection::DMysqlConnection(
    const DConnectionConfig& _config
)
    : base_type(_config),
      m_oracle_config(_config)
{
    m_oracle_config.m_common = this->m_mysql_config;
}

/*
DMysqlConnection::DMysqlConnection
  The base's common part, once the base has it, is the copy's too.
*/
DMysqlConnection::DMysqlConnection(
    const DMysqlConnectConfig& _config
)
    : base_type(_config),
      m_oracle_config()
{
    m_oracle_config.m_common = this->m_mysql_config;
}

/*
DMysqlConnection::DMysqlConnection
  The base's common part, once the base has it, is the copy's too.
*/
DMysqlConnection::DMysqlConnection(
    const DOracleMysqlConnectConfig& _config
)
    : base_type(_config.m_common),
      m_oracle_config(_config)
{
    m_oracle_config.m_common = this->m_mysql_config;
}

/*
DMysqlConnection::get_oracle_config
  The family's settings, and the generic configuration in them, as they now
are (get_mysql_config); the copy kept here is only what was set.
*/
DOracleMysqlConnectConfig
DMysqlConnection::get_oracle_config() const
{
    DOracleMysqlConnectConfig config = m_oracle_config;

    config.m_common = this->get_mysql_config();

    return config;
}

/*
DMysqlConnection::set_oracle_config
  The common part goes to the base first, which may change it, and is read
back into the copy kept here.
*/
void
DMysqlConnection::set_oracle_config(
    const DOracleMysqlConnectConfig& _config
)
{
    this->set_mysql_config(_config.m_common);

    m_oracle_config          = _config;
    m_oracle_config.m_common = this->m_mysql_config;

    return;
}

/*
DMysqlConnection::is_lts_release
  A series is MAJOR*100 + MINOR, from the server's version number; each
flavor's long-term-support series are env's (D_ENV_MYSQL_IS_LTS,
D_ENV_MARIADB_IS_LTS).
*/
bool
DMysqlConnection::is_lts_release() const noexcept
{
    // a server, which says which it is
    if (!this->is_connected())
    {
        return false;
    }

    const unsigned long series =
        this->get_face().server_version_number() / 100ul;

    switch (this->get_face().server_flavor())
    {
        case D_MARIADB_FLAVOR_MYSQL:
            return ( (series == 804ul) ||
                     (series == 907ul) );

        case D_MARIADB_FLAVOR_MARIADB:
            return ( (series == 1006ul)  ||
                     (series == 1011ul)  ||
                     (series == 1104ul)  ||
                     (series == 1108ul)  ||
                     (series == 1203ul) );

        case D_MARIADB_FLAVOR_UNKNOWN:
        default:
            return false;
    }
}

/*
DMysqlConnection::set_query_attribute
  The layer keeps its own copies until the next query is sent, so the
strings need not outlive the call; a NUL would end them early.
*/
DResult<void>
DMysqlConnection::set_query_attribute(
    const std::string& _name,
    const std::string& _value
)
{
    return this->run_guarded(
        [this, &_name, &_value]() -> DResult<void>
        {
            DResult<void> clean =
                db::internal::refuse_nul(_name,
                                         "set_query_attribute",
                                         "the name");

            // a name and a value the client reads whole
            if (clean)
            {
                clean = db::internal::refuse_nul(_value,
                                                 "set_query_attribute",
                                                 "the value");
            }

            if (!clean)
            {
                return clean;
            }

            return this->m_check(this->get_face().set_query_attribute(_name,
                                                                      _value),
                                 DFailureKind::query,
                                 "set_query_attribute");
        });
}

/*
DMysqlConnection::clear_query_attributes
  The face's clear_query_attributes, under run_guarded; a failure of it is a
query failure.
*/
DResult<void>
DMysqlConnection::clear_query_attributes()
{
    return this->run_guarded(
        [this]() -> DResult<void>
        {
            return this->m_check(this->get_face().clear_query_attributes(),
                                 DFailureKind::query,
                                 "clear_query_attributes");
        });
}

/*
DMysqlConnection::add_settings_impl
  The refusals come first, before anything is asked of the server: a setting
the program made and the layer cannot apply must not be dropped silently -
a TLS version or an authentication plugin that is not used is not a
preference but a requirement unmet. Neither client speaks the X protocol or
caches statements, so those two are refused here; each of the rest goes to
the client's own option, which the layer refuses, D_DB_UNSUPPORTED, where the
client has none. Session tracking is the server's, asked of it by an init
command, which a reset runs again.
*/
DResult<void>
DMysqlConnection::add_settings_impl(
    internal::mariadb_settings& _settings
) const
{
    DResult<void> refused = refuse_if_set(m_oracle_config.m_use_x_protocol,
                                          "use_x_protocol",
                                          "neither client speaks the X "
                                          "protocol");

    // the two settings no client applies, before any other
    if (refused)
    {
        refused = refuse_if_set(m_oracle_config.m_statement_cache_size != 0u,
                                "statement_cache_size",
                                "neither client keeps a cache of statements");
    }

    if (!refused)
    {
        return refused;
    }

    // a TLS mode of MySQL's own, which replaces enable_ssl's
    if (m_oracle_config.m_ssl_mode != DMysqlSslMode::preferred)
    {
        _settings.add_number(D_MARIADB_SETTING_SSL_MODE,
                             static_cast<unsigned long>(
                                 layer_ssl_mode(m_oracle_config.m_ssl_mode)));
    }

    // the TLS versions and TLS 1.3's cipher suites allowed, the plugin to
    // answer with first, and the clear-text switch, by the client's options
    if (!m_oracle_config.m_tls_version.empty())
    {
        _settings.add_text(D_MARIADB_SETTING_TLS_VERSION,
                           m_oracle_config.m_tls_version);
    }

    if (!m_oracle_config.m_tls_ciphersuites.empty())
    {
        _settings.add_text(D_MARIADB_SETTING_TLS_CIPHERSUITES,
                           m_oracle_config.m_tls_ciphersuites);
    }

    if (!m_oracle_config.m_auth_plugin.empty())
    {
        _settings.add_text(D_MARIADB_SETTING_DEFAULT_AUTH,
                           m_oracle_config.m_auth_plugin);
    }

    if (m_oracle_config.m_enable_cleartext_plugin)
    {
        _settings.add_number(D_MARIADB_SETTING_CLEARTEXT_PLUGIN,
                             1ul);
    }

    // the server's RSA public key, from a file or asked of the server
    if (!m_oracle_config.m_server_public_key.empty())
    {
        _settings.add_text(D_MARIADB_SETTING_SERVER_PUBLIC_KEY,
                           m_oracle_config.m_server_public_key);
    }

    if (m_oracle_config.m_get_server_public_key)
    {
        _settings.add_number(D_MARIADB_SETTING_GET_SERVER_PUBLIC_KEY,
                             1ul);
    }

    // every kind of session state the server can report changes to
    if (m_oracle_config.m_enable_session_tracking)
    {
        _settings.add_text(D_MARIADB_SETTING_INIT_COMMAND,
                           "SET SESSION session_track_schema = ON, "
                           "session_track_state_change = ON, "
                           "session_track_system_variables = '*', "
                           "session_track_gtids = OWN_GTID, "
                           "session_track_transaction_info = "
                           "CHARACTERISTICS");
    }

    // MySQL's connect attributes, beside the family's
    for (const std::pair<const std::string, std::string>& attribute :
         m_oracle_config.m_connect_attributes)
    {
        _settings.add_attribute(attribute.first,
                                attribute.second);
    }

    return DResult<void>();
}

/*
DMysqlConnection::on_connected_impl
  MySQL's server wants nothing more of a connection just made.
*/
DResult<void>
DMysqlConnection::on_connected_impl(
    face::DMariadb& _db
)
{
    static_cast<void>(_db);

    return DResult<void>();
}

NS_END  // mysql
NS_END  // db
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
