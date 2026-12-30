/*******************************************************************************
* djinterp [db]                                                       sqlite.cpp
*
* Definitions for sqlite.hpp: DSqliteConnection's hooks and members, and the
* SQLite layer's failures, over the layer's face.
*   Every operation is one call of the face, whose result decides: SQLITE_OK
* succeeds, anything else is a failure, described by DSqliteLayer::fail, with
* the result as its code and SQLite's own message for the connection where
* SQLite gave one. Opening opens into a face of its own and applies the
* configuration's settings there, so that a connection is either open with
* every setting applied or not open at all.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/db/cpp/sqlite/sqlite.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/cpp/sqlite/sqlite.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <cstring>      // std::strcmp
#include <memory>       // std::unique_ptr
#include <string>       // std::string, std::to_string
#include <string_view>  // std::string_view
#include <utility>      // std::pair, std::move
#include <vector>       // std::vector
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/sqlite/sqlite.h"  // d_sqlite_*, D_SQLITE_*
#include "../../../../../../inc/djinterp/modules/db/cpp/database_statement.hpp"  // DPreparedStatement
#include "../../../../../../inc/djinterp/modules/db/cpp/db_failure.hpp"  // DFailure, DResult, DFailureKind
// re_std
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_DB
NS_SQLITE


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

namespace
{

// SQLITE_MISUSE_CODE
//   constant: SQLite's SQLITE_MISUSE, which the layer also returns for its
// own refusals, so that the connection's message may not be about it;
// sqlite3.h, which names it, is not included here.
const int SQLITE_MISUSE_CODE = 21;

// JOURNAL_MODE_NAMES
//   constant: the journal modes' names, as SQLite writes them, in the order
// of enum dj_sqlite_journal_mode.
const char* const JOURNAL_MODE_NAMES[] = { "delete", "truncate", "persist",
                                           "memory", "wal",      "off" };

/**
 * @brief Finds a journal mode by its name, in any ASCII case.
 *
 * @param[in]  _name  the name.
 * @param[out] _mode  receives the mode; written only when found.
 * @return `true` when the name is one of the six.
 */
