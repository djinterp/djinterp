/*******************************************************************************
* djinterp [parse]                                                   cpp_dom.hpp
*
* C++ DOM Tree:
*   This header defines the complete DOM tree system for representing
* parsed C++ source code as an arena-allocated tree of cpp_dom_node
* payloads.
*
* Architecture:
*
*   arena  -->  arena_tree  -->  dom_tree_base<Node>  -->  cpp_dom
*
*   dom_tree_base<Node> is a generic template that adds string interning,
* payload-aware accessors, source location tracking, and kind-filtered
* queries on top of arena_tree.  It works with any Node type that
* inherits from dom_node.
*
*   cpp_dom is the concrete C++ DOM tree.  It fixes the payload to
* cpp_dom_node and provides language-aware building methods (add_class,
* add_method, add_parameter, ...) that construct properly-typed nodes
* and maintain cached child counts.
*
* Typical usage:
*
*   cpp_dom dom;
*   node_id root = dom.add_translation_unit("main.cpp");
*   node_id ns   = dom.add_namespace(root, "my_lib");
*   node_id cls  = dom.add_class(ns, "widget");
*   node_id meth = dom.add_method(cls, "update", "void",
*                                 qualifier::virtual_);
*   dom.add_parameter(meth, "dt", "float");
*
* Contents:
*   I.    dom_tree_base  (generic template)
*   II.   cpp_dom        (concrete C++ DOM)
*
* Dependencies:
*   container/arena/arena_tree.hpp  — arena-allocated tree
*   dom/dom_node.hpp                — base payload + string table
*   dom/cpp_dom_node.hpp            — C++ payload
*
* HOW TO USE
* ----------
*   Make a cpp_dom, add a translation unit, then add classes, methods and
* parameters under it; query it by kind afterwards.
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
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parsers/cpp/cpp_dom.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.16
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dom_tree_base
    -------------
    1.  DDomTreeBase
2.  cpp_dom
    -------
    1.  DCppDom
*/

#ifndef DJINTERP_PARSE_PARSERS_CPP_DOM_HPP
#define DJINTERP_PARSE_PARSERS_CPP_DOM_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but core/container/arena/arena.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../cpp/djinterp.hpp"  // framework root
#include "../../../../../cpp/container/arena/tree/arena_tree.hpp"  // arena_tree
#include "./dom_node.hpp"  // DDomStringId, DDomStringTable
#include "./cpp_dom_node.hpp"  // DCppDomNode
// re_std
#include "../../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t,
                                                             // uint64_t,
                                                             // uint16_t,
                                                             // uint8_t


NS_DJINTERP


//==============================================================================
// 1.  dom_tree_base
//==============================================================================

// DDomTreeBase
//   class: generic DOM tree template over any dom_node-derived
// payload.  Provides string interning, payload accessors,
// source location helpers, and kind-filtered queries.
//
//   Inherits arena_tree, so all arena/arena_tree operations
// (allocate, add_child, collect_children, visit_depth_first,
// etc.) are available directly.
//
// Template parameters:
//   DomNode     — payload type, must inherit from dom_node
//   LinkPolicy — tree link topology (default: full n-ary)
//   Allocator   — STL allocator for arena storage

template<typename DomNode,
         typename LinkPolicy = DFullNaryLinkPolicy,
         typename Allocator   = std::allocator<
             DArenaNode<DomNode, LinkPolicy>>>
