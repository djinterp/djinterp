/*******************************************************************************
* djinterp [cpp][text]                                         less_template.hpp
*
* Templated Less rule and stylesheet facades and the bundled default backend.
*   Mirrors `sass_template.hpp` but targets Less semantics: `@`-prefixed
* variables, callable-rule mixins, `when` guards, `:extend()` pseudo, import
* option flags, namespaces, detached rulesets.
*
*   Storage model. For the default backend, the storage type is the CSS default
* node (`css::internal::DCssDefaultNode`). Less extension state fits into the
* same fields the CSS / Sass backends already use - variable name stored in
* `property` (with `@` prefix), variable value in `value`, mixin parameters in
* `prelude`, guard clause appended to `prelude`, import options in `prelude`,
* etc.
*
*   Facades:
*     - `DLessRule<Backend>`       extends `css::DCssRule<Backend>`
*     - `DLessStylesheet<Backend>` extends `css::DCssStylesheet<Backend>`
*
*   Zero added members. `DLessRule<B>` adds no members beyond `DCssRule<B>`.
* `DLessStylesheet<B>` adds no members beyond `DCssStylesheet<B>`. Memory layout
* matches the CSS bases exactly.
*
*   Rendering. `DLessStylesheet` exposes:
*     - render_to_less_source  (Less source)
*     - compile_to_css         (stub; real compilation belongs to
*                               adapter backends bound to less.js
*                               or less-cpp)
*
* HOW TO USE
* ----------
*   Make a Less stylesheet, add variables, mixins and imports to it, and render
* its source:
*
*     auto sheet = less::make_less_stylesheet<less::DLessDefaultBackend>();
*
*     sheet.add_variable("@base", "#333");
*     sheet.add_mixin(".rounded", "@r: 4px");
*     std::string src = sheet.render_to_less_source();
*
* OPTIONS
* -------
*   The import options, given to add_import; everything else is what the
* stylesheet is built from.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/cpp/text/css/less/less_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RULES (DLessRule<Backend>)
    --------------------------
2.  INTERNAL EMISSION HELPERS
    -------------------------
3.  STYLESHEETS (DLessStylesheet<Backend>)
    --------------------------------------
4.  THE DEFAULT BACKEND (DLessDefaultBackend)
    -----------------------------------------
5.  FREE HELPERS / FACTORIES
    ------------------------
*/

#ifndef DJINTERP_TEXT_CSS_LESS_TEMPLATE_HPP
#define DJINTERP_TEXT_CSS_LESS_TEMPLATE_HPP 1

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
#include <type_traits>  // std::enable_if
#include <utility>      // std::move
// djinterp
#include "../../../djinterp.hpp"  // framework root
#include "../../detached.hpp"     // DDetached, the factories' handle
#include "../css_template.hpp"    // the CSS rule / stylesheet templates
#include "./less.hpp"             // DLessRuleKind, DLessAtRuleKind,
                                  // DLessDialect, DLessString, the
                                  // default backend tag


NS_DJINTERP

