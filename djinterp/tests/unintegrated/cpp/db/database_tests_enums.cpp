/*******************************************************************************
* djinterp [db]                                         database_tests_enums.cpp
*
*
* requires:  C++20
* path:      /tests/unintegrated/cpp/db/database_tests_enums.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#if D_ENV_LANG_IS_CPP17_OR_HIGHER


// djinterp
// tests for db/database.hpp section II (enumerations + type aliases)
#include "database_tests.hpp"

NS_DJINTERP
NS_DB
namespace testing
{
    /*
    tests_database_type_enum
      Verifies DDatabaseType's fixed underlying type, its exact enumerator
      values, and that distinct vendors compare unequal.
      Tests the following:
      - underlying type is re_std::uint16_t
      - unknown is 0 and each vendor has its documented value
      - representative enumerators are mutually distinct
    */
    bool tests_database_type_enum()
    {
        D_DB_CHECK((std::is_same<std::underlying_type_t<DDatabaseType>,
                                 re_std::uint16_t>::value));

        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::unknown)    == 0x00);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::mariadb)    == 0x01);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::mysql)      == 0x02);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::postgresql) == 0x03);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::sqlite)     == 0x04);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::mongodb)    == 0x05);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::redis)      == 0x06);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::arangodb)   == 0x07);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::oracle)     == 0x08);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::mssql)      == 0x09);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::db2)        == 0x0A);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::firebase)   == 0x0B);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::cassandra)  == 0x0C);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::couchdb)    == 0x0D);
        D_DB_CHECK(static_cast<re_std::uint16_t>(DDatabaseType::neo4j)      == 0x0E);

        D_DB_CHECK(DDatabaseType::mysql != DDatabaseType::mariadb);
        D_DB_CHECK(DDatabaseType::unknown != DDatabaseType::sqlite);

        return true;
    }

    /*
    tests_isolation_level_enum
      Verifies the DIsolationLevel enumerators are present and distinct.
      Tests the following:
      - all five levels are mutually distinct
      - default_level is separable from the four SQL-standard levels
    */
    bool tests_isolation_level_enum()
    {
        D_DB_CHECK(DIsolationLevel::read_uncommitted != DIsolationLevel::read_committed);
        D_DB_CHECK(DIsolationLevel::read_committed   != DIsolationLevel::repeatable_read);
        D_DB_CHECK(DIsolationLevel::repeatable_read  != DIsolationLevel::serializable);
        D_DB_CHECK(DIsolationLevel::serializable     != DIsolationLevel::default_level);
        D_DB_CHECK(DIsolationLevel::read_uncommitted != DIsolationLevel::default_level);

        DIsolationLevel level = DIsolationLevel::serializable;
        D_DB_CHECK(level == DIsolationLevel::serializable);

        return true;
    }

    /*
    tests_connection_state_enum
      Verifies the DConnectionState lifecycle enumerators are distinct.
      Tests the following:
      - disconnected, connecting, connected, executing, error, closed differ
    */
    bool tests_connection_state_enum()
    {
        D_DB_CHECK(DConnectionState::disconnected != DConnectionState::connecting);
        D_DB_CHECK(DConnectionState::connecting   != DConnectionState::connected);
        D_DB_CHECK(DConnectionState::connected    != DConnectionState::executing);
        D_DB_CHECK(DConnectionState::executing    != DConnectionState::error);
        D_DB_CHECK(DConnectionState::error        != DConnectionState::closed);
        D_DB_CHECK(DConnectionState::disconnected != DConnectionState::closed);

        return true;
    }

    /*
    tests_field_type_enum
      Verifies the DFieldType enumerators are present and distinct.
      Tests the following:
      - the numeric, temporal, and structured field kinds differ
      - null and custom bracket the enumeration and are distinct
    */
    bool tests_field_type_enum()
    {
        D_DB_CHECK(DFieldType::null           != DFieldType::boolean);
        D_DB_CHECK(DFieldType::integer        != DFieldType::big_integer);
        D_DB_CHECK(DFieldType::floating_point != DFieldType::decimal);
        D_DB_CHECK(DFieldType::string         != DFieldType::binary);
        D_DB_CHECK(DFieldType::date           != DFieldType::time);
        D_DB_CHECK(DFieldType::datetime       != DFieldType::timestamp);
        D_DB_CHECK(DFieldType::json           != DFieldType::xml);
        D_DB_CHECK(DFieldType::uuid           != DFieldType::array);
        D_DB_CHECK(DFieldType::null           != DFieldType::custom);

        return true;
    }

    /*
    tests_store_direction_enum
      Verifies the render-fold DStoreDirection enumerators are distinct.
      Tests the following:
      - store and retrieve are the two, mutually-distinct directions
    */
    bool tests_store_direction_enum()
    {
        D_DB_CHECK(DStoreDirection::store != DStoreDirection::retrieve);

        DStoreDirection dir = DStoreDirection::retrieve;
        D_DB_CHECK(dir == DStoreDirection::retrieve);

        return true;
    }

    /*
    tests_value_variant
      Exercises the universal `value` variant across every alternative.
      Tests the following:
      - a default-constructed value holds std::monostate (index 0)
      - each alternative stores and retrieves its payload
      - the active index tracks the assigned alternative
    */
    bool tests_value_variant()
    {
        DValue v;
        D_DB_CHECK(v.index() == 0);
        D_DB_CHECK(std::holds_alternative<std::monostate>(v));

        v = true;
        D_DB_CHECK(std::holds_alternative<bool>(v));
        D_DB_CHECK(std::get<bool>(v) == true);

        v = static_cast<re_std::int32_t>(-7);
        D_DB_CHECK(std::holds_alternative<re_std::int32_t>(v));
        D_DB_CHECK(std::get<re_std::int32_t>(v) == -7);

        v = static_cast<re_std::int64_t>(9000000000LL);
        D_DB_CHECK(std::holds_alternative<re_std::int64_t>(v));
        D_DB_CHECK(std::get<re_std::int64_t>(v) == 9000000000LL);

        v = 3.14;
        D_DB_CHECK(std::holds_alternative<double>(v));
        D_DB_CHECK(std::get<double>(v) == 3.14);

        v = std::string("hello");
        D_DB_CHECK(std::holds_alternative<std::string>(v));
        D_DB_CHECK(std::get<std::string>(v) == "hello");

        v = std::vector<re_std::uint8_t>{ 0xDE, 0xAD, 0xBE, 0xEF };
        D_DB_CHECK(std::holds_alternative<std::vector<re_std::uint8_t>>(v));
        D_DB_CHECK(std::get<std::vector<re_std::uint8_t>>(v).size() == 4);
        D_DB_CHECK(std::get<std::vector<re_std::uint8_t>>(v)[0] == 0xDE);

        const auto now = std::chrono::system_clock::now();
        v = now;
        D_DB_CHECK(std::holds_alternative<
                       std::chrono::system_clock::time_point>(v));
        D_DB_CHECK(std::get<std::chrono::system_clock::time_point>(v) == now);

        return true;
    }

    /*
    tests_type_aliases
      Exercises the DParameterMap, row, and DResultRows aliases.
      Tests the following:
      - DParameterMap and row are string-keyed value maps that insert/lookup
      - DResultRows is a growable vector of rows preserving contents
    */
    bool tests_type_aliases()
    {
        DParameterMap params;
        params["id"]   = static_cast<re_std::int32_t>(42);
        params["name"] = std::string("widget");

        D_DB_CHECK(params.size() == 2);
        D_DB_CHECK(std::get<re_std::int32_t>(params.at("id")) == 42);
        D_DB_CHECK(std::get<std::string>(params.at("name")) == "widget");

        DRow r;
        r["flag"] = true;
        D_DB_CHECK(std::get<bool>(r.at("flag")) == true);
        D_DB_CHECK(r.count("missing") == 0);

        DResultRows rows;
        rows.push_back(r);
        rows.push_back(DRow{});
        D_DB_CHECK(rows.size() == 2);
        D_DB_CHECK(std::get<bool>(rows[0].at("flag")) == true);
        D_DB_CHECK(rows[1].empty());

        return true;
    }

}   // namespace testing
NS_END  // db
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
