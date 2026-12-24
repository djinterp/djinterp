/*******************************************************************************
* djinterp [db]                                                         db_log.h
*
* db's codes for the log: its own results, "db", and the kinds a vendor's
* failure is sorted into, "db.vendor" (the log's decisions 75 to 77).
*   db_common.h holds both tables as text; this header declares them, and
* db_log.c defines them, so that only a program built with the log links
* them. A program that logs db's failures registers the two once, before it
* reads settings, with d_db_log_add; then d_log_code_find finds "db:-3" and
* "db.vendor:3", and a debug build checks their keys. A record of a vendor's
* failure takes its code from the vendor's kind (d_sqlite_kind and the
* others), and carries the vendor's product, code, SQLSTATE, status code
* and message as facts - the status code as d_db_log_status_code spells it
* for the product, the message only as d_db_log_vendor_message allows. The
* OTLP writer writes the product and the status code under OpenTelemetry's
* names, db.system.name and db.response.status_code.
*   db's own djin, "db", holds its settings for a run (section 3): made from
* the table D_DB_SETTINGS, static and ready before the program runs, and
* registered with d_db_register. Its one setting, db.log.vendor_message,
* lets a vendor's message into records or keeps it out, within what the
* knob allows.
*
* HOW TO USE
* ----------
*     d_db_log_add();
*     d_db_register(NULL);                  // the program's registry
*     d_option_env_registry_import(d_option_env_registry(), "DJINTERP_");
*     ...
*     enum dj_db_vendor_kind kind = d_sqlite_kind(result);
*     const struct dj_msg_code* code =
*         d_log_code_find("db.vendor", 9u, (int32_t)kind);
*     const char* message =
*         d_db_log_vendor_message(d_sqlite_error_message(db));
*     char status[D_DB_LOG_STATUS_CODE_SIZE];
*     (void)d_db_log_status_code("sqlite", result, NULL, status,
*                                sizeof(status));
*
* OPTIONS
* -------
*   db.log.vendor_message, for a run: whether a record of a vendor's failure
* carries the vendor's message. Its default is the knob, which is also its
* ceiling: where the build leaves messages out, true is refused from every
* source, as not built.
*
* CONFIGURATION
* -------------
*   D_CFG_DB_LOG_VENDOR_MESSAGE (cfg_db_log.h): 0 leaves a vendor's message
* out of every record, whatever a run sets; 1, the default, lets it in where
* the run's setting does.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/db_log.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.19
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TABLES
    ------
    1.  The two tables
    2.  Registering
2.  RECORDS
    -------
    1.  A vendor's message
    2.  A vendor's status code
3.  SETTINGS
    --------
    1.  D_DB_SETTINGS
    2.  D_DB_SETTINGS_SCOPES
    3.  The djin
    4.  Registering the djin
*/

#ifndef DJINTERP_C_DB_LOG_H
#define DJINTERP_C_DB_LOG_H 1

// djinterp
#include "../../../c/djinterp.h"     // framework root
#include "../../../c/log/log.h"      // the tables' kit
#include "../../../c/option/option_env_registry.h"  // the djin, registering
#include "db_common.h"               // the tables, kinds
#include "../config/c/cfg_db_log.h"  // its knob


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TABLES
//==============================================================================

// 1.1    The two tables
//------------------------------------------------------------------------------
// dj_log_module_db and dj_log_module_db_vendor, and a code apiece:
// dj_log_code_db_not_found, dj_log_code_db_vendor_constraint, ...; the
// kinds' table with OpenTelemetry's names for its facts
// (D_DB_VENDOR_LOG_NAMES).
D_LOG_CODES_DECLARE(db, D_DB_LOG_CODES)
D_LOG_CODES_DECLARE(db_vendor, D_DB_VENDOR_LOG_CODES)

// 1.2    Registering
//------------------------------------------------------------------------------
/**
 * @brief Registers db's two tables with the log, as d_log_module_add does:
 *        once, before settings are read and threads start.
 *
 * @return 0 when both are registered, or already were; -1 when the log
 *         refuses either.
 */
int d_db_log_add(void);


//==============================================================================
// 2.  RECORDS
//==============================================================================

// 2.1    A vendor's message
//------------------------------------------------------------------------------
/**
 * @brief The vendor's message as a record may carry it: itself where the
 *        build lets messages in (D_CFG_DB_LOG_VENDOR_MESSAGE) and the run's
 *        setting db.log.vendor_message, the knob by default, is true; NULL
 *        where either keeps it out, so that a caller adds the fact only for
 *        a message it is given back.
 *
 * @param[in] _message  the vendor's message; may be NULL.
 * @return `_message`, or NULL.
 */
