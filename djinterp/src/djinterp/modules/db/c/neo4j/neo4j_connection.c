/*******************************************************************************
* djinterp [db]                                               neo4j_connection.c
*
* Implementation of neo4j_connection.h: what a program asks of a connection,
* read into one plan, and the handle that is made by it.
*   The plan is read once, before anything is sent, so that a mistake in it
* costs no round trip and says what is wrong; and it is kept, so that the
* connection can be made again. The address text comes first, each option given
* replaces what the text says, and the settings come last.
*   A handle always exists while a connection is being made, since that is where
* a failure's words are kept; where none comes of it the words are copied out
* and the handle is let go. The password is wiped before its memory is freed,
* and no message ever holds the address text, which may have the password in it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_connection.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_connection.h"  // corresponding header
// std
#include <stdlib.h>  // free, malloc
#include <string.h>  // memchr, memcpy, memset, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/c/dversion.h"  // D_VERSION_STRING
#include "../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_text
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // D_DB_*
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_common.h"  // the results
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_connection_options.h"  // the options
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_value.h"  // d_neo4j_value_string
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_connection.h"  // D_INTERNAL_NEO4J_CONNECT_TIMEOUT_MS
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_digest.h"  // d_net_wipe
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // dj_net_connection
#include "../../../../../../inc/djinterp/modules/net/c/net_url.h"  // d_net_url_*
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"  // d_tcp_connection_init
#include "../db_internal.h"  // dj_internal_db_names
#include "./neo4j_internal.h"  // struct dj_neo4j, the session
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t

#if (D_INTERNAL_NEO4J == 1)


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// PORT_DEFAULT
//   constant: Bolt's port.
static const unsigned PORT_DEFAULT = 7687u;

// dj_internal_neo4j_port
//   table: PORT_DEFAULT, as an address writes it.
static const char dj_internal_neo4j_port[] = "7687";

// PORT_MAX
//   constant: the largest port there is.
static const unsigned PORT_MAX = 65535u;

// TIMEOUT_MAX
//   constant: the longest wait, in milliseconds, which a 32-bit long holds.
static const unsigned long TIMEOUT_MAX = 2147483647ul;

// dj_internal_neo4j_scheme
//   struct: a scheme of the address text, and what it asks for.
struct dj_internal_neo4j_scheme
{
    const char*       name;    // without the ://
    bool              routed;  // through the cluster's routing table
    enum dj_neo4j_tls tls;     // plain, checked, or any certificate
};

// dj_internal_neo4j_schemes
//   table: every scheme there is, Neo4j's own six.
static const struct dj_internal_neo4j_scheme dj_internal_neo4j_schemes[] =
{
    { "bolt",      false, D_NEO4J_TLS_OFF             },
    { "bolt+s",    false, D_NEO4J_TLS_VERIFY          },
    { "bolt+ssc",  false, D_NEO4J_TLS_ANY_CERTIFICATE },
    { "neo4j",     true,  D_NEO4J_TLS_OFF             },
    { "neo4j+s",   true,  D_NEO4J_TLS_VERIFY          },
    { "neo4j+ssc", true,  D_NEO4J_TLS_ANY_CERTIFICATE }
};


//==============================================================================
// THE PLAN
//==============================================================================

/**
 * @brief Copies a text into the plan.
 *
 * @param[in,out] _db    the handle.
 * @param[in]     _text  the text.
 * @return the copy, which lives as long as the handle; `NULL` when memory ran
 *         out, recorded.
 */
static
char*
d_internal_keep_text(
    struct dj_neo4j* _db,
    const char*      _text
)
{
    const size_t size = strlen(_text) + 1u;
    char* const  copy = (char*)d_neo4j_internal_arena_take(&_db->plan.texts,
                                                           size,
                                                           1u);

    if (!copy)
    {
        (void)d_neo4j_internal_fail(_db,
                                    D_NEO4J_LAYER_NO_MEMORY,
                                    "out of memory for the options");

        return NULL;
    }

    memcpy(copy,
           _text,
           size);

    return copy;
}

/**
 * @brief Keeps a part of the address text, its percent escapes read.
 *
 * @param[in,out] _db    the handle.
 * @param[in]     _part  the part.
 * @param[in]     _what  what it is, for a refusal's words.
 * @param[out]    _out   receives the text, which lives as long as the handle.
 * @return 0; D_DB_INVALID_ARGUMENT for one that holds a NUL; or
 *         D_NEO4J_LAYER_NO_MEMORY. Each is recorded.
 */
