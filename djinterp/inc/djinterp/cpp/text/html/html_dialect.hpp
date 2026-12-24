/*******************************************************************************
* djinterp [text]                                               html_dialect.hpp
*
* Compile-time policy template that captures an HTML / XHTML dialect via a
* single enum-parameterized template.
*   Properties of the dialect (whether to self-close void elements, whether to
* allow HTML5-only kinds, what DOCTYPE to emit, etc.) are exposed as
* `static D_CONSTEXPR_VAR` constants and `static D_CONSTEXPR` functions whose
* values fold at compile time when the template is instantiated - zero runtime
* cost.
*
*   The enum used for the template parameter is the existing `DHtmlVersion` enum
* from `html.hpp`; that enum already enumerates every HTML / XHTML profile, so
* introducing a parallel `html_dialect_flag` taxonomy would be redundant. The
* same enum value drives both the runtime version field on `DHtmlDocument` and
* the static dialect template parameter.
*
*   For XHTML variants. The dialect exposes an `underlying_xml_dialect_t` type
* alias pointing at an `DXmlDialect<Flag>` instantiation - specifically
* `DXmlDialect<DXmlDialectFlag::xhtml_compatible>` - so XHTML emission can defer
* to the XML dialect for namespace handling, declaration emission, and
* canonicalization rules. For pure HTML variants the alias points at
* `DXmlDialectFlag::unspecified` and is not meaningful.
*
*   Zero overhead. When the template is instantiated for a fixed flag, every
* property collapses to a constant the optimiser inlines.
*
*   Extensibility. Third parties wanting a custom dialect can either use
* `DHtmlVersion::custom` (and intercept it in the helpers), or define their own
* struct exposing the same static constant members and pass it wherever an
* `DHtmlDialect<Flag>` would be accepted. The trait `is_html_dialect<Type>`
* recognizes both forms.
*
* HOW TO USE
* ----------
*   Name a dialect by its version and read its properties as constants:
*
*     using H5 = DHtmlDialect<DHtmlVersion::html5>;
*
*     static_assert(!H5::self_close_void_elements, "");
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A dialect is a template
* argument, fixed at compile time; the document's own version is its run-time
* counterpart.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++14 <--> C++26
* path:      /inc/djinterp/cpp/text/html/html_dialect.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL CLASSIFICATION HELPERS
    -------------------------------
2.  INTERNAL VALIDATION HELPERS
    ---------------------------
3.  THE DIALECT (DHtmlDialect<Flag>)
    --------------------------------
4.  CONVENIENCE ALIASES
    -------------------
5.  DIALECT DETECTION TRAITS
    ------------------------
*/

#ifndef DJINTERP_TEXT_HTML_DIALECT_HPP
#define DJINTERP_TEXT_HTML_DIALECT_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <type_traits>  // std::enable_if, std::is_same, std::is_same
// djinterp
#include "../../djinterp.hpp"      // framework root
#include "./html.hpp"              // DHtmlVersion, is_xhtml_version,
                                   // html_doctype_string
#include "../xml/xml_dialect.hpp"  // DXmlDialect, DXmlDialectFlag


NS_DJINTERP

NS_HTML


//==============================================================================
// 1.  INTERNAL CLASSIFICATION HELPERS
//==============================================================================

