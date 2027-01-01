/*******************************************************************************
* djinterp [db]                                                  mysql_table.hpp
*
* A table of an Oracle MySQL database held in memory: DMysqlCommonTable
* over a DMysqlConnection, with what MySQL adds.
*   DMysqlTable is DMysqlCommonTable<DMysqlConnection> - DDatabaseTable's
* cache, refresh, commit and table operations, the engine, MODIFY COLUMN and
* SHOW CREATE TABLE - and adds: JSON columns told apart, MySQL storing JSON
* as a type of its own; an optimizer hint written into refresh()'s query;
* and upkeep through the layer: ANALYZE TABLE, OPTIMIZE TABLE and CHECK
* TABLE.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/mysql/mysql_table.hpp"
*     using namespace djinterp::db;
*     mysql::DMysqlTable<> events(db, "events");
*     events.set_optimizer_hint("MAX_EXECUTION_TIME(1000)");
*     events.refresh();
*     bool doc = events.is_json_column(2);
*     events.analyze_table();
*
* OPTIONS
* -------
*   set_optimizer_hint writes a hint into refresh()'s query.
*
* CONFIGURATION
* -------------
*   C++17, and the connection's own; the table has no knob of its own.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/mysql/mysql_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.20
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MYSQL TABLE
    -----------
    1.  The class
         1.  DMysqlTable
*/

#ifndef DJINTERP_DB_MYSQL_TABLE_HPP
#define DJINTERP_DB_MYSQL_TABLE_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <optional>     // std::optional
#include <string>       // std::string
#include <string_view>  // std::string_view
#include <utility>      // std::move
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "./mysql_common_table.hpp"      // DMysqlCommonTable
#include "./mysql.hpp"                   // DMysqlConnection


NS_DJINTERP
NS_DB
NS_MYSQL


//==============================================================================
// 1.  MYSQL TABLE
//==============================================================================

