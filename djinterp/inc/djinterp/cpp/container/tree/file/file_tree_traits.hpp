/*******************************************************************************
* djinterp [container]                                      file_tree_traits.hpp
*
* Structural traits that recognise a file tree and its payload.
*   Provides compile-time SFINAE-based structural detection for file-tree
* containers. Determines whether a type exposes the file_tree access surface
* (scan / resolve / name / full_path / traversal) and what payload it carries,
* strictly through structural inspection - no tag types.
*   The traits answer concrete, falsifiable questions: "does it have a
* `scan(const char*)`?", "does it expose a `resolve(...)`?", "does it carry a
* `DFileEntry`-shaped payload (name_offset / name_length / type / size)?".
* Policy decisions are left to the consumer; classification is aggregated into
* DFileTreeClass at the bottom of the header.
*   Detection axes:
*     - core alias detection      (node_type)
*     - scanning surface          (scan)
*     - resolution surface        (resolve)
*     - naming surface            (name / name_str / full_path)
*     - traversal surface         (visit_depth_first / visit_breadth_first)
*     - mutation surface          (add_child / clear)
*     - payload shape             (file_entry-like: offset/length/type/size)
*     - aggregate classification  (DFileTreeClass)
*
* HOW TO USE
* ----------
*   Include it and ask has_scan_method, has_resolve_method,
* has_full_path_method, is_file_entry_payload and the rest, or read
* DFileTreeClass<T>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/tree/file/file_tree_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.22
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CORE ALIAS DETECTION
    --------------------
2.  SCANNING SURFACE DETECTION
    --------------------------
3.  RESOLUTION SURFACE DETECTION
    ----------------------------
4.  NAMING SURFACE DETECTION
    ------------------------
5.  TRAVERSAL SURFACE DETECTION
    ---------------------------
6.  MUTATION SURFACE DETECTION
    --------------------------
7.  PAYLOAD SHAPE DETECTION
    -----------------------
8.  MASTER CLASSIFICATION STRUCT
    ----------------------------
    1.  Core Identity
    2.  Naming Surface
    3.  Traversal Surface
    4.  Mutation Surface
    5.  Payload Shape
*/

#ifndef DJINTERP_CONTAINER_TREE_FILE_TREE_TRAITS_HPP
#define DJINTERP_CONTAINER_TREE_FILE_TREE_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// only meaningful in C++ mode
#ifndef __cplusplus
    #error "file_tree_traits.hpp can only be used in C++ compilation mode"
#endif  // __cplusplus

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::false_type, std::true_type, std::decay
// djinterp
#include "../../../djinterp.hpp"                   // framework root
#include "./file_tree_common.hpp"                  // DFileNodeId, DFileType -
                                                   // probes name them
#include "../../traits/node_container_traits.hpp"  // the shared tree probes

NS_DJINTERP

// DFileNodeId and DFileType appear in every has_*_method probe below -
// name(DFileNodeId), resolve(...) -> DFileNodeId, add_child(DFileNodeId,
// const char*, DFileType) - and this header imported them from NOWHERE: it
// included only <cstddef>, <cstdint>, <type_traits> and djinterp.hpp. Every
// probe was a hard error the moment it was instantiated, which is why nothing
// ever caught it: an uninstantiated template is never checked.
// file_tree_common.hpp supplies both.


//==============================================================================
// 1.  CORE ALIAS DETECTION
//==============================================================================

// has_node_type
//   node_container_traits.hpp's, which reads the alias of the cleaned type
// (decision L1).

NS_INTERNAL

    // file_node_type_helper
    //   trait: safely extracts `node_type` or falls back to void.
    template<typename Type,
             bool     HasNode = has_node_type<Type>::value>
    struct file_node_type_helper
    {
        using type = void;
    };

    // file_node_type_helper<Type, true>
    //   helper: the case where `has_node_type<Type>::value` is true; it maps
    // to `typename clean_t<Type>::node_type`, reading the cleaned type as
    // has_node_type does (so a const or reference tree type has its tree's
    // node type).
    template<typename Type>
    struct file_node_type_helper<Type, true>
    {
        using type = typename clean_t<Type>::node_type;
    };

NS_END  // internal

// file_node_type_of_t
//   type: alias for the extracted `node_type` of Type, or void if absent.
template<typename Type>
using file_node_type_of_t =
    typename internal::file_node_type_helper<Type>::type;

