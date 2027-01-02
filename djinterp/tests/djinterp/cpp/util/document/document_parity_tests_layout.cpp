/*******************************************************************************
* djinterp [utility]                            document_parity_tests_layout.cpp
*
*   The layout language and the report dialect in C against the C++ they
* port. Texts made at random from a fixed seed - keywords known and not,
* names with digits and UTF-8, strings in either quote with escapes, closed
* and left open, stray bytes, attributes with and without values, braces
* that match and do not, and valid reports cut and spliced - parse
* under the report's grammar and under a second one to one tree, or to one
* error, status, offset and message alike. Reports made at random give one
* tree from every surface of both tiers: the functions, the cursor, the spec
* and the text. Trees made at random - known constructs and unknown ones,
* every kind of leaf, hints that hold numbers, levels and anchors and hints
* that do not - give one numbered tree, one outline and one call log under
* two signatures, and one tagging; and random reports, one document in
* every format.
*   Below C++14, the layout's floor, the groups are skipped.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/document/document_parity_tests_layout.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.28
*******************************************************************************/

#include "document_parity_tests.hpp"  // the suite's entry points, DTest's face
// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::snprintf
#include <cstring>  // std::memset, std::strlen
#include <string>   // std::string, std::to_string
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/util/document/document_dialect.h"  // the C dialects
#include "../../../../../inc/djinterp/c/util/document/document_format.h"  // D_DOC_FORMAT_COUNT
#include "../../../../../inc/djinterp/c/util/document/layout/layout.h"  // the C tree
#include "../../../../../inc/djinterp/c/util/document/layout/layout_build.h"  // the C cursor
#include "../../../../../inc/djinterp/c/util/document/layout/layout_interpret.h"  // the C passes
#include "../../../../../inc/djinterp/c/util/document/layout/layout_parse.h"  // the C parser
#include "../../../../../inc/djinterp/c/util/document/report_dialect.h"  // the C report
#include "../../../../../inc/djinterp/c/util/document/report_surfaces.h"  // the C report's surfaces
#include "../../../../../inc/djinterp/cpp/util/document/report_surfaces.hpp"  // the C++ report
#include "../../../../../inc/djinterp/cpp/util/document/templates/document_dialect.hpp"  // the C++ dialects


// g_layout_suite
//   the suite being built, for the checks; set by
// d_tests_document_parity_layout_block.
static dj_test_suite* g_layout_suite = NULL;

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// D_TESTS_DOC_L_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_DOC_L_CHECK(expr)                                              \
    (void)d_test_suite_check(g_layout_suite, ((expr) ? true : false),         \
                             #expr, __FILE__, __LINE__)

// the C++ tree of the report's constructs
typedef djinterp::DLayoutDoc<djinterp::DReportOp> DTestsDocLDoc;

// a construct by number, as the C numbers it
#define D_TESTS_DOC_L_OP(n) (static_cast<djinterp::DReportOp>(n))


//==============================================================================
// 1.  DRAWING
//==============================================================================

/*
DTestsDocLRandom
  xorshift64: the draws' source, the same on every platform.
*/
struct DTestsDocLRandom
{
    unsigned long long state;

    unsigned long long next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;

        return state;
    }

    std::size_t below(std::size_t _n)
    {
        return static_cast<std::size_t>(next() % _n);
    }

    bool coin()
    {
        return ((next() >> 11) & 1u) != 0u;
    }

    template<std::size_t N>
    const char* pick(const char* const (&_list)[N])
    {
        return _list[below(N)];
    }
};

/*
DTestsDocLSpec
  A tree as both tiers build it: a leaf's kind and text, or a branch's
construct and children; hints either way; and, for a report's leaf, whether
it is content or a table.
*/
struct DTestsDocLSpec
{
    bool                                             leaf  = true;
    int                                              op    = 0;
    int                                              kind  = 0;
    bool                                             table = false;
    std::string                                      text;
    std::vector<std::pair<std::string, std::string> > bag;
    std::vector<DTestsDocLSpec>                      kids;
};

// what hints, names and titles are drawn from
static const char* const d_tests_doc_l_keys[] =
{
    "title", "number", "level", "anchor", "style", "x", "title", "subtitle"
};

static const char* const d_tests_doc_l_values[] =
{
    "", "Intro", "0", "3", "12x", "x", "2", "A & <b>", "sec-9", "9.9", "1"
};

static const char* const d_tests_doc_l_names[] =
{
    "kA", "kB", "u1", "u2", "", "k", "title", "author", "date", "m1"
};

static const char* const d_tests_doc_l_fields[] =
{
    "title", "subtitle", "author", "date", "note"
};

static const char* const d_tests_doc_l_field_values[] =
{
    "Annual", "", "Ann", "2026-12-11", "Q4 & more", "<x>"
};

static const char* const d_tests_doc_l_titles[] =
{
    "Intro", "", "Results & more", "A\nB", "x", "Why <not>"
};

static const char* const d_tests_doc_l_report_names[] =
{
    "kA", "kB", "u1", "", "results.q4"
};

/*
d_tests_doc_l_generic
  A tree of any construct, 0 to 7, and any leaf, with hints drawn at
random; deeper draws are leaves more often.
*/
static DTestsDocLSpec
d_tests_doc_l_generic(
    DTestsDocLRandom& _random,
    int               _depth
)
{
    DTestsDocLSpec spec;
    std::size_t    hints = _random.below(4u);

    spec.leaf = (_depth >= 4) || (_random.below(5u) < 2u);

    for (std::size_t i = 0; i < hints; ++i)
    {
        spec.bag.push_back(std::make_pair(
            std::string(_random.pick(d_tests_doc_l_keys)),
            std::string(_random.pick(d_tests_doc_l_values))));
    }

    if (spec.leaf)
    {
        spec.kind = static_cast<int>(_random.below(3u));
        spec.text = _random.pick(d_tests_doc_l_names);

        return spec;
    }

    spec.op = static_cast<int>(_random.below(8u));

    const std::size_t count = _random.below(5u);

    for (std::size_t i = 0; i < count; ++i)
    {
        spec.kids.push_back(d_tests_doc_l_generic(_random, _depth + 1));
    }

    return spec;
}

/*
d_tests_doc_l_report_kids
  A report's children: covers of up to three fields, page breaks, tocs,
sections nested to depth 3, content and tables.
*/
static void
d_tests_doc_l_report_kids(
    DTestsDocLRandom&            _random,
    int                          _depth,
    std::vector<DTestsDocLSpec>& _kids
)
{
    const std::size_t count = _random.below(5u);

    for (std::size_t i = 0; i < count; ++i)
    {
        DTestsDocLSpec    spec;
        const std::size_t what = _random.below((_depth >= 3) ? 5u : 6u);

        spec.leaf = false;

        if (what == 0u)
        {
            const std::size_t fields = _random.below(4u);

            spec.op = 1;

            for (std::size_t f = 0; f < fields; ++f)
            {
                spec.bag.push_back(std::make_pair(
                    std::string(_random.pick(d_tests_doc_l_fields)),
                    std::string(_random.pick(d_tests_doc_l_field_values))));
            }
        }
        else if (what == 1u)
        {
            spec.op = 2;
        }
        else if (what == 2u)
        {
            spec.op = 3;
        }
        else if (what == 5u)
        {
            spec.op = 4;
            spec.bag.push_back(std::make_pair(
                std::string("title"),
                std::string(_random.pick(d_tests_doc_l_titles))));
            d_tests_doc_l_report_kids(_random, _depth + 1, spec.kids);
        }
        else
        {
            spec.leaf  = true;
            spec.kind  = 0;
            spec.table = (what == 4u);
            spec.text  = _random.pick(d_tests_doc_l_report_names);
        }

        _kids.push_back(spec);
    }

    return;
}

/*
d_tests_doc_l_report
  A report: a body over random children.
*/
static DTestsDocLSpec
d_tests_doc_l_report(
    DTestsDocLRandom& _random
)
{
    DTestsDocLSpec spec;

    spec.leaf = false;
    spec.op   = 0;
    d_tests_doc_l_report_kids(_random, 0, spec.kids);

    return spec;
}


//==============================================================================
// 2.  BUILDING AND SPELLING TREES
//==============================================================================

/*
d_tests_doc_l_cpp_bag
  A spec's hints as a C++ bag.
*/
static djinterp::DDocAttributes
d_tests_doc_l_cpp_bag(
    const DTestsDocLSpec& _spec
)
{
    djinterp::DDocAttributes bag;

    for (const auto& entry : _spec.bag)
    {
        bag.set(entry.first, entry.second);
    }

    return bag;
}