bool
journal_mode_from_name(
    const std::string&           _name,
    enum dj_sqlite_journal_mode& _mode
) noexcept
{
    std::string folded(_name);

    // ASCII folding, whatever the C locale says
    for (char& c : folded)
    {
        if ( (c >= 'A') &&
             (c <= 'Z') )
        {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }

    // each name in its enumerator's place
    for (int i = 0; i < 6; ++i)
    {
        if (folded == JOURNAL_MODE_NAMES[i])
        {
            _mode = static_cast<enum dj_sqlite_journal_mode>(i);

            return true;
        }
    }

    return false;
}

/**
 * @brief Compares a name with another, ignoring ASCII case, as SQLite
 *        compares the names of databases.
 *
 * @param[in] _name   the name.
 * @param[in] _other  the other, in lower case.
 * @return `true` when they differ only in ASCII case.
 */
bool
equals_ignoring_case(
    const std::string& _name,
    const char*        _other
) noexcept
{
    std::size_t i = 0u;

    // each character, folded
    for (; i < _name.size(); ++i)
    {
        const char c = ( (_name[i] >= 'A') &&
                         (_name[i] <= 'Z') )
                           ? static_cast<char>(_name[i] - 'A' + 'a')
                           : _name[i];

        if ( (_other[i] == '\0') ||
             (c != _other[i]) )
        {
            return false;
        }
    }

    return (_other[i] == '\0');
}

/**
 * @brief The layer's transaction mode for a configured one.
 *
 * @param[in] _mode  the configured mode.
 * @return the layer's mode.
 */
enum dj_sqlite_transaction_mode
layer_transaction_mode(
    DSqliteTransactionMode _mode
) noexcept
{
    // the three SQLite has
    switch (_mode)
    {
        case DSqliteTransactionMode::immediate:
            return D_SQLITE_TRANSACTION_IMMEDIATE;

        case DSqliteTransactionMode::exclusive:
            return D_SQLITE_TRANSACTION_EXCLUSIVE;

        case DSqliteTransactionMode::deferred:
        default:
            return D_SQLITE_TRANSACTION_DEFERRED;
    }
}

/**
 * @brief The failure of a call on a face not yet the connection's.
 *
 * @param[in] _db         the face the call ran on.
 * @param[in] _result     the call's result.
 * @param[in] _operation  the operation's name.
 * @return nothing for SQLITE_OK; otherwise a connection failure with the
 *         result.
 */
DResult<void>
check_opening(
    const face::DSqlite& _db,
    int                  _result,
    const char*          _operation
)
{
    // only a failure is one
    if (_result != 0)
    {
        return internal::fail(DSqliteLayer::fail(_db.handle(),
                                                 DFailureKind::connection,
                                                 _operation,
                                                 _result));
    }

    return DResult<void>();
}

/**
 * @brief Refuses what a connection's configuration may not ask of SQLite:
 *        a NUL in its VFS or a PRAGMA, and a custom option, which SQLite
 *        has nothing to give to; a URI's scheme is none.
 *
 * @param[in] _config  the connection's configuration.
 * @param[in] _sqlite  SQLite's.
 * @return nothing; a connection failure naming what it refuses:
 *         D_DB_INVALID_ARGUMENT for a NUL, D_DB_UNSUPPORTED for a custom
 *         option.
 */
DResult<void>
refuse_open_settings(
    const DConnectionConfig&    _config,
    const DSqliteConnectConfig& _sqlite
)
{
    DResult<void> clean = internal::refuse_nul_setting(_sqlite.m_vfs_name,
                                                       "SQLite open",
                                                       "vfs_name");

    // each PRAGMA the configuration names, by name and value
    for (const std::pair<const std::string, std::string>& pragma :
         _sqlite.m_pragmas)
    {
        if (!clean)
        {
            break;
        }

        clean = internal::refuse_nul_setting(pragma.first,
                                             "SQLite open",
                                             "a PRAGMA's name");

        if (clean)
        {
            clean = internal::refuse_nul_setting(pragma.second,
                                                 "SQLite open",
                                                 pragma.first.c_str());
        }
    }

    if (!clean)
    {
        return clean;
    }

    // settings SQLite has nothing to give to; a URI's scheme is none
    for (const std::pair<const std::string, std::string>& option :
         _config.m_custom_options)
    {
        if (option.first != "scheme")
        {
            return internal::fail(DFailureKind::connection,
                                  D_DB_UNSUPPORTED,
                                  "SQLite open: the custom option '" +
                                      option.first + "' is not supported; a "
                                      "PRAGMA goes in "
                                      "DSqliteConnectConfig::m_pragmas");
        }
    }

    return DResult<void>();
}

/**
 * @brief Gives a database opened its settings, before the connection takes
 *        it: the busy timeout, foreign keys, the journal, the cache and page
 *        sizes where they are not SQLite's defaults, then every other PRAGMA
 *        the configuration names, in order.
 *
 * @param[in,out] _opened  the database opened.
 * @param[in]     _sqlite  SQLite's configuration.
 * @return nothing; a connection failure, from the first setting that fails,
 *         which closes the database opened.
 */
DResult<void>
apply_open_settings(
    face::DSqlite&              _opened,
    const DSqliteConnectConfig& _sqlite
)
{
    DResult<void> done =
        check_opening(_opened,
                      _opened.set_busy_timeout(_sqlite.m_busy_timeout_ms),
                      "set_busy_timeout");

    if (done)
    {
        done = check_opening(
                   _opened,
                   _opened.set_foreign_keys(_sqlite.m_enable_foreign_keys),
                   "set_foreign_keys");
    }

    // the journal, where it is not SQLite's default
    if ( (done) &&
         ( (_sqlite.m_enable_wal) ||
           (_sqlite.m_journal_mode != DSqliteJournalMode::mode_delete) ) )
    {
        const enum dj_sqlite_journal_mode mode =
            (_sqlite.m_enable_wal)
                ? D_SQLITE_JOURNAL_WAL
                : static_cast<enum dj_sqlite_journal_mode>(
                      _sqlite.m_journal_mode);

        done = check_opening(_opened,
                             _opened.set_journal_mode(face::DStringArg(),
                                                      mode),
                             "set_journal_mode");
    }

    // the cache and page sizes, where they are not SQLite's defaults
    if ( (done) &&
         (_sqlite.m_cache_size != -2000) )
    {
        done = check_opening(
                   _opened,
                   _opened.set_pragma(face::DStringArg(),
                                      "cache_size",
                                      std::to_string(_sqlite.m_cache_size)),
                   "cache_size");
    }

    if ( (done) &&
         (_sqlite.m_page_size != 4096) )
    {
        done = check_opening(
                   _opened,
                   _opened.set_pragma(face::DStringArg(),
                                      "page_size",
                                      std::to_string(_sqlite.m_page_size)),
                   "page_size");
    }

    // every other PRAGMA the configuration names, in order
    for (const std::pair<const std::string, std::string>& pragma :
         _sqlite.m_pragmas)
    {
        if (!done)
        {
            break;
        }

        done = check_opening(_opened,
                             _opened.set_pragma(face::DStringArg(),
                                                pragma.first,
                                                pragma.second),
                             "set_pragma");
    }

    return done;
}

}  // namespace


//==============================================================================
// 8.  SQLITE CONNECTION
//==============================================================================

