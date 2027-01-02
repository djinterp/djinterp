/*******************************************************************************
* djinterp [parse]                                       clang_tests_support.hpp
*
*   What the clang suite's section units share: a buffer read by a front end,
* and the tree it recorded written out as an outline, a line to a symbol, which
* a test compares whole.
*   An outline's line is the symbol's kind and name, indented by its depth, and
* after them the fields a test asks for, each only where the symbol has it:
*     public method f : int () const = virtual int f() const [const virtual] def
* its access, its type, its signature, its qualifiers and whether it is a
* definition.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/clang/clang_tests_support.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TESTS_PARSE_CLANG_TESTS_SUPPORT_HPP
#define DJINTERP_TESTS_PARSE_CLANG_TESTS_SUPPORT_HPP 1

// the floor the headers under test have
#include "../../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#include "../../../../../../inc/djinterp/modules/parse/config/c/cfg_parse.h"  // D_CFG_PARSE_LIBCLANG
#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      D_CFG_IS_ON(D_CFG_PARSE_LIBCLANG) )

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../../inc/djinterp/modules/parse/cpp/parse.hpp"  // DParseResult, DParseState
#include "../../../../../../inc/djinterp/modules/parse/cpp/parse_context.hpp"  // DParseContext
#include "../../../../../../inc/djinterp/modules/parse/cpp/parsers/c/c.hpp"  // symbol_kind::union_decl
#include "../../../../../../inc/djinterp/modules/parse/cpp/parsers/c/c_parser.hpp"  // DCParser
#include "../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/clang_options.hpp"  // DClangOptions
#include "../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/cpp.hpp"  // def_symbol_kind
#include "../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/cpp_def_parser.hpp"  // DCppDefParser
#include "../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/cpp_parser.hpp"  // DCppParser
#include "../../../../../../inc/djinterp/modules/parse/cpp/symbol_model.hpp"  // DSymbolData
// re_std
#include "../../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP
NS_TESTING

// DClReading
//   struct: a buffer read by a front end: the context it wrote into, and what
// its parse came to.
struct DClReading
{
    parse::DParseContext<> m_context;
    parse::DParseError     m_error;  // of a parse that failed
    DNodeId                m_root;   // of one that did not
    std::size_t            m_end;    // where the buffer was left
    bool                   m_ok;

    DClReading()
        : m_context(),
          m_error(),
          m_root(null_node),
          m_end(0u),
          m_ok(false)
    {
    }

    // data
    //   method: a node's symbol.
    const parse::DSymbolData& data(
        DNodeId _node
    ) const
    {
        return m_context.symbols()[_node].data();
    }

    // text
    //   method: an interned text.
    std::string text(
        re_std::uint32_t _id
    ) const
    {
        return m_context.strings().lookup(_id);
    }

    // name
    //   method: a node's name.
    std::string name(
        DNodeId _node
    ) const
    {
        return text(data(_node).m_name_id);
    }
};

// CL_TARGET
//   constant: the argument every test's reading begins with, or an empty text.
// For 32-bit Windows, the compiler writes a member function's calling
// convention in its type, so what the tests read there is read as for 64-bit.
#if ( defined(_WIN32) &&                                                      \
      !defined(_WIN64) )
static D_CONSTEXPR_VAR const char* CL_TARGET =
    "--target=x86_64-pc-windows-msvc";
#else
static D_CONSTEXPR_VAR const char* CL_TARGET = "";
#endif

// cl_read
//   function: reads _text with a Parser, from _begin on, into a reading that
// holds nothing yet; false where the parse failed.
template<typename Parser>
bool
cl_read(
    DClReading&                 _reading,
    const std::string&          _text,
    const parse::DClangOptions& _options = parse::DClangOptions(),
    std::size_t                 _begin   = 0u
)
{
    parse::DClangOptions     options = _options;
    parse::DParseState<char> state(_text.data(),
                                   _text.size(),
                                   _begin);

    // before the test's own, which have the last word
    if (*CL_TARGET != '\0')
    {
        options.m_arguments.insert(options.m_arguments.begin(),
                                   CL_TARGET);
    }

    const Parser                       parser(_reading.m_context,
                                              options);
    const parse::DParseResult<DNodeId> result = parser.parse(state);

    _reading.m_ok  = result.ok();
    _reading.m_end = state.m_offset;

    // the one or the other
    if (result.ok())
    {
        _reading.m_root = result.value();
    }
    else
    {
        _reading.m_error = result.error();
    }

    return _reading.m_ok;
}

// cl_level
//   function: options that name a level and nothing else.
inline
parse::DClangOptions
cl_level(
    const char* _standard
)
{
    parse::DClangOptions options;

    options.m_standard = _standard;

    return options;
}

// cl_field
//   constants: what an outline's lines have after a symbol's kind and name.
namespace cl_field
{
    D_CONSTEXPR_VAR unsigned none       = 0x00u;
    D_CONSTEXPR_VAR unsigned access     = 0x01u;
    D_CONSTEXPR_VAR unsigned type       = 0x02u;
    D_CONSTEXPR_VAR unsigned signature  = 0x04u;
    D_CONSTEXPR_VAR unsigned qualifiers = 0x08u;
    D_CONSTEXPR_VAR unsigned definition = 0x10u;
}

// cl_kind_name
//   function: a symbol kind's name in an outline.
inline
std::string
cl_kind_name(
    re_std::uint16_t _kind
)
{
    static const char* const bodies[] =
    {
        "definition", "call", "local", "return", "member_ref", "decl_ref"
    };

    // a body's
    if ( (_kind >= def_symbol_kind::function_def) &&
         (_kind <= def_symbol_kind::decl_ref) )
    {
        return bodies[_kind - def_symbol_kind::function_def];
    }

    // C's own, which the shared names leave out
    if (_kind == symbol_kind::union_decl)
    {
        return "union";
    }

    const char* const name = cpp_symbol_kind_to_string(_kind);

    return (name != nullptr) ? std::string(name) : std::string("?");
}

// cl_qualifier_names
//   function: a set of qualifiers in an outline: their names in the bits'
// order, a space between them.
inline
std::string
cl_qualifier_names(
    re_std::uint64_t _qualifiers
)
{
    // DClQualifier
    //   struct: a bit, and its name.
    struct DClQualifier
    {
        re_std::uint64_t m_bit;
        const char*      m_name;
    };

    static const DClQualifier names[] =
    {
        { qualifier::const_,       "const" },
        { qualifier::volatile_,    "volatile" },
        { qualifier::restrict_,    "restrict" },
        { qualifier::atomic_,      "atomic" },
        { qualifier::static_,      "static" },
        { qualifier::extern_,      "extern" },
        { qualifier::inline_,      "inline" },
        { qualifier::noreturn_,    "noreturn" },
        { qualifier::lvalue_ref,   "&" },
        { qualifier::rvalue_ref,   "&&" },
        { qualifier::mutable_,     "mutable" },
        { qualifier::virtual_,     "virtual" },
        { qualifier::constexpr_,   "constexpr" },
        { qualifier::noexcept_,    "noexcept" },
        { qualifier::final_,       "final" },
        { qualifier::override_,    "override" },
        { qualifier::explicit_,    "explicit" },
        { qualifier::consteval_,   "consteval" },
        { qualifier::constinit_,   "constinit" },
        { qualifier::template_,    "template" },
        { qualifier::pure_virtual, "pure" },
        { qualifier::deleted_,     "deleted" },
        { qualifier::defaulted_,   "defaulted" },
        { qualifier::deprecated_,  "deprecated" }
    };

    std::string text;

    // those that are set
    for (const DClQualifier& name : names)
    {
        // this one
        if ((_qualifiers & name.m_bit) != 0u)
        {
            text += (text.empty()) ? "" : " ";
            text += name.m_name;
        }
    }

    return text;
}

// cl_line
//   function: a symbol's line in an outline, without its indent or its end.
inline
std::string
cl_line(
    const DClReading& _reading,
    DNodeId           _node,
    unsigned          _fields
)
{
    static const char* const accesses[] =
    {
        "", "public ", "protected ", "private "
    };

    const parse::DSymbolData& data       = _reading.data(_node);
    const std::string         name       = _reading.text(data.m_name_id);
    const std::string         type       = _reading.text(data.m_type_id);
    const std::string         signature  = _reading.text(data.m_signature_id);
    const std::string         qualifiers = cl_qualifier_names(
        data.m_qualifiers);
    std::string               line;

    // each only where it is asked for, and there is one
    if ((_fields & cl_field::access) != 0u)
    {
        line += accesses[data.m_access];
    }

    line += cl_kind_name(data.m_kind);
    line += (name.empty()) ? "" : (" " + name);

    if ( ((_fields & cl_field::type) != 0u) &&
         (!type.empty()) )
    {
        line += " : " + type;
    }

    if ( ((_fields & cl_field::signature) != 0u) &&
         (!signature.empty()) )
    {
        line += " = " + signature;
    }

    if ( ((_fields & cl_field::qualifiers) != 0u) &&
         (!qualifiers.empty()) )
    {
        line += " [" + qualifiers + "]";
    }

    if ( ((_fields & cl_field::definition) != 0u) &&
         (data.is_definition()) )
    {
        line += " def";
    }

    return line;
}

// cl_outline
//   function: what a reading recorded, a line to a symbol, the translation
// unit's own left out.
inline
std::string
cl_outline(
    const DClReading& _reading,
    unsigned          _fields = cl_field::none
)
{
    const parse::DSymbolTree& tree  = _reading.m_context.symbols();
    std::string               text;
    DNodeId                   node  = _reading.m_root;
    std::size_t               depth = 0u;

    // down to a node's children, else along, else back up to where one may go
    // along
    while (node != null_node)
    {
        // the root is what the lines are indented from
        if (node != _reading.m_root)
        {
            text.append((depth - 1u) * 2u,
                        ' ');
            text += cl_line(_reading,
                            node,
                            _fields);
            text += '\n';
        }

        if (tree[node].first_child() != null_node)
        {
            node = tree[node].first_child();
            ++depth;

            continue;
        }

        while ( (node != null_node)        &&
                (node != _reading.m_root)  &&
                (tree[node].next_sibling() == null_node) )
        {
            node = tree[node].parent();
            --depth;
        }

        node = (node == _reading.m_root) ? null_node
                                         : tree[node].next_sibling();
    }

    return text;
}

// cl_find
//   function: the nodes whose names are the last of _path, under nodes named by
// the rest of it in turn, from the translation unit down, in the tree's order.
// A friend declaration's name is what it names, so it is found too.
inline
std::vector<DNodeId>
cl_find(
    const DClReading&               _reading,
    const std::vector<std::string>& _path
)
{
    const parse::DSymbolTree& tree = _reading.m_context.symbols();
    std::vector<DNodeId>      found(1u,
                                    _reading.m_root);

    // a name at a time
    for (const std::string& name : _path)
    {
        std::vector<DNodeId> next;

        // under each of those found so far
        for (const DNodeId parent : found)
        {
            for (DNodeId child = tree[parent].first_child();
                 child != null_node;
                 child = tree[child].next_sibling())
            {
                // of this name
                if (_reading.name(child) == name)
                {
                    next.push_back(child);
                }
            }
        }

        found = next;
    }

    return found;
}

NS_END  // testing
NS_END  // djinterp

#endif  // the floor, and D_CFG_PARSE_LIBCLANG


#endif  // DJINTERP_TESTS_PARSE_CLANG_TESTS_SUPPORT_HPP
