/*******************************************************************************
* djinterp [text]                                               css_template.hpp
*
* Templated CSS declaration / rule / stylesheet facades and the bundled default
* backend.
*   Mirrors the templating pattern of `xml_template.hpp`, `html_template.hpp`,
* and `markdown_template.hpp` but targets CSS's rule-tree model (stylesheet
* contains rules; style rules carry a selector list and a declaration block;
* at-rules carry an at-keyword, a prelude, and either a declaration block or
* nested rules).
*
*   Storage model. For the default backend, a single underlying storage type
* (`internal::DCssDefaultNode`) carries both rule and declaration state plus
* optional selector / property / value fields. Rules have
* `kind = DCssRuleKind::*` and may hold child nodes; declarations live as child
* nodes whose own kind tags them as declarations. Real backends (libcss,
* katana-parser, stylo) are free to use distinct types - the trait layer detects
* them structurally.
*
*   Facades:
*     - `DCssDeclaration<Backend>` wraps `Backend::declaration_type`
*     - `DCssRule<Backend>`        wraps `Backend::rule_type`
*     - `DCssStylesheet<Backend>`  holds a `Backend::stylesheet_type`
*       by value and exposes the render targets.
*
*   Zero overhead. The declaration/rule facades hold a single pointer to the
* backend node. They do not own the storage and do not add data members beyond
* that pointer.
*
*   Rendering. `DCssStylesheet` exposes:
*     - render_to_css           (formatted output)
*     - render_to_minified_css  (whitespace-stripped output)
*     - render_to_scss          (SCSS-flavoured output with native
*                                nesting via `&` selectors)
*   Nested rules are written nested in all three, as CSS Nesting and SCSS read
* them; the stylesheet's syntax mode doesn't change that, and nothing flattens
* them for a reader without nesting. A comment can't end early: a star and a
* slash in its text are written with a space between them. A keyframe is written
* as its selector and block, and an at-rule with children keeps its block
* whatever its keyword.
*
* HOW TO USE
* ----------
*   Make a stylesheet, add rules and declarations, and render it:
*
*     auto sheet = css::make_stylesheet<css::DCssDefaultBackend>();
*     auto body  = sheet.add_style_rule("body");
*
*     body.add_declaration(css::props::margin, "0");
*     std::string out = sheet.render_to_css();
*
*   The make_* factories (make_media_rule, make_keyframes_rule, ...) return a
* detached rule to build first and adopt later.
*
* OPTIONS
* -------
*   The level and syntax mode, given to make_stylesheet or set later; the
* rendering, by the render_to_* method called.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/text/css/css_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DEFAULT BACKEND STORAGE
    -----------------------
2.  DECLARATIONS (DCssDeclaration<Backend>)
    ---------------------------------------
3.  RULES (DCssRule<Backend>)
    -------------------------
4.  INTERNAL EMISSION HELPERS
    -------------------------
5.  STYLESHEETS (DCssStylesheet<Backend>)
    -------------------------------------
6.  THE DEFAULT BACKEND (DCssDefaultBackend)
    ----------------------------------------
7.  FREE HELPERS / FACTORIES
    ------------------------
*/

#ifndef DJINTERP_TEXT_CSS_TEMPLATE_HPP
#define DJINTERP_TEXT_CSS_TEMPLATE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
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
#include "../../djinterp.hpp"  // framework root
#include "../detached.hpp"     // DDetached, the factories' handle
#include "./css.hpp"           // foundation + folded traits/concepts


NS_DJINTERP

NS_CSS


//==============================================================================
// 1.  DEFAULT BACKEND STORAGE
//==============================================================================

NS_END  // css
NS_INTERNAL

    // DCssDefaultNode
    //   struct: bundled in-memory storage type used by the
    // default backend for stylesheets, rules, and declarations.
    // Carries the rule-kind discriminator plus the union of all
    // fields every standard kind needs. Nodes can hold child
    // nodes (other rules or declarations). A single struct keeps
    // the default backend simple and inspectable.
    struct DCssDefaultNode
    {
        // discriminator
        ::djinterp::css::DCssRuleKind          rule_kind =
            ::djinterp::css::DCssRuleKind::unknown;
        ::djinterp::css::DCssAtRuleKind       at_rule_kind =
            ::djinterp::css::DCssAtRuleKind::unknown;

        // declaration fields (when rule_kind == declaration_block
        // or when node represents a declaration entry)
        std::string                             property;
        std::string                             value;
        ::djinterp::css::DCssImportance         importance =
            ::djinterp::css::DCssImportance::normal;
        ::djinterp::css::DCssOrigin             origin =
            ::djinterp::css::DCssOrigin::author;

        // style-rule fields
        // the joined selector list, and an optional split form
        std::string                             selector;
        std::vector<std::string>                selectors;

        // at-rule fields
        // the keyword without its '@', and the text after it
        std::string                             at_keyword;
        std::string                             prelude;

        // comment field
        std::string                             comment_text;

        // tree
        std::vector<std::unique_ptr<DCssDefaultNode>>       children;
        DCssDefaultNode*                                    parent = D_NULLPTR;
    };

    // DCssDefaultStylesheet
    //   struct: bundled in-memory storage type for stylesheets.
    // Holds the root rule list plus stylesheet-level metadata.
    struct DCssDefaultStylesheet
    {
        ::djinterp::css::DCssLevel              level =
            ::djinterp::css::DCssLevel::css_3;
        ::djinterp::css::DCssSyntaxMode        syntax_mode =
            ::djinterp::css::DCssSyntaxMode::css;
        std::unique_ptr<DCssDefaultNode>       root;
    };

NS_END  // internal
NS_CSS


//==============================================================================
// 2.  DECLARATIONS (DCssDeclaration<Backend>)
//==============================================================================

// DCssDeclaration
//   class: thin facade over a backend declaration storage node.
// Holds only a raw pointer to the node; does not own the
// storage.
template<typename Backend>
class DCssDeclaration
{
public:
    // node_type
    //   type: the backend's declaration storage type.
    using node_type = typename Backend::declaration_type;

    /// constructors

    /**
     * @brief Constructs an empty facade, over no declaration.
     */
    DCssDeclaration()
        : m_node(D_NULLPTR)
    {}

    /**
     * @brief Constructs a facade over a backend declaration, which it does not
     *        own.
     *
     * @param[in] _node  the declaration.
     */
    explicit
    DCssDeclaration(
        node_type* _node
    )
        : m_node(_node)
    {}

    /// identity

    /**
     * @brief Tells whether the facade is over a declaration.
     *
     * @return true if it is.
     */
    bool valid() const
    {
        return (m_node != D_NULLPTR);
    }

    /**
     * @brief Gives the backend declaration.
     *
     * @return the declaration, or null.
     */
    node_type* backend_handle() const
    {
        return m_node;
    }