static
int
d_internal_keep_part(
    struct dj_neo4j*    _db,
    struct dj_pack_text _part,
    const char*         _what,
    char**              _out
)
{
    const size_t capacity = _part.length + 1u;
    size_t       length   = 0u;
    char* const  copy     = (char*)d_neo4j_internal_arena_take(&_db->plan.texts,
                                                               capacity,
                                                               1u);

    if (!copy)
    {
        return d_neo4j_internal_fail(_db,
                                     D_NEO4J_LAYER_NO_MEMORY,
                                     "out of memory for the options");
    }

    // an empty part decodes to the empty text the arena gave
    if ( (_part.length > 0u) &&
         ( (d_net_url_decode(_part,
                             copy,
                             capacity,
                             &length) !=
                D_NET_URL_OK) ||
           (strlen(copy) != length) ) )
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_INVALID_ARGUMENT,
                                     "the address's %s holds a NUL",
                                     _what);
    }

    *_out = copy;

    return 0;
}

/**
 * @brief Reads the routing context: pairs of a key and a value, parted by `&`.
 *
 * @param[in,out] _db     the handle, whose plan takes them.
 * @param[in]     _query  what follows the address's `?`.
 * @return 0, or a failure, recorded.
 *
 * `address` is the layer's own to say (d_internal_write_context), and a key
 * given twice would leave the server to choose.
 */
static
int
d_internal_read_context(
    struct dj_neo4j*    _db,
    struct dj_pack_text _query
)
{
    struct dj_internal_neo4j_plan* const plan  = &_db->plan;
    size_t                               count = 1u;
    size_t                               at    = 0u;

    for (size_t i = 0u; i < _query.length; ++i)
    {
        count += (_query.data[i] == '&') ? 1u
                                         : 0u;
    }

    struct dj_neo4j_entry* const pairs =
        (struct dj_neo4j_entry*)d_neo4j_internal_arena_take(&plan->texts,
                                                            count,
                                                            sizeof(*pairs));

    if (!pairs)
    {
        return d_neo4j_internal_fail(_db,
                                     D_NEO4J_LAYER_NO_MEMORY,
                                     "out of memory for the options");
    }

    for (size_t i = 0u; i < count; ++i)
    {
        const char* const from  = _query.data + at;
        const size_t      left  = _query.length - at;
        const char* const and   = (const char*)memchr(from,
                                                      '&',
                                                      left);
        const size_t      size  = (and) ? (size_t)(and - from)
                                        : left;
        const char* const equal = (const char*)memchr(from,
                                                      '=',
                                                      size);
        const size_t      name  = (equal) ? (size_t)(equal - from)
                                          : 0u;
        char*             key   = NULL;
        char*             value = NULL;
        int               result = 0;

        if (name > 0u)
        {
            result = d_internal_keep_part(_db,
                                          d_pack_text_from_span(from,
                                                                name),
                                          "routing context",
                                          &key);
            result = (result == 0)
                         ? d_internal_keep_part(_db,
                                                d_pack_text_from_span(
                                                    equal + 1,
                                                    (size - name) - 1u),
                                                "routing context",
                                                &value)
                         : result;
        }

        if (result != 0)
        {
            return result;
        }

        bool good = ( (key) &&
                      (strcmp(key,
                              "address") != 0) );

        for (size_t j = 0u; (j < i) && (good); ++j)
        {
            good = (strcmp(pairs[j].key,
                           key) != 0);
        }

        if (!good)
        {
            return d_neo4j_internal_fail(_db,
                                         D_DB_INVALID_ARGUMENT,
                                         "the routing context is key=value "
                                         "pairs parted by '&', each key given "
                                         "once and none of them \"address\"");
        }

        pairs[i].key   = key;
        pairs[i].value = d_neo4j_value_string(value);
        at            += size + 1u;
    }

    plan->context       = pairs;
    plan->context_count = count;

    return 0;
}

/**
 * @brief Finds what an address's scheme asks for.
 *
 * @param[in] _name  the scheme, in any case.
 * @return its row; `NULL` for one that is not Neo4j's.
 */
static
const struct dj_internal_neo4j_scheme*
d_internal_find_scheme(
    struct dj_pack_text _name
)
{
    const size_t count = sizeof(dj_internal_neo4j_schemes) /
                         sizeof(dj_internal_neo4j_schemes[0]);

    for (size_t i = 0u; i < count; ++i)
    {
        if (d_net_ascii_ieq(
                _name,
                d_pack_text_from_cstr(dj_internal_neo4j_schemes[i].name)))
        {
            return &dj_internal_neo4j_schemes[i];
        }
    }

    return NULL;
}

/**
 * @brief Reads the parts of an address that say who and which database: the
 *        user and the password before its host, and a name after it.
 *
 * @param[in,out] _db   the handle, whose plan takes them.
 * @param[in]     _url  the address, parsed.
 * @return 0, or a failure, recorded.
 */
