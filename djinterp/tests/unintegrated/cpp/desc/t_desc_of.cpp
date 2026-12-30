/*******************************************************************************
* djinterp [desc]                                                  t_desc_of.cpp
*
*   The harness of the C++ faces of desc's describers of filesys's, DTest's,
* db's, db's vendors' and net's types and net's protocols' options
* (cpp/desc/of/filesys_desc.hpp, test_desc.hpp, db_desc.hpp,
* db_vendor_desc.hpp, net_desc.hpp and net_options_desc.hpp), at
* every level from C++98: each
* type's units are its C description and its name is its noun; describe()
* writes what d_desc_units_say writes; facts() reaches the field list, a
* spec's and a list's contents included; a secret shows through the face
* no more than the C describers show it; and the describers' units lay the
* types out as this program does. filesys's headers reach
* memory's, whose variadic macros C++98 has only as an extension: build at
* C++98 with -Wno-variadic-macros beside -pedantic-errors. A standalone
* program, as the other tests not yet in DTest are: it prints a line per
* group and one per failed check, ends with "N checks, M failed", and
* exits 0 only when nothing failed.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/unintegrated/cpp/desc/t_desc_of.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <cstddef>  // NULL
#include <cstdio>   // std::printf
#include <cstring>  // std::strcmp
#include <string>   // std::string
// djinterp
#include "../../../../inc/djinterp/cpp/desc/of/filesys_desc.hpp"      // a face
#include "../../../../inc/djinterp/cpp/desc/of/test_desc.hpp"         // a face
#include "../../../../inc/djinterp/cpp/desc/of/db_desc.hpp"           // a face
#include "../../../../inc/djinterp/cpp/desc/of/db_vendor_desc.hpp"    // a face
#include "../../../../inc/djinterp/cpp/desc/of/net_desc.hpp"          // a face
#include "../../../../inc/djinterp/cpp/desc/of/net_options_desc.hpp"  // a face
#include "../../../../inc/djinterp/cpp/desc/of/container_desc.hpp"    // a face
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // uint32_t


unsigned long g_checks   = 0;
unsigned long g_failures = 0;

/**
 * @brief Counts one check, and prints it when it failed.
 *
 * @param[in] _passed      the check's outcome.
 * @param[in] _line        its line.
 * @param[in] _expression  the expression checked, as written.
 */
static
void
d_tests_check(
    bool        _passed,
    int         _line,
    const char* _expression
)
{
    ++g_checks;

    // a check that fails: counted
    if (!_passed)
    {
        ++g_failures;
        std::printf("    FAILED line %d: %s\n",
                    _line,
                    _expression);
    }

    return;
}