namespace less {


//==============================================================================
// 1.  RULES (DLessRule<Backend>)
//==============================================================================

// DLessRule
//   class: thin facade extending `css::DCssRule<Backend>`
// with Less-specific accessors. The Less kind discriminator is
// derived from the underlying CSS rule kind plus inspection of
// the property name (for variables) / selector shape (for
// mixins) / at-keyword (for plugin and option directives) /
// prelude content (for guards and imports).
template<typename Backend>
class DLessRule
:   public ::djinterp::css::DCssRule<Backend>
{
public:
    using base_type = ::djinterp::css::DCssRule<Backend>;
    using node_type = typename base_type::node_type;

    /// constructors

    /**
     * @brief Constructs an empty facade, over no rule.
     */
    DLessRule()
    :   base_type()
    {}

    /**
     * @brief Constructs a facade over a backend rule, which it does not own.
     *
     * @param[in] _node  the rule.
     */
    explicit
    DLessRule(
        node_type* _node
    )
    :   base_type(_node)
    {}

    /**
     * @brief Constructs a Less facade over a CSS facade's rule.
     *
     * @param[in] _css  the CSS facade.
     */
    explicit
    DLessRule(
        const base_type& _css
    )
    :   base_type(_css)
    {}

    /// Less kind dispatch

    /**
     * @brief Gives the rule's Less kind, read from its shape: a declaration
     *        whose property begins '@' is a variable, one beginning '$' a
     *        property reference; a style rule whose selector looks like a mixin
     *        is a definition where it has a body, else a call; an at-rule by
     *        its Less keyword.
     *
     * @note The default backend cannot tell a detached ruleset statically; an
     *       adapter backend overrides.
     *
     * @return the kind; unknown for an empty facade.
     */
    enum DLessRuleKind less_rule_kind() const
    {
        if (!this->valid())
        {
            return DLessRuleKind::unknown;
        }

        // Variable declaration: a CSS declaration whose
        // property name begins with `@`.
        if ( (this->rule_kind() ==
              ::djinterp::css::DCssRuleKind::declaration_block) &&
             (is_less_variable_name(this->backend_handle()->property.c_str())) )
        {
            // Detached ruleset: the value is a `{ ... }` block.
            // The default backend cannot tell statically;
            // adapter backends override.
            return DLessRuleKind::variable_declaration;
        }

        // Property reference (Less 3.5+): `$name` inside a
        // value expression. Stored as a declaration with
        // property name beginning with `$`.
        if ( (this->rule_kind() ==
              ::djinterp::css::DCssRuleKind::declaration_block) &&
             (is_less_property_variable_name(
                  this->backend_handle()->property.c_str())) )
        {
            return DLessRuleKind::property_variable;
        }

        // Style rule whose selector looks like a mixin
        // callable - `.name` or `#name`.
        if ( (this->rule_kind() == ::djinterp::css::DCssRuleKind::style_rule) &&
             (is_less_mixin_selector(this->selector().c_str())) )
        {
            // Distinguish definition from call by body presence
            // (call has no body when used as a statement; the
            // default backend uses children-count as the proxy).
            if (this->declaration_count() + this->rule_count() > 0)
            {
                // body present - definition
                if (this->selector().find('(') != DLessString::npos)
                {
                    return DLessRuleKind::parametric_mixin;
                }

                return DLessRuleKind::mixin_definition;
            }

            // no body - mixin call statement (rarely useful
            // when stored as a style_rule; included for
            // completeness)
            return DLessRuleKind::mixin_call;
        }

        // At-rules: classify Less-specific keywords.
        if (this->is_at_rule())
        {
            const DLessAtRuleKind   ak =
                less_at_rule_kind_from_name(
                    this->at_keyword().c_str());
            if (ak == DLessAtRuleKind::plugin)
            {
                return DLessRuleKind::plugin_import;
            }

            if (ak == DLessAtRuleKind::import_)
            {
                // Less import always carries options syntax;
                // distinguish "vanilla CSS import" from
                // "Less import" by presence of option keywords
                // in the prelude. Heuristic; adapter backends
                // can override.
                if (this->prelude().find('(') != DLessString::npos)
                {
                    return DLessRuleKind::import_with_options;
                }
            }
        }

        return DLessRuleKind::unknown;
    }

    /**
     * @brief Gives the rule's Less kind, as less_rule_kind() does.
     *
     * @return the kind.
     */
    enum DLessRuleKind get_less_rule_kind() const
    {
        return this->less_rule_kind();
    }

    /**
     * @brief Tells whether the rule declares a variable.
     *
     * @return true if it does.
     */
    bool is_variable_declaration() const
    {
        return ( this->less_rule_kind() ==
                 DLessRuleKind::variable_declaration );
    }

    /**
     * @brief Tells whether the rule defines a mixin, parametric or not.
     *
     * @return true if it does.
     */
    bool is_mixin_definition() const
    {
        const auto k = this->less_rule_kind();

        return ( (k == DLessRuleKind::mixin_definition) ||
                 (k == DLessRuleKind::parametric_mixin) );
    }

    /**
     * @brief Tells whether the rule calls a mixin.
     *
     * @return true if it does.
     */
    bool is_mixin_call() const
    {
        return ( this->less_rule_kind() == DLessRuleKind::mixin_call );
    }

    /**
     * @brief Tells whether the rule defines a parametric mixin.
     *
     * @return true if it does.
     */
    bool is_parametric_mixin() const
    {
        return ( this->less_rule_kind() == DLessRuleKind::parametric_mixin );
    }

    /**
     * @brief Tells whether the rule is @plugin.
     *
     * @return true if it is.
     */
    bool is_plugin_import() const
    {
        return ( this->less_rule_kind() == DLessRuleKind::plugin_import );
    }

    /**
     * @brief Tells whether the rule is an @import with options.
     *
     * @return true if it is.
     */
    bool is_import_with_options() const
    {
        return ( this->less_rule_kind() == DLessRuleKind::import_with_options );
    }

    /// variable accessors

    /**
     * @brief Gives a variable declaration's name, its '@' included.
     *
     * @return the name; empty for an empty facade.
     */
    DLessString variable_name() const
    {
        if (!this->valid())
        {
            return DLessString();
        }

        return this->backend_handle()->property;
    }

    /**
     * @brief Gives the variable's name, as variable_name() does.
     *
     * @return the name.
     */
    DLessString get_variable_name() const
    {
        return this->variable_name();
    }

    /**
     * @brief Sets a variable declaration's name; does nothing on an empty
     *        facade.
     *
     * @param[in] _name  the name, its '@' included.
     */
    void set_variable_name(
        const DLessString& _name
    )
    {
        if (!this->valid())
        {
            return;
        }

        this->backend_handle()->property =
            ( (!_name.empty()) &&
              (_name[0] != '@') ) ? DLessString("@") + _name : _name;

        return;
    }

    /// mixin accessors

    /**
     * @brief Gives a mixin's selector, before any parameter list.
     *
     * @return the selector; empty for an empty facade.
     */
    DLessString mixin_selector() const
    {
        if (!this->valid())
        {
            return DLessString();
        }

        const DLessString&      sel = this->selector();
        const std::size_t       p   = sel.find('(');

        return (p == DLessString::npos) ? sel : sel.substr(0,
                                                           p);
    }

    /**
     * @brief Gives the mixin's selector, as mixin_selector() does.
     *
     * @return the selector.
     */
    DLessString get_mixin_selector() const
    {
        return this->mixin_selector();
    }

    /**
     * @brief Gives the source of a mixin definition's parameter list, between
     *        its parentheses.
     *
     * @return the parameters; empty where there are none.
     */
    DLessString parameters() const
    {
        if (!this->valid())
        {
            return DLessString();
        }

        const DLessString&      sel  = this->selector();
        const std::size_t       open = sel.find('(');
        std::size_t             depth = 0;

        // close on the ')' that matches the first '(': a guard's
        // parentheses come after it, and a parameter's default can
        // hold its own, as `.m(@c: rgb(0, 0, 0))` does
        for (std::size_t i = open;
             ( (open != DLessString::npos) &&
               (i < sel.size()) );
             ++i)
        {
            depth += (sel[i] == '(') ? 1u : 0u;
            depth -= (sel[i] == ')') ? 1u : 0u;
            if ( (sel[i] == ')') &&
                 (depth == 0u) )
            {
                return sel.substr(open + 1,
                                  i - open - 1);
            }
        }

        return DLessString();
    }

    /**
     * @brief Gives the parameters, as parameters() does.
     *
     * @return the parameters.
     */
    DLessString get_parameters() const
    {
        return this->parameters();
    }

    /**
     * @brief Gives a mixin call's arguments: parameters() under the call's
     *        name, the syntax being the same.
     *
     * @return the arguments.
     */
    DLessString arguments() const
    {
        return this->parameters();
    }

    /// guard accessor

    /**
     * @brief Gives a guarded mixin's guard: for `.dark(@color) when
     *        (lightness(@color) < 50%)`, `lightness(@color) < 50%`.
     *
     * @return the guard; empty where there is none.
     */
    DLessString guard_clause() const
    {
        if (!this->valid())
        {
            return DLessString();
        }

        const DLessString&      sel = this->selector();
        const std::size_t       w   = sel.find(" when ");
        if (w == DLessString::npos)
        {
            return DLessString();
        }

        // Skip "when ", grab the parenthesised condition.
        const std::size_t       after = w + 6;
        const std::size_t       open  = sel.find('(',
                                                 after);
        const std::size_t       close = sel.rfind(')');
        if ( (open == DLessString::npos)  ||
             (close == DLessString::npos) ||
             (close <= open + 1) )
        {
            return sel.substr(after);
        }

        return sel.substr(open + 1,
                          close - open - 1);
    }

    /**
     * @brief Gives the guard, as guard_clause() does.
     *
     * @return the guard.
     */
    DLessString get_guard_clause() const
    {
        return this->guard_clause();
    }

    /**
     * @brief Tells whether the rule carries a `when (...)` guard.
     *
     * @return true if it does.
     */
    bool is_guarded() const
    {
        if (!this->valid())
        {
            return false;
        }

        return ( this->selector().find(" when ") != DLessString::npos );
    }

    /// extend accessors

    /**
     * @brief Gives the target of a `&:extend(target)` in the selector.
     *
     * @return the target; empty where there is no extend.
     */
    DLessString extend_target() const
    {
        if (!this->valid())
        {
            return DLessString();
        }

        const DLessString&      sel = this->selector();
        const std::size_t       e   = sel.find(":extend(");
        if (e == DLessString::npos)
        {
            return DLessString();
        }

        const std::size_t       open  = e + 7;
        const std::size_t       close = sel.find(')',
                                                 open);
        if (close == DLessString::npos)
        {
            return DLessString();
        }

        DLessString           inner = sel.substr(open + 1,
                                                 close - open - 1);
        // strip trailing " all" if present
        const std::size_t       all_at = inner.rfind(" all");
        if ( (all_at != DLessString::npos) &&
             (all_at + 4 == inner.size()) )
        {
            inner.resize(all_at);
        }

        return inner;
    }

    /**
     * @brief Tells whether an extend says `all`, as `&:extend(target all)`
     *        does.
     *
     * @return true if it does.
     */
    bool extend_all() const
    {
        if (!this->valid())
        {
            return false;
        }

        const DLessString&    sel = this->selector();

        return ( sel.find(" all)") != DLessString::npos );
    }

    /// import accessors

    /**
     * @brief Gives the URL of `@import 'name'`.
     *
     * @return the URL; empty where the rule is not an import.
     */
    DLessString import_url() const
    {
        if (!this->valid())
        {
            return DLessString();
        }

        const DLessString&    pre = this->prelude();
        // skip leading `(options)` group if present
        std::size_t             i   = 0;
        const std::size_t       n   = pre.size();
        if ( (i < n) &&
             (pre[i] == '(') )
        {
            const std::size_t   close = pre.find(')',
                                                 i);
            if (close == DLessString::npos)
            {
                return DLessString();
            }

            i = close + 1;
            while ( (i < n) &&
                    ( (pre[i] == ' ') ||
                      (pre[i] == '\t') ) )
            {
                ++i;
            }
        }

        if (i >= n)
        {
            return DLessString();
        }

        // strip surrounding quotes, and undo escapes, if present
        char    quote = pre[i];
        if ( (quote == '\'') ||
             (quote == '"') )
        {
            return ::djinterp::internal::css_unquoted_helper(pre,
                                                             i);
        }

        // unquoted form (url(...)?); take rest until whitespace
        const std::size_t       sp = pre.find_first_of(" \t",
                                                       i);

        return (sp == DLessString::npos)   ? pre.substr(i)
                                           : pre.substr(i,
                                                        sp - i);
    }

    /**
     * @brief Gives an @import's options, as lio_* flags.
     *
     * @return the flags; lio_none where there are none.
     */
    unsigned import_options() const
    {
        if (!this->valid())
        {
            return lio_none;
        }

        const DLessString&    pre = this->prelude();
        if ( (pre.empty()) ||
             (pre[0] != '(') )
        {
            return lio_none;
        }

        const std::size_t       close = pre.find(')');
        if (close == DLessString::npos)
        {
            return lio_none;
        }

        const DLessString       opts = pre.substr(1,
                                                  close - 1);
        unsigned                mask = lio_none;
        if (opts.find("reference") != DLessString::npos)
        {
            mask |= lio_reference;
        }

        if (opts.find("inline")    != DLessString::npos)
        {
            mask |= lio_inline_;
        }

        if (opts.find("less")      != DLessString::npos)
        {
            mask |= lio_less;
        }

        if (opts.find("css")       != DLessString::npos)
        {
            mask |= lio_css;
        }

        if (opts.find("once")      != DLessString::npos)
        {
            mask |= lio_once;
        }

        if (opts.find("multiple")  != DLessString::npos)
        {
            mask |= lio_multiple;
        }

        if (opts.find("optional")  != DLessString::npos)
        {
            mask |= lio_optional;
        }

        return mask;
    }

    /**
     * @brief Gives the URL of `@plugin 'name'`.
     *
     * @return the URL; empty where the rule is not a plugin.
     */
    DLessString plugin_url() const
    {
        if (!this->valid())
        {
            return DLessString();
        }

        const DLessString&    pre = this->prelude();
        if (pre.size() < 2)
        {
            return DLessString();
        }

        char    quote = pre[0];
        if ( (quote == '\'') ||
             (quote == '"') )
        {
            return ::djinterp::internal::css_unquoted_helper(pre,
                                                             0);
        }

        return pre;
    }

    /// adoption

    /**
     * @brief Adopts a rule as css::DCssRule::adopt does, giving the child's
     *        Less facade.
     *
     * @tparam        Other   the handle's facade, one that converts to the CSS
     *                        rule.
     * @param[in,out] _child  the handle, left empty on success.
     * @return the child's facade, or an empty one where refused.
     */
    template<typename Other>
    typename std::enable_if<is_detached_convertible<Other, base_type>::value,
                            DLessRule>::type adopt(
        DDetached<Other>&& _child
    )
    {
        return DLessRule(base_type::adopt(std::move(_child)));
    }

private:
    // (no extra members)
};

// DLessDetached
//   type: the handle Less's factories return, owning a rule made outside a
// tree until a rule's or a stylesheet's adopt takes it. It converts to
// css::DCssDetached, so a CSS rule or stylesheet adopts it too.
template<typename Backend>
using DLessDetached = DDetached<DLessRule<Backend>>;


//==============================================================================
// 2.  INTERNAL EMISSION HELPERS
//==============================================================================

}   // namespace less
NS_INTERNAL

    /**
     * @brief Writes the indent once for each level of a depth.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _depth  the depth.
     */
    inline
    void
    less_emit_indent_helper(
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
     * @brief Declares the rule emitter ahead of its definition, as rules nest.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _node   the rule.
     * @param[in]     _depth  its depth.
     */
    void
    less_emit_rule_helper(
        std::ostream&                                _out,
        const ::djinterp::internal::DCssDefaultNode& _node,
        std::size_t                                  _depth
    );

    /**
     * @brief Writes a rule's children inside braces, a level deeper.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _node   the rule.
     * @param[in]     _depth  its depth.
     */
    inline
    void
    less_emit_block_helper(
        std::ostream&                                _out,
        const ::djinterp::internal::DCssDefaultNode& _node,
        std::size_t                                  _depth
    )
    {
        _out << " {\n";
        for (std::size_t i = 0; i < _node.children.size(); ++i)
        {
            if (_node.children[i])
            {
                less_emit_rule_helper(_out,
                                      *_node.children[i],
                                      _depth + 1);
            }
        }
        less_emit_indent_helper(_out,
                                _depth);
        _out << "}\n";

        return;
    }

    /**
     * @brief Writes one rule and its descendants as Less, recursing for
     *        grouping rules and nested style rules.
     *
     * @note A comment cannot end early, as CSS's cannot; a keyframe is written
     *       as its selector and block; an at-rule keeps its block where its
     *       kind holds one or it has children, and an empty @layer is the
     *       statement.
     *
     * @param[in,out] _out    the stream.
     * @param[in]     _node   the rule.
     * @param[in]     _depth  its depth.
     */
    inline
    void
    less_emit_rule_helper(
        std::ostream&                                _out,
        const ::djinterp::internal::DCssDefaultNode& _node,
        std::size_t                                  _depth
    )
    {
        using K = ::djinterp::css::DCssRuleKind;

        const bool at = ::djinterp::css::is_at_rule_kind(_node.rule_kind);

        if ( (_node.rule_kind != K::comment)           &&
             (_node.rule_kind != K::declaration_block) &&
             (_node.rule_kind != K::style_rule)        &&
             (_node.rule_kind != K::keyframe_rule)     &&
             (!at) )
        {
            return;
        }

        less_emit_indent_helper(_out,
                                _depth);
        if (_node.rule_kind == K::comment)
        {
            ::djinterp::internal::css_emit_comment_helper(_out,
                                                          _node.comment_text);
            _out << '\n';
        }
        else if (_node.rule_kind == K::declaration_block)
        {
            _out << _node.property << ": " << _node.value;
            if (_node.importance == ::djinterp::css::DCssImportance::important)
            {
                _out << " !important";
            }

            _out << ";\n";
        }
        else if (!at)
        {
            _out << _node.selector;
            less_emit_block_helper(_out,
                                   _node,
                                   _depth);
        }
        else
        {
            _out << '@' << _node.at_keyword;
            if (!_node.prelude.empty())
            {
                _out << ' ' << _node.prelude;
            }

            const bool statement = ( (_node.rule_kind == K::layer_rule) &&
                                     (_node.children.empty()) );
            if ( (!_node.children.empty()) ||
                 ( (!statement) &&
                   (::djinterp::css::is_grouping_rule_kind(_node.rule_kind)) ) )
            {
                less_emit_block_helper(_out,
                                       _node,
                                       _depth);
            }
            else
            {
                _out << ";\n";
            }
        }

        return;
    }

NS_END  // internal
namespace less {


//==============================================================================
// 3.  STYLESHEETS (DLessStylesheet<Backend>)
//==============================================================================

// DLessStylesheet
//   class: thin facade extending
// `css::DCssStylesheet<Backend>` with Less-specific metadata
// and emission. Adds NO data members beyond the CSS base.
template<typename Backend>
class DLessStylesheet
:   public ::djinterp::css::DCssStylesheet<Backend>
{
public:
    using base_type       = ::djinterp::css::DCssStylesheet<Backend>;
    using stylesheet_type = typename base_type::stylesheet_type;
    using rule_node_type  = typename base_type::rule_node_type;
    using rule_facade     = DLessRule<Backend>;

    /// constructors

    /**
     * @brief Constructs an empty Less stylesheet, its syntax plain CSS.
     */
    DLessStylesheet()
    :   base_type()
    {
        this->set_syntax_mode(::djinterp::css::DCssSyntaxMode::css);
    }

    /// metadata

    /**
     * @brief Gives the stylesheet's Less dialect; an adapter backend may
     *        override.
     *
     * @return less_js, for the default backend.
     */
    enum DLessDialect less_dialect() const
    {
        return DLessDialect::less_js;
    }

    /**
     * @brief Gives the dialect, as less_dialect() does.
     *
     * @return the dialect.
     */
    enum DLessDialect get_less_dialect() const
    {
        return this->less_dialect();
    }

    /// rule traversal (returns Less facades)

    /**
     * @brief Gives a Less facade over a top-level rule.
     *
     * @param[in] _index  its index.
     * @return the facade; empty where the index is out of range.
     */
    rule_facade less_rule_at(
        std::size_t _index
    ) const
    {
        auto    css_r = this->rule_at(_index);

        return rule_facade(css_r.backend_handle());
    }

    /// Less-specific authoring helpers

    /**
     * @brief Appends a variable declaration, `@name: value;`, to the
     *        stylesheet's root.
     *
     * @param[in] _name   the variable's name.
     * @param[in] _value  its value.
     * @return a facade over it.
     */
    rule_facade add_variable(
        const DLessString& _name,
        const DLessString& _value
    )
    {
        if (!this->backend_stylesheet().root)
        {
            return rule_facade();
        }

        std::unique_ptr<rule_node_type>     n(new rule_node_type);
        n->rule_kind = ::djinterp::css::DCssRuleKind::declaration_block;
        n->property  = ( (!_name.empty()) &&
                         (_name[0] == '@') ) ? _name : DLessString("@") + _name;
        n->value  = _value;
        n->parent = this->backend_stylesheet().root.get();
        rule_node_type* raw = n.get();
        const_cast<typename base_type::stylesheet_type&>(
            this->backend_stylesheet()).root->children.push_back(std::move(n));

        return rule_facade(raw);
    }

    /**
     * @brief Appends a mixin definition.
     *
     * @param[in] _selector    its selector.
     * @param[in] _parameters  its parameter list; empty for none.
     * @param[in] _guard       its guard; empty for none.
     * @return a facade over it.
     */
    rule_facade add_mixin(
        const DLessString& _selector,
        const DLessString& _parameters = DLessString(),
        const DLessString& _guard = DLessString()
    )
    {
        if (!this->backend_stylesheet().root)
        {
            return rule_facade();
        }

        std::unique_ptr<rule_node_type>     n(new rule_node_type);
        n->rule_kind = ::djinterp::css::DCssRuleKind::style_rule;
        n->selector  = _selector;
        if ( (!_parameters.empty()) ||
             (_selector.find('(') == DLessString::npos) )
        {
            // Always emit parens for mixin definitions so the
            // round-trip is unambiguous.
            n->selector += '(';
            n->selector += _parameters;
            n->selector += ')';
        }

        if (!_guard.empty())
        {
            n->selector += " when (";
            n->selector += _guard;
            n->selector += ')';
        }

        n->parent = this->backend_stylesheet().root.get();
        rule_node_type* raw = n.get();
        const_cast<typename base_type::stylesheet_type&>(
            this->backend_stylesheet()).root->children.push_back(std::move(n));

        return rule_facade(raw);
    }

    /**
     * @brief Appends `@import (options) 'url';`.
     *
     * @param[in] _url      the URL.
     * @param[in] _options  lio_* flags: reference, inline, less, css, once,
     *                      multiple, optional.
     * @return a facade over it.
     */
    rule_facade add_import(
        const DLessString& _url,
        unsigned           _options = lio_none
    )
    {
        DLessString     prelude;
        if (_options != lio_none)
        {
            prelude.push_back('(');
            bool first = true;
            const auto append = [&first, &prelude](const char* name)
            {
                if (!first)
                {
                    prelude.push_back(',');
                }

                prelude += name;
                first = false;
            };
            if (_options & lio_reference)
            {
                append("reference");
            }

            if (_options & lio_inline_)
            {
                append("inline");
            }

            if (_options & lio_less)
            {
                append("less");
            }

            if (_options & lio_css)
            {
                append("css");
            }

            if (_options & lio_once)
            {
                append("once");
            }

            if (_options & lio_multiple)
            {
                append("multiple");
            }

            if (_options & lio_optional)
            {
                append("optional");
            }

            prelude.push_back(')');
            prelude.push_back(' ');
        }

        prelude += ::djinterp::internal::css_quoted_helper(_url);
        auto css_r = this->add_at_rule(at_keywords::import_,
                                       prelude);

        return rule_facade(css_r.backend_handle());
    }

    /**
     * @brief Appends `@plugin 'url';`.
     *
     * @param[in] _url  the URL.
     * @return a facade over it.
     */
    rule_facade add_plugin(
        const DLessString& _url
    )
    {
        const DLessString prelude =
            ::djinterp::internal::css_quoted_helper(_url);
        auto css_r = this->add_at_rule(at_keywords::plugin,
                                       prelude);

        return rule_facade(css_r.backend_handle());
    }

    /**
     * @brief Adopts a rule as css::DCssStylesheet::adopt does, giving the
     *        child's Less facade; a CSS rule's handle is taken too.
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
     * @brief Writes the stylesheet as Less.
     *
     * @param[in,out] _out  the stream.
     */
    void render_to_less_source(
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
                ::djinterp::internal::less_emit_rule_helper(
                                          _out,
                                          *doc.root->children[i],
                                          0);
            }
        }

        return;
    }

    /**
     * @brief Writes the stylesheet as Less, to a string.
     *
     * @return the Less.
     */
    DLessString render_to_less_source() const
    {
        std::ostringstream  oss;
        this->render_to_less_source(oss);

        return oss.str();
    }

    /**
     * @brief Writes the Less source unchanged: compiling Less needs the whole
     *        evaluator, variables, mixins, guards, the extend graph, colour and
     *        maths operators, plugins, which an adapter backend bound to
     *        less.js or less-cpp supplies.
     *
     * @param[in,out] _out  the stream.
     */
    void compile_to_css(
        std::ostream& _out
    ) const
    {
        this->render_to_less_source(_out);

        return;
    }
};


