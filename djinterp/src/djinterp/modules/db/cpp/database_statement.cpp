/*******************************************************************************
* djinterp [db]                                           database_statement.cpp
*
* Definitions for database_statement.hpp: the session a connection shares
* with its statements, and DBufferedResultSet.
*   A result set reads values as db_common.h types them, and converts them
* with db_common.h's conversions, so that a value reads the same through
* core/db as through a face or the C layer; numbers it writes as text go
* through value_to_string (database.cpp), the same under every locale.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/db/cpp/database_statement.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/db/cpp/database_statement.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>    // std::size_t
#include <limits>     // std::numeric_limits
#include <optional>   // std::optional, std::nullopt
#include <stdexcept>  // std::out_of_range
#include <string>     // std::string, std::to_string
#include <utility>    // std::move
#include <vector>     // std::vector
// djinterp
#include "../../../../../inc/djinterp/modules/db/c/db_common.h"  // d_db_value_*,
                                                                 // dj_db_rows
#include "../../../../../inc/djinterp/modules/db/cpp/database.hpp"  // value_to_string
#include "../../../../../inc/djinterp/modules/db/cpp/db_failure.hpp"  // DFailure, DResult, the guard
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int32_t,
                                                              // int64_t,
                                                              // uint8_t


NS_DJINTERP
NS_DB


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

namespace
{

/**
 * @brief The field type for a column type the C layers give.
 *
 * @param[in] _type  the column's dj_db_type.
 * @return the field type, member for member; custom for D_DB_TYPE_NONE, a
 *         type the vendor gives none of, or one that maps to none.
 */
DFieldType
to_field_type(
    enum dj_db_type _type
) noexcept
{
    // the vocabulary the two share, member for member
    switch (_type)
    {
        case D_DB_TYPE_BOOLEAN:        return DFieldType::boolean;
        case D_DB_TYPE_INTEGER:        return DFieldType::integer;
        case D_DB_TYPE_BIG_INTEGER:    return DFieldType::big_integer;
        case D_DB_TYPE_FLOATING_POINT: return DFieldType::floating_point;
        case D_DB_TYPE_DECIMAL:        return DFieldType::decimal;
        case D_DB_TYPE_STRING:         return DFieldType::string;
        case D_DB_TYPE_BINARY:         return DFieldType::binary;
        case D_DB_TYPE_DATE:           return DFieldType::date;
        case D_DB_TYPE_TIME:           return DFieldType::time;
        case D_DB_TYPE_DATETIME:       return DFieldType::datetime;
        case D_DB_TYPE_TIMESTAMP:      return DFieldType::timestamp;
        case D_DB_TYPE_JSON:           return DFieldType::json;
        case D_DB_TYPE_XML:            return DFieldType::xml;
        case D_DB_TYPE_UUID:           return DFieldType::uuid;
        case D_DB_TYPE_NONE:
        default:
            return DFieldType::custom;
    }
}

/**
 * @brief The name of a value's storage type, for messages.
 *
 * @param[in] _value  the value.
 * @return "NULL", "an integer", "a real number", "text" or "bytes".
 */
const char*
storage_name(
    const struct dj_db_value& _value
) noexcept
{
    // db_common.h's five types
    switch (_value.type)
    {
        case D_DB_VALUE_INTEGER: return "an integer";
        case D_DB_VALUE_REAL:    return "a real number";
        case D_DB_VALUE_TEXT:    return "text";
        case D_DB_VALUE_BLOB:    return "bytes";
        case D_DB_VALUE_NULL:
        default:
            return "NULL";
    }
}

/**
 * @brief The failure for a value that does not convert.
 *
 * @param[in] _caller  the member that read it.
 * @param[in] _index   the column.
 * @param[in] _value   the value.
 * @param[in] _type    what it was read as.
 * @return a conversion failure, D_DB_MISMATCH, naming the column, what it
 *         holds and what it was read as.
 */
re_std::unexpected<DFailure>
refuse_conversion(
    const char*               _caller,
    std::size_t               _index,
    const struct dj_db_value& _value,
    const char*               _type
)
{
    return internal::fail(DFailureKind::conversion,
                          D_DB_MISMATCH,
                          std::string("DBufferedResultSet::") + _caller +
                              ": column " + std::to_string(_index) +
                              " holds " + storage_name(_value) +
                              ", which is not exactly " + _type);
}

}  // namespace


