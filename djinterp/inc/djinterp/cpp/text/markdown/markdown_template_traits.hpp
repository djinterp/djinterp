/*******************************************************************************
* djinterp [text]                                   markdown_template_traits.hpp
*
* Structural SFINAE detection traits for Markdown block / inline / document /
* backend types.
*   Mirrors the `xml_template_traits` and `html_template_traits` shape and
* idioms but targets the markdown bipartite content model: blocks vs inlines as
* distinct classifications, with shared accessors for text and children.
*
*   Both naming conventions are detected for every accessor: short-form
* (`text()`, `url()`, `level()`) and getter-form (`get_text()`, `get_url()`,
* `get_level()`). This keeps backend adapters from being forced into one
* convention - libcmark uses getter-form, md4c uses short-form, both classify
* automatically.
*
*   Detected protocols:
*
*   DMarkdownBlock protocol:
*     A block exposes `block_kind()` (or `get_block_kind()`),
*     iterable children, and - for inline-holder blocks - a way
*     to access inline content.
*
*   DMarkdownInline protocol:
*     An inline exposes `inline_kind()` (or `get_inline_kind()`)
*     and, depending on kind, accessors for text / url / title /
*     alt-text / etc.
*
*   DMarkdownDocument protocol:
*     A document exposes `flavor()` plus a root-blocks accessor
*     and one or more `render_to_*` methods.
*
*   markdown_backend protocol:
*     A type tagged with `DMarkdownBackendTag` (detected by
*     `is_markdown_backend` in `markdown.hpp`) plus the nested
*     type aliases `block_type`, `inline_type`, `document_type`.
*
* HOW TO USE
* ----------
*   Ask of a type at compile time, as is_markdown_block<Type>::value; the
* classification structs gather a type's answers.
*
* OPTIONS
* -------
*   None: the traits are answered at compile time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/cpp/text/markdown/markdown_template_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KIND ACCESSOR DETECTION (BLOCK / INLINE)
    ----------------------------------------
2.  TEXT & RAW CONTENT ACCESSORS
    ----------------------------
3.  LINK / IMAGE ACCESSORS
    ----------------------
4.  CODE BLOCK ACCESSORS
    --------------------
5.  HEADING / LIST / TABLE ACCESSORS
    --------------------------------
6.  CHILDREN / INLINES ACCESSORS
    ----------------------------
7.  RENDER METHOD DETECTION
    -----------------------
8.  DOCUMENT FLAVOR DETECTION
    -------------------------
9.  COMPOSITE CLASSIFIERS
    ---------------------
10. CLASSIFICATION STRUCTS
    ----------------------
11. BACKEND COMPLETENESS
    --------------------
12. VARIABLE TEMPLATES
    ------------------
*/

#ifndef DJINTERP_TEXT_MARKDOWN_TEMPLATE_TRAITS_HPP
#define DJINTERP_TEXT_MARKDOWN_TEMPLATE_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <ostream>      // std::ostream
#include <string>       // std::string
#include <type_traits>  // std::false_type, std::true_type
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP

namespace markdown {


//==============================================================================
// 1.  KIND ACCESSOR DETECTION (BLOCK / INLINE)
//==============================================================================

// has_block_kind_method
//   trait: true if `Type` exposes `block_kind()` const.
template<typename Type,
         typename = void>
struct has_block_kind_method : std::false_type
{};

template<typename Type>
struct has_block_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().block_kind())
>> : std::true_type
{};

// has_get_block_kind_method
//   trait: true if `Type` exposes `get_block_kind()` const.
template<typename Type,
         typename = void>
struct has_get_block_kind_method : std::false_type
{};

template<typename Type>
struct has_get_block_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().get_block_kind())
>> : std::true_type
{};

// has_block_kind_access
//   trait: true if either form is available.
template<typename Type>
struct has_block_kind_access
{
    D_STATIC_CONSTEXPR bool value =
        ( (has_block_kind_method<Type>::value) ||
          (has_get_block_kind_method<Type>::value) );
};

// has_inline_kind_method
//   trait: true if `Type` exposes `inline_kind()` const.
template<typename Type,
         typename = void>
struct has_inline_kind_method : std::false_type
{};