NS_INTERNAL

    // file_payload_type_helper
    //   trait: extracts the payload type from a node wrapper by inspecting its
    // `.data` member (file_node stores the file_entry there). Falls back to
    // the node type itself when no `.data` member is present, so payloads that
    // *are* the node still classify.
    template<typename Node,
             typename = void>
    struct file_payload_type_helper
    {
        using type = Node;
    };

    // file_payload_type_helper<Node,
    // void_t<decltype(std::declval<Node>().data)>>
    //   trait: the `void_t<decltype(std::declval<Node>().data)>` case; it
    // maps to `typename std::decay<
    // decltype(std::declval<Node>().data)>::type`.
    template<typename Node>
    struct file_payload_type_helper<Node,
        void_t<decltype(std::declval<Node>().data)>>
    {
        using type = typename std::decay<
            decltype(std::declval<Node>().data)>::type;
    };

NS_END  // internal

// file_payload_type_of_t
//   type: alias for the payload carried by Type's node_type.
template<typename Type>
using file_payload_type_of_t =
    typename internal::file_payload_type_helper<
        file_node_type_of_t<Type>>::type;


//==============================================================================
// 2.  SCANNING SURFACE DETECTION
//==============================================================================

// has_scan_method
//   trait: evaluates to true if Type exposes a `scan(const char*)` method -
// the defining capability of a populatable file tree.
template<typename Type,
         typename = void>
struct has_scan_method : std::false_type
{};

// has_scan_method<Type, void_t<decltype(
// std::declval<Type&>().scan(std::declval<const char*>()) )>>
//   trait: the `void_t<decltype(
// std::declval<Type&>().scan(std::declval<const char*>()) )>` case; it
// reports true.
template<typename Type>
struct has_scan_method<Type, void_t<decltype(
    std::declval<Type&>().scan(std::declval<const char*>())
)>> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    D_CONSTEXPR bool has_scan_method_v = has_scan_method<Type>::value;
#endif


//==============================================================================
// 3.  RESOLUTION SURFACE DETECTION
//==============================================================================

// has_resolve_method
//   trait: evaluates to true if Type exposes a `resolve(const char*)` method
// for path resolution.
template<typename Type,
         typename = void>
struct has_resolve_method : std::false_type
{};

// has_resolve_method<Type, void_t<decltype( std::declval<const
// Type&>().resolve(std::declval<const char*>()) )>>
//   trait: the `void_t<decltype( std::declval<const
// Type&>().resolve(std::declval<const char*>()) )>` case; it reports true.
template<typename Type>
struct has_resolve_method<Type, void_t<decltype(
    std::declval<const Type&>().resolve(std::declval<const char*>())
)>> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    D_CONSTEXPR bool has_resolve_method_v = has_resolve_method<Type>::value;
#endif


//==============================================================================
// 4.  NAMING SURFACE DETECTION
//==============================================================================

// has_name_method
//   node_container_traits.hpp's (decisions L1 and X5), given a file tree's
// argument at the use: has_name_method<const Type, DFileNodeId>, the
// `name(DFileNodeId, ...)` accessor returning a pooled name pointer (the
// length out-param defaults).

// has_name_str_method
//   trait: evaluates to true if Type exposes a `name_str(DFileNodeId)`
// accessor returning a std::string.
template<typename Type,
         typename = void>
struct has_name_str_method : std::false_type
{};

// has_name_str_method<Type, void_t<decltype( std::declval<const
// Type&>().name_str(std::declval<DFileNodeId>()) )>>
//   trait: the `void_t<decltype( std::declval<const
// Type&>().name_str(std::declval<DFileNodeId>()) )>` case; it reports true.
template<typename Type>
struct has_name_str_method<Type, void_t<decltype(
    std::declval<const Type&>().name_str(std::declval<DFileNodeId>())
)>> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    D_CONSTEXPR bool has_name_str_method_v =
        has_name_str_method<Type>::value;
#endif

// has_full_path_method
//   trait: evaluates to true if Type exposes a `full_path(DFileNodeId, ...)`
// accessor reconstructing a path string.
template<typename Type,
         typename = void>
struct has_full_path_method : std::false_type
{};