//==============================================================================
// 2.  SESSIONS
//==============================================================================

// 2.1    The session
//------------------------------------------------------------------------------
NS_INTERNAL

    // session::session
    //   Nothing enrolled, nothing changed, not lost, and held by no stream.
    session::session() noexcept
        : m_entries(),
          m_changes(0),
          m_lost(false),
          m_holder(nullptr),
          m_busy_code(0)
    {}

    // session::enroll
    //   Entries keep the order they came in, and are closed in it.
    void
    session::enroll(
        void*  _statement,
        closer _close
    )
    {
        m_entries.push_back(entry{ _statement, _close });

        return;
    }

    // session::withdraw
    //   The one entry for the statement, where it is still enrolled; one
    // already closed by the session has none.
    void
    session::withdraw(
        void* _statement
    ) noexcept
    {
        // the one entry for the statement, when it is still enrolled
        for (std::size_t i = 0u; i < m_entries.size(); ++i)
        {
            if (m_entries[i].m_statement == _statement)
            {
                m_entries.erase(m_entries.begin() +
                                static_cast<std::ptrdiff_t>(i));

                break;
            }
        }

        return;
    }

    /*
    session::close_all
      The list is taken first, so that the session is empty while the
    statements finalize, whatever a closer does.
    */
    void
    session::close_all() noexcept
    {
        std::vector<entry> closing;

        closing.swap(m_entries);
        m_holder = nullptr;

        // each statement finalizes itself
        for (const entry& closed : closing)
        {
            closed.m_close(closed.m_statement);
        }

        return;
    }

    // session::record
    //   The latest count stands in for the one before it.
    void
    session::record(
        re_std::int64_t _changes
    ) noexcept
    {
        m_changes = _changes;

        return;
    }

    // session::changes
    //   What the last record gave.
    re_std::int64_t
    session::changes() const noexcept
    {
        return m_changes;
    }

    // session::mark_lost
    //   A lost connection stays lost until a new one is made (renew).
    void
    session::mark_lost() noexcept
    {
        m_lost = true;

        return;
    }

    // session::lost
    //   Set once, by mark_lost, until renew.
    bool
    session::lost() const noexcept
    {
        return m_lost;
    }

    // session::renew
    //   A new connection starts with nothing changed, not lost, and held by no
    // stream; what is enrolled stays, for the caller to close.
    void
    session::renew() noexcept
    {
        m_changes = 0;
        m_lost    = false;
        m_holder  = nullptr;

        return;
    }

    // session::hold
    //   The stream, and the code that a call made meanwhile fails with.
    void
    session::hold(
        const void* _stream,
        int         _busy_code
    ) noexcept
    {
        m_holder    = _stream;
        m_busy_code = _busy_code;

        return;
    }

    // session::release
    //   Only the stream that holds the connection lets it go, so one that ends
    // late does not free it for another.
    void
    session::release(
        const void* _stream
    ) noexcept
    {
        // only the stream that holds the connection lets it go
        if (m_holder == _stream)
        {
            m_holder = nullptr;
        }

        return;
    }

    // session::holder
    //   Compared by address only: the stream itself is never read through it.
    const void*
    session::holder() const noexcept
    {
        return m_holder;
    }

    // session::busy_code
    //   What hold was given for the stream that holds the connection.
    int
    session::busy_code() const noexcept
    {
        return m_busy_code;
    }

NS_END  // internal


//==============================================================================
// 3.  RESULT SETS
//==============================================================================

// 3.1    Buffered result sets
//------------------------------------------------------------------------------
/*
DBufferedResultSet::DBufferedResultSet
  No rows, and the cursor before the first.
*/
DBufferedResultSet::DBufferedResultSet() noexcept
    : DResultSet<DBufferedResultSet>(),
      m_rows(),
      m_cursor(-1)
{}

/*
DBufferedResultSet::DBufferedResultSet
  The rows are taken, not copied, and the cursor stands before the first.
*/
DBufferedResultSet::DBufferedResultSet(
    face::DRows&& _rows
) noexcept
    : DResultSet<DBufferedResultSet>(),
      m_rows(std::move(_rows)),
      m_cursor(-1)
{}