/*
DSqliteLayer::fail
  SQLite's message for the connection is about the latest call only when that
call failed in SQLite itself: a negative result is the layer's own, and
SQLITE_MISUSE may be, so for those - and when there is no connection, or no
message - the result's own description stands in.
*/
DFailure
DSqliteLayer::fail(
    handle_type  _db,
    DFailureKind _kind,
    const char*  _operation,
    int          _result
)
{
    const char* said = nullptr;

    // the connection's words, where they are about this failure
    if ( (_result > 0)                    &&
         (_result != SQLITE_MISUSE_CODE)  &&
         (_db) )
    {
        said = d_sqlite_error_message(_db);
    }

    // otherwise the result's
    if ( (!said)            ||
         (said[0] == '\0')  ||
         (std::strcmp(said,
                      "not an error") == 0) )
    {
        said = d_sqlite_result_message(_result);
    }

    return DFailure{ _kind,
                     _result,
                     std::string("SQLite ") + _operation + ": " +
                         ((said) ? said
                                 : "unknown error") +
                         " (" + std::to_string(_result) + ")" };
}

NS_END  // sqlite

template class DPreparedStatement<sqlite::DSqliteLayer>;
template class DStreamingResultSet<sqlite::DSqliteLayer>;

NS_SQLITE

/*
DSqliteConnection::DSqliteConnection
  A configuration of defaults, and no connection yet.
*/
DSqliteConnection::DSqliteConnection()
    : base_type(),
      m_sqlite_config(),
      m_db(),
      m_main_deserialized(false)
{}

/*
DSqliteConnection::DSqliteConnection
  The SQLite configuration's path is the generic one's database, and the rest
its defaults.
*/
DSqliteConnection::DSqliteConnection(
    const DConnectionConfig& _config
)
    : base_type(_config),
      m_sqlite_config(_config.m_database),
      m_db(),
      m_main_deserialized(false)
{}

/*
DSqliteConnection::DSqliteConnection
  The generic configuration's database is the SQLite one's path.
*/
DSqliteConnection::DSqliteConnection(
    const DSqliteConnectConfig& _config
)
    : base_type(),
      m_sqlite_config(_config),
      m_db(),
      m_main_deserialized(false)
{
    this->m_config.m_database = _config.m_file_path;
}

/*
DSqliteConnection::DSqliteConnection
  The path is the configuration's, in both of its places.
*/
DSqliteConnection::DSqliteConnection(
    const std::string& _file_path
)
    : base_type(),
      m_sqlite_config(_file_path),
      m_db(),
      m_main_deserialized(false)
{
    this->m_config.m_database = _file_path;
}

/*
DSqliteConnection::~DSqliteConnection
  The statements go first, while the connection they belong to is open; the
face then closes the connection as it goes.
*/
DSqliteConnection::
~DSqliteConnection()
{
    this->close_session_noexcept();
}

/*
DSqliteConnection::open
  An open connection closes first: connect() alone would keep it, and the
new path would wait for the next reconnection.
*/
DResult<void>
DSqliteConnection::open(
    const std::string& _file_path
)
{
    this->disconnect();

    m_sqlite_config.m_file_path = _file_path;
    this->m_config.m_database   = _file_path;

    return this->connect();
}

/*
DSqliteConnection::open
  The flags are kept, for this open and the next, and the path goes to the
overload that takes it alone.
*/
DResult<void>
DSqliteConnection::open(
    const std::string& _file_path,
    DSqliteOpenFlag    _flags
)
{
    m_sqlite_config.m_open_flags = _flags;

    return open(_file_path);
}

/*
DSqliteConnection::close
  The base's disconnect, which closes the face through disconnect_impl.
*/
void
DSqliteConnection::close() noexcept
{
    this->disconnect();

    return;
}

/*
DSqliteConnection::set_journal_mode
  The face's set_journal_mode, under run_guarded; a failure of it is a query
failure.
*/
DResult<void>
DSqliteConnection::set_journal_mode(
    const std::string& _mode
)
{
    enum dj_sqlite_journal_mode mode = D_SQLITE_JOURNAL_DELETE;

    // one of SQLite's six, or nothing to run
    if (!journal_mode_from_name(_mode,
                                mode))
    {
        return internal::fail(DFailureKind::query,
                              D_DB_INVALID_ARGUMENT,
                              "SQLite set_journal_mode: '" + _mode +
                                  "' is not a journal mode");
    }

    DResult<void> set = this->run_guarded(
        [this, mode]() -> DResult<void>
        {
            return m_check(m_db.set_journal_mode(face::DStringArg(),
                                                 mode),
                           DFailureKind::query,
                           "set_journal_mode");
        });

    // the mode, as the database now keeps it
    if (set)
    {
        m_sqlite_config.m_journal_mode = static_cast<DSqliteJournalMode>(mode);
    }

    return set;
}

/*
DSqliteConnection::get_journal_mode
  The face's get_journal_mode, under ask_guarded; a failure of it is a query
failure.
*/
DResult<std::string>
DSqliteConnection::get_journal_mode() const
{
    return this->ask_guarded(
        [this]() -> DResult<std::string>
        {
            enum dj_sqlite_journal_mode mode = D_SQLITE_JOURNAL_DELETE;
            DResult<void>               read =
                m_check(m_db.get_journal_mode(face::DStringArg(),
                                              mode),
                        DFailureKind::query,
                        "get_journal_mode");

            // the mode's name, once SQLite said
            if (!read)
            {
                return internal::fail(std::move(read.error()));
            }

            return std::string(JOURNAL_MODE_NAMES[static_cast<int>(mode)]);
        });
}

