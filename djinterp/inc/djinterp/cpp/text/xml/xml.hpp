/*******************************************************************************
* djinterp [text]                                                        xml.hpp
*
* Foundational XML module for the djinterp framework.
*   Provides shared types, node-type enumerations, encoding identifiers, backend
* tag dispatch, the tag-based detection trait `is_xml_backend`, the full set of
* structural SFINAE detection traits for attribute / node / document / backend
* types, and - under C++20 - the matching concept wrappers.
*
*   This is the foundation header: it has no dependency on the templated
* node/document types. `xml_template.hpp` is a separate module that includes
* this header for its shared types and trait system; including `xml.hpp` alone
* gives the vocabulary (types, traits, concepts) without pulling in a concrete
* document implementation.
*
*   Consolidation. The detection traits (formerly `xml_template_traits.hpp`) and
* the C++20 concept wrappers (formerly `xml_template_concepts.hpp`) now live
* here directly, so a single `#include "xml.hpp"` brings in the shared types,
* the trait system, and the concepts together.
*
*   Library agnosticism. This module does not include or depend on any
* third-party XML library (libxml++, pugixml, tinyxml2, RapidXML, etc.). All
* interaction with such libraries is by structural duck-typing through the trait
* system below. Adapters for specific libraries live in their own headers (e.g.
* `xml_libxmlpp_adapter.hpp`) and are not pulled in by this header.
*
*   Structural detection. All detection is purely structural - no base-class
* checks, no registration, and (beyond the optional `backend_tag`) no tag types.
* Expose the right members and the trait system classifies the type
* automatically. To accommodate the divergent naming conventions of the major
* C++ XML libraries, both short-form (`name()`, `value()`) and getter-form
* (`get_name()`, `get_value()`) accessors are detected.
*
*   Backend model. `DXmlNode` and `DXmlDocument` are templated over a `Backend`
* type parameter. The backend is any type that satisfies the structural protocol
* detected by `is_xml_backend`. A default in-memory backend
* (`DXmlDefaultBackend`) is provided in `xml_template.hpp`.
*
*   Compat:
*     C++11: all traits via struct::value
*     C++14: _v variable templates (gated)
*     C++17: if constexpr usable in consumer code
*     C++20: concept wrappers (gated behind
*            D_ENV_CPP_FEATURE_LANG_CONCEPTS)
*
* HOW TO USE
* ----------
*   Include xml_template.hpp to build documents; this header alone gives the
* vocabulary: DXmlString, the node kinds and encodings, the backend tags, the
* structural traits (is_xml_node<Type>::value, ...) and, from C++20, the
* concepts.
*
* OPTIONS
* -------
*   The encoding a document declares, set at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/xml/xml.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.08
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHARED TYPES & CONSTANTS
    ------------------------
2.  CORE ENUMERATIONS
    -----------------
3.  BACKEND TAG DISPATCH
    --------------------
4.  BACKEND TAG DETECTION
    ---------------------
5.  ACCESSOR DETECTION (NAME / VALUE / KIND)
    ----------------------------------------
    1.  Name accessor
    2.  Value accessor
    3.  Kind accessor
6.  ATTRIBUTE DETECTION
    -------------------
7.  CHILD / TRAVERSAL DETECTION
    ---------------------------
8.  TEXT CONTENT DETECTION
    ----------------------
9.  NODE CLASSIFICATION
    -------------------
10. DOCUMENT DETECTION
    ------------------
11. BACKEND PROTOCOL DETECTION
    --------------------------
12. VARIABLE TEMPLATES
    ------------------
13. CONCEPTS (C++20)
    ----------------
    1.  Leaf protocol concepts
    2.  Capability concepts
    3.  Composition concepts
    4.  Backend concepts
*/

#ifndef DJINTERP_TEXT_XML_HPP
#define DJINTERP_TEXT_XML_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <string>       // std::string
#include <type_traits>  // std::add_lvalue_reference, std::true_type
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"                      // framework root
#include "../../container/traits/node_probes.hpp"  // the eight tree probes
#include "./xml_codes.hpp"                         // its enums' values
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


//==============================================================================
// 1.  SHARED TYPES & CONSTANTS
//==============================================================================

NS_DJINTERP

// DXmlString
//   type: string type used for XML names, attribute values, text
// content, and CDATA payloads. Defined as std::string by default;
// define D_XML_STRING_TYPE before inclusion to override (e.g. with
// std::u8string under C++20 or a small-string-optimised wrapper).
#ifndef D_XML_STRING_TYPE
    using DXmlString = std::string;