//==============================================================================
// 4.  THE DEFAULT BACKEND (DLessDefaultBackend)
//==============================================================================

// DLessDefaultBackend
//   struct: bundled in-memory backend for the Less facades.
// Reuses the CSS default backend's storage types verbatim.
// Exposes the CSS and Less backend tags so the same type
// satisfies both protocols.
struct DLessDefaultBackend
{
    using css_backend_tag  = ::djinterp::css::DCssDefaultBackendTag;
    using less_backend_tag = ::djinterp::less::DLessDefaultBackendTag;

    using rule_type             = ::djinterp::internal::DCssDefaultNode;
    using declaration_type      = ::djinterp::internal::DCssDefaultNode;
    using stylesheet_type       = ::djinterp::internal::DCssDefaultStylesheet;
    using less_rule_type        = ::djinterp::internal::DCssDefaultNode;
    using less_stylesheet_type  = ::djinterp::internal::DCssDefaultStylesheet;

    /**
     * @brief Makes an empty storage stylesheet, as the CSS default backend
     *        does.
     *
     * @return the stylesheet.
     */
    static
    stylesheet_type make_stylesheet()
    {
        return ::djinterp::css::DCssDefaultBackend::make_stylesheet();
    }

    /**
     * @brief Makes an empty storage stylesheet, under the name the Less backend
     *        protocol asks for.
     *
     * @return the stylesheet.
     */
    static
    stylesheet_type make_less_stylesheet()
    {
        return make_stylesheet();
    }
};


