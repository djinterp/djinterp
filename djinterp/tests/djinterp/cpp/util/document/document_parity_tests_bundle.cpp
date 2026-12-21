/*******************************************************************************
* djinterp [utility]                            document_parity_tests_bundle.cpp
*
*   The document bundle and output packaging in C, document_bundle.h and
* output_packaging.h, against the C++ they port. Bundles made at random from
* a fixed seed - none to four documents of any bytes, NULs among them, under
* names and extensions empty and not - are written under every pack mode,
* every codec and every container, those this build cannot make among them,
* with the default naming and a caller's, and containers of three names; a
* sink of each tier that records every name and byte it is handed gives one
* record, and both writes one answer, with each producer called once. Both
* write the same files to disk, and both helpers to a buffer give one
* string.
*   Below C++17, the packaging's floor, the groups are skipped.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/document/document_parity_tests_bundle.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "document_parity_tests.hpp"  // the suite's entry points, DTest's face
// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::snprintf
#include <fstream>  // std::ifstream
#include <sstream>  // std::ostringstream
#include <string>   // std::string
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/util/document/document_bundle.h"  // the C bundle
#include "../../../../../inc/djinterp/cpp/util/document/document_bundle.hpp"  // the C++ bundle


// g_bundle_suite
//   the suite being built, for the checks; set by
// d_tests_document_parity_bundle_block.
static dj_test_suite* g_bundle_suite = NULL;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// D_TESTS_DOC_B_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_DOC_B_CHECK(expr)                                              \
    (void)d_test_suite_check(g_bundle_suite, ((expr) ? true : false), #expr,  \
                             __FILE__, __LINE__)

// how many random bundles are written
static const int d_tests_doc_b_rounds = 600;

// what a sink of either tier records: each name and its bytes
typedef std::vector<std::pair<std::string, std::string>> DTestsDocBRecord;

/*
DTestsDocBRandom
  xorshift64: the bundles' source, the same on every platform.
*/
struct DTestsDocBRandom
{
    unsigned long long state;

    unsigned long long next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;

        return state;
    }

    int between(int _low, int _high)
    {
        return _low + static_cast<int>(
            next() % static_cast<unsigned long long>(_high - _low + 1));
    }

    // any bytes, compressible runs among them
    std::string bytes()
    {
        const int   length = between(0, 300);
        std::string b;

        for (int i = 0; i < length; ++i)
        {
            b.push_back((next() % 3u) == 0u
                            ? static_cast<char>(next() & 0xFFu)
                            : 'a');
        }

        return b;
    }
};

/*
DTestsDocBSink
  The C++ sink that records.
*/
class DTestsDocBSink
    : public djinterp::DOutputSink
{
public:
    DTestsDocBRecord record;

    bool write_item(const std::string&         _name,
                    const djinterp::byte_blob& _bytes) override
    {
        record.emplace_back(_name, _bytes);

        return true;
    }
};

/*
d_tests_doc_b_c_take
  The C sink that records.
*/
static int32_t
d_tests_doc_b_c_take(
    void*       _context,
    const char* _name,
    const void* _bytes,
    size_t      _size
)
{
    DTestsDocBRecord* record = static_cast<DTestsDocBRecord*>(_context);

    record->emplace_back(_name,
                         std::string(static_cast<const char*>(_bytes), _size));

    return 1;
}

/*
DTestsDocBDoc
  One document: its name, extension, bytes, and how many times each tier's
producer was called.
*/
struct DTestsDocBDoc
{
    std::string name;
    std::string ext;
    std::string bytes;
    int         cpp_calls;
    int         c_calls;
};

/*
d_tests_doc_b_c_produce
  The C producer: the document's bytes, counted.
*/
static int32_t
d_tests_doc_b_c_produce(
    void*             _context,
    struct dj_string* _out
)
{
    DTestsDocBDoc* doc = static_cast<DTestsDocBDoc*>(_context);

    ++doc->c_calls;

    return (doc->bytes.empty() ||
            d_string_append_buffer(_out, doc->bytes.data(),
                                   doc->bytes.size())) ? 1 : 0;
}

/*
d_tests_doc_b_name
  The caller's naming, in both tiers: index, a dash, name, extension, and
the set's size in brackets.
*/
static std::string
d_tests_doc_b_name(
    const std::string& _name,
    const std::string& _ext,
    std::size_t        _index,
    std::size_t        _total
)
{
    return std::to_string(_index) + "-" + _name + _ext + "[" +
           std::to_string(_total) + "]";
}

