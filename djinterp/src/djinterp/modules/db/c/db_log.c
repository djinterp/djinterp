/*******************************************************************************
* djinterp [db]                                                         db_log.c
*
* db's two tables of codes, defined, the kinds' with OpenTelemetry's names
* for its facts, and their registration; what a record of a vendor's failure
* carries, its message and its status code; and db's own djin, "db", and its
* registration.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/db_log.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.19
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/db/c/db_log.h"  // corresponding header

// std
#include <string.h>  // strcmp, strlen, memcpy
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, uint32_t


//==============================================================================
// 1.  TABLES
//==============================================================================

// 1.1    The two tables
//------------------------------------------------------------------------------
D_LOG_CODES_DEFINE(db,
                   "db",
                   D_DB_LOG_CODES)
D_LOG_CODES_DEFINE_NAMED(db_vendor,
                         "db.vendor",
                         D_DB_VENDOR_LOG_CODES,
                         D_DB_VENDOR_LOG_NAMES)

// 1.2    Registering
//------------------------------------------------------------------------------
/*
d_db_log_add
  Both are tried, so a refusal of one does not keep the other out.
*/
int
d_db_log_add(void)
{
    const int own    = d_log_module_add(&dj_log_module_db);
    const int vendor = d_log_module_add(&dj_log_module_db_vendor);

    return ( (own == 0) &&
             (vendor == 0) ) ? 0 : -1;
}


//==============================================================================
// 2.  RECORDS
//==============================================================================

// 2.1    A vendor's message
//------------------------------------------------------------------------------
/*
d_db_log_vendor_message
  The knob decides at build time; the run's setting, db.log.vendor_message,
decides within what the knob allows: its scope log's binding, else its
global one, else its default, the knob.
*/
const char*
d_db_log_vendor_message(
    const char* _message
)
{
#if (D_INTERNAL_DB_LOG_VENDOR_MESSAGE == 1)
    return d_option_env_bool(d_db_djin(),
                             D_OPTION_ENV_DJIN_SCOPE(db,
                                                     log),
                             D_OPTION_ENV_DJIN_VAR(db,
                                                   vendor_message))
               ? _message
               : NULL;
#else
    (void)_message;

    return NULL;
#endif  // D_INTERNAL_DB_LOG_VENDOR_MESSAGE
}

// 2.2    A vendor's status code
//------------------------------------------------------------------------------
/*
d_internal_db_log_system_is
  1 when the product is the one named.
*/
static int
d_internal_db_log_system_is(
    const char* _system,
    const char* _name
)
{
    return ( (_system != NULL) &&
             (strcmp(_system,
                     _name) == 0) ) ? 1 : 0;
}

/*
d_internal_db_log_decimal
  A code's digits, and its sign, into _digits, without a NUL; their count.
INT32_MIN's magnitude is taken as unsigned, so it has none of its own.
*/
static size_t
d_internal_db_log_decimal(
    int32_t _code,
    char    _digits[12]
)
{
    char     reversed[10];  // filled before it is read
    uint32_t magnitude = (_code < 0) ? (0u - (uint32_t)_code)
                                     : (uint32_t)_code;
    size_t   count     = 0u;
    size_t   length    = 0u;

    do
    {
        reversed[count++] = (char)('0' + (int)(magnitude % 10u));
        magnitude        /= 10u;
    } while (magnitude != 0u);

    if (_code < 0)
    {
        _digits[length++] = '-';
    }

    while (count != 0u)
    {
        _digits[length++] = reversed[--count];
    }

    return length;
}

/*
d_db_log_status_code
  Which code the product's conventions name: PostgreSQL follows SQLSTATE;
MySQL, MariaDB, SQLite and MongoDB name their own codes, more specific than
SQLSTATE where they have one too; another product gives what it has, both
joined by '/' where which is more specific is not known, and a code of 0
counts as none beside a SQLSTATE.
*/
size_t
d_db_log_status_code(
    const char* _system,
    int32_t     _code,
    const char* _sqlstate,
    char*       _text,
    size_t      _size
)
{
    char         digits[12];  // filled before it is read
    const size_t count    = d_internal_db_log_decimal(_code,
                                                      digits);
    const int    state    = ( (_sqlstate != NULL) &&
                              (strlen(_sqlstate) == 5u) ) ? 1 : 0;
    const int    postgres = d_internal_db_log_system_is(_system,
                                                        "postgresql");
    const int    own      =
        ( (d_internal_db_log_system_is(_system,
                                       "mysql"))    ||
          (d_internal_db_log_system_is(_system,
                                       "mariadb"))  ||
          (d_internal_db_log_system_is(_system,
                                       "sqlite"))   ||
          (d_internal_db_log_system_is(_system,
                                       "mongodb")) ) ? 1 : 0;
    const int    with_state = ( (state) &&
                                (own == 0) ) ? 1 : 0;
    const int    with_code  = ( (postgres == 0) &&
                                ( (own)         ||
                                  (state == 0)  ||
                                  (_code != 0) ) ) ? 1 : 0;
    const size_t length     = (with_state ? 5u : 0u) +
                              ( ( (with_state) &&
                                  (with_code) ) ? 1u : 0u ) +
                              (with_code ? count : 0u);
    size_t       at         = 0u;

    if ( (_text != NULL) &&
         (_size != 0u) )
    {
        _text[0] = '\0';
    }

    // PostgreSQL without its SQLSTATE has none; or there is no room
    if ( (length == 0u)   ||
         (_text == NULL)  ||
         (_size <= length) )
    {
        return 0u;
    }

    if (with_state)
    {
        memcpy(_text,
               _sqlstate,
               5u);
        at = 5u;
    }

    if ( (with_state) &&
         (with_code) )
    {
        _text[at++] = '/';
    }

    if (with_code)
    {
        memcpy(_text + at,
               digits,
               count);
        at += count;
    }

    _text[at] = '\0';

    return at;
}


//==============================================================================
// 3.  SETTINGS
//==============================================================================

// 3.3    The djin
//------------------------------------------------------------------------------
D_OPTION_ENV_DJIN_DEFINE(db,
                         "db",
                         D_DB_SETTINGS,
                         D_DB_SETTINGS_SCOPES)

// 3.4    Registering the djin
//------------------------------------------------------------------------------
/*
d_db_register
  The djin goes in the registry given, or the program's.
*/
struct dj_option_result
d_db_register(
    struct dj_option_env_registry* _registry
)
{
    return d_option_env_registry_add((_registry != NULL)
                                         ? _registry
                                         : d_option_env_registry(),
                                     d_db_djin());
}