template<typename Type>
struct has_inline_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().inline_kind())
>> : std::true_type
{};

// has_get_inline_kind_method
//   trait: true if `Type` exposes `get_inline_kind()` const.
template<typename Type,
         typename = void>
struct has_get_inline_kind_method : std::false_type
{};

template<typename Type>
struct has_get_inline_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().get_inline_kind())
>> : std::true_type
{};

// has_inline_kind_access
//   trait: true if either form is available.
template<typename Type>
struct has_inline_kind_access
{
    D_STATIC_CONSTEXPR bool value =
        ( (has_inline_kind_method<Type>::value) ||
          (has_get_inline_kind_method<Type>::value) );
};


//==============================================================================
// 2.  TEXT & RAW CONTENT ACCESSORS
//==============================================================================

// has_text_method
//   trait: true if `Type` exposes `text()` const.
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
//   trait: true if `Type` exposes `get_text()` const.
template<typename Type,
         typename = void>
struct has_get_text_method : std::false_type
{};

template<typename Type>
struct has_get_text_method<Type, void_t<
    decltype(std::declval<const Type&>().get_text())
>> : std::true_type
{};

// has_text_access
//   trait: true if either form is available.
template<typename Type>
struct has_text_access
{
    D_STATIC_CONSTEXPR bool value = ( (has_text_method<Type>::value) ||
                                      (has_get_text_method<Type>::value) );
};

// has_set_text_method
//   trait: true if `Type` exposes `set_text(string)`.
template<typename Type,
         typename = void>
struct has_set_text_method : std::false_type
{};

template<typename Type>
struct has_set_text_method<Type, void_t<
    decltype(std::declval<Type&>().set_text(std::declval<const std::string&>()))
>> : std::true_type
{};


//==============================================================================
// 3.  LINK / IMAGE ACCESSORS
//==============================================================================

// has_url_method / has_get_url_method / has_url_access
template<typename Type,
         typename = void>
struct has_url_method : std::false_type
{};
template<typename Type>
struct has_url_method<Type, void_t<
    decltype(std::declval<const Type&>().url())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_url_method : std::false_type
{};
template<typename Type>
struct has_get_url_method<Type, void_t<
    decltype(std::declval<const Type&>().get_url())
>> : std::true_type
{};

template<typename Type>
struct has_url_access
{
    D_STATIC_CONSTEXPR bool value = ( (has_url_method<Type>::value) ||
                                      (has_get_url_method<Type>::value) );
};

// has_title_method / has_get_title_method / has_title_access
template<typename Type,
         typename = void>
struct has_title_method : std::false_type
{};
template<typename Type>
struct has_title_method<Type, void_t<
    decltype(std::declval<const Type&>().title())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_title_method : std::false_type
{};
template<typename Type>
struct has_get_title_method<Type, void_t<
    decltype(std::declval<const Type&>().get_title())
>> : std::true_type
{};

template<typename Type>
struct has_title_access
{
    D_STATIC_CONSTEXPR bool value = ( (has_title_method<Type>::value) ||
                                      (has_get_title_method<Type>::value) );
};

// has_alt_text_method / has_get_alt_text_method / has_alt_text_access
template<typename Type,
         typename = void>
struct has_alt_text_method : std::false_type
{};
template<typename Type>
struct has_alt_text_method<Type, void_t<
    decltype(std::declval<const Type&>().alt_text())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_alt_text_method : std::false_type
{};
template<typename Type>
struct has_get_alt_text_method<Type, void_t<
    decltype(std::declval<const Type&>().get_alt_text())
>> : std::true_type
{};

template<typename Type>
struct has_alt_text_access
{
    D_STATIC_CONSTEXPR bool value = ( (has_alt_text_method<Type>::value) ||
                                      (has_get_alt_text_method<Type>::value) );
};


//==============================================================================
// 4.  CODE BLOCK ACCESSORS
//==============================================================================

// has_language_method / has_get_language_method / has_language_access
template<typename Type,
         typename = void>
struct has_language_method : std::false_type
{};
template<typename Type>
struct has_language_method<Type, void_t<
    decltype(std::declval<const Type&>().language())
>> : std::true_type
{};

