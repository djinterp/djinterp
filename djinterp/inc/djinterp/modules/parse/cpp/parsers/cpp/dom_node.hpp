/*******************************************************************************
* djinterp [parse]                                                  dom_node.hpp
*
* Base DOM Node Payload:
*   This header defines the foundational payload struct for a DOM-style
* representation of parsed C or C++ source code.  The dom_node is the
* arena_tree payload — it carries the identity, kind, qualifiers,
* source location, and string references for one declaration.
*
* Design:
*   - Fixed-size, value-semantic.  Safe for arena storage.
*   - String references are uint32_t indices into a dom_string_table.
*     The table is owned by the tree (dom_tree_base), not the node.
*   - All fields common to both C and C++ are defined here.
*     Language-specific payloads (cpp_dom_node) inherit and extend.
*   - Qualifiers use the uint64_t bitfield from lang/common.hpp so
*     that the bitwise predicates (is_const, is_static, etc.) work
*     directly on the node's qualifier field.
*
* Contents:
*   I.    dom_string_id / null_string
*   II.   dom_string_table
*   III.  dom_node
*
* Dependencies:
*   lang/common.hpp — symbol_kind, qualifier, access_specifier
*
* HOW TO USE
* ----------
*   Include it for the payload every DOM node carries; a language's node derives
* from it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parsers/cpp/dom_node.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.16
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dom_string_id / null_string
    ---------------------------
    1.  DDomStringId
    2.  D_DOM_NULL_STRING
2.  dom_string_table
    ----------------
    1.  DDomStringTable
3.  dom_node
    --------
    1.  DDomNode
*/

#ifndef DJINTERP_PARSE_PARSERS_CPP_DOM_NODE_HPP
#define DJINTERP_PARSE_PARSERS_CPP_DOM_NODE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>        // std::size_t
#include <string>         // std::string
#include <unordered_map>  // std::unordered_map
#include <vector>         // std::vector
// djinterp
#include "../../../../../cpp/djinterp.hpp"  // framework root
#include "./cpp.hpp"                        // symbol_kind, qualifier,
                                            // access_specifier
// re_std
#include "../../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t,
                                                             // uint16_t,
                                                             // uint8_t,
                                                             // uint64_t


NS_DJINTERP


//==============================================================================
// 1.  dom_string_id / null_string
//==============================================================================

// DDomStringId
//   type: index into a dom_string_table.  Zero is the null
// sentinel (empty / unset).
using DDomStringId = re_std::uint32_t;

// D_DOM_NULL_STRING
//   constant: sentinel string ID meaning "no string".
constexpr DDomStringId D_DOM_NULL_STRING = 0;


//==============================================================================
// 2.  dom_string_table
//==============================================================================

// DDomStringTable
//   class: simple string interning table.  Maps strings to
// compact integer IDs for storage in dom_node payloads.
// Lifetime-coupled to the owning dom_tree_base — all string
// IDs are valid as long as the table exists.
//
//   Slot 0 is permanently reserved as the empty/null string.
class DDomStringTable
{
public:
    DDomStringTable()
        : m_strings(1, "")
        , m_index()
    {
    }

    // intern
    //   method: returns the ID for _str, inserting it if this
    // is the first time it has been seen.
    DDomStringId intern(
        const std::string& _str
    )
    {
        if (_str.empty())
        {
            return D_DOM_NULL_STRING;
        }

        auto it = m_index.find(_str);

        if (it != m_index.end())
        {
            return it->second;
        }

        DDomStringId id =
            static_cast<DDomStringId>(m_strings.size());
        m_strings.push_back(_str);
        m_index.emplace(_str, id);

        return id;
    }

    // resolve
    //   method: returns the string for the given ID.
    // ID 0 returns the empty string.
    const std::string& resolve(
        DDomStringId _id
    ) const
    {
        if (_id >= m_strings.size())
        {
            return m_strings[0];
        }

        return m_strings[_id];
    }

    // size
    //   method: returns the total number of interned strings
    // (including the null slot).
    std::size_t size() const
    {
        return m_strings.size();
    }

    // clear
    //   method: resets the table to its initial state (null
    // slot only).
    void clear()
    {
        m_strings.clear();
        m_strings.push_back("");
        m_index.clear();

        return;
    }

private:
    std::vector<std::string>                         m_strings;
    std::unordered_map<std::string, DDomStringId>   m_index;
};


//==============================================================================
// 3.  dom_node
//==============================================================================

// DDomNode
//   struct: base DOM node payload for parsed C/C++ source code.
// Contains all fields common to both languages.  Fixed-size and
// value-semantic for arena storage.
//
//   String fields are dom_string_id indices into the owning
// tree's dom_string_table.  The node does not own strings.
struct DDomNode
{
    // ---- identity ----

    // kind
    //   field: symbol_kind value classifying this declaration.
    re_std::uint16_t   m_kind;

    // access
    //   field: access_specifier value (public/protected/private).
    re_std::uint8_t    m_access;

    // storage
    //   field: packed storage-class flags (see cpp_storage_flag).
    re_std::uint8_t    m_storage;

    // qualifiers
    //   field: bitfield combining cv-qualifiers, storage class,
    // and language-specific modifiers.  Use the predicates from
    // common.hpp / cpp.hpp (is_const, is_virtual, etc.) directly
    // on this field.
    re_std::uint64_t   m_qualifiers;

    // stable_id
    //   field: persistent identity hash for diffing across
    // parses.  Matches arena_node::stable_id semantics.
    re_std::uint64_t   m_stable_id;

    // ---- string references ----

    // name
    //   field: the unqualified name of the declaration.
    // D_DOM_NULL_STRING for anonymous entities.
    DDomStringId   m_name;

    // type_spelling
    //   field: textual representation of the declared type
    // (e.g. "const int*", "std::vector<int>").
    DDomStringId   m_type_spelling;

    // comment
    //   field: raw documentation comment text.
    DDomStringId   m_comment;

    // ---- source location ----

    // file
    //   field: string ID of the source file path.
    DDomStringId   m_file;

    // line
    //   field: 1-based source line.  0 = unknown.
    re_std::uint32_t   m_line;

    // column
    //   field: 1-based source column.  0 = unknown.
    re_std::uint32_t   m_column;

    // ---- flags ----

    // is_definition
    //   field: true if this node is a definition (as opposed
    // to a forward declaration).
    bool            m_is_definition;

    // ============================================================
    //  construction
    // ============================================================

    DDomNode()
        : m_kind(symbol_kind::unknown)
        , m_access(access_specifier::unspecified)
        , m_storage(0)
        , m_qualifiers(qualifier::none)
        , m_stable_id(0)
        , m_name(D_DOM_NULL_STRING)
        , m_type_spelling(D_DOM_NULL_STRING)
        , m_comment(D_DOM_NULL_STRING)
        , m_file(D_DOM_NULL_STRING)
        , m_line(0)
        , m_column(0)
        , m_is_definition(false)
    {
    }

    DDomNode(
        re_std::uint16_t _kind,
        DDomStringId     _name
    )
        : m_kind(_kind)
        , m_access(access_specifier::unspecified)
        , m_storage(0)
        , m_qualifiers(qualifier::none)
        , m_stable_id(0)
        , m_name(_name)
        , m_type_spelling(D_DOM_NULL_STRING)
        , m_comment(D_DOM_NULL_STRING)
        , m_file(D_DOM_NULL_STRING)
        , m_line(0)
        , m_column(0)
        , m_is_definition(false)
    {
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_PARSERS_CPP_DOM_NODE_HPP