/*
d_tests_doc_b_c_naming
  The C naming function, as d_tests_doc_b_name.
*/
static int32_t
d_tests_doc_b_c_naming(
    void*             _context,
    const char*       _name,
    const char*       _ext,
    size_t            _index,
    size_t            _total,
    struct dj_string* _out
)
{
    const std::string name = d_tests_doc_b_name(_name, _ext, _index, _total);

    (void)_context;

    return d_string_append_buffer(_out, name.data(), name.size()) ? 1 : 0;
}

/*
DTestsDocBCase
  One write in both tiers: the bundles, the configurations and the answers.
*/
struct DTestsDocBCase
{
    std::vector<DTestsDocBDoc> docs;
    djinterp::DDocumentBundle  cpp;
    struct dj_doc_bundle       c;
    djinterp::DOutputConfig    cpp_config;
    struct dj_output_config    c_config;
    std::string                archive_name;

    DTestsDocBCase() : docs(), cpp(), c(), cpp_config(), c_config()
    {
        d_doc_bundle_init(&c);
        c_config = d_output_config_init();
    }

    ~DTestsDocBCase()
    {
        d_doc_bundle_free(&c);
    }

    DTestsDocBCase(const DTestsDocBCase&)            = delete;
    DTestsDocBCase& operator=(const DTestsDocBCase&) = delete;

    // a random bundle of at least _least documents, and a configuration,
    // the same in both tiers
    void draw(DTestsDocBRandom& _random, int _least = 0)
    {
        static const char* const names[] = { "report", "index", "a b", "",
                                             "r" };
        static const char* const exts[]  = { ".pdf", ".html", "", ".txt" };
        static const char* const archives[] = { "archive", "", "out" };
        const int count = _random.between(_least, 4);

        docs.resize(static_cast<std::size_t>(count));

        for (DTestsDocBDoc& doc : docs)
        {
            doc.name      = names[_random.next() % 5u];
            doc.ext       = exts[_random.next() % 4u];
            doc.bytes     = _random.bytes();
            doc.cpp_calls = 0;
            doc.c_calls   = 0;
        }

        for (DTestsDocBDoc& doc : docs)
        {
            DTestsDocBDoc* d = &doc;

            cpp.add(doc.name, doc.ext, [d]() -> djinterp::byte_blob
                    {
                        ++d->cpp_calls;

                        return d->bytes;
                    });
            (void)d_doc_bundle_add(&c, doc.name.c_str(), doc.ext.c_str(),
                                   d_tests_doc_b_c_produce, d);
        }

        cpp_config.pack   = static_cast<djinterp::pack_mode>(
            _random.between(0, 2));
        cpp_config.codec  = static_cast<djinterp::DCodecId>(
            _random.between(0, 8));
        cpp_config.format = static_cast<djinterp::format_id>(
            _random.between(0, 5));
        archive_name             = archives[_random.next() % 3u];
        cpp_config.archive_name  = archive_name;
        c_config.pack     = static_cast<int32_t>(cpp_config.pack);
        c_config.codec    = cpp_config.codec;
        c_config.format   = cpp_config.format;
        c_config.archive_name = archive_name.c_str();

        if ((_random.next() % 3u) == 0u)
        {
            cpp_config.naming = d_tests_doc_b_name;
            c_config.naming   = d_tests_doc_b_c_naming;
        }
    }
};

/*
d_tests_doc_b_writes_group
  Tests the following:
  - random bundles under random configurations give one record at the sink
    and one answer from both tiers, and call each producer once in each
  - every pack mode succeeds somewhere, and some writes fail in both
*/
static void
d_tests_doc_b_writes_group(void)
{
    DTestsDocBRandom random;
    int              same      = 0;
    int              once      = 0;
    int              succeeded[3] = { 0, 0, 0 };
    int              failed    = 0;
    bool             named     = false;

    random.state = 0xB0D1E5ull;

    for (int round = 0; round < d_tests_doc_b_rounds; ++round)
    {
        DTestsDocBCase              k;
        DTestsDocBSink              cpp_sink;
        DTestsDocBRecord            c_record;
        struct dj_output_sink       c_sink = { d_tests_doc_b_c_take,
                                               &c_record };
        bool                        cpp_ok = false;
        bool                        c_ok   = false;
        bool                        calls  = true;

        k.draw(random);
        cpp_ok = djinterp::write(k.cpp, k.cpp_config, cpp_sink);
        c_ok   = (d_doc_bundle_write(&k.c, &k.c_config, &c_sink) != 0);

        for (const DTestsDocBDoc& doc : k.docs)
        {
            calls = calls && (doc.cpp_calls == doc.c_calls) &&
                    (doc.c_calls <= 1);
        }

        once += calls ? 1 : 0;

        if ( (cpp_ok == c_ok) &&
             (cpp_sink.record == c_record) )
        {
            ++same;
        }
        else if (!named)
        {
            (void)d_test_suite_note(
                g_bundle_suite,
                "round %d: pack %d codec %d format %d, C++ %d (%zu items) "
                "C %d (%zu items)",
                round, static_cast<int>(k.c_config.pack),
                static_cast<int>(k.c_config.codec),
                static_cast<int>(k.c_config.format), cpp_ok ? 1 : 0,
                cpp_sink.record.size(), c_ok ? 1 : 0, c_record.size());
            named = true;
        }

        if (c_ok)
        {
            ++succeeded[k.c_config.pack];
        }
        else
        {
            ++failed;
        }
    }

    D_TESTS_DOC_B_CHECK(same == d_tests_doc_b_rounds);
    D_TESTS_DOC_B_CHECK(once == d_tests_doc_b_rounds);
    D_TESTS_DOC_B_CHECK(succeeded[0] > 0);
    D_TESTS_DOC_B_CHECK(succeeded[1] > 0);
    D_TESTS_DOC_B_CHECK(succeeded[2] > 0);
    D_TESTS_DOC_B_CHECK(failed > 0);

    return;
}