// D_TESTS_CHECK
//   macro: one check: counts it, and prints the expression and line on
// failure.
#define D_TESTS_CHECK(e)                                                       \
    d_tests_check((e),                                                         \
                  __LINE__,                                                    \
                  #e)

/**
 * @brief A machine's fact operation that counts the facts.
 *
 * @param[in,out] _context  the count, an unsigned long.
 * @param[in]     _fact     the fact, unread.
 * @return 0, always: go on.
 */
extern "C"
int
d_tests_count_fact(
    void*                      _context,
    const struct dj_desc_fact* _fact
)
{
    (void)_fact;
    ++*static_cast<unsigned long*>(_context);

    return 0;
}

/**
 * @brief What d_desc_units_say writes of an object at a ring, in every
 *        layer, as a string: what describe() is checked against.
 *
 * @param[in] _type    the object's description.
 * @param[in] _object  the object.
 * @param[in] _ring    the ring.
 * @return the words, cut at 320 bytes.
 */
static
std::string
d_tests_said(
    const struct dj_desc_type* _type,
    const void*                _object,
    uint32_t                   _ring
)
{
    char                  room[320] = {};
    struct dj_desc_buffer buffer = {};

    d_desc_buffer_init(&buffer,
                       room,
                       sizeof(room));
    (void)d_desc_units_say(_type,
                           _object,
                           _ring,
                           D_DESC_LAYERS_ALL,
                           0u,
                           d_desc_put_buffer,
                           &buffer);

    return std::string(room);
}

#if D_CFG_DESC_FACTS
/**
 * @brief How many facts d_desc_facts gives of an object: what facts() is
 *        checked against.
 *
 * @param[in] _type    the object's description.
 * @param[in] _object  the object.
 * @return the count, or 0 when d_desc_facts fails.
 */
static
unsigned long
d_tests_fact_count(
    const struct dj_desc_type* _type,
    const void*                _object
)
{
    static const struct dj_desc_machine machine =
        { NULL, d_tests_count_fact, NULL, NULL, NULL, NULL, NULL };
    unsigned long       count = 0u;
    struct dj_desc_sink sink = {};

    d_desc_sink_init(&sink,
                     &machine,
                     &count);

    return (d_desc_facts(_type,
                         _object,
                         &sink) == 0) ? count
                                      : 0u;
}
#endif  // D_CFG_DESC_FACTS

/**
 * @brief A spec's one test, which passes.
 *
 * @return true, always.
 */
static
bool
d_tests_pass()
{
    return true;
}

#if D_INTERNAL_DESC_OF_FILESYS
/*
d_tests_filesys
  filesys's face.
  Tests the following:
  - each type's units are its C description, and its name its noun
  - describe() writes what d_desc_units_say writes, in every ring
  - a regular file's line
  - the describers' units lay the types out as this program does
*/
static
void
d_tests_filesys()
{
    using djinterp::desc::describe;
    using djinterp::desc::type_name;
    using djinterp::desc::units;

    struct dj_stat32_t    status = {};
    struct dj_file_notice notice = {};

    std::printf("  filesys: units, names and describe()\n");
    status.st_size  = 64u;
    status.st_mode  = 0100640u;
    status.st_nlink = 1u;
    notice.level    = D_FILE_NOTIFY_WARN;
    notice.error    = 0;
    notice.function = "d_file_open_stream";
    notice.path     = NULL;
    notice.message  = "setvbuf declined";
    D_TESTS_CHECK(&units<dj_stat32_t>::type() == &dj_desc_type_dj_stat32_t);
    D_TESTS_CHECK(&units<dj_file_notice>::type() ==
                  D_DESC_OF(dj_file_notice));
    D_TESTS_CHECK(std::strcmp(type_name<dj_dirent32_t>::text(),
                              "directory entry") == 0);
    // each ring
    for (uint32_t ring = D_DESC_RING_NAME;
         ring <= D_DESC_RING_DETAILED;
         ++ring)
    {
        D_TESTS_CHECK(describe(status,
                               ring,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_stat32_t),
                                   &status,
                                   ring));
        D_TESTS_CHECK(describe(notice,
                               ring,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_file_notice),
                                   &notice,
                                   ring));
    }
#if ( (D_CFG_DESC_UNITS)     &&                                                \
      (D_CFG_DESC_ARTICLES)  &&                                                \
      (D_CFG_DESC_RING_MAX >= 1) )
    D_TESTS_CHECK(describe(status,
                           D_DESC_RING_LINE,
                           D_DESC_LAYERS_ALL) ==
                  "a regular file with 64 bytes");
#endif
    D_TESTS_CHECK(d_desc_of_filesys_agrees(NULL) == 1);

    return;
}
#endif  // D_INTERNAL_DESC_OF_FILESYS

#if D_INTERNAL_DESC_OF_TEST
/*
d_tests_dtest
  DTest's face.
  Tests the following:
  - each type's units are its C description, and its name its noun
  - describe() writes what d_desc_units_say writes, in every ring
  - a summary's line
  - facts() reaches the field list, a spec's contents included
  - the describers' units lay the types out as this program does
*/
static
void
d_tests_dtest()
{
    using djinterp::desc::describe;
    using djinterp::desc::type_name;
    using djinterp::desc::units;

    // every field given, the hooks none and the time limit the run's
    static const struct dj_test_case_spec   cases[] =
        { { "d_tests_pass", "#1: it passes", d_tests_pass, 0ul, NULL, NULL,
        __FILE__, __LINE__ } };
    static const struct dj_test_block_spec  blocks[] =
        { { "only", "the one block", cases, 1u, NULL, NULL, NULL, NULL,
        NULL } };
    static const struct dj_test_module_spec module =
        { "harness", "the harness's spec", blocks, 1u, NULL, NULL, NULL };
    struct dj_test_summary summary = {};

    std::printf("  DTest: units, names, describe() and facts()\n");
    summary.modules = 1u;
    summary.tests   = 2u;
    summary.checks  = 9u;
    D_TESTS_CHECK(&units<dj_test_summary>::type() ==
                  &dj_desc_type_dj_test_summary);
    D_TESTS_CHECK(std::strcmp(type_name<dj_test_case_spec>::text(),
                              "test") == 0);
    // each ring
    for (uint32_t ring = D_DESC_RING_NAME;
         ring <= D_DESC_RING_DETAILED;
         ++ring)
    {
        D_TESTS_CHECK(describe(summary,
                               ring,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_test_summary),
                                   &summary,
                                   ring));
        D_TESTS_CHECK(describe(module,
                               ring,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_test_module_spec),
                                   &module,
                                   ring));
    }
