/*******************************************************************************
* djinterp [utility]                       document_parity_tests_table_model.cpp
*
*   The table model's rendering in C, table_model_render.h and
* table_model_dialect.h, against the C++ it ports. Models made at random from
* a fixed seed - grids of any size, some empty; merged regions that do not
* overlap; column and row headers of one to three levels whose labels span
* any number of positions, zero among them, running short of the grid or
* past it - are read by both tiers: by the C++ through a type with the
* accessors it expects, and by the C through a model whose functions read
* the same data. Under random options (either span policy, either header
* policy, separators, row headers on or off, alignments for some columns),
* a renderer of each tier that records every call with its hints in order
* gives one log; and in every format, with that format's defaults, both
* tiers give one whole document.
*   Below C++11, the document module's floor, the groups are skipped.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/document/document_parity_tests_table_model.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "document_parity_tests.hpp"  // the suite's entry points, DTest's face
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/util/document/document_attributes.h"  // the C bag
#include "../../../../../inc/djinterp/c/util/document/document_format.h"  // D_DOC_FORMAT_COUNT
#include "../../../../../inc/djinterp/c/util/document/table_model_dialect.h"  // the C model's documents
#include "../../../../../inc/djinterp/c/util/document/table_model_render.h"  // the C model's rendering
#include "../../../../../inc/djinterp/cpp/util/document/templates/table_model_dialect.hpp"  // the C++ model's documents
#include "../../../../../inc/djinterp/cpp/util/document/templates/table_model_render.hpp"  // the C++ model's rendering


// g_table_model_suite
//   the suite being built, for the checks; set by
// d_tests_document_parity_table_model_block.
static dj_test_suite* g_table_model_suite = NULL;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// D_TESTS_DOC_TM_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_DOC_TM_CHECK(expr)                                             \
    (void)d_test_suite_check(g_table_model_suite, ((expr) ? true : false),    \
                             #expr, __FILE__, __LINE__)

// how many random models are drawn
static const int d_tests_doc_tm_rounds = 400;

/*
DTestsDocTmRandom
  xorshift64: the models' source, the same on every platform.
*/
struct DTestsDocTmRandom
{
    unsigned long long state;

    unsigned long long next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;

        return state;
    }

    int between(
        int _low,
        int _high
    )
    {
        return _low + static_cast<int>(
            next() % static_cast<unsigned long long>(_high - _low + 1));
    }

    bool chance(
        unsigned _in
    )
    {
        return ((next() % _in) == 0u);
    }

    // short text with characters the dialects escape, sometimes empty
    std::string text()
    {
        static const char letters[] = "abcxyzABC019 -|*_<>&'\"#";
        const int         length    = chance(6u) ? 0 : between(1, 8);
        std::string       t;

        for (int i = 0; i < length; ++i)
        {
            t.push_back(letters[next() % (sizeof(letters) - 1u)]);
        }

        return t;
    }
};

/*
DTestsDocTmHeader
  A header's label and span, as table_metadata's header cells have them.
*/
struct DTestsDocTmHeader
{
    std::string label;
    std::size_t span;
};

// a side's header levels, outermost first
typedef std::vector<std::vector<DTestsDocTmHeader>> DTestsDocTmStack;

/*
DTestsDocTmRegion
  The region owning a position, with the accessors the C++ reads.
*/
struct DTestsDocTmRegion
{
    std::size_t row;
    std::size_t col;
    std::size_t rows;
    std::size_t cols;

    std::size_t anchor_row() const { return row; }
    std::size_t anchor_col() const { return col; }
};

/*
DTestsDocTmMeta
  The headers, with the accessors the C++ reads.
*/
struct DTestsDocTmMeta
{
    bool             has_rows;
    bool             has_cols;
    DTestsDocTmStack rows;
    DTestsDocTmStack cols;

    bool has_row_headers() const { return has_rows; }
    bool has_column_headers() const { return has_cols; }
    const DTestsDocTmStack& row_headers() const { return rows; }
    const DTestsDocTmStack& column_headers() const { return cols; }
};

/*
DTestsDocTmModel
  A random grid with merges and headers: the C++'s model, and the data the
C model's functions read.
*/
struct DTestsDocTmModel
{
    std::size_t                    n_rows;
    std::size_t                    n_cols;
    std::vector<std::string>       cells;
    std::vector<DTestsDocTmRegion> owners;
    DTestsDocTmMeta                meta;