//==============================================================================
// 5.  FREE HELPERS / FACTORIES
//==============================================================================

/**
 * @brief Makes an empty Less stylesheet facade for a backend.
 *
 * @tparam Backend  the stylesheet's backend.
 * @return the stylesheet.
 */
template<typename Backend>
inline
DLessStylesheet<Backend>
make_less_stylesheet()
{
    return DLessStylesheet<Backend>();
}

/**
 * @brief Makes a free variable declaration.
 *
 * @note Like every factory below, it gives the rule in a handle, DLessDetached,
 *       which frees it unless a rule or a stylesheet adopts it; get() gives its
 *       facade.
 *
 * @tparam    Backend  the stylesheet's backend.
 * @param[in] _name    the variable's name.
 * @param[in] _value   its value.
 * @return the handle.
 */
template<typename Backend>
inline
DLessDetached<Backend>
make_variable(
    const DLessString& _name,
    const DLessString& _value
)
{
    using node_t = typename Backend::rule_type;
    DLessDetached<Backend> made = DLessDetached<Backend>::make();
    node_t* n = made.backend_handle();
    n->rule_kind = ::djinterp::css::DCssRuleKind::declaration_block;
    n->property  = ( (!_name.empty()) &&
                     (_name[0] == '@') ) ? _name : DLessString("@") + _name;
    n->value = _value;

    return made;
}