#if ( (D_CFG_DESC_UNITS)     &&                                                \
      (D_CFG_DESC_ARTICLES)  &&                                                \
      (D_CFG_DESC_RING_MAX >= 1) )
    D_TESTS_CHECK(describe(summary,
                           D_DESC_RING_LINE,
                           D_DESC_LAYERS_ALL) ==
                  "a passing test summary with 2 tests and 9 checks");
#endif
#if D_CFG_DESC_FACTS
    {
        static const struct dj_desc_machine machine =
            { NULL, d_tests_count_fact, NULL, NULL, NULL, NULL, NULL };
        unsigned long       count = 0u;
        struct dj_desc_sink sink = {};

        // the module's type and four fields; the block's type and three
        // fields, a level down; the block's one test, a level further
        d_desc_sink_init(&sink,
                         &machine,
                         &count);
        D_TESTS_CHECK(djinterp::desc::facts(module,
                                            &sink) == 0);
        D_TESTS_CHECK(count == 10u);
    }
#endif
    D_TESTS_CHECK(d_desc_of_test_agrees(NULL) == 1);

    return;
}
#endif  // D_INTERNAL_DESC_OF_TEST

#if D_INTERNAL_DESC_OF_DB
/*
d_tests_db
  db's face.
  Tests the following:
  - each type's units are its C description, and its name its noun
  - describe() writes what d_desc_units_say writes, in every ring
  - a wait's line
  - facts() reaches a name list's names, as d_desc_facts does
  - the describers' units lay the types out as this program does
*/
static
void
d_tests_db()
{
    using djinterp::desc::describe;
    using djinterp::desc::type_name;
    using djinterp::desc::units;

    static char             first[]  = "id";
    static char             second[] = "email";
    static char*            names[]  = { first, second, NULL };
    struct dj_db_column     column   = {};
    struct dj_db_pending    pending  = {};
    struct dj_db_name_list  list     = {};

    std::printf("  db: units, names, describe() and facts()\n");
    column.name    = "email";
    column.type    = D_DB_TYPE_STRING;
    column.flags   = (D_DB_COLUMN_NOT_NULL | D_DB_COLUMN_UNIQUE);
    pending.events = (D_DB_WAIT_READ | D_DB_WAIT_WRITE);
    list.count     = 2u;
    list.names     = names;
    D_TESTS_CHECK(&units<dj_db_column>::type() ==
                  &dj_desc_type_dj_db_column);
    D_TESTS_CHECK(&units<dj_db_name_list>::type() ==
                  D_DESC_OF(dj_db_name_list));
    D_TESTS_CHECK(std::strcmp(type_name<dj_db_pending>::text(),
                              "database wait") == 0);
    // each ring
    for (uint32_t ring = D_DESC_RING_NAME;
         ring <= D_DESC_RING_DETAILED;
         ++ring)
    {
        D_TESTS_CHECK(describe(column,
                               ring,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_db_column),
                                   &column,
                                   ring));
        D_TESTS_CHECK(describe(pending,
                               ring,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_db_pending),
                                   &pending,
                                   ring));
        D_TESTS_CHECK(describe(list,
                               ring,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_db_name_list),
                                   &list,
                                   ring));
    }
