/*******************************************************************************
* djinterp [parse]                                        symbols_tests_sink.cpp
*
*   The sink block: a parse context written through a DSymbolSink, over the
* default string table and over one of the suite's own.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/symbols/symbols_tests_sink.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

// djinterp
#include "./symbols_tests.hpp"  // the headers under test, D_TEST_REQUIRE

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <type_traits>  // std::is_convertible, std::is_constructible
#include <vector>       // std::vector


NS_DJINTERP
NS_TESTING

// DSyTable
//   class: a string table of the suite's own: it never looks a text up, so
// each intern is a new id, and it keeps how often it was asked.
class DSyTable
{
public:
    DSyTable()
        : m_texts(1u),
          m_asked(0)
    {
    }

    re_std::uint32_t intern(
        const std::string& _text
    )
    {
        m_texts.push_back(_text);
        ++m_asked;

        return static_cast<re_std::uint32_t>(m_texts.size() - 1u);
    }

    const std::string& lookup(
        re_std::uint32_t _id
    ) const
    {
        return m_texts[_id];
    }

    int asked() const
    {
        return m_asked;
    }

private:
    std::vector<std::string> m_texts;
    int                      m_asked;
};

/*
tests_symbols_sink_emit
  Verifies that emit builds the tree.
  Tests the following:
  - a symbol with null_node for its parent is a root,
  - children stand under their parent in the order they came,
  - each node has the stable id and the data it was given,
  - every symbol is counted.
*/
bool
tests_symbols_sink_emit()
{
    parse::DParseContext<>   context;
    const parse::DSymbolSink sink(context);
    parse::DSymbolData       data;

    data.m_kind = symbol_kind::translation_unit;

    const DNodeId root = sink.emit(100u,
                                   data,
                                   null_node);

    data.m_kind = symbol_kind::function_decl;

    const DNodeId first  = sink.emit(101u,
                                     data,
                                     root);
    const DNodeId second = sink.emit(102u,
                                     data,
                                     root);

    data.m_kind = symbol_kind::parameter_decl;

    const DNodeId inner = sink.emit(103u,
                                    data,
                                    second);

    const parse::DSymbolTree& tree = context.symbols();

    D_TEST_REQUIRE(tree.size() == 4u);
    D_TEST_REQUIRE(tree[root].parent() == null_node);
    D_TEST_REQUIRE(tree[root].first_child() == first);
    D_TEST_REQUIRE(tree[first].next_sibling() == second);
    D_TEST_REQUIRE(tree[second].next_sibling() == null_node);
    D_TEST_REQUIRE(tree[second].first_child() == inner);
    D_TEST_REQUIRE(tree[inner].parent() == second);
    D_TEST_REQUIRE(tree[root].stable_id == 100u);
    D_TEST_REQUIRE(tree[inner].stable_id == 103u);
    D_TEST_REQUIRE(tree[root].data().m_kind == symbol_kind::translation_unit);
    D_TEST_REQUIRE(tree[inner].data().m_kind == symbol_kind::parameter_decl);
    D_TEST_REQUIRE(context.stats().m_symbols_emitted == 4u);

    return true;
}

/*
tests_symbols_sink_intern
  Verifies that texts go to the context's own table.
  Tests the following:
  - the id a sink gives is the table's, for the default table and another,
  - the empty text is 0, and the table is not asked.
*/
bool
tests_symbols_sink_intern()
{
    parse::DParseContext<>   context;
    const parse::DSymbolSink sink(context);
    const re_std::uint32_t   id = sink.intern("name");

    D_TEST_REQUIRE(context.strings().lookup(id) == "name");
    D_TEST_REQUIRE(sink.intern("name") == id);
    D_TEST_REQUIRE(sink.intern("") == 0u);

    parse::DParseContext<DSyTable> other;
    const parse::DSymbolSink       view(other);

    D_TEST_REQUIRE(view.intern("name") == 1u);
    D_TEST_REQUIRE(view.intern("name") == 2u);
    D_TEST_REQUIRE(view.intern("") == 0u);
    D_TEST_REQUIRE(other.strings().asked() == 2);
    D_TEST_REQUIRE(other.strings().lookup(2u) == "name");

    return true;
}

/*
tests_symbols_sink_errors
  Verifies that diagnostics go to the context.
  Tests the following:
  - one recorded through a sink is the context's, whole,
  - it is counted once.
*/
bool
tests_symbols_sink_errors()
{
    parse::DParseContext<>   context;
    const parse::DSymbolSink sink(context);

    sink.record_error(parse::DParseError(parse::DParseStatusMalformed,
                                         12u,
                                         "said"));

    D_TEST_REQUIRE(context.diagnostics().size() == 1u);
    D_TEST_REQUIRE(context.diagnostics()[0].status() ==
                   parse::DParseStatusMalformed);
    D_TEST_REQUIRE(context.diagnostics()[0].offset() == 12u);
    D_TEST_REQUIRE(context.diagnostics()[0].message() == "said");
    D_TEST_REQUIRE(sink.stats().m_diagnostics_raised == 1u);

    return true;
}

/*
tests_symbols_sink_contexts
  Verifies what makes a sink, and that a sink is a view.
  Tests the following:
  - a context of any string table converts to a sink; a const one, an int and a
    string table do not,
  - a sink copies, and is not taken for a context,
  - a copy writes to the same context.
*/
bool
tests_symbols_sink_contexts()
{
    using context_type = parse::DParseContext<>;
    using other_type   = parse::DParseContext<DSyTable>;

    D_STATIC_ASSERT((std::is_convertible<context_type&,
                                         parse::DSymbolSink>::value),
                    "a context passes for a sink");
    D_STATIC_ASSERT((std::is_convertible<other_type&,
                                         parse::DSymbolSink>::value),
                    "whatever its string table");
    D_STATIC_ASSERT((!std::is_constructible<parse::DSymbolSink,
                                            const context_type&>::value),
                    "one that cannot be written to does not");
    D_STATIC_ASSERT((!std::is_constructible<parse::DSymbolSink,
                                            int&>::value),
                    "nor does what is no context");
    D_STATIC_ASSERT((!std::is_constructible<parse::DSymbolSink,
                                            DSyTable&>::value),
                    "nor a table alone");
    D_STATIC_ASSERT((!parse::is_parse_context<parse::DSymbolSink>::value),
                    "a sink is no context itself");

    context_type             context;
    const parse::DSymbolSink sink = context;
    const parse::DSymbolSink copy = sink;

    copy.emit(1u,
              parse::DSymbolData(),
              null_node);
    sink.emit(2u,
              parse::DSymbolData(),
              null_node);

    D_TEST_REQUIRE(context.symbols().size() == 2u);
    D_TEST_REQUIRE(&copy.symbols() == &context.symbols());
    D_TEST_REQUIRE(&copy.stats() == &context.stats());

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // the floor