/*
d_tests_doc_b_read
  A file's bytes, or "missing" for one that cannot be read.
*/
static std::string
d_tests_doc_b_read(
    const std::string& _path
)
{
    std::ifstream      in(_path.c_str(), std::ios::in | std::ios::binary);
    std::ostringstream all;

    if (!in.is_open())
    {
        return "missing";
    }

    all << in.rdbuf();

    return all.str();
}

/*
d_tests_doc_b_c_path
  The C path function: the test's output folder, "c_", the name.
*/
static int32_t
d_tests_doc_b_c_path(
    void*             _context,
    const char*       _name,
    struct dj_string* _path
)
{
    const std::string path = std::string(static_cast<const char*>(_context)) +
                             "/c_" + _name;

    return d_string_append_buffer(_path, path.data(), path.size()) ? 1 : 0;
}

/*
d_tests_doc_b_sinks_group
  Tests the following:
  - both tiers write the same files to disk, each in its own name
  - a path that cannot be opened fails the write in both
  - both write to a buffer with a separator between documents alike
  - a configuration of NULL is the defaults'
  - an empty bundle writes nothing and succeeds; NULL refuses
*/
static void
d_tests_doc_b_sinks_group(void)
{
    static const char dir[] = D_TEST_OUTPUT_DIR;
    DTestsDocBRandom  random;
    DTestsDocBCase    k;

    random.state = 0xD15Cull;
    k.draw(random, 2);

    // each document alone, under the default names the check reads back
    k.cpp_config.pack   = djinterp::pack_mode::none;
    k.c_config.pack     = D_PACK_MODE_NONE;
    k.cpp_config.naming = nullptr;
    k.c_config.naming   = NULL;

    {
        const bool cpp_ok = djinterp::write_to_disk(
            k.cpp, k.cpp_config,
            [](const std::string& _name) -> std::string
            {
                return std::string(dir) + "/cpp_" + _name;
            });
        const bool c_ok = (d_doc_bundle_write_to_disk(
            &k.c, &k.c_config, d_tests_doc_b_c_path,
            const_cast<char*>(dir)) != 0);
        bool       files = true;

        for (std::size_t i = 0; i < k.docs.size(); ++i)
        {
            const std::string name = djinterp::default_base_name(
                k.docs[i].name, k.docs[i].ext, i, k.docs.size());

            files = files                                                    &&
                    (d_tests_doc_b_read(std::string(dir) + "/c_" + name) ==
                     d_tests_doc_b_read(std::string(dir) + "/cpp_" + name))  &&
                    (d_tests_doc_b_read(std::string(dir) + "/c_" + name) ==
                     k.docs[i].bytes);
        }

        D_TESTS_DOC_B_CHECK(cpp_ok && c_ok);
        D_TESTS_DOC_B_CHECK(files);
    }

    {
        const bool cpp_ok = djinterp::write_to_disk(
            k.cpp, k.cpp_config,
            [](const std::string& _name) -> std::string
            {
                return std::string(dir) + "/no/such/folder/" + _name;
            });
        const bool c_ok = (d_doc_bundle_write_to_disk(
            &k.c, &k.c_config,
            [](void*, const char* _name, struct dj_string* _path) -> int32_t
            {
                const std::string p = std::string(dir) + "/no/such/folder/" +
                                      _name;

                return d_string_append_buffer(_path, p.data(), p.size())
                           ? 1
                           : 0;
            },
            NULL) != 0);

        D_TESTS_DOC_B_CHECK(!cpp_ok && !c_ok);
    }

    {
        djinterp::byte_blob cpp_out;
        struct dj_string    c_out = { 0u, NULL, 0u };
        const bool cpp_ok = djinterp::write_to_buffer(k.cpp, k.cpp_config,
                                                      cpp_out, "\n--\n");
        const bool c_ok   = (d_doc_bundle_write_to_buffer(
            &k.c, NULL, &c_out, "\n--\n") != 0);

        D_TESTS_DOC_B_CHECK(cpp_ok && c_ok);
        D_TESTS_DOC_B_CHECK(std::string((c_out.text != NULL) ? c_out.text
                                                             : "",
                                        c_out.size) == cpp_out);
        d_string_free_contents(&c_out);
    }

    {
        struct dj_doc_bundle  empty;
        DTestsDocBRecord      record;
        struct dj_output_sink sink = { d_tests_doc_b_c_take, &record };

        d_doc_bundle_init(&empty);
        D_TESTS_DOC_B_CHECK(d_doc_bundle_write(&empty, NULL, &sink) == 1);
        D_TESTS_DOC_B_CHECK(record.empty());
        D_TESTS_DOC_B_CHECK(d_doc_bundle_write(NULL, NULL, &sink) == 0);
        D_TESTS_DOC_B_CHECK(d_doc_bundle_write(&empty, NULL, NULL) == 0);
        D_TESTS_DOC_B_CHECK(d_doc_bundle_add(&empty, "x", ".y", NULL,
                                             NULL) == 0);
        D_TESTS_DOC_B_CHECK(d_doc_bundle_count(&empty) == 0u);
        d_doc_bundle_free(&empty);
    }

    return;
}