#if ( (D_CFG_DESC_UNITS)     &&                                                \
      (D_CFG_DESC_ARTICLES)  &&                                                \
      (D_CFG_DESC_RING_MAX >= 1) )
    D_TESTS_CHECK(describe(pending,
                           D_DESC_RING_LINE,
                           D_DESC_LAYERS_ALL) ==
                  "a database wait to read or write");
#endif
#if D_CFG_DESC_FACTS
    {
        static const struct dj_desc_machine machine =
            { NULL, d_tests_count_fact, NULL, NULL, NULL, NULL, NULL };
        unsigned long       count = 0u;
        struct dj_desc_sink sink = {};

        // the list's own facts and its two names, a level down
        d_desc_sink_init(&sink,
                         &machine,
                         &count);
        D_TESTS_CHECK(djinterp::desc::facts(list,
                                            &sink) == 0);
        D_TESTS_CHECK(count == d_tests_fact_count(D_DESC_OF(dj_db_name_list),
                                                  &list));
        D_TESTS_CHECK(count > 2u);
    }
#endif
    D_TESTS_CHECK(d_desc_of_db_agrees(NULL) == 1);

    return;
}
#endif  // D_INTERNAL_DESC_OF_DB

#if D_INTERNAL_DESC_OF_DB_VENDORS
/*
d_tests_db_vendor
  db's vendors' face.
  Tests the following:
  - each type's units are its C description, and its name its noun
  - describe() writes what d_desc_units_say writes, in every ring
  - a PostgreSQL connection's line, and a Neo4j statement's
  - a password shows through the face only where the build shows secrets
    (D_CFG_DESC_OF_DB_SECRETS 2)
  - the describers' units lay the types out as this program does
*/
static
void
d_tests_db_vendor()
{
    using djinterp::desc::describe;
    using djinterp::desc::type_name;
    using djinterp::desc::units;

    struct dj_postgres_options options = {};
    struct dj_mariadb_setting  setting = {};
    std::string                detail;

    std::printf("  db's vendors: units, names, describe() and secrets\n");
    options.host     = "db.example";
    options.user     = "app";
    options.password = "hunter2";
    options.database = "shop";
    options.port     = 5433u;
    setting.name     = D_MARIADB_SETTING_READ_TIMEOUT;
    setting.number   = 30ul;
    D_TESTS_CHECK(&units<dj_postgres_options>::type() ==
                  &dj_desc_type_dj_postgres_options);
    D_TESTS_CHECK(&units<dj_mariadb_setting>::type() ==
                  D_DESC_OF(dj_mariadb_setting));
    D_TESTS_CHECK(std::strcmp(type_name<dj_mongodb_options>::text(),
                              "MongoDB connection options") == 0);
    D_TESTS_CHECK(&units<dj_neo4j_setting>::type() ==
                  D_DESC_OF(dj_neo4j_setting));
    D_TESTS_CHECK(&units<dj_neo4j_transaction_options>::type() ==
                  D_DESC_OF(dj_neo4j_transaction_options));
    D_TESTS_CHECK(std::strcmp(type_name<dj_neo4j_options>::text(),
                              "Neo4j connection options") == 0);
    // each ring
    for (uint32_t ring = D_DESC_RING_NAME;
         ring <= D_DESC_RING_DETAILED;
         ++ring)
    {
        D_TESTS_CHECK(describe(options,
                               ring,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_postgres_options),
                                   &options,
                                   ring));
        D_TESTS_CHECK(describe(setting,
                               ring,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_mariadb_setting),
                                   &setting,
                                   ring));
    }
#if ( (D_CFG_DESC_UNITS)     &&                                                \
      (D_CFG_DESC_ARTICLES)  &&                                                \
      (D_CFG_DESC_RING_MAX >= 1) )
    D_TESTS_CHECK(describe(options,
                           D_DESC_RING_LINE,
                           D_DESC_LAYERS_ALL) ==
                  "a PostgreSQL connection to db.example, with user app and "
                  "a password");
