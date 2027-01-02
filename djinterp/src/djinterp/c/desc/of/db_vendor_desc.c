/*******************************************************************************
* djinterp [desc]                                               db_vendor_desc.c
*
*   desc's describers of db's vendors' types: the connection options of
* PostgreSQL, MariaDB, MongoDB and Neo4j, a setting of each of the last three,
* MongoDB's write counts, and Neo4j's counters, its summary of a statement and
* a transaction's options. For each, its units and its field list; and the
* layout rows as this library was built. A describer reads fields only, so
* this unit calls none of db's functions; what it shows of a secret is
* D_CFG_DESC_OF_DB_SECRETS's to say.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/of/db_vendor_desc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../inc/djinterp/c/desc/of/db_vendor_desc.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint32_t

#if D_INTERNAL_DESC_OF_DB_VENDORS


//==============================================================================
// 1.  COMMON
//==============================================================================

// D_DB_VENDOR_DESC_SECRETS
//   constant: how much of a secret these describers show: 0 whether it is
// set, 1 masked or in full as cfg_desc_of.h says, 2 everything.
#define D_DB_VENDOR_DESC_SECRETS  D_CFG_DESC_OF_DB_SECRETS

/**
 * @brief Whether a string a describer reads has text.
 *
 * @param[in] _text  the string.
 * @return true when it is neither null nor empty.
 */
static
bool
d_internal_db_vendor_desc_has(
    const char* _text
)
{
    return ( (_text != NULL) &&
             (_text[0] != '\0') );
}

/**
 * @brief A string a describer reads, none where it is null or empty.
 *
 * @param[in] _text  the string.
 * @return the text; none for a null or an empty string.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_text(
    const char* _text
)
{
    return d_internal_db_vendor_desc_has(_text) ? d_ostream_value_text(_text)
                                                : d_ostream_value_none();
}

/**
 * @brief A secret a describer reads, shown only where the build shows
 *        secrets in full (2); none otherwise.
 *
 * @param[in] _text  the secret.
 * @return the text at 2; else none.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_secret(
    const char* _text
)
{
#if (D_DB_VENDOR_DESC_SECRETS == 2)
    return d_internal_db_vendor_desc_text(_text);
#else
    (void)_text;

    return d_ostream_value_none();
#endif
}

/**
 * @brief A string's length, counted here so that the unit calls nothing of
 *        the C library's.
 *
 * @param[in] _text  the string.
 * @return its bytes before the terminator.
 */
static
size_t
d_internal_db_vendor_desc_length(
    const char* _text
)
{
    size_t length = 0u;

    // up to the terminator
    while (_text[length] != '\0')
    {
        ++length;
    }

    return length;
}

/**
 * @brief A slice of a string, none where it is empty.
 *
 * @param[in] _text  the slice's first character; null for none.
 * @param[in] _size  its length.
 * @return the slice; none for an empty one.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_slice(
    const char* _text,
    size_t      _size
)
{
    return ( (_text != NULL) &&
             (_size != 0u) )
               ? d_ostream_value_text_n(_text,
                                        _size)
               : d_ostream_value_none();
}

/**
 * @brief Whether a string is set, as a truth.
 *
 * @param[in] _text  the string.
 * @return true when it is neither null nor empty.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_set(
    const char* _text
)
{
    return d_ostream_value_bool(d_internal_db_vendor_desc_has(_text) ? 1
                                                                     : 0);
}


//==============================================================================
// 2.  CONNECTION OPTIONS
//==============================================================================

// D_DB_VENDOR_DESC_OPT_HOST
//   constant: the options' host, field 0 of each vendor's field list.
#define D_DB_VENDOR_DESC_OPT_HOST  0u

// D_DB_VENDOR_DESC_OPT_USER
//   constant: the options' user, field 1.
#define D_DB_VENDOR_DESC_OPT_USER  1u

// D_DB_VENDOR_DESC_OPT_PASSWORD_SET
//   constant: whether the options give a password, field 2.
#define D_DB_VENDOR_DESC_OPT_PASSWORD_SET  2u

// D_DB_VENDOR_DESC_OPT_PASSWORD
//   constant: the options' password, field 3; none but where the build
// shows secrets (2).
#define D_DB_VENDOR_DESC_OPT_PASSWORD  3u

// D_DB_VENDOR_DESC_OPT_DATABASE
//   constant: the options' database, field 4.
#define D_DB_VENDOR_DESC_OPT_DATABASE  4u

// D_DB_VENDOR_DESC_OPT_PORT
//   constant: the options' port, field 5; none for 0, the default.
#define D_DB_VENDOR_DESC_OPT_PORT  5u

// D_DB_VENDOR_DESC_OPT_OWN
//   constant: the vendor's own field, field 6: PostgreSQL's SSL mode,
// MariaDB's socket, MongoDB's auth source.
#define D_DB_VENDOR_DESC_OPT_OWN  6u

// D_DB_VENDOR_DESC_OPT_IF_HOST
//   constant: the options' plan bit for a host, at the line.
#define D_DB_VENDOR_DESC_OPT_IF_HOST  (1u << 0)

// D_DB_VENDOR_DESC_OPT_IF_USER
//   constant: the options' plan bit for a user, at the line.
#define D_DB_VENDOR_DESC_OPT_IF_USER  (1u << 1)

// D_DB_VENDOR_DESC_OPT_IF_PASSWORD
//   constant: the options' plan bit for a password, at the line, and in
// detail where the build shows secrets (2).
#define D_DB_VENDOR_DESC_OPT_IF_PASSWORD  (1u << 2)

// D_DB_VENDOR_DESC_OPT_IF_DATABASE
//   constant: the options' plan bit for a database, at the sentence.
#define D_DB_VENDOR_DESC_OPT_IF_DATABASE  (1u << 3)

// D_DB_VENDOR_DESC_OPT_IF_PORT
//   constant: the options' plan bit for a port, at the sentence.
#define D_DB_VENDOR_DESC_OPT_IF_PORT  (1u << 4)

// D_DB_VENDOR_DESC_OPT_IF_OWN
//   constant: the options' plan bit for the vendor's own field, at the
// sentence.
#define D_DB_VENDOR_DESC_OPT_IF_OWN  (1u << 5)

// D_DB_VENDOR_DESC_OPT_IF_SECRET
//   constant: the options' plan bit for a password, in detail, where the
// build shows secrets (2).
#define D_DB_VENDOR_DESC_OPT_IF_SECRET  (1u << 6)

// dj_db_vendor_desc_options
//   struct: the fields every vendor's options share, and its own.
struct dj_db_vendor_desc_options
{
    const char* host;
    const char* user;
    const char* password;
    const char* database;
    unsigned    port;
    const char* own;
};

/**
 * @brief Options' plan, whichever vendor's: the host, the user and whether
 *        a password is given at the line; the database, the port and the
 *        vendor's own field at the sentence; the password in detail where
 *        the build shows secrets.
 *
 * @param[in] _options  the options.
 * @param[in] _ring     the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_options_plan(
    const struct dj_db_vendor_desc_options* _options,
    uint32_t                                _ring
)
{
    uint32_t bits = 0u;

    // at the line: where, as whom, and whether with a password
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= d_internal_db_vendor_desc_has(_options->host)
                    ? D_DB_VENDOR_DESC_OPT_IF_HOST
                    : 0u;
        bits |= d_internal_db_vendor_desc_has(_options->user)
                    ? D_DB_VENDOR_DESC_OPT_IF_USER
                    : 0u;
        bits |= d_internal_db_vendor_desc_has(_options->password)
                    ? D_DB_VENDOR_DESC_OPT_IF_PASSWORD
                    : 0u;
    }

    // at the sentence: which database, which port, the vendor's own
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= d_internal_db_vendor_desc_has(_options->database)
                    ? D_DB_VENDOR_DESC_OPT_IF_DATABASE
                    : 0u;
        bits |= (_options->port != 0u) ? D_DB_VENDOR_DESC_OPT_IF_PORT : 0u;
        bits |= d_internal_db_vendor_desc_has(_options->own)
                    ? D_DB_VENDOR_DESC_OPT_IF_OWN
                    : 0u;
    }

    // in detail, where the build shows secrets: the password itself
    if ( (D_DB_VENDOR_DESC_SECRETS == 2)  &&
         (_ring >= D_DESC_RING_DETAILED)  &&
         (d_internal_db_vendor_desc_has(_options->password)) )
    {
        bits |= D_DB_VENDOR_DESC_OPT_IF_SECRET;
    }

    return bits;
}

/**
 * @brief Reads one of the fields every vendor's options share, or its own;
 *        the password as the build allows.
 *
 * @param[in] _options  the options.
 * @param[in] _field    the field's index in the field list.
 * @return the field's value; none for a field past the shared ones.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_options_read(
    const struct dj_db_vendor_desc_options* _options,
    uint32_t                                _field
)
{
    // the field, by its number
    switch (_field)
    {
        case D_DB_VENDOR_DESC_OPT_HOST:
            return d_internal_db_vendor_desc_text(_options->host);
        case D_DB_VENDOR_DESC_OPT_USER:
            return d_internal_db_vendor_desc_text(_options->user);
        case D_DB_VENDOR_DESC_OPT_PASSWORD_SET:
            return d_internal_db_vendor_desc_set(_options->password);
        case D_DB_VENDOR_DESC_OPT_PASSWORD:
            return d_internal_db_vendor_desc_secret(_options->password);
        case D_DB_VENDOR_DESC_OPT_DATABASE:
            return d_internal_db_vendor_desc_text(_options->database);
        case D_DB_VENDOR_DESC_OPT_PORT:
            return (_options->port != 0u)
                       ? d_ostream_value_ulong((unsigned long)_options->port)
                       : d_ostream_value_none();
        case D_DB_VENDOR_DESC_OPT_OWN:
            return d_internal_db_vendor_desc_text(_options->own);
        default:
            return d_ostream_value_none();
    }
}

// D_DB_VENDOR_DESC_OPTIONS_SHARED
//   macro: a vendor's options as the shared view, for one with no field of
// its own.
// A macro, so that it reads any vendor's options, whose fields share their
// names.
#define D_DB_VENDOR_DESC_OPTIONS_SHARED(out_, in_)                             \
    do                                                                         \
    {                                                                          \
        (out_)->host     = (in_)->host;                                        \
        (out_)->user     = (in_)->user;                                        \
        (out_)->password = (in_)->password;                                    \
        (out_)->database = (in_)->database;                                    \
        (out_)->port     = (in_)->port;                                        \
        (out_)->own      = NULL;                                               \
    } while (0)

// D_DB_VENDOR_DESC_OPTIONS_FROM
//   macro: a vendor's options as the shared view, its own field named.
// A macro, so that it reads any vendor's options, whose fields share their
// names.
#define D_DB_VENDOR_DESC_OPTIONS_FROM(out_, in_, own_)                         \
    do                                                                         \
    {                                                                          \
        D_DB_VENDOR_DESC_OPTIONS_SHARED((out_), (in_));                        \
        (out_)->own = (in_)->own_;                                             \
    } while (0)

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_postgres[] =
    { D_DESC_T("PostgreSQL connection"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_mariadb[] =
    { D_DESC_T("MariaDB connection"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_mongodb[] =
    { D_DESC_T("MongoDB connection"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_neo4j[] =
    { D_DESC_T("Neo4j connection"), D_DESC_END };
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_to[] =
    { D_DESC_T("to "), D_DESC_F(D_DB_VENDOR_DESC_OPT_HOST), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_user[] =
    { D_DESC_T("user "), D_DESC_F(D_DB_VENDOR_DESC_OPT_USER), D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, POLICY)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_password[] =
    { D_DESC_T("a password"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_database[] =
    { D_DESC_T("Its database is "), D_DESC_F(D_DB_VENDOR_DESC_OPT_DATABASE),
      D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_port[] =
    { D_DESC_T("Its port is "), D_DESC_F(D_DB_VENDOR_DESC_OPT_PORT),
      D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_socket[] =
    { D_DESC_T("Its socket is "), D_DESC_F(D_DB_VENDOR_DESC_OPT_OWN),
      D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_sslmode[] =
    { D_DESC_T("Its SSL mode is "), D_DESC_F(D_DB_VENDOR_DESC_OPT_OWN),
      D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_auth_source[] =
    { D_DESC_T("Its users are defined in "),
      D_DESC_F(D_DB_VENDOR_DESC_OPT_OWN), D_DESC_T("."), D_DESC_END };
#endif
#if ( (D_DB_VENDOR_DESC_SECRETS == 2) &&                                       \
      (D_DESC_BUILT(DETAILED, POLICY)) )
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_the_password[] =
    { D_DESC_T("Its password is "), D_DESC_F(D_DB_VENDOR_DESC_OPT_PASSWORD),
      D_DESC_T("."), D_DESC_END };
#endif

// D_DB_VENDOR_DESC_LINE_IDENTITY_UNITS
//   macro: the units every vendor's options share after the noun, at the
// line: where to, and as whom.
// A macro, so that it can stand in each vendor's static unit table.
#if D_DESC_BUILT(LINE, IDENTITY)
    #define D_DB_VENDOR_DESC_LINE_IDENTITY_UNITS                               \
        D_DESC_UNIT(D_DESC_RING_LINE,                                          \
                    D_DESC_LAYER_IDENTITY,                                     \
                    D_DESC_SLOT_COMPLEMENT,                                    \
                    D_DB_VENDOR_DESC_OPT_IF_HOST,                              \
                    0u,                                                        \
                    dj_internal_db_vendor_desc_ops_to),                        \
        D_DESC_UNIT(D_DESC_RING_LINE,                                          \
                    D_DESC_LAYER_IDENTITY,                                     \
                    D_DESC_SLOT_WITH,                                          \
                    D_DB_VENDOR_DESC_OPT_IF_USER,                              \
                    0u,                                                        \
                    dj_internal_db_vendor_desc_ops_user),
#else
    #define D_DB_VENDOR_DESC_LINE_IDENTITY_UNITS
#endif

// D_DB_VENDOR_DESC_LINE_POLICY_UNITS
//   macro: the unit every vendor's options share at the line for a
// password given.
// A macro, so that it can stand in each vendor's static unit table.
#if D_DESC_BUILT(LINE, POLICY)
    #define D_DB_VENDOR_DESC_LINE_POLICY_UNITS                                 \
        D_DESC_UNIT(D_DESC_RING_LINE,                                          \
                    D_DESC_LAYER_POLICY,                                       \
                    D_DESC_SLOT_WITH,                                          \
                    D_DB_VENDOR_DESC_OPT_IF_PASSWORD,                          \
                    0u,                                                        \
                    dj_internal_db_vendor_desc_ops_password),
#else
    #define D_DB_VENDOR_DESC_LINE_POLICY_UNITS
#endif

// D_DB_VENDOR_DESC_SENTENCE_UNITS
//   macro: the units every vendor's options share at the sentence: the
// database and the port.
// A macro, so that it can stand in each vendor's static unit table.
#if D_DESC_BUILT(SENTENCE, IDENTITY)
    #define D_DB_VENDOR_DESC_SENTENCE_UNITS                                    \
        D_DESC_UNIT(D_DESC_RING_SENTENCE,                                      \
                    D_DESC_LAYER_IDENTITY,                                     \
                    D_DESC_SLOT_REMARK,                                        \
                    D_DB_VENDOR_DESC_OPT_IF_DATABASE,                          \
                    0u,                                                        \
                    dj_internal_db_vendor_desc_ops_database),                  \
        D_DESC_UNIT(D_DESC_RING_SENTENCE,                                      \
                    D_DESC_LAYER_IDENTITY,                                     \
                    D_DESC_SLOT_REMARK,                                        \
                    D_DB_VENDOR_DESC_OPT_IF_PORT,                              \
                    0u,                                                        \
                    dj_internal_db_vendor_desc_ops_port),
#else
    #define D_DB_VENDOR_DESC_SENTENCE_UNITS
#endif

// D_DB_VENDOR_DESC_SECRET_UNITS
//   macro: the unit every vendor's options share in detail: the password,
// where the build shows secrets.
// A macro, so that it can stand in each vendor's static unit table.
#if ( (D_DB_VENDOR_DESC_SECRETS == 2) &&                                       \
      (D_DESC_BUILT(DETAILED, POLICY)) )
    #define D_DB_VENDOR_DESC_SECRET_UNITS                                      \
        D_DESC_UNIT(D_DESC_RING_DETAILED,                                      \
                    D_DESC_LAYER_POLICY,                                       \
                    D_DESC_SLOT_REMARK,                                        \
                    D_DB_VENDOR_DESC_OPT_IF_SECRET,                            \
                    0u,                                                        \
                    dj_internal_db_vendor_desc_ops_the_password),
#else
    #define D_DB_VENDOR_DESC_SECRET_UNITS
#endif

// D_DB_VENDOR_DESC_NOUN_UNIT
//   macro: a vendor's noun unit.
// A macro, so that it can stand in each vendor's static unit table.
#define D_DB_VENDOR_DESC_NOUN_UNIT(ops_)                                       \
    D_DESC_UNIT(D_DESC_RING_NAME,                                              \
                D_DESC_LAYER_TYPE,                                             \
                D_DESC_SLOT_NOUN,                                              \
                0u,                                                            \
                0u,                                                            \
                (ops_))

static const struct dj_desc_unit dj_internal_db_vendor_desc_postgres_units[] =
{
    D_DB_VENDOR_DESC_NOUN_UNIT(dj_internal_db_vendor_desc_ops_postgres),
    D_DB_VENDOR_DESC_LINE_IDENTITY_UNITS
    D_DB_VENDOR_DESC_LINE_POLICY_UNITS
    D_DB_VENDOR_DESC_SENTENCE_UNITS
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_DB_VENDOR_DESC_OPT_IF_OWN,
                0u,
                dj_internal_db_vendor_desc_ops_sslmode),
#endif
    D_DB_VENDOR_DESC_SECRET_UNITS
};

static const struct dj_desc_unit dj_internal_db_vendor_desc_mariadb_units[] =
{
    D_DB_VENDOR_DESC_NOUN_UNIT(dj_internal_db_vendor_desc_ops_mariadb),
    D_DB_VENDOR_DESC_LINE_IDENTITY_UNITS
    D_DB_VENDOR_DESC_LINE_POLICY_UNITS
    D_DB_VENDOR_DESC_SENTENCE_UNITS
#if D_DESC_BUILT(SENTENCE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_DB_VENDOR_DESC_OPT_IF_OWN,
                0u,
                dj_internal_db_vendor_desc_ops_socket),
#endif
    D_DB_VENDOR_DESC_SECRET_UNITS
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
// D_DB_VENDOR_DESC_SEEN
//   macro: a field list's row of a record's state now.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_VENDOR_DESC_SEEN(key_, label_, layer_, importance_)               \
    D_DESC_FIELD((key_),                                                       \
                 (label_),                                                     \
                 (layer_),                                                     \
                 (importance_),                                                \
                 D_DESC_TRUTH_OBSERVED)

// D_DB_VENDOR_DESC_OPTIONS_FIELDS
//   macro: the field list's rows every vendor's options share, fields 0 to
// 5.
// A macro, so that it can stand in each vendor's static field list.
#define D_DB_VENDOR_DESC_OPTIONS_FIELDS                                        \
    D_DB_VENDOR_DESC_SEEN("host", "host", D_DESC_LAYER_IDENTITY, 0u),          \
    D_DB_VENDOR_DESC_SEEN("user", "user", D_DESC_LAYER_IDENTITY, 0u),          \
    D_DB_VENDOR_DESC_SEEN("password_set", "has a password",                    \
                          D_DESC_LAYER_POLICY, 1u),                            \
    D_DB_VENDOR_DESC_SEEN("password", "password", D_DESC_LAYER_POLICY, 3u),    \
    D_DB_VENDOR_DESC_SEEN("database", "database", D_DESC_LAYER_IDENTITY, 0u),  \
    D_DB_VENDOR_DESC_SEEN("port", "port", D_DESC_LAYER_IDENTITY, 1u)

static const struct dj_desc_field dj_internal_db_vendor_desc_postgres_fields[] =
{
    D_DB_VENDOR_DESC_OPTIONS_FIELDS,
    D_DB_VENDOR_DESC_SEEN("sslmode", "SSL mode", D_DESC_LAYER_POLICY, 1u)
};

static const struct dj_desc_field dj_internal_db_vendor_desc_mariadb_fields[] =
{
    D_DB_VENDOR_DESC_OPTIONS_FIELDS,
    D_DB_VENDOR_DESC_SEEN("unix_socket", "socket", D_DESC_LAYER_IDENTITY, 1u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

/**
 * @brief PostgreSQL's options' plan, as any vendor's.
 *
 * @param[in] _object  the options described, a struct dj_postgres_options.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_postgres_plan(
    const void* _object,
    uint32_t    _ring
)
{
    struct dj_db_vendor_desc_options options = { 0 };

    D_DB_VENDOR_DESC_OPTIONS_FROM(&options,
                                  (const struct dj_postgres_options*)_object,
                                  sslmode);

    return d_internal_db_vendor_desc_options_plan(&options,
                                                  _ring);
}

/**
 * @brief Reads one of PostgreSQL's options' fields, as any vendor's.
 *
 * @param[in] _object  the options described, a struct dj_postgres_options.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_postgres_read(
    const void* _object,
    uint32_t    _field
)
{
    struct dj_db_vendor_desc_options options = { 0 };

    D_DB_VENDOR_DESC_OPTIONS_FROM(&options,
                                  (const struct dj_postgres_options*)_object,
                                  sslmode);

    return d_internal_db_vendor_desc_options_read(&options,
                                                  _field);
}

/**
 * @brief MariaDB's options' plan, as any vendor's.
 *
 * @param[in] _object  the options described, a struct dj_mariadb_options.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_mariadb_plan(
    const void* _object,
    uint32_t    _ring
)
{
    struct dj_db_vendor_desc_options options = { 0 };

    D_DB_VENDOR_DESC_OPTIONS_FROM(&options,
                                  (const struct dj_mariadb_options*)_object,
                                  unix_socket);

    return d_internal_db_vendor_desc_options_plan(&options,
                                                  _ring);
}

/**
 * @brief Reads one of MariaDB's options' fields, as any vendor's.
 *
 * @param[in] _object  the options described, a struct dj_mariadb_options.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_mariadb_read(
    const void* _object,
    uint32_t    _field
)
{
    struct dj_db_vendor_desc_options options = { 0 };

    D_DB_VENDOR_DESC_OPTIONS_FROM(&options,
                                  (const struct dj_mariadb_options*)_object,
                                  unix_socket);

    return d_internal_db_vendor_desc_options_read(&options,
                                                  _field);
}

const struct dj_desc_type dj_desc_type_dj_postgres_options =
{
    "postgres_options",
    "PostgreSQL connection options",
    D_DESC_UNITS_TABLE(dj_internal_db_vendor_desc_postgres_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_vendor_desc_postgres_fields),
    d_internal_db_vendor_desc_postgres_plan,
    d_internal_db_vendor_desc_postgres_read,
    NULL
};

const struct dj_desc_type dj_desc_type_dj_mariadb_options =
{
    "mariadb_options",
    "MariaDB connection options",
    D_DESC_UNITS_TABLE(dj_internal_db_vendor_desc_mariadb_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_vendor_desc_mariadb_fields),
    d_internal_db_vendor_desc_mariadb_plan,
    d_internal_db_vendor_desc_mariadb_read,
    NULL
};


//==============================================================================
// 3.  CONNECTION STRINGS
//==============================================================================

// dj_db_vendor_desc_uri_part
//   enum: what a describer reads of a connection string, in the order of its
// rows in a vendor's field list; the last two are past those rows, for the
// prose alone.
enum dj_db_vendor_desc_uri_part
{
    D_DB_VENDOR_URI_SET = 0,   // whether there is one
    D_DB_VENDOR_URI_PASSWORD,  // whether its userinfo has a password
    D_DB_VENDOR_URI_USER,      // its user; where the build masks or shows
                               // secrets (1, 2)
    D_DB_VENDOR_URI_SCHEME,    // its scheme; where the build masks or shows
                               // secrets
    D_DB_VENDOR_URI_REST,      // past its userinfo, its hosts and what
                               // follows; where the build masks or shows
                               // secrets. Masked, it ends before its options
                               // where one of them is a password
    D_DB_VENDOR_URI_TEXT,      // all of it; where the build shows secrets
                               // (2), or where it masks them (1) and the
                               // string has no password
    D_DB_VENDOR_URI_OPTIONS,   // whether one of its options is a password
    D_DB_VENDOR_URI_HEAD,      // up to its password's colon
    D_DB_VENDOR_URI_SHOWN      // all of it, or masked, up to its options where
                               // one of them is a password
};

// D_DB_VENDOR_DESC_URI_IF_GIVEN
//   constant: the options' plan bit for a connection string, at the line.
#define D_DB_VENDOR_DESC_URI_IF_GIVEN  (1u << 8)

// D_DB_VENDOR_DESC_URI_IF_MASKED
//   constant: the options' plan bit for a connection string written with its
// password masked, at the sentence.
#define D_DB_VENDOR_DESC_URI_IF_MASKED  (1u << 9)

// D_DB_VENDOR_DESC_URI_IF_PLAIN
//   constant: the options' plan bit for a connection string written as it
// is, at the sentence.
#define D_DB_VENDOR_DESC_URI_IF_PLAIN  (1u << 10)

// D_DB_VENDOR_DESC_URI_IF_OPTIONS
//   constant: the options' plan bit for a connection string's options left
// out, one of them a password, at the sentence.
#define D_DB_VENDOR_DESC_URI_IF_OPTIONS  (1u << 11)

// dj_db_vendor_desc_uri
//   struct: a connection string's parts, each a slice of it: nothing is
// copied.
struct dj_db_vendor_desc_uri
{
    const char* scheme;       // the scheme, before "://"
    size_t      scheme_size;
    const char* user;         // the userinfo's user, before its colon
    size_t      user_size;
    const char* head;         // the string up to its password's colon
    size_t      head_size;
    const char* rest;         // past the userinfo: hosts, database, options
    size_t      rest_size;    // without the options, masked, where one of them
                              // is a password
    size_t      shown_size;   // the string's bytes up to the same place
    bool        password;     // the userinfo has a colon: a password
    bool        options;      // one of the options is a password
    bool        unsure;       // not a string its vendor takes, and it may hold
                              // a password that no part above marks
};

/**
 * @brief Whether an option's name says that its value is a password: it has
 *        "pass" in it, whatever its case, or a percent-encoded character,
 *        which could spell anything.
 *
 * @param[in] _name  the name; may be null.
 * @param[in] _size  its length.
 * @return true when it does.
 */