static
int
d_internal_read_address_names(
    struct dj_neo4j*         _db,
    const struct dj_net_url* _url
)
{
    struct dj_internal_neo4j_plan* const plan = &_db->plan;
    const char* const   names  = _url->userinfo.data;
    const size_t        length = _url->userinfo.length;
    struct dj_pack_text path   = _url->path;
    int                 result = 0;

    if (length > 0u)
    {
        const char* const colon = (const char*)memchr(names,
                                                      ':',
                                                      length);
        const size_t      size  = (colon) ? (size_t)(colon - names)
                                          : length;
        char*             user  = NULL;

        result     = d_internal_keep_part(_db,
                                          d_pack_text_from_span(names,
                                                                size),
                                          "user",
                                          &user);
        plan->user = user;

        if ( (result == 0) &&
             (colon) )
        {
            result = d_internal_keep_part(_db,
                                          d_pack_text_from_span(
                                              colon + 1,
                                              (length - size) - 1u),
                                          "password",
                                          &plan->password);
        }
    }

    // after the slash, a name and no other slash
    if (path.length > 1u)
    {
        path = d_pack_text_from_span(path.data + 1,
                                     path.length - 1u);

        if (memchr(path.data,
                   '/',
                   path.length))
        {
            return d_neo4j_internal_fail(_db,
                                         D_DB_INVALID_ARGUMENT,
                                         "the address has more after its host "
                                         "than a database's name");
        }

        // the handle's own copy is what d_neo4j_use may replace
        char* name = NULL;

        result = (result == 0) ? d_internal_keep_part(_db,
                                                      path,
                                                      "database",
                                                      &name)
                               : result;
        result = (result == 0) ? d_neo4j_use(_db,
                                             name)
                               : result;
    }

    return result;
}

/**
 * @brief Reads the address text into the plan.
 *
 * @param[in,out] _db    the handle.
 * @param[in]     _text  the text.
 * @return 0, or a failure, recorded, which says what is wrong with the text
 *         without quoting it.
 */
static
int
d_internal_read_address(
    struct dj_neo4j* _db,
    const char*      _text
)
{
    struct dj_internal_neo4j_plan* const plan = &_db->plan;
    struct dj_net_url      url;       // filled before it is read
    struct dj_net_endpoint endpoint;  // filled before it is read
    size_t                 at    = 0u;
    const enum dj_net_url_error error =
        d_net_url_parse(d_pack_text_from_cstr(_text),
                        &url,
                        &at);

    if (error != D_NET_URL_OK)
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_INVALID_ARGUMENT,
                                     "the address does not read as one: %s, at "
                                     "character %lu",
                                     d_net_url_error_name(error),
                                     (unsigned long)at + 1ul);
    }

    const struct dj_internal_neo4j_scheme* const scheme =
        d_internal_find_scheme(url.scheme);

    if (!scheme)
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_INVALID_ARGUMENT,
                                     "the address begins with neither bolt:// "
                                     "nor neo4j://, nor either with +s or "
                                     "+ssc");
    }

    // the port left out is Bolt's, a scheme net's own table does not have
    if ( (!url.has_port) ||
         (url.port_text.length == 0u) )
    {
        url.has_port  = true;
        url.port      = (dj_net_port)PORT_DEFAULT;
        url.port_text = d_pack_text_from_cstr(dj_internal_neo4j_port);
    }

    if (d_net_url_endpoint(&url,
                           &endpoint) != D_NET_OK)
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_INVALID_ARGUMENT,
                                     "the address has no host, or one that is "
                                     "none, or port 0");
    }

    if ( (url.has_fragment) ||
         ( (url.has_query) &&
           (!scheme->routed) ) )
    {
        return d_neo4j_internal_fail(
                   _db,
                   D_DB_INVALID_ARGUMENT,
                   "the address has a part its scheme does "
                   "not take: a routing context is neo4j://'s "
                   "alone, and nothing follows a '#'");
    }

    plan->routed = scheme->routed;
    plan->tls    = scheme->tls;
    plan->port   = endpoint.port;
    plan->host   = d_internal_keep_text(_db,
                                        endpoint.host);

    if (!plan->host)
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    const int result = d_internal_read_address_names(_db,
                                                     &url);

    return ( (result == 0) &&
             (url.query.length > 0u) ) ? d_internal_read_context(_db,
                                                                 url.query)
                                       : result;
}

/**
 * @brief Reads the options into the plan, over what the address text says.
 *
 * @param[in,out] _db       the handle, its plan holding the defaults.
 * @param[in]     _options  the options; may be `NULL`.
 * @return 0, or a failure, recorded.
 */