#if D_DB_VENDOR_DESC_COUNTS_BUILT
    {
        struct dj_neo4j_summary summary = {};

        summary.type                   = D_NEO4J_QUERY_WRITE;
        summary.counters.nodes_created = 1;
        D_TESTS_CHECK(describe(summary,
                               D_DESC_RING_LINE,
                               D_DESC_LAYERS_ALL) ==
                      "a Neo4j write statement with 1 node created");
        D_TESTS_CHECK(describe(summary.counters,
                               D_DESC_RING_LINE,
                               D_DESC_LAYERS_ALL) ==
                      "a Neo4j statement with 1 node created");
    }
#endif
#endif
    detail = describe(options,
                      D_DESC_RING_DETAILED,
                      D_DESC_LAYERS_ALL);
#if ( (D_CFG_DESC_OF_DB_SECRETS == 2)  &&                                      \
      (D_CFG_DESC_UNITS)               &&                                      \
      (D_CFG_DESC_RING_MAX == 3)       &&                                      \
      (D_CFG_DESC_LAYERS_BUILT == 0x1FF) )
    D_TESTS_CHECK(detail.find("hunter2") != std::string::npos);
#else
    D_TESTS_CHECK(detail.find("hunter2") == std::string::npos);
#endif
    D_TESTS_CHECK(d_desc_of_db_vendor_agrees(NULL) == 1);

    return;
}
#endif  // D_INTERNAL_DESC_OF_DB_VENDORS

#if D_INTERNAL_DESC_OF_NET
/*
d_tests_net
  net's face.
  Tests the following:
  - each type's units are its C description, and its name its noun
  - describe() writes what d_desc_units_say writes, in every ring
  - an endpoint's line
  - a URL's password shows through the face only where the build shows
    secrets (D_CFG_DESC_OF_NET_SECRETS 2)
  - the describers' units lay the types out as this program does
*/
static
void
d_tests_net()
{
    using djinterp::desc::describe;
    using djinterp::desc::type_name;
    using djinterp::desc::units;

    static const char       reference[] = "https://app:hunter2@db.example/";
    struct dj_net_endpoint  endpoint    = {};
    struct dj_net_ring      ring        = {};
    struct dj_net_url       url         = {};
    struct dj_pack_text     text        = {};
    size_t                  error_at    = 0u;
    std::string             detail;

    std::printf("  net: units, names, describe() and secrets\n");
    endpoint.host[0]  = 'd';
    endpoint.host[1]  = 'b';
    endpoint.port     = 443u;
    endpoint.protocol = D_NET_PROTOCOL_TCP;
    ring.capacity     = 64u;
    ring.size         = 12u;
    text.data         = reference;
    text.length       = sizeof(reference) - 1u;
    D_TESTS_CHECK(d_net_url_parse(text,
                                  &url,
                                  &error_at) == D_NET_URL_OK);
    D_TESTS_CHECK(&units<dj_net_endpoint>::type() ==
                  &dj_desc_type_dj_net_endpoint);
    D_TESTS_CHECK(&units<dj_net_url>::type() == D_DESC_OF(dj_net_url));
    D_TESTS_CHECK(std::strcmp(type_name<dj_net_io_result>::text(),
                              "I/O result") == 0);
    // each ring
    for (uint32_t ring_in = D_DESC_RING_NAME;
         ring_in <= D_DESC_RING_DETAILED;
         ++ring_in)
    {
        D_TESTS_CHECK(describe(endpoint,
                               ring_in,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_net_endpoint),
                                   &endpoint,
                                   ring_in));
        D_TESTS_CHECK(describe(url,
                               ring_in,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_net_url),
                                   &url,
                                   ring_in));
        D_TESTS_CHECK(describe(ring,
                               ring_in,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_net_ring),
                                   &ring,
                                   ring_in));
    }
#if ( (D_CFG_DESC_UNITS)     &&                                                \
      (D_CFG_DESC_ARTICLES)  &&                                                \
      (D_CFG_DESC_RING_MAX >= 1) )
    D_TESTS_CHECK(describe(endpoint,
                           D_DESC_RING_LINE,
                           D_DESC_LAYERS_ALL) ==
                  "a TCP endpoint at db, with port 443");
#endif
    detail = describe(url,
                      D_DESC_RING_DETAILED,
                      D_DESC_LAYERS_ALL);