/*
DSqliteConnection::checkpoint
  The face's checkpoint, under run_guarded; a failure of it is a query
failure.
*/
DResult<void>
DSqliteConnection::checkpoint(
    int _mode
)
{
    // passive, full, restart or truncate
    if ( (_mode < 0) ||
         (_mode > 3) )
    {
        return internal::fail(DFailureKind::query,
                              D_DB_INVALID_ARGUMENT,
                              "SQLite checkpoint: " + std::to_string(_mode) +
                                  " is not a checkpoint mode");
    }

    return this->run_guarded(
               [this, _mode]() -> DResult<void>
               {
                   return m_check(m_db.checkpoint(
                       face::DStringArg(),
                       static_cast<enum dj_sqlite_checkpoint_mode>(_mode)),
                                  DFailureKind::query,
                                  "checkpoint");
               });
}

/*
DSqliteConnection::enable_wal
  set_journal_mode, with WAL.
*/
DResult<void>
DSqliteConnection::enable_wal()
{
    return set_journal_mode("WAL");
}

/*
DSqliteConnection::set_pragma
  The face's set_pragma, under run_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<void>
DSqliteConnection::set_pragma(
    const std::string& _pragma,
    const std::string& _value
)
{
    return this->run_guarded(
               [this, &_pragma, &_value]() -> DResult<void>
               {
                   DResult<void> clean = internal::refuse_nul(_pragma,
                                                              "set_pragma",
                                                              "the PRAGMA");

                   // a name and a value the layer reads whole
                   if (clean)
                   {
                       clean = internal::refuse_nul(_value,
                                                    "set_pragma",
                                                    "the value");
                   }

                   if (!clean)
                   {
                       return clean;
                   }

                   return m_check(m_db.set_pragma(face::DStringArg(),
                                                  _pragma,
                                                  _value),
                                  DFailureKind::query,
                                  "set_pragma");
               });
}

/*
DSqliteConnection::get_pragma
  The face's get_pragma, under ask_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<std::string>
DSqliteConnection::get_pragma(
    const std::string& _pragma
) const
{
    return this->ask_guarded(
               [this, &_pragma]() -> DResult<std::string>
               {
                   std::string   setting;
                   DResult<void> read = internal::refuse_nul(_pragma,
                                                             "get_pragma",
                                                             "the PRAGMA");

                   // a name the layer reads whole, then the value
                   if (read)
                   {
                       read = m_check(m_db.get_pragma(face::DStringArg(),
                                                      _pragma,
                                                      setting),
                                      DFailureKind::query,
                                      "get_pragma");
                   }

                   if (!read)
                   {
                       return internal::fail(std::move(read.error()));
                   }

                   return setting;
               });
}

/*
DSqliteConnection::set_foreign_keys
  The face's set_foreign_keys, under run_guarded; a failure of it is a query
failure.
*/
DResult<void>
DSqliteConnection::set_foreign_keys(
    bool _enabled
)
{
    DResult<void> set =
        this->run_guarded([this, _enabled]() -> DResult<void>
                          {
                              return m_check(m_db.set_foreign_keys(_enabled),
                                             DFailureKind::query,
                                             "set_foreign_keys");
                          });

    // the setting, as the connection now has it
    if (set)
    {
        m_sqlite_config.m_enable_foreign_keys = _enabled;
    }

    return set;
}

/*
DSqliteConnection::set_busy_timeout
  The face's set_busy_timeout, under run_guarded; a failure of it is a query
failure.
*/
DResult<void>
DSqliteConnection::set_busy_timeout(
    int _timeout_ms
)
{
    DResult<void> set =
        this->run_guarded([this, _timeout_ms]() -> DResult<void>
                          {
                              return m_check(m_db.set_busy_timeout(_timeout_ms),
                                             DFailureKind::query,
                                             "set_busy_timeout");
                          });

    // the wait, as the connection now has it
    if (set)
    {
        m_sqlite_config.m_busy_timeout_ms = _timeout_ms;
    }

    return set;
}