// 1.1    The class
//------------------------------------------------------------------------------
// 1.1.1
// DMysqlTable
//   class template: a table of an Oracle MySQL database, as the banner
// describes. Each member fails as DDatabaseTable's do. Not copyable;
// movable.
//
// Usage:
//     DMysqlTable<> orders(db, "orders");
//
//     orders.fetch_schema();
//     orders.set_optimizer_hint("MAX_EXECUTION_TIME(1000)");
//     orders.refresh();                  // SELECT /*+ ... */ ...
template<typename Config = void>
class DMysqlTable
    : public DMysqlCommonTable<DMysqlConnection, DValue, Config>
{
private:
    using base_type = DMysqlCommonTable<DMysqlConnection, DValue, Config>;

public:
    using typename base_type::size_type;
    using typename base_type::value_type;
    using typename base_type::row_type;
    using typename base_type::connection_type;
    using typename base_type::schema_type;
    using self_type = DMysqlTable<Config>;

    // construction - as DDatabaseTable's
    DMysqlTable()
        : base_type()
    {}

    explicit
    DMysqlTable(
        DMysqlConnection& _conn,
        std::string       _table_name,
        DTableKind        _kind = DTableKind::base_table
    )
        : base_type(_conn,
                    std::move(_table_name),
                    _kind)
    {}

    explicit
    DMysqlTable(
        DMysqlConnection& _conn,
        DTableSchema      _schema,
        DTableKind        _kind = DTableKind::base_table
    )
        : base_type(_conn,
                    std::move(_schema),
                    _kind)
    {}

    explicit
    DMysqlTable(
        DMysqlConnection&  _conn,
        DTableSchema       _schema,
        DTableKind         _kind,
        const DSyncConfig& _sync
    )
        : base_type(_conn,
                    std::move(_schema),
                    _kind,
                    _sync)
    {}

    ~DMysqlTable() = default;

    DMysqlTable(
        const DMysqlTable& _other
    ) = delete;

    DMysqlTable& operator=(
        const DMysqlTable& _other
    ) = delete;

    DMysqlTable(
        DMysqlTable&& _other
    ) noexcept = default;

    DMysqlTable& operator=(
        DMysqlTable&& _other
    ) noexcept = default;

    // JSON - whether a column holds JSON, by index or by name: a column the
    // schema types DFieldType::json, as a query describes MySQL's JSON
    // columns; false for a column the table lacks. MySQL stores JSON as a
    // type of its own, where MariaDB's JSON is text.
    bool is_json_column(
        size_type _col
    ) const noexcept
    {
        return ( (_col < this->cols()) &&
                 (this->get_schema().m_columns[_col].m_type ==
                      DFieldType::json) );
    }

    bool is_json_column(
        std::string_view _name
    ) const
    {
        const std::optional<std::size_t> index =
            this->get_schema().column_index(_name);

        return ( (index.has_value()) &&
                 (is_json_column(index.value())) );
    }

    static constexpr bool json_is_native() noexcept
    {
        return true;
    }

    /**
     * @brief Writes an optimizer hint into refresh()'s query, after SELECT,
     *        in the comment MySQL reads hints from, whose opening mark is
     *        followed by a plus.
     *
     * @param[in] _hint  the hint, without the comment's marks, which it must
     *                   not hold.
     * @return nothing; a query failure, D_DB_INVALID_ARGUMENT, for a hint
     *         holding the comment's end, which would end it early, the hint
     *         then as it was.
     * @post The cache is stale.
     */
    D_NODISCARD DResult<void> set_optimizer_hint(
        std::string _hint
    )
    {
        // a hint that would close its comment
        if (_hint.find("*/") != std::string::npos)
        {
            return db::internal::fail(DFailureKind::query,
                                      D_DB_INVALID_ARGUMENT,
                                      "DMysqlTable::set_optimizer_hint: the "
                                      "hint holds */, which ends its "
                                      "comment");
        }

        m_optimizer_hint    = std::move(_hint);
        this->m_select_hint = (m_optimizer_hint.empty())
                                  ? std::string()
                                  : "/*+ " + m_optimizer_hint + " */";
        this->invalidate();

        return DResult<void>();
    }

    void clear_optimizer_hint()
    {
        m_optimizer_hint.clear();
        this->m_select_hint.clear();
        this->invalidate();

        return;
    }

    const std::string& get_optimizer_hint() const noexcept
    {
        return m_optimizer_hint;
    }

    // upkeep - through the layer: ANALYZE TABLE, for the optimizer's key
    // distribution; OPTIMIZE TABLE, which rebuilds the table; CHECK TABLE,
    // which says whether it is sound. Each fails as DDatabaseTable's
    // members do, D_DB_NOT_FOUND for a table not there.
    D_NODISCARD DResult<void> analyze_table()
    {
        DResult<void> ready = this->validate_connected("analyze_table");

        // an open connection
        if (!ready)
        {
            return ready;
        }

        return this->m_connection->run_layer(
            "analyze_table",
            [this](face::DMariadb& _db) -> int
            {
                return _db.analyze_table(this->layer_scope(),
                                         face::DStringArg(this->table_name()));
            });
    }

    D_NODISCARD DResult<void> optimize_table()
    {
        DResult<void> ready = this->validate_connected("optimize_table");

        // an open connection
        if (!ready)
        {
            return ready;
        }

        return this->m_connection->run_layer(
            "optimize_table",
            [this](face::DMariadb& _db) -> int
            {
                return _db.optimize_table(this->layer_scope(),
                                          face::DStringArg(this->table_name()));
            });
    }

    D_NODISCARD DResult<bool> check_table() const
    {
        DResult<void> ready = this->validate_connected("check_table");

        // an open connection
        if (!ready)
        {
            return db::internal::fail(std::move(ready.error()));
        }

        bool sound = false;

        ready = this->m_connection->ask_layer(
            "check_table",
            [this, &sound](const face::DMariadb& _db) -> int
            {
                return _db.check_table(this->layer_scope(),
                                       face::DStringArg(this->table_name()),
                                       sound);
            });

        if (!ready)
        {
            return db::internal::fail(std::move(ready.error()));
        }

        return sound;
    }

protected:
    std::string m_optimizer_hint;
};

NS_END  // mysql
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_MYSQL_TABLE_HPP
