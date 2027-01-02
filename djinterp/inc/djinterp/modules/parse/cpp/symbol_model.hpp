/*******************************************************************************
* djinterp [parse]                                              symbol_model.hpp
*
* Parser symbol model:
*   This header carries the parse subframework's output model - the payload
* the libclang frontends and cpp_scanner allocate into the destination arena.
* It was split out of the former arena/arena_domain.hpp: the symbol side is
* parse-owned (parse_context, clang_frontend, and cpp_scanner all write it),
* so it belongs in djinterp::parse, not in the flat core and not manager-side.
* The diff / wiki / workspace instantiations that shared arena_domain.hpp were
* extension and integration concerns; they moved to the codebase manager.
*
* Contents:
*   - source_location   a located span of source text
*   - symbol_data       payload for the parser's symbol tree
*   - symbol_tree       DNodeArena<symbol_data>
*
* Design - qualifier field:
*   symbol_data carries a uint64_t `qualifiers` field whose bit positions
* match the type_info system exactly (type_info_common.h, type_info_c.h,
* type_info_cpp.hpp), so the D_TYPE_IS_* / D_TYPE_SET_* macros apply directly
* to a symbol's qualifiers with no translation or packing.  The qualifier,
* symbol_kind, and access_specifier constants are the flat core vocabulary
* from lang/cpp.hpp (the codebase is flat outside djinterp::parse, so they
* are reached unqualified from here via enclosing-namespace lookup).
*
* HOW TO USE
* ----------
*   A parser allocates symbol_data into a symbol_tree, a DNodeArena, each with
* its source_location; a reader walks the tree by node id.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. These are data types.
*
* CONFIGURATION
* -------------
*   Compiles from C++17; below it this file is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/symbol_model.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.30
*                                                            revised: 2026.12.30
*******************************************************************************/

#ifndef DJINTERP_PARSE_SYMBOL_MODEL_HPP
#define DJINTERP_PARSE_SYMBOL_MODEL_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but core/container/arena/arena.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"               // framework root
#include "./substrate.hpp"                         // NS_PARSE
#include "parsers/cpp/cpp.hpp"                     // symbol_kind,
                                                   // access_specifier
#include "../../../cpp/container/arena/arena.hpp"  // DNodeArena
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t,
                                                       // uint16_t, uint8_t,
                                                       // uint64_t


NS_DJINTERP
NS_PARSE

// ================================================================
//  DSourceLocation
// ================================================================

// DSourceLocation
//   struct: identifies a span of source text within a file.
struct DSourceLocation
{
    re_std::uint32_t   m_file_id;
    re_std::uint32_t   m_line;
    re_std::uint16_t   m_column;
    re_std::uint32_t   m_offset;
    re_std::uint32_t   m_length;

    DSourceLocation
    ()
        : m_file_id (0),
          m_line    (0),
          m_column  (0),
          m_offset  (0),
          m_length  (0)
    {
    }

    DSourceLocation
    (
        re_std::uint32_t _file_id,
        re_std::uint32_t _line,
        re_std::uint16_t _column,
        re_std::uint32_t _offset,
        re_std::uint32_t _length
    )
        : m_file_id (_file_id),
          m_line    (_line),
          m_column  (_column),
          m_offset  (_offset),
          m_length  (_length)
    {
    }
};

// ================================================================
//  symbol_flag
// ================================================================

// symbol_flag
//   constants: what DSymbolData's m_reserved byte says of a symbol, a
// bit each.  Bits not named here are 0, and kept for later.
namespace symbol_flag
{
    constexpr re_std::uint8_t none       = 0x00;

    // definition
    //   constant: the symbol is its entity's definition, not a
    // declaration alone.
    constexpr re_std::uint8_t definition = 0x01;
}

// ================================================================
//  DSymbolData
// ================================================================

// DSymbolData
//   struct: payload for the parser's symbol tree.  Each node
// represents a located, typed code symbol.
//
//   The `qualifiers` field uses the type_info bit layout:
//     bits 11-12:  const / volatile
//     bits 24-31:  C storage class (static, extern, etc.)
//     bits 32-47:  C++ modifiers (virtual, constexpr, etc.)
//
//   The `access` field is separate because access specifiers
// are mutually exclusive (not a bitfield).
//
//   The `target` field is what a symbol that names another refers
// to - a call's function, a base's class - as the stable id of the
// node or nodes that declare it, by which a DCrossRef finds them.
struct DSymbolData
{
    DSourceLocation m_location;

    re_std::uint16_t   m_kind;           // symbol_kind
    re_std::uint8_t    m_access;         // access_specifier
    re_std::uint8_t    m_reserved;       // symbol_flag bits; others 0
    re_std::uint64_t   m_qualifiers;     // qualifier (type_info-aligned)
    re_std::uint64_t   m_target;         // what it refers to; 0 for nothing

    re_std::uint32_t   m_name_id;        // index into string_table
    re_std::uint32_t   m_type_id;        // index into string_table
    re_std::uint32_t   m_signature_id;   // index into string_table
    re_std::uint32_t   m_comment_id;     // index into string_table

    DSymbolData
    ()
        : m_location     (),
          m_kind         (symbol_kind::unknown),
          m_access       (access_specifier::unspecified),
          m_reserved     (0),
          m_qualifiers   (qualifier::none),
          m_target       (0),
          m_name_id      (0),
          m_type_id      (0),
          m_signature_id (0),
          m_comment_id   (0)
    {
    }

    // --------------------------------------------------------
    //  qualifier convenience methods
    // --------------------------------------------------------

    // has_qualifier
    //   returns true if the given qualifier bit(s) are set.
    bool has_qualifier(
        re_std::uint64_t _flag
    ) const
    {
        return (m_qualifiers & _flag) != 0;
    }

    // set_qualifier
    //   sets the given qualifier bit(s).
    void set_qualifier(
        re_std::uint64_t _flag
    )
    {
        m_qualifiers |= _flag;

        return;
    }

    // is_const
    bool is_const()     const
    {
        return has_qualifier(qualifier::const_);
    }

    // is_static
    bool is_static()    const
    {
        return has_qualifier(qualifier::static_);
    }

    // is_virtual
    bool is_virtual()   const
    {
        return has_qualifier(qualifier::virtual_);
    }

    // is_constexpr
    bool is_constexpr() const
    {
        return has_qualifier(qualifier::constexpr_);
    }

    // is_inline
    bool is_inline()    const
    {
        return has_qualifier(qualifier::inline_);
    }

    // is_noexcept
    bool is_noexcept()  const
    {
        return has_qualifier(qualifier::noexcept_);
    }

    // is_template
    bool is_template()  const
    {
        return has_qualifier(qualifier::template_);
    }

    // is_definition
    //   returns true if the symbol is its entity's definition, by its
    // flags and not its qualifiers.
    bool is_definition() const
    {
        return (m_reserved & symbol_flag::definition) != 0;
    }

    // set_definition
    //   says whether the symbol is its entity's definition.
    void set_definition(
        bool _definition
    )
    {
        m_reserved = static_cast<re_std::uint8_t>(
            (_definition) ? (m_reserved | symbol_flag::definition)
                          : (m_reserved & ~symbol_flag::definition));

        return;
    }
};

// ================================================================
//  DSymbolTree
// ================================================================

// DSymbolTree
//   typedef: the arena the parser allocates symbol_data into.
//   `DNodeArena` is the flat core container template
//   (container/arena/arena.hpp), reached unqualified from djinterp::parse.
typedef DNodeArena<DSymbolData>  DSymbolTree;

NS_END  // parse
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_SYMBOL_MODEL_HPP