/*
d_tests_doc_l_c_bag
  A spec's hints into a C bag.
*/
static bool
d_tests_doc_l_c_bag(
    const DTestsDocLSpec&     _spec,
    struct dj_doc_attributes* _bag
)
{
    bool ok = true;

    d_doc_attributes_init(_bag);

    for (const auto& entry : _spec.bag)
    {
        ok = ok && (d_doc_attributes_set(_bag, entry.first.c_str(),
                                         entry.second.c_str()) != 0);
    }

    return ok;
}

/*
d_tests_doc_l_cpp
  A spec as the C++ tree, by apply_node and make_leaf_node.
*/
static DTestsDocLDoc
d_tests_doc_l_cpp(
    const DTestsDocLSpec& _spec
)
{
    const djinterp::DDocAttributes bag = d_tests_doc_l_cpp_bag(_spec);

    if (_spec.leaf)
    {
        djinterp::DLayoutAtom atom = djinterp::DLayoutAtom::literal(_spec.text);

        if (_spec.kind == 0)
        {
            atom = djinterp::DLayoutAtom::body_ref(_spec.text);
        }
        else if (_spec.kind == 1)
        {
            atom = djinterp::DLayoutAtom::meta_ref(_spec.text);
        }

        return djinterp::make_leaf_node<djinterp::DReportOp,
                                        djinterp::DLayoutAtom>(bag, atom);
    }

    std::vector<DTestsDocLDoc> kids;

    for (const DTestsDocLSpec& kid : _spec.kids)
    {
        kids.push_back(d_tests_doc_l_cpp(kid));
    }

    return djinterp::apply_node<djinterp::DReportOp, djinterp::DLayoutAtom>(
        bag, D_TESTS_DOC_L_OP(_spec.op), kids);
}

/*
d_tests_doc_l_c_add
  A spec as a C node added to a branch, by the add functions.
*/
static bool
d_tests_doc_l_c_add(
    const DTestsDocLSpec&  _spec,
    struct dj_layout_node* _parent
)
{
    struct dj_doc_attributes bag;
    struct dj_layout_node*   node = NULL;
    bool                     ok   = d_tests_doc_l_c_bag(_spec, &bag);

    if (ok)
    {
        node = _spec.leaf
                   ? d_layout_add_leaf(_parent, _spec.kind,
                                       _spec.text.c_str(), &bag)
                   : d_layout_add_branch(_parent, _spec.op, &bag);
    }

    d_doc_attributes_free(&bag);
    ok = ok && (node != NULL);

    for (std::size_t i = 0; ok && (i < _spec.kids.size()); ++i)
    {
        ok = d_tests_doc_l_c_add(_spec.kids[i], node);
    }

    return ok;
}

/*
d_tests_doc_l_c
  A spec as the C tree's root.
*/
static bool
d_tests_doc_l_c(
    const DTestsDocLSpec&  _spec,
    struct dj_layout_node* _out
)
{
    struct dj_doc_attributes bag;
    bool                     ok = d_tests_doc_l_c_bag(_spec, &bag);

    if (ok)
    {
        ok = _spec.leaf
                 ? (d_layout_node_init_leaf(_out, _spec.kind,
                                            _spec.text.c_str(), &bag) != 0)
                 : (d_layout_node_init_branch(_out, _spec.op, &bag) != 0);
    }
    else
    {
        std::memset(_out, 0, sizeof(*_out));
    }

    d_doc_attributes_free(&bag);

    for (std::size_t i = 0; ok && (i < _spec.kids.size()); ++i)
    {
        ok = d_tests_doc_l_c_add(_spec.kids[i], _out);
    }

    return ok;
}

/*
d_tests_doc_l_cpp_hints
  A C++ bag spelled `{key=value;...}`.
*/
static std::string
d_tests_doc_l_cpp_hints(
    const djinterp::DDocAttributes& _a
)
{
    std::string out = "{";

    for (const auto& entry : _a)
    {
        out += entry.first + "=" + entry.second + ";";
    }

    return out + "}";
}

/*
d_tests_doc_l_c_hints
  A C bag spelled as d_tests_doc_l_cpp_hints spells one.
*/
static std::string
d_tests_doc_l_c_hints(
    const struct dj_doc_attributes* _a
)
{
    std::string out = "{";

    for (std::size_t i = 0; i < d_doc_attributes_count(_a); ++i)
    {
        out += std::string(_a->items[i].key) + "=" + _a->items[i].value + ";";
    }

    return out + "}";
}

/*
d_tests_doc_l_cpp_spell
  A C++ tree spelled: `L` kind `[` name or text `|` the other field `]` and
hints for a leaf, `B` construct, hints and `(` children `)` for a branch.
*/
static std::string
d_tests_doc_l_cpp_spell(
    const DTestsDocLDoc& _node
)
{
    if (djinterp::is_leaf(_node))
    {
        const djinterp::DLayoutAtom& atom = djinterp::atom_of(_node);
        const bool literal = (atom.kind == djinterp::DLayoutAtom::kind_literal);

        return "L" + std::to_string(static_cast<int>(atom.kind)) + "[" +
               (literal ? atom.value : atom.key) + "|" +
               (literal ? atom.key : atom.value) + "]" +
               d_tests_doc_l_cpp_hints(djinterp::bag_of(_node));
    }

    std::string out = "B" +
        std::to_string(static_cast<int>(djinterp::op_of(_node))) +
        d_tests_doc_l_cpp_hints(djinterp::bag_of(_node)) + "(";

    for (const auto& kid : djinterp::children_of(_node))
    {
        out += d_tests_doc_l_cpp_spell(*kid) + ",";
    }

    return out + ")";
}

/*
d_tests_doc_l_c_spell
  A C tree spelled as d_tests_doc_l_cpp_spell spells one; the C keeps one
text, so the other field is empty.
*/
static std::string
d_tests_doc_l_c_spell(
    const struct dj_layout_node* _node
)
{
    if (_node->is_leaf)
    {
        return "L" + std::to_string(_node->atom.kind) + "[" +
               std::string(_node->atom.text) + "|]" +
               d_tests_doc_l_c_hints(&_node->bag);
    }

    std::string out = "B" + std::to_string(_node->op) +
                      d_tests_doc_l_c_hints(&_node->bag) + "(";

    for (std::size_t i = 0; i < _node->children.count; ++i)
    {
        out += d_tests_doc_l_c_spell(_node->children.items[i]) + ",";
    }

    return out + ")";
}


//==============================================================================
// 3.  THE SIGNATURES, GRAMMARS, RESOLVERS AND RECORDERS
//==============================================================================

/*
d_tests_doc_l_cpp_custom
  The report's signature with three more entries: a group (5) in the
outline but not numbered, a part (6) numbered but not in it, and a second
section entry, which the first shadows. Construct 7 is described by
neither.
*/
static djinterp::DLayoutSignature<djinterp::DReportOp>
d_tests_doc_l_cpp_custom(void)
{
    djinterp::DLayoutSignature<djinterp::DReportOp> sig =
        djinterp::make_report_signature();

    sig.define(D_TESTS_DOC_L_OP(5),
               djinterp::DLayoutDescriptor(0, false, true, false,
                                           "group", nullptr));
    sig.define(D_TESTS_DOC_L_OP(6),
               djinterp::DLayoutDescriptor(0, false, false, true,
                                           "part", nullptr));
    sig.define(djinterp::DReportOp::section,
               djinterp::DLayoutDescriptor(0, false, false, false,
                                           "dup", nullptr));

    return sig;
}

// the C custom signature, as d_tests_doc_l_cpp_custom's
static const struct dj_layout_descriptor d_tests_doc_l_c_entries[] =
{
    { 0, 0u, 0, 0, 0, "body",      NULL                      },
    { 1, 0u, 0, 0, 0, "cover",     &d_report_cover_lower     },
    { 2, 0u, 1, 0, 0, "clearpage", &d_report_clearpage_lower },
    { 3, 0u, 0, 0, 0, "toc",       &d_report_toc_lower       },
    { 4, 0u, 0, 1, 1, "section",   &d_report_section_lower   },
    { 5, 0u, 0, 1, 0, "group",     NULL                      },
    { 6, 0u, 0, 0, 1, "part",      NULL                      },
    { 4, 0u, 0, 0, 0, "dup",       NULL                      }
};

static const struct dj_layout_signature d_tests_doc_l_c_custom =
{
    d_tests_doc_l_c_entries,
    sizeof(d_tests_doc_l_c_entries) / sizeof(d_tests_doc_l_c_entries[0])
};