// has_full_path_method<Type, void_t<decltype( std::declval<const
// Type&>().full_path(std::declval<DFileNodeId>()) )>>
//   trait: the `void_t<decltype( std::declval<const
// Type&>().full_path(std::declval<DFileNodeId>()) )>` case; it reports true.
template<typename Type>
struct has_full_path_method<Type, void_t<decltype(
    std::declval<const Type&>().full_path(std::declval<DFileNodeId>())
)>> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    D_CONSTEXPR bool has_full_path_method_v =
        has_full_path_method<Type>::value;
#endif


//==============================================================================
// 5.  TRAVERSAL SURFACE DETECTION
//==============================================================================
// Traversal methods are templates on the visitor, so detection probes
// with a trivial no-op callable.

NS_INTERNAL

    // file_tree_noop_visitor
    //   helper: a callable matching the _fn(DFileNodeId, depth) shape expected
    // by visit_depth_first / visit_breadth_first.
    struct file_tree_noop_visitor
    {
        void operator()(DFileNodeId, std::size_t) const {}
    };

NS_END  // internal

// has_depth_first_method
//   trait: evaluates to true if Type exposes a `visit_depth_first(DFileNodeId,
// fn)` traversal.
template<typename Type,
         typename = void>
struct has_depth_first_method : std::false_type
{};

// has_depth_first_method<Type, void_t<decltype( std::declval<const
// Type&>().visit_depth_first( std::declval<DFileNodeId>(),
// std::declval<internal::file_tree_noop_visitor>()) )>>
//   trait: the `void_t<decltype( std::declval<const
// Type&>().visit_depth_first( std::declval<DFileNodeId>(),
// std::declval<internal::file_tree_noop_visitor>()) )>` case; it reports true.
template<typename Type>
struct has_depth_first_method<Type, void_t<decltype(
    std::declval<const Type&>().visit_depth_first(
        std::declval<DFileNodeId>(),
        std::declval<internal::file_tree_noop_visitor>())
)>> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    D_CONSTEXPR bool has_depth_first_method_v =
        has_depth_first_method<Type>::value;
#endif

// has_breadth_first_method
//   trait: evaluates to true if Type exposes a
// `visit_breadth_first(DFileNodeId, fn)` traversal.
template<typename Type,
         typename = void>
struct has_breadth_first_method : std::false_type
{};

// has_breadth_first_method<Type, void_t<decltype( std::declval<const
// Type&>().visit_breadth_first( std::declval<DFileNodeId>(),
// std::declval<internal::file_tree_noop_visitor>()) )>>
//   trait: the `void_t<decltype( std::declval<const
// Type&>().visit_breadth_first( std::declval<DFileNodeId>(),
// std::declval<internal::file_tree_noop_visitor>()) )>` case; it reports true.
template<typename Type>
struct has_breadth_first_method<Type, void_t<decltype(
    std::declval<const Type&>().visit_breadth_first(
        std::declval<DFileNodeId>(),
        std::declval<internal::file_tree_noop_visitor>())
)>> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    D_CONSTEXPR bool has_breadth_first_method_v =
        has_breadth_first_method<Type>::value;
#endif


//==============================================================================
// 6.  MUTATION SURFACE DETECTION
//==============================================================================

// has_add_child_method
//   node_container_traits.hpp's (decision L1), given a file tree's arguments
// at the use: has_add_child_method<Type, DFileNodeId, const char*,
// DFileType>, the `add_child(DFileNodeId, const char*, DFileType)` mutator.

// has_clear_method
//   trait: evaluates to true if Type exposes a `clear()` mutator.
template<typename Type,
         typename = void>
struct has_clear_method : std::false_type
{};

// has_clear_method<Type, void_t<decltype( std::declval<Type&>().clear() )>>
//   trait: the `void_t<decltype( std::declval<Type&>().clear() )>` case; it
// reports true.
template<typename Type>
struct has_clear_method<Type, void_t<decltype(
    std::declval<Type&>().clear()
)>> : std::true_type
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    D_CONSTEXPR bool has_clear_method_v = has_clear_method<Type>::value;
#endif


//==============================================================================
// 7.  PAYLOAD SHAPE DETECTION
//==============================================================================
// A file_entry-shaped payload carries a pooled-name reference
// (offset + length), a typed kind, and a size.  These traits probe
// the payload type directly so that alternate trees carrying
// equivalently-shaped payloads classify correctly.

// payload_has_name_offset
//   trait: evaluates to true if Payload has a `name_offset` member.
template<typename Payload,
         typename = void>
struct payload_has_name_offset : std::false_type
{};