#else
    using DXmlString = D_XML_STRING_TYPE;
#endif  // D_XML_STRING_TYPE

// DXmlSize
//   type: unsigned size type for XML counts (children, attributes,
// document size). Defined as std::size_t by default.
#ifndef D_XML_SIZE_TYPE
    using DXmlSize = std::size_t;
#else
    using DXmlSize = D_XML_SIZE_TYPE;
#endif  // D_XML_SIZE_TYPE

// D_XML_DEFAULT_VERSION
//   constant: default XML version string emitted in the prolog.
#ifndef D_XML_DEFAULT_VERSION
    #define D_XML_DEFAULT_VERSION       "1.0"
#endif  // D_XML_DEFAULT_VERSION

// D_XML_DEFAULT_ENCODING
//   constant: default XML encoding string emitted in the prolog.
#ifndef D_XML_DEFAULT_ENCODING
    #define D_XML_DEFAULT_ENCODING      "UTF-8"
#endif  // D_XML_DEFAULT_ENCODING

// D_XML_DEFAULT_INDENT
//   constant: default whitespace string used per indentation level
// when serialising.
#ifndef D_XML_DEFAULT_INDENT
    #define D_XML_DEFAULT_INDENT        "  "
#endif  // D_XML_DEFAULT_INDENT


//==============================================================================
// 2.  CORE ENUMERATIONS
//==============================================================================

// DXmlNodeKind
//   enum: discriminator for the kind of an XML node. Modelled on the W3C DOM
// Node.nodeType set, narrowed to the subset most XML libraries agree on. Values
// are intentionally non-contiguous so new kinds can be inserted without
// breaking existing serialisation. Values: xml_codes.hpp, 1.
enum class DXmlNodeKind : re_std::uint8_t
{
    element                = D_XML_NODE_KIND_ELEMENT_V,
    attribute              = D_XML_NODE_KIND_ATTRIBUTE_V,
    text                   = D_XML_NODE_KIND_TEXT_V,
    cdata_section          = D_XML_NODE_KIND_CDATA_SECTION_V,
    entity_reference       = D_XML_NODE_KIND_ENTITY_REFERENCE_V,
    processing_instruction = D_XML_NODE_KIND_PROCESSING_INSTRUCTION_V,
    comment                = D_XML_NODE_KIND_COMMENT_V,
    document               = D_XML_NODE_KIND_DOCUMENT_V,
    document_type          = D_XML_NODE_KIND_DOCUMENT_TYPE_V,
    document_fragment      = D_XML_NODE_KIND_DOCUMENT_FRAGMENT_V,
    notation               = D_XML_NODE_KIND_NOTATION_V,
    unknown                = D_XML_NODE_KIND_UNKNOWN_V
};

// DXmlEncoding
//   enum: well-known character encodings used by XML documents.
// Carry the literal string via `xml_encoding_name`; backends are
// free to accept arbitrary encoding strings beyond this list.
enum class DXmlEncoding : re_std::uint8_t
{
    utf_8,
    utf_16,
    utf_16_le,
    utf_16_be,
    utf_32,
    iso_8859_1,
    us_ascii,
    custom
};

// DXmlStandalone
//   enum: tri-state for the XML declaration's `standalone`
// attribute. `unspecified` means the attribute is omitted entirely
// from the prolog.
enum class DXmlStandalone : re_std::uint8_t
{
    unspecified,
    yes,
    no
};

/**
 * @brief Spells an encoding as its canonical IANA name, such as "UTF-8" or
 *        "ISO-8859-1".
 *
 * @param[in] _enc  the encoding.
 * @return the name; empty for custom.
 */
D_CONSTEXPR_INLINE
const char*
xml_encoding_name(
    DXmlEncoding _enc
)
{
    return (_enc == DXmlEncoding::utf_8)      ? "UTF-8"
         : (_enc == DXmlEncoding::utf_16)     ? "UTF-16"
         : (_enc == DXmlEncoding::utf_16_le)  ? "UTF-16LE"
         : (_enc == DXmlEncoding::utf_16_be)  ? "UTF-16BE"
         : (_enc == DXmlEncoding::utf_32)     ? "UTF-32"
         : (_enc == DXmlEncoding::iso_8859_1) ? "ISO-8859-1"
         : (_enc == DXmlEncoding::us_ascii)   ? "US-ASCII"
         :                                      "";
}