    /// property

    /**
     * @brief Gives the declaration's property name.
     *
     * @return the name; empty for an empty facade.
     */
    const DCssString& property() const
    {
        return (m_node != D_NULLPTR) ? m_node->property : m_empty();
    }

    /**
     * @brief Gives the property name, as property() does.
     *
     * @return the name.
     */
    const DCssString& get_property() const
    {
        return this->property();
    }

    /**
     * @brief Replaces the property name; does nothing on an empty facade.
     *
     * @param[in] _name  the name.
     */
    void set_property(
        const DCssString& _name
    )
    {
        if (m_node != D_NULLPTR)
        {
            m_node->property = _name;
        }

        return;
    }

    /// value

    /**
     * @brief Gives the declaration's value, as one string: the default backend
     *        does not split it into tokens.
     *
     * @return the value; empty for an empty facade.
     */
    const DCssString& value() const
    {
        return (m_node != D_NULLPTR) ? m_node->value : m_empty();
    }

    /**
     * @brief Gives the value, as value() does.
     *
     * @return the value.
     */
    const DCssString& get_value() const
    {
        return this->value();
    }

    /**
     * @brief Replaces the value; does nothing on an empty facade.
     *
     * @param[in] _value  the value.
     */
    void set_value(
        const DCssString& _value
    )
    {
        if (m_node != D_NULLPTR)
        {
            m_node->value = _value;
        }

        return;
    }

    /// importance / origin

    /**
     * @brief Gives the declaration's importance.
     *
     * @return the importance; normal for an empty facade.
     */
    DCssImportance importance() const
    {
        return (m_node != D_NULLPTR) ? m_node->importance
                                     : DCssImportance::normal;
    }

    /**
     * @brief Tells whether the declaration is !important.
     *
     * @return true if it is.
     */
    bool is_important() const
    {
        return ( this->importance() == DCssImportance::important );
    }

    /**
     * @brief Sets whether the declaration is !important; does nothing on an
     *        empty facade.
     *
     * @param[in] _important  true for !important.
     */
    void set_important(
        bool _important
    )
    {
        if (m_node != D_NULLPTR)
        {
            m_node->importance = _important
                ? DCssImportance::important
                : DCssImportance::normal;
        }

        return;
    }

    /**
     * @brief Gives the declaration's cascade origin.
     *
     * @return the origin; author for an empty facade.
     */
    DCssOrigin origin() const
    {
        return (m_node != D_NULLPTR) ? m_node->origin : DCssOrigin::author;
    }

    /**
     * @brief Tells whether the property is a custom one, beginning "--".
     *
     * @return true if it is.
     */
    bool is_custom_property() const
    {
        return is_custom_property_name(this->property().c_str());
    }

private:
    /**
     * @brief Gives the empty string an empty facade's accessors return.
     *
     * @return the empty string.
     */
    static
    const DCssString& m_empty()
    {
        static const DCssString e;

        return e;
    }

    node_type*  m_node;
};


//==============================================================================
// 3.  RULES (DCssRule<Backend>)
//==============================================================================

// DCssRule
//   class: thin facade over a backend rule storage node.
template<typename Backend>
class DCssRule
{
public:
    using node_type             = typename Backend::rule_type;
    using declaration_node_type = typename Backend::declaration_type;
    using declaration_facade    = DCssDeclaration<Backend>;

    /**
     * @brief Constructs an empty facade, over no rule.
     */
    DCssRule()
        : m_node(D_NULLPTR)
    {}

    /**
     * @brief Constructs a facade over a backend rule, which it does not own.
     *
     * @param[in] _node  the rule.
     */
    explicit
    DCssRule(
        node_type* _node
    )
        : m_node(_node)
    {}

    /// identity

    /**
     * @brief Tells whether the facade is over a rule.
     *
     * @return true if it is.
     */
    bool valid() const
    {
        return (m_node != D_NULLPTR);
    }

    /**
     * @brief Gives the backend rule.
     *
     * @return the rule, or null.
     */
    node_type* backend_handle() const
    {
        return m_node;
    }

    /// kind

    /**
     * @brief Gives the rule's kind.
     *
     * @return the kind; unknown for an empty facade.
     */
    DCssRuleKind rule_kind() const
    {
        return (m_node != D_NULLPTR) ? m_node->rule_kind
                                     : DCssRuleKind::unknown;
    }

    /**
     * @brief Gives the rule's kind, as rule_kind() does.
     *
     * @return the kind.
     */
    DCssRuleKind get_rule_kind() const
    {
        return this->rule_kind();
    }

    /**
     * @brief Gives the at-rule's subkind, which only an at-rule has.
     *
     * @return the subkind; unknown for an empty facade.
     */
    DCssAtRuleKind at_rule_kind() const
    {
        return (m_node != D_NULLPTR) ? m_node->at_rule_kind
                                     : DCssAtRuleKind::unknown;
    }

    /**
     * @brief Gives the at-rule's subkind, as at_rule_kind() does.
     *
     * @return the subkind.
     */
    DCssAtRuleKind get_at_rule_kind() const
    {
        return this->at_rule_kind();
    }

    /**
     * @brief Tells whether the rule is an at-rule.
     *
     * @return true if it is.
     */
    bool is_at_rule() const
    {
        return is_at_rule_kind(this->rule_kind());
    }

    /**
     * @brief Tells whether the rule is a conditional at-rule, such as @media.
     *
     * @return true if it is.
     */
    bool is_conditional() const
    {
        return is_conditional_rule_kind(this->rule_kind());
    }

    /**
     * @brief Tells whether the rule hosts nested rules.
     *
     * @return true if it does.
     */
    bool is_grouping() const
    {
        return is_grouping_rule_kind(this->rule_kind());
    }

    /**
     * @brief Tells whether the rule's body is descriptors, as @font-face's is.
     *
     * @return true if it is.
     */
    bool is_descriptor() const
    {
        return is_descriptor_rule_kind(this->rule_kind());
    }

    /**
     * @brief Tells whether the rule may host nested style rules.
     *
     * @return true if it may.
     */
    bool is_nestable() const
    {
        return is_nestable_rule_kind(this->rule_kind());
    }

    /**
     * @brief Tells whether the rule is @keyframes or a keyframe.
     *
     * @return true if it is.
     */
    bool is_keyframes() const
    {
        return is_keyframes_rule_kind(this->rule_kind());
    }

    /**
     * @brief Tells whether the rule is a style rule.
     *
     * @return true if it is.
     */
    bool is_style_rule() const
    {
        return (this->rule_kind() == DCssRuleKind::style_rule);
    }