static
int
d_internal_read_options(
    struct dj_neo4j*               _db,
    const struct dj_neo4j_options* _options
)
{
    struct dj_internal_neo4j_plan* const plan   = &_db->plan;
    int                                  result = 0;

    if (!_options)
    {
        return 0;
    }

    const bool where = ( (_options->host) ||
                         (_options->port != 0u) );

    // one place says where
    if ( ( (_options->uri) &&
           (where) )  ||
         ( (_db->given) &&
           ( (_options->uri) ||
             (where) ) ) )
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_INVALID_ARGUMENT,
                                     (_db->given)
                                         ? "a connection given goes where it "
                                           "goes: no host, port or address "
                                           "beside it"
                                         : "a host or a port beside an address "
                                           "text, which has its own");
    }

    if (_options->port > PORT_MAX)
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_INVALID_ARGUMENT,
                                     "a port is at most %u",
                                     PORT_MAX);
    }

    if (_options->uri)
    {
        result = d_internal_read_address(_db,
                                         _options->uri);
    }

    if (_options->port != 0u)
    {
        plan->port = _options->port;
    }

    const struct
    {
        const char*  from;  // the option
        const char** to;    // where the plan has it
    } texts[] =
    {
        { _options->host, &plan->host },
        { _options->user, &plan->user }
    };

    for (size_t i = 0u; (i < 2u) && (result == 0); ++i)
    {
        if (texts[i].from)
        {
            *texts[i].to = d_internal_keep_text(_db,
                                                texts[i].from);
            result       = (*texts[i].to) ? 0
                                          : D_NEO4J_LAYER_NO_MEMORY;
        }
    }

    if ( (result == 0) &&
         (_options->password) )
    {
        plan->password = d_internal_keep_text(_db,
                                              _options->password);
        result         = (plan->password) ? 0
                                          : D_NEO4J_LAYER_NO_MEMORY;
    }

    return ( (result == 0) &&
             (_options->database) ) ? d_neo4j_use(_db,
                                                  _options->database)
                                    : result;
}

/**
 * @brief Gives where the plan keeps a setting that is a text and no more.
 *
 * @param[in,out] _plan  the plan.
 * @param[in]     _name  the setting.
 * @return the place; `NULL` for a setting of any other sort.
 */
static
const char**
d_internal_text_setting(
    struct dj_internal_neo4j_plan* _plan,
    enum dj_neo4j_setting_name     _name
)
{
    switch (_name)
    {
        case D_NEO4J_SETTING_USER_AGENT:
            return &_plan->agent;
        case D_NEO4J_SETTING_TLS_CA_FILE:
            return &_plan->ca_file;
        case D_NEO4J_SETTING_TLS_CERTIFICATE_FILE:
            return &_plan->certificate;
        case D_NEO4J_SETTING_TLS_KEY_FILE:
            return &_plan->key;
        case D_NEO4J_SETTING_AUTH_SCHEME:
            return &_plan->scheme;
        case D_NEO4J_SETTING_AUTH_REALM:
            return &_plan->realm;
        case D_NEO4J_SETTING_IMPERSONATE:
            return &_plan->impersonated;
        case D_NEO4J_SETTING_NOTIFICATIONS:
            return &_plan->notify;
        default:
            return NULL;
    }
}

/**
 * @brief Reads a setting that is a number into the plan.
 *
 * @param[in,out] _plan     the plan.
 * @param[in]     _setting  the setting.
 * @return `true`; `false` for a number outside the setting's range, or a name
 *         that is no setting's.
 */
static
bool
d_internal_read_number(
    struct dj_internal_neo4j_plan* _plan,
    const struct dj_neo4j_setting* _setting
)
{
    const unsigned long number = _setting->number;

    switch (_setting->name)
    {
        case D_NEO4J_SETTING_CONNECT_TIMEOUT:
            _plan->connect_ms = (long)number;

            return (number <= TIMEOUT_MAX);
        case D_NEO4J_SETTING_IO_TIMEOUT:
            _plan->io_ms = (long)number;

            return (number <= TIMEOUT_MAX);
        case D_NEO4J_SETTING_FETCH_SIZE:
            // 0 is every record at once, which Bolt writes as -1
            _plan->fetch = (number == 0ul) ? -1
                                           : (int64_t)number;

            return (number <= TIMEOUT_MAX);
        case D_NEO4J_SETTING_TLS:
            _plan->tls = (enum dj_neo4j_tls)number;

            return (number <= (unsigned long)D_NEO4J_TLS_ANY_CERTIFICATE);
        case D_NEO4J_SETTING_ACCESS:
            _plan->access = (enum dj_neo4j_access)number;

            return (number <= (unsigned long)D_NEO4J_ACCESS_READ);
        default:
            return false;
    }
}