class DDomTreeBase : public DArenaTree<DomNode,
                                         LinkPolicy,
                                         Allocator>
{
private:
    using base_type = DArenaTree<DomNode, LinkPolicy, Allocator>;

public:
    using typename base_type::payload_type;
    using typename base_type::node_type;
    using typename base_type::size_type;

    // =================================================================
    //  constructors
    // =================================================================

    DDomTreeBase()
        : base_type()
        , m_strings()
    {
    }

    explicit
    DDomTreeBase(
        size_type _reserve
    )
        : base_type(_reserve)
        , m_strings()
    {
    }

    // =================================================================
    //  string table access
    // =================================================================

    // strings
    //   method: returns the string interning table.
    DDomStringTable&
    strings()
    {
        return m_strings;
    }

    const DDomStringTable&
    strings() const
    {
        return m_strings;
    }

    // intern
    //   method: convenience wrapper for string interning.
    DDomStringId
    intern(
        const std::string& _str
    )
    {
        return m_strings.intern(_str);
    }

    // resolve
    //   method: convenience wrapper for string lookup.
    const std::string&
    resolve(
        DDomStringId _id
    ) const
    {
        return m_strings.resolve(_id);
    }

    // =================================================================
    //  payload accessors
    // =================================================================

    // payload
    //   method: returns a mutable reference to the payload at _id.
    DomNode&
    payload(
        DNodeId _id
    )
    {
        return base_type::data(_id);
    }

    const DomNode&
    payload(
        DNodeId _id
    ) const
    {
        return base_type::data(_id);
    }

    // =================================================================
    //  name resolution
    // =================================================================

    // name_of
    //   method: returns the unqualified name string for _id.
    const std::string&
    name_of(
        DNodeId _id
    ) const
    {
        return m_strings.resolve(payload(_id).m_name);
    }

    // type_of
    //   method: returns the type spelling string for _id.
    const std::string&
    type_of(
        DNodeId _id
    ) const
    {
        return m_strings.resolve(payload(_id).m_type_spelling);
    }

    // comment_of
    //   method: returns the documentation comment for _id.
    const std::string&
    comment_of(
        DNodeId _id
    ) const
    {
        return m_strings.resolve(payload(_id).m_comment);
    }

    // =================================================================
    //  annotation (set properties on existing nodes)
    // =================================================================

    // set_location
    //   method: sets the source location on an existing node.
    void
    set_location(
        DNodeId            _id,
        const std::string& _file,
        re_std::uint32_t   _line,
        re_std::uint32_t   _column
    )
    {
        DomNode& nd = payload(_id);
        nd.m_file   = m_strings.intern(_file);
        nd.m_line   = _line;
        nd.m_column = _column;

        return;
    }

    // set_comment
    //   method: sets the documentation comment on a node.
    void
    set_comment(
        DNodeId            _id,
        const std::string& _text
    )
    {
        payload(_id).m_comment = m_strings.intern(_text);

        return;
    }

    // set_qualifiers
    //   method: replaces the qualifier bitfield on a node.
    void
    set_qualifiers(
        DNodeId          _id,
        re_std::uint64_t _quals
    )
    {
        payload(_id).m_qualifiers = _quals;

        return;
    }

    // add_qualifier
    //   method: ORs a qualifier flag into the existing field.
    void
    add_qualifier(
        DNodeId          _id,
        re_std::uint64_t _flag
    )
    {
        payload(_id).m_qualifiers |= _flag;

        return;
    }

    // set_stable_id
    //   method: sets the persistent identity hash.
    void
    set_stable_id(
        DNodeId          _id,
        re_std::uint64_t _stable
    )
    {
        payload(_id).m_stable_id = _stable;

        return;
    }

    // mark_definition
    //   method: marks a node as a definition (not just a decl).
    void
    mark_definition(
        DNodeId _id
    )
    {
        payload(_id).m_is_definition = true;

        return;
    }

    // =================================================================
    //  kind-filtered queries
    // =================================================================

    // find_by_name
    //   method: returns all node_ids whose name matches _name.
    std::vector<DNodeId>
    find_by_name(
        const std::string& _name
    ) const
    {
        std::vector<DNodeId> result;
        DDomStringId         target = D_DOM_NULL_STRING;

        // search through the interned table first
        for (DDomStringId i = 1;
             i < static_cast<DDomStringId>(m_strings.size());
             ++i)
        {
            if (m_strings.resolve(i) == _name)
            {
                target = i;
                break;
            }
        }

        // no match in the string table
        if (target == D_DOM_NULL_STRING)
        {
            return result;
        }

        // walk the arena collecting matches
        if (base_type::has_root())
        {
            base_type::visit_depth_first(
                base_type::root(),
                [this, target, &result]
                (DNodeId _nid, std::size_t)
                {
                    if (this->payload(_nid).m_name == target)
                    {
                        result.push_back(_nid);
                    }
                });
        }

        return result;
    }

    // find_by_kind
    //   method: returns all node_ids with the given symbol_kind.
    std::vector<DNodeId>
    find_by_kind(
        re_std::uint16_t _kind
    ) const
    {
        std::vector<DNodeId> result;

        if (base_type::has_root())
        {
            base_type::visit_depth_first(
                base_type::root(),
                [this, _kind, &result]
                (DNodeId _nid, std::size_t)
                {
                    if (this->payload(_nid).m_kind == _kind)
                    {
                        result.push_back(_nid);
                    }
                });
        }

        return result;
    }

    // find_by_stable_id
    //   method: returns the first node with the given stable_id,
    // or null_node if not found.
    DNodeId
    find_by_stable_id(
        re_std::uint64_t _stable
    ) const
    {
        DNodeId found = null_node;

        if (base_type::has_root())
        {
            base_type::visit_depth_first(
                base_type::root(),
                [this, _stable, &found]
                (DNodeId _nid, std::size_t)
                {
                    if ( (found == null_node) &&
                         (this->payload(_nid).m_stable_id ==
                          _stable) )
                    {
                        found = _nid;
                    }
                });
        }

        return found;
    }

    // children_of_kind
    //   method: returns the immediate children of _parent
    // whose kind matches _kind.
    std::vector<DNodeId>
    children_of_kind(
        DNodeId          _parent,
        re_std::uint16_t _kind
    ) const
    {
        std::vector<DNodeId> all_children;
        std::vector<DNodeId> result;

        base_type::collect_children(_parent, all_children);

        for (DNodeId cid : all_children)
        {
            if (payload(cid).m_kind == _kind)
            {
                result.push_back(cid);
            }
        }

        return result;
    }

    // =================================================================
    //  clear
    // =================================================================

    // clear
    //   method: destroys all nodes and resets the string table.
    void
    clear()
    {
        base_type::clear();
        m_strings.clear();

        return;
    }

private:
    DDomStringTable m_strings;
};


