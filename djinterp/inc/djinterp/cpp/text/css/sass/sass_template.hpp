/*******************************************************************************
* djinterp [text]                                              sass_template.hpp
*
* Templated Sass / SCSS rule and stylesheet facades and the bundled default
* backend.
*   Mirrors `xml_template.hpp` / `html_template.hpp` / `css_template.hpp` but
* extends the CSS facades with Sass-specific surface (variable / mixin / include
* / extend / control flow / module accessors) layered on top of the CSS
* protocol.
*
*   Storage model. For the default backend, the storage type is the CSS default
* node (`css::internal::DCssDefaultNode`) augmented with Sass fields stored in a
* sibling struct (`internal::DSassDefaultExtra`) attached via the parent / child
* relationship. This keeps the CSS node compatible with the Sass facades;
* adapter backends (libsass, dart-sass IPC) are free to use distinct types.
*
*   Facades:
*     - `DSassRule<Backend>`       extends `css::DCssRule<Backend>`
*     - `DSassStylesheet<Backend>` extends `css::DCssStylesheet<Backend>`
*   The Sass-specific information (variable name, mixin name, parameters,
* condition, etc.) is read from / written to optional fields on the same backend
* node. This keeps memory layout unchanged below the extension surface.
*
*   Zero added members. `DSassRule<B>` adds no members beyond `DCssRule<B>`.
* `DSassStylesheet<B>` adds no members beyond `DCssStylesheet<B>`. The
* Sass-specific fields live in the backend node itself (which the default
* backend stores in unused fields of the CSS default node), so the facades
* remain pointer-only / by-value with the same footprint as their CSS bases.
*
*   Rendering. `DSassStylesheet` exposes:
*     - render_to_scss_source  (SCSS source, semicolons + braces)
*     - render_to_sass_source  (Sass indented source)
*     - compile_to_css         (stub; real compilation is delegated
*                               to adapter backends bound to libsass
*                               or sass-embedded)
*
* HOW TO USE
* ----------
*   Make a Sass stylesheet, add to it, and render either syntax:
*
*     auto sheet = sass::make_sass_stylesheet<sass::DSassDefaultBackend>();
*
*     sheet.add_variable("$base", "#333");
*     sheet.add_mixin("rounded", "$r: 4px");
*     std::string scss = sheet.render_to_scss_source();
*     std::string sass = sheet.render_to_sass_source();
*
* OPTIONS
* -------
*   The syntax, given to make_sass_stylesheet; whether a variable is !default,
* given to add_variable.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* path:      /inc/djinterp/cpp/text/css/sass/sass_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DEFAULT BACKEND STORAGE EXTENSION
    ---------------------------------
2.  RULES (DSassRule<Backend>)
    --------------------------
3.  INTERNAL EMISSION HELPERS
    -------------------------
4.  STYLESHEETS (DSassStylesheet<Backend>)
    --------------------------------------
5.  THE DEFAULT BACKEND (DSassDefaultBackend)
    -----------------------------------------
6.  FREE HELPERS / FACTORIES
    ------------------------
*/

#ifndef DJINTERP_TEXT_CSS_SASS_TEMPLATE_HPP
#define DJINTERP_TEXT_CSS_SASS_TEMPLATE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <memory>       // std::unique_ptr
#include <ostream>      // std::ostream
#include <sstream>      // std::ostringstream
#include <string>       // std::string
#include <type_traits>  // std::enable_if
#include <utility>      // std::move
#include <vector>       // std::vector
// djinterp
#include "../../../djinterp.hpp"  // framework root
#include "../../detached.hpp"     // DDetached, the factories' handle
#include "../css_template.hpp"    // the CSS rule / stylesheet templates
#include "./sass.hpp"             // foundation + folded traits/concepts


NS_DJINTERP

namespace sass {


//==============================================================================
// 1.  DEFAULT BACKEND STORAGE EXTENSION
//==============================================================================

}   // namespace sass
NS_INTERNAL

    // DSassDefaultExtra
    //   struct: optional Sass extension fields stored alongside
    // the CSS default node. Carried as an optional sidecar
    // pointer on the CSS node's parent map so that the CSS
    // node layout itself does not change. The default backend
    // simply reuses CSS-node fields where it can (selector for
    // mixin name, prelude for parameter list, value for variable
    // value, etc.) and falls back to fields here for state that
    // does not fit any CSS slot.
    //
    //   For this baseline implementation, the Sass extension
    // state fits entirely into existing CSS-node fields:
    //     - sass rule kind: derived from rule_kind + at_keyword
    //     - variable name: stored in `selector` (with $ prefix)
    //     - variable value: stored in `value`
    //     - !default flag: importance == important is reused
    //         (importance is otherwise meaningless on a Sass
    //         variable declaration)
    //     - mixin / function name + params: stored in `prelude`
    //     - include target + args: stored in `prelude`
    //     - extend target: stored in `prelude`
    //     - control flow condition / loop binding: stored in
    //         `prelude`
    //     - module url + namespace + config: stored in `prelude`
    //
    //   This sidecar struct is reserved for future use when an
    // adapter backend wants to surface richer parsed state.
    struct DSassDefaultExtra
    {
        ::djinterp::sass::DSassRuleKind        sass_kind =
            ::djinterp::sass::DSassRuleKind::unknown;
        bool                                    is_default = false;
        bool                                    is_global  = false;
        bool                                    accepts_content_block = false;
        bool                                    extend_optional = false;
        std::string                             namespace_alias;
        std::vector<std::string>                parameters;
        std::vector<std::string>                arguments;
    };

