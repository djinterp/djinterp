/*******************************************************************************
* djinterp [c][config]                                                 dconfig.h
*
*   Configuration umbrella. Including this file resolves the ENTIRE config
* graph up front. Use it when you want cross-cutting deductions applied
* deterministically, or to precompile all configuration into a PCH.
*
*   You do NOT need this for normal use: each module pulls its own
* cfg_<module>.h, which pulls cfg_common.h - so you only pay for the modules
* you include (demand-loading). This umbrella is the opt-in "resolve
* everything" path.
*
*   targets:  no module; a translation unit or a PCH that wants the whole
*             graph resolved includes it once, early
*   requires: cfg_common.h, then every cfg_*.h under config/, each after the
*             configs it depends on
*
*
* path:      /inc/djinterp/config/dconfig.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                                created: TBA
*                                                            revised: 2026.11.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
2.  CROSS-CUTTING DEDUCTIONS
    ------------------------
*/

#ifndef DJINTERP_CONFIG_DCONFIG_H
#define DJINTERP_CONFIG_DCONFIG_H 1

// djinterp
// Root first: user overrides + testing preset + shared helpers.
#include "cfg_common.h"
#include "djinterp/config/env/cfg_env.h"           // env: shared knobs
#include "djinterp/config/env/cfg_env_lang.h"      // env: language
#include "djinterp/config/env/cfg_env_posix.h"     // env: POSIX / XSI
#include "djinterp/config/env/cfg_env_arch.h"      // env: architecture
#include "djinterp/config/env/cfg_env_os.h"        // env: OS
#include "djinterp/config/env/cfg_env_compiler.h"  // env: compiler
#include "djinterp/config/env/cfg_env_build.h"     // env: build type
#include "djinterp/config/env/os/cfg_env_apple.h"  // env: Apple
#include "djinterp/config/env/os/cfg_env_linux.h"  // env: Linux
#include "djinterp/config/env/ui/cfg_env_qt.h"     // env: Qt
#include "djinterp/modules/net/config/env/tls/cfg_env_tls.h" // env: TLS
#include "djinterp/modules/net/config/env/curl/cfg_env_curl.h" // env: curl
#include "djinterp/modules/net/config/env/ssh/cfg_env_ssh.h" // env: SSH
#include "djinterp/modules/net/config/env/imap/cfg_env_imap.h" // env: IMAP
#include "djinterp/config/env/cfg_env_printer.h"  // env: the printer
// env/util: the compression codecs, their link pragmas, the archive formats
#include "djinterp/config/env/util/compress/cfg_env_compress.h"
#include "djinterp/config/env/util/compress/cfg_env_compress_link.h"
#include "djinterp/config/env/util/archive/cfg_env_archive.h"
// env/db: the database family's switches, then each database's
#include "djinterp/modules/db/config/env/cfg_env_db.h"
#include "djinterp/modules/db/config/env/arangodb/cfg_env_arangodb.h"
#include "djinterp/modules/db/config/env/cassandra/cfg_env_cassandra.h"
#include "djinterp/modules/db/config/env/db2/cfg_env_db2.h"
#include "djinterp/modules/db/config/env/dynamodb/cfg_env_dynamodb.h"
#include "djinterp/modules/db/config/env/mariadb/cfg_env_mariadb.h"
#include "djinterp/modules/db/config/env/mongodb/cfg_env_mongodb.h"
#include "djinterp/modules/db/config/env/mysql/cfg_env_mysql.h"
#include "djinterp/modules/db/config/env/oracle/cfg_env_oracle.h"
#include "djinterp/modules/db/config/env/postgres/cfg_env_postgres.h"
#include "djinterp/modules/db/config/env/redis/cfg_env_redis.h"
#include "djinterp/modules/db/config/env/sqlite/cfg_env_sqlite.h"
#include "cfg_qualifiers.h"      // storage / linkage qualifiers
// c/util: the variadic macro limits (compression and archives come later)
#include "djinterp/config/c/util/cfg_dmacro.h"
// c/memory: the shared knobs, the memory source, then each allocator
#include "djinterp/config/c/memory/cfg_mem_common.h"
#include "djinterp/config/c/memory/cfg_mem_source.h"
#include "djinterp/config/c/memory/cfg_arena.h"
#include "djinterp/config/c/memory/cfg_pool.h"
// containers: the C family and its table, the C++ array, the table DSL
#include "djinterp/config/c/container/cfg_container.h"
#include "djinterp/config/c/container/table/cfg_table.h"
#include "djinterp/config/cpp/container/array/cfg_array.h"
#include "djinterp/config/cpp/container/table/cfg_table.h"
// configs that define no knobs yet: the C++ iterators, registries,
// functional, text and sort modules
#include "djinterp/config/cpp/container/iterator/cfg_container_iterator.h"
#include "djinterp/config/cpp/container/registry/cfg_registry.h"
#include "djinterp/config/cpp/functional/cfg_functional.h"
#include "djinterp/config/cpp/text/cfg_text.h"
#include "djinterp/config/cpp/util/sort/cfg_sort.h"
// c/event: the shared knobs, then each part's
#include "djinterp/config/c/event/cfg_event_common.h"
#include "djinterp/config/c/event/cfg_event.h"
#include "djinterp/config/c/event/cfg_event_dispatcher.h"
#include "djinterp/config/c/event/cfg_event_handler.h"
#include "djinterp/config/c/event/cfg_event_registry.h"
#include "djinterp/config/c/event/cfg_event_table.h"
// c/filesys: the shared knobs, then each operation's
#include "djinterp/config/c/filesys/cfg_file_common.h"
#include "djinterp/config/c/filesys/cfg_file_desc.h"
#include "djinterp/config/c/filesys/cfg_file_dir.h"
#include "djinterp/config/c/filesys/cfg_file_io.h"
#include "djinterp/config/c/filesys/cfg_file_link.h"
#include "djinterp/config/c/filesys/cfg_file_lock.h"
#include "djinterp/config/c/filesys/cfg_file_open.h"
#include "djinterp/config/c/filesys/cfg_file_ops.h"
#include "djinterp/config/c/filesys/cfg_file_path.h"
#include "djinterp/config/c/filesys/cfg_file_pipe.h"
#include "djinterp/config/c/filesys/cfg_file_seek.h"
#include "djinterp/config/c/filesys/cfg_file_space.h"
#include "djinterp/config/c/filesys/cfg_file_stat.h"
#include "djinterp/config/c/filesys/cfg_file_sync.h"
#include "djinterp/config/c/filesys/cfg_file_temp.h"
// C++ filesys: the path, and the file tree
#include "djinterp/config/cpp/filesys/cfg_file_path.h"
#include "djinterp/config/cpp/container/tree/file/cfg_filesys.h"
// c/util/ostream: the output stream, after filesys (its file backend),
// then text's template formatter over it
#include "djinterp/config/c/util/ostream/cfg_ostream.h"
#include "djinterp/config/c/text/cfg_ostream_template.h"
#include "djinterp/config/c/text/cfg_ostream_format.h"
// options: the C environment source, then the C++ options
#include "djinterp/config/c/option/cfg_option_env.h"
#include "djinterp/config/cpp/option/cfg_option.h"
// output packaging: the library's, then DTest's over it
#include "djinterp/config/cpp/util/output/cfg_output_packaging.h"
#include "djinterp/modules/test/config/cpp/cfg_test_options.h"
// modules/test/c: the object and its parts (the printer comes later)
#include "djinterp/modules/test/config/c/cfg_test_object.h"
#include "djinterp/modules/test/config/c/cfg_test_metadata.h"
#include "djinterp/modules/test/config/c/cfg_test_event.h"
#include "djinterp/modules/test/config/c/cfg_test_counter.h"
#include "djinterp/modules/test/config/c/cfg_test_parity.h"
#include "djinterp/modules/test/config/c/cfg_test.h"
// parse: the substrate, the argument parser, the command-line kit, then
// parser generation, after parse
#include "djinterp/modules/parse/config/c/cfg_parse.h"
#include "djinterp/modules/parse/config/c/cli/arg_parser/cfg_arg_parser.h"
#include "djinterp/config/tools/cli/cfg_cli.h"
#include "djinterp/modules/parsegen/config/c/cfg_parsegen.h"
// tools: bitwisedom
#include "djinterp/config/tools/bitwisedom/cfg_bitwisedom.h"
// modules/math/c: the generic value's boxes, then the wide integer's
#include "djinterp/modules/math/config/c/cfg_value.h"       // boxed holders
#include "djinterp/modules/math/config/c/cfg_value_wide.h"  // wide integer
// modules/math/c: the fixed-size matrices' solve
#include "djinterp/modules/math/config/c/cfg_mat.h"         // its refinement
// modules/math/cpp: the expression language's compiled terms
#include "djinterp/modules/math/config/cpp/expr/cfg_expr.h"  // a run's stack
// modules/wasm/c: a wasm32 module's knobs (its C library, reals and memory)
#include "djinterp/modules/wasm/config/c/cfg_wasm.h"  // wasm module
// net: the foundation, then the bindings, kernels and transports
#include "djinterp/modules/net/config/c/cfg_net.h"            // foundation
#include "djinterp/modules/net/config/c/curl/cfg_curl.h"      // libcurl
#include "djinterp/modules/net/config/c/pop/cfg_pop.h"        // POP3
#include "djinterp/modules/net/config/c/ssh/cfg_ssh.h"        // SSH
#include "djinterp/modules/net/config/c/tls/cfg_tls.h"        // TLS
#include "djinterp/modules/net/config/c/starttls/cfg_starttls.h"  // STARTTLS
#include "djinterp/modules/net/config/c/tcp/cfg_tcp.h"        // TCP transport
#include "djinterp/modules/net/config/c/http/cfg_http.h"      // HTTP
#include "djinterp/modules/net/config/c/ftp/cfg_ftp.h"        // FTP
#include "djinterp/modules/net/config/c/sftp/cfg_sftp.h"      // SFTP
// compression and archives include the platform's headers,
// so they come after every config whose answer turns on what a unit included
// first (cfg_file_common.h's path limits, cfg_mem_source.h's aligned API):
// those resolve here as they do on their own
#include "djinterp/config/c/util/compress/cfg_compress.h"
#include "djinterp/config/c/util/archive/cfg_archive.h"
// the SQLite layer, after env's SQLite config: resolving everything leaves
// D_CFG_ENV_USING_SQLITE as env's config decided it, off unless set
#include "djinterp/modules/db/config/c/sqlite/cfg_sqlite_common.h"  // SQLite layer
#include "djinterp/modules/db/config/c/sqlite/cfg_sqlite_connection.h"  // its opens
// the MariaDB/MySQL layer, likewise after env's MariaDB config, which leaves
// D_CFG_ENV_USING_MARIADB off unless set
#include "djinterp/modules/db/config/c/mariadb/cfg_mariadb_common.h"  // MariaDB layer
#include "djinterp/modules/db/config/c/mariadb/cfg_mariadb_connection.h"  // connects
// the PostgreSQL layer, likewise after env's PostgreSQL config, which leaves
// D_CFG_ENV_USING_POSTGRESQL off unless set
#include "djinterp/modules/db/config/c/postgres/cfg_postgres_common.h"  // PostgreSQL
#include "djinterp/modules/db/config/c/postgres/cfg_postgres_connection.h"  // connects
// the MongoDB layer, likewise after env's MongoDB config, which leaves
// D_CFG_ENV_USING_MONGODB off unless set
#include "djinterp/modules/db/config/c/mongodb/cfg_mongodb_common.h"  // MongoDB layer
#include "djinterp/modules/db/config/c/mongodb/cfg_mongodb_connection.h"  // connects
// what db gives the log: a vendor's message, or none
#include "djinterp/modules/db/config/c/cfg_db_log.h"  // db's records
// the layers' C++ faces, which read nothing above
#include "djinterp/modules/db/config/cpp/cfg_db_face.h"  // the faces' format check
// #include "<path>/cfg_<sub>.h"  // <- add future subframeworks here


//==============================================================================
// 2.  CROSS-CUTTING DEDUCTIONS
//==============================================================================
//   Long-range propagation that demand-loading cannot order correctly belongs
// here (module A influencing an otherwise-unrelated module B). Every rule is
// #ifndef-guarded so explicit user overrides still win. Example:
//
//     #if D_CFG_IS_ON(D_CFG_FOO_ADVANCED)
//     #  ifndef D_CFG_BAR_BACKEND
//     #    define D_CFG_BAR_BACKEND 1
//     #  endif
//     #endif
//
//   (none defined yet)


#endif  // DJINTERP_CONFIG_DCONFIG_H