//==============================================================================
// 2.  cpp_dom
//==============================================================================

// DCppDom
//   class: concrete DOM tree for parsed C++ source code.
// Payload is cpp_dom_node.  Provides language-aware building
// methods that construct properly-typed nodes and maintain the
// cached child counts in the payload.
//
//   All arena_tree operations (detach, move_subtree, etc.) and
// all dom_tree_base operations (find_by_name, set_location,
// etc.) are inherited and available.

class DCppDom : public DDomTreeBase<DCppDomNode>
{
private:
    using base_type = DDomTreeBase<DCppDomNode>;

public:
    using base_type::base_type;  // inherit constructors

    // =================================================================
    //  C++ name resolution
    // =================================================================

    // qualified_name_of
    //   method: returns the fully qualified name for _id.
    const std::string& qualified_name_of(
        DNodeId _id
    ) const
    {
        DDomStringId qn = payload(_id).m_qualified_name;

        if (qn != D_DOM_NULL_STRING)
        {
            return resolve(qn);
        }

        return name_of(_id);
    }

    // return_type_of
    //   method: returns the return type spelling for _id.
    const std::string& return_type_of(
        DNodeId _id
    ) const
    {
        return resolve(payload(_id).m_return_type);
    }

    // signature_of
    //   method: returns the full signature text for _id.
    const std::string& signature_of(
        DNodeId _id
    ) const
    {
        return resolve(payload(_id).m_signature);
    }

    // underlying_type_of
    //   method: returns the underlying type for typedefs/aliases.
    const std::string& underlying_type_of(
        DNodeId _id
    ) const
    {
        return resolve(payload(_id).m_underlying_type);
    }

    // =================================================================
    //  C++ annotation (extends base set_*)
    // =================================================================

    // set_qualified_name
    //   method: sets the fully qualified name on a node.
    void set_qualified_name(
        DNodeId            _id,
        const std::string& _qname
    )
    {
        payload(_id).m_qualified_name = intern(_qname);

        return;
    }