    // the C++ model's accessors
    std::size_t rows() const { return n_rows; }
    std::size_t cols() const { return n_cols; }
    const std::string& raw_at(std::size_t _r, std::size_t _c) const
    {
        return cells[(_r * n_cols) + _c];
    }
    const DTestsDocTmModel& layout() const { return *this; }
    const DTestsDocTmRegion& owner_of(std::size_t _r, std::size_t _c) const
    {
        return owners[(_r * n_cols) + _c];
    }
    const DTestsDocTmMeta& metadata() const { return meta; }

    // the C model's storage of the headers
    std::vector<std::vector<struct dj_doc_header_cell>> c_row_cells;
    std::vector<std::vector<struct dj_doc_header_cell>> c_col_cells;
    std::vector<struct dj_doc_header_level>             c_row_levels;
    std::vector<struct dj_doc_header_level>             c_col_levels;
};

/*
d_tests_doc_tm_stack
  A random header stack: one to three levels of labels spanning zero to
three positions each, running anywhere near the side's length.
*/
static DTestsDocTmStack
d_tests_doc_tm_stack(
    DTestsDocTmRandom& _random,
    std::size_t        _length
)
{
    DTestsDocTmStack stack;
    const int        levels = _random.between(1, 3);

    for (int l = 0; l < levels; ++l)
    {
        std::vector<DTestsDocTmHeader> level;
        const int count = _random.between(0, static_cast<int>(_length) + 2);

        for (int k = 0; k < count; ++k)
        {
            level.push_back({ _random.text(),
                              static_cast<std::size_t>(
                                  _random.between(0, 3)) });
        }

        stack.push_back(level);
    }

    return stack;
}

/*
d_tests_doc_tm_c_stack
  The C levels over a stack, kept in the model.
*/
static struct dj_doc_header_stack
d_tests_doc_tm_c_stack(
    const DTestsDocTmStack&                              _stack,
    std::vector<std::vector<struct dj_doc_header_cell>>& _cells,
    std::vector<struct dj_doc_header_level>&             _levels
)
{
    struct dj_doc_header_stack out = { NULL, 0u };

    _cells.clear();
    _levels.clear();

    for (const std::vector<DTestsDocTmHeader>& level : _stack)
    {
        std::vector<struct dj_doc_header_cell> cells;

        for (const DTestsDocTmHeader& h : level)
        {
            cells.push_back({ h.label.c_str(), h.span });
        }

        _cells.push_back(cells);
    }

    for (const std::vector<struct dj_doc_header_cell>& cells : _cells)
    {
        _levels.push_back({ cells.empty() ? NULL : cells.data(),
                            cells.size() });
    }

    out.levels = _levels.empty() ? NULL : _levels.data();
    out.count  = _levels.size();

    return out;
}

/*
d_tests_doc_tm_fill
  A random model: its cells, regions that do not overlap, and headers.
*/
static void
d_tests_doc_tm_fill(
    DTestsDocTmRandom& _random,
    DTestsDocTmModel&  _model
)
{
    _model.n_rows = static_cast<std::size_t>(_random.between(0, 7));
    _model.n_cols = static_cast<std::size_t>(_random.between(0, 6));
    _model.cells.clear();
    _model.owners.clear();

    for (std::size_t r = 0; r < _model.n_rows; ++r)
    {
        for (std::size_t c = 0; c < _model.n_cols; ++c)
        {
            _model.cells.push_back(_random.text());
            _model.owners.push_back({ r, c, 1u, 1u });
        }
    }

    // merges: a few tries at rectangles over positions not yet merged
    for (int tries = _random.between(0, 5); tries > 0; --tries)
    {
        if ((_model.n_rows == 0u) || (_model.n_cols == 0u))
        {
            break;
        }

        const std::size_t r0 = _random.next() % _model.n_rows;
        const std::size_t c0 = _random.next() % _model.n_cols;
        const std::size_t h  = 1u + (_random.next() % 3u);
        const std::size_t w  = 1u + (_random.next() % 3u);
        bool              free_ = (r0 + h <= _model.n_rows) &&
                                  (c0 + w <= _model.n_cols);

        for (std::size_t r = r0; free_ && (r < r0 + h); ++r)
        {
            for (std::size_t c = c0; free_ && (c < c0 + w); ++c)
            {
                const DTestsDocTmRegion& o =
                    _model.owners[(r * _model.n_cols) + c];

                free_ = (o.rows == 1u) && (o.cols == 1u);
            }
        }

        for (std::size_t r = r0; free_ && (r < r0 + h); ++r)
        {
            for (std::size_t c = c0; c < c0 + w; ++c)
            {
                _model.owners[(r * _model.n_cols) + c] = { r0, c0, h, w };
            }
        }
    }

    _model.meta.has_cols = !_random.chance(3u);
    _model.meta.has_rows = _random.chance(2u);
    _model.meta.cols     = d_tests_doc_tm_stack(_random, _model.n_cols);
    _model.meta.rows     = d_tests_doc_tm_stack(_random, _model.n_rows);

    return;
}