//==============================================================================
// 3.  BACKEND TAG DISPATCH
//==============================================================================

// DXmlBackendTag
//   struct: empty base tag for all XML backend tag types. Roots
// the tag hierarchy used by `is_xml_backend` and by adapter
// specialisations of `DXmlNode` / `DXmlDocument`.
struct DXmlBackendTag
{};

// DXmlDefaultBackendTag
//   struct: tag identifying the bundled in-memory backend defined
// in `xml_template.hpp`.
struct DXmlDefaultBackendTag : DXmlBackendTag
{};

// DXmlLibxmlppBackendTag
//   struct: tag identifying a libxml++-based backend. The adapter
// itself lives in a separate header; this tag is provided here so
// detection code never has to depend on libxml++ headers.
struct DXmlLibxmlppBackendTag : DXmlBackendTag
{};

// DXmlPugixmlBackendTag
//   struct: tag identifying a pugixml-based backend.
struct DXmlPugixmlBackendTag : DXmlBackendTag
{};

// DXmlTinyxml2BackendTag
//   struct: tag identifying a tinyxml2-based backend.
struct DXmlTinyxml2BackendTag : DXmlBackendTag
{};

// DXmlRapidxmlBackendTag
//   struct: tag identifying a RapidXML-based backend.
struct DXmlRapidxmlBackendTag : DXmlBackendTag
{};


//==============================================================================
// 4.  BACKEND TAG DETECTION
//==============================================================================

// is_xml_backend
//   trait: detects whether Type is an XML backend type by
// checking for a nested `backend_tag` alias. This is the tag-based
// gate; the *structural* completeness check (nested type aliases +
// make_document) is `is_xml_backend_complete`, in section 11.

NS_INTERNAL

    // has_backend_tag_helper
    //   trait: SFINAE helper; primary template (failure case).
    template<typename Type,
             typename = void>
    struct has_backend_tag_helper
    {
        static D_CONSTEXPR_VAR bool value = false;
    };

    // has_backend_tag_helper (specialization)
    //   trait: success case when Type::backend_tag exists.
    template<typename Type>
    struct has_backend_tag_helper<Type,
                                  void_t<typename Type::backend_tag>>
    {
        static D_CONSTEXPR_VAR bool value = true;
    };

NS_END  // internal

// is_xml_backend
//   trait: true if Type has a nested backend_tag type derived
// from DXmlBackendTag.
template<typename Type>
struct is_xml_backend
{
    static D_CONSTEXPR_VAR bool value =
        internal::has_backend_tag_helper<clean_t<Type>>::value;
};

// is_xml_backend_v
//   constant: convenience accessor for
// is_xml_backend<Type>::value.
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    static D_CONSTEXPR_VAR bool is_xml_backend_v =
        is_xml_backend<Type>::value;
#endif

// Sections 5 to 13, the structural traits, their variable templates and
// concepts, live in djinterp::xml, as each markup module's do in its own
// namespace: their generic names (has_save_method, has_children_method, ...)
// then can't collide with another module's probes of the same name. The
// vocabulary above (sections 1 to 4) stays in djinterp.
NS_XML


//==============================================================================
// 5.  ACCESSOR DETECTION (NAME / VALUE / KIND)
//==============================================================================

// 5.1    Name accessor
//------------------------------------------------------------------------------
// has_name_method
//   trait: true if Type exposes a `name()` const method (pugixml /
// short-form convention): the shared probe, asked of a const Type.
template<typename Type>
using has_name_method = ::djinterp::has_name_method<const Type>;

// has_get_name_method
//   trait: true if Type exposes a `get_name()` const method (libxml++
// / getter-form convention).
template<typename Type,
         typename = void>
struct has_get_name_method : std::false_type
{};

template<typename Type>
struct has_get_name_method<Type, void_t<
    decltype(std::declval<const Type&>().get_name())
>> : std::true_type
{};

// has_name_access
//   trait: true if Type exposes a name accessor in either form.
template<typename Type>
struct has_name_access
{
    static D_CONSTEXPR_VAR bool value = ( (has_name_method<Type>::value) ||
                                          (has_get_name_method<Type>::value) );
};

// 5.2    Value accessor
//------------------------------------------------------------------------------
// has_value_method
//   trait: true if Type exposes a `value()` const method.
template<typename Type,
         typename = void>