    // set_return_type
    //   method: sets the return type on a function/method node.
    void set_return_type(
        DNodeId            _id,
        const std::string& _type
    )
    {
        payload(_id).m_return_type = intern(_type);

        return;
    }

    // set_signature
    //   method: sets the full signature text.
    void set_signature(
        DNodeId            _id,
        const std::string& _sig
    )
    {
        payload(_id).m_signature = intern(_sig);

        return;
    }

    // set_mangled_name
    //   method: sets the linker-mangled name.
    void set_mangled_name(
        DNodeId            _id,
        const std::string& _mangled
    )
    {
        payload(_id).m_mangled_name = intern(_mangled);

        return;
    }

    // set_underlying_type
    //   method: sets the underlying type for typedefs/aliases/
    // enums.
    void set_underlying_type(
        DNodeId            _id,
        const std::string& _type
    )
    {
        payload(_id).m_underlying_type = intern(_type);

        return;
    }

    // mark_deleted
    //   method: sets the = delete marker.
    void mark_deleted(
        DNodeId _id
    )
    {
        add_qualifier(_id, qualifier::deleted_);

        return;
    }

    // mark_defaulted
    //   method: sets the = default marker.
    void mark_defaulted(
        DNodeId _id
    )
    {
        add_qualifier(_id, qualifier::defaulted_);

        return;
    }

    // mark_deprecated
    //   method: sets the D_DEPRECATED marker.
    void mark_deprecated(
        DNodeId _id
    )
    {
        add_qualifier(_id, qualifier::deprecated_);

        return;
    }

    // =================================================================
    //  building API — translation unit
    // =================================================================

    // add_translation_unit
    //   method: creates the root node representing a parsed file.
    DNodeId add_translation_unit(
        const std::string& _filename
    )
    {
        DCppDomNode nd(symbol_kind::translation_unit,
                        intern(_filename));
        nd.m_file          = nd.m_name;
        nd.m_is_definition = true;

        return base_type::create_root(nd);
    }

    // =================================================================
    //  building API — scopes
    // =================================================================

    // add_namespace
    //   method: adds a namespace declaration as a child of
    // _parent.
    DNodeId add_namespace(
        DNodeId            _parent,
        const std::string& _name
    )
    {
        DCppDomNode nd(symbol_kind::namespace_decl,
                        intern(_name));
        nd.m_is_definition = true;

        return base_type::add_child(_parent, nd);
    }

    // add_class
    //   method: adds a class declaration.
    DNodeId add_class(
        DNodeId            _parent,
        const std::string& _name,
        re_std::uint64_t   _quals = qualifier::none,
        re_std::uint8_t    _access = access_specifier::unspecified
    )
    {
        DCppDomNode nd(symbol_kind::class_decl,
                        intern(_name));
        nd.m_qualifiers = _quals;
        nd.m_access     = _access;

        DNodeId id = base_type::add_child(_parent, nd);
        m_bump_member_count(_parent);

        return id;
    }

    // add_struct
    //   method: adds a struct declaration.
    DNodeId add_struct(
        DNodeId            _parent,
        const std::string& _name,
        re_std::uint64_t   _quals = qualifier::none,
        re_std::uint8_t    _access = access_specifier::unspecified
    )
    {
        DCppDomNode nd(symbol_kind::struct_decl,
                        intern(_name));
        nd.m_qualifiers = _quals;
        nd.m_access     = _access;

        DNodeId id = base_type::add_child(_parent, nd);
        m_bump_member_count(_parent);

        return id;
    }

    // add_enum
    //   method: adds an enum declaration.
    DNodeId add_enum(
        DNodeId            _parent,
        const std::string& _name,
        re_std::uint8_t    _access = access_specifier::unspecified
    )
    {
        DCppDomNode nd(symbol_kind::enum_decl,
                        intern(_name));
        nd.m_access = _access;

        DNodeId id = base_type::add_child(_parent, nd);
        m_bump_member_count(_parent);

        return id;
    }

    // =================================================================
    //  building API — callables
    // =================================================================