/*
d_tests_doc_l_cpp_grammar
  A second grammar: rooted at a group, its argument under `name`, `section`
twice (the first wins), and a leaf word `part` that shadows the construct.
*/
static djinterp::DLayoutGrammar<djinterp::DReportOp>
d_tests_doc_l_cpp_grammar(void)
{
    typedef std::pair<std::string, djinterp::DReportOp>            block;
    typedef std::pair<std::string, djinterp::DLayoutAtom::kind_t> leaf;
    djinterp::DLayoutGrammar<djinterp::DReportOp>                 grammar;

    grammar.root_op   = D_TESTS_DOC_L_OP(5);
    grammar.arg_key   = "name";
    grammar.block_ops = {
        block("section", djinterp::DReportOp::section),
        block("group",   D_TESTS_DOC_L_OP(5)),
        block("part",    D_TESTS_DOC_L_OP(6)),
        block("section", D_TESTS_DOC_L_OP(7)),
        block("cover",   djinterp::DReportOp::cover)
    };
    grammar.leaf_words = {
        leaf("content", djinterp::DLayoutAtom::kind_body_ref),
        leaf("meta",    djinterp::DLayoutAtom::kind_meta_ref),
        leaf("text",    djinterp::DLayoutAtom::kind_literal),
        leaf("part",    djinterp::DLayoutAtom::kind_literal)
    };

    return grammar;
}

// the C second grammar, as d_tests_doc_l_cpp_grammar's
static const struct dj_layout_block_word d_tests_doc_l_c_blocks[] =
{
    { "section", 4 }, { "group", 5 }, { "part", 6 }, { "section", 7 },
    { "cover", 1 }
};

static const struct dj_layout_leaf_word d_tests_doc_l_c_leaves[] =
{
    { "content", D_LAYOUT_ATOM_BODY_REF }, { "meta", D_LAYOUT_ATOM_META_REF },
    { "text", D_LAYOUT_ATOM_LITERAL }, { "part", D_LAYOUT_ATOM_LITERAL }
};

static const struct dj_layout_grammar d_tests_doc_l_c_grammar =
{
    d_tests_doc_l_c_blocks, 5u, d_tests_doc_l_c_leaves, 4u, 5, "name"
};

/*
d_tests_doc_l_cpp_resolve
  The C++ resolver: a name starting with `k` is content, a paragraph and a
pair; any other name is unknown.
*/
static djinterp::DContentResolver
d_tests_doc_l_cpp_resolve(void)
{
    return [](const djinterp::DLayoutAtom& _ref)
        -> djinterp::DMaybe<djinterp::DRenderAction>
    {
        if ( (_ref.key.empty()) ||
             (_ref.key[0] != 'k') )
        {
            return djinterp::nothing<djinterp::DRenderAction>();
        }

        const std::string key = _ref.key;

        return djinterp::just<djinterp::DRenderAction>(
            [key](djinterp::DDocumentRenderer& _renderer)
            {
                djinterp::DDocAttributes from;

                from.set("from", key);
                _renderer.paragraph("body of " + key, from);
                _renderer.key_value(key, "v", djinterp::DDocAttributes());
            });
    };
}

/*
d_tests_doc_l_c_resolve
  The C resolver, as d_tests_doc_l_cpp_resolve.
*/
static int32_t
d_tests_doc_l_c_resolve(
    void*                         _context,
    const struct dj_layout_atom*  _ref,
    const struct dj_doc_renderer* _renderer,
    int32_t*                      _found
)
{
    struct dj_doc_attributes from;
    struct dj_doc_attributes none;
    const std::string        key  = _ref->text;
    const std::string        body = "body of " + key;
    int32_t                  done = 0;

    (void)_context;
    *_found = 0;

    if (key.empty() || (key[0] != 'k'))
    {
        return 1;
    }

    *_found = 1;
    d_doc_attributes_init(&from);
    d_doc_attributes_init(&none);
    done = d_doc_attributes_set(&from, "from", key.c_str())  &&
           d_doc_render_paragraph(_renderer, body.c_str(), body.size(),
                                  &from)                     &&
           d_doc_render_key_value(_renderer, key.c_str(), key.size(), "v",
                                  1u, &none);
    d_doc_attributes_free(&from);

    return done;
}

/*
DTestsDocLLog
  A C++ renderer that records every call, with its arguments and its hints
in order.
*/
class DTestsDocLLog
    : public djinterp::DDocumentRenderer
{
public:
    std::string log;

    void begin_document(const djinterp::DDocAttributes& _a) override
    {
        log += "D" + d_tests_doc_l_cpp_hints(_a) + "\n";
    }

    void end_document() override { log += "d\n"; }

    void heading(std::size_t _l, const std::string& _t,
                 const djinterp::DDocAttributes& _a) override
    {
        log += "H" + std::to_string(_l) + "[" + _t + "]" +
               d_tests_doc_l_cpp_hints(_a) + "\n";
    }

    void paragraph(const std::string& _t,
                   const djinterp::DDocAttributes& _a) override
    {
        log += "P[" + _t + "]" + d_tests_doc_l_cpp_hints(_a) + "\n";
    }

    void key_value(const std::string& _k, const std::string& _v,
                   const djinterp::DDocAttributes& _a) override
    {
        log += "K[" + _k + "][" + _v + "]" + d_tests_doc_l_cpp_hints(_a) +
               "\n";
    }

    void rule(const djinterp::DDocAttributes& _a) override
    {
        log += "-" + d_tests_doc_l_cpp_hints(_a) + "\n";
    }

    void vertical_space(double _amount,
                        const djinterp::DDocAttributes& _a) override
    {
        char number[32];  // filled before it is read

        (void)std::snprintf(number, sizeof(number), "%g", _amount);
        log += "S" + std::string(number) + d_tests_doc_l_cpp_hints(_a) + "\n";
    }

    void page_break() override { log += "B\n"; }

    void begin_list(bool _o, const djinterp::DDocAttributes& _a) override
    {
        log += std::string(_o ? "O" : "U") + d_tests_doc_l_cpp_hints(_a) +
               "\n";
    }

    void list_item(const std::string& _t,
                   const djinterp::DDocAttributes& _a) override
    {
        log += "I[" + _t + "]" + d_tests_doc_l_cpp_hints(_a) + "\n";
    }

    void end_list() override { log += "u\n"; }

    void begin_table(const djinterp::DDocAttributes& _a) override
    {
        log += "T" + d_tests_doc_l_cpp_hints(_a) + "\n";
    }

    void table_column(const std::string& _h,
                      const djinterp::DDocAttributes& _a) override
    {
        log += "C[" + _h + "]" + d_tests_doc_l_cpp_hints(_a) + "\n";
    }

    void begin_row(const djinterp::DDocAttributes& _a) override
    {
        log += "R" + d_tests_doc_l_cpp_hints(_a) + "\n";
    }

    void cell(const std::string& _t,
              const djinterp::DDocAttributes& _a) override
    {
        log += "c[" + _t + "]" + d_tests_doc_l_cpp_hints(_a) + "\n";
    }

    void end_row() override { log += "r\n"; }
    void end_table() override { log += "t\n"; }

protected:
    void write_line(const std::string& _t,
                    const djinterp::DDocAttributes& _a) override
    {
        log += "L[" + _t + "]" + d_tests_doc_l_cpp_hints(_a) + "\n";
    }
};

// the C recorder's slots, as DTestsDocLLog's
#define D_TESTS_DOC_L_LOG(x) (*static_cast<std::string*>(x))

static int32_t d_tests_doc_l_c_doc(void* x, const struct dj_doc_attributes* a)
{ D_TESTS_DOC_L_LOG(x) += "D" + d_tests_doc_l_c_hints(a) + "\n"; return 1; }

static int32_t d_tests_doc_l_c_end_doc(void* x)
{ D_TESTS_DOC_L_LOG(x) += "d\n"; return 1; }