/*
DBufferedResultSet::DBufferedResultSet
  The cursor moves with the rows, and the object moved from is left empty,
its cursor before the first row, as a new one is.
*/
DBufferedResultSet::DBufferedResultSet(
    DBufferedResultSet&& _other
) noexcept
    : DResultSet<DBufferedResultSet>(std::move(_other)),
      m_rows(std::move(_other.m_rows)),
      m_cursor(_other.m_cursor)
{
    _other.m_cursor = -1;
}

/*
DBufferedResultSet::operator=
  As the move constructor, but for a result set assigned to itself, which
keeps its rows.
*/
DBufferedResultSet&
DBufferedResultSet::operator=(
    DBufferedResultSet&& _other
) noexcept
{
    // a result set assigned to itself keeps its rows
    if (this != &_other)
    {
        m_rows          = std::move(_other.m_rows);
        m_cursor        = _other.m_cursor;
        _other.m_cursor = -1;
    }

    return *this;
}

/*
DBufferedResultSet::next
  The cursor stops after the last row, so that previous() from there lands on
the last row again.
*/
bool
DBufferedResultSet::next() noexcept
{
    const re_std::int64_t count = row_count();

    // one row on, but never past the place after the last
    if (m_cursor < count)
    {
        ++m_cursor;
    }

    return (m_cursor < count);
}

/*
DBufferedResultSet::previous
  One row back, but never before the place before the first.
*/
bool
DBufferedResultSet::previous() noexcept
{
    // one row back, but never before the place before the first
    if (m_cursor >= 0)
    {
        --m_cursor;
    }

    return (m_cursor >= 0);
}

/*
DBufferedResultSet::first
  With no row the cursor goes to -1, its place before the first, and the
answer is false.
*/
bool
DBufferedResultSet::first() noexcept
{
    m_cursor = (row_count() > 0) ? 0
                                 : -1;

    return (m_cursor == 0);
}

/*
DBufferedResultSet::last
  With no row the cursor goes to -1, its place before the first, and the
answer is false.
*/
bool
DBufferedResultSet::last() noexcept
{
    m_cursor = row_count() - 1;

    return (m_cursor >= 0);
}

/*
DBufferedResultSet::absolute
  A row past either end leaves the cursor at that end's place - before the
first, after the last - as next and previous would.
*/
bool
DBufferedResultSet::absolute(
    re_std::int64_t _row
) noexcept
{
    const re_std::int64_t count  = row_count();
    const re_std::int64_t target = (_row < 0) ? (count + _row)
                                              : _row;

    // a row the result set has, or the place beyond the nearer end
    if (target < 0)
    {
        m_cursor = -1;
    }
    else if (target >= count)
    {
        m_cursor = count;
    }
    else
    {
        m_cursor = target;
    }

    return ( (m_cursor >= 0) &&
             (m_cursor < count) );
}

/*
DBufferedResultSet::column_count
  The rows' own count, which holds without a row.
*/
std::size_t
DBufferedResultSet::column_count() const noexcept
{
    return m_rows.column_count();
}

/*
DBufferedResultSet::column_name
  A column the rows do not have breaks a precondition; a name the layer left
out reads as empty.
*/
std::string
DBufferedResultSet::column_name(
    std::size_t _index
) const
{
    // a column the rows have
    if (_index >= m_rows.column_count())
    {
        internal::broken_precondition(
            DPrecondition::out_of_range,
            "DBufferedResultSet::column_name: column " +
            std::to_string(_index) + " is past the last");
    }

    const char* const name = m_rows.column(_index).name;

    return (name) ? name
                  : "";
}

/*
DBufferedResultSet::column_type
  A column the rows do not have breaks a precondition; no row need be current,
since a column's type is the rows'.
*/
DFieldType
DBufferedResultSet::column_type(
    std::size_t _index
) const
{
    // a column the rows have
    if (_index >= m_rows.column_count())
    {
        internal::broken_precondition(
            DPrecondition::out_of_range,
            "DBufferedResultSet::column_type: column " +
            std::to_string(_index) + " is past the last");
    }

    return to_field_type(m_rows.column(_index).type);
}