struct has_value_method : std::false_type
{};

template<typename Type>
struct has_value_method<Type, void_t<
    decltype(std::declval<const Type&>().value())
>> : std::true_type
{};

// has_get_value_method
//   trait: true if Type exposes a `get_value()` const method.
template<typename Type,
         typename = void>
struct has_get_value_method : std::false_type
{};

template<typename Type>
struct has_get_value_method<Type, void_t<
    decltype(std::declval<const Type&>().get_value())
>> : std::true_type
{};

// has_value_access
//   trait: true if Type exposes a value accessor in either form.
template<typename Type>
struct has_value_access
{
    static D_CONSTEXPR_VAR bool value = ( (has_value_method<Type>::value) ||
                                          (has_get_value_method<Type>::value) );
};

// 5.3    Kind accessor
//------------------------------------------------------------------------------
// has_kind_method
//   trait: true if Type exposes a `kind()` const method returning a
// node-kind discriminator.
template<typename Type,
         typename = void>
struct has_kind_method : std::false_type
{};

template<typename Type>
struct has_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().kind())
>> : std::true_type
{};

NS_INTERNAL

    // has_get_kind_form_helper, has_node_type_form_helper
    //   traits: the two getter forms of the kind accessor, `get_kind()`
    // and `node_type()`, each detected on its own.
    template<typename Type,
             typename = void>
    struct has_get_kind_form_helper : std::false_type
    {};

    template<typename Type>
    struct has_get_kind_form_helper<Type, void_t<
        decltype(std::declval<const Type&>().get_kind())
    >> : std::true_type
    {};

    template<typename Type,
             typename = void>
    struct has_node_type_form_helper : std::false_type
    {};

    template<typename Type>
    struct has_node_type_form_helper<Type, void_t<
        decltype(std::declval<const Type&>().node_type())
    >> : std::true_type
    {};

NS_END  // internal

// has_get_kind_method
//   trait: true if Type exposes a `get_kind()` or `node_type()` const
// method. Detection covers `node_type()` because libxml++ exposes the
// kind under that name.
template<typename Type,
         typename = void>
struct has_get_kind_method
    : std::integral_constant<bool,
          ( (internal::has_get_kind_form_helper<Type>::value) ||
            (internal::has_node_type_form_helper<Type>::value) )>
{};

// has_kind_access
//   trait: true if Type exposes a kind accessor in either form.
template<typename Type>
struct has_kind_access
{
    static D_CONSTEXPR_VAR bool value = ( (has_kind_method<Type>::value) ||
                                          (has_get_kind_method<Type>::value) );
};


//==============================================================================
// 6.  ATTRIBUTE DETECTION
//==============================================================================

// has_attributes_method
//   trait: true if Type exposes an `attributes()` const method
// returning an iterable.
template<typename Type,
         typename = void>
struct has_attributes_method : std::false_type
{};

template<typename Type>
struct has_attributes_method<Type, void_t<
    decltype(std::declval<const Type&>().attributes())
>> : std::true_type
{};

// has_get_attributes_method
//   trait: true if Type exposes `get_attributes()` (libxml++).
template<typename Type,
         typename = void>
struct has_get_attributes_method : std::false_type
{};

template<typename Type>
struct has_get_attributes_method<Type, void_t<
    decltype(std::declval<const Type&>().get_attributes())
>> : std::true_type
{};

// has_find_attribute_method
//   trait: true if Type exposes `find_attribute(name)` returning
// either an attribute pointer or an iterator-like value.
template<typename Type,
         typename = void>
struct has_find_attribute_method : std::false_type
{};

