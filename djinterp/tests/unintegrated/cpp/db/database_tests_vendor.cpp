/*******************************************************************************
* djinterp [db]                                        database_tests_vendor.cpp
*
*
* requires:  C++20
* path:      /tests/unintegrated/cpp/db/database_tests_vendor.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#if D_ENV_LANG_IS_CPP17_OR_HIGHER


// djinterp
// tests for db/database.hpp section IV.b (DVendorInfo / vendor_traits)
#include "database_tests.hpp"

NS_DJINTERP
NS_DB
namespace testing
{
    /*
    tests_vendor_info_defaults
      Verifies DVendorInfo's default constructor and field assignability.
      Tests the following:
      - type defaults to unknown; the three flags default false; port 0
      - the string fields default empty
      - fields are assignable and read back
    */
    bool tests_vendor_info_defaults()
    {
        DVendorInfo info;

        D_DB_CHECK(info.m_type == DDatabaseType::unknown);
        D_DB_CHECK(info.m_default_port == 0);
        D_DB_CHECK(info.m_is_relational == false);
        D_DB_CHECK(info.m_is_embedded == false);
        D_DB_CHECK(info.m_supports_ssl == false);
        D_DB_CHECK(info.m_name.empty());
        D_DB_CHECK(info.m_display_name.empty());

        info.m_type          = DDatabaseType::postgresql;
        info.m_name          = "postgresql";
        info.m_display_name  = "PostgreSQL";
        info.m_default_port  = 5432;
        info.m_is_relational = true;
        info.m_supports_ssl  = true;

        D_DB_CHECK(info.m_type == DDatabaseType::postgresql);
        D_DB_CHECK(info.m_name == "postgresql");
        D_DB_CHECK(info.m_display_name == "PostgreSQL");
        D_DB_CHECK(info.m_default_port == 5432);
        D_DB_CHECK(info.m_is_relational == true);
        D_DB_CHECK(info.m_is_embedded == false);
        D_DB_CHECK(info.m_supports_ssl == true);

        return true;
    }

    /*
    tests_vendor_traits_primary_statics
      Verifies the unspecialized vendor_traits primary template's static
      metadata (the safe defaults for an unknown vendor).
      Tests the following:
      - native_handle_type is void* and db_type echoes the template argument
      - default_port is 0 and the name strings are the "unknown" defaults
      - the three capability flags are false
    */
    bool tests_vendor_traits_primary_statics()
    {
        using traits = vendor_traits<DDatabaseType::unknown>;

        D_DB_CHECK((std::is_same<traits::native_handle_type, void*>::value));

        D_DB_CHECK(traits::db_type == DDatabaseType::unknown);
        D_DB_CHECK(traits::default_port == 0);
        D_DB_CHECK(std::string(traits::name) == "unknown");
        D_DB_CHECK(std::string(traits::display_name) == "Unknown Database");
        D_DB_CHECK(traits::is_relational == false);
        D_DB_CHECK(traits::is_embedded == false);
        D_DB_CHECK(traits::supports_ssl == false);

        // db_type forwards the template argument for any (unspecialized) vendor
        D_DB_CHECK(vendor_traits<DDatabaseType::sqlite>::db_type
                       == DDatabaseType::sqlite);
        D_DB_CHECK(vendor_traits<DDatabaseType::mysql>::db_type
                       == DDatabaseType::mysql);

        return true;
    }

    /*
    tests_vendor_traits_get_info
      Verifies vendor_traits::get_info() populates a DVendorInfo from the
      static metadata.
      Tests the following:
      - the returned struct mirrors every static field
      - db_type (and hence info.m_type) follows the template argument
    */
    bool tests_vendor_traits_get_info()
    {
        DVendorInfo info = vendor_traits<DDatabaseType::unknown>::get_info();

        D_DB_CHECK(info.m_type == DDatabaseType::unknown);
        D_DB_CHECK(info.m_name == "unknown");
        D_DB_CHECK(info.m_display_name == "Unknown Database");
        D_DB_CHECK(info.m_default_port == 0);
        D_DB_CHECK(info.m_is_relational == false);
        D_DB_CHECK(info.m_is_embedded == false);
        D_DB_CHECK(info.m_supports_ssl == false);

        // the type field tracks the template argument through get_info()
        DVendorInfo sqlite_info =
            vendor_traits<DDatabaseType::sqlite>::get_info();
        D_DB_CHECK(sqlite_info.m_type == DDatabaseType::sqlite);
        D_DB_CHECK(sqlite_info.m_name == "unknown");   // still primary defaults

        return true;
    }

    /*
    tests_vendor_traits_make_default_config
      Verifies vendor_traits::make_default_config() yields a config with
      vendor-appropriate host/port defaults.
      Tests the following:
      - host is "localhost"
      - port equals the traits' default_port (0 for the primary template)
      - the remaining config fields keep DConnectionConfig's own defaults
    */
    bool tests_vendor_traits_make_default_config()
    {
        DConnectionConfig config =
            vendor_traits<DDatabaseType::unknown>::make_default_config();

        D_DB_CHECK(config.m_host == "localhost");
        D_DB_CHECK(config.m_port == vendor_traits<DDatabaseType::unknown>::default_port);
        D_DB_CHECK(config.m_port == 0);

        // untouched fields retain DConnectionConfig defaults
        D_DB_CHECK(config.m_verify_ssl == true);
        D_DB_CHECK(config.m_connect_timeout == std::chrono::seconds(30));

        return true;
    }

}   // namespace testing
NS_END  // db
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