static int32_t d_tests_doc_l_c_heading(void* x, size_t l, const char* t,
                                       size_t n,
                                       const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_L_LOG(x) += "H" + std::to_string(l) + "[" + std::string(t, n) +
                            "]" + d_tests_doc_l_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_l_c_paragraph(void* x, const char* t, size_t n,
                                         const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_L_LOG(x) += "P[" + std::string(t, n) + "]" +
                            d_tests_doc_l_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_l_c_kv(void* x, const char* k, size_t kn,
                                  const char* v, size_t vn,
                                  const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_L_LOG(x) += "K[" + std::string(k, kn) + "][" +
                            std::string(v, vn) + "]" +
                            d_tests_doc_l_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_l_c_rule(void* x,
                                    const struct dj_doc_attributes* a)
{ D_TESTS_DOC_L_LOG(x) += "-" + d_tests_doc_l_c_hints(a) + "\n"; return 1; }

static int32_t d_tests_doc_l_c_space(void* x, double amount,
                                     const struct dj_doc_attributes* a)
{
    char number[32];  // filled before it is read

    (void)std::snprintf(number, sizeof(number), "%g", amount);
    D_TESTS_DOC_L_LOG(x) += "S" + std::string(number) +
                            d_tests_doc_l_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_l_c_break(void* x)
{ D_TESTS_DOC_L_LOG(x) += "B\n"; return 1; }

static int32_t d_tests_doc_l_c_list(void* x, int32_t o,
                                    const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_L_LOG(x) += std::string(o ? "O" : "U") +
                            d_tests_doc_l_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_l_c_item(void* x, const char* t, size_t n,
                                    const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_L_LOG(x) += "I[" + std::string(t, n) + "]" +
                            d_tests_doc_l_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_l_c_end_list(void* x)
{ D_TESTS_DOC_L_LOG(x) += "u\n"; return 1; }

static int32_t d_tests_doc_l_c_table(void* x,
                                     const struct dj_doc_attributes* a)
{ D_TESTS_DOC_L_LOG(x) += "T" + d_tests_doc_l_c_hints(a) + "\n"; return 1; }

static int32_t d_tests_doc_l_c_column(void* x, const char* t, size_t n,
                                      const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_L_LOG(x) += "C[" + std::string(t, n) + "]" +
                            d_tests_doc_l_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_l_c_row(void* x, const struct dj_doc_attributes* a)
{ D_TESTS_DOC_L_LOG(x) += "R" + d_tests_doc_l_c_hints(a) + "\n"; return 1; }

static int32_t d_tests_doc_l_c_cell(void* x, const char* t, size_t n,
                                    const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_L_LOG(x) += "c[" + std::string(t, n) + "]" +
                            d_tests_doc_l_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_l_c_end_row(void* x)
{ D_TESTS_DOC_L_LOG(x) += "r\n"; return 1; }

static int32_t d_tests_doc_l_c_end_table(void* x)
{ D_TESTS_DOC_L_LOG(x) += "t\n"; return 1; }

static int32_t d_tests_doc_l_c_line(void* x, const char* t, size_t n,
                                    const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_L_LOG(x) += "L[" + std::string(t, n) + "]" +
                            d_tests_doc_l_c_hints(a) + "\n";
    return 1;
}

/*
d_tests_doc_l_recorder
  The C recorder's table over a log.
*/
static struct dj_doc_renderer
d_tests_doc_l_recorder(
    std::string* _log
)
{
    struct dj_doc_renderer r = {};

    r.size           = sizeof(r);
    r.context        = _log;
    r.write_line     = d_tests_doc_l_c_line;
    r.begin_document = d_tests_doc_l_c_doc;
    r.end_document   = d_tests_doc_l_c_end_doc;
    r.heading        = d_tests_doc_l_c_heading;
    r.paragraph      = d_tests_doc_l_c_paragraph;
    r.key_value      = d_tests_doc_l_c_kv;
    r.rule           = d_tests_doc_l_c_rule;
    r.vertical_space = d_tests_doc_l_c_space;
    r.page_break     = d_tests_doc_l_c_break;
    r.begin_list     = d_tests_doc_l_c_list;
    r.list_item      = d_tests_doc_l_c_item;
    r.end_list       = d_tests_doc_l_c_end_list;
    r.begin_table    = d_tests_doc_l_c_table;
    r.table_column   = d_tests_doc_l_c_column;
    r.begin_row      = d_tests_doc_l_c_row;
    r.cell           = d_tests_doc_l_c_cell;
    r.end_row        = d_tests_doc_l_c_end_row;
    r.end_table      = d_tests_doc_l_c_end_table;

    return r;
}

/*
DTestsDocLMeta
  A metadata bag drawn at random, in both tiers.
*/
struct DTestsDocLMeta
{
    djinterp::DDocAttributes cpp;
    struct dj_doc_attributes c;

    explicit DTestsDocLMeta(DTestsDocLRandom& _random)
        : cpp()
    {
        static const char* const keys[] =
        {
            "title", "subtitle", "author", "date", "m1", "kA", ""
        };
        const std::size_t count = _random.below(5u);

        d_doc_attributes_init(&c);

        for (std::size_t i = 0; i < count; ++i)
        {
            const char* key   = _random.pick(keys);
            const char* value = _random.pick(d_tests_doc_l_field_values);

            cpp.set(key, value);
            (void)d_doc_attributes_set(&c, key, value);
        }
    }

    ~DTestsDocLMeta()
    {
        d_doc_attributes_free(&c);
    }
};


//==============================================================================
// 4.  THE GROUPS
//==============================================================================

// the pieces random texts are made of
static const char* const d_tests_doc_l_tokens[] =
{
    "section", "content", "table", "cover", "toc", "clearpage", "group",
    "part", "meta", "text", "foo", "Section", "x_y", "\"Intro\"", "\"\"",
    "\"a b\"", "\"line\nbreak\"", "title=\"T\"", "style = \"lead\"", "k=",
    "k=v", "{", "}", "{ }", "=", "9", "\"", " ", "\n", "\t", " ", " ",
    "h1", "x9_y", "\xc3\xa9t\xc3\xa9", "'single'", "\"a\\\"b\"",
    "'it\\'s'", "\"back\\\\slash\"", "\"trail\\", "@", "\f", "\v", "\r",
    "'", "k='v'", "title='T'", "content'n'"
};

/*
d_tests_doc_l_text
  A report's text, with random whitespace between its tokens.
*/
static void
d_tests_doc_l_text(
    DTestsDocLRandom&     _random,
    const DTestsDocLSpec& _spec,
    std::string&          _out
)
{
    static const char* const spaces[] = { " ", "\n", "\t", "  ", " \r\n " };

    _out += _random.pick(spaces);

    if (_spec.leaf)
    {
        _out += _spec.table ? "table" : "content";
        _out += _random.pick(spaces);
        _out += "\"" + _spec.text + "\"";

        return;
    }

    static const char* const words[] =
    {
        "body", "cover", "clearpage", "toc", "section"
    };

    _out += words[_spec.op];

    if (_spec.op == 4)
    {
        _out += std::string(_random.pick(spaces)) + "\"" +
                _spec.bag[0].second + "\"";
    }
    else
    {
        for (const auto& field : _spec.bag)
        {
            _out += std::string(_random.pick(spaces)) + field.first +
                    (_random.coin() ? " = " : "=") + "\"" + field.second +
                    "\"";
        }
    }

    if ( (_spec.kids.empty()) &&
         (_random.coin()) )
    {
        return;
    }

    _out += std::string(_random.pick(spaces)) + "{";

    for (const DTestsDocLSpec& kid : _spec.kids)
    {
        d_tests_doc_l_text(_random, kid, _out);
    }

    _out += std::string(_random.pick(spaces)) + "}";

    return;
}

/*
d_tests_doc_l_report_text
  A report's whole text: its body's children, then trailing space.
*/
static std::string
d_tests_doc_l_report_text(
    DTestsDocLRandom&     _random,
    const DTestsDocLSpec& _report
)
{
    std::string out;

    for (const DTestsDocLSpec& kid : _report.kids)
    {
        d_tests_doc_l_text(_random, kid, out);
    }

    return _random.coin() ? out : (out + " \n");
}

/*
d_tests_doc_l_parse_same
  Parses a text in both tiers under one grammar: whether they agree, tree
or error; `_ok` counts the parses that succeeded.
*/
static bool
d_tests_doc_l_parse_same(
    const std::string&                                   _text,
    const djinterp::DLayoutGrammar<djinterp::DReportOp>& _cpp_grammar,
    const struct dj_layout_grammar*                      _c_grammar,
    int&                                                 _ok
)
{
    struct dj_layout_node        c_tree;
    struct dj_layout_parse_error error;
    bool                         same = false;

    d_layout_parse_error_init(&error);

    const auto cpp = djinterp::parse_document<djinterp::DReportOp>(
        _text, _cpp_grammar);
    const bool parsed = (d_layout_parse(_text.data(), _text.size(), _c_grammar,
                                        &c_tree, &error) != 0);

    if (cpp.ok() && parsed)
    {
        same = (d_tests_doc_l_cpp_spell(cpp.value()) ==
                d_tests_doc_l_c_spell(&c_tree));
        ++_ok;
    }
    else if ( (!cpp.ok()) &&
              (!parsed) )
    {
        same = (cpp.error().status() == error.status)  &&
               (cpp.error().offset() == error.offset)  &&
               (cpp.error().message() ==
                std::string((error.message.text != NULL) ? error.message.text
                                                         : "",
                            error.message.size));
    }

    d_layout_node_free(&c_tree);
    d_layout_parse_error_free(&error);

    return same;
}

/*
d_tests_doc_l_parse_group
  Tests the following:
  - random token soups parse to one tree or one error in both tiers, under
    both grammars
  - valid reports cut and spliced at random do too
  - and many of each parse, and many fail
*/
static void
d_tests_doc_l_parse_group(void)
{
    static const char splices[] = "{}\"= a_\n9'\\@";
    DTestsDocLRandom  random;
    const auto        report = djinterp::report_grammar();
    const auto        custom = d_tests_doc_l_cpp_grammar();
    int               same   = 0;
    int               ok     = 0;
    const int         rounds = 3000;

    random.state = 0x1A7007ull;

    for (int round = 0; round < rounds; ++round)
    {
        std::string text;

        if ((round % 2) == 0)
        {
            const std::size_t count = random.below(14u);

            for (std::size_t i = 0; i < count; ++i)
            {
                text += random.pick(d_tests_doc_l_tokens);
                text += random.coin() ? " " : "";
            }
        }
        else
        {
            text = d_tests_doc_l_report_text(random,
                                             d_tests_doc_l_report(random));

            for (std::size_t cut = random.below(3u); cut > 0u; --cut)
            {
                const std::size_t at = random.below(text.size() + 1u);

                if (random.coin() && (at < text.size()))
                {
                    text.erase(at, 1u);
                }
                else
                {
                    text.insert(at, 1u,
                                splices[random.below(sizeof(splices) - 1u)]);
                }
            }
        }

        const bool under_report = random.coin();

        if (d_tests_doc_l_parse_same(
                text,
                under_report ? report : custom,
                under_report ? d_report_grammar() : &d_tests_doc_l_c_grammar,
                ok))
        {
            ++same;
        }
    }

    D_TESTS_DOC_L_CHECK(same == rounds);
    D_TESTS_DOC_L_CHECK(ok > (rounds / 6));
    D_TESTS_DOC_L_CHECK(ok < ((rounds * 5) / 6));

    return;
}

/*
d_tests_doc_l_cpp_cover
  A cover of up to three fields, by the C++'s initializer-list function.
*/
static DTestsDocLDoc
d_tests_doc_l_cpp_cover(
    const DTestsDocLSpec& _spec
)
{
    const auto& f = _spec.bag;

    switch (f.size())
    {
        case 0u:  return djinterp::cover({});
        case 1u:  return djinterp::cover({ f[0] });
        case 2u:  return djinterp::cover({ f[0], f[1] });
        default:  return djinterp::cover({ f[0], f[1], f[2] });
    }
}

/*
d_tests_doc_l_cpp_term
  A report's node by the C++ dialect's functions.
*/
static DTestsDocLDoc
d_tests_doc_l_cpp_term(
    const DTestsDocLSpec& _spec
)
{
    if (_spec.leaf)
    {
        return _spec.table ? djinterp::table(_spec.text)
                           : djinterp::content(_spec.text);
    }

    std::vector<DTestsDocLDoc> kids;

    for (const DTestsDocLSpec& kid : _spec.kids)
    {
        kids.push_back(d_tests_doc_l_cpp_term(kid));
    }

    switch (_spec.op)
    {
        case 0:  return djinterp::body(kids);
        case 1:  return d_tests_doc_l_cpp_cover(_spec);
        case 2:  return djinterp::clearpage();
        case 3:  return djinterp::toc();
        default: return djinterp::section(_spec.bag[0].second, kids);
    }
}

/*
d_tests_doc_l_cpp_cursor
  A report's children by the C++ DReportDocument.
*/
static void
d_tests_doc_l_cpp_cursor(
    const DTestsDocLSpec&      _spec,
    djinterp::DReportDocument& _doc
)
{
    for (const DTestsDocLSpec& kid : _spec.kids)
    {
        const auto& f = kid.bag;

        if (kid.leaf)
        {
            (void)(kid.table ? _doc.table(kid.text) : _doc.content(kid.text));
        }
        else if (kid.op == 1)
        {
            if (f.size() == 0u)      { (void)_doc.cover({}); }
            else if (f.size() == 1u) { (void)_doc.cover({ f[0] }); }
            else if (f.size() == 2u) { (void)_doc.cover({ f[0], f[1] }); }
            else                     { (void)_doc.cover({ f[0], f[1], f[2] }); }
        }
        else if (kid.op == 2)
        {
            (void)_doc.clearpage();
        }
        else if (kid.op == 3)
        {
            (void)_doc.toc();
        }
        else
        {
            (void)_doc.open_section(kid.bag[0].second);
            d_tests_doc_l_cpp_cursor(kid, _doc);
            (void)_doc.close_section();
        }
    }

    return;
}

/*
d_tests_doc_l_cpp_spec
  A report's node by the C++ spec structs.
*/
static djinterp::DSpecNode<djinterp::DReportOp>
d_tests_doc_l_cpp_spec(
    const DTestsDocLSpec& _spec
)
{
    if (_spec.leaf)
    {
        if (_spec.table)
        {
            return djinterp::DTableSpec{ _spec.text };
        }

        return djinterp::DContentSpec{ _spec.text };
    }

    std::vector<djinterp::DSpecNode<djinterp::DReportOp> > kids;

    for (const DTestsDocLSpec& kid : _spec.kids)
    {
        kids.push_back(d_tests_doc_l_cpp_spec(kid));
    }

    switch (_spec.op)
    {
        case 1:  return djinterp::DCoverSpec{ _spec.bag };
        case 2:  return djinterp::DBreakSpec{};
        case 3:  return djinterp::DTocSpec{};
        default: return djinterp::DSectionSpec{ _spec.bag[0].second, kids };
    }
}

/*
d_tests_doc_l_c_report
  A report's children by C's add functions.
*/
static bool
d_tests_doc_l_c_report(
    const DTestsDocLSpec&  _spec,
    struct dj_layout_node* _parent
)
{
    bool ok = true;

    for (const DTestsDocLSpec& kid : _spec.kids)
    {
        struct dj_doc_attributes fields;
        struct dj_layout_node*   node = NULL;

        if (kid.leaf)
        {
            node = kid.table ? d_report_add_table(_parent, kid.text.c_str())
                             : d_report_add_content(_parent, kid.text.c_str());
        }
        else if (kid.op == 1)
        {
            ok   = ok && d_tests_doc_l_c_bag(kid, &fields);
            node = d_report_add_cover(_parent, &fields);
            d_doc_attributes_free(&fields);
        }
        else if (kid.op == 2)
        {
            node = d_report_add_clearpage(_parent);
        }
        else if (kid.op == 3)
        {
            node = d_report_add_toc(_parent);
        }
        else
        {
            node = d_report_add_section(_parent, kid.bag[0].second.c_str());
            ok   = ok && (node != NULL) && d_tests_doc_l_c_report(kid, node);
        }

        ok = ok && (node != NULL);
    }

    return ok;
}

/*
d_tests_doc_l_c_cursor
  A report's children by C's report cursor.
*/
static bool
d_tests_doc_l_c_cursor(
    const DTestsDocLSpec&    _spec,
    struct dj_layout_cursor* _cursor
)
{
    bool ok = true;

    for (const DTestsDocLSpec& kid : _spec.kids)
    {
        struct dj_doc_attributes fields;

        if (kid.leaf)
        {
            ok = ok && (kid.table
                            ? d_report_cursor_table(_cursor, kid.text.c_str())
                            : d_report_cursor_content(_cursor,
                                                      kid.text.c_str()));
        }
        else if (kid.op == 1)
        {
            ok = ok && d_tests_doc_l_c_bag(kid, &fields) &&
                 d_report_cursor_cover(_cursor, &fields);
            d_doc_attributes_free(&fields);
        }
        else if (kid.op == 2)
        {
            ok = ok && d_report_cursor_clearpage(_cursor);
        }
        else if (kid.op == 3)
        {
            ok = ok && d_report_cursor_toc(_cursor);
        }
        else
        {
            ok = ok                                                       &&
                 d_report_cursor_open_section(_cursor,
                                              kid.bag[0].second.c_str())  &&
                 d_tests_doc_l_c_cursor(kid, _cursor)                     &&
                 d_report_cursor_close_section(_cursor);
        }
    }

    return ok;
}

/*
d_tests_doc_l_surfaces_group
  Tests the following:
  - random reports give one tree from the C++'s functions, cursor, spec
    and text, and from C's add functions, cursor and text
  - and the cursor's depth is back to the root after each report
*/
static void
d_tests_doc_l_surfaces_group(void)
{
    DTestsDocLRandom random;
    int              same   = 0;
    int              depths = 0;
    int              deep   = 0;
    const int        rounds = 400;

    random.state = 0x5EAF00Dull;

    for (int round = 0; round < rounds; ++round)
    {
        const DTestsDocLSpec spec = d_tests_doc_l_report(random);
        const std::string    text = d_tests_doc_l_report_text(random, spec);
        const std::string    want =
            d_tests_doc_l_cpp_spell(d_tests_doc_l_cpp_term(spec));
        djinterp::DReportDocument cursor;
        djinterp::DDocumentSpec   whole;
        struct dj_layout_node     added;
        struct dj_layout_node     built;
        struct dj_layout_node     parsed;
        struct dj_layout_cursor   c_cursor;

        d_tests_doc_l_cpp_cursor(spec, cursor);

        for (const DTestsDocLSpec& kid : spec.kids)
        {
            whole.children.push_back(d_tests_doc_l_cpp_spec(kid));
        }

        const auto from_text = djinterp::parse_document<djinterp::DReportOp>(
            text, djinterp::report_grammar());
        bool       ok        = (d_report_body_init(&added) != 0)  &&
                               d_tests_doc_l_c_report(spec, &added);

        ok = ok && (d_report_cursor_init(&c_cursor) != 0)         &&
             d_tests_doc_l_c_cursor(spec, &c_cursor);
        depths += (d_layout_cursor_depth(&c_cursor) == 1u) ? 1 : 0;
        ok = ok && (d_layout_cursor_build(&c_cursor, &built) != 0);
        ok = ok && (d_layout_parse(text.data(), text.size(),
                                   d_report_grammar(), &parsed, NULL) != 0);
        ok = ok && from_text.ok();
        deep += (want.find("B4{title=") != want.rfind("B4{title=")) ? 1 : 0;

        if ( ok                                                             &&
             (d_tests_doc_l_cpp_spell(cursor.build()) == want)              &&
             (d_tests_doc_l_cpp_spell(djinterp::to_layout(whole)) == want)  &&
             (d_tests_doc_l_cpp_spell(from_text.value()) == want)           &&
             (d_tests_doc_l_c_spell(&added) == want)                        &&
             (d_tests_doc_l_c_spell(&built) == want)                        &&
             (d_tests_doc_l_c_spell(&parsed) == want) )
        {
            ++same;
        }

        d_layout_cursor_free(&c_cursor);
        d_layout_node_free(&added);
        d_layout_node_free(&built);
        d_layout_node_free(&parsed);
    }

    D_TESTS_DOC_L_CHECK(same == rounds);
    D_TESTS_DOC_L_CHECK(depths == rounds);
    D_TESTS_DOC_L_CHECK(deep > (rounds / 10));

    return;
}

/*
d_tests_doc_l_outline_same
  Whether both tiers' outlines of a tree agree, entry for entry; `_rows`
counts the entries.
*/
static bool
d_tests_doc_l_outline_same(
    const DTestsDocLDoc&                                    _cpp,
    const struct dj_layout_node*                            _c,
    const djinterp::DLayoutSignature<djinterp::DReportOp>& _cpp_sig,
    const struct dj_layout_signature*                       _c_sig,
    int&                                                    _rows
)
{
    struct dj_layout_outline c;
    const auto rows = djinterp::outline(_cpp, _cpp_sig);
    bool       same = (d_layout_outline(_c, _c_sig, &c) != 0) &&
                      (c.count == rows.size());

    for (std::size_t i = 0; same && (i < rows.size()); ++i)
    {
        same = (rows[i].number == c.entries[i].number)  &&
               (rows[i].title == c.entries[i].title)    &&
               (rows[i].anchor == c.entries[i].anchor)  &&
               (rows[i].level == c.entries[i].level);
    }

    _rows += static_cast<int>(rows.size());
    d_layout_outline_free(&c);

    return same;
}

/*
d_tests_doc_l_interpret_group
  Tests the following:
  - random trees of known and unknown constructs, every kind of leaf, and
    hints that do and do not hold numbers and levels, are built alike
  - and under the report's signature and a second one give one numbered
    tree, one outline and one call log, the document rendered with a
    resolver that knows some names and metadata drawn at random
  - and one log when emitted with no context at all
*/
static void
d_tests_doc_l_interpret_group(void)
{
    DTestsDocLRandom random;
    const auto       report  = djinterp::make_report_signature();
    const auto       custom  = d_tests_doc_l_cpp_custom();
    int              built   = 0;
    int              trees   = 0;
    int              lines   = 0;
    int              logs    = 0;
    int              bare    = 0;
    int              rows    = 0;
    int              unknown = 0;
    const int        rounds  = 600;

    random.state = 0xA11C0DEull;

    for (int round = 0; round < rounds; ++round)
    {
        DTestsDocLSpec spec = d_tests_doc_l_generic(random, 0);

        if (random.below(4u) != 0u)
        {
            spec.leaf = false;
            spec.op   = 0;
        }

        const DTestsDocLDoc  cpp = d_tests_doc_l_cpp(spec);
        const DTestsDocLMeta meta(random);
        struct dj_layout_node c;
        const bool made = d_tests_doc_l_c(spec, &c);

        built += (made &&
                  (d_tests_doc_l_cpp_spell(cpp) == d_tests_doc_l_c_spell(&c)))
                     ? 1 : 0;

        for (int which = 0; which < 2; ++which)
        {
            const auto& cpp_sig = (which == 0) ? report : custom;
            const struct dj_layout_signature* c_sig =
                (which == 0) ? d_report_signature() : &d_tests_doc_l_c_custom;
            struct dj_layout_node numbered;
            DTestsDocLLog         cpp_log;
            std::string           c_log;
            const struct dj_doc_renderer recorder =
                d_tests_doc_l_recorder(&c_log);

            const bool renumbered = (d_layout_renumber(&c, c_sig,
                                                       &numbered) != 0);

            trees += (renumbered &&
                      (d_tests_doc_l_cpp_spell(djinterp::renumber(cpp,
                                                                  cpp_sig)) ==
                       d_tests_doc_l_c_spell(&numbered))) ? 1 : 0;
            lines += d_tests_doc_l_outline_same(
                         djinterp::renumber(cpp, cpp_sig), &numbered, cpp_sig,
                         c_sig, rows) ? 1 : 0;

            djinterp::render_document(cpp, cpp_sig,
                                      d_tests_doc_l_cpp_resolve(), meta.cpp,
                                      cpp_log);
            logs += ((d_layout_render_document(&c, c_sig,
                                               d_tests_doc_l_c_resolve, NULL,
                                               &meta.c, &recorder) != 0) &&
                     (cpp_log.log == c_log)) ? 1 : 0;
            unknown += (c_log.find("[unresolved: ") != std::string::npos)
                           ? 1 : 0;
            d_layout_node_free(&numbered);
        }

        {
            DTestsDocLLog                 cpp_log;
            std::string                   c_log;
            const struct dj_doc_renderer  recorder =
                d_tests_doc_l_recorder(&c_log);
            const djinterp::DRenderCtx    ctx;
            const djinterp::DRenderAction action =
                djinterp::emit(cpp, report, ctx);

            action(cpp_log);
            bare += ((d_layout_emit(&c, d_report_signature(), NULL,
                                    &recorder) != 0) &&
                     (cpp_log.log == c_log)) ? 1 : 0;
        }

        d_layout_node_free(&c);
    }

    D_TESTS_DOC_L_CHECK(built == rounds);
    D_TESTS_DOC_L_CHECK(trees == (2 * rounds));
    D_TESTS_DOC_L_CHECK(lines == (2 * rounds));
    D_TESTS_DOC_L_CHECK(logs == (2 * rounds));
    D_TESTS_DOC_L_CHECK(bare == rounds);
    D_TESTS_DOC_L_CHECK(rows > rounds);
    D_TESTS_DOC_L_CHECK(unknown > (rounds / 4));

    return;
}

/*
DTestsDocLTagger
  The C++ tagger: each call takes the next number from a shared count, and
names the atom's text or the construct.
*/
struct DTestsDocLTagger
{
    int* count;

    djinterp::DDocAttributes operator()(const djinterp::DLayoutAtom& _a) const
    {
        djinterp::DDocAttributes bag;

        bag.set("n", std::to_string((*count)++));
        bag.set("w", (_a.kind == djinterp::DLayoutAtom::kind_literal)
                         ? _a.value
                         : _a.key);

        return bag;
    }

    djinterp::DDocAttributes operator()(const djinterp::DReportOp& _op) const
    {
        djinterp::DDocAttributes bag;

        bag.set("n", std::to_string((*count)++));
        bag.set("w", "op" + std::to_string(static_cast<int>(_op)));

        return bag;
    }
};

/*
d_tests_doc_l_c_tag
  The C tagger, as DTestsDocLTagger.
*/
static int32_t
d_tests_doc_l_c_tag(
    void*                        _context,
    const struct dj_layout_node* _node,
    struct dj_doc_attributes*    _bag
)
{
    int*              count = static_cast<int*>(_context);
    const std::string n     = std::to_string((*count)++);
    const std::string w     = _node->is_leaf
                                  ? std::string(_node->atom.text)
                                  : ("op" + std::to_string(_node->op));

    return d_doc_attributes_set(_bag, "n", n.c_str()) &&
           d_doc_attributes_set(_bag, "w", w.c_str());
}

/*
d_tests_doc_l_annotate_group
  Tests the following:
  - random trees, forgotten and tagged, give one tree in both tiers: the
    same hints in the same order of calls, children before parents
  - and copies of trees are the trees
*/
static void
d_tests_doc_l_annotate_group(void)
{
    DTestsDocLRandom random;
    int              same   = 0;
    int              copies = 0;
    const int        rounds = 300;

    random.state = 0x7A66EDull;

    for (int round = 0; round < rounds; ++round)
    {
        const DTestsDocLSpec spec = d_tests_doc_l_generic(random, 0);
        const DTestsDocLDoc  cpp  = d_tests_doc_l_cpp(spec);
        int                  cpp_count = 0;
        int                  c_count   = 0;
        struct dj_layout_node c;
        struct dj_layout_node copy;
        bool ok = d_tests_doc_l_c(spec, &c) &&
                  (d_layout_node_copy(&c, &copy) != 0);

        copies += (ok && (d_tests_doc_l_c_spell(&copy) ==
                          d_tests_doc_l_c_spell(&c))) ? 1 : 0;

        const DTestsDocLDoc tagged =
            djinterp::annotate<djinterp::DReportOp, djinterp::DLayoutAtom>(
                djinterp::forget(cpp), DTestsDocLTagger{ &cpp_count });

        d_layout_forget(&copy);
        ok = ok && (d_layout_annotate(&copy, d_tests_doc_l_c_tag,
                                      &c_count) != 0);
        same += (ok && (d_tests_doc_l_cpp_spell(tagged) ==
                        d_tests_doc_l_c_spell(&copy))) ? 1 : 0;

        d_layout_node_free(&copy);
        d_layout_node_free(&c);
    }

    D_TESTS_DOC_L_CHECK(same == rounds);
    D_TESTS_DOC_L_CHECK(copies == rounds);

    return;
}

/*
d_tests_doc_l_formats_group
  Tests the following:
  - random reports, rendered with metadata and the resolver, give one
    document in every format both tiers' dialects serve, and the same
    formats are served
*/
static void
d_tests_doc_l_formats_group(void)
{
    DTestsDocLRandom random;
    const auto       report = djinterp::make_report_signature();
    int              same   = 0;
    int              served = 0;
    const int        rounds = 150;

    random.state = 0xF0E3A7ull;

    for (int round = 0; round < rounds; ++round)
    {
        const DTestsDocLSpec spec = d_tests_doc_l_report(random);
        const DTestsDocLDoc  cpp  = d_tests_doc_l_cpp(spec);
        const DTestsDocLMeta meta(random);
        struct dj_layout_node c;
        const bool made = d_tests_doc_l_c(spec, &c);
        bool       all  = made;

        for (int f = 0; f < static_cast<int>(D_DOC_FORMAT_COUNT); ++f)
        {
            auto dialect = djinterp::make_document_dialect(
                static_cast<djinterp::DDocumentFormat>(f));
            struct dj_doc_dialect c_dialect;
            size_t                length = 0u;

            (void)d_doc_dialect_init(&c_dialect, f);

            if ( (dialect.valid()) &&
                 (d_doc_dialect_valid(&c_dialect)) )
            {
                djinterp::render_document(cpp, report,
                                          d_tests_doc_l_cpp_resolve(),
                                          meta.cpp, dialect.renderer());

                const int32_t rendered = d_layout_render_document(
                    &c, d_report_signature(), d_tests_doc_l_c_resolve, NULL,
                    &meta.c, d_doc_dialect_renderer(&c_dialect));
                const char*   text = d_doc_dialect_text(&c_dialect, &length);

                all = all && (rendered != 0) &&
                      (std::string((text != NULL) ? text : "", length) ==
                       dialect.str());
                ++served;
            }
            else
            {
                all = all && (dialect.valid() ==
                              (d_doc_dialect_valid(&c_dialect) != 0));
            }

            d_doc_dialect_free(&c_dialect);
        }

        same += all ? 1 : 0;
        d_layout_node_free(&c);
    }

    D_TESTS_DOC_L_CHECK(same == rounds);
    D_TESTS_DOC_L_CHECK(served >= (rounds * 4));

    return;
}

/*
d_tests_doc_l_parse_one
  Parses a text in C under the report's grammar: whether the outcome is the
one given, its status, offset and message, or its tree's spelling.
*/
static bool
d_tests_doc_l_parse_one(
    const char* _text,
    int32_t     _status,
    size_t      _offset,
    const char* _want
)
{
    struct dj_layout_node        tree;
    struct dj_layout_parse_error error;
    bool                         same = false;

    d_layout_parse_error_init(&error);

    if (d_layout_parse_z(_text, d_report_grammar(), &tree, &error) != 0)
    {
        same = (_status == D_LAYOUT_PARSE_OK) &&
               (d_tests_doc_l_c_spell(&tree) == _want);
    }
    else
    {
        same = (error.status == _status) && (error.offset == _offset)  &&
               (std::string(error.message.text, error.message.size) ==
                _want)                                                 &&
               (tree.children.count == 0u) && (tree.bag.count == 0u);
    }

    d_layout_node_free(&tree);
    d_layout_parse_error_free(&error);

    return same;
}

/*
d_tests_doc_l_edges_group
  Tests the following:
  - each parse error, spelled out, with its status, offset and message;
    an empty text and a quoted argument left open
  - a leaf word of a kind out of range makes a body reference
  - parse_level's readings, against the C++'s
  - the cursor: closing the root does nothing, building closes what is
    open, a bad kind fails it, and a failed or built cursor takes no calls
  - a construct with no descriptor renders its children; a NULL resolver
    leaves references unresolved
  - NULL arguments are refused, and free functions take NULL
*/
static void
d_tests_doc_l_edges_group(void)
{
    D_TESTS_DOC_L_CHECK(d_tests_doc_l_parse_one("", D_LAYOUT_PARSE_OK, 0u,
                                                "B0{}()"));
    D_TESTS_DOC_L_CHECK(d_tests_doc_l_parse_one(
        "  content", D_LAYOUT_PARSE_FAILURE, 2u,
        "content construct 'content' needs a name"));
    D_TESTS_DOC_L_CHECK(d_tests_doc_l_parse_one(
        "toc foo", D_LAYOUT_PARSE_FAILURE, 4u, "unknown construct 'foo'"));
    D_TESTS_DOC_L_CHECK(d_tests_doc_l_parse_one(
        "toc }", D_LAYOUT_PARSE_FAILURE, 4u, "expected a construct keyword"));
    D_TESTS_DOC_L_CHECK(d_tests_doc_l_parse_one(
        "section \"A\" {", D_LAYOUT_PARSE_END_OF_INPUT, 13u,
        "unterminated '{' block"));
    D_TESTS_DOC_L_CHECK(d_tests_doc_l_parse_one(
        "cover title= x", D_LAYOUT_PARSE_FAILURE, 13u,
        "expected a quoted attribute value"));
    D_TESTS_DOC_L_CHECK(d_tests_doc_l_parse_one(
        "section \"open", D_LAYOUT_PARSE_END_OF_INPUT, 8u,
        "unterminated string"));
    D_TESTS_DOC_L_CHECK(d_tests_doc_l_parse_one(
        "cover title='x", D_LAYOUT_PARSE_END_OF_INPUT, 12u,
        "unterminated string"));
    D_TESTS_DOC_L_CHECK(d_tests_doc_l_parse_one(
        "h1", D_LAYOUT_PARSE_FAILURE, 0u, "unknown construct 'h1'"));
    D_TESTS_DOC_L_CHECK(d_tests_doc_l_parse_one(
        "toc 9", D_LAYOUT_PARSE_FAILURE, 4u, "expected a construct keyword"));
    D_TESTS_DOC_L_CHECK(d_tests_doc_l_parse_one(
        " \xc3\xa9t\xc3\xa9", D_LAYOUT_PARSE_FAILURE, 1u,
        "unknown construct '\xc3\xa9t\xc3\xa9'"));
    D_TESTS_DOC_L_CHECK(d_tests_doc_l_parse_one(
        "content 'a\\'b\\\\c\"d'", D_LAYOUT_PARSE_OK, 0u,
        "B0{}(L0[a'b\\c\"d|]{},)"));
    D_TESTS_DOC_L_CHECK(d_tests_doc_l_parse_one(
        "section 'A' title=\"B\" {\f table \"t\"\v}", D_LAYOUT_PARSE_OK, 0u,
        "B0{}(B4{title=A;}(L0[t|]{},),)"));

    {
        static const struct dj_layout_leaf_word odd_leaf[] =
        {
            { "odd", 9 }
        };
        struct dj_layout_grammar grammar;
        struct dj_layout_node    tree;
        int32_t                  op = 0;

        d_layout_grammar_init(&grammar);
        grammar.leaf_words = odd_leaf;
        grammar.leaf_count = 1u;
        D_TESTS_DOC_L_CHECK(d_layout_parse_z("odd \"n\" k=\"v\"", &grammar,
                                             &tree, NULL) != 0);
        D_TESTS_DOC_L_CHECK(d_tests_doc_l_c_spell(&tree) ==
                            "B0{}(L0[n|]{k=v;},)");
        D_TESTS_DOC_L_CHECK(std::string(grammar.arg_key) == "title");
        D_TESTS_DOC_L_CHECK(d_layout_grammar_op_for(&grammar, "odd", 3u,
                                                    &op) == 0);
        d_layout_node_free(&tree);
        D_TESTS_DOC_L_CHECK(d_layout_parse_z(NULL, &grammar, &tree,
                                             NULL) == 0);
        D_TESTS_DOC_L_CHECK(d_layout_parse_z("toc", NULL, &tree, NULL) == 0);
    }

    {
        static const char* const levels[] =
        {
            "", "0", "007", "12x", "x3", "3", "99999999999999999999999"
        };

        for (const char* level : levels)
        {
            D_TESTS_DOC_L_CHECK(d_layout_parse_level(level) ==
                                djinterp::internal::parse_level(level));
        }

        D_TESTS_DOC_L_CHECK(d_layout_parse_level(NULL) == 1u);
    }

    {
        struct dj_layout_cursor cursor;
        struct dj_layout_node   tree;

        D_TESTS_DOC_L_CHECK(d_report_cursor_init(&cursor) != 0);
        D_TESTS_DOC_L_CHECK(d_layout_cursor_close(&cursor) != 0);
        D_TESTS_DOC_L_CHECK(d_layout_cursor_depth(&cursor) == 1u);
        D_TESTS_DOC_L_CHECK(d_report_cursor_open_section(&cursor, "a") != 0);
        D_TESTS_DOC_L_CHECK(d_report_cursor_open_section(&cursor, NULL) != 0);
        D_TESTS_DOC_L_CHECK(d_layout_cursor_depth(&cursor) == 3u);
        D_TESTS_DOC_L_CHECK(d_layout_cursor_build(&cursor, &tree) != 0);
        D_TESTS_DOC_L_CHECK(d_tests_doc_l_c_spell(&tree) ==
                            "B0{}(B4{title=a;}(B4{title=;}(),),)");
        D_TESTS_DOC_L_CHECK(d_layout_cursor_depth(&cursor) == 0u);
        D_TESTS_DOC_L_CHECK(d_report_cursor_toc(&cursor) == 0);
        D_TESTS_DOC_L_CHECK(d_layout_cursor_failed(&cursor) == 0);
        d_layout_node_free(&tree);
        d_layout_cursor_free(&cursor);

        D_TESTS_DOC_L_CHECK(d_report_cursor_init(&cursor) != 0);
        D_TESTS_DOC_L_CHECK(d_layout_cursor_leaf(&cursor, 7, "x", NULL) == 0);
        D_TESTS_DOC_L_CHECK(d_layout_cursor_failed(&cursor) != 0);
        D_TESTS_DOC_L_CHECK(d_report_cursor_content(&cursor, "y") == 0);
        D_TESTS_DOC_L_CHECK(d_layout_cursor_build(&cursor, &tree) == 0);
        D_TESTS_DOC_L_CHECK(tree.children.count == 0u);
        d_layout_cursor_free(&cursor);
        D_TESTS_DOC_L_CHECK(d_layout_cursor_failed(NULL) != 0);
    }

    {
        struct dj_layout_node root;
        struct dj_layout_node leaf;
        std::string           c_log;
        const struct dj_doc_renderer recorder = d_tests_doc_l_recorder(&c_log);

        D_TESTS_DOC_L_CHECK(d_layout_node_init_branch(&root, 7, NULL) != 0);
        D_TESTS_DOC_L_CHECK(d_layout_add_leaf(&root, D_LAYOUT_ATOM_BODY_REF,
                                              "kA", NULL) != NULL);
        D_TESTS_DOC_L_CHECK(d_layout_add_leaf(&root, D_LAYOUT_ATOM_META_REF,
                                              NULL, NULL) != NULL);
        D_TESTS_DOC_L_CHECK(d_layout_add_leaf(&root, 3, "x", NULL) == NULL);
        D_TESTS_DOC_L_CHECK(d_layout_node_init_leaf(&leaf,
                                                    D_LAYOUT_ATOM_LITERAL,
                                                    "lit", NULL) != 0);
        D_TESTS_DOC_L_CHECK(d_layout_add_node(&root, &leaf) != NULL);
        D_TESTS_DOC_L_CHECK(leaf.atom.text == NULL);
        D_TESTS_DOC_L_CHECK(d_layout_add_branch(root.children.items[0], 1,
                                                NULL) == NULL);
        D_TESTS_DOC_L_CHECK(d_layout_emit(&root, NULL, NULL, &recorder) != 0);
        D_TESTS_DOC_L_CHECK(c_log ==
                            "P[[unresolved: kA]]{}\nP[]{}\nP[lit]{}\n");
        D_TESTS_DOC_L_CHECK(d_layout_emit(NULL, NULL, NULL, &recorder) == 0);
        D_TESTS_DOC_L_CHECK(d_layout_renumber(&root, NULL, NULL) == 0);
        D_TESTS_DOC_L_CHECK(d_layout_outline(NULL, NULL, NULL) == 0);
        D_TESTS_DOC_L_CHECK(d_layout_annotate(&root, NULL, NULL) == 0);
        D_TESTS_DOC_L_CHECK(d_layout_signature_describe(NULL, 0) == NULL);
        D_TESTS_DOC_L_CHECK(d_layout_children_count(NULL) == 0u);
        d_layout_node_free(&root);
        d_layout_node_free(NULL);
        d_layout_forget(NULL);
        d_layout_outline_free(NULL);
        d_layout_parse_error_free(NULL);
    }

    return;
}

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER


//==============================================================================
// 5.  THE BLOCK
//==============================================================================

/*
d_tests_doc_l_run
  Opens a test, then runs its group, or skips it below C++14.
*/
static void
d_tests_doc_l_run(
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
        (void)d_test_suite_skip(_suite, "below C++14, the layout's floor");
    }
    else
    {
        _group();
    }

    return;
}

// D_TESTS_DOC_L_GROUP
//   macro: a group, or NULL below C++14.
#if D_ENV_LANG_IS_CPP14_OR_HIGHER
    #define D_TESTS_DOC_L_GROUP(group) (group)
#else
    #define D_TESTS_DOC_L_GROUP(group) NULL
#endif

/*
d_tests_document_parity_layout_block
  The block for the layout language and the report dialect, C's against
C++'s.
*/
void
d_tests_document_parity_layout_block(
    dj_test_suite* _suite
)
{
    g_layout_suite = _suite;
    (void)d_test_suite_block(_suite,
                             "layout/ and report_dialect.h, report_surfaces.h");

    d_tests_doc_l_run(_suite, "layout parsing",
        "random texts give one tree or one error in both tiers",
        D_TESTS_DOC_L_GROUP(d_tests_doc_l_parse_group));
    d_tests_doc_l_run(_suite, "report surfaces",
        "random reports give one tree from every surface of both tiers",
        D_TESTS_DOC_L_GROUP(d_tests_doc_l_surfaces_group));
    d_tests_doc_l_run(_suite, "layout interpreting",
        "random trees number, outline and render alike in both tiers",
        D_TESTS_DOC_L_GROUP(d_tests_doc_l_interpret_group));
    d_tests_doc_l_run(_suite, "layout annotations",
        "random trees forgotten and tagged give one tree in both tiers",
        D_TESTS_DOC_L_GROUP(d_tests_doc_l_annotate_group));
    d_tests_doc_l_run(_suite, "report formats",
        "random reports give one document in every format in both tiers",
        D_TESTS_DOC_L_GROUP(d_tests_doc_l_formats_group));
    d_tests_doc_l_run(_suite, "layout edges",
        "parse errors, levels, the cursor and NULLs, spelled out",
        D_TESTS_DOC_L_GROUP(d_tests_doc_l_edges_group));

    g_layout_suite = NULL;

    return;
}
