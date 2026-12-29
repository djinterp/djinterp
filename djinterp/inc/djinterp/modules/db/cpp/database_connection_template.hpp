/*******************************************************************************
* djinterp [db]                                 database_connection_template.hpp
*
* Each vendor's compile-time identity, and the connection base that carries
* it.
*   vendor_traits<DDatabaseType::X> names a vendor's native handle type,
* default port, names and defaults; DConnectionTemplate<Derived, X> is the
* CRTP base that gives a connection those traits: the vendor's metadata,
* resolved at compile time, its default configuration, and its native handle,
* which the vendor's connection lends with get_native_handle(). A vendor's
* connection derives from it through DDatabaseConnection.
*   The handles are the C layers' own - an SQLite connection is SQLite's
* struct sqlite3, a MariaDB or MySQL one the layer's struct dj_mariadb, whose
* MYSQL* d_mariadb_native lends, a PostgreSQL one libpq's struct pg_conn, a
* MongoDB one the layer's struct dj_mongodb, whose mongoc_client_t*
* d_mongodb_native lends, a Neo4j one the layer's struct dj_neo4j - declared
* here without the clients' headers, which this header does not include. A
* vendor no layer stands behind yet keeps a void*.
*
* HOW TO USE
* ----------
*     using traits = vendor_traits<DDatabaseType::postgresql>;
*     static_assert(traits::default_port == 5432, "");
*     struct pg_conn* handle = db.get_native_handle();
*
*   A vendor's connection derives from DConnectionTemplate through
* DDatabaseConnection; a program reads the traits and borrows the handle.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Every trait is fixed at
* compile time.
*
* CONFIGURATION
* -------------
*   C++17, below which the header compiles to nothing; it has no knob of its
* own.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/database_connection_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.25
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VENDOR TRAITS
    -------------
    1.  Shared
         1.  internal::vendor_traits_info
    2.  Vendors
         1.  vendor_traits<DDatabaseType::mariadb>
         2.  vendor_traits<DDatabaseType::mysql>
         3.  vendor_traits<DDatabaseType::postgresql>
         4.  vendor_traits<DDatabaseType::sqlite>
         5.  vendor_traits<DDatabaseType::mongodb>
         6.  vendor_traits<DDatabaseType::arangodb>
         7.  vendor_traits<DDatabaseType::oracle>
         8.  vendor_traits<DDatabaseType::redis>
         9.  vendor_traits<DDatabaseType::mssql>
         10. vendor_traits<DDatabaseType::neo4j>
2.  CONNECTION TEMPLATE
    -------------------
    1.  The template
         1.  DConnectionTemplate
*/

#ifndef DJINTERP_DB_DATABASE_CONNECTION_TEMPLATE_HPP
#define DJINTERP_DB_DATABASE_CONNECTION_TEMPLATE_HPP 1

// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "./database.hpp"             // vendor_traits, DConnection,
                                      // DConnectionConfig
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t


// forward declarations
// the C layers' connection handles, as their headers declare them: SQLite's
// own, the MariaDB layer's, libpq's PGconn, the MongoDB layer's, the Neo4j
// layer's
struct sqlite3;
struct dj_mariadb;
struct pg_conn;
struct dj_mongodb;
struct dj_neo4j;

NS_DJINTERP
NS_DB


//==============================================================================
// 1.  VENDOR TRAITS
//==============================================================================
// The primary template, in database.hpp, describes an unknown vendor; each
// specialization here describes one, for DConnectionTemplate to carry.

// 1.1    Shared
//------------------------------------------------------------------------------
// 1.1.1
// internal::vendor_traits_info
//   trait: get_info() for a vendor_traits specialization Traits, read from
// its constants, which every specialization would otherwise restate.
NS_INTERNAL

    template<typename Traits>
    struct vendor_traits_info
    {
        static
        DVendorInfo get_info()
        {
            DVendorInfo info;

            info.m_type          = Traits::db_type;
            info.m_name          = Traits::name;
            info.m_display_name  = Traits::display_name;
            info.m_default_port  = Traits::default_port;
            info.m_is_relational = Traits::is_relational;
            info.m_is_embedded   = Traits::is_embedded;
            info.m_supports_ssl  = Traits::supports_ssl;

            return info;
        }
    };