NS_END  // internal
namespace sass {


//==============================================================================
// 2.  RULES (DSassRule<Backend>)
//==============================================================================

// DSassRule
//   class: thin facade extending `css::DCssRule<Backend>`
// with Sass-specific accessors. The Sass kind discriminator
// is derived from the underlying CSS rule kind plus the
// at-keyword string - no extra storage required for the
// default backend.
template<typename Backend>
class DSassRule
:   public ::djinterp::css::DCssRule<Backend>
{
public:
    // base_type
    //   type: the underlying CSS rule facade.
    using base_type = ::djinterp::css::DCssRule<Backend>;

    // node_type
    //   type: the backend's rule storage type, inherited from
    // the CSS facade.
    using node_type = typename base_type::node_type;

    /// constructors

    /**
     * @brief Constructs an empty facade, over no rule.
     */
    DSassRule()
    :   base_type()
    {}

    /**
     * @brief Constructs a facade over a backend rule, which it does not own.
     *
     * @param[in] _node  the rule.
     */
    explicit
    DSassRule(
        node_type* _node
    )
    :   base_type(_node)
    {}

    /**
     * @brief Constructs a Sass facade over a CSS facade's rule.
     *
     * @param[in] _css  the CSS facade.
     */
    explicit
    DSassRule(
        const base_type& _css
    )
    :   base_type(_css)
    {}

    /// Sass kind dispatch

    /**
     * @brief Gives the rule's Sass kind, from its CSS kind and its at-keyword,
     *        so either layer can classify the same backend node.
     *
     * @return the kind; unknown for an empty facade.
     */
    ::djinterp::sass::DSassRuleKind sass_rule_kind() const
    {
        if (!this->valid())
        {
            return ::djinterp::sass::DSassRuleKind::unknown;
        }

        // variable declaration: a CSS declaration whose
        // property name begins with `$`.
        if ( (this->rule_kind() ==
              ::djinterp::css::DCssRuleKind::declaration_block) &&
             (is_sass_variable_name(this->backend_handle()->property.c_str())) )
        {
            return ::djinterp::sass::DSassRuleKind::variable_declaration;
        }

        // style rule whose selector begins with `%` is a
        // placeholder.
        if ( (this->rule_kind() == ::djinterp::css::DCssRuleKind::style_rule) &&
             (is_sass_placeholder_name(this->selector().c_str())) )
        {
            return ::djinterp::sass::DSassRuleKind::placeholder_rule;
        }

        // at-rules: classify by keyword.
        if (this->is_at_rule())
        {
            return sass_rule_kind_from_at_rule_kind(
                sass_at_rule_kind_from_name(
                    this->at_keyword().c_str()));
        }

        return ::djinterp::sass::DSassRuleKind::unknown;
    }

    /**
     * @brief Gives the rule's Sass kind, as sass_rule_kind() does.
     *
     * @return the kind.
     */
    ::djinterp::sass::DSassRuleKind get_sass_rule_kind() const
    {
        return this->sass_rule_kind();
    }

    /**
     * @brief Gives the rule's Sass at-rule kind, from its at-keyword.
     *
     * @return the kind; unknown for an empty facade.
     */
    ::djinterp::sass::DSassAtRuleKind sass_at_rule_kind() const
    {
        if (!this->valid())
        {
            return ::djinterp::sass::DSassAtRuleKind::unknown;
        }

        return sass_at_rule_kind_from_name(this->at_keyword().c_str());
    }

    /**
     * @brief Tells whether the rule declares a variable.
     *
     * @return true if it does.
     */
    bool is_variable_declaration() const
    {
        return ( this->sass_rule_kind() ==
                 ::djinterp::sass::DSassRuleKind::variable_declaration );
    }

    /**
     * @brief Tells whether the rule declares a mixin.
     *
     * @return true if it does.
     */
    bool is_mixin_declaration() const
    {
        return ( this->sass_rule_kind() ==
                 ::djinterp::sass::DSassRuleKind::mixin_declaration );
    }

    /**
     * @brief Tells whether the rule declares a function.
     *
     * @return true if it does.
     */
    bool is_function_declaration() const
    {
        return ( this->sass_rule_kind() ==
                 ::djinterp::sass::DSassRuleKind::function_declaration );
    }

    /**
     * @brief Tells whether the rule is an @include.
     *
     * @return true if it is.
     */
    bool is_include_statement() const
    {
        return ( this->sass_rule_kind() ==
                 ::djinterp::sass::DSassRuleKind::include_statement );
    }

    /**
     * @brief Tells whether the rule is an @extend.
     *
     * @return true if it is.
     */
    bool is_extend_statement() const
    {
        return ( this->sass_rule_kind() ==
                 ::djinterp::sass::DSassRuleKind::extend_statement );
    }

    /**
     * @brief Tells whether the rule is an @if.
     *
     * @return true if it is.
     */
    bool is_if_statement() const
    {
        return ( this->sass_rule_kind() ==
                 ::djinterp::sass::DSassRuleKind::if_statement );
    }

    /**
     * @brief Tells whether the rule is an @each.
     *
     * @return true if it is.
     */
    bool is_each_statement() const
    {
        return ( this->sass_rule_kind() ==
                 ::djinterp::sass::DSassRuleKind::each_statement );
    }

    /**
     * @brief Tells whether the rule is a @for.
     *
     * @return true if it is.
     */
    bool is_for_statement() const
    {
        return ( this->sass_rule_kind() ==
                 ::djinterp::sass::DSassRuleKind::for_statement );
    }

    /**
     * @brief Tells whether the rule is a @while.
     *
     * @return true if it is.
     */
    bool is_while_statement() const
    {
        return ( this->sass_rule_kind() ==
                 ::djinterp::sass::DSassRuleKind::while_statement );
    }

    /**
     * @brief Tells whether the rule is a @use.
     *
     * @return true if it is.
     */
    bool is_use_rule() const
    {
        return ( this->sass_rule_kind() ==
                 ::djinterp::sass::DSassRuleKind::use_rule );
    }

    /**
     * @brief Tells whether the rule is a @forward.
     *
     * @return true if it is.
     */
    bool is_forward_rule() const
    {
        return ( this->sass_rule_kind() ==
                 ::djinterp::sass::DSassRuleKind::forward_rule );
    }

    /**
     * @brief Tells whether the rule is an @at-root.
     *
     * @return true if it is.
     */
    bool is_at_root_rule() const
    {
        return ( this->sass_rule_kind() ==
                 ::djinterp::sass::DSassRuleKind::at_root_rule );
    }

    /**
     * @brief Tells whether the rule is a placeholder rule, `%name { ... }`.
     *
     * @return true if it is.
     */
    bool is_placeholder_rule() const
    {
        return ( this->sass_rule_kind() ==
                 ::djinterp::sass::DSassRuleKind::placeholder_rule );
    }

    /// variable accessors

    /**
     * @brief Gives a variable declaration's name, its '$' included.
     *
     * @return the name; empty for an empty facade.
     */
    DSassString variable_name() const
    {
        if (!this->valid())
        {
            return DSassString();
        }

        // For Sass variable declarations the default backend
        // stores the variable name in the property field.
        return this->backend_handle()->property;
    }

    /**
     * @brief Gives the variable's name, as variable_name() does.
     *
     * @return the name.
     */
    DSassString get_variable_name() const
    {
        return this->variable_name();
    }

    /**
     * @brief Sets a variable declaration's name; does nothing on an empty
     *        facade.
     *
     * @param[in] _name  the name, its '$' included.
     */
    void set_variable_name(
        const DSassString& _name
    )
    {
        if (!this->valid())
        {
            return;
        }

        if ( (!_name.empty()) &&
             (_name[0] != '$') )
        {
            this->backend_handle()->property = DSassString("$") + _name;
        }
        else
        {
            this->backend_handle()->property = _name;
        }

        return;
    }

    /// mixin / function accessors

    /**
     * @brief Gives a mixin's name: in the default backend, the at-rule's
     *        prelude up to its first '('.
     *
     * @return the name; empty for an empty facade.
     */
    DSassString mixin_name() const
    {
        if (!this->valid())
        {
            return DSassString();
        }

        const DSassString&      pre = this->prelude();
        const std::size_t       p   = pre.find('(');

        return (p == DSassString::npos) ? pre : pre.substr(0,
                                                           p);
    }

    /**
     * @brief Gives the mixin's name, as mixin_name() does.
     *
     * @return the name.
     */
    DSassString get_mixin_name() const
    {
        return this->mixin_name();
    }

    /**
     * @brief Gives a function's name: mixin_name() under another name, as
     *        @function and @mixin are stored alike.
     *
     * @return the name.
     */
    DSassString function_name() const
    {
        return this->mixin_name();
    }

    /**
     * @brief Gives the function's name, as function_name() does.
     *
     * @return the name.
     */
    DSassString get_function_name() const
    {
        return this->mixin_name();
    }

    /**
     * @brief Gives the source of the parameter list between the parentheses:
     *        for `($x, $y: 10px)`, `$x, $y: 10px`.
     *
     * @return the parameters; empty where there are none.
     */
    DSassString parameters() const
    {
        if (!this->valid())
        {
            return DSassString();
        }

        const DSassString&      pre   = this->prelude();
        const std::size_t       open  = pre.find('(');
        std::size_t             depth = 0;

        // close on the ')' that matches the first '(': a default can
        // hold its own, `($c: rgb(0, 0, 0))`, and `@include m($a)
        // using ($b)` has a second list after it
        for (std::size_t i = open;
             ( (open != DSassString::npos) &&
               (i < pre.size()) );
             ++i)
        {
            depth += (pre[i] == '(') ? 1u : 0u;
            depth -= (pre[i] == ')') ? 1u : 0u;
            if ( (pre[i] == ')') &&
                 (depth == 0u) )
            {
                return pre.substr(open + 1,
                                  i - open - 1);
            }
        }

        return DSassString();
    }

    /**
     * @brief Gives the parameters, as parameters() does.
     *
     * @return the parameters.
     */
    DSassString get_parameters() const
    {
        return this->parameters();
    }

    /// include / extend accessors

    /**
     * @brief Gives the name of the mixin an @include includes, without its
     *        arguments.
     *
     * @return the name.
     */
    DSassString include_target() const
    {
        return this->mixin_name();
    }

    /**
     * @brief Gives an @include's arguments: parameters() under another name, as
     *        the default backend stores them alike.
     *
     * @return the arguments.
     */
    DSassString arguments() const
    {
        return this->parameters();
    }

    /**
     * @brief Gives the selector an @extend extends.
     *
     * @return the selector; empty for an empty facade.
     */
    DSassString extend_target() const
    {
        if (!this->valid())
        {
            return DSassString();
        }

        // Trim any trailing `!optional` flag.
        DSassString   p = this->prelude();
        const std::size_t   bang = p.find("!optional");
        if (bang != DSassString::npos)
        {
            // strip the flag and any preceding whitespace
            std::size_t end = bang;
            while ( (end > 0) &&
                    ( (p[end - 1] == ' ') ||
                      (p[end - 1] == '\t') ) )
            {
                --end;
            }

            return p.substr(0,
                            end);
        }

        return p;
    }

    /**
     * @brief Tells whether an @extend says !optional.
     *
     * @return true if it does.
     */
    bool extend_optional() const
    {
        if (!this->valid())
        {
            return false;
        }

        return ( this->prelude().find("!optional") != DSassString::npos );
    }

    /// control flow accessors

    /**
     * @brief Gives an @if's or a @while's condition.
     *
     * @return the condition; empty for an empty facade.
     */
    DSassString condition() const
    {
        return this->valid() ? this->prelude() : DSassString();
    }

    /**
     * @brief Gives the condition, as condition() does.
     *
     * @return the condition.
     */
    DSassString get_condition() const
    {
        return this->condition();
    }

    /**
     * @brief Gives an @each's or a @for's binding: `$x` for `$x in list`, `$i`
     *        for `$i from 1 through 5`.
     *
     * @return the binding; empty for an empty facade.
     */
    DSassString loop_variable() const
    {
        if (!this->valid())
        {
            return DSassString();
        }

        const DSassString&      pre = this->prelude();
        const std::size_t       sp = pre.find(' ');

        return (sp == DSassString::npos) ? pre : pre.substr(0,
                                                            sp);
    }

    /// module accessors

    /**
     * @brief Gives the URL a @use, @forward or @import loads.
     *
     * @return the URL; empty where there is none.
     */
    DSassString module_url() const
    {
        if (!this->valid())
        {
            return DSassString();
        }

        // a quoted URL whole, its escapes undone; otherwise up to the
        // first whitespace, before an `as` or a `with`
        const DSassString&      pre = this->prelude();
        std::size_t             a   = 0;
        std::size_t             end = 0;
        while ( (a < pre.size()) &&
                ( (pre[a] == ' ') ||
                  (pre[a] == '\t') ) )
        {
            ++a;
        }
        if ( (a < pre.size()) &&
             ( (pre[a] == '\'') ||
               (pre[a] == '"') ) )
        {
            return ::djinterp::internal::css_unquoted_helper(pre,
                                                             a);
        }

        for (end = a;
             ( (end < pre.size())  &&
               (pre[end] != ' ')   &&
               (pre[end] != '\t') );
             ++end)
        {
        }

        return pre.substr(a,
                          end - a);
    }

    /// adoption

    /**
     * @brief Adopts a rule as css::DCssRule::adopt does, giving the child's
     *        Sass facade.
     *
     * @tparam        Other   the handle's facade, one that converts to the CSS
     *                        rule.
     * @param[in,out] _child  the handle, left empty on success.
     * @return the child's facade, or an empty one where refused.
     */
    template<typename Other>
    typename std::enable_if<is_detached_convertible<Other, base_type>::value,
                            DSassRule>::type adopt(
        DDetached<Other>&& _child
    )
    {
        return DSassRule(base_type::adopt(std::move(_child)));
    }

private:
    // (no extra members - the facade is pointer-only via the
    // CSS base class.)
};

// DSassDetached
//   type: the handle Sass's factories return, owning a rule made outside a
// tree until a rule's or a stylesheet's adopt takes it. It converts to
// css::DCssDetached, so a CSS rule or stylesheet adopts it too.
template<typename Backend>
using DSassDetached = DDetached<DSassRule<Backend>>;


//==============================================================================
// 3.  INTERNAL EMISSION HELPERS
//==============================================================================

}   // namespace sass
NS_INTERNAL

    /**
     * @brief Writes the indent, two spaces, once for each level of a depth.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _depth  the depth.
     */
    inline
    void
    sass_emit_indent_helper(
        std::ostream& _out,
        std::size_t   _depth
    )
    {
        for (std::size_t i = 0; i < _depth; ++i)
        {
            _out << "  ";
        }

        return;
    }

    /**
     * @brief Tells whether an at-rule is written with a block even when it
     *        holds nothing: a CSS kind that holds one, but for an empty @layer,
     *        which is a statement, and Sass's @mixin, @function, @if, @else,
     *        @each, @for, @while and @at-root.
     *
     * @param[in] _node  the at-rule.
     * @return true if it is.
     */
    inline
    bool
    sass_takes_block_helper(
        const ::djinterp::internal::DCssDefaultNode& _node
    )
    {
        using K = ::djinterp::sass::DSassAtRuleKind;

        const K kind = ::djinterp::sass::sass_at_rule_kind_from_name(
                           _node.at_keyword.c_str());

        if (_node.rule_kind == ::djinterp::css::DCssRuleKind::layer_rule)
        {
            return !_node.children.empty();
        }

        return ( (::djinterp::css::is_grouping_rule_kind(_node.rule_kind))  ||
                 (kind == K::mixin)                                         ||
                 (kind == K::function)                                      ||
                 (kind == K::if_)                                           ||
                 (kind == K::else_)                                         ||
                 (kind == K::each)                                          ||
                 (kind == K::for_)                                          ||
                 (kind == K::while_)                                        ||
                 (kind == K::at_root) );
    }

    /**
     * @brief Writes a declaration and its end: a variable's importance is its
     *        !default, a property's its !important.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _node  the declaration.
     * @param[in]     _end   what ends it, such as ";".
     */
    inline
    void
    sass_emit_declaration_helper(
        std::ostream&                                _out,
        const ::djinterp::internal::DCssDefaultNode& _node,
        const char*                                  _end
    )
    {
        _out << _node.property << ": " << _node.value;
        if (_node.importance == ::djinterp::css::DCssImportance::important)
        {
            _out << ( ( (!_node.property.empty()) &&
                        (_node.property[0] ==
                         '$') ) ? " !default" : " !important" );
        }

        _out << _end;

        return;
    }

    /**
     * @brief Writes one rule and its descendants as SCSS, recursing for
     *        grouping rules and nested style rules.
     *
     * @note A comment cannot end early, as CSS's cannot; a keyframe is written
     *       as its selector and block; an at-rule keeps its block where it
     *       holds something or takes one.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _node   the rule.
     * @param[in]     _depth  its depth.
     */
    inline
    void
    sass_emit_rule_scss_helper(
        std::ostream&                                _out,
        const ::djinterp::internal::DCssDefaultNode& _node,
        std::size_t                                  _depth
    )
    {
        using K = ::djinterp::css::DCssRuleKind;

        const bool at    = ::djinterp::css::is_at_rule_kind(_node.rule_kind);
        const bool style = ( (_node.rule_kind == K::style_rule) ||
                             (_node.rule_kind == K::keyframe_rule) );

        if ( (_node.rule_kind != K::comment)            &&
             (_node.rule_kind != K::declaration_block)  &&
             (!style)                                   &&
             (!at) )
        {
            // unknown / unsupported - skip silently.
            return;
        }

        sass_emit_indent_helper(_out,
                                _depth);
        if (_node.rule_kind == K::comment)
        {
            ::djinterp::internal::css_emit_comment_helper(_out,
                                                          _node.comment_text);
            _out << '\n';

            return;
        }

        if (_node.rule_kind == K::declaration_block)
        {
            sass_emit_declaration_helper(_out,
                                         _node,
                                         ";\n");

            return;
        }

        if (style)
        {
            _out << _node.selector;
        }
        else
        {
            _out << '@' << _node.at_keyword;
            if (!_node.prelude.empty())
            {
                _out << ' ' << _node.prelude;
            }
        }

        if ( (style)                    ||
             (!_node.children.empty())  ||
             (sass_takes_block_helper(_node)) )
        {
            _out << " {\n";
            for (std::size_t i = 0; i < _node.children.size(); ++i)
            {
                if (_node.children[i])
                {
                    sass_emit_rule_scss_helper(_out,
                                               *_node.children[i],
                                               _depth + 1);
                }
            }
            sass_emit_indent_helper(_out,
                                    _depth);
            _out << "}\n";

            return;
        }

        _out << ";\n";

        return;
    }

    /**
     * @brief Writes a comment in the indented syntax: "//", then each later
     *        line of its text a level deeper, so it stays in the comment.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _text   the text.
     * @param[in]     _depth  its depth.
     */
    inline
    void
    sass_emit_comment_indented_helper(
        std::ostream&      _out,
        const std::string& _text,
        std::size_t        _depth
    )
    {
        std::size_t start = 0;

        _out << "// ";
        for (;;)
        {
            const std::size_t nl = _text.find('\n',
                                              start);

            _out << _text.substr(
                start,
                (nl == std::string::npos) ? std::string::npos : (nl - start))
                 << '\n';
            if (nl == std::string::npos)
            {
                return;
            }

            start = nl + 1;
            sass_emit_indent_helper(_out,
                                    _depth + 1);
        }

        return;
    }

    /**
     * @brief Writes one rule and its descendants in Sass's indented syntax: no
     *        braces, no semicolons, nesting by indentation; a keyframe is
     *        written as a style rule is.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _node   the rule.
     * @param[in]     _depth  its depth.
     */
    inline
    void
    sass_emit_rule_indented_helper(
        std::ostream&                                _out,
        const ::djinterp::internal::DCssDefaultNode& _node,
        std::size_t                                  _depth
    )
    {
        using K = ::djinterp::css::DCssRuleKind;

        const bool at    = ::djinterp::css::is_at_rule_kind(_node.rule_kind);
        const bool style = ( (_node.rule_kind == K::style_rule) ||
                             (_node.rule_kind == K::keyframe_rule) );

        if ( (_node.rule_kind != K::comment)            &&
             (_node.rule_kind != K::declaration_block)  &&
             (!style)                                   &&
             (!at) )
        {
            return;
        }

        sass_emit_indent_helper(_out,
                                _depth);
        if (_node.rule_kind == K::comment)
        {
            sass_emit_comment_indented_helper(_out,
                                              _node.comment_text,
                                              _depth);

            return;
        }

        if (_node.rule_kind == K::declaration_block)
        {
            sass_emit_declaration_helper(_out,
                                         _node,
                                         "\n");

            return;
        }

        if (style)
        {
            _out << _node.selector << '\n';
        }
        else
        {
            _out << '@' << _node.at_keyword;
            if (!_node.prelude.empty())
            {
                _out << ' ' << _node.prelude;
            }

            _out << '\n';
        }

        for (std::size_t i = 0; i < _node.children.size(); ++i)
        {
            if (_node.children[i])
            {
                sass_emit_rule_indented_helper(_out,
                                               *_node.children[i],
                                               _depth + 1);
            }
        }

        return;
    }