static
bool
d_internal_db_vendor_desc_is_password(
    const char* _name,
    size_t      _size
)
{
    static const char word[] = "pass";
    size_t            met    = 0u;

    // each character against the word, begun again where it breaks off
    for (size_t i = 0u; ( (_name != NULL) && (i < _size) ); ++i)
    {
        const char lower = ( (_name[i] >= 'A') &&
                             (_name[i] <= 'Z') )
                               ? (char)(_name[i] - 'A' + 'a')
                               : _name[i];

        if (lower == '%')
        {
            return true;
        }

        met = (lower == word[met]) ? (met + 1u)
            : (lower == word[0])   ? 1u
            : 0u;

        if (word[met] == '\0')
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Whether one of a connection string's options is a password.
 *
 * @param[in] _options  the options, past the string's '?'.
 * @return true when one's name says so.
 */
static
bool
d_internal_db_vendor_desc_options_password(
    const char* _options
)
{
    const char* name = _options;

    // option by option: a name, '=', a value, and '&' or ';' before the next
    while (*name != '\0')
    {
        const char* end = name;

        // to the name's end
        while ( (*end != '\0')  &&
                (*end != '=')   &&
                (*end != '&')   &&
                (*end != ';') )
        {
            ++end;
        }

        if (d_internal_db_vendor_desc_is_password(name,
                                                  (size_t)(end - name)))
        {
            return true;
        }

        // to the next option's name
        while ( (*end != '\0')  &&
                (*end != '&')   &&
                (*end != ';') )
        {
            ++end;
        }

        name = (*end == '\0') ? end : (end + 1);
    }

    return false;
}

/**
 * @brief A connection string's authority: past its scheme's "://", or, for
 *        a string with no scheme, its start.
 *
 * @param[in] _text  the string.
 * @return where the authority begins.
 */
static
const char*
d_internal_db_vendor_desc_authority(
    const char* _text
)
{
    const char* cursor = _text;

    // the characters a scheme may have
    while ( ( (*cursor >= 'a') && (*cursor <= 'z') )  ||
            ( (*cursor >= 'A') && (*cursor <= 'Z') )  ||
            ( (*cursor >= '0') && (*cursor <= '9') )  ||
            (*cursor == '+')                          ||
            (*cursor == '-')                          ||
            (*cursor == '.') )
    {
        ++cursor;
    }

    return ( (cursor != _text)   &&
             (cursor[0] == ':')  &&
             (cursor[1] == '/')  &&
             (cursor[2] == '/') )
               ? (cursor + 3)
               : _text;
}

/**
 * @brief Splits a connection string into slices: scheme://user:password@
 *        rest. The userinfo ends at the authority's last '@', the authority
 *        at its first '/', '?' or '#'; the password begins after the
 *        userinfo's first ':'. Characters that would end either are
 *        percent-encoded in a valid string.
 *
 * @param[in]  _text  the string; may be null.
 * @param[out] _uri   its parts; all zero where the string has none.
 *
 * A string that isn't valid may hold a password all the same: one with a '/',
 * a '?' or a '#' written as it is, which ends the authority early. It has a
 * ':' in what is then the authority and an '@' only later, and a string like
 * that is marked unsure, for a build that masks to show none of it.
 */
static
void
d_internal_db_vendor_desc_uri_split(
    const char*                   _text,
    struct dj_db_vendor_desc_uri* _uri
)
{
    static const struct dj_db_vendor_desc_uri none = { 0 };
    const char* authority = NULL;
    const char* end       = NULL;
    const char* at        = NULL;
    const char* colon     = NULL;
    const char* query     = NULL;

    *_uri = none;

    // no string
    if (_text == NULL)
    {
        return;
    }

    authority = d_internal_db_vendor_desc_authority(_text);

    // the authority's end, its first ':' and its last '@'
    for (end = authority;
         ( (*end != '\0')  &&
           (*end != '/')   &&
           (*end != '?')   &&
           (*end != '#') );
         ++end)
    {
        colon = ( (colon == NULL) &&
                  (*end == ':') )
                    ? end
                    : colon;
        at    = (*end == '@') ? end : at;
    }

    // past the authority: the options, and an '@' that no valid string has
    // where the authority has a ':' and none
    for (const char* cursor = end; *cursor != '\0'; ++cursor)
    {
        query = ( (query == NULL) &&
                  (*cursor == '?') )
                    ? (cursor + 1)
                    : query;
        _uri->unsure = ( (_uri->unsure) ||
                         ( (*cursor == '@')  &&
                           (at == NULL)      &&
                           (colon != NULL) ) );
    }

    _uri->scheme      = (authority != _text) ? _text : NULL;
    _uri->scheme_size = (authority != _text)
                            ? (size_t)(authority - _text) - 3u
                            : 0u;
    _uri->rest        = (at != NULL) ? (at + 1) : authority;
    _uri->rest_size   = d_internal_db_vendor_desc_length(_uri->rest);
    _uri->shown_size  = d_internal_db_vendor_desc_length(_text);
    _uri->options     = ( (query != NULL) &&
                          (d_internal_db_vendor_desc_options_password(query)) );

#if (D_DB_VENDOR_DESC_SECRETS == 1)
    // masked, the string ends before options that hold a password
    if (_uri->options)
    {
        _uri->rest_size  = (size_t)(query - 1 - _uri->rest);
        _uri->shown_size = (size_t)(query - 1 - _text);
    }
#endif

    // a userinfo: its user, and whether a password follows
    if (at != NULL)
    {
        colon = ( (colon != NULL) &&
                  (colon < at) )
                    ? colon
                    : NULL;

        _uri->user      = authority;
        _uri->user_size = (size_t)(((colon != NULL) ? colon : at) -
                                   authority);
        _uri->password  = (colon != NULL);
        _uri->head      = _text;
        _uri->head_size = (size_t)(((colon != NULL) ? colon : at) - _text);
    }

    return;
}

/**
 * @brief A connection string's part of its options' plan: that there is one,
 *        at the line; its text, as the build allows, at the sentence.
 *
 * @param[in] _text  the string; may be null.
 * @param[in] _ring  the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_uri_plan(
    const char* _text,
    uint32_t    _ring
)
{
    struct dj_db_vendor_desc_uri uri  = { 0 };
    uint32_t                     bits = 0u;

    // no string, or a ring that says nothing of it
    if ( (!d_internal_db_vendor_desc_has(_text)) ||
         (_ring < D_DESC_RING_LINE) )
    {
        return 0u;
    }

    bits = D_DB_VENDOR_DESC_URI_IF_GIVEN;
    d_internal_db_vendor_desc_uri_split(_text,
                                        &uri);

    // masked, a string that may hold a password no part marks is left out
    if ( (_ring >= D_DESC_RING_SENTENCE) &&
         ( (D_DB_VENDOR_DESC_SECRETS == 2) ||
           ( (D_DB_VENDOR_DESC_SECRETS == 1) &&
             (!uri.unsure) ) ) )
    {
        bits |= ( (uri.password) &&
                  (D_DB_VENDOR_DESC_SECRETS == 1) )
                    ? D_DB_VENDOR_DESC_URI_IF_MASKED
                    : D_DB_VENDOR_DESC_URI_IF_PLAIN;
        bits |= ( (uri.options) &&
                  (D_DB_VENDOR_DESC_SECRETS == 1) )
                    ? D_DB_VENDOR_DESC_URI_IF_OPTIONS
                    : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of a connection string's parts, as the build allows.
 *
 * @param[in] _text  the string; may be null.
 * @param[in] _part  the part, an enum dj_db_vendor_desc_uri_part.
 * @return the part's value; none for one the string does not have, or the
 *         build withholds.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_uri_read(
    const char* _text,
    uint32_t    _part
)
{
    struct dj_db_vendor_desc_uri uri = { 0 };

    d_internal_db_vendor_desc_uri_split(_text,
                                        &uri);

    // told at every setting
    if (_part == (uint32_t)D_DB_VENDOR_URI_SET)
    {
        return d_internal_db_vendor_desc_set(_text);
    }

    if (_part == (uint32_t)D_DB_VENDOR_URI_PASSWORD)
    {
        return d_ostream_value_bool((uri.password) ? 1 : 0);
    }

    if (_part == (uint32_t)D_DB_VENDOR_URI_OPTIONS)
    {
        return d_ostream_value_bool((uri.options) ? 1 : 0);
    }

    // the rest: not at 0, nor masked where a password may be anywhere in it
    if ( (D_DB_VENDOR_DESC_SECRETS == 0) ||
         ( (D_DB_VENDOR_DESC_SECRETS == 1) &&
           (uri.unsure) ) )
    {
        return d_ostream_value_none();
    }

    // a slice of the string, by its part
    switch (_part)
    {
        case D_DB_VENDOR_URI_USER:
            return d_internal_db_vendor_desc_slice(uri.user,
                                                   uri.user_size);
        case D_DB_VENDOR_URI_SCHEME:
            return d_internal_db_vendor_desc_slice(uri.scheme,
                                                   uri.scheme_size);
        case D_DB_VENDOR_URI_REST:
            return d_internal_db_vendor_desc_slice(uri.rest,
                                                   uri.rest_size);
        case D_DB_VENDOR_URI_HEAD:
            return d_internal_db_vendor_desc_slice(uri.head,
                                                   uri.head_size);
        case D_DB_VENDOR_URI_SHOWN:
            return ( (D_DB_VENDOR_DESC_SECRETS == 2) ||
                     (!uri.password) )
                       ? d_internal_db_vendor_desc_slice(_text,
                                                         uri.shown_size)
                       : d_ostream_value_none();
        case D_DB_VENDOR_URI_TEXT:
            return ( (D_DB_VENDOR_DESC_SECRETS == 2) ||
                     ( (!uri.password) &&
                       (!uri.options) ) )
                       ? d_internal_db_vendor_desc_text(_text)
                       : d_ostream_value_none();
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_uri_given[] =
    { D_DESC_T("a connection string"), D_DESC_END };
#endif
#if ( (D_DB_VENDOR_DESC_SECRETS >= 1) &&                                       \
      (D_DESC_BUILT(SENTENCE, POLICY)) )
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_uri_options[] =
    { D_DESC_T("Its connection string's options are left out: one is a "
               "password."), D_DESC_END };
#endif

// D_DB_VENDOR_DESC_URI_MASKED_OPS
//   macro: the sentence that gives a connection string with its password
// masked, by the string's first field in the vendor's list.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_VENDOR_DESC_URI_MASKED_OPS(first_)                                \
    { D_DESC_T("Its connection string is "),                                   \
      D_DESC_F((first_) + (unsigned)D_DB_VENDOR_URI_HEAD),                     \
      D_DESC_T(":****@"),                                                      \
      D_DESC_F((first_) + (unsigned)D_DB_VENDOR_URI_REST),                     \
      D_DESC_T("."), D_DESC_END }

// D_DB_VENDOR_DESC_URI_PLAIN_OPS
//   macro: the sentence that gives a connection string as it is, by the
// string's first field in the vendor's list.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_VENDOR_DESC_URI_PLAIN_OPS(first_)                                 \
    { D_DESC_T("Its connection string is "),                                   \
      D_DESC_F((first_) + (unsigned)D_DB_VENDOR_URI_SHOWN), D_DESC_T("."),     \
      D_DESC_END }

// D_DB_VENDOR_DESC_URI_LINE_UNITS
//   macro: the unit, at the line, for a connection string given.
// A macro, so that it can stand in each vendor's static unit table.
#if D_DESC_BUILT(LINE, IDENTITY)
    #define D_DB_VENDOR_DESC_URI_LINE_UNITS                                    \
        D_DESC_UNIT(D_DESC_RING_LINE,                                          \
                    D_DESC_LAYER_IDENTITY,                                     \
                    D_DESC_SLOT_WITH,                                          \
                    D_DB_VENDOR_DESC_URI_IF_GIVEN,                             \
                    0u,                                                        \
                    dj_internal_db_vendor_desc_ops_uri_given),
#else
    #define D_DB_VENDOR_DESC_URI_LINE_UNITS
#endif

// D_DB_VENDOR_DESC_URI_TEXT_UNITS
//   macro: the units, at the sentence, for a connection string's text, by
// the vendor's two sentences of it.
// A macro, so that it can stand in each vendor's static unit table.
#if ( (D_DB_VENDOR_DESC_SECRETS >= 1) &&                                       \
      (D_DESC_BUILT(SENTENCE, IDENTITY)) )
    #define D_DB_VENDOR_DESC_URI_TEXT_UNITS(masked_, plain_)                   \
        D_DESC_UNIT(D_DESC_RING_SENTENCE,                                      \
                    D_DESC_LAYER_IDENTITY,                                     \
                    D_DESC_SLOT_REMARK,                                        \
                    D_DB_VENDOR_DESC_URI_IF_MASKED,                            \
                    0u,                                                        \
                    (masked_)),                                                \
        D_DESC_UNIT(D_DESC_RING_SENTENCE,                                      \
                    D_DESC_LAYER_IDENTITY,                                     \
                    D_DESC_SLOT_REMARK,                                        \
                    D_DB_VENDOR_DESC_URI_IF_PLAIN,                             \
                    0u,                                                        \
                    (plain_)),
#else
    #define D_DB_VENDOR_DESC_URI_TEXT_UNITS(masked_, plain_)
#endif

// D_DB_VENDOR_DESC_URI_OPTIONS_UNITS
//   macro: the unit, at the sentence, for a connection string's options left
// out.
// A macro, so that it can stand in each vendor's static unit table.
#if ( (D_DB_VENDOR_DESC_SECRETS >= 1) &&                                       \
      (D_DESC_BUILT(SENTENCE, POLICY)) )
    #define D_DB_VENDOR_DESC_URI_OPTIONS_UNITS                                 \
        D_DESC_UNIT(D_DESC_RING_SENTENCE,                                      \
                    D_DESC_LAYER_POLICY,                                       \
                    D_DESC_SLOT_REMARK,                                        \
                    D_DB_VENDOR_DESC_URI_IF_OPTIONS,                           \
                    0u,                                                        \
                    dj_internal_db_vendor_desc_ops_uri_options),
#else
    #define D_DB_VENDOR_DESC_URI_OPTIONS_UNITS
#endif
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
// D_DB_VENDOR_DESC_URI_FIELDS
//   macro: the field list's rows for a connection string, in enum
// dj_db_vendor_desc_uri_part's order.
// A macro, so that it can stand in each vendor's static field list.
#define D_DB_VENDOR_DESC_URI_FIELDS                                            \
    D_DB_VENDOR_DESC_SEEN("uri_set", "has a connection string",                \
                          D_DESC_LAYER_IDENTITY, 1u),                          \
    D_DB_VENDOR_DESC_SEEN("uri_password", "connection string has a password",  \
                          D_DESC_LAYER_POLICY, 2u),                            \
    D_DB_VENDOR_DESC_SEEN("uri_user", "connection string's user",              \
                          D_DESC_LAYER_IDENTITY, 2u),                          \
    D_DB_VENDOR_DESC_SEEN("uri_scheme", "connection string's scheme",          \
                          D_DESC_LAYER_IDENTITY, 2u),                          \
    D_DB_VENDOR_DESC_SEEN("uri_rest", "connection string's hosts",             \
                          D_DESC_LAYER_IDENTITY, 2u),                          \
    D_DB_VENDOR_DESC_SEEN("uri", "connection string",                          \
                          D_DESC_LAYER_IDENTITY, 2u),                          \
    D_DB_VENDOR_DESC_SEEN("uri_options_password",                              \
                          "connection string's options have a password",       \
                          D_DESC_LAYER_POLICY, 2u)
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS


//==============================================================================
// 4.  MONGODB'S OPTIONS
//==============================================================================

// D_DB_VENDOR_DESC_MONGO_REPLICA_SET
//   constant: MongoDB's options' replica set, field 7.
#define D_DB_VENDOR_DESC_MONGO_REPLICA_SET  7u

// D_DB_VENDOR_DESC_MONGO_URI
//   constant: MongoDB's options' connection string's first field, field 8.
#define D_DB_VENDOR_DESC_MONGO_URI  8u

// D_DB_VENDOR_DESC_MONGO_IF_REPLICA_SET
//   constant: MongoDB's options' plan bit for a replica set, at the
// sentence.
#define D_DB_VENDOR_DESC_MONGO_IF_REPLICA_SET  (1u << 12)

/**
 * @brief MongoDB's options' plan: as any vendor's, with a connection string,
 *        and the replica set at the sentence.
 *
 * @param[in] _object  the options described, a struct dj_mongodb_options.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_mongodb_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_mongodb_options* in =
        (const struct dj_mongodb_options*)_object;
    struct dj_db_vendor_desc_options options = { 0 };
    uint32_t                         bits    = 0u;

    D_DB_VENDOR_DESC_OPTIONS_FROM(&options,
                                  in,
                                  auth_source);
    bits  = d_internal_db_vendor_desc_options_plan(&options,
                                                   _ring);
    bits |= d_internal_db_vendor_desc_uri_plan(in->uri,
                                               _ring);
    bits |= ( (_ring >= D_DESC_RING_SENTENCE) &&
              (d_internal_db_vendor_desc_has(in->replica_set)) )
                ? D_DB_VENDOR_DESC_MONGO_IF_REPLICA_SET
                : 0u;

    return bits;
}

/**
 * @brief Reads one of MongoDB's options' fields: as any vendor's, with the
 *        replica set and the connection string's parts as the build allows.
 *
 * @param[in] _object  the options described, a struct dj_mongodb_options.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_mongodb_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_mongodb_options* in =
        (const struct dj_mongodb_options*)_object;
    struct dj_db_vendor_desc_options options = { 0 };

    // the connection string's parts
    if (_field >= D_DB_VENDOR_DESC_MONGO_URI)
    {
        return d_internal_db_vendor_desc_uri_read(
                   in->uri,
                   _field - D_DB_VENDOR_DESC_MONGO_URI);
    }

    if (_field == D_DB_VENDOR_DESC_MONGO_REPLICA_SET)
    {
        return d_internal_db_vendor_desc_text(in->replica_set);
    }

    // the fields every vendor's options share, and the auth source
    D_DB_VENDOR_DESC_OPTIONS_FROM(&options,
                                  in,
                                  auth_source);

    return d_internal_db_vendor_desc_options_read(&options,
                                                  _field);
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(SENTENCE, IDENTITY)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_replica_set[] =
    { D_DESC_T("Its replica set is "),
      D_DESC_F(D_DB_VENDOR_DESC_MONGO_REPLICA_SET), D_DESC_T("."),
      D_DESC_END };
#endif
#if ( (D_DB_VENDOR_DESC_SECRETS >= 1) &&                                       \
      (D_DESC_BUILT(SENTENCE, IDENTITY)) )
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_mongo_masked[] =
    D_DB_VENDOR_DESC_URI_MASKED_OPS(D_DB_VENDOR_DESC_MONGO_URI);
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_mongo_plain[] =
    D_DB_VENDOR_DESC_URI_PLAIN_OPS(D_DB_VENDOR_DESC_MONGO_URI);
#endif

static const struct dj_desc_unit dj_internal_db_vendor_desc_mongodb_units[] =
{
    D_DB_VENDOR_DESC_NOUN_UNIT(dj_internal_db_vendor_desc_ops_mongodb),
    D_DB_VENDOR_DESC_LINE_IDENTITY_UNITS
    D_DB_VENDOR_DESC_LINE_POLICY_UNITS
    D_DB_VENDOR_DESC_URI_LINE_UNITS
    D_DB_VENDOR_DESC_SENTENCE_UNITS
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_DB_VENDOR_DESC_OPT_IF_OWN,
                0u,
                dj_internal_db_vendor_desc_ops_auth_source),
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_DB_VENDOR_DESC_MONGO_IF_REPLICA_SET,
                0u,
                dj_internal_db_vendor_desc_ops_replica_set),
#endif
    D_DB_VENDOR_DESC_URI_TEXT_UNITS(dj_internal_db_vendor_desc_ops_mongo_masked,
                                    dj_internal_db_vendor_desc_ops_mongo_plain)
    D_DB_VENDOR_DESC_URI_OPTIONS_UNITS
    D_DB_VENDOR_DESC_SECRET_UNITS
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_db_vendor_desc_mongodb_fields[] =
{
    D_DB_VENDOR_DESC_OPTIONS_FIELDS,
    D_DB_VENDOR_DESC_SEEN("auth_source", "users defined in",
                          D_DESC_LAYER_POLICY, 1u),
    D_DB_VENDOR_DESC_SEEN("replica_set", "replica set",
                          D_DESC_LAYER_IDENTITY, 1u),
    D_DB_VENDOR_DESC_URI_FIELDS
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_mongodb_options =
{
    "mongodb_options",
    "MongoDB connection options",
    D_DESC_UNITS_TABLE(dj_internal_db_vendor_desc_mongodb_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_vendor_desc_mongodb_fields),
    d_internal_db_vendor_desc_mongodb_plan,
    d_internal_db_vendor_desc_mongodb_read,
    NULL
};


//==============================================================================
// 5.  NEO4J'S OPTIONS
//==============================================================================

// D_DB_VENDOR_DESC_NEO4J_URI
//   constant: Neo4j's options' connection string's first field, field 6: its
// options have no field of their own before it.
#define D_DB_VENDOR_DESC_NEO4J_URI  6u

/**
 * @brief Neo4j's options' plan: as any vendor's, with a connection string.
 *
 * @param[in] _object  the options described, a struct dj_neo4j_options.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_neo4j_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_neo4j_options*   in      =
        (const struct dj_neo4j_options*)_object;
    struct dj_db_vendor_desc_options options = { 0 };

    D_DB_VENDOR_DESC_OPTIONS_SHARED(&options,
                                    in);

    return d_internal_db_vendor_desc_options_plan(&options,
                                                  _ring) |
           d_internal_db_vendor_desc_uri_plan(in->uri,
                                              _ring);
}

/**
 * @brief Reads one of Neo4j's options' fields: as any vendor's, with the
 *        connection string's parts as the build allows.
 *
 * @param[in] _object  the options described, a struct dj_neo4j_options.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_neo4j_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_neo4j_options*   in      =
        (const struct dj_neo4j_options*)_object;
    struct dj_db_vendor_desc_options options = { 0 };

    // the connection string's parts
    if (_field >= D_DB_VENDOR_DESC_NEO4J_URI)
    {
        return d_internal_db_vendor_desc_uri_read(
                   in->uri,
                   _field - D_DB_VENDOR_DESC_NEO4J_URI);
    }

    D_DB_VENDOR_DESC_OPTIONS_SHARED(&options,
                                    in);

    return d_internal_db_vendor_desc_options_read(&options,
                                                  _field);
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if ( (D_DB_VENDOR_DESC_SECRETS >= 1) &&                                       \
      (D_DESC_BUILT(SENTENCE, IDENTITY)) )
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_neo4j_masked[] =
    D_DB_VENDOR_DESC_URI_MASKED_OPS(D_DB_VENDOR_DESC_NEO4J_URI);
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_neo4j_plain[] =
    D_DB_VENDOR_DESC_URI_PLAIN_OPS(D_DB_VENDOR_DESC_NEO4J_URI);
#endif

static const struct dj_desc_unit dj_internal_db_vendor_desc_neo4j_units[] =
{
    D_DB_VENDOR_DESC_NOUN_UNIT(dj_internal_db_vendor_desc_ops_neo4j),
    D_DB_VENDOR_DESC_LINE_IDENTITY_UNITS
    D_DB_VENDOR_DESC_LINE_POLICY_UNITS
    D_DB_VENDOR_DESC_URI_LINE_UNITS
    D_DB_VENDOR_DESC_SENTENCE_UNITS
    D_DB_VENDOR_DESC_URI_TEXT_UNITS(dj_internal_db_vendor_desc_ops_neo4j_masked,
                                    dj_internal_db_vendor_desc_ops_neo4j_plain)
    D_DB_VENDOR_DESC_URI_OPTIONS_UNITS
    D_DB_VENDOR_DESC_SECRET_UNITS
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_db_vendor_desc_neo4j_fields[] =
{
    D_DB_VENDOR_DESC_OPTIONS_FIELDS,
    D_DB_VENDOR_DESC_URI_FIELDS
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_neo4j_options =
{
    "neo4j_options",
    "Neo4j connection options",
    D_DESC_UNITS_TABLE(dj_internal_db_vendor_desc_neo4j_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_vendor_desc_neo4j_fields),
    d_internal_db_vendor_desc_neo4j_plan,
    d_internal_db_vendor_desc_neo4j_read,
    NULL
};


//==============================================================================
// 6.  SETTINGS
//==============================================================================

// dj_db_vendor_desc_shape
//   enum: how a setting's name reads its fields.
enum dj_db_vendor_desc_shape
{
    D_DB_VENDOR_SHAPE_NONE = 0,  // a name the vendor does not have
    D_DB_VENDOR_SHAPE_SECONDS,   // number: seconds
    D_DB_VENDOR_SHAPE_MS,        // number: milliseconds
    D_DB_VENDOR_SHAPE_SWITCH,    // number: nonzero on
    D_DB_VENDOR_SHAPE_FLAGS,     // number: flags
    D_DB_VENDOR_SHAPE_MODE,      // number: MariaDB's SSL mode
    D_DB_VENDOR_SHAPE_TLS,       // number: Neo4j's TLS mode
    D_DB_VENDOR_SHAPE_ACCESS,    // number: Neo4j's access
    D_DB_VENDOR_SHAPE_RECORDS,   // number: records at a time, 0 all of them
    D_DB_VENDOR_SHAPE_BYTES,     // number: bytes
    D_DB_VENDOR_SHAPE_FILE,      // text: a file
    D_DB_VENDOR_SHAPE_NAME,      // text: a name, a version, a list
    D_DB_VENDOR_SHAPE_SQL,       // text: SQL, a secret below 1
    D_DB_VENDOR_SHAPE_SECRET,    // text: a passphrase, a secret below 2
    D_DB_VENDOR_SHAPE_PROPS,     // text: properties, a secret below 1
    D_DB_VENDOR_SHAPE_ATTR,      // text and value: an attribute
    D_DB_VENDOR_SHAPE_OPTION,    // text and value: an option, its value a
                                 // secret below 1, and below 2 where its name
                                 // says that it is a password
    D_DB_VENDOR_SHAPE_NATIVE,    // number and value: an option and an
                                 // argument never shown
    D_DB_VENDOR_SHAPE_API        // text and number: a version and flags
};

// D_DB_VENDOR_DESC_SET_SETTING
//   constant: a setting's name, field 0 of its field list.
#define D_DB_VENDOR_DESC_SET_SETTING  0u

// D_DB_VENDOR_DESC_SET_NUMBER
//   constant: a setting's number, where its name reads one, field 1.
#define D_DB_VENDOR_DESC_SET_NUMBER  1u

// D_DB_VENDOR_DESC_SET_TEXT
//   constant: a setting's text, where its name reads one and the build
// shows it, field 2.
#define D_DB_VENDOR_DESC_SET_TEXT  2u

// D_DB_VENDOR_DESC_SET_TEXT_SET
//   constant: whether a setting gives a text, where its name reads one,
// field 3.
#define D_DB_VENDOR_DESC_SET_TEXT_SET  3u

// D_DB_VENDOR_DESC_SET_VALUE
//   constant: a setting's value, where its name reads one as text and the
// build shows it, field 4.
#define D_DB_VENDOR_DESC_SET_VALUE  4u

// D_DB_VENDOR_DESC_SET_VALUE_SET
//   constant: whether a setting gives a value, where its name reads one,
// field 5.
#define D_DB_VENDOR_DESC_SET_VALUE_SET  5u

// D_DB_VENDOR_DESC_SET_MODE
//   constant: MariaDB's SSL mode, and Neo4j's TLS mode or access, by its
// word, field 6 of MariaDB's list and of Neo4j's.
#define D_DB_VENDOR_DESC_SET_MODE  6u

// D_DB_VENDOR_DESC_SET_WORDS
//   constant: a setting's name in prose, which the noun reads; past the
// field lists, so no fact.
#define D_DB_VENDOR_DESC_SET_WORDS  7u

// D_DB_VENDOR_DESC_SET_IF_SECONDS
//   constant: a setting's plan bit for seconds, at the line.
#define D_DB_VENDOR_DESC_SET_IF_SECONDS  (1u << 0)

// D_DB_VENDOR_DESC_SET_IF_MS
//   constant: a setting's plan bit for milliseconds, at the line.
#define D_DB_VENDOR_DESC_SET_IF_MS  (1u << 1)

// D_DB_VENDOR_DESC_SET_IF_BYTES
//   constant: a setting's plan bit for bytes, at the line.
#define D_DB_VENDOR_DESC_SET_IF_BYTES  (1u << 2)

// D_DB_VENDOR_DESC_SET_IF_ON
//   constant: a setting's plan bit for a switch on, at the line.
#define D_DB_VENDOR_DESC_SET_IF_ON  (1u << 3)

// D_DB_VENDOR_DESC_SET_IF_OFF
//   constant: a setting's plan bit for a switch off, at the line.
#define D_DB_VENDOR_DESC_SET_IF_OFF  (1u << 4)

// D_DB_VENDOR_DESC_SET_IF_FLAGS
//   constant: a setting's plan bit for flags, at the line.
#define D_DB_VENDOR_DESC_SET_IF_FLAGS  (1u << 5)

// D_DB_VENDOR_DESC_SET_IF_MODE
//   constant: a setting's plan bit for a mode, by its word, at the line.
#define D_DB_VENDOR_DESC_SET_IF_MODE  (1u << 6)

// D_DB_VENDOR_DESC_SET_IF_NAMING
//   constant: a setting's plan bit for a file, an attribute or an option
// named, at the line.
#define D_DB_VENDOR_DESC_SET_IF_NAMING  (1u << 7)

// D_DB_VENDOR_DESC_SET_IF_SET_TO
//   constant: a setting's plan bit for a text shown as its value, at the
// line.
#define D_DB_VENDOR_DESC_SET_IF_SET_TO  (1u << 8)

// D_DB_VENDOR_DESC_SET_IF_RUNNING
//   constant: a setting's plan bit for SQL shown, at the line.
#define D_DB_VENDOR_DESC_SET_IF_RUNNING  (1u << 9)

// D_DB_VENDOR_DESC_SET_IF_OPTION
//   constant: a setting's plan bit for NATIVE's option, at the line.
#define D_DB_VENDOR_DESC_SET_IF_OPTION  (1u << 10)

// D_DB_VENDOR_DESC_SET_IF_DECLARING
//   constant: a setting's plan bit for an API version, at the line.
#define D_DB_VENDOR_DESC_SET_IF_DECLARING  (1u << 11)

// D_DB_VENDOR_DESC_SET_IF_COMMAND
//   constant: a setting's plan bit for SQL withheld, at the line.
#define D_DB_VENDOR_DESC_SET_IF_COMMAND  (1u << 12)

// D_DB_VENDOR_DESC_SET_IF_PASSPHRASE
//   constant: a setting's plan bit for a passphrase withheld, at the line.
#define D_DB_VENDOR_DESC_SET_IF_PASSPHRASE  (1u << 13)

// D_DB_VENDOR_DESC_SET_IF_PROPERTIES
//   constant: a setting's plan bit for properties withheld, at the line.
#define D_DB_VENDOR_DESC_SET_IF_PROPERTIES  (1u << 14)

// D_DB_VENDOR_DESC_SET_IF_HIDDEN_VALUE
//   constant: a setting's plan bit for an option's value withheld, at the
// line.
#define D_DB_VENDOR_DESC_SET_IF_HIDDEN_VALUE  (1u << 15)

// D_DB_VENDOR_DESC_SET_IF_ARGUMENT
//   constant: a setting's plan bit for NATIVE's argument, given, at the
// line.
#define D_DB_VENDOR_DESC_SET_IF_ARGUMENT  (1u << 16)

// D_DB_VENDOR_DESC_SET_IF_VALUE
//   constant: a setting's plan bit for a value shown, at the sentence.
#define D_DB_VENDOR_DESC_SET_IF_VALUE  (1u << 17)

// D_DB_VENDOR_DESC_SET_IF_API_FLAGS
//   constant: a setting's plan bit for API flags, at the sentence.
#define D_DB_VENDOR_DESC_SET_IF_API_FLAGS  (1u << 18)

// D_DB_VENDOR_DESC_SET_IF_RECORDS
//   constant: a setting's plan bit for records at a time, at the line.
#define D_DB_VENDOR_DESC_SET_IF_RECORDS  (1u << 19)

// D_DB_VENDOR_DESC_SET_IF_EVERY
//   constant: a setting's plan bit for every record at once, at the line.
#define D_DB_VENDOR_DESC_SET_IF_EVERY  (1u << 20)

// dj_db_vendor_desc_setting
//   struct: a setting, whichever vendor's, as its name reads it.
struct dj_db_vendor_desc_setting
{
    enum dj_db_vendor_desc_shape shape;
    const char*                  key;     // the name, as a fact
    const char*                  words;   // the name, in prose
    unsigned long                number;
    const char*                  text;
    const void*                  value;
};

// dj_db_vendor_desc_name
//   struct: one row of a vendor's setting names: its key, its words, and
// its shape.
struct dj_db_vendor_desc_name
{
    const char*                  key;
    const char*                  words;
    enum dj_db_vendor_desc_shape shape;
};

// MariaDB's setting names, enum dj_mariadb_setting_name's order
static const struct dj_db_vendor_desc_name dj_internal_db_vendor_desc_maria[] =
{
    { "connect_timeout", "connect timeout", D_DB_VENDOR_SHAPE_SECONDS },
    { "read_timeout", "read timeout", D_DB_VENDOR_SHAPE_SECONDS },
    { "write_timeout", "write timeout", D_DB_VENDOR_SHAPE_SECONDS },
    { "compress", "compression", D_DB_VENDOR_SHAPE_SWITCH },
    { "init_command", "init command", D_DB_VENDOR_SHAPE_SQL },
    { "local_infile", "local infile", D_DB_VENDOR_SHAPE_SWITCH },
    { "ssl_key", "SSL key", D_DB_VENDOR_SHAPE_FILE },
    { "ssl_cert", "SSL certificate", D_DB_VENDOR_SHAPE_FILE },
    { "ssl_ca", "SSL authority", D_DB_VENDOR_SHAPE_FILE },
    { "ssl_mode", "SSL mode", D_DB_VENDOR_SHAPE_MODE },
    { "connect_attribute", "connect attribute", D_DB_VENDOR_SHAPE_ATTR },
    { "client_flags", "client flags", D_DB_VENDOR_SHAPE_FLAGS },
    { "native", "native option", D_DB_VENDOR_SHAPE_NATIVE },
    { "max_packet", "max packet", D_DB_VENDOR_SHAPE_BYTES },
    { "default_auth", "default auth", D_DB_VENDOR_SHAPE_NAME },
    { "tls_version", "TLS version", D_DB_VENDOR_SHAPE_NAME },
    { "tls_ciphersuites", "TLS cipher suites", D_DB_VENDOR_SHAPE_NAME },
    { "cleartext_plugin", "cleartext plugin", D_DB_VENDOR_SHAPE_SWITCH },
    { "server_public_key", "server public key", D_DB_VENDOR_SHAPE_FILE },
    { "get_server_public_key", "get server public key",
      D_DB_VENDOR_SHAPE_SWITCH },
    { "charset", "character set", D_DB_VENDOR_SHAPE_NAME }
};

// MongoDB's setting names, enum dj_mongodb_setting_name's order
static const struct dj_db_vendor_desc_name dj_internal_db_vendor_desc_mongo[] =
{
    { "server_selection_timeout", "server selection timeout",
      D_DB_VENDOR_SHAPE_MS },
    { "connect_timeout", "connect timeout", D_DB_VENDOR_SHAPE_MS },
    { "socket_timeout", "socket timeout", D_DB_VENDOR_SHAPE_MS },
    { "app_name", "app name", D_DB_VENDOR_SHAPE_NAME },
    { "tls", "TLS", D_DB_VENDOR_SHAPE_SWITCH },
    { "tls_ca_file", "TLS CA file", D_DB_VENDOR_SHAPE_FILE },
    { "tls_certificate_key_file", "TLS certificate key file",
      D_DB_VENDOR_SHAPE_FILE },
    { "tls_certificate_key_password", "TLS key passphrase",
      D_DB_VENDOR_SHAPE_SECRET },
    { "tls_allow_invalid_certificates", "invalid certificate",
      D_DB_VENDOR_SHAPE_SWITCH },
    { "tls_allow_invalid_hostnames", "invalid hostname",
      D_DB_VENDOR_SHAPE_SWITCH },
    { "auth_mechanism", "auth mechanism", D_DB_VENDOR_SHAPE_NAME },
    { "auth_mechanism_properties", "auth mechanism properties",
      D_DB_VENDOR_SHAPE_PROPS },
    { "compressors", "compressors", D_DB_VENDOR_SHAPE_NAME },
    { "retry_writes", "retry writes", D_DB_VENDOR_SHAPE_SWITCH },
    { "retry_reads", "retry reads", D_DB_VENDOR_SHAPE_SWITCH },
    { "direct_connection", "direct connection", D_DB_VENDOR_SHAPE_SWITCH },
    { "load_balanced", "load balanced", D_DB_VENDOR_SHAPE_SWITCH },
    { "server_api", "server API", D_DB_VENDOR_SHAPE_API },
    { "uri_option", "connection-string option", D_DB_VENDOR_SHAPE_OPTION }
};

// Neo4j's setting names, enum dj_neo4j_setting_name's order
static const struct dj_db_vendor_desc_name dj_internal_db_vendor_desc_neo[] =
{
    { "connect_timeout", "connect timeout", D_DB_VENDOR_SHAPE_MS },
    { "io_timeout", "I/O timeout", D_DB_VENDOR_SHAPE_MS },
    { "user_agent", "user agent", D_DB_VENDOR_SHAPE_NAME },
    { "fetch_size", "fetch size", D_DB_VENDOR_SHAPE_RECORDS },
    { "tls", "TLS", D_DB_VENDOR_SHAPE_TLS },
    { "tls_ca_file", "TLS CA file", D_DB_VENDOR_SHAPE_FILE },
    { "tls_certificate_file", "TLS certificate file",
      D_DB_VENDOR_SHAPE_FILE },
    { "tls_key_file", "TLS key file", D_DB_VENDOR_SHAPE_FILE },
    { "auth_scheme", "auth scheme", D_DB_VENDOR_SHAPE_NAME },
    { "auth_realm", "auth realm", D_DB_VENDOR_SHAPE_NAME },
    { "access", "access", D_DB_VENDOR_SHAPE_ACCESS },
    { "impersonate", "impersonated user", D_DB_VENDOR_SHAPE_NAME },
    { "bookmark", "bookmark", D_DB_VENDOR_SHAPE_NAME },
    { "notifications", "notifications", D_DB_VENDOR_SHAPE_NAME }
};

// MariaDB's SSL modes' words, enum dj_mariadb_ssl_mode's order
static const char* const dj_internal_db_vendor_desc_modes[] =
{
    "preferred", "disabled", "required", "verify_ca", "verify_identity"
};

// Neo4j's TLS modes' words, enum dj_neo4j_tls's order
static const char* const dj_internal_db_vendor_desc_tls[] =
{
    "off", "verify", "any_certificate"
};

// Neo4j's accesses' words, enum dj_neo4j_access's order
static const char* const dj_internal_db_vendor_desc_accesses[] =
{
    "write", "read"
};

/**
 * @brief A mode's word, for a setting whose number is one.
 *
 * @param[in] _shape   the setting's shape.
 * @param[in] _number  the mode, as a number.
 * @return the word; "unknown" for a number that is none of its modes; null
 *         for a shape that is no mode's.
 */
static
const char*
d_internal_db_vendor_desc_mode_word(
    enum dj_db_vendor_desc_shape _shape,
    unsigned long                _number
)
{
    // each mode's words, and how many it has
    switch (_shape)
    {
        case D_DB_VENDOR_SHAPE_MODE:
            return (_number < 5ul) ? dj_internal_db_vendor_desc_modes[_number]
                                   : "unknown";
        case D_DB_VENDOR_SHAPE_TLS:
            return (_number < 3ul) ? dj_internal_db_vendor_desc_tls[_number]
                                   : "unknown";
        case D_DB_VENDOR_SHAPE_ACCESS:
            return (_number < 2ul)
                       ? dj_internal_db_vendor_desc_accesses[_number]
                       : "unknown";
        default:
            return NULL;
    }
}

/**
 * @brief A setting as its name reads it, from a vendor's table of names.
 *
 * @param[out] _out     the setting.
 * @param[in]  _names   the vendor's names.
 * @param[in]  _count   how many.
 * @param[in]  _name    the setting's name, as a number.
 * @param[in]  _number  its number.
 * @param[in]  _text    its text.
 * @param[in]  _value   its value.
 */
static
void
d_internal_db_vendor_desc_setting_from(
    struct dj_db_vendor_desc_setting*    _out,
    const struct dj_db_vendor_desc_name* _names,
    size_t                               _count,
    unsigned                             _name,
    unsigned long                        _number,
    const char*                          _text,
    const void*                          _value
)
{
    // a name the vendor has
    if ((size_t)_name < _count)
    {
        _out->shape = _names[_name].shape;
        _out->key   = _names[_name].key;
        _out->words = _names[_name].words;
    }
    else
    {
        _out->shape = D_DB_VENDOR_SHAPE_NONE;
        _out->key   = "unknown";
        _out->words = "unknown";
    }

    _out->number = _number;
    _out->text   = _text;
    _out->value  = _value;

    return;
}

/**
 * @brief Whether a setting's text is shown at this build's secrets.
 *
 * @param[in] _shape  the setting's shape.
 * @return true when its text, if any, is shown.
 */
static
bool
d_internal_db_vendor_desc_text_shown(
    enum dj_db_vendor_desc_shape _shape
)
{
    switch (_shape)
    {
        case D_DB_VENDOR_SHAPE_FILE:
        case D_DB_VENDOR_SHAPE_NAME:
        case D_DB_VENDOR_SHAPE_ATTR:
        case D_DB_VENDOR_SHAPE_OPTION:
        case D_DB_VENDOR_SHAPE_API:
            return true;
        case D_DB_VENDOR_SHAPE_SQL:
        case D_DB_VENDOR_SHAPE_PROPS:
            return (D_DB_VENDOR_DESC_SECRETS >= 1);
        case D_DB_VENDOR_SHAPE_SECRET:
            return (D_DB_VENDOR_DESC_SECRETS == 2);
        default:
            return false;
    }
}

/**
 * @brief Whether a setting's name reads its text.
 *
 * @param[in] _shape  the setting's shape.
 * @return true when it does.
 */
static
bool
d_internal_db_vendor_desc_reads_text(
    enum dj_db_vendor_desc_shape _shape
)
{
    return ( (_shape >= D_DB_VENDOR_SHAPE_FILE) &&
             (_shape <= D_DB_VENDOR_SHAPE_OPTION) ) ||
           (_shape == D_DB_VENDOR_SHAPE_API);
}

/**
 * @brief Whether a setting's name reads its number.
 *
 * @param[in] _shape  the setting's shape.
 * @return true when it does.
 */
static
bool
d_internal_db_vendor_desc_reads_number(
    enum dj_db_vendor_desc_shape _shape
)
{
    return ( (_shape >= D_DB_VENDOR_SHAPE_SECONDS) &&
             (_shape <= D_DB_VENDOR_SHAPE_BYTES) )  ||
           (_shape == D_DB_VENDOR_SHAPE_NATIVE)     ||
           (_shape == D_DB_VENDOR_SHAPE_API);
}

/**
 * @brief Whether a setting's name reads its value, and whether it is shown
 *        as text at this build's secrets: a connection string's option at 1
 *        only where the option's own name doesn't say that it is a password.
 *
 * @param[in]  _setting  the setting.
 * @param[out] _shown    set to whether the value is shown.
 * @return true when the name reads a value.
 */
static
bool
d_internal_db_vendor_desc_reads_value(
    const struct dj_db_vendor_desc_setting* _setting,
    bool*                                   _shown
)
{
    switch (_setting->shape)
    {
        case D_DB_VENDOR_SHAPE_ATTR:
            *_shown = true;

            return true;
        case D_DB_VENDOR_SHAPE_OPTION:
            *_shown =
                ( (D_DB_VENDOR_DESC_SECRETS == 2) ||
                  ( (D_DB_VENDOR_DESC_SECRETS == 1)  &&
                    (_setting->text != NULL)         &&
                    (!d_internal_db_vendor_desc_is_password(
                          _setting->text,
                          d_internal_db_vendor_desc_length(
                              _setting->text))) ) );

            return true;
        case D_DB_VENDOR_SHAPE_NATIVE:
            *_shown = false;

            return true;
        default:
            *_shown = false;

            return false;
    }
}

/**
 * @brief What a setting's plan says of its value, whichever vendor's: an
 *        argument given, a value withheld, or one shown, at the sentence.
 *
 * @param[in] _setting  the setting.
 * @param[in] _ring     the ring in force.
 * @return the plan's bit; 0 where it has no value, or its name reads none.
 */
static
uint32_t
d_internal_db_vendor_desc_value_bits(
    const struct dj_db_vendor_desc_setting* _setting,
    uint32_t                                _ring
)
{
    bool shown = false;

    // no value, or none that its name reads
    if ( (_setting->value == NULL) ||
         (!d_internal_db_vendor_desc_reads_value(_setting,
                                                 &shown)) )
    {
        return 0u;
    }

    // an argument of the vendor's own type
    if (_setting->shape == D_DB_VENDOR_SHAPE_NATIVE)
    {
        return D_DB_VENDOR_DESC_SET_IF_ARGUMENT;
    }

    // one the build does not show
    if (!shown)
    {
        return D_DB_VENDOR_DESC_SET_IF_HIDDEN_VALUE;
    }

    return (_ring >= D_DESC_RING_SENTENCE) ? D_DB_VENDOR_DESC_SET_IF_VALUE
                                           : 0u;
}

/**
 * @brief A setting's plan, whichever vendor's: what its name reads, at the
 *        line, each as the build shows it; an attribute's or an option's
 *        value, and an API's flags, at the sentence.
 *
 * @param[in] _setting  the setting.
 * @param[in] _ring     the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_setting_plan(
    const struct dj_db_vendor_desc_setting* _setting,
    uint32_t                                _ring
)
{
    const bool text  = d_internal_db_vendor_desc_has(_setting->text);
    const bool shown = d_internal_db_vendor_desc_text_shown(_setting->shape);
    uint32_t   bits  = 0u;

    // below the line, the noun alone
    if (_ring < D_DESC_RING_LINE)
    {
        return 0u;
    }

    // what the name reads, as the build shows it
    switch (_setting->shape)
    {
        case D_DB_VENDOR_SHAPE_SECONDS:
            bits |= D_DB_VENDOR_DESC_SET_IF_SECONDS;
            break;
        case D_DB_VENDOR_SHAPE_MS:
            bits |= D_DB_VENDOR_DESC_SET_IF_MS;
            break;
        case D_DB_VENDOR_SHAPE_BYTES:
            bits |= D_DB_VENDOR_DESC_SET_IF_BYTES;
            break;
        case D_DB_VENDOR_SHAPE_SWITCH:
            bits |= (_setting->number != 0ul) ? D_DB_VENDOR_DESC_SET_IF_ON
                                              : D_DB_VENDOR_DESC_SET_IF_OFF;
            break;
        case D_DB_VENDOR_SHAPE_FLAGS:
            bits |= D_DB_VENDOR_DESC_SET_IF_FLAGS;
            break;
        case D_DB_VENDOR_SHAPE_MODE:
        case D_DB_VENDOR_SHAPE_TLS:
        case D_DB_VENDOR_SHAPE_ACCESS:
            bits |= D_DB_VENDOR_DESC_SET_IF_MODE;
            break;
        case D_DB_VENDOR_SHAPE_RECORDS:
            bits |= (_setting->number != 0ul) ? D_DB_VENDOR_DESC_SET_IF_RECORDS
                                              : D_DB_VENDOR_DESC_SET_IF_EVERY;
            break;
        case D_DB_VENDOR_SHAPE_FILE:
        case D_DB_VENDOR_SHAPE_ATTR:
        case D_DB_VENDOR_SHAPE_OPTION:
            bits |= (text) ? D_DB_VENDOR_DESC_SET_IF_NAMING : 0u;
            break;
        case D_DB_VENDOR_SHAPE_NAME:
            bits |= (text) ? D_DB_VENDOR_DESC_SET_IF_SET_TO : 0u;
            break;
        case D_DB_VENDOR_SHAPE_SQL:
            bits |= (!text)   ? 0u
                    : (shown) ? D_DB_VENDOR_DESC_SET_IF_RUNNING
                              : D_DB_VENDOR_DESC_SET_IF_COMMAND;
            break;
        case D_DB_VENDOR_SHAPE_SECRET:
            bits |= (!text)   ? 0u
                    : (shown) ? D_DB_VENDOR_DESC_SET_IF_SET_TO
                              : D_DB_VENDOR_DESC_SET_IF_PASSPHRASE;
            break;
        case D_DB_VENDOR_SHAPE_PROPS:
            bits |= (!text)   ? 0u
                    : (shown) ? D_DB_VENDOR_DESC_SET_IF_SET_TO
                              : D_DB_VENDOR_DESC_SET_IF_PROPERTIES;
            break;
        case D_DB_VENDOR_SHAPE_NATIVE:
            bits |= D_DB_VENDOR_DESC_SET_IF_OPTION;
            break;
        case D_DB_VENDOR_SHAPE_API:
            bits |= (text) ? D_DB_VENDOR_DESC_SET_IF_DECLARING : 0u;
            break;
        default:
            break;
    }

    bits |= d_internal_db_vendor_desc_value_bits(_setting,
                                                 _ring);

    // at the sentence: an API's flags
    if ( (_ring >= D_DESC_RING_SENTENCE)             &&
         (_setting->shape == D_DB_VENDOR_SHAPE_API)  &&
         (_setting->number != 0ul) )
    {
        bits |= D_DB_VENDOR_DESC_SET_IF_API_FLAGS;
    }

    return bits;
}

/**
 * @brief Reads one of a setting's fields, whichever vendor's: each where
 *        its name reads it, a secret as the build allows; a value only
 *        where it is text and shown.
 *
 * @param[in] _setting  the setting.
 * @param[in] _field    the field's index.
 * @return the field's value; none where the name does not read it.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_setting_read(
    const struct dj_db_vendor_desc_setting* _setting,
    uint32_t                                _field
)
{
    bool value_shown = false;
    bool reads_value = d_internal_db_vendor_desc_reads_value(_setting,
                                                             &value_shown);

    // the field, by its number
    switch (_field)
    {
        case D_DB_VENDOR_DESC_SET_SETTING:
            return d_ostream_value_text(_setting->key);
        case D_DB_VENDOR_DESC_SET_NUMBER:
            return d_internal_db_vendor_desc_reads_number(_setting->shape)
                       ? d_ostream_value_ulong(_setting->number)
                       : d_ostream_value_none();
        case D_DB_VENDOR_DESC_SET_TEXT:
            return d_internal_db_vendor_desc_text_shown(_setting->shape)
                       ? d_internal_db_vendor_desc_text(_setting->text)
                       : d_ostream_value_none();
        case D_DB_VENDOR_DESC_SET_TEXT_SET:
            return d_internal_db_vendor_desc_reads_text(_setting->shape)
                       ? d_internal_db_vendor_desc_set(_setting->text)
                       : d_ostream_value_none();
        case D_DB_VENDOR_DESC_SET_VALUE:
            return ( (reads_value) &&
                     (value_shown) )
                       ? d_internal_db_vendor_desc_text(
                             (const char*)_setting->value)
                       : d_ostream_value_none();
        case D_DB_VENDOR_DESC_SET_VALUE_SET:
            return (reads_value)
                       ? d_ostream_value_bool((_setting->value != NULL) ? 1
                                                                        : 0)
                       : d_ostream_value_none();
        case D_DB_VENDOR_DESC_SET_MODE:
            return d_internal_db_vendor_desc_text(
                       d_internal_db_vendor_desc_mode_word(_setting->shape,
                                                           _setting->number));
        case D_DB_VENDOR_DESC_SET_WORDS:
            return d_ostream_value_text(_setting->words);
        default:
            return d_ostream_value_none();
    }
}

// D_DB_VENDOR_DESC_SETTING_FROM
//   macro: a vendor's setting as the shared view, by its table of names.
// A macro, so that it reads either vendor's setting that has a value, whose
// fields share their names.
#define D_DB_VENDOR_DESC_SETTING_FROM(out_, in_, names_)                       \
    d_internal_db_vendor_desc_setting_from((out_),                             \
                                           (names_),                           \
                                           sizeof(names_) /                    \
                                               sizeof((names_)[0]),            \
                                           (unsigned)(in_)->name,              \
                                           (in_)->number,                      \
                                           (in_)->text,                        \
                                           (in_)->value)

/**
 * @brief MariaDB's setting's plan, as any vendor's.
 *
 * @param[in] _object  the setting described, a struct dj_mariadb_setting.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_maria_plan(
    const void* _object,
    uint32_t    _ring
)
{
    struct dj_db_vendor_desc_setting setting = { D_DB_VENDOR_SHAPE_NONE, NULL,
                                                 NULL, 0ul, NULL, NULL };

    D_DB_VENDOR_DESC_SETTING_FROM(&setting,
                                  (const struct dj_mariadb_setting*)_object,
                                  dj_internal_db_vendor_desc_maria);

    return d_internal_db_vendor_desc_setting_plan(&setting,
                                                  _ring);
}

/**
 * @brief Reads one of MariaDB's setting's fields, as any vendor's.
 *
 * @param[in] _object  the setting described, a struct dj_mariadb_setting.
 * @param[in] _field   the field's index.
 * @return the field's value.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_maria_read(
    const void* _object,
    uint32_t    _field
)
{
    struct dj_db_vendor_desc_setting setting = { D_DB_VENDOR_SHAPE_NONE, NULL,
                                                 NULL, 0ul, NULL, NULL };

    D_DB_VENDOR_DESC_SETTING_FROM(&setting,
                                  (const struct dj_mariadb_setting*)_object,
                                  dj_internal_db_vendor_desc_maria);

    return d_internal_db_vendor_desc_setting_read(&setting,
                                                  _field);
}

/**
 * @brief MongoDB's setting's plan, as any vendor's.
 *
 * @param[in] _object  the setting described, a struct dj_mongodb_setting.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_mongo_plan(
    const void* _object,
    uint32_t    _ring
)
{
    struct dj_db_vendor_desc_setting setting = { D_DB_VENDOR_SHAPE_NONE, NULL,
                                                 NULL, 0ul, NULL, NULL };

    D_DB_VENDOR_DESC_SETTING_FROM(&setting,
                                  (const struct dj_mongodb_setting*)_object,
                                  dj_internal_db_vendor_desc_mongo);

    return d_internal_db_vendor_desc_setting_plan(&setting,
                                                  _ring);
}

/**
 * @brief Reads one of MongoDB's setting's fields, as any vendor's.
 *
 * @param[in] _object  the setting described, a struct dj_mongodb_setting.
 * @param[in] _field   the field's index.
 * @return the field's value.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_mongo_read(
    const void* _object,
    uint32_t    _field
)
{
    struct dj_db_vendor_desc_setting setting = { D_DB_VENDOR_SHAPE_NONE, NULL,
                                                 NULL, 0ul, NULL, NULL };

    D_DB_VENDOR_DESC_SETTING_FROM(&setting,
                                  (const struct dj_mongodb_setting*)_object,
                                  dj_internal_db_vendor_desc_mongo);

    return d_internal_db_vendor_desc_setting_read(&setting,
                                                  _field);
}

/**
 * @brief Neo4j's setting as the shared view; it has no value.
 *
 * @param[in]  _object  the setting described, a struct dj_neo4j_setting.
 * @param[out] _out     the setting as its name reads it.
 */
static
void
d_internal_db_vendor_desc_neo_from(
    const void*                       _object,
    struct dj_db_vendor_desc_setting* _out
)
{
    const struct dj_neo4j_setting* in =
        (const struct dj_neo4j_setting*)_object;

    d_internal_db_vendor_desc_setting_from(
        _out,
        dj_internal_db_vendor_desc_neo,
        sizeof(dj_internal_db_vendor_desc_neo) /
            sizeof(dj_internal_db_vendor_desc_neo[0]),
        (unsigned)in->name,
        in->number,
        in->text,
        NULL);

    return;
}

/**
 * @brief Neo4j's setting's plan, as any vendor's.
 *
 * @param[in] _object  the setting described, a struct dj_neo4j_setting.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_neo_plan(
    const void* _object,
    uint32_t    _ring
)
{
    struct dj_db_vendor_desc_setting setting = { D_DB_VENDOR_SHAPE_NONE, NULL,
                                                 NULL, 0ul, NULL, NULL };

    d_internal_db_vendor_desc_neo_from(_object,
                                       &setting);

    return d_internal_db_vendor_desc_setting_plan(&setting,
                                                  _ring);
}

/**
 * @brief Reads one of Neo4j's setting's fields, as any vendor's.
 *
 * @param[in] _object  the setting described, a struct dj_neo4j_setting.
 * @param[in] _field   the field's index.
 * @return the field's value.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_neo_read(
    const void* _object,
    uint32_t    _field
)
{
    struct dj_db_vendor_desc_setting setting = { D_DB_VENDOR_SHAPE_NONE, NULL,
                                                 NULL, 0ul, NULL, NULL };

    d_internal_db_vendor_desc_neo_from(_object,
                                       &setting);

    return d_internal_db_vendor_desc_setting_read(&setting,
                                                  _field);
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_maria_noun[] =
    { D_DESC_T("MariaDB "), D_DESC_F(D_DB_VENDOR_DESC_SET_WORDS),
      D_DESC_T(" setting"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_mongo_noun[] =
    { D_DESC_T("MongoDB "), D_DESC_F(D_DB_VENDOR_DESC_SET_WORDS),
      D_DESC_T(" setting"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_neo_noun[] =
    { D_DESC_T("Neo4j "), D_DESC_F(D_DB_VENDOR_DESC_SET_WORDS),
      D_DESC_T(" setting"), D_DESC_END };
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_seconds[] =
    { D_DESC_T("of "), D_DESC_F(D_DB_VENDOR_DESC_SET_NUMBER),
      D_DESC_T(" second"), D_DESC_PL, D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_ms[] =
    { D_DESC_T("of "), D_DESC_F(D_DB_VENDOR_DESC_SET_NUMBER),
      D_DESC_T(" ms"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_bytes[] =
    { D_DESC_T("of "), D_DESC_F(D_DB_VENDOR_DESC_SET_NUMBER),
      D_DESC_T(" byte"), D_DESC_PL, D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_records[] =
    { D_DESC_T("of "), D_DESC_F(D_DB_VENDOR_DESC_SET_NUMBER),
      D_DESC_T(" record"), D_DESC_PL, D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_every[] =
    { D_DESC_T("of every record at once"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_on[] =
    { D_DESC_T("turned on"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_off[] =
    { D_DESC_T("turned off"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_flags[] =
    { D_DESC_T("set to "), D_DESC_F(D_DB_VENDOR_DESC_SET_NUMBER),
      D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_mode[] =
    { D_DESC_T("set to "), D_DESC_F(D_DB_VENDOR_DESC_SET_MODE), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_naming[] =
    { D_DESC_T("naming "), D_DESC_F(D_DB_VENDOR_DESC_SET_TEXT), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_set_to[] =
    { D_DESC_T("set to "), D_DESC_F(D_DB_VENDOR_DESC_SET_TEXT), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_running[] =
    { D_DESC_T("running "), D_DESC_F(D_DB_VENDOR_DESC_SET_TEXT),
      D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_option[] =
    { D_DESC_T("for option "), D_DESC_F(D_DB_VENDOR_DESC_SET_NUMBER),
      D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_declaring[] =
    { D_DESC_T("declaring version "), D_DESC_F(D_DB_VENDOR_DESC_SET_TEXT),
      D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_command[] =
    { D_DESC_T("a command"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_passphrase[] =
    { D_DESC_T("a passphrase"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_properties[] =
    { D_DESC_T("properties"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_a_value[] =
    { D_DESC_T("a value"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_argument[] =
    { D_DESC_T("an argument"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, STATE)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_value[] =
    { D_DESC_T("Its value is "), D_DESC_F(D_DB_VENDOR_DESC_SET_VALUE),
      D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_api_flags[] =
    { D_DESC_T("Its flags are "), D_DESC_F(D_DB_VENDOR_DESC_SET_NUMBER),
      D_DESC_T("."), D_DESC_END };
#endif

// D_DB_VENDOR_DESC_SET_UNIT
//   macro: a setting's unit at a ring and a slot, on a plan bit.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_VENDOR_DESC_SET_UNIT(ring_, slot_, bit_, ops_)                    \
    D_DESC_UNIT((ring_),                                                       \
                D_DESC_LAYER_STATE,                                            \
                (slot_),                                                       \
                (bit_),                                                        \
                0u,                                                            \
                (ops_))

// D_DB_VENDOR_DESC_SETTING_LINE_UNITS
//   macro: the units every vendor's setting shares after its noun, at the
// line: its value, as its name reads it.
// A macro, so that it can stand in each vendor's static unit table.
#if D_DESC_BUILT(LINE, STATE)
    #define D_DB_VENDOR_DESC_SETTING_LINE_UNITS                                \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_SECONDS,             \
                                  dj_internal_db_vendor_desc_ops_seconds),     \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_MS,                  \
                                  dj_internal_db_vendor_desc_ops_ms),          \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_BYTES,               \
                                  dj_internal_db_vendor_desc_ops_bytes),       \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_ON,                  \
                                  dj_internal_db_vendor_desc_ops_on),          \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_OFF,                 \
                                  dj_internal_db_vendor_desc_ops_off),         \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_FLAGS,               \
                                  dj_internal_db_vendor_desc_ops_flags),       \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_MODE,                \
                                  dj_internal_db_vendor_desc_ops_mode),        \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_NAMING,              \
                                  dj_internal_db_vendor_desc_ops_naming),      \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_SET_TO,              \
                                  dj_internal_db_vendor_desc_ops_set_to),      \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_RUNNING,             \
                                  dj_internal_db_vendor_desc_ops_running),     \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_OPTION,              \
                                  dj_internal_db_vendor_desc_ops_option),      \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_DECLARING,           \
                                  dj_internal_db_vendor_desc_ops_declaring),   \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_WITH,                            \
                                  D_DB_VENDOR_DESC_SET_IF_COMMAND,             \
                                  dj_internal_db_vendor_desc_ops_command),     \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_WITH,                            \
                                  D_DB_VENDOR_DESC_SET_IF_PASSPHRASE,          \
                                  dj_internal_db_vendor_desc_ops_passphrase),  \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_WITH,                            \
                                  D_DB_VENDOR_DESC_SET_IF_PROPERTIES,          \
                                  dj_internal_db_vendor_desc_ops_properties),  \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_WITH,                            \
                                  D_DB_VENDOR_DESC_SET_IF_HIDDEN_VALUE,        \
                                  dj_internal_db_vendor_desc_ops_a_value),     \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_WITH,                            \
                                  D_DB_VENDOR_DESC_SET_IF_ARGUMENT,            \
                                  dj_internal_db_vendor_desc_ops_argument),
#else
    #define D_DB_VENDOR_DESC_SETTING_LINE_UNITS
#endif

// D_DB_VENDOR_DESC_RECORDS_UNITS
//   macro: the units, at the line, for a fetch size, which Neo4j's settings
// alone have.
// A macro, so that it can stand in a static table's initialiser.
#if D_DESC_BUILT(LINE, STATE)
    #define D_DB_VENDOR_DESC_RECORDS_UNITS                                     \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_RECORDS,             \
                                  dj_internal_db_vendor_desc_ops_records),     \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_LINE,                            \
                                  D_DESC_SLOT_COMPLEMENT,                      \
                                  D_DB_VENDOR_DESC_SET_IF_EVERY,               \
                                  dj_internal_db_vendor_desc_ops_every),
#else
    #define D_DB_VENDOR_DESC_RECORDS_UNITS
#endif

// D_DB_VENDOR_DESC_SETTING_SENTENCE_UNITS
//   macro: the units every vendor's setting shares at the sentence: a
// value shown, and the API's flags.
// A macro, so that it can stand in each vendor's static unit table.
#if D_DESC_BUILT(SENTENCE, STATE)
    #define D_DB_VENDOR_DESC_SETTING_SENTENCE_UNITS                            \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_SENTENCE,                        \
                                  D_DESC_SLOT_REMARK,                          \
                                  D_DB_VENDOR_DESC_SET_IF_VALUE,               \
                                  dj_internal_db_vendor_desc_ops_value),       \
        D_DB_VENDOR_DESC_SET_UNIT(D_DESC_RING_SENTENCE,                        \
                                  D_DESC_SLOT_REMARK,                          \
                                  D_DB_VENDOR_DESC_SET_IF_API_FLAGS,           \
                                  dj_internal_db_vendor_desc_ops_api_flags),
#else
    #define D_DB_VENDOR_DESC_SETTING_SENTENCE_UNITS
#endif

static const struct dj_desc_unit dj_internal_db_vendor_desc_maria_units[] =
{
    D_DB_VENDOR_DESC_NOUN_UNIT(dj_internal_db_vendor_desc_ops_maria_noun),
    D_DB_VENDOR_DESC_SETTING_LINE_UNITS
    D_DB_VENDOR_DESC_SETTING_SENTENCE_UNITS
};

static const struct dj_desc_unit dj_internal_db_vendor_desc_mongo_units[] =
{
    D_DB_VENDOR_DESC_NOUN_UNIT(dj_internal_db_vendor_desc_ops_mongo_noun),
    D_DB_VENDOR_DESC_SETTING_LINE_UNITS
    D_DB_VENDOR_DESC_SETTING_SENTENCE_UNITS
};

static const struct dj_desc_unit dj_internal_db_vendor_desc_neo_units[] =
{
    D_DB_VENDOR_DESC_NOUN_UNIT(dj_internal_db_vendor_desc_ops_neo_noun),
    D_DB_VENDOR_DESC_SETTING_LINE_UNITS
    D_DB_VENDOR_DESC_RECORDS_UNITS
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
// D_DB_VENDOR_DESC_SETTING_FIELDS
//   macro: the field list's rows every vendor's setting shares, fields 0 to
// 5.
// A macro, so that it can stand in each vendor's static field list.
#define D_DB_VENDOR_DESC_SETTING_FIELDS                                        \
    D_DB_VENDOR_DESC_SEEN("setting", "setting", D_DESC_LAYER_IDENTITY, 0u),    \
    D_DB_VENDOR_DESC_SEEN("number", "number", D_DESC_LAYER_STATE, 0u),        \
    D_DB_VENDOR_DESC_SEEN("text", "text", D_DESC_LAYER_STATE, 0u),            \
    D_DB_VENDOR_DESC_SEEN("text_set", "has a text", D_DESC_LAYER_STATE, 1u),  \
    D_DB_VENDOR_DESC_SEEN("value", "value", D_DESC_LAYER_STATE, 1u),          \
    D_DB_VENDOR_DESC_SEEN("value_set", "has a value", D_DESC_LAYER_STATE, 1u)

static const struct dj_desc_field dj_internal_db_vendor_desc_maria_fields[] =
{
    D_DB_VENDOR_DESC_SETTING_FIELDS,
    D_DB_VENDOR_DESC_SEEN("mode", "SSL mode", D_DESC_LAYER_POLICY, 1u)
};

static const struct dj_desc_field dj_internal_db_vendor_desc_mongo_fields[] =
{
    D_DB_VENDOR_DESC_SETTING_FIELDS
};

static const struct dj_desc_field dj_internal_db_vendor_desc_neo_fields[] =
{
    D_DB_VENDOR_DESC_SETTING_FIELDS,
    D_DB_VENDOR_DESC_SEEN("mode", "mode", D_DESC_LAYER_POLICY, 1u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_mariadb_setting =
{
    "mariadb_setting",
    "MariaDB setting",
    D_DESC_UNITS_TABLE(dj_internal_db_vendor_desc_maria_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_vendor_desc_maria_fields),
    d_internal_db_vendor_desc_maria_plan,
    d_internal_db_vendor_desc_maria_read,
    NULL
};

const struct dj_desc_type dj_desc_type_dj_mongodb_setting =
{
    "mongodb_setting",
    "MongoDB setting",
    D_DESC_UNITS_TABLE(dj_internal_db_vendor_desc_mongo_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_vendor_desc_mongo_fields),
    d_internal_db_vendor_desc_mongo_plan,
    d_internal_db_vendor_desc_mongo_read,
    NULL
};

const struct dj_desc_type dj_desc_type_dj_neo4j_setting =
{
    "neo4j_setting",
    "Neo4j setting",
    D_DESC_UNITS_TABLE(dj_internal_db_vendor_desc_neo_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_vendor_desc_neo_fields),
    d_internal_db_vendor_desc_neo_plan,
    d_internal_db_vendor_desc_neo_read,
    NULL
};


//==============================================================================
// 7.  NEO4J'S TRANSACTION OPTIONS
//==============================================================================

// D_DB_VENDOR_DESC_TX_ACCESS
//   constant: what a transaction is for, by its word, field 0 of its options'
// field list.
#define D_DB_VENDOR_DESC_TX_ACCESS  0u

// D_DB_VENDOR_DESC_TX_TIMEOUT
//   constant: a transaction's longest time, in milliseconds, field 1; none
// for 0, the server's own limit.
#define D_DB_VENDOR_DESC_TX_TIMEOUT  1u

// D_DB_VENDOR_DESC_TX_METADATA
//   constant: how many entries of metadata a transaction has, field 2.
#define D_DB_VENDOR_DESC_TX_METADATA  2u

// D_DB_VENDOR_DESC_TX_RETRIES
//   constant: whether a transaction that fails for a while is tried again,
// field 3.
#define D_DB_VENDOR_DESC_TX_RETRIES  3u

// D_DB_VENDOR_DESC_TX_RETRY_MS
//   constant: how long to go on trying, in milliseconds, field 4; none for
// 0, the layer's default, and for a transaction never tried again.
#define D_DB_VENDOR_DESC_TX_RETRY_MS  4u

// D_DB_VENDOR_DESC_TX_IF_READ
//   constant: a transaction's options' plan bit for one that only reads, at
// the line.
#define D_DB_VENDOR_DESC_TX_IF_READ  (1u << 0)

// D_DB_VENDOR_DESC_TX_IF_TIMEOUT
//   constant: a transaction's options' plan bit for a time limit, at the
// line.
#define D_DB_VENDOR_DESC_TX_IF_TIMEOUT  (1u << 1)

// D_DB_VENDOR_DESC_TX_IF_METADATA
//   constant: a transaction's options' plan bit for metadata, at the line.
#define D_DB_VENDOR_DESC_TX_IF_METADATA  (1u << 2)

// D_DB_VENDOR_DESC_TX_IF_RETRY
//   constant: a transaction's options' plan bit for how long to go on
// trying, at the sentence.
#define D_DB_VENDOR_DESC_TX_IF_RETRY  (1u << 3)

// D_DB_VENDOR_DESC_TX_IF_ONCE
//   constant: a transaction's options' plan bit for one never tried again,
// at the sentence.
#define D_DB_VENDOR_DESC_TX_IF_ONCE  (1u << 4)

/**
 * @brief A transaction's options' plan: that it only reads, its time limit
 *        and its metadata at the line; its retries at the sentence.
 *
 * @param[in] _object  the options described, a struct
 *                     dj_neo4j_transaction_options.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_tx_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_neo4j_transaction_options* options =
        (const struct dj_neo4j_transaction_options*)_object;
    uint32_t                                   bits    = 0u;

    // at the line: what for, how long, and what the server says of it
    if (_ring >= D_DESC_RING_LINE)
    {
        bits |= (options->access == D_NEO4J_ACCESS_READ)
                    ? D_DB_VENDOR_DESC_TX_IF_READ
                    : 0u;
        bits |= (options->timeout_ms != 0l) ? D_DB_VENDOR_DESC_TX_IF_TIMEOUT
                                            : 0u;
        bits |= (options->metadata_count != 0u)
                    ? D_DB_VENDOR_DESC_TX_IF_METADATA
                    : 0u;
    }

    // at the sentence: whether it is tried again
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= (options->retry_ms > 0l)   ? D_DB_VENDOR_DESC_TX_IF_RETRY
                : (options->retry_ms < 0l) ? D_DB_VENDOR_DESC_TX_IF_ONCE
                                           : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of a transaction's options' fields; of its metadata, only
 *        how much there is.
 *
 * @param[in] _object  the options described, a struct
 *                     dj_neo4j_transaction_options.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a default the server or the layer
 *         sets.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_tx_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_neo4j_transaction_options* options =
        (const struct dj_neo4j_transaction_options*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_DB_VENDOR_DESC_TX_ACCESS:
            return d_internal_db_vendor_desc_text(
                       d_internal_db_vendor_desc_mode_word(
                           D_DB_VENDOR_SHAPE_ACCESS,
                           (unsigned long)options->access));
        case D_DB_VENDOR_DESC_TX_TIMEOUT:
            return (options->timeout_ms != 0l)
                       ? d_ostream_value_long(options->timeout_ms)
                       : d_ostream_value_none();
        case D_DB_VENDOR_DESC_TX_METADATA:
            return d_ostream_value_size(options->metadata_count);
        case D_DB_VENDOR_DESC_TX_RETRIES:
            return d_ostream_value_bool((options->retry_ms >= 0l) ? 1 : 0);
        case D_DB_VENDOR_DESC_TX_RETRY_MS:
            return (options->retry_ms > 0l)
                       ? d_ostream_value_long(options->retry_ms)
                       : d_ostream_value_none();
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_tx[] =
    { D_DESC_T("Neo4j transaction"), D_DESC_END };
#if D_DESC_BUILT(LINE, POLICY)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_tx_read[] =
    { D_DESC_T("that only reads"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_tx_timeout[] =
    { D_DESC_T("a timeout of "), D_DESC_F(D_DB_VENDOR_DESC_TX_TIMEOUT),
      D_DESC_T(" ms"), D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_tx_metadata[] =
    { D_DESC_F(D_DB_VENDOR_DESC_TX_METADATA), D_DESC_T(" metadata "),
      D_DESC_WORDS("entry", "entries"), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_tx_retry[] =
    { D_DESC_T("It is tried again for up to "),
      D_DESC_F(D_DB_VENDOR_DESC_TX_RETRY_MS), D_DESC_T(" ms."), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_tx_once[] =
    { D_DESC_T("It is never tried again."), D_DESC_END };
#endif

static const struct dj_desc_unit dj_internal_db_vendor_desc_tx_units[] =
{
    D_DB_VENDOR_DESC_NOUN_UNIT(dj_internal_db_vendor_desc_ops_tx),
#if D_DESC_BUILT(LINE, POLICY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_COMPLEMENT,
                D_DB_VENDOR_DESC_TX_IF_READ,
                0u,
                dj_internal_db_vendor_desc_ops_tx_read),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_WITH,
                D_DB_VENDOR_DESC_TX_IF_TIMEOUT,
                0u,
                dj_internal_db_vendor_desc_ops_tx_timeout),
#endif
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                D_DB_VENDOR_DESC_TX_IF_METADATA,
                0u,
                dj_internal_db_vendor_desc_ops_tx_metadata),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_DB_VENDOR_DESC_TX_IF_RETRY,
                0u,
                dj_internal_db_vendor_desc_ops_tx_retry),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_DB_VENDOR_DESC_TX_IF_ONCE,
                0u,
                dj_internal_db_vendor_desc_ops_tx_once),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_db_vendor_desc_tx_fields[] =
{
    D_DB_VENDOR_DESC_SEEN("access", "access", D_DESC_LAYER_POLICY, 0u),
    D_DB_VENDOR_DESC_SEEN("timeout_ms", "timeout (ms)", D_DESC_LAYER_POLICY,
                          0u),
    D_DB_VENDOR_DESC_SEEN("metadata_count", "metadata entries",
                          D_DESC_LAYER_STATE, 1u),
    D_DB_VENDOR_DESC_SEEN("retries", "is tried again", D_DESC_LAYER_POLICY,
                          1u),
    D_DB_VENDOR_DESC_SEEN("retry_ms", "tried again for (ms)",
                          D_DESC_LAYER_POLICY, 1u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_neo4j_transaction_options =
{
    "neo4j_transaction_options",
    "Neo4j transaction options",
    D_DESC_UNITS_TABLE(dj_internal_db_vendor_desc_tx_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_vendor_desc_tx_fields),
    d_internal_db_vendor_desc_tx_plan,
    d_internal_db_vendor_desc_tx_read,
    NULL
};

#if D_DB_VENDOR_DESC_COUNTS_BUILT


//==============================================================================
// 8.  MONGODB'S WRITE COUNTS
//==============================================================================

// D_DB_VENDOR_DESC_COUNT_INSERTED
//   constant: documents inserted, field 0 of the counts' field list.
#define D_DB_VENDOR_DESC_COUNT_INSERTED  0u

// D_DB_VENDOR_DESC_COUNT_MATCHED
//   constant: documents matched, field 1.
#define D_DB_VENDOR_DESC_COUNT_MATCHED  1u

// D_DB_VENDOR_DESC_COUNT_MODIFIED
//   constant: documents modified, field 2.
#define D_DB_VENDOR_DESC_COUNT_MODIFIED  2u

// D_DB_VENDOR_DESC_COUNT_DELETED
//   constant: documents deleted, field 3.
#define D_DB_VENDOR_DESC_COUNT_DELETED  3u

// D_DB_VENDOR_DESC_COUNT_UPSERTED
//   constant: documents upserted, field 4.
#define D_DB_VENDOR_DESC_COUNT_UPSERTED  4u

// D_DB_VENDOR_DESC_COUNT_IF_NOTHING
//   constant: the counts' plan bit for a write that counted nothing, at the
// line; above the counts' bits, 1 << field.
#define D_DB_VENDOR_DESC_COUNT_IF_NOTHING  (1u << 5)

/**
 * @brief The counts' plan: each count above 0 at the line, or that there
 *        are none.
 *
 * @param[in] _object  the counts described, a struct dj_mongodb_write_counts.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_counts_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_mongodb_write_counts* counts =
        (const struct dj_mongodb_write_counts*)_object;
    uint32_t                              bits   = 0u;

    // below the line, the noun alone
    if (_ring < D_DESC_RING_LINE)
    {
        return 0u;
    }

    bits |= (counts->inserted > 0) ? (1u << D_DB_VENDOR_DESC_COUNT_INSERTED)
                                   : 0u;
    bits |= (counts->matched > 0) ? (1u << D_DB_VENDOR_DESC_COUNT_MATCHED)
                                  : 0u;
    bits |= (counts->modified > 0) ? (1u << D_DB_VENDOR_DESC_COUNT_MODIFIED)
                                   : 0u;
    bits |= (counts->deleted > 0) ? (1u << D_DB_VENDOR_DESC_COUNT_DELETED)
                                  : 0u;
    bits |= (counts->upserted > 0) ? (1u << D_DB_VENDOR_DESC_COUNT_UPSERTED)
                                   : 0u;

    return (bits != 0u) ? bits : D_DB_VENDOR_DESC_COUNT_IF_NOTHING;
}

/**
 * @brief Reads one of the counts.
 *
 * @param[in] _object  the counts described, a struct dj_mongodb_write_counts.
 * @param[in] _field   the field's index in the field list.
 * @return the count; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_counts_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_mongodb_write_counts* counts =
        (const struct dj_mongodb_write_counts*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_DB_VENDOR_DESC_COUNT_INSERTED:
            return d_ostream_value_int64(counts->inserted);
        case D_DB_VENDOR_DESC_COUNT_MATCHED:
            return d_ostream_value_int64(counts->matched);
        case D_DB_VENDOR_DESC_COUNT_MODIFIED:
            return d_ostream_value_int64(counts->modified);
        case D_DB_VENDOR_DESC_COUNT_DELETED:
            return d_ostream_value_int64(counts->deleted);
        case D_DB_VENDOR_DESC_COUNT_UPSERTED:
            return d_ostream_value_int64(counts->upserted);
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_write[] =
    { D_DESC_T("MongoDB write"), D_DESC_END };
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_nothing[] =
    { D_DESC_T("that changed nothing"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_inserted[] =
    { D_DESC_F(D_DB_VENDOR_DESC_COUNT_INSERTED), D_DESC_T(" inserted"),
      D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_matched[] =
    { D_DESC_F(D_DB_VENDOR_DESC_COUNT_MATCHED), D_DESC_T(" matched"),
      D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_modified[] =
    { D_DESC_F(D_DB_VENDOR_DESC_COUNT_MODIFIED), D_DESC_T(" modified"),
      D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_deleted[] =
    { D_DESC_F(D_DB_VENDOR_DESC_COUNT_DELETED), D_DESC_T(" deleted"),
      D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_upserted[] =
    { D_DESC_F(D_DB_VENDOR_DESC_COUNT_UPSERTED), D_DESC_T(" upserted"),
      D_DESC_END };
#endif

// D_DB_VENDOR_DESC_COUNT_UNIT
//   macro: a count's unit, on its plan bit.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_VENDOR_DESC_COUNT_UNIT(field_, ops_)                              \
    D_DESC_UNIT(D_DESC_RING_LINE,                                              \
                D_DESC_LAYER_STATE,                                            \
                D_DESC_SLOT_WITH,                                              \
                1u << (field_),                                                \
                0u,                                                            \
                (ops_))

static const struct dj_desc_unit dj_internal_db_vendor_desc_counts_units[] =
{
    D_DB_VENDOR_DESC_NOUN_UNIT(dj_internal_db_vendor_desc_ops_write),
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_COMPLEMENT,
                D_DB_VENDOR_DESC_COUNT_IF_NOTHING,
                0u,
                dj_internal_db_vendor_desc_ops_nothing),
    D_DB_VENDOR_DESC_COUNT_UNIT(D_DB_VENDOR_DESC_COUNT_INSERTED,
                                dj_internal_db_vendor_desc_ops_inserted),
    D_DB_VENDOR_DESC_COUNT_UNIT(D_DB_VENDOR_DESC_COUNT_MATCHED,
                                dj_internal_db_vendor_desc_ops_matched),
    D_DB_VENDOR_DESC_COUNT_UNIT(D_DB_VENDOR_DESC_COUNT_MODIFIED,
                                dj_internal_db_vendor_desc_ops_modified),
    D_DB_VENDOR_DESC_COUNT_UNIT(D_DB_VENDOR_DESC_COUNT_DELETED,
                                dj_internal_db_vendor_desc_ops_deleted),
    D_DB_VENDOR_DESC_COUNT_UNIT(D_DB_VENDOR_DESC_COUNT_UPSERTED,
                                dj_internal_db_vendor_desc_ops_upserted),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_db_vendor_desc_counts_fields[] =
{
    D_DB_VENDOR_DESC_SEEN("inserted", "inserted", D_DESC_LAYER_STATE, 0u),
    D_DB_VENDOR_DESC_SEEN("matched", "matched", D_DESC_LAYER_STATE, 0u),
    D_DB_VENDOR_DESC_SEEN("modified", "modified", D_DESC_LAYER_STATE, 0u),
    D_DB_VENDOR_DESC_SEEN("deleted", "deleted", D_DESC_LAYER_STATE, 0u),
    D_DB_VENDOR_DESC_SEEN("upserted", "upserted", D_DESC_LAYER_STATE, 0u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_mongodb_write_counts =
{
    "mongodb_write_counts",
    "MongoDB write",
    D_DESC_UNITS_TABLE(dj_internal_db_vendor_desc_counts_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_vendor_desc_counts_fields),
    d_internal_db_vendor_desc_counts_plan,
    d_internal_db_vendor_desc_counts_read,
    NULL
};


//==============================================================================
// 9.  NEO4J'S COUNTERS AND SUMMARY
//==============================================================================

// D_DB_VENDOR_DESC_NEO_FIRST
//   constant: field 0 of the counters' list, whether the statement changed
// anything, and of the summary's, what the statement was, as "query_type":
// "type" is the key desc gives a described object's own. The counts are
// fields 1 to 12 of both, struct dj_neo4j_counters's order, so the two share
// their prose; a count's plan bit is 1 << its field.
#define D_DB_VENDOR_DESC_NEO_FIRST  0u

// D_DB_VENDOR_DESC_NEO_COUNTS
//   constant: how many counts there are.
#define D_DB_VENDOR_DESC_NEO_COUNTS  12u

// D_DB_VENDOR_DESC_SUM_DATABASE
//   constant: the database a statement ran in, field 13 of the summary's.
#define D_DB_VENDOR_DESC_SUM_DATABASE  13u

// D_DB_VENDOR_DESC_SUM_AVAILABLE
//   constant: the milliseconds until a statement's first record, field 14;
// none where the server did not say.
#define D_DB_VENDOR_DESC_SUM_AVAILABLE  14u

// D_DB_VENDOR_DESC_SUM_CONSUMED
//   constant: the milliseconds until its last, field 15; none where the
// server did not say.
#define D_DB_VENDOR_DESC_SUM_CONSUMED  15u

// D_DB_VENDOR_DESC_SUM_METADATA
//   constant: whether the summary holds everything the server said, field
// 16.
#define D_DB_VENDOR_DESC_SUM_METADATA  16u

// D_DB_VENDOR_DESC_SUM_NOUN
//   constant: what the statement was, as the noun reads it; past the field
// list, so no fact.
#define D_DB_VENDOR_DESC_SUM_NOUN  17u

// D_DB_VENDOR_DESC_NEO_IF_NOTHING
//   constant: the counters' and the summary's plan bit for a statement that
// changed nothing, at the line.
#define D_DB_VENDOR_DESC_NEO_IF_NOTHING  (1u << 0)

// D_DB_VENDOR_DESC_SUM_IF_DATABASE
//   constant: the summary's plan bit for the database, at the sentence.
#define D_DB_VENDOR_DESC_SUM_IF_DATABASE  (1u << 13)

// D_DB_VENDOR_DESC_SUM_IF_AVAILABLE
//   constant: the summary's plan bit for the time to the first record, at
// the sentence.
#define D_DB_VENDOR_DESC_SUM_IF_AVAILABLE  (1u << 14)

// D_DB_VENDOR_DESC_SUM_IF_CONSUMED
//   constant: the summary's plan bit for the time to the last record, at the
// sentence.
#define D_DB_VENDOR_DESC_SUM_IF_CONSUMED  (1u << 15)

// Neo4j's query types' words, enum dj_neo4j_query_type's order: as a fact,
// and as the noun
static const char* const dj_internal_db_vendor_desc_queries[][2] =
{
    { "unknown", "statement" },
    { "read", "read statement" },
    { "write", "write statement" },
    { "read_write", "read-write statement" },
    { "schema", "schema statement" }
};

/**
 * @brief One of the counters, by its place in struct dj_neo4j_counters.
 *
 * @param[in] _counters  the counters.
 * @param[in] _place     the place, from 0.
 * @return the count; 0 for a place past the last.
 */
static
int64_t
d_internal_db_vendor_desc_neo_count(
    const struct dj_neo4j_counters* _counters,
    uint32_t                        _place
)
{
    // the count, by its place
    switch (_place)
    {
        case 0u:
            return _counters->nodes_created;
        case 1u:
            return _counters->nodes_deleted;
        case 2u:
            return _counters->relationships_created;
        case 3u:
            return _counters->relationships_deleted;
        case 4u:
            return _counters->properties_set;
        case 5u:
            return _counters->labels_added;
        case 6u:
            return _counters->labels_removed;
        case 7u:
            return _counters->indexes_added;
        case 8u:
            return _counters->indexes_removed;
        case 9u:
            return _counters->constraints_added;
        case 10u:
            return _counters->constraints_removed;
        case 11u:
            return _counters->system_updates;
        default:
            return 0;
    }
}

/**
 * @brief The counters' plan: each count above 0 at the line, or that there
 *        are none.
 *
 * @param[in] _object  the counters described, a struct dj_neo4j_counters.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_counters_plan(
    const void* _object,
    uint32_t    _ring
)
{
    uint32_t bits = 0u;

    // below the line, the noun alone
    if (_ring < D_DESC_RING_LINE)
    {
        return 0u;
    }

    // each count, on the bit of its field
    for (uint32_t place = 0u; place < D_DB_VENDOR_DESC_NEO_COUNTS; ++place)
    {
        bits |= (d_internal_db_vendor_desc_neo_count(
                     (const struct dj_neo4j_counters*)_object,
                     place) > 0)
                    ? ((uint32_t)1u << (place + 1u))
                    : 0u;
    }

    return (bits != 0u) ? bits : D_DB_VENDOR_DESC_NEO_IF_NOTHING;
}

/**
 * @brief Reads one of the counters, or whether the statement changed
 *        anything.
 *
 * @param[in] _object  the counters described, a struct dj_neo4j_counters.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_counters_read(
    const void* _object,
    uint32_t    _field
)
{
    // whether anything changed
    if (_field == D_DB_VENDOR_DESC_NEO_FIRST)
    {
        return d_ostream_value_bool(
                   (d_internal_db_vendor_desc_counters_plan(
                        _object,
                        D_DESC_RING_LINE) != D_DB_VENDOR_DESC_NEO_IF_NOTHING)
                       ? 1
                       : 0);
    }

    return (_field <= D_DB_VENDOR_DESC_NEO_COUNTS)
               ? d_ostream_value_int64(
                     d_internal_db_vendor_desc_neo_count(
                         (const struct dj_neo4j_counters*)_object,
                         _field - 1u))
               : d_ostream_value_none();
}

/**
 * @brief The summary's plan: its counters' at the line, that it changed
 *        nothing left unsaid of a statement that only read; the database and
 *        the times at the sentence.
 *
 * @param[in] _object  the summary described, a struct dj_neo4j_summary.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits.
 */
static
uint32_t
d_internal_db_vendor_desc_summary_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_neo4j_summary* summary =
        (const struct dj_neo4j_summary*)_object;
    uint32_t                       bits    =
        d_internal_db_vendor_desc_counters_plan(&summary->counters,
                                                _ring);

    // a statement that only read changes nothing by its kind
    if (summary->type == D_NEO4J_QUERY_READ)
    {
        bits &= ~D_DB_VENDOR_DESC_NEO_IF_NOTHING;
    }

    // at the sentence: where it ran, and how long it took
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= d_internal_db_vendor_desc_has(summary->database)
                    ? D_DB_VENDOR_DESC_SUM_IF_DATABASE
                    : 0u;
        bits |= (summary->available_ms >= 0) ? D_DB_VENDOR_DESC_SUM_IF_AVAILABLE
                                             : 0u;
        bits |= (summary->consumed_ms >= 0) ? D_DB_VENDOR_DESC_SUM_IF_CONSUMED
                                            : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of the summary's fields: a time the server did not say as
 *        none; of its metadata, only whether there is any.
 *
 * @param[in] _object  the summary described, a struct dj_neo4j_summary.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_db_vendor_desc_summary_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_neo4j_summary* summary =
        (const struct dj_neo4j_summary*)_object;
    const uint32_t                 type    =
        ((unsigned)summary->type < 5u) ? (uint32_t)summary->type
                                       : 0u;

    // the field, by its number; the counts are the counters' own
    switch (_field)
    {
        case D_DB_VENDOR_DESC_NEO_FIRST:
            return d_ostream_value_text(
                       dj_internal_db_vendor_desc_queries[type][0]);
        case D_DB_VENDOR_DESC_SUM_NOUN:
            return d_ostream_value_text(
                       dj_internal_db_vendor_desc_queries[type][1]);
        case D_DB_VENDOR_DESC_SUM_DATABASE:
            return d_internal_db_vendor_desc_text(summary->database);
        case D_DB_VENDOR_DESC_SUM_AVAILABLE:
            return (summary->available_ms >= 0)
                       ? d_ostream_value_int64(summary->available_ms)
                       : d_ostream_value_none();
        case D_DB_VENDOR_DESC_SUM_CONSUMED:
            return (summary->consumed_ms >= 0)
                       ? d_ostream_value_int64(summary->consumed_ms)
                       : d_ostream_value_none();
        case D_DB_VENDOR_DESC_SUM_METADATA:
            return d_ostream_value_bool((summary->metadata != NULL) ? 1 : 0);
        default:
            return d_internal_db_vendor_desc_counters_read(&summary->counters,
                                                           _field);
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_statement[] =
    { D_DESC_T("Neo4j statement"), D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_summary[] =
    { D_DESC_T("Neo4j "), D_DESC_F(D_DB_VENDOR_DESC_SUM_NOUN), D_DESC_END };

#if D_DESC_BUILT(LINE, STATE)
// D_DB_VENDOR_DESC_NEO_COUNT_OPS
//   macro: a count's words: its number, what was counted, one or many, and
// what happened to it.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_VENDOR_DESC_NEO_COUNT_OPS(field_, one_, many_, done_)             \
    { D_DESC_F(field_), D_DESC_T(" "), D_DESC_WORDS((one_), (many_)),          \
      D_DESC_T(done_), D_DESC_END }

// the counts' words, by their place
static const struct dj_desc_op
dj_internal_db_vendor_desc_ops_neo_counts[D_DB_VENDOR_DESC_NEO_COUNTS][5] =
{
    D_DB_VENDOR_DESC_NEO_COUNT_OPS(1u, "node", "nodes", " created"),
    D_DB_VENDOR_DESC_NEO_COUNT_OPS(2u, "node", "nodes", " deleted"),
    D_DB_VENDOR_DESC_NEO_COUNT_OPS(3u, "relationship", "relationships",
                                   " created"),
    D_DB_VENDOR_DESC_NEO_COUNT_OPS(4u, "relationship", "relationships",
                                   " deleted"),
    D_DB_VENDOR_DESC_NEO_COUNT_OPS(5u, "property", "properties", " set"),
    D_DB_VENDOR_DESC_NEO_COUNT_OPS(6u, "label", "labels", " added"),
    D_DB_VENDOR_DESC_NEO_COUNT_OPS(7u, "label", "labels", " removed"),
    D_DB_VENDOR_DESC_NEO_COUNT_OPS(8u, "index", "indexes", " added"),
    D_DB_VENDOR_DESC_NEO_COUNT_OPS(9u, "index", "indexes", " removed"),
    D_DB_VENDOR_DESC_NEO_COUNT_OPS(10u, "constraint", "constraints",
                                   " added"),
    D_DB_VENDOR_DESC_NEO_COUNT_OPS(11u, "constraint", "constraints",
                                   " removed"),
    D_DB_VENDOR_DESC_NEO_COUNT_OPS(12u, "system update", "system updates",
                                   "")
};
#endif
#if D_DESC_BUILT(SENTENCE, IDENTITY)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_ran_in[] =
    { D_DESC_T("It ran in "), D_DESC_F(D_DB_VENDOR_DESC_SUM_DATABASE),
      D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, STATE)
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_available[] =
    { D_DESC_T("Its first record took "),
      D_DESC_F(D_DB_VENDOR_DESC_SUM_AVAILABLE), D_DESC_T(" ms."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_db_vendor_desc_ops_consumed[] =
    { D_DESC_T("Its last took "), D_DESC_F(D_DB_VENDOR_DESC_SUM_CONSUMED),
      D_DESC_T(" ms."), D_DESC_END };
#endif

// D_DB_VENDOR_DESC_NEO_COUNT_UNIT
//   macro: a count's unit, on the plan bit of its field, by its place.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_VENDOR_DESC_NEO_COUNT_UNIT(place_)                                \
    D_DESC_UNIT(D_DESC_RING_LINE,                                              \
                D_DESC_LAYER_STATE,                                            \
                D_DESC_SLOT_WITH,                                              \
                1u << ((place_) + 1u),                                         \
                0u,                                                            \
                dj_internal_db_vendor_desc_ops_neo_counts[(place_)])

// D_DB_VENDOR_DESC_NEO_COUNTS_UNITS
//   macro: the units, at the line, for the counts, or for a statement that
// changed nothing.
// A macro, so that it can stand in the counters' and the summary's static
// unit tables.
#if D_DESC_BUILT(LINE, STATE)
    #define D_DB_VENDOR_DESC_NEO_COUNTS_UNITS                                  \
        D_DESC_UNIT(D_DESC_RING_LINE,                                          \
                    D_DESC_LAYER_STATE,                                        \
                    D_DESC_SLOT_COMPLEMENT,                                    \
                    D_DB_VENDOR_DESC_NEO_IF_NOTHING,                           \
                    0u,                                                        \
                    dj_internal_db_vendor_desc_ops_nothing),                   \
        D_DB_VENDOR_DESC_NEO_COUNT_UNIT(0u),                                   \
        D_DB_VENDOR_DESC_NEO_COUNT_UNIT(1u),                                   \
        D_DB_VENDOR_DESC_NEO_COUNT_UNIT(2u),                                   \
        D_DB_VENDOR_DESC_NEO_COUNT_UNIT(3u),                                   \
        D_DB_VENDOR_DESC_NEO_COUNT_UNIT(4u),                                   \
        D_DB_VENDOR_DESC_NEO_COUNT_UNIT(5u),                                   \
        D_DB_VENDOR_DESC_NEO_COUNT_UNIT(6u),                                   \
        D_DB_VENDOR_DESC_NEO_COUNT_UNIT(7u),                                   \
        D_DB_VENDOR_DESC_NEO_COUNT_UNIT(8u),                                   \
        D_DB_VENDOR_DESC_NEO_COUNT_UNIT(9u),                                   \
        D_DB_VENDOR_DESC_NEO_COUNT_UNIT(10u),                                  \
        D_DB_VENDOR_DESC_NEO_COUNT_UNIT(11u),
#else
    #define D_DB_VENDOR_DESC_NEO_COUNTS_UNITS
#endif

static const struct dj_desc_unit dj_internal_db_vendor_desc_counters_units[] =
{
    D_DB_VENDOR_DESC_NOUN_UNIT(dj_internal_db_vendor_desc_ops_statement),
    D_DB_VENDOR_DESC_NEO_COUNTS_UNITS
};

static const struct dj_desc_unit dj_internal_db_vendor_desc_summary_units[] =
{
    D_DB_VENDOR_DESC_NOUN_UNIT(dj_internal_db_vendor_desc_ops_summary),
    D_DB_VENDOR_DESC_NEO_COUNTS_UNITS
#if D_DESC_BUILT(SENTENCE, IDENTITY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_IDENTITY,
                D_DESC_SLOT_REMARK,
                D_DB_VENDOR_DESC_SUM_IF_DATABASE,
                0u,
                dj_internal_db_vendor_desc_ops_ran_in),
#endif
#if D_DESC_BUILT(SENTENCE, STATE)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_REMARK,
                D_DB_VENDOR_DESC_SUM_IF_AVAILABLE,
                0u,
                dj_internal_db_vendor_desc_ops_available),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_REMARK,
                D_DB_VENDOR_DESC_SUM_IF_CONSUMED,
                0u,
                dj_internal_db_vendor_desc_ops_consumed),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
// D_DB_VENDOR_DESC_NEO_COUNTS_FIELDS
//   macro: the field list's rows for the counts, fields 1 to 12.
// A macro, so that it can stand in the counters' and the summary's static
// field lists.
#define D_DB_VENDOR_DESC_NEO_COUNTS_FIELDS                                     \
    D_DB_VENDOR_DESC_SEEN("nodes_created", "nodes created",                    \
                          D_DESC_LAYER_STATE, 0u),                             \
    D_DB_VENDOR_DESC_SEEN("nodes_deleted", "nodes deleted",                    \
                          D_DESC_LAYER_STATE, 0u),                             \
    D_DB_VENDOR_DESC_SEEN("relationships_created", "relationships created",    \
                          D_DESC_LAYER_STATE, 0u),                             \
    D_DB_VENDOR_DESC_SEEN("relationships_deleted", "relationships deleted",    \
                          D_DESC_LAYER_STATE, 0u),                             \
    D_DB_VENDOR_DESC_SEEN("properties_set", "properties set",                  \
                          D_DESC_LAYER_STATE, 0u),                             \
    D_DB_VENDOR_DESC_SEEN("labels_added", "labels added",                      \
                          D_DESC_LAYER_STATE, 1u),                             \
    D_DB_VENDOR_DESC_SEEN("labels_removed", "labels removed",                  \
                          D_DESC_LAYER_STATE, 1u),                             \
    D_DB_VENDOR_DESC_SEEN("indexes_added", "indexes added",                    \
                          D_DESC_LAYER_STATE, 1u),                             \
    D_DB_VENDOR_DESC_SEEN("indexes_removed", "indexes removed",                \
                          D_DESC_LAYER_STATE, 1u),                             \
    D_DB_VENDOR_DESC_SEEN("constraints_added", "constraints added",            \
                          D_DESC_LAYER_STATE, 1u),                             \
    D_DB_VENDOR_DESC_SEEN("constraints_removed", "constraints removed",        \
                          D_DESC_LAYER_STATE, 1u),                             \
    D_DB_VENDOR_DESC_SEEN("system_updates", "system updates",                  \
                          D_DESC_LAYER_STATE, 1u)

static const struct dj_desc_field dj_internal_db_vendor_desc_counters_fields[] =
{
    D_DB_VENDOR_DESC_SEEN("changed", "changed anything", D_DESC_LAYER_STATE,
                          0u),
    D_DB_VENDOR_DESC_NEO_COUNTS_FIELDS
};

static const struct dj_desc_field dj_internal_db_vendor_desc_summary_fields[] =
{
    D_DB_VENDOR_DESC_SEEN("query_type", "query type", D_DESC_LAYER_IDENTITY,
                          0u),
    D_DB_VENDOR_DESC_NEO_COUNTS_FIELDS,
    D_DB_VENDOR_DESC_SEEN("database", "database", D_DESC_LAYER_IDENTITY, 0u),
    D_DB_VENDOR_DESC_SEEN("available_ms", "time to its first record (ms)",
                          D_DESC_LAYER_STATE, 0u),
    D_DB_VENDOR_DESC_SEEN("consumed_ms", "time to its last record (ms)",
                          D_DESC_LAYER_STATE, 0u),
    D_DB_VENDOR_DESC_SEEN("metadata_set", "has the server's metadata",
                          D_DESC_LAYER_STATE, 2u)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_neo4j_counters =
{
    "neo4j_counters",
    "Neo4j counters",
    D_DESC_UNITS_TABLE(dj_internal_db_vendor_desc_counters_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_vendor_desc_counters_fields),
    d_internal_db_vendor_desc_counters_plan,
    d_internal_db_vendor_desc_counters_read,
    NULL
};

const struct dj_desc_type dj_desc_type_dj_neo4j_summary =
{
    "neo4j_summary",
    "Neo4j statement",
    D_DESC_UNITS_TABLE(dj_internal_db_vendor_desc_summary_units),
    D_DESC_FIELDS_TABLE(dj_internal_db_vendor_desc_summary_fields),
    d_internal_db_vendor_desc_summary_plan,
    d_internal_db_vendor_desc_summary_read,
    NULL
};

#endif  // D_DB_VENDOR_DESC_COUNTS_BUILT

#endif  // D_INTERNAL_DESC_OF_DB_VENDORS


//==============================================================================
// 10. LAYOUT
//==============================================================================

/*
d_desc_of_db_vendor_layout
  The vendors' layout rows as this library was built: the header's table,
compiled with the library's knobs.
*/
size_t
d_desc_of_db_vendor_layout(
    const struct dj_desc_of_layout** _rows
)
{
    return d_desc_of_db_vendor_layout_here(_rows);
}