#if ( (D_CFG_DESC_OF_NET_SECRETS == 2)  &&                                     \
      (D_CFG_DESC_UNITS)                &&                                     \
      (D_CFG_DESC_RING_MAX == 3)        &&                                     \
      (D_CFG_DESC_LAYERS_BUILT == 0x1FF) )
    D_TESTS_CHECK(detail.find("hunter2") != std::string::npos);
#else
    D_TESTS_CHECK(detail.find("hunter2") == std::string::npos);
#endif
    D_TESTS_CHECK(d_desc_of_net_agrees(NULL) == 1);

    return;
}
#endif  // D_INTERNAL_DESC_OF_NET

#if D_INTERNAL_DESC_OF_NET_OPTIONS
/*
d_tests_net_options
  net's protocols' options' face.
  Tests the following:
  - each type's units are its C description, and its name its noun
  - describe() writes what d_desc_units_say writes, in every ring
  - an FTP client's line
  - IMAP's password, and curl's proxy password, show through the face only
    where the build shows secrets (D_CFG_DESC_OF_NET_SECRETS 2)
  - the describers' units lay the types out as this program does
*/
static
void
d_tests_net_options()
{
    using djinterp::desc::describe;
    using djinterp::desc::type_name;
    using djinterp::desc::units;

    struct dj_smtp_client_options        smtp   = {};
    struct dj_smtp_client_attach_options attach = {};
    struct dj_ftp_options                ftp    = {};
    struct dj_curl_options               curl   = {};
    std::string                          detail;

    std::printf("  net's options: units, names, describe() and secrets\n");
    smtp.host          = "mail.example";
    smtp.port          = 587u;
    smtp.security      = D_SMTP_SECURITY_STARTTLS;
    attach.secure      = true;
    ftp.user           = "ann";
    ftp.password       = "hunter2";
    ftp.security       = D_FTP_SECURITY_EXPLICIT;
    curl.timeout_ms    = 1000L;
    curl.verify_tls    = true;
    curl.proxy         = "http://bob:hunter2@proxy.example:3128";
    D_TESTS_CHECK(&units<dj_smtp_client_options>::type() ==
                  &dj_desc_type_dj_smtp_client_options);
    D_TESTS_CHECK(&units<dj_curl_options>::type() ==
                  D_DESC_OF(dj_curl_options));
    D_TESTS_CHECK(std::strcmp(type_name<dj_ftp_options>::text(),
                              "FTP client options") == 0);
    // each ring
    for (uint32_t ring_in = D_DESC_RING_NAME;
         ring_in <= D_DESC_RING_DETAILED;
         ++ring_in)
    {
        D_TESTS_CHECK(describe(smtp,
                               ring_in,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_smtp_client_options),
                                   &smtp,
                                   ring_in));
        D_TESTS_CHECK(describe(attach,
                               ring_in,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_smtp_client_attach_options),
                                   &attach,
                                   ring_in));
        D_TESTS_CHECK(describe(ftp,
                               ring_in,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_ftp_options),
                                   &ftp,
                                   ring_in));
        D_TESTS_CHECK(describe(curl,
                               ring_in,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_curl_options),
                                   &curl,
                                   ring_in));
    }
#if ( (D_CFG_DESC_UNITS)     &&                                                \
      (D_CFG_DESC_ARTICLES)  &&                                                \
      (D_CFG_DESC_RING_MAX >= 1) )
    D_TESTS_CHECK(describe(ftp,
                           D_DESC_RING_LINE,
                           D_DESC_LAYERS_ALL) ==
                  "an FTP connection with user ann, a password and explicit "
                  "TLS");
#endif
#if D_INTERNAL_DESC_OF_NET_IMAP
    {
        struct dj_imap_options imap = {};

        imap.password.data   = "hunter2";
        imap.password.length = 7u;
        detail = describe(imap,
                          D_DESC_RING_DETAILED,
                          D_DESC_LAYERS_ALL);
#if ( (D_CFG_DESC_OF_NET_SECRETS == 2)  &&                                     \
      (D_CFG_DESC_UNITS)                &&                                     \
      (D_CFG_DESC_RING_MAX == 3)        &&                                     \
      (D_CFG_DESC_LAYERS_BUILT == 0x1FF) )
        D_TESTS_CHECK(detail.find("hunter2") != std::string::npos);