// payload_has_name_offset<Payload,
// void_t<decltype(std::declval<Payload>().name_offset)>>
//   trait: the `void_t<decltype(std::declval<Payload>().name_offset)>` case;
// it reports true.
template<typename Payload>
struct payload_has_name_offset<Payload,
    void_t<decltype(std::declval<Payload>().name_offset)>>
    : std::true_type
{};

// payload_has_name_length
//   trait: evaluates to true if Payload has a `name_length` member.
template<typename Payload,
         typename = void>
struct payload_has_name_length : std::false_type
{};

// payload_has_name_length<Payload,
// void_t<decltype(std::declval<Payload>().name_length)>>
//   trait: the `void_t<decltype(std::declval<Payload>().name_length)>` case;
// it reports true.
template<typename Payload>
struct payload_has_name_length<Payload,
    void_t<decltype(std::declval<Payload>().name_length)>>
    : std::true_type
{};

// payload_has_type
//   trait: evaluates to true if Payload has a `type` member.
template<typename Payload,
         typename = void>
struct payload_has_type : std::false_type
{};

// payload_has_type<Payload, void_t<decltype(std::declval<Payload>().type)>>
//   trait: the `void_t<decltype(std::declval<Payload>().type)>` case; it
// reports true.
template<typename Payload>
struct payload_has_type<Payload,
    void_t<decltype(std::declval<Payload>().type)>>
    : std::true_type
{};

// payload_has_size
//   trait: evaluates to true if Payload has a `size` member.
template<typename Payload,
         typename = void>
struct payload_has_size : std::false_type
{};

// payload_has_size<Payload, void_t<decltype(std::declval<Payload>().size)>>
//   trait: the `void_t<decltype(std::declval<Payload>().size)>` case; it
// reports true.
template<typename Payload>
struct payload_has_size<Payload,
    void_t<decltype(std::declval<Payload>().size)>>
    : std::true_type
{};

// is_file_entry_payload
//   trait: evaluates to true if Payload carries the full file_entry shape
// (pooled name + type + size).
template<typename Payload>
struct is_file_entry_payload
{
    static constexpr bool value =
        ( payload_has_name_offset<Payload>::value  &&
          payload_has_name_length<Payload>::value  &&
          payload_has_type<Payload>::value         &&
          payload_has_size<Payload>::value );
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Payload>
    D_CONSTEXPR bool is_file_entry_payload_v =
        is_file_entry_payload<Payload>::value;
#endif


//==============================================================================
// 8.  MASTER CLASSIFICATION STRUCT
//==============================================================================
// Note: uses ::value syntax for C++11 compatibility.  The _v variable
// templates above are a convenience layer that requires C++14.

// DFileTreeClass
//   struct: comprehensive aggregation of a file-tree container's detected
// capabilities.
template<typename Type>
struct DFileTreeClass
{

    // 8.1    Core Identity
    //--------------------------------------------------------------------------
    // is_file_tree
    //   the minimum structural surface: a node_type alias plus the scan and
    // resolve methods that define a populatable, queryable file tree.
    static constexpr bool is_file_tree =
        ( has_node_type<Type>::value    &&
          has_scan_method<Type>::value  &&
          has_resolve_method<Type>::value );

    // 8.2    Naming Surface
    //--------------------------------------------------------------------------
    static constexpr bool is_named =
        ( has_name_method<const Type, DFileNodeId>::value ||
          has_name_str_method<Type>::value );

    static constexpr bool is_path_addressable =
        ( is_file_tree &&
          has_full_path_method<Type>::value );

    // 8.3    Traversal Surface
    //--------------------------------------------------------------------------
    static constexpr bool is_dfs_traversable =
        has_depth_first_method<Type>::value;

    static constexpr bool is_bfs_traversable =
        has_breadth_first_method<Type>::value;

    static constexpr bool is_traversable =
        ( is_dfs_traversable || is_bfs_traversable );

    // 8.4    Mutation Surface
    //--------------------------------------------------------------------------
    static constexpr bool is_mutable =
        ( has_add_child_method<Type,
                               DFileNodeId,
                               const char*,
                               DFileType>::value &&
          has_clear_method<Type>::value );

    // 8.5    Payload Shape
    //--------------------------------------------------------------------------
    static constexpr bool carries_file_entry =
        is_file_entry_payload<
            file_payload_type_of_t<Type>>::value;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TREE_FILE_TREE_TRAITS_HPP