/*
d_tests_doc_tm_raw
  The C model's raw_at over the test's model.
*/
static const char*
d_tests_doc_tm_raw(
    const void* _context,
    size_t      _row,
    size_t      _col,
    size_t*     _length
)
{
    const DTestsDocTmModel* m = static_cast<const DTestsDocTmModel*>(_context);
    const std::string&      s = m->raw_at(_row, _col);

    *_length = s.size();

    return s.c_str();
}

/*
d_tests_doc_tm_owner
  The C model's owner_of over the test's model.
*/
static struct dj_doc_cover
d_tests_doc_tm_owner(
    const void* _context,
    size_t      _row,
    size_t      _col
)
{
    const DTestsDocTmModel*  m = static_cast<const DTestsDocTmModel*>(_context);
    const DTestsDocTmRegion& o = m->owner_of(_row, _col);

    return { o.row, o.col, o.rows, o.cols };
}

/*
d_tests_doc_tm_c_model
  The C model over the test's model.
*/
static struct dj_doc_table_model
d_tests_doc_tm_c_model(
    DTestsDocTmModel& _model
)
{
    struct dj_doc_table_model c;

    c.context            = &_model;
    c.rows               = _model.n_rows;
    c.cols               = _model.n_cols;
    c.raw_at             = d_tests_doc_tm_raw;
    c.owner_of           = d_tests_doc_tm_owner;
    c.has_row_headers    = _model.meta.has_rows ? 1 : 0;
    c.row_headers        = d_tests_doc_tm_c_stack(_model.meta.rows,
                                                  _model.c_row_cells,
                                                  _model.c_row_levels);
    c.has_column_headers = _model.meta.has_cols ? 1 : 0;
    c.column_headers     = d_tests_doc_tm_c_stack(_model.meta.cols,
                                                  _model.c_col_cells,
                                                  _model.c_col_levels);

    return c;
}

/*
DTestsDocTmLog
  A C++ renderer that records every table call with its hints, in order.
*/
class DTestsDocTmLog
    : public djinterp::DDocumentRenderer
{
public:
    std::string log;

    void begin_table(const djinterp::DDocAttributes& _a) override
    {
        log += "T" + hints(_a) + "\n";
    }

    void table_column(const std::string&              _h,
                      const djinterp::DDocAttributes& _a) override
    {
        log += "C[" + _h + "]" + hints(_a) + "\n";
    }

    void begin_row(const djinterp::DDocAttributes& _a) override
    {
        log += "R" + hints(_a) + "\n";
    }

    void cell(const std::string&              _t,
              const djinterp::DDocAttributes& _a) override
    {
        log += "c[" + _t + "]" + hints(_a) + "\n";
    }

    void end_row() override { log += "r\n"; }
    void end_table() override { log += "t\n"; }

protected:
    void write_line(const std::string&              _t,
                    const djinterp::DDocAttributes& _a) override
    {
        log += "L[" + _t + "]" + hints(_a) + "\n";
    }

private:
    static std::string hints(const djinterp::DDocAttributes& _a)
    {
        std::string out = "{";

        for (const auto& entry : _a)
        {
            out += entry.first + "=" + entry.second + ";";
        }

        return out + "}";
    }
};

/*
d_tests_doc_tm_c_hints
  A C bag as DTestsDocTmLog spells one.
*/
static std::string
d_tests_doc_tm_c_hints(
    const struct dj_doc_attributes* _a
)
{
    std::string out = "{";

    for (size_t i = 0; i < d_doc_attributes_count(_a); ++i)
    {
        out += std::string(_a->items[i].key) + "=" + _a->items[i].value + ";";
    }

    return out + "}";
}

// the C recorder's slots, as DTestsDocTmLog's
static int32_t
d_tests_doc_tm_c_line(void* _x, const char* _t, size_t _n,
                      const struct dj_doc_attributes* _a)
{
    *static_cast<std::string*>(_x) +=
        "L[" + std::string(_t, _n) + "]" + d_tests_doc_tm_c_hints(_a) + "\n";

    return 1;
}