    // add_function
    //   method: adds a free function declaration.
    DNodeId add_function(
        DNodeId            _parent,
        const std::string& _name,
        const std::string& _return_type,
        re_std::uint64_t   _quals = qualifier::none
    )
    {
        DCppDomNode nd(symbol_kind::function_decl,
                        intern(_name));
        nd.m_return_type = intern(_return_type);
        nd.m_qualifiers  = _quals;

        return base_type::add_child(_parent, nd);
    }

    // add_method
    //   method: adds a class method declaration.
    DNodeId add_method(
        DNodeId            _parent,
        const std::string& _name,
        const std::string& _return_type,
        re_std::uint64_t   _quals = qualifier::none,
        re_std::uint8_t    _access = access_specifier::public_
    )
    {
        DCppDomNode nd(symbol_kind::method_decl,
                        intern(_name));
        nd.m_return_type = intern(_return_type);
        nd.m_qualifiers  = _quals;
        nd.m_access      = _access;

        DNodeId id = base_type::add_child(_parent, nd);
        m_bump_member_count(_parent);

        return id;
    }

    // add_constructor
    //   method: adds a constructor declaration.
    DNodeId add_constructor(
        DNodeId          _parent,
        re_std::uint64_t _quals = qualifier::none,
        re_std::uint8_t  _access = access_specifier::public_
    )
    {
        // use the parent's name as the constructor name
        DDomStringId ctor_name = payload(_parent).m_name;

        DCppDomNode nd(symbol_kind::constructor_decl,
                        ctor_name);
        nd.m_qualifiers = _quals;
        nd.m_access     = _access;

        DNodeId id = base_type::add_child(_parent, nd);
        m_bump_member_count(_parent);

        return id;
    }

    // add_destructor
    //   method: adds a destructor declaration.
    DNodeId add_destructor(
        DNodeId          _parent,
        re_std::uint64_t _quals = qualifier::none,
        re_std::uint8_t  _access = access_specifier::public_
    )
    {
        // prefix the parent's name with ~
        std::string dtor_name =
            "~" + resolve(payload(_parent).m_name);

        DCppDomNode nd(symbol_kind::destructor_decl,
                        intern(dtor_name));
        nd.m_qualifiers = _quals;
        nd.m_access     = _access;

        DNodeId id = base_type::add_child(_parent, nd);
        m_bump_member_count(_parent);

        return id;
    }

    // =================================================================
    //  building API — data members
    // =================================================================

    // add_field
    //   method: adds a class/struct field (data member).
    DNodeId add_field(
        DNodeId            _parent,
        const std::string& _name,
        const std::string& _type,
        re_std::uint64_t   _quals = qualifier::none,
        re_std::uint8_t    _access = access_specifier::private_
    )
    {
        DCppDomNode nd(symbol_kind::field_decl,
                        intern(_name));
        nd.m_type_spelling = intern(_type);
        nd.m_qualifiers    = _quals;
        nd.m_access        = _access;

        DNodeId id = base_type::add_child(_parent, nd);
        m_bump_member_count(_parent);

        return id;
    }

    // add_variable
    //   method: adds a variable declaration (namespace or local
    // scope).
    DNodeId add_variable(
        DNodeId            _parent,
        const std::string& _name,
        const std::string& _type,
        re_std::uint64_t   _quals = qualifier::none
    )
    {
        DCppDomNode nd(symbol_kind::variable_decl,
                        intern(_name));
        nd.m_type_spelling = intern(_type);
        nd.m_qualifiers    = _quals;

        return base_type::add_child(_parent, nd);
    }

    // add_enum_constant
    //   method: adds an enumerator as a child of an enum node.
    DNodeId add_enum_constant(
        DNodeId            _parent,
        const std::string& _name
    )
    {
        DCppDomNode nd(symbol_kind::enum_constant,
                        intern(_name));

        return base_type::add_child(_parent, nd);
    }

    // =================================================================
    //  building API — subordinate nodes
    // =================================================================

