/*******************************************************************************
* djinterp [db]                                                      mongodb.cpp
*
* Definitions for mongodb.hpp: DMongoConnection's hooks and members, its
* cursors and change streams, and the MongoDB layer's failures, over the
* layer's face.
*   Every operation is one call of the face, whose result decides: 0
* succeeds, anything else is a failure, described by DMongodbLayer::fail,
* with the result - the server's code as it sent it, a failure of the
* driver's, libbson's or the layer's packed above it, or a negative D_DB_* -
* as its code, and the server's, the driver's or the layer's own message
* where the handle recorded one about the failure. Connecting connects a
* face of its own, with the configuration's connection string, its options
* and its settings, so that a connection is either open with all of them
* applied or not open at all.
*   An empty filter, document, pipeline, options, database or bucket is the
* layer's NULL, none; a name is passed as it is, so that an empty one is the
* layer's to refuse.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/db/cpp/mongodb/mongodb.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.28
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/cpp/mongodb/mongodb.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <charconv>      // std::from_chars
#include <cstddef>       // std::size_t
#include <deque>         // std::deque
#include <memory>        // std::unique_ptr, std::shared_ptr
#include <optional>      // std::optional, std::nullopt
#include <string>        // std::string, std::to_string
#include <system_error>  // std::errc
#include <utility>       // std::move
#include <vector>        // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/mongodb/mongodb.h"  // the layer
#include "../../../../../../inc/djinterp/modules/db/cpp/db_failure.hpp"  // DFailure, DResult
#include "../../../../../../inc/djinterp/modules/db/cpp/database_statement.hpp"  // DFailureKind, DBufferedResultSet
// re_std
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t
#include "../../../../../../inc/re_std/cpp/expected/unexpected.hpp"  // re_std::unexpected


NS_DJINTERP
NS_DB
NS_MONGODB


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

namespace
{

/**
 * @brief The layer's argument for optional text: NULL for an empty string,
 *        which the layer reads as none.
 *
 * @param[in] _text  the text.
 * @return the argument.
 */
face::DStringArg
optional_arg(
    const std::string& _text
) noexcept
{
    return (_text.empty()) ? face::DStringArg()
                           : face::DStringArg(_text);
}

/*
refuse_nuls
  function: the first of an operation's texts that holds a NUL, refused as
internal::refuse_nul refuses it: a query failure, D_DB_INVALID_ARGUMENT;
nothing where none does. Each text comes with what the message calls it; this
one, with no text left, ends the list.
*/
DResult<void>
refuse_nuls(
    const char* _operation
)
{
    static_cast<void>(_operation);

    return DResult<void>();
}

/*
refuse_nuls
  function: the first text is judged, and the rest where it holds no NUL.
*/
template<typename... Rest>
DResult<void>
refuse_nuls(
    const char*        _operation,
    const std::string& _text,
    const char*        _what,
    const Rest&...     _rest
)
{
    DResult<void> clean = internal::refuse_nul(_text,
                                               _operation,
                                               _what);

    // the first refused stands
    if (!clean)
    {
        return clean;
    }

    return refuse_nuls(_operation,
                       _rest...);
}

/**
 * @brief Writes a result's code as the message's end shows it: the server's
 *        code and its name, the domain and code of a failure the layer
 *        packed, or db_common.h's number.
 *
 * @param[in] _db      the handle the failure was recorded on; may be `NULL`.
 * @param[in] _result  the result.
 * @return the code, as text.
 */
std::string
code_text(
    const struct dj_mongodb* _db,
    int                      _result
)
{
    // db_common.h's own, and nothing
    if (_result <= 0)
    {
        return std::to_string(_result);
    }

    const unsigned code = d_mongodb_result_code(_result);

    // the server's, named where the handle has its name
    if (!d_mongodb_result_is_client(_result))
    {
        const char* const name = ( (_db) &&
                                   (d_mongodb_error_code(_db) == _result) )
                                     ? d_mongodb_error_name(_db)
                                     : "";
        std::string       text = "server " + std::to_string(code);

        if ( (name) &&
             (name[0] != '\0') )
        {
            text += ", ";
            text += name;
        }

        return text;
    }

    const unsigned domain = d_mongodb_result_domain(_result);

    // the layer's, libbson's, the driver's
    if (domain >= D_MONGODB_DOMAIN_LAYER)
    {
        return "layer " + std::to_string(code);
    }

    if (domain >= D_MONGODB_DOMAIN_BSON)
    {
        return "libbson " + std::to_string(domain - D_MONGODB_DOMAIN_BSON) +
               "." + std::to_string(code);
    }

    return "driver " + std::to_string(domain) + "." + std::to_string(code);
}

// connect_settings
//   class: the settings d_mongodb_connect_with takes, with the text they
// point to kept alive beside them, in a std::deque whose elements never
// move, and the first text refused, which a connect checks before it
// begins. Not copyable.
class connect_settings
{
public:
    connect_settings() = default;

    connect_settings(
        const connect_settings& _other
    ) = delete;

    connect_settings& operator=(
        const connect_settings& _other
    ) = delete;

    // number
    //   method: a setting that reads a number: milliseconds, a switch.
    void number(
        enum dj_mongodb_setting_name _name,
        unsigned long                _number
    )
    {
        m_settings.push_back({ _name, _number, nullptr, nullptr });

        return;
    }

    /**
     * @brief Adds a setting that reads text, and a number beside it.
     *
     * @param[in] _name    the setting.
     * @param[in] _text    its text.
     * @param[in] _number  its number; 0 where it reads none.
     * @post Text that holds a NUL is not added, and the first such is the
     *       settings' refusal.
     */
    void text(
        enum dj_mongodb_setting_name _name,
        const std::string&           _text,
        unsigned long                _number = 0ul
    )
    {
        const char* const kept = m_keep(_text);

        // text the driver reads whole
        if (kept)
        {
            m_settings.push_back({ _name, _number, kept, nullptr });
        }

        return;
    }

    /**
     * @brief Adds a connection string's option, by its name.
     *
     * @param[in] _option  the option's name.
     * @param[in] _value   its value, as the string would write it.
     * @post A name or a value that holds a NUL is not added, and the first
     *       such is the settings' refusal.
     */
    void option(
        const std::string& _option,
        const std::string& _value
    )
    {
        const char* const name  = m_keep(_option);
        const char* const value = (name) ? m_keep(_value)
                                         : nullptr;

        // a name and a value the driver reads whole
        if (value)
        {
            m_settings.push_back({ D_MONGODB_SETTING_URI_OPTION,
                                   0ul,
                                   name,
                                   value });
        }

        return;
    }

    // data
    //   method: the settings, for the layer; NULL where there are none.
    const struct dj_mongodb_setting* data() const noexcept
    {
        return (m_settings.empty()) ? nullptr
                                    : m_settings.data();
    }

    // size
    //   method: how many settings there are.
    std::size_t size() const noexcept
    {
        return m_settings.size();
    }

    // refusal
    //   method: the first text refused, a connection failure,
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
    // m_keep
    //   method: a copy of the text, alive while the settings are; NULL, and the
    // refusal kept, where it holds a NUL.
    const char* m_keep(
        const std::string& _text
    )
    {
        DResult<void> clean = internal::refuse_nul_setting(_text,
                                                           "MongoDB connect",
                                                           "a setting");

        // text the driver reads whole, or the refusal
        if (!clean)
        {
            if (!m_refusal)
            {
                m_refusal = std::move(clean.error());
            }

            return nullptr;
        }

        m_texts.push_back(_text);

        return m_texts.back().c_str();
    }

    std::deque<std::string>                m_texts;
    std::vector<struct dj_mongodb_setting> m_settings;
    std::optional<DFailure>                m_refusal;
};

// auth_mechanism_name
//   function: a mechanism as the driver names it; "" for none.
const char*
auth_mechanism_name(
    DMongoAuthMechanism _mechanism
) noexcept
{
    switch (_mechanism)
    {
        case DMongoAuthMechanism::scram_sha_1:   return "SCRAM-SHA-1";
        case DMongoAuthMechanism::scram_sha_256: return "SCRAM-SHA-256";
        case DMongoAuthMechanism::x509:          return "MONGODB-X509";
        case DMongoAuthMechanism::ldap:          return "PLAIN";
        case DMongoAuthMechanism::kerberos:      return "GSSAPI";
        case DMongoAuthMechanism::oidc:          return "MONGODB-OIDC";
        case DMongoAuthMechanism::aws:           return "MONGODB-AWS";
        case DMongoAuthMechanism::none:
        default:                                  return "";
    }
}

/*
read_concern_name
  function: a level, as MongoDB spells it.
*/
const char*
read_concern_name(
    DMongoReadConcern _level
) noexcept
{
    switch (_level)
    {
        case DMongoReadConcern::available:    return "available";
        case DMongoReadConcern::majority:     return "majority";
        case DMongoReadConcern::linearizable: return "linearizable";
        case DMongoReadConcern::snapshot:     return "snapshot";
        case DMongoReadConcern::local:
        default:                               return "local";
    }
}

/*
read_preference_name
  function: a mode, as MongoDB spells it.
*/
const char*
read_preference_name(
    DMongoReadPreference _mode
) noexcept
{
    switch (_mode)
    {
        case DMongoReadPreference::primary_preferred:
            return "primaryPreferred";

        case DMongoReadPreference::secondary:
            return "secondary";

        case DMongoReadPreference::secondary_preferred:
            return "secondaryPreferred";

        case DMongoReadPreference::nearest:
            return "nearest";

        case DMongoReadPreference::primary:
        default:
            return "primary";
    }
}

/**
 * @brief Fills the options of a connect: where, as whom, in what database.
 *
 * @note A connection string says where, and base's host and port are then
 *       not read; without one, they are. The options point into
 *       `_config`, which must outlive them.
 *
 * @param[in]  _config   the configuration.
 * @param[out] _options  the options.
 * @return nothing; a connection failure, D_DB_INVALID_ARGUMENT, for text
 *         that holds a NUL.
 */
DResult<void>
fill_where(
    const DMongoConnectConfig& _config,
    struct dj_mongodb_options& _options
)
{
    const DConnectionConfig& base  = _config.m_base;
    DResult<void>            clean =
        internal::refuse_nul_setting(_config.m_connection_uri,
                                     "MongoDB connect",
                                     "the connection string");

    // texts the driver reads whole
    if (clean)
    {
        clean = internal::refuse_nul_setting(_config.m_auth_source,
                                             "MongoDB connect",
                                             "the authentication database");
    }

    if (clean)
    {
        clean = internal::refuse_nul_setting(_config.m_replica_set,
                                             "MongoDB connect",
                                             "the replica set");
    }

    if (!clean)
    {
        return clean;
    }

    // where: a connection string, or a host and a port
    if (!_config.m_connection_uri.empty())
    {
        _options.uri = _config.m_connection_uri.c_str();
    }
    else
    {
        _options.host = (base.m_host.empty()) ? nullptr : base.m_host.c_str();
        _options.port = base.m_port;
    }

    // as whom, in what database
    _options.user        = (base.m_username.empty()) ? nullptr
                                                   : base.m_username.c_str();
    _options.password    = (base.m_password.empty()) ? nullptr
                                                   : base.m_password.c_str();
    _options.database    = (base.m_database.empty()) ? nullptr
                                                   : base.m_database.c_str();
    _options.auth_source = (_config.m_auth_source.empty())
                               ? nullptr
                               : _config.m_auth_source.c_str();
    _options.replica_set = (_config.m_replica_set.empty())
                               ? nullptr
                               : _config.m_replica_set.c_str();

    return DResult<void>();
}

/**
 * @brief Adds the generic configuration's settings: the timeouts and TLS.
 *
 * @param[in]     _base      the generic configuration.
 * @param[in,out] _settings  the settings.
 * @return nothing; a connection failure, D_DB_UNSUPPORTED, for a key apart
 *         from the certificate, which MongoDB reads from the certificate's
 *         file. Text that holds a NUL is the settings' refusal.
 */