/**
 * @brief Reads the settings into the plan, in order.
 *
 * @param[in,out] _db        the handle.
 * @param[in]     _settings  the settings.
 * @param[in]     _count     how many.
 * @return 0, or a failure, recorded.
 */
static
int
d_internal_read_settings(
    struct dj_neo4j*               _db,
    const struct dj_neo4j_setting* _settings,
    size_t                         _count
)
{
    for (size_t i = 0u; i < _count; ++i)
    {
        const struct dj_neo4j_setting* const setting = &_settings[i];
        const char** const place = d_internal_text_setting(&_db->plan,
                                                           setting->name);
        const bool mark = (setting->name == D_NEO4J_SETTING_BOOKMARK);

        // a text, which must be there and hold something
        if ( ( (place) ||
               (mark) ) &&
             ( (!setting->text) ||
               (setting->text[0] == '\0') ) )
        {
            return d_neo4j_internal_fail(_db,
                                         D_DB_INVALID_ARGUMENT,
                                         "setting %lu of %lu needs a text",
                                         (unsigned long)i + 1ul,
                                         (unsigned long)_count);
        }

        if (place)
        {
            *place = d_internal_keep_text(_db,
                                          setting->text);

            if (!*place)
            {
                return D_NEO4J_LAYER_NO_MEMORY;
            }
        }
        else if (mark)
        {
            if (!d_internal_db_names_add(&_db->bookmarks,
                                         setting->text))
            {
                return d_neo4j_internal_fail(_db,
                                             D_NEO4J_LAYER_NO_MEMORY,
                                             "out of memory for the bookmarks");
            }
        }
        else if (!d_internal_read_number(&_db->plan,
                                         setting))
        {
            return d_neo4j_internal_fail(_db,
                                         D_DB_INVALID_ARGUMENT,
                                         "setting %lu of %lu is none the layer "
                                         "has, or outside its range",
                                         (unsigned long)i + 1ul,
                                         (unsigned long)_count);
        }
    }

    const char* const notify = _db->plan.notify;

    // the server would hang up on any other
    if ( (notify)                  &&
         (strcmp(notify,
                 "OFF") != 0)      &&
         (strcmp(notify,
                 "WARNING") != 0)  &&
         (strcmp(notify,
                 "INFORMATION") != 0) )
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_INVALID_ARGUMENT,
                                     "the least severe notification to send is "
                                     "OFF, WARNING or INFORMATION");
    }

    return 0;
}

/**
 * @brief Reads all a program asks for into a new handle's plan.
 *
 * @param[in,out] _db        the handle, all zero but for a connection given.
 * @param[in]     _options   the options; may be `NULL`.
 * @param[in]     _settings  the settings.
 * @param[in]     _count     how many.
 * @return 0, or a failure, recorded.
 */
static
int
d_internal_make_plan(
    struct dj_neo4j*               _db,
    const struct dj_neo4j_options* _options,
    const struct dj_neo4j_setting* _settings,
    size_t                         _count
)
{
    struct dj_internal_neo4j_plan* const plan  = &_db->plan;
    const char* const                    agent = D_INTERNAL_NEO4J_USER_AGENT;

    plan->host       = "localhost";
    plan->port       = PORT_DEFAULT;
    plan->agent      = (agent) ? agent
                               : "djinterp/" D_VERSION_STRING;
    plan->connect_ms = D_INTERNAL_NEO4J_CONNECT_TIMEOUT_MS;
    plan->fetch      = D_INTERNAL_NEO4J_FETCH_SIZE;

    int result = d_internal_read_options(_db,
                                         _options);

    result = (result == 0) ? d_internal_read_settings(_db,
                                                      _settings,
                                                      _count)
                           : result;

    // whoever gives a name has a password too, unless a setting says otherwise
    if (!plan->scheme)
    {
        plan->scheme = (plan->user) ? "basic"
                                    : "none";
    }

    return result;
}


//==============================================================================
// 1.  CONNECTIONS
//==============================================================================

// 1.1    Connecting and closing
//------------------------------------------------------------------------------
/**
 * @brief Frees a handle whose connection is closed, its password wiped first.
 *
 * @param[in] _db  the handle.
 */