/**
 * @brief Makes a free mixin definition.
 *
 * @tparam    Backend      the stylesheet's backend.
 * @param[in] _selector    its selector.
 * @param[in] _parameters  its parameter list; empty for none.
 * @param[in] _guard       its guard; empty for none.
 * @return the handle.
 */
template<typename Backend>
inline
DLessDetached<Backend>
make_mixin(
    const DLessString& _selector,
    const DLessString& _parameters = DLessString(),
    const DLessString& _guard = DLessString()
)
{
    using node_t = typename Backend::rule_type;
    DLessDetached<Backend> made = DLessDetached<Backend>::make();
    node_t* n = made.backend_handle();
    n->rule_kind = ::djinterp::css::DCssRuleKind::style_rule;
    n->selector  = _selector;
    n->selector += '(';
    n->selector += _parameters;
    n->selector += ')';
    if (!_guard.empty())
    {
        n->selector += " when (";
        n->selector += _guard;
        n->selector += ')';
    }

    return made;
}

/**
 * @brief Makes a free mixin call statement.
 *
 * @tparam    Backend     the stylesheet's backend.
 * @param[in] _selector   the mixin's selector.
 * @param[in] _arguments  the arguments; empty for none.
 * @return the handle.
 */
template<typename Backend>
inline
DLessDetached<Backend>
make_mixin_call(
    const DLessString& _selector,
    const DLessString& _arguments = DLessString()
)
{
    using node_t = typename Backend::rule_type;
    DLessDetached<Backend> made = DLessDetached<Backend>::make();
    node_t* n = made.backend_handle();
    n->rule_kind = ::djinterp::css::DCssRuleKind::style_rule;
    n->selector  = _selector;
    n->selector += '(';
    n->selector += _arguments;
    n->selector += ')';

    return made;
}

