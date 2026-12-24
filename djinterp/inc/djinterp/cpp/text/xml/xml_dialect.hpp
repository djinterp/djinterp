/*******************************************************************************
* djinterp [text]                                                xml_dialect.hpp
*
* Compile-time policy template that captures an XML dialect / profile via a
* single enum-parameterized template.
*   Properties of the dialect (whether to emit the XML declaration, whether to
* sort attributes for canonicalization, whether to allow XML 1.1 character set,
* etc.) are exposed as `static D_CONSTEXPR_VAR` constants and
* `static D_CONSTEXPR` functions whose values fold at compile time when the
* template is instantiated - zero runtime cost.
*
*   The enum `DXmlDialectFlag` is the canonical, greppable list of every
* recognized XML profile. The template `DXmlDialect<Flag>` derives every
* behavioural property from that single parameter via internal switch
* expressions (for the small properties) and delegations to free helpers in
* `internal::` (for the larger validation tables).
*
*   Zero overhead. When the template is instantiated for a fixed flag, every
* property collapses to a constant the optimiser inlines. No vtable, no member,
* no runtime dispatch.
*
*   Extensibility. Third parties wanting a custom dialect can either use the
* `DXmlDialectFlag::custom` flag (and intercept it in the helpers), or define
* their own struct exposing the same static constant members and pass it
* wherever an `DXmlDialect<Flag>` would be accepted. The trait
* `is_xml_dialect<Type>` recognizes both forms.
*
* HOW TO USE
* ----------
*   Name a dialect by its flag, or by an alias (DXmlDialect1_0,
* DXmlDialectCanonical1_0, ...), and read its properties as constants.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A dialect is a template
* argument, fixed at compile time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++14 <--> C++26
* path:      /inc/djinterp/cpp/text/xml/xml_dialect.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  XML DIALECT FLAG
    ----------------
2.  INTERNAL CLASSIFICATION HELPERS
    -------------------------------
3.  INTERNAL VALIDATION HELPERS
    ---------------------------
4.  THE DIALECT (DXmlDialect<Flag>)
    -------------------------------
5.  CONVENIENCE ALIASES
    -------------------
6.  DIALECT DETECTION TRAITS
    ------------------------
*/

#ifndef DJINTERP_TEXT_XML_DIALECT_HPP
#define DJINTERP_TEXT_XML_DIALECT_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::enable_if, std::is_same, std::is_same
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "./xml.hpp"           // DXmlEncoding
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


NS_DJINTERP


//==============================================================================
// 1.  XML DIALECT FLAG
//==============================================================================

// DXmlDialectFlag
//   enum: enumerates every recognized XML profile / dialect.
// Backed by `re_std::uint8_t`. Adding a new dialect means appending
// a value here and updating the small set of internal helpers
// below; no new specialization or source file is needed.
enum class DXmlDialectFlag : re_std::uint8_t
{
    xml_1_0,                    // standard XML 1.0
    xml_1_1,                    // XML 1.1 (relaxed character rules)
    canonical_1_0,              // C14N 1.0
    canonical_1_1,              // C14N 1.1
    canonical_exclusive_1_0,    // exclusive C14N 1.0
    soap_envelope,              // SOAP 1.2 envelope variant
    xhtml_compatible,           // XML output also valid as XHTML
    svg,                        // SVG 1.1 / 2 markup variant
    xslt,                       // XSLT stylesheet variant
    custom,                     // user-defined; helpers fall through
    unspecified                 // unknown; runtime-only
};


//==============================================================================
// 2.  INTERNAL CLASSIFICATION HELPERS
//==============================================================================