/*
DBufferedResultSet::column_index
  A name no column has is a failure here, D_DB_NOT_FOUND, where the readers by
name break a precondition (m_index).
*/
DResult<std::size_t>
DBufferedResultSet::column_index(
    const std::string& _name
) const
{
    std::size_t index = 0u;

    // the column by its name, or none
    if (m_rows.column_index(_name,
                            index) != 0)
    {
        return internal::fail(DFailureKind::query,
                              D_DB_NOT_FOUND,
                              "DBufferedResultSet::column_index: no column "
                              "is named " + _name);
    }

    return index;
}

/*
DBufferedResultSet::row_count
  The rows' count, signed as the cursor is, so that the two compare.
*/
re_std::int64_t
DBufferedResultSet::row_count() const noexcept
{
    return static_cast<re_std::int64_t>(m_rows.row_count());
}

/*
DBufferedResultSet::current_row
  The cursor as it stands: -1 before the first row.
*/
re_std::int64_t
DBufferedResultSet::current_row() const noexcept
{
    return m_cursor;
}

/*
DBufferedResultSet::get_value
  An integer is the one storage type whose value's type depends on the
column: SQL's booleans arrive as 0 and 1, and a 32-bit column's values are
given as the 32-bit alternative where they fit, as DFieldType names them.
*/
DValue
DBufferedResultSet::get_value(
    std::size_t _index
) const
{
    const struct dj_db_value& held = m_value(_index,
                                             "get_value");

    // each storage type to its alternative
    switch (held.type)
    {
        case D_DB_VALUE_INTEGER:
        {
            const DFieldType type = to_field_type(m_rows.column(_index).type);

            if (type == DFieldType::boolean)
            {
                return (held.as.integer != 0);
            }

            if ( (type == DFieldType::integer)                        &&
                 (held.as.integer >=
                      (std::numeric_limits<re_std::int32_t>::min)())  &&
                 (held.as.integer <=
                      (std::numeric_limits<re_std::int32_t>::max)()) )
            {
                return static_cast<re_std::int32_t>(held.as.integer);
            }

            return static_cast<re_std::int64_t>(held.as.integer);
        }

        case D_DB_VALUE_REAL:
            return held.as.real;

        case D_DB_VALUE_TEXT:
            return std::string(held.as.text,
                               held.size);

        case D_DB_VALUE_BLOB:
        {
            const re_std::uint8_t* const bytes =
                static_cast<const re_std::uint8_t*>(held.as.blob);

            return std::vector<re_std::uint8_t>(bytes,
                                                bytes + held.size);
        }

        case D_DB_VALUE_NULL:
        default:
            return std::monostate();
    }
}

/*
DBufferedResultSet::is_null
  The layer's own mark of NULL, not an empty text's.
*/
bool
DBufferedResultSet::is_null(
    std::size_t _index
) const
{
    return (m_value(_index,
                    "is_null").type == D_DB_VALUE_NULL);
}

/*
DBufferedResultSet::get_bool
  NULL is no boolean, and a value that is not one does not convert.
*/
DResult<std::optional<bool>>
DBufferedResultSet::get_bool(
    std::size_t _index
) const
{
    const struct dj_db_value& held = m_value(_index,
                                             "get_bool");
    bool                     read = false;

    // NULL is no boolean, and a value that is not one does not convert
    if (held.type == D_DB_VALUE_NULL)
    {
        return std::nullopt;
    }

    if (d_db_value_bool(&held,
                        &read) != 0)
    {
        return refuse_conversion("get_bool",
                                 _index,
                                 held,
                                 "a boolean");
    }

    return read;
}

/*
DBufferedResultSet::get_int
  Read as 64 bits, as the layer has it, and then held to the 32 the caller
asks for: one past them does not convert.
*/
DResult<std::optional<re_std::int32_t>>
DBufferedResultSet::get_int(
    std::size_t _index
) const
{
    const struct dj_db_value& held = m_value(_index,
                                             "get_int");
    re_std::int64_t          read = 0;

    // NULL is no integer; a value must convert, and fit in 32 bits
    if (held.type == D_DB_VALUE_NULL)
    {
        return std::nullopt;
    }

    if ( (d_db_value_int64(&held,
                           &read) != 0)                          ||
         (read < (std::numeric_limits<re_std::int32_t>::min)())  ||
         (read > (std::numeric_limits<re_std::int32_t>::max)()) )
    {
        return refuse_conversion("get_int",
                                 _index,
                                 held,
                                 "a 32-bit integer");
    }

    return static_cast<re_std::int32_t>(read);
}

