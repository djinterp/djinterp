/*******************************************************************************
* djinterp [db]                                                        neo4j.cpp
*
* Core/db's Neo4j connection, neo4j.hpp: its statements, what a failure says,
* and each operation as the layer's call it is.
*   The layer's calls are run through run_layer and ask_layer, which hold an
* operation to an open connection and turn a result that is not 0 into a
* failure. What has no parameter place at the server has one here: a statement's
* parameters are found by reading its text as Cypher's own scanner would, past
* what is quoted and what is a comment.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/modules/db/cpp/neo4j/neo4j.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/cpp/neo4j/neo4j.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>    // std::find
#include <chrono>       // std::chrono::floor, system_clock
#include <climits>      // INT_MAX, LONG_MAX
#include <cstddef>      // std::size_t
#include <optional>     // std::optional
#include <string>       // std::string, std::to_string
#include <type_traits>  // std::decay_t, std::is_same_v
#include <utility>      // std::exchange, std::move
#include <variant>      // std::visit
#include <vector>       // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j.h"  // the layer
// re_std
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_DB
NS_NEO4J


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

/**
 * @brief Refuses the first of an operation's texts that holds a NUL, which the
 *        layer would end it at.
 *
 * @param[in] _operation  the operation's name.
 * @return nothing: there is no text left.
 */
DResult<void>
refuse_nuls(
    const char* _operation
)
{
    static_cast<void>(_operation);

    return DResult<void>();
}

/**
 * @brief Refuses the first of an operation's texts that holds a NUL.
 *
 * @param[in] _operation  the operation's name.
 * @param[in] _text       a text.
 * @param[in] _what       what the message calls it.
 * @param[in] _rest       the texts after it, each with what it is called.
 * @return nothing; or internal::refuse_nul's failure for the first refused.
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

// exists_flag, missing_flag, entity_flag, kind_flag - the layer's flags for
// what core/db says with a bool or an enum
unsigned
exists_flag(
    bool _if_not_exists
) noexcept
{
    return (_if_not_exists) ? D_DB_IF_NOT_EXISTS
                            : 0u;
}

unsigned
missing_flag(
    bool _if_exists
) noexcept
{
    return (_if_exists) ? D_DB_IF_EXISTS
                        : 0u;
}

unsigned
entity_flag(
    DNeo4jEntity _of
) noexcept
{
    return (_of == DNeo4jEntity::relationship) ? D_NEO4J_RELATIONSHIPS
                                               : 0u;
}

unsigned
kind_flag(
    DNeo4jIndexKind _kind
) noexcept
{
    switch (_kind)
    {
        case DNeo4jIndexKind::text:     return D_NEO4J_INDEX_TEXT;
        case DNeo4jIndexKind::point:    return D_NEO4J_INDEX_POINT;
        case DNeo4jIndexKind::fulltext: return D_NEO4J_INDEX_FULLTEXT;
        case DNeo4jIndexKind::vector:   return D_NEO4J_INDEX_VECTOR;
        case DNeo4jIndexKind::range:
        default:                        return 0u;
    }
}

/**
 * @brief A limit as the layer takes one, a long's milliseconds.
 *
 * @param[in] _timeout  the limit.
 * @return it; -1, which the layer refuses, for one past what a long holds.
 */
long
limit_of(
    std::chrono::milliseconds _timeout
) noexcept
{
    const re_std::int64_t count =
        static_cast<re_std::int64_t>(_timeout.count());

    return ( (count < 0) ||
             (count > static_cast<re_std::int64_t>(LONG_MAX)) )
               ? -1l
               : static_cast<long>(count);
}

/**
 * @brief Passes over a quoted part of a statement: a text or a quoted name.
 *
 * @param[in] _cypher  the statement.
 * @param[in] _at      where its opening quote is.
 * @return the place past its closing quote, or the statement's end.
 *
 * A backslash takes what follows it into a text; in a quoted name a doubled
 * backtick is one, and reads here as a name that ends and another that begins.
 */
std::size_t
past_quoted(
    const std::string& _cypher,
    std::size_t        _at
) noexcept
{
    const char quote = _cypher[_at];

    for (++_at; _at < _cypher.size(); ++_at)
    {
        if ( (_cypher[_at] == '\\') &&
             (quote != '`') )
        {
            ++_at;
        }
        else if (_cypher[_at] == quote)
        {
            return _at + 1u;
        }
    }

    return _cypher.size();
}

/**
 * @brief Passes over a comment.
 *
 * @param[in] _cypher  the statement.
 * @param[in] _at      where its two opening characters are.
 * @return the place past it, or the statement's end.
 */
std::size_t
past_comment(
    const std::string& _cypher,
    std::size_t        _at
) noexcept
{
    const bool        line = (_cypher[_at + 1u] == '/');
    const std::size_t end  = (line) ? _cypher.find_first_of("\r\n",
                                                            _at)
                                    : _cypher.find("*/",
                                                   _at + 2u);

    if (end == std::string::npos)
    {
        return _cypher.size();
    }

    return end + ((line) ? 1u
                         : 2u);
}

// is_space, is_name - what Cypher's scanner takes for white space between a
// dollar sign and its name, and for a letter, a digit or an underscore of one:
// a byte past ASCII is a letter's
bool
is_space(
    char _c
) noexcept
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             (_c == '\n')  ||
             (_c == '\r') );
}

bool
is_name(
    char _c
) noexcept
{
    return ( ( (_c >= 'a') &&
               (_c <= 'z') )  ||
             ( (_c >= 'A') &&
               (_c <= 'Z') )  ||
             ( (_c >= '0') &&
               (_c <= '9') )  ||
             (_c == '_')      ||
             (static_cast<unsigned char>(_c) >= 0x80u) );
}

/**
 * @brief Reads the name after a dollar sign.
 *
 * @param[in]     _cypher  the statement.
 * @param[in,out] _at      the place past the dollar sign; moved past the name.
 * @return the name, a quoted one's backticks undone; "" where there is none, as
 *         before a dynamic label's `$(...)`, `$all(...)` and `$any(...)`.
 */
std::string
parameter_at(
    const std::string& _cypher,
    std::size_t&       _at
)
{
    std::string name;

    while ( (_at < _cypher.size()) &&
            (is_space(_cypher[_at])) )
    {
        ++_at;
    }

    // a quoted name, its doubled backticks each one
    if ( (_at < _cypher.size()) &&
         (_cypher[_at] == '`') )
    {
        for (++_at; _at < _cypher.size(); ++_at)
        {
            if (_cypher[_at] != '`')
            {
                name += _cypher[_at];
            }
            else if ( (_at + 1u < _cypher.size()) &&
                      (_cypher[_at + 1u] == '`') )
            {
                name += '`';
                ++_at;
            }
            else
            {
                ++_at;

                break;
            }
        }

        return name;
    }

    while ( (_at < _cypher.size()) &&
            (is_name(_cypher[_at])) )
    {
        name += _cypher[_at];
        ++_at;
    }

    // a function's, not a parameter's
    std::size_t next = _at;

    while ( (next < _cypher.size()) &&
            (is_space(_cypher[next])) )
    {
        ++next;
    }

    if ( (next < _cypher.size()) &&
         (_cypher[next] == '(') )
    {
        name.clear();
    }

    return name;
}

/**
 * @brief Whether every name is a number, and together they are 1 to how many
 *        there are.
 *
 * @param[in] _names  the names, each different.
 * @return whether they are.
 */