/*
d_tests_doc_b_names_group
  Tests the following:
  - each codec's suffix and default name agree with the C++'s, for every
    codec, and for every index of sets of one to three
*/
static void
d_tests_doc_b_names_group(void)
{
    int same = 0;

    // within the enum's range: a value past it would be undefined in C++
    for (int codec = 0; codec <= 9; ++codec)
    {
        same += (djinterp::codec_suffix(static_cast<djinterp::DCodecId>(
                     codec)) ==
                 d_output_codec_suffix(static_cast<enum dj_codec_id>(codec)))
                    ? 1
                    : 0;
    }

    D_TESTS_DOC_B_CHECK(same == 10);

    for (std::size_t total = 1; total <= 3; ++total)
    {
        for (std::size_t i = 0; i < total; ++i)
        {
            struct dj_string out = { 0u, NULL, 0u };

            (void)d_output_default_name("n", ".e", i, total, &out);
            D_TESTS_DOC_B_CHECK(std::string(out.text, out.size) ==
                                djinterp::default_base_name("n", ".e", i,
                                                            total));
            d_string_free_contents(&out);
        }
    }

    return;
}

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

/*
d_tests_doc_b_run
  Opens a test, then runs its group, or skips it below C++17.
*/
static void
d_tests_doc_b_run(
    dj_test_suite* _suite,
    const char*    _name,
    const char*    _description,
    void           (*_group)(void)
)
{
    (void)d_test_suite_test(_suite, _name);
    (void)d_test_suite_describe(_suite, _description);

    if (_group == NULL)
    {
        (void)d_test_suite_skip(_suite,
                                "below C++17, the packaging's floor");
    }
    else
    {
        _group();
    }

    return;
}

// D_TESTS_DOC_B_GROUP
//   macro: a group, or NULL below C++17.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_TESTS_DOC_B_GROUP(group) (group)
#else
    #define D_TESTS_DOC_B_GROUP(group) NULL
#endif

/*
d_tests_document_parity_bundle_block
  The block for the bundle and the packaging, C's against C++'s.
*/
void
d_tests_document_parity_bundle_block(
    dj_test_suite* _suite
)
{
    g_bundle_suite = _suite;
    (void)d_test_suite_block(_suite,
                             "document_bundle.h and output_packaging.h");

    d_tests_doc_b_run(_suite, "bundle writes",
        "random bundles and configurations give one record in both tiers",
        D_TESTS_DOC_B_GROUP(d_tests_doc_b_writes_group));
    d_tests_doc_b_run(_suite, "bundle sinks",
        "disk, buffer, defaults and refusals alike in both tiers",
        D_TESTS_DOC_B_GROUP(d_tests_doc_b_sinks_group));
    d_tests_doc_b_run(_suite, "bundle names",
        "codec suffixes and default names alike in both tiers",
        D_TESTS_DOC_B_GROUP(d_tests_doc_b_names_group));

    g_bundle_suite = NULL;

    return;
}