NS_INTERNAL

    /**
     * @brief Tells whether a dialect is one of the canonical-XML profiles: C14N
     *        1.0, 1.1, or exclusive 1.0.
     *
     * @note Several dialect properties, sorting attributes, normalising
     *       whitespace, leaving out the declaration, turn on this; one place
     *       keeps them from drifting apart.
     *
     * @param[in] _flag  the dialect.
     * @return true if it is.
     */
    D_CONSTEXPR_INLINE
    bool
    is_canonical_xml_dialect_helper(
        DXmlDialectFlag _flag
    )
    {
        return ( (_flag == DXmlDialectFlag::canonical_1_0)  ||
                 (_flag == DXmlDialectFlag::canonical_1_1)  ||
                 (_flag == DXmlDialectFlag::canonical_exclusive_1_0) );
    }

    /**
     * @brief Gives the version a dialect writes in its declaration, `<?xml
     *        version="X.Y" ?>`.
     *
     * @param[in] _flag  the dialect.
     * @return "1.1" for XML 1.1; "1.0" otherwise.
     */
    D_CONSTEXPR_INLINE
    const char*
    xml_dialect_default_xml_version_helper(
        DXmlDialectFlag _flag
    )
    {
        return (_flag == DXmlDialectFlag::xml_1_1)
                ? "1.1"
             :    "1.0";
    }

    /**
     * @brief Gives a dialect's default encoding: UTF-8, which C14N requires and
     *        every other dialect defaults to, open to change at run time.
     *
     * @param[in] _flag  the dialect, unused.
     * @return UTF-8.
     */
    D_CONSTEXPR_CPP14_INLINE
    DXmlEncoding
    xml_dialect_default_encoding_helper(
        DXmlDialectFlag _flag
    )
    {
        (void)_flag;

        return DXmlEncoding::utf_8;
    }

    /**
     * @brief Gives the namespace URI of a dialect that has a fixed one: SVG,
     *        XSLT, XHTML or the SOAP envelope.
     *
     * @param[in] _flag  the dialect.
     * @return the URI, or "" for a dialect with no fixed namespace.
     */
    D_CONSTEXPR_INLINE
    const char*
    xml_dialect_default_namespace_uri_helper(
        DXmlDialectFlag _flag
    )
    {
        return (_flag == DXmlDialectFlag::svg)
                ? "http://www.w3.org/2000/svg"
             : (_flag == DXmlDialectFlag::xslt)
                ? "http://www.w3.org/1999/XSL/Transform"
             : (_flag == DXmlDialectFlag::xhtml_compatible)
                ? "http://www.w3.org/1999/xhtml"
             : (_flag == DXmlDialectFlag::soap_envelope)
                ? "http://www.w3.org/2003/05/soap-envelope"
             :    "";
    }

NS_END  // internal


//==============================================================================
// 3.  INTERNAL VALIDATION HELPERS
//==============================================================================

NS_INTERNAL

    /**
     * @brief Tells whether a character may start a name: the ASCII subset of
     *        XML 1.0's NameStartChar, a letter or '_'.
     *
     * @param[in] _c  the character.
     * @return true if it may.
     */
    D_CONSTEXPR_INLINE
    bool
    xml_dialect_is_name_start_char_helper(
        char _c
    )
    {
        return ( ( (_c >= 'A') &&
                   (_c <= 'Z') )  ||
                 ( (_c >= 'a') &&
                   (_c <= 'z') )  ||
                 (_c == '_') );
    }

    /**
     * @brief Tells whether a character may continue a name: the ASCII subset of
     *        XML 1.0's NameChar, a start character, a digit, '-', '.' or ':'.
     *
     * @param[in] _c  the character.
     * @return true if it may.
     */
    D_CONSTEXPR_INLINE
    bool
    xml_dialect_is_name_char_helper(
        char _c
    )
    {
        return ( (xml_dialect_is_name_start_char_helper(_c))  ||
                 ( (_c >= '0') &&
                   (_c <= '9') )                              ||
                 (_c == '-')                                  ||
                 (_c == '.')                                  ||
                 (_c == ':') );
    }

    /**
     * @brief Checks an element name's syntax under a dialect, a start character
     *        then name characters; schema validation is a separate concern.
     *
     * @note The walk is a loop, not a recursion, so a long name keeps the stack
     *       bounded. XHTML's lowercase rule belongs to the emission path, not
     *       here.
     *
     * @param[in] _flag  the dialect.
     * @param[in] _name  the name.
     * @return false for a null or empty name, or a bad character.
     */
    D_CONSTEXPR_CPP14_INLINE
    bool
    xml_dialect_is_valid_element_name_helper(
        DXmlDialectFlag _flag,
        const char*     _name
    )
    {
        // null / empty rejected
        if ( (_name == D_NULLPTR) ||
             (_name[0] == '\0') )
        {
            return false;
        }

        // first character must be NameStartChar
        if (!xml_dialect_is_name_start_char_helper(_name[0]))
        {
            return false;
        }

        // every subsequent char must be NameChar
        std::size_t i = 1;
        while (_name[i] != '\0')
        {
            if (!xml_dialect_is_name_char_helper(_name[i]))
            {
                return false;
            }

            ++i;
        }

        // dialect-specific restrictions
        // (xhtml requires lowercase but the character set is the
        // same; that check belongs in the emission path, not the
        // syntactic name validator.)
        (void)_flag;

        return true;
    }

    /**
     * @brief Checks an attribute name's syntax under a dialect, by the rules
     *        for element names; the reserved xmlns and xml: prefixes are left
     *        to the dialects that layer on them.
     *
     * @param[in] _flag  the dialect.
     * @param[in] _name  the name.
     * @return true if the name is well formed.
     */
    D_CONSTEXPR_INLINE
    bool
    xml_dialect_is_valid_attribute_name_helper(
        DXmlDialectFlag _flag,
        const char*     _name
    )
    {
        return xml_dialect_is_valid_element_name_helper(_flag,
                                                        _name);
    }