DResult<void>
fill_base_settings(
    const DConnectionConfig& _base,
    connect_settings&        _settings
)
{
    // the socket's wait, and the reply's
    if (_base.m_connect_timeout.count() > 0)
    {
        _settings.number(
            D_MONGODB_SETTING_CONNECT_TIMEOUT,
            static_cast<unsigned long>(_base.m_connect_timeout.count()));
    }

    if (_base.m_read_timeout.count() > 0)
    {
        _settings.number(
            D_MONGODB_SETTING_SOCKET_TIMEOUT,
            static_cast<unsigned long>(_base.m_read_timeout.count()));
    }

    // a key MongoDB cannot take apart from its certificate
    if ( (_base.m_ssl_key.has_value())  &&
         (!_base.m_ssl_key->empty())    &&
         (_base.m_ssl_key != _base.m_ssl_cert) )
    {
        return internal::fail(DFailureKind::connection,
                              D_DB_UNSUPPORTED,
                              "MongoDB connect: the client's key is read "
                              "from its certificate's file, ssl_cert, and "
                              "never apart");
    }

    // TLS, its authorities, the client's certificate, and the checks
    if (_base.m_enable_ssl)
    {
        _settings.number(D_MONGODB_SETTING_TLS,
                         1ul);

        if (!_base.m_verify_ssl)
        {
            _settings.number(D_MONGODB_SETTING_TLS_ALLOW_INVALID_CERTIFICATES,
                             1ul);
            _settings.number(D_MONGODB_SETTING_TLS_ALLOW_INVALID_HOSTNAMES,
                             1ul);
        }
    }

    if ( (_base.m_ssl_ca.has_value()) &&
         (!_base.m_ssl_ca->empty()) )
    {
        _settings.text(D_MONGODB_SETTING_TLS_CA_FILE,
                       *_base.m_ssl_ca);
    }

    if ( (_base.m_ssl_cert.has_value()) &&
         (!_base.m_ssl_cert->empty()) )
    {
        _settings.text(D_MONGODB_SETTING_TLS_CERTIFICATE_KEY_FILE,
                       *_base.m_ssl_cert);
    }

    return DResult<void>();
}

/**
 * @brief Adds MongoDB's own settings, those the layer has a name for.
 *
 * @param[in]     _config    the configuration.
 * @param[in,out] _settings  the settings.
 * @post Text that holds a NUL is the settings' refusal.
 */
void
fill_named_settings(
    const DMongoConnectConfig& _config,
    connect_settings&          _settings
)
{
    // the switches and names the layer has settings for
    if (_config.m_server_selection_timeout_ms.has_value())
    {
        _settings.number(
            D_MONGODB_SETTING_SERVER_SELECTION_TIMEOUT,
            static_cast<unsigned long>(*_config.m_server_selection_timeout_ms));
    }

    if (!_config.m_app_name.empty())
    {
        _settings.text(D_MONGODB_SETTING_APP_NAME,
                       _config.m_app_name);
    }

    if (_config.m_auth_mechanism != DMongoAuthMechanism::none)
    {
        _settings.text(D_MONGODB_SETTING_AUTH_MECHANISM,
                       auth_mechanism_name(_config.m_auth_mechanism));
    }

    if (!_config.m_compressors.empty())
    {
        _settings.text(D_MONGODB_SETTING_COMPRESSORS,
                       _config.m_compressors);
    }

    if (_config.m_retry_writes.has_value())
    {
        _settings.number(D_MONGODB_SETTING_RETRY_WRITES,
                         (*_config.m_retry_writes) ? 1ul : 0ul);
    }

    if (_config.m_retry_reads.has_value())
    {
        _settings.number(D_MONGODB_SETTING_RETRY_READS,
                         (*_config.m_retry_reads) ? 1ul : 0ul);
    }

    if (_config.m_direct_connection)
    {
        _settings.number(D_MONGODB_SETTING_DIRECT_CONNECTION,
                         1ul);
    }

    if (_config.m_load_balanced)
    {
        _settings.number(D_MONGODB_SETTING_LOAD_BALANCED,
                         1ul);
    }

    if (!_config.m_stable_api_version.empty())
    {
        _settings.text(D_MONGODB_SETTING_SERVER_API,
                       _config.m_stable_api_version,
                       (_config.m_stable_api_strict) ? D_MONGODB_API_STRICT
                                                   : 0ul);
    }

    return;
}

/**
 * @brief Adds the settings a connection string's options carry: the
 *        concerns, the preference, and the options by name.
 *
 * @param[in]     _config    the configuration.
 * @param[in,out] _settings  the settings.
 * @post Text that holds a NUL is the settings' refusal.
 */
void
fill_option_settings(
    const DMongoConnectConfig& _config,
    connect_settings&          _settings
)
{
    // the concerns and the preference
    if (_config.m_read_concern.has_value())
    {
        _settings.option("readConcernLevel",
                         read_concern_name(*_config.m_read_concern));
    }

    if (_config.m_write_concern.has_value())
    {
        _settings.option("w",
                         (*_config.m_write_concern ==
                          DMongoWriteConcern::majority) ? "majority"
                                                         : "1");
    }

    if (_config.m_read_preference.has_value())
    {
        _settings.option("readPreference",
                         read_preference_name(*_config.m_read_preference));
    }

    // the options by name, the generic configuration's first
    for (const auto& option : _config.m_base.m_custom_options)
    {
        _settings.option(option.first,
                         option.second);
    }

    for (const auto& option : _config.m_extra_options)
    {
        _settings.option(option.first,
                         option.second);
    }

    return;
}

/**
 * @brief Reads an _id that is an integer, as Extended JSON writes one: a
 *        number, or {"$numberInt": "..."} or {"$numberLong": "..."}.
 *
 * @param[in]  _json  the _id.
 * @param[out] _id    receives the integer; written only on success.
 * @return whether the _id is an integer.
 */
bool
integer_id(
    const std::string& _json,
    re_std::int64_t&   _id
)
{
    std::string compact;

    // the text without its spaces, which no integer's form holds within
    for (const char c : _json)
    {
        if ( (c != ' ')   &&
             (c != '\t')  &&
             (c != '\n')  &&
             (c != '\r') )
        {
            compact += c;
        }
    }

    std::string digits = compact;

    // a canonical number's digits, between its quotes
    for (const char* form : { "{\"$numberInt\":\"", "{\"$numberLong\":\"" })
    {
        const std::string prefix(form);

        if ( (compact.size() > prefix.size() + 2u)  &&
             (compact.compare(0u,
                              prefix.size(),
                              prefix) == 0)         &&
             (compact.compare(compact.size() - 2u,
                              2u,
                              "\"}") == 0) )
        {
            digits = compact.substr(prefix.size(),
                                    compact.size() - prefix.size() - 2u);
        }
    }

    long long  parsed = 0;
    const bool sign   = ( (!digits.empty()) &&
                          (digits[0] == '-') );

    // digits alone
    if ( (digits.size() <= ((sign) ? 1u : 0u)) ||
         (digits.find_first_not_of("0123456789",
                                   (sign) ? 1u : 0u) !=
          std::string::npos) )
    {
        return false;
    }

    const char* const              last = digits.data() + digits.size();
    const std::from_chars_result read = std::from_chars(digits.data(),
                                                        last,
                                                        parsed);

    // every one read, within int64_t
    if ( (read.ec != std::errc()) ||
         (read.ptr != last) )
    {
        return false;
    }

    _id = static_cast<re_std::int64_t>(parsed);

    return true;
}

/**
 * @brief A layer's counts as the core's.
 *
 * @param[in] _counts  the layer's.
 * @return the counts.
 */
DMongoWriteResult
result_of(
    const struct dj_mongodb_write_counts& _counts
) noexcept
{
    DMongoWriteResult result;

    result.m_inserted = _counts.inserted;
    result.m_matched  = _counts.matched;
    result.m_modified = _counts.modified;
    result.m_deleted  = _counts.deleted;
    result.m_upserted = _counts.upserted;

    return result;
}

/**
 * @brief Describes a failure of a cursor's or a stream's read, the session
 *        marked lost where it lost the connection.
 *
 * @param[in] _session    the connection's session.
 * @param[in] _db         the handle the failure was recorded on.
 * @param[in] _result     the read's result.
 * @param[in] _operation  the operation's name.
 * @return nothing for 0; otherwise DMongodbLayer::fail's failure, a query
 *         failure unless the connection was lost.
 */
DResult<void>
check_read(
    internal::session&   _session,
    struct ::dj_mongodb* _db,
    int                  _result,
    const char*          _operation
)
{
    // success needs nothing
    if (_result == 0)
    {
        return DResult<void>();
    }

    // a dropped connection is the connection's to hear of too
    if (DMongodbLayer::connection_lost(_result))
    {
        _session.mark_lost();
    }

    return internal::fail(DMongodbLayer::fail(_db,
                                              DFailureKind::query,
                                              _operation,
                                              _result));
}

/*
refuse_closed
  function: the query failure, D_DB_INVALID_ARGUMENT, of a read of a closed
cursor or stream.
*/
re_std::unexpected<DFailure>
refuse_closed(
    const char* _operation,
    const char* _what
)
{
    return internal::fail(DFailureKind::query,
                          D_DB_INVALID_ARGUMENT,
                          std::string("MongoDB ") + _operation + ": the " +
                              _what + " is closed");
}

}  // namespace


//==============================================================================
// 6.  MONGODB CONNECTION
//==============================================================================

// 6.2    The layer
//------------------------------------------------------------------------------
/*
DMongodbLayer::describe
  The handle's message is about its latest failure, recorded with the result
the failing call returned; where the handle holds another result, or there
is none, the result's own description stands in.
*/
std::string
DMongodbLayer::describe(
    handle_type _db,
    const char* _operation,
    int         _result
)
{
    const char* const said = ( (_db) &&
                               (d_mongodb_error_code(_db) == _result) )
                                 ? d_mongodb_error_message(_db)
                                 : nullptr;
    const char* const line = ( (said) &&
                               (said[0] != '\0') )
                                 ? said
                                 : d_mongodb_result_message(_result);

    return std::string("MongoDB ") + _operation + ": " + line + " (" +
           code_text(_db,
                     _result) + ")";
}