/*
DSqliteConnection::attach_database
  The face's attach_database, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<void>
DSqliteConnection::attach_database(
    const std::string& _file_path,
    const std::string& _name
)
{
    return this->run_guarded(
               [this, &_file_path, &_name]() -> DResult<void>
               {
                   DResult<void> clean = internal::refuse_nul(_file_path,
                                                              "attach_database",
                                                              "the path");

                   // a path and a name the layer reads whole
                   if (clean)
                   {
                       clean = internal::refuse_nul(_name,
                                                    "attach_database",
                                                    "the name");
                   }

                   if (!clean)
                   {
                       return clean;
                   }

                   return m_check(m_db.attach_database(_file_path,
                                                       _name),
                                  DFailureKind::query,
                                  "attach_database");
               });
}

/*
DSqliteConnection::detach_database
  The face's detach_database, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<void>
DSqliteConnection::detach_database(
    const std::string& _name
)
{
    return this->run_guarded(
               [this, &_name]() -> DResult<void>
               {
                   DResult<void> clean = internal::refuse_nul(_name,
                                                              "detach_database",
                                                              "the name");

                   // a name the layer reads whole
                   if (!clean)
                   {
                       return clean;
                   }

                   return m_check(m_db.detach_database(_name),
                                  DFailureKind::query,
                                  "detach_database");
               });
}

/*
DSqliteConnection::has_table
  The face's has_table_s, under ask_guarded, once no text given holds a NUL,
which would end it short; a failure of it is a query failure.
*/
DResult<bool>
DSqliteConnection::has_table(
    const std::string& _table_name
) const
{
    return this->ask_guarded(
               [this, &_table_name]() -> DResult<bool>
               {
                   bool          exists = false;
                   DResult<void> asked  = internal::refuse_nul(_table_name,
                                                               "has_table",
                                                               "the name");

                   // a name the layer reads whole, then SQLite's answer
                   if (asked)
                   {
                       asked = m_check(m_db.has_table_s(face::DStringArg(),
                                                        _table_name,
                                                        exists),
                                       DFailureKind::query,
                                       "has_table");
                   }

                   if (!asked)
                   {
                       return internal::fail(std::move(asked.error()));
                   }

                   return exists;
               });
}

/*
DSqliteConnection::list_tables
  The face's list_tables, under ask_guarded; a failure of it is a query
failure.
*/
DResult<std::vector<std::string>>
DSqliteConnection::list_tables() const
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

                   // the names, once SQLite listed them
                   if (!listed)
                   {
                       return internal::fail(std::move(listed.error()));
                   }

                   return names;
               });
}

/*
DSqliteConnection::begin_deferred
  m_begin, deferred.
*/
DResult<void>
DSqliteConnection::begin_deferred()
{
    return m_begin(D_SQLITE_TRANSACTION_DEFERRED,
                   "begin_deferred");
}

/*
DSqliteConnection::begin_immediate
  m_begin, immediate.
*/
DResult<void>
DSqliteConnection::begin_immediate()
{
    return m_begin(D_SQLITE_TRANSACTION_IMMEDIATE,
                   "begin_immediate");
}

/*
DSqliteConnection::begin_exclusive
  m_begin, exclusive.
*/
DResult<void>
DSqliteConnection::begin_exclusive()
{
    return m_begin(D_SQLITE_TRANSACTION_EXCLUSIVE,
                   "begin_exclusive");
}

/*
DSqliteConnection::backup_to
  The face's backup_to_file, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<void>
DSqliteConnection::backup_to(
    const std::string& _dest_path
)
{
    return this->run_guarded(
               [this, &_dest_path]() -> DResult<void>
               {
                   DResult<void> clean = internal::refuse_nul(_dest_path,
                                                              "backup_to",
                                                              "the path");

                   // a path the layer reads whole
                   if (!clean)
                   {
                       return clean;
                   }

                   return m_check(m_db.backup_to_file(face::DStringArg(),
                                                      _dest_path),
                                  DFailureKind::query,
                                  "backup_to");
               });
}

/*
DSqliteConnection::backup_from
  The face's restore_from_file, under run_guarded, once no text given holds a
NUL, which would end it short; a failure of it is a query failure.
*/
DResult<void>
DSqliteConnection::backup_from(
    const std::string& _source_path
)
{
    return this->run_guarded(
               [this, &_source_path]() -> DResult<void>
               {
                   DResult<void> clean = internal::refuse_nul(_source_path,
                                                              "backup_from",
                                                              "the path");

                   // a path the layer reads whole
                   if (!clean)
                   {
                       return clean;
                   }

                   return m_check(m_db.restore_from_file(face::DStringArg(),
                                                         _source_path),
                                  DFailureKind::query,
                                  "backup_from");
               });
}

/*
DSqliteConnection::serialize
  Not const: an empty database is given its first page, by a transaction.
*/
DResult<std::vector<re_std::uint8_t>>
DSqliteConnection::serialize(
    const std::string& _schema
)
{
    return this->run_guarded(
        [this, &_schema]() -> DResult<std::vector<re_std::uint8_t>>
        {
            void*         bytes = nullptr;
            std::size_t   size  = 0u;
            DResult<void> read  = internal::refuse_nul(_schema,
                                                       "serialize",
                                                       "the database's name");

            // a name the layer reads whole, then the bytes
            if (read)
            {
                read = m_check(m_db.serialize(_schema,
                                              bytes,
                                              size),
                               DFailureKind::query,
                               "serialize");
            }

            if (!read)
            {
                return internal::fail(std::move(read.error()));
            }

            // the layer's copy, released once it is the vector's
            const std::unique_ptr<void, void (*)(void*)> held(bytes,
                                                              &d_db_free);
            const re_std::uint8_t* const first =
                static_cast<const re_std::uint8_t*>(bytes);

            return std::vector<re_std::uint8_t>(first,
                                                first + size);
        });
}