NS_END  // html
NS_INTERNAL

    /**
     * @brief Tells whether a version is HTML5 or XHTML5, which share one set of
     *        elements and attributes and differ only in emission.
     *
     * @param[in] _flag  the version.
     * @return true if it is.
     */
    D_CONSTEXPR_INLINE
    bool
    is_html5_family_helper(
        ::djinterp::html::DHtmlVersion _flag
    )
    {
        return ( (_flag == ::djinterp::html::DHtmlVersion::html5) ||
                 (_flag == ::djinterp::html::DHtmlVersion::xhtml5) );
    }

    /**
     * @brief Tells whether a version is one of the HTML4 or XHTML1 variants.
     *
     * @param[in] _flag  the version.
     * @return true if it is.
     */
    D_CONSTEXPR_INLINE
    bool
    is_html4_family_helper(
        ::djinterp::html::DHtmlVersion _flag
    )
    {
        return ( (_flag == ::djinterp::html::DHtmlVersion::html4_strict)    ||
                 (_flag ==
                  ::djinterp::html::DHtmlVersion::html4_transitional)       ||
                 (_flag == ::djinterp::html::DHtmlVersion::html4_frameset)  ||
                 (_flag == ::djinterp::html::DHtmlVersion::xhtml1_strict)   ||
                 (_flag ==
                  ::djinterp::html::DHtmlVersion::xhtml1_transitional)      ||
                 (_flag == ::djinterp::html::DHtmlVersion::xhtml1_frameset) );
    }

    /**
     * @brief Tells whether a version is a frameset variant, whose <frameset>
     *        takes <body>'s place.
     *
     * @note The element kinds do not model <frameset> yet; the flag lets
     *       dialect-aware code gate frames in adapter layers.
     *
     * @param[in] _flag  the version.
     * @return true if it is.
     */
    D_CONSTEXPR_INLINE
    bool
    is_html_frameset_family_helper(
        ::djinterp::html::DHtmlVersion _flag
    )
    {
        return ( (_flag == ::djinterp::html::DHtmlVersion::html4_frameset) ||
                 (_flag == ::djinterp::html::DHtmlVersion::xhtml1_frameset) );
    }

    /**
     * @brief Tells whether a version is a strict variant, which forbids the
     *        legacy presentational elements, <font>, <center> and the like.
     *
     * @note The element kinds do not model those elements; the predicate serves
     *       adapter layers that do.
     *
     * @param[in] _flag  the version.
     * @return true if it is.
     */
    D_CONSTEXPR_INLINE
    bool
    is_html_strict_family_helper(
        ::djinterp::html::DHtmlVersion _flag
    )
    {
        return ( (_flag == ::djinterp::html::DHtmlVersion::html4_strict)   ||
                 (_flag == ::djinterp::html::DHtmlVersion::xhtml1_strict)  ||
                 (_flag == ::djinterp::html::DHtmlVersion::html5)          ||
                 (_flag == ::djinterp::html::DHtmlVersion::xhtml5) );
    }

NS_END  // internal
NS_HTML


//==============================================================================
// 2.  INTERNAL VALIDATION HELPERS
//==============================================================================