static int32_t
d_tests_doc_tm_c_table(void* _x, const struct dj_doc_attributes* _a)
{
    *static_cast<std::string*>(_x) += "T" + d_tests_doc_tm_c_hints(_a) + "\n";

    return 1;
}

static int32_t
d_tests_doc_tm_c_column(void* _x, const char* _t, size_t _n,
                        const struct dj_doc_attributes* _a)
{
    *static_cast<std::string*>(_x) +=
        "C[" + std::string(_t, _n) + "]" + d_tests_doc_tm_c_hints(_a) + "\n";

    return 1;
}

static int32_t
d_tests_doc_tm_c_row(void* _x, const struct dj_doc_attributes* _a)
{
    *static_cast<std::string*>(_x) += "R" + d_tests_doc_tm_c_hints(_a) + "\n";

    return 1;
}

static int32_t
d_tests_doc_tm_c_cell(void* _x, const char* _t, size_t _n,
                      const struct dj_doc_attributes* _a)
{
    *static_cast<std::string*>(_x) +=
        "c[" + std::string(_t, _n) + "]" + d_tests_doc_tm_c_hints(_a) + "\n";

    return 1;
}

static int32_t
d_tests_doc_tm_c_end_row(void* _x)
{
    *static_cast<std::string*>(_x) += "r\n";

    return 1;
}

static int32_t
d_tests_doc_tm_c_end_table(void* _x)
{
    *static_cast<std::string*>(_x) += "t\n";

    return 1;
}

/*
d_tests_doc_tm_recorder
  The C recorder's table over a log.
*/
static struct dj_doc_renderer
d_tests_doc_tm_recorder(
    std::string* _log
)
{
    struct dj_doc_renderer r = {};

    r.size         = sizeof(r);
    r.context      = _log;
    r.write_line   = d_tests_doc_tm_c_line;
    r.begin_table  = d_tests_doc_tm_c_table;
    r.table_column = d_tests_doc_tm_c_column;
    r.begin_row    = d_tests_doc_tm_c_row;
    r.cell         = d_tests_doc_tm_c_cell;
    r.end_row      = d_tests_doc_tm_c_end_row;
    r.end_table    = d_tests_doc_tm_c_end_table;

    return r;
}

/*
d_tests_doc_tm_logs_group
  Tests the following:
  - random models under random options give one call log, hints in order,
    from both tiers, and no C call fails
  - most draws merge a region, and both span policies and both header
    policies are drawn
*/
static void
d_tests_doc_tm_logs_group(void)
{
    static const char* const seps[] = { " / ", "", "|" };
    DTestsDocTmRandom random;
    int               same   = 0;
    int               ok     = 0;
    int               merged = 0;
    bool              named  = false;

    random.state = 0x7AB1E40DE1ull;

    for (int round = 0; round < d_tests_doc_tm_rounds; ++round)
    {
        DTestsDocTmModel                   model;
        djinterp::DTableRenderOptions      cpp_opts;
        struct dj_doc_table_render_options c_opts =
            d_doc_table_render_options_init();
        std::vector<int32_t>               aligns;
        DTestsDocTmLog                     cpp_log;
        std::string                        c_log;
        struct dj_doc_renderer recorder = d_tests_doc_tm_recorder(&c_log);
        struct dj_doc_table_model          c;

        d_tests_doc_tm_fill(random, model);
        c = d_tests_doc_tm_c_model(model);

        cpp_opts.spans = random.chance(2u) ? djinterp::DSpanPolicy::hint
                                           : djinterp::DSpanPolicy::fill;
        cpp_opts.header_levels = random.chance(2u)
                                     ? djinterp::DHeaderLevelPolicy::rows
                                     : djinterp::DHeaderLevelPolicy::join;
        cpp_opts.level_separator  = seps[random.next() % 3u];
        cpp_opts.emit_row_headers = !random.chance(3u);

        for (int k = random.between(0, 7); k > 0; --k)
        {
            const int a = random.between(0, 3);

            aligns.push_back(a);
            cpp_opts.column_aligns.push_back(
                static_cast<djinterp::DTextAlignment>(a));
        }

        c_opts.spans              = static_cast<int32_t>(cpp_opts.spans);
        c_opts.header_levels      = static_cast<int32_t>(
            cpp_opts.header_levels);
        c_opts.level_separator    = cpp_opts.level_separator.c_str();
        c_opts.emit_row_headers   = cpp_opts.emit_row_headers ? 1 : 0;
        c_opts.column_aligns      = aligns.empty() ? NULL : aligns.data();
        c_opts.column_align_count = aligns.size();

        djinterp::render_table_model(model, cpp_log, cpp_opts);
        ok += d_doc_render_table_model(&c, &recorder, &c_opts) ? 1 : 0;

        for (const DTestsDocTmRegion& o : model.owners)
        {
            if ((o.rows > 1u) || (o.cols > 1u))
            {
                ++merged;
                break;
            }
        }

        if (cpp_log.log == c_log)
        {
            ++same;
        }
        else if (!named)
        {
            (void)d_test_suite_note(g_table_model_suite,
                                    "round %d: C++ [%.240s] C [%.240s]",
                                    round, cpp_log.log.c_str(),
                                    c_log.c_str());
            named = true;
        }
    }

    D_TESTS_DOC_TM_CHECK(same == d_tests_doc_tm_rounds);
    D_TESTS_DOC_TM_CHECK(ok == d_tests_doc_tm_rounds);
    D_TESTS_DOC_TM_CHECK(merged > (d_tests_doc_tm_rounds / 4));

    return;
}