    /**
     * @brief Tells whether the rule is a comment.
     *
     * @return true if it is.
     */
    bool is_comment() const
    {
        return (this->rule_kind() == DCssRuleKind::comment);
    }

    /// selector access (style rules)

    /**
     * @brief Gives a style rule's or a keyframe's selector.
     *
     * @return the selector; empty for an empty facade.
     */
    const DCssString& selector() const
    {
        return (m_node != D_NULLPTR) ? m_node->selector : m_empty();
    }

    /**
     * @brief Gives the selector, as selector() does.
     *
     * @return the selector.
     */
    const DCssString& get_selector() const
    {
        return this->selector();
    }

    /**
     * @brief Sets the selector; does nothing on an empty facade.
     *
     * @param[in] _sel  the selector.
     */
    void set_selector(
        const DCssString& _sel
    )
    {
        if (m_node != D_NULLPTR)
        {
            m_node->selector = _sel;
        }

        return;
    }

    /**
     * @brief Gives the selector list, for a backend that keeps one split; the
     *        default backend leaves it empty.
     *
     * @return the list; empty for an empty facade.
     */
    const std::vector<DCssString>& selectors() const
    {
        return (m_node != D_NULLPTR) ? m_node->selectors : m_empty_vec();
    }

    /// at-rule access

    /**
     * @brief Gives an at-rule's keyword, without the '@'.
     *
     * @return the keyword; empty for an empty facade.
     */
    const DCssString& at_keyword() const
    {
        return (m_node != D_NULLPTR) ? m_node->at_keyword : m_empty();
    }

    /**
     * @brief Gives the keyword, as at_keyword() does.
     *
     * @return the keyword.
     */
    const DCssString& get_at_keyword() const
    {
        return this->at_keyword();
    }

    /**
     * @brief Sets an at-rule's keyword; does nothing on an empty facade.
     *
     * @param[in] _kw  the keyword.
     */
    void set_at_keyword(
        const DCssString& _kw
    )
    {
        if (m_node != D_NULLPTR)
        {
            m_node->at_keyword   = _kw;
            m_node->at_rule_kind = at_rule_kind_from_name(_kw.c_str());
        }

        return;
    }

    /**
     * @brief Gives an at-rule's prelude: what stands between its keyword and
     *        its block.
     *
     * @return the prelude; empty for an empty facade.
     */
    const DCssString& prelude() const
    {
        return (m_node != D_NULLPTR) ? m_node->prelude : m_empty();
    }

    /**
     * @brief Gives the prelude, as prelude() does.
     *
     * @return the prelude.
     */
    const DCssString& get_prelude() const
    {
        return this->prelude();
    }

    /**
     * @brief Sets an at-rule's prelude; does nothing on an empty facade.
     *
     * @param[in] _prelude  the prelude.
     */
    void set_prelude(
        const DCssString& _prelude
    )
    {
        if (m_node != D_NULLPTR)
        {
            m_node->prelude = _prelude;
        }

        return;
    }

    /**
     * @brief Gives a comment rule's text, without its delimiters.
     *
     * @return the text; empty for an empty facade.
     */
    const DCssString& comment_text() const
    {
        return (m_node != D_NULLPTR) ? m_node->comment_text : m_empty();
    }

    /**
     * @brief Sets a comment rule's text; a star and a slash in it are written
     *        apart, so it cannot end the comment early.
     *
     * @param[in] _text  the text.
     */
    void set_comment_text(
        const DCssString& _text
    )
    {
        if (m_node != D_NULLPTR)
        {
            m_node->comment_text = _text;
        }

        return;
    }

    /// declaration access

    /**
     * @brief Counts the rule's declarations.
     *
     * @return how many; 0 for an empty facade.
     */
    std::size_t declaration_count() const
    {
        if (m_node == D_NULLPTR)
        {
            return 0;
        }

        std::size_t count = 0;
        for (std::size_t i = 0; i < m_node->children.size(); ++i)
        {
            const node_type*    c = m_node->children[i].get();
            if ( (c != D_NULLPTR) &&
                 (c->rule_kind == DCssRuleKind::declaration_block) )
            {
                ++count;
            }
        }

        return count;
    }

    /**
     * @brief Gives a facade over a declaration, counted among the declarations
     *        alone.
     *
     * @param[in] _index  its index.
     * @return the facade; empty where the index is out of range or the facade
     *         is empty.
     */
    declaration_facade declaration_at(
        std::size_t _index
    ) const
    {
        if (m_node == D_NULLPTR)
        {
            return declaration_facade();
        }

        std::size_t seen = 0;
        for (std::size_t i = 0; i < m_node->children.size(); ++i)
        {
            node_type*  c = m_node->children[i].get();
            if ( (c != D_NULLPTR) &&
                 (c->rule_kind == DCssRuleKind::declaration_block) )
            {
                if (seen == _index)
                {
                    return declaration_facade(c);
                }

                ++seen;
            }
        }

        return declaration_facade();
    }

    /**
     * @brief Finds the first declaration of a property.
     *
     * @param[in] _name  the property's name.
     * @return a facade over it, or an empty one where there is none.
     */
    declaration_facade find_declaration(
        const DCssString& _name
    ) const
    {
        if (m_node == D_NULLPTR)
        {
            return declaration_facade();
        }

        for (std::size_t i = 0; i < m_node->children.size(); ++i)
        {
            node_type*  c = m_node->children[i].get();
            if ( (c != D_NULLPTR)                                   &&
                 (c->rule_kind == DCssRuleKind::declaration_block)  &&
                 (c->property == _name) )
            {
                return declaration_facade(c);
            }
        }

        return declaration_facade();
    }

    /**
     * @brief Appends a declaration to the rule's block.
     *
     * @param[in] _property   its property.
     * @param[in] _value      its value.
     * @param[in] _important  true for !important.
     * @return a facade over it; empty on an empty facade.
     */
    declaration_facade add_declaration(
        const DCssString& _property,
        const DCssString& _value,
        bool              _important = false
    )
    {
        if (m_node == D_NULLPTR)
        {
            return declaration_facade();
        }

        std::unique_ptr<node_type>  d(new node_type);
        d->rule_kind  = DCssRuleKind::declaration_block;
        d->property   = _property;
        d->value      = _value;
        d->importance = _important
            ? DCssImportance::important
            : DCssImportance::normal;
        d->parent     = m_node;
        node_type* raw = d.get();
        m_node->children.push_back(std::move(d));

        return declaration_facade(raw);
    }

    /**
     * @brief Removes the first declaration of a property.
     *
     * @param[in] _name  the property's name.
     * @return true if one was removed.
     */
    bool remove_declaration(
        const DCssString& _name
    )
    {
        if (m_node == D_NULLPTR)
        {
            return false;
        }

        for (auto it = m_node->children.begin();
             it != m_node->children.end();
             ++it)
        {
            node_type*  c = it->get();
            if ( (c != D_NULLPTR)                                   &&
                 (c->rule_kind == DCssRuleKind::declaration_block)  &&
                 (c->property == _name) )
            {
                m_node->children.erase(it);

                return true;
            }
        }

        return false;
    }