    // add_parameter
    //   method: adds a function/method parameter as a child of
    // a callable node.
    DNodeId add_parameter(
        DNodeId            _parent,
        const std::string& _name,
        const std::string& _type
    )
    {
        DCppDomNode nd(symbol_kind::parameter_decl,
                        intern(_name));
        nd.m_type_spelling = intern(_type);

        DNodeId id = base_type::add_child(_parent, nd);
        payload(_parent).m_param_count++;

        return id;
    }

    // add_template_param
    //   method: adds a template parameter (type, non-type, or
    // template-template) as a child of a template-bearing node.
    DNodeId add_template_param(
        DNodeId            _parent,
        const std::string& _name,
        const std::string& _type = "typename"
    )
    {
        DCppDomNode nd(symbol_kind::template_param,
                        intern(_name));
        nd.m_type_spelling = intern(_type);

        DNodeId id = base_type::add_child(_parent, nd);
        payload(_parent).m_template_param_count++;
        add_qualifier(_parent, qualifier::template_);

        return id;
    }

    // add_base_specifier
    //   method: adds a base class specifier as a child of a
    // class/struct node.
    DNodeId add_base_specifier(
        DNodeId            _parent,
        const std::string& _base_name,
        re_std::uint8_t    _access = access_specifier::public_,
        bool               _is_virtual = false
    )
    {
        DCppDomNode nd(symbol_kind::base_specifier,
                        intern(_base_name));
        nd.m_access = _access;

        if (_is_virtual)
        {
            nd.m_qualifiers |= qualifier::virtual_;
        }

        DNodeId id = base_type::add_child(_parent, nd);
        payload(_parent).m_base_count++;

        return id;
    }

    // =================================================================
    //  building API — type aliases
    // =================================================================

    // add_typedef
    //   method: adds a typedef declaration.
    DNodeId add_typedef(
        DNodeId            _parent,
        const std::string& _name,
        const std::string& _underlying,
        re_std::uint8_t    _access = access_specifier::unspecified
    )
    {
        DCppDomNode nd(symbol_kind::typedef_decl,
                        intern(_name));
        nd.m_underlying_type = intern(_underlying);
        nd.m_access          = _access;

        DNodeId id = base_type::add_child(_parent, nd);
        m_bump_member_count(_parent);

        return id;
    }

    // add_type_alias
    //   method: adds a C++ using type alias.
    DNodeId add_type_alias(
        DNodeId            _parent,
        const std::string& _name,
        const std::string& _underlying,
        re_std::uint8_t    _access = access_specifier::unspecified
    )
    {
        DCppDomNode nd(symbol_kind::type_alias_decl,
                        intern(_name));
        nd.m_underlying_type = intern(_underlying);
        nd.m_access          = _access;

        DNodeId id = base_type::add_child(_parent, nd);
        m_bump_member_count(_parent);

        return id;
    }

    // add_friend
    //   method: adds a friend declaration.
    DNodeId add_friend(
        DNodeId            _parent,
        const std::string& _name
    )
    {
        DCppDomNode nd(symbol_kind::friend_decl,
                        intern(_name));

        return base_type::add_child(_parent, nd);
    }

    // =================================================================
    //  C++ semantic queries
    // =================================================================

    // namespaces
    //   method: returns all namespace nodes in the tree.
    std::vector<DNodeId> namespaces() const
    {
        return find_by_kind(symbol_kind::namespace_decl);
    }

    // classes
    //   method: returns all class and struct nodes.
    std::vector<DNodeId> classes() const
    {
        std::vector<DNodeId> result;

        if (has_root())
        {
            visit_depth_first(
                root(),
                [this, &result]
                (DNodeId _nid, std::size_t)
                {
                    if (is_class_like_kind(
                            this->payload(_nid).m_kind))
                    {
                        result.push_back(_nid);
                    }
                });
        }

        return result;
    }

    // functions
    //   method: returns all free function nodes (excludes
    // methods).
    std::vector<DNodeId> functions() const
    {
        return find_by_kind(symbol_kind::function_decl);
    }