template<typename Type,
         typename = void>
struct has_get_language_method : std::false_type
{};
template<typename Type>
struct has_get_language_method<Type, void_t<
    decltype(std::declval<const Type&>().get_language())
>> : std::true_type
{};

template<typename Type>
struct has_language_access
{
    D_STATIC_CONSTEXPR bool value = ( (has_language_method<Type>::value) ||
                                      (has_get_language_method<Type>::value) );
};

// has_info_string_method
//   trait: true if `Type` exposes `info_string()` const -
// the full info string after the opening fence (which may
// contain language plus additional metadata).
template<typename Type,
         typename = void>
struct has_info_string_method : std::false_type
{};
template<typename Type>
struct has_info_string_method<Type, void_t<
    decltype(std::declval<const Type&>().info_string())
>> : std::true_type
{};


//==============================================================================
// 5.  HEADING / LIST / TABLE ACCESSORS
//==============================================================================

// has_heading_level_method
//   trait: true if `Type` exposes `heading_level()` const
// returning an integer 1..6.
template<typename Type,
         typename = void>
struct has_heading_level_method : std::false_type
{};
template<typename Type>
struct has_heading_level_method<Type, void_t<
    decltype(std::declval<const Type&>().heading_level())
>> : std::true_type
{};

// has_get_heading_level_method
template<typename Type,
         typename = void>
struct has_get_heading_level_method : std::false_type
{};
template<typename Type>
struct has_get_heading_level_method<Type, void_t<
    decltype(std::declval<const Type&>().get_heading_level())
>> : std::true_type
{};

// has_heading_level_access
template<typename Type>
struct has_heading_level_access
{
    D_STATIC_CONSTEXPR bool value =
        ( (has_heading_level_method<Type>::value) ||
          (has_get_heading_level_method<Type>::value) );
};

// has_list_ordered_method
//   trait: true if `Type` exposes `is_ordered()` const.
template<typename Type,
         typename = void>
struct has_list_ordered_method : std::false_type
{};
template<typename Type>
struct has_list_ordered_method<Type, void_t<
    decltype(std::declval<const Type&>().is_ordered())
>> : std::true_type
{};

// has_list_start_method
//   trait: true if `Type` exposes `list_start()` const.
template<typename Type,
         typename = void>
struct has_list_start_method : std::false_type
{};
template<typename Type>
struct has_list_start_method<Type, void_t<
    decltype(std::declval<const Type&>().list_start())
>> : std::true_type
{};

// has_task_checked_method
//   trait: true if `Type` exposes `is_checked()` const for
// task list items.
template<typename Type,
         typename = void>
struct has_task_checked_method : std::false_type
{};
template<typename Type>
struct has_task_checked_method<Type, void_t<
    decltype(std::declval<const Type&>().is_checked())
>> : std::true_type
{};

// has_table_alignment_method
//   trait: true if `Type` exposes `column_alignments()` const.
template<typename Type,
         typename = void>
struct has_table_alignment_method : std::false_type
{};
template<typename Type>
struct has_table_alignment_method<Type, void_t<
    decltype(std::declval<const Type&>().column_alignments())
>> : std::true_type
{};


//==============================================================================
// 6.  CHILDREN / INLINES ACCESSORS
//==============================================================================

// has_children_method
//   trait: true if `Type` exposes `children()` const.
template<typename Type,
         typename = void>
struct has_children_method : std::false_type
{};
template<typename Type>
struct has_children_method<Type, void_t<
    decltype(std::declval<const Type&>().children())
>> : std::true_type
{};

// has_get_children_method
template<typename Type,
         typename = void>
struct has_get_children_method : std::false_type
{};
template<typename Type>
struct has_get_children_method<Type, void_t<
    decltype(std::declval<const Type&>().get_children())
>> : std::true_type
{};

// has_children_access
template<typename Type>
struct has_children_access
{
    D_STATIC_CONSTEXPR bool value = ( (has_children_method<Type>::value) ||
                                      (has_get_children_method<Type>::value) );
};

// has_child_count_method
//   trait: true if `Type` exposes `child_count()` const.
template<typename Type,
         typename = void>