    /**
     * @brief Updates the first declaration of a property, or adds one where
     *        there is none.
     *
     * @param[in] _name       the property's name.
     * @param[in] _value      its value.
     * @param[in] _important  true for !important.
     */
    void set_property(
        const DCssString& _name,
        const DCssString& _value,
        bool              _important = false
    )
    {
        declaration_facade  d = this->find_declaration(_name);
        if (d.valid())
        {
            d.set_value(_value);
            d.set_important(_important);

            return;
        }

        this->add_declaration(_name,
                              _value,
                              _important);

        return;
    }

    /// native color / font convenience (via the folded to_css_* bridge)

    /**
     * @brief Sets `color` from any native colour model: rgb, rgba, cmyk, hsl
     *        and the rest.
     *
     * @tparam    Color  the colour model.
     * @param[in] _c     the colour.
     */
    template<typename Color>
    void set_color(
        const Color& _c
    )
    {
        this->set_property(props::color,
                           to_css_color(_c));

        return;
    }

    /**
     * @brief Sets `background-color` from any native colour model.
     *
     * @tparam    Color  the colour model.
     * @param[in] _c     the colour.
     */
    template<typename Color>
    void set_background_color(
        const Color& _c
    )
    {
        this->set_property(props::background_color,
                           to_css_color(_c));

        return;
    }

    /**
     * @brief Sets any colour-valued property, border-color or outline-color
     *        say, from any native colour model.
     *
     * @tparam    Color      the colour model.
     * @param[in] _property  the property.
     * @param[in] _c         the colour.
     */
    template<typename Color>
    void set_color_property(
        const DCssString& _property,
        const Color&      _c
    )
    {
        this->set_property(_property,
                           to_css_color(_c));

        return;
    }

    /**
     * @brief Sets the `font` shorthand from a native font.
     *
     * @tparam    Feat    the font's feature flags.
     * @tparam    ColorT  the font's colour type.
     * @param[in] _f      the font.
     */
    template<unsigned Feat,
             typename ColorT>
    void set_font(
        const ::djinterp::DFont<Feat, ColorT>& _f
    )
    {
        this->set_property(props::font,
                           to_css_font(_f));

        return;
    }

    /**
     * @brief Sets font-family, font-size, font-weight and font-style, as four
     *        declarations, from a native font.
     *
     * @tparam    Feat    the font's feature flags.
     * @tparam    ColorT  the font's colour type.
     * @param[in] _f      the font.
     */
    template<unsigned Feat,
             typename ColorT>
    void set_font_longhand(
        const ::djinterp::DFont<Feat, ColorT>& _f
    )
    {
        this->set_property(props::font_family,
                           to_css_font_family(_f));
        this->set_property(props::font_size,
                           to_css_font_size(_f));
        this->set_property(props::font_weight,
                           to_css_font_weight(_f));
        this->set_property(props::font_style,
                           to_css_font_style(_f));

        return;
    }

    /// nested rules

    /**
     * @brief Counts the rule's nested rules, its children that are not
     *        declarations.
     *
     * @return how many; 0 for an empty facade.
     */
    std::size_t rule_count() const
    {
        if (m_node == D_NULLPTR)
        {
            return 0;
        }

        std::size_t count = 0;
        for (std::size_t i = 0; i < m_node->children.size(); ++i)
        {
            const node_type*    c = m_node->children[i].get();
            if ( (c != D_NULLPTR) &&
                 (c->rule_kind != DCssRuleKind::declaration_block) )
            {
                ++count;
            }
        }

        return count;
    }

    /**
     * @brief Gives a nested rule, counted among the nested rules alone.
     *
     * @param[in] _index  its index.
     * @return the rule; empty where the index is out of range or the facade is
     *         empty.
     */
    DCssRule<Backend> rule_at(
        std::size_t _index
    ) const
    {
        if (m_node == D_NULLPTR)
        {
            return DCssRule<Backend>();
        }

        std::size_t seen = 0;
        for (std::size_t i = 0; i < m_node->children.size(); ++i)
        {
            node_type*  c = m_node->children[i].get();
            if ( (c != D_NULLPTR) &&
                 (c->rule_kind != DCssRuleKind::declaration_block) )
            {
                if (seen == _index)
                {
                    return DCssRule<Backend>(c);
                }

                ++seen;
            }
        }

        return DCssRule<Backend>();
    }

    /**
     * @brief Appends a new nested rule of a kind.
     *
     * @param[in] _kind  the kind.
     * @return a facade over it; empty on an empty facade.
     */
    DCssRule<Backend> add_rule(
        DCssRuleKind _kind = DCssRuleKind::style_rule
    )
    {
        if (m_node == D_NULLPTR)
        {
            return DCssRule<Backend>();
        }

        std::unique_ptr<node_type>  r(new node_type);
        r->rule_kind = _kind;
        r->parent    = m_node;
        node_type* raw = r.get();
        m_node->children.push_back(std::move(r));

        return DCssRule<Backend>(raw);
    }

    /**
     * @brief Appends a keyframe to a @keyframes rule, a vendor's prefixed one
     *        included.
     *
     * @param[in] _selector  its selector: "from", "to", "50%", or several, as
     *                       "0%, 100%".
     * @return its facade, for its declarations.
     */
    DCssRule<Backend> add_keyframe(
        const DCssString& _selector
    )
    {
        DCssRule<Backend> frame = this->add_rule(DCssRuleKind::keyframe_rule);

        frame.set_selector(_selector);

        return frame;
    }

    /**
     * @brief Makes the rule a factory made this rule's last child, a style rule
     *        in @media say, taking it from its handle; a Less or Sass rule's
     *        handle over the same backend is taken too.
     *
     * @note Only a handle is taken, so a rule already in a tree cannot be given
     *       a second parent.
     *
     * @tparam        Other   the handle's facade, one that converts to
     *                        DCssRule.
     * @param[in,out] _child  the handle, left empty on success.
     * @return the child's facade; empty, the handle keeping its rule, where
     *         this rule or the handle is empty, or this rule is the handle's or
     *         lies under it.
     */
    template<typename Other>
    typename std::enable_if<is_detached_convertible<Other,
                                                    DCssRule<Backend>>::value,
                            DCssRule<Backend>>::type adopt(
        DDetached<Other>&& _child
    )
    {
        return DCssRule<Backend>(
            ::djinterp::internal::detached_access::adopt(m_node,
                                                         _child));
    }

private:
    /**
     * @brief Gives the empty string an empty facade's accessors return.
     *
     * @return the empty string.
     */
    static
    const DCssString& m_empty()
    {
        static const DCssString e;

        return e;
    }