static
void
d_internal_free(
    struct dj_neo4j* _db
)
{
    if (_db->plan.password)
    {
        d_net_wipe(_db->plan.password,
                   strlen(_db->plan.password));
    }

    d_neo4j_internal_arena_release(&_db->plan.texts);
    d_neo4j_internal_arena_release(&_db->scratch);
    d_neo4j_internal_arena_release(&_db->summary_arena);
    d_internal_db_buffer_release(&_db->request);
    d_internal_db_buffer_release(&_db->output);
    d_internal_db_buffer_release(&_db->reply);
    d_internal_db_buffer_release(&_db->last.text);
    d_internal_db_names_release(&_db->bookmarks);
    free(_db->bookmark);
    free(_db->database);
    free(_db);

    return;
}

/**
 * @brief Makes a handle: a plan of what is asked for, and a connection by it.
 *
 * @param[in]  _given     the program's own connection; `NULL` has the layer
 *                        make one.
 * @param[in]  _options   the options; may be `NULL`.
 * @param[in]  _settings  the settings; may be `NULL` when `_count` is 0.
 * @param[in]  _count     how many.
 * @param[out] _db        receives the handle; `NULL` on failure.
 * @param[out] _message   as d_neo4j_connect_with's.
 * @return as d_neo4j_connect_with.
 */
static
int
d_internal_connect(
    struct dj_net_connection*      _given,
    const struct dj_neo4j_options* _options,
    const struct dj_neo4j_setting* _settings,
    size_t                         _count,
    struct dj_neo4j**              _db,
    char**                         _message
)
{
    if (_message)
    {
        *_message = NULL;
    }

    if (_db)
    {
        *_db = NULL;
    }

    if ( (!_db) ||
         ( (!_settings) &&
           (_count > 0u) ) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    struct dj_neo4j* const db = (struct dj_neo4j*)malloc(sizeof(*db));

    if (!db)
    {
        return D_NEO4J_LAYER_NO_MEMORY;
    }

    memset(db,
           0,
           sizeof(*db));
    d_tcp_connection_init(&db->tcp);
    db->given = _given;

    int result = d_internal_make_plan(db,
                                      _options,
                                      _settings,
                                      _count);

    result = (result == 0) ? d_neo4j_internal_open(db)
                           : result;

    if (result == 0)
    {
        *_db = db;

        return 0;
    }

    // the words outlive the handle where they are asked for
    if (_message)
    {
        const char* const words = d_neo4j_error_message(db);
        const size_t      size  = strlen(words) + 1u;
        char* const       copy  = (char*)malloc(size);

        if (copy)
        {
            memcpy(copy,
                   words,
                   size);
        }

        *_message = copy;
    }

    d_internal_free(db);

    return result;
}

/*
d_neo4j_connect
  Without settings, and without asking why.
*/
int
d_neo4j_connect(
    const struct dj_neo4j_options* _options,
    struct dj_neo4j**              _db
)
{
    return d_internal_connect(NULL,
                              _options,
                              NULL,
                              0u,
                              _db,
                              NULL);
}

/*
d_neo4j_connect_uri
  The text is an option like the others.
*/
int
d_neo4j_connect_uri(
    const char*       _uri,
    struct dj_neo4j** _db
)
{
    struct dj_neo4j_options options;  // filled before it is read

    if (_db)
    {
        *_db = NULL;
    }

    // without a text the options would name localhost
    if (!_uri)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    memset(&options,
           0,
           sizeof(options));
    options.uri = _uri;

    return d_internal_connect(NULL,
                              &options,
                              NULL,
                              0u,
                              _db,
                              NULL);
}

/*
d_neo4j_connect_with
  d_internal_connect, with everything it takes but a connection.
*/
int
d_neo4j_connect_with(
    const struct dj_neo4j_options* _options,
    const struct dj_neo4j_setting* _settings,
    size_t                         _count,
    struct dj_neo4j**              _db,
    char**                         _message
)
{
    return d_internal_connect(NULL,
                              _options,
                              _settings,
                              _count,
                              _db,
                              _message);
}

/*
d_neo4j_adopt
  The connection becomes the handle's to close only once there is a handle, so
that a failure leaves it as the caller had it.
*/
int
d_neo4j_adopt(
    struct dj_net_connection*      _transport,
    bool                           _owned,
    const struct dj_neo4j_options* _options,
    const struct dj_neo4j_setting* _settings,
    size_t                         _count,
    struct dj_neo4j**              _db,
    char**                         _message
)
{
    if (_message)
    {
        *_message = NULL;
    }

    if ( (!_db) ||
         (!d_net_connection_is_complete(_transport)) )
    {
        if (_db)
        {
            *_db = NULL;
        }

        return D_DB_INVALID_ARGUMENT;
    }

    const int result = d_internal_connect(_transport,
                                          _options,
                                          _settings,
                                          _count,
                                          _db,
                                          _message);

    if (result == 0)
    {
        (*_db)->given_owned = _owned;
    }

    return result;
}

/*
d_neo4j_reconnect
  By the same plan. What the program set since stays, being the handle's: the
database, and the bookmarks.
*/
int
d_neo4j_reconnect(
    struct dj_neo4j* _db
)
{
    if (!_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if (_db->given)
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_UNSUPPORTED,
                                     "only the program can make its own "
                                     "connection again");
    }

    d_neo4j_internal_shut(_db,
                          true,
                          D_NEO4J_LAYER_CLOSED);

    return d_neo4j_internal_open(_db);
}