NS_END  // html
NS_INTERNAL

    /**
     * @brief Tells whether a kind came with HTML5, and so is absent from the
     *        HTML4 and XHTML1 dialects; keeping modern kinds apart keeps the
     *        validity table small.
     *
     * @param[in] _kind  the kind.
     * @return true if it did.
     */
    D_CONSTEXPR_INLINE
    bool
    is_html5_only_element_kind_helper(
        ::djinterp::html::DHtmlElementKind _kind
    )
    {
        using K = ::djinterp::html::DHtmlElementKind;

        // sectioning (added HTML5)
        return ( (_kind == K::header)      ||
                 (_kind == K::nav)         ||
                 (_kind == K::main_)       ||
                 (_kind == K::section)     ||
                 (_kind == K::article)     ||
                 (_kind == K::aside)       ||
                 (_kind == K::footer)      ||
                 // grouping (added HTML5)
                 (_kind == K::hgroup)      ||
                 (_kind == K::figure)      ||
                 (_kind == K::figcaption)  ||
                 // text-level (added HTML5)
                 (_kind == K::data_)       ||
                 (_kind == K::time_)       ||
                 (_kind == K::mark)        ||
                 (_kind == K::bdi)         ||
                 (_kind == K::ruby)        ||
                 (_kind == K::rt)          ||
                 (_kind == K::rp)          ||
                 (_kind == K::wbr)         ||
                 // embedded (added HTML5)
                 (_kind == K::video)       ||
                 (_kind == K::audio)       ||
                 (_kind == K::source)      ||
                 (_kind == K::track)       ||
                 (_kind == K::canvas)      ||
                 (_kind == K::picture)     ||
                 (_kind == K::svg)         ||
                 (_kind == K::math)        ||
                 (_kind == K::embed)       ||
                 // forms (added HTML5)
                 (_kind == K::datalist)    ||
                 (_kind == K::output)      ||
                 (_kind == K::progress)    ||
                 (_kind == K::meter)       ||
                 // interactive (added HTML5)
                 (_kind == K::details)     ||
                 (_kind == K::summary)     ||
                 (_kind == K::dialog)      ||
                 // scripting (added HTML5)
                 (_kind == K::template_)   ||
                 (_kind == K::slot) );
    }

    /**
     * @brief Tells whether a dialect permits an element kind: the master table
     *        the dialect's is_valid_element_kind delegates to.
     *
     * @note custom and unspecified accept every kind, the caller having opted
     *       out of static checks; the HTML5 family accepts every kind modelled;
     *       the HTML4 family rejects the HTML5-only kinds.
     *
     * @param[in] _flag  the dialect.
     * @param[in] _kind  the kind.
     * @return false for unknown, always.
     */
    D_CONSTEXPR_CPP14_INLINE
    bool
    html_dialect_is_valid_element_kind_helper(
        ::djinterp::html::DHtmlVersion     _flag,
        ::djinterp::html::DHtmlElementKind _kind
    )
    {
        using K = ::djinterp::html::DHtmlElementKind;

        // unknown is never valid
        if (_kind == K::unknown)
        {
            return false;
        }

        // custom / unspecified flags accept everything (the
        // caller has opted out of static validation)
        if ( (_flag == ::djinterp::html::DHtmlVersion::custom) ||
             (_flag == ::djinterp::html::DHtmlVersion::unspecified) )
        {
            return true;
        }

        // HTML5 / XHTML5 accept everything in our enum (we don't
        // model the deprecated HTML4-only kinds)
        if (is_html5_family_helper(_flag))
        {
            return true;
        }

        // HTML4 / XHTML1 reject the HTML5-only additions
        if (is_html4_family_helper(_flag))
        {
            if (is_html5_only_element_kind_helper(_kind))
            {
                return false;
            }

            // the frameset variants additionally restrict <body>,
            // but since our enum does not model <frameset> /
            // <frame> / <noframes>, there is nothing useful to
            // reject beyond the HTML5-only kinds.
            return true;
        }

        // unreachable in practice
        return false;
    }

    /**
     * @brief Tells whether a kind is a void element that a dialect permits.
     *
     * @note The void set is much the same across HTML4 and 5, <br>, <hr>,
     *       <img>, <input>, <meta>, <link>, <area>, <base> and <param>; HTML5
     *       added <source>, <track>, <wbr>, <embed> and <keygen>.
     *
     * @param[in] _flag  the dialect.
     * @param[in] _kind  the kind.
     * @return true if it is both.
     */
    D_CONSTEXPR_INLINE
    bool
    html_dialect_is_void_element_in_helper(
        ::djinterp::html::DHtmlVersion     _flag,
        ::djinterp::html::DHtmlElementKind _kind
    )
    {
        return ( (::djinterp::html::is_void_element_kind(_kind)) &&
                 (html_dialect_is_valid_element_kind_helper(_flag,
                                                            _kind)) );
    }

NS_END  // internal
NS_HTML


//==============================================================================
// 3.  THE DIALECT (DHtmlDialect<Flag>)
//==============================================================================

// DHtmlDialect
//   struct: compile-time policy capturing the rules of an HTML /
// XHTML dialect. Every property is `static D_CONSTEXPR_VAR`;
// instantiating this template for a specific flag produces a
// type whose properties fold to constants at compile time.
// Use the convenience aliases below for the common dialects.
template<DHtmlVersion    Flag>
struct DHtmlDialect
{
    /// identity

    // flag
    //   constant: the dialect flag this instantiation represents.
    static D_CONSTEXPR_VAR DHtmlVersion flag = Flag;

    // is_xhtml
    //   constant: true if this is an XHTML variant (xhtml1_*,
    // xhtml5).
    static D_CONSTEXPR_VAR bool is_xhtml = is_xhtml_version(Flag);

    // is_html5_family
    //   constant: true for html5 and xhtml5.
    static D_CONSTEXPR_VAR bool is_html5_family =
        ::djinterp::internal::is_html5_family_helper(Flag);

    // is_html4_family
    //   constant: true for any of the HTML4 / XHTML1 variants.
    static D_CONSTEXPR_VAR bool is_html4_family =
        ::djinterp::internal::is_html4_family_helper(Flag);