struct has_child_count_method : std::false_type
{};
template<typename Type>
struct has_child_count_method<Type, void_t<
    decltype(std::declval<const Type&>().child_count())
>> : std::true_type
{};

// has_inlines_method
//   trait: true if `Type` exposes `inlines()` const -
// inline-holder blocks (paragraphs, headings, table cells)
// expose this in addition to or instead of `children()`.
template<typename Type,
         typename = void>
struct has_inlines_method : std::false_type
{};
template<typename Type>
struct has_inlines_method<Type, void_t<
    decltype(std::declval<const Type&>().inlines())
>> : std::true_type
{};

// has_blocks_method
//   trait: true if `Type` exposes `blocks()` const -
// block-holder containers (document, blockquote, list_item)
// expose this in addition to or instead of `children()`.
template<typename Type,
         typename = void>
struct has_blocks_method : std::false_type
{};
template<typename Type>
struct has_blocks_method<Type, void_t<
    decltype(std::declval<const Type&>().blocks())
>> : std::true_type
{};


//==============================================================================
// 7.  RENDER METHOD DETECTION
//==============================================================================

// has_render_to_markdown_method
//   trait: true if `Type` exposes
// `render_to_markdown(std::ostream&)` const.
template<typename Type,
         typename = void>
struct has_render_to_markdown_method : std::false_type
{};
template<typename Type>
struct has_render_to_markdown_method<Type, void_t<
    decltype(std::declval<const Type&>().render_to_markdown(
        std::declval<std::ostream&>()))
>> : std::true_type
{};

// has_render_to_html_method
template<typename Type,
         typename = void>
struct has_render_to_html_method : std::false_type
{};
template<typename Type>
struct has_render_to_html_method<Type, void_t<
    decltype(std::declval<const Type&>().render_to_html(
        std::declval<std::ostream&>()))
>> : std::true_type
{};

// has_render_to_xml_method
template<typename Type,
         typename = void>
struct has_render_to_xml_method : std::false_type
{};
template<typename Type>
struct has_render_to_xml_method<Type, void_t<
    decltype(std::declval<const Type&>().render_to_xml(
        std::declval<std::ostream&>()))
>> : std::true_type
{};

// has_render_to_plaintext_method
template<typename Type,
         typename = void>
struct has_render_to_plaintext_method : std::false_type
{};
template<typename Type>
struct has_render_to_plaintext_method<Type, void_t<
    decltype(std::declval<const Type&>().render_to_plaintext(
        std::declval<std::ostream&>()))
>> : std::true_type
{};

// has_any_render_method
//   trait: true if `Type` exposes at least one of the
// supported render targets.
template<typename Type>
struct has_any_render_method
{
    D_STATIC_CONSTEXPR bool value =
        ( (has_render_to_markdown_method<Type>::value) ||
          (has_render_to_html_method<Type>::value) ||
          (has_render_to_xml_method<Type>::value) ||
          (has_render_to_plaintext_method<Type>::value) );
};


//==============================================================================
// 8.  DOCUMENT FLAVOR DETECTION
//==============================================================================

// has_flavor_method
//   trait: true if `Type` exposes `flavor()` const returning
// a `DMarkdownFlavor` enum value.
template<typename Type,
         typename = void>
struct has_flavor_method : std::false_type
{};
template<typename Type>
struct has_flavor_method<Type, void_t<
    decltype(std::declval<const Type&>().flavor())
>> : std::true_type
{};

// has_get_flavor_method
template<typename Type,
         typename = void>
struct has_get_flavor_method : std::false_type
{};
template<typename Type>
struct has_get_flavor_method<Type, void_t<
    decltype(std::declval<const Type&>().get_flavor())
>> : std::true_type
{};

// has_flavor_access
template<typename Type>
struct has_flavor_access
{
    D_STATIC_CONSTEXPR bool value = ( (has_flavor_method<Type>::value) ||
                                      (has_get_flavor_method<Type>::value) );
};


//==============================================================================
// 9.  COMPOSITE CLASSIFIERS
//==============================================================================