NS_END  // internal
namespace sass {


//==============================================================================
// 4.  STYLESHEETS (DSassStylesheet<Backend>)
//==============================================================================

// DSassStylesheet
//   class: thin facade extending
// `css::DCssStylesheet<Backend>` with Sass-specific
// metadata and emission. Adds NO data members beyond the CSS
// base; the Sass syntax / dialect tags are stored in unused
// fields of the inherited stylesheet storage (the CSS
// `syntax_mode` field already covers SCSS / Sass; this facade
// surfaces them under the Sass-specific enums).
template<typename Backend>
class DSassStylesheet
:   public ::djinterp::css::DCssStylesheet<Backend>
{
public:
    using base_type       = ::djinterp::css::DCssStylesheet<Backend>;
    using stylesheet_type = typename base_type::stylesheet_type;
    using rule_node_type  = typename base_type::rule_node_type;
    using rule_facade     = DSassRule<Backend>;

    /// constructors

    /**
     * @brief Constructs an empty Sass stylesheet, in SCSS syntax.
     */
    DSassStylesheet()
    :   base_type()
    {
        this->set_syntax_mode(::djinterp::css::DCssSyntaxMode::scss);
    }

    /**
     * @brief Constructs an empty Sass stylesheet in a syntax.
     *
     * @param[in] _syntax  the syntax.
     */
    explicit
    DSassStylesheet(
        ::djinterp::sass::DSassSyntax _syntax
    )
    :   base_type()
    {
        this->set_sass_syntax(_syntax);
    }

    /// metadata

    /**
     * @brief Gives the stylesheet's Sass syntax, from its CSS syntax mode.
     *
     * @return indented, scss, or unspecified.
     */
    ::djinterp::sass::DSassSyntax sass_syntax() const
    {
        const auto m = this->syntax_mode();

        return ( m == ::djinterp::css::DCssSyntaxMode::sass )
                ? ::djinterp::sass::DSassSyntax::indented
             : ( m == ::djinterp::css::DCssSyntaxMode::scss )
                ? ::djinterp::sass::DSassSyntax::scss
             :    ::djinterp::sass::DSassSyntax::unspecified;
    }

    /**
     * @brief Gives the Sass syntax, as sass_syntax() does.
     *
     * @return the syntax.
     */
    ::djinterp::sass::DSassSyntax get_sass_syntax() const
    {
        return this->sass_syntax();
    }

    /**
     * @brief Sets the Sass syntax, through the CSS syntax mode.
     *
     * @param[in] _syntax  the syntax.
     */
    void set_sass_syntax(
        ::djinterp::sass::DSassSyntax _syntax
    )
    {
        switch (_syntax)
        {
            case ::djinterp::sass::DSassSyntax::indented:
                this->set_syntax_mode(::djinterp::css::DCssSyntaxMode::sass);
                break;
            case ::djinterp::sass::DSassSyntax::scss:
                this->set_syntax_mode(::djinterp::css::DCssSyntaxMode::scss);
                break;
            default:
                this->set_syntax_mode(::djinterp::css::DCssSyntaxMode::scss);
                break;
        }

        return;
    }

    /**
     * @brief Gives the stylesheet's Sass dialect; an adapter backend may
     *        override.
     *
     * @return dart_sass, for the default backend.
     */
    ::djinterp::sass::DSassDialect sass_dialect() const
    {
        return ::djinterp::sass::DSassDialect::dart_sass;
    }

    /// rule traversal (returns Sass facades)

    /**
     * @brief Gives a Sass facade over a top-level rule.
     *
     * @param[in] _index  its index.
     * @return the facade; empty where the index is out of range.
     */
    rule_facade sass_rule_at(
        std::size_t _index
    ) const
    {
        auto    css_r = this->rule_at(_index);

        return rule_facade(css_r.backend_handle());
    }

    /// Sass-specific authoring helpers

    /**
     * @brief Appends a variable declaration to the stylesheet's root.
     *
     * @param[in] _name     the variable's name.
     * @param[in] _value    its value.
     * @param[in] _default  true to mark it !default.
     * @return a facade over it.
     */
    rule_facade add_variable(
        const DSassString& _name,
        const DSassString& _value,
        bool               _default = false
    )
    {
        if (!this->backend_stylesheet().root)
        {
            return rule_facade();
        }

        std::unique_ptr<rule_node_type>     n(new rule_node_type);
        n->rule_kind = ::djinterp::css::DCssRuleKind::declaration_block;
        n->property  = ( (!_name.empty()) &&
                         (_name[0] == '$') ) ? _name : DSassString("$") + _name;
        n->value     = _value;
        if (_default)
        {
            n->importance = ::djinterp::css::DCssImportance::important;
        }

        n->parent = this->backend_stylesheet().root.get();
        rule_node_type* raw = n.get();
        const_cast<typename base_type::stylesheet_type&>(
            this->backend_stylesheet()).root->children.push_back(std::move(n));

        return rule_facade(raw);
    }

    /**
     * @brief Appends `$name: <css-color>;` from any native colour model,
     *        through the CSS bridge.
     *
     * @tparam    Color     the colour model.
     * @param[in] _name     the variable's name.
     * @param[in] _c        the colour.
     * @param[in] _default  true to mark it !default.
     * @return a facade over it.
     */
    template<typename Color>
    rule_facade add_color_variable(
        const DSassString& _name,
        const Color&       _c,
        bool               _default = false
    )
    {
        return this->add_variable(_name,
                                  ::djinterp::css::to_css_color(_c),
                                  _default);
    }

    /**
     * @brief Appends `$name: <css-font-shorthand>;` from a native font, through
     *        the CSS bridge.
     *
     * @tparam    Feat      the font's feature flags.
     * @tparam    ColorT    the font's colour type.
     * @param[in] _name     the variable's name.
     * @param[in] _f        the font.
     * @param[in] _default  true to mark it !default.
     * @return a facade over it.
     */
    template<unsigned Feat,
             typename ColorT>
    rule_facade add_font_variable(
        const DSassString&                     _name,
        const ::djinterp::DFont<Feat, ColorT>& _f,
        bool                                   _default = false
    )
    {
        return this->add_variable(_name,
                                  ::djinterp::css::to_css_font(_f),
                                  _default);
    }

    /**
     * @brief Appends `@mixin name(params)`.
     *
     * @param[in] _name        the mixin's name.
     * @param[in] _parameters  its parameters; empty for none.
     * @return a facade over it.
     */
    rule_facade add_mixin(
        const DSassString& _name,
        const DSassString& _parameters = DSassString()
    )
    {
        DSassString   prelude = _name;
        if (!_parameters.empty())
        {
            prelude += '(';
            prelude += _parameters;
            prelude += ')';
        }

        return this->add_sass_at_rule_(at_keywords::mixin,
                                       prelude);
    }

    /**
     * @brief Appends `@include name(args)`.
     *
     * @param[in] _target     the mixin's name.
     * @param[in] _arguments  the arguments; empty for none.
     * @return a facade over it.
     */
    rule_facade add_include(
        const DSassString& _target,
        const DSassString& _arguments = DSassString()
    )
    {
        DSassString   prelude = _target;
        if (!_arguments.empty())
        {
            prelude += '(';
            prelude += _arguments;
            prelude += ')';
        }

        return this->add_sass_at_rule_(at_keywords::include,
                                       prelude);
    }

    /**
     * @brief Appends `@function name(params)`.
     *
     * @param[in] _name        the function's name.
     * @param[in] _parameters  its parameters; empty for none.
     * @return a facade over it.
     */
    rule_facade add_function(
        const DSassString& _name,
        const DSassString& _parameters = DSassString()
    )
    {
        DSassString   prelude = _name;
        if (!_parameters.empty())
        {
            prelude += '(';
            prelude += _parameters;
            prelude += ')';
        }

        return this->add_sass_at_rule_(at_keywords::function,
                                       prelude);
    }

    /**
     * @brief Appends `@extend selector`.
     *
     * @param[in] _target    the selector.
     * @param[in] _optional  true to add !optional.
     * @return a facade over it.
     */
    rule_facade add_extend(
        const DSassString& _target,
        bool               _optional = false
    )
    {
        DSassString   prelude = _target;
        if (_optional)
        {
            prelude += " !optional";
        }

        return this->add_sass_at_rule_(at_keywords::extend,
                                       prelude);
    }

    /**
     * @brief Appends `@use 'url'`, with `as namespace` where one is given.
     *
     * @param[in] _url        the URL.
     * @param[in] _namespace  the namespace; empty for none.
     * @return a facade over it.
     */
    rule_facade add_use(
        const DSassString& _url,
        const DSassString& _namespace = DSassString()
    )
    {
        DSassString   prelude = ::djinterp::internal::css_quoted_helper(_url);
        if (!_namespace.empty())
        {
            prelude += " as ";
            prelude += _namespace;
        }

        return this->add_sass_at_rule_(at_keywords::use,
                                       prelude);
    }

    /**
     * @brief Appends `@forward 'url'`.
     *
     * @param[in] _url  the URL.
     * @return a facade over it.
     */
    rule_facade add_forward(
        const DSassString& _url
    )
    {
        const DSassString prelude =
            ::djinterp::internal::css_quoted_helper(_url);

        return this->add_sass_at_rule_(at_keywords::forward,
                                       prelude);
    }

    /**
     * @brief Appends an `@if condition` block.
     *
     * @param[in] _condition  the condition.
     * @return a facade over it.
     */
    rule_facade add_if(
        const DSassString& _condition
    )
    {
        return this->add_sass_at_rule_(at_keywords::if_,
                                       _condition);
    }

    /**
     * @brief Appends an `@each $var in list` block.
     *
     * @param[in] _variable  the binding.
     * @param[in] _iterable  the list.
     * @return a facade over it.
     */
    rule_facade add_each(
        const DSassString& _variable,
        const DSassString& _iterable
    )
    {
        DSassString   prelude;
        prelude.reserve(_variable.size() + _iterable.size() + 5);
        prelude.append(_variable);
        prelude.append(" in ");
        prelude.append(_iterable);

        return this->add_sass_at_rule_(at_keywords::each,
                                       prelude);
    }

    /**
     * @brief Adopts a rule as css::DCssStylesheet::adopt does, giving the
     *        child's Sass facade; a CSS rule's handle is taken too.
     *
     * @tparam        Other   the handle's facade, one that converts to the rule
     *                        facade.
     * @param[in,out] _child  the handle, left empty on success.
     * @return the child's facade, or an empty one where refused.
     */
    template<typename Other>
    typename std::enable_if<
        is_detached_convertible<Other,
                                typename base_type::rule_facade>::value,
        rule_facade>::type adopt(
        DDetached<Other>&& _child
    )
    {
        return rule_facade(base_type::adopt(std::move(_child)));
    }

    /// rendering

    /**
     * @brief Writes the stylesheet as SCSS.
     *
     * @param[in,out] _out  the stream.
     */
    void render_to_scss_source(
        std::ostream& _out
    ) const
    {
        const auto& doc = this->backend_stylesheet();
        if (!doc.root)
        {
            return;
        }

        for (std::size_t i = 0; i < doc.root->children.size(); ++i)
        {
            if (doc.root->children[i])
            {
                ::djinterp::internal::sass_emit_rule_scss_helper(
                                          _out,
                                          *doc.root->children[i],
                                          0);
            }
        }

        return;
    }

    /**
     * @brief Writes the stylesheet as SCSS, to a string.
     *
     * @return the SCSS.
     */
    DSassString render_to_scss_source() const
    {
        std::ostringstream  oss;
        this->render_to_scss_source(oss);

        return oss.str();
    }

    /**
     * @brief Writes the stylesheet in Sass's indented syntax.
     *
     * @param[in,out] _out  the stream.
     */
    void render_to_sass_source(
        std::ostream& _out
    ) const
    {
        const auto& doc = this->backend_stylesheet();
        if (!doc.root)
        {
            return;
        }

        for (std::size_t i = 0; i < doc.root->children.size(); ++i)
        {
            if (doc.root->children[i])
            {
                ::djinterp::internal::sass_emit_rule_indented_helper(
                                          _out,
                                          *doc.root->children[i],
                                          0);
            }
        }

        return;
    }

    /**
     * @brief Writes the stylesheet in Sass's indented syntax, to a string.
     *
     * @return the Sass.
     */
    DSassString render_to_sass_source() const
    {
        std::ostringstream  oss;
        this->render_to_sass_source(oss);

        return oss.str();
    }

    /**
     * @brief Writes the SCSS source unchanged, so a caller wiring the pipeline
     *        early still sees output: compiling Sass needs the whole evaluator,
     *        variables, mixins and functions, control flow, colour and maths
     *        operators, modules, @extend, which an adapter backend bound to
     *        libsass or sass-embedded supplies.
     *
     * @param[in,out] _out  the stream.
     */
    void compile_to_css(
        std::ostream& _out
    ) const
    {
        this->render_to_scss_source(_out);

        return;
    }

private:
    /**
     * @brief Appends an at-rule with a Sass keyword and prelude, for the add_*
     *        functions above.
     *
     * @param[in] _keyword  the keyword.
     * @param[in] _prelude  the prelude.
     * @return a facade over it.
     */
    rule_facade add_sass_at_rule_(
        const DSassString& _keyword,
        const DSassString& _prelude
    )
    {
        auto    css_r = this->add_at_rule(_keyword,
                                          _prelude);

        return rule_facade(css_r.backend_handle());
    }
};


//==============================================================================
// 5.  THE DEFAULT BACKEND (DSassDefaultBackend)
//==============================================================================

// DSassDefaultBackend
//   struct: bundled in-memory backend for the Sass facades.
// Reuses the CSS default backend's storage types verbatim -
// the Sass extension state fits entirely into existing fields
// on the CSS default node, so no parallel storage hierarchy is
// needed. Exposes BOTH the CSS backend tag and the Sass
// backend tag so the same type satisfies both protocols.
struct DSassDefaultBackend
{
    using css_backend_tag  = ::djinterp::css::DCssDefaultBackendTag;
    using sass_backend_tag = ::djinterp::sass::DSassDefaultBackendTag;