/*
DSqliteConnection::deserialize
  "main" by any ASCII case is the connection's own database, whose bytes then
stand in for the file until the next open, as is_in_memory reports.
*/
DResult<void>
DSqliteConnection::deserialize(
    const std::vector<re_std::uint8_t>& _data,
    const std::string&                  _schema,
    bool                                _read_only
)
{
    return this->run_guarded(
        [this, &_data, &_schema, _read_only]() -> DResult<void>
        {
            DResult<void> done = internal::refuse_nul(_schema,
                                                      "deserialize",
                                                      "the database's name");

            // a name the layer reads whole, then the bytes
            if (done)
            {
                done = m_check(m_db.deserialize(_schema,
                                                _data.data(),
                                                _data.size(),
                                                _read_only),
                               DFailureKind::query,
                               "deserialize");
            }

            // the connection's own database, now bytes
            if ( (done) &&
                 (equals_ignoring_case(_schema,
                                       "main")) )
            {
                m_main_deserialized = true;
            }

            return done;
        });
}

/*
DSqliteConnection::load_extension
  The layer's message is SQLite's description of the failure, which the
connection's own message (sqlite3_errmsg) is not, and so is the failure's.
*/
DResult<void>
DSqliteConnection::load_extension(
    const std::string& _path,
    const std::string& _entry_point
)
{
    return this->run_guarded(
               [this, &_path, &_entry_point]() -> DResult<void>
               {
                   std::string   said;
                   DResult<void> clean = internal::refuse_nul(_path,
                                                              "load_extension",
                                                              "the path");

                   // a path and an entry point the layer reads whole
                   if (clean)
                   {
                       clean = internal::refuse_nul(_entry_point,
                                                    "load_extension",
                                                    "the entry point");
                   }

                   if (!clean)
                   {
                       return clean;
                   }

                   const int result = m_db.load_extension(
                       _path,
                       (_entry_point.empty()) ? face::DStringArg()
                                              : face::DStringArg(_entry_point),
                       said);

                   // SQLite's words, where it gave any
                   if ( (result != 0) &&
                        (!said.empty()) )
                   {
                       return internal::fail(DFailureKind::query,
                                             result,
                                             "SQLite load_extension: " + said +
                                                 " (" + std::to_string(result) +
                                                 ")");
                   }

                   return m_check(result,
                                  DFailureKind::query,
                                  "load_extension");
               });
}

/*
DSqliteConnection::enable_load_extension
  The face's enable_load_extension, under run_guarded; a failure of it is a
query failure.
*/
DResult<void>
DSqliteConnection::enable_load_extension(
    bool _enabled
)
{
    return this->run_guarded(
               [this, _enabled]() -> DResult<void>
               {
                   return m_check(m_db.enable_load_extension(_enabled),
                                  DFailureKind::query,
                                  "enable_load_extension");
               });
}

/*
DSqliteConnection::get_sqlite_config
  The file is the generic configuration's `database`, which connect(config)
and open change; the copy kept in the settings is only what was set.
*/
DSqliteConnectConfig
DSqliteConnection::get_sqlite_config() const
{
    DSqliteConnectConfig config = m_sqlite_config;

    config.m_file_path = this->m_config.m_database;

    return config;
}

/*
DSqliteConnection::set_sqlite_config
  Kept for the next connection made; the one that is open does not change.
*/
void
DSqliteConnection::set_sqlite_config(
    const DSqliteConnectConfig& _config
)
{
    m_sqlite_config           = _config;
    this->m_config.m_database = _config.m_file_path;

    return;
}

/*
DSqliteConnection::is_in_memory
  By the bytes in the file's place, by the name, by the flag, or by a URI that
says so.
*/
bool
DSqliteConnection::is_in_memory() const noexcept
{
    const std::string_view path  = this->m_config.m_database;
    const int              flags =
        static_cast<int>(m_sqlite_config.m_open_flags);

    // the name, or the flag, or bytes in the file's place
    if ( (m_main_deserialized)  ||
         (path == ":memory:")   ||
         ((flags & static_cast<int>(DSqliteOpenFlag::memory)) != 0) )
    {
        return true;
    }

    // a URI, read as one only with the flag
    if ( ((flags & static_cast<int>(DSqliteOpenFlag::uri)) == 0) ||
         (path.substr(0u,
                      5u) != "file:") )
    {
        return false;
    }

    const std::string_view::size_type query = path.find('?');

    // its path names memory
    if (path.substr(5u,
                    query - 5u) == ":memory:")
    {
        return true;
    }

    // or one of its parameters, separated by '&', is mode=memory
    for (std::string_view::size_type at = query;
         at != std::string_view::npos;
         at = path.find('&',
                        at + 1u))
    {
        const std::string_view::size_type end = path.find('&',
                                                          at + 1u);

        if (path.substr(at + 1u,
                        end - at - 1u) == "mode=memory")
        {
            return true;
        }
    }

    return false;
}