/*
d_neo4j_close
  Cursors may outlive the handle, so each is told that it has none.
*/
int
d_neo4j_close(
    struct dj_neo4j* _db
)
{
    if (!_db)
    {
        return 0;
    }

    d_neo4j_internal_shut(_db,
                          true,
                          D_NEO4J_LAYER_CLOSED);

    for (struct dj_neo4j_cursor* cursor = _db->cursors; cursor;
         cursor = cursor->next)
    {
        cursor->db = NULL;
    }

    if (_db->given_owned)
    {
        d_net_connection_close(_db->given);
    }

    d_internal_free(_db);

    return 0;
}

// 1.2    Liveness
//------------------------------------------------------------------------------
/*
d_neo4j_is_open
  The transport goes with the connection.
*/
bool
d_neo4j_is_open(
    const struct dj_neo4j* _db
)
{
    return ( (_db) &&
             (_db->transport) );
}

/*
d_neo4j_ping
  A RESET is the least a server can be asked, but it would end a transaction, so
in one a statement that does nothing is run in its place. The last statement's
summary stays the program's own.
*/
int
d_neo4j_ping(
    struct dj_neo4j* _db
)
{
    struct dj_neo4j_value metadata = d_neo4j_value_null();

    if (!_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    int result = d_neo4j_internal_settle(_db);

    if (result != 0)
    {
        return result;
    }

    if ( (_db->transaction) &&
         (!_db->failed) )
    {
        const struct dj_internal_neo4j_arena arena     = _db->summary_arena;
        const struct dj_neo4j_value          summary   = _db->summary;
        const int64_t                        available = _db->available_ms;

        memset(&_db->summary_arena,
               0,
               sizeof(_db->summary_arena));
        result = d_neo4j_internal_run(_db,
                                      "RETURN 1",
                                      NULL,
                                      0u,
                                      NULL);
        d_neo4j_internal_arena_release(&_db->summary_arena);
        _db->summary_arena = arena;
        _db->summary       = summary;
        _db->available_ms  = available;

        return result;
    }

    const struct dj_internal_neo4j_writer writer =
        d_neo4j_internal_request(_db,
                                 D_INTERNAL_NEO4J_REQUEST_RESET,
                                 0u);

    result = d_neo4j_internal_queue(_db,
                                    &writer);
    result = (result == 0) ? d_neo4j_internal_send(_db)
                           : result;

    return (result == 0) ? d_neo4j_internal_answer(_db,
                                                   &metadata)
                         : result;
}


//==============================================================================
// 2.  WHAT IT IS SET TO
//==============================================================================

// 2.1    The database
//------------------------------------------------------------------------------
/*
d_neo4j_use
  An empty name is the home database too, as Neo4j's own drivers read one.
*/
int
d_neo4j_use(
    struct dj_neo4j* _db,
    const char*      _database
)
{
    if (!_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if (_db->transaction)
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_UNSUPPORTED,
                                     "a transaction stays in the database it "
                                     "began in");
    }

    char* copy = NULL;

    if ( (_database) &&
         (_database[0] != '\0') )
    {
        const size_t size = strlen(_database) + 1u;

        copy = (char*)malloc(size);

        if (!copy)
        {
            return d_neo4j_internal_fail(_db,
                                         D_NEO4J_LAYER_NO_MEMORY,
                                         "out of memory for the database's "
                                         "name");
        }

        memcpy(copy,
               _database,
               size);
    }

    free(_db->database);
    _db->database = copy;

    return 0;
}

/*
d_neo4j_database
  As it was set.
*/
const char*
d_neo4j_database(
    const struct dj_neo4j* _db
)
{
    return ( (_db) &&
             (_db->database) ) ? _db->database
                               : "";
}

// 2.2    Bookmarks
//------------------------------------------------------------------------------
/*
d_neo4j_bookmark
  As the last transaction's SUCCESS had it.
*/
const char*
d_neo4j_bookmark(
    const struct dj_neo4j* _db
)
{
    return ( (_db) &&
             (_db->bookmark) ) ? _db->bookmark
                               : "";
}