    /**
     * @brief Gives the empty list selectors() returns for an empty facade.
     *
     * @return the empty list.
     */
    static
    const std::vector<DCssString>& m_empty_vec()
    {
        static const std::vector<DCssString> e;

        return e;
    }

    node_type*  m_node;
};

// DCssDetached
//   type: the handle CSS's factories return, owning a rule made outside a
// tree until a rule's or a stylesheet's adopt takes it.
template<typename Backend>
using DCssDetached = DDetached<DCssRule<Backend>>;


//==============================================================================
// 4.  INTERNAL EMISSION HELPERS
//==============================================================================

NS_END  // css
NS_INTERNAL

    /**
     * @brief Puts text in single quotes, its quotes and backslashes escaped, as
     *        Less's and Sass's @import, @plugin, @use and @forward take a URL.
     *
     * @param[in] _text  the text.
     * @return the quoted text.
     */
    inline
    std::string
    css_quoted_helper(
        const std::string& _text
    )
    {
        std::string out(1,
                        '\'');

        for (const char c : _text)
        {
            if ( (c == '\'') ||
                 (c == '\\') )
            {
                out.push_back('\\');
            }

            out.push_back(c);
        }

        out.push_back('\'');

        return out;
    }

    /**
     * @brief Reads the string quoted, by ' or ", at a position in text, undoing
     *        its backslash escapes as css_quoted_helper writes them.
     *
     * @param[in] _text  the text.
     * @param[in] _at    the opening quote's position.
     * @return the string; the rest of the text where the quote is not closed.
     */
    inline
    std::string
    css_unquoted_helper(
        const std::string& _text,
        std::size_t        _at
    )
    {
        const char  quote = _text[_at];
        std::string out;

        for (std::size_t i = _at + 1; i < _text.size(); ++i)
        {
            if ( (_text[i] == '\\') &&
                 (i + 1 < _text.size()) )
            {
                out.push_back(_text[++i]);
            }
            else if (_text[i] == quote)
            {
                break;
            }
            else
            {
                out.push_back(_text[i]);
            }
        }

        return out;
    }

    /**
     * @brief Writes an indent once for each level of a depth.
     *
     * @param[in,out] _out     the stream.
     * @param[in]     _depth   the depth.
     * @param[in]     _indent  one level's indent.
     */
    inline
    void
    css_emit_indent_helper(
        std::ostream& _out,
        std::size_t   _depth,
        const char*   _indent
    )
    {
        for (std::size_t i = 0; i < _depth; ++i)
        {
            _out << _indent;
        }

        return;
    }

    /**
     * @brief Writes one declaration as `prop: value;`, with !important where it
     *        is, and no leading whitespace.
     *
     * @param[in,out] _out       the stream.
     * @param[in]     _decl      the declaration.
     * @param[in]     _minified  true to drop the optional spaces.
     */
    inline
    void
    css_emit_declaration_helper(
        std::ostream&          _out,
        const DCssDefaultNode& _decl,
        bool                   _minified
    )
    {
        _out << _decl.property << ':';
        if (!_minified)
        {
            _out << ' ';
        }

        _out << _decl.value;
        if (_decl.importance == ::djinterp::css::DCssImportance::important)
        {
            _out << (_minified ? "!important" : " !important");
        }

        _out << ';';

        return;
    }

    /**
     * @brief Writes a comment, its text kept but for a star followed by a
     *        slash, which would end it early and is written with a space
     *        between.
     *
     * @param[in,out] _out   the stream.
     * @param[in]     _text  the text.
     */
    inline
    void
    css_emit_comment_helper(
        std::ostream&      _out,
        const std::string& _text
    )
    {
        _out << "/*";
        for (std::size_t i = 0; i < _text.size(); ++i)
        {
            _out << _text[i];
            if ( (_text[i] == '*')       &&
                 (i + 1 < _text.size())  &&
                 (_text[i + 1] == '/') )
            {
                _out << ' ';
            }
        }

        _out << "*/";

        return;
    }

    /**
     * @brief Declares the rule emitter ahead of its definition, as rules nest.
     *
     * @param[in,out] _out           the stream.
     * @param[in]     _node          the rule.
     * @param[in]     _minified      true to minify.
     * @param[in]     _depth         its depth.
     * @param[in]     _indent        one level's indent.
     * @param[in]     _newline       the line terminator.
     * @param[in]     _scss_nesting  true to nest as SCSS does.
     */
    void
    css_emit_rule_helper(
        std::ostream&          _out,
        const DCssDefaultNode& _node,
        bool                   _minified,
        std::size_t            _depth,
        const char*            _indent,
        const char*            _newline,
        bool                   _scss_nesting
    );

    /**
     * @brief Writes a rule's `{ ... }` body, its declarations and nested rules;
     *        the caller writes the selector or keyword before it.
     *
     * @param[in,out] _out           the stream.
     * @param[in]     _node          the rule.
     * @param[in]     _minified      true to minify.
     * @param[in]     _depth         its depth.
     * @param[in]     _indent        one level's indent.
     * @param[in]     _newline       the line terminator.
     * @param[in]     _scss_nesting  true to nest as SCSS does.
     */
    inline
    void
    css_emit_rule_body_helper(
        std::ostream&          _out,
        const DCssDefaultNode& _node,
        bool                   _minified,
        std::size_t            _depth,
        const char*            _indent,
        const char*            _newline,
        bool                   _scss_nesting
    )
    {
        using K = ::djinterp::css::DCssRuleKind;

        _out << '{' << (_minified ? "" : _newline);

        for (std::size_t i = 0; i < _node.children.size(); ++i)
        {
            const DCssDefaultNode* c = _node.children[i].get();
            if (c == D_NULLPTR)
            {
                continue;
            }

            if (c->rule_kind != K::declaration_block)
            {
                // a comment, or a nested rule (CSS Nesting, SCSS)
                css_emit_rule_helper(_out,
                                     *c,
                                     _minified,
                                     _depth + 1,
                                     _indent,
                                     _newline,
                                     _scss_nesting);
                continue;
            }

            if (!_minified)
            {
                css_emit_indent_helper(_out,
                                       _depth + 1,
                                       _indent);
            }

            css_emit_declaration_helper(_out,
                                        *c,
                                        _minified);
            if (!_minified)
            {
                _out << _newline;
            }
        }

        if (!_minified)
        {
            css_emit_indent_helper(_out,
                                   _depth,
                                   _indent);
        }

        _out << '}';

        return;
    }

    /**
     * @brief Writes one rule at a depth: a comment, dropped when minified; a
     *        style rule or keyframe as its selector and body; an at-rule as its
     *        keyword and prelude, then its body where its kind holds one or it
     *        has children, an unknown at-rule's block included, or ';' where it
     *        is a statement, as an empty @layer is.
     *
     * @param[in,out] _out           the stream.
     * @param[in]     _node          the rule.
     * @param[in]     _minified      true to minify.
     * @param[in]     _depth         its depth.
     * @param[in]     _indent        one level's indent.
     * @param[in]     _newline       the line terminator.
     * @param[in]     _scss_nesting  true to nest as SCSS does.
     */
    inline
    void
    css_emit_rule_helper(
        std::ostream&          _out,
        const DCssDefaultNode& _node,
        bool                   _minified,
        std::size_t            _depth,
        const char*            _indent,
        const char*            _newline,
        bool                   _scss_nesting
    )
    {
        using K = ::djinterp::css::DCssRuleKind;

        const bool styled = ( (_node.rule_kind == K::style_rule) ||
                              (_node.rule_kind == K::keyframe_rule) );
        const bool at     = ::djinterp::css::is_at_rule_kind(_node.rule_kind);

        if ( (_node.rule_kind == K::comment) &&
             (_minified) )
        {
            return;
        }

        if ( (_node.rule_kind != K::comment)  &&
             (!styled)                        &&
             (!at) )
        {
            // unknown / unsupported - emit nothing
            return;
        }

        if (!_minified)
        {
            css_emit_indent_helper(_out,
                                   _depth,
                                   _indent);
        }

        if (_node.rule_kind == K::comment)
        {
            css_emit_comment_helper(_out,
                                    _node.comment_text);
            _out << _newline;

            return;
        }

        if (styled)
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

        // a block when there is something in it, or the kind is a
        // block's; but @layer with nothing in it is the statement form,
        // which can name several layers, as "@layer a, b;"
        const bool statement = ( (_node.rule_kind == K::layer_rule) &&
                                 (_node.children.empty()) );
        if ( (styled)                   ||
             (!_node.children.empty())  ||
             ( (!statement) &&
               ( (::djinterp::css::is_grouping_rule_kind(_node.rule_kind)) ||
                 (::djinterp::css::is_descriptor_rule_kind(
                      _node.rule_kind)) ) ) )
        {
            if (!_minified)
            {
                _out << ' ';
            }

            css_emit_rule_body_helper(_out,
                                      _node,
                                      _minified,
                                      _depth,
                                      _indent,
                                      _newline,
                                      _scss_nesting);
        }
        else
        {
            _out << ';';
        }

        if (!_minified)
        {
            _out << _newline;
        }

        return;
    }

    /**
     * @brief Writes a whole stylesheet, walking its root's children.
     *
     * @param[in,out] _out           the stream.
     * @param[in]     _root          the root.
     * @param[in]     _minified      true to minify.
     * @param[in]     _indent        one level's indent.
     * @param[in]     _newline       the line terminator.
     * @param[in]     _scss_nesting  true to nest as SCSS does.
     */
    inline
    void
    css_emit_stylesheet_helper(
        std::ostream&          _out,
        const DCssDefaultNode& _root,
        bool                   _minified,
        const char*            _indent,
        const char*            _newline,
        bool                   _scss_nesting
    )
    {
        for (std::size_t i = 0; i < _root.children.size(); ++i)
        {
            const DCssDefaultNode* c = _root.children[i].get();
            if (c == D_NULLPTR)
            {
                continue;
            }

            css_emit_rule_helper(_out,
                                 *c,
                                 _minified,
                                 0,
                                 _indent,
                                 _newline,
                                 _scss_nesting);
        }

        return;
    }