NS_END  // internal


//==============================================================================
// 4.  THE DIALECT (DXmlDialect<Flag>)
//==============================================================================

// DXmlDialect
//   struct: compile-time policy capturing the rules of an XML
// dialect / profile. Every property is `static D_CONSTEXPR_VAR`;
// instantiating this template for a specific flag produces a
// type whose properties fold to constants at compile time.
// Use the convenience aliases below for the common dialects.
template<DXmlDialectFlag    Flag>
struct DXmlDialect
{
    /// identity

    // flag
    //   constant: the dialect flag this instantiation represents.
    // Lets callers pattern-match at compile time via if-constexpr
    // or static_assert.
    static D_CONSTEXPR_VAR DXmlDialectFlag flag = Flag;

    /// version & encoding

    /**
     * @brief Gives the version this dialect writes in its declaration.
     *
     * @return "1.1" or "1.0".
     */
    static D_CONSTEXPR
    const char* xml_version_string()
    {
        return internal::xml_dialect_default_xml_version_helper(Flag);
    }

    /**
     * @brief Gives this dialect's default encoding.
     *
     * @return the encoding.
     */
    static D_CONSTEXPR
    DXmlEncoding default_encoding()
    {
        return internal::xml_dialect_default_encoding_helper(Flag);
    }

    /**
     * @brief Gives this dialect's namespace URI, for SVG, XSLT, XHTML and the
     *        SOAP envelope.
     *
     * @return the URI, or "" otherwise.
     */
    static D_CONSTEXPR
    const char* default_namespace_uri()
    {
        return internal::xml_dialect_default_namespace_uri_helper(Flag);
    }

    /// emission rules

    // emit_xml_declaration
    //   constant: whether to emit `<?xml ... ?>` at the document
    // start. Canonical XML profiles omit it.
    static D_CONSTEXPR_VAR bool emit_xml_declaration = (
        ! internal::is_canonical_xml_dialect_helper(Flag)
    );

    // emit_standalone_attribute
    //   constant: whether the standalone="..." pseudo-attribute
    // is emitted in the XML declaration. C14N forbids it.
    static D_CONSTEXPR_VAR bool emit_standalone_attribute = (
        ! internal::is_canonical_xml_dialect_helper(Flag)
    );

    // self_close_empty
    //   constant: whether to self-close empty elements as `<x/>`.
    // True for all standard XML.
    static D_CONSTEXPR_VAR bool self_close_empty = true;

    // require_quoted_attrs
    //   constant: whether attribute values must be quoted.
    // Always true for XML.
    static D_CONSTEXPR_VAR bool require_quoted_attrs = true;

    // attr_quote_char
    //   constant: the quote character used for attribute values.
    // C14N mandates double quotes; other dialects allow either
    // and we pick the standard double quote for predictability.
    static D_CONSTEXPR_VAR char attr_quote_char = '"';

    // require_lowercase_tags
    //   constant: whether tag names must be lowercase. XHTML
    // requires this; pure XML is case-sensitive but does not
    // mandate a particular case.
    static D_CONSTEXPR_VAR bool require_lowercase_tags = (
        (Flag == DXmlDialectFlag::xhtml_compatible)
    );

    // emit_bom
    //   constant: whether to prepend a UTF-8 byte-order mark.
    static D_CONSTEXPR_VAR bool emit_bom = false;

    /// canonicalization rules

    // sort_attributes
    //   constant: whether attributes must be emitted in lexical
    // order. Required by C14N profiles.
    static D_CONSTEXPR_VAR bool sort_attributes = (
        internal::is_canonical_xml_dialect_helper(Flag)
    );

    // normalize_line_endings
    //   constant: whether to normalize all line endings to LF
    // before emission. Required by C14N.
    static D_CONSTEXPR_VAR bool normalize_line_endings = (
        internal::is_canonical_xml_dialect_helper(Flag)
    );

    // normalize_whitespace_in_attrs
    //   constant: whether to collapse whitespace in non-CDATA
    // attribute values. Required by C14N.
    static D_CONSTEXPR_VAR bool normalize_whitespace_in_attrs = (
        internal::is_canonical_xml_dialect_helper(Flag)
    );

    // emit_namespace_declarations
    //   constant: whether xmlns attributes are required on
    // namespaced elements.
    static D_CONSTEXPR_VAR bool emit_namespace_declarations =
        ( (Flag != DXmlDialectFlag::custom) &&
          (Flag != DXmlDialectFlag::unspecified) );