/*
d_neo4j_set_bookmarks
  The new list is whole before the old one goes.
*/
int
d_neo4j_set_bookmarks(
    struct dj_neo4j*   _db,
    const char* const* _bookmarks,
    size_t             _count
)
{
    struct dj_internal_db_names names = { { NULL, 0u, 0u }, { NULL, 0u, 0u },
                                          0u };

    if ( (!_db) ||
         ( (!_bookmarks) &&
           (_count > 0u) ) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    for (size_t i = 0u; i < _count; ++i)
    {
        if (!_bookmarks[i])
        {
            d_internal_db_names_release(&names);

            return d_neo4j_internal_fail(_db,
                                         D_DB_INVALID_ARGUMENT,
                                         "a bookmark is NULL");
        }

        if (!d_internal_db_names_add(&names,
                                     _bookmarks[i]))
        {
            d_internal_db_names_release(&names);

            return d_neo4j_internal_fail(_db,
                                         D_NEO4J_LAYER_NO_MEMORY,
                                         "out of memory for the bookmarks");
        }
    }

    d_internal_db_names_release(&_db->bookmarks);
    _db->bookmarks = names;

    return 0;
}

#else


//==============================================================================
// WITHOUT SOCKETS
//==============================================================================
// Built as stubs (D_CFG_NEO4J 0), nothing can be connected to: each function
// that could fail reports D_DB_UNSUPPORTED, whatever it is given.

/*
d_neo4j_connect
  Without sockets, D_DB_UNSUPPORTED.
*/
int
d_neo4j_connect(
    const struct dj_neo4j_options* _options,
    struct dj_neo4j**              _db
)
{
    return d_neo4j_connect_with(_options,
                                NULL,
                                0u,
                                _db,
                                NULL);
}

/*
d_neo4j_connect_uri
  Without sockets, D_DB_UNSUPPORTED.
*/
int
d_neo4j_connect_uri(
    const char*       _uri,
    struct dj_neo4j** _db
)
{
    (void)_uri;

    return d_neo4j_connect_with(NULL,
                                NULL,
                                0u,
                                _db,
                                NULL);
}

/*
d_neo4j_connect_with
  Without sockets, D_DB_UNSUPPORTED, and its words.
*/
int
d_neo4j_connect_with(
    const struct dj_neo4j_options* _options,
    const struct dj_neo4j_setting* _settings,
    size_t                         _count,
    struct dj_neo4j**              _db,
    char**                         _message
)
{
    const char* const words = d_neo4j_result_message(D_DB_UNSUPPORTED);
    const size_t      size  = strlen(words) + 1u;

    (void)_options;
    (void)_settings;
    (void)_count;

    if (_db)
    {
        *_db = NULL;
    }

    if (_message)
    {
        *_message = (char*)malloc(size);

        if (*_message)
        {
            memcpy(*_message,
                   words,
                   size);
        }
    }

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_adopt
  Without the layer's client, D_DB_UNSUPPORTED: the connection given would do,
but nothing here speaks Bolt over it.
*/
int
d_neo4j_adopt(
    struct dj_net_connection*      _transport,
    bool                           _owned,
    const struct dj_neo4j_options* _options,
    const struct dj_neo4j_setting* _settings,
    size_t                         _count,
    struct dj_neo4j**              _db,
    char**                         _message
)
{
    (void)_transport;
    (void)_owned;

    return d_neo4j_connect_with(_options,
                                _settings,
                                _count,
                                _db,
                                _message);
}

/*
d_neo4j_reconnect
  Without a connection, D_DB_UNSUPPORTED.
*/
int
d_neo4j_reconnect(
    struct dj_neo4j* _db
)
{
    (void)_db;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_close
  Nothing to close.
*/
int
d_neo4j_close(
    struct dj_neo4j* _db
)
{
    (void)_db;

    return 0;
}

/*
d_neo4j_is_open
  Without a connection, false.
*/
bool
d_neo4j_is_open(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return false;
}

/*
d_neo4j_ping
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_ping(
    struct dj_neo4j* _db
)
{
    (void)_db;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_use
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_use(
    struct dj_neo4j* _db,
    const char*      _database
)
{
    (void)_db;
    (void)_database;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_database
  Without a handle, "".
*/
const char*
d_neo4j_database(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return "";
}

/*
d_neo4j_bookmark
  Without a handle, "".
*/
const char*
d_neo4j_bookmark(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return "";
}

/*
d_neo4j_set_bookmarks
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_set_bookmarks(
    struct dj_neo4j*   _db,
    const char* const* _bookmarks,
    size_t             _count
)
{
    (void)_db;
    (void)_bookmarks;
    (void)_count;

    return D_DB_UNSUPPORTED;
}


#endif  // D_INTERNAL_NEO4J == 1