    // methods
    //   method: returns method children of _class_node.
    std::vector<DNodeId> methods(
        DNodeId _class_node
    ) const
    {
        std::vector<DNodeId> all_children;
        std::vector<DNodeId> result;

        collect_children(_class_node, all_children);

        for (DNodeId cid : all_children)
        {
            if (is_method_kind(payload(cid).m_kind))
            {
                result.push_back(cid);
            }
        }

        return result;
    }

    // fields
    //   method: returns field children of _class_node.
    std::vector<DNodeId> fields(
        DNodeId _class_node
    ) const
    {
        return children_of_kind(_class_node,
                                symbol_kind::field_decl);
    }

    // parameters
    //   method: returns parameter children of a callable node.
    std::vector<DNodeId> parameters(
        DNodeId _callable
    ) const
    {
        return children_of_kind(
            _callable, symbol_kind::parameter_decl);
    }

    // template_params
    //   method: returns template parameter children.
    std::vector<DNodeId> template_params(
        DNodeId _node
    ) const
    {
        return children_of_kind(
            _node, symbol_kind::template_param);
    }

    // base_specifiers
    //   method: returns base class specifier children.
    std::vector<DNodeId> base_specifiers(
        DNodeId _class_node
    ) const
    {
        return children_of_kind(
            _class_node, symbol_kind::base_specifier);
    }

    // enum_constants
    //   method: returns enum constant children of an enum node.
    std::vector<DNodeId> enum_constants(
        DNodeId _enum_node
    ) const
    {
        return children_of_kind(
            _enum_node, symbol_kind::enum_constant);
    }

    // =================================================================
    //  C++ qualified name queries
    // =================================================================

    // find_by_qualified_name
    //   method: returns the first node whose qualified_name
    // matches _qname, or null_node if not found.
    DNodeId find_by_qualified_name(
        const std::string& _qname
    ) const
    {
        DNodeId found = null_node;

        // intern won't modify the table since we're const,
        // so we search the string table manually.
        DDomStringId target = D_DOM_NULL_STRING;

        for (DDomStringId i = 1;
             i < static_cast<DDomStringId>(strings().size());
             ++i)
        {
            if (strings().resolve(i) == _qname)
            {
                target = i;
                break;
            }
        }

        if (target == D_DOM_NULL_STRING)
        {
            return null_node;
        }

        if (has_root())
        {
            visit_depth_first(
                root(),
                [this, target, &found]
                (DNodeId _nid, std::size_t)
                {
                    if ( (found == null_node) &&
                         (this->payload(_nid)
                              .m_qualified_name == target) )
                    {
                        found = _nid;
                    }
                });
        }

        return found;
    }

    // callables
    //   method: returns all callable nodes (functions +
    // methods + constructors + destructors) in the tree.
    std::vector<DNodeId> callables() const
    {
        std::vector<DNodeId> result;

        if (has_root())
        {
            visit_depth_first(
                root(),
                [this, &result]
                (DNodeId _nid, std::size_t)
                {
                    if (is_callable_kind(
                            this->payload(_nid).m_kind))
                    {
                        result.push_back(_nid);
                    }
                });
        }

        return result;
    }

    // members
    //   method: returns all direct member children of a
    // class/struct (fields + methods + nested types + aliases),
    // excluding subordinate nodes like parameters and base
    // specifiers.
    std::vector<DNodeId> members(
        DNodeId _class_node
    ) const
    {
        std::vector<DNodeId> all_children;
        std::vector<DNodeId> result;

        collect_children(_class_node, all_children);

        for (DNodeId cid : all_children)
        {
            re_std::uint16_t k = payload(cid).m_kind;

            // exclude subordinate kinds
            if ( (k != symbol_kind::parameter_decl)  &&
                 (k != symbol_kind::base_specifier)  &&
                 (k != symbol_kind::template_param) )
            {
                result.push_back(cid);
            }
        }

        return result;
    }

private:

    // m_bump_member_count
    //   method: increments the member_count on a class-like
    // parent.  No-op if the parent is not class-like.
    void m_bump_member_count(
        DNodeId _parent
    )
    {
        if (is_class_like_kind(payload(_parent).m_kind))
        {
            payload(_parent).m_member_count++;
        }

        return;
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_PARSERS_CPP_DOM_HPP