#else
        D_TESTS_CHECK(detail.find("hunter2") == std::string::npos);
#endif
    }
#endif
    detail = describe(curl,
                      D_DESC_RING_DETAILED,
                      D_DESC_LAYERS_ALL);
#if ( (D_CFG_DESC_OF_NET_SECRETS == 2)  &&                                     \
      (D_CFG_DESC_UNITS)                &&                                     \
      (D_CFG_DESC_RING_MAX == 3)        &&                                     \
      (D_CFG_DESC_LAYERS_BUILT == 0x1FF) )
    D_TESTS_CHECK(detail.find("hunter2") != std::string::npos);
#else
    D_TESTS_CHECK(detail.find("hunter2") == std::string::npos);
#endif
    D_TESTS_CHECK(d_desc_of_net_options_agrees(NULL) == 1);

    return;
}
#endif  // D_INTERNAL_DESC_OF_NET_OPTIONS

#if D_INTERNAL_DESC_OF_CONTAINER
/*
d_tests_container
  The containers' face.
  Tests the following:
  - each type's units are its C description, and its name its noun
  - describe() writes what d_desc_units_say writes, in every ring
  - the describers' units lay the types out as this program does
*/
static
void
d_tests_container()
{
    using djinterp::desc::describe;
    using djinterp::desc::type_name;
    using djinterp::desc::units;

    struct dj_registry     registry = {};
    struct dj_min_enum_map map      = {};
    struct dj_ptr_vector   vector   = {};

    std::printf("  the containers: units, names and describe()\n");
    registry.count    = 2u;
    registry.capacity = 4u;
    registry.row_size = 16u;
    map.count         = 1u;
    vector.capacity   = 8u;
    D_TESTS_CHECK(&units<dj_registry>::type() ==
                  &dj_desc_type_dj_registry);
    D_TESTS_CHECK(&units<dj_min_enum_map>::type() ==
                  D_DESC_OF(dj_min_enum_map));
    D_TESTS_CHECK(std::strcmp(type_name<dj_ptr_vector>::text(),
                              "pointer vector") == 0);
    // each ring
    for (uint32_t ring_in = D_DESC_RING_NAME;
         ring_in <= D_DESC_RING_DETAILED;
         ++ring_in)
    {
        D_TESTS_CHECK(describe(registry,
                               ring_in,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_registry),
                                   &registry,
                                   ring_in));
        D_TESTS_CHECK(describe(map,
                               ring_in,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_min_enum_map),
                                   &map,
                                   ring_in));
        D_TESTS_CHECK(describe(vector,
                               ring_in,
                               D_DESC_LAYERS_ALL) ==
                      d_tests_said(D_DESC_OF(dj_ptr_vector),
                                   &vector,
                                   ring_in));
    }
    D_TESTS_CHECK(d_desc_of_container_agrees(NULL) == 1);

    return;
}
#endif  // D_INTERNAL_DESC_OF_CONTAINER

/*
main
  Every group, then the count.
*/
int
main()
{
    std::printf("t_desc_of (C++%ld)\n",
                static_cast<long>(__cplusplus));

#if D_INTERNAL_DESC_OF_FILESYS
    d_tests_filesys();
#endif
#if D_INTERNAL_DESC_OF_TEST
    d_tests_dtest();
#endif
#if D_INTERNAL_DESC_OF_DB
    d_tests_db();
#endif
#if D_INTERNAL_DESC_OF_DB_VENDORS
    d_tests_db_vendor();
#endif
#if D_INTERNAL_DESC_OF_NET
    d_tests_net();
#endif
#if D_INTERNAL_DESC_OF_NET_OPTIONS
    d_tests_net_options();
#endif
#if D_INTERNAL_DESC_OF_CONTAINER
    d_tests_container();
#endif
    (void)d_tests_check;
    (void)d_tests_said;
    (void)d_tests_pass;
    (void)d_tests_count_fact;
#if D_CFG_DESC_FACTS
    (void)d_tests_fact_count;
#endif

    std::printf("%lu checks, %lu failed\n",
                g_checks,
                g_failures);

    return (g_failures == 0u) ? 0 : 1;
}