    // is_strict
    //   constant: true for the strict variants of HTML4 / XHTML1
    // and for HTML5 / XHTML5 (which have no transitional form).
    static D_CONSTEXPR_VAR bool is_strict =
        ::djinterp::internal::is_html_strict_family_helper(Flag);

    // is_frameset
    //   constant: true for the frameset variants of HTML4 / XHTML1.
    static D_CONSTEXPR_VAR bool is_frameset =
        ::djinterp::internal::is_html_frameset_family_helper(Flag);

    /// XML coupling (for XHTML variants)

    // underlying_xml_dialect_t
    //   type: the XML dialect that XHTML variants of this flag
    // serialize through. For pure HTML variants this points at
    // `DXmlDialect<DXmlDialectFlag::unspecified>` and is not
    // meaningful - callers should gate use on `is_xhtml`.
    using underlying_xml_dialect_t = DXmlDialect<
        is_xhtml_version(Flag)
            ? DXmlDialectFlag::xhtml_compatible
            : DXmlDialectFlag::unspecified
    >;

    /// emission rules

    // self_close_void_elements
    //   constant: whether void elements are emitted as `<br/>`
    // (XHTML) or `<br>` (HTML).
    static D_CONSTEXPR_VAR bool self_close_void_elements =
        is_xhtml_version(Flag);

    // require_lowercase_tags
    //   constant: whether tag names must be emitted in lowercase.
    // XHTML requires this; HTML is case-insensitive but lowercase
    // is the convention.
    static D_CONSTEXPR_VAR bool require_lowercase_tags = is_xhtml_version(Flag);

    // require_quoted_attrs
    //   constant: whether attribute values must be quoted. XHTML
    // requires this; HTML allows unquoted values for many
    // attributes but quoting is always safe.
    static D_CONSTEXPR_VAR bool require_quoted_attrs = is_xhtml_version(Flag);

    // attr_quote_char
    //   constant: the quote character used for attribute values.
    static D_CONSTEXPR_VAR char attr_quote_char = '"';

    // allow_unclosed_optional
    //   constant: whether end tags may be omitted for elements
    // where the spec allows it (`<li>`, `<p>`, `<tr>`, etc.).
    // HTML allows this; XHTML does not.
    static D_CONSTEXPR_VAR bool allow_unclosed_optional = (
        ! is_xhtml_version(Flag)
    );

    // allow_boolean_attribute_shorthand
    //   constant: whether boolean attributes may be emitted as
    // `<input disabled>` (HTML) vs `<input disabled="disabled" />`
    // (XHTML).
    static D_CONSTEXPR_VAR bool allow_boolean_attribute_shorthand = (
        ! is_xhtml_version(Flag)
    );

    // emit_xml_declaration
    //   constant: whether to emit the `<?xml ... ?>` processing
    // instruction at the top of the document. Required by XHTML1
    // when not served as text/html; XHTML5 (polyglot) typically
    // omits it.
    static D_CONSTEXPR_VAR bool emit_xml_declaration =
        ( (Flag == DHtmlVersion::xhtml1_strict)        ||
          (Flag == DHtmlVersion::xhtml1_transitional)  ||
          (Flag == DHtmlVersion::xhtml1_frameset) );

    /// feature gating

    // html5_features_allowed
    //   constant: whether HTML5-only kinds (article, section,
    // video, etc.) are valid in this dialect.
    static D_CONSTEXPR_VAR bool html5_features_allowed = is_html5_family;

    // frameset_features_allowed
    //   constant: whether frameset elements (`<frameset>`,
    // `<frame>`, `<noframes>`) are valid in this dialect.
    // Modelled here for adapter layers that extend the kind
    // enum to cover them.
    static D_CONSTEXPR_VAR bool frameset_features_allowed = is_frameset;

    // legacy_presentational_allowed
    //   constant: whether the legacy presentational elements
    // (`<font>`, `<center>`, `<s>`, `<strike>`, `<u>`,
    // `<basefont>`) are valid. Permitted in transitional /
    // frameset variants of HTML4 and XHTML1; forbidden
    // elsewhere. Modelled here for adapter layers that extend
    // the kind enum to cover them.
    static D_CONSTEXPR_VAR bool legacy_presentational_allowed =
        ( (Flag == DHtmlVersion::html4_transitional)   ||
          (Flag == DHtmlVersion::html4_frameset)       ||
          (Flag == DHtmlVersion::xhtml1_transitional)  ||
          (Flag == DHtmlVersion::xhtml1_frameset) );