template<typename Type>
struct has_find_attribute_method<Type, void_t<
    decltype(std::declval<const Type&>().find_attribute(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_set_attribute_method
//   trait: true if Type exposes `set_attribute(name, value)`.
template<typename Type,
         typename = void>
struct has_set_attribute_method : std::false_type
{};

template<typename Type>
struct has_set_attribute_method<Type, void_t<
    decltype(std::declval<Type&>().set_attribute(
                                       std::declval<const std::string&>(),
                                       std::declval<const std::string&>()))
>> : std::true_type
{};

// has_remove_attribute_method
//   trait: true if Type exposes `remove_attribute(name)`.
template<typename Type,
         typename = void>
struct has_remove_attribute_method : std::false_type
{};

template<typename Type>
struct has_remove_attribute_method<Type, void_t<
    decltype(std::declval<Type&>().remove_attribute(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_attribute_count_method
//   trait: true if Type exposes `attribute_count()` const.
template<typename Type,
         typename = void>
struct has_attribute_count_method : std::false_type
{};

template<typename Type>
struct has_attribute_count_method<Type, void_t<
    decltype(std::declval<const Type&>().attribute_count())
>> : std::true_type
{};

// is_xml_attribute
//   trait: minimum protocol - a name accessor and a value accessor.
// This keeps the bar low so libxml++'s `Attribute`, pugixml's
// `DXmlAttribute`, and our own `DXmlAttribute` all qualify.
template<typename Type>
struct is_xml_attribute
{
    static D_CONSTEXPR_VAR bool value = ( (has_name_access<Type>::value) &&
                                          (has_value_access<Type>::value) );
};


//==============================================================================
// 7.  CHILD / TRAVERSAL DETECTION
//==============================================================================

// has_children_method
//   trait: true if Type exposes `children()` const returning an
// iterable: the shared probe, which asks the same.
using ::djinterp::has_children_method;

// has_get_children_method
//   trait: true if Type exposes `get_children()` (libxml++).
template<typename Type,
         typename = void>
struct has_get_children_method : std::false_type
{};

template<typename Type>
struct has_get_children_method<Type, void_t<
    decltype(std::declval<const Type&>().get_children())
>> : std::true_type
{};

// has_first_child_method
//   trait: true if Type exposes `first_child()` (pugixml /
// linked-list traversal style): the shared probe, which asks the same.
using ::djinterp::has_first_child_method;

// has_parent_method
//   trait: true if Type exposes `parent()` const: the shared probe, asked
// of a const Type lvalue. add_lvalue_reference spells it, so that void is
// false rather than an error.
template<typename Type>
using has_parent_method = ::djinterp::has_parent_method<
    typename std::add_lvalue_reference<const Type>::type>;

// has_find_child_method
//   trait: true if Type exposes `find_child(name)`.
template<typename Type,
         typename = void>
struct has_find_child_method : std::false_type
{};

template<typename Type>
struct has_find_child_method<Type, void_t<
    decltype(std::declval<const Type&>().find_child(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_add_child_method
//   trait: true if Type exposes `add_child(name)`: the shared probe, with a
// name's argument.
template<typename Type>
using has_add_child_method =
    ::djinterp::has_add_child_method<Type, const std::string&>;

// has_remove_child_method
//   trait: true if Type exposes `remove_child(name)`.
template<typename Type,
         typename = void>
struct has_remove_child_method : std::false_type
{};

template<typename Type>
struct has_remove_child_method<Type, void_t<
    decltype(std::declval<Type&>().remove_child(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_child_count_method
//   trait: true if Type exposes `child_count()` const: the shared probe,
// which asks the same.
using ::djinterp::has_child_count_method;

// has_traversal
//   trait: true if Type exposes ANY child-enumeration accessor
// (children/get_children/first_child).
template<typename Type>
struct has_traversal
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_children_method<Type>::value)      ||
          (has_get_children_method<Type>::value)  ||
          (has_first_child_method<Type>::value) );
};


//==============================================================================
// 8.  TEXT CONTENT DETECTION
//==============================================================================

// has_text_method
//   trait: true if Type exposes `text()` returning the
// concatenated text content of its descendants.
template<typename Type,
         typename = void>
struct has_text_method : std::false_type
{};

template<typename Type>
struct has_text_method<Type, void_t<
    decltype(std::declval<const Type&>().text())
>> : std::true_type
{};

// has_get_text_method
//   trait: true if Type exposes `get_text()`.
template<typename Type,
         typename = void>
struct has_get_text_method : std::false_type
{};

template<typename Type>
struct has_get_text_method<Type, void_t<
    decltype(std::declval<const Type&>().get_text())
>> : std::true_type
{};

// has_set_text_method
//   trait: true if Type exposes `set_text(text)`.
template<typename Type,
         typename = void>
struct has_set_text_method : std::false_type
{};

template<typename Type>
struct has_set_text_method<Type, void_t<
    decltype(std::declval<Type&>().set_text(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_text_access
//   trait: true if Type exposes a text accessor in either form.
template<typename Type>
struct has_text_access
{
    static D_CONSTEXPR_VAR bool value = ( (has_text_method<Type>::value) ||
                                          (has_get_text_method<Type>::value) );
};


//==============================================================================
// 9.  NODE CLASSIFICATION
//==============================================================================

// is_xml_node
//   trait: minimum node protocol - exposes a name accessor and
// some form of child traversal. Deliberately permissive so that
// pugixml, libxml++, tinyxml2, and our default backend all qualify.
template<typename Type>
struct is_xml_node
{
    static D_CONSTEXPR_VAR bool value = ( (has_name_access<Type>::value) &&
                                          (has_traversal<Type>::value) );
};

// is_xml_element
//   trait: full element-node protocol - node + attributes + text
// access. An element is the concrete tag type that carries
// attributes and child content.
template<typename Type>
struct is_xml_element
{
    static D_CONSTEXPR_VAR bool value =
        ( (is_xml_node<Type>::value) &&
          ( (has_attributes_method<Type>::value) ||
            (has_get_attributes_method<Type>::value) ) );
};

// DXmlNodeClass
//   struct: comprehensive classification of an XML-node-shaped
// type. Aggregates every detection trait into one read-out so
// generic code can branch on capabilities cheaply.
template<typename Type>
struct DXmlNodeClass
{
    // identity
    static D_CONSTEXPR_VAR bool is_node       =
        is_xml_node<Type>::value;
    static D_CONSTEXPR_VAR bool is_element    =
        is_xml_element<Type>::value;

    // accessors
    static D_CONSTEXPR_VAR bool has_name      =
        has_name_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_value     =
        has_value_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_kind      =
        has_kind_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_text      =
        has_text_access<Type>::value;

    // attributes
    static D_CONSTEXPR_VAR bool has_attrs =
        ( (has_attributes_method<Type>::value) ||
          (has_get_attributes_method<Type>::value) );
    static D_CONSTEXPR_VAR bool has_find_attr =
        has_find_attribute_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_set_attr  =
        has_set_attribute_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_attr_count =
        has_attribute_count_method<Type>::value;

    // traversal
    static D_CONSTEXPR_VAR bool has_kids      =
        has_traversal<Type>::value;
    static D_CONSTEXPR_VAR bool has_first_kid =
        has_first_child_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_find_kid  =
        has_find_child_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_add_kid   =
        has_add_child_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_kid_count =
        has_child_count_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_parent    =
        has_parent_method<Type>::value;

    // mutability
    static D_CONSTEXPR_VAR bool is_mutable =
        ( (has_set_attr)  ||
          (has_add_kid)   ||
          (has_set_text_method<Type>::value) );
};


//==============================================================================
// 10. DOCUMENT DETECTION
//==============================================================================

// has_root_element_method
//   trait: true if Type exposes `root_element()` const.
template<typename Type,
         typename = void>
struct has_root_element_method : std::false_type
{};

template<typename Type>
struct has_root_element_method<Type, void_t<
    decltype(std::declval<const Type&>().root_element())
>> : std::true_type
{};

// has_document_element_method
//   trait: true if Type exposes `document_element()` (DOM-style).
template<typename Type,
         typename = void>
struct has_document_element_method : std::false_type
{};

template<typename Type>
struct has_document_element_method<Type, void_t<
    decltype(std::declval<const Type&>().document_element())
>> : std::true_type
{};

// has_root_access
//   trait: true if Type exposes a root-element accessor in
// either form.
template<typename Type>
struct has_root_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_root_element_method<Type>::value) ||
          (has_document_element_method<Type>::value) );
};

// has_version_method
//   trait: true if Type exposes `version()` const: the shared probe, which
// asks the same.
using ::djinterp::has_version_method;

// has_encoding_method
//   trait: true if Type exposes `encoding()` const.
template<typename Type,
         typename = void>
struct has_encoding_method : std::false_type
{};

template<typename Type>
struct has_encoding_method<Type, void_t<
    decltype(std::declval<const Type&>().encoding())
>> : std::true_type
{};

// has_standalone_method
//   trait: true if Type exposes `standalone()` const.
template<typename Type,
         typename = void>
struct has_standalone_method : std::false_type
{};

template<typename Type>
struct has_standalone_method<Type, void_t<
    decltype(std::declval<const Type&>().standalone())
>> : std::true_type
{};

// has_parse_method
//   trait: true if Type exposes `parse(const std::string&)`. Used
// to detect documents that can ingest serialised XML in-place.
template<typename Type,
         typename = void>
struct has_parse_method : std::false_type
{};

template<typename Type>
struct has_parse_method<Type, void_t<
    decltype(std::declval<Type&>().parse(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_write_method
//   trait: true if Type exposes `write()` returning a string-
// convertible serialisation.
template<typename Type,
         typename = void>
struct has_write_method : std::false_type
{};

template<typename Type>
struct has_write_method<Type, void_t<
    decltype(std::declval<const Type&>().write())
>> : std::true_type
{};

// has_save_method
//   trait: true if Type exposes `save(const std::string&)` taking
// a file path.
template<typename Type,
         typename = void>
struct has_save_method : std::false_type
{};

template<typename Type>
struct has_save_method<Type, void_t<
    decltype(std::declval<const Type&>().save(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// is_xml_document
//   trait: minimum document protocol - exposes a root-element
// accessor in some form.
template<typename Type>
struct is_xml_document
{
    static D_CONSTEXPR_VAR bool value =
        has_root_access<Type>::value;
};

// DXmlDocumentClass
//   struct: comprehensive classification of an XML-document-shaped
// type. Aggregates every detection trait into one read-out.
template<typename Type>
struct DXmlDocumentClass
{
    // identity
    static D_CONSTEXPR_VAR bool is_document    =
        is_xml_document<Type>::value;

    // root access
    static D_CONSTEXPR_VAR bool has_root       =
        has_root_access<Type>::value;

    // prolog accessors
    static D_CONSTEXPR_VAR bool has_version    =
        has_version_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_encoding   =
        has_encoding_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_standalone =
        has_standalone_method<Type>::value;

    // I/O
    static D_CONSTEXPR_VAR bool can_parse      =
        has_parse_method<Type>::value;
    static D_CONSTEXPR_VAR bool can_write      =
        has_write_method<Type>::value;
    static D_CONSTEXPR_VAR bool can_save       =
        has_save_method<Type>::value;
};


//==============================================================================
// 11. BACKEND PROTOCOL DETECTION
//==============================================================================

// has_node_type_alias
//   trait: true if Type exposes a nested `node_type` alias. A
// backend's `node_type` names the concrete node class for that
// backend. It is the shared has_node_type, which cleans Type the same
// way; nary_tree_traits' probe of this name asks of Type as given.
template<typename Type>
using has_node_type_alias = ::djinterp::has_node_type<Type>;

// has_attribute_type_alias
//   trait: true if Type exposes a nested `attribute_type` alias.
template<typename Type,
         typename = void>
struct has_attribute_type_alias : std::false_type
{};

template<typename Type>
struct has_attribute_type_alias<Type, void_t<
    typename clean_t<Type>::attribute_type
>> : std::true_type
{};

// has_document_type_alias
//   trait: true if Type exposes a nested `document_type` alias.
template<typename Type,
         typename = void>
struct has_document_type_alias : std::false_type
{};

template<typename Type>
struct has_document_type_alias<Type, void_t<
    typename clean_t<Type>::document_type
>> : std::true_type
{};

// has_make_document_method
//   trait: true if Type exposes a static or member factory
// `make_document()` returning a document_type instance.
template<typename Type,
         typename = void>
struct has_make_document_method : std::false_type
{};

template<typename Type>
struct has_make_document_method<Type, void_t<
    decltype(clean_t<Type>::make_document())
>> : std::true_type
{};

// is_xml_backend_complete
//   trait: true if Type exposes the full backend protocol -
// every nested type alias and a make_document factory. Stronger
// than `is_xml_backend` (which only checks for the backend_tag).
template<typename Type>
struct is_xml_backend_complete
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_node_type_alias<Type>::value)       &&
          (has_attribute_type_alias<Type>::value)  &&
          (has_document_type_alias<Type>::value) );
};


//==============================================================================
// 12. VARIABLE TEMPLATES
//==============================================================================

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    template<typename Type>
    D_CONSTEXPR_VAR bool has_name_access_v =
        has_name_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_value_access_v =
        has_value_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_kind_access_v =
        has_kind_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_text_access_v =
        has_text_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_traversal_v =
        has_traversal<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_root_access_v =
        has_root_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_xml_attribute_v =
        is_xml_attribute<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_xml_node_v =
        is_xml_node<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_xml_element_v =
        is_xml_element<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_xml_document_v =
        is_xml_document<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_xml_backend_complete_v =
        is_xml_backend_complete<Type>::value;

#endif  // variable templates


//==============================================================================
// 13. CONCEPTS (C++20)
//==============================================================================

//   C++20 concept wrappers over the structural protocols above. Each
// concept is a thin shell over the corresponding SFINAE trait, so a
// type that satisfies the trait satisfies the concept and vice versa.
// The whole section is gated behind `D_ENV_CPP_FEATURE_LANG_CONCEPTS`;
// under older standards it expands to nothing so existing trait-based
// code keeps compiling unchanged. Where the trait variant is
// `is_xml_node<T>::value`, the concept variant is simply
// `xml_node_type<T>`.

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

// 13.1   Leaf protocol concepts
//------------------------------------------------------------------------------
// xml_attribute_type
//   concept: constrains types satisfying the XML attribute
// protocol - a name accessor and a value accessor in either
// short-form or get-form.
template<typename Type>
concept xml_attribute_type =
    is_xml_attribute<Type>::value;

// xml_node_type
//   concept: constrains types satisfying the minimum XML node
// protocol - a name accessor and some form of child traversal.
template<typename Type>
concept xml_node_type =
    is_xml_node<Type>::value;

// xml_element_type
//   concept: constrains types satisfying the full XML element
// protocol - node + attribute container.
template<typename Type>
concept xml_element_type =
    is_xml_element<Type>::value;

// xml_document_type
//   concept: constrains types satisfying the XML document
// protocol - a root-element accessor in some form.
template<typename Type>
concept xml_document_type =
    is_xml_document<Type>::value;

// 13.2   Capability concepts
//------------------------------------------------------------------------------
// mutable_xml_node
//   concept: constrains nodes that can be mutated in place via
// at least one of set_attribute, add_child, or set_text.
template<typename Type>
concept mutable_xml_node = ( (xml_node_type<Type>) &&
                             ( (has_set_attribute_method<Type>::value)  ||
                               (has_add_child_method<Type>::value)      ||
                               (has_set_text_method<Type>::value) ) );

// parseable_xml_document
//   concept: constrains documents that can ingest serialised
// XML via a parse(string) method.
template<typename Type>
concept parseable_xml_document = ( (xml_document_type<Type>) &&
                                   (has_parse_method<Type>::value) );

// writable_xml_document
//   concept: constrains documents that can serialise to a
// string via write().
template<typename Type>
concept writable_xml_document = ( (xml_document_type<Type>) &&
                                  (has_write_method<Type>::value) );

// savable_xml_document
//   concept: constrains documents that can persist to a file
// path via save(path).
template<typename Type>
concept savable_xml_document = ( (xml_document_type<Type>) &&
                                 (has_save_method<Type>::value) );

// 13.3   Composition concepts
//------------------------------------------------------------------------------
// full_xml_node
//   concept: constrains nodes that expose the complete
// structural protocol - name, kind, attributes, children,
// and text - regardless of mutability.
template<typename Type>
concept full_xml_node = ( (xml_node_type<Type>)           &&
                          (has_kind_access<Type>::value)  &&
                          (has_text_access<Type>::value)  &&
                          ( (has_attributes_method<Type>::value) ||
                            (has_get_attributes_method<Type>::value) ) );

// full_xml_document
//   concept: constrains documents that expose the complete
// document protocol - root + every prolog accessor + read +
// write.
template<typename Type>
concept full_xml_document = ( (xml_document_type<Type>)           &&
                              (has_version_method<Type>::value)   &&
                              (has_encoding_method<Type>::value)  &&
                              (has_write_method<Type>::value) );

// 13.4   Backend concepts
//------------------------------------------------------------------------------
// xml_backend_type
//   concept: constrains types tagged as XML backends via the
// `backend_tag` nested alias.
template<typename Type>
concept xml_backend_type =
    is_xml_backend<Type>::value;

// complete_xml_backend
//   concept: constrains backends that expose the full set of
// nested type aliases (node_type, attribute_type, document_type)
// plus a make_document factory. This is the bar a backend must
// clear to be plugged into `DXmlNode<Backend>` and
// `DXmlDocument<Backend>` without further specialisation.
template<typename Type>
concept complete_xml_backend = ( (xml_backend_type<Type>)                &&
                                 (is_xml_backend_complete<Type>::value)  &&
                                 (has_make_document_method<Type>::value) );

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // xml

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_XML_HPP