/*
DSqliteConnection::get_face
  The face itself, for what it can do and this class does not.
*/
face::DSqlite&
DSqliteConnection::get_face() noexcept
{
    return m_db;
}

/*
DSqliteConnection::get_face
  The face itself, for what it can do and this class does not.
*/
const face::DSqlite&
DSqliteConnection::get_face() const noexcept
{
    return m_db;
}

/*
DSqliteConnection::connect_impl
  The file opens into a face of its own, the settings are applied there, and
only then does the connection take it: a setting that fails leaves the old
state, and the face that failed closes as it goes. The configuration's
`database` names the file, whichever way it was set; the settings SQLite's
own defaults already give are not run again.
*/
DResult<void>
DSqliteConnection::connect_impl()
{
    const std::string path   = this->m_config.m_database;
    unsigned          flags  =
        static_cast<unsigned>(static_cast<int>(m_sqlite_config.m_open_flags));
    face::DSqlite      opened;

    DResult<void> done = refuse_open_settings(this->m_config,
                                              m_sqlite_config);

    // settings SQLite reads whole, and has something to give to
    if (!done)
    {
        return done;
    }

    // a cache shared with the process's other connections, when asked for
    if (m_sqlite_config.m_enable_shared_cache)
    {
        flags |= D_SQLITE_OPEN_SHAREDCACHE;
    }

    const int result =
        opened.open_with(path,
                         flags,
                         (m_sqlite_config.m_vfs_name.empty())
                             ? face::DStringArg()
                             : face::DStringArg(m_sqlite_config.m_vfs_name));

    // a file that does not open names itself in the message
    if (result != 0)
    {
        const std::string operation = "open '" + path + "'";

        return internal::fail(DSqliteLayer::fail(nullptr,
                                                 DFailureKind::connection,
                                                 operation.c_str(),
                                                 result));
    }

    done = apply_open_settings(opened,
                               m_sqlite_config);

    // a setting refused: the face that failed closes as it goes
    if (!done)
    {
        return done;
    }

    m_db.swap(opened);
    m_sqlite_config.m_file_path = path;
    m_main_deserialized       = false;

    return DResult<void>();
}

/*
DSqliteConnection::disconnect_impl
  The face's close, whose status no caller could use here.
*/
void
DSqliteConnection::disconnect_impl() noexcept
{
    (void)m_db.close();

    return;
}

/*
DSqliteConnection::is_connected_impl
  The face's is_open.
*/
bool
DSqliteConnection::is_connected_impl() const noexcept
{
    return m_db.is_open();
}

/*
DSqliteConnection::ping_impl
  The face's is_open.
*/
bool
DSqliteConnection::ping_impl() const noexcept
{
    return m_db.is_open();
}