bool
are_places(
    const std::vector<std::string>& _names
)
{
    for (std::size_t place = 1u; place <= _names.size(); ++place)
    {
        if (std::find(_names.begin(),
                      _names.end(),
                      std::to_string(place)) == _names.end())
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Finds a statement's parameters.
 *
 * @param[in] _cypher  the statement.
 * @return their names, each once, by place: in the order they first appear in,
 *         or in their own, where they are the numbers from 1.
 */
std::vector<std::string>
find_parameters(
    const std::string& _cypher
)
{
    std::vector<std::string> names;
    std::size_t              at = 0u;

    while (at < _cypher.size())
    {
        const char c = _cypher[at];

        if ( (c == '\'')  ||
             (c == '"')   ||
             (c == '`') )
        {
            at = past_quoted(_cypher,
                             at);
        }
        else if ( (c == '/')                  &&
                  (at + 1u < _cypher.size())  &&
                  ( (_cypher[at + 1u] == '/') ||
                    (_cypher[at + 1u] == '*') ) )
        {
            at = past_comment(_cypher,
                              at);
        }
        else if (c == '$')
        {
            ++at;

            const std::string name = parameter_at(_cypher,
                                                  at);

            if ( (!name.empty()) &&
                 (std::find(names.begin(),
                            names.end(),
                            name) == names.end()) )
            {
                names.push_back(name);
            }
        }
        else
        {
            ++at;
        }
    }

    // numbers are places of their own
    if (are_places(names))
    {
        for (std::size_t i = 0u; i < names.size(); ++i)
        {
            names[i] = std::to_string(i + 1u);
        }
    }

    return names;
}

/**
 * @brief How much the handle's latest statement changed.
 *
 * @param[in]  _db       the handle.
 * @param[out] _changes  receives how much.
 * @return 0, or d_neo4j_summary's failure.
 *
 * The server counts what changed, not how many rows it was in, so the first of
 * these that is not 0 stands: nodes and relationships made and deleted,
 * properties set, labels put on and taken off, the schema.
 */
int
changes_of(
    const struct ::dj_neo4j* _db,
    re_std::int64_t&         _changes
) noexcept
{
    struct ::dj_neo4j_summary summary;  // filled before it is read
    const int                 result = d_neo4j_summary(_db,
                                                       &summary);

    if (result != 0)
    {
        return result;
    }

    const struct ::dj_neo4j_counters& c = summary.counters;
    const re_std::int64_t             changes[] =
    {
        c.nodes_created + c.nodes_deleted + c.relationships_created +
            c.relationships_deleted,
        c.properties_set,
        c.labels_added + c.labels_removed,
        c.indexes_added + c.indexes_removed + c.constraints_added +
            c.constraints_removed,
        c.system_updates
    };

    _changes = 0;

    for (const re_std::int64_t count : changes)
    {
        if (_changes == 0)
        {
            _changes = count;
        }
    }

    return 0;
}

/**
 * @brief Refuses a parameter whose name holds a NUL, which the layer would end
 *        it at.
 *
 * @param[in] _operation   the operation's name.
 * @param[in] _parameters  the parameters.
 * @return nothing, or the first refused.
 */
DResult<void>
refuse_names(
    const char*          _operation,
    const DParameterMap& _parameters
)
{
    for (const auto& parameter : _parameters)
    {
        DResult<void> clean = internal::refuse_nul(parameter.first,
                                                   _operation,
                                                   "a parameter's name");

        if (!clean)
        {
            return clean;
        }
    }

    return DResult<void>();
}

// connect_settings
//   class: the settings d_neo4j_connect_with takes, whose texts are the
// configuration's, and the first that was refused.
class connect_settings
{
public:
    // number, text - a setting of each kind; a text that is empty is none, and
    // one with a NUL in it the refusal
    void number(
        enum dj_neo4j_setting_name _name,
        unsigned long              _number
    )
    {
        m_settings.push_back({ _name, _number, nullptr });

        return;
    }

    void text(
        enum dj_neo4j_setting_name _name,
        const std::string&         _text
    )
    {
        DResult<void> clean = internal::refuse_nul_setting(_text,
                                                           "Neo4j connect",
                                                           "a setting");

        if (!clean)
        {
            if (!m_refusal)
            {
                m_refusal = std::move(clean.error());
            }
        }
        else if (!_text.empty())
        {
            m_settings.push_back({ _name, 0ul, _text.c_str() });
        }

        return;
    }

    // data, size - the settings, for the layer
    const struct ::dj_neo4j_setting* data() const noexcept
    {
        return (m_settings.empty()) ? nullptr
                                    : m_settings.data();
    }

    std::size_t size() const noexcept
    {
        return m_settings.size();
    }

    // refusal - the first text refused, or nothing
    const std::optional<DFailure>& refusal() const noexcept
    {
        return m_refusal;
    }

private:
    std::vector<struct ::dj_neo4j_setting> m_settings;
    std::optional<DFailure>                m_refusal;
};

/**
 * @brief Adds the generic configuration's settings: the timeouts and TLS.
 *
 * @param[in]     _base      the generic configuration.
 * @param[in,out] _settings  the settings.
 */
void
add_base_settings(
    const DConnectionConfig& _base,
    connect_settings&        _settings
)
{
    if (_base.m_connect_timeout.count() > 0)
    {
        _settings.number(
            D_NEO4J_SETTING_CONNECT_TIMEOUT,
            static_cast<unsigned long>(_base.m_connect_timeout.count()));
    }

    if (_base.m_read_timeout.count() > 0)
    {
        _settings.number(
            D_NEO4J_SETTING_IO_TIMEOUT,
            static_cast<unsigned long>(_base.m_read_timeout.count()));
    }

    // TLS as asked for; without it, as the address says
    if (_base.m_enable_ssl)
    {
        _settings.number(
            D_NEO4J_SETTING_TLS,
            (_base.m_verify_ssl)
                ? static_cast<unsigned long>(D_NEO4J_TLS_VERIFY)
                : static_cast<unsigned long>(D_NEO4J_TLS_ANY_CERTIFICATE));
    }

    if (_base.m_ssl_ca)
    {
        _settings.text(D_NEO4J_SETTING_TLS_CA_FILE,
                       *_base.m_ssl_ca);
    }

    if (_base.m_ssl_cert)
    {
        _settings.text(D_NEO4J_SETTING_TLS_CERTIFICATE_FILE,
                       *_base.m_ssl_cert);
    }

    if (_base.m_ssl_key)
    {
        _settings.text(D_NEO4J_SETTING_TLS_KEY_FILE,
                       *_base.m_ssl_key);
    }

    return;
}

/**
 * @brief Adds what only Neo4j has.
 *
 * @param[in]     _config    the configuration.
 * @param[in,out] _settings  the settings.
 */
void
add_own_settings(
    const DNeo4jConnectConfig& _config,
    connect_settings&          _settings
)
{
    _settings.text(D_NEO4J_SETTING_USER_AGENT,
                   _config.m_user_agent);
    _settings.text(D_NEO4J_SETTING_AUTH_SCHEME,
                   _config.m_auth_scheme);
    _settings.text(D_NEO4J_SETTING_AUTH_REALM,
                   _config.m_auth_realm);
    _settings.text(D_NEO4J_SETTING_IMPERSONATE,
                   _config.m_impersonated_user);
    _settings.text(D_NEO4J_SETTING_NOTIFICATIONS,
                   _config.m_notifications);

    for (const std::string& bookmark : _config.m_bookmarks)
    {
        _settings.text(D_NEO4J_SETTING_BOOKMARK,
                       bookmark);
    }

    if (_config.m_fetch_size)
    {
        _settings.number(D_NEO4J_SETTING_FETCH_SIZE,
                         static_cast<unsigned long>(*_config.m_fetch_size));
    }

    if (_config.m_access == DNeo4jAccess::read)
    {
        _settings.number(D_NEO4J_SETTING_ACCESS,
                         static_cast<unsigned long>(D_NEO4J_ACCESS_READ));
    }

    return;
}

/**
 * @brief Refuses what no Neo4j connection can be made of: a text with a NUL in
 *        it, an option by name, a fetch size below 0.
 *
 * @param[in] _config  the configuration.
 * @return nothing, or a connection failure.
 */
DResult<void>
refuse_config(
    const DNeo4jConnectConfig& _config
)
{
    const std::string* const texts[] =
    {
        &_config.m_connection_uri,
        &_config.m_base.m_host,
        &_config.m_base.m_username,
        &_config.m_base.m_password,
        &_config.m_base.m_database
    };

    for (const std::string* const text : texts)
    {
        DResult<void> clean = internal::refuse_nul_setting(*text,
                                                           "Neo4j connect",
                                                           "a setting");

        if (!clean)
        {
            return clean;
        }
    }

    if (!_config.m_base.m_custom_options.empty())
    {
        return internal::fail(
                   DFailureKind::connection,
                   D_DB_UNSUPPORTED,
                   "Neo4j connect: no option is named " +
                       _config.m_base.m_custom_options.begin()->first);
    }

    if ( (_config.m_fetch_size) &&
         (*_config.m_fetch_size < 0) )
    {
        return internal::fail(DFailureKind::connection,
                              D_DB_INVALID_ARGUMENT,
                              "Neo4j connect: the fetch size is below 0");
    }

    return DResult<void>();
}

// optional_c_str - a text as the layer's options have it: NULL for ""
const char*
optional_c_str(
    const std::string& _text
) noexcept
{
    return (_text.empty()) ? nullptr
                           : _text.c_str();
}

}  // namespace


//==============================================================================
// 1.  VALUES
//==============================================================================

// 1.1    To and from core/db's
//------------------------------------------------------------------------------
/*
value_arg
  A point in time is counted from 1970 in whole seconds, rounded down, and the
nanoseconds past them, as Bolt has it.
*/
face::DNeo4jValueArg
value_arg(
    const DValue& _value
) noexcept
{
    return std::visit(
        [](const auto& _held) noexcept -> face::DNeo4jValueArg
        {
            using held_type = std::decay_t<decltype(_held)>;

            if constexpr (std::is_same_v<held_type, std::monostate>)
            {
                static_cast<void>(_held);

                return face::DNeo4jValueArg();
            }
            else if constexpr (std::is_same_v<held_type,
                                              std::vector<re_std::uint8_t>>)
            {
                return d_neo4j_value_bytes(_held.data(),
                                           _held.size());
            }
            else if constexpr (std::is_same_v<
                                   held_type,
                                   std::chrono::system_clock::time_point>)
            {
                const auto since   = _held.time_since_epoch();
                const auto seconds =
                    std::chrono::floor<std::chrono::seconds>(since);
                const auto rest    =
                    std::chrono::duration_cast<std::chrono::nanoseconds>(
                        since - seconds);

                return d_neo4j_value_date_time(
                           static_cast<re_std::int64_t>(seconds.count()),
                           static_cast<re_std::int32_t>(rest.count()),
                           0,
                           nullptr);
            }
            else
            {
                return face::DNeo4jValueArg(_held);
            }
        },
        _value);
}

/*
value_of
  A system_clock's point in time reaches a few hundred years either way, and
Neo4j's a thousand million: one out of reach comes as text.
*/
DValue
value_of(
    face::DNeo4jValueView _value
)
{
    using clock_type = std::chrono::system_clock;

    const struct ::dj_neo4j_value* const value = _value.core();
    std::string                          text;

    switch (_value.type())
    {
        case D_NEO4J_TYPE_NULL:
        {
            return DValue();
        }
        case D_NEO4J_TYPE_BOOLEAN:
        {
            return DValue(value->as.boolean);
        }
        case D_NEO4J_TYPE_INTEGER:
        {
            return DValue(static_cast<re_std::int64_t>(value->as.integer));
        }
        case D_NEO4J_TYPE_FLOAT:
        {
            return DValue(value->as.real);
        }
        case D_NEO4J_TYPE_BYTES:
        {
            const re_std::uint8_t* const bytes =
                static_cast<const re_std::uint8_t*>(value->as.bytes);

            return DValue(
                       (value->size == 0u)
                           ? std::vector<re_std::uint8_t>()
                           : std::vector<re_std::uint8_t>(bytes,
                                                          bytes + value->size));
        }
        case D_NEO4J_TYPE_DATE_TIME:
        {
            const std::chrono::seconds reach =
                std::chrono::duration_cast<std::chrono::seconds>(
                    clock_type::duration::max()) - std::chrono::seconds(1);
            const std::chrono::seconds since(value->as.date_time.seconds);

            if ( (since < reach) &&
                 (since > -reach) )
            {
                return DValue(clock_type::time_point(
                    std::chrono::duration_cast<clock_type::duration>(since) +
                    std::chrono::duration_cast<clock_type::duration>(
                        std::chrono::nanoseconds(
                            value->as.date_time.nanoseconds))));
            }

            break;
        }
        default:
        {
            break;
        }
    }

    // a STRING whole, and the text of every other type
    const int written = (_value.type() == D_NEO4J_TYPE_STRING)
                            ? _value.to_text(text)
                            : _value.format(text);

    return (written == 0) ? DValue(std::move(text))
                          : DValue();
}

std::vector<face::DNeo4jParameter>
parameters_of(
    const DParameterMap& _parameters
)
{
    std::vector<face::DNeo4jParameter> given;

    given.reserve(_parameters.size());

    for (const auto& parameter : _parameters)
    {
        given.push_back(face::DNeo4jParameter(parameter.first,
                                              value_arg(parameter.second)));
    }

    return given;
}


//==============================================================================
// 3.  THE LAYER
//==============================================================================

// 3.1    Statements
//------------------------------------------------------------------------------
DNeo4jStatement::DNeo4jStatement() noexcept
    : m_db(nullptr)
{}

DNeo4jStatement::DNeo4jStatement(
    struct ::dj_neo4j* _db,
    std::string        _cypher
)
    : m_db(_db),
      m_cypher(std::move(_cypher)),
      m_names(find_parameters(m_cypher)),
      m_values(m_names.size())
{}

DNeo4jStatement::DNeo4jStatement(
    DNeo4jStatement&& _other
) noexcept
    : m_db(std::exchange(_other.m_db,
                         nullptr)),
      m_cypher(std::move(_other.m_cypher)),
      m_names(std::move(_other.m_names)),
      m_values(std::move(_other.m_values)),
      m_entries(std::move(_other.m_entries)),
      m_cursor(std::move(_other.m_cursor))
{}

DNeo4jStatement&
DNeo4jStatement::operator=(
    DNeo4jStatement&& _other
) noexcept
{
    if (this != &_other)
    {
        m_db      = std::exchange(_other.m_db,
                                  nullptr);
        m_cypher  = std::move(_other.m_cypher);
        m_names   = std::move(_other.m_names);
        m_values  = std::move(_other.m_values);
        m_entries = std::move(_other.m_entries);
        m_cursor  = std::move(_other.m_cursor);
    }

    return *this;
}

int
DNeo4jStatement::bind_null(
    std::size_t _index
)
{
    return bind_neo4j(_index,
                      face::DNeo4jValueArg());
}

int
DNeo4jStatement::bind_bool(
    std::size_t _index,
    bool        _value
)
{
    return bind_neo4j(_index,
                      face::DNeo4jValueArg(_value));
}

int
DNeo4jStatement::bind_int64(
    std::size_t     _index,
    re_std::int64_t _value
)
{
    return bind_neo4j(_index,
                      face::DNeo4jValueArg(_value));
}

int
DNeo4jStatement::bind_double(
    std::size_t _index,
    double      _value
)
{
    return bind_neo4j(_index,
                      face::DNeo4jValueArg(_value));
}

int
DNeo4jStatement::bind_text(
    std::size_t      _index,
    face::DStringArg _text
)
{
    return bind_neo4j(_index,
                      face::DNeo4jValueArg(_text.c_str()));
}

int
DNeo4jStatement::bind_blob(
    std::size_t _index,
    const void* _bytes,
    std::size_t _size
)
{
    return bind_neo4j(_index,
                      d_neo4j_value_bytes(_bytes,
                                          _size));
}

int
DNeo4jStatement::bind_time_point(
    std::size_t                           _index,
    std::chrono::system_clock::time_point _value
)
{
    return bind_neo4j(_index,
                      value_arg(DValue(_value)));
}

/*
DNeo4jStatement::bind_neo4j
  Every other binding is this one: the value is copied, in place of the one the
parameter had.
*/
int
DNeo4jStatement::bind_neo4j(
    std::size_t                 _index,
    const face::DNeo4jValueArg& _value
)
{
    const int placed = m_place(_index);

    return (placed != 0) ? placed
                         : m_values[_index - 1u].copy(_value);
}

std::size_t
DNeo4jStatement::parameter_count() const noexcept
{
    return m_names.size();
}

int
DNeo4jStatement::parameter_index(
    face::DStringArg _name,
    std::size_t&     _index
) const noexcept
{
    if (!_name.c_str())
    {
        return D_DB_INVALID_ARGUMENT;
    }

    const auto found = std::find(m_names.begin(),
                                 m_names.end(),
                                 _name.c_str());

    if (found == m_names.end())
    {
        return D_DB_NOT_FOUND;
    }

    _index = static_cast<std::size_t>(found - m_names.begin()) + 1u;

    return 0;
}

int
DNeo4jStatement::clear_bindings()
{
    for (face::DNeo4jValue& value : m_values)
    {
        value.reset();
    }

    return 0;
}

int
DNeo4jStatement::execute_query(
    face::DRows& _rows
)
{
    const face::DNeo4jParametersArg given = m_bound();

    return d_neo4j_query_rows_params(m_db,
                                     _rows.out(),
                                     m_cypher.c_str(),
                                     given.entries(),
                                     given.count());
}

int
DNeo4jStatement::execute_update(
    re_std::int64_t& _changes
)
{
    const face::DNeo4jParametersArg given  = m_bound();
    const int                       result =
        d_neo4j_exec_params(m_db,
                            m_cypher.c_str(),
                            given.entries(),
                            given.count());

    return (result != 0) ? result
                         : changes_of(m_db,
                                      _changes);
}

int
DNeo4jStatement::open_cursor()
{
    const face::DNeo4jParametersArg given = m_bound();

    return d_neo4j_query_cursor(m_db,
                                m_cursor.out(),
                                m_cypher.c_str(),
                                given.entries(),
                                given.count());
}

int
DNeo4jStatement::fetch_rows(
    std::size_t  _max,
    face::DRows& _rows
)
{
    return m_cursor.fetch(_max,
                          _rows);
}

int
DNeo4jStatement::close_cursor() noexcept
{
    return m_cursor.close();
}

bool
DNeo4jStatement::is_prepared() const noexcept
{
    return (m_db != nullptr);
}

int
DNeo4jStatement::finalize() noexcept
{
    (void)m_cursor.close();
    m_values.clear();
    m_entries.clear();
    m_db = nullptr;

    return 0;
}

const std::string&
DNeo4jStatement::text() const noexcept
{
    return m_cypher;
}

struct ::dj_neo4j*
DNeo4jStatement::handle() const noexcept
{
    return m_db;
}

struct ::dj_neo4j*
DNeo4jStatement::statement_connection() const noexcept
{
    return m_db;
}

/*
DNeo4jStatement::m_bound
  What is bound, by name; a parameter without a value is left out, for the
server to miss by its name.
*/
face::DNeo4jParametersArg
DNeo4jStatement::m_bound()
{
    m_entries.clear();

    for (std::size_t i = 0u; i < m_values.size(); ++i)
    {
        if (m_values[i].is_held())
        {
            m_entries.push_back({ m_names[i].c_str(), *m_values[i].core() });
        }
    }

    return face::DNeo4jParametersArg(m_entries.data(),
                                     m_entries.size());
}

int
DNeo4jStatement::m_place(
    std::size_t _index
) const noexcept
{
    if (!m_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    return ( (_index == 0u) ||
             (_index > m_values.size()) ) ? D_DB_NOT_FOUND
                                          : 0;
}

// 3.2    The layer
//------------------------------------------------------------------------------
bool
DNeo4jLayer::connection_lost(
    int _result
) noexcept
{
    return face::DNeo4j::result_is_connection(_result);
}

/*
DNeo4jLayer::describe
  The handle's message is its latest failure's; where that is another, or there
is no handle, the result's own words stand in. A server's failure is named as
the server names it, one the layer does not know too.
*/
std::string
DNeo4jLayer::describe(
    handle_type _db,
    const char* _operation,
    int         _result
)
{
    const bool        said    = ( (_db) &&
                                  (d_neo4j_error_code(_db) == _result) );
    const char* const message = (said) ? d_neo4j_error_message(_db)
                                       : "";
    const char* const named   = (said) ? d_neo4j_error_name(_db)
                                       : "";
    const char* const name    = (named[0] != '\0')
                                    ? named
                                    : d_neo4j_result_name(_result);

    return std::string("Neo4j ") + _operation + ": " +
           ((message[0] != '\0') ? message
                                 : d_neo4j_result_message(_result)) +
           " (" +
           ((name[0] != '\0') ? std::string(name)
                              : std::to_string(_result)) +
           ")";
}

DFailure
DNeo4jLayer::fail_as(
    DFailureKind _kind,
    std::string  _message,
    int          _result
)
{
    return DFailure{ (connection_lost(_result)) ? DFailureKind::connection
                                                : _kind,
                     _result,
                     std::move(_message) };
}

DFailure
DNeo4jLayer::fail(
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

NS_END  // neo4j

// 3.3    Its templates
//------------------------------------------------------------------------------
template class DPreparedStatement<neo4j::DNeo4jLayer>;
template class DStreamingResultSet<neo4j::DNeo4jLayer>;

NS_NEO4J


//==============================================================================
// 4.  THE CONNECTION
//==============================================================================

// 4.2    The class
//------------------------------------------------------------------------------
DNeo4jConnection::DNeo4jConnection()
    : base_type(DNeo4jConnectConfig().m_base)
{}

DNeo4jConnection::DNeo4jConnection(
    const DConnectionConfig& _config
)
    : base_type(_config),
      m_neo4j_config(_config)
{}

DNeo4jConnection::DNeo4jConnection(
    const DNeo4jConnectConfig& _config
)
    : base_type(_config.m_base),
      m_neo4j_config(_config)
{}

DNeo4jConnection::DNeo4jConnection(
    const std::string& _uri
)
    : base_type(DNeo4jConnectConfig(_uri).m_base),
      m_neo4j_config(_uri)
{}

/*
DNeo4jConnection::~DNeo4jConnection
  The statements go first, closed while the handle they run on is open; the face
closes that as it goes.
*/
DNeo4jConnection::
~DNeo4jConnection()
{
    this->close_session_noexcept();
}

/*
DNeo4jConnection::adopt
  connect() does the rest, connect_impl taking the connection in place of the
address. It is forgotten as the call ends, however it ends: where exceptions are
on, std::bad_alloc passing through too.
*/
DResult<void>
DNeo4jConnection::adopt(
    struct ::dj_net_connection* _transport,
    bool                        _owned
)
{
    // forgetter
    //   struct: forgets the connection being adopted as it goes.
    struct forgetter
    {
        std::optional<DAdoption>& m_adopting;

        ~forgetter()
        {
            m_adopting.reset();
        }
    };

    this->disconnect();
    m_adopting = DAdoption{ _transport, _owned };

    const forgetter forgetting{ m_adopting };

    return this->connect();
}

// statements
DResult<DBufferedResultSet>
DNeo4jConnection::execute_query(
    const std::string&   _cypher,
    const DParameterMap& _parameters
)
{
    return this->run_guarded(
        [this, &_cypher, &_parameters]() -> DResult<DBufferedResultSet>
        {
            DResult<void> clean = refuse_nuls("execute_query",
                                              _cypher,
                                              "the statement");

            clean = (clean) ? refuse_names("execute_query",
                                           _parameters)
                            : std::move(clean);

            // texts the layer reads whole
            if (!clean)
            {
                return internal::fail(std::move(clean.error()));
            }

            face::DRows   rows;
            DResult<void> ran =
                m_check(m_db.query_rows_params(rows,
                                               _cypher,
                                               parameters_of(_parameters)),
                        DFailureKind::query,
                        "execute_query");

            // the records, once it ran
            if (!ran)
            {
                return internal::fail(std::move(ran.error()));
            }

            return DBufferedResultSet(std::move(rows));
        });
}

DResult<re_std::int64_t>
DNeo4jConnection::execute_update(
    const std::string&   _cypher,
    const DParameterMap& _parameters
)
{
    return this->run_guarded(
               [this, &_cypher, &_parameters]() -> DResult<re_std::int64_t>
               {
                   DResult<void> clean = refuse_nuls("execute_update",
                                                     _cypher,
                                                     "the statement");

                   clean = (clean) ? refuse_names("execute_update",
                                                  _parameters)
                                   : std::move(clean);

                   // texts the layer reads whole
                   if (!clean)
                   {
                       return internal::fail(std::move(clean.error()));
                   }

                   const std::vector<face::DNeo4jParameter> given =
                       parameters_of(_parameters);
                   re_std::int64_t                          changes = 0;
                   int                                      result  =
                       m_db.exec_params(_cypher,
                                        given);

                   result = (result == 0) ? changes_of(m_db.handle(),
                                                       changes)
                                          : result;

                   DResult<void> ran = m_check(result,
                                               DFailureKind::query,
                                               "execute_update");

                   // what it changed, once it ran
                   if (!ran)
                   {
                       return internal::fail(std::move(ran.error()));
                   }

                   this->record_changes(changes);

                   return changes;
               });
}

DResult<DNeo4jSummary>
DNeo4jConnection::get_summary() const
{
    DNeo4jSummary kept;
    DResult<void> asked = this->ask_layer(
        "get_summary",
        [&kept](
            const face::DNeo4j& _db
        )
        {
            struct ::dj_neo4j_summary summary;  // filled before it is read
            const int                 result = _db.summary(summary);

            if (result != 0)
            {
                return result;
            }

            kept.m_type      = summary.type;
            kept.m_counters  = summary.counters;
            kept.m_database  = summary.database;
            kept.m_available = summary.available_ms;
            kept.m_consumed  = summary.consumed_ms;

            return face::DNeo4jValueView(summary.metadata).to_json(
                       kept.m_metadata);
        });

    // the summary, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return kept;
}

// transactions
DResult<void>
DNeo4jConnection::begin_transaction(
    DNeo4jAccess              _access,
    std::chrono::milliseconds _timeout
)
{
    const struct ::dj_neo4j_transaction_options options =
    {
        static_cast<enum dj_neo4j_access>(_access),
        limit_of(_timeout),
        nullptr,
        0u,
        0l
    };

    DResult<void> begun = this->run_layer("begin_transaction",
                                          [&options](
            face::DNeo4j& _db
                                          )
                                          {
                                              return _db.begin_with(&options);
                                          },
                                          DFailureKind::transaction);

    // the transaction's state, as the server left it
    if (begun)
    {
        this->m_in_transaction = true;
    }

    return begun;
}

bool
DNeo4jConnection::in_failed_transaction() const noexcept
{
    return m_db.in_failed_transaction();
}

// databases
DResult<bool>
DNeo4jConnection::has_database(
    const std::string& _name
) const
{
    DResult<void> clean = refuse_nuls("has_database",
                                      _name,
                                      "the name");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    bool          exists = false;
    DResult<void> asked = this->ask_layer("has_database",
                                          [&_name, &exists](
            const face::DNeo4j& _db
                                          )
                                          {
                                              return _db.has_database_s(_name,
                                                                        exists);
                                          });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return exists;
}

DResult<std::vector<std::string>>
DNeo4jConnection::list_databases() const
{
    std::vector<std::string> names;
    DResult<void>            asked =
        this->ask_layer("list_databases",
                        [&names](
            const face::DNeo4j& _db
                        )
                        {
                            return _db.list_databases(names);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return names;
}

DResult<void>
DNeo4jConnection::create_database(
    const std::string& _name,
    bool               _if_not_exists
)
{
    DResult<void> clean = refuse_nuls("create_database",
                                      _name,
                                      "the name");

    // texts the layer reads whole
    if (!clean)
    {
        return clean;
    }

    return this->run_layer(
               "create_database",
               [&_name, _if_not_exists](
            face::DNeo4j& _db
               )
               {
                   return _db.create_database(_name,
                                              exists_flag(_if_not_exists));
               });
}

DResult<void>
DNeo4jConnection::drop_database(
    const std::string& _name,
    bool               _if_exists
)
{
    DResult<void> clean = refuse_nuls("drop_database",
                                      _name,
                                      "the name");

    // texts the layer reads whole
    if (!clean)
    {
        return clean;
    }

    return this->run_layer(
               "drop_database",
               [&_name, _if_exists](
            face::DNeo4j& _db
               )
               {
                   return _db.drop_database(_name,
                                            missing_flag(_if_exists));
               });
}

/*
DNeo4jConnection::use_database
  The configuration names the database from then on, for a reconnect; the server
hears of it with the next statement.
*/
DResult<void>
DNeo4jConnection::use_database(
    const std::string& _name
)
{
    DResult<void> clean = refuse_nuls("use_database",
                                      _name,
                                      "the name");

    // texts the layer reads whole
    if (!clean)
    {
        return clean;
    }

    DResult<void> used =
        this->run_layer("use_database",
                        [&_name](
            face::DNeo4j& _db
                        )
                        {
                            return _db.use(optional_arg(_name));
                        });

    // the configuration's, once the layer took it
    if (used)
    {
        this->m_config.m_database = _name;
    }

    return used;
}

DResult<std::string>
DNeo4jConnection::get_current_database() const
{
    std::string   name;
    DResult<void> asked = this->ask_layer("get_current_database",
                                          [&name](
            const face::DNeo4j& _db
                                          )
                                          {
                                              return _db.current_database(name);
                                          });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return name;
}

// labels, types and properties
DResult<bool>
DNeo4jConnection::has_label(
    const std::string& _label
) const
{
    DResult<void> clean = refuse_nuls("has_label",
                                      _label,
                                      "the label");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    bool          exists = false;
    DResult<void> asked = this->ask_layer("has_label",
                                          [&_label, &exists](
            const face::DNeo4j& _db
                                          )
                                          {
                                              return _db.has_label_s(_label,
                                                                     exists);
                                          });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return exists;
}

DResult<std::vector<std::string>>
DNeo4jConnection::list_labels() const
{
    std::vector<std::string> names;
    DResult<void>            asked =
        this->ask_layer("list_labels",
                        [&names](
            const face::DNeo4j& _db
                        )
                        {
                            return _db.list_labels(names);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return names;
}

DResult<re_std::int64_t>
DNeo4jConnection::count_nodes(
    const std::string& _label
) const
{
    DResult<void> clean = refuse_nuls("count_nodes",
                                      _label,
                                      "the label");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    re_std::int64_t count = 0;
    DResult<void>   asked =
        this->ask_layer("count_nodes",
                        [&_label, &count](
            const face::DNeo4j& _db
                        )
                        {
                            return _db.count_nodes(optional_arg(_label),
                                                   count);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return count;
}

DResult<re_std::int64_t>
DNeo4jConnection::delete_nodes(
    const std::string& _label
)
{
    DResult<void> clean = refuse_nuls("delete_nodes",
                                      _label,
                                      "the label");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    re_std::int64_t deleted = 0;
    DResult<void>   asked =
        this->run_layer("delete_nodes",
                        [&_label, &deleted](
            face::DNeo4j& _db
                        )
                        {
                            return _db.delete_nodes(_label,
                                                    deleted);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return deleted;
}

DResult<bool>
DNeo4jConnection::has_relationship_type(
    const std::string& _type
) const
{
    DResult<void> clean = refuse_nuls("has_relationship_type",
                                      _type,
                                      "the type");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    bool          exists = false;
    DResult<void> asked =
        this->ask_layer("has_relationship_type",
                        [&_type, &exists](
            const face::DNeo4j& _db
                        )
                        {
                            return _db.has_relationship_type_s(_type,
                                                               exists);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return exists;
}

DResult<std::vector<std::string>>
DNeo4jConnection::list_relationship_types() const
{
    std::vector<std::string> names;
    DResult<void>            asked =
        this->ask_layer("list_relationship_types",
                        [&names](
            const face::DNeo4j& _db
                        )
                        {
                            return _db.list_relationship_types(names);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return names;
}

DResult<re_std::int64_t>
DNeo4jConnection::count_relationships(
    const std::string& _type
) const
{
    DResult<void> clean = refuse_nuls("count_relationships",
                                      _type,
                                      "the type");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    re_std::int64_t count = 0;
    DResult<void>   asked =
        this->ask_layer("count_relationships",
                        [&_type, &count](
            const face::DNeo4j& _db
                        )
                        {
                            return _db.count_relationships(optional_arg(_type),
                                                           count);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return count;
}

DResult<re_std::int64_t>
DNeo4jConnection::delete_relationships(
    const std::string& _type
)
{
    DResult<void> clean = refuse_nuls("delete_relationships",
                                      _type,
                                      "the type");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    re_std::int64_t deleted = 0;
    DResult<void>   asked =
        this->run_layer("delete_relationships",
                        [&_type, &deleted](
            face::DNeo4j& _db
                        )
                        {
                            return _db.delete_relationships(_type,
                                                            deleted);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return deleted;
}

DResult<bool>
DNeo4jConnection::has_property(
    const std::string& _label,
    const std::string& _property,
    DNeo4jEntity       _of
) const
{
    DResult<void> clean = refuse_nuls("has_property",
                                      _label,
                                      "the label",
                                      _property,
                                      "the property");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    bool          exists = false;
    DResult<void> asked =
        this->ask_layer("has_property",
                        [&_label, &_property, _of, &exists](
            const face::DNeo4j& _db
                        )
                        {
                            return _db.has_property_s(_label,
                                                      _property,
                                                      entity_flag(_of),
                                                      exists);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return exists;
}

DResult<std::vector<std::string>>
DNeo4jConnection::list_properties(
    const std::string& _label,
    DNeo4jEntity       _of
) const
{
    DResult<void> clean = refuse_nuls("list_properties",
                                      _label,
                                      "the label");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    std::vector<std::string> names;
    DResult<void>            asked =
        this->ask_layer("list_properties",
                        [&_label, _of, &names](
            const face::DNeo4j& _db
                        )
                        {
                            return _db.list_properties(optional_arg(_label),
                                                       entity_flag(_of),
                                                       names);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return names;
}

// constraints and indexes
DResult<bool>
DNeo4jConnection::has_constraint(
    const std::string& _name
) const
{
    DResult<void> clean = refuse_nuls("has_constraint",
                                      _name,
                                      "the name");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    bool          exists = false;
    DResult<void> asked =
        this->ask_layer("has_constraint",
                        [&_name, &exists](
            const face::DNeo4j& _db
                        )
                        {
                            return _db.has_constraint_s(_name,
                                                        exists);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return exists;
}

DResult<void>
DNeo4jConnection::create_constraint(
    const std::string& _name,
    const std::string& _label,
    const std::string& _requirement,
    bool               _if_not_exists,
    DNeo4jEntity       _of
)
{
    DResult<void> clean = refuse_nuls("create_constraint",
                                      _name,
                                      "the name",
                                      _label,
                                      "the label",
                                      _requirement,
                                      "the requirement");

    // texts the layer reads whole
    if (!clean)
    {
        return clean;
    }

    const unsigned flags = exists_flag(_if_not_exists) |
                           entity_flag(_of);

    return this->run_layer("create_constraint",
                           [&_name, &_label, &_requirement, flags](
            face::DNeo4j& _db
                           )
                           {
                               return _db.create_constraint(optional_arg(_name),
                                                            _label,
                                                            _requirement,
                                                            flags);
                           });
}

DResult<void>
DNeo4jConnection::drop_constraint(
    const std::string& _name,
    bool               _if_exists
)
{
    DResult<void> clean = refuse_nuls("drop_constraint",
                                      _name,
                                      "the name");

    // texts the layer reads whole
    if (!clean)
    {
        return clean;
    }

    return this->run_layer(
               "drop_constraint",
               [&_name, _if_exists](
            face::DNeo4j& _db
               )
               {
                   return _db.drop_constraint(_name,
                                              missing_flag(_if_exists));
               });
}

DResult<std::vector<std::string>>
DNeo4jConnection::list_constraints(
    const std::string& _label,
    DNeo4jEntity       _of
) const
{
    DResult<void> clean = refuse_nuls("list_constraints",
                                      _label,
                                      "the label");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    std::vector<std::string> names;
    DResult<void>            asked =
        this->ask_layer("list_constraints",
                        [&_label, _of, &names](
            const face::DNeo4j& _db
                        )
                        {
                            return _db.list_constraints(optional_arg(_label),
                                                        entity_flag(_of),
                                                        names);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return names;
}

DResult<DBufferedResultSet>
DNeo4jConnection::describe_constraints(
    const std::string& _label,
    DNeo4jEntity       _of
) const
{
    DResult<void> clean = refuse_nuls("describe_constraints",
                                      _label,
                                      "the label");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    face::DRows   rows;
    DResult<void> asked = this->ask_layer(
        "describe_constraints",
        [&_label, _of, &rows](
            const face::DNeo4j& _db
        )
        {
            return _db.describe_constraints(optional_arg(_label),
                                            entity_flag(_of),
                                            rows);
        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return DBufferedResultSet(std::move(rows));
}

DResult<bool>
DNeo4jConnection::has_index(
    const std::string& _name
) const
{
    DResult<void> clean = refuse_nuls("has_index",
                                      _name,
                                      "the name");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    bool          exists = false;
    DResult<void> asked = this->ask_layer("has_index",
                                          [&_name, &exists](
            const face::DNeo4j& _db
                                          )
                                          {
                                              return _db.has_index_s(_name,
                                                                     exists);
                                          });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return exists;
}

DResult<void>
DNeo4jConnection::create_index(
    const std::string& _name,
    const std::string& _label,
    const std::string& _properties,
    DNeo4jIndexKind    _kind,
    const std::string& _options,
    bool               _if_not_exists,
    DNeo4jEntity       _of
)
{
    DResult<void> clean = refuse_nuls("create_index",
                                      _name,
                                      "the name",
                                      _label,
                                      "the label",
                                      _properties,
                                      "the properties",
                                      _options,
                                      "the options");

    // texts the layer reads whole
    if (!clean)
    {
        return clean;
    }

    const unsigned flags = exists_flag(_if_not_exists) |
                           entity_flag(_of)            |
                           kind_flag(_kind);

    return this->run_layer("create_index",
                           [&_name, &_label, &_properties, &_options, flags](
            face::DNeo4j& _db
                           )
                           {
                               return _db.create_index(optional_arg(_name),
                                                       _label,
                                                       _properties,
                                                       optional_arg(_options),
                                                       flags);
                           });
}

DResult<void>
DNeo4jConnection::drop_index(
    const std::string& _name,
    bool               _if_exists
)
{
    DResult<void> clean = refuse_nuls("drop_index",
                                      _name,
                                      "the name");

    // texts the layer reads whole
    if (!clean)
    {
        return clean;
    }

    return this->run_layer("drop_index",
                           [&_name, _if_exists](
            face::DNeo4j& _db
                           )
                           {
                               return _db.drop_index(_name,
                                                     missing_flag(_if_exists));
                           });
}

DResult<void>
DNeo4jConnection::await_indexes(
    const std::string&   _name,
    std::chrono::seconds _limit
)
{
    DResult<void> clean = refuse_nuls("await_indexes",
                                      _name,
                                      "the name");

    // texts the layer reads whole
    if (!clean)
    {
        return clean;
    }

    // a limit a number of seconds cannot say is refused, not cut short
    if ( (_limit.count() < 0) ||
         (_limit.count() > INT_MAX) )
    {
        return internal::fail(DFailureKind::query,
                              D_DB_INVALID_ARGUMENT,
                              "Neo4j await_indexes: the limit is below 0, or "
                              "too long");
    }

    const unsigned seconds = static_cast<unsigned>(_limit.count());

    return this->run_layer("await_indexes",
                           [&_name, seconds](
            face::DNeo4j& _db
                           )
                           {
                               return _db.await_indexes(optional_arg(_name),
                                                        seconds);
                           });
}

DResult<std::vector<std::string>>
DNeo4jConnection::list_indexes(
    const std::string& _label,
    DNeo4jEntity       _of
) const
{
    DResult<void> clean = refuse_nuls("list_indexes",
                                      _label,
                                      "the label");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    std::vector<std::string> names;
    DResult<void>            asked =
        this->ask_layer("list_indexes",
                        [&_label, _of, &names](
            const face::DNeo4j& _db
                        )
                        {
                            return _db.list_indexes(optional_arg(_label),
                                                    entity_flag(_of),
                                                    names);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return names;
}

DResult<DBufferedResultSet>
DNeo4jConnection::describe_indexes(
    const std::string& _label,
    DNeo4jEntity       _of
) const
{
    DResult<void> clean = refuse_nuls("describe_indexes",
                                      _label,
                                      "the label");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    face::DRows   rows;
    DResult<void> asked =
        this->ask_layer("describe_indexes",
                        [&_label, _of, &rows](
            const face::DNeo4j& _db
                        )
                        {
                            return _db.describe_indexes(optional_arg(_label),
                                                        entity_flag(_of),
                                                        rows);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return DBufferedResultSet(std::move(rows));
}

// settings and upkeep
DResult<void>
DNeo4jConnection::set_access(
    DNeo4jAccess _access
)
{
    return this->run_layer(
        "set_access",
        [_access](
            face::DNeo4j& _db
        )
        {
            return _db.set_access(static_cast<enum dj_neo4j_access>(_access));
        });
}

DNeo4jAccess
DNeo4jConnection::get_access() const noexcept
{
    return static_cast<DNeo4jAccess>(m_db.get_access());
}

/*
DNeo4jConnection::set_transaction_timeout
  The layer refuses a limit below 0, as it does one past a long's.
*/
DResult<void>
DNeo4jConnection::set_transaction_timeout(
    std::chrono::milliseconds _timeout
)
{
    const long limit = limit_of(_timeout);

    return this->run_layer("set_transaction_timeout",
                           [limit](
            face::DNeo4j& _db
                           )
                           {
                               return _db.set_transaction_timeout(limit);
                           });
}

std::chrono::milliseconds
DNeo4jConnection::get_transaction_timeout() const noexcept
{
    return std::chrono::milliseconds(m_db.get_transaction_timeout());
}

DResult<void>
DNeo4jConnection::set_fetch_size(
    re_std::int64_t _records
)
{
    return this->run_layer("set_fetch_size",
                           [_records](
            face::DNeo4j& _db
                           )
                           {
                               return _db.set_fetch_size(_records);
                           });
}

re_std::int64_t
DNeo4jConnection::get_fetch_size() const noexcept
{
    return m_db.get_fetch_size();
}

DResult<std::string>
DNeo4jConnection::get_server_setting(
    const std::string& _name
) const
{
    DResult<void> clean = refuse_nuls("get_server_setting",
                                      _name,
                                      "the name");

    // texts the layer reads whole
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    std::string   value;
    DResult<void> asked =
        this->ask_layer("get_server_setting",
                        [&_name, &value](
            const face::DNeo4j& _db
                        )
                        {
                            return _db.get_server_setting(_name,
                                                          value);
                        });

    // the answer, once there is one
    if (!asked)
    {
        return internal::fail(std::move(asked.error()));
    }

    return value;
}

DResult<void>
DNeo4jConnection::set_server_setting(
    const std::string& _name,
    const std::string& _value
)
{
    DResult<void> clean = refuse_nuls("set_server_setting",
                                      _name,
                                      "the name",
                                      _value,
                                      "the value");

    // texts the layer reads whole
    if (!clean)
    {
        return clean;
    }

    return this->run_layer(
               "set_server_setting",
               [&_name, &_value](
            face::DNeo4j& _db
               )
               {
                   return _db.set_server_setting(_name,
                                                 optional_arg(_value));
               });
}

DResult<void>
DNeo4jConnection::analyze(
    const std::string& _index
)
{
    DResult<void> clean = refuse_nuls("analyze",
                                      _index,
                                      "the index");

    // texts the layer reads whole
    if (!clean)
    {
        return clean;
    }

    return this->run_layer("analyze",
                           [&_index](
            face::DNeo4j& _db
                           )
                           {
                               return _db.analyze(optional_arg(_index));
                           });
}

DResult<void>
DNeo4jConnection::clear_query_caches()
{
    return this->run_layer("clear_query_caches",
                           [](
            face::DNeo4j& _db
                           )
                           {
                               return _db.clear_query_caches();
                           });
}

DResult<void>
DNeo4jConnection::checkpoint()
{
    return this->run_layer("checkpoint",
                           [](
            face::DNeo4j& _db
                           )
                           {
                               return _db.checkpoint();
                           });
}

// bookmarks
std::string
DNeo4jConnection::get_bookmark() const
{
    return m_db.bookmark();
}

DResult<void>
DNeo4jConnection::set_bookmarks(
    const std::vector<std::string>& _bookmarks
)
{
    std::vector<const char*> given;

    given.reserve(_bookmarks.size());

    for (const std::string& bookmark : _bookmarks)
    {
        DResult<void> clean = refuse_nuls("set_bookmarks",
                                          bookmark,
                                          "a bookmark");

        // texts the layer reads whole
        if (!clean)
        {
            return clean;
        }

        given.push_back(bookmark.c_str());
    }

    return this->run_layer("set_bookmarks",
                           [&given](
            face::DNeo4j& _db
                           )
                           {
                               return _db.set_bookmarks(given.data(),
                                                        given.size());
                           });
}

// the server
unsigned long
DNeo4jConnection::server_version_number() const noexcept
{
    return m_db.server_version_number();
}

bool
DNeo4jConnection::server_at_least(
    unsigned _major,
    unsigned _minor,
    unsigned _patch
) const noexcept
{
    return m_db.server_at_least(_major,
                                _minor,
                                _patch);
}

std::string
DNeo4jConnection::get_server_agent() const
{
    return m_db.server_agent();
}

unsigned
DNeo4jConnection::get_bolt_version() const noexcept
{
    return m_db.bolt_version();
}

std::string
DNeo4jConnection::get_connection_id() const
{
    return m_db.connection_id();
}

bool
DNeo4jConnection::supports(
    enum dj_neo4j_feature _feature
) const noexcept
{
    return m_db.supports(_feature);
}

// the latest failure
std::string
DNeo4jConnection::get_error_name() const
{
    return m_db.error_name();
}

std::string
DNeo4jConnection::get_error_gql_status() const
{
    return m_db.error_gql_status();
}

// the configuration and the face
/*
DNeo4jConnection::get_neo4j_config
  The base is the connection's own, which connect(config) and use_database
change.
*/
DNeo4jConnectConfig
DNeo4jConnection::get_neo4j_config() const
{
    DNeo4jConnectConfig config = m_neo4j_config;

    config.m_base = this->m_config;

    return config;
}

void
DNeo4jConnection::set_neo4j_config(
    const DNeo4jConnectConfig& _config
)
{
    m_neo4j_config = _config;
    this->m_config = _config.m_base;

    return;
}

face::DNeo4j&
DNeo4jConnection::get_face() noexcept
{
    return m_db;
}

const face::DNeo4j&
DNeo4jConnection::get_face() const noexcept
{
    return m_db;
}

// hooks
/*
DNeo4jConnection::connect_impl
  The handle is made in a face of its own, and the object takes it only once it
is open. An address may name a database, which is the configuration's from then
on.
*/
DResult<void>
DNeo4jConnection::connect_impl()
{
    const DConnectionConfig& base  = this->m_config;
    face::DNeo4j             opened;
    face::DText              reason;
    connect_settings         settings;

    m_neo4j_config.m_base = base;

    DResult<void> ready = refuse_config(m_neo4j_config);

    if (!ready)
    {
        return ready;
    }

    add_base_settings(base,
                      settings);
    add_own_settings(m_neo4j_config,
                     settings);

    if (settings.refusal())
    {
        return internal::fail(*settings.refusal());
    }

    // an address says where; without one the host and the port do, and a
    // connection the program made is there already
    const bool                      placed  = ( (m_adopting) ||
                                                (!m_neo4j_config
                                                      .m_connection_uri
                                                      .empty()) );
    const struct ::dj_neo4j_options options =
    {
        (placed) ? nullptr
                 : optional_c_str(base.m_host),
        optional_c_str(base.m_username),
        optional_c_str(base.m_password),
        optional_c_str(base.m_database),
        (placed) ? 0u
                 : static_cast<unsigned>(base.m_port),
        (m_adopting) ? nullptr
                     : optional_c_str(m_neo4j_config.m_connection_uri)
    };
    const int                       result  =
        (m_adopting) ? opened.adopt(m_adopting->m_transport,
                                    m_adopting->m_owned,
                                    &options,
                                    settings.data(),
                                    settings.size(),
                                    reason)
                     : opened.connect_with(&options,
                                           settings.data(),
                                           settings.size(),
                                           reason);

    // a failure, in the words of whoever refused it
    if (result != 0)
    {
        const char* const name = d_neo4j_result_name(result);

        return internal::fail(
                   DFailureKind::connection,
                   result,
                   std::string("Neo4j connect: ") +
                       ((reason.is_null()) ? d_neo4j_result_message(result)
                                           : reason.c_str()) +
                       " (" +
                       ((name[0] != '\0') ? std::string(name)
                                          : std::to_string(result)) +
                       ")");
    }

    this->m_config.m_database = opened.database();
    m_db                      = std::move(opened);

    return DResult<void>();
}

void
DNeo4jConnection::disconnect_impl() noexcept
{
    (void)m_db.close();

    return;
}

bool
DNeo4jConnection::is_connected_impl() const noexcept
{
    return m_db.is_open();
}

/*
DNeo4jConnection::ping_impl
  A ping changes nothing a caller can see, and the face's is not const.
*/
bool
DNeo4jConnection::ping_impl() const noexcept
{
    return (const_cast<face::DNeo4j&>(m_db).ping() == 0);
}

DResult<face::DRows>
DNeo4jConnection::execute_query_impl(
    const std::string& _cypher
)
{
    face::DRows   rows;
    DResult<void> ran = m_check(m_db.query_rows(rows,
                                                _cypher),
                                DFailureKind::query,
                                "execute_query");

    // the records, once it ran
    if (!ran)
    {
        return internal::fail(std::move(ran.error()));
    }

    return rows;
}

DResult<re_std::int64_t>
DNeo4jConnection::execute_update_impl(
    const std::string& _cypher
)
{
    re_std::int64_t changes = 0;
    int             result  = m_db.exec(_cypher);

    result = (result == 0) ? changes_of(m_db.handle(),
                                        changes)
                           : result;

    DResult<void> ran = m_check(result,
                                DFailureKind::query,
                                "execute_update");

    // what it changed, once it ran
    if (!ran)
    {
        return internal::fail(std::move(ran.error()));
    }

    return changes;
}

DResult<DNeo4jStatement>
DNeo4jConnection::prepare_impl(
    const std::string& _cypher
)
{
    return DNeo4jStatement(m_db.handle(),
                           _cypher);
}

std::string
DNeo4jConnection::get_server_version_impl() const
{
    return m_db.server_version();
}

/*
DNeo4jConnection::get_last_insert_id_impl
  A statement makes any number of nodes, each named by a text, so none is the
last: RETURN elementId(n) gives them.
*/
DResult<re_std::int64_t>
DNeo4jConnection::get_last_insert_id_impl() const
{
    return internal::fail(DFailureKind::query,
                          D_DB_UNSUPPORTED,
                          "Neo4j get_last_insert_id: a node's id is a text; a "
                          "statement returns it, RETURN elementId(n)");
}

DResult<void>
DNeo4jConnection::begin_transaction_impl()
{
    return m_check(m_db.begin(),
                   DFailureKind::transaction,
                   "begin_transaction");
}

DResult<void>
DNeo4jConnection::commit_impl()
{
    return m_check(m_db.commit(),
                   DFailureKind::transaction,
                   "commit");
}

DResult<void>
DNeo4jConnection::rollback_impl()
{
    return m_check(m_db.rollback(),
                   DFailureKind::transaction,
                   "rollback");
}

bool
DNeo4jConnection::in_transaction_impl() const noexcept
{
    return m_db.in_transaction();
}

struct ::dj_neo4j*
DNeo4jConnection::native_handle_impl() const noexcept
{
    return m_db.handle();
}

// private
DResult<void>
DNeo4jConnection::m_check(
    int          _result,
    DFailureKind _kind,
    const char*  _operation
) const
{
    // only a failure is one
    if (_result != 0)
    {
        return internal::fail(DNeo4jLayer::fail(m_db.handle(),
                                                _kind,
                                                _operation,
                                                _result));
    }

    return DResult<void>();
}

NS_END  // neo4j
NS_END  // db
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