NS_END  // internal

// 1.2    Vendors
//------------------------------------------------------------------------------
// 1.2.1
// vendor_traits<DDatabaseType::mariadb>
//   trait: MariaDB, through the MariaDB layer's connection.
template<>
struct vendor_traits<DDatabaseType::mariadb>
    : internal::vendor_traits_info<vendor_traits<DDatabaseType::mariadb>>
{
    using native_handle_type = struct ::dj_mariadb*;

    static constexpr DDatabaseType    db_type       = DDatabaseType::mariadb;
    static constexpr re_std::uint16_t default_port  = 3306;
    static constexpr const char*      name          = "mariadb";
    static constexpr const char*      display_name  = "MariaDB";
    static constexpr bool             is_relational = true;
    static constexpr bool             is_embedded   = false;
    static constexpr bool             supports_ssl  = true;

    static
    DConnectionConfig make_default_config()
    {
        DConnectionConfig config;

        config.m_host    = "localhost";
        config.m_port    = default_port;
        config.m_charset = "utf8mb4";

        return config;
    }
};

// 1.2.2
// vendor_traits<DDatabaseType::mysql>
//   trait: Oracle's MySQL, through the MariaDB layer's connection, which
// serves both servers.
template<>
struct vendor_traits<DDatabaseType::mysql>
    : internal::vendor_traits_info<vendor_traits<DDatabaseType::mysql>>
{
    using native_handle_type = struct ::dj_mariadb*;

    static constexpr DDatabaseType    db_type       = DDatabaseType::mysql;
    static constexpr re_std::uint16_t default_port  = 3306;
    static constexpr const char*      name          = "mysql";
    static constexpr const char*      display_name  = "MySQL";
    static constexpr bool             is_relational = true;
    static constexpr bool             is_embedded   = false;
    static constexpr bool             supports_ssl  = true;

    static
    DConnectionConfig make_default_config()
    {
        DConnectionConfig config;

        config.m_host    = "localhost";
        config.m_port    = default_port;
        config.m_charset = "utf8mb4";

        return config;
    }
};

// 1.2.3
// vendor_traits<DDatabaseType::postgresql>
//   trait: PostgreSQL, through libpq's own connection.
template<>
struct vendor_traits<DDatabaseType::postgresql>
    : internal::vendor_traits_info<vendor_traits<DDatabaseType::postgresql>>
{
    using native_handle_type = struct ::pg_conn*;

    static constexpr DDatabaseType    db_type       = DDatabaseType::postgresql;
    static constexpr re_std::uint16_t default_port  = 5432;
    static constexpr const char*      name          = "postgresql";
    static constexpr const char*      display_name  = "PostgreSQL";
    static constexpr bool             is_relational = true;
    static constexpr bool             is_embedded   = false;
    static constexpr bool             supports_ssl  = true;

    static
    DConnectionConfig make_default_config()
    {
        DConnectionConfig config;

        config.m_host   = "localhost";
        config.m_port   = default_port;
        config.m_schema = "public";

        return config;
    }
};

// 1.2.4
// vendor_traits<DDatabaseType::sqlite>
//   trait: SQLite, through SQLite's own connection; the configuration's
// `database` is the file.
template<>
struct vendor_traits<DDatabaseType::sqlite>
    : internal::vendor_traits_info<vendor_traits<DDatabaseType::sqlite>>
{
    using native_handle_type = struct ::sqlite3*;

    static constexpr DDatabaseType    db_type       = DDatabaseType::sqlite;
    static constexpr re_std::uint16_t default_port  = 0;
    static constexpr const char*      name          = "sqlite";
    static constexpr const char*      display_name  = "SQLite";
    static constexpr bool             is_relational = true;
    static constexpr bool             is_embedded   = true;
    static constexpr bool             supports_ssl  = false;

    static
    DConnectionConfig make_default_config()
    {
        DConnectionConfig config;

        config.m_host = "";
        config.m_port = 0;

        return config;
    }
};