/*
DBufferedResultSet::get_long
  NULL is no integer, and a value that is not one does not convert.
*/
DResult<std::optional<re_std::int64_t>>
DBufferedResultSet::get_long(
    std::size_t _index
) const
{
    const struct dj_db_value& held = m_value(_index,
                                             "get_long");
    re_std::int64_t          read = 0;

    // NULL is no integer, and a value that is not one does not convert
    if (held.type == D_DB_VALUE_NULL)
    {
        return std::nullopt;
    }

    if (d_db_value_int64(&held,
                         &read) != 0)
    {
        return refuse_conversion("get_long",
                                 _index,
                                 held,
                                 "a 64-bit integer");
    }

    return read;
}

/*
DBufferedResultSet::get_double
  NULL is no number, and a value that is not one does not convert.
*/
DResult<std::optional<double>>
DBufferedResultSet::get_double(
    std::size_t _index
) const
{
    const struct dj_db_value& held = m_value(_index,
                                             "get_double");
    double                   read = 0.0;

    // NULL is no number, and a value that is not one does not convert
    if (held.type == D_DB_VALUE_NULL)
    {
        return std::nullopt;
    }

    if (d_db_value_double(&held,
                          &read) != 0)
    {
        return refuse_conversion("get_double",
                                 _index,
                                 held,
                                 "a double");
    }

    return read;
}

/*
DBufferedResultSet::get_string
  Bytes read as a string of those bytes: std::string holds any, and a column
of a binary character set arrives as bytes on some vendors.
*/
DResult<std::optional<std::string>>
DBufferedResultSet::get_string(
    std::size_t _index
) const
{
    const struct dj_db_value& held = m_value(_index,
                                             "get_string");

    // each storage type as text
    switch (held.type)
    {
        case D_DB_VALUE_INTEGER:
            return std::to_string(static_cast<long long>(held.as.integer));

        case D_DB_VALUE_REAL:
            return value_to_string(DValue(held.as.real));

        case D_DB_VALUE_TEXT:
            return std::string(held.as.text,
                               held.size);

        case D_DB_VALUE_BLOB:
            return std::string(static_cast<const char*>(held.as.blob),
                               held.size);

        case D_DB_VALUE_NULL:
        default:
            return std::nullopt;
    }
}

/*
DBufferedResultSet::get_binary
  Bytes come as they are and text as its bytes; a number is neither, and does
not convert.
*/
DResult<std::optional<std::vector<re_std::uint8_t>>>
DBufferedResultSet::get_binary(
    std::size_t _index
) const
{
    const struct dj_db_value& held = m_value(_index,
                                             "get_binary");

    // bytes, and text as its bytes; a number is neither
    switch (held.type)
    {
        case D_DB_VALUE_TEXT:
        {
            const re_std::uint8_t* const bytes =
                reinterpret_cast<const re_std::uint8_t*>(held.as.text);

            return std::vector<re_std::uint8_t>(bytes,
                                                bytes + held.size);
        }

        case D_DB_VALUE_BLOB:
        {
            const re_std::uint8_t* const bytes =
                static_cast<const re_std::uint8_t*>(held.as.blob);

            return std::vector<re_std::uint8_t>(bytes,
                                                bytes + held.size);
        }

        case D_DB_VALUE_NULL:
            return std::nullopt;

        case D_DB_VALUE_INTEGER:
        case D_DB_VALUE_REAL:
        default:
            return refuse_conversion("get_binary",
                                     _index,
                                     held,
                                     "bytes");
    }
}

/*
DBufferedResultSet::get_value
  By index, once the name is found (m_index).
*/
DValue
DBufferedResultSet::get_value(
    const std::string& _name
) const
{
    return get_value(m_index(_name,
                             "get_value"));
}

/*
DBufferedResultSet::is_null
  By index, once the name is found (m_index).
*/
bool
DBufferedResultSet::is_null(
    const std::string& _name
) const
{
    return is_null(m_index(_name,
                           "is_null"));
}

/*
DBufferedResultSet::get_bool
  By index, once the name is found (m_index).
*/
DResult<std::optional<bool>>
DBufferedResultSet::get_bool(
    const std::string& _name
) const
{
    return get_bool(m_index(_name,
                            "get_bool"));
}