/**
 * @brief Makes a free @import rule.
 *
 * @tparam    Backend   the stylesheet's backend.
 * @param[in] _url      the URL.
 * @param[in] _options  lio_* flags.
 * @return the handle.
 */
template<typename Backend>
inline
DLessDetached<Backend>
make_import(
    const DLessString& _url,
    unsigned           _options = lio_none
)
{
    using node_t = typename Backend::rule_type;
    DLessDetached<Backend> made = DLessDetached<Backend>::make();
    node_t* n = made.backend_handle();
    n->at_keyword = at_keywords::import_;
    n->rule_kind  = ::djinterp::css::DCssRuleKind::at_rule;
    DLessString&    pre = n->prelude;
    if (_options != lio_none)
    {
        pre.push_back('(');
        bool first = true;
        const auto append = [&first, &pre](const char* name)
        {
            if (!first)
            {
                pre.push_back(',');
            }

            pre += name;
            first = false;
        };
        if (_options & lio_reference)
        {
            append("reference");
        }

        if (_options & lio_inline_)
        {
            append("inline");
        }

        if (_options & lio_less)
        {
            append("less");
        }

        if (_options & lio_css)
        {
            append("css");
        }

        if (_options & lio_once)
        {
            append("once");
        }

        if (_options & lio_multiple)
        {
            append("multiple");
        }

        if (_options & lio_optional)
        {
            append("optional");
        }

        pre.push_back(')');
        pre.push_back(' ');
    }

    pre.push_back('\'');
    pre += _url;
    pre.push_back('\'');

    return made;
}

/**
 * @brief Makes a free @plugin rule.
 *
 * @tparam    Backend  the stylesheet's backend.
 * @param[in] _url     the URL.
 * @return the handle.
 */
template<typename Backend>
inline
DLessDetached<Backend>
make_plugin(
    const DLessString& _url
)
{
    using node_t = typename Backend::rule_type;
    DLessDetached<Backend> made = DLessDetached<Backend>::make();
    node_t* n = made.backend_handle();
    n->at_keyword = at_keywords::plugin;
    n->rule_kind  = ::djinterp::css::DCssRuleKind::at_rule;
    n->prelude    = DLessString("'") + _url + DLessString("'");

    return made;
}

}   // namespace less
NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_TEXT_CSS_LESS_TEMPLATE_HPP