NS_END  // internal
NS_CSS


//==============================================================================
// 5.  STYLESHEETS (DCssStylesheet<Backend>)
//==============================================================================

// DCssStylesheet
//   class: facade over the backend's storage stylesheet type
// plus level / syntax-mode metadata. Owns the storage by value
// and exposes the render targets.
template<typename Backend>
class DCssStylesheet
{
public:
    using backend_type    = Backend;
    using stylesheet_type = typename Backend::stylesheet_type;
    using rule_node_type  = typename Backend::rule_type;
    using rule_facade     = DCssRule<Backend>;

    /// constructors

    /**
     * @brief Constructs an empty stylesheet, through the backend's factory.
     */
    DCssStylesheet()
        : m_sheet(Backend::make_stylesheet())
    {}

    /**
     * @brief Constructs an empty stylesheet for a CSS level.
     *
     * @param[in] _level  the level.
     */
    explicit
    DCssStylesheet(
        DCssLevel _level
    )
        : m_sheet(Backend::make_stylesheet())
    {
        m_sheet.level = _level;
    }

    /**
     * @brief Constructs an empty stylesheet for a CSS level and syntax.
     *
     * @param[in] _level   the level.
     * @param[in] _syntax  the syntax.
     */
    DCssStylesheet(
        DCssLevel      _level,
        DCssSyntaxMode _syntax
    )
        : m_sheet(Backend::make_stylesheet())
    {
        m_sheet.level       = _level;
        m_sheet.syntax_mode = _syntax;
    }

    /**
     * @brief Constructs a stylesheet over a storage stylesheet already built.
     *
     * @param[in] _sheet  the storage stylesheet, taken over.
     */
    explicit
    DCssStylesheet(
        stylesheet_type&& _sheet
    )
        : m_sheet(std::move(_sheet))
    {}

    /// metadata

    /**
     * @brief Gives the stylesheet's CSS level.
     *
     * @return the level.
     */
    DCssLevel level() const
    {
        return m_sheet.level;
    }

    /**
     * @brief Gives the CSS level, as level() does.
     *
     * @return the level.
     */
    DCssLevel get_level() const
    {
        return m_sheet.level;
    }

    /**
     * @brief Sets the stylesheet's CSS level.
     *
     * @param[in] _level  the level.
     */
    void set_level(
        DCssLevel _level
    )
    {
        m_sheet.level = _level;

        return;
    }

    /**
     * @brief Gives the stylesheet's syntax.
     *
     * @return the syntax.
     */
    DCssSyntaxMode syntax_mode() const
    {
        return m_sheet.syntax_mode;
    }

    /**
     * @brief Gives the syntax, as syntax_mode() does.
     *
     * @return the syntax.
     */
    DCssSyntaxMode get_syntax_mode() const
    {
        return m_sheet.syntax_mode;
    }

    /**
     * @brief Sets the stylesheet's syntax.
     *
     * @param[in] _mode  the syntax.
     */
    void set_syntax_mode(
        DCssSyntaxMode _mode
    )
    {
        m_sheet.syntax_mode = _mode;

        return;
    }

    /// root access