/*
DMongodbLayer::fail_as
  A lost connection is the connection's failure, whatever was running.
*/
DFailure
DMongodbLayer::fail_as(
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
DMongodbLayer::fail
  The words are the connection's (describe).
*/
DFailure
DMongodbLayer::fail(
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

// 6.3    Cursors and change streams
//------------------------------------------------------------------------------
/*
DMongoCursor::DMongoCursor
  A cursor the session cannot enroll goes as it came: the member's
destructor closes it.
*/
DMongoCursor::DMongoCursor(
    std::shared_ptr<internal::session> _session,
    struct ::dj_mongodb*                _db,
    face::DMongodbCursor&&             _cursor
)
    : m_session(std::move(_session)),
      m_db(_db),
      m_cursor(std::move(_cursor))
{
    m_session->enroll(this,
                      &DMongoCursor::m_closed);
}

/*
DMongoCursor::~DMongoCursor
  As close.
*/
DMongoCursor::
~DMongoCursor()
{
    close();
}

/*
DMongoCursor::fetch
  A cursor the program or the connection closed is a query failure; a failed
read is judged by check_read, which marks a lost connection.
*/
DResult<DBufferedResultSet>
DMongoCursor::fetch(
    std::size_t _max
)
{
    // a cursor the program or the connection closed
    if (!m_cursor.is_open())
    {
        return refuse_closed("fetch",
                             "cursor");
    }

    face::DRows    page;
    DResult<void>  read = check_read(*m_session,
                                     m_db,
                                     m_cursor.fetch(_max,
                                                    page),
                                     "fetch");

    // the page, once the server sent it
    if (!read)
    {
        return internal::fail(std::move(read.error()));
    }

    return DBufferedResultSet(std::move(page));
}

/*
DMongoCursor::is_open
  Closed by the program, or by the connection as it closed.
*/
bool
DMongoCursor::is_open() const noexcept
{
    return m_cursor.is_open();
}

/*
DMongoCursor::is_done
  Past its last document; a tailable cursor may still be given more.
*/
bool
DMongoCursor::is_done() const noexcept
{
    return m_cursor.is_done();
}

/*
DMongoCursor::close
  A cursor still open is still the session's, until now.
*/
void
DMongoCursor::close() noexcept
{
    // still the session's, until now
    if (m_cursor.is_open())
    {
        m_session->withdraw(this);
        m_cursor.close();
    }

    return;
}

/*
DMongoCursor::m_closed
  The session has forgotten the cursor already; only the driver's is left.
*/
void
DMongoCursor::m_closed(
    void* _cursor
) noexcept
{
    static_cast<DMongoCursor*>(_cursor)->m_cursor.close();

    return;
}

/*
DMongoChangeStream::DMongoChangeStream
  The stream is enrolled with the session, which closes it if the connection
goes first.
*/
DMongoChangeStream::DMongoChangeStream(
    std::shared_ptr<internal::session> _session,
    struct ::dj_mongodb*                _db,
    face::DMongodbChangeStream&&      _stream
)
    : m_session(std::move(_session)),
      m_db(_db),
      m_stream(std::move(_stream))
{
    m_session->enroll(this,
                      &DMongoChangeStream::m_closed);
}

/*
DMongoChangeStream::~DMongoChangeStream
  As close.
*/
DMongoChangeStream::
~DMongoChangeStream()
{
    close();
}

/*
DMongoChangeStream::fetch
  A stream the program or the connection closed is a query failure; a failed
read is judged by check_read, which marks a lost connection.
*/
DResult<DBufferedResultSet>
DMongoChangeStream::fetch(
    std::size_t _max
)
{
    // a stream the program or the connection closed
    if (!m_stream.is_open())
    {
        return refuse_closed("fetch",
                             "change stream");
    }

    face::DRows    events;
    DResult<void>  read = check_read(*m_session,
                                     m_db,
                                     m_stream.fetch(_max,
                                                    events),
                                     "fetch");

    // the events, once they arrived
    if (!read)
    {
        return internal::fail(std::move(read.error()));
    }

    return DBufferedResultSet(std::move(events));
}

/*
DMongoChangeStream::resume_token
  A stream that has seen no batch has no token yet: nothing, not a failure.
*/
DResult<std::optional<std::string>>
DMongoChangeStream::resume_token() const
{
    // a stream the program or the connection closed
    if (!m_stream.is_open())
    {
        return refuse_closed("resume_token",
                             "change stream");
    }

    std::string token;
    const int   result = m_stream.resume_token(token);

    // no token yet
    if (result == D_DB_NOT_FOUND)
    {
        return std::optional<std::string>();
    }

    DResult<void> read = check_read(*m_session,
                                    m_db,
                                    result,
                                    "resume_token");

    if (!read)
    {
        return internal::fail(std::move(read.error()));
    }

    return std::optional<std::string>(std::move(token));
}

/*
DMongoChangeStream::is_open
  Closed by the program, or by the connection as it closed.
*/
bool
DMongoChangeStream::is_open() const noexcept
{
    return m_stream.is_open();
}

/*
DMongoChangeStream::close
  A stream still open is still the session's, until now.
*/
void
DMongoChangeStream::close() noexcept
{
    // still the session's, until now
    if (m_stream.is_open())
    {
        m_session->withdraw(this);
        m_stream.close();
    }

    return;
}

/*
DMongoChangeStream::m_closed
  What the session calls when the connection closes first: the driver's stream
goes, and nothing is withdrawn, since the session is letting go of it.
*/
void
DMongoChangeStream::m_closed(
    void* _stream
) noexcept
{
    static_cast<DMongoChangeStream*>(_stream)->m_stream.close();

    return;
}

// 6.4    The class
//------------------------------------------------------------------------------
/*
DMongoConnection::DMongoConnection
  A configuration of defaults, and no connection yet.
*/
DMongoConnection::DMongoConnection()
    : base_type(DMongoConnectConfig().m_base),
      m_mongo_config(),
      m_db(),
      m_adopting()
{}

/*
DMongoConnection::DMongoConnection
  The MongoDB configuration is the generic one, and defaults for the rest.
*/
DMongoConnection::DMongoConnection(
    const DConnectionConfig& _config
)
    : base_type(_config),
      m_mongo_config(_config),
      m_db(),
      m_adopting()
{}

/*
DMongoConnection::DMongoConnection
  The generic configuration is the MongoDB one's base.
*/
DMongoConnection::DMongoConnection(
    const DMongoConnectConfig& _config
)
    : base_type(_config.m_base),
      m_mongo_config(_config),
      m_db(),
      m_adopting()
{}

/*
DMongoConnection::DMongoConnection
  The generic configuration is what the connection string says.
*/
DMongoConnection::DMongoConnection(
    const std::string& _uri
)
    : base_type(DMongoConnectConfig(_uri).m_base),
      m_mongo_config(_uri),
      m_db(),
      m_adopting()
{}

/*
DMongoConnection::~DMongoConnection
  The cursors and the change streams go first, closed on the handle they
read through while it is open; the face then closes the handle as it goes.
*/
DMongoConnection::
~DMongoConnection()
{
    this->close_session_noexcept();
}

/*
DMongoConnection::adopt
  connect() does the rest, as for any connection, connect_impl taking the
client in place of the configuration's; an open connection is closed
first, since connect() leaves one as it is. The client is forgotten as the
call ends, however it ends: where exceptions are on, std::bad_alloc passing
through too.
*/
DResult<void>
DMongoConnection::adopt(
    void* _native,
    bool  _owned
)
{
    // forgetter
    //   struct: forgets the client being adopted as it goes.
    struct forgetter
    {
        std::optional<DAdoption>& m_adopting;

        // ~forgetter
        //   What was being adopted is let go on every way out, a thrown
        // exception's among them.
        ~forgetter()
        {
            m_adopting.reset();
        }
    };

    this->disconnect();
    m_adopting = DAdoption{ _native, _owned };

    const forgetter forgetting{ m_adopting };

    return this->connect();
}

/*
DMongoConnection::run_command
  The face's command, under run_guarded, once no text given holds a NUL, which
would end it short; a failure of it is a query failure.
*/
DResult<std::string>
DMongoConnection::run_command(
    const std::string& _command,
    const std::string& _database
)
{
    return this->run_guarded(
        [this, &_command, &_database]() -> DResult<std::string>
        {
            std::string reply;

            DResult<void> clean = refuse_nuls("run_command",
                                              _command,
                                              "the command",
                                              _database,
                                              "the database");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done = m_check(m_db.command(optional_arg(_database),
                                                      reply,
                                                      _command),
                                         DFailureKind::query,
                                         "run_command");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            m_wrote();

            return reply;
        });
}

// 6.4.1.1  Documents
/*
DMongoConnection::insert_one
  The face's insert_one, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<std::string>
DMongoConnection::insert_one(
    const std::string& _collection,
    const std::string& _document
)
{
    return this->run_guarded(
        [this, &_collection, &_document]() -> DResult<std::string>
        {
            std::string id;

            DResult<void> clean = refuse_nuls("insert_one",
                                              _collection,
                                              "the collection",
                                              _document,
                                              "the document");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done = m_check(m_db.insert_one(face::DStringArg(),
                                                         _collection,
                                                         _document,
                                                         id),
                                         DFailureKind::query,
                                         "insert_one");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            m_wrote();

            return id;
        });
}

/*
DMongoConnection::insert_many
  What went in before a failure is not undone; the count of it goes with
the failure, recorded as what changed.
*/
DResult<re_std::int64_t>
DMongoConnection::insert_many(
    const std::string& _collection,
    const std::string& _documents,
    bool               _ordered
)
{
    return this->run_guarded(
        [this, &_collection, &_documents, _ordered]()
            -> DResult<re_std::int64_t>
        {
            re_std::int64_t inserted = 0;

            DResult<void> clean = refuse_nuls("insert_many",
                                              _collection,
                                              "the collection",
                                              _documents,
                                              "the documents");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            const int result = m_db.insert_many(
                face::DStringArg(),
                _collection,
                _documents,
                (_ordered) ? 0u : static_cast<unsigned>(D_MONGODB_UNORDERED),
                inserted);

            this->record_changes(inserted);

            DResult<void> done = m_check(result,
                                         DFailureKind::query,
                                         "insert_many");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return inserted;
        });
}

/*
DMongoConnection::find
  The face's find, under run_guarded, once no text given holds a NUL, which
would end it short; a failure of it is a query failure.
*/
DResult<DBufferedResultSet>
DMongoConnection::find(
    const std::string& _collection,
    const std::string& _filter,
    const std::string& _options
)
{
    return this->run_guarded(
        [this, &_collection, &_filter, &_options]()
            -> DResult<DBufferedResultSet>
        {
            face::DRows found;

            DResult<void> clean = refuse_nuls("find",
                                              _collection,
                                              "the collection",
                                              _filter,
                                              "the filter",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done = m_check(m_db.find(face::DStringArg(),
                                                   _collection,
                                                   optional_arg(_filter),
                                                   optional_arg(_options),
                                                   found),
                                         DFailureKind::query,
                                         "find");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return DBufferedResultSet(std::move(found));
        });
}

/*
DMongoConnection::find_one
  None matched is no document, not a failure.
*/
DResult<std::optional<std::string>>
DMongoConnection::find_one(
    const std::string& _collection,
    const std::string& _filter,
    const std::string& _options
)
{
    return this->run_guarded(
               [this, &_collection, &_filter, &_options]()
                   -> DResult<std::optional<std::string>>
               {
                   face::DRows found;

                   DResult<void> clean = refuse_nuls("find_one",
                                                     _collection,
                                                     "the collection",
                                                     _filter,
                                                     "the filter",
                                                     _options,
                                                     "the options");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   const int result = m_db.find_one(face::DStringArg(),
                                                    _collection,
                                                    optional_arg(_filter),
                                                    optional_arg(_options),
                                                    found);

                   // none matched
                   if (result == D_DB_NOT_FOUND)
                   {
                       return std::nullopt;
                   }

                   DResult<void> done = m_check(result,
                                                DFailureKind::query,
                                                "find_one");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return m_document(found);
               });
}

/*
DMongoConnection::find_keyed
  The face's find_keyed, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<DBufferedResultSet>
DMongoConnection::find_keyed(
    const std::string& _collection,
    const std::string& _filter,
    const std::string& _options
)
{
    return this->run_guarded(
        [this, &_collection, &_filter, &_options]()
            -> DResult<DBufferedResultSet>
        {
            face::DRows found;

            DResult<void> clean = refuse_nuls("find_keyed",
                                              _collection,
                                              "the collection",
                                              _filter,
                                              "the filter",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done = m_check(m_db.find_keyed(face::DStringArg(),
                                                         _collection,
                                                         optional_arg(_filter),
                                                         optional_arg(_options),
                                                         found),
                                         DFailureKind::query,
                                         "find_keyed");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return DBufferedResultSet(std::move(found));
        });
}

/*
DMongoConnection::update_one
  The face's update_one, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<DMongoWriteResult>
DMongoConnection::update_one(
    const std::string& _collection,
    const std::string& _filter,
    const std::string& _update,
    const std::string& _options
)
{
    return this->run_guarded(
        [this, &_collection, &_filter, &_update, &_options]()
            -> DResult<DMongoWriteResult>
        {
            struct dj_mongodb_write_counts counts = { 0, 0, 0, 0, 0 };

            DResult<void> clean = refuse_nuls("update_one",
                                              _collection,
                                              "the collection",
                                              _filter,
                                              "the filter",
                                              _update,
                                              "the update",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done = m_check(m_db.update_one(face::DStringArg(),
                                                         _collection,
                                                         optional_arg(_filter),
                                                         _update,
                                                         optional_arg(_options),
                                                         counts),
                                         DFailureKind::query,
                                         "update_one");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            m_wrote();

            return result_of(counts);
        });
}

/*
DMongoConnection::update_many
  The face's update_many, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<DMongoWriteResult>
DMongoConnection::update_many(
    const std::string& _collection,
    const std::string& _filter,
    const std::string& _update,
    const std::string& _options
)
{
    return this->run_guarded(
               [this, &_collection, &_filter, &_update, &_options]()
                   -> DResult<DMongoWriteResult>
               {
                   struct dj_mongodb_write_counts counts = { 0, 0, 0, 0, 0 };

                   DResult<void> clean = refuse_nuls("update_many",
                                                     _collection,
                                                     "the collection",
                                                     _filter,
                                                     "the filter",
                                                     _update,
                                                     "the update",
                                                     _options,
                                                     "the options");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.update_many(face::DStringArg(),
                                                _collection,
                                                optional_arg(_filter),
                                                _update,
                                                optional_arg(_options),
                                                counts),
                               DFailureKind::query,
                               "update_many");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   m_wrote();

                   return result_of(counts);
               });
}

/*
DMongoConnection::replace_one
  The face's replace_one, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<DMongoWriteResult>
DMongoConnection::replace_one(
    const std::string& _collection,
    const std::string& _filter,
    const std::string& _replacement,
    const std::string& _options
)
{
    return this->run_guarded(
               [this, &_collection, &_filter, &_replacement, &_options]()
                   -> DResult<DMongoWriteResult>
               {
                   struct dj_mongodb_write_counts counts = { 0, 0, 0, 0, 0 };

                   DResult<void> clean = refuse_nuls("replace_one",
                                                     _collection,
                                                     "the collection",
                                                     _filter,
                                                     "the filter",
                                                     _replacement,
                                                     "the replacement",
                                                     _options,
                                                     "the options");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.replace_one(face::DStringArg(),
                                                _collection,
                                                optional_arg(_filter),
                                                _replacement,
                                                optional_arg(_options),
                                                counts),
                               DFailureKind::query,
                               "replace_one");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   m_wrote();

                   return result_of(counts);
               });
}

/*
DMongoConnection::delete_one
  The face's delete_one, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<re_std::int64_t>
DMongoConnection::delete_one(
    const std::string& _collection,
    const std::string& _filter,
    const std::string& _options
)
{
    return this->run_guarded(
        [this, &_collection, &_filter, &_options]() -> DResult<re_std::int64_t>
        {
            re_std::int64_t deleted = 0;

            DResult<void> clean = refuse_nuls("delete_one",
                                              _collection,
                                              "the collection",
                                              _filter,
                                              "the filter",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done = m_check(m_db.delete_one(face::DStringArg(),
                                                         _collection,
                                                         optional_arg(_filter),
                                                         optional_arg(_options),
                                                         deleted),
                                         DFailureKind::query,
                                         "delete_one");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            m_wrote();

            return deleted;
        });
}

/*
DMongoConnection::delete_many
  The face's delete_many, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<re_std::int64_t>
DMongoConnection::delete_many(
    const std::string& _collection,
    const std::string& _filter,
    const std::string& _options
)
{
    return this->run_guarded(
        [this, &_collection, &_filter, &_options]() -> DResult<re_std::int64_t>
        {
            re_std::int64_t deleted = 0;

            DResult<void> clean = refuse_nuls("delete_many",
                                              _collection,
                                              "the collection",
                                              _filter,
                                              "the filter",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done =
                m_check(m_db.delete_many(face::DStringArg(),
                                         _collection,
                                         optional_arg(_filter),
                                         optional_arg(_options),
                                         deleted),
                        DFailureKind::query,
                        "delete_many");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            m_wrote();

            return deleted;
        });
}

/*
DMongoConnection::count_documents
  The face's count_documents, under ask_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<re_std::int64_t>
DMongoConnection::count_documents(
    const std::string& _collection,
    const std::string& _filter,
    const std::string& _options
) const
{
    return this->ask_guarded(
        [this, &_collection, &_filter, &_options]() -> DResult<re_std::int64_t>
        {
            re_std::int64_t count = 0;

            DResult<void> clean = refuse_nuls("count_documents",
                                              _collection,
                                              "the collection",
                                              _filter,
                                              "the filter",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done =
                m_check(m_db.count_documents(face::DStringArg(),
                                             _collection,
                                             optional_arg(_filter),
                                             optional_arg(_options),
                                             count),
                        DFailureKind::query,
                        "count_documents");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return count;
        });
}

/*
DMongoConnection::estimated_document_count
  The face's estimated_document_count, under ask_guarded, once no text given
holds a NUL, which would end it short; a failure of it is a query failure.
*/
DResult<re_std::int64_t>
DMongoConnection::estimated_document_count(
    const std::string& _collection,
    const std::string& _options
) const
{
    return this->ask_guarded(
        [this, &_collection, &_options]() -> DResult<re_std::int64_t>
        {
            re_std::int64_t count = 0;

            DResult<void> clean = refuse_nuls("estimated_document_count",
                                              _collection,
                                              "the collection",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done =
                m_check(m_db.estimated_document_count(face::DStringArg(),
                                                      _collection,
                                                      optional_arg(_options),
                                                      count),
                        DFailureKind::query,
                        "estimated_document_count");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return count;
        });
}

/*
DMongoConnection::distinct
  The face's distinct, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<DBufferedResultSet>
DMongoConnection::distinct(
    const std::string& _collection,
    const std::string& _field,
    const std::string& _filter,
    const std::string& _options
)
{
    return this->run_guarded(
        [this, &_collection, &_field, &_filter, &_options]()
            -> DResult<DBufferedResultSet>
        {
            face::DRows values;

            DResult<void> clean = refuse_nuls("distinct",
                                              _collection,
                                              "the collection",
                                              _field,
                                              "the field",
                                              _filter,
                                              "the filter",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done = m_check(m_db.distinct(face::DStringArg(),
                                                       _collection,
                                                       _field,
                                                       optional_arg(_filter),
                                                       optional_arg(_options),
                                                       values),
                                         DFailureKind::query,
                                         "distinct");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return DBufferedResultSet(std::move(values));
        });
}

/*
DMongoConnection::aggregate
  A collection of "" is the layer's NULL: the database's own stages.
*/
DResult<DBufferedResultSet>
DMongoConnection::aggregate(
    const std::string& _collection,
    const std::string& _pipeline,
    const std::string& _options
)
{
    return this->run_guarded(
               [this, &_collection, &_pipeline, &_options]()
                   -> DResult<DBufferedResultSet>
               {
                   face::DRows found;

                   DResult<void> clean = refuse_nuls("aggregate",
                                                     _collection,
                                                     "the collection",
                                                     _pipeline,
                                                     "the pipeline",
                                                     _options,
                                                     "the options");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.aggregate(face::DStringArg(),
                                              optional_arg(_collection),
                                              _pipeline,
                                              optional_arg(_options),
                                              found),
                               DFailureKind::query,
                               "aggregate");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return DBufferedResultSet(std::move(found));
               });
}

/*
DMongoConnection::find_one_and_update
  No document is the layer's D_DB_NOT_FOUND, the write made all the same,
so what changed is recorded either way.
*/
DResult<std::optional<std::string>>
DMongoConnection::find_one_and_update(
    const std::string& _collection,
    const std::string& _filter,
    const std::string& _update,
    const std::string& _options
)
{
    return this->run_guarded(
        [this, &_collection, &_filter, &_update, &_options]()
            -> DResult<std::optional<std::string>>
        {
            face::DRows found;

            DResult<void> clean = refuse_nuls("find_one_and_update",
                                              _collection,
                                              "the collection",
                                              _filter,
                                              "the filter",
                                              _update,
                                              "the update",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            const int result = m_db.find_one_and_update(face::DStringArg(),
                                                        _collection,
                                                        optional_arg(_filter),
                                                        _update,
                                                        optional_arg(_options),
                                                        found);

            return m_modified(result,
                              found,
                              "find_one_and_update");
        });
}

/*
DMongoConnection::find_one_and_replace
  The face's find_one_and_replace, under run_guarded, once no text given holds
a NUL, which would end it short.
*/
DResult<std::optional<std::string>>
DMongoConnection::find_one_and_replace(
    const std::string& _collection,
    const std::string& _filter,
    const std::string& _replacement,
    const std::string& _options
)
{
    return this->run_guarded(
        [this, &_collection, &_filter, &_replacement, &_options]()
            -> DResult<std::optional<std::string>>
        {
            face::DRows found;

            DResult<void> clean = refuse_nuls("find_one_and_replace",
                                              _collection,
                                              "the collection",
                                              _filter,
                                              "the filter",
                                              _replacement,
                                              "the replacement",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            const int result = m_db.find_one_and_replace(face::DStringArg(),
                                                         _collection,
                                                         optional_arg(_filter),
                                                         _replacement,
                                                         optional_arg(_options),
                                                         found);

            return m_modified(result,
                              found,
                              "find_one_and_replace");
        });
}

/*
DMongoConnection::find_one_and_delete
  The face's find_one_and_delete, under run_guarded, once no text given holds
a NUL, which would end it short.
*/
DResult<std::optional<std::string>>
DMongoConnection::find_one_and_delete(
    const std::string& _collection,
    const std::string& _filter,
    const std::string& _options
)
{
    return this->run_guarded(
        [this, &_collection, &_filter, &_options]()
            -> DResult<std::optional<std::string>>
        {
            face::DRows found;

            DResult<void> clean = refuse_nuls("find_one_and_delete",
                                              _collection,
                                              "the collection",
                                              _filter,
                                              "the filter",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            const int result = m_db.find_one_and_delete(face::DStringArg(),
                                                        _collection,
                                                        optional_arg(_filter),
                                                        optional_arg(_options),
                                                        found);

            return m_modified(result,
                              found,
                              "find_one_and_delete");
        });
}

/*
DMongoConnection::bulk_write
  The layer counts what went in before a failure, which is not undone; the
count is recorded as what changed, the failure then returned.
*/
DResult<DMongoWriteResult>
DMongoConnection::bulk_write(
    const std::string& _collection,
    const std::string& _operations,
    bool               _ordered,
    const std::string& _options
)
{
    return this->run_guarded(
        [this, &_collection, &_operations, _ordered, &_options]()
            -> DResult<DMongoWriteResult>
        {
            struct dj_mongodb_write_counts counts = { 0, 0, 0, 0, 0 };

            DResult<void> clean = refuse_nuls("bulk_write",
                                              _collection,
                                              "the collection",
                                              _operations,
                                              "the operations",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            const int result = m_db.bulk_write(
                face::DStringArg(),
                _collection,
                _operations,
                (_ordered) ? 0u : static_cast<unsigned>(D_MONGODB_UNORDERED),
                optional_arg(_options),
                counts);

            m_wrote();

            DResult<void> done = m_check(result,
                                         DFailureKind::query,
                                         "bulk_write");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return result_of(counts);
        });
}

/*
DMongoConnection::client_bulk_write
  The face's client_bulk_write, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<DMongoWriteResult>
DMongoConnection::client_bulk_write(
    const std::string& _operations,
    bool               _ordered,
    const std::string& _options
)
{
    return this->run_guarded(
        [this, &_operations, _ordered, &_options]()
            -> DResult<DMongoWriteResult>
        {
            struct dj_mongodb_write_counts counts = { 0, 0, 0, 0, 0 };

            DResult<void> clean = refuse_nuls("client_bulk_write",
                                              _operations,
                                              "the operations",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            const int result = m_db.client_bulk_write(
                _operations,
                (_ordered) ? 0u : static_cast<unsigned>(D_MONGODB_UNORDERED),
                optional_arg(_options),
                counts);

            m_wrote();

            DResult<void> done = m_check(result,
                                         DFailureKind::query,
                                         "client_bulk_write");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return result_of(counts);
        });
}

// 6.4.1.2  Cursors and change streams
/*
DMongoConnection::find_cursor
  The face's find_cursor, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<std::unique_ptr<DMongoCursor>>
DMongoConnection::find_cursor(
    const std::string& _collection,
    const std::string& _filter,
    const std::string& _options
)
{
    return this->run_guarded(
               [this, &_collection, &_filter, &_options]()
                   -> DResult<std::unique_ptr<DMongoCursor>>
               {
                   face::DMongodbCursor opened;

                   DResult<void> clean = refuse_nuls("find_cursor",
                                                     _collection,
                                                     "the collection",
                                                     _filter,
                                                     "the filter",
                                                     _options,
                                                     "the options");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.find_cursor(face::DStringArg(),
                                                _collection,
                                                optional_arg(_filter),
                                                optional_arg(_options),
                                                opened),
                               DFailureKind::query,
                               "find_cursor");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return m_cursor(std::move(opened));
               });
}

/*
DMongoConnection::aggregate_cursor
  The face's aggregate_cursor, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<std::unique_ptr<DMongoCursor>>
DMongoConnection::aggregate_cursor(
    const std::string& _collection,
    const std::string& _pipeline,
    const std::string& _options
)
{
    return this->run_guarded(
               [this, &_collection, &_pipeline, &_options]()
                   -> DResult<std::unique_ptr<DMongoCursor>>
               {
                   face::DMongodbCursor opened;

                   DResult<void> clean = refuse_nuls("aggregate_cursor",
                                                     _collection,
                                                     "the collection",
                                                     _pipeline,
                                                     "the pipeline",
                                                     _options,
                                                     "the options");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.aggregate_cursor(face::DStringArg(),
                                                     optional_arg(_collection),
                                                     _pipeline,
                                                     optional_arg(_options),
                                                     opened),
                               DFailureKind::query,
                               "aggregate_cursor");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return m_cursor(std::move(opened));
               });
}

/*
DMongoConnection::command_cursor
  The face's command_cursor, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<std::unique_ptr<DMongoCursor>>
DMongoConnection::command_cursor(
    const std::string& _command
)
{
    return this->run_guarded(
        [this, &_command]() -> DResult<std::unique_ptr<DMongoCursor>>
        {
            face::DMongodbCursor opened;

            DResult<void> clean = refuse_nuls("command_cursor",
                                              _command,
                                              "the command");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done = m_check(m_db.command_cursor(face::DStringArg(),
                                                             _command,
                                                             opened),
                                         DFailureKind::query,
                                         "command_cursor");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return m_cursor(std::move(opened));
        });
}

/*
DMongoConnection::watch_collection
  The face's watch_collection, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<std::unique_ptr<DMongoChangeStream>>
DMongoConnection::watch_collection(
    const std::string& _collection,
    const std::string& _pipeline,
    const std::string& _options
)
{
    return this->run_guarded(
               [this, &_collection, &_pipeline, &_options]()
                   -> DResult<std::unique_ptr<DMongoChangeStream>>
               {
                   face::DMongodbChangeStream opened;

                   DResult<void> clean = refuse_nuls("watch_collection",
                                                     _collection,
                                                     "the collection",
                                                     _pipeline,
                                                     "the pipeline",
                                                     _options,
                                                     "the options");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.watch_collection(face::DStringArg(),
                                                     _collection,
                                                     optional_arg(_pipeline),
                                                     optional_arg(_options),
                                                     opened),
                               DFailureKind::query,
                               "watch_collection");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return m_stream(std::move(opened));
               });
}

/*
DMongoConnection::watch_database
  The face's watch_database, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<std::unique_ptr<DMongoChangeStream>>
DMongoConnection::watch_database(
    const std::string& _pipeline,
    const std::string& _options
)
{
    return this->run_guarded(
               [this, &_pipeline, &_options]()
                   -> DResult<std::unique_ptr<DMongoChangeStream>>
               {
                   face::DMongodbChangeStream opened;

                   DResult<void> clean = refuse_nuls("watch_database",
                                                     _pipeline,
                                                     "the pipeline",
                                                     _options,
                                                     "the options");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.watch_database(face::DStringArg(),
                                                   optional_arg(_pipeline),
                                                   optional_arg(_options),
                                                   opened),
                               DFailureKind::query,
                               "watch_database");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return m_stream(std::move(opened));
               });
}

/*
DMongoConnection::watch_deployment
  The face's watch_deployment, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<std::unique_ptr<DMongoChangeStream>>
DMongoConnection::watch_deployment(
    const std::string& _pipeline,
    const std::string& _options
)
{
    return this->run_guarded(
               [this, &_pipeline, &_options]()
                   -> DResult<std::unique_ptr<DMongoChangeStream>>
               {
                   face::DMongodbChangeStream opened;

                   DResult<void> clean = refuse_nuls("watch_deployment",
                                                     _pipeline,
                                                     "the pipeline",
                                                     _options,
                                                     "the options");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.watch_deployment(optional_arg(_pipeline),
                                                     optional_arg(_options),
                                                     opened),
                               DFailureKind::query,
                               "watch_deployment");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return m_stream(std::move(opened));
               });
}

// 6.4.1.3  Databases, collections, views and indexes
/*
DMongoConnection::has_database
  The face's has_database_s, under ask_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<bool>
DMongoConnection::has_database(
    const std::string& _name
) const
{
    return this->ask_guarded(
               [this, &_name]() -> DResult<bool>
               {
                   bool exists = false;

                   DResult<void> clean = refuse_nuls("has_database",
                                                     _name,
                                                     "the name");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done = m_check(m_db.has_database_s(_name,
                                                                    exists),
                                                DFailureKind::query,
                                                "has_database");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return exists;
               });
}

/*
DMongoConnection::drop_database
  The face's drop_database, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<void>
DMongoConnection::drop_database(
    const std::string& _name,
    bool               _if_exists
)
{
    return this->run_guarded(
        [this, &_name, _if_exists]() -> DResult<void>
        {
            DResult<void> clean = refuse_nuls("drop_database",
                                              _name,
                                              "the name");

            // text the layer reads whole
            if (!clean)
            {
                return clean;
            }

            return m_check(m_db.drop_database(_name,
                                              (_if_exists) ? D_DB_IF_EXISTS
                                                           : 0u),
                           DFailureKind::query,
                           "drop_database");
        });
}

/*
DMongoConnection::list_databases
  The face's list_databases, under ask_guarded; a failure of it is a query
failure.
*/
DResult<std::vector<std::string>>
DMongoConnection::list_databases() const
{
    return this->ask_guarded(
               [this]() -> DResult<std::vector<std::string>>
               {
                   std::vector<std::string> names;

                   DResult<void> done = m_check(m_db.list_databases(names),
                                                DFailureKind::query,
                                                "list_databases");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return names;
               });
}

/*
DMongoConnection::use_database
  The layer checks the name as the server would at the first operation;
the configuration names the database from then on, for a reconnect.
*/
DResult<void>
DMongoConnection::use_database(
    const std::string& _name
)
{
    DResult<void> used =
        this->run_guarded([this, &_name]() -> DResult<void>
                          {
                              DResult<void> clean = refuse_nuls("use_database",
                                                                _name,
                                                                "the name");

                              // text the layer reads whole
                              if (!clean)
                              {
                                  return clean;
                              }

                              return m_check(m_db.use_database(_name),
                                             DFailureKind::query,
                                             "use_database");
                          });

    // the configuration's, once the layer took it
    if (used)
    {
        this->m_config.m_database = _name;
    }

    return used;
}

/*
DMongoConnection::has_collection
  The face's has_collection_s, under ask_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<bool>
DMongoConnection::has_collection(
    const std::string& _name
) const
{
    return this->ask_guarded(
               [this, &_name]() -> DResult<bool>
               {
                   bool exists = false;

                   DResult<void> clean = refuse_nuls("has_collection",
                                                     _name,
                                                     "the name");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.has_collection_s(face::DStringArg(),
                                                     _name,
                                                     exists),
                               DFailureKind::query,
                               "has_collection");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return exists;
               });
}

/*
DMongoConnection::create_collection
  The face's create_collection, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<void>
DMongoConnection::create_collection(
    const std::string& _name,
    const std::string& _options,
    bool               _if_not_exists
)
{
    return this->run_guarded(
        [this, &_name, &_options, _if_not_exists]() -> DResult<void>
        {
            DResult<void> clean = refuse_nuls("create_collection",
                                              _name,
                                              "the name",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return clean;
            }

            return m_check(m_db.create_collection(
                               face::DStringArg(),
                               _name,
                               optional_arg(_options),
                               (_if_not_exists) ? D_DB_IF_NOT_EXISTS : 0u),
                           DFailureKind::query,
                           "create_collection");
        });
}

/*
DMongoConnection::drop_collection
  The face's drop_collection, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<void>
DMongoConnection::drop_collection(
    const std::string& _name,
    bool               _if_exists
)
{
    return this->run_guarded(
        [this, &_name, _if_exists]() -> DResult<void>
        {
            DResult<void> clean = refuse_nuls("drop_collection",
                                              _name,
                                              "the name");

            // text the layer reads whole
            if (!clean)
            {
                return clean;
            }

            return m_check(m_db.drop_collection(face::DStringArg(),
                                                _name,
                                                (_if_exists) ? D_DB_IF_EXISTS
                                                             : 0u),
                           DFailureKind::query,
                           "drop_collection");
        });
}

/*
DMongoConnection::rename_collection
  The face's rename_collection, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<void>
DMongoConnection::rename_collection(
    const std::string& _from,
    const std::string& _to,
    bool               _drop_target
)
{
    return this->run_guarded(
               [this, &_from, &_to, _drop_target]() -> DResult<void>
               {
                   DResult<void> clean = refuse_nuls("rename_collection",
                                                     _from,
                                                     "the name",
                                                     _to,
                                                     "the new name");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return clean;
                   }

                   return m_check(m_db.rename_collection(
                       face::DStringArg(),
                       _from,
                       face::DStringArg(),
                       _to,
                       (_drop_target)
                           ? static_cast<unsigned>(D_MONGODB_DROP_TARGET)
                           : 0u),
                                  DFailureKind::query,
                                  "rename_collection");
               });
}

/*
DMongoConnection::list_collections
  The face's list_collections, under ask_guarded; a failure of it is a query
failure.
*/
DResult<std::vector<std::string>>
DMongoConnection::list_collections() const
{
    return this->ask_guarded(
               [this]() -> DResult<std::vector<std::string>>
               {
                   std::vector<std::string> names;

                   DResult<void> done =
                       m_check(m_db.list_collections(face::DStringArg(),
                                                     names),
                               DFailureKind::query,
                               "list_collections");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return names;
               });
}

/*
DMongoConnection::get_collection_info
  The face's collection_info, under ask_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<std::string>
DMongoConnection::get_collection_info(
    const std::string& _name
) const
{
    return this->ask_guarded(
               [this, &_name]() -> DResult<std::string>
               {
                   std::string info;

                   DResult<void> clean = refuse_nuls("get_collection_info",
                                                     _name,
                                                     "the name");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.collection_info(face::DStringArg(),
                                                    _name,
                                                    info),
                               DFailureKind::query,
                               "get_collection_info");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return info;
               });
}

/*
DMongoConnection::has_view
  The face's has_view_s, under ask_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<bool>
DMongoConnection::has_view(
    const std::string& _name
) const
{
    return this->ask_guarded(
        [this, &_name]() -> DResult<bool>
        {
            bool exists = false;

            DResult<void> clean = refuse_nuls("has_view",
                                              _name,
                                              "the name");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done = m_check(m_db.has_view_s(face::DStringArg(),
                                                         _name,
                                                         exists),
                                         DFailureKind::query,
                                         "has_view");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return exists;
        });
}

/*
DMongoConnection::create_view
  The face's create_view, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<void>
DMongoConnection::create_view(
    const std::string& _name,
    const std::string& _source,
    const std::string& _pipeline,
    const std::string& _options,
    bool               _if_not_exists
)
{
    return this->run_guarded(
        [this, &_name, &_source, &_pipeline, &_options, _if_not_exists]()
            -> DResult<void>
        {
            DResult<void> clean = refuse_nuls("create_view",
                                              _name,
                                              "the name",
                                              _source,
                                              "the source",
                                              _pipeline,
                                              "the pipeline",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return clean;
            }

            return m_check(
                m_db.create_view(face::DStringArg(),
                                 _name,
                                 _source,
                                 _pipeline,
                                 optional_arg(_options),
                                 (_if_not_exists) ? D_DB_IF_NOT_EXISTS : 0u),
                DFailureKind::query,
                "create_view");
        });
}

/*
DMongoConnection::drop_view
  The face's drop_view, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<void>
DMongoConnection::drop_view(
    const std::string& _name,
    bool               _if_exists
)
{
    return this->run_guarded(
        [this, &_name, _if_exists]() -> DResult<void>
        {
            DResult<void> clean = refuse_nuls("drop_view",
                                              _name,
                                              "the name");

            // text the layer reads whole
            if (!clean)
            {
                return clean;
            }

            return m_check(m_db.drop_view(face::DStringArg(),
                                          _name,
                                          (_if_exists) ? D_DB_IF_EXISTS : 0u),
                           DFailureKind::query,
                           "drop_view");
        });
}

/*
DMongoConnection::list_views
  The face's list_views, under ask_guarded; a failure of it is a query
failure.
*/
DResult<std::vector<std::string>>
DMongoConnection::list_views() const
{
    return this->ask_guarded(
        [this]() -> DResult<std::vector<std::string>>
        {
            std::vector<std::string> names;

            DResult<void> done = m_check(m_db.list_views(face::DStringArg(),
                                                         names),
                                         DFailureKind::query,
                                         "list_views");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return names;
        });
}

/*
DMongoConnection::has_index
  The face's has_index_s, under ask_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<bool>
DMongoConnection::has_index(
    const std::string& _collection,
    const std::string& _name
) const
{
    return this->ask_guarded(
        [this, &_collection, &_name]() -> DResult<bool>
        {
            bool exists = false;

            DResult<void> clean = refuse_nuls("has_index",
                                              _collection,
                                              "the collection",
                                              _name,
                                              "the name");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done = m_check(m_db.has_index_s(face::DStringArg(),
                                                          _collection,
                                                          _name,
                                                          exists),
                                         DFailureKind::query,
                                         "has_index");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return exists;
        });
}

/*
DMongoConnection::create_index
  The face's create_index, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<void>
DMongoConnection::create_index(
    const std::string& _collection,
    const std::string& _name,
    const std::string& _keys,
    bool               _unique,
    const std::string& _options,
    bool               _if_not_exists
)
{
    const unsigned flags = ( (_unique) ? D_DB_UNIQUE : 0u ) |
                           ( (_if_not_exists) ? D_DB_IF_NOT_EXISTS : 0u );

    return this->run_guarded(
               [this, &_collection, &_name, &_keys, &_options, flags]()
                   -> DResult<void>
               {
                   DResult<void> clean = refuse_nuls("create_index",
                                                     _collection,
                                                     "the collection",
                                                     _name,
                                                     "the name",
                                                     _keys,
                                                     "the keys",
                                                     _options,
                                                     "the options");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return clean;
                   }

                   return m_check(m_db.create_index(face::DStringArg(),
                                                    _collection,
                                                    _name,
                                                    _keys,
                                                    optional_arg(_options),
                                                    flags),
                                  DFailureKind::query,
                                  "create_index");
               });
}

/*
DMongoConnection::drop_index
  The face's drop_index, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<void>
DMongoConnection::drop_index(
    const std::string& _collection,
    const std::string& _name,
    bool               _if_exists
)
{
    return this->run_guarded(
        [this, &_collection, &_name, _if_exists]() -> DResult<void>
        {
            DResult<void> clean = refuse_nuls("drop_index",
                                              _collection,
                                              "the collection",
                                              _name,
                                              "the name");

            // text the layer reads whole
            if (!clean)
            {
                return clean;
            }

            return m_check(m_db.drop_index(face::DStringArg(),
                                           _collection,
                                           _name,
                                           (_if_exists) ? D_DB_IF_EXISTS : 0u),
                           DFailureKind::query,
                           "drop_index");
        });
}

/*
DMongoConnection::list_indexes
  The face's list_indexes, under ask_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<std::vector<std::string>>
DMongoConnection::list_indexes(
    const std::string& _collection
) const
{
    return this->ask_guarded(
        [this, &_collection]() -> DResult<std::vector<std::string>>
        {
            std::vector<std::string> names;

            DResult<void> clean = refuse_nuls("list_indexes",
                                              _collection,
                                              "the collection");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done = m_check(m_db.list_indexes(face::DStringArg(),
                                                           _collection,
                                                           names),
                                         DFailureKind::query,
                                         "list_indexes");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return names;
        });
}

/*
DMongoConnection::describe_indexes
  The face's describe_indexes, under ask_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<DBufferedResultSet>
DMongoConnection::describe_indexes(
    const std::string& _collection
) const
{
    return this->ask_guarded(
               [this, &_collection]() -> DResult<DBufferedResultSet>
               {
                   face::DRows described;

                   DResult<void> clean = refuse_nuls("describe_indexes",
                                                     _collection,
                                                     "the collection");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.describe_indexes(face::DStringArg(),
                                                     _collection,
                                                     described),
                               DFailureKind::query,
                               "describe_indexes");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return DBufferedResultSet(std::move(described));
               });
}

// 6.4.1.4  Transactions
/*
DMongoConnection::begin_transaction
  The face's begin_transaction_with, under run_guarded, once no text given
holds a NUL, which would end it short; a failure of it is a transaction
failure.
*/
DResult<void>
DMongoConnection::begin_transaction(
    const std::string& _options
)
{
    return this->run_guarded(
        [this, &_options]() -> DResult<void>
        {
            DResult<void> clean = refuse_nuls("begin_transaction",
                                              _options,
                                              "the options");

            // text the layer reads whole
            if (!clean)
            {
                return clean;
            }

            return m_check(m_db.begin_transaction_with(optional_arg(_options)),
                           DFailureKind::transaction,
                           "begin_transaction");
        });
}

/*
DMongoConnection::in_failed_transaction
  The face's in_failed_transaction.
*/
bool
DMongoConnection::in_failed_transaction() const noexcept
{
    return m_db.in_failed_transaction();
}

// 6.4.1.5  GridFS
/*
DMongoConnection::gridfs_upload
  The face's gridfs_upload, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<std::string>
DMongoConnection::gridfs_upload(
    const std::string&                  _filename,
    const std::vector<re_std::uint8_t>& _data,
    const std::string&                  _metadata,
    const std::string&                  _bucket
)
{
    return this->run_guarded(
        [this, &_filename, &_data, &_metadata, &_bucket]()
            -> DResult<std::string>
        {
            std::string id;

            DResult<void> clean = refuse_nuls("gridfs_upload",
                                              _filename,
                                              "the file name",
                                              _metadata,
                                              "the metadata",
                                              _bucket,
                                              "the bucket");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            DResult<void> done =
                m_check(m_db.gridfs_upload(face::DStringArg(),
                                           optional_arg(_bucket),
                                           _filename,
                                           (_data.empty()) ? nullptr
                                                           : _data.data(),
                                           _data.size(),
                                           optional_arg(_metadata),
                                           id),
                        DFailureKind::query,
                        "gridfs_upload");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return id;
        });
}

/*
DMongoConnection::gridfs_upload_file
  The face's gridfs_upload_file, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<std::string>
DMongoConnection::gridfs_upload_file(
    const std::string& _filename,
    const std::string& _path,
    const std::string& _metadata,
    const std::string& _bucket
)
{
    return this->run_guarded(
               [this, &_filename, &_path, &_metadata, &_bucket]()
                   -> DResult<std::string>
               {
                   std::string id;

                   DResult<void> clean = refuse_nuls("gridfs_upload_file",
                                                     _filename,
                                                     "the file name",
                                                     _path,
                                                     "the path",
                                                     _metadata,
                                                     "the metadata",
                                                     _bucket,
                                                     "the bucket");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.gridfs_upload_file(face::DStringArg(),
                                                       optional_arg(_bucket),
                                                       _filename,
                                                       _path,
                                                       optional_arg(_metadata),
                                                       id),
                               DFailureKind::query,
                               "gridfs_upload_file");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return id;
               });
}

/*
DMongoConnection::gridfs_download
  The layer's bytes are copied out and released at once; a std::vector
that cannot grow leaves them released all the same.
*/
DResult<std::vector<re_std::uint8_t>>
DMongoConnection::gridfs_download(
    const std::string& _id,
    const std::string& _bucket
)
{
    return this->run_guarded(
               [this, &_id, &_bucket]() -> DResult<std::vector<re_std::uint8_t>>
               {
                   void*       data = nullptr;
                   std::size_t size = 0u;

                   DResult<void> clean = refuse_nuls("gridfs_download",
                                                     _id,
                                                     "the _id",
                                                     _bucket,
                                                     "the bucket");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.gridfs_download(face::DStringArg(),
                                                    optional_arg(_bucket),
                                                    _id,
                                                    data,
                                                    size),
                               DFailureKind::query,
                               "gridfs_download");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   std::unique_ptr<void, void (*)(void*)> held(data,
                                                               &d_db_free);
                   const re_std::uint8_t* const           bytes =
                       static_cast<const re_std::uint8_t*>(held.get());

                   return (size == 0u)
                              ? std::vector<re_std::uint8_t>()
                              : std::vector<re_std::uint8_t>(bytes,
                                                             bytes + size);
               });
}

/*
DMongoConnection::gridfs_download_file
  The face's gridfs_download_file, under run_guarded, once no text given holds
a NUL, which would end it short; a failure of it is a query failure.
*/
DResult<void>
DMongoConnection::gridfs_download_file(
    const std::string& _id,
    const std::string& _path,
    const std::string& _bucket
)
{
    return this->run_guarded(
        [this, &_id, &_path, &_bucket]() -> DResult<void>
        {
            DResult<void> clean = refuse_nuls("gridfs_download_file",
                                              _id,
                                              "the _id",
                                              _path,
                                              "the path",
                                              _bucket,
                                              "the bucket");

            // text the layer reads whole
            if (!clean)
            {
                return clean;
            }

            return m_check(m_db.gridfs_download_file(face::DStringArg(),
                                                     optional_arg(_bucket),
                                                     _id,
                                                     _path),
                           DFailureKind::query,
                           "gridfs_download_file");
        });
}

/*
DMongoConnection::gridfs_delete
  The face's gridfs_delete, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<void>
DMongoConnection::gridfs_delete(
    const std::string& _id,
    const std::string& _bucket
)
{
    return this->run_guarded(
               [this, &_id, &_bucket]() -> DResult<void>
               {
                   DResult<void> clean = refuse_nuls("gridfs_delete",
                                                     _id,
                                                     "the _id",
                                                     _bucket,
                                                     "the bucket");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return clean;
                   }

                   return m_check(m_db.gridfs_delete(face::DStringArg(),
                                                     optional_arg(_bucket),
                                                     _id),
                                  DFailureKind::query,
                                  "gridfs_delete");
               });
}

/*
DMongoConnection::gridfs_find_id
  The face's gridfs_find_id, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<std::optional<std::string>>
DMongoConnection::gridfs_find_id(
    const std::string& _filename,
    const std::string& _bucket
)
{
    return this->run_guarded(
        [this, &_filename, &_bucket]() -> DResult<std::optional<std::string>>
        {
            std::string id;

            DResult<void> clean = refuse_nuls("gridfs_find_id",
                                              _filename,
                                              "the file name",
                                              _bucket,
                                              "the bucket");

            // text the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            const int result = m_db.gridfs_find_id(face::DStringArg(),
                                                   optional_arg(_bucket),
                                                   _filename,
                                                   id);

            // no file of the name
            if (result == D_DB_NOT_FOUND)
            {
                return std::nullopt;
            }

            DResult<void> done = m_check(result,
                                         DFailureKind::query,
                                         "gridfs_find_id");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return id;
        });
}

/*
DMongoConnection::gridfs_find
  The face's gridfs_find, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<DBufferedResultSet>
DMongoConnection::gridfs_find(
    const std::string& _filter,
    const std::string& _options,
    const std::string& _bucket
)
{
    return this->run_guarded(
               [this, &_filter, &_options, &_bucket]()
                   -> DResult<DBufferedResultSet>
               {
                   face::DRows found;

                   DResult<void> clean = refuse_nuls("gridfs_find",
                                                     _filter,
                                                     "the filter",
                                                     _options,
                                                     "the options",
                                                     _bucket,
                                                     "the bucket");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.gridfs_find(face::DStringArg(),
                                                optional_arg(_bucket),
                                                optional_arg(_filter),
                                                optional_arg(_options),
                                                found),
                               DFailureKind::query,
                               "gridfs_find");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return DBufferedResultSet(std::move(found));
               });
}

// 6.4.1.6  Upkeep
/*
DMongoConnection::get_collection_size
  The face's collection_size, under ask_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<re_std::int64_t>
DMongoConnection::get_collection_size(
    const std::string& _collection
) const
{
    return this->ask_guarded(
               [this, &_collection]() -> DResult<re_std::int64_t>
               {
                   re_std::int64_t bytes = 0;

                   DResult<void> clean = refuse_nuls("get_collection_size",
                                                     _collection,
                                                     "the collection");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done =
                       m_check(m_db.collection_size(face::DStringArg(),
                                                    _collection,
                                                    bytes),
                               DFailureKind::query,
                               "get_collection_size");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return bytes;
               });
}

/*
DMongoConnection::get_database_size
  The face's database_size, under ask_guarded; a failure of it is a query
failure.
*/
DResult<re_std::int64_t>
DMongoConnection::get_database_size() const
{
    return this->ask_guarded(
        [this]() -> DResult<re_std::int64_t>
        {
            re_std::int64_t bytes = 0;

            DResult<void> done = m_check(m_db.database_size(face::DStringArg(),
                                                            bytes),
                                         DFailureKind::query,
                                         "get_database_size");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return bytes;
        });
}

/*
DMongoConnection::compact
  The face's compact, under run_guarded, once no text given holds a NUL, which
would end it short; a failure of it is a query failure.
*/
DResult<void>
DMongoConnection::compact(
    const std::string& _collection
)
{
    return this->run_guarded(
               [this, &_collection]() -> DResult<void>
               {
                   DResult<void> clean = refuse_nuls("compact",
                                                     _collection,
                                                     "the collection");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return clean;
                   }

                   return m_check(m_db.compact(face::DStringArg(),
                                               _collection),
                                  DFailureKind::query,
                                  "compact");
               });
}

/*
DMongoConnection::validate
  The face's validate, under ask_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<DMongoValidation>
DMongoConnection::validate(
    const std::string& _collection,
    bool               _full
) const
{
    return this->ask_guarded(
               [this, &_collection, _full]() -> DResult<DMongoValidation>
               {
                   DMongoValidation found;

                   DResult<void> clean = refuse_nuls("validate",
                                                     _collection,
                                                     "the collection");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   DResult<void> done = m_check(m_db.validate(
                       face::DStringArg(),
                       _collection,
                       (_full)
                           ? static_cast<unsigned>(D_MONGODB_VALIDATE_FULL)
                           : 0u,
                       found.m_valid,
                       found.m_report),
                                                DFailureKind::query,
                                                "validate");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return found;
               });
}

// 6.4.1.7  Settings
/*
DMongoConnection::set_read_concern
  "" is the layer's NULL: the deployment's own default.
*/
DResult<void>
DMongoConnection::set_read_concern(
    const std::string& _concern
)
{
    return this->run_guarded(
               [this, &_concern]() -> DResult<void>
               {
                   DResult<void> clean = refuse_nuls("set_read_concern",
                                                     _concern,
                                                     "the concern");

                   // text the layer reads whole
                   if (!clean)
                   {
                       return clean;
                   }

                   return m_check(m_db.set_read_concern(optional_arg(_concern)),
                                  DFailureKind::query,
                                  "set_read_concern");
               });
}

/*
DMongoConnection::set_read_concern
  The level as MongoDB's document for it, through the overload that takes one.
*/
DResult<void>
DMongoConnection::set_read_concern(
    DMongoReadConcern _level
)
{
    return set_read_concern(std::string("{\"level\": \"") +
                            read_concern_name(_level) + "\"}");
}

/*
DMongoConnection::get_read_concern
  The face's get_read_concern, under ask_guarded; a failure of it is a query
failure.
*/
DResult<std::string>
DMongoConnection::get_read_concern() const
{
    return this->ask_guarded(
               [this]() -> DResult<std::string>
               {
                   std::string concern;

                   DResult<void> done = m_check(m_db.get_read_concern(concern),
                                                DFailureKind::query,
                                                "get_read_concern");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return concern;
               });
}

/*
DMongoConnection::set_write_concern
  The face's set_write_concern, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<void>
DMongoConnection::set_write_concern(
    const std::string& _concern
)
{
    return this->run_guarded(
        [this, &_concern]() -> DResult<void>
        {
            DResult<void> clean = refuse_nuls("set_write_concern",
                                              _concern,
                                              "the concern");

            // text the layer reads whole
            if (!clean)
            {
                return clean;
            }

            return m_check(m_db.set_write_concern(optional_arg(_concern)),
                           DFailureKind::query,
                           "set_write_concern");
        });
}

/*
DMongoConnection::set_write_concern
  The concern as MongoDB's document for it, through the overload that takes
one.
*/
DResult<void>
DMongoConnection::set_write_concern(
    DMongoWriteConcern _concern
)
{
    return set_write_concern((_concern == DMongoWriteConcern::majority)
                                 ? std::string("{\"w\": \"majority\"}")
                                 : std::string("{\"w\": 1}"));
}

/*
DMongoConnection::get_write_concern
  The face's get_write_concern, under ask_guarded; a failure of it is a query
failure.
*/
DResult<std::string>
DMongoConnection::get_write_concern() const
{
    return this->ask_guarded(
               [this]() -> DResult<std::string>
               {
                   std::string concern;

                   DResult<void> done = m_check(m_db.get_write_concern(concern),
                                                DFailureKind::query,
                                                "get_write_concern");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return concern;
               });
}

/*
DMongoConnection::set_read_preference
  The face's set_read_preference, under run_guarded, once no text given holds
a NUL, which would end it short; a failure of it is a query failure.
*/
DResult<void>
DMongoConnection::set_read_preference(
    const std::string& _preference
)
{
    return this->run_guarded(
        [this, &_preference]() -> DResult<void>
        {
            DResult<void> clean = refuse_nuls("set_read_preference",
                                              _preference,
                                              "the preference");

            // text the layer reads whole
            if (!clean)
            {
                return clean;
            }

            return m_check(m_db.set_read_preference(optional_arg(_preference)),
                           DFailureKind::query,
                           "set_read_preference");
        });
}

/*
DMongoConnection::set_read_preference
  The mode as MongoDB's document for it, through the overload that takes one.
*/
DResult<void>
DMongoConnection::set_read_preference(
    DMongoReadPreference _mode
)
{
    return set_read_preference(std::string("{\"mode\": \"") +
                               read_preference_name(_mode) + "\"}");
}

/*
DMongoConnection::get_read_preference
  The face's get_read_preference, under ask_guarded; a failure of it is a
query failure.
*/
DResult<std::string>
DMongoConnection::get_read_preference() const
{
    return this->ask_guarded(
        [this]() -> DResult<std::string>
        {
            std::string preference;

            DResult<void> done = m_check(m_db.get_read_preference(preference),
                                         DFailureKind::query,
                                         "get_read_preference");

            if (!done)
            {
                return internal::fail(std::move(done.error()));
            }

            return preference;
        });
}

/*
DMongoConnection::set_document_format
  The face's set_document_format, under run_guarded; a failure of it is a
query failure.
*/
DResult<void>
DMongoConnection::set_document_format(
    DMongoDocumentFormat _format
)
{
    return this->run_guarded(
               [this, _format]() -> DResult<void>
               {
                   const enum dj_mongodb_document_format format =
                       static_cast<enum dj_mongodb_document_format>(_format);

                   return m_check(m_db.set_document_format(format),
                                  DFailureKind::query,
                                  "set_document_format");
               });
}

/*
DMongoConnection::get_document_format
  The face's get_document_format, as a DMongoDocumentFormat, whose enumerators
are the layer's.
*/
DMongoDocumentFormat
DMongoConnection::get_document_format() const noexcept
{
    return static_cast<DMongoDocumentFormat>(m_db.get_document_format());
}

/*
DMongoConnection::set_max_time_ms
  The face's set_max_time_ms, under run_guarded; a failure of it is a query
failure.
*/
DResult<void>
DMongoConnection::set_max_time_ms(
    re_std::int64_t _milliseconds
)
{
    return this->run_guarded(
               [this, _milliseconds]() -> DResult<void>
               {
                   return m_check(m_db.set_max_time_ms(_milliseconds),
                                  DFailureKind::query,
                                  "set_max_time_ms");
               });
}

/*
DMongoConnection::get_max_time_ms
  The face's get_max_time_ms.
*/
re_std::int64_t
DMongoConnection::get_max_time_ms() const noexcept
{
    return m_db.get_max_time_ms();
}

// 6.4.1.8  The server, the driver and errors
/*
DMongoConnection::server_version_number
  The face's server_version_number.
*/
unsigned long
DMongoConnection::server_version_number() const noexcept
{
    return m_db.server_version_number();
}

/*
DMongoConnection::server_at_least
  The face's server_at_least.
*/
bool
DMongoConnection::server_at_least(
    unsigned _major,
    unsigned _minor,
    unsigned _patch
) const noexcept
{
    return m_db.server_at_least(_major,
                                _minor,
                                _patch);
}

/*
DMongoConnection::server_wire_version
  The face's server_wire_version.
*/
int
DMongoConnection::server_wire_version() const noexcept
{
    return m_db.server_wire_version();
}

/*
DMongoConnection::get_server_topology
  The face's server_topology, as a DMongoTopology, whose enumerators are the
layer's.
*/
DMongoTopology
DMongoConnection::get_server_topology() const noexcept
{
    return static_cast<DMongoTopology>(m_db.server_topology());
}

/*
DMongoConnection::get_replica_set_name
  A server that is in no replica set has no name, and reads as empty.
*/
std::string
DMongoConnection::get_replica_set_name() const
{
    const char* const name = m_db.server_replica_set();

    return (name) ? name
                  : "";
}

/*
DMongoConnection::supports_transactions
  m_supports of D_MONGODB_FEATURE_TRANSACTIONS.
*/
bool
DMongoConnection::supports_transactions() const noexcept
{
    return m_supports(D_MONGODB_FEATURE_TRANSACTIONS);
}

/*
DMongoConnection::supports_change_streams
  m_supports of D_MONGODB_FEATURE_CHANGE_STREAMS.
*/
bool
DMongoConnection::supports_change_streams() const noexcept
{
    return m_supports(D_MONGODB_FEATURE_CHANGE_STREAMS);
}

/*
DMongoConnection::supports_time_series
  m_supports of D_MONGODB_FEATURE_TIME_SERIES.
*/
bool
DMongoConnection::supports_time_series() const noexcept
{
    return m_supports(D_MONGODB_FEATURE_TIME_SERIES);
}

/*
DMongoConnection::supports_clustered_collections
  m_supports of D_MONGODB_FEATURE_CLUSTERED.
*/
bool
DMongoConnection::supports_clustered_collections() const noexcept
{
    return m_supports(D_MONGODB_FEATURE_CLUSTERED);
}

/*
DMongoConnection::supports_stable_api
  m_supports of D_MONGODB_FEATURE_STABLE_API.
*/
bool
DMongoConnection::supports_stable_api() const noexcept
{
    return m_supports(D_MONGODB_FEATURE_STABLE_API);
}

/*
DMongoConnection::supports_snapshot_reads
  m_supports of D_MONGODB_FEATURE_SNAPSHOT_READS.
*/
bool
DMongoConnection::supports_snapshot_reads() const noexcept
{
    return m_supports(D_MONGODB_FEATURE_SNAPSHOT_READS);
}

/*
DMongoConnection::supports_pre_post_images
  m_supports of D_MONGODB_FEATURE_PRE_POST_IMAGES.
*/
bool
DMongoConnection::supports_pre_post_images() const noexcept
{
    return m_supports(D_MONGODB_FEATURE_PRE_POST_IMAGES);
}

/*
DMongoConnection::supports_bulk_write
  m_supports of D_MONGODB_FEATURE_BULK_WRITE.
*/
bool
DMongoConnection::supports_bulk_write() const noexcept
{
    return m_supports(D_MONGODB_FEATURE_BULK_WRITE);
}

/*
DMongoConnection::supports_hidden_indexes
  m_supports of D_MONGODB_FEATURE_HIDDEN_INDEXES.
*/
bool
DMongoConnection::supports_hidden_indexes() const noexcept
{
    return m_supports(D_MONGODB_FEATURE_HIDDEN_INDEXES);
}

/*
DMongoConnection::supports_wildcard_indexes
  m_supports of D_MONGODB_FEATURE_WILDCARD_INDEXES.
*/
bool
DMongoConnection::supports_wildcard_indexes() const noexcept
{
    return m_supports(D_MONGODB_FEATURE_WILDCARD_INDEXES);
}

/*
DMongoConnection::get_client_version
  The face's client_version, which needs no connection.
*/
std::string
DMongoConnection::get_client_version()
{
    return face::DMongodb::client_version();
}

/*
DMongoConnection::get_client_version_number
  The face's client_version_number, which needs no connection.
*/
unsigned long
DMongoConnection::get_client_version_number() noexcept
{
    return face::DMongodb::client_version_number();
}

/*
DMongoConnection::get_bson_version
  The face's bson_version, which needs no connection.
*/
std::string
DMongoConnection::get_bson_version()
{
    return face::DMongodb::bson_version();
}

/*
DMongoConnection::set_log_level
  The driver's setting, not a connection's, so no handle holds the failure's
words.
*/
DResult<void>
DMongoConnection::set_log_level(
    int _level
)
{
    const int result = face::DMongodb::set_log_level(_level);

    // no handle holds the failure's words
    if (result != 0)
    {
        return internal::fail(DMongodbLayer::fail(nullptr,
                                                  DFailureKind::query,
                                                  "set_log_level",
                                                  result));
    }

    return DResult<void>();
}

/*
DMongoConnection::get_log_level
  The face's get_log_level, which needs no connection.
*/
int
DMongoConnection::get_log_level() noexcept
{
    return face::DMongodb::get_log_level();
}

/*
DMongoConnection::get_error_name
  A failure without a name, or none, reads as empty.
*/
std::string
DMongoConnection::get_error_name() const
{
    const char* const name = m_db.error_name();

    return (name) ? name
                  : "";
}

/*
DMongoConnection::has_error_label
  The label is refused when it holds a NUL, since the layer reads it as a C
string.
*/
DResult<bool>
DMongoConnection::has_error_label(
    const std::string& _label
) const
{
    DResult<void> clean = internal::refuse_nul(_label,
                                               "has_error_label",
                                               "the label");

    // a label the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    return m_db.error_has_label(_label);
}

/*
DMongoConnection::get_error_reply
  No reply, or no handle, is nothing; only memory running out is a failure.
*/
DResult<std::optional<std::string>>
DMongoConnection::get_error_reply() const
{
    std::string reply;
    const int   result = m_db.error_reply(reply);

    // no reply, or no handle
    if ( (result == D_DB_NOT_FOUND)         ||
         (result == D_DB_INVALID_ARGUMENT)  ||
         (result == D_DB_UNSUPPORTED) )
    {
        return std::optional<std::string>();
    }

    DResult<void> read = m_check(result,
                                 DFailureKind::query,
                                 "get_error_reply");

    if (!read)
    {
        return internal::fail(std::move(read.error()));
    }

    return std::optional<std::string>(std::move(reply));
}

/*
DMongoConnection::get_last_inserted_id
  The face's last_insert_id, under ask_guarded; a failure of it is a query
failure.
*/
DResult<std::optional<std::string>>
DMongoConnection::get_last_inserted_id() const
{
    return this->ask_guarded(
               [this]() -> DResult<std::optional<std::string>>
               {
                   std::string id;
                   const int   result = m_db.last_insert_id(id);

                   // no new document yet
                   if (result == D_DB_NOT_FOUND)
                   {
                       return std::nullopt;
                   }

                   DResult<void> done = m_check(result,
                                                DFailureKind::query,
                                                "get_last_inserted_id");

                   if (!done)
                   {
                       return internal::fail(std::move(done.error()));
                   }

                   return id;
               });
}

/*
DMongoConnection::get_native_client
  The face's native.
*/
void*
DMongoConnection::get_native_client() const noexcept
{
    return m_db.native();
}

/*
DMongoConnection::get_mongo_config
  base is the connection's generic configuration, which connect(config) and
use_database change; the copy kept here is only what was last set or
connected with.
*/
DMongoConnectConfig
DMongoConnection::get_mongo_config() const
{
    DMongoConnectConfig config = m_mongo_config;

    config.m_base = this->m_config;

    return config;
}

/*
DMongoConnection::set_mongo_config
  Kept for the next connection made; the one that is open does not change.
*/
void
DMongoConnection::set_mongo_config(
    const DMongoConnectConfig& _config
)
{
    m_mongo_config = _config;
    this->m_config = _config.m_base;

    return;
}

/*
DMongoConnection::get_face
  The face itself, for what it can do and this class does not.
*/
face::DMongodb&
DMongoConnection::get_face() noexcept
{
    return m_db;
}

/*
DMongoConnection::get_face
  The face itself, for what it can do and this class does not.
*/
const face::DMongodb&
DMongoConnection::get_face() const noexcept
{
    return m_db;
}

// hooks
/*
DMongoConnection::connect_impl
  The handle is made in a face of its own - from the configuration, or
over the client adopt() handed in - and the object takes it only once it
is open, so that a failure leaves the old state and the new handle closed.
The current database, which a connection string may name, is the
configuration's from then on.
*/
DResult<void>
DMongoConnection::connect_impl()
{
    face::DMongodb opened;

    m_mongo_config.m_base = this->m_config;

    // a client of the program's, or the configuration's
    if (m_adopting.has_value())
    {
        const int result = opened.adopt(m_adopting->m_native,
                                        m_adopting->m_owned);

        if (result != 0)
        {
            return internal::fail(DMongodbLayer::fail(nullptr,
                                                      DFailureKind::connection,
                                                      "adopt",
                                                      result));
        }
    }
    else
    {
        DResult<void> made = m_connect(opened);

        if (!made)
        {
            return made;
        }
    }

    std::string current;

    // the database the handle is in, where it is in one
    if ( (opened.current_database(current) == 0) &&
         (!current.empty()) )
    {
        this->m_config.m_database = current;
    }

    m_db = std::move(opened);

    return DResult<void>();
}

/*
DMongoConnection::disconnect_impl
  The face's close, whose status no caller could use here.
*/
void
DMongoConnection::disconnect_impl() noexcept
{
    (void)m_db.close();

    return;
}

/*
DMongoConnection::is_connected_impl
  The face's is_open.
*/
bool
DMongoConnection::is_connected_impl() const noexcept
{
    return m_db.is_open();
}

/*
DMongoConnection::ping_impl
  A ping is a round trip that changes nothing a caller can see, and the
face's is not const, so the face is reached through const_cast.
*/
bool
DMongoConnection::ping_impl() const noexcept
{
    return (const_cast<face::DMongodb&>(m_db).ping() == 0);
}

/*
DMongoConnection::execute_query_impl
  The documents, once the command ran.
*/
DResult<face::DRows>
DMongoConnection::execute_query_impl(
    const std::string& _command
)
{
    face::DRows    found;
    DResult<void>  ran = m_check(m_db.query_rows(face::DStringArg(),
                                                 found,
                                                 _command),
                                 DFailureKind::query,
                                 "execute_query");

    // the documents, once the command ran
    if (!ran)
    {
        return internal::fail(std::move(ran.error()));
    }

    return found;
}

/*
DMongoConnection::execute_update_impl
  What the command wrote, once it ran.
*/
DResult<re_std::int64_t>
DMongoConnection::execute_update_impl(
    const std::string& _command
)
{
    re_std::int64_t changes = 0;
    DResult<void>   ran     = m_check(m_db.exec_changes(face::DStringArg(),
                                                        changes,
                                                        _command),
                                      DFailureKind::query,
                                      "execute_update");

    // what it wrote, once it ran
    if (!ran)
    {
        return internal::fail(std::move(ran.error()));
    }

    return changes;
}

/*
DMongoConnection::get_server_version_impl
  A server that was never asked has no version, and reads as empty.
*/
std::string
DMongoConnection::get_server_version_impl() const
{
    const char* const version = m_db.server_version();

    return (version) ? version
                     : "";
}

/*
DMongoConnection::get_last_insert_id_impl
  An _id is any value, an ObjectId unless the document gave one; only an
integer is a number, and get_last_inserted_id gives any as JSON. None yet
answers 0, as the other vendors do.
*/
DResult<re_std::int64_t>
DMongoConnection::get_last_insert_id_impl() const
{
    std::string     id;
    re_std::int64_t number = 0;
    const int       result = m_db.last_insert_id(id);

    // no new document yet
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

    // an integer, or an _id no number says
    if (!integer_id(id,
                    number))
    {
        return internal::fail(DFailureKind::query,
                              D_DB_MISMATCH,
                              "MongoDB get_last_insert_id: the _id, " + id +
                                  ", is no integer; get_last_inserted_id "
                                  "gives it as JSON");
    }

    return number;
}

/*
DMongoConnection::begin_transaction_impl
  The face's begin_transaction; a failure of it is a transaction failure.
*/
DResult<void>
DMongoConnection::begin_transaction_impl()
{
    return m_check(m_db.begin_transaction(),
                   DFailureKind::transaction,
                   "begin_transaction");
}

/*
DMongoConnection::commit_impl
  The face's commit; a failure of it is a transaction failure.
*/
DResult<void>
DMongoConnection::commit_impl()
{
    return m_check(m_db.commit(),
                   DFailureKind::transaction,
                   "commit");
}

/*
DMongoConnection::rollback_impl
  The face's rollback; a failure of it is a transaction failure.
*/
DResult<void>
DMongoConnection::rollback_impl()
{
    return m_check(m_db.rollback(),
                   DFailureKind::transaction,
                   "rollback");
}

/*
DMongoConnection::in_transaction_impl
  The face's in_transaction.
*/
bool
DMongoConnection::in_transaction_impl() const noexcept
{
    return m_db.in_transaction();
}

/*
DMongoConnection::native_handle_impl
  The face's handle.
*/
struct ::dj_mongodb*
DMongoConnection::native_handle_impl() const noexcept
{
    return m_db.handle();
}

// private
/*
DMongoConnection::m_check
  Only a result that is not 0 is a failure; its words are the connection's, by
DMongodbLayer::fail.
*/
DResult<void>
DMongoConnection::m_check(
    int          _result,
    DFailureKind _kind,
    const char*  _operation
) const
{
    // only a failure is one
    if (_result != 0)
    {
        return internal::fail(DMongodbLayer::fail(m_db.handle(),
                                                  _kind,
                                                  _operation,
                                                  _result));
    }

    return DResult<void>();
}

/*
DMongoConnection::m_wrote
  What the latest write changed, kept for the readers of the count.
*/
void
DMongoConnection::m_wrote() noexcept
{
    this->record_changes(m_db.changes());

    return;
}

/*
DMongoConnection::m_supports
  The face's supports.
*/
bool
DMongoConnection::m_supports(
    dj_mongodb_feature _feature
) const noexcept
{
    return m_db.supports(_feature);
}

/*
DMongoConnection::m_document
  A document is text in JSON's formats and bytes in BSON's; either is the
std::string's bytes.
*/
std::optional<std::string>
DMongoConnection::m_document(
    const face::DRows& _rows
)
{
    const struct dj_db_value* const cell =
        ( (_rows.row_count() > 0u) &&
          (_rows.column_count() > 0u) ) ? _rows.value(0u,
                                                      0u)
                                        : nullptr;

    // no row, or a value that is no document
    if ( (!cell) ||
         ( (cell->type != D_DB_VALUE_TEXT) &&
           (cell->type != D_DB_VALUE_BLOB) ) )
    {
        return std::nullopt;
    }

    return (cell->type == D_DB_VALUE_TEXT)
               ? std::string(cell->as.text,
                             cell->size)
               : std::string(static_cast<const char*>(cell->as.blob),
                             cell->size);
}

/*
DMongoConnection::m_modified
  A find-and-modify's no document is the layer's D_DB_NOT_FOUND, its write
made all the same.
*/
DResult<std::optional<std::string>>
DMongoConnection::m_modified(
    int                _result,
    const face::DRows& _found,
    const char*        _operation
)
{
    m_wrote();

    // none matched, or the upsert's document as it was, which is none
    if (_result == D_DB_NOT_FOUND)
    {
        return std::optional<std::string>();
    }

    DResult<void> wrote = m_check(_result,
                                  DFailureKind::query,
                                  _operation);

    if (!wrote)
    {
        return internal::fail(std::move(wrote.error()));
    }

    return m_document(_found);
}

/*
DMongoConnection::m_cursor
  A cursor the driver opened is made the session's as it is wrapped, so that
closing the connection closes it.
*/
std::unique_ptr<DMongoCursor>
DMongoConnection::m_cursor(
    face::DMongodbCursor&& _opened
)
{
    return std::unique_ptr<DMongoCursor>(new DMongoCursor(this->share_session(),
                                                          m_db.handle(),
                                                          std::move(_opened)));
}

/*
DMongoConnection::m_stream
  A stream the driver opened is made the session's as it is wrapped, so that
closing the connection closes it.
*/
std::unique_ptr<DMongoChangeStream>
DMongoConnection::m_stream(
    face::DMongodbChangeStream&& _opened
)
{
    return std::unique_ptr<DMongoChangeStream>(
               new DMongoChangeStream(this->share_session(),
                                      m_db.handle(),
                                      std::move(_opened)));
}

/*
DMongoConnection::m_connect
  The settings point into texts kept beside them, alive through the call.
*/
DResult<void>
DMongoConnection::m_connect(
    face::DMongodb& _opened
)
{
    struct dj_mongodb_options options = { nullptr, nullptr, nullptr, nullptr,
                                         0u,      nullptr, nullptr, nullptr };
    connect_settings         settings;
    DResult<void>            ready    = fill_where(m_mongo_config,
                                                   options);

    // where, then the settings, each the driver reads whole
    if (ready)
    {
        ready = fill_base_settings(m_mongo_config.m_base,
                                   settings);
    }

    if (ready)
    {
        fill_named_settings(m_mongo_config,
                            settings);
        fill_option_settings(m_mongo_config,
                             settings);
        ready = settings.refusal();
    }

    if (!ready)
    {
        return ready;
    }

    face::DText reason;
    const int   result = _opened.connect_with(&options,
                                              settings.data(),
                                              settings.size(),
                                              reason);

    // a failure, in the words of whoever refused it
    if (result != 0)
    {
        return internal::fail(
                   DFailureKind::connection,
                   result,
                   std::string("MongoDB connect: ") +
                       ( (reason.is_null()) ? d_mongodb_result_message(result)
                                            : reason.c_str() ) +
                       " (" + code_text(nullptr,
                                        result) + ")");
    }

    return DResult<void>();
}

NS_END  // mongodb
NS_END  // db
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