/*
DSqliteConnection::execute_query_impl
  The rows, once the query ran.
*/
DResult<face::DRows>
DSqliteConnection::execute_query_impl(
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
DSqliteConnection::execute_update_impl
  What the statement changed, once it ran.
*/
DResult<re_std::int64_t>
DSqliteConnection::execute_update_impl(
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
DSqliteConnection::prepare_impl
  The statement, once SQLite prepared it.
*/
DResult<face::DSqliteStatement>
DSqliteConnection::prepare_impl(
    const std::string& _query
)
{
    face::DSqliteStatement prepared;
    DResult<void>          done = m_check(m_db.prepare(prepared,
                                                       _query),
                                          DFailureKind::query,
                                          "prepare");

    // the statement, once SQLite prepared it
    if (!done)
    {
        return internal::fail(std::move(done.error()));
    }

    return prepared;
}

/*
DSqliteConnection::get_server_version_impl
  SQLite is its own server, so its version is the library's.
*/
std::string
DSqliteConnection::get_server_version_impl() const
{
    const char* const version = face::DSqlite::library_version();

    return (version) ? version
                     : "";
}

/*
DSqliteConnection::get_last_insert_id_impl
  The face's last_insert_id.
*/
re_std::int64_t
DSqliteConnection::get_last_insert_id_impl() const noexcept
{
    return m_db.last_insert_id();
}

/*
DSqliteConnection::begin_transaction_impl
  The face's begin_transaction; a failure of it is a transaction failure.
*/
DResult<void>
DSqliteConnection::begin_transaction_impl()
{
    return m_check(m_db.begin_transaction(
        layer_transaction_mode(m_sqlite_config.m_default_transaction_mode)),
                   DFailureKind::transaction,
                   "begin_transaction");
}

/*
DSqliteConnection::begin_transaction_impl
  SQLite runs every transaction serializable, which every level asked for is
satisfied by, so the level changes nothing; read_uncommitted, which SQLite
has only for a shared cache, is set_isolation_level's, for the session.
*/
DResult<void>
DSqliteConnection::begin_transaction_impl(
    DIsolationLevel _isolation
)
{
    static_cast<void>(_isolation);

    return begin_transaction_impl();
}

/*
DSqliteConnection::commit_impl
  The face's commit; a failure of it is a transaction failure.
*/
DResult<void>
DSqliteConnection::commit_impl()
{
    return m_check(m_db.commit(),
                   DFailureKind::transaction,
                   "commit");
}

/*
DSqliteConnection::rollback_impl
  The face's rollback; a failure of it is a transaction failure.
*/
DResult<void>
DSqliteConnection::rollback_impl()
{
    return m_check(m_db.rollback(),
                   DFailureKind::transaction,
                   "rollback");
}

/*
DSqliteConnection::in_transaction_impl
  The face's in_transaction.
*/
bool
DSqliteConnection::in_transaction_impl() const noexcept
{
    return m_db.in_transaction();
}

/*
DSqliteConnection::get_isolation_level_impl
  The level is the read_uncommitted PRAGMA's: SQLite has no other than it and
serializable.
*/
DResult<DIsolationLevel>
DSqliteConnection::get_isolation_level_impl() const
{
    std::string   setting;
    DResult<void> read = m_check(m_db.get_pragma(face::DStringArg(),
                                                 "read_uncommitted",
                                                 setting),
                                 DFailureKind::transaction,
                                 "get_isolation_level");

    // the level, once SQLite said
    if (!read)
    {
        return internal::fail(std::move(read.error()));
    }

    return (setting == "1") ? DIsolationLevel::read_uncommitted
                            : DIsolationLevel::serializable;
}

/*
DSqliteConnection::set_isolation_level_impl
  The face's set_pragma; a failure of it is a transaction failure.
*/
DResult<void>
DSqliteConnection::set_isolation_level_impl(
    DIsolationLevel _level
)
{
    return m_check(m_db.set_pragma(face::DStringArg(),
                                   "read_uncommitted",
                                   (_level == DIsolationLevel::read_uncommitted)
                                       ? "1"
                                       : "0"),
                   DFailureKind::transaction,
                   "set_isolation_level");
}

/*
DSqliteConnection::create_savepoint_impl
  The face's create_savepoint; a failure of it is a transaction failure.
*/
DResult<void>
DSqliteConnection::create_savepoint_impl(
    const std::string& _name
)
{
    return m_check(m_db.create_savepoint(_name),
                   DFailureKind::transaction,
                   "create_savepoint");
}

/*
DSqliteConnection::release_savepoint_impl
  The face's release_savepoint; a failure of it is a transaction failure.
*/
DResult<void>
DSqliteConnection::release_savepoint_impl(
    const std::string& _name
)
{
    return m_check(m_db.release_savepoint(_name),
                   DFailureKind::transaction,
                   "release_savepoint");
}

/*
DSqliteConnection::rollback_to_savepoint_impl
  The face's rollback_to_savepoint; a failure of it is a transaction failure.
*/
DResult<void>
DSqliteConnection::rollback_to_savepoint_impl(
    const std::string& _name
)
{
    return m_check(m_db.rollback_to_savepoint(_name),
                   DFailureKind::transaction,
                   "rollback_to_savepoint");
}

/*
DSqliteConnection::native_handle_impl
  The face's handle.
*/
struct ::sqlite3*
DSqliteConnection::native_handle_impl() const noexcept
{
    return m_db.handle();
}

/*
DSqliteConnection::m_begin
  The face's begin_transaction, under run_guarded; a failure of it is a
transaction failure.
*/
DResult<void>
DSqliteConnection::m_begin(
    enum dj_sqlite_transaction_mode _mode,
    const char*                     _operation
)
{
    DResult<void> begun =
        this->run_guarded([this, _mode, _operation]() -> DResult<void>
                          {
                              return m_check(m_db.begin_transaction(_mode),
                                             DFailureKind::transaction,
                                             _operation);
                          });

    // a transaction open, as the database now has one
    if (begun)
    {
        this->m_in_transaction = true;
    }

    return begun;
}

/*
DSqliteConnection::m_check
  Only a result that is not 0 is a failure; its words are the connection's, by
DSqliteLayer::fail.
*/
DResult<void>
DSqliteConnection::m_check(
    int          _result,
    DFailureKind _kind,
    const char*  _operation
) const
{
    // only a failure is one
    if (_result != 0)
    {
        return internal::fail(DSqliteLayer::fail(m_db.handle(),
                                                 _kind,
                                                 _operation,
                                                 _result));
    }

    return DResult<void>();
}

NS_END  // sqlite
NS_END  // db
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