    /**
     * @brief Gives a facade over the stylesheet's root.
     *
     * @return the facade.
     */
    rule_facade root_rule() const
    {
        return rule_facade(m_sheet.root.get());
    }

    /**
     * @brief Gives the storage stylesheet, read-only.
     *
     * @return the stylesheet.
     */
    const stylesheet_type& backend_stylesheet() const
    {
        return m_sheet;
    }

    /// rule traversal

    /**
     * @brief Counts the top-level rules.
     *
     * @return how many.
     */
    std::size_t rule_count() const
    {
        if (!m_sheet.root)
        {
            return 0;
        }

        return m_sheet.root->children.size();
    }

    /**
     * @brief Gives a facade over a top-level rule.
     *
     * @param[in] _index  its index.
     * @return the facade; empty where the index is out of range.
     */
    rule_facade rule_at(
        std::size_t _index
    ) const
    {
        if ( (!m_sheet.root) ||
             (_index >= m_sheet.root->children.size()) )
        {
            return rule_facade();
        }

        return rule_facade(m_sheet.root->children[_index].get());
    }

    /**
     * @brief Appends a new style rule.
     *
     * @param[in] _selector  its selector.
     * @return a facade over it.
     */
    rule_facade add_style_rule(
        const DCssString& _selector
    )
    {
        if (!m_sheet.root)
        {
            return rule_facade();
        }

        std::unique_ptr<rule_node_type> r(new rule_node_type);
        r->rule_kind = DCssRuleKind::style_rule;
        r->selector  = _selector;
        r->parent    = m_sheet.root.get();
        rule_node_type* raw = r.get();
        m_sheet.root->children.push_back(std::move(r));

        return rule_facade(raw);
    }

    /**
     * @brief Appends a new at-rule.
     *
     * @param[in] _keyword  its keyword, without the '@'.
     * @param[in] _prelude  its prelude.
     * @return a facade over it.
     */
    rule_facade add_at_rule(
        const DCssString& _keyword,
        const DCssString& _prelude = DCssString()
    )
    {
        if (!m_sheet.root)
        {
            return rule_facade();
        }

        std::unique_ptr<rule_node_type> r(new rule_node_type);
        r->at_rule_kind = at_rule_kind_from_name(_keyword.c_str());
        r->rule_kind    = rule_kind_from_at_rule_kind(r->at_rule_kind);
        r->at_keyword   = _keyword;
        r->prelude      = _prelude;
        r->parent       = m_sheet.root.get();
        rule_node_type* raw = r.get();
        m_sheet.root->children.push_back(std::move(r));

        return rule_facade(raw);
    }

    /**
     * @brief Makes the rule a factory made the stylesheet's last, taking it
     *        from its handle; refused as DCssRule::adopt is.
     *
     * @tparam        Other   the handle's facade, one that converts to the rule
     *                        facade.
     * @param[in,out] _child  the handle, left empty on success.
     * @return the rule's facade, or an empty one where refused.
     */
    template<typename Other>
    typename std::enable_if<is_detached_convertible<Other, rule_facade>::value,
                            rule_facade>::type adopt(
        DDetached<Other>&& _child
    )
    {
        return rule_facade(
            ::djinterp::internal::detached_access::adopt(m_sheet.root.get(),
                                                         _child));
    }

    /// rendering

    /**
     * @brief Writes the stylesheet as formatted CSS.
     *
     * @param[in,out] _out  the stream.
     */
    void render_to_css(
        std::ostream& _out
    ) const
    {
        if (!m_sheet.root)
        {
            return;
        }

        const bool  scss_nesting =
            ( (m_sheet.syntax_mode == DCssSyntaxMode::scss) ||
              (m_sheet.syntax_mode == DCssSyntaxMode::css_nesting) );
        ::djinterp::internal::css_emit_stylesheet_helper(_out,
                                                         *m_sheet.root,
                                                         /*minified*/ false,
                                                         D_CSS_DEFAULT_INDENT,
                                                         D_CSS_DEFAULT_NEWLINE,
                                                         scss_nesting);

        return;
    }

    /**
     * @brief Writes the stylesheet as formatted CSS, to a string.
     *
     * @return the CSS.
     */
    DCssString render_to_css() const
    {
        std::ostringstream  oss;
        this->render_to_css(oss);

        return oss.str();
    }

    /**
     * @brief Writes the stylesheet with its whitespace stripped.
     *
     * @param[in,out] _out  the stream.
     */
    void render_to_minified_css(
        std::ostream& _out
    ) const
    {
        if (!m_sheet.root)
        {
            return;
        }

        const bool  scss_nesting =
            ( (m_sheet.syntax_mode == DCssSyntaxMode::scss) ||
              (m_sheet.syntax_mode == DCssSyntaxMode::css_nesting) );
        ::djinterp::internal::css_emit_stylesheet_helper(_out,
                                                         *m_sheet.root,
                                                         /*minified*/ true,
                                                         "",
                                                         "",
                                                         scss_nesting);

        return;
    }

    /**
     * @brief Writes the stylesheet minified, to a string.
     *
     * @return the CSS.
     */
    DCssString render_to_minified_css() const
    {
        std::ostringstream  oss;
        this->render_to_minified_css(oss);

        return oss.str();
    }

    /**
     * @brief Writes the stylesheet as SCSS: the bundled emitter is
     *        render_to_css's with SCSS nesting on.
     *
     * @note This gives an adapter backend a clear hook to override with SCSS's
     *       whole semantics: variables, mixins, @use, partials.
     *
     * @param[in,out] _out  the stream.
     */
    void render_to_scss(
        std::ostream& _out
    ) const
    {
        if (!m_sheet.root)
        {
            return;
        }

        ::djinterp::internal::css_emit_stylesheet_helper(_out,
                                                         *m_sheet.root,
                                                         /*minified*/ false,
                                                         D_CSS_DEFAULT_INDENT,
                                                         D_CSS_DEFAULT_NEWLINE,
                                                         /*scss_nesting*/ true);

        return;
    }

    /**
     * @brief Writes the stylesheet as SCSS, to a string.
     *
     * @return the SCSS.
     */
    DCssString render_to_scss() const
    {
        std::ostringstream  oss;
        this->render_to_scss(oss);

        return oss.str();
    }

private:
    // m_sheet
    //   field: backend storage stylesheet, held by value.
    stylesheet_type     m_sheet;
};


//==============================================================================
// 6.  THE DEFAULT BACKEND (DCssDefaultBackend)
//==============================================================================

// DCssDefaultBackend
//   struct: bundled in-memory backend for the CSS facades.
// Uses a single underlying storage type for stylesheets,
// rules, and declarations.
struct DCssDefaultBackend
{
    using css_backend_tag = ::djinterp::css::DCssDefaultBackendTag;