/*
DBufferedResultSet::get_int
  By index, once the name is found (m_index).
*/
DResult<std::optional<re_std::int32_t>>
DBufferedResultSet::get_int(
    const std::string& _name
) const
{
    return get_int(m_index(_name,
                           "get_int"));
}

/*
DBufferedResultSet::get_long
  By index, once the name is found (m_index).
*/
DResult<std::optional<re_std::int64_t>>
DBufferedResultSet::get_long(
    const std::string& _name
) const
{
    return get_long(m_index(_name,
                            "get_long"));
}

/*
DBufferedResultSet::get_double
  By index, once the name is found (m_index).
*/
DResult<std::optional<double>>
DBufferedResultSet::get_double(
    const std::string& _name
) const
{
    return get_double(m_index(_name,
                              "get_double"));
}

/*
DBufferedResultSet::get_string
  By index, once the name is found (m_index).
*/
DResult<std::optional<std::string>>
DBufferedResultSet::get_string(
    const std::string& _name
) const
{
    return get_string(m_index(_name,
                              "get_string"));
}

/*
DBufferedResultSet::get_binary
  By index, once the name is found (m_index).
*/
DResult<std::optional<std::vector<re_std::uint8_t>>>
DBufferedResultSet::get_binary(
    const std::string& _name
) const
{
    return get_binary(m_index(_name,
                              "get_binary"));
}

/*
DBufferedResultSet::get_current_row
  Each column by its name; of two columns that share one, the first is kept,
by emplace.
*/
DRow
DBufferedResultSet::get_current_row() const
{
    DRow current;

    m_require_row("get_current_row");

    // each column by name; emplace keeps the first of two that share one
    for (std::size_t i = 0u; i < m_rows.column_count(); ++i)
    {
        current.emplace(column_name(i),
                        get_value(i));
    }

    return current;
}

/*
DBufferedResultSet::get_all_rows
  From the row after the cursor on, so a second call finds none; the cursor
ends past the last.
*/
DResult<DResultRows>
DBufferedResultSet::get_all_rows()
{
    DResultRows all;

    // each row after the cursor, the cursor ending after the last
    while (next())
    {
        all.push_back(get_current_row());
    }

    return all;
}

/*
DBufferedResultSet::close
  The rows are given up at once, and the cursor goes back before the first.
*/
void
DBufferedResultSet::close() noexcept
{
    m_rows.clear();
    m_cursor = -1;

    return;
}

/*
DBufferedResultSet::rows
  The rows as the layer gave them, whatever row the cursor is on.
*/
const face::DRows&
DBufferedResultSet::rows() const noexcept
{
    return m_rows;
}

/*
DBufferedResultSet::m_require_row
  A cursor on no row, before the first or past the last, breaks a
precondition, reported under the caller's name.
*/
void
DBufferedResultSet::m_require_row(
    const char* _caller
) const
{
    // the cursor on a row the result set has
    if ( (m_cursor < 0) ||
         (m_cursor >= row_count()) )
    {
        internal::broken_precondition(
            DPrecondition::out_of_range,
            std::string("DBufferedResultSet::") + _caller +
            ": the cursor is on no row");
    }

    return;
}

/*
DBufferedResultSet::m_value
  The row first (m_require_row), then the column: either one missing breaks a
precondition, reported under the caller's name.
*/
const struct dj_db_value&
DBufferedResultSet::m_value(
    std::size_t _index,
    const char* _caller
) const
{
    m_require_row(_caller);

    // a column the row has
    if (_index >= m_rows.column_count())
    {
        internal::broken_precondition(
            DPrecondition::out_of_range,
            std::string("DBufferedResultSet::") + _caller + ": column " +
            std::to_string(_index) + " is past the last");
    }

    return *m_rows.value(static_cast<std::size_t>(m_cursor),
                         _index);
}

/*
DBufferedResultSet::m_index
  A name no column has breaks a precondition, reported under the caller's
name.
*/
std::size_t
DBufferedResultSet::m_index(
    const std::string& _name,
    const char*        _caller
) const
{
    std::size_t index = 0u;

    // the column by its name; a name no column has breaks a precondition
    if (m_rows.column_index(_name,
                            index) != 0)
    {
        internal::broken_precondition(
            DPrecondition::out_of_range,
            std::string("DBufferedResultSet::") + _caller +
            ": no column is named " + _name);
    }

    return index;
}

NS_END  // db
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