// is_markdown_block
//   trait: true if `Type` satisfies the markdown block
// protocol - block kind accessor plus children access.
template<typename Type>
struct is_markdown_block
{
    D_STATIC_CONSTEXPR bool value = ( (has_block_kind_access<Type>::value) &&
                                      ( (has_children_access<Type>::value) ||
                                        (has_inlines_method<Type>::value)  ||
                                        (has_blocks_method<Type>::value)   ||
                                        (has_text_access<Type>::value) ) );
};

// is_markdown_block_loose
//   trait: looser variant - block-kind accessor alone is
// enough to be considered a candidate.
template<typename Type>
struct is_markdown_block_loose
{
    D_STATIC_CONSTEXPR bool value =
        has_block_kind_access<Type>::value;
};

// is_markdown_inline
//   trait: true if `Type` satisfies the markdown inline
// protocol - inline kind accessor plus text-or-children.
template<typename Type>
struct is_markdown_inline
{
    D_STATIC_CONSTEXPR bool value = ( (has_inline_kind_access<Type>::value) &&
                                      ( (has_text_access<Type>::value)     ||
                                        (has_children_access<Type>::value) ||
                                        (has_url_access<Type>::value) ) );
};

// is_markdown_inline_loose
//   trait: looser variant - inline-kind accessor alone.
template<typename Type>
struct is_markdown_inline_loose
{
    D_STATIC_CONSTEXPR bool value =
        has_inline_kind_access<Type>::value;
};

// is_markdown_document
//   trait: true if `Type` satisfies the markdown document
// protocol - a flavor accessor and at least one render method.
template<typename Type>
struct is_markdown_document
{
    D_STATIC_CONSTEXPR bool value = ( (has_flavor_access<Type>::value) &&
                                      (has_any_render_method<Type>::value) );
};

// is_markdown_document_loose
//   trait: looser variant - flavor accessor OR any render
// method qualifies.
template<typename Type>
struct is_markdown_document_loose
{
    D_STATIC_CONSTEXPR bool value = ( (has_flavor_access<Type>::value) ||
                                      (has_any_render_method<Type>::value) );
};


//==============================================================================
// 10. CLASSIFICATION STRUCTS
//==============================================================================

// DMarkdownBlockClass
//   struct: comprehensive classification of a block-shaped type.
template<typename Type>
struct DMarkdownBlockClass
{
    D_STATIC_CONSTEXPR bool is_block            =
        is_markdown_block<Type>::value;
    D_STATIC_CONSTEXPR bool has_kind            =
        has_block_kind_access<Type>::value;
    D_STATIC_CONSTEXPR bool has_text            =
        has_text_access<Type>::value;
    D_STATIC_CONSTEXPR bool has_children        =
        has_children_access<Type>::value;
    D_STATIC_CONSTEXPR bool has_inlines         =
        has_inlines_method<Type>::value;
    D_STATIC_CONSTEXPR bool has_blocks          =
        has_blocks_method<Type>::value;
    D_STATIC_CONSTEXPR bool has_heading_level   =
        has_heading_level_access<Type>::value;
    D_STATIC_CONSTEXPR bool has_language        =
        has_language_access<Type>::value;
    D_STATIC_CONSTEXPR bool has_list_ordered    =
        has_list_ordered_method<Type>::value;
    D_STATIC_CONSTEXPR bool has_list_start      =
        has_list_start_method<Type>::value;
    D_STATIC_CONSTEXPR bool has_task_checked    =
        has_task_checked_method<Type>::value;
    D_STATIC_CONSTEXPR bool has_table_alignment =
        has_table_alignment_method<Type>::value;
};

// DMarkdownInlineClass
//   struct: comprehensive classification of an inline-shaped
// type.
template<typename Type>
struct DMarkdownInlineClass
{
    D_STATIC_CONSTEXPR bool is_inline           =
        is_markdown_inline<Type>::value;
    D_STATIC_CONSTEXPR bool has_kind            =
        has_inline_kind_access<Type>::value;
    D_STATIC_CONSTEXPR bool has_text            =
        has_text_access<Type>::value;
    D_STATIC_CONSTEXPR bool has_url             =
        has_url_access<Type>::value;
    D_STATIC_CONSTEXPR bool has_title           =
        has_title_access<Type>::value;
    D_STATIC_CONSTEXPR bool has_alt_text        =
        has_alt_text_access<Type>::value;
    D_STATIC_CONSTEXPR bool has_children        =
        has_children_access<Type>::value;
};