// 1.2.5
// vendor_traits<DDatabaseType::mongodb>
//   trait: MongoDB, through the layer's handle around the driver's client.
template<>
struct vendor_traits<DDatabaseType::mongodb>
    : internal::vendor_traits_info<vendor_traits<DDatabaseType::mongodb>>
{
    using native_handle_type = struct ::dj_mongodb*;

    static constexpr DDatabaseType    db_type       = DDatabaseType::mongodb;
    static constexpr re_std::uint16_t default_port  = 27017;
    static constexpr const char*      name          = "mongodb";
    static constexpr const char*      display_name  = "MongoDB";
    static constexpr bool             is_relational = false;
    static constexpr bool             is_embedded   = false;
    static constexpr bool             supports_ssl  = true;

    static
    DConnectionConfig make_default_config()
    {
        DConnectionConfig config;

        config.m_host = "localhost";
        config.m_port = default_port;

        return config;
    }
};

// 1.2.6
// vendor_traits<DDatabaseType::arangodb>
//   trait: ArangoDB; no layer stands behind it yet.
template<>
struct vendor_traits<DDatabaseType::arangodb>
    : internal::vendor_traits_info<vendor_traits<DDatabaseType::arangodb>>
{
    using native_handle_type = void*;

    static constexpr DDatabaseType    db_type       = DDatabaseType::arangodb;
    static constexpr re_std::uint16_t default_port  = 8529;
    static constexpr const char*      name          = "arangodb";
    static constexpr const char*      display_name  = "ArangoDB";
    static constexpr bool             is_relational = false;
    static constexpr bool             is_embedded   = false;
    static constexpr bool             supports_ssl  = true;

    static
    DConnectionConfig make_default_config()
    {
        DConnectionConfig config;

        config.m_host     = "localhost";
        config.m_port     = default_port;
        config.m_database = "_system";

        return config;
    }
};

// 1.2.7
// vendor_traits<DDatabaseType::oracle>
//   trait: Oracle Database; no layer stands behind it yet.
template<>
struct vendor_traits<DDatabaseType::oracle>
    : internal::vendor_traits_info<vendor_traits<DDatabaseType::oracle>>
{
    using native_handle_type = void*;

    static constexpr DDatabaseType    db_type       = DDatabaseType::oracle;
    static constexpr re_std::uint16_t default_port  = 1521;
    static constexpr const char*      name          = "oracle";
    static constexpr const char*      display_name  = "Oracle Database";
    static constexpr bool             is_relational = true;
    static constexpr bool             is_embedded   = false;
    static constexpr bool             supports_ssl  = true;

    static
    DConnectionConfig make_default_config()
    {
        DConnectionConfig config;

        config.m_host = "localhost";
        config.m_port = default_port;

        return config;
    }
};

// 1.2.8
// vendor_traits<DDatabaseType::redis>
//   trait: Redis; no layer stands behind it yet.
template<>
struct vendor_traits<DDatabaseType::redis>
    : internal::vendor_traits_info<vendor_traits<DDatabaseType::redis>>
{
    using native_handle_type = void*;

    static constexpr DDatabaseType    db_type       = DDatabaseType::redis;
    static constexpr re_std::uint16_t default_port  = 6379;
    static constexpr const char*      name          = "redis";
    static constexpr const char*      display_name  = "Redis";
    static constexpr bool             is_relational = false;
    static constexpr bool             is_embedded   = false;
    static constexpr bool             supports_ssl  = true;

    static
    DConnectionConfig make_default_config()
    {
        DConnectionConfig config;

        config.m_host     = "localhost";
        config.m_port     = default_port;
        config.m_database = "0";

        return config;
    }
};

// 1.2.9
// vendor_traits<DDatabaseType::mssql>
//   trait: Microsoft SQL Server; reserved, as DDatabaseType says.
template<>
struct vendor_traits<DDatabaseType::mssql>
    : internal::vendor_traits_info<vendor_traits<DDatabaseType::mssql>>
{
    using native_handle_type = void*;

    static constexpr DDatabaseType    db_type       = DDatabaseType::mssql;
    static constexpr re_std::uint16_t default_port  = 1433;
    static constexpr const char*      name          = "mssql";
    static constexpr const char*      display_name  = "Microsoft SQL Server";
    static constexpr bool             is_relational = true;
    static constexpr bool             is_embedded   = false;
    static constexpr bool             supports_ssl  = true;

    static
    DConnectionConfig make_default_config()
    {
        DConnectionConfig config;

        config.m_host   = "localhost";
        config.m_port   = default_port;
        config.m_schema = "dbo";

        return config;
    }
};