/*
d_tests_doc_tm_documents_group
  Tests the following:
  - random models give one whole document from both tiers in every format,
    with that format's defaults
  - a model without raw_at, or a NULL model, renders nothing and fails
*/
static void
d_tests_doc_tm_documents_group(void)
{
    DTestsDocTmRandom random;
    int               same = 0;
    bool              named = false;

    random.state = 0xD0C70DE1ull;

    for (int round = 0; round < d_tests_doc_tm_rounds; ++round)
    {
        DTestsDocTmModel          model;
        struct dj_doc_table_model c;
        bool                      one = true;

        d_tests_doc_tm_fill(random, model);
        c = d_tests_doc_tm_c_model(model);

        for (int f = 0; f < static_cast<int>(D_DOC_FORMAT_COUNT); ++f)
        {
            struct dj_string  out = { 0u, NULL, 0u };
            const std::string cpp = djinterp::render_table_model_to_string(
                model, static_cast<djinterp::DDocumentFormat>(f));
            const bool        ok  =
                (d_doc_table_model_to_string(&c, f, NULL, &out) != 0);
            const std::string text((out.text != NULL) ? out.text : "",
                                   out.size);

            if ( (!ok || (text != cpp)) &&
                 (!named) )
            {
                (void)d_test_suite_note(g_table_model_suite,
                                        "round %d format %d: C++ [%.200s] "
                                        "C [%.200s]",
                                        round, f, cpp.c_str(), text.c_str());
                named = true;
            }

            one = one && ok && (text == cpp);
            d_string_free_contents(&out);
        }

        same += one ? 1 : 0;
    }

    D_TESTS_DOC_TM_CHECK(same == d_tests_doc_tm_rounds);

    {
        struct dj_doc_table_model bare = {};
        std::string               log;
        struct dj_doc_renderer    recorder = d_tests_doc_tm_recorder(&log);

        D_TESTS_DOC_TM_CHECK(d_doc_render_table_model(&bare, &recorder,
                                                      NULL) == 0);
        D_TESTS_DOC_TM_CHECK(d_doc_render_table_model(NULL, &recorder,
                                                      NULL) == 0);
        D_TESTS_DOC_TM_CHECK(log.empty());
    }

    return;
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

/*
d_tests_doc_tm_run
  Opens a test, then runs its group, or skips it below C++11.
*/
static void
d_tests_doc_tm_run(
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
                                "below C++11, the document module's floor");
    }
    else
    {
        _group();
    }

    return;
}

// D_TESTS_DOC_TM_GROUP
//   macro: a group, or NULL below C++11.
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #define D_TESTS_DOC_TM_GROUP(group) (group)
#else
    #define D_TESTS_DOC_TM_GROUP(group) NULL
#endif

/*
d_tests_document_parity_table_model_block
  The block for the table model's rendering, C's against C++'s.
*/
void
d_tests_document_parity_table_model_block(
    dj_test_suite* _suite
)
{
    g_table_model_suite = _suite;
    (void)d_test_suite_block(_suite,
                             "table_model_render.h and table_model_dialect.h");

    d_tests_doc_tm_run(_suite, "model logs",
        "random models and options give one call log in both tiers",
        D_TESTS_DOC_TM_GROUP(d_tests_doc_tm_logs_group));
    d_tests_doc_tm_run(_suite, "model documents",
        "random models give one document in every format in both tiers",
        D_TESTS_DOC_TM_GROUP(d_tests_doc_tm_documents_group));

    g_table_model_suite = NULL;

    return;
}