    using rule_type             = ::djinterp::internal::DCssDefaultNode;
    using declaration_type      = ::djinterp::internal::DCssDefaultNode;
    using stylesheet_type       = ::djinterp::internal::DCssDefaultStylesheet;
    using sass_rule_type        = ::djinterp::internal::DCssDefaultNode;
    using sass_stylesheet_type  = ::djinterp::internal::DCssDefaultStylesheet;

    /**
     * @brief Makes an empty storage stylesheet, as the CSS backend protocol
     *        asks.
     *
     * @return the stylesheet.
     */
    static
    stylesheet_type make_stylesheet()
    {
        return ::djinterp::css::DCssDefaultBackend::make_stylesheet();
    }

    /**
     * @brief Makes an empty storage stylesheet in SCSS syntax, as the Sass
     *        backend protocol asks.
     *
     * @return the stylesheet.
     */
    static
    stylesheet_type make_sass_stylesheet()
    {
        stylesheet_type s = make_stylesheet();
        s.syntax_mode = ::djinterp::css::DCssSyntaxMode::scss;

        return s;
    }
};


//==============================================================================
// 6.  FREE HELPERS / FACTORIES
//==============================================================================

/**
 * @brief Makes an empty Sass stylesheet facade for a backend.
 *
 * @tparam    Backend  the stylesheet's backend.
 * @param[in] _syntax  the syntax.
 * @return the stylesheet.
 */
template<typename Backend>
inline
DSassStylesheet<Backend>
make_sass_stylesheet(
    ::djinterp::sass::DSassSyntax _syntax = ::djinterp::sass::DSassSyntax::scss
)
{
    return DSassStylesheet<Backend>(_syntax);
}

/**
 * @brief Makes a free variable declaration.
 *
 * @note Like every factory below, it gives the rule in a handle, DSassDetached,
 *       which frees it unless a rule or a stylesheet adopts it; get() gives its
 *       facade.
 *
 * @tparam    Backend   the stylesheet's backend.
 * @param[in] _name     the variable's name.
 * @param[in] _value    its value.
 * @param[in] _default  true to mark it !default.
 * @return the handle.
 */
template<typename Backend>
inline
DSassDetached<Backend>
make_variable(
    const DSassString& _name,
    const DSassString& _value,
    bool               _default = false
)
{
    using node_t = typename Backend::rule_type;
    DSassDetached<Backend> made = DSassDetached<Backend>::make();
    node_t* n = made.backend_handle();
    n->rule_kind = ::djinterp::css::DCssRuleKind::declaration_block;
    n->property  = ( (!_name.empty()) &&
                     (_name[0] == '$') ) ? _name : DSassString("$") + _name;
    n->value = _value;
    if (_default)
    {
        n->importance = ::djinterp::css::DCssImportance::important;
    }

    return made;
}

/**
 * @brief Makes a free @mixin rule.
 *
 * @tparam    Backend      the stylesheet's backend.
 * @param[in] _name        the mixin's name.
 * @param[in] _parameters  its parameters; empty for none.
 * @return the handle.
 */
template<typename Backend>
inline
DSassDetached<Backend>
make_mixin(
    const DSassString& _name,
    const DSassString& _parameters = DSassString()
)
{
    using node_t = typename Backend::rule_type;
    DSassDetached<Backend> made = DSassDetached<Backend>::make();
    node_t* n = made.backend_handle();
    n->at_keyword = at_keywords::mixin;
    n->rule_kind  = ::djinterp::css::DCssRuleKind::at_rule;
    n->prelude    = _name;
    if (!_parameters.empty())
    {
        n->prelude += '(';
        n->prelude += _parameters;
        n->prelude += ')';
    }

    return made;
}

/**
 * @brief Makes a free @include statement.
 *
 * @tparam    Backend     the stylesheet's backend.
 * @param[in] _target     the mixin's name.
 * @param[in] _arguments  the arguments; empty for none.
 * @return the handle.
 */
template<typename Backend>
inline
DSassDetached<Backend>
make_include(
    const DSassString& _target,
    const DSassString& _arguments = DSassString()
)
{
    using node_t = typename Backend::rule_type;
    DSassDetached<Backend> made = DSassDetached<Backend>::make();
    node_t* n = made.backend_handle();
    n->at_keyword = at_keywords::include;
    n->rule_kind  = ::djinterp::css::DCssRuleKind::at_rule;
    n->prelude    = _target;
    if (!_arguments.empty())
    {
        n->prelude += '(';
        n->prelude += _arguments;
        n->prelude += ')';
    }

    return made;
}

/**
 * @brief Makes a free @extend statement.
 *
 * @tparam    Backend    the stylesheet's backend.
 * @param[in] _target    the selector.
 * @param[in] _optional  true to add !optional.
 * @return the handle.
 */
template<typename Backend>
inline
DSassDetached<Backend>
make_extend(
    const DSassString& _target,
    bool               _optional = false
)
{
    using node_t = typename Backend::rule_type;
    DSassDetached<Backend> made = DSassDetached<Backend>::make();
    node_t* n = made.backend_handle();
    n->at_keyword = at_keywords::extend;
    n->rule_kind  = ::djinterp::css::DCssRuleKind::at_rule;
    n->prelude    = _target;
    if (_optional)
    {
        n->prelude += " !optional";
    }

    return made;
}

/**
 * @brief Makes a free @use rule.
 *
 * @tparam    Backend     the stylesheet's backend.
 * @param[in] _url        the URL.
 * @param[in] _namespace  the namespace; empty for none.
 * @return the handle.
 */
template<typename Backend>
inline
DSassDetached<Backend>
make_use(
    const DSassString& _url,
    const DSassString& _namespace = DSassString()
)
{
    using node_t = typename Backend::rule_type;
    DSassDetached<Backend> made = DSassDetached<Backend>::make();
    node_t* n = made.backend_handle();
    n->at_keyword = at_keywords::use;
    n->rule_kind  = ::djinterp::css::DCssRuleKind::at_rule;
    n->prelude    = DSassString("'") + _url + DSassString("'");
    if (!_namespace.empty())
    {
        n->prelude += " as ";
        n->prelude += _namespace;
    }

    return made;
}

/**
 * @brief Makes a free placeholder rule, `%name { ... }`.
 *
 * @tparam    Backend  the stylesheet's backend.
 * @param[in] _name    the placeholder's name, with or without its '%'.
 * @return the handle.
 */
template<typename Backend>
inline
DSassDetached<Backend>
make_placeholder_rule(
    const DSassString& _name
)
{
    using node_t = typename Backend::rule_type;
    DSassDetached<Backend> made = DSassDetached<Backend>::make();
    node_t* n = made.backend_handle();
    n->rule_kind = ::djinterp::css::DCssRuleKind::style_rule;
    n->selector  = ( (!_name.empty()) &&
                     (_name[0] == '%') ) ? _name : DSassString("%") + _name;

    return made;
}

/**
 * @brief Makes a free @each rule.
 *
 * @tparam    Backend    the stylesheet's backend.
 * @param[in] _variable  the binding.
 * @param[in] _iterable  the list.
 * @return the handle.
 */
template<typename Backend>
inline
DSassDetached<Backend>
make_each(
    const DSassString& _variable,
    const DSassString& _iterable
)
{
    using node_t = typename Backend::rule_type;
    DSassDetached<Backend> made = DSassDetached<Backend>::make();
    node_t* n = made.backend_handle();
    n->at_keyword = at_keywords::each;
    n->rule_kind  = ::djinterp::css::DCssRuleKind::at_rule;
    n->prelude    = _variable;
    n->prelude   += " in ";
    n->prelude   += _iterable;

    return made;
}

/**
 * @brief Makes a free @if rule.
 *
 * @tparam    Backend     the stylesheet's backend.
 * @param[in] _condition  the condition.
 * @return the handle.
 */
template<typename Backend>
inline
DSassDetached<Backend>
make_if(
    const DSassString& _condition
)
{
    using node_t = typename Backend::rule_type;
    DSassDetached<Backend> made = DSassDetached<Backend>::make();
    node_t* n = made.backend_handle();
    n->at_keyword = at_keywords::if_;
    n->rule_kind  = ::djinterp::css::DCssRuleKind::at_rule;
    n->prelude    = _condition;

    return made;
}

}   // namespace sass
NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_TEXT_CSS_SASS_TEMPLATE_HPP