// 1.2.10
// vendor_traits<DDatabaseType::neo4j>
//   trait: Neo4j, through the layer's own client.
template<>
struct vendor_traits<DDatabaseType::neo4j>
    : internal::vendor_traits_info<vendor_traits<DDatabaseType::neo4j>>
{
    using native_handle_type = struct ::dj_neo4j*;

    static constexpr DDatabaseType    db_type       = DDatabaseType::neo4j;
    static constexpr re_std::uint16_t default_port  = 7687;
    static constexpr const char*      name          = "neo4j";
    static constexpr const char*      display_name  = "Neo4j";
    static constexpr bool             is_relational = false;
    static constexpr bool             is_embedded   = false;
    static constexpr bool             supports_ssl  = true;

    static
    DConnectionConfig make_default_config()
    {
        DConnectionConfig config;

        config.m_host = "localhost";
        config.m_port = default_port;

        return config;
    }
};


//==============================================================================
// 2.  CONNECTION TEMPLATE
//==============================================================================

// 2.1    The template
//------------------------------------------------------------------------------
// 2.1.1
// DConnectionTemplate
//   class template: DConnection<Derived> with a vendor's traits: its
// metadata at compile time, its default configuration, and its native
// handle. Derived lends the handle through native_handle_impl(), which
// returns native_handle_type, and is needed only where get_native_handle()
// is called. Made with no configuration, a connection has the vendor's
// defaults; made with one, the vendor's port where it names none. Not
// copyable; movable.
template<typename      Derived,
         DDatabaseType DbType>
class DConnectionTemplate : public DConnection<Derived>
{
public:
    using traits_type        = vendor_traits<DbType>;
    using native_handle_type = typename traits_type::native_handle_type;
    using base_type          = DConnection<Derived>;

    // db_type
    //   constant: the vendor this connection serves.
    static constexpr DDatabaseType db_type = DbType;

    // vendor metadata - resolved at compile time
    DDatabaseType get_database_type() const noexcept
    {
        return db_type;
    }

    const char* get_vendor_name() const noexcept
    {
        return traits_type::name;
    }

    const char* get_vendor_display_name() const noexcept
    {
        return traits_type::display_name;
    }

    DVendorInfo get_vendor_info() const
    {
        return traits_type::get_info();
    }

    re_std::uint16_t get_default_port() const noexcept
    {
        return traits_type::default_port;
    }

    /**
     * @brief Lends the connection's native handle, for calls of the C layer
     *        or of the client itself.
     *
     * @return the handle, or `NULL` while the connection is closed; it stays
     *         the connection's, and is invalid once the connection closes.
     */
    native_handle_type get_native_handle() const noexcept
    {
        return static_cast<const Derived&>(*this).native_handle_impl();
    }

    // compile-time vendor queries
    static constexpr
    bool is_relational() noexcept
    {
        return traits_type::is_relational;
    }

    static constexpr
    bool is_embedded() noexcept
    {
        return traits_type::is_embedded;
    }

    static constexpr
    bool vendor_supports_ssl() noexcept
    {
        return traits_type::supports_ssl;
    }

protected:
    DConnectionTemplate()
        : base_type()
    {
        this->m_config = traits_type::make_default_config();
    }

    explicit
    DConnectionTemplate(
        const DConnectionConfig& _config
    )
        : base_type()
    {
        this->m_config = _config;

        // the vendor's port where the configuration names none
        if (this->m_config.m_port == 0)
        {
            this->m_config.m_port = traits_type::default_port;
        }
    }

    ~DConnectionTemplate() = default;

    DConnectionTemplate(
        const DConnectionTemplate& _other
    ) = delete;

    DConnectionTemplate& operator=(
        const DConnectionTemplate& _other
    ) = delete;

    DConnectionTemplate(
        DConnectionTemplate&& _other
    ) noexcept = default;

    DConnectionTemplate& operator=(
        DConnectionTemplate&& _other
    ) noexcept = default;
};

NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_DATABASE_CONNECTION_TEMPLATE_HPP