const char* d_db_log_vendor_message(
    const char* _message
);

// 2.2    A vendor's status code
//------------------------------------------------------------------------------
// D_DB_LOG_STATUS_CODE_SIZE
//   constant: room for any status code d_db_log_status_code spells, and its
// NUL: a SQLSTATE, '/', a 32-bit code's digits and sign.
#define D_DB_LOG_STATUS_CODE_SIZE 24u

/**
 * @brief The status code of a vendor's failure as OpenTelemetry's
 *        conventions name it for the product, the fact status_code: the
 *        SQLSTATE for "postgresql"; the vendor's own code, in decimal, for
 *        "mysql", "mariadb", "sqlite" and "mongodb"; for any other product,
 *        the most specific it has, "SQLSTATE/code" where it has both.
 *
 * @param[in]  _system    the product as OpenTelemetry names it, the fact
 *                        system; may be NULL, any other product.
 * @param[in]  _code      the vendor's own code: its error number, result
 *                        code or error code.
 * @param[in]  _sqlstate  the failure's SQLSTATE, five characters; NULL, or
 *                        any other length, where it has none.
 * @param[out] _text      room for the code and its NUL; may be NULL when
 *                        _size is 0.
 * @param[in]  _size      the room; D_DB_LOG_STATUS_CODE_SIZE is enough.
 * @return the code's length, with the code and a NUL written; 0, with an
 *         empty text where there is room for it, for PostgreSQL without its
 *         SQLSTATE, or room too small.
 */
size_t d_db_log_status_code(
    const char* _system,
    int32_t     _code,
    const char* _sqlstate,
    char*       _text,
    size_t      _size
);


//==============================================================================
// 3.  SETTINGS
//==============================================================================
//   db's settings for a run, as text the preprocessor holds, for db's own
// djin "db" (option_env's decision 96): option_env.h's
// D_OPTION_ENV_DJIN_DECLARE and D_OPTION_ENV_DJIN_DEFINE make the djin from
// the two tables, the first in this header (3.3) and the second in db_log.c,
// and d_db_register registers it (3.4).

// 3.1
// D_DB_SETTINGS
//   table: the settings, rows X(m, id, row): `row` one of option_env.h's
// rows (its 1.2 and 1.3), named as the setting is within its scope, and `id`
// that name as an identifier. vendor_message is read in the scope log, so
// its full name is db.log.vendor_message; the knob is its default and its
// ceiling (D_OPTION_ENV_BOOL_CAP_KNOB), and the knob decides first
// (d_db_log_vendor_message).
#define D_DB_SETTINGS(X, m)                                                    \
    X(m, vendor_message,                                                       \
      D_OPTION_ENV_BOOL_CAP_KNOB("vendor_message",                             \
                                 D_CFG_DB_LOG_VENDOR_MESSAGE,                  \
                                 "a vendor's message in db's records, where " \
                                 "the build lets it in"))

// 3.2
// D_DB_SETTINGS_SCOPES
//   table: the djin's scopes, rows X(m, scope), each an identifier: log,
// where the log's settings of db's are read.
#define D_DB_SETTINGS_SCOPES(X, m)                                             \
    X(m, log)

// 3.3    The djin
//------------------------------------------------------------------------------
// d_db_setting_vendor_message and d_db_settings, the settings' places and
// count; d_db_scope_log and d_db_scopes, the scopes'; and d_db_djin, the
// djin's frame, named "db", which a reader passes to d_option_env_bool with
// D_OPTION_ENV_DJIN_SCOPE(db, log) and D_OPTION_ENV_DJIN_VAR(db,
// vendor_message). A suite checks its rows with d_option_env_verify.
D_OPTION_ENV_DJIN_DECLARE(db,
                          D_DB_SETTINGS,
                          D_DB_SETTINGS_SCOPES);

// 3.4    Registering the djin
//------------------------------------------------------------------------------
/**
 * @brief Registers db's djin, so the registry's settings reach it: once,
 *        before settings are read and threads start, as d_log_register
 *        registers the log's.
 *
 * @param[in,out] _registry  the registry; null for the program's.
 * @return as d_option_env_registry_add: KEY_DUPLICATE where a djin named
 *         "db" is already listed, db's among them.
 */
struct dj_option_result d_db_register(
    struct dj_option_env_registry* _registry
);

D_EXTERN_C_END


#endif  // DJINTERP_C_DB_LOG_H