    /// doctype

    /**
     * @brief Gives this dialect's DOCTYPE declaration, through
     *        html_doctype_string.
     *
     * @return the declaration.
     */
    static D_CONSTEXPR
    const char* doctype_string()
    {
        return html_doctype_string(Flag);
    }

    /// validation predicates (delegate to internal helpers for
    /// the larger tables)

    /**
     * @brief Tells whether this dialect permits an element kind.
     *
     * @param[in] _kind  the kind.
     * @return true if it does.
     */
    static D_CONSTEXPR
    bool is_valid_element_kind(
        DHtmlElementKind _kind
    )
    {
        return ::djinterp::internal::
            html_dialect_is_valid_element_kind_helper(Flag,
                                                      _kind);
    }

    /**
     * @brief Tells whether a kind is a void element that this dialect permits.
     *
     * @param[in] _kind  the kind.
     * @return true if it is both.
     */
    static D_CONSTEXPR
    bool is_void_element(
        DHtmlElementKind _kind
    )
    {
        return ::djinterp::internal::
            html_dialect_is_void_element_in_helper(Flag,
                                                   _kind);
    }
};


//==============================================================================
// 4.  CONVENIENCE ALIASES
//==============================================================================

// canonical names for the standard dialects.
using DHtmlDialectHtml5 =
    DHtmlDialect<DHtmlVersion::html5>;
using DHtmlDialectHtml4Strict =
    DHtmlDialect<DHtmlVersion::html4_strict>;
using DHtmlDialectHtml4Transitional =
    DHtmlDialect<DHtmlVersion::html4_transitional>;
using DHtmlDialectHtml4Frameset =
    DHtmlDialect<DHtmlVersion::html4_frameset>;
using DHtmlDialectXhtml1Strict =
    DHtmlDialect<DHtmlVersion::xhtml1_strict>;
using DHtmlDialectXhtml1Transitional =
    DHtmlDialect<DHtmlVersion::xhtml1_transitional>;
using DHtmlDialectXhtml1Frameset =
    DHtmlDialect<DHtmlVersion::xhtml1_frameset>;
using DHtmlDialectXhtml5 =
    DHtmlDialect<DHtmlVersion::xhtml5>;


//==============================================================================
// 5.  DIALECT DETECTION TRAITS
//==============================================================================

NS_END  // html
NS_INTERNAL

    // has_html_dialect_flag_helper
    //   trait: SFINAE detector for `Type::flag` of type
    // `DHtmlVersion`. Primary template (failure case).
    template<typename Type,
             typename = void>
    struct has_html_dialect_flag_helper
    {
        static D_CONSTEXPR_VAR bool value = false;
    };

    // has_html_dialect_flag_helper (specialization)
    //   trait: success case when `Type::flag` exists and is of
    // type `DHtmlVersion`.
    template<typename Type>
    struct has_html_dialect_flag_helper<
        Type,
        typename std::enable_if<
            std::is_same<
                clean_t<decltype(Type::flag)>,
                ::djinterp::html::DHtmlVersion
            >::value
        >::type
    >
    {
        static D_CONSTEXPR_VAR bool value = true;
    };

NS_END  // internal
NS_HTML

// is_html_dialect
//   trait: true if `Type` exposes the HTML dialect surface -
// specifically a `flag` member of type `DHtmlVersion`. Detects
// both `DHtmlDialect<Flag>` instantiations and third-party
// policy structs that follow the same convention.
template<typename    Type>
struct is_html_dialect
{
    static D_CONSTEXPR_VAR bool value =
        ::djinterp::internal::has_html_dialect_flag_helper<
                clean_t<Type>
        >::value;
};

// is_html_dialect_v
//   constant: convenience accessor for is_html_dialect<Type>::value.
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    static D_CONSTEXPR_VAR bool is_html_dialect_v =
        is_html_dialect<Type>::value;
#endif

NS_END  // html
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_HTML_DIALECT_HPP