    using rule_type        = ::djinterp::internal::DCssDefaultNode;
    using declaration_type = ::djinterp::internal::DCssDefaultNode;
    using stylesheet_type  = ::djinterp::internal::DCssDefaultStylesheet;

    /**
     * @brief Makes an empty storage stylesheet, with a root `stylesheet` node
     *        ready for children.
     *
     * @return the stylesheet.
     */
    static
    stylesheet_type make_stylesheet()
    {
        stylesheet_type     s;
        s.level       = DCssLevel::css_3;
        s.syntax_mode = DCssSyntaxMode::css;
        std::unique_ptr<rule_type>  root(new rule_type);
        root->rule_kind = DCssRuleKind::stylesheet;
        s.root          = std::move(root);

        return s;
    }
};


//==============================================================================
// 7.  FREE HELPERS / FACTORIES
//==============================================================================

/**
 * @brief Makes an empty stylesheet facade for a backend.
 *
 * @tparam    Backend  the stylesheet's backend.
 * @param[in] _level   the CSS level.
 * @param[in] _syntax  the syntax.
 * @return the stylesheet.
 */
template<typename Backend>
inline
DCssStylesheet<Backend>
make_stylesheet(
    DCssLevel      _level = DCssLevel::css_3,
    DCssSyntaxMode _syntax = DCssSyntaxMode::css
)
{
    return DCssStylesheet<Backend>(_level,
                                   _syntax);
}

/**
 * @brief Makes a free style rule.
 *
 * @note Like every factory below, it gives the rule in a handle, DCssDetached,
 *       which frees it unless a rule or a stylesheet adopts it; get() gives its
 *       facade, to build under it first.
 *
 * @tparam    Backend    the stylesheet's backend.
 * @param[in] _selector  its selector.
 * @return the handle.
 */
template<typename Backend>
inline
DCssDetached<Backend>
make_style_rule(
    const DCssString& _selector
)
{
    using node_t = typename Backend::rule_type;
    DCssDetached<Backend> made = DCssDetached<Backend>::make();
    node_t*               n    = made.backend_handle();
    n->rule_kind = DCssRuleKind::style_rule;
    n->selector  = _selector;

    return made;
}

/**
 * @brief Makes a free at-rule.
 *
 * @tparam    Backend   the stylesheet's backend.
 * @param[in] _keyword  its keyword, without the '@'.
 * @param[in] _prelude  its prelude.
 * @return the handle.
 */
template<typename Backend>
inline
DCssDetached<Backend>
make_at_rule(
    const DCssString& _keyword,
    const DCssString& _prelude = DCssString()
)
{
    using node_t = typename Backend::rule_type;
    DCssDetached<Backend> made = DCssDetached<Backend>::make();
    node_t*               n    = made.backend_handle();
    n->at_rule_kind = at_rule_kind_from_name(_keyword.c_str());
    n->rule_kind    = rule_kind_from_at_rule_kind(n->at_rule_kind);
    n->at_keyword   = _keyword;
    n->prelude      = _prelude;

    return made;
}

/**
 * @brief Makes a free @media rule.
 *
 * @tparam    Backend  the stylesheet's backend.
 * @param[in] _query   its media query.
 * @return the handle.
 */
template<typename Backend>
inline
DCssDetached<Backend>
make_media_rule(
    const DCssString& _query
)
{
    return make_at_rule<Backend>(at_rules::media,
                                 _query);
}

/**
 * @brief Makes a free @supports rule.
 *
 * @tparam    Backend     the stylesheet's backend.
 * @param[in] _condition  its condition.
 * @return the handle.
 */
template<typename Backend>
inline
DCssDetached<Backend>
make_supports_rule(
    const DCssString& _condition
)
{
    return make_at_rule<Backend>(at_rules::supports,
                                 _condition);
}

/**
 * @brief Makes a free @keyframes rule.
 *
 * @tparam    Backend  the stylesheet's backend.
 * @param[in] _name    the animation's name.
 * @return the handle.
 */
template<typename Backend>
inline
DCssDetached<Backend>
make_keyframes_rule(
    const DCssString& _name
)
{
    return make_at_rule<Backend>(at_rules::keyframes,
                                 _name);
}

/**
 * @brief Makes a free keyframe, for a @keyframes rule to adopt.
 *
 * @tparam    Backend    the stylesheet's backend.
 * @param[in] _selector  its selector: "from", "to", "50%", or several.
 * @return the handle.
 */
template<typename Backend>
inline
DCssDetached<Backend>
make_keyframe(
    const DCssString& _selector
)
{
    using node_t = typename Backend::rule_type;
    DCssDetached<Backend> made = DCssDetached<Backend>::make();
    node_t*               n    = made.backend_handle();
    n->rule_kind = DCssRuleKind::keyframe_rule;
    n->selector  = _selector;

    return made;
}

/**
 * @brief Makes a free @font-face rule.
 *
 * @tparam Backend  the stylesheet's backend.
 * @return the handle.
 */
template<typename Backend>
inline
DCssDetached<Backend>
make_font_face_rule()
{
    return make_at_rule<Backend>(at_rules::font_face);
}

/**
 * @brief Makes a free @import rule, its prelude as given: `url(...)` or a
 *        quoted string is the caller's to write.
 *
 * @tparam    Backend  the stylesheet's backend.
 * @param[in] _url     the prelude.
 * @return the handle.
 */
template<typename Backend>
inline
DCssDetached<Backend>
make_import_rule(
    const DCssString& _url
)
{
    return make_at_rule<Backend>(at_rules::import_,
                                 _url);
}

/**
 * @brief Makes a free @charset rule, its encoding's name in double quotes.
 *
 * @tparam    Backend    the stylesheet's backend.
 * @param[in] _encoding  the encoding's name.
 * @return the handle.
 */
template<typename Backend>
inline
DCssDetached<Backend>
make_charset_rule(
    const DCssString& _encoding
)
{
    DCssString    quoted;
    quoted.reserve(_encoding.size() + 2);
    quoted.push_back('"');
    quoted.append(_encoding);
    quoted.push_back('"');

    return make_at_rule<Backend>(at_rules::charset,
                                 quoted);
}

/**
 * @brief Makes a free comment rule.
 *
 * @tparam    Backend  the stylesheet's backend.
 * @param[in] _text    its text.
 * @return the handle.
 */
template<typename Backend>
inline
DCssDetached<Backend>
make_comment(
    const DCssString& _text
)
{
    using node_t = typename Backend::rule_type;
    DCssDetached<Backend> made = DCssDetached<Backend>::make();
    node_t*               n    = made.backend_handle();
    n->rule_kind    = DCssRuleKind::comment;
    n->comment_text = _text;

    return made;
}

NS_END  // css
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_CSS_TEMPLATE_HPP