    /// character set rules

    // allow_xml_1_1_chars
    //   constant: whether the broader XML 1.1 character class
    // is allowed (NEL line endings, expanded restricted-char
    // handling).
    static D_CONSTEXPR_VAR bool allow_xml_1_1_chars = (
        (Flag == DXmlDialectFlag::xml_1_1)
    );

    // allow_dtd_subset
    //   constant: whether internal DTD subsets are allowed.
    // Canonical XML profiles forbid them.
    static D_CONSTEXPR_VAR bool allow_dtd_subset = (
        ! internal::is_canonical_xml_dialect_helper(Flag)
    );

    // allow_processing_instructions
    //   constant: whether <?...?> processing instructions are
    // allowed in document content. Canonical exclusive profiles
    // restrict their handling but do not forbid emission.
    static D_CONSTEXPR_VAR bool allow_processing_instructions = true;

    /// validation predicates (delegate to internal helpers for
    /// the larger tables)

    /**
     * @brief Checks an element name's syntax under this dialect.
     *
     * @param[in] _name  the name.
     * @return true if it is well formed.
     */
    static D_CONSTEXPR
    bool is_valid_element_name(
        const char* _name
    )
    {
        return internal::xml_dialect_is_valid_element_name_helper(Flag,
                                                                  _name);
    }

    /**
     * @brief Checks an attribute name's syntax under this dialect.
     *
     * @param[in] _name  the name.
     * @return true if it is well formed.
     */
    static D_CONSTEXPR
    bool is_valid_attribute_name(
        const char* _name
    )
    {
        return internal::xml_dialect_is_valid_attribute_name_helper(Flag,
                                                                    _name);
    }
};


//==============================================================================
// 5.  CONVENIENCE ALIASES
//==============================================================================

// canonical names for the standard dialects. Use these where
// readability matters; both forms are interchangeable since
// every alias is just `DXmlDialect<...>`.
using DXmlDialect1_0 =
    DXmlDialect<DXmlDialectFlag::xml_1_0>;
using DXmlDialect1_1 =
    DXmlDialect<DXmlDialectFlag::xml_1_1>;
using DXmlDialectCanonical1_0 =
    DXmlDialect<DXmlDialectFlag::canonical_1_0>;
using DXmlDialectCanonical1_1 =
    DXmlDialect<DXmlDialectFlag::canonical_1_1>;
using DXmlDialectCanonicalExcl1_0 =
    DXmlDialect<DXmlDialectFlag::canonical_exclusive_1_0>;
using DXmlDialectSoap =
    DXmlDialect<DXmlDialectFlag::soap_envelope>;
using DXmlDialectXhtml =
    DXmlDialect<DXmlDialectFlag::xhtml_compatible>;
using DXmlDialectSvg =
    DXmlDialect<DXmlDialectFlag::svg>;
using DXmlDialectXslt =
    DXmlDialect<DXmlDialectFlag::xslt>;


//==============================================================================
// 6.  DIALECT DETECTION TRAITS
//==============================================================================

NS_INTERNAL

    // has_xml_dialect_flag_helper
    //   trait: SFINAE detector for `Type::flag` of type
    // `DXmlDialectFlag`. Primary template (failure case).
    template<typename Type,
             typename = void>
    struct has_xml_dialect_flag_helper
    {
        static D_CONSTEXPR_VAR bool value = false;
    };

    // has_xml_dialect_flag_helper (specialization)
    //   trait: success case when `Type::flag` exists and is of
    // type `DXmlDialectFlag`.
    template<typename Type>
    struct has_xml_dialect_flag_helper<
        Type,
        typename std::enable_if<
            std::is_same<
                clean_t<decltype(Type::flag)>,
                DXmlDialectFlag
            >::value
        >::type
    >
    {
        static D_CONSTEXPR_VAR bool value = true;
    };

NS_END  // internal

// is_xml_dialect
//   trait: true if `Type` exposes the XML dialect surface -
// specifically a `flag` member of type `DXmlDialectFlag`.
// Detects both `DXmlDialect<Flag>` instantiations and
// third-party policy structs that follow the same convention.
template<typename    Type>
struct is_xml_dialect
{
    static D_CONSTEXPR_VAR bool value =
        internal::has_xml_dialect_flag_helper<clean_t<Type>>::value;
};

// is_xml_dialect_v
//   constant: convenience accessor for is_xml_dialect<Type>::value.
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    static D_CONSTEXPR_VAR bool is_xml_dialect_v =
        is_xml_dialect<Type>::value;
#endif

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_XML_DIALECT_HPP