// DMarkdownDocumentClass
//   struct: comprehensive classification of a document-shaped
// type.
template<typename Type>
struct DMarkdownDocumentClass
{
    D_STATIC_CONSTEXPR bool is_doc              =
        is_markdown_document<Type>::value;
    D_STATIC_CONSTEXPR bool has_flavor          =
        has_flavor_access<Type>::value;
    D_STATIC_CONSTEXPR bool renders_markdown    =
        has_render_to_markdown_method<Type>::value;
    D_STATIC_CONSTEXPR bool renders_html        =
        has_render_to_html_method<Type>::value;
    D_STATIC_CONSTEXPR bool renders_xml         =
        has_render_to_xml_method<Type>::value;
    D_STATIC_CONSTEXPR bool renders_plaintext   =
        has_render_to_plaintext_method<Type>::value;
    D_STATIC_CONSTEXPR bool has_blocks          =
        has_blocks_method<Type>::value;
};


//==============================================================================
// 11. BACKEND COMPLETENESS
//==============================================================================

// has_block_type_alias
//   trait: true if `Type` exposes a nested `block_type`
// alias naming the concrete block storage class.
template<typename Type,
         typename = void>
struct has_block_type_alias : std::false_type
{};
template<typename Type>
struct has_block_type_alias<Type, void_t<
    typename clean_t<Type>::block_type
>> : std::true_type
{};

// has_inline_type_alias
//   trait: true if `Type` exposes a nested `inline_type`
// alias.
template<typename Type,
         typename = void>
struct has_inline_type_alias : std::false_type
{};
template<typename Type>
struct has_inline_type_alias<Type, void_t<
    typename clean_t<Type>::inline_type
>> : std::true_type
{};

// has_document_type_alias
//   trait: true if `Type` exposes a nested `document_type`
// alias.
template<typename Type,
         typename = void>
struct has_document_type_alias : std::false_type
{};
template<typename Type>
struct has_document_type_alias<Type, void_t<
    typename clean_t<Type>::document_type
>> : std::true_type
{};

// has_make_markdown_document_method
//   trait: true if `Type` exposes a static factory
// `make_markdown_document()` returning a `document_type`.
template<typename Type,
         typename = void>
struct has_make_markdown_document_method : std::false_type
{};
template<typename Type>
struct has_make_markdown_document_method<Type, void_t<
    decltype(clean_t<Type>::make_markdown_document())
>> : std::true_type
{};

// is_markdown_backend_complete
//   trait: true if `Type` exposes the full markdown backend
// protocol - every nested type alias.
template<typename Type>
struct is_markdown_backend_complete
{
    D_STATIC_CONSTEXPR bool value = ( (has_block_type_alias<Type>::value)  &&
                                      (has_inline_type_alias<Type>::value) &&
                                      (has_document_type_alias<Type>::value) );
};


//==============================================================================
// 12. VARIABLE TEMPLATES
//==============================================================================

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    template<typename Type>
    D_CONSTEXPR bool has_block_kind_access_v =
        has_block_kind_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool has_inline_kind_access_v =
        has_inline_kind_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool has_text_access_v =
        has_text_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool has_url_access_v =
        has_url_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool has_heading_level_access_v =
        has_heading_level_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool has_any_render_method_v =
        has_any_render_method<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool is_markdown_block_v =
        is_markdown_block<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool is_markdown_block_loose_v =
        is_markdown_block_loose<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool is_markdown_inline_v =
        is_markdown_inline<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool is_markdown_inline_loose_v =
        is_markdown_inline_loose<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool is_markdown_document_v =
        is_markdown_document<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool is_markdown_document_loose_v =
        is_markdown_document_loose<Type>::value;

    template<typename Type>
    D_CONSTEXPR bool is_markdown_backend_complete_v =
        is_markdown_backend_complete<Type>::value;

#endif  // variable templates

}   // namespace markdown
NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_TEXT_MARKDOWN_TEMPLATE_TRAITS_HPP
